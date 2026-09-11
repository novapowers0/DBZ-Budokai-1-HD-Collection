# DBZ Budokai 1 HD Collection — Mods y toolkit

Este documento resume el sistema de mods y las herramientas incluidas en el
paquete de release. Copyright (c) 2026 **NovaPowers** (MIT).

## Qué incluye el paquete

- `mod center hd/` — toolchain del **Model pipeline** (subset runtime):
  - `launcher_mod_pipeline.py` — orquestador (catálogo, port, swap).
  - `paths.py` — rutas portables (AFS, tools, proyecto B3).
  - `characters_db.py` — catálogo maestro de personajes (B1 HD, B3 HD, B1 PS2).
  - `skin_colors.py` — tabla curada de colores de piel (tintado automático).
  - `swaps/swap_b1.py` — swaps B1→B1.
  - `conversores/install_b3_to_b1.py` + `port_b3_to_b1_v2.py` — port B3 HD→B1 HD.
  - `analizadores/extract_amb_awo.py` — extraer #AWO+#AZT de un #AMB.
  - `cache/characters.cat` — catálogo precargado (109 B1 + 183 B3).
- `tools/` — `xbcompress.exe`, `xbdecompress.exe` + DLLs (MSVCP71, MSVCR71,
  xbdm) que el pipeline usa para la compresión LZX.

## Cómo funcionan los mods

Un mod es una carpeta `mods/<nombre>/` con overrides por entrada del AFS:

```
mods/<mod>/us/data_sp.afs/2450/geom.bin   # modelo (geometría)
mods/<mod>/us/data_sp.afs/2451/tex.bin    # texturas
mods/<mod>/manifest.txt                   # metadatos
mods/<mod>/.disabled                      # si existe, el mod está OFF
```

El override se escribe en **todos** los `data_*.afs` de personaje para que
funcione en cualquier región/idioma. Se activa/desactiva desde la pestaña
**Mods** del launcher (o borrando/creando `.disabled`).

## Model pipeline (crear mods)

En el launcher, pestaña **Mods → Model pipeline**:

- **Scan characters** — genera el catálogo de personajes (tarda ~1 min). Los
  AFS se autodetectan en `assets/` o se eligen con "Buscar".
- **Port B3 → B1** — trae un modelo de *Budokai 3 HD* al *Budokai 1 HD*.
- **Swap B1 → B1** — cambia un modelo por otro del propio *Budokai 1 HD*.

### Qué hace falta

- **Python 3** instalado y accesible como `python` (el paquete NO lo incluye).
- Los **archivos del juego** (`assets/`).
- Para **Port B3→B1**: el `data_cmn.afs` del B3 (carpeta hermana
  `DBZ Budokai 3 HD Collection/us/`, o la variable `DBZ3_ROOT`).

El pipeline comprime, valida que el bin quepa en el slot destino y solo entonces
crea el mod (evita mods rotos que crashean el juego).

## Instalar un mod descargado

```
mods\
└── mi_mod\
    ├── manifest.txt
    └── us\data_sp.afs\2450\geom.bin
```

Copia la carpeta dentro de `mods\` y actívala en la pestaña Mods.

## Nota sobre las herramientas

El paquete de release lleva el **subset runtime** de `mod center hd/`. El
repositorio incluye además las herramientas de análisis/RE (`analizadores/`,
`exportadores/`, `parsers/`) para quien quiera trastear con los formatos.
