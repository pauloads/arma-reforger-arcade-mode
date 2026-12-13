//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Settings.c
// Requisitos: CORE-T4, CORE-T5, ESC-01, PRG-04
// Escolhas do jogador ($profile:ArcadeSkirmish/settings.json): ultima escaramuca, assistencias, idioma.
//------------------------------------------------------------------------------------------------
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

	//------------------------------------------------------------------------------------------------
	//! E5: copia campo a campo (lastSetup <- setup da sessao).
	void CopyFrom(notnull ARC_SkirmishSetup o)
	{
		centerMode = o.centerMode;
		centerX = o.centerX;
		centerZ = o.centerZ;
		radius = o.radius;
		playerFaction = o.playerFaction;
		enemyFaction = o.enemyFaction;
		intensity = o.intensity;
		difficulty = o.difficulty;
		gameMode = o.gameMode;
		timeMode = o.timeMode;
		timeHour = o.timeHour;
		weatherMode = o.weatherMode;
		weatherId = o.weatherId;
	}
}

//------------------------------------------------------------------------------------------------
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
	bool squadRoster = true;             // INF-06 (E10, D-56)
	bool autoZero = true;                // INF-07 (E10, D-57)
	bool enemyIntel = true;              // D-73: inimigos avistados pelos aliados no HUD
}

//------------------------------------------------------------------------------------------------
class ARC_Settings
{
	int version = 1;
	string language = "pt_br";           // pt_br | en
	ref ARC_SkirmishSetup lastSetup = new ARC_SkirmishSetup();
	ref ARC_Assists assists = new ARC_Assists();

	static const string PATH = "$profile:ArcadeSkirmish/settings.json";

	//------------------------------------------------------------------------------------------------
	//! language invalido -> "pt_br"; intensity 0..3; radius na faixa do config.
	void Validate()
	{
		if (!lastSetup)
			lastSetup = new ARC_SkirmishSetup();
		if (!assists)
			assists = new ARC_Assists();

		if (language != "pt_br" && language != "en")
		{
			ARC_Log.Warn("CORE", "Settings language = '" + language + "' invalid; set to pt_br");
			language = "pt_br";
		}
		lastSetup.intensity = ARC_CfgCheck.ClampI(lastSetup.intensity, 0, 3, "settings.lastSetup.intensity");

		// A faixa do raio vem do config; o runtime carrega o config antes das settings.
		float rMin = 300;
		float rMax = 3000;
		ARC_Runtime runtime = ARC_Runtime.Get();
		if (runtime && runtime.GetConfig())
		{
			rMin = runtime.GetConfig().area.radiusMin;
			rMax = runtime.GetConfig().area.radiusMax;
		}
		lastSetup.radius = ARC_CfgCheck.ClampF(lastSetup.radius, rMin, rMax, "settings.lastSetup.radius");
	}

	//------------------------------------------------------------------------------------------------
	//! Mesmo algoritmo de ARC_Config.LoadOrCreate (01-arquitetura.md 9.3).
	static ARC_Settings LoadOrCreate()
	{
		ARC_Settings s = new ARC_Settings();
		ARC_JsonFile.EnsureDir();
		if (FileIO.FileExists(PATH))
		{
			SCR_JsonLoadContext ctx = new SCR_JsonLoadContext();
			bool ok = ctx.LoadFromFile(PATH);
			if (ok)
				ok = ctx.ReadValue("", s);
			if (!ok)
			{
				ARC_JsonFile.BackupCorrupt(PATH);
				s = new ARC_Settings();
				ARC_Log.Error("CORE", "settings.json corrupt; defaults restored, backup saved");
				ARC_Notify.QueueStartupMessage("core.config_corrupt");
			}
		}
		s.Validate();
		s.Save();
		return s;
	}

	//------------------------------------------------------------------------------------------------
	void Save()
	{
		ARC_JsonFile.Save(PATH, this);
	}
}
