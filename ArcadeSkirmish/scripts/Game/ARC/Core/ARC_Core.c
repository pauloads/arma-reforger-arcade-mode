//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Core.c
// Requisitos: CORE-T3, CORE-T10 (corpo de preparacao provisorio), D-37
// Escaramuca: ciclo de vida, servicos da escaramuca e modulos da especificacao.
// So existe nos mundos do mod (criado pelo ARC_SkirmishGameModeComponent).
//------------------------------------------------------------------------------------------------
enum ARC_ECoreState
{
	IDLE,
	RUNNING
}

//------------------------------------------------------------------------------------------------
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

	// E0 (CORE-T10): corpo de preparacao provisorio. A E5 substitui pelo fluxo definitivo.
	protected static const int STAGING_DELAY_MS = 1000;
	protected static const float STAGING_OFFSET_M = 2;
	protected static const string STAGING_FACTION = "US";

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
		ARC_Runtime.Ensure();                          // CORE-T11: cria o runtime se ainda nao existe
		m_Possession = new ARC_PossessionService();    // CORE-T10
		m_Registry = new ARC_ModuleRegistry();
		m_Registry.Build(GetConfig(), this);
		ARC_Runtime.Get().AttachSkirmish(this);
		ARC_Log.Info("CORE", "Core created");
	}

	//------------------------------------------------------------------------------------------------
	protected void Shutdown()
	{
		GetGame().GetCallqueue().Remove(SpawnStagingBody);
		ARC_Debug.Reset();
		if (m_eState == ARC_ECoreState.RUNNING)
			EndSkirmish();
		if (m_Registry)
		{
			foreach (ARC_Module m : m_Registry.GetAll())
				m.Shutdown();
		}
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
		{
			m_aTickAccum.Insert(0);
		}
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
	//! Inicia a escaramuca (encerra a atual, se houver).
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
	//! Encerra a escaramuca e volta ao estado IDLE.
	void EndSkirmish()
	{
		foreach (ARC_Module m : m_Registry.GetAll())
			m.OnSkirmishEnd();
		m_eState = ARC_ECoreState.IDLE;
		GetEvents().m_OnSkirmishEnded.Invoke();
		ARC_Log.Info("CORE", "Skirmish ended");
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado pela ARC_SpawnLogic. E0: cria o corpo de preparacao provisorio (CORE-T10). E5 substitui.
	void HandlePlayerRegistered(int playerId)
	{
		ARC_Log.Info("CORE", string.Format("Player registered: %1", playerId));
		GetGame().GetCallqueue().Remove(SpawnStagingBody);
		GetGame().GetCallqueue().CallLater(SpawnStagingBody, STAGING_DELAY_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado pelo componente do game mode. E6.
	void HandlePlayerKilled(notnull SCR_InstigatorContextData data) { }

	//------------------------------------------------------------------------------------------------
	//! Chamado pelo componente do game mode. E3 (limpeza).
	void HandleControllableDestroyed(notnull SCR_InstigatorContextData data) { }

	//------------------------------------------------------------------------------------------------
	// E0: cria um fuzileiro US com grupo perto do ARC_StagingPoint e pede a posse dele.
	protected void SpawnStagingBody()
	{
		vector pos = "0 0 0";
		IEntity staging = ARC_Util.FindStagingPoint();
		if (staging)
			pos = staging.GetOrigin();
		else
			ARC_Log.Warn("CORE", "ARC_StagingPoint not found; using world origin");
		pos[0] = pos[0] + STAGING_OFFSET_M;

		Faction faction = ARC_Util.GetFactionByKey(STAGING_FACTION);
		if (!faction)
			ARC_Log.Warn("CORE", "Faction not found: " + STAGING_FACTION);

		SCR_AIGroup group;
		IEntity body = ARC_Util.SpawnCharacterWithGroup(ARC_Resources.CHAR_US_RIFLEMAN, pos, faction, group);
		if (!body)
		{
			ARC_Log.Error("CORE", "Staging body spawn failed");
			return;
		}
		ARC_Log.Info("CORE", "Staging body spawned at " + body.GetOrigin().ToString());
		if (!m_Possession.Possess(body))
			GetNotify().Show(ARC_Loc.T("core.possess_failed"));
	}

	//------------------------------------------------------------------------------------------------
	bool IsRunning() { return m_eState == ARC_ECoreState.RUNNING; }

	//------------------------------------------------------------------------------------------------
	// Delegam ao runtime, para que o codigo das etapas continue usando core.GetConfig() etc.
	ARC_Config GetConfig() { return ARC_Runtime.Get().GetConfig(); }
	ARC_Settings GetSettings() { return ARC_Runtime.Get().GetSettings(); }
	ARC_Events GetEvents() { return ARC_Runtime.Get().GetEvents(); }
	ARC_Notify GetNotify() { return ARC_Runtime.Get().GetNotify(); }
	ARC_Input GetInput() { return ARC_Runtime.Get().GetInput(); }

	//------------------------------------------------------------------------------------------------
	ARC_PossessionService GetPossession() { return m_Possession; }
	ARC_SkirmishSetup GetActiveSetup() { return m_ActiveSetup; }
	ARC_DirectorModule GetDirector() { return ARC_DirectorModule.Cast(m_Registry.Find("ESC")); }
}
