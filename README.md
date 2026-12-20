# Snake Game — C++17 & raylib

A 2D arcade game built with **C++17** and **raylib**. It expands the classic Snake loop with level progression, enemy snakes, boss encounters, player upgrades, unlockable elemental skins, and a bilingual Persian/English interface.

![Snake game title artwork](assets/SnakeTitle.png)

## Features

- **Progression:** gain experience, level up, and work toward the Level 100 victory screen.
- **Three food reward tiers:** normal, special, and rare food; reward values and required experience scale as the run progresses.
- **Dynamic boundaries:** all walls are closed at Levels 1–49; top/bottom edges wrap at Levels 50–69; all edges wrap from Level 70 onward.
- **Combat:** enemy snakes appear from Level 11; the player can shoot using `S`; boss encounters begin at Level 20 and recur at milestone levels.
- **Character upgrades:** spend level-up points on maximum HP and attack damage, and unlock Fire, Ice, and Poison snake variants.
- **Customization:** change snake, food, and background colors; preview the snake skin in the settings menu.
- **Player profile:** set a display name and drop an image into the profile screen as an avatar.
- **Bilingual UI:** switch between English and Persian.
- **Local save data:** profile, language, upgrades, unlocks, boss achievements, and personal records are stored in local `.cfg` files.
- **Checkpoint restarts:** milestone checkpoints preserve selected run progress after Game Over.

## Controls

| Input | Action |
|---|---|
| Arrow keys | Move the snake |
| `S` | Shoot (available once enemy snakes appear) |
| Left mouse button | Navigate menus and settings |
| Drag an image onto the Profile screen | Set the player avatar |

## Progression notes

The game starts with a short, three-segment snake. Food provides experience and score. Every level grants three spendable upgrade points. Reaching milestone levels changes the arena rules and introduces tougher enemies and bosses. Level 100 triggers the victory screen.

## Visual previews

The repository also includes the supplied snake-skin concept previews. These are artwork previews, not screenshots captured from a running game.

![Snake skin preview](docs/media/SkinArtPreview.png)

![Snake color variations](docs/media/SkinColorsPreview.png)

## Tech stack

- C++17
- [raylib 6.2](https://github.com/raysan5/raylib/releases/tag/6.2)
- CMake 3.22+

## Build on Windows

### Requirements

- Windows 10/11
- CMake 3.22 or newer
- Git
- A C++17 toolchain (Visual Studio 2022 or a compatible MinGW-w64 toolchain)

CMake downloads the pinned raylib 6.2 source on the first configure, so the first build requires an internet connection.

### Configure and compile

Run these commands from the repository root in PowerShell or a Developer Command Prompt:

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The executable is written to `build/bin/` (or `build/bin/Release/` with multi-configuration generators). CMake copies the required runtime assets beside the executable.

Run `SnakeGame.exe` from that output directory. The game expects its `assets/` directory to remain next to the executable. Local save files are created in the process working directory.

## Repository layout

```text
SnakeGame/
├── assets/                 # Runtime textures, fonts, icon, and sound
├── docs/
│   └── media/              # Supplementary skin previews for the project page
├── licenses/               # Third-party font notices
├── src/
│   └── main.cpp            # Game logic, rendering, UI, and application entry point
├── .github/workflows/      # Automated Windows build
├── .gitignore
├── CMakeLists.txt
└── README.md
```

## Save data and privacy

The game creates local files such as `profile.cfg`, `profile_avatar.png`, `player_upgrades.cfg`, and `records.cfg`. These are intentionally excluded from version control because they contain player-specific data and progress. A clean clone starts with default data.

## Current scope and known limitations

- The current implementation is organized in one main source file. Splitting gameplay, rendering, UI, and persistence into separate modules is a good next refactoring step.
- The in-game Persian text uses pre-shaped glyphs because raylib's text drawing does not provide full right-to-left shaping by itself.
- The repository contains art assets supplied with the original project archive. Their creator/source and redistribution permissions were not documented in that archive; review `ASSET_RIGHTS.md` before making the repository public.
- The project code has been prepared with a CMake build, but a fresh compile and interactive gameplay test still need to be run on the target Windows toolchain.

## Credits and licensing

- Game code: project author.
- Rendering/audio framework: [raylib](https://github.com/raysan5/raylib), used as an external dependency.
- Fonts: Poppins Bold and DejaVu Sans Bold; see [`licenses/THIRD_PARTY_NOTICES.md`](licenses/THIRD_PARTY_NOTICES.md).
- The repository does not yet include a license for the original game code. See [`PUBLICATION_CHECKLIST.md`](PUBLICATION_CHECKLIST.md) before publishing.
