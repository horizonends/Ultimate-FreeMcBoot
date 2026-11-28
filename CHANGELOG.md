# Changelog

## v1.0.7 — Ultimate Free McBoot Installer

Adds three region Install choices.

### Changes from v1.0.6

- Install menu offers exactly three choices (one region per card, **not** universal):
  - **ALL PAL** — 7,813 KB space check; `BEEXEC-SYSTEM`; `osd130.elf` + `osdmain.elf`
  - **ALL NTSC AMERICA** — 7,890 KB; `BAEXEC-SYSTEM`; `osd120.elf` / `osd130.elf` + `osdmain.elf`
  - **ALL NTSC JAPAN** — 7,858 KB; `BIEXEC-SYSTEM`; early `osdsys.elf` / `osd110.elf`, `osd130.elf`, plus DEV9/ATAD/HDDLOAD support files
- Japanese early-model support uses Free McBoot 1.966 OSDSYS/OSD110/DEV9/ATAD/HDDLOAD resources; special KELF keys bound to the destination card
- Release ELF updated as `ULTIMATE INSTALLER.ELF`
- Documented in `REGION-CHOICES.md`

### Carried forward

- Self-contained ELF (no external `INSTALL` folder)
- Title: **Ultimate Free McBoot Installer**; duplication / USB backup-restore / verify remain **features**
- Menu title on card: **Ultimate Free McBoot**
- Cheat Device → `mc1:/APPS/RIPTOPL.ELF`
- Bundled RiptOPL on card (IncebtIon `80e45ab` + local changes)
- Installer display 480i/60 Hz

### Verification

| File | SHA-256 |
|---|---|
| `release/ULTIMATE INSTALLER.ELF` | `66e71c123864fd379550c66b2b403c4866a9d47d061e3138898d447f2f5d021f` |

Host build/embedded-file checks passed. **No physical PS2 test yet** for the three Install choices (especially early Japan). Duplication/USB restore still PAL-oriented.

---

## v1.0.6 — Ultimate Free McBoot Installer

Changes from **v1.0.5** → **v1.0.6**:

- Renamed the release ELF to **`ULTIMATE INSTALLER.ELF`**
- Project title **Ultimate Free McBoot Installer** (removed “Duplicator” from the title; duplication remains a feature)
- GitHub Release ships **only** the installer ELF (+ repo source archive)

---

## v1.0.5 — Ultimate Free McBoot Installer

Initial Ultimate embedded-payload installer on this GitHub line: RiptOPL on card, dual `osdmain.elf`/`osd130.elf` behaviour at the time, 8 MB-oriented payload, cheat paths to `mc1:/APPS/RIPTOPL.ELF`.
