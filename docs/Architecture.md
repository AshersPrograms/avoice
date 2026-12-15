# AVoice — Application Architecture

**Project:** AVoice  
**Organization:** AshersPrograms  
**Last updated:** December 14, 2026  
**Status:** Proposed architecture; implementation review pending

## 1. Purpose and scope

AVoice is an image- and audio-based augmentative and alternative communication (AAC) application. Users select communication buttons to play associated spoken phrases. Caregivers and users should be able to customize those buttons and create recordings without needing professional audio-editing software.

## 2. Architectural principles

- Offline-first communication.
- Separation of user interface, application data and audio processing.
- Common C++ and Qt6 implementation across supported platforms.
- Local storage and processing by default.
- Optional synchronization and remote services.
- Accessible controls and predictable playback behavior.

## 3. Logical component architecture

```text
                     AVoice UI
                         |
         +---------------+---------------+
         |               |               |
 Communication       Audio Editor    Configuration
    Buttons              |               |
         |       +-------+-------+       |
         |       |       |       |       |
     Playback  Record  Decode   Trim    Data Store
         |       |       |       |       |
         +-------+-------+-------+-------+
                         |
                  Local user data
                         |
              Optional synchronization
```

These are logical components, not assertions about existing source filenames or classes.

## 4. Proposed technologies

| Component | Technology | Status |
|---|---|---|
| Application language | C++ | Existing project direction |
| Framework | Qt6 | Existing project direction |
| Desktop interface | Qt Widgets | Proposed implementation direction |
| Build system | CMake | Existing project direction |
| Playback | QMediaPlayer / QAudioOutput | Candidate |
| Recording | QMediaRecorder or QAudioSource | Candidate |
| Decoding | QAudioDecoder or miniaudio | Under evaluation |
| Waveform | Custom QWidget and QPainter | Proposed |
| Linux trimming prototype | SoX and QProcess | Proposed |
| Portable trimming | PCM sample manipulation | Proposed |
| WAV support | dr_wav or miniaudio | Under evaluation |
| MP3 import | dr_mp3 or miniaudio | Under evaluation |
| Synchronization | Syncthing or platform alternatives | Optional research |
| Remote processing | PHP API and SoX/FFmpeg | Optional research |

## 5. Communication interface

The primary communication interface should present recognizable images and associated audio. Playback should not require opening the editor or connecting to a server. Editing and configuration controls should be distinguishable from ordinary communication controls to reduce accidental changes.

## 6. Audio editor

The proposed editor displays a waveform, two draggable trim markers and playback controls. The left marker identifies the first retained audio position; the right marker identifies the end of the retained audio.

```text
0s          5s                 25.24s        30s
|-----------|====================|------------|
  Discard           Retain           Discard
```

Internally, use absolute start and end positions and validate `0 <= start < end <= duration`. Define the end as exclusive when converting positions into PCM sample frames. Keep selection state separate from the original recording. Preview the selection and save to a temporary output before committing changes.

## 7. Audio-processing backend

```text
Audio Editor
     |
Audio Processing Interface
     |
     +-- SoX backend (Linux prototype)
     +-- Native PCM backend (preferred portable candidate)
     +-- Remote API backend (optional, if justified)
```

The processing interface should expose operations for decoding, trimming, exporting and reporting errors. The GUI should not depend on a specific backend implementation.

### Linux prototype

```bash
sox input.wav output.wav trim 5 =25.24
```

Use QProcess with separate arguments, asynchronous completion handling and verified output. Do not construct shell command strings from user input.

### Native processing

Decode the recording into PCM samples, determine the sample-frame range, copy complete frames and write a valid WAV file. Use a tested WAV reader/writer rather than assuming all WAV headers are 44 bytes. Generate waveform peaks from groups of decoded samples.

### Proposed recording defaults

| Property | Value |
|---|---|
| Container | WAV |
| Encoding | PCM, signed 16-bit |
| Sample rate | 24,000 Hz |
| Channels | Mono |
| Storage rate | Approximately 48 KB/s |

These defaults require listening tests and device compatibility checks. MP3 import is desirable; MP3 export is optional and requires an appropriate encoder. miniaudio and dr_mp3 do not themselves provide MP3 encoding.

## 8. User data and storage

Keep user-created data separate from installed application resources. Use platform-appropriate writable directories, potentially through QStandardPaths.

Conceptual portable data layout:

```text
AVoice-data/
├── images/
├── sounds/
└── configuration/
```

The exact configuration format and directory layout must be reconciled with the existing project. Prefer portable relative asset references. Use atomic writes where practical, validate imported data and avoid overwriting original recordings before successful export.

## 9. Synchronization and backup

Synchronization should be optional and independent of playback. Evaluate Syncthing for supported platforms and alternatives for mobile platforms where integration is limited. Define conflict handling, stable asset identifiers and deletion behavior before enabling automatic synchronization. Synchronization is not a substitute for versioned backups.

## 10. Platform strategy

| Platform | Proposed distribution | Build/test requirements |
|---|---|---|
| MX Linux / Debian | DEB | Linux development environment |
| Android | APK / AAB | Qt Android kits, SDK, NDK, physical device |
| Windows | EXE / installer | Compatible Windows toolchain and testing |
| macOS | APP / DMG | macOS, Xcode and signing evaluation |
| iOS / iPadOS | Apple-supported distribution | macOS, Xcode and physical devices |

Keep platform-specific permissions, file access and deployment code isolated where practical. Qt support does not guarantee identical multimedia behavior on every platform.

## 11. Optional server architecture

```text
AVoice -- HTTPS --> Cloudflare --> Apache/PHP API
                                      |
                                  SoX/FFmpeg
                                      |
                              Temporary output
```

Cloudflare would provide networking and security services; a compatible backend would execute native audio processing. A remote service is not a requirement for core communication or the preferred local editor.

If implemented, validate uploads and time ranges, restrict resource usage, isolate temporary files, avoid shell injection, delete recordings promptly and evaluate applicable privacy obligations before deployment.

## 12. Decisions and open questions

| Decision | Current position |
|---|---|
| Offline communication | Design principle |
| Local audio processing | Preferred |
| SoX | Linux prototype candidate |
| Native library | Not selected |
| Internal WAV format | Proposed, not finalized |
| Configuration schema | Review existing implementation |
| Synchronization provider | Not selected |
| Remote processing | Optional; need not established |
| Mobile UI approach | Requires physical-device testing |

## 13. References

- [Qt6 Multimedia](https://doc.qt.io/qt-6/qtmultimedia-index.html)
- [QAudioDecoder](https://doc.qt.io/qt-6/qaudiodecoder.html)
- [QProcess](https://doc.qt.io/qt-6/qprocess.html)
- [QStandardPaths](https://doc.qt.io/qt-6/qstandardpaths.html)
- [SoX](https://sox.sourceforge.net/)
- [miniaudio](https://miniaud.io/)
- [dr_libs](https://github.com/mackron/dr_libs)
- [Syncthing](https://docs.syncthing.net/)
- [Cloudflare](https://developers.cloudflare.com/)

## Related documentation

- [Development roadmap](Development-Roadmap.md)
- [Task list](TODO.md)
- [Audio editing and cross-platform research](Audio-Editing-and-Cross-Platform-Development.md)
