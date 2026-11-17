# Campus Clash — Unreal C++ Source Study

Selected C++ source and design data from an educational campus prototype built with **Unreal Engine 5.8**. The project explores interactive circuit exercises, calculus lessons and carrying/interaction systems.

> This repository is a source-code study. It does not include the original project's Content assets, maps, Blueprints or a standalone playable build. Cloning it alone does not produce a runnable Unreal project.

| | |
|:--|:--|
| **Live demo** | Unreal project — no hosted demo (source study) |
| **Screenshots** | Pending — see [docs/CAPTURE_GUIDE.md](docs/CAPTURE_GUIDE.md) |
| **Stack** | Unreal Engine · C++ |
| **License** | MIT for original code — [LICENSE](LICENSE) |

## Systems to explore

| Path | Focus |
| --- | --- |
| `Source/school/Circuit/` | Circuit exercise flow, widgets, progress and tests |
| `Source/school/CircuitLab/` | Workstations and laboratory gameplay |
| `Source/school/Calculus/` | Lesson logic, classroom interaction and tests |
| `Source/school/Interaction/` | Carryable objects and interaction components |
| `DesignData/` | CSV inputs and balancing data |

The source also contains Unreal template-derived character and game-mode code, including the `Variant_*` directories. These provide context for integration and are not presented as entirely original engine systems. Engine and third-party materials retain their applicable terms; this repository does not relicense them.

## Technical focus

- Separation of exercise data, gameplay actors and UI widgets.
- Validation of circuit inputs and explicit exercise-state transitions.
- Carry/pickup interactions and station-based challenges.
- C++ automation test sources alongside the gameplay modules.

## Integration requirements

To experiment with these modules, use an appropriately licensed Unreal installation and supply the project-specific assets and configuration in your own Unreal project. Review module dependencies in `Source/school/school.Build.cs` and all asset references before attempting integration. The included targets document the original module layout; no turnkey reconstruction is claimed.

## Verification

The `school` module compiles against Unreal Engine 5.8 (`schoolEditor Win64 Development`, exit code 0, 2026-11-17) using the `CampusClash.uproject` added for that check. On 2026-11-17 the project gained its first playable session: `Config/DefaultEngine.ini` points at `/Engine/Maps/Entry` with `ACampusGameMode`, which builds a 40 m x 40 m room (floor, four walls, a movable light and a `PlayerStart`) from engine primitives at `InitGame` time. The session runs with `UnrealEditor.exe CampusClash.uproject /Engine/Maps/Entry -game -campusroomshot` (screenshot `Saved/Screenshots`); the log shows `Game class is 'CampusGameMode'` and `CAMPUS sala: 7 atores montados`. There is still no circuit bench or lesson in the room, so the game itself is not play-tested. Automated tests in the source still need the full Unreal project context. The Epic-template/file split is listed in [docs/TEMPLATE_BOUNDARY.md](docs/TEMPLATE_BOUNDARY.md). See [verification notes](docs/PORTFOLIO_VALIDATION.md).

---

## What I would do next

- Capture editor and gameplay screenshots that show which systems are original code.
- Document the Epic template boundaries file by file so the split is unambiguous. (Done: `docs/TEMPLATE_BOUNDARY.md`.)
- Turn the circuits/calculus hooks into a small standalone Unreal module.

## License

Original code and design data in this repository are released under the MIT license - see [LICENSE](LICENSE). Unreal Engine template-derived files (for example Source/school/Variant_*), engine code and third-party assets keep their original terms and are not relicensed here.
