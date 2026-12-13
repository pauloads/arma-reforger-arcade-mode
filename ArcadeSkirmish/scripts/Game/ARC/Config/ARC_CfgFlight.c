//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_CfgFlight.c
// Requisitos: AER-T6 (fase-2/E1), D-45, D-46, D-48
// Bloco "flight" do config.json. Os padroes estao nos inicializadores.
// Os campos marcados [E0] guardam as escolhas da prova tecnica de voo (fase-2/E0). Enquanto a prova nao
// for jogada, valem as opcoes preferidas dos documentos; a prova so troca o padrao (registro da E1).
//------------------------------------------------------------------------------------------------
class ARC_CfgPid
{
	float Kp;
	float Ki;
	float Kd;
	float iMax;

	//------------------------------------------------------------------------------------------------
	void ARC_CfgPid(float kp = 0, float ki = 0, float kd = 0, float imax = 0)
	{
		Kp = kp;
		Ki = ki;
		Kd = kd;
		iMax = imax;
	}

	//------------------------------------------------------------------------------------------------
	void Validate(string name)
	{
		Kp = ARC_CfgCheck.ClampF(Kp, 0, 100, name + ".Kp");
		Ki = ARC_CfgCheck.ClampF(Ki, 0, 100, name + ".Ki");
		Kd = ARC_CfgCheck.ClampF(Kd, 0, 100, name + ".Kd");
		iMax = ARC_CfgCheck.ClampF(iMax, 0, 1000, name + ".iMax");
	}
}

//------------------------------------------------------------------------------------------------
//! Ganhos das malhas (AER-T6). Unidades: angulos em graus, velocidades em m/s, saidas do manche em -1..1.
class ARC_CfgFlightPid
{
	ref ARC_CfgPid yaw = new ARC_CfgPid(0.04, 0.03, 0, 0.6);           // taxa de curva (graus/s) -> pedal
	ref ARC_CfgPid pitch = new ARC_CfgPid(0.06, 0.01, 0.025, 0.3);     // inclinacao (graus) -> ciclico frente/tras
	ref ARC_CfgPid roll = new ARC_CfgPid(0.05, 0.01, 0.02, 0.3);       // rolagem (graus) -> ciclico esq/dir
	ref ARC_CfgPid vspeed = new ARC_CfgPid(0.3, 0.25, 0, 1);           // velocidade vertical (m/s) -> coletivo
	ref ARC_CfgPid speed = new ARC_CfgPid(1.5, 0.15, 0, 8);            // velocidade frontal (m/s) -> inclinacao (graus)
	ref ARC_CfgPid lateral = new ARC_CfgPid(2.0, 0.15, 0, 6);          // velocidade lateral (m/s) -> rolagem (graus)
	ref ARC_CfgPid alt = new ARC_CfgPid(0.5, 0.02, 0, 3);              // altitude (m) -> velocidade vertical (m/s)
	ref ARC_CfgPid pos = new ARC_CfgPid(0.4, 0.04, 0, 3);              // posicao (m) -> velocidade horizontal (m/s)
	ref ARC_CfgPid orbitAlt = new ARC_CfgPid(0.3, 0.02, 0, 3);         // altura da orbita (m) -> velocidade vertical (m/s)

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		if (!yaw) yaw = new ARC_CfgPid(0.04, 0.03, 0, 0.6);
		if (!pitch) pitch = new ARC_CfgPid(0.06, 0.01, 0.025, 0.3);
		if (!roll) roll = new ARC_CfgPid(0.05, 0.01, 0.02, 0.3);
		if (!vspeed) vspeed = new ARC_CfgPid(0.3, 0.25, 0, 1);
		if (!speed) speed = new ARC_CfgPid(1.5, 0.15, 0, 8);
		if (!lateral) lateral = new ARC_CfgPid(2.0, 0.15, 0, 6);
		if (!alt) alt = new ARC_CfgPid(0.5, 0.02, 0, 3);
		if (!pos) pos = new ARC_CfgPid(0.4, 0.04, 0, 3);
		if (!orbitAlt) orbitAlt = new ARC_CfgPid(0.3, 0.02, 0, 3);
		yaw.Validate("flight.pid.yaw");
		pitch.Validate("flight.pid.pitch");
		roll.Validate("flight.pid.roll");
		vspeed.Validate("flight.pid.vspeed");
		speed.Validate("flight.pid.speed");
		lateral.Validate("flight.pid.lateral");
		alt.Validate("flight.pid.alt");
		pos.Validate("flight.pid.pos");
		orbitAlt.Validate("flight.pid.orbitAlt");
	}
}

//------------------------------------------------------------------------------------------------
//! Atuador de fisica direta (E0 P1/P2, AER-01-T4).
class ARC_CfgFlightPhysics
{
	float kLin = 1.5;          // mistura da velocidade por segundo (E0 usou 4; 1,5 da a sensacao de massa)
	float kAng = 2.0;          // ganho de atitude (rad/s por rad)
	float kPitchVis = 1.2;     // inclinacao visual por m/s2 de aceleracao frontal (graus)

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		kLin = ARC_CfgCheck.ClampF(kLin, 0.1, 20, "flight.physics.kLin");
		kAng = ARC_CfgCheck.ClampF(kAng, 0.1, 20, "flight.physics.kAng");
		kPitchVis = ARC_CfgCheck.ClampF(kPitchVis, 0, 10, "flight.physics.kPitchVis");
	}
}

//------------------------------------------------------------------------------------------------
class ARC_CfgFlight
{
	string scope = "SKIRMISH";             // SKIRMISH | ANYWHERE (QT-04, D-48)

	// [E0] escolhas da prova tecnica
	string actuator = "STICK";             // STICK (manche virtual, preferido) | PHYSICS (fisica direta, R-18)
	string writePoint = "HELI";            // HELI (OnPrepareControls do helicoptero) | CHAR (do personagem)
	string collectiveMode = "";            // "" = o do jogador; senao um valor de CollectiveMode (P2)
	bool lockPilotControls = false;        // LockPilotControls(true) com o atuador de fisica e piloto (P1b/P3)
	float rotorForceScale = 1;             // RotorSetForceScaleState com fisica (variante d = 2)
	string autopilotActuator = "PHYSICS";  // PHYSICS | AUTOHOVER (plano C1, QT-07)
	bool emptyAutohover = true;            // P6: o autohover segura a aeronave vazia
	bool cameraLock = true;                // P7: camera presa no mundo (QT-06); false = camera vanilla + reticula
	string seatSwitch = "DIRECT";          // P5: DIRECT (GetInVehicle) | OUT_IN (sair e entrar no mesmo quadro) | VANILLA
	bool touchHook = true;                 // P9: ProcessCollision com m_fDamageShare = 0

	float maxPitchDeg = 30;
	float maxRollDeg = 60;                 // usuario, 12/12: curva mais rapida (spec: 35)
	float minCruiseAglM = 15;
	float maxSpeedKmh = 200;
	float speedRateKmhPerSec = 25;
	float maxLateralMs = 8;
	float maxClimbMs = 8;
	float maxYawRateDegS = 45;
	float headingGain = 1.5;               // taxa pedida por grau de erro de rumo (1/s)
	float pathPitchGain = 1.0;
	float aimSensitivity = 1.0;
	// usuario, 12/12: A/D fazem curva no voo pela camera (giram a mira); o deslize lateral foi para Q/E (D-72)
	float keyTurnRateDegS = 40;
	float keyTurnLeadDeg = 30;             // quanto a mira das teclas pode andar a frente do nariz
	float lockLongPressSec = 0.5;
	float orbitRadiusM = 300;
	float orbitRadiusMinM = 150;
	float orbitRadiusMaxM = 800;
	float orbitRadiusStepM = 50;
	float orbitAglM = 150;
	float orbitAglMinM = 50;
	float orbitAglMaxM = 500;
	float orbitAglStepM = 25;
	float orbitSpeedKmh = 90;
	float orbitMarkRangeM = 2000;
	float criticalHealth = 0.5;
	float gpiAglM = 30;
	float finalAglM = 10;
	float finalMaxDescentMs = 2;
	float maxSlopeDeg = 12;
	float autoLandRadiusM = 100;
	float touchToleranceMs = 5;
	int landTracesPerTick = 24;
	float groundAglMaxM = 1.5;             // AGL maxima da aeronave parada no chao (motor ligado); a E0 mede a real
	float mouseTakeover = 2;               // movimento bruto do mouse que devolve o ciclico ao jogador (pouso sem camera)
	// esquadroes inimigos percebidos por aliados, no HUD do piloto (usuario, 12/12/2026)
	bool enemyIntel = true;
	float intelMaxAgeSec = 60;
	float intelUpdateSec = 3;
	float intelErrorM = 50;
	float intelMinDistM = 100;             // mais perto que isso, o marcador some (o erro engana)
	float intelContactM = 300;             // inimigo a ate isso de um esquadrao aliado conta como informado (0 = so percepcao)

	ref ARC_CfgFlightPid pid = new ARC_CfgFlightPid();
	ref ARC_CfgFlightPhysics physics = new ARC_CfgFlightPhysics();

	//------------------------------------------------------------------------------------------------
	protected string OneOf(string v, string a, string b, string c, string name)
	{
		if (v == a || v == b || (!c.IsEmpty() && v == c))
			return v;
		ARC_Log.Warn("CORE", string.Format("Config %1 invalid (%2); using %3", name, v, a));
		return a;
	}

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		scope = OneOf(scope, "SKIRMISH", "ANYWHERE", "", "flight.scope");
		actuator = OneOf(actuator, "STICK", "PHYSICS", "", "flight.actuator");
		writePoint = OneOf(writePoint, "HELI", "CHAR", "", "flight.writePoint");
		if (!collectiveMode.IsEmpty() && typename.StringToEnum(CollectiveMode, collectiveMode) < 0)
		{
			ARC_Log.Warn("CORE", "Config flight.collectiveMode invalid (" + collectiveMode + "); using the player's");
			collectiveMode = "";
		}
		rotorForceScale = ARC_CfgCheck.ClampF(rotorForceScale, 0.5, 3, "flight.rotorForceScale");
		autopilotActuator = OneOf(autopilotActuator, "PHYSICS", "AUTOHOVER", "", "flight.autopilotActuator");
		seatSwitch = OneOf(seatSwitch, "DIRECT", "OUT_IN", "VANILLA", "flight.seatSwitch");

		maxPitchDeg = ARC_CfgCheck.ClampF(maxPitchDeg, 10, 45, "flight.maxPitchDeg");
		maxRollDeg = ARC_CfgCheck.ClampF(maxRollDeg, 10, 60, "flight.maxRollDeg");
		minCruiseAglM = ARC_CfgCheck.ClampF(minCruiseAglM, 5, 50, "flight.minCruiseAglM");
		maxSpeedKmh = ARC_CfgCheck.ClampF(maxSpeedKmh, 50, 300, "flight.maxSpeedKmh");
		speedRateKmhPerSec = ARC_CfgCheck.ClampF(speedRateKmhPerSec, 5, 100, "flight.speedRateKmhPerSec");
		maxLateralMs = ARC_CfgCheck.ClampF(maxLateralMs, 2, 20, "flight.maxLateralMs");
		maxClimbMs = ARC_CfgCheck.ClampF(maxClimbMs, 2, 20, "flight.maxClimbMs");
		maxYawRateDegS = ARC_CfgCheck.ClampF(maxYawRateDegS, 10, 90, "flight.maxYawRateDegS");
		keyTurnRateDegS = ARC_CfgCheck.ClampF(keyTurnRateDegS, 5, 120, "flight.keyTurnRateDegS");
		keyTurnLeadDeg = ARC_CfgCheck.ClampF(keyTurnLeadDeg, 5, 90, "flight.keyTurnLeadDeg");
		headingGain = ARC_CfgCheck.ClampF(headingGain, 0.2, 10, "flight.headingGain");
		pathPitchGain = ARC_CfgCheck.ClampF(pathPitchGain, 0, 2, "flight.pathPitchGain");
		aimSensitivity = ARC_CfgCheck.ClampF(aimSensitivity, 0.1, 5, "flight.aimSensitivity");
		lockLongPressSec = ARC_CfgCheck.ClampF(lockLongPressSec, 0.2, 2, "flight.lockLongPressSec");
		orbitRadiusMinM = ARC_CfgCheck.ClampF(orbitRadiusMinM, 50, 2000, "flight.orbitRadiusMinM");
		orbitRadiusMaxM = ARC_CfgCheck.ClampF(orbitRadiusMaxM, orbitRadiusMinM, 3000, "flight.orbitRadiusMaxM");
		orbitRadiusM = ARC_CfgCheck.ClampF(orbitRadiusM, orbitRadiusMinM, orbitRadiusMaxM, "flight.orbitRadiusM");
		orbitRadiusStepM = ARC_CfgCheck.ClampF(orbitRadiusStepM, 5, 500, "flight.orbitRadiusStepM");
		orbitAglMinM = ARC_CfgCheck.ClampF(orbitAglMinM, 20, 1000, "flight.orbitAglMinM");
		orbitAglMaxM = ARC_CfgCheck.ClampF(orbitAglMaxM, orbitAglMinM, 2000, "flight.orbitAglMaxM");
		orbitAglM = ARC_CfgCheck.ClampF(orbitAglM, orbitAglMinM, orbitAglMaxM, "flight.orbitAglM");
		orbitAglStepM = ARC_CfgCheck.ClampF(orbitAglStepM, 5, 200, "flight.orbitAglStepM");
		orbitSpeedKmh = ARC_CfgCheck.ClampF(orbitSpeedKmh, 40, 200, "flight.orbitSpeedKmh");
		orbitMarkRangeM = ARC_CfgCheck.ClampF(orbitMarkRangeM, 300, 5000, "flight.orbitMarkRangeM");
		criticalHealth = ARC_CfgCheck.ClampF(criticalHealth, 0.1, 0.9, "flight.criticalHealth");
		gpiAglM = ARC_CfgCheck.ClampF(gpiAglM, 10, 60, "flight.gpiAglM");
		finalAglM = ARC_CfgCheck.ClampF(finalAglM, 5, 20, "flight.finalAglM");
		if (finalAglM >= gpiAglM)
			finalAglM = gpiAglM * 0.5;
		finalMaxDescentMs = ARC_CfgCheck.ClampF(finalMaxDescentMs, 0.5, 5, "flight.finalMaxDescentMs");
		maxSlopeDeg = ARC_CfgCheck.ClampF(maxSlopeDeg, 5, 25, "flight.maxSlopeDeg");
		autoLandRadiusM = ARC_CfgCheck.ClampF(autoLandRadiusM, 30, 300, "flight.autoLandRadiusM");
		touchToleranceMs = ARC_CfgCheck.ClampF(touchToleranceMs, 0, 10, "flight.touchToleranceMs");
		landTracesPerTick = ARC_CfgCheck.ClampI(landTracesPerTick, 4, 64, "flight.landTracesPerTick");
		groundAglMaxM = ARC_CfgCheck.ClampF(groundAglMaxM, 0.3, 4, "flight.groundAglMaxM");
		mouseTakeover = ARC_CfgCheck.ClampF(mouseTakeover, 0.1, 100, "flight.mouseTakeover");
		intelMaxAgeSec = ARC_CfgCheck.ClampF(intelMaxAgeSec, 5, 600, "flight.intelMaxAgeSec");
		intelUpdateSec = ARC_CfgCheck.ClampF(intelUpdateSec, 1, 30, "flight.intelUpdateSec");
		intelErrorM = ARC_CfgCheck.ClampF(intelErrorM, 0, 300, "flight.intelErrorM");
		intelMinDistM = ARC_CfgCheck.ClampF(intelMinDistM, 0, 1000, "flight.intelMinDistM");
		intelContactM = ARC_CfgCheck.ClampF(intelContactM, 0, 1500, "flight.intelContactM");
		if (!pid)
			pid = new ARC_CfgFlightPid();
		if (!physics)
			physics = new ARC_CfgFlightPhysics();
		pid.Validate();
		physics.Validate();
	}
}
