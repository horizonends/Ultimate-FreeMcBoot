# Ultimate Free McBoot Installer

## v1.0.6 (from v1.0.5)

- Release ELF renamed to `ULTIMATE INSTALLER.ELF`.
- Title is **Ultimate Free McBoot Installer**; duplication is listed as a feature, not in the product title.
- Public release download is the installer ELF only (plus repo source). Standalone RiptOPL / Controller Tester ELFs are not release assets.

## Installer (v1.0.5 baseline)

- Packaged the installation payload inside the installer ELF. No external `INSTALL` folder is required.
- Display set to NTSC interlaced output (480i, approximately 60 Hz).
- Features: memory card formatting, installation, **duplication**, USB backup and restore, and read-back verification.

## Installed memory card

- Free McBoot main-menu title: **Ultimate Free McBoot**.
- PAL and NTSC Cheat Device first exit/launch paths: `mc1:/APPS/RIPTOPL.ELF` (memory card slot 2).
- `RIGR.ELF` kept in the payload.
- Cheat Device ZIP databases losslessly recompressed for an 8 MB card (cheat text unchanged).

## RiptOPL on the installed card

- Built from IncebtIon v1.2.0-Beta-4639 (`80e45ab`) with local changes.
- Auto-discovers loose `.ELF` files in USB `APPS/` (configured apps still supported; no subfolder scan).
- App launches auto-select **Yes** for IOP restart.
- Applications Page Start Mode: **Auto**; Remember Last Played Game: **Off**.
- Intro text: **RiptOPL** only.

## Size and checks

- Installed payload requires 7,810 KB. Always writes both `osdmain.elf` and `osd130.elf` (including on compatible PAL Slim) for early PAL Fat boot name.
- Installer ELF SHA-256: `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838`.

To change the bundled RiptOPL used on the card, replace it in the source payload and rebuild the installer. Replacing a file beside a finished installer ELF will not change its embedded payload.
