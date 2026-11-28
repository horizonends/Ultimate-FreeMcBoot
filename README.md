# Ultimate Free McBoot Installer

Version **v1.0.6** — single self-contained installer ELF with embedded payload.

(Continues from Features v1.0.4 / Ultimate 0.4.6 handover. Card **duplication**, USB backup/restore, and verification are installer **features**.)

## Release

- `release/ULTIMATE INSTALLER.ELF` — installer (SHA-256 `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838`)

Source code is in this repository. See **`CHANGELOG.md`** for notes from **v1.0.5 → v1.0.6**, and `INSTALLER-CHANGES.md` for installer details. Comparison with upstream israpps: **`COMPARE-israpps-FreeMcBoot-Installer.md`**.

## Source

- `installer/` + `installer_res/` — Ultimate installer source and payload
- `RiptOPL/` — RiptOPL sources used when building the embedded card payload
- `scripts/`, `tests/`, `host-tests/` — build and verification helpers

## Notes

- No external `INSTALL` folder is required; the payload is embedded in `ULTIMATE INSTALLER.ELF`.
- Installed menu title: **Ultimate Free McBoot**
- Cheat Device launch paths: `mc1:/APPS/RIPTOPL.ELF`
- Required card space: **7,810 KB** (writes both `osdmain.elf` and `osd130.elf`)
- Features include install, **card duplication**, USB backup/restore, and read-back verification
- Physical PS2 testing (especially PAL Slim install → early PAL Fat boot) is still outstanding

To change bundled apps, edit the source payload and **rebuild** the installer. Replacing files beside a finished installer ELF does not change its embedded contents.
