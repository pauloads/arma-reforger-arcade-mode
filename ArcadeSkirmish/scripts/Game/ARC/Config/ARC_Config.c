//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Config.c
// Requisitos: CORE-T4, CORE-T5, RNF-04, RNF-09
// Parametros de balanceamento e de sistema ($profile:ArcadeSkirmish/config.json).
// DTOs com membros publicos sem prefixo: o nome do membro vira a chave do JSON (01-arquitetura.md 9.2).
// Os inicializadores sao a fonte unica dos valores padrao. Fases futuras acrescentam, nunca renomeiam.
//------------------------------------------------------------------------------------------------
class ARC_CfgModules
{
	bool esc = true;
	bool trc = true;
	bool inf = true;
	bool prg = true;
	bool veh = true;           // EM: modulos globais herdados do CLD_RIS (D-44)
	bool shp = true;
	bool hud = true;
	bool zer = true;           // E10 (INF-07, D-57): zeragem automatica, global
	bool art = true;           // E11 (ART-01..04, D-60): apoio de morteiro, so na escaramuca
	bool aer = true;           // Fase 2 (AER-01..04, D-48): voo assistido, global
}

//------------------------------------------------------------------------------------------------
class ARC_CfgLog
{
	string level = "INFO";     // ERROR | WARN | INFO | DEBUG | VERBOSE (RNF-10)
	string core = "";          // vazio = usa "level"
	string esc = "";
	string trc = "";
	string inf = "";
	string prg = "";
	string veh = "";
	string shp = "";
	string hud = "";
	string leg = "";
	string aer = "";          // Fase 2 (AER-T6); DEBUG liga o log Tune e a medida de tempo

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		level = ARC_CfgCheck.ValidLogLevel(level, false, "logging.level");
		core = ARC_CfgCheck.ValidLogLevel(core, true, "logging.core");
		esc = ARC_CfgCheck.ValidLogLevel(esc, true, "logging.esc");
		trc = ARC_CfgCheck.ValidLogLevel(trc, true, "logging.trc");
		inf = ARC_CfgCheck.ValidLogLevel(inf, true, "logging.inf");
		prg = ARC_CfgCheck.ValidLogLevel(prg, true, "logging.prg");
		veh = ARC_CfgCheck.ValidLogLevel(veh, true, "logging.veh");
		shp = ARC_CfgCheck.ValidLogLevel(shp, true, "logging.shp");
		hud = ARC_CfgCheck.ValidLogLevel(hud, true, "logging.hud");
		leg = ARC_CfgCheck.ValidLogLevel(leg, true, "logging.leg");
		aer = ARC_CfgCheck.ValidLogLevel(aer, true, "logging.aer");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgDebug
{
	bool enabled = false;      // liga ARC_DebugContext (F3/F4/F5/Delete)
	bool autoStart = false;    // inicia a escaramuca sozinha 3 s apos o corpo de preparacao (testes E3/E4)
	float freezeAfterSec = 0;  // E9-T3: congela os modulos apos N s de escaramuca (medicao de FPS); 0 = desligado

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		freezeAfterSec = ARC_CfgCheck.NonNeg(freezeAfterSec, "debugging.freezeAfterSec");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgUi
{
	float notifyDurationSec = 4;
	int notifyMaxLines = 4;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		notifyDurationSec = ARC_CfgCheck.NonNeg(notifyDurationSec, "ui.notifyDurationSec");
		notifyMaxLines = ARC_CfgCheck.NonNegI(notifyMaxLines, "ui.notifyMaxLines");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgPossession
{
	string method = "REQUEST_SPAWN";   // REQUEST_SPAWN | SET_POSSESSED | SET_CONTROLLED (ver CORE-T10)
	float timeoutSec = 3;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		if (method != "REQUEST_SPAWN" && method != "SET_POSSESSED" && method != "SET_CONTROLLED")
		{
			ARC_Log.Warn("CORE", "Config possession.method = '" + method + "' invalid; set to REQUEST_SPAWN");
			method = "REQUEST_SPAWN";
		}
		timeoutSec = ARC_CfgCheck.NonNeg(timeoutSec, "possession.timeoutSec");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgArea
{
	float radiusDefault = 800;   // ESC-01
	float radiusMin = 300;
	float radiusMax = 3000;
	float sectorSize = 250;      // FRT-01: 150-300 (D-05)
	float lineOffsetMaxFrac = 0.1; // a linha divisoria passa a ate 10% do raio do centro (FRT-01)

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		radiusMin = ARC_CfgCheck.ClampF(radiusMin, 300, 3000, "area.radiusMin");
		radiusMax = ARC_CfgCheck.ClampF(radiusMax, radiusMin, 3000, "area.radiusMax");
		radiusDefault = ARC_CfgCheck.ClampF(radiusDefault, radiusMin, radiusMax, "area.radiusDefault");
		sectorSize = ARC_CfgCheck.ClampF(sectorSize, 150, 300, "area.sectorSize");
		lineOffsetMaxFrac = ARC_CfgCheck.NonNeg(lineOffsetMaxFrac, "area.lineOffsetMaxFrac");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgIntensityLevel
{
	int maxSoldiers;             // teto rigido, as duas faccoes (ESC-03)
	int squadSizeMin;
	int squadSizeMax;
	float waveIntervalSec;
	float motorizedChance;       // 0..1

	//------------------------------------------------------------------------------------------------
	void ARC_CfgIntensityLevel(int maxS = 50, int sMin = 4, int sMax = 8, float wave = 60, float moto = 0.2)
	{
		maxSoldiers = maxS;
		squadSizeMin = sMin;
		squadSizeMax = sMax;
		waveIntervalSec = wave;
		motorizedChance = moto;
	}

	//------------------------------------------------------------------------------------------------
	//! 'reserveSquads' = director.reinforcementReserveSquads, ja validado.
	void Validate(string name, int reserveSquads)
	{
		maxSoldiers = ARC_CfgCheck.ClampI(maxSoldiers, 10, 150, name + ".maxSoldiers");
		squadSizeMin = ARC_CfgCheck.ClampI(squadSizeMin, 2, 12, name + ".squadSizeMin");
		squadSizeMax = ARC_CfgCheck.ClampI(squadSizeMax, squadSizeMin, 12, name + ".squadSizeMax");
		waveIntervalSec = ARC_CfgCheck.ClampF(waveIntervalSec, 10, 600, name + ".waveIntervalSec");
		motorizedChance = ARC_CfgCheck.ClampF(motorizedChance, 0, 1, name + ".motorizedChance");

		// Coerencia (D-34, S-12): cabe um esquadrao maximo, a reserva de reforco e o jogador.
		int minCap = squadSizeMax + squadSizeMin * reserveSquads + 1;
		if (maxSoldiers < minCap)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1.maxSoldiers = %2 below coherence minimum %3; raised", name, maxSoldiers, minCap));
			maxSoldiers = minCap;
		}
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgIntensity
{
	ref ARC_CfgIntensityLevel low = new ARC_CfgIntensityLevel(30, 4, 6, 90, 0.1);
	ref ARC_CfgIntensityLevel medium = new ARC_CfgIntensityLevel(50, 4, 8, 60, 0.2);
	ref ARC_CfgIntensityLevel high = new ARC_CfgIntensityLevel(70, 6, 8, 45, 0.3);
	ref ARC_CfgIntensityLevel extreme = new ARC_CfgIntensityLevel(90, 6, 10, 30, 0.4);

	//------------------------------------------------------------------------------------------------
	void Validate(int reserveSquads)
	{
		if (!low)
			low = new ARC_CfgIntensityLevel(30, 4, 6, 90, 0.1);
		if (!medium)
			medium = new ARC_CfgIntensityLevel(50, 4, 8, 60, 0.2);
		if (!high)
			high = new ARC_CfgIntensityLevel(70, 6, 8, 45, 0.3);
		if (!extreme)
			extreme = new ARC_CfgIntensityLevel(90, 6, 10, 30, 0.4);
		low.Validate("intensity.low", reserveSquads);
		medium.Validate("intensity.medium", reserveSquads);
		high.Validate("intensity.high", reserveSquads);
		extreme.Validate("intensity.extreme", reserveSquads);
	}
}

//------------------------------------------------------------------------------------------------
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

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		spawnMinDistance = ARC_CfgCheck.NonNeg(spawnMinDistance, "director.spawnMinDistance");
		spawnExtraBeyondRadius = ARC_CfgCheck.NonNeg(spawnExtraBeyondRadius, "director.spawnExtraBeyondRadius");
		maxImbalance = ARC_CfgCheck.ClampF(maxImbalance, 0, 1, "director.maxImbalance");
		losingWaveFactor = ARC_CfgCheck.NonNeg(losingWaveFactor, "director.losingWaveFactor");
		initialFillFraction = ARC_CfgCheck.ClampF(initialFillFraction, 0, 1, "director.initialFillFraction");
		spawnEnemyClearRadius = ARC_CfgCheck.NonNeg(spawnEnemyClearRadius, "director.spawnEnemyClearRadius");
		playerBudgetWeight = ARC_CfgCheck.NonNegI(playerBudgetWeight, "director.playerBudgetWeight");
		aiLimitMargin = ARC_CfgCheck.NonNegI(aiLimitMargin, "director.aiLimitMargin");
		reinforcementReserveSquads = ARC_CfgCheck.ClampI(reinforcementReserveSquads, 0, 2, "director.reinforcementReserveSquads");
	}
}

//------------------------------------------------------------------------------------------------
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

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		focusRadius = ARC_CfgCheck.NonNeg(focusRadius, "orders.focusRadius");
		focusFraction = ARC_CfgCheck.ClampF(focusFraction, 0, 1, "orders.focusFraction");
		weightAttack = ARC_CfgCheck.NonNeg(weightAttack, "orders.weightAttack");
		weightReinforce = ARC_CfgCheck.NonNeg(weightReinforce, "orders.weightReinforce");
		weightDefend = ARC_CfgCheck.NonNeg(weightDefend, "orders.weightDefend");
		weightPatrol = ARC_CfgCheck.NonNeg(weightPatrol, "orders.weightPatrol");
		threatRadius = ARC_CfgCheck.NonNeg(threatRadius, "orders.threatRadius");
		attackCompletionRadius = ARC_CfgCheck.NonNeg(attackCompletionRadius, "orders.attackCompletionRadius");
		defendRadius = ARC_CfgCheck.NonNeg(defendRadius, "orders.defendRadius");
		orderTimeoutSec = ARC_CfgCheck.NonNeg(orderTimeoutSec, "orders.orderTimeoutSec");
		stuckCheckSec = ARC_CfgCheck.NonNeg(stuckCheckSec, "orders.stuckCheckSec");
		stuckMinMove = ARC_CfgCheck.NonNeg(stuckMinMove, "orders.stuckMinMove");
		motorizedDismountDistance = ARC_CfgCheck.NonNeg(motorizedDismountDistance, "orders.motorizedDismountDistance");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgContact
{
	float noContactTimeoutSec = 60;      // ESC-05
	float contactRadius = 400;           // ESC-05
	float divertSearchRadius = 550;          // infantaria a ~1,5 m/s chega a 400 m em ~90 s (D-27)
	float divertSearchRadiusMotorized = 1500; // motorizado com veiculo funcional
	float directedSpawnMin = 300;
	float directedSpawnMax = 420;
	float cooldownSec = 90;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		noContactTimeoutSec = ARC_CfgCheck.NonNeg(noContactTimeoutSec, "contact.noContactTimeoutSec");
		contactRadius = ARC_CfgCheck.NonNeg(contactRadius, "contact.contactRadius");
		divertSearchRadius = ARC_CfgCheck.NonNeg(divertSearchRadius, "contact.divertSearchRadius");
		divertSearchRadiusMotorized = ARC_CfgCheck.NonNeg(divertSearchRadiusMotorized, "contact.divertSearchRadiusMotorized");
		directedSpawnMin = ARC_CfgCheck.NonNeg(directedSpawnMin, "contact.directedSpawnMin");
		directedSpawnMax = ARC_CfgCheck.NonNeg(directedSpawnMax, "contact.directedSpawnMax");
		cooldownSec = ARC_CfgCheck.NonNeg(cooldownSec, "contact.cooldownSec");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgCleanup
{
	float bodyLifetimeSec = 180;         // ESC-03
	int bodyLimit = 40;                  // ESC-03
	float wreckLifetimeSec = 180;
	float minDistanceFromPlayer = 50;
	float intervalSec = 5;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		bodyLifetimeSec = ARC_CfgCheck.NonNeg(bodyLifetimeSec, "cleanup.bodyLifetimeSec");
		bodyLimit = ARC_CfgCheck.NonNegI(bodyLimit, "cleanup.bodyLimit");
		wreckLifetimeSec = ARC_CfgCheck.NonNeg(wreckLifetimeSec, "cleanup.wreckLifetimeSec");
		minDistanceFromPlayer = ARC_CfgCheck.NonNeg(minDistanceFromPlayer, "cleanup.minDistanceFromPlayer");
		intervalSec = ARC_CfgCheck.NonNeg(intervalSec, "cleanup.intervalSec");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgSwap
{
	float openDelaySec = 1.5;
	float minEnemyDistance = 30;         // TRC-03
	float noAlliesWaitSec = 10;          // TRC-05
	bool alwaysLeadOnTakeover = true;    // INF-03
	float transitionTargetSec = 2;       // TRC-01
	float reinforceRetrySec = 2;         // TRC-05: nova tentativa quando nao ha vaga no teto (D-34)

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		openDelaySec = ARC_CfgCheck.NonNeg(openDelaySec, "swap.openDelaySec");
		minEnemyDistance = ARC_CfgCheck.NonNeg(minEnemyDistance, "swap.minEnemyDistance");
		noAlliesWaitSec = ARC_CfgCheck.NonNeg(noAlliesWaitSec, "swap.noAlliesWaitSec");
		transitionTargetSec = ARC_CfgCheck.NonNeg(transitionTargetSec, "swap.transitionTargetSec");
		reinforceRetrySec = ARC_CfgCheck.ClampF(reinforceRetrySec, 1, 10, "swap.reinforceRetrySec");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgCommand
{
	float maxRange = 800;                // INF-03
	float suppressDurationSec = 15;      // INF-03
	float followCompletionRadius = 15;
	float holdRadius = 25;
	float attackRadius = 40;
	float regroupRadius = 10;
	bool playerOutsideAIGroup = true;    // INF-03-T6, plano B do R-11, padrao desde o teste da Fase 1 (D-52)
	float vehicleTargetRange = 300;      // E10 INF-03-T11: entrar no veiculo mirado
	float healTimeoutSec = 60;           // E10 INF-03-T10
	float unflipTimeoutSec = 60;         // E10 INF-03-T11

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		maxRange = ARC_CfgCheck.NonNeg(maxRange, "command.maxRange");
		suppressDurationSec = ARC_CfgCheck.NonNeg(suppressDurationSec, "command.suppressDurationSec");
		followCompletionRadius = ARC_CfgCheck.NonNeg(followCompletionRadius, "command.followCompletionRadius");
		holdRadius = ARC_CfgCheck.NonNeg(holdRadius, "command.holdRadius");
		attackRadius = ARC_CfgCheck.NonNeg(attackRadius, "command.attackRadius");
		regroupRadius = ARC_CfgCheck.NonNeg(regroupRadius, "command.regroupRadius");
		vehicleTargetRange = ARC_CfgCheck.NonNeg(vehicleTargetRange, "command.vehicleTargetRange");
		healTimeoutSec = ARC_CfgCheck.NonNeg(healTimeoutSec, "command.healTimeoutSec");
		unflipTimeoutSec = ARC_CfgCheck.NonNeg(unflipTimeoutSec, "command.unflipTimeoutSec");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgPerformance
{
	int maxTracesPerTick = 40;
	int squadsPerTick = 4;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		maxTracesPerTick = ARC_CfgCheck.NonNegI(maxTracesPerTick, "performance.maxTracesPerTick");
		squadsPerTick = ARC_CfgCheck.NonNegI(squadsPerTick, "performance.squadsPerTick");
	}
}

//------------------------------------------------------------------------------------------------
//! EM (LEG-T4): direcao pelo posto de artilheiro. CLD_RIS_Drive.c:8
class ARC_CfgDrive
{
	bool invertSteering = false;
	// Esteira emulada sem motorista (RHS_Tank, 09/12/2026). Padroes do RHS_Tank: rad/s, km/h, 1/s
	float skidNeutralTurnRate = 0.6;
	float skidMovingTurnRate = 0.3;
	float skidFullSpeedKmh = 30;
	float skidResponse = 6;
	float skidLateralFriction = 0.3;

	void Validate()
	{
		skidNeutralTurnRate = ARC_CfgCheck.ClampF(skidNeutralTurnRate, 0, 3, "drive.skidNeutralTurnRate");
		skidMovingTurnRate = ARC_CfgCheck.ClampF(skidMovingTurnRate, 0, 3, "drive.skidMovingTurnRate");
		skidFullSpeedKmh = ARC_CfgCheck.ClampF(skidFullSpeedKmh, 1, 200, "drive.skidFullSpeedKmh");
		skidResponse = ARC_CfgCheck.ClampF(skidResponse, 0.5, 50, "drive.skidResponse");
		skidLateralFriction = ARC_CfgCheck.ClampF(skidLateralFriction, 0.05, 1, "drive.skidLateralFriction");
	}
}

//------------------------------------------------------------------------------------------------
//! EM (LEG-T4): mira da torre e reticula. CLD_RIS_TurretAim.c:13-22, CLD_RIS.c:94-97
class ARC_CfgTurret
{
	float sensitivity = 1.0;
	float traverseTracked = 25;
	float traverseWheeled = 40;
	float elevationSpeed = 15;
	float maxLead = 45;
	float lookPitchLimit = 60;
	float camSlowFactor = 0.3;
	float camMaxYaw = 170;
	bool showCrosshair = true;
	string crossText = "+";
	int crossSize = 30;
	int crossColor = 0xFFFFFFFF;   // ARGB; aparece como -1 no JSON
	float fineAimFactor = 0.3;     // E10 LEG-T9 (D-54): mira fina com Shift+Ctrl; 1.0 = port
	// R na torre (09/12/2026, pedido do usuario): "OFF"; "FALLBACK" (padrao: so age quando a recarga do jogo
	// nao tem como agir, ex.: torre sem compartimento de municao proprio, como o Kurganets-25 do RHS);
	// "ALWAYS" (comportamento do port: age sempre, conflita com a recarga do jogo)
	string reloadMode = "FALLBACK";
	// Com reloadMode FALLBACK, na torre sem municao propria: completa o carregador sozinho quando ele zera
	// (com cartucho na camara), usando as caixas do veiculo. Evita a camara vazia, que trava o canhao.
	bool autoFeed = true;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		sensitivity = ARC_CfgCheck.NonNeg(sensitivity, "turret.sensitivity");
		traverseTracked = ARC_CfgCheck.NonNeg(traverseTracked, "turret.traverseTracked");
		traverseWheeled = ARC_CfgCheck.NonNeg(traverseWheeled, "turret.traverseWheeled");
		elevationSpeed = ARC_CfgCheck.NonNeg(elevationSpeed, "turret.elevationSpeed");
		maxLead = ARC_CfgCheck.NonNeg(maxLead, "turret.maxLead");
		lookPitchLimit = ARC_CfgCheck.NonNeg(lookPitchLimit, "turret.lookPitchLimit");
		camSlowFactor = ARC_CfgCheck.ClampF(camSlowFactor, 0, 1, "turret.camSlowFactor");
		camMaxYaw = ARC_CfgCheck.NonNeg(camMaxYaw, "turret.camMaxYaw");
		crossSize = ARC_CfgCheck.NonNegI(crossSize, "turret.crossSize");
		fineAimFactor = ARC_CfgCheck.ClampF(fineAimFactor, 0.05, 1, "turret.fineAimFactor");
		if (reloadMode != "OFF" && reloadMode != "FALLBACK" && reloadMode != "ALWAYS")
		{
			ARC_Log.Warn("CORE", "Config turret.reloadMode invalid (" + reloadMode + "); using FALLBACK");
			reloadMode = "FALLBACK";
		}
	}
}

//------------------------------------------------------------------------------------------------
//! E10 (INF-07, D-57): zeragem automatica da mira.
class ARC_CfgZero
{
	string scope = "ANYWHERE";     // "ANYWHERE" (qualquer cenario) ou "SKIRMISH" (so com o ARC_Core em andamento)
	float maxRange = 1500;
	float minRange = 5;
	int settleFrames = 1;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		if (scope != "ANYWHERE" && scope != "SKIRMISH")
		{
			ARC_Log.Warn("CORE", "Config zero.scope invalid (" + scope + "); using ANYWHERE");
			scope = "ANYWHERE";
		}
		maxRange = ARC_CfgCheck.NonNeg(maxRange, "zero.maxRange");
		minRange = ARC_CfgCheck.NonNeg(minRange, "zero.minRange");
		settleFrames = ARC_CfgCheck.ClampI(settleFrames, 1, 10, "zero.settleFrames");
	}
}

//------------------------------------------------------------------------------------------------
//! E11 (ART-01..04, D-66 a D-69): apoio de morteiro.
class ARC_CfgArt
{
	int crewSize = 2;                  // ART-01; reserva no teto = crewSize * 2 (D-67)
	int stock = 24;                    // ART-03
	float respawnStockFactor = 0.5;    // ART-03 (12 granadas)
	float respawnSec = 180;            // ART-03
	int shotsPerMission = 6;           // ART-02
	float minRange = 150;              // ART-02; prova S5 confirma
	float maxRange = 2500;             // ART-02; prova S5 ajusta
	float aimMaxRange = 800;           // ART-02, pedido pela roda
	float dangerClose = 100;           // ART-02
	float confirmWindowSec = 5;        // QT-16
	float areaRadius = 50;             // ART-02-T6
	float missionTimeoutSec = 120;     // ART-02-T3
	float impactGraceSec = 40;         // ART-02-T3: teto de espera dos impactos apos o ultimo tiro (voo ~17 s a 700 m)
	float splashWarnSec = 5;           // ART-02-T3
	float creditWindowSec = 30;        // D-69
	float rewardFactor = 0.5;          // D-66, D-69
	float minFrontDistance = 250;      // ART-01-T3
	float maxFrontDistance = 900;      // ART-01-T3
	float boxOffset = 3;               // ART-01-T4; prova S5 confirma
	string fireMode = "REAL";          // REAL | SIMULATED (plano B da S5)
	float simulatedSpread = 35;
	float simulatedInterval = 4;
	bool enemyInitiative = false;      // ART-04 (D-68)
	float enemyCooldownSec = 240;
	float enemyTargetMaxAgeSec = 60;
	int enemyShotsPerMission = 4;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		crewSize = ARC_CfgCheck.ClampI(crewSize, 1, 4, "art.crewSize");
		stock = ARC_CfgCheck.ClampI(stock, 0, 500, "art.stock");
		respawnStockFactor = ARC_CfgCheck.ClampF(respawnStockFactor, 0, 1, "art.respawnStockFactor");
		respawnSec = ARC_CfgCheck.NonNeg(respawnSec, "art.respawnSec");
		shotsPerMission = ARC_CfgCheck.ClampI(shotsPerMission, 1, 50, "art.shotsPerMission");
		minRange = ARC_CfgCheck.NonNeg(minRange, "art.minRange");
		maxRange = ARC_CfgCheck.NonNeg(maxRange, "art.maxRange");
		if (minRange >= maxRange)
		{
			ARC_Log.Warn("CORE", "Config art.minRange >= art.maxRange; using 150 / 2500");
			minRange = 150;
			maxRange = 2500;
		}
		aimMaxRange = ARC_CfgCheck.NonNeg(aimMaxRange, "art.aimMaxRange");
		dangerClose = ARC_CfgCheck.NonNeg(dangerClose, "art.dangerClose");
		confirmWindowSec = ARC_CfgCheck.NonNeg(confirmWindowSec, "art.confirmWindowSec");
		areaRadius = ARC_CfgCheck.NonNeg(areaRadius, "art.areaRadius");
		missionTimeoutSec = ARC_CfgCheck.ClampF(missionTimeoutSec, 10, 600, "art.missionTimeoutSec");
		impactGraceSec = ARC_CfgCheck.NonNeg(impactGraceSec, "art.impactGraceSec");
		splashWarnSec = ARC_CfgCheck.NonNeg(splashWarnSec, "art.splashWarnSec");
		creditWindowSec = ARC_CfgCheck.NonNeg(creditWindowSec, "art.creditWindowSec");
		rewardFactor = ARC_CfgCheck.ClampF(rewardFactor, 0, 1, "art.rewardFactor");
		minFrontDistance = ARC_CfgCheck.NonNeg(minFrontDistance, "art.minFrontDistance");
		maxFrontDistance = ARC_CfgCheck.NonNeg(maxFrontDistance, "art.maxFrontDistance");
		boxOffset = ARC_CfgCheck.ClampF(boxOffset, 1, 20, "art.boxOffset");
		if (fireMode != "REAL" && fireMode != "SIMULATED")
		{
			ARC_Log.Warn("CORE", "Config art.fireMode invalid (" + fireMode + "); using REAL");
			fireMode = "REAL";
		}
		simulatedSpread = ARC_CfgCheck.NonNeg(simulatedSpread, "art.simulatedSpread");
		simulatedInterval = ARC_CfgCheck.ClampF(simulatedInterval, 0.5, 30, "art.simulatedInterval");
		enemyCooldownSec = ARC_CfgCheck.ClampF(enemyCooldownSec, 30, 3600, "art.enemyCooldownSec");
		enemyTargetMaxAgeSec = ARC_CfgCheck.NonNeg(enemyTargetMaxAgeSec, "art.enemyTargetMaxAgeSec");
		enemyShotsPerMission = ARC_CfgCheck.ClampI(enemyShotsPerMission, 1, 50, "art.enemyShotsPerMission");
	}
}

//------------------------------------------------------------------------------------------------
//! EM (LEG-T5, D-44): loja so de veiculos, sem pontos. CLD_RIS.c:99
class ARC_CfgShop
{
	int listRows = 14;

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		listRows = ARC_CfgCheck.ClampI(listRows, 1, 40, "shop.listRows");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_Config
{
	int version = 1;
	ref ARC_CfgModules modules = new ARC_CfgModules();
	ref ARC_CfgLog logging = new ARC_CfgLog();
	ref ARC_CfgDebug debugging = new ARC_CfgDebug();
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
	ref ARC_CfgDrive drive = new ARC_CfgDrive();
	ref ARC_CfgTurret turret = new ARC_CfgTurret();
	ref ARC_CfgShop shop = new ARC_CfgShop();
	ref ARC_CfgZero zero = new ARC_CfgZero();
	ref ARC_CfgArt art = new ARC_CfgArt();     // E11
	ref ARC_CfgFlight flight = new ARC_CfgFlight();   // Fase 2 (AER-T6)

	static const string PATH = "$profile:ArcadeSkirmish/config.json";

	//------------------------------------------------------------------------------------------------
	//! Retorna o nivel de intensidade pelo indice 0..3 (Baixa, Media, Alta, Extrema). Fora da faixa: Media.
	ARC_CfgIntensityLevel GetIntensity(int index)
	{
		if (index == 0)
			return intensity.low;
		if (index == 2)
			return intensity.high;
		if (index == 3)
			return intensity.extreme;
		return intensity.medium;
	}

	//------------------------------------------------------------------------------------------------
	//! Limita cada campo a sua faixa e registra ARC_Log.Warn ao corrigir.
	void Validate()
	{
		// Um bloco ausente ou "null" no JSON volta ao padrao.
		if (!modules)
			modules = new ARC_CfgModules();
		if (!logging)
			logging = new ARC_CfgLog();
		if (!debugging)
			debugging = new ARC_CfgDebug();
		if (!ui)
			ui = new ARC_CfgUi();
		if (!possession)
			possession = new ARC_CfgPossession();
		if (!area)
			area = new ARC_CfgArea();
		if (!intensity)
			intensity = new ARC_CfgIntensity();
		if (!director)
			director = new ARC_CfgDirector();
		if (!orders)
			orders = new ARC_CfgOrders();
		if (!contact)
			contact = new ARC_CfgContact();
		if (!cleanup)
			cleanup = new ARC_CfgCleanup();
		if (!swap)
			swap = new ARC_CfgSwap();
		if (!command)
			command = new ARC_CfgCommand();
		if (!performance)
			performance = new ARC_CfgPerformance();
		if (!drive)
			drive = new ARC_CfgDrive();
		if (!turret)
			turret = new ARC_CfgTurret();
		if (!zero)
			zero = new ARC_CfgZero();
		if (!shop)
			shop = new ARC_CfgShop();
		if (!art)
			art = new ARC_CfgArt();
		if (!flight)
			flight = new ARC_CfgFlight();

		logging.Validate();
		debugging.Validate();
		ui.Validate();
		possession.Validate();
		area.Validate();
		director.Validate();
		intensity.Validate(director.reinforcementReserveSquads);   // depende do diretor ja validado
		orders.Validate();
		contact.Validate();
		cleanup.Validate();
		swap.Validate();
		command.Validate();
		performance.Validate();
		drive.Validate();
		turret.Validate();
		shop.Validate();
		zero.Validate();
		art.Validate();
		flight.Validate();
	}

	//------------------------------------------------------------------------------------------------
	//! Carga robusta (01-arquitetura.md 9.3). ARC_Log ainda usa o nivel padrao INFO neste ponto.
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
				ARC_Notify.QueueStartupMessage("core.config_corrupt");
			}
		}
		else
		{
			ARC_Log.Info("CORE", "config.json not found; creating with defaults");
		}
		cfg.Validate();
		ARC_JsonFile.Save(PATH, cfg);   // regrava, para incluir campos novos
		return cfg;
	}
}
