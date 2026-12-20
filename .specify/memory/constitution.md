<!--
Sync Impact Report
Version change: unversioned scaffold → 1.0.0 (initial adoption)
Modified principles: none previously ratified. Added all five principles below.
  I. Test-first development
  II. Predictable drum timing
  III. Real-time safety
  IV. Windows and macOS compatibility
  V. Proportionate validation
Added sections: Core Principles, Contributor Workflow, Release Qualification, Governance
Removed sections: none
Follow-up TODOs: none
-->

# Lattice Constitution

## Core Principles

### I. Test-first development

For every behavior change or bug fix, contributors MUST write a focused failing test,
confirm it fails for the intended reason, implement the smallest change that passes,
then refactor with the tests green. Keep regression tests in the suite. Tests MUST be
automated unless the behavior can only be observed in a host or by listening. In that
case, record a repeatable failing example and its expected result before making the
change, then rerun it afterward.

### II. Predictable drum timing

Lattice MUST follow the host transport. Given the same musical timeline, map position,
density, control events and random seed, the sequencer MUST produce the same triggers
and accents across audio buffer sizes. Tests MUST be able to fix the random seed.
Playback MUST handle starts, stops, seeks, loops and tempo changes without unintended
hits, missed beats or stuck notes. Musicians must be able to vary a groove deliberately
and trust its timing.

### III. Real-time safety

The audio callback MUST use bounded work and preallocated storage. It MUST NOT allocate
or free heap memory, block on locks, perform file or network I/O, log synchronously or
wait for the editor. The sequencer MUST run with the editor closed. Invalid input and
full event buffers MUST have defined, tested fallback behavior that protects the host
and releases active notes. A busy editor or bad input must never stall playback.

### IV. Windows and macOS compatibility

The VST plug-in MUST provide the same musical behavior, parameter identities, MIDI
mappings and saved-state format on Windows and macOS. A pattern saved on either system
MUST restore on the other. Changes to released state formats MUST preserve existing
sessions and include a test that loads a pattern from the previous format. Invalid
or unsupported state MUST be rejected without corrupting the current pattern.

### V. Proportionate validation

Contributors MUST be able to run the core sequencer tests on either supported system
without a paid DAW, special hardware or access to the other platform. Maintainers MUST
tie additional qualification to a specific risk, reported failure or compatibility
claim. Exhaustive host matrices, long stress runs and formal certification are outside
the routine release checks. This keeps contributions practical for volunteers.

## Contributor Workflow

- Plans and reviews MUST identify the behavior at risk and the smallest check that
  demonstrates it. For example, a timing fix can replay one bar with a hit exactly on a
  buffer boundary and verify that the hit occurs once at the expected sample.
- For code changes, run the relevant tests on one available platform and report the
  command, outcome and any untested platform-specific behavior in the change description.
  CI or another contributor may supply platform checks. A documentation-only change
  needs only a review of the affected text and links.
- When changing a platform adapter, state format or host interaction, include a targeted
  check of that boundary. Reuse existing tests or fixtures where they cover the risk.

## Release Qualification

Before marking a release stable, maintainers MUST verify the same revision on Windows
and macOS. CI results and community reports count. The routine checks on each system are
limited to the following.

1. Build the plug-in and run the core automated suite.
2. In one available VST host, load Lattice, play a pattern, change map position and
   density, loop playback, then stop and restart. Check for expected hits and accents,
   clean stops and responsive controls.
3. Save and reopen the session. Verify that the pattern and settings return and that
   playback works with the editor closed.

A short release note or issue comment listing the revision, OS, host version, results
and known gaps is sufficient. Missing platform checks MUST be disclosed and the build
kept in preview until both platforms pass. Reproducible crashes, hangs, session loss,
stuck notes or timing regressions block a stable release. Lesser known issues may ship
with a description of their impact.

## Governance

This constitution takes precedence over conflicting project guidance. Maintainers MUST
check applicable principles during review and confirm the release checks before marking
a build stable. A short note in the existing change or release discussion is sufficient.

Any contributor may propose an amendment with the reason, affected rules and transition
steps for existing work. A maintainer MUST review and approve the change before adoption.
Update the version and last amended date on adoption, preserving the ratification date.
Use a major version for incompatible changes or removal of rules, a minor version for
new principles or materially expanded guidance, and a patch version for clarifications
that leave obligations unchanged.

**Version**: 1.0.0 | **Ratified**: 2026-12-19 | **Last Amended**: 2026-12-19
