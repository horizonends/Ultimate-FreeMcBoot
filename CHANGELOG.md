# Changelog

## v1.0.6 — Ultimate Free McBoot Installer

Changes from **v1.0.5** → **v1.0.6**:

- Renamed the release ELF to **`ULTIMATE INSTALLER.ELF`** (same binary as v1.0.5 `ULTIMATE.ELF`).
- Project / release title is now **Ultimate Free McBoot Installer** (removed “Duplicator” from the title). Card **duplication**, USB backup/restore, and verification remain available as **features** of the installer.
- GitHub Release ships **only** `ULTIMATE INSTALLER.ELF`. Source code is available from the repository / release source archive. Standalone `RIPTOPL.ELF` and Controller Tester are **not** attached as release downloads.

Installer payload, RiptOPL-on-card behaviour, cheat paths, and card size requirements are unchanged from v1.0.5.

| File | SHA-256 |
|---|---|
| `release/ULTIMATE INSTALLER.ELF` | `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838` |

---

## v1.0.5 — Ultimate Free McBoot Installer

GitHub release continuing from Features **v1.0.4**.  
Installer build content matches the Ultimate **0.4.6** handover (embedded payload, RiptOPL on the installed card, dual OSD names).

### Highlights

- **Single self-contained installer:** `ULTIMATE INSTALLER.ELF` embeds the full memory-card payload. No external `INSTALL` folder is required at run time.
- Installed card uses **RiptOPL** instead of stock OPL / Double OPL (wOPL).
- **Cross-model boot names:** install always writes both `osdmain.elf` and `osd130.elf` (including on compatible PAL Slim installs) so the card can boot on early PAL Fat consoles.
- **8 MB card fit:** installed payload needs **7,810 KB**.

### Installer features

- Memory card format and install
- Card **duplication**
- USB **backup / restore**
- Read-back verification
- Display set to NTSC interlaced (**480i / ~60 Hz**)

### Installed memory card

- Free McBoot menu title: **Ultimate Free McBoot**.
- Cheat Device (NTSC + PAL) first launch/exit path: `mc1:/APPS/RIPTOPL.ELF`.
- `RIGR.ELF` remains in the payload.
- Cheat Device ZIP databases losslessly recompressed (cheat text unchanged) to stay within 8 MB.

### Bundled RiptOPL (on the installed card)

- Based on IncebtIon **v1.2.0-Beta-4639**, commit `80e45ab`, plus local changes.
- Auto-discovers loose `.ELF` files in USB `APPS/` (configured apps still supported; no subfolder scan).
- App launch auto-selects **Yes** for IOP restart (no prompt).
- Applications Page Start Mode: **Auto**; Remember Last Played Game: **Off**.
- Intro text: **RiptOPL** only (no version / dirty suffix).

### Repo layout (vs v1.0.4 Features / Toolkit tree)

| Before (v1.0.4) | After (v1.0.5) |
|---|---|
| External `INSTALL` + `ashorizonends_Installer_EXFAT.elf` | Embedded payload in `ULTIMATE INSTALLER.ELF` |
| Features + Toolkit packages, OPL / wOPL choice | Single Ultimate install + RiptOPL on card |
| `MASS/`, old multi-version FMCB trees | `installer/`, `installer_res/`, `release/` |
| Cheat paths → Double OPL (`WOPNPS2LD`) | Cheat paths → `RIPTOPL.ELF` on `mc1:` |

### Verification (computer-side)

| File | SHA-256 |
|---|---|
| Installer ELF | `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838` |

All **38** embedded payload files and the packed installer ELF passed host verification.

### Still needed

- **Physical PS2 testing**, especially: install on a PAL Slim → confirm boot on an early PAL Fat.

### How to change bundled files

Edit the source payload and **rebuild** the installer. Replacing an ELF beside a finished installer ELF does **not** change its embedded contents.

---

See also `INSTALLER-CHANGES.md` and `release/README.txt`.
