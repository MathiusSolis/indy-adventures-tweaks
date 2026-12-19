# indy-adventures-tweaks

> **Hecho con IA.** Todo lo técnico de este repositorio lo hizo Claude, el asistente de IA de Anthropic: la
> ingeniería inversa, el código y la documentación. Trabajamos juntos sobre el juego en vivo: yo probé cada paso y
> decidí cómo tenía que quedar, y el resultado es el que buscaba. No revisé el código en detalle; soy programador,
> pero no especialista en bajo nivel/x86 ni en modding de juegos. Por eso dejé aquí todo lo necesario para comprobar,
> recompilar o mejorar el trabajo, por si alguien con esa experiencia quiere revisarlo o llevarlo más lejos. Ver
> [docs/RESEARCH.md](docs/RESEARCH.md) (en inglés).

[English](README.md) · **Español**

**indy-adventures-tweaks** es un mod para **LEGO Indiana Jones 2: The Adventure Continues** (PC, versión de Steam,
`LEGOIndy2.exe`). Por ahora quita los **tirones al pasar de una zona a otra** cuando juegas a más de 60 FPS, y
permite jugar por encima de los 60 Hz en los que el juego suele quedarse atascado.

Es el comienzo del mod: más adelante se sumarán otras mejoras, como la corrección para pantallas panorámicas.

## Qué corrige

### Tirones (stuttering)

> [!NOTE]
> **Los tirones no tienen que ver con la tasa de FPS en sí**, sino con cómo trabaja el juego por dentro: espera a
> propósito mientras se carga algo. Eso es lo que corrige el mod. En este juego la caída es a 60 FPS, así que jugando
> a 60 no se nota; por encima de eso ocurre a cualquier tasa, sea 75, 200 o 400, y mientras más alta, más se nota.
>
> Probado entre 60 y 120 FPS. Esta corrección no tiene un límite propio, pero el juego sí: por encima de 100 FPS
> fallan algunos saltos (ver [Problemas conocidos](#problemas-conocidos)).

#### Tirones al cambiar de zona

Mientras juegas, el juego carga en segundo plano la zona hacia la que te acercas, para que al entrar no haya pantalla
de carga. En el hub, por ejemplo, eso pasa cada vez que vas de una parte a otra.

El problema es una regla del propio juego: **mientras se está cargando algo, el juego no deja pasar de 60 FPS**. En
cada fotograma espera lo que falte para completar 1/60 de segundo, para dejarle tiempo de CPU al cargador. Era sensato
para los procesadores de 2009; hoy, si juegas por encima de 60 FPS, cada carga hace que el juego caiga de golpe a 60 y
vuelva a subir, y eso se nota como un tirón. Mientras más alta sea tu tasa de FPS, más se nota. A 60 FPS no se nota,
porque ya ibas a 60.

indy-adventures-tweaks quita esa espera. La carga sigue funcionando igual, en su propio hilo; solo que el juego ya
no se frena mientras tanto.

Probado en el hub a 120 FPS, cruzando ida y vuelta entre zonas que antes daban tirón: ningún tirón.

### FPS por encima de 60

El juego no tiene un límite de FPS propio: con la sincronización vertical va a la frecuencia de la pantalla. Pero
en pantalla completa suele quedarse atascado en 60 Hz, aunque tu pantalla vaya más rápido. indy-adventures-tweaks:
- en pantalla completa, usa la frecuencia real de la pantalla en vez de los 60 Hz (`UnlockRefreshRate`);
- limita los FPS al valor que elijas (`FrameRateLimit`).

## Problemas conocidos

- **Por encima de 100 FPS fallan algunos saltos** (según PCGamingWiki, el salto depende de los FPS): hay obstáculos
  que no se pueden superar. Hasta que se corrija, si te quedas atascado en un salto, baja `FrameRateLimit` a 100 o
  menos.
- Con la sincronización vertical, un límite que no divide exacto la frecuencia de la pantalla (por ejemplo 100 FPS en
  una pantalla de 120 Hz) no queda del todo regular: unos fotogramas duran un refresco y otros dos. En una pantalla de
  120 Hz, los valores que calzan son 120, 60 y 40.

## Próximamente

- Corregir el salto para poder jugar a más de 100 FPS.
- Corrección para pantallas panorámicas (de 16:9 a 32:9): en pantallas muy anchas se rompen el HUD y los menús.
- Un ajuste del **campo de visión (FOV)** de la cámara. En pantallas muy panorámicas el juego puede sentirse como
  con zoom; el ajuste de FOV aleja un poco la cámara para que veas más a tu alrededor.

## Versiones de las tiendas

El objetivo es que funcione con las versiones de **Steam** y de **GOG**. Por ahora solo está probado con la de Steam.
La de GOG suele traer el mismo juego sin la protección de Steam, pero su ejecutable no tiene por qué ser idéntico, así
que está pendiente de comprobar.

Para que eso no sea un problema, el mod **no usa posiciones fijas del ejecutable**: al arrancar busca el código que
tiene que corregir por su forma (su "huella" de bytes) y lo parchea esté donde esté. Las correcciones de FPS se
enganchan a Direct3D por su nombre, así que no dependen de la versión. Si alguna huella no aparece, esa corrección no
se aplica y el registro lo indica; el resto sigue funcionando.

Para cualquier otra versión, el código está abierto: las direcciones y cómo se encontró cada una están en
[docs/RESEARCH.md](docs/RESEARCH.md) (en inglés), así que se puede adaptar, a mano o con ayuda de una IA.

## Instalación

Por ahora no hay releases para descargar: hay que compilarlo (ver
[Compilar desde el código fuente](#compilar-desde-el-código-fuente)). Más adelante se publicarán releases listas para
usar.

Requisitos:
- La versión de **Steam** de LEGO Indiana Jones 2: The Adventure Continues. Las otras versiones se detectan y no se
  tocan (ver el registro).
- Un cargador de ASI: [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), compilación Win32,
  renombrado a **`dinput8.dll`** (el juego carga DirectInput 8).

Pasos:
1. Copia `dinput8.dll`, `IndyAdventuresTweaks.asi` e `IndyAdventuresTweaks.ini` a la carpeta del juego, junto a
   `LEGOIndy2.exe`.
2. **Linux / Steam Deck (Proton):** Wine solo usa un `dinput8.dll` nativo si se lo indicas. Agrega esto a las
   opciones de lanzamiento del juego en Steam:
   ```
   WINEDLLOVERRIDES="dinput8=n,b" %command%
   ```
3. Inicia el juego. `IndyAdventuresTweaks.log` aparece junto al `.asi`, por ejemplo:
   ```
   IndyAdventuresTweaks 0.1
   Frame rate: screen's refresh rate on, limit 120 fps
   CreateDevice: full screen 3840x1080 asked at 60 Hz -> the screen's own rate
   Stutter fix: on (frame-sleep function found at 0x00656F00)
   ```

Para desinstalar, borra `IndyAdventuresTweaks.asi`.

## Configuración (`IndyAdventuresTweaks.ini`)

```ini
[IndyAdventuresTweaks]
FixStutter = on
FrameRateLimit = 120
UnlockRefreshRate = on
```

| Clave | Significado |
|---|---|
| `FixStutter` | `on` (predeterminado): el juego ya no baja a 60 FPS mientras carga la siguiente zona. `off`: como el juego original. |
| `FrameRateLimit` | Límite de FPS. `0` = sin límite (con la sincronización vertical, la frecuencia de la pantalla). Por encima de 100 fallan algunos saltos (ver [Problemas conocidos](#problemas-conocidos)). |
| `UnlockRefreshRate` | `on` (predeterminado): en pantalla completa, usa la frecuencia real de la pantalla en vez de los 60 Hz del juego. `off`: la que pida el juego. |

## Compilar desde el código fuente

En Arch / CachyOS:

```sh
sudo pacman -S mingw-w64-gcc
make          # genera IndyAdventuresTweaks.asi
```

En otros sistemas sirve cualquier toolchain MinGW-w64 i686 (`i686-w64-mingw32-gcc`).

## Cómo funciona (versión corta)

- Los archivos `.asi` son DLL normales de Windows con otra extensión. El juego carga el cargador de ASI
  (`dinput8.dll`) como si fuera DirectInput, y este carga todos los `.asi` de la carpeta.
- El ejecutable de Steam está protegido por SteamStub, que descifra el código al arrancar. El mod espera a que
  aparezca el código que busca antes de parchear.
- Tirones: la función que duerme mientras se carga (llamada en cada fotograma; en el ejecutable de Steam está en
  `0x656F00`) se busca por su código y se hace volver al instante. El registro indica dónde la encontró.
- FPS: el mod intercepta la creación del dispositivo de Direct3D 9 (`IDirect3D9::CreateDevice` y
  `IDirect3DDevice9::Reset`) para pedir la frecuencia real de la pantalla, y `IDirect3DDevice9::Present` para limitar
  los FPS.

La historia completa está en [docs/RESEARCH.md](docs/RESEARCH.md) (en inglés).

## Errores y colaboración

Si encuentras un error, algo que no funciona bien o un problema nuevo del juego, por ejemplo a tasas de FPS altas, abre
un [issue](https://github.com/MathiusSolis/indy-adventures-tweaks/issues) en este repositorio. Ayuda mucho que indiques:
- en qué nivel y en qué momento ocurre;
- a cuántos FPS juegas, y si es en Windows o Linux;
- si también pasa sin el mod;
- el archivo de registro del mod (`IndyAdventuresTweaks.log`).

Si quieres corregirlo tú, las pull requests son bienvenidas. La idea es reunir las mejoras aquí, para que les sirvan a
todos.

## Relacionado

El mismo tipo de correcciones para otros juegos LEGO:
- LEGO Indiana Jones: The Original Adventures: [indy-tweaks](https://github.com/MathiusSolis/indy-tweaks).
- LEGO Pirates of the Caribbean: [pirates-tweaks](https://github.com/MathiusSolis/pirates-tweaks).
- LEGO Star Wars: The Complete Saga: [complete-tweaks](https://github.com/MathiusSolis/complete-tweaks).
- LEGO Star Wars II: [trilogy-tweaks](https://github.com/MathiusSolis/trilogy-tweaks).
- LEGO Star Wars (2005): [lsw-tweaks](https://github.com/MathiusSolis/lsw-tweaks).
- LEGO Batman 2: DC Super Heroes: [lego-batman2-tweaks](https://github.com/MathiusSolis/lego-batman2-tweaks).
- The LEGO Movie Videogame: [lego-movie-tweaks](https://github.com/MathiusSolis/lego-movie-tweaks).
- LEGO Jurassic World: [lego-jurassic-world-tweaks](https://github.com/MathiusSolis/lego-jurassic-world-tweaks).
- LEGO Marvel's Avengers: [lego-marvel-avengers-tweaks](https://github.com/MathiusSolis/lego-marvel-avengers-tweaks).
- LEGO Marvel Super Heroes: [lego-marvel-super-heroes-tweaks](https://github.com/MathiusSolis/lego-marvel-super-heroes-tweaks).
- LEGO Harry Potter: Years 5-7: [lego-harry-potter-years-5-7-tweaks](https://github.com/MathiusSolis/lego-harry-potter-years-5-7-tweaks).
- LEGO Harry Potter Collection: [lego-harry-potter-collection-tweaks](https://github.com/MathiusSolis/lego-harry-potter-collection-tweaks).

## Créditos

- [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Lego_Indiana_Jones_2:_The_Adventure_Continues): la nota sobre
  el salto por encima de 100 FPS y la frecuencia atascada en 60 Hz.
- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) de ThirteenAG.
- Herramientas: Ghidra, capstone, gdb, Linux `perf`, GNU binutils / MinGW-w64.

## Licencia

GPL-3.0-only, ver [LICENSE](LICENSE). LEGO, Indiana Jones y el juego pertenecen a sus respectivos propietarios. Este
repositorio no contiene archivos del juego.
