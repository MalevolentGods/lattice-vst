# Local Mac preview

Keep mac.tar.gz and source.tar.gz together. Verify both with
`shasum -a 256 -c SHA256SUMS` in their directory before extracting.
Unpack each into a separate new empty directory. Both carry the same
REVISION and notices. Check THIRD_PARTY_NOTICES.md before redistribution.

## Rebuild from preferred source

From the extracted source root on arm64 macOS, use Xcode command line
tools, Python 3.11+, CMake 3.25+, bash and make. The locked SDK working
trees are included without Git history. The dependencies below can build
offline. Keep hidden directories when copying. The archive already contains
generated resources, fixtures and the compiler and codec logs in records/.

```sh
shasum -a 256 -c INPUTS.sha256
python3 -c 'from tools import prepare; prepare.inputs(); prepare.codecs()'
python3 tools/reference/extract.py
python3 tools/reference/compile_bank.py
python3 tools/reference/generate.py
cmake -S . -B build/full -G "Unix Makefiles" -DLATTICE_BUILD_VST3=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/full --config Release -j8
ctest --test-dir build/full -C Release --no-tests=error --output-on-failure
```

For modified library sources, extract the supplied FFmpeg tarball, edit
the sources and use the configure flags in records/verified.json with a new
local prefix. Run make and make install. Link against the replacement
archives as below. To rebuild the whole plug-in with compatible replacement
headers and archives point .cache/codecs at that new prefix before configuring.
Keep the resulting bundle together. The local ad hoc signature is for testing.

## Relink without compiling Lattice

In the extracted source directory, optionally replace any compatible
relink/codecs/lib*.a archive. Run `sh relink/relink.sh` with Xcode selected.
This creates relink/Lattice.vst3 using the supplied application objects,
static libraries and Apple system frameworks. The script signs and verifies
the new local bundle. The packaged binary remains untouched.
