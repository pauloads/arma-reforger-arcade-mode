//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FlightGuidance.c
// Requisitos: AER-01-T2/T3 (E2), AER-02-T2/T3 (E3), AER-04-T2/T4/T5 (E4), AER-03-T2/T5 (E5)
// Guia: transforma a intencao e o modo em um ARC_HeliTarget. Uma camada de "trava" (ALT/HOVER) e uma
// de "especial" (pouso, pouso automatico, orbita, reto e nivelado). A base e o voo pela camera (MANUAL),
// que so existe com a assistencia flightCamera ligada; sem ela, so os eixos da trava sao assumidos.
//------------------------------------------------------------------------------------------------
enum ARC_EFlightMode
{
	NONE,         // nada assumido: voo vanilla
	MANUAL,       // voo pela camera (AER-01)
	ALT_LOCK,     // AER-02
	HOVER_LOCK,   // AER-02
	LANDING,      // AER-04
	AUTOLAND,     // AER-04
	ORBIT,        // AER-03
	LEVEL,        // AER-03 (piloto automatico reto e nivelado)
	ATTACK        // D-72: clique no botao do meio liga/desliga, o nariz segue a mira (adianta parte do AER-16)
}

enum ARC_ELock
{
	NONE,
	ALT,
	HOVER
}

enum ARC_EAutoLandPhase
{
	SEARCH,
	APPROACH,
	DESCEND
}

//------------------------------------------------------------------------------------------------
class ARC_FlightGuidance
{
	// estado comum
	float m_fSpeedWanted;          // m/s, frente (>= 0)
	protected float m_fAltHold;    // ASL guardada do MANUAL
	protected bool m_bAltHeld;
	protected float m_fLevelYaw;   // rumo do LEVEL

	// travas (E3)
	ARC_ELock m_eLock;
	protected float m_fAltLock;
	protected vector m_vPosLock;

	// especiais
	ARC_EFlightMode m_eSpecial = ARC_EFlightMode.NONE;   // NONE, LANDING, AUTOLAND, ORBIT ou LEVEL

	// pouso (E4)
	protected bool m_bGrounded;         // tocou o chao: segura no chao ate Shift
	protected float m_fTouchTimer;
	protected float m_fMinCollectiveUntil;
	bool m_bTouchdownEvent;             // lido e limpo pelo modulo
	float m_fTouchdownVs;
	protected bool m_bLandingByCamera;
	protected float m_fGroundAgl = 0.3;   // AGL da aeronave parada no chao (calibrada ao assumir ou no toque)
	protected bool m_bLandBrake;          // sem a camera: freio do coletivo travado ate a descida voltar ao limite
	protected static const float DEFAULT_GROUND_AGL = 0.3;
	protected int m_iLastAxes;            // mascara do quadro anterior (o mod escrevia o ciclico?)

	// pouso automatico (E4)
	ARC_EAutoLandPhase m_eAutoPhase;
	vector m_vLandPoint;
	protected float m_fAutoAgl;

	// orbita (E5)
	vector m_vOrbitCenter;
	float m_fOrbitRadius;
	float m_fOrbitAgl;
	float m_fOrbitDir = 1;              // +1 horario visto de cima
	float m_fOrbitSpeed;                // m/s

	// avisos para o HUD
	bool m_bLowAlt;
	string m_sUnlockedMsg;              // "aer.unlocked" quando uma trava cai por movimento

	protected ref ARC_Pid m_AltPid = new ARC_Pid();
	protected ref ARC_Pid m_PosXPid = new ARC_Pid();
	protected ref ARC_Pid m_PosZPid = new ARC_Pid();
	protected ref ARC_Pid m_OrbitAltPid = new ARC_Pid();
	protected ref ARC_Pid m_AutoAltPid = new ARC_Pid();

	protected bool m_bAttackOn;   // modo ataque neste quadro (HUD)
	protected float m_fSinceAttack = 10;   // s desde o fim do ataque (o pouso pela camera espera ATTACK_LAND_GRACE)
	protected static const float ATTACK_LAND_GRACE = 1.5;
	protected static const float CRUISE_MS = 10;
	protected static const float FLOOR_MIN_MS = 5;
	protected static const float PITCH_DEADZONE = 3;
	protected static const float TOUCH_AGL = 0.5;
	protected float m_fGroundAglMax = 1.5;   // copia de flight.groundAglMaxM (atualizada a cada Step)

	//------------------------------------------------------------------------------------------------
	//! Ao assumir em voo: velocidade desejada = atual; altitude guardada = atual (sem tranco).
	void Engage(ARC_HeliTelemetry tm)
	{
		m_fSpeedWanted = Math.Max(0, tm.m_fFwdSpeed);
		m_fAltHold = tm.m_fAsl;
		m_bAltHeld = true;
		m_fLevelYaw = tm.m_fYaw;
		m_iLastAxes = 0;
		m_fCyclicIdle = 0;
		m_bLandBrake = false;
		m_bAttackOn = false;
		m_fSinceAttack = 10;
		// parada no chao: calibra a AGL de repouso (a origem fica acima dos esquis/rodas). Pairar parado perto do
		// chao (efeito solo) nao conta: exige motor desligado ou AGL muito baixa.
		m_fGroundAgl = DEFAULT_GROUND_AGL;
		m_bGrounded = IsStillOnGround(tm, m_fGroundAglMax);
		if (m_bGrounded)
			m_fGroundAgl = tm.m_fAgl;
		m_fTouchTimer = 0;
		ResetPids();
	}

	//------------------------------------------------------------------------------------------------
	void ResetPids()
	{
		m_AltPid.Reset();
		m_PosXPid.Reset();
		m_PosZPid.Reset();
		m_OrbitAltPid.Reset();
		m_AutoAltPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	//! Modo mostrado no HUD.
	ARC_EFlightMode GetMode(bool flightCamera)
	{
		if (m_eSpecial != ARC_EFlightMode.NONE)
			return m_eSpecial;
		if (m_bAttackOn && flightCamera)
			return ARC_EFlightMode.ATTACK;
		if (m_eLock == ARC_ELock.HOVER)
			return ARC_EFlightMode.HOVER_LOCK;
		if (m_eLock == ARC_ELock.ALT)
			return ARC_EFlightMode.ALT_LOCK;
		if (flightCamera)
			return ARC_EFlightMode.MANUAL;
		return ARC_EFlightMode.NONE;
	}

	//------------------------------------------------------------------------------------------------
	bool IsGrounded() { return m_bGrounded; }
	float GetAltLock() { return m_fAltLock; }   // ASL do alvo das travas

	//------------------------------------------------------------------------------------------------
	// Travas (E3)
	//------------------------------------------------------------------------------------------------
	void SetAltLock(ARC_HeliTelemetry tm)
	{
		m_bGrounded = false;
		m_eLock = ARC_ELock.ALT;
		m_fAltLock = tm.m_fAsl;
		m_AltPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	void SetHoverLock(ARC_HeliTelemetry tm)
	{
		m_bGrounded = false;
		m_eLock = ARC_ELock.HOVER;
		m_fAltLock = tm.m_fAsl;
		m_vPosLock = tm.m_vPos;
		m_fSpeedWanted = 0;
		m_AltPid.Reset();
		m_PosXPid.Reset();
		m_PosZPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	void ClearLock(ARC_HeliTelemetry tm)
	{
		m_eLock = ARC_ELock.NONE;
		m_fAltHold = tm.m_fAsl;
		m_bAltHeld = true;
		m_AltPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	// Especiais
	//------------------------------------------------------------------------------------------------
	void StartOrbit(vector center, float dir, ARC_CfgFlight cfg, ARC_HeliTelemetry tm)
	{
		m_bGrounded = false;
		m_eSpecial = ARC_EFlightMode.ORBIT;
		m_vOrbitCenter = center;
		m_fOrbitRadius = cfg.orbitRadiusM;
		m_fOrbitAgl = cfg.orbitAglM;
		m_fOrbitDir = dir;
		m_fOrbitSpeed = cfg.orbitSpeedKmh / 3.6;
		m_OrbitAltPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	//! Muda so o centro da orbita ativa (raio, altura e sentido ficam). Usuario, 13/12: da porta.
	void RecenterOrbit(vector center)
	{
		m_vOrbitCenter = center;
	}

	//------------------------------------------------------------------------------------------------
	void StartLevel(ARC_HeliTelemetry tm)
	{
		m_eSpecial = ARC_EFlightMode.LEVEL;
		m_fLevelYaw = tm.m_fYaw;
		m_fAltHold = tm.m_fAsl;
		m_bAltHeld = true;
		m_fSpeedWanted = Math.Max(0, tm.m_fFwdSpeed);
		m_AltPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	void StartAutoland(ARC_HeliTelemetry tm)
	{
		m_bGrounded = false;
		m_eSpecial = ARC_EFlightMode.AUTOLAND;
		m_eAutoPhase = ARC_EAutoLandPhase.SEARCH;
		// enquanto procura, paira no lugar
		m_vPosLock = tm.m_vPos;
		m_fAltLock = tm.m_fAsl;
		m_fAutoAgl = Math.Max(tm.m_fAgl, 30);
		m_PosXPid.Reset();
		m_PosZPid.Reset();
		m_AltPid.Reset();
		m_AutoAltPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	void SetLandPoint(vector p)
	{
		m_vLandPoint = p;
		m_eAutoPhase = ARC_EAutoLandPhase.APPROACH;
	}

	//------------------------------------------------------------------------------------------------
	void ClearSpecial()
	{
		m_eSpecial = ARC_EFlightMode.NONE;
	}

	//------------------------------------------------------------------------------------------------
	// Passo principal
	//------------------------------------------------------------------------------------------------
	//! 'autopilot' = jogador fora do assento do piloto (so ORBIT, HOVER e LEVEL valem).
	void Step(ARC_FlightIntent it, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, ARC_Assists assists, bool autopilot, float dt, ARC_HeliTarget t)
	{
		m_fGroundAglMax = cfg.groundAglMaxM;
		StepInner(it, tm, cfg, assists, autopilot, dt, t);
		m_iLastAxes = t.m_iAxes;   // em toda saida (a leitura do ciclico do jogador depende dela)
	}

	//------------------------------------------------------------------------------------------------
	protected void StepInner(ARC_FlightIntent it, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, ARC_Assists assists, bool autopilot, float dt, ARC_HeliTarget t)
	{
		t.Clear();
		m_bLowAlt = false;
		m_sUnlockedMsg = "";
		t.m_fMaxPitch = cfg.maxPitchDeg;
		t.m_fMaxRoll = cfg.maxRollDeg;
		t.m_fYaw = tm.m_fYaw;
		bool flightCamera = assists.flightCamera && !autopilot;
		// modo ataque (D-72): so no voo pela camera, fora do pouso e com o jogador no piloto
		bool attack = flightCamera && it.m_bAttack && !m_bGrounded && m_eSpecial == ARC_EFlightMode.NONE;
		m_bAttackOn = attack;
		if (attack || it.m_bAttack)
			m_fSinceAttack = 0;
		else
			m_fSinceAttack += dt;

		if (m_eSpecial == ARC_EFlightMode.ORBIT)
		{
			StepOrbit(it, tm, cfg, autopilot, dt, t);
			return;
		}
		if (m_eSpecial == ARC_EFlightMode.AUTOLAND)
		{
			StepAutoland(tm, cfg, dt, t);
			return;
		}
		if (autopilot)
		{
			if (m_bGrounded)
				return;   // pousou com o jogador fora do piloto: nada a segurar (o modulo solta a sessao)
			if (m_eLock == ARC_ELock.HOVER)
				StepHover(it, tm, cfg, false, true, dt, t);
			else
			{
				if (m_eSpecial != ARC_EFlightMode.LEVEL)
					StartLevel(tm);
				StepLevel(tm, cfg, dt, t);
			}
			return;
		}
		if (m_eSpecial == ARC_EFlightMode.LEVEL)
			m_eSpecial = ARC_EFlightMode.NONE;

		// --- piloto no assento ---
		// no chao depois de um toque: fica sentado ate Shift (ou W/S com a camera)
		if (m_bGrounded)
		{
			if (it.m_fClimbIn > 0.1 || tm.m_fAgl > m_fGroundAgl + 2)
			{
				m_bGrounded = false;
				m_fAltHold = tm.m_fAsl;
				m_bAltHeld = true;
				m_fSpeedWanted = 0;
			}
			else
			{
				if (!flightCamera && ARC_Util.Now() >= m_fMinCollectiveUntil)
					return;   // sem a camera, so o coletivo ao minimo por 1 s depois do toque; depois, voo vanilla
				// no chao o ciclico fica neutro: segurar a atitude ali (Mi-8 pousa de nariz alto) jogava o ciclico
				// todo para a frente (teste de 12/12) e a decolagem saia inclinada
				t.m_iAxes = ARC_EHeliAxis.COLLECTIVE;
				if (flightCamera)
					t.m_iAxes = ARC_EHeliAxis.COLLECTIVE | ARC_EHeliAxis.PEDAL;
				t.m_vHorizVel = vector.Zero;
				t.m_fVSpeed = -1;
				t.m_fMaxPitch = 3;
				t.m_fMaxRoll = 3;
				if (ARC_Util.Now() < m_fMinCollectiveUntil)
					t.m_fMinCollective = 0;
				m_fSpeedWanted = 0;
				t.m_fYawRate = 0;
				return;
			}
		}

		// --- horizontal e rumo ---
		bool axesCyclic = false;
		bool axesPedal = false;
		if (flightCamera)
		{
			HeadingTo(it.GuideYaw(), tm, cfg, t);
			if (attack)
			{
				// o nariz segue a mira; ao soltar, o voo segue na velocidade em que estiver
				t.m_bPitchHold = true;
				t.m_fPitchHold = it.GuidePitch();
				t.m_vHorizVel = tm.m_vFwdFlat * tm.m_fFwdSpeed + tm.m_vRightFlat * (it.m_fStrafeIn * cfg.maxLateralMs);
				m_fSpeedWanted = Math.Clamp(tm.m_fFwdSpeed, 0, cfg.maxSpeedKmh / 3.6);
				if (m_eLock == ARC_ELock.HOVER)
					m_eLock = ARC_ELock.ALT;   // a posicao nao fica com o nariz baixo; a altitude fica
			}
			else
			{
				UpdateSpeedWanted(it, cfg, dt);
				// A/D giram a mira (Read); o deslize lateral e Q/E (D-72)
				t.m_vHorizVel = tm.m_vFwdFlat * m_fSpeedWanted + tm.m_vRightFlat * (it.m_fStrafeIn * cfg.maxLateralMs);
			}
			axesCyclic = true;
			axesPedal = true;
		}

		if (m_eLock == ARC_ELock.HOVER)
		{
			// W/S/A/D soltam a posicao (fica a de altitude); com a camera, A/D so giram e o deslize e Q/E
			float sideIn = it.m_fLatIn;
			if (flightCamera)
				sideIn = it.m_fStrafeIn;
			if (Math.AbsFloat(it.m_fFwdIn) > 0.1 || Math.AbsFloat(sideIn) > 0.1)
			{
				m_eLock = ARC_ELock.ALT;
				m_fSpeedWanted = Math.Max(0, tm.m_fFwdSpeed);
				m_sUnlockedMsg = "aer.unlocked";
			}
			else
			{
				t.m_vHorizVel = PosHold(m_vPosLock, tm, cfg, dt);
				axesCyclic = true;
				m_fSpeedWanted = 0;
			}
		}

		// --- vertical ---
		bool axesColl = flightCamera;
		bool climbCmd = Math.AbsFloat(it.m_fClimbIn) > 0.1;
		if (climbCmd)
		{
			t.m_fVSpeed = it.m_fClimbIn * cfg.maxClimbMs;
			m_bAltHeld = false;
			if (m_eLock == ARC_ELock.ALT)
			{
				m_eLock = ARC_ELock.NONE;
				m_sUnlockedMsg = "aer.unlocked";
			}
			else if (m_eLock == ARC_ELock.HOVER)
			{
				// Shift/Ctrl soltam a altitude; a posicao continua ate W/S/A/D
				m_fAltLock = tm.m_fAsl;
			}
			if (m_eLock == ARC_ELock.HOVER)
				axesColl = true;
		}
		else if (m_eLock != ARC_ELock.NONE)
		{
			t.m_fVSpeed = AltHold(m_AltPid, m_fAltLock, tm.m_fAsl, cfg, dt);
			axesColl = true;
		}
		else if (flightCamera && !attack && tm.m_fHorizSpeed > CRUISE_MS && Math.AbsFloat(it.GuidePitch()) > PITCH_DEADZONE)
		{
			// a camera inclinada sobe/desce em cruzeiro
			float pitch = it.GuidePitch() - ARC_FlightMath.Sign(it.GuidePitch()) * PITCH_DEADZONE;
			t.m_fVSpeed = Math.Clamp(tm.m_fHorizSpeed * Math.Tan(pitch * Math.DEG2RAD) * cfg.pathPitchGain, -cfg.maxClimbMs, cfg.maxClimbMs);
			m_bAltHeld = false;
		}
		else if (flightCamera)
		{
			if (!m_bAltHeld)
			{
				m_fAltHold = tm.m_fAsl;
				m_bAltHeld = true;
				m_AltPid.Reset();
			}
			t.m_fVSpeed = AltHold(m_AltPid, m_fAltHold, tm.m_fAsl, cfg, dt);
		}
		if (climbCmd && m_eLock == ARC_ELock.NONE && !m_bAltHeld)
			m_fAltHold = tm.m_fAsl;

		// --- pouso assistido (E4) ---
		bool landing = UpdateLanding(it, tm, cfg, assists, flightCamera, dt);
		if (!landing)
			m_bLandBrake = false;
		if (landing)
		{
			float maxDescent = ApplyLanding(it, tm, cfg, flightCamera, t);
			if (!flightCamera)
			{
				// sem a camera, o coletivo e do jogador; o mod so freia quando a descida passa do limite
				if (tm.m_fVSpeed < -maxDescent - 0.2)
					m_bLandBrake = true;
				else if (tm.m_fVSpeed > -maxDescent + 0.3 || it.m_fClimbIn > 0.1)
					m_bLandBrake = false;
				if (m_bLandBrake || m_eLock != ARC_ELock.NONE)
				{
					axesColl = true;
					if (m_eLock == ARC_ELock.NONE)
						t.m_fVSpeed = -maxDescent;
				}
				// abaixo da final, o mod assume o ciclico se o jogador nao mexe nele (histerese de 0,3 s)
				if (tm.m_fAgl < cfg.finalAglM && m_fCyclicIdle >= 0.3)
					axesCyclic = true;
			}
		}
		else if (tm.m_fHorizSpeed > FLOOR_MIN_MS && (axesColl || flightCamera))
		{
			// piso de cruzeiro
			if (tm.m_fAgl < cfg.minCruiseAglM)
			{
				t.m_fVSpeed = Math.Max(t.m_fVSpeed, 1.0 * (cfg.minCruiseAglM - tm.m_fAgl));
				m_bLowAlt = true;
			}
		}
		// enquanto o mod escreve o ciclico, as acoes vanilla mostram o que ele escreveu: so as teclas do jogador contam
		// com a camera, A/D so giram (D-72): o lado do manche e Q/E
		float sideCyclic = it.m_fLatIn;
		if (flightCamera)
			sideCyclic = it.m_fStrafeIn;
		float playerCyclic = Math.Max(Math.AbsFloat(it.m_fFwdIn), Math.AbsFloat(sideCyclic));
		if (!(m_iLastAxes & ARC_EHeliAxis.CYCLIC))
			playerCyclic = Math.Max(playerCyclic, it.m_fPlayerCyclic);
		// sem a camera, o mouse vai ao ciclico vanilla: o movimento bruto (acao propria) devolve o ciclico ao jogador
		if (!flightCamera && it.m_fMouseMove > cfg.mouseTakeover)
			playerCyclic = 1;
		if (playerCyclic < 0.05)
			m_fCyclicIdle += dt;
		else
			m_fCyclicIdle = 0;

		if (axesCyclic)
			t.m_iAxes |= ARC_EHeliAxis.CYCLIC;
		if (axesPedal)
			t.m_iAxes |= ARC_EHeliAxis.PEDAL;
		if (axesColl)
			t.m_iAxes |= ARC_EHeliAxis.COLLECTIVE;
		// pairar travado sem a camera: o rumo fica com o jogador (pedal vanilla)
		if (m_eLock == ARC_ELock.HOVER && !flightCamera)
			t.m_fYawRate = 0;
	}

	protected float m_fCyclicIdle;

	//------------------------------------------------------------------------------------------------
	protected void UpdateSpeedWanted(ARC_FlightIntent it, ARC_CfgFlight cfg, float dt)
	{
		if (Math.AbsFloat(it.m_fFwdIn) > 0.1)
			m_fSpeedWanted += ARC_FlightMath.Sign(it.m_fFwdIn) * cfg.speedRateKmhPerSec / 3.6 * dt;
		m_fSpeedWanted = Math.Clamp(m_fSpeedWanted, 0, cfg.maxSpeedKmh / 3.6);
	}

	//------------------------------------------------------------------------------------------------
	protected void HeadingTo(float yaw, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, ARC_HeliTarget t)
	{
		t.m_fYaw = yaw;
		float err = ARC_FlightMath.Wrap180(yaw - tm.m_fYaw);
		t.m_fYawRate = Math.Clamp(cfg.headingGain * err, -cfg.maxYawRateDegS, cfg.maxYawRateDegS);
	}

	//------------------------------------------------------------------------------------------------
	protected float AltHold(ARC_Pid pid, float target, float meas, ARC_CfgFlight cfg, float dt)
	{
		pid.SetGains(cfg.pid.alt, cfg.maxClimbMs);
		return pid.Step(target, meas, dt);
	}

	//------------------------------------------------------------------------------------------------
	protected vector PosHold(vector lockPos, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, float dt)
	{
		m_PosXPid.SetGains(cfg.pid.pos, cfg.maxLateralMs);
		m_PosZPid.SetGains(cfg.pid.pos, cfg.maxLateralMs);
		float vx = m_PosXPid.Step(lockPos[0], tm.m_vPos[0], dt);
		float vz = m_PosZPid.Step(lockPos[2], tm.m_vPos[2], dt);
		return ARC_FlightMath.ClampLen(Vector(vx, 0, vz), cfg.maxLateralMs);
	}

	//------------------------------------------------------------------------------------------------
	// HOVER no piloto automatico (e reaproveitado no pouso automatico)
	//------------------------------------------------------------------------------------------------
	protected void StepHover(ARC_FlightIntent it, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, bool flightCamera, bool autopilot, float dt, ARC_HeliTarget t)
	{
		t.m_vHorizVel = PosHold(m_vPosLock, tm, cfg, dt);
		t.m_fVSpeed = AltHold(m_AltPid, m_fAltLock, tm.m_fAsl, cfg, dt);
		t.m_fYawRate = 0;
		t.m_iAxes = ARC_EHeliAxis.ALL;
	}

	//------------------------------------------------------------------------------------------------
	protected void StepLevel(ARC_HeliTelemetry tm, ARC_CfgFlight cfg, float dt, ARC_HeliTarget t)
	{
		HeadingTo(m_fLevelYaw, tm, cfg, t);
		t.m_vHorizVel = ARC_FlightMath.HeadingDir(m_fLevelYaw) * m_fSpeedWanted;
		float floorAsl = tm.m_fAsl - tm.m_fAgl + cfg.minCruiseAglM;
		if (m_fAltHold < floorAsl)
			m_fAltHold = floorAsl;
		t.m_fVSpeed = AltHold(m_AltPid, m_fAltHold, tm.m_fAsl, cfg, dt);
		t.m_iAxes = ARC_EHeliAxis.ALL;
	}

	//------------------------------------------------------------------------------------------------
	// ORBIT (E5, AER-03-T2)
	//------------------------------------------------------------------------------------------------
	protected void StepOrbit(ARC_FlightIntent it, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, bool autopilot, float dt, ARC_HeliTarget t)
	{
		// no piloto: W/S mudam a velocidade da orbita e Shift/Ctrl a altura
		if (!autopilot && !it.m_bFrozen)
		{
			if (Math.AbsFloat(it.m_fFwdIn) > 0.1)
				m_fOrbitSpeed = Math.Clamp(m_fOrbitSpeed + ARC_FlightMath.Sign(it.m_fFwdIn) * cfg.speedRateKmhPerSec / 3.6 * dt, 40 / 3.6, 200 / 3.6);
			if (Math.AbsFloat(it.m_fClimbIn) > 0.1)
				m_fOrbitAgl = Math.Clamp(m_fOrbitAgl + it.m_fClimbIn * cfg.maxClimbMs * dt, cfg.orbitAglMinM, cfg.orbitAglMaxM);
		}
		vector d = tm.m_vPos - m_vOrbitCenter;
		d[1] = 0;
		float r = d.Length();
		vector radial = vector.Forward;
		if (r > 0.1)
			radial = d / r;
		// horario visto de cima (+X leste, +Z norte): ao norte do centro, anda para leste
		vector tangent = Vector(radial[2], 0, -radial[0]) * m_fOrbitDir;
		vector vel;
		if (r < m_fOrbitRadius * 0.5 || r > m_fOrbitRadius * 1.5)
		{
			// fora da faixa: vai ao ponto mais proximo do circulo e depois entra na tangente
			vector closest = m_vOrbitCenter + radial * m_fOrbitRadius;
			vector toward = closest - tm.m_vPos;
			toward[1] = 0;
			vel = ARC_FlightMath.Flat(toward) * m_fOrbitSpeed;
		}
		else
		{
			float corr = Math.Clamp(cfg.pid.pos.Kp * (m_fOrbitRadius - r), -cfg.maxLateralMs, cfg.maxLateralMs);
			vel = tangent * m_fOrbitSpeed + radial * corr;
		}
		t.m_vHorizVel = vel;
		HeadingTo(ARC_FlightMath.Heading(ARC_FlightMath.Flat(vel)), tm, cfg, t);
		// a velocidade desejada vai no rumo do nariz: com o nariz fora do rumo, a curva vem primeiro
		m_OrbitAltPid.SetGains(cfg.pid.orbitAlt, cfg.maxClimbMs);
		t.m_fVSpeed = m_OrbitAltPid.Step(m_fOrbitAgl, tm.m_fAgl, dt);
		t.m_iAxes = ARC_EHeliAxis.ALL;
	}

	//------------------------------------------------------------------------------------------------
	// LANDING (E4, AER-04-T2/T4)
	//------------------------------------------------------------------------------------------------
	//! Entra, sai e detecta o toque. Devolve true se o pouso assistido vale neste quadro.
	protected bool UpdateLanding(ARC_FlightIntent it, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, ARC_Assists assists, bool flightCamera, float dt)
	{
		if (!assists.assistedLanding)
		{
			if (m_eSpecial == ARC_EFlightMode.LANDING)
				m_eSpecial = ARC_EFlightMode.NONE;
			return false;
		}
		if (m_eSpecial != ARC_EFlightMode.LANDING)
		{
			if (tm.m_fAgl >= cfg.gpiAglM || tm.m_fHorizSpeed >= 8)
				return false;
			bool down = it.m_fClimbIn < -0.1;
			// soltar o ataque com a mira baixa nao vira pouso na hora (revisao de 12/12)
			bool byCamera = flightCamera && m_fSinceAttack > ATTACK_LAND_GRACE && m_fSpeedWanted < 0.5 && it.GuidePitch() < -20;
			if (!flightCamera && tm.m_fVSpeed < -0.5)
				down = true;
			if (!down && !byCamera)
				return false;
			m_eSpecial = ARC_EFlightMode.LANDING;
			m_bLandingByCamera = byCamera && !down;
			m_fTouchTimer = 0;
			if (m_eLock == ARC_ELock.ALT)
				m_eLock = ARC_ELock.NONE;
		}
		// sair: subiu demais ou Shift
		if (tm.m_fAgl > cfg.gpiAglM + 5 || it.m_fClimbIn > 0.1)
		{
			m_eSpecial = ARC_EFlightMode.NONE;
			m_fAltHold = tm.m_fAsl;
			m_bAltHeld = true;
			return false;
		}
		// toque: perto do chao e sem descer por 0,5 s
		if (CheckTouch(tm, dt))
		{
			m_eSpecial = ARC_EFlightMode.NONE;
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Parada no chao: motor desligado (abaixo de 3 m) ou muito perto do chao (abaixo de groundAglMax), sem
	//! velocidade. Pairar em efeito solo acima de groundAglMax nao conta.
	static bool IsStillOnGround(ARC_HeliTelemetry tm, float groundAglMax)
	{
		if (tm.m_vVel.Length() >= 0.3 || Math.AbsFloat(tm.m_fVSpeed) > 0.2)
			return false;
		if (!tm.m_bEngineOn)
			return tm.m_fAgl < 3;
		return tm.m_fAgl < groundAglMax;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CheckTouch(ARC_HeliTelemetry tm, float dt)
	{
		// perto da AGL de repouso conhecida, ou parada abaixo de 3 m (a AGL de repouso ainda nao calibrada)
		bool still = IsStillOnGround(tm, m_fGroundAglMax);
		if ((tm.m_fAgl < m_fGroundAgl + TOUCH_AGL || still) && tm.m_fVSpeed >= -0.3)
			m_fTouchTimer += dt;
		else
			m_fTouchTimer = 0;
		if (m_fTouchTimer < 0.5)
			return false;
		m_fTouchTimer = 0;
		m_bGrounded = true;
		m_fGroundAgl = tm.m_fAgl;
		m_eLock = ARC_ELock.NONE;
		m_fSpeedWanted = 0;
		m_fMinCollectiveUntil = ARC_Util.Now() + 1;
		m_bTouchdownEvent = true;
		m_fTouchdownVs = tm.m_fVSpeed;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Limite de descida, frenagem horizontal e nivelamento na final.
	protected float ApplyLanding(ARC_FlightIntent it, ARC_HeliTelemetry tm, ARC_CfgFlight cfg, bool flightCamera, ARC_HeliTarget t)
	{
		float maxDescent = cfg.finalMaxDescentMs;
		if (tm.m_fAgl > cfg.finalAglM)
			maxDescent = Math.Lerp(cfg.finalMaxDescentMs, cfg.maxClimbMs, Math.Clamp((tm.m_fAgl - cfg.finalAglM) / (cfg.gpiAglM - cfg.finalAglM), 0, 1));
		if (m_bLandingByCamera && Math.AbsFloat(it.m_fClimbIn) <= 0.1)
			t.m_fVSpeed = -maxDescent;
		t.m_fVSpeed = Math.Max(t.m_fVSpeed, -maxDescent);
		if (tm.m_fAgl < cfg.finalAglM)
		{
			// com a camera, A/D giram e o deslize e Q/E (D-72); sem ela, A/D deslizam
			float sideIn = it.m_fLatIn;
			if (flightCamera)
				sideIn = it.m_fStrafeIn;
			t.m_vHorizVel = tm.m_vFwdFlat * (it.m_fFwdIn * 2) + tm.m_vRightFlat * (sideIn * 2);
			m_fSpeedWanted = Math.Min(m_fSpeedWanted, 2);
			float f = Math.Clamp(tm.m_fAgl / cfg.finalAglM, 0, 1);
			t.m_fMaxPitch = Math.Lerp(3, cfg.maxPitchDeg, f);
			t.m_fMaxRoll = Math.Lerp(3, cfg.maxRollDeg, f);
		}
		return maxDescent;
	}

	//------------------------------------------------------------------------------------------------
	// AUTOLAND (E4, AER-04-T5)
	//------------------------------------------------------------------------------------------------
	protected void StepAutoland(ARC_HeliTelemetry tm, ARC_CfgFlight cfg, float dt, ARC_HeliTarget t)
	{
		t.m_iAxes = ARC_EHeliAxis.ALL;
		if (m_eAutoPhase == ARC_EAutoLandPhase.SEARCH)
		{
			t.m_vHorizVel = PosHold(m_vPosLock, tm, cfg, dt);
			t.m_fVSpeed = AltHold(m_AltPid, m_fAltLock, tm.m_fAsl, cfg, dt);
			return;
		}
		vector to = m_vLandPoint - tm.m_vPos;
		to[1] = 0;
		float dist = to.Length();
		if (m_eAutoPhase == ARC_EAutoLandPhase.APPROACH)
		{
			float speed = Math.Clamp(dist * 0.5, 0, 60 / 3.6);
			t.m_vHorizVel = ARC_FlightMath.Flat(to) * speed;
			if (dist > 15)
				HeadingTo(ARC_FlightMath.Heading(ARC_FlightMath.Flat(to)), tm, cfg, t);
			m_AutoAltPid.SetGains(cfg.pid.alt, cfg.maxClimbMs);
			t.m_fVSpeed = m_AutoAltPid.Step(m_fAutoAgl, tm.m_fAgl, dt);
			if (dist < 5)
			{
				m_eAutoPhase = ARC_EAutoLandPhase.DESCEND;
				m_PosXPid.Reset();
				m_PosZPid.Reset();
			}
			return;
		}
		// DESCEND: pairar sobre o ponto com o perfil do pouso
		t.m_vHorizVel = PosHold(m_vLandPoint, tm, cfg, dt);
		float maxDescent = cfg.finalMaxDescentMs;
		if (tm.m_fAgl > cfg.finalAglM)
			maxDescent = Math.Lerp(cfg.finalMaxDescentMs, cfg.maxClimbMs, Math.Clamp((tm.m_fAgl - cfg.finalAglM) / (cfg.gpiAglM - cfg.finalAglM), 0, 1));
		t.m_fVSpeed = -maxDescent;
		if (tm.m_fAgl < cfg.finalAglM)
		{
			float f = Math.Clamp(tm.m_fAgl / cfg.finalAglM, 0, 1);
			t.m_fMaxPitch = Math.Lerp(3, cfg.maxPitchDeg, f);
			t.m_fMaxRoll = Math.Lerp(3, cfg.maxRollDeg, f);
		}
		if (CheckTouch(tm, dt))
			m_eSpecial = ARC_EFlightMode.NONE;
	}
}
