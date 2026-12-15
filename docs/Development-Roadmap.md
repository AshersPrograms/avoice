# AVoice — Development Roadmap

**Project:** AVoice  
**Organization:** AshersPrograms  
**Website:** https://ashersprograms.com/  
**Last updated:** December 14, 2026  
**Status:** Living development document

## Vision

AVoice is an augmentative and alternative communication (AAC) application intended to help people communicate through images, communication buttons and spoken audio. Its design emphasizes accessibility, customization, affordability, privacy and offline operation.

## Development principles

- Communication must remain available without internet access or a user account.
- Keep everyday communication simple and separate from configuration and editing.
- Reuse common C++ and Qt6 code across platforms wherever practical.
- Prefer local processing and open-source libraries.
- Preserve user-created recordings, images and configuration data.
- Verify accessibility with real users and caregivers.

## Phase 1 — Linux desktop foundation

**Target:** MX Linux and Debian.

- [ ] Review existing AVoice implementation and establish a baseline.
- [ ] Verify image-based communication buttons and audio playback.
- [ ] Verify creation, editing and persistence of communication button configurations.
- [ ] Establish a consistent location for user images, sounds and configuration files.
- [ ] Test offline operation and recovery from missing files.
- [ ] Prepare Debian packaging and installation documentation.

**Exit criteria:** A usable desktop communication application with reliable playback and persistent customization.

## Phase 2 — Simple audio editor

- [ ] Import WAV and MP3 recordings.
- [ ] Record speech using a microphone.
- [ ] Display a horizontal waveform with two draggable trim markers.
- [ ] Display start, end and retained duration.
- [ ] Preview the selected audio before saving.
- [ ] Prototype trimming using SoX and QProcess on Linux.
- [ ] Preserve the original recording until the user confirms the result.

**Exit criteria:** A caregiver can create or import a recording, remove unwanted audio and assign the result to a communication button.

## Phase 3 — Native cross-platform audio processing

- [ ] Evaluate QAudioDecoder, miniaudio, dr_wav and dr_mp3.
- [ ] Prototype PCM sample trimming and WAV output.
- [ ] Evaluate 24 kHz, 16-bit mono WAV as the internal recording format.
- [ ] Compare native trimming with the SoX prototype.
- [ ] Verify library licensing and platform build requirements.
- [ ] Remove mandatory dependence on external audio executables if practical.

**Exit criteria:** A reusable audio-processing component that can be compiled and tested on desktop and mobile platforms.

## Phase 4 — Android tablets

- [ ] Configure Qt6 Android development tools on MX Linux.
- [ ] Build and deploy an Android prototype.
- [ ] Adapt communication buttons and editing controls for touchscreens.
- [ ] Implement microphone permissions and Android file access.
- [ ] Verify recording, editing, playback and offline operation.
- [ ] Test on physical Android devices.
- [ ] Evaluate APK and AAB distribution.

**Exit criteria:** A reliable, offline-capable tablet communication application.

## Phase 5 — Windows and macOS

- [ ] Establish Windows and macOS build environments.
- [ ] Verify native audio processing and platform-specific file locations.
- [ ] Test microphone access and playback.
- [ ] Create Windows installation packages.
- [ ] Create macOS application bundles and DMG packages.
- [ ] Evaluate macOS signing and notarization requirements.

**Dependency:** Access to appropriate Windows and macOS build and test environments, including Xcode for macOS.

## Phase 6 — iOS and iPadOS feasibility

- [ ] Evaluate Qt6 mobile interface requirements.
- [ ] Establish Apple mobile development and testing tools.
- [ ] Evaluate storage, microphone permissions and distribution requirements.
- [ ] Test communication and audio editing on physical devices.

## Phase 7 — Optional synchronization and backup

- [ ] Evaluate Syncthing for images, audio and configuration files.
- [ ] Define portable data layout and conflict handling.
- [ ] Evaluate Android and Apple synchronization alternatives.
- [ ] Implement backup, restore and device migration.

## Phase 8 — Optional remote services

Proceed only if local processing cannot meet an identified requirement or a remote feature provides meaningful benefits.

- [ ] Evaluate a PHP audio-processing API backed by SoX or FFmpeg.
- [ ] Evaluate Cloudflare security and hosting options.
- [ ] Establish privacy, authentication and file deletion requirements.
- [ ] Benchmark server capacity and estimate operational expenses.

## Related documentation

- [Architecture](Architecture.md)
- [Task list](TODO.md)
- [Audio editing and cross-platform research](Audio-Editing-and-Cross-Platform-Development.md)

## Planning notes

The phase order is proposed, not a release commitment. No deadlines or completion percentages have been assigned. Existing functionality must be reviewed before marking milestones complete.
