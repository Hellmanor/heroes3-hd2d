# Heroes3D

Heroes3D draws _Heroes of Might and Magic III_ in 3D while you play it, in _Complete_, _Horn of the Abyss_ and _Wake of Gods_. The rules, the AI,
the maps and your saves stay as they are. So does the art: every creature, hero and town is still the picture its artists painted, but now it stands
in a scene with sunlight, shadows and moving water.

## Thank you

This wouldn't exist without the **[HotA Crew](https://h3hota.com)**. For well over a decade they have looked after a game from 1999 and given it three
new towns, campaigns, creatures, an online lobby and patch after patch of careful fixes, all of it for free. If you don't have
[Horn of the Abyss](https://h3hota.com/en/download) yet, get it. They are also on [Discord](https://discordapp.com/invite/mvKnkVp).

Thanks just as much to the WoG Team for _In the Wake of Gods_, and to Berserker and the [ERA Project](https://github.com/ERA-Projects/era-project-eng)
([Discord](https://discord.gg/bvfJGZe)), who keep it going today. daemon_n helped me turn this into an ERA mod. And
[HD Mod](https://sites.google.com/site/heroes3hd/eng) by Alexander Barinov (baratorch) brought the game to modern screens; this renderer builds on it.

This is my own fan project. None of them made it or endorse it, so please bring its bugs to me and not to them.

## Installation

**Complete and Horn of the Abyss**

1. You need [HD Mod](https://sites.google.com/site/heroes3hd/eng/download) in your game folder. It's free. With Horn of the Abyss you have it if there is a `h3hota HD.exe`.
2. Download **[heroes3-hd2d-setup.exe](https://github.com/flamacore/heroes3-hd2d/releases/latest/download/heroes3-hd2d-setup.exe)**, start it and click *Install*. It finds the game by itself.
3. Play as always. Complete starts with `HD_Launcher.exe`.

Windows may say that it protected your PC, because I don't pay for a certificate to sign the file. Click *More info*, then *Run anyway*, or take
`heroes3-hd2d-manual.zip` from the [release page](https://github.com/flamacore/heroes3-hd2d/releases/latest) and copy the files yourself. The installer adds
three files to the game (for Complete also a copy of one in `_HD3_Data`) and sets HD Mod to 32-bit DirectDraw. To update, run the new one. To remove it, run it again and click *Remove*.

**Wake of Gods (ERA)**

Open *ERA > Mod Browser* in the Heroes Launcher, install **Heroes3D** and switch it on in the *Mod Manager*. If you used the installer in that game before, run it once
more and click *Remove* first. The mod has [its own page](https://github.com/flamacore/heroes3-hd2d-era).

**DLSS and FSR** are optional. Press **Ctrl+O** in the game and click the button at the top; it gets the files from NVIDIA or AMD.

## What it looks like

<p align="center">
  <img src="docs/media/before-after.webp" width="820" alt="Islands, lava, snow and rough land, each as the original game draws it and then in 3D">
</p>

The map has real perspective, hills with shadows, a sea with waves and reflections, and volcanoes that smoke. Slow, rolling smoke covers what you haven't explored, or a starry sky
if you prefer that. Battles take place in a field with trees and rocks around it, and sieges in front of a real castle that breaks as you shoot at it. Towns fill the
whole screen, and late in the week it gets dark and the windows light up. Ray tracing adds softer shadows, bounced light and better reflections if your card can do it.

| <img src="docs/media/town.webp" width="400" alt="Fortress, lit by its fires"> | <img src="docs/media/bulwark.webp" width="400" alt="Bulwark under its northern lights"> |
|:---:|:---:|
| <img src="docs/media/battle.webp" width="400" alt="A battle on lava ground, the camera turning around it"> | <img src="docs/media/complete-siege.webp" width="400" alt="An army before the walls and towers of a castle, in Complete"> |
| <img src="docs/media/wog-map.webp" width="400" alt="A Wake of Gods map with forests, snowy mountains and a lake"> | <img src="docs/media/wog-battle.webp" width="400" alt="A Wake of Gods battle in a misty swamp"> |

The creatures, heroes, buildings, spells and the interface are the game's own pictures. What had no picture, or only a flat one, is made in code: the trees and rocks around
a battlefield, the siege castles, the water, the smoke and the weather. No art was made or upscaled by AI.

## Recent changes

The biggest ones since the first release:

- Everything is much sharper on screens where Windows' display scaling is above 100 %, as on most 4K monitors.
- Shadows fall the same way everywhere on the map and in battles.
- The camera no longer jumps when you tilt or zoom it, and heroes walk again instead of gliding.
- The smoke over unexplored land runs much faster, above all on older graphics cards, and stays puffy however long you play.
- _Heroes III Complete_ works too, without Horn of the Abyss.
- _Wake of Gods_ has its own version in ERA's Mod Browser.
- DLSS and AMD FSR come with one click in the settings.
- Volcanoes send up thick, drifting smoke.
- All twelve towns are closer to their paintings, and their windows glow in the evening.
- New options: a starry sky over the unexplored, smoother creatures in battles, the scale of the water, the size of the town screen for 4K.
- No more crashes on Intel graphics, at the end of battles, and in towns on Linux.

## Credits

- _Heroes of Might and Magic III_ was made by New World Computing and published by The 3DO Company in 1999. [Horn of the Abyss](https://h3hota.com) is by the HotA Crew, and
  so is the Bulwark town in the pictures above. _In the Wake of Gods_ is by the WoG Team, [ERA](https://github.com/ERA-Projects/era-project-eng) by Berserker and the ERA Project, and
  [HD Mod](https://sites.google.com/site/heroes3hd/eng) by Alexander Barinov.
- The renderer is by flamacore, its AMD FSR support by [nomenon](https://github.com/nomenon).
- It uses [Dear ImGui](https://github.com/ocornut/imgui) (Omar Cornut), [GLEW](https://github.com/nigels-com/glew), [stb](https://github.com/nothings/stb) (Sean Barrett) and the NVIDIA DLSS / NGX SDK.
  [H3API](https://github.com/RoseKavalier/H3API) (RoseKavalier) documents the game's structures. The rest is in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Requirements

- Windows 10 or 11, 64-bit, and a graphics card with OpenGL 4.6.
- Ray tracing needs an NVIDIA RTX 20 series, an AMD RX 6000 or anything later from those two. On Intel it stays off. DLSS needs an RTX card. FSR works on the others.
- I develop on an RTX 4080 SUPER, where the map runs at about 115 frames a second at 2560×1440 with ray tracing. Other cards are hardly tested, so please tell me how it goes.
  Integrated graphics are slow. If it stutters, turn off *Ray tracing* first, then lower *3D resolution*.
- Tested with GOG's Complete and HD Mod 5.8, HotA 1.8.1 and the ERA package 2.306. Ubisoft's _HD Edition_ on Steam doesn't work, and neither does the game without HD Mod.

## Keys

| Key | |
|---|---|
| **Ctrl+O** | all settings; they apply at once |
| **Ctrl+Shift+O** | switches between the original picture and the 3D one |
| **Ctrl+Shift+F** | what covers the unexplored: smoke, stars or plain black |
| **F4** | full screen and back |
| **Mouse wheel** | zoom, on the map and in battles |
| **Middle mouse button** | turns the view in battles; twice puts it back |
| **F11** | screenshot, into the `Screenshots` folder |

If a full-screen window capture is blank or frozen, try **Ctrl+O > Picture > Full-screen window capture**. This supplies the finished image to Windows PrintWindow clients on request. Copying frames to the CPU costs performance during capture. Recorders using other capture methods may behave differently.

## Good to know

- Online play is untested. Please leave it out of ranked and tournament games.
- Close up you see the pixels of the original pictures, and towns only move a little, because they are paintings with depth.
- If you choose another graphics mode in HD Mod's launcher, the renderer stays off until you choose *32-bit DirectDraw* again. In ERA the mode doesn't matter.
- There are many mods for ERA, and I have only tried a few. The old Wake of Gods 3.58 without ERA is untested.

If something breaks, open an [issue](https://github.com/flamacore/heroes3-hd2d/issues) with your graphics card, a screenshot, and `h3hd.log`, `h3rt.log` and `h3hd.ini` from the game
folder. (ERA: `Debug\Era\log.txt`, and the last two from `Runtime\Heroes3D`.) The logs contain the path of that folder, which may include your Windows user name.

More to read: [how it works, and every setting](docs/HOW_IT_WORKS.md), [extras](docs/EXTRAS.md) (DLSS by hand, DLSS 5, HD Edition artwork) and [how to build it](docs/BUILDING.md).

## Heroes3D for VCMI

There is also a version for [VCMI](https://vcmi.eu), the open-source engine for Windows, Linux, Mac and Android. So far it is only
[source code](https://github.com/flamacore/Heroes3D/tree/3d-graphics) without a download. It has the map, the battles and the sieges in 3D, but not the towns, ray tracing, DLSS or FSR. I want to
offer it to the [VCMI team](https://github.com/vcmi/vcmi), and whether it becomes part of VCMI is up to them.

## Legal

You need your own copy of the game. No files of the game, of Horn of the Abyss, Wake of Gods, ERA or HD Mod are in this repository or its downloads, and neither are NVIDIA's or AMD's DLLs. This project is not
affiliated with or endorsed by Ubisoft or anyone named above. _Heroes of Might and Magic_ is a trademark of Ubisoft Entertainment; NVIDIA, DLSS and RTX are trademarks of NVIDIA Corporation. The HotA
Crew doesn't take donations: the Sponsor button on this page is for this renderer only. The source code is under the [MIT licence](LICENSE).

My other old games: [Median XL](https://github.com/flamacore/d2gl-mxl-hd), [Red Alert 2](https://github.com/flamacore/redalert2-recomp-hd), [Cossacks](https://github.com/flamacore/cossacks-hd),
[Populous: The Beginning](https://github.com/flamacore/poptb-hd), [Unreal Tournament](https://github.com/flamacore/ut-rtx), [Space Cadet](https://github.com/flamacore/space-cadet-hd) and
[Theme Park World](https://github.com/flamacore/tpw-rtx).
