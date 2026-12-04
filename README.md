<div align="center">

![Nemesis Combat AI: a dark red crossed-blades mark beside the tagline 'Enemy nerve, morale and tactics for Skyrim SE/AE. Bandits break when their pack does; elites hold.' with chips for the morale layer, tiered styles, caster grading and FOMOD auto-detect](docs/presentation/hero.png)

[![CI](https://github.com/SenjuWoo/NemesisCombatAI/actions/workflows/ci.yml/badge.svg)](https://github.com/SenjuWoo/NemesisCombatAI/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/SenjuWoo/NemesisCombatAI?label=release&color=8C3A32&labelColor=0d1117)](https://github.com/SenjuWoo/NemesisCombatAI/releases/latest)
[![Runtime](https://img.shields.io/badge/Skyrim-AE%201.6.629%2B%20%2B%20SKSE-c4554a?labelColor=0d1117)](#requirements)
[![Native](https://img.shields.io/badge/C%2B%2B23-CommonLibSSE%20%C2%B7%20xmake-e0a58f?labelColor=0d1117)](xmake.lua)
[![License: MIT](https://img.shields.io/badge/license-MIT-8C3A32?labelColor=0d1117)](LICENSE)

**[Install](#install)** · **[Settings](#settings)** · **[Building](#building)** · **[How it works](#how-it-works)** · **[Status](#status)** · **[Changelog](CHANGELOG.md)**

</div>

Enemy nerve, morale and tactics for Skyrim Special Edition / Anniversary Edition: a native SKSE
plugin plus a pack of tiered combat styles. Enemies get a mind rating from their level, combat
skill, faction rank, leader title and faction doctrine, and the fight itself moves their nerve.
Untrained enemies break only when their pack does, trained soldiers hold, veterans turn desperate
instead of breaking, and elites stay composed. Movesets, attacks and animations are never touched:
[For Honor In Skyrim BFCO](https://www.nexusmods.com/skyrimspecialedition/mods/185459) owns movesets.

**3.1.0.** Enemies run away only when a band of untrained people breaks, never while their leader
still stands, and a band that breaks now runs once and rallies once instead of switching between
fleeing and attacking; the undead, daedra and Dwarven constructs never lose their nerve. Started on
Skyrim AE 1.6.1170 (3.1.0 included); no fight has been played since 3.0.0, and 1.7.x is declared only.

The mod is distributed on [Nexus Mods](https://www.nexusmods.com/skyrimspecialedition/mods/185305)
and as a FOMOD archive on the [releases page](https://github.com/SenjuWoo/NemesisCombatAI/releases).
This repository is its source.

## What you get

- **Morale layer (native plugin, event-driven).** Reacts to combat starting, deaths and hits; no hooks, no Papyrus polling, no per-frame work. Only the engine's own Confidence value is moved, by a tracked amount that is taken off again when the fight ends, the actor dies or unloads, or the mod is switched off. Anything outstanding at save time is stored in the SKSE co-save and cleaned on load.
- **Enemies do not run on their own.** Vanilla bandits are Foolhardy or Brave and fight on, so any flight is this mod's doing and is kept deliberate: by default only a pack of untrained fighters can break (the leader falls, or they are losing the crowd and still have someone fighting beside them), only down to Average, and a lone survivor never runs. The lowered value is given back a few seconds later by a short timer that runs only while an enemy carries a negative shift. `Fleeing=never` switches it off.
- **Race-aware doctrine.** Skeletons, Dwarven constructs and atronachs are fearless instead of being judged like untrained bandits, creatures never rout, and a clearly stronger friend still standing holds a losing band.
- **Tiered combat styles.** 31 styles in a light plugin for human melee, Draugr, archers, Forsworn, bosses and mages, applied through SkyPatcher. Mages are regraded once per session by the plugin from each caster's own level and skill.
- **For Honor wins.** An NPC that plays For Honor's movesets (its perk, plus named unique or level 50+, For Honor's own rule) is treated as Elite, and when Dynamic Grip is installed it is added to Dynamic Grip's own blacklist keyword so its For Honor moveset is not replaced.
- **Dynamic Grip support.** An optional setting lets only trained-or-better fighters, never casters, switch grips.
- **Auto-detecting installer.** The FOMOD looks for For Honor, Dynamic Grip, NPC Spell Variance, SkyTactics, SkyUI and MCM Helper by plugin name and ships only the matching settings.

![Terminal (captured on 3.0.9): policy_tests runs the fleeing sweep of 233280 fights with 15876 routed and passes; policy_selftest aborts on its deliberate assertion, proving assertions are compiled in; verify_version_block reads NemesisCombatAI.dll version 3.0.9 with the Address Library v5 and layout-dependent flags set](docs/presentation/screenshot-tests.png)

![Terminal (captured on 3.0.9): check_package passes; make_release_zip verifies the DLL is 3.0.9 and writes a 20-entry FOMOD archive; the shipped 00-core.ini documents Fleeing rare, never and often and sets Fleeing=rare, Debug=0](docs/presentation/screenshot-package.png)

Both shots come from a real local build of the tagged source. No in-game footage is published yet:
no fight has been played since 3.0.0 (see [Status](#status)).

## Requirements

SKSE64 for your game build, plus the Address Library release that matches that build (1.6.x uses
v11; 1.7.99/1.7.104 need All-in-One v13 or newer, which adds `versionlib-1-7-104-0.bin`).
SkyPatcher for the tiered style plugin, SkyUI + MCM Helper for the menu.

**Runtime-confirmed vs declared.** This distinction matters when deciding whether to update:

| Game build | State | Evidence |
|---|---|---|
| Skyrim AE 1.6.1170 (SKSE 2.2.8) | runtime-confirmed | plugin loads, initialises, reads a save, grades casters, excludes a For Honor master |
| Skyrim AE 1.6.629 – 1.6.1179 | declared only | version block advertises it; no run recorded |
| Skyrim AE 1.7.99 / 1.7.104 | declared only | version block carries `AddressLibraryV5`; **no run recorded** |
| Skyrim SE 1.5.97 | unsupported | plugin refuses to load (AE struct layout) |

The tiered styles need SkyTactics' plugin disabled; Dynamic Grip and For Honor are optional and
detected automatically.

## Install

1. Download `NemesisCombatAI <version>.zip` from [Nexus Mods](https://www.nexusmods.com/skyrimspecialedition/mods/185305) or the [latest release](https://github.com/SenjuWoo/NemesisCombatAI/releases/latest).
2. Install it with a FOMOD-capable manager (Mod Organizer 2, Vortex). The installer detects For Honor, Dynamic Grip, NPC Spell Variance, SkyTactics, SkyUI and MCM Helper and picks the matching options.
3. Disable `SkyTactics - Dynamic Combat Styles.esp` if the installer reports it active.
4. Start the game with SKSE. `Documents\My Games\Skyrim Special Edition\SKSE\NemesisCombatAI.log` shows the version, game build and the first verdicts.

Keep the previous version's archive so you can go back. `INSTALL.txt` in the archive's `00 Core`
folder ([source](package/00%20Core/INSTALL.txt)) has the full notes, including what to send with a
problem report.

## Settings

In game: Mod Configuration Menu, Nemesis Combat AI. Files:
`Data/SKSE/Plugins/NemesisCombatAI.d/*.ini`.

| Key | Values | Does |
|---|---|---|
| `Fleeing` | `never` · `rare` (default) · `often` | How readily enemies may be pushed into running away |
| `CasterTiers` | `0` · `1` | Regrade pure-caster combat styles by each caster's level |
| `GripTiers` | `0` · `1` | Only Trained-or-better fighters, never casters, switch Dynamic Grip grips |
| `Debug` | `0` · `1` | Log every verdict and release instead of the first 25, plus a line per tracked enemy every 4 s |
| `ForHonorMasterLevel` | `1`-`255` (default `50`) | Level from which For Honor gives a non-unique perk holder its movesets |
| `CasterStyle` | `Plugin.esp\|HexFormID` | Grade another mod's caster style too (one line per style) |

Later file names win (put your own changes in `99-mine.ini`); unknown keys are reported in the log.

## How it works

```mermaid
flowchart LR
  EV["Combat start · death · hit<br/>(SKSE events)"] --> MIND["Mind rating:<br/>level, skill, rank, title,<br/>doctrine (faction + race)"]
  MIND --> POL["Policy.h Think():<br/>pack state, leader, casualties"]
  POL -->|"tracked shift"| CONF[("Engine Confidence")]
  POL -->|"rout over"| TIMER["4 s re-check timer"] --> CONF
  CONF -->|"fight ends · death · unload · MCM off"| UNDO["shift taken off"]
  SAVE[("SKSE co-save")] <-->|"pending shifts"| POL
  STY["NemesisCombatAI_Styles.esp<br/>+ SkyPatcher INI"] --> NPC["31 tiered combat styles"]
  MIND -->|"caster level"| NPC
```

| Path | What |
|---|---|
| `src/` | Plugin source. `Policy.h` is the pure rating/morale policy, `main.cpp` the SKSE runtime, `StyleIds.h` is generated. |
| `tests/` | Host tests of the policy (no Skyrim needed). |
| `tools/` | `make_styles_esp.py` generates the styles plugin, its SkyPatcher INI and `StyleIds.h` from one table; `check_package.py` verifies them; `make_release_zip.py` builds the release archive; `verify_version_block.py` reads the SKSE version block out of a built DLL (the Address Library contract). |
| `package/` | Everything that ships except the DLL: plugins, MCM config, scripts, INIs, FOMOD, licences. |
| `extern/commonlibsse` | CommonLibSSE (libxse fork), pinned by submodule; it covers game builds 1.5.97 through 1.7.104 and reads Address Library formats 1-2 and 5. This plugin refuses 1.5.97 because it is compiled against the post-1.6.629 structure layout. |

## Building

Requirements: Visual Studio 2026 with the C++ x64 workload and Windows SDK, xmake 3.0+, Git, Python 3.

```powershell
git clone --recurse-submodules https://github.com/SenjuWoo/NemesisCombatAI
cd NemesisCombatAI
xmake f -p windows -a x64 -m release -y
xmake b -y                                    # plugin and host policy tests
./build/windows/x64/release/policy_tests.exe
python tools/verify_version_block.py build/windows/x64/release/NemesisCombatAI.dll --expect-version 3.1.0
python tools/check_package.py
python tools/make_release_zip.py build/windows/x64/release/NemesisCombatAI.dll ../NemesisCombatAI-3.1.0.zip --expect-version 3.1.0
```

The plugin is linked with the static C runtime, so it does not need the Visual C++ redistributable.
The build never deploys anything to your game. CI runs the same steps on every push, plus the
`policy_selftest` build that must abort.

## Status

3.1.0 fixes enemies that kept switching between running away and attacking. A rout used to be
re-decided at every re-evaluation: runners lost sight of each other, "nobody beside me" ended the
rout, they came back, and the leader's death (still recent) broke them again. A fighter that breaks
now keeps running for 12 seconds whatever it sees, and once it rallies it stays in the fight for 30
seconds unless someone else dies beside it. It also follows For Honor's own rule for who is a weapon
master, drops the unused KID file and adds a heartbeat to the debug log.

3.0.9 makes the mind race-aware and lighter. Doctrine also comes from race keywords, so skeletons,
Dwarven constructs and atronachs (creatures with no faction the doctrine table knows) are fearless
instead of being judged like untrained bandits; creatures never rout; a clearly stronger friend
still standing holds a losing band; titles match whole words; and hit events on untracked actors no
longer queue work.

3.0.8 was a gameplay fix: enemies ran away far too often. Vanilla bandits are Foolhardy or Brave,
so every flight came from this mod's morale shifts (a high-level player, low health and being
outnumbered each pushed untrained fighters toward Cowardly). With the new default only a breaking
pack can lower an enemy's nerve, never below Average, and the effect is lifted again after a few
seconds. See [CHANGELOG.md](CHANGELOG.md). Crash hardening from 3.0.7 and the 3.0.6 audit fixes are
included.

Observed with the 3.0.7 binary on Skyrim AE **1.6.1170.0 with SKSE 2.2.8** and a 333-plugin load
order: `plugin NemesisCombatAI.dll (00000001 NemesisCombatAI 03000070) loaded correctly`, both
settings files read, For Honor and Dynamic Grip found, `ready:`, casters graded
(`rabble=589 trained=443 veteran=288 elite=248`), styles restored on a world change, a save loaded
(`co-save: 0 pending`), casters graded again, and a For Honor master excluded from Dynamic Grip. No
error line, no crash log. No fight was played in that session.

3.0.9 was started on the same build on 2026-12-04 (loads, reads its three settings files, finds For
Honor and Dynamic Grip, registers its events); no save was loaded in that run. 3.1.0 was started the same way on the same day
(same lines, `forHonorMasterLevel=50`), main menu only.

**Not verified:** no fight has been played on 3.0.8, 3.0.9 or 3.1.0; their fleeing rules are covered
by host tests (a sweep of 233,280 fighter and fight combinations and a modelled rout sequence stepped second by second). The Confidence value
has not been read back in a played fight on any build after 3.0.0, and no 1.7.99/1.7.104 run
exists. Declared compatibility for 1.7.x is not proof.

## Licence and credits

The source and package files are released under the [MIT licence](LICENSE). The plugin statically
links CommonLibSSE (libxse fork, GPL-3.0-or-later with the Modding Exception and the GPL-3.0
Linking Exception), spdlog and fmt under their own licences; their notices and the licence texts
ship in [`package/00 Core/THIRD-PARTY-NOTICES.txt`](package/00%20Core/THIRD-PARTY-NOTICES.txt) and
`package/00 Core/licenses/`. Dynamic Grip is by bosn; no files or assets of Dynamic Grip, For Honor
or NPC Spell Variance are included.
