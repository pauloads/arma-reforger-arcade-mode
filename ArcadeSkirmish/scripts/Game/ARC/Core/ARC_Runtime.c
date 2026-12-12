//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Runtime.c
// Requisitos: CORE-T11 (D-37)
// Camada global: servicos comuns e modulos globais. Existe em qualquer cenario.
//------------------------------------------------------------------------------------------------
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
		// Desenvolvimento: -arcDebug na linha de comando (tools/jogar.bat) liga o debug sem depender do
		// config.json. Nao e gravado no arquivo.
		if (System.IsCLIParam("arcDebug"))
			m_Config.debugging.enabled = true;
		// E2: -arcAutoStart inicia a escaramuca sozinha 3 s depois do corpo de preparacao (ate a E5 ter o menu).
		if (System.IsCLIParam("arcAutoStart"))
			m_Config.debugging.autoStart = true;
		ARC_Log.Configure(m_Config.logging);               // CORE-T6
		if (System.IsCLIParam("arcDebug"))
			ARC_Log.RaiseDefault(ARC_ELogLevel.DEBUG);
		ARC_Log.Info("CORE", string.Format("Config: debug=%1 autoStart=%9 veh=%2 shp=%3 hud=%4 esc=%5 trc=%6 inf=%7 prg=%8",
			m_Config.debugging.enabled, m_Config.modules.veh, m_Config.modules.shp, m_Config.modules.hud,
			m_Config.modules.esc, m_Config.modules.trc, m_Config.modules.inf, m_Config.modules.prg, m_Config.debugging.autoStart));
		m_Settings = ARC_Settings.LoadOrCreate();
		ARC_Loc.Init(m_Settings.language);             // CORE-T7
		m_Events = new ARC_Events();
		m_Notify = new ARC_Notify();                   // CORE-T8
		m_Input = new ARC_Input();                     // CORE-T9
		// EM (LEG-T1): com o CLD_RIS carregado, o runtime cede e nao cria VEH, SHP e HUD (D-43).
		// D-44: sem carteira (a loja nao usa pontos).
		m_bLegacyYield = ARC_LegacyDetect.IsCldRisLoaded();
		if (m_bLegacyYield)
		{
			ARC_Log.Warn("LEG", "CLD_RIS loaded: inherited features disabled in ArcadeSkirmish");
			m_Notify.Show(ARC_Loc.T("legacy.cld_ris_loaded"), 10);
		}
		else
		{
			// Ordem de criacao = ordem de tick: SHP, VEH, HUD (EM 3.1).
			if (m_Config.modules.shp)
				m_aGlobal.Insert(new ARC_ShopModule());
			if (m_Config.modules.veh)
				m_aGlobal.Insert(new ARC_VehicleModule());
			if (m_Config.modules.hud)
				m_aGlobal.Insert(new ARC_HudModule());
		}
		// E10 (INF-07-T1, D-57): o ZER nao e herdado; existe mesmo com o CLD_RIS carregado. Ultimo da ordem.
		if (m_Config.modules.zer)
			m_aGlobal.Insert(new ARC_ZeroModule());
		// Fase 2 (AER-T2, D-48): voo assistido, ultimo da ordem; nao cede ao CLD_RIS (D-43).
		if (m_Config.modules.aer)
			m_aGlobal.Insert(new ARC_FlightModule());
		foreach (ARC_GlobalModule g : m_aGlobal)
		{
			g.Init(this);
			ARC_Log.Info("CORE", "Global module initialized: " + g.GetId());
		}
		ARC_Log.Info("CORE", "Runtime created");
	}

	//------------------------------------------------------------------------------------------------
	protected void Shutdown()
	{
		foreach (ARC_GlobalModule g : m_aGlobal)
			g.Shutdown();
		m_aGlobal.Clear();
		m_aGlobalAccum.Clear();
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
		{
			m_aGlobalAccum.Insert(0);
		}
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
		ARC_FlightProbe.Tick(dt);   // fase-2/E0 (AER-T0): so age com debugging.enabled e um modo ligado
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
	//! PRG-04-T2: salva as preferencias, recarrega os textos se o idioma mudou e avisa os modulos.
	void ApplySettings(bool languageChanged = false)
	{
		m_Settings.Save();
		if (languageChanged)
			ARC_Loc.Init(m_Settings.language);
		m_Events.m_OnSettingsChanged.Invoke();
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
	//! Modulo global pelo id; null se desligado ou se cedeu ao CLD_RIS.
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
