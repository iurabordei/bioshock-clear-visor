# Clear Visor

**ReShade add-on for BioShock Legacy Edition (Steam) that removes the Big Daddy diving-suit helmet overlay**, the black porthole frame and the glass around it, near the end of the game: Point Prometheus, Proving Grounds and the final fight.

It is **not** a visual preset. ReShade is only used as a loader. No effects, shaders or lighting changes are applied. The add-on simply skips the few draw calls that belong to the helmet mesh, so the rest of the image is exactly the vanilla one.

*[Español más abajo](#español)*

| Before | After |
|---|---|
| ![before](docs/before.jpg) | ![after](docs/after.jpg) |

## Requirements

- **BioShock Legacy Edition / BioShock Remastered**, Steam version (`Build\Final\BioshockHD.exe`, 32-bit, DirectX 11).
- **ReShade 6.x "with full add-on support"** from the official site <https://reshade.me>. Version 6.9.0 was tested.

## Installation

1. Install ReShade *with full add-on support*:
   - choose `Build\Final\BioshockHD.exe`;
   - pick **DirectX 10/11/12**;
   - when it asks for effect packages, **uncheck everything**, because no effects are needed.
2. Copy `BS1LE_ClearVisor.addon32` and `BS1LE_ClearVisor.ini` into `...\BioShock Remastered\Build\Final\`.
3. Start the game. The helmet overlay is hidden automatically. **F7** toggles it on and off.

To uninstall, delete the two files. To also remove ReShade, run its setup again and choose Uninstall.

## Compatibility

- Tested on the Steam Legacy Edition with Ultimate ASI Loader + Aiming Tweaks, Deep Pockets, HD Texture Pack, Enemy Behavior Fix and Reflective Water installed.
- Tested in Point Prometheus. The final fight has not been tested yet. Reports are welcome.
- The game rebinds **F8 = Quick Save** and **F9 = Quick Load**, so the add-on never uses those keys.

## How it works

Instead of hiding whole shaders, which breaks lighting and colours because the helmet shares shaders with the world, Clear Visor identifies the helmet's own draw calls:

- **Rule 0** finds the helmet frame by pixel shader hash and draw signature. It also learns which index buffer holds the helmet mesh.
- **Rules 1–2**, together with `MatchHelmetMesh=1`, hide every other pass drawn from that same mesh range: the visor glass and the extra lighting passes, whatever shader the current area uses.

### Adding rules (advanced)

If some part of the helmet still shows up somewhere:

1. Press **End**. One frame of draw calls is written to `BS1LE_ClearVisor.log`.
2. Press **PageDown/PageUp** to test-hide each draw signature from that dump, one at a time.
3. When the leftover disappears, press **F11**. The signature is saved as a new `RuleN` in the `.ini`.

## Building

Requires a 32-bit (i686) C++17 compiler, for example [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw), and the ReShade add-on headers (`include/` folder of [crosire/reshade](https://github.com/crosire/reshade) at tag `v6.9.0`):

```
git clone --depth 1 --branch v6.9.0 https://github.com/crosire/reshade reshade-src
i686-w64-mingw32-clang++ -std=c++17 -O2 -shared -static -Ireshade-src/include -o BS1LE_ClearVisor.addon32 src/clearvisor.cpp
```

## Credits

- Idea inspired by the original *Helmet Toggle* mod for BioShock (2007) on Nexus Mods.
- [ReShade](https://reshade.me) by crosire, add-on API.

## AI-assisted development

This mod was developed with AI assistance. The code, the draw-call analysis (finding which draws belong to the helmet) and this README were produced by **Claude Opus 5.5** (Anthropic), working in **Claude Code**, under the direction of the author, who tested it in game and reviewed the results. AI-generated code can contain mistakes: please report any problem in the Issues.

## Disclaimer

Unofficial fan-made mod. Not affiliated with, or endorsed by, 2K Games or Take-Two Interactive. BioShock is a trademark of Take-Two Interactive Software, Inc. This repository contains no game files.

---

## Español

**Add-on de ReShade para BioShock Legacy Edition (Steam) que quita la escafandra de Big Daddy**: el marco negro del ojo de buey y el cristal de alrededor, en la parte final del juego (Point Prometheus, Proving Grounds y la pelea final).

**No** es un preset gráfico. ReShade solo se usa como cargador y no aplica efectos, shaders ni cambios de iluminación. El add-on salta los pocos dibujos que pertenecen a la escafandra, así que el resto de la imagen queda igual que el juego original.

### Requisitos

- **BioShock Legacy Edition / Remastered** de Steam (32 bits, DirectX 11).
- **ReShade 6.x "with full add-on support"** desde la web oficial <https://reshade.me>. Probado con la 6.9.0.

### Instalación

1. Instala ReShade *with full add-on support*:
   - elige `Build\Final\BioshockHD.exe`;
   - escoge **DirectX 10/11/12**;
   - **no marques ningún paquete de efectos**.
2. Copia `BS1LE_ClearVisor.addon32` y `BS1LE_ClearVisor.ini` en `...\BioShock Remastered\Build\Final\`.
3. Arranca el juego. La escafandra se oculta sola. **F7** la activa y la desactiva.

Para desinstalarlo, borra esos dos archivos.

### Notas

- Probado en Point Prometheus. La pelea final aún no se ha probado.
- En el juego **F8 es guardado rápido y F9 es carga rápida**; el add-on no usa esas teclas.
- Si en alguna zona aparece algún resto de la escafandra:
  1. Pulsa **Fin** para volcar los dibujos de un fotograma al log.
  2. Pulsa **AvPág/RePág** para probar a ocultar cada firma, de una en una.
  3. Pulsa **F11** para guardar la que lo quita.

### Desarrollo asistido por IA

Este mod se ha desarrollado con ayuda de IA. El código, el análisis de los dibujos (qué draws pertenecen a la escafandra) y este README los ha generado **Claude Opus 5.5** (Anthropic), trabajando en **Claude Code**, bajo la dirección del autor, que lo ha probado en el juego y ha revisado el resultado. El código generado por IA puede contener errores: si encuentras alguno, abre un Issue.

### Aviso legal

Mod no oficial hecho por fans, sin relación con 2K Games ni Take-Two Interactive ni respaldo de ninguna de las dos. BioShock es una marca de Take-Two Interactive Software, Inc. El repositorio no contiene archivos del juego.
