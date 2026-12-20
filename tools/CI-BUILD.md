# Tagged builds

Extract the binary and source archives into separate empty directories. Check
both against SHA256SUMS first. Copy the entire Lattice.vst3 bundle to a host
scan folder. The Mac build uses ad hoc signing. The Windows build is unsigned.
Keep these test artifacts together pending the distribution review.

To rebuild offline from the source directory, keep hidden directories intact.
Use Python 3.12, CMake 3.25+, Git and the platform tools from the workflow.
On Mac use Xcode command line tools and Unix Makefiles. On Windows use the
VS 2022 x64 developer prompt with MSYS2 bash, make and diffutils on PATH,
MSVC link ahead of MSYS link, and Ninja. The locked SDK trees are included
without Git history. Use python3 in place of python if required.

```sh
python -c "from tools import prepare; prepare.inputs(); prepare.codecs()"
cmake -S . -B build/full -DCMAKE_BUILD_TYPE=Release -DLATTICE_BUILD_VST3=ON
cmake --build build/full --config Release --parallel 4
ctest --test-dir build/full -C Release --no-tests=error --output-on-failure
```

Add `-G Ninja` to the Windows configure command. The records directory
contains build logs, codec configuration, static libraries, compiled objects
and generated link commands. To relink with compatible modified FFmpeg,
rebuild the supplied tarball with the flags in records/codecs/verified.json
and install to .cache/codecs. Rerun the CMake build and tests. To reuse the
supplied objects directly, adapt the paths in records/build's link.txt or
Ninja link rule to the extracted records/build and replacement libraries.
On Mac sign the complete substituted bundle with `codesign --force --sign -`.
