
# AVoice — Audio Editing and Cross-Platform Development

**Project:** AVoice  
**Developer:** AshersPrograms  
**Website:** https://ashersprograms.com/  
**Date:** December 14, 2026  
**Status:** Research and Development Planning

---

## Table of Contents

1. Original Development Questions
2. Project Objectives
3. Proposed Audio Editor
4. Qt6 Multimedia Capabilities
5. Local Audio Processing Using SoX
6. Cross-Platform Compatibility
7. macOS Application Development
8. Android Application Development
9. Alternative Audio Processing Libraries
10. Native PCM Audio Editing
11. Audio Quality and Storage Requirements
12. Server-Side Audio Processing
13. Cloudflare Integration
14. Server Bandwidth Requirements
15. Proposed Application Architecture
16. Privacy and Security
17. Development Roadmap
18. Conclusions and Recommendations
19. Development Resources

---

## 1. Original Development Questions


### Question 1 — Command-Line Audio Editing

I would like to explore the possibility of editing audio files directly from the Linux command line without requiring a graphical audio editor.

For example, given an existing MP3 or WAV file, I would like to remove the first 5 seconds and the last 4.76 seconds of the recording.

Is there a command-line application that can perform these operations with fractional-second precision? Ideally, the application should support both audio formats and be suitable for integration into a C++ application.

### Question 2 — AVoice Audio Editor and Server-Side Processing

As part of my ongoing development of AVoice, I have been investigating ways to incorporate a simple audio editor into the application.

Qt6 Multimedia provides functionality for recording, playback, pausing, stopping, and changing the playback position. However, it does not appear to provide a straightforward mechanism for editing and trimming audio files.

Rather than developing a complete audio editing engine, I would like to create a simplified graphical interface that gives the user the functionality of a basic audio editor.

The concept is to represent a recorded or imported audio file as a horizontal waveform with two thin, movable vertical markers. The left marker would determine the starting position, while the right marker would determine the ending position. Everything outside these markers would be removed when the user saves the recording.

One possible solution would be to perform the actual audio processing on a remote server. AVoice would upload the audio file along with the selected starting and ending positions. The server would process the recording and return the modified audio file to the application.

Since AVoice is primarily intended for spoken communication, professional-quality audio should not be necessary. I would expect most recordings to remain relatively small, preferably no larger than 3–4 MB. Reducing the recording quality to an appropriate level for spoken communication may further reduce storage and bandwidth requirements.

This raises several development questions:

- Would server-side audio processing be a practical solution?
- What recording format and quality would provide a reasonable balance between speech clarity and file size?
- How much server processing power and bandwidth would be required as the number of users increases?
- Could Cloudflare assist with security, traffic management, and server infrastructure?
- Could the entire upload, processing, and download operation be handled transparently within AVoice?
- Is there a simpler or more efficient alternative that would eliminate the need for a remote server?

My objective is to provide the user with a simple and intuitive audio editing experience while keeping the underlying implementation manageable, reliable, and cost-effective.

### Question 3 — Cross-Platform Compatibility

While SoX appears to provide an excellent solution for audio processing under Linux, one of my long-term objectives for AVoice is to support multiple operating systems, including Linux, Windows, macOS, and Android.

Before committing to a particular audio processing implementation, I would like to understand how well these technologies can be integrated across different platforms.

My primary questions are:

- Can SoX be compiled and incorporated into an Android application?
- Is SoX available for Windows and macOS?
- Are there alternative audio processing libraries that could provide consistent functionality across all supported operating systems?
- Could an audio processing library be incorporated directly into the C++ source code, eliminating the dependency on external executables?
- How well does Qt6 support native macOS application development?
- Can I continue using MX Linux as my primary development environment while maintaining a common source code repository for multiple operating systems?
- What additional development tools, hardware, and packaging requirements would be necessary to distribute AVoice on these platforms?

Ideally, I would like to maintain a single C++ and Qt6 codebase with minimal platform-specific modifications.

The goal is to establish a long-term architecture that allows AVoice to expand beyond Linux without requiring substantial redevelopment of its core functionality.

---

*These development questions have been refined from the original research discussions to improve clarity, organization, and technical precision while preserving the developer's original intentions.*


---

## 2. Project Objectives

AVoice is an assistive communication application designed to provide individuals with an alternative method of communicating through images, recorded speech, and prerecorded audio.

The application should provide a simple interface allowing parents, caregivers, educators, and users to create and customize communication buttons.

The proposed audio editing functionality should allow users to:

- Record audio using a microphone.
- Import existing audio files.
- Preview audio recordings.
- Display an audio waveform.
- Remove unwanted audio from the beginning.
- Remove unwanted audio from the end.
- Save the modified recording.
- Associate recordings with communication buttons.
- Synchronize recordings and configuration files between devices.

AVoice does not require a professional audio editing environment.

The objective is to provide a simple, accessible audio editor that requires little or no technical knowledge.

---

## 3. Proposed Audio Editor

The audio editor would display an audio recording as a horizontal waveform.

Two movable vertical markers would determine which portion of the recording should be retained.

```text
AVoice Audio Editor

File: recording.wav
Duration: 30.00 seconds

        Start Marker          End Marker
             |                     |
             V                     V
+------------|---------------------|------------+
| |||||||||| | ||||||||||||||||||| | |||||||||| |
+------------|---------------------|------------+
0s          5s                   25.24s       30s

|-- Remove --|------ Retain -------|-- Remove --|

Start removed:     5.00 seconds
End removed:       4.76 seconds
Final duration:   20.24 seconds

[ Play ] [ Stop ] [ Preview ] [ Save ] [ Cancel ]
```

### Proposed Interface Features

- Horizontal waveform display.
- Draggable starting marker.
- Draggable ending marker.
- Current playback position indicator.
- Numeric starting and ending positions.
- Original recording duration.
- Modified recording duration.
- Play and pause controls.
- Preview selected audio.
- Save and cancel controls.
- Optional undo and reset functionality.

### Non-Destructive Editing

The original audio file should remain unchanged until the user confirms the editing operation.

Moving the markers would only change the selected starting and ending positions.

The actual audio processing would occur when the user selects Save.

This approach simplifies the graphical interface and prevents accidental destruction of the original recording.

---

## 4. Qt6 Multimedia Capabilities

Qt6 Multimedia provides a substantial collection of multimedia functionality.

However, it is primarily designed for recording, decoding, and playing multimedia rather than providing a complete audio editing engine.

| Qt6 Class | Purpose |
|---|---|
| QMediaPlayer | Audio and video playback |
| QMediaRecorder | Audio and video recording |
| QAudioInput | Microphone input configuration |
| QAudioOutput | Audio output configuration |
| QAudioSource | Access to raw recorded audio |
| QAudioSink | Playback of raw audio samples |
| QAudioDecoder | Decode supported audio formats |
| QAudioBuffer | Access decoded audio samples |
| QMediaDevices | Discover available audio devices |
| QMediaCaptureSession | Manage recording devices |
| QPainter | Draw audio waveforms |
| QProcess | Execute external processing applications |
| QNetworkAccessManager | Communicate with remote servers |

Qt6 can provide the graphical interface and access to audio data.

The actual editing functionality can be implemented using:

1. An external command-line application.
2. An integrated audio processing library.
3. Native PCM sample manipulation.
4. A remote audio processing server.

Codec availability and multimedia functionality may vary between operating systems and Qt versions.

---

## 5. Local Audio Processing Using SoX

SoX stands for Sound eXchange.

It is an open-source command-line audio processing application capable of modifying and converting numerous audio formats.

### Installation on MX Linux and Debian

```bash
sudo apt install sox libsox-fmt-all
```

### Remove the First Five Seconds

```bash
sox input.mp3 output.mp3 trim 5
```

### Remove the Last 4.76 Seconds

```bash
sox input.mp3 output.mp3 trim 0 -4.76
```

### Remove Audio from Both Ends

```bash
sox input.mp3 output.mp3 trim 5 -4.76
```

The same operation can be performed on WAV files.

```bash
sox input.wav output.wav trim 5 -4.76
```

### Specify Absolute Starting and Ending Positions

```bash
sox input.wav output.wav trim 5 =25.24
```

This retains audio beginning at 5 seconds and ending at 25.24 seconds.

### Retrieve Audio Duration

```bash
soxi -D input.wav
```

Example output:

```text
30.000000
```

### Using BASH Variables

```bash
INPUT="recording.wav"
OUTPUT="recording-edited.wav"

START=5
END=4.76

sox "$INPUT" "$OUTPUT" trim "$START" "-$END"
```

### Integration with Qt6 and QProcess

Qt6 can execute SoX without displaying a terminal window.

```cpp
QProcess *audioProcess = new QProcess(this);

QStringList arguments;

arguments << inputFile
          << outputFile
          << "trim"
          << QString::number(startPosition, 'f', 3)
          << ("=" + QString::number(endPosition, 'f', 3));

audioProcess->start("/usr/bin/sox", arguments);
```

Production code should also handle process completion, error messages, exit codes, invalid selections, and temporary files.

### Debian Package Dependencies

```text
Depends: sox, libsox-fmt-all
```

### Advantages

- No internet connection required.
- No remote server required.
- Fast audio processing.
- Minimal development requirements.
- Established open-source software.
- Fractional-second editing precision.
- Supports numerous audio formats.
- Audio recordings remain on the local device.

### Disadvantages

- Requires an external executable.
- Packaging differs between operating systems.
- Android integration is more complicated.
- MP3 editing requires decoding and re-encoding.
- MP3 re-encoding may reduce audio quality.

---

## 6. Cross-Platform Compatibility

Qt6 provides a common development framework for multiple operating systems.

### SoX Compatibility

| Operating System | Availability | Integration Difficulty |
|---|---|---|
| Linux | Native executable and library | Easy |
| Windows | Native executable available | Easy |
| macOS | Native executable and library | Easy to moderate |
| Android | Can be ported or compiled | Difficult |
| iOS | Native library integration required | Difficult |

Although SoX can potentially be compiled for Android, Android does not provide the same executable environment as a traditional Linux desktop.

AVoice cannot assume that an Android device contains a system-wide SoX installation.

A native audio processing library would provide a more consistent solution.

### Qt6 Compatibility

| Component | Linux | Windows | macOS | Android | iOS |
|---|---|---|---|---|---|
| Qt Widgets | Yes | Yes | Yes | Yes | Yes |
| Qt Designer UI | Yes | Yes | Yes | Yes | Yes |
| Qt Quick / QML | Yes | Yes | Yes | Yes | Yes |
| QMediaPlayer | Yes | Yes | Yes | Yes | Yes |
| QMediaRecorder | Yes | Yes | Yes | Yes | Yes |
| QPainter | Yes | Yes | Yes | Yes | Yes |
| QNetworkAccessManager | Yes | Yes | Yes | Yes | Yes |
| QSettings | Yes | Yes | Yes | Yes | Yes |
| SQLite | Yes | Yes | Yes | Yes | Yes |
| CMake | Yes | Yes | Yes | Yes | Yes |

Platform-specific testing is necessary, particularly for multimedia codecs, permissions, storage, and touchscreen functionality.

---

## 7. macOS Application Development

macOS is an officially supported Qt6 development platform.

Qt6 supports both Intel-based Macs and Apple Silicon ARM64 systems, subject to the requirements of the selected Qt release.

Existing Qt6 C++ source code can generally be reused when developing macOS applications.

### Development Requirements

- Apple macOS development environment.
- Apple Xcode.
- Qt6 for macOS.
- Qt Creator or another compatible development environment.
- CMake.
- Access to a Mac for testing.

### Application Distribution

macOS applications are normally distributed as application bundles or disk images.

| Extension | Description |
|---|---|
| .app | macOS application bundle |
| .dmg | macOS disk image |
| .pkg | macOS installation package |

Qt provides a deployment utility named macdeployqt.

```bash
macdeployqt AVoice.app -dmg
```

This utility packages the required Qt libraries and plugins into the application bundle and can create a distributable disk image.

Third-party audio libraries may require additional packaging.

### Application Signing

Public macOS distribution may require additional steps involving:

- Apple Developer membership.
- Developer ID certificates.
- Application signing.
- Apple notarization.
- Application entitlements.
- Microphone permissions.

### Development Limitations

The primary obstacle is access to a macOS development environment.

MX Linux can remain the primary development platform, but macOS builds should be compiled and tested using the appropriate Apple development tools.

---

## 8. Android Application Development

Qt6 supports Android application development directly from Linux.

This means AVoice could be developed for Android using MX Linux without requiring a separate Windows or macOS computer.

### Development Requirements

- Qt6 for Android.
- Qt Creator.
- Android SDK.
- Android NDK.
- OpenJDK.
- Gradle.
- Android Debug Bridge (ADB).
- Android tablet or smartphone for testing.

The exact required versions depend on the selected Qt6 release.

### Application Distribution

| Extension | Description |
|---|---|
| .apk | Android application installation package |
| .aab | Android application bundle for store distribution |

### Android-Specific Considerations

- Microphone permissions.
- Application storage restrictions.
- Android Storage Access Framework.
- Importing and exporting audio files.
- Touchscreen-friendly controls.
- Screen orientation.
- Fullscreen operation.
- Different screen resolutions.
- Battery consumption.
- Audio playback interruptions.
- Application lifecycle management.

### Benefits for AVoice

Android tablets could provide an affordable dedicated communication device.

A tablet could operate entirely offline while allowing parents and caregivers to customize communication buttons and audio recordings.

---

## 9. Alternative Audio Processing Libraries

Instead of executing external applications, AVoice could incorporate an audio processing library directly into its C++ source code.

### Library Comparison

| Library | Linux | Windows | macOS | Android | License |
|---|---|---|---|---|---|
| libSoX | Yes | Yes | Yes | Port required | LGPL |
| FFmpeg | Yes | Yes | Yes | Yes | LGPL/GPL |
| libsndfile | Yes | Yes | Yes | Build required | LGPL |
| miniaudio | Yes | Yes | Yes | Yes | MIT-0/Public Domain |
| dr_wav | Yes | Yes | Yes | Yes | MIT-0/Public Domain |
| dr_mp3 | Yes | Yes | Yes | Yes | MIT-0/Public Domain |

Licensing requirements should be verified against the specific library version and build configuration.

### 9.1 miniaudio

Website:

https://miniaud.io/

Source code:

https://github.com/mackron/miniaudio

miniaudio is a lightweight audio library written in C that can be incorporated directly into a C++ application.

#### Features

- Cross-platform audio playback.
- Audio recording.
- WAV decoding.
- MP3 decoding.
- FLAC decoding.
- WAV encoding.
- Audio format conversion.
- Sample rate conversion.
- Channel conversion.
- Single-header distribution.
- Permissive licensing.

#### Advantages

- No external executable required.
- Suitable for mobile applications.
- Small integration footprint.
- Common implementation across operating systems.
- Compatible with C and C++ development.

#### Limitations

miniaudio does not provide native MP3 encoding.

However, AVoice could import MP3 recordings and save the edited recordings as WAV files.

This may be sufficient for the application's intended purpose.

### 9.2 dr_wav

Source code:

https://github.com/mackron/dr_libs

dr_wav is a lightweight single-header library designed for reading and writing WAV audio files.

It could be used to:

- Open WAV files.
- Read PCM audio samples.
- Extract selected audio samples.
- Create new WAV files.
- Generate valid WAV headers.

This is particularly interesting if AVoice standardizes its internal audio format to PCM WAV.

### 9.3 dr_mp3

Source code:

https://github.com/mackron/dr_libs

dr_mp3 provides lightweight MP3 decoding.

It could allow AVoice to import existing MP3 files and convert them into PCM samples for editing.

The edited recording could then be saved as WAV.

### 9.4 FFmpeg

Website:

https://ffmpeg.org/

FFmpeg provides extensive multimedia processing functionality.

#### Advantages

- Supports numerous audio and video formats.
- Audio decoding and encoding.
- Audio trimming.
- Audio filtering.
- Audio normalization.
- Audio format conversion.
- Cross-platform support.

#### Disadvantages

- Larger integration requirements.
- More complicated build process.
- More functionality than AVoice currently requires.
- Licensing depends on build configuration.
- Increased application packaging complexity.

FFmpeg may become useful if AVoice requires advanced multimedia processing in the future.

---

## 10. Native PCM Audio Editing

AVoice may not require a dedicated audio editing library for simple trimming operations.

Uncompressed PCM audio consists of numerical samples representing sound.

Editing the beginning and ending of a PCM recording involves selecting a range of audio samples and writing those samples into a new file.

### Conceptual Example

```text
Original PCM audio samples:

[A][B][C][D][E][F][G][H][I][J][K][L]

Remove beginning:
[A][B][C]

Retain:
[D][E][F][G][H][I]

Remove ending:
[J][K][L]

New PCM audio samples:

[D][E][F][G][H][I]
```

The new audio file must contain an appropriate WAV header describing the retained samples.

### Sample Position Calculation

For a recording using a sample rate of 24,000 Hz:

```cpp
const int sampleRate = 24000;

const double startTime = 5.0;
const double endTime   = 25.24;

const qint64 startSample =
    qRound64(startTime * sampleRate);

const qint64 endSample =
    qRound64(endTime * sampleRate);

const qint64 sampleCount =
    endSample - startSample;
```

### Calculated Results

| Property | Value |
|---|---|
| Sample rate | 24,000 Hz |
| Starting position | 5.00 seconds |
| Ending position | 25.24 seconds |
| Starting sample frame | 120,000 |
| Ending sample frame | 605,760 |
| Retained sample frames | 485,760 |
| Final duration | 20.24 seconds |

For mono audio, each sample frame contains one sample.

For stereo audio, each sample frame contains two samples.

### Proposed Processing Procedure

1. Open the original audio file.
2. Decode the audio into PCM samples.
3. Determine the sample rate and channel count.
4. Determine the starting sample frame.
5. Determine the ending sample frame.
6. Validate the selected range.
7. Copy the selected sample frames.
8. Create a new WAV file.
9. Write the appropriate WAV header.
10. Save the selected audio samples.
11. Verify the output file.
12. Return the result to AVoice.

### Waveform Generation

The decoded PCM samples could also be used to generate the graphical waveform.

Qt6 QPainter could draw the waveform inside a custom QWidget.

For performance, the waveform should be generated using groups of samples rather than drawing every individual audio sample.

Each horizontal pixel could represent the minimum and maximum amplitude of a group of samples.

### Additional Considerations

- WAV files do not always have a fixed 44-byte header.
- Different WAV files may contain additional metadata chunks.
- PCM data must remain aligned to complete sample frames.
- Imported files may use different sample formats.
- Audio decoding errors must be handled.
- A short fade at the cut points could prevent audible clicking.

Using dr_wav or miniaudio would simplify many of these operations.

---

## 11. Audio Quality and Storage Requirements

AVoice is intended primarily for spoken communication rather than professional music production.

High-quality stereo audio is generally unnecessary for short spoken phrases.

### Proposed Default Recording Configuration

| Setting | Recommended Value |
|---|---|
| Audio format | PCM WAV |
| Sample rate | 24,000 Hz |
| Channels | Mono |
| Bit depth | 16-bit |
| Optional MP3 bitrate | 64 kbps |
| Maximum recording duration | Configurable |
| Audio purpose | Clear spoken communication |

These are proposed defaults and should be evaluated through listening tests.

### Estimated Audio File Sizes

| Format | 5 Seconds | 30 Seconds | 60 Seconds |
|---|---:|---:|---:|
| WAV 44.1 kHz, 16-bit stereo | 882 KB | 2.65 MB | 5.29 MB |
| WAV 24 kHz, 16-bit mono | 240 KB | 1.44 MB | 2.88 MB |
| WAV 16 kHz, 16-bit mono | 160 KB | 960 KB | 1.92 MB |
| MP3 128 kbps | 80 KB | 480 KB | 960 KB |
| MP3 64 kbps | 40 KB | 240 KB | 480 KB |
| MP3 32 kbps | 20 KB | 120 KB | 240 KB |

File sizes are approximate and exclude minor file headers and metadata.

### WAV File Size Calculation

```text
File Size =
    Sample Rate
    x Number of Channels
    x Bytes Per Sample
    x Duration
```

Example:

```text
24,000 samples per second
x 1 channel
x 2 bytes per sample
x 30 seconds

= 1,440,000 bytes
= 1.44 MB
```

### Typical AVoice Recordings

- Yes.
- No.
- I'm hungry.
- I'm thirsty.
- I need help.
- I love you.
- I want to go outside.
- I need to use the bathroom.

Most recordings would likely be only a few seconds long.

A five-second recording using 24 kHz mono PCM WAV would require approximately 240 KB.

One thousand recordings of this size would require approximately 240 MB of storage.

This makes uncompressed WAV a practical option for AVoice.

---

## 12. Server-Side Audio Processing

An alternative architecture would allow AVoice to upload audio recordings to a remote processing server.

The server would perform the audio editing and return the completed recording.

### Proposed Server Architecture

```text
+-------------------------------+
| AVoice Desktop or Mobile App  |
|                               |
| Record / Import / Select      |
+---------------+---------------+
                |
                | HTTPS Upload
                | Audio File
                | Start Position
                | End Position
                V
+-------------------------------+
| Cloudflare                    |
|                               |
| Security / Traffic Management |
+---------------+---------------+
                |
                V
+-------------------------------+
| Apache Web Server             |
| PHP API                       |
| Authentication                |
+---------------+---------------+
                |
                V
+-------------------------------+
| Audio Processing Engine       |
| SoX or FFmpeg                 |
+---------------+---------------+
                |
                | HTTPS Download
                V
+-------------------------------+
| AVoice                       |
| Save Modified Recording      |
+-------------------------------+
```

### Proposed Server Technologies

| Component | Technology |
|---|---|
| Operating system | MX Linux or Debian |
| Web server | Apache |
| Server programming | PHP |
| Database | MariaDB |
| Audio processing | SoX or FFmpeg |
| Network protocol | HTTPS |
| API data format | JSON |
| File upload | Multipart form data |
| Security proxy | Cloudflare |
| Client networking | QNetworkAccessManager |

### Example API Request

```text
POST /api/v1/audio/trim
```

Example request parameters:

```json
{
    "start": 5.0,
    "end": 25.24,
    "output_format": "wav"
}
```

The audio file would be included as a separate multipart upload field.

### Server Processing Procedure

1. Receive the authenticated request.
2. Validate the uploaded file.
3. Validate the audio format.
4. Validate the file size and duration.
5. Validate the starting and ending positions.
6. Create a temporary processing directory.
7. Execute the audio processing operation.
8. Verify the generated audio file.
9. Return the processed audio file.
10. Delete temporary files.
11. Record non-sensitive operational statistics.

### Advantages

- Common processing engine for all platforms.
- Centralized software updates.
- Consistent audio processing results.
- Reduced client-side processing requirements.
- Additional audio processing features could be introduced centrally.

### Disadvantages

- Requires internet access.
- Requires server hosting.
- Requires server maintenance.
- Requires authentication and security.
- Introduces upload and download delays.
- Creates ongoing operational expenses.
- Introduces privacy concerns.
- Server availability becomes a dependency.

---

## 13. Cloudflare Integration

Cloudflare could be used as an intermediary between AVoice and the remote processing server.

### Potential Cloudflare Benefits

- DNS management.
- HTTPS support.
- DDoS protection.
- Web application firewall capabilities.
- Request rate limiting.
- Traffic monitoring.
- Origin server protection.
- Cloudflare Tunnel.
- Optional object storage.

Availability and limitations depend on the selected Cloudflare service and subscription.

### Cloudflare Limitations

A standard Cloudflare reverse proxy does not execute native Linux applications such as SoX.

The actual audio processing would still need to occur on:

- A dedicated Linux server.
- A virtual private server (VPS).
- A container-based processing service.
- Another compatible computing environment.

Cloudflare Workers provide a different execution environment and should not be assumed to support arbitrary native Linux executables.

A WebAssembly-based audio processor could potentially be investigated separately.

### Potential Hosting Architecture

```text
AVoice
   |
   V
Cloudflare
   |
   V
Linux VPS
   |
   +-- Apache
   +-- PHP API
   +-- MariaDB
   +-- SoX
   +-- FFmpeg
   +-- Temporary Storage
```

Cloudflare would primarily provide networking and security services rather than perform the audio processing itself.

---

## 14. Server Bandwidth Requirements

The bandwidth required by AVoice would depend on:

- Number of active users.
- Number of audio editing requests.
- Average uploaded file size.
- Average downloaded file size.
- Simultaneous requests.
- Failed requests and retries.

### Bandwidth Calculation

```text
Monthly Bandwidth =
    Monthly Active Users
    x Monthly Edits Per User
    x (Average Upload Size + Average Download Size)
```

### Estimated Monthly Bandwidth

Assumptions:

- Five audio edits per user per month.
- Average uploaded file size of 1 MB.
- Average downloaded file size of 1 MB.

| Active Users | Monthly Requests | Monthly Bandwidth |
|---:|---:|---:|
| 100 | 500 | 1 GB |
| 500 | 2,500 | 5 GB |
| 1,000 | 5,000 | 10 GB |
| 5,000 | 25,000 | 50 GB |
| 10,000 | 50,000 | 100 GB |
| 50,000 | 250,000 | 500 GB |
| 100,000 | 500,000 | 1 TB |

### Larger Audio File Scenario

Assumptions:

- Five audio edits per user per month.
- Average uploaded file size of 4 MB.
- Average downloaded file size of 4 MB.

| Active Users | Monthly Requests | Monthly Bandwidth |
|---:|---:|---:|
| 100 | 500 | 4 GB |
| 1,000 | 5,000 | 40 GB |
| 5,000 | 25,000 | 200 GB |
| 10,000 | 50,000 | 400 GB |
| 100,000 | 500,000 | 4 TB |

These estimates are conservative because trimmed audio files would normally be smaller than the original uploaded files when using equivalent encoding settings.

Protocol overhead and retries are not included.

### Server Processing Requirements

Bandwidth is not the only consideration.

The server must also handle:

- CPU utilization.
- Memory utilization.
- Temporary disk storage.
- Concurrent audio processing requests.
- Authentication requests.
- Network connection limits.
- Malformed or malicious uploads.
- Request timeouts.
- Processing failures.

A small VPS may be sufficient during the early stages of AVoice development.

However, actual server capacity must be determined through benchmarking and load testing.

No specific hosting provider or hosting plan has been selected.

---

## 15. Proposed Application Architecture

The preferred architecture would separate the graphical interface from the audio processing implementation.

### Proposed Project Structure

```text
AVoice/
|
+-- CMakeLists.txt
+-- README.md
+-- LICENSE
|
+-- src/
|   |
|   +-- main.cpp
|   +-- mainwindow.cpp
|   +-- mainwindow.h
|   +-- mainwindow.ui
|   |
|   +-- audio/
|   |   |
|   |   +-- audioeditor.cpp
|   |   +-- audioeditor.h
|   |   +-- audioeditor.ui
|   |   +-- audiorecorder.cpp
|   |   +-- audiorecorder.h
|   |   +-- audioplayer.cpp
|   |   +-- audioplayer.h
|   |   +-- audioconverter.cpp
|   |   +-- audioconverter.h
|   |   +-- audioprocessor.cpp
|   |   +-- audioprocessor.h
|   |   +-- waveformwidget.cpp
|   |   +-- waveformwidget.h
|   |
|   +-- network/
|   |   |
|   |   +-- audioapi.cpp
|   |   +-- audioapi.h
|   |
|   +-- configuration/
|       |
|       +-- settings.cpp
|       +-- settings.h
|
+-- third_party/
|   |
|   +-- miniaudio/
|   +-- dr_libs/
|
+-- resources/
|   |
|   +-- images/
|   +-- sounds/
|   +-- resources.qrc
|
+-- translations/
|
+-- packaging/
    |
    +-- debian/
    +-- windows/
    +-- macos/
    +-- android/
```

This is a conceptual directory structure and is not intended to replace the existing AVoice repository without further review.

### Proposed Software Components

| Component | Technology |
|---|---|
| Graphical interface | Qt6 Widgets |
| Audio editor | Custom Qt6 dialog |
| Waveform display | QWidget and QPainter |
| Audio recording | Qt6 Multimedia |
| Audio playback | QMediaPlayer |
| Audio decoding | QAudioDecoder or miniaudio |
| WAV file processing | dr_wav or miniaudio |
| MP3 decoding | dr_mp3 or miniaudio |
| Audio trimming | Native PCM manipulation |
| Configuration | QSettings or existing configuration system |
| Synchronization | Optional Syncthing integration |
| Remote processing | Optional PHP API |
| Network communication | QNetworkAccessManager |
| Build system | CMake |

### Abstract Audio Processing Architecture

```text
+--------------------------------+
| AVoice Audio Editor            |
|                                |
| Common Qt6 Graphical Interface |
+----------------+---------------+
                 |
                 V
+--------------------------------+
| Audio Processing Interface     |
+----------------+---------------+
                 |
       +---------+---------+
       |         |         |
       V         V         V
+----------+ +-------+ +--------+
| Native   | | SoX   | | Remote |
| PCM      | |       | | API    |
| Library  | |       | |        |
+----------+ +-------+ +--------+
```

The graphical interface would not need to know how the audio processing operation is performed.

This would allow different processing implementations to be introduced without redesigning the editor.

### Reusable Audio Editor

The AVoice audio editor could eventually become a reusable Qt6 component.

Potential applications include:

- AVoice.
- ASoundboard.
- Audio recording applications.
- Sound effect management applications.
- Other AshersPrograms multimedia applications.

---

## 16. Privacy and Security

AVoice is intended to support individuals who may depend on assistive communication technology.

Privacy, reliability, and accessibility should be important design considerations.

### Local Processing Benefits

- Recordings remain on the user's device.
- No remote storage of personal recordings.
- No mandatory user account.
- No internet connection required.
- No remote processing delays.
- No dependency on server availability.
- Reduced privacy and security risks.

### Remote Processing Requirements

If remote audio processing is introduced, the server should implement:

- HTTPS encryption.
- Secure authentication.
- Upload size restrictions.
- Audio duration restrictions.
- Audio format validation.
- Processing time limits.
- Request rate limiting.
- Temporary file isolation.
- Automatic temporary file deletion.
- Protection against command injection.
- Restricted server process permissions.
- Resource usage limits.
- Appropriate privacy policies.
- Explicit consent where required.

Audio recordings could contain children's voices or other sensitive personal information.

The server should avoid retaining recordings unless retention is explicitly requested and necessary.

Applicable child privacy and data protection requirements should be evaluated before introducing remote processing.

### Offline Functionality

AVoice's primary communication functionality should always remain available offline.

A user should not lose the ability to communicate because:

- Internet access is unavailable.
- A remote server is offline.
- A hosting subscription has expired.
- Authentication services are unavailable.
- A network connection is unreliable.

Remote services should enhance AVoice rather than become a requirement for its primary communication functionality.

---

## 17. Development Roadmap

### Phase 1 — Linux Audio Editing Prototype

- [ ] Create the AudioEditor dialog.
- [ ] Implement audio file import.
- [ ] Implement audio playback.
- [ ] Display recording duration.
- [ ] Implement starting and ending markers.
- [ ] Implement numeric position controls.
- [ ] Implement SoX processing using QProcess.
- [ ] Implement audio preview.
- [ ] Implement save and cancel functionality.
- [ ] Test WAV and MP3 files.
- [ ] Handle processing errors.

### Phase 2 — Native Cross-Platform Audio Processing

- [ ] Evaluate miniaudio.
- [ ] Evaluate dr_wav.
- [ ] Evaluate dr_mp3.
- [ ] Evaluate QAudioDecoder.
- [ ] Implement PCM sample extraction.
- [ ] Implement WAV file generation.
- [ ] Implement waveform generation.
- [ ] Implement native audio trimming.
- [ ] Compare native processing against SoX.
- [ ] Remove mandatory external executable dependencies.
- [ ] Review third-party licensing requirements.

### Phase 3 — Android Development

- [ ] Install Qt6 Android development tools.
- [ ] Configure Android SDK and NDK.
- [ ] Configure Qt Creator Android kits.
- [ ] Compile AVoice for Android.
- [ ] Test audio playback.
- [ ] Test microphone recording.
- [ ] Test native audio editing.
- [ ] Implement Android storage integration.
- [ ] Implement touchscreen-friendly controls.
- [ ] Test on an Android tablet.
- [ ] Verify offline functionality.

### Phase 4 — Windows Development

- [ ] Configure Windows development environment.
- [ ] Compile AVoice for Windows.
- [ ] Test audio recording and playback.
- [ ] Test native audio editing.
- [ ] Create Windows application package.
- [ ] Test application installation.

### Phase 5 — macOS Development

- [ ] Obtain access to a macOS development environment.
- [ ] Install Xcode.
- [ ] Install Qt6 for macOS.
- [ ] Compile AVoice for macOS.
- [ ] Test audio recording and playback.
- [ ] Test native audio editing.
- [ ] Create macOS application bundle.
- [ ] Create DMG distribution package.
- [ ] Evaluate application signing and notarization.

### Phase 6 — iOS and iPadOS Development

- [ ] Configure Apple mobile development tools.
- [ ] Evaluate Qt6 mobile interface requirements.
- [ ] Implement microphone permissions.
- [ ] Implement application storage management.
- [ ] Test on an iPad.
- [ ] Evaluate App Store distribution requirements.

### Phase 7 — Optional Remote Services

- [ ] Determine whether remote audio processing is necessary.
- [ ] Design PHP REST API.
- [ ] Implement secure authentication.
- [ ] Implement audio upload validation.
- [ ] Implement server-side SoX processing.
- [ ] Implement temporary file management.
- [ ] Evaluate Cloudflare integration.
- [ ] Perform server load testing.
- [ ] Estimate operational expenses.
- [ ] Evaluate privacy requirements.

### Phase 8 — Optional Device Synchronization

- [ ] Evaluate Syncthing integration.
- [ ] Synchronize image files.
- [ ] Synchronize audio recordings.
- [ ] Synchronize configuration files.
- [ ] Handle synchronization conflicts.
- [ ] Evaluate Android synchronization options.
- [ ] Evaluate synchronization options for Apple devices.
- [ ] Implement backup and restore functionality.

---

## 18. Conclusions and Recommendations

AVoice does not require a professional audio editing engine.

Its primary audio editing requirements are:

1. Record audio.
2. Import audio.
3. Display an audio waveform.
4. Select starting and ending positions.
5. Preview the selected audio.
6. Save the selected audio.
7. Associate the recording with a communication button.

SoX provides an excellent initial solution for Linux development.

However, relying on external executables introduces additional complications when developing Android and iOS applications.

### Recommended Long-Term Solution

Develop a common cross-platform audio processing implementation using:

- Qt6 Multimedia.
- Native PCM audio manipulation.
- miniaudio.
- dr_wav.
- dr_mp3.

Standardize AVoice's internal audio format to 16-bit mono PCM WAV, initially targeting a sample rate of 24,000 Hz.

Allow users to import supported audio formats and convert them into the internal audio format.

### Recommended Platform Development Order

1. Linux desktop.
2. Android tablets.
3. Windows desktop.
4. macOS.
5. iPadOS and iOS.

Android tablets represent a particularly interesting opportunity because they could provide affordable dedicated communication devices.

### Recommended Distribution Formats

| Operating System | Distribution Format |
|---|---|
| MX Linux / Debian | .deb |
| Other Linux distributions | AppImage or native packages |
| Windows | .exe or .msi |
| macOS | .app or .dmg |
| Android | .apk or .aab |
| iOS / iPadOS | .ipa through supported Apple distribution |

### Final Architectural Objective

```text
One Common Source Code Repository

                AVoice
                   |
             C++ and Qt6
                   |
        Native Audio Processing
                   |
   +-------+-------+-------+-------+
   |       |       |       |       |
 Linux  Windows  macOS  Android   iOS
```

The preferred long-term architecture would provide:

- One common source code repository.
- Multiple supported operating systems.
- Local audio processing.
- No mandatory remote server.
- No recurring audio processing expenses.
- Offline communication functionality.
- Improved user privacy.
- Reusable audio editing components.
- Optional synchronization.
- Optional remote services.

### Research Status and Limitations

This report represents a proposed development architecture.

The recommended audio libraries have not yet been compiled or tested against the existing AVoice source code.

The proposed recording quality, directory structure, library selection, development order, and server architecture are recommendations rather than finalized project requirements.

Actual cross-platform compatibility must be verified through compilation and testing.

Server capacity, hosting expenses, Cloudflare service limitations, and mobile distribution requirements must be evaluated before deployment.

---

## 19. Development Resources

### Qt6 Documentation

- Qt6 Documentation  
  https://doc.qt.io/qt-6/

- Qt6 Supported Platforms  
  https://doc.qt.io/qt-6/supported-platforms.html

- Qt6 Multimedia  
  https://doc.qt.io/qt-6/qtmultimedia-index.html

- Qt6 Android Development  
  https://doc.qt.io/qt-6/android.html

- Qt6 macOS Development  
  https://doc.qt.io/qt-6/macos.html

- Qt6 Windows Development  
  https://doc.qt.io/qt-6/windows.html

- Qt6 iOS Development  
  https://doc.qt.io/qt-6/ios.html

- Qt6 macOS Deployment  
  https://doc.qt.io/qt-6/macos-deployment.html

- QProcess  
  https://doc.qt.io/qt-6/qprocess.html

- QMediaPlayer  
  https://doc.qt.io/qt-6/qmediaplayer.html

- QMediaRecorder  
  https://doc.qt.io/qt-6/qmediarecorder.html

- QAudioDecoder  
  https://doc.qt.io/qt-6/qaudiodecoder.html

- QAudioBuffer  
  https://doc.qt.io/qt-6/qaudiobuffer.html

- QAudioSource  
  https://doc.qt.io/qt-6/qaudiosource.html

- QPainter  
  https://doc.qt.io/qt-6/qpainter.html

- QNetworkAccessManager  
  https://doc.qt.io/qt-6/qnetworkaccessmanager.html

### Audio Processing Libraries

- SoX  
  https://sox.sourceforge.net/

- miniaudio  
  https://miniaud.io/

- miniaudio Source Code  
  https://github.com/mackron/miniaudio

- dr_libs — dr_wav, dr_mp3, dr_flac  
  https://github.com/mackron/dr_libs

- FFmpeg  
  https://ffmpeg.org/

- FFmpeg Documentation  
  https://ffmpeg.org/documentation.html

- libsndfile  
  https://libsndfile.github.io/libsndfile/

### Server Technologies

- Apache HTTP Server  
  https://httpd.apache.org/

- PHP Documentation  
  https://www.php.net/docs.php

- MariaDB Documentation  
  https://mariadb.com/docs/

- Cloudflare Documentation  
  https://developers.cloudflare.com/

- Cloudflare Workers  
  https://developers.cloudflare.com/workers/

- Cloudflare Tunnel  
  https://developers.cloudflare.com/cloudflare-one/

### Mobile Development

- Android Developers  
  https://developer.android.com/

- Android NDK  
  https://developer.android.com/ndk

- Apple Developer  
  https://developer.apple.com/

- Apple Xcode  
  https://developer.apple.com/xcode/

### Synchronization

- Syncthing  
  https://syncthing.net/

- Syncthing Documentation  
  https://docs.syncthing.net/

### Linux Development

- MX Linux  
  https://mxlinux.org/

- Debian  
  https://www.debian.org/

- CMake  
  https://cmake.org/

---

## Document Information

**Project:** AVoice  
**Organization:** AshersPrograms  
**Website:** https://ashersprograms.com/  
**Document Type:** Technical Research and Development Planning  
**Document Version:** 1.0  
**Created:** December 14, 2026  
**Status:** Proposed Architecture — Subject to Testing and Revision
