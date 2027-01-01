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

Endless replaces the official firmware on the FM-1. The original synth and sequencer are not available while it is installed. You can go back to the official firmware at any time.

You need a USB data cable and a computer with Windows, macOS or Linux. The backup and the installation are done with [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/), a free tool for the FM-1. Its [guide](https://jvitkauskas.github.io/m-apps/flasher/guide/) explains the steps in more detail.

1. Turn on the FM-1, connect it directly to your computer and open M-Flasher.
2. Click **DOWNLOAD MODE**, then **BACKUP FULL FLASH** and **SAVE FULL BACKUP**. Keep both files (`.bin` and `.json`), because you need them to restore the backup. On macOS, M-Flasher asks for your password after you click **DOWNLOAD MODE**. Enter it within 30 seconds, or the FM-1 leaves download mode and you need to click the button again.
3. Download the latest `.fwsc` file from [Releases](https://github.com/momo20261121/endless-fm1/releases).
4. In M-Flasher, click **FLASH FIRMWARE**, choose the downloaded file, click **REVIEW & FLASH** and then **WRITE**.
5. Keep the FM-1 connected until this is finished. Then unplug it and turn it off and on again.

Endless can't open projects from other community firmware and may overwrite them. They are included in the backup.

### Command-line installer

You can also install Endless with Python 3 and the installer in this repository. Put the `.fwsc` file into the repository folder, connect the FM-1 and run:

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install mido python-rtmidi
python3 tools/fm1_install.py endless-0.9-beta.fwsc
```

On Windows:

```bat
py -m venv .venv
.venv\Scripts\activate
python -m pip install mido python-rtmidi
python tools\fm1_install.py endless-0.9-beta.fwsc
```

Type `y` to confirm, and keep the FM-1 connected until it restarts. If the installation is interrupted, reconnect the USB cable and run the last command again.

### Going back to the official firmware

To restore your backup, connect the FM-1, open M-Flasher and click **DOWNLOAD MODE**. Click **RESTORE FULL FLASH**, select your backup, click **REVIEW & RESTORE** and then **WRITE**.

If you don't have a backup, you can install the official firmware with **Back to official V15** on [The Firmware Hub](https://thefirmwarehub.com/#official). Its presets are kept. Settings and loops saved in Endless are deleted.

### Troubleshooting

If the FM-1 is not detected, connect it directly to the computer, try another USB cable and close other music software. In M-Flasher, you can also click **CHOOSE ITS MIDI PORT**, select the FM-1 and click **SEND MESSAGE**.

If Endless fails to start, it tries once more and then switches to USB rescue mode. You can also enter this mode by holding OCT- while you turn the FM-1 on. Connect the FM-1 to your computer and install Endless again, or go back to the official firmware.

## Compatibility

Endless has been tested on an FM-1 with the newer flash chip (`0xB36014`), starting from the official V15 firmware and from [h1](https://github.com/jakehandy/h1), another community firmware, and going back to both. It should also work with the older chip (`0x856014`), which has not been tested. M-Flasher shows which chip your FM-1 has.

If you find a problem, please open an [issue](https://github.com/momo20261121/endless-fm1/issues).

## Controls

| Control | Function |
| --- | --- |
| MASTER | Volume |
| PLAY/STOP | Start or stop the music |
| KNOB1–KNOB4 | Energy, Bright, Texture and Evolve on the home screen, or the settings shown on the current page |
| PRESETS | Change the scene |
| SELECT | Change the keyboard sound on the home screen, or go to another page in the settings |
| ALGORITHM | Change the display theme |
| OCT-, OCT+ | Shift the keys by an octave |
| REC | Start or finish recording a loop or a new layer. Hold to remove the last layer, and keep holding to clear the loop |
| SAVE | Open the save page, then press again to save |
| HOME | Return to the home screen |
| SEL | Music settings |
| EDIT | Sound settings for each part |
| FX, ENV, LFO | Effects, envelope and LFOs for the selected part |
| ARP | Arpeggiator and key settings |
| SEQ | Loop settings |
| GLO | Global settings |

Some knobs have an extra function past the end of their range. To use it, turn the knob to the end, pause briefly, then keep turning. Evolve changes the music right away, LFO Rate syncs to the tempo, and many other settings switch to AUTO, which lets Endless choose the value.

Endless remembers the current scene, theme and loop. Other changes are kept when you save them with SAVE. To keep a newly recorded loop, stop the music before you turn the FM-1 off.

## MIDI and USB audio

Endless plays notes it receives over USB or TRS MIDI, on any channel. MIDI clock is not supported.

You can also operate the panel with control changes on channel 16:

| CC | Control | Value |
| --- | --- | --- |
| 0–13 | Buttons | 0 to release, any other value to press |
| 16–22 | Encoders | Above 64 to turn right, below 64 to turn left |
| 32–58 | Keys | 0 to release, any other value to press |

When the FM-1 is connected to a computer, it also appears as a stereo audio input. The input is called Felucca, after the project the USB code comes from.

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
