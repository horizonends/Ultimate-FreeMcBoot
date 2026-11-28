# Ultimate Free McBoot Installer

## v1.0.7

- Install choices: **ALL PAL**, **ALL NTSC AMERICA**, **ALL NTSC JAPAN** (one region per card)
- Space checks: 7,813 KB / 7,890 KB / 7,858 KB
- See `REGION-CHOICES.md`

## Packaging

- Release download: `ULTIMATE INSTALLER.ELF` only (plus repository source)
- Title: **Ultimate Free McBoot Installer**
- Features include: format, install, **card duplication**, USB backup/restore, read-back verification

## Installed card (shared apps)

- Menu title: **Ultimate Free McBoot**
- Cheat Device → `mc1:/APPS/RIPTOPL.ELF`
- Keeps `RIGR.ELF`, RiptOPL, both Cheat Devices, Controller Tester in the payload
- Cheat ZIPs losslessly recompressed for 8 MB cards

## Notes

- ROM 2.30+ consoles that cannot natively boot ordinary Free McBoot are rejected
- Physical PS2 testing of all three region installs still needed
- Duplication / USB restore still use PAL boot-layout checks

Installer ELF SHA-256: `66e71c123864fd379550c66b2b403c4866a9d47d061e3138898d447f2f5d021f`

