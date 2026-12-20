# State fixtures

`v1.project.json` is the immutable compact initial project. Version 1 is the only existing schema. A future format must keep this reader, add a separate reader and fixtures, and exercise migration without modifying previous fixtures. The user envelope has an independent kind and version.

`state_roundtrip` reads v1 and verifies byte identity, exact normalized values, very large seeds, non-ASCII and inaccessible paths, changed files, corrupt and future input, short streams, live and inactive loads and overlapping saves. `relink` generates moves, races, failures and explicit approvals in a private directory. Each test generates its own media references so personal paths stay out of source.

For an exchange, set `LATTICE_EXCHANGE_OUT` to an empty absolute directory on each system and run `exchange_songs`. Transfer only the generated song and trace between machines and set `LATTICE_EXCHANGE_IN` to the received directory. Run the same test on both. It verifies that the imported paths are unavailable, relinks all slots by identity using the local fixture bytes and compares the complete performance and ordered trace.
