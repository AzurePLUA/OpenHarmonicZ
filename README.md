# OpenHarmonic

OpenHarmonic is a VST3 instrument I made that lets you play an entire chord progression by holding down one key.

This is **Cathedral Bloom** with just the D key held down.

![Cathedral Bloom playing Atlas Strings. Twelve colored lines spread out from D and pass through a series of chords above the keyboard.](docs/CathedralBloom.png)

All 12 voices start out playing the same note. Each one follows its own line. You can grab any of the dots and drag them around while it's playing and actually hear what you're changing.

If you drag one dot and half the chord goes with it, there's more than one voice sitting on that dot. Hold **Shift** and drag it again.

## Try this

Select **Event Horizon** where it says **Cathedral Bloom**. Hold a low note and watch all 12 lines come back together at the fifth chord.

Now change **Once** to **Wheel** and slowly move your mod wheel back and forth through that chord. You can stop anywhere in between and just leave it there.

No MIDI keyboard? Drag the thin bar under the piano to the spot you want to hear, then use **Hold to audition**.

## Songs

I also added 30 songs to the same menu. Pick one and it'll switch over to **Song mode**.

The entire song is played through the same 12 voices. The tune comes from how the chords are laid out. Grab one of the top dots in **Joy to the World** and move it down a few notes. You just changed the tune.

There's 57 chords in this one. Click **Full song** to follow along up close. Click **Follow** to see the whole thing again and edit it.

![Joy to the World playing on the celesta. The playhead is on chord 7 of 57.](docs/JoyToTheWorld.png)

**Christmas**

Joy to the World, Silent Night, We Three Kings and Good King Wenceslas

**Classics**

Für Elise, Ode to Joy, The Entertainer and Twinkle Twinkle

**Meme**

Entry of the Gladiators, Can Can, The Blue Danube, William Tell Overture, Flight of the Bumblebee, The Barber of Seville, Nutcracker Trepak and Pop Goes the Weasel

**Aura**

Lacrimosa, Toccata in D Minor, Moonlight Sonata, Verdi Dies Irae, Hall of the Mountain King, Beethoven’s Fifth, Funeral March and Ride of the Valkyries

I made six more for this one. +10000 Aura, Final Form, Locked In, Bro Ascended, Domain Expansion and Negative Aura.

Want to see where all 12 voices went? Pick **Final Form**, **Bro Ascended** or **Domain Expansion**. Every chord has 12 separate dots. Try changing a chord by clicking its name above the tree. You can watch all 12 lines find their way to the new chord.

![Final Form with twelve separate pitches in every chord](docs/FinalForm.png)

These are short arrangements. Pick any of the 5 harmonic trees to go back to the original mode. Play a different key and the whole thing moves with you. You can change the instrument while you're holding the key down too.

So if for whatever reason you wanted to play Für Elise on a bassoon, you can :P

## Features

* 5 harmonic trees. Cathedral Bloom, Solar Fanfare, Glass Orchard, Event Horizon and Slow Aurora.
* 26 instruments including strings, brass, choirs, organs, synths, a harp and a bamboo marimba. All the sounds are built into the plugin.
* **Follow** scrolls the tree as you play. Switch back to **Full tree** to edit the dots.
* Click the chord name above any column to change the entire chord. Right click a dot or knob to put it back where it was.
* **Legato** lets you change keys without starting over. Hold one key, press another and let go of the second one. It'll go right back to the first.
* **Poly** lets you play up to 8 trees at once.
* **Length** sets how many beats it takes to play through the preset at your project tempo. **Glide** changes how long the voices take to get from one note to the next.
* **Once** holds the last chord. **Cycle** plays a tree forwards and backwards. Songs just start over.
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

The [editing guide](CONTRIBUTING.md) shows where the instruments, songs and interface live, how to change the sound of the marimba and how to test your changes.

The build puts five WAV files in `dist`. You can listen to the default preset, compare the 20 added instruments on the same note or play through all 30 songs without opening a DAW.

If you find a bug, let me know which preset you were using, what you were playing and which DAW you're using.

<details>
<summary>Music and credits</summary>

The instrument samples are synthesized from [the formulas in this repo](src/presets/instruments.h). The songs include six original progressions and arrangements of public domain tunes. Here are the [scores for Meme and Aura](docs/Scores.md).

* Hollis Dann’s *Christmas Carols and Hymns* from 1910 includes [Joy to the World](https://hymnary.org/hymn/CCH1910B/7), [We Three Kings](https://hymnary.org/hymn/CCH1910B/11) and [Good King Wenceslas](https://hymnary.org/hymn/CCH1910B/14).
* Franz Gruber’s [Silent Night](https://hymnary.org/hymn/HOoS1901/29) appears in the 1901 *Hymnal and Order of Service*.
* Beethoven’s [Für Elise](https://imslp.org/wiki/Fur_elise) uses Ludwig Nohl’s 1867 edition. [Ode to Joy](https://imslp.org/wiki/Ludwig_van_Beethoven%3A_Symphony_No.9%2C_Op.125_%28Beethoven%2C_Ludwig_van%29) comes from the finale of the Ninth Symphony, Breitkopf & Härtel, 1864.
* John Stark published Scott Joplin’s [The Entertainer](https://www.loc.gov/item/2023864238/) in 1902.
* **Twinkle Twinkle** uses the theme of [Mozart’s variations, K. 265](https://imslp.org/wiki/12_Variations_on_%27Ah%2C_vous_dirai-je_maman%27%2C_K.265%2F300e_%28Mozart%2C_Wolfgang_Amadeus%29), Breitkopf & Härtel, 1878.

OpenHarmonic uses the Steinberg VST3 C API. See the [Steinberg license](vendor/LICENSE.txt).

</details>
