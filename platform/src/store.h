/* SPDX-License-Identifier: GPL-3.0-only */
/* Where Dinghy keeps your data in flash, per board (platform.c: settings_*, blob_*, slot_*). Macros and compile-time
 * checks only, so the host tests include it (Dinghy's tests/smk_flash_test.c).
 *
 *              FM-1                          SMK-37 (Pro, Elite, MKE-P37)
 *   settings   0xB7000, 1 sector             0x9D000, 1 sector
 *   blobs      0xB8000.. NBLOB sectors       0x9E000.. NBLOB sectors
 *   slots      0x97000.. NSLOT x SLOT_SECT   0xC2000.. NSLOT x SLOT_SECT (USRFLASH, SLOOP's sample slots)
 *   owner tag  -                             0xAF000: "SMK37DATA" + DATA_FAMILY (smk_owner_check)
 *
 * On the FM-1 the other firmwares of the family keep their data in 0x97000..0xFBFFF too: a new firmware finds the
 * magic or the length wrong and starts fresh (give your fork its own STORE_MAGIC). The SMK-37's store is shared by
 * the ports under the fm1-to-smk37 kit's convention: whose data it is says the owner tag, anything else is cleared
 * once at boot (the stock settings, another port's), never parsed. Calibration (0xC1000), BT pairing, the stock
 * resources and key_mac are never in reach: FL_RANGE_OK below is the app's allow-list, and the RAM flash driver
 * refuses every protected range on its own as well (FL_GUARD, hal/fm1_flash_map.h). */
#pragma once
#include <stdint.h>

#ifndef STORE_MAGIC
#define STORE_MAGIC 0x50435331u                 /* "1SCP": this firmware's own (Dinghy: "DNGY") */
#endif
#define NBLOB 6u                                /* blobs: one 4 KiB sector each */
#define NSLOT 8u                                /* slots: SLOT_SECT sectors each, for something bigger (samples, songs) */
#define SLOT_SECT 4u

/* Moved from Dinghy's 0xFC000 / 0xF4000. The official firmware (V15) keeps its sounds and sequences in 0xEA000..0xFBFFF and
 * its settings from 0x93000 on, h1 its state at 0xFC000 and its loops at 0xC8000..0xDFFFF: none of them is written over. */
#define SETTINGS_AT 0x000B7000u
#define BLOBS_AT 0x000B8000u
#define SLOTS_AT 0x00097000u                    /* (Felucca's main store, FL_DATA) */
#define FL_RANGE_OK(off, n) (FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || FL_IN(off, n, SETTINGS_AT, SETTINGS_AT + 0x1000u) || \
                             FL_IN(off, n, BLOBS_AT, BLOBS_AT + NBLOB * 0x1000u) || \
                             FL_IN(off, n, SLOTS_AT, SLOTS_AT + NSLOT * SLOT_SECT * 0x1000u))
#include "fm1_flash_map.h"
#define SECTOR_MAX (4096u - 12u)                /* settings, a blob: the sector minus the header */
#define SLOT_MAX (SLOT_SECT * 0x1000u - 12u)

_Static_assert(SLOTS_AT >= FL_DATA_LO && SLOTS_AT + NSLOT * SLOT_SECT * 0x1000u <= FL_DATA_HI, "FM-1 store: slots outside FL_DATA");
_Static_assert(SLOTS_AT + NSLOT * SLOT_SECT * 0x1000u <= SETTINGS_AT && SETTINGS_AT + 0x1000u <= BLOBS_AT && BLOBS_AT + NBLOB * 0x1000u <= 0xC8000u, "FM-1 store: settings and blobs between the slots and the data of h1");
