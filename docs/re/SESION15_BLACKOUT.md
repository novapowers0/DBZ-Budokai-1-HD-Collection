# SESIÓN 15 — Blackouts de cinemáticas: estado y plan definitivo

> Copyright (c) NovaPowers. Released under the MIT License. Firmado por NovaPowers.
> 2026-09.

## Resumen

Los *blackouts* (pantalla negra de ~4.5 s al entrar en combate, y en modo
historia / presentaciones / ataques definitivos) son el bug visual conocido del
proyecto. Este documento consolida **todo** lo investigado, descarta lo ya
probado y define la vía para resolverlos.

**Conclusión clave:** el fix de `clip_disable` que figuraba como "candidato
pendiente" **ya se probó y NO funcionó** (flag `dbz1_force_clip_disabled`,
revertido). La causa no es el recorte por frustum. La hipótesis con más
evidencia es el **resolve de render targets (EDRAM) msaa0↔msaa2**.

## Hechos consolidados (de `INVESTIGACION_BLACKOUT_DUELO.md`)

- Entrada a duelo = **240 frames (~4.5 s)** en negro puro; los menús solo 60.
- Cada píxel del RT del personaje es `0xFF000000` exacto (alpha=1, RGB=0):
  **uniforme de negro opaco** (un clear/pass de negro, no contenido parcial).
- Fase blackout: RT personaje msaa2 (`0x1F35F000`) y feed del presente
  (`0x1EFC7000`) = **0 %**. Fase combate: RT personaje 99 %.
- Los comandos del frame son **byte-idénticos** en ambas fases → no es
  compilación de shaders ni timing.
- El intro dibuja ~1000 veces con shaders de **bloom/glow + mesh skinned +
  aura** a `pitch=1280 msaa=0`; el combate usa otro shader (`A4A965C1`) a
  `pitch=640 msaa=2` con `clip_disable=1`.
- El intro usa `clip_disable=0` (frustum activo).
- En **Xenia el mismo juego SÍ muestra** la animación → es una diferencia del
  runtime de recompilación, no del juego.
- El runtime GPU es **compartido** con otros recomp (svr07/yukes v0.7.3 →
  command_processor/render_target_cache/texture_cache byte-idénticos a
  rexglue 0.9.0), pero el blackout **es específico de este juego**.

## Hipótesis descartadas (con datos)

| Hipótesis | Por qué |
|---|---|
| Recorte por frustum + `clip_disable=0` | **El fix se probó y no cambió nada** (`dbz1_force_clip_disabled`, revertido). Además, la rama `clip_disable=1` del SDK está pensada para draws screen-space, no 3D. |
| Double-present / 100 Hz | 45 fps + 180 draws/frame en ambas fases. |
| Compilación async de shaders | Determinista en cada duelo. |
| Bug del runtime GPU compartido | Otros recomp con el mismo runtime no lo tienen. |
| Fade por constantes de shader | `psC` idénticas blackout vs combate. |
| DXBC→DXIL / blend / alpha | ucode correcto; idénticos al combate. |

## Hipótesis viva: resolve de EDRAM (msaa0↔msaa2)

El doc original apunta a que *"el contenido 1280/msaa0 no se resuelve al RT que
se presenta"*. El intro renderiza a un RT de 1280 msaa0 y el presente resuelve
desde un RT msaa2; el combate coincide en el camino. Si el resolve msaa0→msaa2
(o el de la textura de bloom) falla, el resultado es un negro opaco.

Candidatos del SDK que controlan ese camino (cvars del plugin GPU):

- `direct_host_resolve`
- `pre_mask_resolve_l2_block`
- `mrt_edram_used_range_clamp_to_min`
- `gamma_render_target_as_unorm16`
- `native_2x_msaa` (ya expuesto como **MSAA 2x** en la pestaña Video)

## Herramientas añadidas (v1.0.0)

En la pestaña **Dev → "Experimental renderer (blackout testing)"** hay 4
interruptores que se forwardean a los cvars del SDK en `ApplyUserSettingsToSdk`
(por nombre). **Prueba UNO a la vez**, pulsa Play y entra en un duelo:

1. `Direct host resolve` → off
2. `Pre-mask resolve L2 block` → off
3. `Clamp MRT EDRAM range to min` → off
4. `Gamma render targets as UNORM16` → off
5. En **Video**, `MSAA 2x` → off

Cuando uno elimine el blackout, ese es el camino a corregir en el runtime (y el
cambio se puede fijar por defecto para este juego).

## Cómo capturar datos (si ningún toggle lo arregla)

1. Activa **Dev → GPU diagnostic logging** (`dbz1_diag_logging`); escribe
   `dbz1_gpu_diag.log` con el contenido de los RTs por frame.
2. Entra en un duelo, espera al combate y sal.
3. Compara la fase blackout vs combate: RT del personaje (`0x1F35F000`), feed
   del presente (`0x1EFC7000`), y la cadena de resolve involucrada.

La instrumentación por-draw (prim/idx/IB, `clip_disable`, viewport, rango de
constantes VS) que usa el proyecto hermano B3 para sus ports es la metodología a
replicar si hace falta bajar al detalle de un draw concreto.

## Por qué no está "resuelto" todavía

El blackout es un **problema de RE del renderer** (traducción/replay de comandos
Xenos), no de lógica de juego. Resolverlo del todo requiere o bien aislar el
toggle del SDK que lo provoca (la vía barata, disponible ya) o instrumentar el
runtime y tracear la cadena de resolve. El proyecto hermano B3 **no lo ha
resuelto** (su RE de draw es de ports de malla), así que no hay una solución
lista que portar: hay que diagnosticarlo aquí.
