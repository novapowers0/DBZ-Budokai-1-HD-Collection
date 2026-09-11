# Documentación — DBZ Budokai 1 HD Collection

> Copyright (c) 2026 **NovaPowers** (MIT). Última actualización: 2026-09.

Índice maestro de la documentación técnica del proyecto. Si vienes nuevo,
empieza por el **RESUMEN DE 30 SEGUNDOS**.

## ÍNDICE

| Carpeta | Contenido |
|---|---|
| [`re/`](re/) | Ingeniería inversa de formatos y sesiones de trabajo (autoritativo). |
| [`planes/`](planes/) | Hojas de ruta y planes de trabajo. |
| [`tutoriales/`](tutoriales/) | Guías para crear/instalar mods y metodología de swaps. |
| [`referencias/`](referencias/) | Tablas personajes→bins y referencias del SDK. |
| [`estado/`](estado/) | Estado y viabilidad de líneas de trabajo. |

### Documentos clave

- **Formatos HD (autoritativo)**: [`re/INVESTIGACION_FORMATO_B1_HD.md`](re/INVESTIGACION_FORMATO_B1_HD.md),
  [`re/ESTRUCTURA_AWG_B1.md`](re/ESTRUCTURA_AWG_B1.md),
  [`re/ESTRUCTURA.md`](re/ESTRUCTURA.md) y `AGENTS.md` (§ FORMATO HD).
- **Mods / swaps**: [`tutoriales/MODEL_SWAPS_METODOLOGIA.md`](tutoriales/MODEL_SWAPS_METODOLOGIA.md),
  [`tutoriales/FORMATO_MODS.md`](tutoriales/FORMATO_MODS.md),
  [`re/SESION9_MODEL_SWAPS_B1_B1.md`](re/SESION9_MODEL_SWAPS_B1_B1.md),
  [`re/SESION10_PORT_B3_B1_FUNCIONAL.md`](re/SESION10_PORT_B3_B1_FUNCIONAL.md),
  [`re/SESION11_PORT_PS2_METODOLOGIA.md`](re/SESION11_PORT_PS2_METODOLOGIA.md).
- **Movesets/animaciones**: [`re/ANIMACIONES_MOVESETS_HD.md`](re/ANIMACIONES_MOVESETS_HD.md).
- **Render/gráficos**: [`re/INVESTIGACION_BLACKOUT_DUELO.md`](re/INVESTIGACION_BLACKOUT_DUELO.md),
  [`re/SESION13_VULKAN_FSR.md`](re/SESION13_VULKAN_FSR.md).
- **Referencias**: [`referencias/PERSONAJES_BINS.md`](referencias/PERSONAJES_BINS.md).
- **Planes**: [`planes/HOJA_DE_RUTA.md`](planes/HOJA_DE_RUTA.md),
  [`planes/PLAN_PORTS_FUNCIONALES.md`](planes/PLAN_PORTS_FUNCIONALES.md),
  [`planes/PLAN_QOL_WIDESCREEN_LAUNCHER.md`](planes/PLAN_QOL_WIDESCREEN_LAUNCHER.md).

## RESUMEN DE 30 SEGUNDOS

- **Qué es**: recompilación estática de *DBZ Budokai HD Collection* (Xbox 360)
  a PC con ReXGlue. Un solo `dbz1.exe` con launcher y sistema de mods.
- **Jugar**: aporta `default.xex` + `us/` o `eu/` junto al exe (ver
  `README.md` y `README_PRIMER_ARRANQUE.txt`).
- **Mods**: overlays por entrada del AFS, sin repackar. Se activan en la
  pestaña Mods; se crean con el Model pipeline (Port B3→B1 / Swap B1→B1).
- **Estado**: swap B1→B1 y port B3→B1 funcionales; port PS2→HD viable pero
  deforme; blackouts de cinemáticas diagnosticados y no bloqueantes.

## PUNTOS CLAVE DEL PROYECTO

1. **Vértice HD = 44 B** (`pos`, `weight`, `bone`, `nrm`, `0xFFFFFFFF`, `blend`,
   `uv`) y los offsets del header AWG0 son **relativos al AWG0**.
2. El runtime HD dibuja con el **IB/mesh group del bin instalado**: instalar un
   bin completo de otro personaje B1 funciona 100% si su **textura es del mismo
   personaje** (el mismatch de tex ⇒ crash `0xC0000005`).
3. El comprimido de un mod **debe caber en el `entry_size` del slot**; si no,
   truncación ⇒ crash (el pipeline ahora lo valida y falla claro).
4. Un **port B3→B1** pone todas las mesh parts no-sombra en `0x11BD` y tiñe la
   piel gris con `--tint-skin` (tabla `skin_colors.py`).
5. El renderer es **replay de comandos Xenos** (sin G-buffer): FSR2/FSR3
   temporales no tienen depth/motion reales (experimentales).
6. Documentación de detalle y lecciones en `AGENTS.md` (raíz del repo).
