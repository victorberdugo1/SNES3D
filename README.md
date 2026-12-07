<div align="center">

# SNES3D

**Juegos de Super Nintendo en 3D, reconstruidos en tiempo real mientras juegas.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![raylib](https://img.shields.io/badge/raylib-5.5-black)
![Snes9x](https://img.shields.io/badge/core-Snes9x-d62828)
![Plataformas](https://img.shields.io/badge/Linux%20%7C%20macOS%20%7C%20Windows-444)

</div>

SNES3D ejecuta una ROM con el núcleo de **Snes9x**, observa lo que hace la PPU (tiles, capas, sprites, OAM) y levanta con ello una escena 3D: suelos, paredes, objetos, jugador y enemigos. El juego original sigue corriendo y sirve de fuente de verdad; la vista 3D se actualiza al mismo tiempo.

```
 ROM ──► Snes9x ──► sonda PPU ──► reconstrucción ──► escena 3D
                        │         (tiles, sprites,     (mallas por chunks,
                        │          mapa del mundo)      cámara, partículas)
                        └──► vista original + inspector de depuración
```

## Características

- **Tres vistas**: original, 3D o pantalla dividida.
- **Cámara en primera persona** desde los ojos del jugador, con movimiento relativo a la vista.
- **Cámara libre** de inspección (experimental) para volar por la escena.
- **Perfiles por juego** en archivos `.ini` editables: cómo clasificar tiles y sprites, alturas, FOV, velocidad…
- **Selección automática de perfil** a partir del título de la cabecera de la ROM.
- **Inspector**: cabecera de la ROM, tiles, OAM, capas y entidades; clic izquierdo para inspeccionar, clic derecho para asignar el jugador.
- **Iluminación direccional, niebla y partículas** de fuego y humo.
- Mando compatible, recarga en caliente de la ROM y paso a paso.

## Perfiles incluidos

| Perfil | Juego |
|---|---|
| `generic` | Genérico top-down (punto de partida) |
| `zelda` | The Legend of Zelda: A Link to the Past |
| `smash_tv` | Smash T.V. |
| `the_firemen` | The Firemen |

## Requisitos

Necesitas `git`, `make` y un compilador de C++17. **No hace falta descargar nada más**: el `Makefile` clona raylib, raygui y Snes9x (con versión fijada) en `third_party/` la primera vez.

| Sistema | Qué instalar |
|---|---|
| Linux | `g++`, `make`, `git` y cabeceras de X11/OpenGL (`libx11-dev`, `libgl1-mesa-dev`, `libxrandr-dev`, `libxinerama-dev`, `libxcursor-dev`, `libxi-dev`) |
| macOS | Xcode Command Line Tools (`xcode-select --install`) |
| Windows | MSYS2/MinGW-w64, o WSL (compila un `.exe` automáticamente) |

## Compilar

```bash
git clone https://github.com/TU_USUARIO/snes3d.git
cd snes3d
make
```

Variables útiles:

```bash
make OPT=-O3            # optimización
make TARGET=windows     # cross-compilar a .exe con MinGW
make clean
```

## Ejecutar

SNES3D **no incluye ninguna ROM**. Necesitas tu propia copia legal del juego (`.sfc` o `.smc`).

```bash
./snes3d ruta/a/tu_juego.sfc
```

También puedes arrastrar la ROM a la ventana. En Windows, además, el botón **Open ROM** abre un selector de archivos.

> Ejecuta el binario desde la raíz del repositorio: los perfiles se buscan en la carpeta `profiles/` junto al ejecutable.

## Controles

| Acción | Teclado | Mando |
|---|---|---|
| D-pad | Flechas (o WASD en la vista 3D) | D-pad |
| B / A / Y / X | `Z` / `X` / `C` / `V` | Cara abajo / derecha / izquierda / arriba |
| L / R | `Q` / `E` | L1 / R1 |
| Start / Select | `Enter` / `Backspace` | Start / Select |
| Mirar | Ratón | |

| Tecla | Función |
|---|---|
| `F1` / `F2` / `F3` | Vista original / 3D / dividida |
| `F4` | Panel de depuración |
| `F5` | Recargar ROM y perfil |
| `F6` | Pausa |
| `Tab` | Cámara libre |
| `Esc` | Ajustes / soltar el ratón |

Con la cámara libre: `WASD` mueve, `Espacio`/`Ctrl` sube y baja, `Shift` acelera y `T` teletransporta al jugador.

## Crear un perfil para otro juego

Crea `profiles/mi_juego/profile.ini`. El perfil se elige cuando `title_contains` aparece en el título de la cabecera de la ROM; si ninguno coincide se usa `generic`.

```ini
name = Mi juego
title_contains = MIJUEGO
reference_layer = 2

tile = 2 * * * floor
tile = 1 * * 1 wall
tile = 1 * * 0 object

sprite = * 7 player
sprite = * 6 enemy solo

pixels_per_unit = 16
wall_height = 24
object_height = 8
```

| Regla | Formato |
|---|---|
| `tile` | `capa tiles paleta prioridad clase` |
| `sprite` | `tiles paleta rol [solo]` |

- `tiles` admite comodín `*`, números, rangos (`236-237`) y hexadecimal (`0x10C-0x10D`).
- Clases de tile: `empty`, `floor`, `wall`, `object`. Roles de sprite: `player`, `enemy`, `prop`, `ignore`.
- Las reglas se evalúan en orden: gana la primera que coincide.
- Parámetros numéricos: `pixels_per_unit`, `wall_height`, `object_height`, `fov`, `eye_height`, `move_speed`, `max_step`, `tile_interval`, `min_opacity`…

Pulsa `F5` para recargar el perfil sin reiniciar. El panel de depuración (`F4`) y el inspector te dicen qué tile, paleta y prioridad tiene cada cosa.

## Estructura

```
src/
├── app/             bucle principal y atajos
├── emulator/        envoltorio del núcleo Snes9x
├── s9x/             sonda de la PPU
├── inspector/       cabecera ROM, tiles, OAM
├── reconstruction/  mapa del mundo, entidades, sprites, escena
├── renderer/        malla por chunks, cámara, shaders, partículas
├── graphics/        ventana y texturas
├── input/           teclado y mando -> joypad SNES
├── profile/         carga y selección de perfiles
└── ui/              toolbar, ajustes, paneles de depuración
profiles/            un .ini por juego
```

## Legal

- Este repositorio **no contiene ROMs ni material con copyright de terceros**, y el `.gitignore` excluye las extensiones habituales de ROM. Usa solo copias que tengas derecho a usar.
- No está afiliado a Nintendo.
- Las dependencias se descargan al compilar y mantienen sus propias licencias; revisa en especial la de [Snes9x](https://github.com/libretro/snes9x), que restringe el uso comercial.

## Créditos

[Snes9x](https://github.com/libretro/snes9x) | [raylib](https://github.com/raysan5/raylib) | [raygui](https://github.com/raysan5/raygui)
