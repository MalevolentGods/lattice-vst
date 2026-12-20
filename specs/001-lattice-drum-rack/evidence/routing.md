# Output routing

Initial journey • OpenStudio 0.1.09

Before T045 the editor offered no way to switch output, change sends or
see refusal status. With the loaded test kit expect a header selector,
six enabled addresses, rejection on assigning note 38 to slot one, and
help explaining receiver monitoring. Expect stopped silence in the local
path after transport and no output suppression while running Both.

## Mac Release results • T040–T046

The initial rack and route-editor cases failed on unsupported route
transactions. The existing event adapter passed the additional SDK
receiver cases. After implementing transactions, separating event writing
and adding the controls, all 20 tests passed with
`ctest --test-dir build/full -C Release --output-on-failure`.

* `rack_events` verified 23 paths per Init cycle, 23 audio onsets with
  Audio only or Both, 23 note starts with MIDI only or Both, three with
  only slot 5 enabled even for muted and unavailable media. Also checked
  duplicate enable, velocity, remap and a due beat across a tempo change.
* `midi_output` loaded the staged VST3. The SDK receiver got six different
  IDs at offset 5, normalized velocities, release at 3,000 frames, releases
  before retriggers and six releases on stop. Limiting the list to two
  releases, then removing it across a retrigger, left audio active. The
  four old IDs were released once at offset zero when capacity returned.
  No missed starts replayed. The module independently counted 23 paired
  Init events and three slot-5 pairs with cleared audio. `rack_editor`
  checked preview with no MIDI output. `routing_editor` checked recall.
* In installed OpenStudio 0.1.09 the header cycled through Audio only,
  MIDI only and Both. A duplicate note 38 edit identified slot 2 and
  left notes 36 and 38 intact. Routing help explained monitoring and
  Audio only fallback. Switched off five sends, played with local sound,
  changed slot 5 from 39 to 44, stopped and saved. The saved document
  contained Both and only slot 5 enabled at 10/44/100. Clearing the six
  samples left that send enabled. No downstream plug-in note capture
  was confirmed in OpenStudio. The note delivery and stop counts above
  are from the SDK receiver.
