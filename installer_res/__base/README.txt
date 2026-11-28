Custom FreeMcBoot
=================

What this is
------------
A customized FreeMcBoot / FreeHdBoot installer package for real USB to memory
card (and HDD) installs. Based on horizonends/Ultimate-FreeMcBoot and the
upstream israpps/sp193 installer lineage.

Packages
--------
CustomFMCB-Features  — everyday players (OPL, File Manager, cheats, POPStarter, …)
CustomFMCB-Toolkit   — modders (Ident, Apollo, MCA, ESR, SMS, …) — separate folder / install

How to install (Features)
-------------------------
1. Copy the CustomFMCB-Features folder to a USB stick (keep INSTALL/ and lang/ with the ELF).
2. On the PS2, run CustomFMCB_Installer_EXFAT.elf (preferred) or CustomFMCB_Installer.elf.
3. Pick memory card slot; format if you want a clean card.
4. Prefer Standard OPL only on 8MB cards.
5. After install, try booting with the USB unplugged.

Important
---------
- SYS-CONF uses stock USB drivers for reliable boot (do not mix in optional EXFAT IRXes).
- Use CustomFMCB_Installer_EXFAT.elf on exFAT USB sticks; CustomFMCB_Installer.elf on FAT32.
- Only run the CustomFMCB installer ELFs in this folder (not FMCBInstaller.elf from other packages).
- Always back up memory cards before formatting or installing.

Not affiliated with Sony. Use at your own risk.
