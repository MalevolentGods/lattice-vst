# Rhythm and factory bank contract

Covers FR-001–008, FR-021–024 and SC-002/003/008/009. See [host timing](host.md), [pattern fields](../data-model.md) and [source decisions](../research.md).

## Song clock

Use signed quarter-note position q, with step zero at q = 0. Floor division and nonnegative remainder also apply before zero. Meter changes affect labels only. A Map cycle is four quarters, with eight eighth notes and 32 steps. A Euclidean step is one sixteenth (¼ quarter). Derive indices from song position on every discontinuity. An identical loop repeats its random choices.

Define every continuous percentage by a normalized value u in [0,1]. The reference byte is floor(255u + 0.5). In particular 50% maps to 128. Preserve normalized values when saving. Use these exact byte decisions for the reference path.

## Map

1. Read the upstream 5×5 node order with X as first index. For either coordinate byte b the lower cell index is floor(b/64) and weight is 4 × (b mod 64). Byte 255 selects cell 3 with weight 252.
2. For zero-based part p and step j use offset 32p + j in each corner. Mix the low and high X samples at each Y, then mix those two results along Y. Each mix returns floor(((255 − w)a + wb)/256). Truncate after each operation.
3. In Randomness, take the high byte r of one SplitMix64 output starting from seed + 3 × floor(q/4) + p, including its first increment, all arithmetic modulo 2⁶⁴. Add floor(r × floor(amountByte/4) / 256) to every strength of that part in the cycle, saturating at 255. Latch amount at cycle start. On partial-cycle entry by start, seek, restore, mode entry, preset, bypass recovery or timing recovery, latch the value effective at entry after same-sample overrides. Treat the first crossing of an active loop start and each wrap to it identically, even between steps. Recompute from the destination cycle index without advancing a random stream. Coalesce coincident entry and cycle start into one latch. Hold that value until the next cycle or entry. Switching to Swing clears the perturbation immediately at the effective step.
4. Main fires iff the resulting strength exceeds 255 − densityByte. Companion fires iff that main fires and strength exceeds 192. Density zero always silences both. Main and companion share a timestamp.
5. In Swing, use unmodified strengths. For normalized amount s, the first sixteenth spans fraction h = ½ + s/6 of an eighth. Step offsets within the eighth are 0, h/2, h, (1+h)/2. At 120 BPM and 48 kHz full swing gives 0, 4000, 8000, 10000 frames, then the next eighth at 12000. The pattern ends at the same instant as straight playback.

At a change of swing, preserve already fired step identities. Recompute unplayed offsets against the fixed eighth. If a change would move a pending step into the past, keep that step’s previously scheduled time and use the new timing from the next eligible step. An edit on the scheduled sample cannot postpone that step. Explicit seeks, bypass recovery and preset entry instead discard past steps. Changes stamped exactly at a sounding step participate before its decision, including at a swung boundary. Test a sweep across a delayed step as well as static positions.

## Euclidean

For each part use length L and its own density byte. Read the unsigned 32-bit mask at index 32 × (L − 1) + floor(densityByte/8) in the pinned table. At integer sixteenth n, test bit n mod L, least significant first. Independently fire the companion at remainder zero, even for a zero mask. A length edit recomputes that part’s remainder from song time. At n = 15 with lengths 3/5/7 the remainders are 0/0/1. Map controls, swing and randomness have no effect here.

## Changes and comparisons

- Evaluate each event using the controls effective at that sample. Later gestures only influence future eligible decisions. A mode change retains both sets of settings. A preset replaces both sets plus seed at the first step boundary of the incoming grid at or after the [effective request frame](host.md#controller-and-processor-exchange). Compare against the sample-rounded boundary, including equality. Use its own swing and mode to find the boundary, including a step that happens to be silent. While stopped install immediately. A newer pending selection supersedes an uncommitted one.
- Play the outgoing grid strictly before the switch. At the switch release old notes, replace the pattern, apply concurrent MIDI and then host values per control, and evaluate only the resulting grid at the current song position. Discard outdated scheduled hits. Let existing one-shots decay normally unless another rule cuts them. Never reset the song clock. Recompute pending boundaries on seek or loop. A stop commits a pending selection immediately without firing a step.
- Generate independent six-bit traces from the pinned source and AVR arithmetic through a test-only reference adapter. Use separate code paths from production, record upstream revisions and compare every step, including silence. Test corners (0,0), (0,255), (255,0), (255,255), center (128,128), and interiors (37,83), (174,221) at uniform bytes 0,128,255. Add strict threshold, coordinate seam, density monotonicity and 1/32 length endpoints. At lengths 3/5/7 and half density, compare 105 complete steps, including companion starts. Totals in slot order are 70/63/60/35/21/15.

### Boundary regression cases

- At 48 kHz and 120 BPM from song zero, request a straight Map preset at processed frames 2,999, 3,000 and 3,001 in separate runs. Expect switches at 3,000, 3,000 and 6,000 respectively, even if the step is silent. Repeat with full swing at 3,999, 4,000 and 4,001 for switches at 4,000, 4,000 and 8,000. Compare committed frames and event traces with blocks of 1, 64 and 257 frames.
- Use Init with seed 42 and active loop [1,3) in quarter notes. Set randomness amount to 100% at quarter 0.5 and again at each loop start, then to zero at quarter 2 each pass. Both passes retain 100% through the loop end. In a separate run bypass from 1.5 to 2.5 with the same edits. Resume at 2.5 with zero perturbation and no catch-up. Compare the two block partitions and a one-frame split.

## Factory bank v1

The table uses exact reference bytes for X, Y and common Map density. Store byte values divided by 255 except use exactly 0.5 for byte 128. Start with seed 42, Randomness at zero and inactive Euclidean lengths 16/16/16 at half density unless overridden. The inactive Map for the Euclidean example is Init. Names and descriptions appear offline in the Preset menu.

| Entry | Mode and settings | What to listen or look for |
|---|---|---|
| Init | Map 128,128,128 | Hear all six slots. Listen for both ordinary and layered snares. |
| Four Corners | Map 128,0,80 | Follow four steady kicks under a sparse beat. |
| Cross Traffic | Map 0,255,204 | Hear the hats fill gaps between the snares. |
| Double Thread | Map 192,0,128 | Watch all eight hat accents light the second row. |
| Late Train | Map 255,0,204, Swing 100% | Listen to the in-between hits move with the swing. |
| Seed 42 | Map 128,128,128, Randomness 100% | Hear the density change each bar and repeat on a loop. |
| Three Against Seven | Euclidean 3/5/7, densities 50% | Follow the three cycle starts as they move apart and meet again. |

Init totals in slot order are 4/5/6/2/3/3. Seed 42 gives 7/7/12/4/5/6 for cycle zero and 7/7/10/4/5/4 for cycle one. Verify all seven ordered eight-bar traces are distinct in 4/4, with and without a kit, including offsets. Starting from song zero, expect 184, 152, 376, 312, 272, 276 and 323 generated events in bank order. Confirm MIDI routes, sample identities, mix and mappings are independent of preset selection.
