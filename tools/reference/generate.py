"""Compile the pinned upstream decisions against an AVR memory/arithmetic shim."""
from pathlib import Path
import hashlib
import json
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'tests/fixtures/reference'
LOCK = json.loads((ROOT / 'cmake/inputs.json').read_text())


def source(name):
    data = (ROOT / '.cache' / name).read_bytes()
    if hashlib.sha256(data).hexdigest() != LOCK['files'][name]['sha256']:
        raise ValueError(name)
    return data.decode()


# Grids by Emilie Gillet, 2011–2012. AVR operations by Emilie Gillet, 2009.
# GPL-3.0-or-later. Desktop adapter added 2026-12-19.
SHIM = r"""
#include <cstdint>
#include <cstdio>
using namespace std;
using prog_uint8_t = uint8_t;
using prog_uint32_t = uint32_t;
#define PROGMEM
#define pgm_read_byte(p) (*(p))
#define pgm_read_dword(p) (*(p))
constexpr int kNumParts=3, kStepsPerPattern=32, OUTPUT_BIT_COMMON=64, OUTPUT_BIT_RESET=128;
struct Random { static int GetByte(){return 0;} };
struct { bool swing; } options_;
struct {
  struct { struct { uint8_t x,y,randomness; } drums; uint8_t euclidean_length[3]; } options;
  uint8_t density[3];
} settings_;
uint8_t state_, step_, euclidean_step_[3], part_perturbation_[3];
bool output_clock(){return false;}
uint16_t U8U8Mul(uint8_t a,uint8_t b){return a*b;}
uint8_t U8U8MulShift8(uint8_t a,uint8_t b){return U8U8Mul(a,b)>>8;}
uint8_t U8Mix(uint8_t a,uint8_t b,uint8_t balance){
  uint16_t sum=U8U8Mul(b,balance);
  balance=~balance;
  sum+=U8U8Mul(a,balance);
  return sum>>8;
}
struct PatternGenerator {
  static uint8_t ReadDrumMap(uint8_t,uint8_t,uint8_t,uint8_t);
  static void EvaluateDrums();
  static void EvaluateEuclidean();
};
"""
DRIVER = r"""
int main(){
  int xy[][2]={{0,0},{0,255},{255,0},{255,255},{128,128},{37,83},{174,221}};
  int densities[]={0,128,255};
  for(auto& pos:xy) for(int d:densities){
    settings_.options.drums.x=pos[0];
    settings_.options.drums.y=pos[1];
    for(auto& v:settings_.density) v=d;
    for(step_=0;step_<32;++step_){
      state_=0;
      PatternGenerator::EvaluateDrums();
      printf("%d,%d,%d,%d,%d\n",pos[0],pos[1],d,step_,state_);
    }
  }
  for(int p=0;p<3;++p){
    settings_.density[p]=128;
    settings_.options.euclidean_length[p]=(2+2*p)<<3;
  }
  step_=0;
  for(int i=0;i<105;++i){
    state_=0;
    PatternGenerator::EvaluateEuclidean();
    printf("%d,%d\n",i,state_);
    for(auto& step:euclidean_step_) ++step;
  }
}
"""


def generate():
    source('avrlib/op.h')  # verify the assembly reference used for the shim
    generator = source('grids/pattern_generator.cc')
    data = re.findall(r'const prog_uint(?:8|32)_t (?:node_\d+|lut_res_euclidean)\[\].*?};',
                      source('grids/resources.cc'), re.S)
    begin = generator.index('static const prog_uint8_t* drum_map')
    end = generator.index('void PatternGenerator::LoadSettings')
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp) / 'oracle.cpp'
        src.write_text('\n'.join([SHIM, *data, generator[begin:end], DRIVER]))
        win = os.name == 'nt'
        exe = Path(tmp) / ('oracle.exe' if win else 'oracle')
        cmd = ['cl', '/std:c++20', src, '/Fe:oracle.exe'] if win else ['c++', '-std=c++20', src, '-o', exe]
        subprocess.run(cmd, check=True, cwd=tmp)
        rows = subprocess.check_output([exe], text=True).splitlines()
    if len(rows) != 777:
        raise ValueError('Incomplete reference')
    for file, header, values in [('map', 'x,y,density,step,mask', rows[:672]),
                                 ('euclidean', 'step,mask', rows[672:])]:
        (OUT / (file + '.csv')).write_text('\n'.join([header, *values, '']), newline='\n')


if __name__ == '__main__':
    generate()
