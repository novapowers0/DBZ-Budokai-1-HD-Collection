PRIMER ARRANQUE - DBZ Budokai 1 HD Collection
=============================================

Este paquete NO incluye el juego. Necesitas aportar los archivos de tu copia
legal. Sigue estos pasos.

------------------------------------------------------------
PASO 1 - Coloca los archivos del juego
------------------------------------------------------------

Pon junto a dbz1.exe el ejecutable del juego y la carpeta de datos de tu region.
Valen estas dos disposiciones (el launcher las detecta solo):

    C:\Juegos\DBZ1\              C:\Juegos\DBZ1\
    ├── dbz1.exe                 ├── dbz1.exe
    ├── default.xex              └── assets\
    ├── us\ (y/o eu\)                ├── default.xex
                                     ├── us\ (y/o eu\)

Archivos necesarios:

  USA      -> us\  data_us.afs, data_sp.afs, data_fr.afs, adx_us.afs, data_yah.afs
  EU/PAL   -> eu\  data_en.afs, data_fr.afs, data_ge.afs, data_it.afs,
                   data_sp.afs, adx_jp.afs, data_yah.afs

Para extraerlos de tu ISO legal usa una herramienta tipo extract-xiso.
En baserom.md tienes los tamanos y checksums SHA-256 de cada archivo.

------------------------------------------------------------
PASO 2 - Ejecuta y configura
------------------------------------------------------------

Ejecuta dbz1.exe. En el launcher elige Region, Idioma, Video y Audio, y pulsa
Play. La configuracion se guarda en dbz1_user.toml y se recuerda.

Si marcas "Skip launcher on boot", los siguientes arranques van directos al
juego (puedes volver al launcher con F4 mientras juegas).

------------------------------------------------------------
PASO 3 - Mods (opcional)
------------------------------------------------------------

Los mods ya creados se aplican solos desde la pestana Mods (activar/desactivar).
La carpeta mods\ se distribuye vacia.

Crear mods (Port B3->B1 / Swap B1->B1) desde la pestana Mods -> Model pipeline
requiere Python 3 instalado. El paquete ya incluye las herramientas
(mod center hd\ + tools\), pero NO Python.

------------------------------------------------------------
SOLUCION DE PROBLEMAS
------------------------------------------------------------

- El juego no arranca / pantalla negra al inicio:
  comprueba que default.xex y us\ (o eu\) estan en su sitio.

- "No se encuentran los archivos del juego":
  usa "Buscar" en el launcher o coloca los archivos como en el PASO 1.

- El Model pipeline no encuentra personajes:
  comprueba que python esta instalado y que las carpetas mod center hd\ y
  tools\ siguen junto a dbz1.exe. Mira pipeline_cmd.log.

- Los mods no se ven en combate:
  activa el mod en la pestana Mods (debe estar ON) y reinicia el juego.

- Pantallas en negro cortas en algunas cinematicas (blackouts):
  es un bug conocido y no bloquea; el juego continua despues.

Logs: carpeta logs\ junto al ejecutable.
Mas informacion: RELEASE_README.md y docs\.
