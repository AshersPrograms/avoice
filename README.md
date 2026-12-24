# A Voice

A Voice is a picture-to-sound communication board designed for autistic people. Select a picture tile to play its assigned sound, such as a recorded word or phrase.

## Use the board

- On first launch, try the bundled picture and voiceover tiles. If the bundled media directory is missing, the board starts with sample chimes.
- Open **Edit mode** to add tiles with your own pictures, sounds, and labels, or use **Import a directory** to bring in WAV and MP3 files.
- With FFmpeg installed and available on the system path, A Voice can extract embedded MP3 artwork into the active profile's `media/images` directory. Use **Embedded pictures** in Edit mode to browse the extracted artwork and **Extract embedded MP3 pictures** in Settings to scan existing buttons.
- Use **Layout and appearance** to adjust the grid, tile sizes, and text placement.
- Create separate profiles for different boards, or export a board as an `.avoice` package with optional pictures and sounds.

## Build and run

Install a C++17 compiler, CMake 3.16 or newer, and Qt 6.5 or newer with the Widgets and Multimedia development components. From the repository root, run:

```sh
cmake -S src/avoice -B build
cmake --build build --parallel
./build/avoice
```

Run the desktop board tests with:

```sh
(cd build && ctest --output-on-failure)
```

## Credits

A Voice and its predecessor projects were created and developed solely by Gregory Wienands (Ashersprograms.com).

- ChatGPT generated the bundled images.
- Gregory Wienands (Ashersprograms.com) created the bundled sounds.
- All bundled voiceovers are free and open source.

## License

The A Voice source code is licensed under the GNU Lesser General Public License,
version 2.1 or, at your option, any later version (`LGPL-2.1-or-later`).
See [LICENSE](LICENSE) for the full text of version 2.1.
