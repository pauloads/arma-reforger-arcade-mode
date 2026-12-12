//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FlightProbe.c
// Requisitos: AER-T0 (fase-2/E0, prova tecnica de voo, perguntas P1-P12)
// CODIGO DE DEPURACAO: so age com debugging.enabled; apagado na E1, exceto o que a decisao aproveitar.
// Modos (tecla Num8 no contexto de depuracao): OFF -> A1 -> A1H -> A2 -> A3 -> P1 -> P2 -> S -> C -> T -> OFF.
// Pontos de entrada: ARC_Runtime.Tick (Tick, por quadro), ARC_Hooks.c (OnHeliPrepare, OnCharPrepare, OnCollision).
//------------------------------------------------------------------------------------------------
enum ARC_EProbeMode
{
	OFF,
	A1,      // manche pelo OnPrepareControls do personagem
	A1H,     // manche pelo OnPrepareControls do helicoptero
	A2,      // anular o jogador (0 nas oito acoes)
	A3,      // modo do coletivo
	P1,      // fisica direta com piloto
	P2,      // fisica direta sem piloto (jogador na porta)
	S,       // troca de assento
	C,       // camera e mouse
	T,       // toques: zera m_fDamageShare (P9)
	COUNT
}

class ARC_FlightProbe
{
	protected static ARC_EProbeMode s_eMode;
	protected static int s_iStartMs;
	protected static int s_iFrame;
	protected static int s_iNextLogMs;
	protected static int s_iNextHookHeliMs;
	protected static int s_iNextHookCharMs;
	protected static int s_iLastHeliHookMs;

	// Pulsos A1/A1H
	protected static string s_sPulseAction;
	protected static float s_fPulseValue;
	protected static int s_iPulseIdx = -1;
	protected static int s_iPulseWriteFrame;
	protected static vector s_vPulseAngBase;
	protected static float s_fPulseVyBase;
	protected static bool s_bPulseEffect;
	protected static int s_iPulseEndMs;

	// A3
	protected static int s_iCollIdx = -1;

	// P1/P2
	protected static int s_iVariantIdx = -1;
	protected static vector s_vYawRef;           // frente plana de referencia
	protected static bool s_bOrigAutohover;
	protected static bool s_bTouchedPhysics;

	// S
	protected static int s_iSeatStep = -1;
	protected static int s_iSeatStepMs;
	protected static BaseCompartmentSlot s_FromSlot;
	protected static BaseCompartmentSlot s_ToSlot;
	protected static bool s_bSeatChanged;
	protected static bool s_bPlanB;
	protected static bool s_bCamLogged;

	// C
	protected static bool s_bCamLocked;
	protected static float s_fCamYaw;
	protected static float s_fCamPitch;

	protected static const int PULSE_MS = 2000;
	protected static const int PULSE_PERIOD_MS = 5000;
	protected static const int COLL_STEP_MS = 4000;
	protected static const int VARIANT_MS = 8000;
	protected static const float PHYS_SPEED = 15;
	protected static const float PHYS_BLEND = 4;
	protected static const float PHYS_ANG_GAIN = 2;

	//------------------------------------------------------------------------------------------------
	protected static bool Enabled()
	{
		ARC_Runtime rt = ARC_Runtime.Get();
		return rt && rt.GetConfig() && rt.GetConfig().debugging.enabled;
	}

	//------------------------------------------------------------------------------------------------
	//! Com um modo ligado, o ARC_FlightModule solta a sessao (os dois nao escrevem ao mesmo tempo).
	static bool IsActive()
	{
		return s_eMode != ARC_EProbeMode.OFF && Enabled();
	}

	//------------------------------------------------------------------------------------------------
	static string ModeName(ARC_EProbeMode m)
	{
		return typename.EnumToString(ARC_EProbeMode, m);
	}

	//------------------------------------------------------------------------------------------------
	//! Tecla Num8: proximo modo.
	static void Cycle()
	{
		if (!Enabled())
			return;
		LeaveMode();
		s_eMode = (s_eMode + 1) % ARC_EProbeMode.COUNT;
		s_iStartMs = System.GetTickCount();
		s_iPulseIdx = -1;
		s_iCollIdx = -1;
		s_iVariantIdx = -1;
		s_iSeatStep = -1;
		s_bCamLocked = false;
		ARC_Runtime.Get().GetNotify().Show("Probe " + ModeName(s_eMode));
		ARC_Log.Info("AER", "Probe mode " + ModeName(s_eMode));
		if (s_eMode == ARC_EProbeMode.C)
			EnterCamera();
		if (s_eMode == ARC_EProbeMode.A1)
			MeasureCosts();   // P11: uma vez por ciclo, antes dos pulsos
	}

	//------------------------------------------------------------------------------------------------
	//! Desfaz tudo o que o modo atual mudou (ninguem fica preso, D-51).
	protected static void LeaveMode()
	{
		IEntity veh;
		HelicopterControllerComponent ctrl;
		VehicleHelicopterSimulation sim;
		GetHeli(veh, ctrl, sim);
		if (s_bTouchedPhysics && ctrl)
		{
			ctrl.SetAutohoverEnabled(s_bOrigAutohover);
			ctrl.LockPilotControls(false);
			if (sim)
				sim.RotorSetForceScaleState(0, 1);
			ARC_Log.Info("AER", "Probe physics restored autohover=" + s_bOrigAutohover);
		}
		s_bTouchedPhysics = false;
		if (s_eMode == ARC_EProbeMode.C)
			LeaveCamera();
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity GetPlayer()
	{
		return SCR_PlayerController.GetLocalControlledEntity();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool GetHeli(out IEntity veh, out HelicopterControllerComponent ctrl, out VehicleHelicopterSimulation sim)
	{
		IEntity player = GetPlayer();
		if (!player)
			return false;
		veh = CompartmentAccessComponent.GetVehicleIn(player);
		if (!veh)
			return false;
		ctrl = HelicopterControllerComponent.Cast(veh.FindComponent(HelicopterControllerComponent));
		if (!ctrl)
			return false;
		sim = ctrl.GetSimulation();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool PlayerIsPilot(HelicopterControllerComponent ctrl)
	{
		if (!ctrl || !ctrl.GetPilotCompartmentSlot())
			return false;
		return ctrl.GetPilotCompartmentSlot().GetOccupant() == GetPlayer();
	}

	//------------------------------------------------------------------------------------------------
	protected static int Elapsed()
	{
		return System.GetTickCount() - s_iStartMs;
	}

	//------------------------------------------------------------------------------------------------
	// Tick por quadro (ARC_Runtime.Tick)
	//------------------------------------------------------------------------------------------------
	static void Tick(float dt)
	{
		if (s_eMode == ARC_EProbeMode.OFF || !Enabled())
			return;
		s_iFrame++;
		IEntity veh;
		HelicopterControllerComponent ctrl;
		VehicleHelicopterSimulation sim;
		if (!GetHeli(veh, ctrl, sim))
			return;

		bool perFrame = false;
		if (s_eMode == ARC_EProbeMode.A1 || s_eMode == ARC_EProbeMode.A1H)
			perFrame = TickPulse(veh);
		else if (s_eMode == ARC_EProbeMode.P1 || s_eMode == ARC_EProbeMode.P2)
			TickPhysics(veh, ctrl, sim, dt);
		else if (s_eMode == ARC_EProbeMode.S)
			TickSeat(veh, ctrl);
		else if (s_eMode == ARC_EProbeMode.C)
			TickCamera(veh);

		int now = System.GetTickCount();
		if (perFrame || now >= s_iNextLogMs)
		{
			s_iNextLogMs = now + 250;
			Telemetry(veh, ctrl, sim, dt);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Telemetry(IEntity veh, HelicopterControllerComponent ctrl, VehicleHelicopterSimulation sim, float dt)
	{
		Physics phys = veh.GetPhysics();
		vector v = vector.Zero;
		vector w = vector.Zero;
		if (phys)
		{
			v = veh.VectorToLocal(phys.GetVelocity());
			w = phys.GetAngularVelocity();
		}
		vector ypr = veh.GetYawPitchRoll();
		float agl = -1;
		float rpm = -1;
		bool engine = false;
		if (sim)
		{
			agl = sim.GetAltitudeAGL();
			engine = sim.EngineIsOn();
			if (sim.RotorCount() > 0)
				rpm = sim.RotorGetRPM(0);
		}
		string occupant = "none";
		if (ctrl.GetPilotCompartmentSlot() && ctrl.GetPilotCompartmentSlot().GetOccupant())
		{
			occupant = "other";
			if (ctrl.GetPilotCompartmentSlot().GetOccupant() == GetPlayer())
				occupant = "player";
		}
		float fps = 0;
		if (dt > 0)
			fps = 1 / dt;
		ARC_Log.Info("AER", string.Format("Probe %1 f=%2 t=%3 agl=%4 vel(f,s,v)=%5,%6,%7 ypr=%8 angVel=%9",
			ModeName(s_eMode), s_iFrame, Elapsed() / 1000.0, agl, v[2], v[0], v[1], ypr, w)
			+ string.Format(" rpm=%1 engine=%2 pilot=%3 coll=%4 autohover=%5 locked=%6 fps=%7",
			rpm, engine, occupant, typename.EnumToString(CollectiveMode, ctrl.GetCollectiveMode()), ctrl.GetAutohoverEnabled(),
			ctrl.ArePilotControlsLocked(), Math.Round(fps)));
	}

	//------------------------------------------------------------------------------------------------
	// A1 / A1H — pulsos
	//------------------------------------------------------------------------------------------------
	protected static void PulseAt(int idx, out string action, out float value)
	{
		action = "";
		value = 0;
		if (idx == 0) { action = "HelicopterCyclicForward"; value = 0.3; }
		else if (idx == 1) { action = "HelicopterCyclicLeft"; value = 0.3; }
		else if (idx == 2) { action = "HelicopterAntiTorqueLeft"; value = 0.5; }
		else if (idx == 3) { action = "HelicopterCollectiveIncrease"; value = 0.5; }
		else if (idx == 4) { action = "HelicopterCollectiveDecrease"; value = 0.5; }
		else if (idx == 5) { action = "HelicopterCyclicForward"; value = 0.15; }
		else if (idx == 6) { action = "HelicopterCyclicForward"; value = 0.6; }
	}

	//------------------------------------------------------------------------------------------------
	//! Calcula o pulso atual; devolve true durante o pulso e 1 s depois (telemetria por quadro).
	protected static bool TickPulse(IEntity veh)
	{
		int t = Elapsed();
		int idx = t / PULSE_PERIOD_MS;
		int within = t % PULSE_PERIOD_MS;
		string action;
		float value;
		PulseAt(idx, action, value);
		if (action.IsEmpty())
		{
			if (s_sPulseAction != "DONE")
			{
				s_sPulseAction = "DONE";
				ARC_Log.Info("AER", "Probe " + ModeName(s_eMode) + " pulses done");
			}
			return false;
		}
		Physics phys = veh.GetPhysics();
		vector w = vector.Zero;
		float vy = 0;
		if (phys)
		{
			w = phys.GetAngularVelocity();
			vy = phys.GetVelocity()[1];
		}
		if (within < PULSE_MS)
		{
			if (idx != s_iPulseIdx)
			{
				s_iPulseIdx = idx;
				s_sPulseAction = action;
				s_fPulseValue = value;
				s_iPulseWriteFrame = s_iFrame;
				s_vPulseAngBase = w;
				s_fPulseVyBase = vy;
				s_bPulseEffect = false;
				ARC_Log.Info("AER", string.Format("Probe %1 pulse %2 %3=%4 start frame=%5", ModeName(s_eMode), idx, action, value, s_iFrame));
			}
		}
		else if (s_sPulseAction == action && s_iPulseIdx == idx)
		{
			s_sPulseAction = "";
			s_iPulseEndMs = System.GetTickCount();
			ARC_Log.Info("AER", string.Format("Probe %1 pulse %2 end frame=%3 angVel=%4", ModeName(s_eMode), idx, s_iFrame, w));
		}
		if (!s_bPulseEffect && s_iPulseIdx == idx)
		{
			if (vector.Distance(w, s_vPulseAngBase) > 0.03 || Math.AbsFloat(vy - s_fPulseVyBase) > 0.3)
			{
				s_bPulseEffect = true;
				ARC_Log.Info("AER", string.Format("Probe %1 pulse %2 effect latency=%3 frames angVel=%4 vy=%5", ModeName(s_eMode), idx,
					s_iFrame - s_iPulseWriteFrame, w, vy));
			}
		}
		return within < PULSE_MS + 1000;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool PulseActive()
	{
		return !s_sPulseAction.IsEmpty() && s_sPulseAction != "DONE";
	}

	//------------------------------------------------------------------------------------------------
	// Ganchos (ARC_Hooks.c)
	//------------------------------------------------------------------------------------------------
	//! Depois do super de SCR_HelicopterControllerComponent.OnPrepareControls().
	static void OnHeliPrepare(HelicopterControllerComponent ctrl)
	{
		if (s_eMode == ARC_EProbeMode.OFF || !Enabled() || !ctrl)
			return;
		int now = System.GetTickCount();
		bool pilot = PlayerIsPilot(ctrl);
		if (now >= s_iNextHookHeliMs)
		{
			s_iNextHookHeliMs = now + 1000;
			ARC_Log.Info("AER", string.Format("Probe hook heli pilot=%1 dtMs=%2 frame=%3", pilot, now - s_iLastHeliHookMs, s_iFrame));
		}
		s_iLastHeliHookMs = now;
		IEntity veh;
		HelicopterControllerComponent mine;
		VehicleHelicopterSimulation sim;
		if (!GetHeli(veh, mine, sim) || mine != ctrl)
			return;
		InputManager im = GetGame().GetInputManager();

		if (s_eMode == ARC_EProbeMode.A1H && PulseActive())
			WriteLogged(im, s_sPulseAction, s_fPulseValue, "heli");
		else if (s_eMode == ARC_EProbeMode.A2)
			ZeroAll(im, "heli");
		else if (s_eMode == ARC_EProbeMode.A3)
			TickCollective(ctrl, im);
	}

	//------------------------------------------------------------------------------------------------
	//! Depois do super de SCR_CharacterControllerComponent.OnPrepareControls(owner, am, dt, player).
	static void OnCharPrepare(IEntity owner, ActionManager am, float dt, bool player)
	{
		if (s_eMode == ARC_EProbeMode.OFF || !Enabled() || !player || !am)
			return;
		IEntity veh;
		HelicopterControllerComponent ctrl;
		VehicleHelicopterSimulation sim;
		bool inHeli = GetHeli(veh, ctrl, sim) && owner == GetPlayer();
		bool pilot = inHeli && PlayerIsPilot(ctrl);
		int now = System.GetTickCount();
		if (now >= s_iNextHookCharMs)
		{
			s_iNextHookCharMs = now + 1000;
			ARC_Log.Info("AER", string.Format("Probe hook char pilot=%1 dt=%2 frame=%3", pilot, dt, s_iFrame));
		}
		if (!pilot)
			return;
		if (s_eMode == ARC_EProbeMode.A1 && PulseActive())
			WriteLogged(am, s_sPulseAction, s_fPulseValue, "char");
		else if (s_eMode == ARC_EProbeMode.A2)
			ZeroAll(am, "char");
	}

	//------------------------------------------------------------------------------------------------
	protected static int s_iNextWriteLogMs;
	protected static void WriteLogged(ActionManager am, string action, float value, string where)
	{
		float read = am.GetActionValue(action);
		am.SetActionValue(action, value);
		int now = System.GetTickCount();
		if (now >= s_iNextWriteLogMs)
		{
			s_iNextWriteLogMs = now + 250;
			ARC_Log.Info("AER", string.Format("Probe write %1 %2 read=%3 wrote=%4 after=%5 frame=%6", where, action, read, value,
				am.GetActionValue(action), s_iFrame));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static ref array<string> s_aHeliActions;
	protected static array<string> HeliActions()
	{
		if (!s_aHeliActions)
			s_aHeliActions = {"HelicopterCyclicForward", "HelicopterCyclicBack", "HelicopterCyclicLeft", "HelicopterCyclicRight",
				"HelicopterAntiTorqueLeft", "HelicopterAntiTorqueRight", "HelicopterCollectiveIncrease", "HelicopterCollectiveDecrease"};
		return s_aHeliActions;
	}

	//------------------------------------------------------------------------------------------------
	protected static int s_iNextZeroLogMs;
	protected static void ZeroAll(ActionManager am, string where)
	{
		string reads = "";
		foreach (string a : HeliActions())
		{
			float r = am.GetActionValue(a);
			if (r != 0)
				reads += string.Format(" %1=%2", a, r);
			am.SetActionValue(a, 0);
		}
		int now = System.GetTickCount();
		if (now >= s_iNextZeroLogMs && !reads.IsEmpty())
		{
			s_iNextZeroLogMs = now + 250;
			ARC_Log.Info("AER", string.Format("Probe A2 %1 read:%2 wrote=0 frame=%3", where, reads, s_iFrame));
		}
	}

	//------------------------------------------------------------------------------------------------
	// A3 — modo do coletivo (no gancho do helicoptero, depois do super que reaplica o das configuracoes)
	//------------------------------------------------------------------------------------------------
	protected static void TickCollective(HelicopterControllerComponent ctrl, InputManager im)
	{
		int idx = Elapsed() / COLL_STEP_MS;
		array<CollectiveMode> modes = {CollectiveMode.LocalYOffsetAuto, CollectiveMode.LocalYOffsetManual, CollectiveMode.Sticky,
			CollectiveMode.Direct, CollectiveMode.LocalY, CollectiveMode.WorldY};
		if (idx >= modes.Count())
		{
			if (s_iCollIdx != 99)
			{
				s_iCollIdx = 99;
				ARC_Log.Info("AER", "Probe A3 done");
			}
			return;
		}
		ctrl.SetCollectiveMode(modes[idx]);
		im.SetActionValue("HelicopterCollectiveIncrease", 0.5);
		if (idx != s_iCollIdx)
		{
			s_iCollIdx = idx;
			ARC_Log.Info("AER", string.Format("Probe A3 collectiveMode=%1 (collective 0.5) frame=%2",
				typename.EnumToString(CollectiveMode, modes[idx]), s_iFrame));
		}
	}

	//------------------------------------------------------------------------------------------------
	// P1 / P2 — fisica direta
	//------------------------------------------------------------------------------------------------
	protected static string VariantAt(int idx)
	{
		if (s_eMode == ARC_EProbeMode.P1)
		{
			if (idx == 0) return "a";
			if (idx == 1) return "b";
			if (idx == 2) return "c";
			if (idx == 3) return "d";
			return "";
		}
		if (idx == 0) return "a";
		if (idx == 1) return "b";
		if (idx == 2) return "d";
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static void TickPhysics(IEntity veh, HelicopterControllerComponent ctrl, VehicleHelicopterSimulation sim, float dt)
	{
		Physics phys = veh.GetPhysics();
		if (!phys)
			return;
		int idx = Elapsed() / VARIANT_MS;
		string variant = VariantAt(idx);
		if (idx != s_iVariantIdx)
		{
			if (!s_bTouchedPhysics)
			{
				s_bOrigAutohover = ctrl.GetAutohoverEnabled();
				s_bTouchedPhysics = true;
				vector m[4];
				veh.GetWorldTransform(m);
				s_vYawRef = Flat(m[2]);
			}
			// desfaz a variante anterior
			ctrl.SetAutohoverEnabled(s_bOrigAutohover);
			ctrl.LockPilotControls(false);
			if (sim)
				sim.RotorSetForceScaleState(0, 1);
			s_iVariantIdx = idx;
			if (variant == "a")
				ctrl.SetAutohoverEnabled(false);
			else if (variant == "b")
				ctrl.SetAutohoverEnabled(true);
			else if (variant == "c")
				ctrl.LockPilotControls(true);
			else if (variant == "d" && sim)
				sim.RotorSetForceScaleState(0, 2);
			ARC_Log.Info("AER", string.Format("Probe %1 variant=%2 pilot=%3 frame=%4", ModeName(s_eMode), variant, PlayerIsPilot(ctrl), s_iFrame));
			if (variant.IsEmpty())
			{
				LeaveMode();
				ARC_Log.Info("AER", "Probe " + ModeName(s_eMode) + " done");
			}
		}
		if (variant.IsEmpty())
			return;

		vector m2[4];
		veh.GetWorldTransform(m2);
		vector fwd = Flat(m2[2]);
		vector v = phys.GetVelocity();
		vector target = fwd * PHYS_SPEED;
		float k = Math.Clamp(PHYS_BLEND * dt, 0, 1);
		phys.SetVelocity(v + (target - v) * k);
		// Nivelar: w = up x UP (gira o "cima" da aeronave para o cima do mundo); rumo: w = frente x frenteRef.
		vector level = Cross(m2[1], vector.Up);
		vector yaw = Cross(fwd, s_vYawRef);
		phys.SetAngularVelocity((level + yaw) * PHYS_ANG_GAIN);
	}

	//------------------------------------------------------------------------------------------------
	protected static vector Flat(vector v)
	{
		v[1] = 0;
		float len = v.Length();
		if (len < 0.001)
			return vector.Forward;
		return v / len;
	}

	//------------------------------------------------------------------------------------------------
	protected static vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//------------------------------------------------------------------------------------------------
	// S — troca de assento (P5, P6, P12)
	//------------------------------------------------------------------------------------------------
	protected static void TickSeat(IEntity veh, HelicopterControllerComponent ctrl)
	{
		IEntity player = GetPlayer();
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(player.FindComponent(CompartmentAccessComponent));
		if (!access)
			return;
		int t = Elapsed();
		// Passos: 0 = ida (autohover ligado) em 0 s; 1 = volta em 5 s; 2 = ida (autohover desligado) em 7,5 s; 3 = volta em 12,5 s
		int step = -1;
		if (t >= 12500) step = 3;
		else if (t >= 7500) step = 2;
		else if (t >= 5000) step = 1;
		else step = 0;
		if (t >= 15000)
		{
			if (s_iSeatStep != 99)
			{
				s_iSeatStep = 99;
				ARC_Log.Info("AER", "Probe S done");
			}
			return;
		}
		if (step != s_iSeatStep)
		{
			s_iSeatStep = step;
			s_iSeatStepMs = System.GetTickCount();
			s_bSeatChanged = false;
			s_bPlanB = false;
			s_bCamLogged = false;
			if (step == 0)
				LogSeats(veh);
			if (step == 0 || step == 2)
			{
				ctrl.SetAutohoverEnabled(step == 0);
				s_FromSlot = access.GetCompartment();
				s_ToSlot = FirstFreeTurret(veh);
			}
			else
			{
				s_FromSlot = access.GetCompartment();
				s_ToSlot = ctrl.GetPilotCompartmentSlot();
			}
			if (!s_ToSlot)
			{
				ARC_Log.Warn("AER", "Probe S: no target seat");
				return;
			}
			bool ok = access.GetInVehicle(s_ToSlot.GetOwner(), s_ToSlot, true, -1, ECloseDoorAfterActions.INVALID, false);
			ARC_Log.Info("AER", string.Format("Probe S step=%1 GetInVehicle=%2 canSwitch=%3 anim=%4 sectionFrom=%5 sectionTo=%6 autohover=%7 frame=%8",
				step, ok, ctrl.CanSwitchSeat(), access.IsSwitchingSeatsAnim(), SectionOf(s_FromSlot), SectionOf(s_ToSlot),
				ctrl.GetAutohoverEnabled(), s_iFrame));
		}
		if (!s_ToSlot)
			return;
		int since = System.GetTickCount() - s_iSeatStepMs;
		if (!s_bSeatChanged && access.GetCompartment() == s_ToSlot)
		{
			s_bSeatChanged = true;
			ARC_Log.Info("AER", string.Format("Probe S step=%1 seat changed after %2 ms anim=%3 planB=%4", s_iSeatStep, since,
				access.IsSwitchingSeatsAnim(), s_bPlanB));
		}
		if (!s_bSeatChanged && !s_bPlanB && since > 2000)
		{
			s_bPlanB = true;
			vector m[4];
			player.GetWorldTransform(m);
			bool wentOut = access.GetOutVehicle_NoDoor(m, false, false);
			bool inAgain = access.GetInVehicle(s_ToSlot.GetOwner(), s_ToSlot, true, -1, ECloseDoorAfterActions.INVALID, false);
			ARC_Log.Warn("AER", string.Format("Probe S step=%1 plan B: out=%2 in=%3", s_iSeatStep, wentOut, inAgain));
		}
		if (s_bSeatChanged && !s_bCamLogged && since > 1000)
		{
			s_bCamLogged = true;
			CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
			string camName = "null";
			if (cam)
				camName = cam.ClassName();
			ARC_Log.Info("AER", string.Format("Probe S step=%1 camera=%2 slot=%3", s_iSeatStep, camName, s_ToSlot.ClassName()));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int SectionOf(BaseCompartmentSlot slot)
	{
		if (!slot)
			return -1;
		return slot.GetCompartmentSection();
	}

	//------------------------------------------------------------------------------------------------
	protected static BaseCompartmentSlot FirstFreeTurret(IEntity veh)
	{
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(veh.FindComponent(BaseCompartmentManagerComponent));
		if (!mgr)
			return null;
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		foreach (BaseCompartmentSlot s : slots)
		{
			if (TurretCompartmentSlot.Cast(s) && !s.GetOccupant())
				return s;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! P12: uma linha por assento de torre.
	protected static void LogSeats(IEntity veh)
	{
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(veh.FindComponent(BaseCompartmentManagerComponent));
		if (!mgr)
			return;
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		foreach (int i, BaseCompartmentSlot s : slots)
		{
			string ctrlName = "null";
			if (s.GetController())
				ctrlName = s.GetController().ClassName();
			string turretName = "null";
			if (s.GetAttachedTurret())
				turretName = s.GetAttachedTurret().ClassName();
			ARC_Log.Info("AER", string.Format("Probe P12 %1 seat %2 type=%3 controller=%4 attachedTurret=%5 section=%6 occupied=%7",
				veh.GetPrefabData().GetPrefabName(), i, s.ClassName(), ctrlName, turretName, s.GetCompartmentSection(), s.GetOccupant() != null));
		}
	}

	//------------------------------------------------------------------------------------------------
	// C — camera e mouse (P7, P10)
	//------------------------------------------------------------------------------------------------
	protected static void EnterCamera()
	{
		CharacterControllerComponent.SetMouseControlAircraft(false);
		ARC_Log.Info("AER", "Probe C mouse control aircraft OFF");
	}

	//------------------------------------------------------------------------------------------------
	protected static void LeaveCamera()
	{
		bool mouse = true;
		BaseContainer gs = GetGame().GetGameUserSettings().GetModule("SCR_GameplaySettings");
		if (gs)
			gs.Get("m_bMouseControlAircraft", mouse);
		CharacterControllerComponent.SetMouseControlAircraft(mouse);
		CharacterHeadAimingComponent head = GetHead();
		if (head)
			head.ResetLimitAnglesOverride();
		s_bCamLocked = false;
		ARC_Log.Info("AER", "Probe C restored mouse control aircraft=" + mouse);
	}

	//------------------------------------------------------------------------------------------------
	protected static CharacterHeadAimingComponent GetHead()
	{
		IEntity player = GetPlayer();
		if (!player)
			return null;
		return CharacterHeadAimingComponent.Cast(player.FindComponent(CharacterHeadAimingComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected static int s_iNextCamLogMs;
	protected static void TickCamera(IEntity veh)
	{
		CharacterControllerComponent.SetMouseControlAircraft(false);   // o vanilla reaplica a opcao; reafirmar a cada quadro (D-51)
		InputManager im = GetGame().GetInputManager();
		im.ActivateContext("ARC_DebugContext");
		CharacterHeadAimingComponent head = GetHead();
		vector cam[4];
		GetGame().GetWorld().GetCurrentCamera(cam);
		vector camAngles = cam[2].VectorToAngles();
		vector ypr = veh.GetYawPitchRoll();

		// 5 s com o mouse livre; depois, camera presa no rumo e inclinacao do mundo
		if (!s_bCamLocked && Elapsed() >= 5000 && head)
		{
			s_bCamLocked = true;
			s_fCamYaw = camAngles[0];
			s_fCamPitch = camAngles[1];
			ARC_Log.Info("AER", string.Format("Probe C camera locked yaw=%1 pitch=%2", s_fCamYaw, s_fCamPitch));
		}
		if (s_bCamLocked && head)
		{
			float lookYaw = Wrap180(s_fCamYaw - ypr[0]);
			float lookPitch = s_fCamPitch - ypr[1];
			head.SetLimitAnglesOverride(lookPitch, lookPitch, lookYaw, lookYaw);   // tecnica de ARC_TurretAim.c:243
		}

		int now = System.GetTickCount();
		if (now < s_iNextCamLogMs)
			return;
		s_iNextCamLogMs = now + 250;
		vector look = vector.Zero;
		if (head)
			look = head.GetLookAngles();
		string cyc = "";
		foreach (string a : HeliActions())
		{
			float r = im.GetActionValue(a);
			if (r != 0)
				cyc += string.Format(" %1=%2", a, r);
		}
		ARC_Log.Info("AER", string.Format("Probe C locked=%1 camYaw=%2 camPitch=%3 heliYaw=%4 heliPitch=%5 look=%6 drift=%7 heliActions:%8",
			s_bCamLocked, camAngles[0], camAngles[1], ypr[0], ypr[1], look, Wrap180(camAngles[0] - s_fCamYaw), cyc)
			+ string.Format(" aimL=%1 aimR=%2 aimU=%3 aimD=%4 arcMouseX=%5", im.GetActionValue("CharacterAimLeft"), im.GetActionValue("CharacterAimRight"),
			im.GetActionValue("CharacterAimUp"), im.GetActionValue("CharacterAimDown"), im.GetActionValue("ARC_DebugMouseX")));
	}

	//------------------------------------------------------------------------------------------------
	protected static float Wrap180(float a)
	{
		while (a > 180)
			a -= 360;
		while (a < -180)
			a += 360;
		return a;
	}

	//------------------------------------------------------------------------------------------------
	// T — toques (P9)
	//------------------------------------------------------------------------------------------------
	//! Antes e depois do super de SCR_VehicleDamageManagerComponent.ProcessCollision. Todos os modos registram;
	//! so o modo T zera m_fDamageShare antes do super.
	static void OnCollision(SCR_VehicleDamageManagerComponent dmg, SCR_CollisionDamageContainer c, bool before)
	{
		if (!Enabled() || !dmg || !c)
			return;
		IEntity owner = dmg.GetOwner();
		if (!owner || !owner.FindComponent(HelicopterControllerComponent))
			return;
		float health = -1;
		if (dmg.GetDefaultHitZone())
			health = dmg.GetDefaultHitZone().GetHealth();
		if (before)
		{
			IEntity veh;
			HelicopterControllerComponent ctrl;
			VehicleHelicopterSimulation sim;
			float agl = -1;
			if (GetHeli(veh, ctrl, sim) && veh == owner && sim)
				agl = sim.GetAltitudeAGL();
			Physics phys = owner.GetPhysics();
			float speed = 0;
			if (phys)
				speed = phys.GetVelocity().Length();
			ARC_Log.Info("AER", string.Format("Probe collision mode=%1 impulse=%2 share=%3 momentum=%4 other=%5 dynamic=%6 speed=%7 agl=%8 health=%9",
				ModeName(s_eMode), c.m_fImpulse, c.m_fDamageShare, c.m_fTotalMomentumOwner, c.m_Other, c.m_bOtherIsDynamic, speed, agl, health));
			if (s_eMode == ARC_EProbeMode.T)
			{
				c.m_fDamageShare = 0;
				ARC_Log.Info("AER", "Probe T damageShare zeroed");
			}
		}
		else
			ARC_Log.Info("AER", string.Format("Probe collision after health=%1", health));
	}

	//------------------------------------------------------------------------------------------------
	// P11 — custo de GetSurfaceY e TraceMove (ms por 1000 repeticoes = us por chamada)
	//------------------------------------------------------------------------------------------------
	protected static void MeasureCosts()
	{
		BaseWorld world = GetGame().GetWorld();
		IEntity player = GetPlayer();
		if (!world || !player)
			return;
		vector p = player.GetOrigin();
		array<int> counts = {1, 8, 32};
		foreach (int n : counts)
		{
			int t0 = System.GetTickCount();
			float sum = 0;
			for (int rep = 0; rep < 1000; rep++)
			{
				int zOff = rep % 50;
				for (int i = 0; i < n; i++)
					sum += world.GetSurfaceY(p[0] + i * 3, p[2] + zOff);
			}
			int ms = System.GetTickCount() - t0;
			ARC_Log.Info("AER", string.Format("Probe P11 GetSurfaceY x%1: %2 us per batch (sum %3)", n, ms, Math.Round(sum)));
		}
		TraceParam tp = new TraceParam();
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		vector fwd = Flat(player.GetTransformAxis(2));
		int t1 = System.GetTickCount();
		for (int r = 0; r < 200; r++)
		{
			tp.Start = p + Vector(0, 50, 0);
			int xOff = r % 7;
			tp.End = tp.Start + fwd * 300 + Vector(xOff, -30, 0);
			tp.TraceEnt = null;
			world.TraceMove(tp, null);
		}
		int ms2 = System.GetTickCount() - t1;
		ARC_Log.Info("AER", string.Format("Probe P11 TraceMove 300 m: %1 us each (200 calls in %2 ms)", ms2 * 1000.0 / 200, ms2));
	}
}
