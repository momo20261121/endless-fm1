/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca memory map.
 * Code + constants execute in place from XIP (app.bin offset 0 = 0x02000120).
 * 0x01C00000..0x01C06000 holds .ram_text (code that must run while the flash
 * is busy: the flash driver); 0x01C06000..0x01C08000 stays for RAM-run debug.
 * RAM  : .data/.bss (96 KiB)
 * HOT  : the engine's inner loops, unpacked from flash at boot (tools/build.py), at the start of POOL, which is near
 *        enough to the flash for direct calls. Run from flash, every redraw of the screen would push them out of the cache.
 * RUN  : the rest of the engine and its tables, but not its samples: the same, in RAM behind .data.
 * POOL : big zero-initialised buffers (FX lines, canvases), section .pool
 * STACKS 16 KiB each (the sound runs on the interrupt stack and needs some 8 KiB), with 256-byte guard bands; NOINIT survives resets and UBOOT entry.
 * 0x01C7FD50.. is reserved: boot_info, boot-state mailbox, vector table. */
MEMORY
{
    XIP    (rx)  : ORIGIN = 0x02000120, LENGTH = 0x8DFBC
    RAMTEXT (rwx): ORIGIN = 0x01C00000, LENGTH = 0x6000
    RAM    (rwx) : ORIGIN = 0x01C08000, LENGTH = 96K
    POOL   (rw)  : ORIGIN = 0x01C20000, LENGTH = 0x54000
    PACKED (r)   : ORIGIN = 0x03000000, LENGTH = 128K   /* no such place: build.py packs what is here and puts it at _pack */
    NOINIT (rw)  : ORIGIN = 0x01C7C000, LENGTH = 0x3D50
}
SECTIONS
{
    .text : { KEEP(*(.text.crt0)) *(.text*) *(EXCLUDE_FILE(*eng.o) .rodata*)
        *eng.o(.rodata.BED?? .rodata.PIANO* .rodata.SHAKER* .rodata.OPEN* .rodata.SNAP* .rodata.KNOCK* .rodata.KICKS .rodata.HATC) . = ALIGN(4); _etext = .; } > XIP
    .ram_text : { _rt_start = .; KEEP(*(.ram_text*)) . = ALIGN(4); _rt_end = .; } > RAMTEXT AT > XIP
    _rt_load = LOADADDR(.ram_text);
    .data : { . = ALIGN(4); _data_start = .; *(.data*) *(.sdata*) . = ALIGN(4); _data_end = .; } > RAM AT > XIP
    _data_load = LOADADDR(.data); _pack = LOADADDR(.data) + SIZEOF(.data);
    .run : { . = ALIGN(4); _run_start = .; KEEP(*(.run*)) *eng.o(.rodata*) . = ALIGN(4); } > RAM AT > PACKED
    .hot : { . = ALIGN(4); _hot_start = .; KEEP(*(.hot*)) . = ALIGN(4); _hot_end = .; } > POOL AT > PACKED
    .bss (NOLOAD) : { _bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > RAM
    .pool (NOLOAD) : { _pool_start = .; *(.pool*) . = ALIGN(4); _pool_end = .; } > POOL
    .noinit (NOLOAD) : { *(.noinit*) } > NOINIT
    _guard0 = 0x01C74000; _ustack_lo = 0x01C74100; _ustack_top = 0x01C78000;
    _guard1 = 0x01C78000; _sstack_lo = 0x01C78100; _sstack_top = 0x01C7C000;
    /DISCARD/ : { *(.comment) *(.note*) }
}
