# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

**Implementer agent:** read `docs/tecnica/GUIA-IMPLEMENTADOR.md` first; it says which branch and stage to work on and how a session runs.

## What this repository is

A single-player arcade skirmish mod for **Arma Reforger 1.9.0.42** (Enfusion engine, Enforce Script). Contents today:

- `especificacao-mod-arcade-reforger.md` is the functional spec (the *what*), written in Portuguese.
- `docs/tecnica/` is the technical implementation spec (the *how*). Phases 1 (with 1.1 and 1.2), 2, 2.1, 3, 4, 4.1, 5, 5.1, 6 and 6.1 are detailed: every phase of the roadmap is refined.
  - Phase 1 stages run in this order: `fase-1/E0`, then `EM` (migration of the user's CLD_RIS addon), then `E1`…`E9`.
  - Phase 2 (assisted helicopter flight, `fase-2/`) runs `E0` (blocking flight spike) → `E1` (control base, `AER` module) → `E2` (camera flight) → `E3` (locks) → `E4` (assisted landing) → `E5` (orbit, autopilot, seat switch) → `E6` (integrated test).
  - Phase 2 was detailed before Phase 1 passed its integrated test (D-50): its `E0` runs on branch `fase-2-e0`, with no merge before Phase 1's P3 passes, and `E1`+ only start after Phase 1 is approved.
  - Phase 1.1 (`fase-1/E10`, D-53) adds the user's post-test requests: new wheel commands (formation, combat mode, heal, vehicle extras, in submenus), the squad roster (INF-06), auto-zeroing (INF-07, global module `ZER`, behind spike S1) and turret fine aim (Shift+Ctrl, LEG-T9). It runs after the Phase 1 wheel retest and P3, before Phase 2 `E1`.
  - Phase 1.2 (`D-59`, ART-01..04, module `ART` in `ARC_Core`) adds one mortar team per side that fires missions only the player calls (wheel and map). Its stage file is `fase-1/E11-fase-1-2.md`. It ran after E10 and was closed on 2026-12-11 (S5 approved; S6 and the other steps are pending, mentioned only when the user asks).
  - Phase 2 E1–E6 code was written on 2026-12-11 on branch `fase-2-e0`, before the E0 spike was played (`D-70`): every E0 choice is a `flight.*` field in `config.json` (defaults = preferred options), both actuators exist, and the probe stays (debug only) until E0 is decided. Next: the user plays `fase-2/roteiro-gameplay.md` (part A = E0, part B = flight tests); then the agent sets the defaults from the E0 log and tunes the PIDs from the `Tune` log (`logging.aer = DEBUG`). It came before Phase 2 `E1`, behind spikes S5 (AI artillery by script) and S6 (map click).
  - Phase 2.1 (`D-59`, AER-07, AER-12..17) adds third-person aim and aim attraction on aircraft weapons (a narrow exception to spec §1.4, `D-61`), fly-to-map-point, terrain avoidance, combat stabilization and a Battlefield-style stabilized manual mode. It was detailed on 2026-12-14 in `fase-2-1/` (branch `fase-2-1`, decisions `D-74`..`D-85`, questions `QT-17`..`QT-28`, each with a default). Its `E0` is a passive probe (P10–P12 and S4) that can run now; `E1`+ only start after Phase 2 is approved (`D-74`).
  - Phase 3 (infantry: INF-01 wounds, INF-02 ammo pickup, INF-04 marking, INF-05 readable AI) was detailed on 2026-12-14 after sabatina 6 (`docs/tecnica/12-sabatina-6-2026-12-14.md`) in `fase-3/` (branch `fase-3`, created from `fase-2-1`; decisions `D-86`..`D-100`, questions `QT-29`..`QT-40`, each with a default). It is the second exception to the phase gate (`D-86`): the `E0` probes (`ARC_InfProbe`, debug only) run before any feature code, then `E1`…`E6`; the integrated test (`E7`) and the merge only after Phase 2 is approved. New `ARC_Core` modules `WND`, `AMO`, `MRK`, `BHV` (`D-88`), each switchable in `modules.*`.
  - Phase 4 (battle structure: FRT-01..05 front line, TRC-02 voluntary swap, TRC-06 loadout, REQ-01 points, REQ-02 requisition shop without supports) was detailed on 2026-12-14 after sabatina 7 (`docs/tecnica/14-sabatina-7-2026-12-14.md`) in `fase-4/` (branch `fase-4`, created from `fase-3`; decisions `D-102`..`D-120`, questions `QT-41`..`QT-52`, each with a default). It is the third exception to the phase gate (`D-102`): `E0` (probe `ARC_BattleProbe`, debug only) runs now; `E1`+ only once `fase-3/E1` is in the code (`D-103`); `E2b` (helicopter hand-off on swap) only after `fase-2/E0` approves `flight.autopilotActuator = "PHYSICS"` (the `PHYSICS` gate); the integrated test (`E7`) and the merge only after Phases 2 and 3 are approved. New `ARC_Core` modules `FRT` and `REQ` (`D-104`).
  - Phase 4.1 (SEQ-01..03 kill streak and the four supports, plus the "Apoios" shop category) is in `fase-4-1/` (branch `fase-4-1`, created from `fase-4`). Its `E0` can run now; `E1`+ only after `fase-4/E6` is in the code; the support helicopter (`E5`) only behind the `PHYSICS` gate; the integrated test and merge only after Phase 4 is approved. New `ARC_Core` module `SEQ`.
  - Phase 5 (complete aircraft: AER-05 simplified damage, AER-06 controlled engine-out descent, AER-08 anti-air threat, missile warning and flares, AER-10 automatic rearm and repair) was detailed on 2026-12-14 after sabatina 8 (`docs/tecnica/16-sabatina-8-2026-12-14.md`) in `fase-5/` (branch `fase-5`, created from `fase-4-1`; decisions `D-121`..`D-138`, risks `R-85`..`R-107`, questions `QT-53`..`QT-62`, each with a default). It is the fourth exception to the phase gate (`D-121`): `E0` (probe `ARC_AirProbe`, debug only) runs now; `E1`…`E6` only once `fase-2-1/E1` is in the code and compiling (which implies Phase 2 approved), and `E3` also only after spike S20 approves a method; the integrated test (`E7`) only after Phase 2.1 is approved. New `ARC_Core` module `AAA` (`D-123`).
  - Phase 5.1 (AER-09 air support missions) is in `fase-5-1/` (branch `fase-5-1`, created from `fase-5`). Its `E0` can run now; `E1`+ only once `fase-5/E1`, `fase-3/E1` and `fase-4/E5` are in the code; the integrated test (`E3`) only after Phases 5 and 4.1 are approved. New `ARC_Core` module `MSN`.
  - Phase 6 (atmosphere and meta: PRG-03 difficulty, PRG-01 persistent profile, ATM-02 radio and subtitles, ATM-01 dynamic music, PRG-02 free and conquest modes) was detailed on 2026-12-14 after sabatina 9 (`docs/tecnica/18-sabatina-9-2026-12-14.md`) in `fase-6/` (branch `fase-6`, created from `fase-5-1`; decisions `D-139`..`D-162`, risks `R-108`..`R-132`, questions `QT-63`..`QT-74`, each with a default). It is the fifth exception to the phase gate (`D-139`): `E0` (probe `ARC_MetaProbe`, debug only) runs now; `E1`…`E6` only once `fase-3/E6`, `fase-4/E6` and `fase-4-1/E4` are in the code and compiling (`D-140`); `E7` (links to Phase 5) only once `fase-5/E1` and `fase-5-1/E1` are in the code (otherwise it stays pending); the integrated test (`E8`) only after Phases 3, 4 and 4.1 are approved. New `ARC_Core` module `ATM` (after `MSN`); `PRG` becomes `ARC_ProgressModule` (`Progress/`, same id and place). New services: `ARC_MatchRules` (core: mode and difficulty, valid with `PRG` off) and `ARC_Radio` and `ARC_ProfileStore` (runtime) (`D-141`). No new `modded` (`D-142`).
  - Phase 6.1 (ATM-03 random events, PRG-02 survival and officer hunt, AER-11 helicopter insertion) is in `fase-6-1/` (branch `fase-6-1`, created from `fase-6`). Its `E0` can run now, after `fase-6/E0`; `E1`…`E5` only once `fase-6/E4` and `fase-6/E6` are in the code; `E6` (insertion) only once `fase-4-1/E5`, `fase-5/E1` and `fase-6/E1` are in the code and a pilot is possible (spike S31, or the `PHYSICS` gate with `fase-2-1/E6`); the integrated test (`E7`) only after Phase 6 is approved (the AER-11 part only after Phases 4.1 and 5). New `ARC_Core` modules `EVT` and `INS` (both depend on ESC); no new `modded`. What stays out of the mod after Phase 6 (gamepad included) is listed in report 18 §8 and in `03-roteiro-de-fases.md` (`D-161`).
- Decisions were settled in nine sabatinas (debates between two judge agents): see `04-sabatina-*.md`, `05-sabatina-2-*.md`, `06-sabatina-3-*.md` (Phase 2), `08-sabatina-4-*.md` (Phase 1.1), `10-sabatina-5-*.md` (Phases 1.2 and 2.1), `12-sabatina-6-*.md` (Phase 3 and the asynchronous process), `14-sabatina-7-*.md` (Phases 4 and 4.1), `16-sabatina-8-*.md` (Phases 5 and 5.1) and `18-sabatina-9-*.md` (Phases 6 and 6.1).
- `tools/rdb_lookup.py` resolves resource GUIDs.

The addon lives in `ArcadeSkirmish/` at the repo root (created by Phase 1 `E0`). Work goes on one branch per phase, each created from the previous one (`fase-2-e0` → `fase-2-1` → `fase-3` → `fase-4` → `fase-4-1` → `fase-5` → `fase-5-1` → `fase-6` → `fase-6-1`); `master` only gets a phase after its integrated test passes.

Before any implementation task, read in this order: `docs/tecnica/README.md`, then `00-processo-e-regras.md` and `01-arquitetura.md` (always), then the stage file you are working on, then `apendice-a-api-verificada.md` before writing any engine call. If a stage file contradicts `01-arquitetura.md`, the architecture document wins; record the conflict.

## Build, test, logs

**The agent compiles by itself; always do it after code changes, before handing anything to the human:**

```powershell
& tools\compilar.ps1   # prints ARC errors/warnings, then "RESULTADO: OK" or "RESULTADO: FALHOU"
```

It runs Workbench headless (`-wbModule=ScriptEditor -validate -wbSilent -exitAfterInit`), which compiles and exits by itself. The exit code is always 0, so trust only the log line. The obsolete `SCR_JsonLoadContext`/`SCR_JsonSaveContext` warnings are expected. The input `.conf` override needs `resourceDatabase.rdb` regenerated: for that, run `powershell -File tools/empacotar.ps1` (it prints only the mod's errors, then "RESULTADO: OK" when the `.rdb` changed). In-game tests still need the human.

There is no lint or test runner. The user plays freely, with no script, through `tools/jogar.bat` (D-87). The agent's job is to write and compile code, create the resources, hand over a delivery note (`00-processo-e-regras.md` §8: what changed, what to try, taste defaults in use and where to change them, what the log will show), then check the stage's "Critério → evidência no log" table in the logs. Use Git Bash syntax. Use `python`, not `python3`.

```bash
# Resource GUIDs: never type a GUID from memory
python tools/rdb_lookup.py AIWaypoint_SearchAndDestroy.et
python tools/rdb_lookup.py --regex "^Prefabs/Groups/OPFOR/.*\.et$" --limit 100
python tools/rdb_lookup.py --guid 750A8D1695BD6998
# If it prints "layout check FAILED", don't trust the output.

# Local API docs (doxygen). Underscores are doubled in file names: SCR_AIGroup -> SCR__AIGroup
D1="/c/Program Files (x86)/Steam/steamapps/common/Arma Reforger Tools/Workbench/docs/ArmaReforgerScriptAPIPublic/html"
sed -e 's/<[^>]*>//g' "$D1/interfaceSCR__AIGroup-members.html" | grep -v '^\s*$' | grep -i waypoint | head -40
# Never open a whole doc page: they are huge. Always grep | head.
# Engine-level classes (BaseWorld, widgets, WeatherState, Math, FileIO, GameProject) are in the sibling EnfusionScriptAPI/html.

# After a gameplay test: summary of the latest game log ([ARC] lines + exceptions with ARC frames;
# Workshop mods flood the log with their own errors). tools/jogar.bat passes -arcDebug (forces debugging.enabled).
bash tools/log.sh
# The gameplay test script for the current build: docs/tecnica/fase-1/roteiro-gameplay.md
# Game logs (always filter: the files are tens of MB)
L=$(ls -td "/c/Users/Paulo/Documents/My Games/ArmaReforger/logs/"*/ | head -1)
grep -n "\[ARC" "$L/script.log" | tail -200
# Compile errors (Workbench logs)
W=$(ls -td "/c/Users/Paulo/Documents/My Games/ArmaReforgerWorkbench/logs/"*/ | head -1)
grep -n -E "SCRIPT +\(E\)|Can't compile|error" "$W/script.log" | head -50
```

## Sources of truth for engine APIs

Vanilla scripts are compressed inside `.pak` files, but `tools/vanilla.py` extracts them (with `Configs/`) to `vanilla/` (gitignored) and indexes classes, methods and enum values in `vanilla/index.db`. **Look things up there first; don't send agents to grep the docs or temp folders:**

```bash
python tools/vanilla.py enum EEditableEntityLabel ROLE_     # enum values (optional filter)
python tools/vanilla.py class SCR_Faction Catalog [--all]   # parent chain + method signatures (--all: inherited)
python tools/vanilla.py find GetFactionEntityCatalogOfType  # where a name is declared (SQL LIKE: use % as wildcard)
python tools/vanilla.py grep "EEntityCatalogType\.VEHICLE" --glob "*Spawn*" --limit 20   # real usage examples
python tools/vanilla.py extract                              # after a game update: re-extract and rebuild
```

Only use a class, method or enum you have seen in one of these:

1. `docs/tecnica/apendice-a-api-verificada.md`: signatures already checked, the divergences found, and proven snippets.
2. The vanilla source index above (`tools/vanilla.py`), extracted from this game install. Script classes only: native `proto` methods appear only when declared in a `.c` file.
3. The local doxygen docs above, which come from the `stable 1.8/1.9` docs branch.
4. The user's own addon **CLD_RIS** at `C:\Users\Paulo\Documents\My Games\ArmaReforgerWorkbench\addons\CLD_RIS`. It is the source of the stage EM port and the only code known to compile on this game version. Never edit it. Cite file and line when you copy from it.

**Mirror how the game does it.** Before implementing any interaction with the game (opening the map or a menu, giving items, AI behaviors, arsenals and supplies, gadgets), find the vanilla code that does the same thing and follow that path, citing file and line. For AI behaviors, also read the `.bt` tree inside the `.pak`. Example (E11): opening the map with `MenuManager.OpenMenu` instead of through the map gadget meant M did not close it, and an arsenal box that charges supplies left the AI with NO_AMMO.

The compiler has the final word. If it rejects a documented signature, adjust the call and add a row to the appendix's divergences section.

## Architecture (big picture)

- The addon is `ArcadeSkirmish` (GUID `C37777D48D50050B`, don't change it). Every class, input action, file and resource uses the `ARC_` prefix.
- **It absorbs CLD_RIS** (D-01, D-37 to D-43, scope cut by D-44).
  - Stage EM ports CLD_RIS faithfully, but only driverless driving from the gunner seat, turret aim and reticle, turret reload and a vehicles-only shop without points. The wallet and points, kill rewards, free mode, repair, points HUD, navigation and chat commands were not ported (D-44).
  - After that, CLD_RIS is retired and these features evolve only here.
  - The user removed the AI crew features (Insert, buy-with-crew) and the `,` and `.` group orders. Don't port them.
  - If CLD_RIS is loaded anyway, `ARC_Runtime` detects it and doesn't create its own copies.
- Two layers (`01-arquitetura.md` §1, §4):
  - `ARC_Runtime` runs in **any scenario**. It owns:
    - config and settings (JSON in `$profile:ArcadeSkirmish/`, defaults in code);
    - the typed event bus `ARC_Events`;
    - Log, Loc, Notify and Input (the wallet returns in Phase 4, inside `REQ`, and leaves the runtime, D-105);
    - the global modules `SHP`, `VEH` and `HUD` (the inherited features, ticked every frame in that order, which mirrors CLD_RIS's `Update`);
    - from Phase 2, the global module `AER` (assisted flight, ticked last). It is global only because it needs a per-frame tick (D-47, D-48). `flight.scope` = `"SKIRMISH"` (the user's choice, QT-04: acts only while `ARC_Core` is RUNNING) or `"ANYWHERE"` (a config option only). It does not yield to CLD_RIS. From Phase 5 it also holds the aircraft side (simplified damage, controlled descent, flares, rearm) in classes without their own tick: the aircraft registry (by `EntityID`, D-123) and `ARC_RotorScale`, the single writer of the rotor force scale (D-127).
  - `ARC_Core` is the skirmish. `ARC_SkirmishGameModeComponent` creates it, and only in the mod's own sub-scene worlds (`ARC_Eden.ent`, `ARC_Arland.ent`). It owns:
    - the services Visibility, Possession, AimPoint, Content, SectorGrid and, from Phase 3, `ARC_KillCredit` (D-89);
    - the toggleable `ARC_Module`s, registered in this order: ESC (director), TRC (body swap), INF (squad commands), PRG (assists), ART (mortar, Phase 1.2), then WND (wounds), AMO (ammo pickup), MRK (marking) and BHV (readable AI, depends on ESC) from Phase 3, then FRT (front line, depends on ESC) and REQ (requisition, owns the wallet) from Phase 4 and SEQ (kill streak and supports) from Phase 4.1 (D-104), then AAA (anti-air threat, depends on ESC) from Phase 5 and MSN (air support missions, depends on ESC) from Phase 5.1 (D-123), then ATM (atmosphere: radio and music) from Phase 6 and EVT (random events, depends on ESC) and INS (helicopter insertion, depends on ESC) from Phase 6.1 (D-141). From Phase 6, PRG is `ARC_ProgressModule`.

    Its `GetConfig()` / `GetNotify()` / … getters delegate to the runtime.
  - Functional-spec requirements apply only inside the skirmish. Only the inherited features are global.
- Entry points are a closed list:
  - the game-mode component;
  - `ARC_Hooks.c`, which holds every `modded`:
    - `ArmaReforgerScripted.OnUpdate` calls `ARC_Runtime.StaticTick`, which then ticks `ARC_Core`;
    - no `SCR_DamageManagerComponent` and no `SCR_ChatPanelManager` (kill rewards and chat commands were not ported, D-44). Phase 3 makes `OnControllableDestroyed` (game-mode component) produce `m_OnEntityDestroyed`, which feeds `ARC_KillCredit` → `m_OnKillCredited`; a `modded SCR_DamageManagerComponent.OnDamageStateChanged` is plan B only (D-89);
    - Phase 2 (D-49): `SCR_HelicopterControllerComponent.OnPrepareControls()` writes the virtual stick (or, only if the spike says so, `SCR_CharacterControllerComponent.OnPrepareControls`), and `SCR_VehicleDamageManagerComponent.ProcessCollision` gives the landing touch tolerance. From Phase 5 (D-125), the same `modded SCR_VehicleDamageManagerComponent` also gets `HijackDamageHandling`, a pure pass-through to `ARC_AircraftDamage` behind a static flag, only for registered aircraft (plan B: the helicopter subclass);
    - Phase 3 (D-90): `SCR_CharacterDamageManagerComponent`, only `HijackDamageHandling` and `OnLifeStateChanged`, pass-through to `WND` behind a static flag (skirmish RUNNING and `WND` on);
    - Phases 6 and 6.1: none (D-142);
  - `modded enum ChimeraMenuPreset`.
- Turning any module off in `config.json` must not cause errors.
- Skirmish logic runs on module ticks, not per frame. Only UI, input, the inherited global modules and the `AER` flight loop (D-47: only with an active session, at most 0.3 ms, no per-frame `TraceMove`) run per frame. Logic never touches widgets; UI asks modules to act through method calls (no RPC; single player).
- UI is built in code. Interactive skirmish screens live inside one generic menu, `ARC_PanelMenu`, whose layout is a single root frame created by the human. The inherited HUD keeps its CLD_RIS layer (10000) and positions. `ARC_Notify` is the only message channel. All visible text goes through `ARC_Loc.T("key")`, in both pt_br and en.
- Input is added by patching `Configs/System/chimeraInputCommon.conf`, the same way CLD_RIS does it. The inherited features keep the CLD_RIS keys (F6–F9; PgUp/PgDn, Home/End, `-`/`=` and Num1/3/7/9 in the shop; WASD in the gunner seat; Shift, Caps Lock, R), and those keys are reserved for them. The skirmish uses F10, F11 and T; Phase 3 adds `ARC_InfContext` with `ARC_InfAct` (hold, default H) and `ARC_Mark` (click, default middle mouse), fallbacks per D-93. Phase 4 adds `ARC_VoluntarySwap` (click) in `ARC_Context`, on the first key of F1 → F2 → Num5 that probe P13 finds free (default F1), so F1, F2 and Num5 are no longer free as P13 decides (D-115). Phase 5 adds `ARC_AerFlare` (click, flares) in the new `ARC_AircraftContext` (any seat of a registered aircraft, skirmish), on the key probe P15 picks (D-131); F9 stays reserved and AER-10 rearm is automatic, with no key (D-132). No new key in Phases 6 and 6.1 (D-157): the profile page opens from a button in F10, and insertion is a line of the F6 shop. F5 and Insert are debug keys (always on through `jogar.bat`) and `,`/`.` belong to the helicopter orbit (D-73): none of them is free. Per-context key map: `01-arquitetura.md` §10. Phase 2 flight uses its own `ARC_Aer*` actions: movement on W/S/A/D and Shift/Ctrl, active only in the pilot seat, plus the keys proposed in `fase-2/E1` AER-T6 (H, G, I, U, Y, J, Num8/2/6/4), approved by the user (QT-05). Never read flight intent from the vanilla cyclic actions: they include the mouse. No gamepad (out of scope, D-159).
- All vanilla prefab GUIDs live in `ARC_Resources.c`. Faction content (characters, groups, vehicles) is discovered at runtime by `ARC_ContentCatalog`, not hardcoded. Balancing numbers come from `ARC_Config`. One documented exception: the 42 fixed shop vehicles in `Legacy/ARC_LegacyCatalog.c`, kept, from Phase 4, only in the global shop outside the skirmish (D-107).
- There is no wallet today: D-44 dropped points, the wallet and kill rewards from the CLD_RIS port (the shop is vehicles only, all free). Kills become credit events (`m_OnKillCredited`, D-89). The wallet (`ARC_Wallet`, CLD_RIS point scale, D-41) returns with REQ in Phase 4, which evolves the inherited shop rather than adding a second one.

## Hard rules that aren't obvious

- **The user only runs gameplay tests** (decided 2026-12-06; freely and with no script since 2026-12-13, D-87). The agent does everything else: compiling, creating `.et`/`.ent`/`.layout`/`.conf`/`.meta` resources, regenerating the resource database and reading logs. This replaces the old split where the human created resources through `H-xx` steps: the agent does the `H-xx` steps itself whenever a tool can.

- **Division of labour** (D-87). The agent writes code (`.c`, `addon.gproj`, the input `.conf` patch, JSON defaults, docs), compiles, and creates `.et`/`.ent`/`.layout`/`.conf`/`.meta` resources and the resource database whenever a tool allows. The human only playtests, freely and with no script; a `H-xx` step goes to the human only when no tool can do it. Each delivery ends with a delivery note (`00` §8), not a scripted test request; a stage is done when the agent has checked its "Critério → evidência no log" table in a free session of at least 10 min and the user raised no defect (`00` §9).
- **CLD_RIS migration** (`fase-1/EM-migracao-cld-ris.md`, `01-arquitetura.md` §10–11):
  - The port is faithful: only mechanical swaps (prefix, `ARC_Log`, `ARC_Loc`, `ARC_Config`, `ARC_Notify`).
  - Any later change to an inherited feature must re-run the EM golden tests (RNF-07).
  - Don't give the reserved inherited keys to new functions.
  - Don't use `SCR_HintManagerComponent`.
  - Never use the vanilla slave/playable group.
- **Hard AI cap.** Every AI spawned in a skirmish, by any module, goes through the director's budget (D-34). The cap has no exceptions; it also applies to owned crews (SEQ, EVT, INS, probes), through the `CREW` budget mode (D-153).
- **AI skill.** Only `ARC_SquadFactory` (`ApplyDifficulty`) touches AI skill (`SetAISkill`, `SetPerceptionFactor`), and only the enemy's (D-146).
- **No AI pilot in the player's aircraft** (D-113): no AI soldier flies it, not in assisted flight, not on autopilot, not in the TRC-02 hand-off. A support aircraft (SEQ-02 gunship; AER-11 insertion in Phase 6.1, with the player as a passenger, D-155) may have an AI crew, only through the director's budget.
- **Scope.** Don't build features from future phases. Hooks such as interfaces and events are fine.
- **Enforce Script pitfalls** (full table in `00-processo-e-regras.md` §7.1):
  - There is no ternary operator and no method overloading; use default parameters instead.
  - Arrays must be initialised. Owned members need `ref array<ref T>`.
  - Overrides need `override`. Every `modded class` method must call `super`.
  - `Math.RandomInt` max is exclusive.
  - `int / int` is integer division.
  - Remove `CallLater` callbacks in `Shutdown()`.
- **Logging.** Every log line goes through `ARC_Log` and starts with `[ARC][<MODULE>]`.
- **Traceability.**
  - Task IDs are `<REQ>-T<n>`, plus `CORE-T`, `CAT-T`, `LEG-T` (CLD_RIS port), `E9-T`, and `H-nn` for human tasks. Cite them in file headers and commit messages.
  - Decisions are `D-xx`, risks `R-xx`, open questions for the user `QT-xx`, all in `02-decisoes-riscos-questoes.md`.
- **Finishing a stage.** Fill in its "Registro de implementação" section: what was done, deviations, and why. The definition of done is in `00-processo-e-regras.md` §9.
- **Blocking spikes.** These can force a design change:
  - the possession spike (E0 test 8);
  - the player-in-AI-group spike (E7, INF-03-T6);
  - CLD_RIS detection: `GameProject.GetLoadedAddons` or `"CLD_RIS".ToType()` is documented but not yet compiler-verified (EM, LEG-T1);
  - the flight spike (Phase 2 `E0`, AER-T0). It picks the actuator (virtual stick or direct physics), the collective mode, the seat-switch method and the camera. Plan C for the empty-seat autopilot goes to the user (QT-07); an AI pilot in the player's aircraft is forbidden (D-16, D-34, D-113).

  When a stage gives a plan B, follow it. Don't improvise a different architecture.
- **Decision process.**
  - Important design decisions are debated by Opus agents, which delegate heavy reading to Haiku or Sonnet.
  - Questions that come down to the player's taste always go to the user, even when the agents agree.
