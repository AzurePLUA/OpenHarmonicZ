# Editing OpenHarmonic

Start with the [build instructions](README.md#how-do-i-get-it-running-in-fl-studio). Run `build.cmd` once before changing anything. It leaves your installed copy alone.

Open `build\tree.png` and `build\song.png` to see what the test host played. The same run writes three stereo files to `dist`.

* `OpenHarmonic.wav` plays one held note and lets it ring out.
* `OpenHarmonic-New-Instruments.wav` plays the 20 additions in catalog order for two seconds each.
* `OpenHarmonic-Songs.wav` plays all eight tunes in menu order at 120 BPM.

## Where to make a change

Inside `src`, start in `presets` to change what you can pick, `audio` to change what you hear, `ui` to change what you see, or `vst3` to change how the plugin talks to the DAW. The editor and synth share two files at the top level, `tree.h` and `parameters.h`.

### Sound and playing

* [Songs](src/presets/songs.h) holds the chord progressions. Each entry gives a chord relative to C, the highest pitch in semitones above the key and a duration in ticks. Keep that pitch in the chord. For example, `{C, 24, 4}` puts C two octaves up for four ticks. The preset turns each chord into twelve editable dots. Only the dots supply pitches during playback.
* [Scenes](src/presets/scenes.h) holds the chord progressions, pitch tables and starting knob values. Each row of the pitch table is a stage. Read down a column to follow one voice.
* [Instruments](src/presets/instruments.h) describes how each sound is made. [The catalog](src/presets/catalog.h) keeps the names, slot numbers and attack and decay settings together.
* [The pitch tree](src/tree.h) calculates the pitch between dots. The editor and synth share `path()` for trees and `motionAt()` for songs. Change it here once.
* [Voices](src/audio/voices.h) decides what happens when a key goes down or comes up. [The synth](src/audio/synth.cpp) renders the branches, mixes the voices and sends them through [the hall](src/audio/hall.h).

### Interface

* [Editor](src/ui/editor.cpp) handles clicks, dragging, menus and the window lifetime.
* [Painting](src/ui/painting.cpp) draws the header, tree, keyboard and knobs. [Drawing](src/ui/drawing.h) contains the brushes and the cached frame.
* [Editor layout](src/ui/editor.h) shares the knob order and pitch coordinates with the mouse code. If a dot looks right but you have to click beside it, start here.

### Talking to the host

* [Parameters](src/parameters.h) defines what the DAW can automate and how values appear on screen.
* [Plugin](src/vst3/plugin.cpp) handles the VST3 interfaces and project saves. [Processor](src/vst3/processor.cpp) reads automation, tempo and MIDI events before handing audio to the synth.
* [The sample builder](tools/makebank.cpp) runs during compilation. It generates every sample from the formulas in this repository. There are no instrument recordings to download.

## A small first edit

Want a softer marimba strike? Open [instruments.h](src/presets/instruments.h) and find `case Marimba:`. Try changing `partial(4, .145, 6, 6)` to `partial(4, .145, 2, 6)`. The third number controls how hard that partial speaks at the start of the note. Rebuild and listen around 36 seconds into the instrument comparison WAV.

If you change the tree, listen to a single held note and watch the keyboard. The dot under the playhead and the lit key should tell the same story.

### Things worth keeping intact

* A saved project remembers parameter numbers. The first 17 belong to controls. The next 96 belong to the first eight columns. Song mode adds 49 more columns of 12 dots each. [State handling](src/vst3/state.h) keeps the original trees at 456 bytes and carries older song edits into the corresponding part of the new timeline. Keep the existing IDs and VST3 class ID stable. A change to the saved layout needs a reader for old projects.
* The five original trees occupy every third scene slot. The two spaces between each pair hold songs. Menu order is separate from saved order.
* Instrument choices are saved as fractions. The original six sit at 0, 0.2, 0.4, 0.6, 0.8 and 1. Adding another slot changes the spacing. Check old selections before shipping a bigger bank.
* The audio callback has a deadline. Keep file access, memory allocation, locks and window calls out of it. A very quiet reverb tail still counts as audio.

## Check a build

[The test host](tests/host.cpp) runs as part of the build. It checks the compiled plugin, including saved settings, note timing, all 26 instruments and editor controls. [Playing tests](tests/playing.h) cover pitch destinations, overlapping notes, sustain and voice stealing.

Pass the binary path explicitly to include repaint timings and a check for leaked window handles.

```powershell
.\build\host.exe .\dist\OpenHarmonic.vst3
```

For a final check in a DAW, use a blank project. Move a dot, automate Growth, save and reopen. Check the instrument, the edited dot and the automation. The small host cannot tell you which file your DAW loaded.

Use four spaces for indentation. The repo includes EditorConfig and a ClangFormat configuration. Keep generated files in `build` and `dist`. The Steinberg C API and its [license](vendor/LICENSE.txt) live in `vendor`. Keep that notice with distributions.
