# Tagged builds

Extract the binary and source archives into separate empty directories. Check
both against SHA256SUMS first. Copy the entire Lattice.vst3 bundle to a host
scan folder. The Mac build uses ad hoc signing. The Windows build is unsigned.

Keep both archives available together. The matching source includes
the four audio headers in `.cache/audio`. Their license texts are in
`licenses/audio` in the binary archive.

To rebuild offline from the source directory, keep hidden directories intact.
Use Python 3.12, CMake 3.25+, Git and the platform tools from the workflow.
On Mac use Xcode command line tools and Unix Makefiles. On Windows use the
VS 2022 x64 developer prompt with Ninja. The locked SDK trees are included
without Git history. Use python3 in place of python if required.

```sh
python -c "from tools import prepare; prepare.inputs()"
cmake -S . -B build/full -DCMAKE_BUILD_TYPE=Release -DLATTICE_BUILD_VST3=ON
cmake --build build/full --config Release --parallel 4
ctest --test-dir build/full -C Release --no-tests=error --output-on-failure
```

Add `-G Ninja` to the Windows configure command. The source package includes
the SDK without Git history, so use the preparation command above instead
of the checkout-only `prepare.py --locked`.
