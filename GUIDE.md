# Endless user guide

This is the user guide for Endless 0.9 beta on the M-VAVE FM-1. It uses the labels printed on the device.

- [Installation](#installation)
- [Getting started](#getting-started)
- [Controls](#controls)
- [Music](#music)
- [Keys](#keys)
- [Loop](#loop)
- [Sounds](#sounds)
- [Saving and global settings](#saving-and-global-settings)
- [MIDI and USB audio](#midi-and-usb-audio)
- [Restoring and troubleshooting](#restoring-and-troubleshooting)

## Installation

Endless replaces the official firmware on the FM-1. The original synth and sequencer are not available while it is installed. You can go back to the official firmware at any time.

You need a USB data cable and a computer with Windows, macOS or Linux. The backup and the installation are done with [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/), a free tool for the FM-1. Its [guide](https://jvitkauskas.github.io/m-apps/flasher/guide/) explains the steps in more detail.

### 1. Back up your FM-1

Turn on the FM-1, connect it directly to your computer and open M-Flasher. Click **DOWNLOAD MODE**, then **BACKUP FULL FLASH** and **SAVE FULL BACKUP**. Keep both files (.bin and .json), because you need them to restore the backup.

On macOS, M-Flasher asks for your password after you click **DOWNLOAD MODE**. Enter it within 30 seconds, or the FM-1 leaves download mode and you need to click the button again.

If M-Flasher doesn’t find the FM-1, click **CHOOSE ITS MIDI PORT**, select it and click **SEND MESSAGE**.

Endless can’t open projects from other community firmware and may overwrite them. They are included in this backup.

### 2. Download Endless

Download the latest `.fwsc` file from [Releases](https://github.com/momo20261121/endless-fm1/releases).

### 3. Install it

In M-Flasher, click **FLASH FIRMWARE**, choose the file you downloaded, click **REVIEW & FLASH** and then **WRITE**. Keep the FM-1 connected until this is finished. Then unplug it and turn it off and on again.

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

### Compatibility

Endless 0.9 beta has been tested on an FM-1 with the newer flash chip (0xB36014), starting from the official V15 firmware and from [h1](https://github.com/jakehandy/h1), another community firmware. It should also work with the older chip (0x856014), which has not been tested. M-Flasher shows which chip your FM-1 has.

## Getting started

The music is created as it plays and keeps evolving. You can leave it running, shape it with the knobs, or play along on the keys.

1. **Press PLAY/STOP.** The music fades in and plays until you stop it.
2. **Choose a scene.** Turn **PRESETS** to switch between MOVE, FOCUS, CHILL and DREAM.
3. **Shape the music.** Turn **KNOB1** to **KNOB4** to change ENERGY, BRIGHT, TEXTURE and EVOLVE.
4. **Play along.** The keys that fit the current chord light up.

### Using the knobs

On the home screen, **KNOB1** to **KNOB4** control ENERGY, BRIGHT, TEXTURE and EVOLVE. On the other pages, they control the four settings shown on the screen. Press **HOME** to return to the home screen.

Some knobs have an extra function past the end of their range. To use it, turn the knob to the end, pause briefly, then keep turning.

### Changing the theme

Turn **ALGORITHM** to switch between the themes STRETCH, WORDS, STARS and LINES. They change the look of Endless, but not the sound.

## Controls

| Control | Function |
| --- | --- |
| **MASTER** | Volume |
| **PLAY/STOP** | Start or stop the music |
| **KNOB1**–**KNOB4** | Energy, Bright, Texture and Evolve on the home screen, or the settings on the current page |
| **PRESETS** | Change the scene |
| **SELECT** | Change the keyboard sound on the home screen, or go to another page in the settings |
| **ALGORITHM** | Change the display theme |
| **OCT-**, **OCT+** | Shift the keys by an octave |
| **REC** | Record a loop |
| **SAVE** | Save your changes |
| **HOME** | Return to the home screen |
| **SEL** | Music settings |
| **EDIT** | Sound settings for each part |
| **FX**, **ENV**, **LFO** | Effects, envelope and LFOs for the selected part |
| **ARP** | Arpeggiator and key settings |
| **SEQ** | Loop settings |
| **GLO** | Global settings |

## Music

### Main knobs

| Knob | What it changes |
| --- | --- |
| ENERGY (**KNOB1**) | How intense the music is, including the bass and drums. |
| BRIGHT (**KNOB2**) | How dark or bright the harmony and the sounds are. |
| TEXTURE (**KNOB3**) | How many notes and drum hits there are. |
| EVOLVE (**KNOB4**) | How quickly the music changes on its own. To change it right away, turn the knob past its maximum. |

The main knobs drift slightly around the position you set, so the music keeps moving.

### Switching scenes

If you switch scenes while the music is playing, it changes gradually over eight bars.

### Music settings

Press **SEL** to open the settings. To see the next page, press it again or turn **SELECT**. When a setting is on AUTO, Endless chooses the value.

| Page | Settings |
| --- | --- |
| Main knobs | Turn the drift of each main knob on (AUTO) or off. |
| Rhythm | Tempo, swing and timing variation. |
| Evolving | Keep the harmony, patterns, sounds or tone from changing. |
| Harmony | Root note and chord color. To choose the notes yourself, set NOTES to MANUAL and select them on the keys. |
| Filter | Low-pass and high-pass filters for the whole mix, with resonance and motion. |
| Space | Room size and echo. |

## Keys

### Choosing a sound

On the home screen, turn **SELECT** to choose Felt Piano, Kalimba, Glass Harp, Warm Pad, Soft Bell or Bowed Air. **OCT-** and **OCT+** shift the keys by an octave.

### Arpeggiator and key settings

Press **ARP** to open these settings. To see the next page, press it again or turn **SELECT**.

| Page | Settings |
| --- | --- |
| Playing | Hold, polyphonic or mono playing, and glide. When NOTES is set to IN HARMONY, everything you play fits the current chord. |
| Arp | Arpeggiator mode, rate, octave range and note length. |
| Feel | Swing, note probability and repeats. |

## Loop

You can record what you play as a loop. The loop follows the tempo and harmony, even when you switch scenes.

1. **Press REC.** Recording starts with the first note you play.
2. **Press REC again to finish.** The loop is rounded to whole bars and can be up to 16 bars long.
3. **Add more layers.** Press **REC** to record another layer, and press it again to finish. You can record up to 16 layers and use a different sound for each one.

### Undo and clear

Hold **REC** to remove the last layer. Keep holding to clear the whole loop.

### Loop settings

Press **SEQ** to open these settings. To see the next page, press it again or turn **SELECT**.

| Setting | What it does |
| --- | --- |
| Length | Choose the number of bars before you record, or leave it open and finish with **REC**. |
| Level | Volume of the loop. |
| Notes | With IN HARMONY, recorded notes that fit the chord follow the chord changes. With AS PLAYED, all notes stay as you played them. |
| Loop | Turn the loop on or mute it. |
| Timing | Quantize or transpose the loop. |

## Sounds

Each part has its own sound settings: keys, pad, accents, bass, kick, snare, hats and percussion.

Press **EDIT** to open them. To go to the next part, press it again or turn **SELECT**. The four knobs set the level, tone, sound and activity, which is how much the part plays. The keys have detune instead of activity.

**FX**, **ENV** and **LFO** then apply to the part you selected. If you open them from the home screen, they apply to the keys.

| Button | Settings |
| --- | --- |
| **FX** | Reverb, echo, width, pan, filter, drive and chorus. |
| **ENV** | Attack, decay, sustain and release. Drums have no release. |
| **LFO** | Two LFOs for volume, pitch, tone, pan and more. Turn RATE past its maximum to sync it to the tempo. |

Many settings have an AUTO option. To select it, turn the knob past the end of its range.

## Saving and global settings

### Saving

Press **SAVE**, choose what you want to save, then press **SAVE** again. To restore the defaults instead, set DO to RESET before you press **SAVE** again.

| What | What is saved |
| --- | --- |
| Scene | All changes to the current scene. |
| Keys preset | The selected keyboard sound, and the arpeggiator and key settings. |
| Global | The global settings below. |

Saved settings are stored on the FM-1. Endless also remembers the current scene, theme and loop. To keep a newly recorded loop, stop the music before you turn the FM-1 off.

### Global settings

Press **GLO** to open these settings. To see the next page, press it again or turn **SELECT**.

| Page | Settings |
| --- | --- |
| Sound | Tuning, key transpose and sleep timer. |
| Status bar | What is shown at the top of the screen. |
| Device | Screen brightness, key lights and version number. RESET ALL restores the default settings but keeps your loop, scene and theme. To use it, turn the knob until it shows PRESS SAVE, then press **SAVE**. |

## MIDI and USB audio

Endless plays notes it receives over USB or TRS MIDI, on any channel. MIDI clock is not supported.

You can also operate the panel with control changes on channel 16:

| CC | Control | Value |
| --- | --- | --- |
| 0–13 | Buttons, in this order: OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY/STOP, REC | 0 to release, any other value to press |
| 16–22 | Encoders, in this order: SELECT, ALGORITHM, KNOB1 to KNOB4, PRESETS | Above 64 to turn right, below 64 to turn left |
| 32–58 | Keys, from left to right | 0 to release, any other value to press |

When the FM-1 is connected to a computer, it also appears as a stereo audio input. The input is called Felucca, after the project the USB code comes from.

## Restoring and troubleshooting

### Restoring your backup

Connect the FM-1, open M-Flasher and click **DOWNLOAD MODE**. Click **RESTORE FULL FLASH**, select your backup, click **REVIEW & RESTORE** and then **WRITE**.

### Installing the official firmware

If you don’t have a backup, you can install the official firmware with **Back to official V15** on [The Firmware Hub](https://thefirmwarehub.com/#official). Its presets are kept. Settings and loops saved in Endless are deleted.

### Troubleshooting

If the FM-1 is not detected, connect it directly to the computer, try another USB cable and close other music software.

If Endless fails to start, it tries once more and then switches to USB rescue mode. You can also enter this mode by holding **OCT-** while you turn the FM-1 on. Connect the FM-1 to your computer and install Endless again, or go back to the official firmware.

For other problems, see the [FM-1 rescue guide](https://thefirmwarehub.com/tools/rescue/).
