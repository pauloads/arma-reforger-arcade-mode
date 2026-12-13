//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_HeliActuator.c
// Requisitos: AER-T5 (fase-2/E1), AER-01-T4 (E2), AER-03-T5 (E5); D-45
// Cadeia intencao -> guia -> atuador. O guia produz um ARC_HeliTarget; o atuador o executa.
// - ARC_StickActuator: manche virtual. Calcula no tick do modulo e escreve as acoes vanilla do helicoptero
//   no gancho OnPrepareControls (D-49), so nos eixos da mascara.
// - ARC_PhysicsActuator: fisica direta (SetVelocity/SetAngularVelocity), a tecnica da sonda P1/P2 da E0.
// A escolha vem do config (flight.actuator, flight.autopilotActuator), preenchido pela prova E0.
//------------------------------------------------------------------------------------------------
enum ARC_EHeliAxis
{
	CYCLIC = 1,
	PEDAL = 2,
	COLLECTIVE = 4,
	ALL = 7
}

//------------------------------------------------------------------------------------------------
class ARC_HeliTarget
{
	int m_iAxes;              // ARC_EHeliAxis; 0 = nada assumido (voo vanilla)
	vector m_vHorizVel;       // m/s, y = 0
	float m_fVSpeed;          // m/s
	float m_fYaw;             // graus (rumo desejado; informativo)
	float m_fYawRate;         // graus/s, ja limitada
	float m_fMaxPitch;        // graus
	float m_fMaxRoll;         // graus
	float m_fMinCollective = -1;   // E4: coletivo ao minimo no toque (-1 = livre)
	bool m_bPitchHold;             // modo ataque (D-72): o nariz segue m_fPitchHold em vez da velocidade
	float m_fPitchHold;            // graus, + nariz para cima

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		m_iAxes = 0;
		m_vHorizVel = vector.Zero;
		m_fVSpeed = 0;
		m_fYawRate = 0;
		m_fMinCollective = -1;
		m_bPitchHold = false;
		m_fPitchHold = 0;
	}
}

//------------------------------------------------------------------------------------------------
class ARC_HeliActuator
{
	protected IEntity m_Vehicle;
	protected HelicopterControllerComponent m_Ctrl;
	protected VehicleHelicopterSimulation m_Sim;
	protected bool m_bBegun;

	//------------------------------------------------------------------------------------------------
	string GetName() { return "NONE"; }

	//------------------------------------------------------------------------------------------------
	void Begin(IEntity vehicle, HelicopterControllerComponent ctrl, VehicleHelicopterSimulation sim, bool pilotIsPlayer)
	{
		m_Vehicle = vehicle;
		m_Ctrl = ctrl;
		m_Sim = sim;
		m_bBegun = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Uma vez por quadro, no tick do modulo.
	void Apply(ARC_HeliTarget t, ARC_HeliTelemetry tm, float dt) { }

	//------------------------------------------------------------------------------------------------
	//! No gancho OnPrepareControls (so o manche escreve).
	void Write(ActionManager am) { }

	//------------------------------------------------------------------------------------------------
	//! Para de escrever e desfaz o que mudou. Idempotente.
	void End()
	{
		m_bBegun = false;
		m_Vehicle = null;
		m_Ctrl = null;
		m_Sim = null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsBegun() { return m_bBegun; }

	//------------------------------------------------------------------------------------------------
	//! Texto curto das ultimas saidas (log Tune).
	string DescribeOut() { return ""; }
}

//------------------------------------------------------------------------------------------------
//! Manche virtual (AER-01-T4). Malhas em cascata:
//! vel frontal -> inclinacao -> ciclico frente/tras; vel lateral (+ rolagem da curva) -> rolagem -> ciclico
//! esq/dir; taxa de curva -> pedal; vel vertical -> coletivo (a integral aprende o coletivo de pairar).
class ARC_StickActuator : ARC_HeliActuator
{
	protected ref ARC_Pid m_SpeedPid = new ARC_Pid();
	protected ref ARC_Pid m_LatPid = new ARC_Pid();
	protected ref ARC_Pid m_PitchPid = new ARC_Pid();
	protected ref ARC_Pid m_RollPid = new ARC_Pid();
	protected ref ARC_Pid m_YawPid = new ARC_Pid();
	protected ref ARC_Pid m_VsPid = new ARC_Pid();

	protected int m_iAxes;
	protected float m_fCyclicFwd;     // +frente
	protected float m_fCyclicRight;   // +direita
	protected float m_fPedal;         // +direita
	protected float m_fCollective;    // +sobe
	float m_fPitchTarget;             // log Tune
	float m_fRollTarget;

	protected static ref array<string> s_aActions;

	//------------------------------------------------------------------------------------------------
	override string GetName() { return "STICK"; }

	//------------------------------------------------------------------------------------------------
	static array<string> HeliActions()
	{
		if (!s_aActions)
			s_aActions = {"HelicopterCyclicForward", "HelicopterCyclicBack", "HelicopterCyclicLeft", "HelicopterCyclicRight",
				"HelicopterAntiTorqueLeft", "HelicopterAntiTorqueRight", "HelicopterCollectiveIncrease", "HelicopterCollectiveDecrease"};
		return s_aActions;
	}

	//------------------------------------------------------------------------------------------------
	override void Begin(IEntity vehicle, HelicopterControllerComponent ctrl, VehicleHelicopterSimulation sim, bool pilotIsPlayer)
	{
		super.Begin(vehicle, ctrl, sim, pilotIsPlayer);
		ResetLoops();
		m_iAxes = 0;
	}

	//------------------------------------------------------------------------------------------------
	void ResetLoops()
	{
		m_SpeedPid.Reset();
		m_LatPid.Reset();
		m_PitchPid.Reset();
		m_RollPid.Reset();
		m_YawPid.Reset();
		m_VsPid.Reset();
	}

	//------------------------------------------------------------------------------------------------
	protected bool m_bZeroCyclic;

	//------------------------------------------------------------------------------------------------
	override void Apply(ARC_HeliTarget t, ARC_HeliTelemetry tm, float dt)
	{
		ARC_CfgFlight cfg = ARC_Runtime.Get().GetConfig().flight;
		int prevAxes = m_iAxes;
		m_iAxes = t.m_iAxes;
		if (!tm.m_bValid || !tm.m_bEngineOn || !tm.m_bRotorOk)
			m_iAxes = 0;

		// eixo que acabou de ser assumido comeca sem memoria
		if ((m_iAxes & ARC_EHeliAxis.CYCLIC) && !(prevAxes & ARC_EHeliAxis.CYCLIC))
		{
			m_SpeedPid.Reset();
			m_LatPid.Reset();
			m_PitchPid.Reset();
			m_RollPid.Reset();
		}
		if ((m_iAxes & ARC_EHeliAxis.PEDAL) && !(prevAxes & ARC_EHeliAxis.PEDAL))
			m_YawPid.Reset();
		// ciclico solto agora (ex.: toque no chao): escreve 0 uma vez para nao ficar o ultimo valor
		if ((prevAxes & ARC_EHeliAxis.CYCLIC) && !(m_iAxes & ARC_EHeliAxis.CYCLIC))
			m_bZeroCyclic = true;
		if ((m_iAxes & ARC_EHeliAxis.COLLECTIVE) && !(prevAxes & ARC_EHeliAxis.COLLECTIVE))
			m_VsPid.Reset();

		if (m_iAxes & ARC_EHeliAxis.CYCLIC)
		{
			float tFwd = vector.Dot(t.m_vHorizVel, tm.m_vFwdFlat);
			float tLat = vector.Dot(t.m_vHorizVel, tm.m_vRightFlat);
			// acelerar para a frente = nariz para baixo (inclinacao negativa)
			if (t.m_bPitchHold)
			{
				// modo ataque: o nariz aponta para a mira; a velocidade resulta da inclinacao
				m_SpeedPid.Reset();
				m_SpeedPid.SetGains(cfg.pid.speed, t.m_fMaxPitch);
				m_SpeedPid.SetIntegral(-tm.m_fPitch);   // ao soltar, a saida comeca na inclinacao atual
				m_fPitchTarget = Math.Clamp(t.m_fPitchHold, -t.m_fMaxPitch, t.m_fMaxPitch);
			}
			else
			{
				m_SpeedPid.SetGains(cfg.pid.speed, t.m_fMaxPitch);
				m_fPitchTarget = -m_SpeedPid.Step(tFwd, tm.m_fFwdSpeed, dt);
			}
			// rolagem da curva coordenada: phi = atan(V * r / g)
			float turnRoll = 0;
			if (tm.m_fHorizSpeed > 10)
				turnRoll = Math.Atan2(tm.m_fHorizSpeed * t.m_fYawRate * Math.DEG2RAD, 9.81) * Math.RAD2DEG;
			m_LatPid.SetGains(cfg.pid.lateral, t.m_fMaxRoll);
			m_fRollTarget = Math.Clamp(m_LatPid.Step(tLat, tm.m_fLatSpeed, dt) + turnRoll, -t.m_fMaxRoll, t.m_fMaxRoll);
			// ciclico para a frente abaixa o nariz: erro em "nariz para baixo"
			m_PitchPid.SetGains(cfg.pid.pitch, 1);
			m_fCyclicFwd = m_PitchPid.Step(-m_fPitchTarget, -tm.m_fPitch, dt);
			m_RollPid.SetGains(cfg.pid.roll, 1);
			m_fCyclicRight = m_RollPid.Step(m_fRollTarget, tm.m_fRoll, dt);
		}
		else
		{
			m_fCyclicFwd = 0;
			m_fCyclicRight = 0;
		}

		if (m_iAxes & ARC_EHeliAxis.PEDAL)
		{
			m_YawPid.SetGains(cfg.pid.yaw, 1);
			m_fPedal = m_YawPid.Step(t.m_fYawRate, tm.m_fYawRate, dt);
		}
		else
			m_fPedal = 0;

		if (m_iAxes & ARC_EHeliAxis.COLLECTIVE)
		{
			m_VsPid.SetGains(cfg.pid.vspeed, 1);
			m_fCollective = m_VsPid.Step(t.m_fVSpeed, tm.m_fVSpeed, dt);
			if (t.m_fMinCollective >= 0)
				m_fCollective = -1;
		}
		else
			m_fCollective = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void Write(ActionManager am)
	{
		if (!m_bBegun || !am)
			return;
		if (m_bZeroCyclic)
		{
			WritePair(am, "HelicopterCyclicForward", "HelicopterCyclicBack", 0);
			WritePair(am, "HelicopterCyclicRight", "HelicopterCyclicLeft", 0);
			m_bZeroCyclic = false;
		}
		if (m_iAxes == 0)
			return;
		if (m_iAxes & ARC_EHeliAxis.CYCLIC)
		{
			WritePair(am, "HelicopterCyclicForward", "HelicopterCyclicBack", m_fCyclicFwd);
			WritePair(am, "HelicopterCyclicRight", "HelicopterCyclicLeft", m_fCyclicRight);
		}
		if (m_iAxes & ARC_EHeliAxis.PEDAL)
			WritePair(am, "HelicopterAntiTorqueRight", "HelicopterAntiTorqueLeft", m_fPedal);
		if (m_iAxes & ARC_EHeliAxis.COLLECTIVE)
			WritePair(am, "HelicopterCollectiveIncrease", "HelicopterCollectiveDecrease", m_fCollective);
	}

	//------------------------------------------------------------------------------------------------
	//! Positivo na acao positiva e 0 na oposta; negativo o inverso; modulo <= 1.
	protected void WritePair(ActionManager am, string pos, string neg, float v)
	{
		v = Math.Clamp(v, -1, 1);
		if (v >= 0)
		{
			am.SetActionValue(pos, v);
			am.SetActionValue(neg, 0);
		}
		else
		{
			am.SetActionValue(pos, 0);
			am.SetActionValue(neg, -v);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void End()
	{
		m_iAxes = 0;
		ResetLoops();
		super.End();
	}

	//------------------------------------------------------------------------------------------------
	override string DescribeOut()
	{
		return string.Format("%1,%2,%3,%4", Round2(m_fCyclicFwd), Round2(m_fCyclicRight), Round2(m_fPedal), Round2(m_fCollective));
	}

	//------------------------------------------------------------------------------------------------
	static float Round2(float v)
	{
		return Math.Round(v * 100) / 100;
	}
}

//------------------------------------------------------------------------------------------------
//! Fisica direta (AER-01-T4 plano B e piloto automatico da AER-03-T5). Mesma tecnica da sonda P1/P2:
//! a velocidade e misturada com o alvo; a atitude vem por produto vetorial (independe da convencao de Euler).
class ARC_PhysicsActuator : ARC_HeliActuator
{
	protected bool m_bLocked;
	protected bool m_bScaled;
	protected float m_fLastFwdSpeed;
	protected bool m_bHaveLast;
	protected vector m_vLastW;

	//------------------------------------------------------------------------------------------------
	override string GetName() { return "PHYSICS"; }

	//------------------------------------------------------------------------------------------------
	override void Begin(IEntity vehicle, HelicopterControllerComponent ctrl, VehicleHelicopterSimulation sim, bool pilotIsPlayer)
	{
		super.Begin(vehicle, ctrl, sim, pilotIsPlayer);
		ARC_CfgFlight cfg = ARC_Runtime.Get().GetConfig().flight;
		m_bHaveLast = false;
		if (pilotIsPlayer && cfg.lockPilotControls && ctrl)
		{
			ctrl.LockPilotControls(true);
			m_bLocked = true;
		}
		if (cfg.rotorForceScale != 1 && sim && sim.RotorCount() > 0)
		{
			sim.RotorSetForceScaleState(0, cfg.rotorForceScale);
			m_bScaled = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Apply(ARC_HeliTarget t, ARC_HeliTelemetry tm, float dt)
	{
		if (!m_bBegun || !m_Vehicle || t.m_iAxes == 0 || !tm.m_bValid || !tm.m_bEngineOn || !tm.m_bRotorOk)
		{
			m_bHaveLast = false;
			return;
		}
		Physics phys = m_Vehicle.GetPhysics();
		if (!phys || dt <= 0)
			return;
		ARC_CfgFlightPhysics pc = ARC_Runtime.Get().GetConfig().flight.physics;

		vector v = phys.GetVelocity();
		vector target = t.m_vHorizVel + Vector(0, t.m_fVSpeed, 0);
		float k = Math.Clamp(pc.kLin * dt, 0, 1);
		phys.SetVelocity(v + (target - v) * k);

		// atitude visual: nariz abaixa com a aceleracao frontal; rolagem da curva coordenada
		float accel = 0;
		if (m_bHaveLast)
			accel = (tm.m_fFwdSpeed - m_fLastFwdSpeed) / dt;
		m_fLastFwdSpeed = tm.m_fFwdSpeed;
		m_bHaveLast = true;
		float noseDown = Math.Clamp(pc.kPitchVis * accel, -t.m_fMaxPitch, t.m_fMaxPitch);
		if (t.m_bPitchHold)
			noseDown = Math.Clamp(-t.m_fPitchHold, -t.m_fMaxPitch, t.m_fMaxPitch);   // modo ataque (D-72)
		float rollRight = 0;
		if (tm.m_fHorizSpeed > 10)
			rollRight = Math.Atan2(tm.m_fHorizSpeed * t.m_fYawRate * Math.DEG2RAD, 9.81) * Math.RAD2DEG;
		rollRight = Math.Clamp(rollRight, -t.m_fMaxRoll, t.m_fMaxRoll);
		vector desiredUp = vector.Up + tm.m_vFwdFlat * Math.Tan(noseDown * Math.DEG2RAD) + tm.m_vRightFlat * Math.Tan(rollRight * Math.DEG2RAD);
		desiredUp.Normalize();
		vector level = ARC_FlightMath.Cross(tm.m_vUp, desiredUp) * pc.kAng;
		// rumo: rotacao em torno do eixo vertical do mundo (Y positivo = rumo crescendo, conferido pela formula do produto vetorial)
		vector yaw = Vector(0, t.m_fYawRate * Math.DEG2RAD, 0);
		m_vLastW = level + yaw;
		phys.SetAngularVelocity(m_vLastW);
		phys.SetActive(ActiveState.ACTIVE);
	}

	//------------------------------------------------------------------------------------------------
	override void End()
	{
		if (m_bLocked && m_Ctrl)
			m_Ctrl.LockPilotControls(false);
		if (m_bScaled && m_Sim && m_Sim.RotorCount() > 0)
			m_Sim.RotorSetForceScaleState(0, 1);
		m_bLocked = false;
		m_bScaled = false;
		m_bHaveLast = false;
		super.End();
	}

	//------------------------------------------------------------------------------------------------
	override string DescribeOut()
	{
		return string.Format("w=%1", m_vLastW);
	}
}
