# Region choices

The Install menu offers exactly three choices: **ALL PAL**, **ALL NTSC AMERICA**, and **ALL NTSC JAPAN**. Each choice prepares the memory card for that one console region, including its supported early Fat models. It does not put all three regions on one card.

| Choice | Memory-card boot folder | Additional boot files | Conservative space check |
| --- | --- | --- | ---: |
| ALL PAL | `BEEXEC-SYSTEM` | `osd130.elf` alongside `osdmain.elf` | 7,813 KB |
| ALL NTSC AMERICA | `BAEXEC-SYSTEM` | `osd120.elf`, `osd130.elf` alongside `osdmain.elf` | 7,890 KB |
| ALL NTSC JAPAN | `BIEXEC-SYSTEM` | `osd130.elf`, early `osdsys.elf` and `osd110.elf`, plus DEV9/ATAD/HDDLOAD support files | 7,858 KB |

All three retain the same apps, including `RIGR.ELF`, RiptOPL, both Cheat Device options, and Controller Tester. The release remains a self-contained `ULTIMATE.ELF` with no `INSTALL` folder. The regional templates come from [israpps FreeMcBoot-Installer 1.966](https://github.com/israpps/FreeMcBoot-Installer/tree/master/installer_res/1966/INSTALL/SYSTEM), source commit `ac53a47`.

The source compiled without reported warnings or errors, the packed ELF was checked against the unpacked build, and all 38 base payload files plus the five additional regional resources were compared byte-for-byte. No physical PS2 test has been performed. Duplication and USB restore still use PAL boot-layout checks and need separate NTSC validation.

SHA-256 `ULTIMATE.ELF`: `66e71c123864fd379550c66b2b403c4866a9d47d061e3138898d447f2f5d021f`

