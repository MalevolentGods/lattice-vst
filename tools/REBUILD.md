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
generated resources, fixtures and the build records in records/.

```sh
shasum -a 256 -c INPUTS.sha256
python3 -c 'from tools import prepare; prepare.inputs()'
python3 tools/reference/extract.py
python3 tools/reference/compile_bank.py
python3 tools/reference/generate.py
cmake -S . -B build/full -G "Unix Makefiles" -DLATTICE_BUILD_VST3=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/full --config Release -j8
ctest --test-dir build/full -C Release --no-tests=error --output-on-failure
```
