# Music People

Tiny musicians live in a house, play music, get bored, wander off and argue. You can ask them for things. They decide.

**[Play it in your browser](https://strangeloopgeb.github.io/MusicPeople/)**, with nothing to install, or [download the VST3 and standalone app for Windows](https://github.com/StrangeLoopGEB/MusicPeople/releases).

[![The Slàinte house: a pub with a fiddler, a piper, an accordion player, a bouzouki player and a sheepdog](docs/images/music-people.png)](https://strangeloopgeb.github.io/MusicPeople/)

There are eleven houses with four musicians in each. Left alone, they make music that keeps changing. They also make friends, hold grudges, visit each other and have rows, and you hear the difference when they do.

## The houses

| House | What they play | Who lives there | And |
|---|---|---|---|
| **Dance** | Techno and nine other genres | Morag, Eck, Isla and Shug | Guests, a kitchen mic, a mirror ball, a fridge full of beer, and pizza |
| **Goldberg** | Canons by Bach and others, about 1700 | Lotte, Anton, Greta and Otto | A harpsichord, and Wurst the dachshund, who likes sausages |
| **Oblique** | Slow, drifting music from tape loops and cards | Hilda, Aidan, Nell and Wilf | The sea, and Dinah the cat |
| **Ravi** | North Indian classical music | Kiran, Arjun, Meena and Dev | The river, and Chiku the monkey |
| **Otto** | Classical music and songs of the Middle East | Yusuf, Leyla, Samira and Tarek | The Bosphorus, and Simsim the hoopoe |
| **Slàinte** | A session: jigs, reels, polkas, hornpipes and an air | Nuala, Declan, Maeve and Colm | A bar with a barman, visitors, Fly the sheepdog and a pot that boils over |
| **Dream** | One long chord at a time, with a prepared piano | Juniper, River, Marigold and Moss | Lava lamps, hippies and chickens |
| **Beatnik** | Jazz: swing, up tempo, ballads, Latin and cool | Miriam, Hollis, Clyde and Dot | A Poetry Room, and birds that come and go by the window |
| **Vega IX** | The electronic soundtrack of a 1950s science fiction film | Mrs Pym, Skip, Zib and Dial | A tiger, a rocket's crew, cocktails, and something in the pot |
| **Mud** | Electric blues in a shack by a swamp | Catfish, Biscuit, Two-Ton and No Shoes | Supper, and Lonesome the wolf, who howls at the moon |
| **Metal** | Heavy metal | Kev, Morgana, Nigel and Big Dave | A microphone to shout into, no food, and Diablo the cat |

| Dance | Goldberg | Oblique |
|---|---|---|
| ![Dance](docs/images/dance.png) | ![Goldberg](docs/images/goldberg.png) | ![Oblique](docs/images/oblique.png) |
| **Ravi** | **Otto** | **Slàinte** |
| ![Ravi](docs/images/ravi.png) | ![Otto](docs/images/otto.png) | ![Slàinte](docs/images/slainte.png) |
| **Dream** | **Beatnik** | **Vega IX** |
| ![Dream](docs/images/dream.png) | ![Beatnik](docs/images/beatnik.png) | ![Vega IX](docs/images/vega.png) |
| **Mud** | **Metal** | |
| ![Mud](docs/images/mud.png) | ![Metal](docs/images/metal.png) | |

[The guide](docs/GUIDE.md) has the details of each house.

## Quick start

1. Pick a house at the top. In the plug-in and the app, press **Play**. The web page starts by itself, and the first tap turns the sound on.
2. Leave them to it for a bit.
3. Ask for something with the buttons or the keyboard, from everyone or just one person. **Firmness** is how hard you ask. Ask too firmly and they get cross.
4. Change the **House rules** to set how obedient, sociable or bad-tempered they are.
5. Press **New** beside **Seed** for a different night. The same seed and settings, starting from the same memories and requests, give the same music.

Rest the mouse on any control for help.

## In your browser

[Open the page](https://strangeloopgeb.github.io/MusicPeople/) on a computer or phone. It needs a browser from 2023 or later (iOS 16.4 on an iPhone or iPad). Everything runs in the page, and nothing you do there is sent anywhere.

It can save audio and MIDI files, but live MIDI in and out are only in the plug-in and the standalone app.

## Windows: VST3 and standalone app

You need 64-bit Windows and, for the plug-in, a DAW that loads VST3 instruments. There's no Mac build yet.

1. Download the Windows zip from [Releases](https://github.com/StrangeLoopGEB/MusicPeople/releases) and unzip it.
2. **Standalone:** run `Music People.exe`.
3. **VST3:** close your DAW, then copy the whole `Music People.vst3` folder into `C:\Program Files\Common Files\VST3`. Open the DAW and rescan plug-ins.

**If Windows says a DLL such as `MSVCP140.dll` is missing,** install the x64 [Microsoft Visual C++ Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist).

**Windows or your antivirus may warn you** because these files aren't code-signed. If you'd rather not run them, use the browser version or build them yourself from the source here.

## With a DAW

The house follows the DAW's tempo and position. Everything is saved with the project.

- **MIDI in:** notes from C0 up to C1 make requests, and the ones above suggest a key or the notes to use. Channels 2 to 5 reach one person each, and channel 1 reaches everyone.
- **MIDI out:** the four musicians play out on channels 2 to 5, so they can play your other instruments.
- **In Ableton Live,** which merges the channels, put another copy on its own track and use **Relay...** to pass on one person's notes.

The full table of notes is in [the guide](docs/GUIDE.md#midi-in-asking).

## Building it

You need Visual Studio with the C++ desktop tools, and Git. From the Developer Command Prompt, in this folder:

    build.bat
    install.bat

The first build downloads JUCE 8.0.4. To use a copy you already have, run `build.bat "path\to\JUCE"`. Close your DAW before running `install.bat`.

`index.html` is the finished web page. `build_web.py` makes it from the same C++ code, compiled to WebAssembly. That script runs on Linux and writes to `dist/index.html`.

## Feedback

Found a bug, or has somebody walked through a wall? [Open an issue](https://github.com/StrangeLoopGEB/MusicPeople/issues). Please say which version you have (it's beside the name at the top), the house, the seed, and your DAW or browser.

If you know the music these houses borrow from, corrections are very welcome.

## Credits
- Slàinte: the twelve tunes are traditional, with no known composer. Dream: after the work of La Monte Young, who has no connection with this. Nothing of his is quoted. Beatnik: the tunes and the poems were written by Claude for this, and it's nobody else's fault. Mud and Metal: every song, riff and name was made up for this. Mud is after Muddy Waters and the Chicago blues of the 1950s, and quotes none of it.
- Ravi and Otto: the ragas, talas, maqamat and rhythms are traditional. The tunes are made up as they go along.
- Goldberg ground: string quartet score by Moulun Stéphane, Mutopia Project (CC0). One missing sharp in canon 12 put back.
- Goldberg Variations: notes taken from scores by Hajo Dezelski, and Benjamin D. Esham for variation 18, Mutopia Project ([CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)). Grace notes left out, one line each for four players.
- Pachelbel: score by Michael Fischer v. Mollard, Mutopia Project ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). Arranged for two violins, viola and cello.
- The Art of Fugue: scores by Arnaud Gossart, Mutopia Project (CC0). Telemann: score by Moulun Stéphane, Mutopia Project (CC0).
- The Musical Offering: read from the Bach-Gesellschaft edition of 1885. Fidelio: read from Schirmer's vocal score of 1907. Both are long out of copyright. The closing chords of the endless canons are ours.
- Recordings of real instruments: Versilian Studios, Karoryfer Samples, Dr Narayan Bhagawan Raikar (sitar), pattingthestar (bansuri), dio_333 (tabla) and FreePats, all CC0; a viola from the University of Iowa Musical Instrument Samples, free for any use; the drums in Metal from [CrocellKit](https://drumgizmo.org/wiki/doku.php?id=kits:crocellkit) by the DrumGizmo team ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)), cut down; and a bagpipe from MuseScore General and Fluid (R3) under the MIT licence. A few are standing in for a relation, such as a Spanish guitar for the oud. [The full list](Resources/samples/SOURCES.md) says which.
- The singer in Dream: the voice from Loulie Jean, another Strange Loop instrument, adapted from [MonkSynth](https://github.com/JonET/monksynth), © 2026 Jonathan Taylor ([MIT](core/loulie/LICENSE-monksynth.txt)).
- Vorbis decoder: stb_vorbis, Sean Barrett (public domain).
- Words at the kitchen mic: Flite, Carnegie Mellon University ([licence](docs/FLITE_LICENCE.txt)).
- Fonts: Pixelify Sans, Rubik, IM Fell English and Alegreya Sans (SIL Open Font License, see [Resources/fonts](Resources/fonts)).
- Plug-in and standalone app: made with [JUCE](https://juce.com). VST is a trademark of Steinberg Media Technologies GmbH.
- Oblique Strategies is by Brian Eno and Peter Schmidt. They have no connection with this.

## Licence

Music People is by Strange Loop, under the [GNU Affero General Public License v3.0](LICENSE). The fonts, recordings, scores, voices and stb_vorbis keep their own licences, listed in the credits above.
