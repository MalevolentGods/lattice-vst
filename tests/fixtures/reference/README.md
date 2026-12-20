# Reference traces

Run `python3 tools/prepare.py --locked`, `python3 tools/reference/generate.py`
and `python3 tools/reference/test_generate.py` from the root. Check the
resulting CSV diff. Each row includes silence. Slot 1 is bit 0.

The runner compiles the original Grids decisions and tables from eurorack
f4cfa7697095a28d292bff758beb51deb49b5a86. The desktop shim emulates
program memory and the multiply, complement, add and high-byte operations
from avrlib 276b2887e4110ca913294fcbb313163dfb28a448. It disables clock
outputs and perturbation. Euclidean lengths are 3/5/7 with density byte 128.
No Lattice production code or extracted production tables participate.
See [notices](../../../THIRD_PARTY_NOTICES.md) for credits and terms.
