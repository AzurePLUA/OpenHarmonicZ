# OpenHarmonic

Hold one key. You start with twelve voices on the same note. Over the next eight stages they spread into chords, cross paths and sometimes land right back on top of each other.

The lines on screen are the pitches the synth plays. Drag a dot and you change where that voice goes. Play a different key and the whole thing moves with you.

OpenHarmonic is a VST3 instrument for Windows x64. It comes with five harmonic trees, eight song presets and 26 sounds.

## Try this first

1. Open **Cathedral Bloom** and hold a low note. You can also press **Hold to audition**.
2. Switch **Once** to **Wheel**. Move the mod wheel slowly, or drag the thin bar below the keyboard. Stop somewhere between two chords.
3. In **Full tree**, drag a dot up or down. If several lines move together, hold **Shift** and drag again. You just pulled one voice out of the group.
4. Click a chord name above a column to change the whole chord. Right click a dot or knob to restore its value from the current scene.

Try **Event Horizon** and count five columns past **Unison**. Everybody meets there.

### Play a tune

Open the **Cathedral Bloom** menu and pick a song under **Christmas** or **Classics**. Hold a key until the end of the phrase. Try **Joy to the World** on the celesta, then switch to **Ode to Joy** to hear it on a square wave. Use the next menu to change instruments.

The gold bars show the melody. Drag the colored dots to change the backing chords. The key you hold transposes both parts. **Length** sets the length of the whole phrase in host beats. **Once** holds the last note. **Cycle** repeats from the beginning. **Wheel** lets you scrub through the tune.

The songs are short arrangements of public domain themes. The plugin plays the notes through its own synth. Here are the print editions behind them.

* Hollis Dann’s *Christmas Carols and Hymns* from 1910 includes [Joy to the World](https://hymnary.org/hymn/CCH1910B/7), [We Three Kings](https://hymnary.org/hymn/CCH1910B/11) and [Good King Wenceslas](https://hymnary.org/hymn/CCH1910B/14).
* Franz Gruber’s [Silent Night](https://hymnary.org/hymn/HOoS1901/29) appears in the 1901 *Hymnal and Order of Service*.
* Beethoven’s [Für Elise](https://imslp.org/wiki/Fur_elise) uses Ludwig Nohl’s 1867 edition. [Ode to Joy](https://imslp.org/wiki/Ludwig_van_Beethoven%3A_Symphony_No.9%2C_Op.125_%28Beethoven%2C_Ludwig_van%29) comes from the finale of the Ninth Symphony, Breitkopf & Härtel, 1864.
* John Stark published Scott Joplin’s [The Entertainer](https://www.loc.gov/item/2023864238/) in 1902.
* **Twinkle Twinkle** uses the theme of [Mozart’s variations, K. 265](https://imslp.org/wiki/12_Variations_on_%27Ah%2C_vous_dirai-je_maman%27%2C_K.265%2F300e_%28Mozart%2C_Wolfgang_Amadeus%29), Breitkopf & Härtel, 1878.

### Playing a harmonic tree

* **Once** travels to the last chord and stays there. **Cycle** goes there and back. **Wheel** puts you in charge of the playhead.
* **Length** sets the travel time in beats. **Glide** sets how much of each stage the voices spend moving. Turn it down for a longer wait and a quicker slide.
* **Legato** keeps the clock running when you overlap notes. Lift the newer key and the old one takes over. **Poly** gives each key its own tree, up to eight at once.
* **Follow** keeps the playhead in view. Switch back to **Full tree** to edit the dots.
* **Sample mix** blends the oscillators with the selected instrument. If all 26 instruments sound suspiciously alike, check this knob first.

The mod wheel controls Growth on CC1. Sustain uses CC64. Pitch bend covers two semitones in either direction.

## Build it

Install Visual Studio or Build Tools with **Desktop development with C++**, the MSVC x64 tools and a Windows SDK. From the folder containing [build.cmd](build.cmd), run this in PowerShell.

```powershell
.\build.cmd
```

The build makes the samples, compiles the plugin, loads it in a small test host and packages the installer. It leaves your installed copy alone.

* `dist\OpenHarmonic.vst3` is the instrument. The sounds are inside it.
* `dist\OpenHarmonic.wav` is one held note followed by its release. The instrument comparison plays the 20 newer instruments on the same key.
* `dist\OpenHarmonic-Songs.wav` plays all eight song presets in menu order at 120 BPM.
* `build\tree.png` shows the real editor partway through the first render.

For FL Studio, close any running copies of the plugin before updating. The installer in `dist` writes to `C:\Program Files\Common Files\VST3` and asks for administrator access. In FL Studio, open **Options > Manage plugins > Find installed plugins** and star **OpenHarmonic** under generators.

Keep one copy in the folders your host scans. If the menu only shows six sounds, check the file path in Plugin Manager. A favorite can still open an older copy with the same VST3 ID.

## Where to make a change

Inside `src`, start in `presets` to change what you can pick, `audio` to change what you hear, `ui` to change what you see, or `vst3` to change how the plugin talks to the DAW. The editor and synth share two files at the top level, `tree.h` and `parameters.h`.

### Sound and playing

* [Songs](src/presets/songs.h) holds the melodies and backing chords. Each pair gives a pitch in semitones and a duration in ticks. Pitch zero sits one octave above the key. Two notes with the same pitch trigger two separate strikes.
* [Scenes](src/presets/scenes.h) holds the chord progressions, pitch tables and starting knob values. Each row of the pitch table is a stage. Read down a column to follow one voice.
* [Instruments](src/presets/instruments.h) describes how each sound is made. [The catalog](src/presets/catalog.h) keeps the names, slot numbers and attack and decay settings together.
* [The pitch tree](src/tree.h) picks chord voicings and calculates the pitch between dots. Both the editor and the synth call `path()`. Change it here once.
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

* A saved project remembers parameter numbers. The first 17 belong to controls. The next 96 belong to the dots, one stage at a time. Keep the existing IDs and VST3 class ID stable. A change to the saved layout needs a reader for old projects.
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
