# Porting OpenHarmonic to macOS

This branch carries the macOS port. main stays the Windows build and stays untouched. The promise is simple: the Mac build ships the same instrument, the same look and the same behavior. Nothing may drift.

## The parity rules

These hold on every platform, with no exceptions:

* The editor window is 1060 by 696 pixels, same layout, same colors and same type. The type is Segoe UI today and the background is the dark value in drawing.h. Segoe UI does not exist on macOS, so the port bundles a font or fails the pixel check.
* Twelve voices, six scenes, 26 instruments, same names and same order.
* The same playback modes: Once, Loop, Cycle and Wheel, with Length in beats, Glide, Legato, Poly up to eight trees, Follow and Full tree.
* The same MIDI: mod wheel on CC1 for Growth, sustain on CC64, pitch bend over two semitones either way.
* The same parameter numbers and the same saved state. The first 17 numbers are controls and the next 96 are the dots. The VST3 class ID never changes.
* The same samples. makebank bakes them from the formulas, so every platform bakes the same bytes. The build compares against the Windows reference and stops on any difference.
* The same speed. The Windows build renders one second of audio with eight trees at 96 kHz in a fraction of a millisecond and repaints in about 0.045 ms per frame. The port matches or beats it.

## What is already portable

The synth, the voice logic, the pitch tree, the presets and the catalog are plain C++ with no platform code. makebank is close, it only needs its safe file open call swapped. The Steinberg VST3 API in vendor supports macOS.

## What has to be rebuilt

* The editor. painting.cpp and drawing.h draw with GDI and GDI plus. The port draws through the VST3 SDK plugview interfaces, then matches the Windows frame pixel for pixel.
* The module. macOS loads a vst3 bundle, a folder with Info.plist and a MacOS subfolder. The baked sample bytes move from a Windows resource into the bundle Resources folder or a linker embedded section.
* The build. build.cmd is a Visual Studio batch script. CMake replaces it here, and the binary should cover arm64 and x86_64.
* Signing and notarization. Unsigned builds upset Gatekeeper, so the bundle gets signed with a Developer ID and notarized before anyone downloads it.
* The installer and the test host. Both are Windows tools. The port needs a package or a copy step into the user VST3 folder, and the smoke host needs a headless mode.

## Phases

1. Build the core with CMake: makebank, then the synth as a static library. Bake the samples and compare the bytes against the Windows reference. Stop here if they differ.
2. Run the playing tests headless: pitch destinations, overlapping notes, sustain and voice stealing. Same results as the Windows host.
3. Port the editor through the plugview drawing interfaces. Compare screenshots against docs/CathedralBloom.png and build/tree.png until they match.
4. Package the bundle, sign it and notarize it, then install into the user VST3 folder for a test pass.
5. Run the performance pass and the full smoke host, then cut the release.

## Risks

* Type metrics. Even a bundled font can measure differently under Core Text. Check the window at 100 and 200 percent scaling early.
* Float behavior. Different compilers round differently. The sample checksum gate in phase 1 catches it before any sound ships.
* Notarization needs an Apple developer account and time. Start it before the editor is done, not after.
* Universal binary doubles the build and test surface. Test both slices.

## Verifying a build

The look is checked against the committed screenshots, the sound against the reference samples, the behavior against the playing tests and the speed against the host timings. A build that fails any of those is not done.