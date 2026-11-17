# Epic template boundary

File-by-file split between Epic template code and original campus code in this repository.
Measured on 2026-11-17 by scanning the first two lines of every `.cpp`/`.h`/`.cs` under `Source/` for the Epic Games copyright banner and cross-checking directory structure.

## How the split was measured

| Step | What was done |
| --- | --- |
| 1 | Listed every file under `Source/` (114 files: 112 `.h`/`.cpp`, 2 `.Target.cs`). |
| 2 | Grouped by banner: `Copyright Epic Games, Inc.` → template-derived; anything else → original. |
| 3 | Searched template-derived files for campus symbols (`Circuit`, `Calculus`, `Carry`, `SupplyStation`, `Extinguish`) to find edited template files. Result: no hits. |

## Result

| Group | Files | Origin |
| --- | --- | --- |
| `Source/*.Target.cs` | 2 | Epic template (target names left as `school`) |
| `Source/school/` root stubs | 9 | Epic template |
| `Source/school/Variant_Combat/` | 42 | Epic template (adventure/combat variant) |
| `Source/school/Variant_Platforming/` | 8 | Epic template |
| `Source/school/Variant_SideScrolling/` | 26 | Epic template |
| `Source/school/Calculus/` | 8 | **Original** |
| `Source/school/Circuit/` | 10 | **Original** |
| `Source/school/CircuitLab/` | 3 | **Original** |
| `Source/school/Interaction/` | 6 | **Original** |
| **Total** | **114** | 87 template · 27 original |

## Template-derived files (87)

- **Targets:** `Source/school.Target.cs`, `Source/schoolEditor.Target.cs`.
- **Root stubs:** `school.Build.cs`, `school.cpp/.h`, `schoolCharacter.cpp/.h`, `schoolGameMode.cpp/.h`, `schoolPlayerController.cpp/.h`.
- **`Variant_Combat/` (42), all of it:** `CombatCharacter`, `CombatGameMode`, `CombatPlayerController`, `AI/` (7 pairs), `Animation/` (3 pairs), `Gameplay/` (5 pairs), `Interfaces/` (3 pairs), `UI/CombatLifeBar`.
- **`Variant_Platforming/` (8), all of it:** `PlatformingCharacter`, `PlatformingGameMode`, `PlatformingPlayerController`, `Animation/AnimNotify_EndDash`.
- **`Variant_SideScrolling/` (26), all of it:** `SideScrollingCharacter`, `SideScrollingGameMode`, `SideScrollingPlayerController`, `SideScrollingCameraManager`, `AI/` (4 pairs), `Gameplay/` (4 pairs), `Interfaces/SideScrollingInteractable`, `UI/SideScrollingUI`.

These files keep Epic's terms and are not relicensed by this repository's MIT license.

## Original files (27)

`Calculus/` — `CalculusClassroom`, `CalculusLesson`, `CalculusTests`, `CalculusTypes`, `CalculusWidgets`.
`Circuit/` — `CircuitActors`, `CircuitManager`, `CircuitTests`, `CircuitTypes`, `CircuitWidgets`, `StudentProgress`.
`CircuitLab/` — `CircuitLabTests`, `SupplyStation`.
`Interaction/` — `CampusInteractable`, `CarryableItem`, `CarryComponent`, `InteractionTests`.

## What the boundary means

| Question | Answer |
| --- | --- |
| Was any template file edited to wire in the campus systems? | No. The campus classes are never referenced from `Variant_*` or the root stubs; the integration lived in Blueprints/Content that this repository does not include. |
| Does `school.Build.cs` count as original? | No. It carries the Epic banner and the template scaffold; only the `PublicIncludePaths` entries for `Variant_*` are template leftovers. |
| Is there still Content needed to run? | Yes. The module compiles, but no map, Blueprint or input asset ships here, so nothing is playable from this repository alone. |

## Compile check (2026-11-17)

| Field | Value |
| --- | --- |
| Command | `D:/UE_5.8/Engine/Build/BatchFiles/Build.bat schoolEditor Win64 Development -Project="D:/Projetos/campus-clash-unreal/CampusClash.uproject" -WaitMutex -FromMsBuild` |
| Result | `Result: Succeeded`, exit code 0, 116 s |
| Output | `D:/Projetos/campus-clash-unreal/Binaries/Win64/UnrealEditor-school.dll` (1,277,440 bytes, 2026-11-17 03:02) |
| Log | `D:/Build/logs/unreal-campus-clash-2026-11-17-0600.log` |
| Warnings | `C4305` double→float truncation in `Circuit/CircuitWidgets.cpp` (colour literals). No errors. |

`CampusClash.uproject` was added so UnrealBuildTool has a project to build; it declares the `school` module and the EnhancedInput, StateTree and Niagara plugins, and no Content.
