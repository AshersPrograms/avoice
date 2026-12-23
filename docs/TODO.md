# AVoice — TODO

**Project:** AVoice  
**Last updated:** December 23, 2026

This document tracks actionable development tasks. See the [roadmap](Development-Roadmap.md) for milestones and [architecture](Architecture.md) for design decisions.

## P0 — Establish current project baseline

- [ ] Review current source tree, CMake configuration and dependencies.
- [ ] Inventory implemented features and known issues.
- [ ] Verify existing communication buttons, images and audio playback.
- [ ] Identify current configuration and user-data locations.
- [ ] Mark verified existing features complete in the roadmap.

## P1 — Audio editor prototype

- [ ] Create an audio editor dialog or equivalent component.
- [ ] Add WAV and MP3 file selection.
- [ ] Read recording duration and handle invalid files.
- [ ] Add play, pause and stop controls.
- [ ] Implement a horizontal waveform widget.
- [ ] Implement left and right draggable markers.
- [ ] Prevent markers from crossing or exceeding the recording duration.
- [ ] Display start, end and retained duration to two decimal places.
- [ ] Implement selected-range preview and reset.
- [ ] Integrate SoX through QProcess on Linux.
- [ ] Handle process completion, failure and cancellation.
- [ ] Save trimmed audio without modifying the original until confirmed.
- [ ] Allow the edited recording to be assigned to a communication button.

## P1 — Recording

- [ ] Enumerate available microphone devices.
- [ ] Implement recording start and stop.
- [ ] Evaluate 24 kHz, 16-bit mono PCM WAV recording.
- [ ] Handle unsupported recording formats and missing microphones.
- [ ] Add recording duration and optional input-level indicator.
- [ ] Open newly recorded audio in the editor.

## P2 — Native audio-processing research

- [ ] Build a minimal QAudioDecoder test for WAV and MP3.
- [ ] Build a minimal miniaudio test.
- [ ] Evaluate dr_wav and dr_mp3 as lightweight alternatives.
- [ ] Verify licenses and record selected library versions.
- [ ] Implement sample-frame range calculation.
- [ ] Write valid WAV output from selected PCM frames.
- [ ] Compare native output with SoX reference output.
- [ ] Evaluate optional short fades to prevent clicks at cut points.
- [ ] Decide whether MP3 export is actually needed.

## P2 — Audio editor test cases

- [ ] Remove only the first 5 seconds.
- [ ] Remove only the last 4.76 seconds.
- [ ] Remove both ends of a 30-second recording; expect 20.24 seconds retained.
- [ ] Save the entire recording without trimming.
- [ ] Reject reversed, zero-length and out-of-range selections.
- [ ] Test very short recordings and fractional-second selections.
- [ ] Test mono and stereo input with different sample rates.
- [ ] Test WAV files containing additional metadata chunks.
- [ ] Test MP3 imports, corrupted files and unsupported formats.
- [ ] Test filenames containing spaces and non-ASCII characters.
- [ ] Test cancellation, insufficient storage and failed writes.
- [ ] Verify that the original recording survives failed processing.
- [ ] Verify that the editor remains responsive during processing.

## P2 — Accessibility and reliability

- [ ] Review communication button size, spacing and contrast.
- [ ] Ensure editing controls cannot be activated accidentally during communication.
- [ ] Test keyboard navigation and touchscreen interaction.
- [ ] Test behavior when audio files are missing.
- [ ] Verify communication remains functional without a network connection.
- [ ] Evaluate feedback for successful playback and recording errors.

## P3 — Android prototype

- [ ] Install Qt6 Android kits and compatible SDK/NDK tools on MX Linux.
- [ ] Configure a physical Android test device using ADB.
- [ ] Compile and launch AVoice on Android.
- [ ] Implement microphone permission handling.
- [ ] Evaluate Android file picker and application storage integration.
- [ ] Test touch-based trim marker interaction.
- [ ] Verify audio recording, editing and playback.
- [ ] Evaluate APK/AAB packaging.

## P3 — Synchronization and backup research

- [ ] Allow the Teacher edit password to be set up through the teacher's future desktop controller application. Keep the Parent edit password independent.
- [ ] Evaluate Syncthing with a test dataset, not production user data.
- [ ] Identify which images, sounds and configuration files should synchronize.
- [ ] Exclude caches, temporary files and device-specific settings.
- [ ] Test simultaneous edits, conflicts and deletions.
- [ ] Evaluate Android and Apple device support.
- [ ] Design backup and restore independently of synchronization.

## P4 — Additional platforms

- [ ] Establish a Windows build and testing environment.
- [ ] Establish a macOS/Xcode build and testing environment.
- [ ] Test native audio processing on Windows and macOS.
- [ ] Evaluate Windows installers and macOS DMG packaging.
- [ ] Evaluate iOS/iPadOS feasibility.

## Deferred — Optional remote audio processing

- [ ] Identify a requirement that cannot reasonably be met locally.
- [ ] Prototype authenticated PHP multipart upload API if justified.
- [ ] Validate file size, duration, format and trim positions.
- [ ] Isolate processing and automatically delete temporary recordings.
- [ ] Evaluate Cloudflare and VPS hosting requirements.
- [ ] Benchmark concurrent requests, CPU and bandwidth.
- [ ] Review privacy and child-data protection requirements before deployment.

## Documentation and packaging

- [ ] Link development documentation from README.md.
- [ ] Update build and installation instructions as dependencies change.
- [ ] Maintain third-party license notices.
- [ ] Verify Debian package dependencies and clean installation.
- [ ] Record major architectural decisions in Architecture.md.

## Completed tasks

No implementation tasks have been marked complete in this initial document. Review the existing repository before updating this section.

## Priority definitions

| Priority | Meaning |
|---|---|
| P0 | Establish baseline and prerequisites |
| P1 | Immediate core functionality |
| P2 | Native processing, quality and reliability |
| P3 | Mobile prototype and optional data portability |
| P4 | Additional platform expansion |
| Deferred | Investigate only when justified |
