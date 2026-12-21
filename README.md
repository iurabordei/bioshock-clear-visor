# Clear Visor

**ReShade add-on for BioShock that removes the Big Daddy diving-suit helmet overlay**, the black porthole frame and the glass around it, near the end of the game: Point Prometheus, Proving Grounds and the final fight.

It works with both **BioShock Legacy Edition / Remastered** and the **original BioShock (2007)**.

It is **not** a visual preset. ReShade is only used as a loader. No effects, shaders or lighting changes are applied. The add-on simply skips the few draw calls that belong to the helmet mesh, so the rest of the image is exactly the vanilla one.

*[Español más abajo](#español)*

| Before | After |
|---|---|
| ![before](docs/before.jpg) | ![after](docs/after.jpg) |

## Downloads

Get the zip for your game from the [Releases](../../releases) page:

| Game | Zip | Rules file in this repo |
|---|---|---|
| BioShock Legacy Edition / Remastered (Steam, DirectX 11) | `ClearVisor-<version>-Legacy.zip` | [`dist/legacy/`](dist/legacy/BS1LE_ClearVisor.ini) |
| Original BioShock 2007 (Steam, DirectX 9) | `ClearVisor-<version>-Original2007.zip` | [`dist/original-2007/`](dist/original-2007/BS1LE_ClearVisor.ini) |

Both zips contain the same add-on (`BS1LE_ClearVisor.addon32`). Only the `.ini` with the helmet rules is different, because each game draws the helmet with different shaders. The `BS1LE_` file name is kept for both games so existing installs keep working.

## Requirements

- **ReShade 6.x "with full add-on support"** from the official site <https://reshade.me>. Version 6.9.0 was tested.
- One of the two games, Steam version (32-bit).

## Installation

### BioShock Legacy Edition / Remastered

1. Install ReShade *with full add-on support*:
   - choose `...\BioShock Remastered\Build\Final\BioshockHD.exe`;
   - pick **DirectX 10/11/12**;
   - when it asks for effect packages, **uncheck everything**, because no effects are needed.
2. Copy `BS1LE_ClearVisor.addon32` and `BS1LE_ClearVisor.ini` from the **Legacy** zip into `...\BioShock Remastered\Build\Final\`.
3. Start the game. The helmet overlay is hidden automatically. **F7** toggles it on and off.

### Original BioShock (2007)

1. Install ReShade *with full add-on support*:
   - choose `...\Bioshock\Builds\Release\Bioshock.exe`;
   - pick **Direct3D 9**. ReShade installs itself as `d3d9.dll`;
   - **uncheck every effect package**.
2. Copy `BS1LE_ClearVisor.addon32` and `BS1LE_ClearVisor.ini` from the **Original2007** zip into `...\Bioshock\Builds\Release\`.
3. Start the game. **F7** toggles the helmet on and off.

To uninstall, delete the two files. To also remove ReShade, run its setup again and choose Uninstall.

## Compatibility

- **Legacy Edition:** tested on Steam with Ultimate ASI Loader + Aiming Tweaks, Deep Pockets, HD Texture Pack, Enemy Behavior Fix and Reflective Water installed. Tested in Point Prometheus.
- **Original 2007:** tested on Steam, version 1.1, DirectX 9 renderer, in Proving Grounds. The DirectX 10 renderer has not been tested.
- The final fight has not been tested yet in either game. Reports are welcome.
- Both games bind **F8 = Quick Save** and **F9 = Quick Load**, so the add-on never uses those keys.

## How it works

Instead of hiding whole shaders, which breaks lighting and colours because the helmet shares shaders with the world, Clear Visor identifies the helmet's own draw calls:

- The first rule finds the helmet frame by pixel shader hash and draw signature (index count + first index). It also learns which index buffer holds the helmet mesh.
- The other rules, together with `MatchHelmetMesh=1`, hide every other pass drawn from that same mesh range: the visor glass and the extra lighting passes, whatever shader the current area uses.

Both games use the same helmet mesh (frame = 5445 indices from 0, glass = 864 indices from 5445). Only the shader hashes differ.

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

**Add-on de ReShade para BioShock que quita la escafandra de Big Daddy**: el marco negro del ojo de buey y el cristal de alrededor, en la parte final del juego (Point Prometheus, Proving Grounds y la pelea final).

Funciona con **BioShock Legacy Edition / Remastered** y con el **BioShock original de 2007**.

**No** es un preset gráfico. ReShade solo se usa como cargador y no aplica efectos, shaders ni cambios de iluminación. El add-on salta los pocos dibujos que pertenecen a la escafandra, así que el resto de la imagen queda igual que el juego original.

### Descargas

En [Releases](../../releases) hay un zip para cada juego: `-Legacy.zip` para la Legacy Edition y `-Original2007.zip` para el de 2007. El add-on es el mismo; solo cambia el `.ini` con las reglas.

### Requisitos

- **ReShade 6.x "with full add-on support"** desde la web oficial <https://reshade.me>. Probado con la 6.9.0.
- Uno de los dos juegos, versión de Steam (32 bits).

### Instalación

**Legacy Edition / Remastered**

1. Instala ReShade *with full add-on support*:
   - elige `Build\Final\BioshockHD.exe`;
   - escoge **DirectX 10/11/12**;
   - **no marques ningún paquete de efectos**.
2. Copia los dos archivos del zip **Legacy** en `...\BioShock Remastered\Build\Final\`.

**Original 2007**

1. Instala ReShade *with full add-on support*:
   - elige `Builds\Release\Bioshock.exe`;
   - escoge **Direct3D 9**;
   - **no marques ningún paquete de efectos**.
2. Copia los dos archivos del zip **Original2007** en `...\Bioshock\Builds\Release\`.

Arranca el juego. La escafandra se oculta sola. **F7** la activa y la desactiva. Para desinstalarlo, borra esos dos archivos.

### Notas

- Legacy Edition probada en Point Prometheus. Original 2007 (versión 1.1, DirectX 9) probado en Proving Grounds. La pelea final aún no se ha probado en ninguno de los dos.
- En los dos juegos **F8 es guardado rápido y F9 es carga rápida**; el add-on no usa esas teclas.
- Si en alguna zona aparece algún resto de la escafandra:
  1. Pulsa **Fin** para volcar los dibujos de un fotograma al log.
  2. Pulsa **AvPág/RePág** para probar a ocultar cada firma, de una en una.
  3. Pulsa **F11** para guardar la que lo quita.

### Desarrollo asistido por IA

Este mod se ha desarrollado con ayuda de IA. El código, el análisis de los dibujos (qué draws pertenecen a la escafandra) y este README los ha generado **Claude Opus 5.5** (Anthropic), trabajando en **Claude Code**, bajo la dirección del autor, que lo ha probado en el juego y ha revisado el resultado. El código generado por IA puede contener errores: si encuentras alguno, abre un Issue.

### Aviso legal

Mod no oficial hecho por fans, sin relación con 2K Games ni Take-Two Interactive ni respaldo de ninguna de las dos. BioShock es una marca de Take-Two Interactive Software, Inc. El repositorio no contiene archivos del juego.
