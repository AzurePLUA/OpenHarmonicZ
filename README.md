# OpenHarmonic

OpenHarmonic is a VST3 instrument I made that lets you play an entire chord progression by holding down one key.

This is **Cathedral Bloom** with just the D key held down.

![Cathedral Bloom playing Atlas Strings. Twelve colored lines spread out from D and pass through a series of chords above the keyboard.](docs/CathedralBloom.png)

All 12 voices start out playing the same note. Each one follows its own line. You can grab any of the dots and drag them around while it's playing and actually hear what you're changing.

If you drag one dot and half the chord goes with it, there's more than one voice sitting on that dot. Hold **Shift** and drag it again.

## Try this

Select **Event Horizon** where it says **Cathedral Bloom**. Hold a low note and watch all 12 lines come back together at the fifth chord.

![Event Horizon. All twelve voice lines converge at a single unison column before spreading back out.](docs/DeepNote.png)

Now change **Once** to **Wheel** and slowly move your mod wheel back and forth through that chord. You can stop anywhere in between and just leave it there.

No MIDI keyboard? Drag the thin bar under the piano to the spot you want to hear, then use **Hold to audition**.

## Features

* 6 harmonic trees. Cathedral Bloom, Solar Fanfare, Glass Orchard, Event Horizon, Deep Note and Slow Aurora.
* 26 instruments including strings, brass, choirs, organs, synths, a harp and a bamboo marimba. All the sounds are built into the plugin.
* **Follow** scrolls the tree as you play. Switch back to **Full tree** to edit the dots.
* Click the chord name above any column to change the entire chord. Right click a dot or knob to put it back where it was.
* **Legato** lets you change keys without starting over. Hold one key, press another and let go of the second one. It'll go right back to the first.
* **Poly** lets you play up to 8 trees at once.
* **Length** sets how many beats it takes to play through the preset at your project tempo. **Glide** changes how long the voices take to get from one note to the next.
* **Once** holds the last chord. **Loop** starts over when it reaches the end. **Cycle** plays a tree forwards and backwards.
* The mod wheel (CC1) controls **Growth**. Sustain (CC64), pitch bend (two semitones either way) and DAW automation are supported.

If you're switching instruments and they all sound the same, turn up **Sample mix**. All the way down you're just hearing the oscillators.

## How do I get it running in FL Studio?

**Windows x64.** If you're building from the source here, you'll need Visual Studio or Build Tools with **Desktop development with C++**, the MSVC x64 tools and a Windows SDK.

1. Run [build.cmd](build.cmd) from the project folder. It builds and tests the plugin and puts everything you need in `dist`.
2. Close FL Studio and run `dist\Install-OpenHarmonic.exe`. It asks for administrator access to install in `C:\Program Files\Common Files\VST3`.
3. Open FL Studio and go to **Options > Manage plugins > Find installed plugins**. Star **OpenHarmonic** under Generators.
4. Go to **Add > OpenHarmonic** and hold a key.

You can also copy `OpenHarmonic.vst3` and `Steinberg-LICENSE.txt` from `dist` into your user VST3 folder at `%LOCALAPPDATA%\Programs\Common\VST3`. Do this instead of running the installer, then follow steps 3 and 4.

**Still only seeing 6 instruments?** Check which copy FL Studio is loading in Plugin Manager. An old favorite can point to a completely different folder.

## Want to change something?

The build also makes three WAV files in `dist`. You can listen to the default preset, compare the 20 added instruments on the same note or hear the Deep Note swell, all without opening a DAW.

If you find a bug, let me know which preset you were using, what you were playing and which DAW you're using.

OpenHarmonic uses the Steinberg VST3 C API. See the [Steinberg license](vendor/LICENSE.txt). The code is released under the [MIT license](LICENSE).