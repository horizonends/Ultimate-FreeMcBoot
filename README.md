# Ultimate Free McBoot Installer

Version **v1.0.7** — single self-contained installer ELF with embedded payload.

Card **duplication**, USB backup/restore, and verification are installer **features** (not part of the product title).

## Release

- `release/ULTIMATE INSTALLER.ELF` — installer (SHA-256 `66e71c123864fd379550c66b2b403c4866a9d47d061e3138898d447f2f5d021f`)

Source code is in this repository. See **`CHANGELOG.md`**, **`REGION-CHOICES.md`**, and `INSTALLER-CHANGES.md`.

## Install choices (one region per card)

| Choice | Space check |
|---|---:|
| **ALL PAL** | 7,813 KB |
| **ALL NTSC AMERICA** | 7,890 KB |
| **ALL NTSC JAPAN** | 7,858 KB |

There is no Universal / all-regions-on-one-card option. Details: `REGION-CHOICES.md`.

## Source

- `installer/` + `installer_res/` — installer source and payload
- `RiptOPL/` — RiptOPL sources used when building the embedded card payload
- `scripts/`, `tests/` — build and verification helpers

## Notes

- No external `INSTALL` folder; payload is embedded in `ULTIMATE INSTALLER.ELF`
- Menu title on card: **Ultimate Free McBoot**
- Cheat Device paths: `mc1:/APPS/RIPTOPL.ELF`
- Installer UI: 480i / ~60 Hz
- **Physical PS2 testing of the three region installs is still outstanding**, especially early Japanese boot
- Duplication / USB restore still use PAL boot-layout checks and need separate NTSC validation

To change bundled apps, edit the source payload and **rebuild** the installer.

