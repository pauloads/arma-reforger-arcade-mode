# E0 — Fundação

> **Objetivo:** addon compilando, cenário de Everon carregando o game mode do mod, núcleo (`ARC_Core`) com módulos vazios, configuração JSON, log, localização, notificações, teclas, menu genérico e a **prova técnica de posse**, que decide como a troca de corpo vai funcionar.
> **Requisitos:** CORE (infraestrutura), RNF-04, RNF-05, RNF-09, RNF-10.
> **Pré-leitura:** `00-processo-e-regras.md`, `01-arquitetura.md`.

## Ordem de execução

| # | Quem | Tarefa |
|---|---|---|
| 1 | Agente | CORE-T1 `addon.gproj`, CORE-T2 patch de entrada, `tools/jogar.bat` |
| 2 | Humano | H-01 registrar o addon no Workbench |
| 3 | Agente | CORE-T3 a CORE-T9 e CORE-T11 (scripts do núcleo e camada global) |
| 4 | Humano | H-02 layout e override de menus; H-03 prefab do game mode; H-04 mundo; H-05 cabeçalho de missão |
| 5 | Agente | CORE-T10 prova de posse e teclas de depuração |
| 6 | Humano | Testes 1–8 |
| 7 | Agente | Registrar o resultado da prova de posse, fixar o método e preencher o registro da etapa |

---

## CORE-T1 — `addon.gproj`

Criar `ArcadeSkirmish/addon.gproj` exatamente com:

```
GameProject {
 ID "ArcadeSkirmish"
 GUID "C37777D48D50050B"
 TITLE "Arcade Skirmish"
 Dependencies {
  "58D0FB3206B6F859"
 }
}
```

Criar também `tools/jogar.bat`, que abre o jogo com o mod, o `CLD_RIS` e todos os mods do Workshop (mesmo padrão do `.bat` do `CLD_RIS`). O `CLD_RIS` fica no `.bat` **só até a etapa EM ser aceita**; a tarefa LEG-T8 retira o GUID `03C0A75FF053944B` da lista:

```bat
@echo off
setlocal EnableDelayedExpansion
REM Abre o Arma Reforger com ArcadeSkirmish + CLD_RIS + todos os mods do Workshop.
set "WS=%USERPROFILE%\Documents\My Games\ArmaReforger\addons"
set "WB=%USERPROFILE%\Documents\My Games\ArmaReforgerWorkbench\addons"
set "REPO=%~dp0.."
set "LIST=C37777D48D50050B,03C0A75FF053944B"
for /d %%D in ("%WS%\*_*") do (
  set "N=%%~nxD"
  set "G=!N:~-16!"
  set "LIST=!LIST!,!G!"
)
cd /d "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
start "" ArmaReforgerSteam.exe -addonsDir "%WS%,%WB%,%REPO%" -addons !LIST!
```

## CORE-T2 — Patch de entrada

Criar `ArcadeSkirmish/Configs/System/chimeraInputCommon.conf.meta`:

```
MetaFileClass {
 Name "{795184CF9AD764DB}Configs/System/chimeraInputCommon.conf"
 Configurations {
  CONFResourceClass PC {
  }
 }
}
```

Criar `ArcadeSkirmish/Configs/System/chimeraInputCommon.conf` com **só as ações novas** (é um patch, como o do `CLD_RIS`). Cada `InputSourceSum`, `InputSourceValue` e `Filter` precisa de um ID único de 16 dígitos hexadecimais entre chaves. Use os IDs abaixo (gerados para este projeto, todos começando com `A7C0`).

Modelo de uma ação de clique:

```
  Action ARC_OpenSetup {
   Type Digital
   InputSource InputSourceSum "{A7C0000000000101}" {
    Sources {
     InputSourceValue "{A7C0000000000102}" {
      Input "keyboard:KC_F10"
      Filter InputFilterClick "{A7C0000000000103}" {
      }
     }
    }
   }
  }
```

Ações a declarar (todas `Type Digital` com `InputFilterClick`; IDs: a ação `NN` (01 a 14, na tabela abaixo) usa `{A7C000000000NN01}` no `InputSourceSum`, `{A7C000000000NN02}` no `InputSourceValue` e `{A7C000000000NN03}` no `Filter`. Exemplos: `ARC_OpenSetup` (01) usa `{A7C0000000000101}`, `...0102`, `...0103`; `ARC_Debug4` (14) usa `{A7C0000000001401}`, `...1402`, `...1403`. A EM usa outro prefixo, `A7C000000001`):

| N | Ação | Tecla |
|---|---|---|
| 01 | `ARC_OpenSetup` | `keyboard:KC_F10` |
| 02 | `ARC_OpenAssists` | `keyboard:KC_F11` |
| 03 | `ARC_CommandWheel` | `keyboard:KC_T` |
| 04 | `ARC_MenuUp` | `keyboard:KC_UP` |
| 05 | `ARC_MenuDown` | `keyboard:KC_DOWN` |
| 06 | `ARC_MenuLeft` | `keyboard:KC_LEFT` |
| 07 | `ARC_MenuRight` | `keyboard:KC_RIGHT` |
| 08 | `ARC_MenuConfirm` | `keyboard:KC_RETURN` |
| 09 | `ARC_MenuBack` | `keyboard:KC_BACK` |
| 10 | `ARC_MenuQuick` | `keyboard:KC_SPACE` |
| 11 | `ARC_Debug1` | `keyboard:KC_NUMPAD2` |
| 12 | `ARC_Debug2` | `keyboard:KC_NUMPAD4` |
| 13 | `ARC_Debug3` | `keyboard:KC_NUMPAD6` |
| 14 | `ARC_Debug4` | `keyboard:KC_NUMPAD8` |

Contextos (no fim do arquivo, dentro de `ActionManager`, como no `CLD_RIS`):

```
 Contexts {
  ActionContext ARC_Context {
   Priority 10
   Flags 1
   ActionRefs {
    "ARC_OpenSetup" "ARC_OpenAssists" "ARC_CommandWheel"
   }
  }
  ActionContext ARC_MenuContext {
   Priority 10
   Flags 1
   ActionRefs {
    "ARC_MenuUp" "ARC_MenuDown" "ARC_MenuLeft" "ARC_MenuRight" "ARC_MenuConfirm" "ARC_MenuBack" "ARC_MenuQuick"
   }
  }
  ActionContext ARC_DebugContext {
   Priority 10
   Flags 1
   ActionRefs {
    "ARC_Debug1" "ARC_Debug2" "ARC_Debug3" "ARC_Debug4"
   }
  }
 }
```

Estrutura completa do arquivo: `ActionManager {` → `Actions { ...14 ações... }` → `Contexts { ... }` → `}`. Indentação com um espaço por nível, como no `CLD_RIS`.

---

## H-01 — Registrar o addon no Workbench (humano)

1. Abrir o **Arma Reforger Tools**. Na tela de projetos, clicar em **Add Existing** e escolher `C:\Users\Paulo\dev\game\arma-reforger-arcade-mode\ArcadeSkirmish\addon.gproj`.
2. Abrir o projeto `ArcadeSkirmish`. No Resource Browser deve aparecer a pasta `ArcadeSkirmish` com `Configs/System/chimeraInputCommon.conf`.
3. Se o Workbench pedir para registrar ou importar arquivos novos, aceitar.

---

## CORE-T3 — Núcleo: `ARC_Core`, módulos, eventos, ganchos

### Arquivo `Core/ARC_Events.c`

Copiar o bloco da seção 7 de `01-arquitetura.md`. Como `ARC_Squad` só nasce em E3, crie agora em `Director/ARC_Squad.c` uma classe mínima `class ARC_Squad { }`, que E3 completa.

### Arquivo `Core/ARC_Module.c`

Classe `ARC_Module` exatamente como na seção 5.1 da arquitetura, mais:

```c
class ARC_ModuleRegistry
{
	protected ref array<ref ARC_Module> m_aModules = {};

	//! Instancia os modulos ligados na ordem fixa e descarta os que tem dependencia faltando.
	void Build(ARC_Config cfg, ARC_Core core)
	{
		array<ref ARC_Module> candidates = {};
		if (cfg.modules.esc) candidates.Insert(new ARC_DirectorModule());
		if (cfg.modules.trc) candidates.Insert(new ARC_BodySwapModule());
		if (cfg.modules.inf) candidates.Insert(new ARC_SquadCommandModule());
		if (cfg.modules.prg) candidates.Insert(new ARC_AssistsModule());

		foreach (ARC_Module m : candidates)
		{
			array<string> deps = {};
			m.GetDependencies(deps);
			bool ok = true;
			foreach (string dep : deps)
			{
				if (!HasCandidate(candidates, dep))
				{
					ok = false;
					ARC_Log.Error("CORE", string.Format("Module %1 disabled: missing dependency %2", m.GetId(), dep));
					core.GetNotify().Show(string.Format(ARC_Loc.T("core.module_missing_dep"), m.GetId(), dep));
				}
			}
			if (ok)
				m_aModules.Insert(m);
		}

		foreach (ARC_Module m2 : m_aModules)
		{
			m2.Init(core);
			ARC_Log.Info("CORE", "Module initialized: " + m2.GetId());
		}
	}

	protected bool HasCandidate(array<ref ARC_Module> list, string id)
	{
		foreach (ARC_Module m : list)
		{
			if (m.GetId() == id)
				return true;
		}
		return false;
	}

	ARC_Module Find(string id) { foreach (ARC_Module m : m_aModules) { if (m.GetId() == id) return m; } return null; }
	array<ref ARC_Module> GetAll() { return m_aModules; }
}
```

> Esta checagem só descarta o módulo cuja dependência está desligada. Ela não resolve cadeias de dependência. Na Fase 1 isso basta: a única dependência é `TRC` → `ESC`.

Criar agora as quatro classes de módulo **vazias**, cada uma no arquivo indicado em `01-arquitetura.md` seção 3, herdando de `ARC_Module` e sobrescrevendo só `GetId()` (`"ESC"`, `"TRC"`, `"INF"`, `"PRG"`), `GetTickInterval()` (1.0, 0.25, 0.1, 2.0) e, no `ARC_BodySwapModule`, `GetDependencies()` inserindo `"ESC"`. As etapas seguintes as preenchem.

### Arquivo `Core/ARC_Core.c`

```c
enum ARC_ECoreState
{
	IDLE,
	RUNNING
}

class ARC_Core
{
	protected static ref ARC_Core s_Instance;

	protected ARC_ECoreState m_eState = ARC_ECoreState.IDLE;
	protected ARC_SkirmishGameModeComponent m_GameModeComponent;
	// Config, Settings, Events, Notify e Input pertencem ao ARC_Runtime (CORE-T11, D-37); o core so os consulta.
	protected ref ARC_PossessionService m_Possession;
	protected ref ARC_ModuleRegistry m_Registry;
	protected ref ARC_SkirmishSetup m_ActiveSetup;
	protected ref array<float> m_aTickAccum = {};   // mesmo indice de m_Registry.GetAll()
	// E1: ref ARC_ContentCatalog m_Content;  E2: ref ARC_SectorGrid m_Grid;
	// E3: ref ARC_Visibility m_Visibility; ref ARC_PositionFinder m_PositionFinder;  E7: ref ARC_AimPoint m_AimPoint;

	//------------------------------------------------------------------------------------------------
	static ARC_Core Get() { return s_Instance; }

	//------------------------------------------------------------------------------------------------
	static void Create(ARC_SkirmishGameModeComponent gameModeComponent)
	{
		if (s_Instance)
			return;
		s_Instance = new ARC_Core();
		s_Instance.Init(gameModeComponent);
	}

	//------------------------------------------------------------------------------------------------
	static void Destroy()
	{
		if (!s_Instance)
			return;
		s_Instance.Shutdown();
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	static void StaticTick(float dt)
	{
		if (s_Instance)
			s_Instance.Tick(dt);
	}

	//------------------------------------------------------------------------------------------------
	protected void Init(ARC_SkirmishGameModeComponent gameModeComponent)
	{
		m_GameModeComponent = gameModeComponent;
		ARC_Runtime.Ensure();                          // CORE-T11: cria o runtime (config, log, loc, eventos, notify, input) se ainda nao existe
		m_Possession = new ARC_PossessionService();    // CORE-T10
		m_Registry = new ARC_ModuleRegistry();
		m_Registry.Build(GetConfig(), this);
		ARC_Runtime.Get().AttachSkirmish(this);
		ARC_Log.Info("CORE", "Core created");
	}

	//------------------------------------------------------------------------------------------------
	protected void Shutdown()
	{
		if (m_eState == ARC_ECoreState.RUNNING)
			EndSkirmish();
		foreach (ARC_Module m : m_Registry.GetAll())
			m.Shutdown();
		ARC_Runtime runtime = ARC_Runtime.Get();
		if (runtime)
			runtime.DetachSkirmish(this);
		ARC_Log.Info("CORE", "Core destroyed");
	}

	//------------------------------------------------------------------------------------------------
	// Chamado pelo ARC_Runtime a cada quadro, depois dos servicos e dos modulos globais.
	protected void Tick(float dt)
	{
		m_Possession.Update(dt);
		if (m_eState != ARC_ECoreState.RUNNING)
			return;
		array<ref ARC_Module> modules = m_Registry.GetAll();
		while (m_aTickAccum.Count() < modules.Count())
			m_aTickAccum.Insert(0);
		foreach (int i, ARC_Module m : modules)
		{
			float acc = m_aTickAccum[i] + dt;
			if (acc >= m.GetTickInterval())
			{
				m.Tick(acc);
				acc = 0;
			}
			m_aTickAccum[i] = acc;
		}
	}

	//------------------------------------------------------------------------------------------------
	void StartSkirmish(ARC_SkirmishSetup setup)
	{
		if (m_eState == ARC_ECoreState.RUNNING)
			EndSkirmish();
		m_ActiveSetup = setup;
		m_eState = ARC_ECoreState.RUNNING;
		foreach (ARC_Module m : m_Registry.GetAll())
			m.OnSkirmishStart(setup);
		GetEvents().m_OnSkirmishStarted.Invoke(setup);
		ARC_Log.Info("CORE", "Skirmish started");
	}

	//------------------------------------------------------------------------------------------------
	void EndSkirmish()
	{
		foreach (ARC_Module m : m_Registry.GetAll())
			m.OnSkirmishEnd();
		m_eState = ARC_ECoreState.IDLE;
		GetEvents().m_OnSkirmishEnded.Invoke();
		ARC_Log.Info("CORE", "Skirmish ended");
	}

	//------------------------------------------------------------------------------------------------
	// Chamados pelo componente do game mode e pela ARC_SpawnLogic.
	void HandlePlayerRegistered(int playerId) { /* E5: cria o corpo de preparacao. E0: ver CORE-T10 */ }
	void HandlePlayerKilled(notnull SCR_InstigatorContextData data) { /* E6 */ }
	void HandleControllableDestroyed(notnull SCR_InstigatorContextData data) { /* E3 (limpeza) */ }

	//------------------------------------------------------------------------------------------------
	bool IsRunning() { return m_eState == ARC_ECoreState.RUNNING; }
	// Delegam ao runtime, para que o codigo das etapas continue usando core.GetConfig() etc.
	ARC_Config GetConfig() { return ARC_Runtime.Get().GetConfig(); }
	ARC_Settings GetSettings() { return ARC_Runtime.Get().GetSettings(); }
	ARC_Events GetEvents() { return ARC_Runtime.Get().GetEvents(); }
	ARC_Notify GetNotify() { return ARC_Runtime.Get().GetNotify(); }
	ARC_Input GetInput() { return ARC_Runtime.Get().GetInput(); }
	ARC_PossessionService GetPossession() { return m_Possession; }
	ARC_SkirmishSetup GetActiveSetup() { return m_ActiveSetup; }
	ARC_DirectorModule GetDirector() { return ARC_DirectorModule.Cast(m_Registry.Find("ESC")); }
}
```

### Arquivo `Core/ARC_Hooks.c`

```c
modded class ArmaReforgerScripted
{
	override void OnUpdate(BaseWorld world, float timeslice)
	{
		super.OnUpdate(world, timeslice);
		ARC_Runtime.StaticTick(timeslice);   // CORE-T11: servicos, modulos globais e depois ARC_Core.StaticTick
	}

	override void OnGameEnd()
	{
		ARC_Core.Destroy();
		ARC_Runtime.Destroy();
		super.OnGameEnd();
	}
}
```

A etapa EM acrescenta a este arquivo os ganchos `modded SCR_DamageManagerComponent` e `modded SCR_ChatPanelManager` (LEG-T7).

### Arquivo `Core/ARC_SkirmishGameModeComponent.c`

```c
[ComponentEditorProps(category: "ArcadeSkirmish", description: "Arcade Skirmish core bootstrap")]
class ARC_SkirmishGameModeComponentClass : SCR_BaseGameModeComponentClass
{
}

class ARC_SkirmishGameModeComponent : SCR_BaseGameModeComponent
{
	override void OnWorldPostProcess(World world)
	{
		super.OnWorldPostProcess(world);
		ARC_Core.Create(this);
	}

	override void OnPlayerKilled(notnull SCR_InstigatorContextData instigatorContextData)
	{
		super.OnPlayerKilled(instigatorContextData);
		ARC_Core core = ARC_Core.Get();
		if (core)
			core.HandlePlayerKilled(instigatorContextData);
	}

	override void OnControllableDestroyed(notnull SCR_InstigatorContextData instigatorContextData)
	{
		super.OnControllableDestroyed(instigatorContextData);
		ARC_Core core = ARC_Core.Get();
		if (core)
			core.HandleControllableDestroyed(instigatorContextData);
	}
}
```

### Arquivo `Core/ARC_SpawnLogic.c`

Lógica de spawn que **não abre o menu de deploy** e **não renasce sozinha**. O humano a seleciona no `SCR_RespawnSystemComponent` do prefab (H-03).

```c
[BaseContainerProps(category: "Respawn")]
class ARC_SpawnLogic : SCR_SpawnLogic
{
	override void OnPlayerRegistered_S(int playerId)
	{
		super.OnPlayerRegistered_S(playerId);
		NotifyCore(playerId);
	}

	protected void NotifyCore(int playerId)
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
		{
			// O core nasce em OnWorldPostProcess; se o jogador registrar antes, tenta de novo.
			GetGame().GetCallqueue().CallLater(NotifyCore, 500, false, playerId);
			return;
		}
		core.HandlePlayerRegistered(playerId);
	}

	override void OnPlayerKilled_S(int playerId, IEntity playerEntity, IEntity killerEntity, notnull Instigator killer)
	{
		super.OnPlayerKilled_S(playerId, playerEntity, killerEntity, killer);
		// Nada: a troca de corpo (TRC) cuida do jogador morto.
	}

	protected override void OnPlayerEntityLost_S(int playerId)
	{
		super.OnPlayerEntityLost_S(playerId);
		// Nada: idem.
	}
}
```

> **Plano B (teste 8):** se mesmo assim aparecer o menu de deploy ou um renascimento automático, remova as chamadas `super` de `OnPlayerKilled_S` e `OnPlayerEntityLost_S` e registre o desvio.

---

## CORE-T11 — Camada global: `Core/ARC_Runtime.c` e `Core/ARC_GlobalModule.c` (`D-37`)

O ArcadeSkirmish tem **duas camadas**:

- **`ARC_Runtime`**: existe em **qualquer cenário**. Cria e guarda os serviços comuns (config, settings, log, loc, eventos, notify, input, carteira) e os **módulos globais**, que são as funcionalidades herdadas do `CLD_RIS`, criadas na etapa EM.
- **`ARC_Core`**: a escaramuça. Só existe nos mundos do mod (D-02/D-03) e consulta o runtime.

```c
class ARC_GlobalModule
{
	string GetId() { return ""; }                // "VEH", "SHP", "HUD"
	float GetTickInterval() { return 0; }        // 0 = todo quadro
	void Init(ARC_Runtime runtime) { }
	void Tick(float dt) { }                      // sempre, com ou sem escaramuca
	void OnSkirmishAttached(ARC_Core core) { }   // o ARC_Core acabou de nascer
	void OnSkirmishDetached() { }                // o ARC_Core vai ser destruido
	void Shutdown() { }                          // remover CallLater, widgets e assinaturas
}

class ARC_Runtime
{
	protected static ref ARC_Runtime s_Instance;

	protected ref ARC_Config m_Config;
	protected ref ARC_Settings m_Settings;
	protected ref ARC_Events m_Events;
	protected ref ARC_Notify m_Notify;
	protected ref ARC_Input m_Input;
	protected ref ARC_Wallet m_Wallet;                          // EM (LEG-T3)
	protected ref array<ref ARC_GlobalModule> m_aGlobal = {};
	protected ref array<float> m_aGlobalAccum = {};
	protected bool m_bLegacyYield;                              // EM (LEG-T1): CLD_RIS carregado

	//------------------------------------------------------------------------------------------------
	static ARC_Runtime Get() { return s_Instance; }

	//------------------------------------------------------------------------------------------------
	//! Cria o runtime se ainda nao existe. Chamado pelo StaticTick e pelo ARC_Core.Init (o que vier primeiro).
	static void Ensure()
	{
		if (s_Instance)
			return;
		s_Instance = new ARC_Runtime();
		s_Instance.Init();
	}

	//------------------------------------------------------------------------------------------------
	static void Destroy()
	{
		if (!s_Instance)
			return;
		s_Instance.Shutdown();
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	static void StaticTick(float dt)
	{
		Ensure();
		s_Instance.Tick(dt);
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado pelo gancho de dano (EM, LEG-T7).
	static void NotifyEntityDestroyed(IEntity victim, Instigator instigator)
	{
		if (s_Instance && victim && instigator)
			s_Instance.m_Events.m_OnEntityDestroyed.Invoke(victim, instigator);
	}

	//------------------------------------------------------------------------------------------------
	protected void Init()
	{
		m_Config = ARC_Config.LoadOrCreate();          // CORE-T5
		ARC_Log.Configure(m_Config.log);               // CORE-T6
		m_Settings = ARC_Settings.LoadOrCreate();
		ARC_Loc.Init(m_Settings.language);             // CORE-T7
		m_Events = new ARC_Events();
		m_Notify = new ARC_Notify();                   // CORE-T8
		m_Input = new ARC_Input();                     // CORE-T9
		// EM: m_Wallet, deteccao do CLD_RIS (LEG-T1) e criacao de VEH, SHP e HUD em m_aGlobal,
		// na ordem SHP, VEH, HUD, cada um so se cfg.modules.<id> (bool), chamando Init(this).
		ARC_Log.Info("CORE", "Runtime created");
	}

	//------------------------------------------------------------------------------------------------
	protected void Shutdown()
	{
		foreach (ARC_GlobalModule g : m_aGlobal)
			g.Shutdown();
		m_aGlobal.Clear();
		if (m_Notify)
			m_Notify.Destroy();
		ARC_Log.Info("CORE", "Runtime destroyed");
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick(float dt)
	{
		m_Input.Update();
		m_Notify.Update(dt);
		while (m_aGlobalAccum.Count() < m_aGlobal.Count())
			m_aGlobalAccum.Insert(0);
		foreach (int i, ARC_GlobalModule g : m_aGlobal)
		{
			float acc = m_aGlobalAccum[i] + dt;
			if (acc >= g.GetTickInterval())
			{
				g.Tick(acc);
				acc = 0;
			}
			m_aGlobalAccum[i] = acc;
		}
		ARC_Core.StaticTick(dt);
	}

	//------------------------------------------------------------------------------------------------
	void AttachSkirmish(ARC_Core core)
	{
		foreach (ARC_GlobalModule g : m_aGlobal)
			g.OnSkirmishAttached(core);
	}

	//------------------------------------------------------------------------------------------------
	void DetachSkirmish(ARC_Core core)
	{
		foreach (ARC_GlobalModule g : m_aGlobal)
			g.OnSkirmishDetached();
	}

	//------------------------------------------------------------------------------------------------
	ARC_Config GetConfig() { return m_Config; }
	ARC_Settings GetSettings() { return m_Settings; }
	ARC_Events GetEvents() { return m_Events; }
	ARC_Notify GetNotify() { return m_Notify; }
	ARC_Input GetInput() { return m_Input; }
	ARC_Wallet GetWallet() { return m_Wallet; }
	bool IsLegacyYield() { return m_bLegacyYield; }

	//------------------------------------------------------------------------------------------------
	ARC_GlobalModule FindGlobal(string id)
	{
		foreach (ARC_GlobalModule g : m_aGlobal)
		{
			if (g.GetId() == id)
				return g;
		}
		return null;
	}
}
```

Regras:

- Em cenários que não são do mod, o runtime existe, mas `ARC_Core.Get()` é `null`. Todo código global testa isso antes de usar o core.
- `ARC_Core.Create` (componente do game mode) pode rodar antes do primeiro `OnUpdate`. Por isso o core chama `ARC_Runtime.Ensure()`.
- Na E0, a lista `m_aGlobal` fica vazia. A etapa EM a preenche.
- `ARC_Wallet` é completada pela EM. Até lá, crie em `Core/ARC_Wallet.c` uma classe mínima `class ARC_Wallet { }`, só para compilar.
- O evento `m_OnEntityDestroyed` faz parte do `ARC_Events` desde a E0 (`01-arquitetura.md` §7). Na E0 ninguém o assina.

## CORE-T4 — Configuração: classes DTO (`Config/ARC_Config.c`, `Config/ARC_Settings.c`)

Os DTOs abaixo **são a especificação dos parâmetros da Fase 1**. Cada número vem da especificação funcional ou de uma decisão registrada (`D-xx`). Todos os campos são públicos e sem prefixo (`01-arquitetura.md`, 9.2). Fases futuras **acrescentam** classes e campos, nunca renomeiam.

```c
class ARC_CfgModules
{
	bool esc = true;
	bool trc = true;
	bool inf = true;
	bool prg = true;
}

class ARC_CfgLog
{
	string level = "INFO";     // ERROR | WARN | INFO | DEBUG | VERBOSE (RNF-10)
	string core = "";          // vazio = usa "level"
	string esc = "";
	string trc = "";
	string inf = "";
	string prg = "";
}

class ARC_CfgDebug
{
	bool enabled = false;      // liga ARC_DebugContext (Num2/4/6/8)
	bool autoStart = false;    // inicia a escaramuca sozinha 3 s apos o corpo de preparacao (testes E3/E4)
	float freezeAfterSec = 0;  // E9-T3: congela os modulos apos N s de escaramuca (medicao de FPS); 0 = desligado
}

class ARC_CfgUi
{
	float notifyDurationSec = 4;
	int notifyMaxLines = 4;
}

class ARC_CfgPossession
{
	string method = "REQUEST_SPAWN";   // REQUEST_SPAWN | SET_POSSESSED | SET_CONTROLLED (ver CORE-T10)
	float timeoutSec = 3;
}

class ARC_CfgArea
{
	float radiusDefault = 800;   // ESC-01
	float radiusMin = 300;
	float radiusMax = 3000;
	float sectorSize = 250;      // FRT-01: 150-300 (D-05)
	float lineOffsetMaxFrac = 0.1; // a linha divisoria passa a ate 10% do raio do centro (FRT-01)
}

class ARC_CfgIntensityLevel
{
	int maxSoldiers;             // teto rigido, as duas faccoes (ESC-03)
	int squadSizeMin;
	int squadSizeMax;
	float waveIntervalSec;
	float motorizedChance;       // 0..1

	void ARC_CfgIntensityLevel(int maxS = 50, int sMin = 4, int sMax = 8, float wave = 60, float moto = 0.2)
	{
		maxSoldiers = maxS; squadSizeMin = sMin; squadSizeMax = sMax; waveIntervalSec = wave; motorizedChance = moto;
	}
}

class ARC_CfgIntensity
{
	ref ARC_CfgIntensityLevel low = new ARC_CfgIntensityLevel(30, 4, 6, 90, 0.1);
	ref ARC_CfgIntensityLevel medium = new ARC_CfgIntensityLevel(50, 4, 8, 60, 0.2);
	ref ARC_CfgIntensityLevel high = new ARC_CfgIntensityLevel(70, 6, 8, 45, 0.3);
	ref ARC_CfgIntensityLevel extreme = new ARC_CfgIntensityLevel(90, 6, 10, 30, 0.4);
}

class ARC_CfgDirector
{
	float spawnMinDistance = 300;        // ESC-02
	float spawnExtraBeyondRadius = 200;  // ESC-02: max = raio + 200
	float maxImbalance = 0.3;            // ESC-03
	float losingWaveFactor = 0.75;       // intervalo de onda da faccao em desvantagem x 0.75 (D-23)
	float initialFillFraction = 0.6;     // povoamento inicial = 60% do teto (D-24)
	float spawnEnemyClearRadius = 150;   // nao nascer com inimigo a menos de 150 m (D-25)
	int playerBudgetWeight = 1;          // o jogador ocupa 1 vaga do teto (D-15)
	int aiLimitMargin = 20;              // limite do SCR_AIWorld = teto + margem (R-05)
	int reinforcementReserveSquads = 1;  // vagas reservadas ao reforco do jogador = squadSizeMin x isto (D-34)
}

class ARC_CfgOrders
{
	float focusRadius = 500;             // ESC-04
	float focusFraction = 0.7;           // ESC-04
	float weightAttack = 0.5;            // D-26
	float weightReinforce = 0.25;
	float weightDefend = 0.2;
	float weightPatrol = 0.05;
	float threatRadius = 100;            // setor ameacado: inimigo a ate 100 m da borda (D-26)
	float attackCompletionRadius = 60;
	float defendRadius = 50;
	float orderTimeoutSec = 300;
	float stuckCheckSec = 120;           // R-03
	float stuckMinMove = 5;
	float motorizedDismountDistance = 250;
}

class ARC_CfgContact
{
	float noContactTimeoutSec = 60;      // ESC-05
	float contactRadius = 400;           // ESC-05
	float divertSearchRadius = 550;          // infantaria a ~1,5 m/s chega a 400 m em ~90 s (D-27)
	float divertSearchRadiusMotorized = 1500; // motorizado com veiculo funcional
	float directedSpawnMin = 300;
	float directedSpawnMax = 420;
	float cooldownSec = 90;
}

class ARC_CfgCleanup
{
	float bodyLifetimeSec = 180;         // ESC-03
	int bodyLimit = 40;                  // ESC-03
	float wreckLifetimeSec = 180;
	float minDistanceFromPlayer = 50;
	float intervalSec = 5;
}

class ARC_CfgSwap
{
	float openDelaySec = 1.5;
	float minEnemyDistance = 30;         // TRC-03
	float noAlliesWaitSec = 10;          // TRC-05
	bool alwaysLeadOnTakeover = true;    // INF-03
	float transitionTargetSec = 2;       // TRC-01
	float reinforceRetrySec = 2;         // TRC-05: nova tentativa quando nao ha vaga no teto (D-34)
}

class ARC_CfgCommand
{
	float maxRange = 800;                // INF-03
	float suppressDurationSec = 15;      // INF-03
	float followCompletionRadius = 15;
	float holdRadius = 25;
	float attackRadius = 40;
	float regroupRadius = 10;
}

class ARC_CfgPerformance
{
	int maxTracesPerTick = 40;
	int squadsPerTick = 4;
}

class ARC_Config
{
	int version = 1;
	ref ARC_CfgModules modules = new ARC_CfgModules();
	ref ARC_CfgLog log = new ARC_CfgLog();
	ref ARC_CfgDebug debug = new ARC_CfgDebug();
	ref ARC_CfgUi ui = new ARC_CfgUi();
	ref ARC_CfgPossession possession = new ARC_CfgPossession();
	ref ARC_CfgArea area = new ARC_CfgArea();
	ref ARC_CfgIntensity intensity = new ARC_CfgIntensity();
	ref ARC_CfgDirector director = new ARC_CfgDirector();
	ref ARC_CfgOrders orders = new ARC_CfgOrders();
	ref ARC_CfgContact contact = new ARC_CfgContact();
	ref ARC_CfgCleanup cleanup = new ARC_CfgCleanup();
	ref ARC_CfgSwap swap = new ARC_CfgSwap();
	ref ARC_CfgCommand command = new ARC_CfgCommand();
	ref ARC_CfgPerformance performance = new ARC_CfgPerformance();

	static const string PATH = "$profile:ArcadeSkirmish/config.json";

	//! Retorna o nivel de intensidade pelo indice 0..3 (Baixa, Media, Alta, Extrema).
	ARC_CfgIntensityLevel GetIntensity(int index) { ... }

	//! Limita cada campo a sua faixa e registra ARC_Log.Warn ao corrigir (ver tabela de faixas abaixo).
	void Validate() { ... }

	static ARC_Config LoadOrCreate() { ... }   // CORE-T5
}
```

**Faixas de validação** (`Validate()`; valor fora da faixa é limitado e gera `Warn`):

| Campo | Faixa |
|---|---|
| `area.radiusMin` / `radiusMax` / `radiusDefault` | 300–3000, com `min ≤ default ≤ max` |
| `area.sectorSize` | 150–300 |
| `intensity.*.maxSoldiers` | 10–150 |
| `intensity.*.squadSizeMin` / `squadSizeMax` | 2–12, com `min ≤ max` |
| `intensity.*.waveIntervalSec` | 10–600 |
| `director.reinforcementReserveSquads` | 0–2 |
| `intensity.*.maxSoldiers` (coerência, verificada depois das faixas acima) | ≥ `squadSizeMax + squadSizeMin × director.reinforcementReserveSquads + 1`; se for menor, sobe para esse valor (`Warn`) |
| `swap.reinforceRetrySec` | 1–10 |
| `intensity.*.motorizedChance`, `director.maxImbalance`, `orders.focusFraction`, `director.initialFillFraction` | 0–1 |
| demais distâncias e tempos | ≥ 0 |
| `possession.method` | um dos três valores; senão `REQUEST_SPAWN` |
| níveis de log | um dos cinco valores ou vazio; senão `INFO` |

`Config/ARC_Settings.c`:

```c
class ARC_SkirmishSetup
{
	string centerMode = "PLAYER";   // PLAYER | MARKER | RANDOM | FIXED (D-11)
	float centerX = 0;              // usado quando centerMode = FIXED (preenchido ao iniciar)
	float centerZ = 0;
	float radius = 800;
	string playerFaction = "";      // FactionKey; vazio = primeira faccao elegivel (E1)
	string enemyFaction = "";       // vazio = primeira faccao inimiga elegivel
	int intensity = 1;              // 0 Baixa, 1 Media, 2 Alta, 3 Extrema
	string difficulty = "NORMAL";   // guardado; sem efeito ate a Fase 6 (PRG-03)
	string gameMode = "FREE";       // guardado; so FREE na Fase 1 (PRG-02)
	string timeMode = "CURRENT";    // CURRENT | FIXED | RANDOM
	float timeHour = 12;
	string weatherMode = "CURRENT"; // CURRENT | FIXED | RANDOM (ver E5)
	string weatherId = "";
}

class ARC_Assists
{
	// PRG-04. Todas as chaves existem desde a Fase 1; so autoSwap tem efeito nela.
	bool autoSwap = false;               // TRC-01
	bool autoAmmo = true;                // INF-02 (Fase 3)
	bool regen = true;                   // INF-01 (Fase 3)
	bool flightCamera = true;            // AER-01 (Fase 2)
	bool flightLocks = true;             // AER-02 (Fase 2)
	bool orbitAutopilot = true;          // AER-03 (Fase 2)
	bool assistedLanding = true;         // AER-04 (Fase 2)
	bool simplifiedHeliDamage = true;    // AER-05 (Fase 5)
	bool autorotation = true;            // AER-06 (Fase 5)
	bool impactReticlePilot = true;      // AER-07 (Fase 5)
	bool impactReticleDoorGuns = false;  // AER-07 (Fase 5)
	bool dynamicMusic = true;            // ATM-01 (Fase 6)
	bool radioSubtitles = true;          // ATM-02 (Fase 6)
}

class ARC_Settings
{
	int version = 1;
	string language = "pt_br";           // pt_br | en
	ref ARC_SkirmishSetup lastSetup = new ARC_SkirmishSetup();
	ref ARC_Assists assists = new ARC_Assists();

	static const string PATH = "$profile:ArcadeSkirmish/settings.json";

	void Validate() { ... }              // language invalido -> "pt_br"; intensity 0..3; radius na faixa do config
	static ARC_Settings LoadOrCreate() { ... }
	void Save() { ARC_JsonFile.Save(PATH, this); }
}
```

## CORE-T5 — `Config/ARC_JsonFile.c` e carga robusta (RNF-04, RNF-09)

```c
class ARC_JsonFile
{
	static const string DIR = "$profile:ArcadeSkirmish";

	static void EnsureDir()
	{
		if (!FileIO.FileExists(DIR))
			FileIO.MakeDirectory(DIR);
	}

	static bool Save(string path, Managed obj)
	{
		EnsureDir();
		SCR_JsonSaveContext ctx = new SCR_JsonSaveContext();
		if (!ctx.WriteValue("", obj))
			return false;
		return ctx.SaveToFile(path);
	}

	//! Copia o arquivo ruim para <path sem .json>.corrupt.json
	static void BackupCorrupt(string path)
	{
		string backup = path;
		backup.Replace(".json", ".corrupt.json");
		FileIO.CopyFile(path, backup);
	}
}
```

`ARC_Config.LoadOrCreate()` (e o equivalente em `ARC_Settings`) segue o algoritmo da seção 9.3 de `01-arquitetura.md`:

```c
static ARC_Config LoadOrCreate()
{
	ARC_Config cfg = new ARC_Config();
	ARC_JsonFile.EnsureDir();
	if (FileIO.FileExists(PATH))
	{
		SCR_JsonLoadContext ctx = new SCR_JsonLoadContext();
		bool ok = ctx.LoadFromFile(PATH);
		if (ok)
			ok = ctx.ReadValue("", cfg);
		if (!ok)
		{
			ARC_JsonFile.BackupCorrupt(PATH);
			cfg = new ARC_Config();
			ARC_Log.Error("CORE", "config.json corrupt; defaults restored, backup saved");
			ARC_Notify.QueueStartupMessage("core.config_corrupt");   // ver CORE-T8
		}
	}
	cfg.Validate();
	ARC_JsonFile.Save(PATH, cfg);   // regrava, para incluir campos novos
	return cfg;
}
```

> `ARC_Log` ainda não está configurado nesse momento: ele usa o nível padrão `INFO` até `ARC_Log.Configure` ser chamado.

**Plano B do campo ausente (teste 3b):** se apagar um campo do JSON fizer o `ReadValue` falhar por inteiro (o arquivo vira `.corrupt.json`), troque a carga por: (1) ler o campo `version`; (2) se for igual a `ARC_Config.version`, fazer o `ReadValue` normal; (3) se não, salvar o backup e regravar os padrões, avisando com `core.config_upgraded`. Registre qual comportamento a engine teve.

## CORE-T6 — `Core/ARC_Log.c` (RNF-10)

```c
enum ARC_ELogLevel
{
	ERROR,    // 0
	WARN,     // 1
	INFO,     // 2
	DEBUG,    // 3
	VERBOSE   // 4
}

class ARC_Log
{
	protected static ARC_ELogLevel s_eDefault = ARC_ELogLevel.INFO;
	protected static ref map<string, int> s_mModuleLevel = new map<string, int>();

	static void Configure(ARC_CfgLog cfg)
	{
		s_eDefault = Parse(cfg.level, ARC_ELogLevel.INFO);
		s_mModuleLevel.Clear();
		SetModule("CORE", cfg.core);
		SetModule("ESC", cfg.esc);
		SetModule("TRC", cfg.trc);
		SetModule("INF", cfg.inf);
		SetModule("PRG", cfg.prg);
	}

	protected static void SetModule(string module, string level)
	{
		if (level != "")
			s_mModuleLevel.Set(module, Parse(level, s_eDefault));
	}

	protected static ARC_ELogLevel Parse(string s, ARC_ELogLevel fallback)
	{
		if (s == "ERROR") return ARC_ELogLevel.ERROR;
		if (s == "WARN") return ARC_ELogLevel.WARN;
		if (s == "INFO") return ARC_ELogLevel.INFO;
		if (s == "DEBUG") return ARC_ELogLevel.DEBUG;
		if (s == "VERBOSE") return ARC_ELogLevel.VERBOSE;
		return fallback;
	}

	protected static bool Enabled(string module, ARC_ELogLevel level)
	{
		int limit = s_eDefault;
		if (s_mModuleLevel.Contains(module))
			limit = s_mModuleLevel.Get(module);
		return level <= limit;
	}

	static void Error(string module, string msg) { if (Enabled(module, ARC_ELogLevel.ERROR)) Print("[ARC][" + module + "] " + msg, LogLevel.ERROR); }
	static void Warn(string module, string msg) { if (Enabled(module, ARC_ELogLevel.WARN)) Print("[ARC][" + module + "] " + msg, LogLevel.WARNING); }
	static void Info(string module, string msg) { if (Enabled(module, ARC_ELogLevel.INFO)) Print("[ARC][" + module + "] " + msg, LogLevel.NORMAL); }
	static void Debug(string module, string msg) { if (Enabled(module, ARC_ELogLevel.DEBUG)) Print("[ARC][" + module + "] " + msg, LogLevel.NORMAL); }
	static void Verbose(string module, string msg) { if (Enabled(module, ARC_ELogLevel.VERBOSE)) Print("[ARC][" + module + "] " + msg, LogLevel.NORMAL); }
}
```

> `DEBUG` e `VERBOSE` usam `LogLevel.NORMAL` de propósito: o `Print` da engine pode esconder níveis abaixo de `NORMAL` no `script.log`.

## CORE-T7 — Localização (`Core/ARC_Loc.c`, `Core/ARC_LocTable.c`)

```c
class ARC_Loc
{
	protected static ref map<string, string> s_mPt = new map<string, string>();
	protected static ref map<string, string> s_mEn = new map<string, string>();
	protected static bool s_bEnglish = false;

	static void Init(string language)
	{
		s_bEnglish = (language == "en");
		s_mPt.Clear();
		s_mEn.Clear();
		ARC_LocTable.Fill();
	}

	static void Add(string key, string pt, string en)
	{
		s_mPt.Set(key, pt);
		s_mEn.Set(key, en);
	}

	//! Texto da chave no idioma atual. Chave inexistente: retorna a propria chave e registra Warn.
	static string T(string key)
	{
		string value;
		bool found;
		if (s_bEnglish)
			found = s_mEn.Find(key, value);
		else
			found = s_mPt.Find(key, value);
		if (!found)
		{
			ARC_Log.Warn("CORE", "Missing loc key: " + key);
			return key;
		}
		return value;
	}
}
```

`ARC_LocTable.Fill()` contém uma chamada `ARC_Loc.Add(...)` por chave. Cada etapa acrescenta as suas chaves numa seção comentada (`// --- E5 ---`). Chaves da E0:

| Chave | pt_br | en |
|---|---|---|
| `core.module_missing_dep` | `Módulo %1 desligado: depende de %2.` | `Module %1 disabled: requires %2.` |
| `core.config_corrupt` | `Configuração corrompida: valores padrão restaurados.` | `Corrupted config: defaults restored.` |
| `core.config_upgraded` | `Configuração atualizada para a nova versão (cópia salva).` | `Config upgraded to the new version (backup saved).` |
| `core.possess_failed` | `Não foi possível assumir o soldado.` | `Could not take control of the soldier.` |
| `ui.back` | `Voltar` | `Back` |
| `ui.close` | `Fechar` | `Close` |
| `ui.test_page_title` | `Painel de teste ARC` | `ARC test panel` |

> Os arquivos `.c` são UTF-8. Os acentos dos textos de interface ficam **só** em `ARC_LocTable.c`. O teste 6 confirma se a fonte exibe os acentos; se não exibir, remova os acentos da tabela e registre o desvio.

## CORE-T8 — Notificações (`UI/ARC_Notify.c`) e kit de UI (`UI/ARC_UiKit.c`)

### `ARC_UiKit` (estático)

Funções (implementar com o padrão provado do `CLD_RIS`, `CLD_RIS.c:1728-1765`):

| Função | Comportamento |
|---|---|
| `static Widget MakeRootFrame(int sort)` | `FrameWidget` em tela cheia: anchor min (0,0), max (1,1), offsets 0; flags `VISIBLE \| IGNORE_CURSOR \| NOFOCUS` |
| `static TextWidget MakeText(Widget parent, int sort, float anchorX, float anchorY, float alignX, float alignY, float posX, float posY, int fontSize, float width, float height)` | Igual ao `CLD_RIS.MakeText`, com a fonte `ARC_Resources.FONT_REGULAR` e sombra |
| `static ImageWidget MakeRect(Widget parent, int sort, float anchorX, float anchorY, float alignX, float alignY, float posX, float posY, float width, float height, int argb)` | Retângulo sólido: `ImageWidget` sem textura, `SetColor(Color.FromInt(argb))`, flags `VISIBLE \| IGNORE_CURSOR \| BLEND` |
| `static ARC_UiButton MakeButton(Widget parent, int sort, float x, float y, float width, float height, string label, string id, ARC_Page page)` | `ButtonWidget` + `MakeRect` de fundo + `MakeText` centralizado + `AddHandler(new ARC_ButtonHandler(page, id))` |

```c
class ARC_ButtonHandler : ScriptedWidgetEventHandler
{
	protected ARC_Page m_Page;
	protected string m_sId;

	void ARC_ButtonHandler(ARC_Page page, string id) { m_Page = page; m_sId = id; }

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_Page)
			m_Page.OnButton(m_sId);
		return true;
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_Page)
			m_Page.OnHover(m_sId);
		return false;
	}
}

class ARC_UiButton
{
	string m_sId;
	ButtonWidget m_wButton;
	ImageWidget m_wBg;
	TextWidget m_wText;
	ref ARC_ButtonHandler m_Handler;   // guardar ref: o widget nao segura o handler sozinho

	void SetHighlighted(bool on) { if (m_wBg) { if (on) m_wBg.SetColor(Color.FromInt(ARC_UiKit.COLOR_BUTTON_HL)); else m_wBg.SetColor(Color.FromInt(ARC_UiKit.COLOR_BUTTON)); } }
	void SetLabel(string text) { if (m_wText) m_wText.SetText(text); }
	void SetEnabled(bool on) { ... cor de texto cinza quando desligado ... }
}
```

Constantes de cor em `ARC_UiKit`: `COLOR_PANEL = 0xC0101418`, `COLOR_BUTTON = 0xE0283038`, `COLOR_BUTTON_HL = 0xE04A6A30`, `COLOR_TEXT = 0xFFFFFFFF`, `COLOR_TEXT_DIM = 0xFF8A8A8A`, `COLOR_FRIENDLY = 0xFF4A90E2`, `COLOR_ENEMY = 0xFFE24A4A`, `COLOR_WARN = 0xFFE2B84A`.

### `ARC_Notify`

- Raiz própria `MakeRootFrame(9600)`, criada na primeira mensagem, **não** no construtor (o runtime nasce no primeiro `OnUpdate`, que pode ser no menu principal). Se `GetGame().GetWorkspace()` for `null`, `Show` só registra no log e guarda a linha para exibir quando a raiz puder ser criada.
- `void Show(string text, float durationSec = -1)`: acrescenta uma linha (`MakeText` ancorada no canto inferior direito, tamanho de fonte 20, largura 600, alinhada à direita) e registra `ARC_Log.Info("CORE", "Notify: " + text)`. Com `durationSec < 0`, a linha dura `cfg.ui.notifyDurationSec`; senão, dura `durationSec`. As mensagens herdadas do `CLD_RIS` usam de 2 a 10 s (`D-42`).
- Mantém no máximo `cfg.ui.notifyMaxLines` linhas: a mais antiga sai primeiro.
- `void Update(float dt)`: envelhece as linhas e reposiciona (a mais nova embaixo, 26 px entre linhas, 40 px acima da borda inferior e 40 px da borda direita).
- `static void QueueStartupMessage(string locKey)`: guarda chaves numa lista estática; a primeira chamada a `Update` com a raiz criada exibe e limpa essa lista. Serve para mensagens geradas antes de a UI existir (config corrompida).
- `void Destroy()`: remove a raiz (`RemoveFromHierarchy`).

## CORE-T9 — Entrada e menu genérico

### `Input/ARC_Input.c`

```c
class ARC_Input
{
	//! Chamado a cada quadro pelo ARC_Runtime.
	void Update()
	{
		InputManager im = GetGame().GetInputManager();
		if (!im)
			return;
		ARC_Core core = ARC_Core.Get();

		if (ARC_PanelMenu.IsOpen())
		{
			im.ActivateContext("ARC_MenuContext");
			ARC_Page page = ARC_PanelMenu.GetCurrentPage();
			if (!page)
				return;
			if (im.GetActionTriggered("ARC_MenuUp")) page.OnNavigate(0, -1);
			if (im.GetActionTriggered("ARC_MenuDown")) page.OnNavigate(0, 1);
			if (im.GetActionTriggered("ARC_MenuLeft")) page.OnNavigate(-1, 0);
			if (im.GetActionTriggered("ARC_MenuRight")) page.OnNavigate(1, 0);
			if (im.GetActionTriggered("ARC_MenuConfirm")) page.OnConfirm();
			if (im.GetActionTriggered("ARC_MenuBack")) page.OnBack();
			if (im.GetActionTriggered("ARC_MenuQuick")) page.OnQuick();
			return;
		}

		// F10, F11 e T so existem nos mundos do mod (com ARC_Core). Em outros cenarios so as teclas herdadas (EM) funcionam.
		if (!core)
			return;

		im.ActivateContext("ARC_Context");
		if (im.GetActionTriggered("ARC_OpenSetup")) OnOpenSetup();
		if (im.GetActionTriggered("ARC_OpenAssists")) OnOpenAssists();
		if (im.GetActionTriggered("ARC_CommandWheel")) OnCommandWheel();

		if (core && core.GetConfig().debug.enabled)
		{
			im.ActivateContext("ARC_DebugContext");
			if (im.GetActionTriggered("ARC_Debug1")) ARC_Debug.Action1();
			if (im.GetActionTriggered("ARC_Debug2")) ARC_Debug.Action2();
			if (im.GetActionTriggered("ARC_Debug3")) ARC_Debug.Action3();
			if (im.GetActionTriggered("ARC_Debug4")) ARC_Debug.Action4();
		}
	}

	// E0: so registram em log e abrem a pagina de teste. E5/E7/E8 trocam pelo comportamento real.
	protected void OnOpenSetup() { ARC_Log.Info("CORE", "Action ARC_OpenSetup"); ARC_PanelMenu.OpenWithPage(new ARC_TestPage()); }
	protected void OnOpenAssists() { ARC_Log.Info("CORE", "Action ARC_OpenAssists"); }
	protected void OnCommandWheel() { ARC_Log.Info("CORE", "Action ARC_CommandWheel"); }
}
```

### `UI/ARC_Page.c` e `UI/ARC_PanelMenu.c`

```c
class ARC_Page
{
	protected Widget m_wRoot;                               // filho da raiz do menu
	protected ref array<ref ARC_UiButton> m_aButtons = {};
	protected int m_iSelected = 0;

	void Build(Widget menuRoot) { }
	void Update(float dt) { }
	void Destroy() { if (m_wRoot) m_wRoot.RemoveFromHierarchy(); m_wRoot = null; m_aButtons.Clear(); }

	void OnButton(string id) { }
	void OnHover(string id) { SelectById(id); }
	//! Padrao: cima/baixo movem a selecao entre botoes.
	void OnNavigate(int dx, int dy) { if (dy != 0) Select(m_iSelected + dy); }
	void OnConfirm() { if (m_iSelected >= 0 && m_iSelected < m_aButtons.Count()) OnButton(m_aButtons[m_iSelected].m_sId); }
	void OnBack() { ARC_PanelMenu.CloseCurrent(); }
	void OnQuick() { }

	protected void Select(int index) { ... limita a [0, Count-1], atualiza SetHighlighted ... }
	protected void SelectById(string id) { ... }
}
```

```c
modded enum ChimeraMenuPreset
{
	ARC_PanelMenu
}

class ARC_PanelMenu : ChimeraMenuBase
{
	protected static ref ARC_Page s_PendingPage;
	protected static ARC_PanelMenu s_Current;
	protected ref ARC_Page m_Page;

	static void OpenWithPage(ARC_Page page)
	{
		if (IsOpen())
			CloseCurrent();
		s_PendingPage = page;
		GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.ARC_PanelMenu);
	}

	static void CloseCurrent() { GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.ARC_PanelMenu); }
	static bool IsOpen() { return s_Current != null; }
	static ARC_Page GetCurrentPage() { if (s_Current) return s_Current.m_Page; return null; }

	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		s_Current = this;
		m_Page = s_PendingPage;
		s_PendingPage = null;
		if (m_Page)
			m_Page.Build(GetRootWidget());
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_Page)
			m_Page.Update(tDelta);
	}

	override void OnMenuClose()
	{
		if (m_Page)
			m_Page.Destroy();
		m_Page = null;
		if (s_Current == this)
			s_Current = null;
		super.OnMenuClose();
	}
}
```

Criar `UI/ARC_TestPage.c` (removido em E9): título `ui.test_page_title`, fundo `MakeRect` em tela cheia com `COLOR_PANEL` e três botões ("A", "B", `ui.close`). Clicar em "A"/"B" registra `ARC_Log.Info("CORE", "TestPage button A")`; `ui.close` fecha.

**Plano B do menu (se o teste 6 falhar porque o preset não abre ou o cursor não aparece):** criar `UI/ARC_OverlayHost.c`, que faz o mesmo papel do `ARC_PanelMenu` sem `MenuManager`: raiz `MakeRootFrame(9700)`, a página construída dentro dela, `IsOpen()`/`GetCurrentPage()` equivalentes. A navegação passa a ser só por teclado (já suportada por `ARC_Page`). O personagem continua controlável com a página aberta, o que é aceitável como plano B. Registrar o desvio e manter a mesma interface estática (`OpenWithPage`, `CloseCurrent`, `IsOpen`, `GetCurrentPage`) para que o resto do código não mude.

### `Core/ARC_Resources.c`

```c
class ARC_Resources
{
	static const ResourceName FONT_REGULAR = "{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt";
	static const ResourceName GROUP_BASE = "{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et";
	static const ResourceName WP_MOVE = "{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et";
	static const ResourceName WP_FORCED_MOVE = "{06E1B6EBD480C6E0}Prefabs/AI/Waypoints/AIWaypoint_ForcedMove.et";
	static const ResourceName WP_SEARCH_DESTROY = "{B3E7B8DC2BAB8ACC}Prefabs/AI/Waypoints/AIWaypoint_SearchAndDestroy.et";
	static const ResourceName WP_DEFEND = "{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et";
	static const ResourceName WP_PATROL = "{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et";
	static const ResourceName WP_FOLLOW = "{A0509D3C4DD4475E}Prefabs/AI/Waypoints/AIWaypoint_Follow.et";
	static const ResourceName WP_SUPPRESS = "{70AAB1ABF7469613}Prefabs/AI/Waypoints/AIWaypoint_Suppress_Commanding.et";
	static const ResourceName WP_GET_IN_SELECTED = "{8AD8C82346156494}Prefabs/AI/Waypoints/AIWaypoint_GetInSelected.et";
	static const ResourceName WP_GET_IN_NEAREST = "{B049D4C74FBC0C4D}Prefabs/AI/Waypoints/AIWaypoint_GetInNearest.et";
	static const ResourceName WP_GET_OUT = "{C40316EE26846CAB}Prefabs/AI/Waypoints/AIWaypoint_GetOut.et";
	// Somente para a prova de posse (E0) e corpo de preparacao de reserva:
	static const ResourceName CHAR_US_RIFLEMAN = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const ResourceName CHAR_USSR_RIFLEMAN = "{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et";
}
```

(Todos conferidos com `tools/rdb_lookup.py` em 05/12/2026.)

---

## H-02 — Layout mínimo e registro do menu (humano)

1. No Resource Browser, dentro de `ArcadeSkirmish`, criar as pastas `UI/layouts/ARC`.
2. Clicar com o botão direito em `ARC` → **Create Resource** → **Layout**. Nome: `ARC_PanelMenu`.
3. Abrir o layout. Ele deve ter **um único** `FrameWidget` raiz, chamado `Root`, ocupando a tela toda (anchors 0–1 nos dois eixos, offsets 0). Salvar.
4. No Resource Browser, abrir o projeto **ArmaReforger** → `Configs/System/chimeraMenus.conf`. Botão direito → **Override in "ArcadeSkirmish"** (ou "Duplicate to addon", se for a única opção). Abrir o override.
5. Na lista de presets de menu, **adicionar** uma entrada com: nome/preset `ARC_PanelMenu`; classe `ARC_PanelMenu`; layout `UI/layouts/ARC/ARC_PanelMenu.layout`. Não marcar opções de pausa do jogo. Salvar.
6. Compilar os scripts. Anotar no registro da etapa os nomes exatos dos campos usados (para referência futura).

## H-03 — Prefab do game mode (humano)

1. Resource Browser → ArmaReforger → `Prefabs/MP/Modes/Plain/GameMode_Plain.et`. Botão direito → **Inherit to "ArcadeSkirmish"** (criar prefab herdado). Salvar como `ArcadeSkirmish/Prefabs/ARC/ARC_GameMode_Skirmish.et`.
2. Abrir o prefab. Conferir ou ajustar os componentes:

| Componente | Ação | Propriedades |
|---|---|---|
| `SCR_RespawnSystemComponent` | Manter; adicionar se não existir | **Spawn Logic** = `ARC_SpawnLogic` (escolher a classe no seletor) |
| `SCR_PossessSpawnHandlerComponent` | Adicionar se não existir | **Ignore Conditions** = marcado; **Destroy Previous Controlled Entity** = desmarcado; **Delete Previous Controlled Entity** = desmarcado |
| `ARC_SkirmishGameModeComponent` | Adicionar | — |
| Outros handlers de spawn (spawn point, free spawn) | Manter | — |

3. Achar o atributo do **prefab de controlador de jogador** do game mode e anotar qual é. Abrir esse prefab e conferir se tem `SCR_PossessSpawnRequestComponent` e `SCR_RespawnComponent`. Se faltar o primeiro: criar `ArcadeSkirmish/Prefabs/ARC/ARC_PlayerController.et` herdado do controlador usado, adicionar `SCR_PossessSpawnRequestComponent` e apontar o game mode para ele.
4. Salvar e anotar no registro da etapa a lista final de componentes.

## H-04 — Mundo de Everon (humano)

1. World Editor → abrir `worlds/Eden/Eden.ent` → **File → New World → Sub-scene** (sub-cena do mundo aberto). Salvar como `ArcadeSkirmish/worlds/ARC/ARC_Eden.ent`.
2. Colocar na sub-cena, se ainda não existirem no mundo pai (conferir na hierarquia):

| Prefab | GUID |
|---|---|
| `ArcadeSkirmish/Prefabs/ARC/ARC_GameMode_Skirmish.et` | (criado em H-03) |
| `Prefabs/MP/Managers/Factions/FactionManager_Editor.et` | `{4A188E44289B9A50}` (contém todas as facções jogáveis, inclusive as de mods que o estendem) |
| `Prefabs/AI/SCR_AIWorld_Eden.et` | `{70CCCF16487C927F}` (navmesh de Everon) |
| `Prefabs/World/Game/PerceptionManager.et` | `{028DAEAD63E056BE}` |
| `Prefabs/World/Game/Eden/MapEntity_Everon.et` | `{E1B88C66BF6CA1F9}` |
| `Prefabs/World/Game/SCR_CameraManager.et` | `{33F9FD881E3700CC}` |
| `Prefabs/World/Game/TimeAndWeatherManager.et` | `{A3BAF78F6F03315B}` |
| `Prefabs/MP/Spawning/PlayerSpawnPoint.et` | `{F6CAD21EDD2D1964}` — colocar no centro da ilha, em terreno aberto, e **dar o nome** `ARC_StagingPoint` |

3. Se, ao rodar (Play), o log acusar falta de algum gerenciador, comparar com a hierarquia de `worlds/GameMaster/GM_Eden.ent` e acrescentar o que faltar (exceto entidades do Game Master/editor). Anotar no registro da etapa.

## H-05 — Cabeçalho de missão (humano)

1. Resource Browser → `ArcadeSkirmish/Missions` → **Create Resource → Config** com a classe `SCR_MissionHeader`. Nome `ARC_Eden.conf`.
2. Preencher: **World** = `ARC_Eden.ent`; **Name** = `Arcade Skirmish — Everon`; **Description** = `Escaramuça arcade single player`; **Player count** = 1; **Game Mode** = `Arcade Skirmish`. Demais campos no padrão.
3. Conferir que o cenário aparece no menu **Cenários** do jogo (abrindo pelo `tools/jogar.bat`).

---

## CORE-T10 — Prova técnica de posse e teclas de depuração

**Por quê:** a troca de corpo (TRC) e o início da escaramuça dependem de transferir o controle do jogador para um soldado de IA. Há três caminhos possíveis na API. Esta tarefa implementa os três atrás de uma única classe e o teste 8 decide qual fica.

### `Player/ARC_PossessionService.c`

```c
class ARC_PossessionService
{
	protected IEntity m_PendingTarget;
	protected IEntity m_PreviousBody;
	protected float m_fPendingElapsed;
	protected bool m_bPendingThirdPerson;

	//! Pede a posse de 'target'. Retorna false se o pedido nem pode ser feito.
	//! A conclusao e confirmada em Update(), que dispara ARC_Events.m_OnPlayerBodyChanged.
	bool Possess(IEntity target)
	{
		if (!target || IsDeadOrNull(target))
			return false;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return false;

		m_PreviousBody = SCR_PlayerController.GetLocalControlledEntity();
		m_bPendingThirdPerson = IsThirdPerson(m_PreviousBody);
		SetPlayerFaction(pc, target);

		string method = ARC_Core.Get().GetConfig().possession.method;
		bool requested = false;
		if (method == "REQUEST_SPAWN")
			requested = PossessByRequestSpawn(pc, target);
		else if (method == "SET_POSSESSED")
			requested = PossessBySetPossessed(pc, target);
		else
			requested = PossessBySetControlled(pc, target);

		if (!requested)
		{
			ARC_Log.Error("TRC", "Possession request failed, method=" + method);
			return false;
		}
		m_PendingTarget = target;
		m_fPendingElapsed = 0;
		ARC_Log.Debug("TRC", "Possession requested, method=" + method);
		return true;
	}

	bool IsPending() { return m_PendingTarget != null; }

	//! Chamado a cada quadro pelo core.
	void Update(float dt)
	{
		if (!m_PendingTarget)
			return;
		m_fPendingElapsed += dt;
		if (SCR_PlayerController.GetLocalControlledEntity() == m_PendingTarget)
		{
			IEntity newBody = m_PendingTarget;
			IEntity oldBody = m_PreviousBody;
			m_PendingTarget = null;
			SetThirdPerson(newBody, m_bPendingThirdPerson);
			ARC_Log.Info("TRC", string.Format("Possession done in %1 s", m_fPendingElapsed));
			ARC_Core.Get().GetEvents().m_OnPlayerBodyChanged.Invoke(oldBody, newBody);
			return;
		}
		if (m_fPendingElapsed > ARC_Core.Get().GetConfig().possession.timeoutSec)
		{
			ARC_Log.Error("TRC", "Possession timed out");
			ARC_Core.Get().GetNotify().Show(ARC_Loc.T("core.possess_failed"));
			m_PendingTarget = null;
		}
	}

	// --- Metodo A: sistema de respawn vanilla com dados de posse ---
	protected bool PossessByRequestSpawn(PlayerController pc, IEntity target)
	{
		SCR_RespawnComponent rc = SCR_RespawnComponent.Cast(pc.FindComponent(SCR_RespawnComponent));
		if (!rc)
			return false;
		SCR_PossessSpawnData data = SCR_PossessSpawnData.FromEntity(target);
		if (!data)
			return false;
		return rc.RequestSpawn(data);
	}

	// --- Metodo B: posse estilo Game Master ---
	protected bool PossessBySetPossessed(PlayerController pc, IEntity target)
	{
		SCR_PlayerController spc = SCR_PlayerController.Cast(pc);
		if (!spc)
			return false;
		spc.SetPossessedEntity(target);
		return true;
	}

	// --- Metodo C: troca direta da entidade controlada ---
	protected bool PossessBySetControlled(PlayerController pc, IEntity target)
	{
		AIControlComponent targetAi = AIControlComponent.Cast(target.FindComponent(AIControlComponent));
		if (targetAi)
			targetAi.DeactivateAI();
		bool ok = pc.SetControlledEntity(target);
		IEntity old = m_PreviousBody;
		if (ok && old && !IsDeadOrNull(old))
		{
			AIControlComponent oldAi = AIControlComponent.Cast(old.FindComponent(AIControlComponent));
			if (oldAi)
				oldAi.ActivateAI();
		}
		return ok;
	}

	protected void SetPlayerFaction(PlayerController pc, IEntity target)
	{
		SCR_ChimeraCharacter ch = SCR_ChimeraCharacter.Cast(target);
		if (!ch)
			return;
		Faction f = ch.GetFaction();
		SCR_PlayerFactionAffiliationComponent pfac = SCR_PlayerFactionAffiliationComponent.Cast(pc.FindComponent(SCR_PlayerFactionAffiliationComponent));
		if (pfac && f)
			pfac.SetAffiliatedFaction(f);
	}

	static bool IsDeadOrNull(IEntity e)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(e);
		if (!ch)
			return true;
		CharacterControllerComponent cc = ch.GetCharacterController();
		return !cc || cc.IsDead();
	}

	static bool IsThirdPerson(IEntity body)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(body);
		if (!ch || !ch.GetCharacterController())
			return false;
		return ch.GetCharacterController().IsInThirdPersonView();
	}

	static void SetThirdPerson(IEntity body, bool thirdPerson)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(body);
		if (!ch || !ch.GetCharacterController())
			return;
		ch.GetCharacterController().SetInThirdPersonView(thirdPerson);
	}
}
```

### Utilitário de criação de soldado de teste (`Core/ARC_Util.c`)

```c
class ARC_Util
{
	//! Cria um personagem do prefab em 'pos', ja num grupo de IA novo da faccao dada, com IA ativa.
	static IEntity SpawnCharacterWithGroup(ResourceName prefab, vector pos, Faction faction, out SCR_AIGroup outGroup);
	static IEntity SpawnAt(Resource res, vector pos, vector fwd);
	static vector SnapToGround(vector p);
	static IEntity FindStagingPoint();
	static Faction GetFactionByKey(string key);
}
```

(Assinaturas; os corpos seguem os passos abaixo. `ARC_Util` é uma classe só de métodos estáticos, e a E3 acrescenta `IsAlive`.)

Passos: `SpawnAt(Resource.Load(GROUP_BASE), pos, "0 0 1")` → `SCR_AIGroup.Cast` → `SetFaction(faction)` → `SpawnAt(Resource.Load(prefab), pos, "0 0 1")` → `AIControlComponent.ActivateAI()` se `!IsAIActivated()` → `group.AddAIEntityToGroup(character)`. `SpawnAt` é cópia do `CLD_RIS.SpawnAt` (`CLD_RIS.c:673-683`), com `pos[1] = GetSurfaceY(x, z)`. Também em `ARC_Util`: `static vector SnapToGround(vector p)`, `static IEntity FindStagingPoint()` (= `GetGame().GetWorld().FindEntityByName("ARC_StagingPoint")`) e `static Faction GetFactionByKey(string key)` (via `GetGame().GetFactionManager().GetFactionByKey(key)`).

### Corpo de preparação provisório (E0)

`ARC_Core.HandlePlayerRegistered(playerId)` na E0: espera 1 s (`CallLater`), cria um `CHAR_US_RIFLEMAN` com grupo (faction `US`) a 2 m do `ARC_StagingPoint` (ou da origem do mundo, se o ponto não existir, com `Warn`) e chama `GetPossession().Possess(char)`. A E5 substitui isto pelo fluxo definitivo.

### Teclas de depuração (`Core/ARC_Debug.c`, só com `debug.enabled = true`)

`class ARC_Debug` com métodos estáticos `OnAction1()` a `OnAction4()`, chamados pelo `ARC_Input` (Num2, Num4, Num6, Num8). Só existe para testes; a E9 desliga `debug.enabled`.

| Tecla | Função na E0 |
|---|---|
| Num2 (`Action1`) | Cria um soldado de teste da mesma facção do corpo atual a 8 m à frente da câmera, num grupo novo, e guarda a referência |
| Num4 (`Action2`) | Pede a posse do último soldado de teste |
| Num6 (`Action3`) | `ARC_Notify.Show` com 3 mensagens de teste e despejo do estado no log (método de posse, entidade controlada, terceira pessoa) |
| Num8 (`Action4`) | Mata o corpo atual: `ChimeraCharacter.GetDamageManager().SetHealthScaled(0)`. Dois segundos depois, pede a posse do último soldado de teste (simula a troca por morte) |

---

## Testes da etapa

| # | Teste | Passos | Esperado |
|---|---|---|---|
| 1 | Compilação e carga | Compilar; abrir `ARC_Eden.ent` e dar Play | 0 erros; log com `[ARC][CORE] Core created` e `Module initialized: ESC/TRC/INF/PRG`; `config.json` e `settings.json` criados em `$profile:ArcadeSkirmish/` |
| 2 | Níveis de log | Em `config.json`, `log.level = "DEBUG"`; reiniciar | Aparecem linhas `[ARC][...]` de nível debug; com `"ERROR"`, somem as de info |
| 3a | Config corrompida | Escrever lixo em `config.json`; reiniciar | Notificação `core.config_corrupt`; `config.corrupt.json` criado; `config.json` regravado com padrões |
| 3b | Campo ausente | Apagar a linha de `bodyLimit`; reiniciar | Carrega com o padrão 40 e o arquivo volta a ter o campo. Se não, aplicar o plano B do CORE-T5 |
| 4 | Dependência | `modules.esc = false`; reiniciar | Notificação e log `Module TRC disabled: missing dependency ESC`; nenhum erro de script |
| 5 | Teclas | F10, F11, T; com o `CLD_RIS` carregado (via `jogar.bat`, que ainda o carrega até a EM), apertar F6 | Logs `Action ARC_OpenSetup` etc.; a loja do `CLD_RIS` continua abrindo com F6 (os dois patches de entrada convivem) |
| 6 | Menu | F10 | Painel de teste com fundo escuro, título com acentos legíveis, cursor visível; clique em "A" gera log; setas e Enter funcionam; Backspace fecha; o personagem não anda com o painel aberto |
| 7 | Notificações | `debug.enabled = true`; Num6 | 3 linhas no canto inferior direito, sumindo após 4 s, sem sobrepor o HUD do `CLD_RIS` |
| 8 | Prova de posse | `debug.enabled = true`, `possession.method = "REQUEST_SPAWN"`. (P1) Ao carregar: o jogador nasce no corpo de preparação, **sem menu de deploy**. (P2) Num2 e depois Num4: o jogador passa para o soldado de teste; o corpo anterior fica no mundo. (P3) Num2 e depois Num8: o corpo morre e, 2 s depois, o jogador assume o soldado de teste. (P4) Terceira pessoa ativa antes da troca continua ativa depois. (P5) Morrer no corpo novo não abre menu de deploy nem renasce sozinho. Repetir P1–P5 com `SET_POSSESSED` e com `SET_CONTROLLED` | Anotar, por método, OK/FALHOU em P1–P5, o tempo da posse (log `Possession done in X s`) e o comportamento do corpo anterior (vira IA? fica parado? é apagado?) |

## Decisão após o teste 8 (o agente preenche)

- O método que passar em **P1–P5** vira o padrão de `ARC_CfgPossession.method` (mudar o inicializador no código).
- Ordem de preferência quando mais de um passar: `REQUEST_SPAWN` > `SET_CONTROLLED` > `SET_POSSESSED`. O último mantém um "corpo principal" do Game Master, que pode interferir na morte.
- Se **nenhum** passar em P5 (morte abre menu ou renasce), aplicar o plano B do `ARC_SpawnLogic` e repetir.
- Se nenhum passar em P2/P3, **parar** e registrar o resultado detalhado para o detalhamento ser revisto.
- Registrar também se o corpo anterior **continua com IA ativa** depois da posse (importa para TRC-04 na Fase 4).

## Registro de implementação

*(preencher: arquivos criados, desvios, resultado da prova de posse, nomes de campos do H-02/H-03, gerenciadores acrescentados no H-04)*

### 06/12/2026 — passos 1, 3 e 5 do agente (ainda não compilado)

**Arquivos criados pelo agente:**

- `ArcadeSkirmish/addon.gproj` (CORE-T1) e `tools/jogar.bat` (CORE-T1, ainda carrega o `CLD_RIS`).
- `ArcadeSkirmish/Configs/System/chimeraInputCommon.conf` e `.meta` (CORE-T2): 14 ações e IDs `{A7C000000000NN0x}`, 3 contextos.
- `scripts/Game/ARC/Core/`: `ARC_Runtime`, `ARC_GlobalModule`, `ARC_Wallet` (mínima), `ARC_Core`, `ARC_Module` (com `ARC_ModuleRegistry`), `ARC_Events`, `ARC_Hooks`, `ARC_SkirmishGameModeComponent`, `ARC_SpawnLogic`, `ARC_Log`, `ARC_Loc`, `ARC_LocTable`, `ARC_Resources`, `ARC_Util`, `ARC_Debug`.
- `Config/`: `ARC_Config`, `ARC_Settings`, `ARC_JsonFile`.
- Módulos vazios: `Director/ARC_DirectorModule`, `Player/ARC_BodySwapModule` (depende de ESC), `Command/ARC_SquadCommandModule`, `Assists/ARC_AssistsModule`; `Director/ARC_Squad` (mínima).
- `Player/ARC_PossessionService` (CORE-T10, os três métodos).
- `UI/`: `ARC_UiKit`, `ARC_Notify`, `ARC_Page`, `ARC_PanelMenu`, `ARC_TestPage`. `Input/ARC_Input`.
- Os GUIDs de `ARC_Resources` foram conferidos de novo com `rdb_lookup.py`: todos batem.

**Desvios e complementos (pequenos, sem mudança de arquitetura):**

1. `ARC_Debug`: os métodos se chamam `Action1()`…`Action4()`, como no código do `ARC_Input` deste arquivo. A tabela do CORE-T10 dizia `OnAction1()`. O `CallLater` do Num8 precisa de um método de instância, então `ARC_Debug` guarda uma instância interna. `ARC_Debug.Reset()` remove o `CallLater` e é chamado no `Shutdown` do core.
2. `ARC_Core`: o corpo de preparação provisório usa `SpawnStagingBody()` com `CallLater`, que é removido no `Shutdown`. As constantes da E0 (1 s, 2 m, facção `US`) são `static const` locais, porque são provisórias e a E5 as substitui.
3. Validação: auxiliares `ARC_CfgCheck` em `ARC_JsonFile.c` (`ClampF`, `ClampI`, `NonNeg`, `NonNegI`, `ValidLogLevel`). Cada DTO tem o seu `Validate()`. Um bloco ausente ou `null` no JSON volta ao padrão. `ARC_Log.IsValidLevel` foi acrescentado.
4. `ARC_Settings.Validate` lê a faixa de raio do config pelo `ARC_Runtime.Get()`, que já existe nesse momento. Se o runtime não existir, usa 300–3000. Um `settings.json` corrompido recebe o mesmo tratamento do config (backup e `core.config_corrupt`).
5. `ARC_PossessionService` registra, depois da posse, se o corpo anterior está vivo e com IA ativa (`Previous body: alive=… aiActive=…`), para responder à pergunta do teste 8. Também registra o método usado.
6. Num6 (teste 7) mostra três textos que já existem na tabela e têm acentos. Assim o teste também confere a fonte, sem criar texto visível fora do `ARC_Loc`.
7. `ARC_UiKit.MakeButton`: o fundo, o texto e o `ButtonWidget` transparente são irmãos no mesmo frame, e o botão fica por cima para receber o clique. Foi acrescentado `MakeFrame(parent, sort)`, que o `MakeRootFrame` usa. `ARC_Notify` usa `SetSizeToContent(true)` com alinhamento (1,1) para encostar o texto à direita.
8. `SpawnEntityPrefab` e `FrameSlot.SetSizeToContent` não aparecem na documentação local, mas compilam no `CLD_RIS` (`CLD_RIS.c:682`, `:1742`). `GetGame().GetPlayerController()` está em `ChimeraGame` (D1).

**Pendente:** compilar (H-01), H-02 a H-05, testes 1 a 8, a decisão da prova de posse e os nomes de campos e gerenciadores anotados pelo humano.

**06/12/2026, compilação (agente, via `tools/compilar.ps1`): OK, 0 erros.** Desvios impostos pelo compilador (registrados no apêndice A §11): 9) os blocos `debug` e `log` do `ARC_Config` viraram `debugging` e `logging`. No `config.json`, use `debugging.enabled` onde este documento diz `debug.enabled`. 10) `ARC_PanelMenu.IsOpen()` virou `IsPanelOpen()`, porque a base `ChimeraMenuBase` já tem um `IsOpen`.

**06/12/2026, H-02 a H-05 feitos pelo agente**, porque o usuário só faz testes de gameplay (ver CLAUDE.md). Os arquivos foram escritos em texto, tomando como modelo os originais extraídos dos `.pak` com `tools/pakx.py` e o mundo em Everon do mod Procedural Combat. Os `.meta` foram gerados por `tools/mkmeta.py` e registrados pelo Workbench (`-packAddon -exitAfterInit`), sem erros.
- `Prefabs/ARC/ARC_GameMode_Skirmish.et` {1E8C4237C4AA5808}: herda de `GameMode_Plain`; Spawn Logic = `ARC_SpawnLogic`; possess handler com `m_bIgnoreConditions 1` e Destroy/Delete = 0; mais o `ARC_SkirmishGameModeComponent`. O controlador padrão (`DefaultPlayerControllerMP`) já tem `SCR_PossessSpawnRequestComponent` e `SCR_RespawnComponent`.
- `worlds/ARC/ARC_Eden.ent` {7AF7686313EACDCF}: sub-cena de `Eden.ent`. A camada `default.layer` tem o game mode, `SCR_AIWorld_Eden`, `PerceptionManager`, `FactionManager_Editor`, `RadioManager`, `ScriptedChatEntity` e `ARC_StagingPoint` (≈ 6130, 157, 6279). É o mesmo conjunto que o Procedural Combat usa em Everon; mapa, câmera e clima vêm do mundo pai.
- `Missions/ARC_Eden.conf` {F55CB26F4A81A2DB}: o cabeçalho de missão.
- `UI/layouts/ARC/ARC_PanelMenu.layout` {9E20D4A7D9A2B3C9}, mais o override de `Configs/System/chimeraMenus.conf`: cópia integral do original 1.9 com o preset `ARC_PanelMenu` acrescentado no fim.

**06/12/2026:** as teclas de depuração mudaram de Num2/4/6/8 para **F3/F4/F5/Insert**, porque o usuário não tem teclado numérico. Essas teclas estão livres no `chimeraInputCommon.conf` 1.9.

**06/12/2026:** F5 e Insert conflitavam com o CLD_RIS (`CLD_RIS_BuyCrew` e `CLD_RIS_Crew`, que ainda carrega). As teclas de depuração 3 e 4 passaram para `KC_LBRACKET` e `KC_RBRACKET`, as duas teclas à direita do P. Teclas de depuração finais: F3, F4, [ e ].

**06/12/2026:** o CLD_RIS foi tirado do `tools/jogar.bat` durante o desenvolvimento, a pedido do usuário, para evitar conflito de teclas. As teclas dele serão remapeadas depois.

**06/12/2026:** [ e ] mudam de lugar conforme o layout do teclado, por isso as teclas de depuração ficaram **F3, F4, F5 e Delete**. F5 só conflitava com o CLD_RIS, que está desativado e terá as teclas remapeadas depois. No vanilla, Delete só apaga marcador no mapa. O ] e o F4 agora criam um soldado de teste sozinhos quando não há um vivo e livre.

**06/12/2026, testes de gameplay do usuário: E0 aceita.** Os testes 6 (painel F10, com Esc fechando), 7 (notificações) e 8 (prova de posse) passaram. Decisão da prova de posse: fica `REQUEST_SPAWN`, que já é o padrão em `ARC_CfgPossession`. Resultados P1–P5:
- P1: nasce no corpo de preparação, sem menu de deploy.
- P2: a troca leva cerca de 0,03 s; o corpo anterior fica vivo e parado (`aiActive=0`).
- P3: morte seguida de troca.
- P4: a terceira pessoa se mantém.
- P5: não há deploy nem renascimento automático.

`SET_POSSESSED` e `SET_CONTROLLED` não foram testados, porque o primeiro método já atendeu. Ficam no código como alternativa.

Pendências que não bloqueiam: o log acusa "Loadout manager is missing" e "SCR_ChatPanelManager is not found". O gerenciador de chat será necessário para os comandos de chat da EM. Os erros em massa no log vêm de outros mods do Workshop (JWK e chat), não do ArcadeSkirmish.

### Teste 3b (campo ausente) — resultado observado em 2026-12-06

Na partida de fumaça da EM (log `logs_2026-12-06_22-08-24`), o `config.json` da E0, sem as seções `modules.veh/shp/hud`, `drive`, `turret` e `shop`, foi lido sem erro. Os campos ausentes ficaram com o padrão e o arquivo foi regravado já com eles. O `SCR_JsonLoadContext.ReadValue` tolera campos ausentes, então o plano B do CORE-T5 não é necessário.
