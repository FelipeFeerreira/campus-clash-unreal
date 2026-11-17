# Functional plan: one playable room, C++ only

Goal: a Windows build that opens a room where the player completes one circuit exercise and one calculus lesson, with **no Content** (no map, Blueprint, DataTable, material, input asset or Niagara system).

Measured on 2026-11-17 against `main` at `b59e1b1`, working tree clean. Nothing in this plan has been built or played yet.

## What the measurement says

| Fact | Value |
| --- | --- |
| Tracked folders | `Source/`, `DesignData/`, `docs/`, `CampusClash.uproject`, README, LICENSE |
| `Content/` | absent |
| `Config/` | absent |
| Module | `school` compiles (`UnrealEditor-school.dll`, 2026-11-17 03:02); no gameplay session ever verified |
| Engine | `D:/UE_5.8`; `/Engine/Maps/Entry.umap` and `/Engine/BasicShapes/Cube.uasset` exist |
| `DesignData/CampusClash/*.csv` | 5 files, UTF-8 without BOM, headers match the C++ row structs, all quiz/board rows marked `bProvisional=True` |
| Concrete gameplay entry point | none: `AschoolGameMode`, `AschoolCharacter`, `AschoolPlayerController` are all `UCLASS(abstract)` |
| Input | Enhanced Input only, through `UInputAction*` properties that are null without assets |
| Missing `/Game` references | `M_CircuitTint`, `SKM_Manny_Simple`, `MM_Idle`, `Lvl_Techridge` (hard/soft references in C++) |

## What already runs without any Content

| Layer | File | State |
| --- | --- | --- |
| Circuit maths and phases | `Circuit/CircuitManager.cpp` | complete, no assets |
| Circuit actors | `Circuit/CircuitActors.cpp` | complete; cube meshes from `/Engine/BasicShapes`, labels via `UTextRenderComponent`; spawns its own 5 parts and the extinguisher |
| Circuit UI | `Circuit/CircuitWidgets.cpp` | complete Slate/UMG built in C++ (workbench panel + HUD prompt) |
| Circuit data fallback | `CircuitActors.cpp:307-316` | hardcoded 5-part catalog when no DataTable (10 V, 4/9/19 ohm, 1 ohm lamp) |
| Progress save | `Circuit/StudentProgress.cpp` | complete (`SaveGame`, reputation, best grades) |
| Calculus logic | `Calculus/CalculusLesson.cpp` | complete: intro, difficulty, timed questions, board ordering, grade |
| Calculus UI | `Calculus/CalculusWidgets.cpp` | complete, C++ only |
| Calculus room | `Calculus/CalculusClassroom.cpp` | logic + widget work; professor mesh/anim load fails silently; content only from `QuestionTable`/`BoardTable` |
| Carry interaction | `Interaction/` + `CircuitLab/SupplyStation.cpp` | complete but **not needed** for the minimum path (the bench ships its own parts) |

So the missing piece is an entry point, a room built from engine primitives, runtime data, and input — not gameplay logic.

## Minimum path, step by step

| # | Step | Files | Owner |
| --- | --- | --- | --- |
| 1 | Runtime CSV loader for the three tables (`CircuitComponents`, `CalculusQuestions`, `CalculusBoard`) | `Game/CampusData.h/.cpp` | Arcade |
| 2 | Concrete `AGameModeBase` that builds the room, spawns a `APlayerStart`, sets classes, binds circuit completion, hands the lesson the tables | `Game/CampusGameMode.h/.cpp` | Arcade |
| 3 | Concrete pawn: `AschoolCharacter` subclass with legacy (non-Enhanced) input bindings | `Game/CampusCharacter.h/.cpp` | Arcade |
| 4 | Concrete controller: empty `AschoolPlayerController` subclass (base is abstract) | `Game/CampusPlayerController.h/.cpp` | Arcade |
| 5 | Canvas HUD: title, `[E]/[G]` prompt, keys, circuit/lesson status | `Game/CampusHUD.h/.cpp` | Arcade |
| 6 | Engine + input config (GameMode class, `/Engine/Maps/Entry`, axis mappings) | `Config/DefaultEngine.ini`, `Config/DefaultInput.ini` | Arcade |
| 7 | Build, run, fix what the log shows | — | Arcade + Felipe to play |

Estimated first working window: 2–3 h of Arcade work, then one build and one play session.

## File-by-file

### Create

| File | Content | Depends on decision |
| --- | --- | --- |
| `Source/school/Game/CampusData.h/.cpp` | `UCampusData` (plain UObject or static helper): `LoadTable<T>(Path, RowStruct)` using `FFileHelper::LoadFileToString` + `UDataTable::CreateTableFromCSVString` (available at runtime in 5.8 — `DataTable.h:351`, outside `WITH_EDITOR`), sets `RowStruct` first, logs row count; returns null + `UE_LOG(Error)` on failure | no |
| `Source/school/Game/CampusGameMode.h/.cpp` | Concrete `ACampusGameMode : AGameModeBase`. Constructor sets `DefaultPawnClass`, `PlayerControllerClass`, `HUDClass`. `InitGame` (not `BeginPlay` — pawn spawns before BeginPlay) spawns: floor 40×40 m from `/Engine/BasicShapes/Cube`, 4 walls, `ADirectionalLight` + `ASkyLight`, `APlayerStart` at `(0,0,120)`, `ACircuitWorkbench` at `(0,0,0)`, one closed `ADoorActor`, `ACalculusClassroom` deferred at `(1500,0,0)` with CSV tables, `StartDelay=1e6`, `CampusLevel=/Engine/Maps/Entry`. Binds `Bench->Circuit->OnChanged` (`FCircuitChanged`); on `Passed` starts a 2 s timer → `PC->CloseCircuitPanel(); Classroom->BeginLesson();` | yes: one map vs two; immediate lesson vs door |
| `Source/school/Game/CampusCharacter.h/.cpp` | Concrete `ACampusCharacter : AschoolCharacter`. Override `SetupPlayerInputComponent`: `BindAxis("MoveForward"/"MoveRight"/"Turn"/"LookUp")` → `DoMove`/`DoLook`; `BindAction("Jump", IE_Pressed/Released)` → `DoJumpStart/End`. No Enhanced Input, no assets, no mesh required | no |
| `Source/school/Game/CampusPlayerController.h/.cpp` | `ACampusPlayerController : AschoolPlayerController`, concrete only; constructor clears cursor and touch defaults. Inherits `E`/`G`/`Esc` bindings, carry component, circuit panel and `GetCircuitPrompt()` | no |
| `Source/school/Game/CampusHUD.h/.cpp` | `ACampusHUD : AHUD`, `DrawHUD` with `Canvas` + `GEngine->GetSmallFont()`: title, `PC->GetCircuitPrompt()`, controls line, "circuito aprovado / aula liberada". Optionally call `PC->SetCircuitHUDVisible(false)` to avoid a duplicate UMG prompt | no |
| `Config/DefaultEngine.ini` | `[/Script/EngineSettings.GameMapsSettings]` `GameDefaultMap=/Engine/Maps/Entry`, `EditorStartupMap=/Engine/Maps/Entry`, `GlobalDefaultGameMode=/Script/school.CampusGameMode`; project name | yes: commit Config at all (my limits forbid me to write it) |
| `Config/DefaultInput.ini` | `[/Script/Engine.InputSettings]` `+AxisMappings=(AxisName="MoveForward",Key=W,Scale=1)` etc., `+ActionMappings=(ActionName="Jump",Key=SpaceBar)` | no |

### Reuse unchanged

| File | Why it is enough |
| --- | --- |
| `Circuit/CircuitActors.cpp` | bench, parts, extinguisher, doors, labels, hardcoded catalog fallback; `RunTest` already saves the grade and unlocks doors |
| `Circuit/CircuitManager.cpp`, `CircuitTypes.h` | pure logic; `Passed`/`Burning`/`Cleared` phases |
| `Circuit/CircuitWidgets.cpp` | workbench panel (mouse) and prompt; built without assets |
| `Circuit/StudentProgress.cpp` | grade persistence and reputation; used by the HUD |
| `Calculus/CalculusLesson.cpp` | full lesson state machine; needs `SetContent` only |
| `Calculus/CalculusWidgets.cpp` | full UI; no asset references |
| `Calculus/CalculusClassroom.cpp` | `BeginPlay` reads only `QuestionTable`/`BoardTable`; deferred spawn can set them before `BeginPlay`; `BeginLesson` is public and idempotent (`if (!PC || Widget) return`) |
| `school.Build.cs` | already has `Engine`, `UMG`, `Slate`, `InputCore`, `Niagara`; CSV loading needs no new module |

### Files that would need editing (avoided in this plan)

| File | Would be needed if | Alternative used |
| --- | --- | --- |
| `schoolGameMode.h/.cpp` | we removed `abstract` | new subclass |
| `schoolCharacter.cpp` | we wanted Enhanced Input | new subclass, legacy axis bindings |
| `schoolPlayerController.h/.cpp` | we wanted a non-abstract controller | new subclass |
| `CalculusClassroom.cpp` | we wanted a data reload after `BeginPlay` | deferred spawn + public `BeginLesson` |
| `CampusClash.uproject` | we need `DesignData/` staged into a packaged build | unresolved; editor/`-game` runs read `FPaths::ProjectDir()` directly |

## Known gaps and fallbacks

| Missing asset | Effect without it | Fallback |
| --- | --- | --- |
| `M_CircuitTint` | tint/glow parameters ignored; parts are plain white cubes | playable; labels carry the meaning |
| `SKM_Manny_Simple`, `MM_Idle` | professor invisible, no idle animation; camera still turns | lesson UI is text-only; acceptable for the criterion |
| Niagara systems | no fire/spray/explosion VFX; logic still runs | fire is a red pulsing cube + light |
| DataTable `.uasset` | `QuestionTable`/`BoardTable` null → lesson with 0 questions ends immediately | runtime CSV tables |
| Input actions/IMC | null `BindAction` calls, no movement | legacy axis mappings |
| `Lvl_Techridge` | "Campus" button in the lesson calls `OpenLevel` on a missing map | set `CampusLevel=/Engine/Maps/Entry` |

## Build and check

```bat
D:/UE_5.8/Engine/Build/BatchFiles/Build.bat schoolEditor Win64 Development ^
  -Project="D:/Projetos/campus-clash-unreal/CampusClash.uproject" -WaitMutex -FromMsBuild
```

Then open the editor on `/Engine/Maps/Entry` (or `UnrealEditor.exe CampusClash.uproject /Engine/Maps/Entry -game`) and check, in this order:

1. Room exists, player stands on the floor, `WASD` + mouse work.
2. `G` grabs a part, `E` opens the bench, 10 V + 9 ohm + lamp → `RunTest` passes, grade appears in the prompt.
3. 2 s later the calculus widget opens; answer 2 questions and the board; result screen appears.
4. Log has no `Failed to load` for `/Game/...`, and one line per table row count.

## Decisions for Felipe

| # | Decision | Default in this plan |
| --- | --- | --- |
| 1 | One room with circuit + calculus, or two levels through a door | one room, lesson starts 2 s after a pass |
| 2 | Are the provisional quiz/board rows acceptable? `CalculusQuestions.csv` `Medium_01` also has the correct answer duplicated as `Wrong1` and `Wrong3`; `QuestionsPerLesson=5` but only 2 rows exist per difficulty | play as-is, fix data later |
| 3 | Commit `Config/` and allow `Source/` edits by Arcade | yes (my limits exclude me from both) |
| 4 | Invisible player capsule and text-only room accepted for the first build | yes |
| 5 | Stage `DesignData/` into packaged builds (uproject change) | not needed for editor/`-game`; needed before a Shipping test |

## Unverified

- `/Engine/Maps/Entry` may carry a `WorldSettings` GameMode override; if it does, `GlobalDefaultGameMode` is ignored and the fallback is `?game=/Script/school.CampusGameMode`.
- `UDataTable::CreateTableFromCSVString` behavior with the `bProvisional` bool and enum names is inferred from the header and CSV headers, not executed.
- Whether an `/Engine` map and `/Engine/BasicShapes` cook into a packaged Windows build.
- No build, PIE session, automation test or screenshot was produced for this plan.
