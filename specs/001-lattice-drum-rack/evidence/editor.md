# Performance editor

Before US3 the production controller exposed parameters and proxy IDs, but assigning them required host messages. The view showed a generic sine mesh, a draggable XY point, variation and densities. No branch endpoints, cycle rings, assignment inspector, scale negotiation or keyboard entry were present. The activity poll already distinguished event counts from local starts. Keep these notes out of the first-use session.

## Staged replay

`LATTICE_NATIVE_VIEW=1 ctest --test-dir build/full -R module_replay -V` on the Mac reported **444 identical ordered events**. The first run used 64 frames, five native NSView attachments, three accepted scales and a declined resize at each attachment. The second used 257 frames with the view closed. Both split around frame 2999 and replayed a seeded sweep, a mapped kick edit and clear, a boundary hat change, Randomness to Swing, tempo change, two loop passes, a seek, a mode change and stop/restart. The first run held a replacement open on the worker using the test host's slow disk fixture. The module was unchanged. Opening the editor advanced the request sequence, so subsequent commands used the last observed receipt.

The mapping harness observed MIDI assignment refreshes for all 26 targets, checked collisions and saw no replay gestures. The host used for the interactive rack did not supply evidence of external CC delivery or downstream note routing. Those results are SDK receiver results. The layout and activity tests independently exercised the geometry, entry baselines and branch and onset counters.
