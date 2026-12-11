# Children of Lilith SKSE

A native replacement for the Papyrus layer of **Children of Lilith** (Nexus 68638), built with
CommonLibSSE-NG.

The mod's script layer runs on a chain of `RegisterForSingleUpdate` loops, one of them at 0.2 s for
as long as a concentration spell is held. This project moves that work into a DLL.

## Status

**Phase 0. Measurement only.**

Phase 0 reads configuration, indexes every race, and reports what the game thinks the player is.
It changes no behaviour, writes nothing to a save, installs no hooks, and patches no code. It is
safe to install alongside the unmodified mod.

Nothing in this repository has been verified in a running game yet. A build that loads is not a
feature that works.

## Why race detection comes first

Children of Lilith decides whether the player can transform using two EditorID string comparisons:

```
MiscUtil.GetRaceEditorID(currentRace) == "WerewolfBeastRace"
MiscUtil.GetRaceEditorID(currentRace) == "DLC1VampireBeastRace"
```

That recognises exactly two vanilla races and nothing else. A custom werewolf race, a humanoid
Vampire Lord race, or a mod that overrides `DLC1VampireBeastRace` in place is invisible to it. The
same file derives a vampire race by appending the string `Vampire` to a race's EditorID, which only
holds for vanilla naming.

The DLL replaces both with predicates that name their own reason:

| Signal | How it is tested | Configurable |
|---|---|---|
| beast form race | EditorID substring | yes, `sBeastRaceMatches` |
| beast form race | explicit form, `Plugin.esp:LOCALID` | yes, `sBeastRaceForms` |
| beast form | keyword on the actor, then on the race | yes, `sBeastFormKeywords` |
| vampire race | EditorID substring | yes, `sVampireRaceMatches` |
| vampire race | explicit form | yes, `sVampireRaceForms` |
| vampire | keyword on the actor, then on the race | yes, `sVampireKeywords` |

Every verdict records which predicate fired, and the log prints it. A custom race is supported by
adding its EditorID or form to the INI, with no rebuild.

No form id is hardcoded. Races are found by walking the `RACE` records and comparing EditorIDs,
and keyword tests use `HasKeywordString`, which matches by name.

## Install

Copy `SKSE/Plugins/ChildrenOfLilith_SKSE.dll` and `ChildrenOfLilith_SKSE.ini` into a mod folder.
The plugin ships no `.esp`, so it adds nothing to the load order.

Requires SKSE64 for your game version and the matching Address Library.

The log is written to `Documents\My Games\Skyrim Special Edition\SKSE\ChildrenOfLilith_SKSE.log`.

## Configuration

`ChildrenOfLilith_SKSE.ini`, next to the DLL. Parsed last value wins, so a later line overrides an
earlier one. The file is re-read within a second of a change, with no relaunch.

Under Mod Organizer 2 the first write into `Data\SKSE\Plugins` is redirected into the Overwrite
folder and then shadows the mod's own copy. The log prints the exact path the file was read from.

## Build

```
CommonLibSSE-NG   github.com/alandtse/CommonLibSSE-NG   branch ng   tag v16.12.0
```

1. Visual Studio 2022 with Desktop development with C++
2. CMake 3.21 or newer
3. `VCPKG_ROOT` set to a bootstrapped vcpkg
4. Place CommonLibSSE-NG at `lib/commonlibsse-ng`
5. `cmake --preset se` then `cmake --build --preset se`

Presets:

| Preset | Runtimes | Notes |
|---|---|---|
| `se` | Skyrim SE 1.5.97 | the verified target |
| `flatrim` | SE and AE in one DLL | compiles; unlaunched |

Skyrim VR is not supported. CommonLibSSE-NG resolves VR relocations as raw offsets rather than
address-library ids, so a VR build cannot be produced without a VR binary to derive them from.

Output: `dist/ChildrenOfLilith_SKSE.dll`.

## Licence

GPL-3.0-or-later. This plugin links CommonLibSSE-NG statically, and upstream states that a plugin
which does so forms a combined work with it. See `LICENSE` and `THIRD-PARTY-NOTICES.md`.

Nothing third-party is redistributed here: no Skyrim data, no Children of Lilith assets, no SKSE
binaries, no CommonLibSSE-NG source.
