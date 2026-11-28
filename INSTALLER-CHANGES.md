# Ultimate Free McBoot Installer / Duplicator v1.0.5

GitHub release after Features **v1.0.4**. Installer/payload content matches the Ultimate **0.4.6** build.

## Installer

- Packaged the installation payload inside `ULTIMATE.ELF`. The release does not need an external `INSTALL` folder.
- Set the installer display to NTSC interlaced output (480i, approximately 60 Hz).
- Preserved memory card formatting, installation, duplication, USB backup and restore, and read-back verification.

## Installed memory card

- Changed the Free McBoot main-menu title to **Ultimate Free McBoot**.
- Set both PAL and NTSC Cheat Device first exit/launch paths to `mc1:/APPS/RIPTOPL.ELF` (memory card slot 2).
- Kept `RIGR.ELF` in the payload.
- Losslessly recompressed the Cheat Device ZIP databases to keep the installation within an 8 MB PS2 memory card. Their extracted cheat text is unchanged.

## Bundled RiptOPL

- Built from the IncebtIon v1.2.0-Beta-4639 source at commit `80e45ab`, with local changes.
- Added automatic discovery of loose `.ELF` files directly in the USB `APPS` folder. Existing configured apps remain supported; subfolders are not included in this automatic scan.
- Made app launches automatically choose **Yes** for IOP restart without the prompt.
- Set **Applications Page Start Mode** to **Auto** and **Remember Last Played Game** to **Off**. Other saved settings remain as before.
- Changed the intro-screen text to just **RiptOPL**, without a version or “dirty” suffix.

## Size and checks

- The installed payload requires 7,810 KB. It always writes both `osdmain.elf` and `osd130.elf`, including when installed on a compatible PAL Slim, so the card carries the early PAL Fat boot name. The installer checks available card space.
- Verified all 38 embedded payload files and the packed ELF on this computer. Physical PS2 testing is still needed.
- The bundled RiptOPL ELF SHA-256 is `d42c557fc3f376d6ae93ffdb73a47d29e446e0dcc8b5c760766daf60d2781c3c`.
- The installer ELF SHA-256 is `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838`.

To change the bundled RiptOPL version, replace the ELF in the source payload and rebuild the installer. Replacing a file beside the finished `ULTIMATE.ELF` will not change its embedded payload.
