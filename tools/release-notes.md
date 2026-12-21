Lattice is a VST3 drum sequencer for macOS on Apple silicon and Windows x64. New instances include a six-sample drum kit. Click a slot header or filename to replace its sound. Load mono or stereo WAV, FLAC or MP3 samples up to 30 seconds long, or send MIDI to another instrument.

If you’re upgrading from v0.1.2 or earlier, convert AAC and M4A samples to WAV or FLAC outside Lattice. The original references stay in your project, but those slots remain silent until you replace the samples.

### Install the preview

- **macOS** — Extract the archive ending in `macos-arm64.tar.gz`. The bundle is ad hoc signed.
- **Windows** — Extract the archive ending in `windows-x64.zip`. The bundle is unsigned.

Copy the entire `Lattice.vst3` bundle into your VST3 folder and rescan plug-ins in your DAW.

### Source and verification

Check the downloads against `SHA256SUMS`. For the complete rebuild inputs, download the matching platform archive ending in `-source.tar.gz` and follow `tools/REBUILD.md` in the binary archive. GitHub's automatic source snapshots omit the locked dependencies and build records.

WAV, FLAC and MP3 decoding uses dr_wav, dr_flac and dr_mp3. Miniaudio converts source rates above 96 kHz. The matching source archive includes the four headers. See `THIRD_PARTY_NOTICES.md` for attribution.
