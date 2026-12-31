# Complex (Beta)

![The Complex panel in its Dark skin](docs/complex.png)

A synth by Sonomika with a west coast core and modern features. Free and open code.

**Download:** [Windows](https://github.com/Sonomika/Complex/releases/latest/download/Complex-setup.exe) ·
[macOS](https://github.com/Sonomika/Complex/releases/latest/download/Complex-mac.pkg) ·
[Linux](https://github.com/Sonomika/Complex/releases/latest/download/Complex-linux.tar.gz). Each has the standalone app
plus VST3 and CLAP plugins.

- **Complex oscillator:** two oscillators with wavefolding, FM and AM
- **Low pass gate:** LPG, combo and VCA modes for plucked, woody tones
- **11 filters:** west coast, both coast, ladder, acid, scream, smooth, band pass, high pass, vowel, comb and notch
- **6 drives:** soft clip, hard clip, foldback, corrode, tape and circuit bent
- **Analog voices:** up to 8 voices, each with its own drift, character and round robin variations
- **Cycle and Steps:** a function generator and a step sequencer
- **Chaos:** Lorenz, Rössler and logistic map modulators
- **Mod matrix:** velocity, key, pressure, the wheel or any modulator, sent anywhere
- **56 effects:** delay, reverb, granular, distortion, modulation, pitch, motion and filters
- **Morph and breed:** slide between two presets, or breed new ones from two or three
- Over 300 presets, and two skins: Dark and Light

Built with DPF (DISTRHO Plugin Framework).

## Where things are

| Folder | What is in it |
|---|---|
| `plugin/engine/` | The sound. `Engine.h` takes notes and settings and gives audio; each other file is one part of it (cycle, envelopes, filters, voice drive, effects). No plugin or window code in here. |
| `plugin/params/` | Every setting: its number (`Ids.h`), its name, range and default (`Table.h`), and the lists you choose from (`Choices.h`). |
| `plugin/presets/` | The presets that come with it, loading and morphing, the genome, and the preset folder (Documents/Sonomika/Complex). |
| `plugin/ui/Easy.cpp` | The panel, with its two skins, Dark (the default) and Light. |
| `plugin/ui/` | What is behind the panel; each file holds one topic (`Browser`, `TagPage`, `Presets`, `Morph`, `Locks`, `Keyboard` ...). |
| `plugin/Plugin.cpp` | The link between the host and the engine. |
| `test/` | Small programs that check the engine. `test/run.sh` runs the ones that must pass. |
| `tools/` | Getting DPF, and our changes to it. |

## Rules that keep old songs working

- Never remove or reorder a setting. New ones go at the end of `Ids.h` and `Table.h`.
- Never change the plugin ids in `DistrhoPluginInfo.h`.
- Effects, scales and presets are stored by number too: new ones go at the end.
- After adding presets, run `test/levels.cpp` with the number of the first new one and add the result to `presets/LevelTrim.h`.
- Then give them a kind in `test/tags.cpp`, and run that with `gen` for `presets/TagTable.h`.

## Presets

All presets are files in `Documents/Sonomika/Complex`. Yours are in the folder itself, and every folder inside it is a pack
in the browser. The first time it opens, Complex puts its own presets there (`plugin/presets/Packs.h`). To add a pack, put
its folder there.

## Building

On GitHub: **Actions > Build > Run workflow** builds for Windows, macOS and Linux. The results are at the bottom of the
page of that run. Each has the VST3, the CLAP and the standalone; for Windows and the
Mac there is an installer too (`tools/make-setup.sh`, `tools/make-pkg.sh`).

By hand, on Linux or a Mac:

    ./tools/get-dpf.sh     # once: gets DPF, with our changes, beside this folder
    ./build.sh             # for this system
    ./build.sh windows     # for Windows, from Linux; needs g++-mingw-w64-x86-64-posix
    ./try.sh               # a quick build of the standalone for Linux, for looking at the panel

The results are in `bin/`. The system packages it needs on Linux are in `.github/workflows/build.yml`.

## The standalone

It plays through the default sound output. Every MIDI keyboard that is connected plays it, and so do the computer's keys:
`A` to `;` are the keys of a piano, `Z` and `X` change the octave.

One code style for all of it: `clang-format -i` with the `.clang-format` in this folder.

## Licence

Complex is open source under the [Mozilla Public License 2.0](LICENSE). In short: use it, change it, share it, sell it. If
you share a version with changes to these files, share those changed files under the same licence. The licence does not
cover the names Complex and Sonomika.

The fonts, icons and libraries it uses have their own licences: see [THIRD-PARTY.txt](THIRD-PARTY.txt).

Complex is inspired by the instruments of Buchla. It is independent: not made, endorsed or supported by Buchla.
