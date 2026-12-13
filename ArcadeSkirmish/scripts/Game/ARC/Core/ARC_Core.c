//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Core.c
// Requisitos: CORE-T3, CORE-T10 (corpo de preparacao provisorio), D-37; E2: FRT-01 (grade), DebugAutoStart; E3: visibilidade, pontos de surgimento, limpeza;
// E5: ESC-01 (corpo de preparacao, pagina de configuracao, RequestStart, reinicio)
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
	protected ref ARC_ContentCatalog m_Content;     // E1 (CAT-T2)
	protected ref ARC_SectorGrid m_Grid;            // E2 (FRT-01): reconstruida em cada StartSkirmish
	protected ref ARC_SectorGrid m_PrebuiltGrid;    // E5: grade validada pelo RequestStart; o StartSkirmish a adota
	protected IEntity m_StagingBody;                // E5: corpo sem esquadrao (preparacao ou corpo antigo no reinicio); apagado apos a posse do lider
	protected bool m_bStagingHandled;               // o autoStart (ou o menu da E5) so dispara uma vez
	protected ref ARC_Visibility m_Visibility;      // E3 (ESC-02-T1)
	protected ref ARC_PositionFinder m_PositionFinder; // E3 (ESC-02-T2)
	protected ref ARC_ModuleRegistry m_Registry;
	protected ref ARC_SkirmishSetup m_ActiveSetup;
	protected ref array<float> m_aTickAccum = {};   // mesmo indice de m_Registry.GetAll()
	protected float m_fSkirmishStart;               // E9: instante do StartSkirmish (congelamento e linha de saude)
	protected float m_fNextHealth;                  // E9-T2
	protected bool m_bFrozen;                       // E9-T3: modulos sem Tick (medicao de FPS)
	protected int m_iHealthChars;                   // E9-T2: contadores do QueryEntitiesBySphere
	protected int m_iHealthVehicles;

	protected bool m_bAwaitSquadPossess;            // E5: esperando a posse do lider do esquadrao do jogador
	protected int m_iStartTickMs;                   // E5: relogio do clique em Iniciar (meta: 10 s)

	protected static const int STAGING_DELAY_MS = 1000;
	protected static const float STAGING_SEARCH_M = 10;
	protected static const int AUTO_START_DELAY_MS = 3000;   // E2: debug.autoStart
	protected static const int RANDOM_CENTER_TRIES = 60;
	protected static const int MINIMAL_RESPAWN_MS = 5000;   // E6 (TRC-01-T5)
	protected static const float RANDOM_FALLBACK_RADIUS = 4000;
	protected static const float HEALTH_INTERVAL_SEC = 300;   // E9-T2
	protected static const float HEALTH_EXTRA_RADIUS = 2000;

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
		m_Visibility = new ARC_Visibility();           // E3: antes dos modulos (o diretor usa no OnSkirmishStart)
		m_PositionFinder = new ARC_PositionFinder(this);
		m_Registry = new ARC_ModuleRegistry();
		m_Registry.Build(GetConfig(), this);
		m_Content = new ARC_ContentCatalog();          // E1: depois dos modulos, antes do OnSkirmishStart
		m_Content.Build();
		m_Grid = new ARC_SectorGrid();                 // E2: vazia ate o StartSkirmish
		ARC_Runtime.Get().AttachSkirmish(this);
		GetEvents().m_OnPlayerBodyChanged.Insert(OnPlayerBodyChanged);
		ARC_Log.Info("CORE", "Core created");
	}

	//------------------------------------------------------------------------------------------------
	protected void Shutdown()
	{
		GetGame().GetCallqueue().Remove(SpawnStagingBody);
		GetGame().GetCallqueue().Remove(DebugAutoStart);
		GetGame().GetCallqueue().Remove(MinimalRespawn);
		ARC_Runtime rt = ARC_Runtime.Get();
		if (rt && rt.GetEvents())
			rt.GetEvents().m_OnPlayerBodyChanged.Remove(OnPlayerBodyChanged);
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
		if (GetConfig().debugging.enabled)
			ARC_Debug.Tick(dt);   // E2: aviso de setor
		float now = ARC_Util.Now();
		if (now >= m_fNextHealth)
		{
			m_fNextHealth = now + HEALTH_INTERVAL_SEC;
			LogHealth(now);
		}
		// E9-T3: congelado = nenhum modulo recebe Tick; a UI e a IA da engine continuam.
		float freezeAfter = GetConfig().debugging.freezeAfterSec;
		if (freezeAfter > 0 && now - m_fSkirmishStart >= freezeAfter)
		{
			if (!m_bFrozen)
			{
				m_bFrozen = true;
				ARC_Log.Warn("CORE", "Frozen for profiling");
			}
			return;
		}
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
		ResolveFactions(setup);
		// E2: a grade e reconstruida antes do OnSkirmishStart dos modulos. E5: se o RequestStart ja a validou, adota-a.
		if (m_PrebuiltGrid)
		{
			m_Grid = m_PrebuiltGrid;
			m_PrebuiltGrid = null;
		}
		else if (!BuildGrid(setup))
		{
			GetNotify().Show(ARC_Loc.T("area.too_small"), 8);
			ARC_Log.Warn("CORE", "Skirmish not started: area too small");
			return;
		}
		m_ActiveSetup = setup;
		m_eState = ARC_ECoreState.RUNNING;
		m_fSkirmishStart = ARC_Util.Now();
		m_fNextHealth = m_fSkirmishStart + HEALTH_INTERVAL_SEC;
		m_bFrozen = false;
		foreach (ARC_Module m : m_Registry.GetAll())
			m.OnSkirmishStart(setup);
		GetEvents().m_OnSkirmishStarted.Invoke(setup);
		if (GetConfig().debugging.enabled)
			ARC_Debug.OnSkirmishStarted(this, setup);
		ARC_Log.Info("CORE", string.Format("Skirmish started: %1 vs %2, center %3 %4, radius %5",
			setup.playerFaction, setup.enemyFaction, setup.centerX, setup.centerZ, setup.radius));
	}

	//------------------------------------------------------------------------------------------------
	//! E9-T2: linha de saude a cada 300 s (acumulo de personagens, veiculos e waypoints).
	protected void LogHealth(float now)
	{
		ARC_DirectorModule director = GetDirector();
		int alive1 = 0;
		int alive2 = 0;
		int total = 0;
		int cap = 0;
		int squads = 0;
		int cleanup = 0;
		int wp = 0;
		if (director)
		{
			alive1 = director.CountAlive(m_ActiveSetup.playerFaction);
			alive2 = director.CountAlive(m_ActiveSetup.enemyFaction);
			total = director.TotalAlive();
			cap = director.GetCap();
			squads = director.GetSquads().Count();
			if (director.GetCleanup())
				cleanup = director.GetCleanup().Count();
			foreach (ARC_Squad s : director.GetSquads())
				wp += s.m_aWaypoints.Count();
		}
		m_iHealthChars = 0;
		m_iHealthVehicles = 0;
		BaseWorld world = GetGame().GetWorld();
		if (world && m_Grid)
			world.QueryEntitiesBySphere(m_Grid.GetCenter(), m_Grid.GetRadius() + HEALTH_EXTRA_RADIUS, CountHealthEntity);
		int minutes = (now - m_fSkirmishStart) / 60;
		ARC_Log.Info("CORE", string.Format("Health t=%1 alive=%2/%3 total=%4/%5 squads=%6 cleanup=%7 chars=%8 vehicles=%9",
			minutes, alive1, alive2, total, cap, squads, cleanup, m_iHealthChars, m_iHealthVehicles) + " wp=" + wp.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected bool CountHealthEntity(IEntity e)
	{
		if (!e)
			return true;
		if (ChimeraCharacter.Cast(e))
			m_iHealthChars++;
		else if (!e.GetParent() && e.FindComponent(SCR_BaseCompartmentManagerComponent))
			m_iHealthVehicles++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Preenche as faccoes vazias com os padroes do catalogo (E1).
	protected void ResolveFactions(notnull ARC_SkirmishSetup setup)
	{
		if (setup.playerFaction.IsEmpty())
			setup.playerFaction = m_Content.GetDefaultPlayerFaction();
		if (setup.enemyFaction.IsEmpty())
			setup.enemyFaction = m_Content.GetDefaultEnemyFaction(setup.playerFaction);
	}

	//------------------------------------------------------------------------------------------------
	//! E2 (FRT-01-T2): grade do centro efetivo (setup.centerX/centerZ), raio da escaramuca e celula da config.
	bool BuildGrid(notnull ARC_SkirmishSetup setup)
	{
		vector center = ARC_Util.SnapToGround(Vector(setup.centerX, 0, setup.centerZ));
		return m_Grid.Build(center, setup.radius, GetConfig().area.sectorSize, setup.playerFaction, setup.enemyFaction);
	}

	//------------------------------------------------------------------------------------------------
	//! E5 (ESC-01-T1): na primeira posse do corpo de preparacao, abre a configuracao (ou agenda o autoStart).
	//! E5 (ESC-01-T5): na posse do lider do esquadrao, apaga o corpo sem esquadrao e mede o tempo de inicio.
	protected void OnPlayerBodyChanged(IEntity oldBody, IEntity newBody)
	{
		if (!m_bStagingHandled && newBody && newBody == m_StagingBody)
		{
			m_bStagingHandled = true;
			if (GetConfig().debugging.autoStart)
			{
				GetGame().GetCallqueue().Remove(DebugAutoStart);
				GetGame().GetCallqueue().CallLater(DebugAutoStart, AUTO_START_DELAY_MS, false);
			}
			else
				OpenSetupPage();
			return;
		}

		if (oldBody && oldBody == m_StagingBody && newBody != m_StagingBody)
		{
			ARC_Util.DeleteEntity(oldBody);
			m_StagingBody = null;
		}
		if (m_bAwaitSquadPossess)
		{
			m_bAwaitSquadPossess = false;
			ARC_Log.Info("CORE", string.Format("Skirmish start took %1 ms", System.GetTickCount() - m_iStartTickMs));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! E5 (ESC-01-T8): F10 e a primeira posse abrem a pagina de configuracao.
	void OpenSetupPage()
	{
		if (ARC_PanelMenu.IsPanelOpen() || m_Possession.IsPending())
			return;
		ARC_PanelMenu.OpenWithPage(new ARC_SetupPage());
	}

	//------------------------------------------------------------------------------------------------
	//! E2/E5: escaramuca padrao centrada no jogador (raio padrao, faccao do corpo atual contra a inimiga padrao,
	//! intensidade media ou -arcIntensity). Usada pelo autoStart e pela tecla de debug Insert. Nao grava o lastSetup.
	void DebugAutoStart()
	{
		ARC_SkirmishSetup setup = new ARC_SkirmishSetup();
		setup.centerMode = "PLAYER";
		setup.radius = GetConfig().area.radiusDefault;
		setup.intensity = 1;
		// E3: -arcIntensity N (0 baixa .. 3 extrema) para os testes de teto e motorizados (tools/jogar-extremo.bat).
		string cliIntensity;
		if (System.GetCLIParam("arcIntensity", cliIntensity) && !cliIntensity.IsEmpty())
			setup.intensity = Math.ClampInt(cliIntensity.ToInt(), 0, 3);
		Faction faction = SCR_PlayerController.GetLocalControlledEntityFaction();
		if (faction && m_Content.Find(faction.GetFactionKey()))
			setup.playerFaction = faction.GetFactionKey();
		ARC_Log.Info("CORE", "DebugAutoStart at " + ARC_Util.GetPlayerPos().ToString());
		string err;
		if (!RequestStart(setup, false, err))
			GetNotify().Show(ARC_Loc.T(err), 8);
	}

	//------------------------------------------------------------------------------------------------
	//! E5 (ESC-01-T5): valida e inicia (ou reinicia). Com erro, devolve a chave de localizacao e nao muda nada.
	bool RequestStart(notnull ARC_SkirmishSetup s, bool saveAsLast, out string errorKey)
	{
		m_iStartTickMs = System.GetTickCount();
		errorKey = "";

		// Faccoes validas no catalogo
		ResolveFactions(s);
		ARC_FactionContent pf = m_Content.Find(s.playerFaction);
		array<ARC_FactionContent> enemies = {};
		if (pf)
			m_Content.GetEnemiesOf(s.playerFaction, enemies);
		bool enemyOk = false;
		foreach (ARC_FactionContent e : enemies)
		{
			if (e.m_sKey == s.enemyFaction)
				enemyOk = true;
		}
		if (!pf || !enemyOk)
		{
			errorKey = "setup.no_factions";
			ARC_Log.Warn("CORE", string.Format("RequestStart: invalid factions '%1' vs '%2'", s.playerFaction, s.enemyFaction));
			return false;
		}

		// 1. Centro
		vector center;
		if (!ResolveCenter(s, center, errorKey))
		{
			ARC_Log.Warn("CORE", "RequestStart: center rejected (" + errorKey + ")");
			return false;
		}

		// 2. Pre-validacao da grade num objeto separado (a escaramuca em andamento continua intacta se falhar)
		ARC_SectorGrid candidate = new ARC_SectorGrid();
		if (!candidate.Build(center, s.radius, GetConfig().area.sectorSize, s.playerFaction, s.enemyFaction))
		{
			errorKey = "area.too_small";
			return false;
		}
		m_PrebuiltGrid = candidate;

		// 3. Ultima configuracao
		if (saveAsLast)
		{
			GetSettings().lastSetup.CopyFrom(s);
			GetSettings().Save();
		}

		// 4. Fecha a pagina; hora e clima
		if (ARC_PanelMenu.IsPanelOpen())
			ARC_PanelMenu.CloseCurrent();
		ARC_TimeWeather.Apply(s);

		// 5. Reinicio
		if (m_eState == ARC_ECoreState.RUNNING)
		{
			ARC_DirectorModule director = GetDirector();
			if (director)
				DetachForRestart(director);
			EndSkirmish();
		}

		// 6-7.
		StartSkirmish(s);
		if (m_eState != ARC_ECoreState.RUNNING)
		{
			errorKey = "area.too_small";
			return false;
		}
		SpawnPlayerIntoSkirmish();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-01-T7: o corpo atual sai do esquadrao (nao e apagado) e vira o corpo a apagar depois da nova posse.
	protected void DetachForRestart(ARC_DirectorModule director)
	{
		IEntity body = director.DetachPlayerBodyForRestart();
		if (body)
			m_StagingBody = body;
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-01-T4: centro efetivo em s.centerX/centerZ. false com errorKey se nao der para usar.
	bool ResolveCenter(notnull ARC_SkirmishSetup s, out vector center, out string errorKey)
	{
		errorKey = "";
		if (s.centerMode == "MARKER")
		{
			string label;
			if (!ARC_MapMarkers.GetPlayerMarker(center, label))
			{
				errorKey = "setup.err_no_marker";
				return false;
			}
		}
		else if (s.centerMode == "RANDOM")
		{
			if (!RandomCenter(s.radius, center))
			{
				errorKey = "setup.err_random_failed";
				return false;
			}
		}
		else
			center = ARC_Util.GetPlayerPos();

		center = ARC_Util.SnapToGround(center);
		if (!ARC_Util.IsLand(center) || !InsideWorld(center))
		{
			errorKey = "setup.err_water";
			return false;
		}
		s.centerX = center[0];
		s.centerZ = center[2];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool InsideWorld(vector p)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return false;
		vector mins;
		vector maxs;
		world.GetBoundBox(mins, maxs);
		if (maxs[0] <= mins[0] || maxs[2] <= mins[2])
			return true;   // limites indisponiveis: nao recusa
		return p[0] >= mins[0] && p[0] <= maxs[0] && p[2] >= mins[2] && p[2] <= maxs[2];
	}

	//------------------------------------------------------------------------------------------------
	//! Ate 60 sorteios: dentro dos limites do mundo (ou 4000 m do ARC_StagingPoint), em terra, e 6 de 9 amostras em terra.
	protected bool RandomCenter(float radius, out vector outCenter)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return false;
		vector mins;
		vector maxs;
		world.GetBoundBox(mins, maxs);
		bool useBox = maxs[0] > mins[0] && maxs[2] > mins[2];
		vector origin = vector.Zero;
		IEntity staging = ARC_Util.FindStagingPoint();
		if (staging)
			origin = staging.GetOrigin();
		float r = 0.6 * radius;
		for (int t = 0; t < RANDOM_CENTER_TRIES; t++)
		{
			vector p;
			if (useBox)
				p = Vector(Math.RandomFloat(mins[0] + radius, maxs[0] - radius), 0, Math.RandomFloat(mins[2] + radius, maxs[2] - radius));
			else
			{
				float a = Math.RandomFloat(0, Math.PI2);
				float d = Math.RandomFloat(0, RANDOM_FALLBACK_RADIUS);
				p = Vector(origin[0] + Math.Cos(a) * d, 0, origin[2] + Math.Sin(a) * d);
			}
			if (!ARC_Util.IsLand(p))
				continue;
			int land = 1;
			for (int k = 0; k < 8; k++)
			{
				float ang = k * Math.PI2 / 8;
				if (ARC_Util.IsLand(Vector(p[0] + Math.Cos(ang) * r, 0, p[2] + Math.Sin(ang) * r)))
					land++;
			}
			if (land >= 6)
			{
				outCenter = ARC_Util.SnapToGround(p);
				ARC_Log.Info("CORE", string.Format("Random center after %1 tries: %2", t + 1, outCenter.ToString()));
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-01-T5, passo 7: esquadrao do jogador e posse do lider. Com o ESC desligado, fica no corpo atual.
	protected void SpawnPlayerIntoSkirmish()
	{
		ARC_DirectorModule director = GetDirector();
		if (!director)
		{
			ARC_Log.Warn("CORE", "ESC disabled: player stays in the staging body");
			return;
		}
		ARC_Squad sq = director.CreatePlayerSquad();
		if (!sq || !sq.GetLeader())
		{
			ARC_Log.Warn("CORE", "Player squad not created; player stays in the current body");
			return;
		}
		// O corpo atual (preparacao ou o antigo do reinicio) sera apagado depois da posse.
		IEntity current = SCR_PlayerController.GetLocalControlledEntity();
		if (current && !director.FindSquadOf(current))
			m_StagingBody = current;
		m_bAwaitSquadPossess = true;
		if (!m_Possession.Possess(sq.GetLeader()))
		{
			m_bAwaitSquadPossess = false;
			GetNotify().Show(ARC_Loc.T("core.possess_failed"));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Encerra a escaramuca e volta ao estado IDLE.
	void EndSkirmish()
	{
		foreach (ARC_Module m : m_Registry.GetAll())
			m.OnSkirmishEnd();
		m_eState = ARC_ECoreState.IDLE;
		ARC_EnemyIntel.StaticDestroy();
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
	//! Chamado pelo componente do game mode. E6 (TRC-01-T2); sem o TRC, renascimento minimo (TRC-01-T5).
	void HandlePlayerKilled(notnull SCR_InstigatorContextData data)
	{
		if (m_eState != ARC_ECoreState.RUNNING)
			return;
		ARC_BodySwapModule trc = GetBodySwap();
		if (trc)
		{
			trc.OnPlayerKilled(data.GetVictimEntity(), data.GetKillerEntity());
			return;
		}
		ARC_Log.Info("CORE", "TRC disabled: minimal respawn in 5 s");
		GetGame().GetCallqueue().Remove(MinimalRespawn);
		GetGame().GetCallqueue().CallLater(MinimalRespawn, MINIMAL_RESPAWN_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	//! TRC-01-T5: esquadrao novo (com ESC) e posse do lider; sem ESC, fuzileiro no ARC_StagingPoint. Sem tela.
	protected void MinimalRespawn()
	{
		if (m_eState != ARC_ECoreState.RUNNING)
			return;
		ARC_DirectorModule director = GetDirector();
		if (director)
		{
			ARC_Squad sq = director.CreatePlayerSquad();
			if (sq && sq.GetLeader() && m_Possession.Possess(sq.GetLeader()))
				return;
			ARC_Log.Warn("CORE", "Minimal respawn: no squad; using a staging rifleman");
		}
		SpawnStagingBody();
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado pelo componente do game mode. E3 (limpeza).
	void HandleControllableDestroyed(notnull SCR_InstigatorContextData data)
	{
		// E3 (ESC-03-T6): mortes fora dos esquadroes do mod (por exemplo, corpos anteriores do jogador) tambem sao limpas.
		if (m_eState != ARC_ECoreState.RUNNING)
			return;
		ARC_DirectorModule director = GetDirector();
		if (!director || !director.GetCleanup())
			return;
		IEntity victim = data.GetVictimEntity();
		if (!victim)
			return;
		if (ChimeraCharacter.Cast(victim))
			director.GetCleanup().RegisterBody(victim);
		else if (victim.FindComponent(SCR_BaseCompartmentManagerComponent))
			director.GetCleanup().RegisterWreck(victim);
	}

	//------------------------------------------------------------------------------------------------
	//! E5 (ESC-01-T1): fuzileiro da faccao do ultimo setup (ou a padrao) no ARC_StagingPoint, com grupo proprio.
	protected void SpawnStagingBody()
	{
		vector pos = "0 0 0";
		IEntity staging = ARC_Util.FindStagingPoint();
		if (staging)
			pos = staging.GetOrigin();
		else
			ARC_Log.Warn("CORE", "ARC_StagingPoint not found; using world origin");
		vector free;
		if (SCR_WorldTools.FindEmptyTerrainPosition(free, pos, STAGING_SEARCH_M, 0.5, 2.0))
			pos = free;

		string key = GetSettings().lastSetup.playerFaction;
		ARC_FactionContent fc = m_Content.Find(key);
		if (!fc)
			fc = m_Content.Find(m_Content.GetDefaultPlayerFaction());
		Faction faction;
		ResourceName prefab = ARC_Resources.CHAR_US_RIFLEMAN;
		if (fc)
		{
			faction = fc.m_Faction;
			ResourceName picked = fc.PickRole(ARC_ERole.RIFLEMAN);
			if (!picked.IsEmpty())
				prefab = picked;
		}
		else
		{
			ARC_Log.Warn("CORE", "No eligible faction in catalog; staging body falls back to US");
			faction = ARC_Util.GetFactionByKey("US");
		}

		SCR_AIGroup group;
		IEntity body = ARC_Util.SpawnCharacterWithGroup(prefab, pos, faction, group);
		if (!body)
		{
			ARC_Log.Error("CORE", "Staging body spawn failed");
			return;
		}
		ARC_Log.Info("CORE", "Staging body spawned at " + body.GetOrigin().ToString() + " " + prefab);
		m_StagingBody = body;
		if (!m_Possession.Possess(body))
			GetNotify().Show(ARC_Loc.T("core.possess_failed"));
	}

	//------------------------------------------------------------------------------------------------
	bool IsRunning() { return m_eState == ARC_ECoreState.RUNNING; }

	//------------------------------------------------------------------------------------------------
	// Delegam ao runtime, para que o codigo das etapas continue usando core.GetConfig() etc.
	ARC_Config GetConfig() { return ARC_Runtime.Get().GetConfig(); }
	ARC_Settings GetSettings() { return ARC_Runtime.Get().GetSettings(); }
	void ApplySettings(bool languageChanged = false) { ARC_Runtime.Get().ApplySettings(languageChanged); }   // E8 (PRG-04-T2)
	ARC_Events GetEvents() { return ARC_Runtime.Get().GetEvents(); }
	ARC_Notify GetNotify() { return ARC_Runtime.Get().GetNotify(); }
	ARC_Input GetInput() { return ARC_Runtime.Get().GetInput(); }

	//------------------------------------------------------------------------------------------------
	ARC_PossessionService GetPossession() { return m_Possession; }
	ARC_ContentCatalog GetContent() { return m_Content; }
	ARC_SectorGrid GetGrid() { return m_Grid; }
	ARC_Visibility GetVisibility() { return m_Visibility; }
	ARC_PositionFinder GetPositionFinder() { return m_PositionFinder; }
	ARC_SkirmishSetup GetActiveSetup() { return m_ActiveSetup; }
	ARC_DirectorModule GetDirector() { return ARC_DirectorModule.Cast(m_Registry.Find("ESC")); }
	ARC_BodySwapModule GetBodySwap() { return ARC_BodySwapModule.Cast(m_Registry.Find("TRC")); }
	ARC_SquadCommandModule GetCommand() { return ARC_SquadCommandModule.Cast(m_Registry.Find("INF")); }
	ARC_FireSupportModule GetFireSupport() { return ARC_FireSupportModule.Cast(m_Registry.Find("ART")); }   // E11; null se desligado
}
