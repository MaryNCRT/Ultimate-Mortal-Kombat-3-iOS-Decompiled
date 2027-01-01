<div align="center">

<img src="docs/img/banner.jpg" alt="Ultimate Mortal Kombat 3 Recomp" width="880">

# Ultimate Mortal Kombat 3 — Decompilación de iOS y port nativo a PC

**Resumen en español.** La documentación oficial y completa está en inglés: [README.md](README.md).

[README (English)](README.md) · [Cómo se hizo](docs/HOW-IT-WAS-MADE.md) · [Roadmap](docs/GOALS.md) · [Changelog](docs/CHANGELOG.md) · [Apoyar en Patreon](https://www.patreon.com/cw/MaryNCRTProjects)

</div>

---

> [!IMPORTANT]
> **Este repositorio no contiene nada del juego.** Para compilar y jugar necesitas tu propia copia legal de **Ultimate Mortal Kombat 3 para iOS (v1.2.59)** (`.ipa`, UUID `armv7` `90d6f56a18e2303f8f2053b02a42742e`). El launcher compila el juego a partir de ella en tu PC.

## Qué es

Una decompilación en sala limpia de *Ultimate Mortal Kombat 3* para iOS (EA Mobile, 2011): las 2.572 funciones del juego escritas en C y comprobadas contra el binario original, con un port nativo para Windows y Linux. Versión actual: **1.0.0**.

**Código abierto.** Todo el repositorio es GPL-2.0-or-later: la decompilación, el port, el launcher, las herramientas y la documentación. Las partes de terceros conservan su licencia, incluido el SDK online de Epic en `tools/eos`, que el online necesita: ver [Third-Party Notices](THIRD-PARTY-NOTICES.md).

## Qué tiene

- Todo el juego del iPhone, desde el código decompilado.
- OpenGL, Vulkan y Direct3D 12; cualquier resolución; 3:2, 4:3, 16:9 y 21:9; texturas HD; ENHANCED LIGHTING; RTX; DLSS 5; animaciones y modelos suavizados; PHOTO MODE.
- Teclado y mandos configurables; 2 jugadores en un PC; TAG TEAM y SIMUL (experimentales); STAGE SELECT; repeticiones; mods.
- Online por LAN e internet con rollback: lobbies, QUICK MATCH, PARTY, KING OF THE HILL ([ONLINE.md](docs/ONLINE.md)).
- Un launcher con herramientas de mods (visores, edición al estilo Blender, editor de personajes, exportación a FBX, GLB, USD y OBJ) y el [MOD HUB](https://github.com/MaryNCRT/UMK3-IOS-Mod-Hub).

- La versión Godot, con dos juegos a elegir: **GOLD**, la versión nueva con menús propios y sin pantallas de carga, e **iOS Legacy**, el original con las mejoras del port.

## Cómo jugar

1. Descarga la última versión desde [Releases](https://github.com/MaryNCRT/Ultimate-Mortal-Kombat-3-iOS-Decompiled/releases).
2. Descomprímela y abre **`UMK3-Launcher`**.
3. **COMPILE YOUR .IPA**: elige tu `.ipa`.
4. **PLAY.**

## Roadmap

Los patrons votan el orden: personajes restaurados por completo (Noob Saibot, Rain, Shao Kahn, Motaro y Raiden), más modos de juego, personajes de Mortal Kombat Trilogy con su propio modelo 3D y escenarios nuevos. Nuevas plataformas: Android, macOS y Nintendo Switch. Todo será siempre gratis.

## Apoyar MaryNCRT Projects

Si quieres ayudar: **[patreon.com/MaryNCRTProjects](https://www.patreon.com/cw/MaryNCRTProjects)**. Las aportaciones financian la investigación, el desarrollo, la preservación y el mantenimiento, incluidas las herramientas de IA que se usan en el desarrollo.

**Patrons — gracias:** Javlonbeck Rustamoff (Fighter) · CryoSting520 (Supporter)

## Legal

*Ultimate Mortal Kombat 3* fue creado por **Midway Games** (1995) y llevado a iOS por **EA Mobile** (2011). Este es un proyecto independiente de ingeniería inversa para interoperabilidad y preservación, sin relación con Warner Bros. Entertainment ni Electronic Arts.
