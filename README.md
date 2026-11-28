# Ultimate Free McBoot Installer / Duplicator

Version **v1.0.5** — single self-contained installer ELF with embedded payload.

(Continues the GitHub line from Features v1.0.4; installer build matches the Ultimate 0.4.6 handover.)

## Release

- `release/ULTIMATE.ELF` — installer / duplicator (SHA-256 `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838`)
- `release/RIPTOPL.ELF` — bundled RiptOPL (SHA-256 `d42c557fc3f376d6ae93ffdb73a47d29e446e0dcc8b5c760766daf60d2781c3c`)

See **`CHANGELOG.md`** for the change-notes outline, and `INSTALLER-CHANGES.md` for the detailed list.

## Source

- `installer/` + `installer_res/` — Ultimate installer source and payload
- `RiptOPL/` — RiptOPL source (IncebtIon v1.2.0-Beta-4639 / `80e45ab` + local changes)
- `scripts/`, `tests/`, `host-tests/` — build and verification helpers

## Notes

- The installer does **not** need an external `INSTALL` folder; the payload is embedded in `ULTIMATE.ELF`.
- Installed menu title: **Ultimate Free McBoot**
- Cheat Device launch paths: `mc1:/APPS/RIPTOPL.ELF`
- Required card space: **7,810 KB** (writes both `osdmain.elf` and `osd130.elf`)
- Physical PS2 testing (especially PAL Slim install → early PAL Fat boot) is still outstanding

To change bundled apps, edit the source payload and **rebuild** the installer. Replacing files beside a finished `ULTIMATE.ELF` does not change its embedded contents.
