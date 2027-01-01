# Credits

The code in `src/` is Copyright (C) 2026-2027 momo20261121 and licensed under GPL-3.0-only, except for the third-party data listed below.

## Platform code

The code in `platform/` and `tools/` is based on [Dinghy](https://github.com/zvenson/dinghy). It is licensed under GPL-3.0-only, except for the screen mirror (MIT).

| Files | Authors |
| --- | --- |
| `platform/hal/`, `platform/loader/`, `crt0.S`, `app.ld`, and in `platform/src/`: `usb.c`, `ota.c`, `recovery.c`, `lcd.c`, `gfx.c`, `libc.c`, `bootguard.h`, `uac_fir.h`; `tools/`, `build.sh` | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with changes from [SLOOP](https://github.com/isod89/sloop-fm1) (isod89) |
| Parts of `fm1_cc.h`, `fm1_flash.h`, `fm1_flash_map.h`, `fm1_lcd_hw.h`, `lcd.c`, `ota.c`, `bootguard.h`, `platform/loader/` and `tools/` | Copyright (C) 2026 M. Geisler (genkigenki/makkuro), from [sloop-fm1](https://github.com/genkigenki/sloop-fm1) |
| `midi_uart.c` | From Felucca via sloopDX, with the ring buffer from Felucca [Salt] by ChanceTheMaker (problem found by keremimo) |
| `ldr_screen.c` | Copyright (C) 2026 zvenson, from OberVave, and Copyright (C) 2026 illuminus5, from [Skiff](https://github.com/illuminus5/skiff) (concept and lettering) |
| `platform.c`, `store.h`, `kit_backup.h`, `kit_mirror.h` and the mirror hooks in `lcd.c` | Copyright (C) 2026 zvenson |
| Setup values for the newer display panel in `lcd.c` | Jake Handy, from [h1](https://github.com/jakehandy/h1) |
| `screen_mirror/` | Copyright (c) 2026 Patrick F. Kellogg, from [FM-1 Mirror](https://github.com/pfkellogg/fm1-mirror), MIT, see `platform/src/screen_mirror/LICENSE` |

The platform code was modified for Endless in December 2026 and January 2027. Support for other keyboards and the host tests were removed, `platform.c`, `app.ld`, `libc.c` and the build scripts were adapted to the sound engine, `store.h` uses different flash addresses, and `gfx.c` uses the font from `src/ui`. There are also small changes in `fm1_guard.h`, `fm1_flash_map.h`, `kit_backup.h`, `loader.c` and `screen_mirror.c`. In a few other files only comments were changed.

## Third-party data

| Data | License |
| --- | --- |
| Letter shapes in `src/ui/sans.h`, converted from [TeX Gyre Heros](https://www.gust.org.pl/projects/e-foundry/tex-gyre/heros) by B. Jackowski and J. M. Nowacki | GUST Font License, [licenses/GUST-FONT-LICENSE.txt](licenses/GUST-FONT-LICENSE.txt) |
| Constellation shapes in `src/ui/sky.h`, based on [d3-celestial](https://github.com/ofrohn/d3-celestial), Copyright (c) 2015 Olaf Frohn | BSD-3-Clause, [licenses/d3-celestial.txt](licenses/d3-celestial.txt) |
| Small font in `src/ui/font5x7.h`. 39 of its 64 characters are identical to the standard 5x7 font in [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library), Copyright (c) 2012 Adafruit Industries | BSD-2-Clause, [licenses/Adafruit-GFX.txt](licenses/Adafruit-GFX.txt) |
| `uboot.boot`, `cfg_tool.bin` and `eq_cfg_hw.bin` of the [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK). They are included in the firmware package at build time and are not part of this repository | Apache-2.0, [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt) |

The samples in `src/engine/tables.h` were synthesized from sine waves and noise by the author. They contain no recordings or third-party samples.
