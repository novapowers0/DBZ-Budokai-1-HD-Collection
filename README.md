# DBZ Budokai 1 HD Collection

[English](README_EN.md) · Español

Un port de *Dragon Ball Z: Budokai HD Collection* (Xbox 360) a PC, hecho con el
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). El código PowerPC del
juego se recompila de forma estática y queda integrado en un único ejecutable
con su propio launcher y sistema de mods. **No es un emulador**: el juego corre
nativo en Windows.

[![Release](https://img.shields.io/github/v/release/novapowers0/DBZ-Budokai-1-HD-Collection?sort=semver&style=flat-square&color=orange&label=Release)](https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection/releases/latest)
[![Plataforma](https://img.shields.io/badge/Plataforma-Windows-0078D6?style=flat-square)](https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection/releases/latest)
[![Licencia](https://img.shields.io/github/license/novapowers0/DBZ-Budokai-1-HD-Collection?style=flat-square)](LICENSE)
[![Estrellas](https://img.shields.io/github/stars/novapowers0/DBZ-Budokai-1-HD-Collection?style=flat-square&color=yellow)](https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection)
[![Built with](https://img.shields.io/badge/built%20with-ReXGlue-8A2BE2?style=flat-square)](https://github.com/rexglue/rexglue-sdk)

| | |
|---|---|
| Jugadores | 1–2 (versus) |
| Plataforma | Windows |
| Motor | Xbox 360 (ReXGlue SDK) |
| Género | Lucha 3D |
| Versión | v1.0.0 |

Copyright (c) 2026 **NovaPowers**. Licencia MIT (ver `LICENSE`).

> **Origen**: este proyecto se **rehízo desde cero** sobre ReXGlue. El
> repositorio [`WistfulHopes/DBZ1`](https://github.com/WistfulHopes/DBZ1) se tomó
> **solo como referencia** (para entender la API del SDK), **NO como base ni
> copia de código**. El launcher, los mods, las regiones y las herramientas son
> trabajo original de **NovaPowers**.

---

## Aviso legal

Este proyecto no incluye el juego. Para jugar necesitas aportar los archivos de
**tu copia legal**: el ejecutable (`default.xex`) y los `data_*.afs` de la
región que uses. Es la convención habitual en la comunidad de recompilación
estática (por ejemplo `mstan/DragonBallZBuusFuryRecomp`): se distribuye el
código y el launcher, no el contenido del juego.

- En `baserom.md` está la identidad exacta de cada archivo (tamaños y checksums
  SHA-256) y cómo extraerlos de tu ISO.
- El código recompilado (`generated/`) se genera **localmente** a partir de tu
  `.xex` y no se sube al repositorio.

Es un proyecto no oficial, sin ánimo de lucro, de investigación y preservación.
No tiene relación con Bandai Namco, Shueisha, Toei Animation ni ningún titular
de los derechos de Dragon Ball.

---

## Cómo jugar

1. Descarga el ZIP de **Releases** y descomprímelo donde quieras.
2. Pon junto a `dbz1.exe` los archivos de tu copia legal, así:

   ```
   C:\Juegos\DBZ1\              C:\Juegos\DBZ1\
   ├── dbz1.exe                 ├── dbz1.exe
   ├── default.xex              └── assets\
   ├── us\ (y/o eu\)                ├── default.xex
                                    ├── us\ (y/o eu\)
   ```

   El `default.xex` y la carpeta de datos pueden ir sueltos junto al ejecutable
   o dentro de `assets\`. El launcher lo detecta solo.
3. Ejecuta `dbz1.exe`.
4. En el launcher elige **Región** (USA / EU PAL), **Idioma**, **Vídeo** y
   **Audio**, y pulsa **Play**. El launcher recuerda la configuración; si marcas
   *Skip launcher on boot*, los siguientes arranques van directos al juego.

### Qué archivos necesitas

- **USA**: a `us\` → `data_us.afs`, `data_sp.afs`, `data_fr.afs`, `adx_us.afs`,
  `data_yah.afs`.
- **EU/PAL**: a `eu\` → `data_en.afs`, `data_fr.afs`, `data_ge.afs`,
  `data_it.afs`, `data_sp.afs`, `adx_jp.afs`, `data_yah.afs`.

Solo necesitas el ejecutable y los datos de tu región, no toda la ISO. Para
extraerlos de tu ISO legal usa una herramienta tipo `extract-xiso` (lee el
sistema de archivos FATX de Xbox 360). Puedes verificar los archivos contra
`baserom.md`.

---

## Estructura del repositorio

```
DBZ-Budokai-1-HD-Collection/
├── default.xex               # NO incluido. Ejecutable del juego
├── us/ · eu/                 # NO incluido. Datos de región
├── assets/                   # NO incluido. Alternativa: default.xex + us/ · eu/
├── src/                      # Recompilador + launcher + sistema de mods
│   ├── main.cpp              #   entrada, ventana, gestor de crash
│   ├── mods.cpp              #   sistema de mods (overlay AFS)
│   ├── region.cpp            #   montaje de assets us/eu
│   ├── launcher/             #   interfaz del launcher + pipeline de modelos
│   └── ingame/               #   menú in-game (F10)
├── generated/                # NO incluido. Código derivado de tu .xex
├── mod center hd/            # Herramientas Python de modding (propias)
├── patches/                  # Parches del ReXGlue SDK (ver su README)
├── mods/                     # Mods de usuario (vacía)
├── tools/                    # xbcompress/xbdecompress + scripts de release
├── docs/                     # Documentación completa
├── CMakeLists.txt            # Build
├── baserom.md                # Archivos del juego requeridos + cómo extraerlos
└── LICENSE                   # MIT (NovaPowers)
```

---

## Regiones USA / EU

Los `.xex` USA y EU son **byte-idénticos** (la región lógica vive en los datos).
El launcher (pestaña *Video* → *Region*) o el cvar `dbz1_region` montan
`assets/us` o `assets/eu`. El guardado es compartido entre regiones.

---

## Mods

Los mods viven en `mods\<nombre>\` (la carpeta se distribuye vacía) y reemplazan
entradas del AFS por overlay, sin tocar los AFS originales:

```
mods/<mod>/us/data_sp.afs/<entrada>/geom.bin   # override de una entrada (2450 = modelo)
mods/<mod>/us/data_sp.afs/<entrada>/tex.bin    # override de una entrada (2451 = texturas)
mods/<mod>/manifest.txt                        # metadatos (nombre, autor, versión...)
mods/<mod>/.disabled                           # si existe, el mod está OFF
```

Se gestionan visualmente desde la pestaña **Mods** del launcher (con buscador,
activar/desactivar, editar manifest) o con las herramientas de `mod center hd/`.
Guías en `docs/tutoriales/`.

### Dos niveles de "mods"

1. **Aplicar/cargar mods ya creados** (pestaña Mods) — **funciona siempre**, sin
   dependencias externas. El runtime lee la carpeta `mods/` junto a `assets/`.
2. **Crear mods con el Model pipeline** (pestaña Mods → *Model pipeline*:
   *Scan characters*, *Port B3→B1* y *Swap B1→B1*) — **requiere**:

   - **Python 3** instalado y accesible como `python`.
   - Los **archivos del juego** (`assets/`), porque el pipeline extrae los
     modelos de los AFS reales.
   - Para **Port B3→B1**, el `data_cmn.afs` del **B3** (carpeta hermana
     `DBZ Budokai 3 HD Collection/us/` o variable de entorno `DBZ3_ROOT`).

   El bundle ya trae la toolchain (`mod center hd/` + `tools/`), pero **no**
   incluye Python. Si *Scan characters* falla, revisa que `mod center hd/` y
   `tools/` sigan junto a `dbz1.exe`, que `python` esté instalado y que
   `assets/` tenga los AFS. Log del pipeline: `pipeline_cmd.log`.

### Qué hace el launcher

- **Video**: región, idioma, resolución interna (1x–4x), fullscreen, VSync,
  anisotrópico, gamma, MSAA 2x, FXAA, frame cap, backend gráfico (D3D12 /
  Vulkan) y escalado FidelityFX (Bilinear / CAS / FSR / FSR2 / FSR3).
- **Audio**: volumen maestro y dispositivo de salida.
- **Input**: deadzone, vibración y emulación teclado/ratón (remapeo de teclas).
- **Mods**: activar/desactivar, editar manifest y el **Model pipeline**
  (catálogo de personajes, Port B3→B1 y Swap B1→B1).
- **Dev**: modo dev (overlay F10), contador de FPS y logging de diagnóstico GPU.

---

## Estado

| Técnica | Estado |
|---|---|
| Swap nativo B1→B1 | ✅ Funcional (CHZ, Android 19) |
| Port B3 HD→B1 HD | ✅ Funcional (Dr. Gero, Dabura) |
| Port PS2→HD | 🔬 Viable — entra en combate; modelo deforme por decimación |
| Port de movesets (#ACM) | ❌ No viable sin RE completa |
| Backend Vulkan | 🧪 Experimental (más lento; base para Linux) |
| Upscalers FSR2/FSR3 | 🧪 Experimentales (temporales sintéticos, por-frame) |
| Blackouts de cinemáticas | 🔬 Diagnosticados, no bloquean |

---

## Novedades de v1.0.0

- **Launcher renovado (QoL)**: buscador de mods, caché de la lista, botones
  *Activar todos* / *Desactivar todos* / *Refrescar* / *Abrir carpeta*, badges de
  tipo con color, filas alternas y refresco automático tras un port/swap.
- **Empaquetado reproducible**: `tools/make_release.ps1` monta el ZIP desde
  `src/version.rc` (fuente única de verdad de la versión),
  `tools/verify_release.ps1` lo valida antes de publicar y
  `tools/sync_github.ps1` sincroniza el árbol del proyecto hacia `github/`.
- **`patches/`** distribuido: los parches del ReXGlue SDK que necesita el
  proyecto, con su README y el procedimiento de aplicación/recompilación.
- **README bilingüe** (ES/EN), `README_PRIMER_ARRANQUE.txt` y
  `MODDING_README.md` para el usuario final.
- **Bundle del Model pipeline** (`mod center hd/` + `tools/`) incluido en el
  release: los mods funcionan out-of-the-box (ver v0.5.1).
- **Vulkan [Experimental]** y **nitidez CAS** (ver v0.5.0).
- Historial completo por versión en `RELEASE_README.md`.

---

## Compilar desde el código

Necesitas un compilador C++23, CMake ≥ 3.25 y el
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) (`REXSDK_DIR` o una carpeta
`rexglue/` junto al proyecto).

> Aplica primero los parches del runtime (`patches/`) sobre tu copia del SDK,
> tal y como explica `patches/README.md`, y recompila el runtime.

```
git clone --recurse-submodules https://github.com/novapowers0/DBZ-Budokai-1-HD-Collection.git
cd DBZ-Budokai-1-HD-Collection

# 1) pon tu .xex legal en assets/default.xex
# 2) regenera el código derivado del xex
cmake --build out/build/win-amd64-release --target dbz1_codegen
# 3) compila
cmake -S . -B out/build/win-amd64-release --preset win-amd64-release
cmake --build out/build/win-amd64-release
# 4) ejecuta
out\build\win-amd64-release\dbz1.exe
```

El código recompilado (`generated/`) se deriva de tu `.xex` y no se sube (ver
`generated/README.md` y `.gitignore`). La estructura del paquete de release la
monta `tools/make_release.ps1`.

---

## Créditos

- [ReXGlue](https://github.com/rexglue/rexglue-sdk) — herramientas de
  recompilación.
- [WistfulHopes/DBZ1](https://github.com/WistfulHopes/DBZ1) — referencia de la
  API del SDK (no usado como base).
- Comunidad de modding de Budokai — herramientas y modelos de referencia.
- **NovaPowers** — autor del launcher, el sistema de mods y las herramientas.
