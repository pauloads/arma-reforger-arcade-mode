# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repository is

A single-player arcade skirmish mod for **Arma Reforger 1.9.0.42** (Enfusion engine, Enforce Script). Contents today:

- `especificacao-mod-arcade-reforger.md` is the functional spec (the *what*), written in Portuguese.
- `docs/tecnica/` is the technical implementation spec (the *how*). Only Phase 1 is detailed. Its stages run in this order: `fase-1/E0`, then `EM` (migration of the user's CLD_RIS addon), then `E1`…`E9`. Phases 2–6 are outlined in `03-roteiro-de-fases.md`.
- Decisions were settled in two sabatinas (debates between two judge agents): see `04-sabatina-*.md` and `05-sabatina-2-*.md`.
- `tools/rdb_lookup.py` resolves resource GUIDs.

No mod code exists yet. Stage E0 creates the addon in `ArcadeSkirmish/` at the repo root. The repo is a git repository with no commits yet.

Before any implementation task, read in this order: `docs/tecnica/README.md`, then `00-processo-e-regras.md` and `01-arquitetura.md` (always), then the stage file you are working on, then `apendice-a-api-verificada.md` before writing any engine call. If a stage file contradicts `01-arquitetura.md`, the architecture document wins; record the conflict.

## Build, test, logs

**The agent compiles by itself; always do it after code changes, before handing anything to the human:**

```powershell
& tools\compilar.ps1   # prints ARC errors/warnings, then "RESULTADO: OK" or "RESULTADO: FALHOU"
```

It runs Workbench headless (`-wbModule=ScriptEditor -validate -wbSilent -exitAfterInit`), which compiles and exits by itself. The exit code is always 0, so trust only the log line. The obsolete `SCR_JsonLoadContext`/`SCR_JsonSaveContext` warnings are expected. The input `.conf` override needs `resourceDatabase.rdb` regenerated: for that, run Workbench with `-gproj <addon.gproj> -packAddon -packAddonDir <scratch dir> -exitAfterInit` (the human's Workbench compile does it too). In-game tests still need the human.

There is no lint or test runner. A human runs the world in Workbench (Script Editor > Build > Compile), runs the world and performs each stage's manual tests. The agent's job is to write code, hand over a test request using the template in `00-processo-e-regras.md` §8, then read the logs. Use Git Bash syntax. Use `python`, not `python3`.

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

Vanilla scripts are compressed inside `.pak` files and can't be read. Only use a class, method or enum you have seen in one of these:

1. `docs/tecnica/apendice-a-api-verificada.md`: signatures already checked, the divergences found, and proven snippets.
2. The local doxygen docs above, which come from the `stable 1.8/1.9` docs branch.
3. The user's own addon **CLD_RIS** at `C:\Users\Paulo\Documents\My Games\ArmaReforgerWorkbench\addons\CLD_RIS`. It is the source of the stage EM port and the only code known to compile on this game version. Never edit it. Cite file and line when you copy from it.

The compiler has the final word. If it rejects a documented signature, adjust the call and add a row to the appendix's divergences section.

## Architecture (big picture)

- The addon is `ArcadeSkirmish` (GUID `C37777D48D50050B`, don't change it). Every class, input action, file and resource uses the `ARC_` prefix.
- **It absorbs CLD_RIS** (D-01, D-37 to D-43).
  - Stage EM ports CLD_RIS faithfully: driverless driving from the gunner seat, turret aim and reticle, turret reload, the shop with points, free mode, repair, HUD and navigation, chat commands, kill rewards.
  - After that, CLD_RIS is retired and these features evolve only here.
  - The user removed the AI crew features (Insert, buy-with-crew) and the `,` and `.` group orders. Don't port them.
  - If CLD_RIS is loaded anyway, `ARC_Runtime` detects it and doesn't create its own copies.
- Two layers (`01-arquitetura.md` §1, §4):
  - `ARC_Runtime` runs in **any scenario**. It owns:
    - config and settings (JSON in `$profile:ArcadeSkirmish/`, defaults in code);
    - the typed event bus `ARC_Events`;
    - Log, Loc, Notify, Input and `ARC_Wallet`;
    - the global modules `SHP`, `VEH` and `HUD` (the inherited features, ticked every frame in that order, which mirrors CLD_RIS's `Update`).
  - `ARC_Core` is the skirmish. `ARC_SkirmishGameModeComponent` creates it, and only in the mod's own sub-scene worlds (`ARC_Eden.ent`, `ARC_Arland.ent`). It owns:
    - the services Visibility, Possession, Content and SectorGrid;
    - the toggleable `ARC_Module`s: ESC (director), TRC (body swap), INF (squad commands) and PRG (assists).

    Its `GetConfig()` / `GetNotify()` / … getters delegate to the runtime.
  - Functional-spec requirements apply only inside the skirmish. Only the inherited features are global.
- Entry points are a closed list:
  - the game-mode component;
  - `ARC_Hooks.c`, which holds every `modded`:
    - `ArmaReforgerScripted.OnUpdate` calls `ARC_Runtime.StaticTick`, which then ticks `ARC_Core`;
    - `SCR_DamageManagerComponent` is the only source of kill rewards;
    - `SCR_ChatPanelManager` registers the chat commands;
  - `modded enum ChimeraMenuPreset`.
- Turning any module off in `config.json` must not cause errors.
- Skirmish logic runs on module ticks, not per frame. Only UI, input and the inherited global modules run per frame. Logic never touches widgets; UI asks modules to act through method calls (no RPC; single player).
- UI is built in code. Interactive skirmish screens live inside one generic menu, `ARC_PanelMenu`, whose layout is a single root frame created by the human. The inherited HUD keeps its CLD_RIS layer (10000) and positions. `ARC_Notify` is the only message channel. All visible text goes through `ARC_Loc.T("key")`, in both pt_br and en.
- Input is added by patching `Configs/System/chimeraInputCommon.conf`, the same way CLD_RIS does it. The inherited features keep the CLD_RIS keys (F6–F9; PgUp/PgDn, Home/End, `-`/`=` and Num1/3/7/9 in the shop; WASD in the gunner seat; Shift, Caps Lock, R), and those keys are reserved for them. The skirmish uses F10, F11 and T. No gamepad until Phase 6.
- All vanilla prefab GUIDs live in `ARC_Resources.c`. Faction content (characters, groups, vehicles) is discovered at runtime by `ARC_ContentCatalog`, not hardcoded. Balancing numbers come from `ARC_Config`. One documented exception: the 42 fixed shop vehicles in `Legacy/ARC_LegacyCatalog.c`, kept until Phase 4.
- There is one wallet (`ARC_Wallet`), using the CLD_RIS point scale everywhere. It resets on each game and on each skirmish start. In Phase 4, the REQ requirements evolve the inherited shop rather than adding a second one.

## Hard rules that aren't obvious

- **The user only runs gameplay tests** (decided 2026-12-06). The agent does everything else: compiling, creating `.et`/`.ent`/`.layout`/`.conf`/`.meta` resources, regenerating the resource database and reading logs. This replaces the old split where the human created resources through `H-xx` steps: the agent does the `H-xx` steps itself whenever a tool can.

- **Division of labour.** The agent writes `.c` scripts, `addon.gproj`, the input `.conf` patch, JSON defaults and docs. The human creates `.et`, `.ent`, `.layout` and `.meta` files in Workbench by following the stage's `H-xx` steps. Don't hand-write those unless a stage gives the exact text.
- **CLD_RIS migration** (`fase-1/EM-migracao-cld-ris.md`, `01-arquitetura.md` §10–11):
  - The port is faithful: only mechanical swaps (prefix, `ARC_Log`, `ARC_Loc`, `ARC_Config`, `ARC_Notify`).
  - Any later change to an inherited feature must re-run the EM golden tests (RNF-07).
  - Don't give the reserved inherited keys to new functions.
  - Don't use `SCR_HintManagerComponent`.
  - Never use the vanilla slave/playable group.
- **Hard AI cap.** Every AI spawned in a skirmish, by any module, goes through the director's budget (D-34). The cap has no exceptions.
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
  - CLD_RIS detection: `GameProject.GetLoadedAddons` or `"CLD_RIS".ToType()` is documented but not yet compiler-verified (EM, LEG-T1).

  When a stage gives a plan B, follow it. Don't improvise a different architecture.
- **Decision process.**
  - Important design decisions are debated by Opus agents, which delegate heavy reading to Haiku or Sonnet.
  - Questions that come down to the player's taste always go to the user, even when the agents agree.
