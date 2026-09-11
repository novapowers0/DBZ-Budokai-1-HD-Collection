# DBZ Budokai 1 HD Collection

English · [Español](README.md)

A PC port of *Dragon Ball Z: Budokai HD Collection* (Xbox 360), built with the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). The game's PowerPC code
is statically recompiled and integrated into a single executable with its own
launcher and mod system. It is **not an emulator**: the game runs natively on
Windows.

[![Release](https://img.shields.io/github/v/release/novapowers0/DBZ-Budokai-1-HD-Collection?sort=semver&style=flat-square&color=orange&label=Release)](https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=flat-square)](https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection/releases/latest)
[![License](https://img.shields.io/github/license/novapowers0/DBZ-Budokai-1-HD-Collection?style=flat-square)](LICENSE)
[![Stars](https://img.shields.io/github/stars/novapowers0/DBZ-Budokai-1-HD-Collection?style=flat-square&color=yellow)](https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection)
[![Built with](https://img.shields.io/badge/built%20with-ReXGlue-8A2BE2?style=flat-square)](https://github.com/rexglue/rexglue-sdk)

| | |
|---|---|
| Players | 1–2 (versus) |
| Platform | Windows |
| Engine | Xbox 360 (ReXGlue SDK) |
| Genre | 3D fighting |
| Version | v1.0.0 |

Copyright (c) 2026 **NovaPowers**. MIT License (see `LICENSE`).

> **Origin**: this project was **rebuilt from scratch** on ReXGlue. The
> [`WistfulHopes/DBZ1`](https://github.com/WistfulHopes/DBZ1) repository was used
> **only as a reference** (to understand the SDK API), **NOT as a base or code
> copy**. The launcher, mods, regions and tools are original work by
> **NovaPowers**.

---

## Legal notice

This project does not include the game. To play you must provide the files from
**your own legal copy**: the executable (`default.xex`) and the `data_*.afs` of
the region you use. This is the usual convention in the static-recompilation
community (e.g. `mstan/DragonBallZBuusFuryRecomp`): the code and launcher are
distributed, not the game content.

- `baserom.md` lists the exact identity of each file (sizes and SHA-256
  checksums) and how to extract them from your ISO.
- The recompiled code (`generated/`) is generated **locally** from your `.xex`
  and is not uploaded to the repository.

It is an unofficial, non-profit research and preservation project. It is not
affiliated with or endorsed by Bandai Namco, Shueisha, Toei Animation or any
Dragon Ball rights holder.

---

## How to play

1. Download the ZIP from **Releases** and extract it anywhere.
2. Put your legal copy's files next to `dbz1.exe`, like this:

   ```
   C:\Games\DBZ1\               C:\Games\DBZ1\
   ├── dbz1.exe                 ├── dbz1.exe
   ├── default.xex              └── assets\
   ├── us\ (and/or eu\)             ├── default.xex
                                    ├── us\ (and/or eu\)
   ```

   `default.xex` and the data folder can sit loose next to the executable or
   inside `assets\`. The launcher detects them automatically.
3. Run `dbz1.exe`.
4. In the launcher pick **Region** (USA / EU PAL), **Language**, **Video** and
   **Audio**, then press **Play**. Settings are remembered; if you tick *Skip
   launcher on boot*, later runs go straight to the game.

### Which files you need

- **USA**: into `us\` → `data_us.afs`, `data_sp.afs`, `data_fr.afs`,
  `adx_us.afs`, `data_yah.afs`.
- **EU/PAL**: into `eu\` → `data_en.afs`, `data_fr.afs`, `data_ge.afs`,
  `data_it.afs`, `data_sp.afs`, `adx_jp.afs`, `data_yah.afs`.

You only need the executable and your region's data, not the whole ISO. Use a
tool like `extract-xiso` (reads the Xbox 360 FATX filesystem) to extract them
from your legal ISO. You can verify the files against `baserom.md`.

---

## Repository layout

```
DBZ-Budokai-1-HD-Collection/
├── default.xex               # NOT included. Game executable
├── us/ · eu/                 # NOT included. Region data
├── assets/                   # NOT included. Alternative: default.xex + us/ · eu/
├── src/                      # Recompiler + launcher + mod system
│   ├── main.cpp              #   entry point, window, crash handler
│   ├── mods.cpp              #   mod system (AFS overlay)
│   ├── region.cpp            #   us/eu assets mount
│   ├── launcher/             #   launcher UI + model pipeline
│   └── ingame/               #   in-game menu (F10)
├── generated/                # NOT included. Code derived from your .xex
├── mod center hd/            # Python modding tools (own)
├── patches/                  # ReXGlue SDK patches (see its README)
├── mods/                     # User mods (empty)
├── tools/                    # xbcompress/xbdecompress + release scripts
├── docs/                     # Full documentation
├── CMakeLists.txt            # Build
├── baserom.md                # Required game files + how to extract them
└── LICENSE                   # MIT (NovaPowers)
```

---

## USA / EU regions

The USA and EU `.xex` files are **byte-identical** (the logical region lives in
the data). The launcher (*Video* tab → *Region*) or the `dbz1_region` cvar mounts
`assets/us` or `assets/eu`. Saves are shared across regions.

---

## Mods

Mods live in `mods\<name>\` (shipped empty) and replace AFS entries by overlay,
without touching the original AFS files:

```
mods/<mod>/us/data_sp.afs/<entry>/geom.bin   # entry override (2450 = model)
mods/<mod>/us/data_sp.afs/<entry>/tex.bin    # entry override (2451 = textures)
mods/<mod>/manifest.txt                      # metadata (name, author, version...)
mods/<mod>/.disabled                         # if present, the mod is OFF
```

They are managed from the launcher's **Mods** tab (with search, enable/disable,
edit manifest) or with the tools in `mod center hd/`. Guides in `docs/tutorials/`.

### Two levels of "mods"

1. **Apply/load existing mods** (Mods tab) — **always works**, no external
   dependencies. The runtime reads the `mods/` folder next to `assets/`.
2. **Create mods with the Model pipeline** (Mods tab → *Model pipeline*: *Scan
   characters*, *Port B3→B1* and *Swap B1→B1*) — **requires**:

   - **Python 3** installed and reachable as `python`.
   - The **game files** (`assets/`), because the pipeline extracts models from
     the real AFS archives.
   - For **Port B3→B1**, the **B3** `data_cmn.afs` (sibling folder
     `DBZ Budokai 3 HD Collection/us/` or the `DBZ3_ROOT` environment variable).

   The bundle already ships the toolchain (`mod center hd/` + `tools/`) but does
   **not** include Python. If *Scan characters* fails, check that `mod center
   hd/` and `tools/` are still next to `dbz1.exe`, that `python` is installed and
   that `assets/` has the AFS files. Pipeline log: `pipeline_cmd.log`.

### What the launcher does

- **Video**: region, language, internal resolution (1x–4x), fullscreen, VSync,
  anisotropic filtering, gamma, MSAA 2x, FXAA, frame cap, graphics backend
  (D3D12 / Vulkan) and FidelityFX upscaling (Bilinear / CAS / FSR / FSR2 / FSR3).
- **Audio**: master volume and output device.
- **Input**: deadzone, rumble and keyboard/mouse emulation (key remapping).
- **Mods**: enable/disable, manifest editing and the **Model pipeline**
  (character catalog, Port B3→B1 and Swap B1→B1).
- **Dev**: dev mode (F10 overlay), FPS counter and GPU diagnostic logging.

---

## Status

| Technique | Status |
|---|---|
| Native swap B1→B1 | ✅ Working (CHZ, Android 19) |
| Port B3 HD→B1 HD | ✅ Working (Dr. Gero, Dabura) |
| Port PS2→HD | 🔬 Viable — enters battle; model deformed by decimation |
| Moveset port (#ACM) | ❌ Not viable without full RE |
| Vulkan backend | 🧪 Experimental (slower; basis for Linux) |
| FSR2/FSR3 upscalers | 🧪 Experimental (synthetic temporal, per-frame) |
| Cutscene blackouts | 🔬 Diagnosed, non-blocking |

---

## v1.0.0 highlights

- **Revamped launcher (QoL)**: mod search, cached mod list, *Enable all* /
  *Disable all* / *Refresh* / *Open folder* buttons, colored type badges,
  alternating rows and automatic refresh after a port/swap.
- **Reproducible packaging**: `tools/make_release.ps1` builds the ZIP from
  `src/version.rc` (single source of truth for the version),
  `tools/verify_release.ps1` validates it before publishing and
  `tools/sync_github.ps1` syncs the project tree into `github/`.
- **`patches/`** distributed: the ReXGlue SDK patches the project needs, with
  its README and the apply/rebuild procedure.
- **Bilingual README** (ES/EN), `README_PRIMER_ARRANQUE.txt` and
  `MODDING_README.md` for the end user.
- **Model pipeline bundle** (`mod center hd/` + `tools/`) included in the
  release: mods work out of the box (see v0.5.1).
- **Vulkan [Experimental]** and **CAS sharpness** (see v0.5.0).
- Full per-version history in `RELEASE_README.md`.

---

## Building from source

You need a C++23 compiler, CMake ≥ 3.25 and the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) (`REXSDK_DIR` or a
`rexglue/` folder next to the project).

> First apply the runtime patches (`patches/`) onto your SDK copy, as explained
> in `patches/README.md`, and rebuild the runtime.

```
git clone --recurse-submodules https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection.git
cd DBZ-Budokai-1-HD-Collection

# 1) put your legal .xex in assets/default.xex
# 2) regenerate the code derived from the xex
cmake --build out/build/win-amd64-release --target dbz1_codegen
# 3) build
cmake -S . -B out/build/win-amd64-release --preset win-amd64-release
cmake --build out/build/win-amd64-release
# 4) run
out\build\win-amd64-release\dbz1.exe
```

The recompiled code (`generated/`) is derived from your `.xex` and is not
uploaded (see `generated/README.md` and `.gitignore`). The release package is
assembled by `tools/make_release.ps1`.

---

## Credits

- [ReXGlue](https://github.com/rexglue/rexglue-sdk) — recompilation tools.
- [WistfulHopes/DBZ1](https://github.com/WistfulHopes/DBZ1) — SDK API reference
  (not used as a base).
- Budokai modding community — tools and reference models.
- **NovaPowers** — author of the launcher, mod system and tools.
