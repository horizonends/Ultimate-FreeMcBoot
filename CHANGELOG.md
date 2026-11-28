# Changelog

## v1.0.5 — Ultimate Free McBoot Installer / Duplicator

GitHub release continuing from Features **v1.0.4**.  
Installer build content matches the Ultimate **0.4.6** handover (embedded payload, RiptOPL, dual OSD names).

### Highlights

- **Single self-contained installer:** `release/ULTIMATE.ELF` embeds the full memory-card payload. No external `INSTALL` folder is required at run time.
- **Bundled RiptOPL** instead of stock OPL / Double OPL (wOPL).
- **Cross-model boot names:** install always writes both `osdmain.elf` and `osd130.elf` (including on compatible PAL Slim installs) so the card can boot on early PAL Fat consoles.
- **8 MB card fit:** installed payload needs **7,810 KB**.

### Installer

- Packaged the installation payload inside `ULTIMATE.ELF`.
- Display set to NTSC interlaced (**480i / ~60 Hz**).
- Keeps: memory card format, install, **duplication**, USB **backup / restore**, and read-back verification.

### Installed memory card

- Free McBoot menu title: **Ultimate Free McBoot**.
- Cheat Device (NTSC + PAL) first launch/exit path: `mc1:/APPS/RIPTOPL.ELF`.
- `RIGR.ELF` remains in the payload.
- Cheat Device ZIP databases losslessly recompressed (cheat text unchanged) to stay within 8 MB.

### Bundled RiptOPL

- Based on IncebtIon **v1.2.0-Beta-4639**, commit `80e45ab`, plus local changes.
- Auto-discovers loose `.ELF` files in USB `APPS/` (configured apps still supported; no subfolder scan).
- App launch auto-selects **Yes** for IOP restart (no prompt).
- Applications Page Start Mode: **Auto**; Remember Last Played Game: **Off**.
- Intro text: **RiptOPL** only (no version / dirty suffix).

### Repo layout (vs v1.0.4 Features / Toolkit tree)

| Before (v1.0.4) | After (v1.0.5) |
|---|---|
| External `INSTALL` + `ashorizonends_Installer_EXFAT.elf` | Embedded payload in `ULTIMATE.ELF` |
| Features + Toolkit packages, OPL / wOPL choice | Single Ultimate install + RiptOPL |
| `MASS/`, old multi-version FMCB trees | `installer/`, `installer_res/`, `release/`, `RiptOPL/` |
| Cheat paths → Double OPL (`WOPNPS2LD`) | Cheat paths → `RIPTOPL.ELF` on `mc1:` |

### Verification (computer-side)

| File | SHA-256 |
|---|---|
| `release/ULTIMATE.ELF` | `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838` |
| `release/RIPTOPL.ELF` | `d42c557fc3f376d6ae93ffdb73a47d29e446e0dcc8b5c760766daf60d2781c3c` |

All **38** embedded payload files and the packed installer ELF passed host verification.

### Still needed

- **Physical PS2 testing**, especially: install on a PAL Slim → confirm boot on an early PAL Fat.

### How to change bundled files

Edit the source payload and **rebuild** the installer. Replacing an ELF beside a finished `ULTIMATE.ELF` does **not** change its embedded contents.

---

See also `INSTALLER-CHANGES.md` and `release/README.txt`.
