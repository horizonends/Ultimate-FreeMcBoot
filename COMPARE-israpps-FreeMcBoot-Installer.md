# Comparison: Ultimate Free McBoot v1.0.5 vs israpps FreeMcBoot-Installer

| | **Ultimate Free McBoot** | **israpps FreeMcBoot-Installer** |
|---|---|---|
| **Project** | [horizonends/Ultimate-FreeMcBoot](https://github.com/horizonends/Ultimate-FreeMcBoot) | [israpps/FreeMcBoot-Installer](https://github.com/israpps/FreeMcBoot-Installer) |
| **Latest discussed here** | **v1.0.5** | Upstream `latest` packages (FMCB 1.966 / 1.965 / 1.964 / 1.963 / 1.953) |
| **Relationship** | Custom fork / rework descended from the same FreeMcBoot installer lineage (SP193 / israpps) | Maintained custom installers for several stock FreeMcBoot versions |

---

## One-line difference

**israpps** ships classic FreeMcBoot installers as **USB packages** (`INSTALL` folder + installer ELF, often in `.7z`), with optional EXFAT variants and a large optional APPS pack.

**Ultimate v1.0.5** ships a **single self-contained `ULTIMATE INSTALLER.ELF`** with the full card payload **embedded**, plus card **duplication / USB backup-restore**, a fixed **Ultimate Free McBoot** menu, and bundled **RiptOPL** instead of stock OPL.

---

## Packaging & how you run it

| Topic | Ultimate v1.0.5 | israpps FreeMcBoot-Installer |
|---|---|---|
| Distribution | GitHub Release: `ULTIMATE INSTALLER.ELF`  | GitHub Release `.7z` packs per FMCB version (`FMCB-1966.7z`, etc.) |
| Needs external `INSTALL/` at run time? | **No** — payload is inside the ELF | **Yes** — installer + `INSTALL` tree on USB (typical) |
| EXFAT USB launch | Not the focus of v1.0.5 docs | Explicit **EXFAT-capable installer variant** |
| Multi-install | Not advertised as a feature | **Forbidden** in israpps installer (can corrupt MC FS) |

---

## What gets installed on the memory card

| Topic | Ultimate v1.0.5 | israpps FreeMcBoot-Installer |
|---|---|---|
| FMCB branding / menu title | **Ultimate Free McBoot** | Stock FreeMcBoot (per packaged version) |
| FMCB versions offered | Single curated Ultimate payload | User picks **1.966 / 1.965 / 1.964 / 1.963 / 1.953** packages |
| Main game loader | **RiptOPL** (`RIPTOPL.ELF`) | Usually **Open PS2 Loader** (and optional large APPS pack with many OPL builds) |
| Cheat Device exit / launch | `mc1:/APPS/RIPTOPL.ELF` (NTSC + PAL) | Typical cheat → OPL / file-manager style paths (package-dependent) |
| Extra apps on card | Slim curated set (keeps `RIGR.ELF`; cheats; fits **8 MB**) | Base install + optional huge **APPS** release (emulators, utilities, SMS, Argon, etc.) |
| Card space target | **7,810 KB** required | Varies by FMCB version + what you add from APPS |
| OSD / boot ELF names | Always writes **`osdmain.elf` and `osd130.elf`** (incl. on compatible PAL Slim) for early PAL Fat boot name | Standard FreeMcBoot regional / model install behaviour for that package |
| FreeHdBoot / HDD | Not the headline feature of v1.0.5 | Updated FSCK/MBR bits; HDD format option; HDD-OSD KELF-related package tweaks |

---

## Installer features

| Feature | Ultimate v1.0.5 | israpps |
|---|---|---|
| Install FreeMcBoot to MC | Yes | Yes |
| Format memory card | Yes | Yes |
| **Duplicate** card | Yes | Not a primary advertised feature |
| **USB backup / restore** of card | Yes | Not a primary advertised feature |
| Read-back verification | Yes | Space / install checks (classic installer) |
| Manual HDD format | Not highlighted in v1.0.5 notes | **Yes** |
| Video mode | Forced **480i / ~60 Hz** in installer | Typical installer display behaviour |

---

## Bundled software philosophy

### israpps

- Stay close to **official FreeMcBoot version lines**.
- Refresh kernel patches / FreeHdBoot pieces toward **1.966**-era bits where noted.
- Optional **EXFAT USB IRX** support for FMCB/FHDB.
- Separate **APPS** mega-pack: many OPL versions, cheats, uLaunchELF builds, emulators, GSM, MechaPwn, MCA, PS2Ident, etc.

### Ultimate v1.0.5

- One opinionated **“Ultimate”** card image for everyday use on an **8 MB** card.
- Loader is **RiptOPL** (IncebtIon v1.2.0-Beta-4639 / `80e45ab` + local changes):
  - Auto-scan loose `mass:/APPS/*.ELF`
  - Auto **Yes** on IOP restart when launching apps
  - Apps page start: **Auto**; remember last game: **Off**
  - Intro text: **RiptOPL** only
- Cheat databases losslessly recompressed to save space.

---

## Source / rebuild model

| | Ultimate v1.0.5 | israpps |
|---|---|---|
| Installer sources | `installer/`, `installer_res/` in this repo | `installer/`, multi-version `installer_res/` packages |
| Changing bundled apps | Edit payload **and rebuild** `ULTIMATE INSTALLER.ELF` (replacing files next to a finished ELF does nothing) | Edit `INSTALL` package / repack `.7z`; rebuild installer ELF as needed |
| Extra source in tree | Full **RiptOPL** tree under `RiptOPL/` | Focused on installer + packaged FMCB resources |

---

## When to use which

**Prefer israpps FreeMcBoot-Installer if you want:**

- Choice of classic FMCB **1.95x / 1.96x** packages  
- EXFAT installer variant and FreeHdBoot-oriented extras  
- The big optional **APPS** ecosystem  
- Staying aligned with the widely used community installer

**Prefer Ultimate Free McBoot v1.0.5 if you want:**

- One ELF, no `INSTALL` folder fiddling  
- Card **clone / USB backup-restore** built in  
- A tight **8 MB** Ultimate menu + **RiptOPL** workflow  
- Dual `osdmain.elf` / `osd130.elf` for the Slim→early Fat boot-name case  

---

## Verification note (Ultimate v1.0.5)

| File | SHA-256 |
|---|---|
| `ULTIMATE INSTALLER.ELF` | `5ac7d51fe13c415758da42c9b1bb03d4bced41ad2144ee72f775476148aa2838` |
| `RIPTOPL.ELF` | `d42c557fc3f376d6ae93ffdb73a47d29e446e0dcc8b5c760766daf60d2781c3c` |

Host-side checks passed; **physical PS2 testing** (especially PAL Slim install → early PAL Fat boot) was still outstanding at release time.

---

## Links

- Ultimate v1.0.5 release: https://github.com/horizonends/Ultimate-FreeMcBoot/releases/tag/v1.0.5  
- Ultimate changelog: [`CHANGELOG.md`](CHANGELOG.md)  
- israpps project: https://github.com/israpps/FreeMcBoot-Installer  
- israpps latest packages: https://github.com/israpps/FreeMcBoot-Installer/releases/tag/latest
