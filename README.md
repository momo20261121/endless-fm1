# Endless

Endless is a generative ambient music firmware for the **M-VAVE FM-1**. The music is created as it plays and keeps evolving, and you can shape it with the knobs or play along on the keys.

![Endless running on the FM-1](docs/card.png)

You can try Endless in your browser at [endless-fm1.pages.dev](https://endless-fm1.pages.dev). The preview uses the same sound engine and screens as the firmware.

The current version is 0.9 beta.

## Features

- Four scenes: Move, Focus, Chill and Dream
- Four main knobs to shape the music: Energy, Bright, Texture and Evolve
- Six keyboard sounds and an arpeggiator. The keys that fit the current chord light up
- A looper with up to 16 bars and 16 layers. Loops follow the tempo and harmony, even when you switch scenes
- Level, tone, filter, effects, envelope and LFO settings for each part
- Four display themes
- MIDI input over USB and TRS, and audio output over USB

## Installation

Endless replaces the official firmware on the FM-1. You can go back to the official firmware at any time.

1. Back up your FM-1 with [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/), a free tool for Windows, macOS and Linux.
2. Download the latest `.fwsc` file from [Releases](https://github.com/momo20261121/endless-fm1/releases).
3. Install the file with M-Flasher.

The [user guide](GUIDE.md#installation) describes each step, and how to go back. Endless can't open projects from other community firmware and may overwrite them. They are included in the backup.

## User guide

The [user guide](GUIDE.md) explains the controls, scenes, sounds, looper, settings and MIDI.

## Compatibility

Endless has been tested on an FM-1 with the newer flash chip (`0xB36014`), starting from the official V15 firmware and from [h1](https://github.com/jakehandy/h1), another community firmware, and going back to both. It should also work with the older chip (`0x856014`), which has not been tested.

If you find a problem, please open an [issue](https://github.com/momo20261121/endless-fm1/issues).

## Building

You need Python 3, the [JieLi Linux toolchain](https://pkgman.jieliapp.com/s/linux-toolchain) for `pi32v2` and the [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) (tag `AC79NN_SDK_V1.2.1_2023-12-13`). On systems other than x86-64 Linux, you also need Docker to run the toolchain.

```sh
export JIELI_TOOLCHAIN=~/.jieli/toolchain
export AC79_SDK=~/fw-AC79_AIoT_SDK
./build.sh
```

The firmware is written to `build/endless.fwsc`.

| Directory | Contents |
| --- | --- |
| `src/engine` | Sound engine |
| `src/ui` | User interface and themes |
| `src/app.c` | Main application |
| `platform` | Hardware drivers, USB, storage and updates |
| `tools` | Build scripts and installer |

## License

Endless is licensed under the [GNU General Public License v3.0](LICENSE). The platform code is based on [Dinghy](https://github.com/zvenson/dinghy), which builds on Felucca, SLOOP and OberVave. See [CREDITS.md](CREDITS.md) for details.

This is an independent project and is not affiliated with M-VAVE.
