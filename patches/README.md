# Parches del ReXGlue SDK

Este proyecto no distribuye el SDK [ReXGlue](https://github.com/rexglue/rexglue-sdk)
(es una dependencia externa). Los archivos de esta carpeta son **modificaciones
del runtime** que el proyecto *Budokai 1 HD* necesita en runtime, distribuidas
como archivos completos que replican el árbol del SDK. Están pensadas para
**ReXGlue 0.9.0**.

Copyright (c) 2026 **NovaPowers** (MIT).

## Cómo aplicar

1. Copia cada archivo de `patches/rexglue-sdk/…` sobre la misma ruta en tu copia
   del SDK (`<sdk>/src/…`, `<sdk>/include/…`).
2. Recompila el runtime y el plugin GPU:

   ```powershell
   cmake --build rexglue-sdk/out/build/win-amd64 --target rexruntime --config Release
   cmake --build rexglue-sdk/out/build/win-amd64 --target rexgpu-xenos --config Release
   Copy-Item rexglue-sdk/out/win-amd64/Release/rexruntime.dll out/build/win-amd64-release/
   Copy-Item rexglue-sdk/out/win-amd64/Release/rexgpu-xenos.dll out/build/win-amd64-release/
   ```

3. Los cambios en `src/ui/*` (FidelityFX/backends) requieren además el build con
   `-DREXGLUE_USE_D3D12=ON -DREXGLUE_USE_VULKAN=ON -DREXGLUE_ENABLE_FIDELITYFX=ON
   -DREXGLUE_FIDELITYFX_BACKEND=dx12` y copiar `amd_fidelityfx_dx12.dll` junto al
   exe (el runtime lo importa).

## Qué hacen estos cambios

### Sistema de mods (overlay AFS)

- **`src/filesystem/afs.cpp` + `include/rex/filesystem/afs.h`**: indexación de
  mods (`AfsFindModOverride`, `AfsFindModFileOverride`, `AfsListMods`,
  `AfsSetModEnabled`, `AfsResetModCache`, `AfsRegionFileName`) y caché negativa
  (`AfsContainerHasNoEntryOverrides`) para que el audio no sufra al buscar
  overrides inexistentes.
- **`src/filesystem/devices/host_path_entry.cpp`**: override de **archivo
  completo** (p. ej. un `.bin` de modelo).
- **`src/filesystem/devices/host_path_file.cpp`**: override **por entrada**
  (sirve el bin del mod al offset virtual correcto).
- **`src/filesystem/devices/host_path_device.cpp`** y
  **`src/filesystem/virtual_file_system.cpp`**: localización de la carpeta
  `mods/` (walk-up hasta el root del proyecto).

### Backend gráfico y escalado (v0.5.0)

- **`src/ui/rex_app.cpp`**: cvar `gpu_backend` (`auto`/`d3d12`/`vulkan`), se
  resuelve a `"any"` y se pasa a `LoadGpuPlugin(name, backend)`.
- **`src/system/gpu_plugin_loader.cpp`** + **`include/rex/system/gpu_plugin.h`**:
  `LoadGpuPlugin` acepta el backend y lo propaga al plugin.
- **`src/ui/CMakeLists.txt`** + presenters: guards FidelityFX por backend
  (`REX_HAS_FIDELITYFX_DX12` en `d3d12_presenter.cpp`, `REX_HAS_FIDELITYFX_VK`
  en `vulkan_presenter.cpp`; `presenter.cpp` común conserva el guard genérico).
- **`src/ui/presenter.cpp` + `include/rex/ui/presenter.h`**: cvars de presentación
  (`present_effect`, `present_fsr_quality_mode`, `present_cas_additional_sharpness`,
  `present_fsr_sharpness_reduction`).

### Ajustes del proyecto en el runtime

- **`src/system/dbz1_region_flag.cpp`** — cvar `dbz1_region` (monta `us`/`eu`).
- **`src/system/dbz1_audio_jp_flag.cpp`** — cvar `dbz1_audio_jp`.
- **`src/system/dbz1_diag_flags.cpp`** — cvar `dbz1_diag_logging` (log GPU).
- **`src/system/dbz1_gamma_flag.cpp`** — cvar `gamma_override`.
- **`src/system/anisotropic_flag.cpp`**, **`msaa_flag.cpp`**, **`vsync_flag.cpp`**
  — cvars de calidad consumidas por el plugin GPU.
- **`src/system/CMakeLists.txt`**, **`src/graphics/CMakeLists.txt`** — registro
  de los fuentes anteriores.
- **`src/kernel/xam/xam_info.cpp`**: integración del idioma del launcher con el
  idioma que el juego lee vía `XGetLanguage`.
- **`src/audio/sdl/sdl_audio_driver.cpp`**: `master_volume` y selección de
  dispositivo de salida desde el launcher.

> Si actualizas el SDK a una versión más nueva, estos parches deben re-portarse
> sobre la versión correspondiente (el sistema de archivos y los presenters
> cambian entre versiones).
