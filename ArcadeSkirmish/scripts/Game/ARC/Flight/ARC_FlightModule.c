//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FlightModule.c
// Requisitos: AER-T2 (E1), AER-01 (E2), AER-02 (E3), AER-04 (E4), AER-03 (E5), E6-T2; D-47, D-48, D-49, D-51
// Modulo global AER (voo assistido). Tick por quadro, ultimo dos globais, so com sessao; sem sessao, sai cedo.
// Estados: IDLE (sem sessao), PILOT (jogador no assento do piloto), AUTOPILOT (jogador em outro assento da
// mesma aeronave, com um modo que o piloto automatico segura). Cadeia: intencao -> guia -> atuador.
// Ganchos (ARC_Hooks.c): StaticPrepareControls (helicoptero), StaticCharPrepare (personagem, so se a E0 pedir)
// e StaticBeforeCollision (tolerancia a toques).
//------------------------------------------------------------------------------------------------
enum ARC_EFlightState
{
	IDLE,
	PILOT,
	AUTOPILOT
}

//------------------------------------------------------------------------------------------------
class ARC_FlightModule : ARC_GlobalModule
{
	protected static ARC_FlightModule s_Instance;

	protected ARC_Runtime m_Runtime;
	protected ref ARC_HeliSession m_Session = new ARC_HeliSession();
	protected ref ARC_FlightIntent m_Intent = new ARC_FlightIntent();
	protected ref ARC_FlightGuidance m_Guide = new ARC_FlightGuidance();
	protected ref ARC_HeliTarget m_Target = new ARC_HeliTarget();
	protected ref ARC_StickActuator m_Stick = new ARC_StickActuator();
	protected ref ARC_PhysicsActuator m_Physics = new ARC_PhysicsActuator();
	protected ref ARC_PhysicsActuator m_AutoPhysics = new ARC_PhysicsActuator();
	protected ref ARC_FlightHud m_Hud = new ARC_FlightHud();
	protected ref ARC_SeatSwitcher m_Seats = new ARC_SeatSwitcher();
	protected ref ARC_LandingZoneFinder m_Lz = new ARC_LandingZoneFinder();

	protected ARC_EFlightState m_eState = ARC_EFlightState.IDLE;
	protected IEntity m_UnsupportedWarned;

	// trava (H): toque curto / longo
	protected bool m_bLockDown;
	protected float m_fLockDownAt;
	protected bool m_bLockConsumed;

	// temporizadores de 5 Hz / 2 Hz (D-47)
	protected float m_fSlowAcc;
	protected float m_fAlarmAcc;
	protected ref array<float> m_aAltHist = {};
	protected string m_sCritical;
	protected string m_sSlopeWarn;
	protected float m_fNextTune;

	// E6-T2: tempo medio do quadro do modulo (com logging.aer = DEBUG)
	protected int m_iPerfFrames;
	protected int m_iPerfMs;
	protected float m_fPerfNext;

	protected bool m_bWasFrozen;
	protected bool m_bReleaseRequested;   // pedido de soltura de dentro do tick (aplicado fora do passo)

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "AER"; }

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Runtime runtime)
	{
		m_Runtime = runtime;
		s_Instance = this;
		runtime.GetEvents().m_OnPlayerBodyChanged.Insert(OnBodyChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		Release("shutdown");
		if (m_Runtime && m_Runtime.GetEvents())
			m_Runtime.GetEvents().m_OnPlayerBodyChanged.Remove(OnBodyChanged);
		m_Hud.Destroy();
		if (s_Instance == this)
			s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishDetached()
	{
		Release("scope");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBodyChanged(IEntity oldBody, IEntity newBody)
	{
		Release("body_changed");
	}

	//------------------------------------------------------------------------------------------------
	static ARC_FlightModule Get() { return s_Instance; }

	//------------------------------------------------------------------------------------------------
	ARC_EFlightState GetState() { return m_eState; }

	//------------------------------------------------------------------------------------------------
	protected void Release(string reason)
	{
		m_bReleaseRequested = false;
		if (!m_Session.IsActive() && m_eState == ARC_EFlightState.IDLE && !m_Hud.IsCreated())
			return;
		if (m_Session.IsActive())
		{
			m_Session.SetKeepBrake(m_Guide.IsGrounded());   // pousou: o freio do toque fica
			m_Session.SetReleaseReason(reason);
			if (reason == "assists_off")
				m_Runtime.GetNotify().Show(ARC_Loc.T("aer.session_off"));
		}
		m_Session.Release();
		m_Guide.ClearSpecial();
		m_Guide.m_eLock = ARC_ELock.NONE;
		m_Lz.Cancel();
		m_Seats.Cancel();
		m_bLockDown = false;
		m_eState = ARC_EFlightState.IDLE;
		m_Hud.Destroy();
		m_sCritical = "";
		m_aAltHist.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool AnyAssist(ARC_Assists a)
	{
		return a.flightCamera || a.flightLocks || a.orbitAutopilot || a.assistedLanding;
	}

	//------------------------------------------------------------------------------------------------
	protected bool InScope(ARC_CfgFlight cfg)
	{
		if (cfg.scope == "ANYWHERE")
			return true;
		ARC_Core core = ARC_Core.Get();
		return core && core.IsRunning();
	}

	//------------------------------------------------------------------------------------------------
	//! R-16 / P8: exige a simulacao de helicoptero e o controlador do jogo (o gancho so pega nele).
	protected bool IsSupported(IEntity vehicle)
	{
		HelicopterControllerComponent ctrl = HelicopterControllerComponent.Cast(vehicle.FindComponent(HelicopterControllerComponent));
		if (!ctrl || !ctrl.GetSimulation())
			return false;
		return SCR_HelicopterControllerComponent.Cast(ctrl) != null;
	}

	//------------------------------------------------------------------------------------------------
	// Tick por quadro
	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		bool perf = ARC_Log.IsDebug("AER");
		int t0;
		if (perf)
			t0 = System.GetTickCount();
		DoTick(dt);
		if (perf && m_Session.IsActive())
		{
			m_iPerfFrames++;
			m_iPerfMs += System.GetTickCount() - t0;
			float now = ARC_Util.Now();
			if (m_fPerfNext == 0)
				m_fPerfNext = now + 60;
			if (now >= m_fPerfNext)
			{
				ARC_Log.Debug("AER", string.Format("Perf frames=%1 totalMs=%2 avg=%3 ms", m_iPerfFrames, m_iPerfMs, m_iPerfMs / Math.Max(1.0, m_iPerfFrames)));
				m_iPerfFrames = 0;
				m_iPerfMs = 0;
				m_fPerfNext = now + 60;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DoTick(float dt)
	{
		if (dt <= 0)
			return;
		ARC_CfgFlight cfg = m_Runtime.GetConfig().flight;
		ARC_Assists assists = m_Runtime.GetSettings().assists;

		// (1) quem e onde
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		IEntity vehicle;
		if (player)
			vehicle = CompartmentAccessComponent.GetVehicleIn(player);
		if (!vehicle || !vehicle.FindComponent(VehicleHelicopterSimulation))
		{
			if (m_Session.IsActive())
				Release("exit");
			return;
		}
		// (2) motivos de soltura
		if (ARC_FlightProbe.IsActive())
		{
			Release("probe");
			return;
		}
		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.GetDamageManager(vehicle);
		if (dmg && dmg.IsDestroyed())
		{
			Release("destroyed");
			return;
		}
		if (!InScope(cfg))
		{
			Release("scope");
			return;
		}
		if (!AnyAssist(assists))
		{
			Release("assists_off");
			return;
		}
		if (!IsSupported(vehicle))
		{
			BaseVehicleControllerComponent anyCtrl = BaseVehicleControllerComponent.Cast(vehicle.FindComponent(BaseVehicleControllerComponent));
			bool atControls = anyCtrl && anyCtrl.GetPilotCompartmentSlot() && anyCtrl.GetPilotCompartmentSlot().GetOccupant() == player;
			if (atControls && m_UnsupportedWarned != vehicle)
			{
				m_UnsupportedWarned = vehicle;
				ARC_Log.Warn("AER", "Unsupported helicopter: " + ARC_HeliSession.PrefabName(vehicle));
				m_Runtime.GetNotify().Show(ARC_Loc.T("aer.unsupported"));
			}
			Release("unsupported");
			return;
		}
		if (m_Session.IsActive() && m_Session.GetVehicle() != vehicle)
			Release("exit");

		HelicopterControllerComponent ctrl = HelicopterControllerComponent.Cast(vehicle.FindComponent(HelicopterControllerComponent));
		PilotCompartmentSlot pilotSlot = ctrl.GetPilotCompartmentSlot();
		bool isPilot = pilotSlot && pilotSlot.GetOccupant() == player;

		// (3)/(4) estado
		ARC_EFlightState newState = ARC_EFlightState.IDLE;
		if (isPilot)
			newState = ARC_EFlightState.PILOT;
		else if (m_Session.IsActive() && m_eState != ARC_EFlightState.IDLE && AutopilotHolds(assists))
			newState = ARC_EFlightState.AUTOPILOT;
		// (5) outro personagem no piloto
		if (!isPilot && pilotSlot && pilotSlot.GetOccupant() && m_Session.IsActive())
		{
			Release("pilot_taken");
			return;
		}
		if (newState == ARC_EFlightState.IDLE)
		{
			if (m_Session.IsActive())
				Release("seat");
			return;
		}

		bool acquired = m_Session.Acquire(vehicle);
		m_Session.UpdateTelemetry(dt);
		ARC_HeliTelemetry tm = m_Session.m_Tm;
		if (acquired)
		{
			m_Intent.Reset();
			m_Guide.Engage(tm);
			m_Guide.m_eLock = ARC_ELock.NONE;
			m_Guide.ClearSpecial();
			if (assists.flightCamera)
				m_Runtime.GetNotify().Show(ARC_Loc.T("aer.session_on"));
		}
		if (newState != m_eState)
			OnStateChanged(m_eState, newState, tm, player);
		m_eState = newState;
		m_Seats.Update(player);

		// (7) menus abertos congelam a intencao
		bool frozen = ARC_PanelMenu.IsPanelOpen();
		InputManager im = GetGame().GetInputManager();
		bool pilot = m_eState == ARC_EFlightState.PILOT;
		// no piloto automatico (porta), so as teclas sem conflito com a torre herdada (W/A/S/D/Shift ficam com ela)
		if (pilot)
			im.ActivateContext("ARC_FlightContext");
		else
			im.ActivateContext("ARC_FlightAutoContext");
		bool lockedCam = pilot && assists.flightCamera && cfg.cameraLock && !frozen;
		if (pilot)
			m_Intent.Read(im, player, frozen, lockedCam, cfg, tm.m_fYaw, dt);   // o olhar livre e tratado dentro do Read
		else
			m_Intent.Read(im, player, true, false, cfg, tm.m_fYaw, dt);

		if (!frozen)
			HandleKeys(im, cfg, assists, tm, player, vehicle, dt);
		if (m_bReleaseRequested)
		{
			Release("autoland_cancel");
			return;
		}

		// assistencias desligadas em voo
		if (!assists.flightLocks && m_Guide.m_eLock != ARC_ELock.NONE)
			m_Guide.ClearLock(tm);
		if (!assists.orbitAutopilot && m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT)
			StopOrbit(cfg, assists, tm);
		if (!assists.assistedLanding && m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND)
			CancelAutoland(assists, tm);

		// (6) guia e atuador
		StepSlow(cfg, assists, tm, vehicle, dt);
		if (m_bReleaseRequested)
		{
			Release("autoland_cancel");
			return;
		}
		m_Guide.Step(m_Intent, tm, cfg, assists, !pilot, dt, m_Target);
		// ataque ligado que o guia nao aceitou (fora do piloto, pouso, orbita): desliga, para nao voltar sozinho depois.
		// No chao ele fica armado e vale na decolagem. Fora do piloto, o Read nao mexe no ataque: e este teste que desliga.
		if (m_Intent.m_bAttack && !frozen && !(pilot && m_Guide.IsGrounded()) && m_Guide.GetMode(assists.flightCamera && pilot) != ARC_EFlightMode.ATTACK)
			m_Intent.m_bAttack = false;
		if (!m_Guide.m_sUnlockedMsg.IsEmpty())
			m_Runtime.GetNotify().Show(ARC_Loc.T(m_Guide.m_sUnlockedMsg), 1.5);
		if (m_Guide.m_bTouchdownEvent)
			OnTouchdown(tm, vehicle);

		ARC_HeliActuator act = PickActuator(cfg);
		bool engage = m_Target.m_iAxes != 0 && act != null;
		m_Session.SetEngaged(engage, act, pilot);
		if (engage)
		{
			ApplyCollectiveMode(ctrl, cfg);
			m_Session.HoldEngagedState();
			m_Session.GetActuator().Apply(m_Target, tm, dt);
			if (!pilot)
				KeepEngineRunning(ctrl, m_Session.GetSim(), tm);
		}
		else if (!pilot && cfg.autopilotActuator == "AUTOHOVER" && ctrl && !ctrl.GetAutohoverEnabled())
			ctrl.SetAutohoverEnabled(true);   // plano C1: o piloto automatico e o autohover do jogo

		// mouse e camera
		m_Session.SetMouseTaken(pilot && assists.flightCamera);
		if (!m_Guide.IsGrounded())
			m_Session.RestoreWheelBrake();
		if (lockedCam && !m_Intent.m_bFreeLook && !m_Seats.IsPending())
			m_Session.LockHead(player, m_Intent.m_fAimYaw, m_Intent.m_fAimPitch);
		else
			m_Session.UnlockHead();

		UpdateHud(cfg, assists, tm, player, dt);
		Tune(tm);
	}

	//------------------------------------------------------------------------------------------------
	//! AER-03-T5: o piloto automatico segura orbita, pairar travado e voo reto (de ALT ou MANUAL).
	protected bool AutopilotHolds(ARC_Assists assists)
	{
		if (!assists.orbitAutopilot || m_Guide.IsGrounded())
			return false;
		return m_Session.IsEngaged() || m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT || m_Guide.m_eLock != ARC_ELock.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_HeliActuator PickActuator(ARC_CfgFlight cfg)
	{
		if (m_eState == ARC_EFlightState.AUTOPILOT)
		{
			if (cfg.autopilotActuator == "AUTOHOVER")
				return null;
			return m_AutoPhysics;
		}
		if (cfg.actuator == "PHYSICS")
			return m_Physics;
		return m_Stick;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnStateChanged(ARC_EFlightState from, ARC_EFlightState to, ARC_HeliTelemetry tm, IEntity player)
	{
		ARC_Log.Info("AER", string.Format("State %1 -> %2", typename.EnumToString(ARC_EFlightState, from), typename.EnumToString(ARC_EFlightState, to)));
		if (to == ARC_EFlightState.PILOT)
		{
			// volta ao piloto: mesmo modo, sem tranco (PIDs zerados, alvo atual)
			m_Stick.ResetLoops();
			if (m_Guide.m_eSpecial == ARC_EFlightMode.LEVEL)
				m_Guide.ClearSpecial();
			m_Guide.m_fSpeedWanted = Math.Max(0, tm.m_fFwdSpeed);
			m_Intent.InitAimFromCamera();
			m_sCritical = "";
		}
		else
			m_Session.UnlockHead();
		m_aAltHist.Clear();   // a queda de altura do alarme so conta dentro do piloto automatico
		m_Hud.Destroy();
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyCollectiveMode(HelicopterControllerComponent ctrl, ARC_CfgFlight cfg)
	{
		if (cfg.collectiveMode.IsEmpty() || !ctrl)
			return;
		ctrl.SetCollectiveMode(typename.StringToEnum(CollectiveMode, cfg.collectiveMode));
	}

	//------------------------------------------------------------------------------------------------
	//! P6: com o assento vazio o motor pode desligar; o piloto automatico o mantem ligado (padrao cinematico).
	protected void KeepEngineRunning(HelicopterControllerComponent ctrl, VehicleHelicopterSimulation sim, ARC_HeliTelemetry tm)
	{
		if (!ctrl || !sim || !tm.m_bRotorOk)
			return;
		if (!sim.EngineIsOn())
		{
			ctrl.ForceStartEngine();
			ARC_Log.Info("AER", "Autopilot: engine restarted");
		}
		sim.SetThrottle(1);
	}

	//------------------------------------------------------------------------------------------------
	// Teclas (QT-05)
	//------------------------------------------------------------------------------------------------
	protected void HandleKeys(InputManager im, ARC_CfgFlight cfg, ARC_Assists assists, ARC_HeliTelemetry tm, IEntity player, IEntity vehicle, float dt)
	{
		bool pilot = m_eState == ARC_EFlightState.PILOT;
		ARC_Notify notify = m_Runtime.GetNotify();

		// H: trava (curto = altitude, longo = pairar)
		if (pilot && assists.flightLocks)
			HandleLockKey(im, cfg, tm);
		else
			m_bLockDown = false;

		// N: orbita (era G, que no jogo abre o menu de radio VONMenu; usuario, 13/12, D-73)
		if (pilot && im.GetActionTriggered("ARC_AerOrbit"))
		{
			if (!assists.orbitAutopilot)
				notify.Show(ARC_Loc.T("aer.no_autopilot"));
			else if (m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT)
			{
				StopOrbit(cfg, assists, tm);
				// o usuario nao entendia o "ALTITUDE TRAVADA" que aparecia depois do segundo toque
				if (assists.flightLocks)
					notify.Show(ARC_Loc.T("aer.orbit_off_alt"), 2.5);
				else
					notify.Show(ARC_Loc.T("aer.orbit_off"), 2);
			}
			else
				StartOrbit(cfg, tm, vehicle);
		}
		// N fora do piloto (porta, passageiro): orbita no ponto mirado; com a orbita ativa, so muda o centro
		// (usuario, 13/12: redesignar o centro da porta da metralhadora)
		else if (!pilot && im.GetActionTriggered("ARC_AerOrbit") && !m_Guide.IsGrounded())   // no chao, a porta nao decola a aeronave
		{
			if (!assists.orbitAutopilot)
				notify.Show(ARC_Loc.T("aer.no_autopilot"));
			else
				StartOrbit(cfg, tm, vehicle);
		}

		// ajustes da orbita (qualquer assento)
		if (m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT && !ARC_FlightProbe.IsActive())
		{
			if (im.GetActionTriggered("ARC_AerOrbitDir"))
			{
				m_Guide.m_fOrbitDir = -m_Guide.m_fOrbitDir;
				ARC_Log.Info("AER", "Orbit direction " + m_Guide.m_fOrbitDir);
			}
			float agl = m_Guide.m_fOrbitAgl;
			float rad = m_Guide.m_fOrbitRadius;
			if (im.GetActionTriggered("ARC_AerOrbitUp"))
				agl += cfg.orbitAglStepM;
			if (im.GetActionTriggered("ARC_AerOrbitDown"))
				agl -= cfg.orbitAglStepM;
			if (im.GetActionTriggered("ARC_AerOrbitOut"))
				rad += cfg.orbitRadiusStepM;
			if (im.GetActionTriggered("ARC_AerOrbitIn"))
				rad -= cfg.orbitRadiusStepM;
			agl = Math.Clamp(agl, cfg.orbitAglMinM, cfg.orbitAglMaxM);
			rad = Math.Clamp(rad, cfg.orbitRadiusMinM, cfg.orbitRadiusMaxM);
			if (agl != m_Guide.m_fOrbitAgl || rad != m_Guide.m_fOrbitRadius)
			{
				m_Guide.m_fOrbitAgl = agl;
				m_Guide.m_fOrbitRadius = rad;
				notify.Show(string.Format(ARC_Loc.T("aer.mode_orbit"), Math.Round(rad), Math.Round(agl)), 2);
			}
		}

		// U: proximo assento; Y: volta ao piloto
		if (im.GetActionTriggered("ARC_AerSeat"))
			NextSeat(cfg, assists, player, vehicle);
		if (!pilot && im.GetActionTriggered("ARC_AerPilot"))
		{
			HelicopterControllerComponent ctrl = m_Session.GetController();
			if (ctrl)
				m_Seats.SwitchTo(player, ctrl.GetPilotCompartmentSlot(), cfg.seatSwitch);
		}

		// J: pouso automatico
		if (im.GetActionTriggered("ARC_AerAutoLand"))
		{
			if (!assists.assistedLanding)
				return;
			if (m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND)
				CancelAutoland(assists, tm);
			else
				StartAutoland(cfg, tm, vehicle);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void HandleLockKey(InputManager im, ARC_CfgFlight cfg, ARC_HeliTelemetry tm)
	{
		bool down = im.GetActionValue("ARC_AerLock") > 0.5;
		float now = ARC_Util.Now();
		if (down && !m_bLockDown)
		{
			m_bLockDown = true;
			m_fLockDownAt = now;
			m_bLockConsumed = false;
		}
		else if (down && !m_bLockConsumed && now - m_fLockDownAt >= cfg.lockLongPressSec)
		{
			m_bLockConsumed = true;
			if (m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT || m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND)
				m_Guide.ClearSpecial();
			m_Guide.SetHoverLock(tm);
			ARC_Log.Info("AER", "Hover lock on");
		}
		else if (!down && m_bLockDown)
		{
			m_bLockDown = false;
			if (!m_bLockConsumed)
			{
				if (m_Guide.m_eLock == ARC_ELock.NONE)
				{
					m_Guide.SetAltLock(tm);
					ARC_Log.Info("AER", "Altitude lock on");
				}
				else
				{
					m_Guide.ClearLock(tm);
					ARC_Log.Info("AER", "Lock off");
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Orbita (E5)
	//------------------------------------------------------------------------------------------------
	protected void StartOrbit(ARC_CfgFlight cfg, ARC_HeliTelemetry tm, IEntity vehicle)
	{
		ARC_AimResult aim = ARC_AimPoint.Compute(cfg.orbitMarkRangeM);
		vector center;
		bool ok = aim && aim.m_bHit;
		// da porta, o raio sai da camera ao lado do casco: um acerto na propria aeronave (metralhadora, porta) nao vale
		if (ok && (aim.m_HitEntity == vehicle || aim.m_Vehicle == vehicle || aim.m_fDistance < 30))
			ok = false;
		if (ok)
			center = aim.m_vPos;
		else
		{
			string label;
			ok = ARC_MapMarkers.GetPlayerMarker(center, label);
			if (ok)
				center[1] = GetGame().GetWorld().GetSurfaceY(center[0], center[2]);
		}
		if (!ok)
		{
			m_Runtime.GetNotify().Show(ARC_Loc.T("aer.orbit_no_point"));
			return;
		}
		if (m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT)
		{
			m_Guide.RecenterOrbit(center);
			m_Runtime.GetNotify().Show(ARC_Loc.T("aer.orbit_moved"), 2);
			ARC_Log.Info("AER", string.Format("Orbit recenter center=%1", center));
			return;
		}
		if (m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND)
			m_Lz.Cancel();
		m_Guide.StartOrbit(center, ARC_SeatSwitcher.OrbitDirFor(vehicle), cfg, tm);
		ARC_Log.Info("AER", string.Format("Orbit start center=%1 radius=%2 agl=%3 dir=%4", center, m_Guide.m_fOrbitRadius, m_Guide.m_fOrbitAgl, m_Guide.m_fOrbitDir));
	}

	//------------------------------------------------------------------------------------------------
	//! Sai da orbita: trava de altitude (com flightLocks); senao MANUAL ou, sem camera, voo vanilla.
	protected void StopOrbit(ARC_CfgFlight cfg, ARC_Assists assists, ARC_HeliTelemetry tm)
	{
		m_Guide.ClearSpecial();
		if (assists.flightLocks)
			m_Guide.SetAltLock(tm);
		else
			m_Guide.ClearLock(tm);
		m_Guide.m_fSpeedWanted = Math.Max(0, tm.m_fFwdSpeed);
		ARC_Log.Info("AER", "Orbit stop");
	}

	//------------------------------------------------------------------------------------------------
	protected void NextSeat(ARC_CfgFlight cfg, ARC_Assists assists, IEntity player, IEntity vehicle)
	{
		if (m_Seats.IsPending())
			return;
		HelicopterControllerComponent ctrl = m_Session.GetController();
		if (!ctrl)
			return;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(player.FindComponent(CompartmentAccessComponent));
		if (!access)
			return;
		bool pilot = m_eState == ARC_EFlightState.PILOT;
		// so sai do piloto se ha algo para o piloto automatico segurar
		if (pilot)
		{
			if (!assists.orbitAutopilot)
			{
				m_Runtime.GetNotify().Show(ARC_Loc.T("aer.no_autopilot"));
				return;
			}
			if (!m_Session.IsEngaged() && m_Guide.m_eSpecial != ARC_EFlightMode.ORBIT && m_Guide.m_eLock == ARC_ELock.NONE)
			{
				m_Runtime.GetNotify().Show(ARC_Loc.T("aer.no_autopilot"));
				return;
			}
			m_Session.UnlockHead();   // antes de sair do piloto (evita brigar com ARC_TurretAim)
		}
		BaseCompartmentSlot next = ARC_SeatSwitcher.NextSeat(vehicle, access.GetCompartment(), ctrl.GetPilotCompartmentSlot());
		if (next)
			m_Seats.SwitchTo(player, next, cfg.seatSwitch);
	}

	//------------------------------------------------------------------------------------------------
	// Pouso (E4)
	//------------------------------------------------------------------------------------------------
	protected void StartAutoland(ARC_CfgFlight cfg, ARC_HeliTelemetry tm, IEntity vehicle)
	{
		m_Guide.StartAutoland(tm);
		float rotor = 7;
		VehicleHelicopterSimulation sim = m_Session.GetSim();
		if (sim && sim.RotorCount() > 0)
			rotor = sim.RotorGetRadius(0);
		m_Lz.Start(tm.m_vPos, cfg.autoLandRadiusM, vehicle, rotor);
		ARC_Log.Info("AER", "Autoland search start");
	}

	//------------------------------------------------------------------------------------------------
	//! J de novo (ou sem lugar): pairar no lugar com flightLocks; senao solta com autohover.
	protected void CancelAutoland(ARC_Assists assists, ARC_HeliTelemetry tm)
	{
		m_Lz.Cancel();
		m_Guide.ClearSpecial();
		if (assists.flightLocks)
			m_Guide.SetHoverLock(tm);
		else if (!assists.flightCamera)
			m_bReleaseRequested = true;   // aplicado pelo DoTick, fora do passo
		ARC_Log.Info("AER", "Autoland cancelled");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnTouchdown(ARC_HeliTelemetry tm, IEntity vehicle)
	{
		m_Guide.m_bTouchdownEvent = false;
		m_Session.SetWheelBrake(true);
		ARC_Log.Info("AER", string.Format("Touchdown vs=%1 slope=%2", m_Guide.m_fTouchdownVs, m_sSlopeWarn));
		m_Runtime.GetNotify().Show(ARC_Loc.T("aer.landed"), 2);
	}

	//------------------------------------------------------------------------------------------------
	//! Trabalho lento a 5 Hz: busca do pouso, inclinacao sob a aeronave; a 2 Hz: alarme do piloto automatico.
	protected void StepSlow(ARC_CfgFlight cfg, ARC_Assists assists, ARC_HeliTelemetry tm, IEntity vehicle, float dt)
	{
		m_fSlowAcc += dt;
		if (m_fSlowAcc >= 0.2)
		{
			m_fSlowAcc = 0;
			if (m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND && m_Lz.IsRunning())
			{
				m_Lz.Step(cfg.landTracesPerTick, cfg.maxSlopeDeg);
				if (m_Lz.IsDone())
				{
					m_Guide.SetLandPoint(m_Lz.GetResult());
					ARC_Log.Info("AER", string.Format("Autoland point %1 found in %2 ms", m_Lz.GetResult(), m_Lz.GetElapsedMs()));
					m_Lz.Cancel();
				}
				else if (m_Lz.IsFailed())
				{
					ARC_Log.Info("AER", string.Format("Autoland: no landing zone (%1 ms)", m_Lz.GetElapsedMs()));
					m_Runtime.GetNotify().Show(ARC_Loc.T("aer.no_lz"));
					CancelAutoland(assists, tm);
				}
			}
			m_sSlopeWarn = "";
			bool landingMode = m_Guide.m_eSpecial == ARC_EFlightMode.LANDING || (m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND && m_Guide.m_eAutoPhase == ARC_EAutoLandPhase.DESCEND);
			if (landingMode && tm.m_fAgl < cfg.gpiAglM)
			{
				float slope;
				bool water;
				if (m_Lz.SlopeUnder(vehicle, tm.m_vPos, slope, water))
				{
					if (water)
						m_sSlopeWarn = ARC_Loc.T("aer.water");
					else if (slope > cfg.maxSlopeDeg)
						m_sSlopeWarn = ARC_Loc.T("aer.slope");
				}
			}
		}

		m_fAlarmAcc += dt;
		if (m_fAlarmAcc >= 0.5)
		{
			m_fAlarmAcc = 0;
			CheckAlarm(cfg, tm, vehicle);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! AER-03-T6: dano critico, rotor destruido ou queda > 20 m em 3 s com o piloto automatico.
	protected void CheckAlarm(ARC_CfgFlight cfg, ARC_HeliTelemetry tm, IEntity vehicle)
	{
		m_aAltHist.Insert(tm.m_fAsl);
		while (m_aAltHist.Count() > 7)
			m_aAltHist.RemoveOrdered(0);
		if (m_eState != ARC_EFlightState.AUTOPILOT)
		{
			m_sCritical = "";
			return;
		}
		bool critical = !tm.m_bRotorOk;
		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.GetDamageManager(vehicle);
		if (dmg && dmg.GetHealthScaled() < cfg.criticalHealth)
			critical = true;
		bool descending = m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND || m_Guide.m_eSpecial == ARC_EFlightMode.LANDING;
		if (!descending && m_aAltHist.Count() >= 7 && m_aAltHist[0] - tm.m_fAsl > 20)
			critical = true;
		if (critical)
		{
			if (m_sCritical.IsEmpty())
				ARC_Log.Warn("AER", "Autopilot critical alarm");
			m_sCritical = string.Format(ARC_Loc.T("aer.critical"), "Y");
		}
		else
			m_sCritical = "";
	}

	//------------------------------------------------------------------------------------------------
	// HUD
	//------------------------------------------------------------------------------------------------
	protected void UpdateHud(ARC_CfgFlight cfg, ARC_Assists assists, ARC_HeliTelemetry tm, IEntity player, float dt)
	{
		if (!m_Hud.IsCreated())
			m_Hud.Create();
		bool pilot = m_eState == ARC_EFlightState.PILOT;
		ARC_EFlightMode mode = m_Guide.GetMode(assists.flightCamera && pilot);

		// retículas: so no piloto com o voo pela camera
		vector cam[4];
		GetGame().GetWorld().GetCurrentCamera(cam);
		vector wanted = ARC_FlightIntent.DirOf(m_Intent.GuideYaw(), m_Intent.GuidePitch());
		vector real = tm.m_vFwd;
		bool attack = mode == ARC_EFlightMode.ATTACK;
		if (!attack && tm.m_vVel.Length() > 3)
			real = tm.m_vVel.Normalized();   // no ataque, a cruz e o nariz (onde as armas fixas apontam)
		m_Hud.UpdateReticles(pilot && assists.flightCamera && mode != ARC_EFlightMode.NONE, cam[3], wanted, m_Intent.m_bFreeLook, tm.m_vPos, real, attack);

		string line = "";
		if (pilot && mode != ARC_EFlightMode.NONE)
			line = string.Format(ARC_Loc.T("aer.hud_line"), Math.Round(m_Guide.m_fSpeedWanted * 3.6), Math.Round(tm.m_fHorizSpeed * 3.6), Math.Round(tm.m_fAgl));
		string modeText = ModeText(mode, tm);
		if ((!tm.m_bEngineOn || !tm.m_bRotorOk) && m_Target.m_iAxes != 0)
			modeText = ARC_Loc.T("aer.no_power");   // o atuador nao aplica nada sem potencia
		m_Hud.UpdateLine(line, modeText);

		string warn = m_sSlopeWarn;
		if (warn.IsEmpty() && m_Guide.m_bLowAlt)
			warn = ARC_Loc.T("aer.low_alt");
		m_Hud.UpdateWarn(warn, dt);

		// indicador de pouso: abaixo de gpiAglM, jogador no piloto, qualquer assistencia ligada
		bool showGpi = pilot && tm.m_fAgl < cfg.gpiAglM && !m_Guide.IsGrounded();
		bool tooFast = tm.m_fAgl < cfg.finalAglM && -tm.m_fVSpeed > cfg.finalMaxDescentMs;
		m_Hud.UpdateGpi(showGpi, tm.m_fAgl, tm.m_fVSpeed, tooFast);

		m_Hud.UpdateCritical(m_sCritical);

		bool marker = false;
		vector markerPos;
		if (m_Guide.m_eSpecial == ARC_EFlightMode.ORBIT)
		{
			marker = true;
			markerPos = m_Guide.m_vOrbitCenter;
		}
		else if (m_Guide.m_eSpecial == ARC_EFlightMode.AUTOLAND && m_Guide.m_eAutoPhase != ARC_EAutoLandPhase.SEARCH)
		{
			marker = true;
			markerPos = m_Guide.m_vLandPoint;
		}
		m_Hud.UpdateMarker(marker, markerPos, tm.m_vPos);

	}

	//------------------------------------------------------------------------------------------------
	protected string ModeText(ARC_EFlightMode mode, ARC_HeliTelemetry tm)
	{
		switch (mode)
		{
			case ARC_EFlightMode.MANUAL: return ARC_Loc.T("aer.mode_manual");
			case ARC_EFlightMode.ALT_LOCK: return string.Format(ARC_Loc.T("aer.lock_alt"), Math.Round(m_Guide.GetAltLock()), Math.Round(tm.m_fAsl));
			case ARC_EFlightMode.HOVER_LOCK: return string.Format(ARC_Loc.T("aer.lock_hover"), Math.Round(m_Guide.GetAltLock()), Math.Round(tm.m_fAsl));
			case ARC_EFlightMode.LANDING: return ARC_Loc.T("aer.mode_landing");
			case ARC_EFlightMode.AUTOLAND: return ARC_Loc.T("aer.mode_autoland");
			case ARC_EFlightMode.ORBIT: return string.Format(ARC_Loc.T("aer.mode_orbit"), Math.Round(m_Guide.m_fOrbitRadius), Math.Round(m_Guide.m_fOrbitAgl));
			case ARC_EFlightMode.LEVEL: return ARC_Loc.T("aer.mode_level");
			case ARC_EFlightMode.ATTACK: return ARC_Loc.T("aer.mode_attack");
		}
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! AER-01-T7: log de ajuste a 4 Hz com logging.aer = DEBUG.
	protected void Tune(ARC_HeliTelemetry tm)
	{
		if (!ARC_Log.IsDebug("AER"))
			return;
		float now = ARC_Util.Now();
		if (now < m_fNextTune)
			return;
		m_fNextTune = now + 0.25;
		ARC_EFlightMode mode = m_Guide.GetMode(true);
		string outStr = "-";
		ARC_HeliActuator act = m_Session.GetActuator();
		if (act)
			outStr = act.DescribeOut();
		string aimStr = string.Format(" aim=%1/%2 mouse=%3,%4 free=%5 lockedCam=%6", Math.Round(m_Intent.m_fAimYaw), Math.Round(m_Intent.m_fAimPitch),
			Math.Round(m_Intent.m_fLogMouseX * 100) / 100, Math.Round(m_Intent.m_fLogMouseY * 100) / 100, m_Intent.m_bFreeLook, m_Intent.m_bLogLockedCam);
		ARC_Log.Debug("AER", string.Format("Tune mode=%1 state=%2 yawErr=%3 yawRate=%4/%5 pitch=%6/%7 roll=%8/%9",
			typename.EnumToString(ARC_EFlightMode, mode), typename.EnumToString(ARC_EFlightState, m_eState),
			Math.Round(ARC_FlightMath.Wrap180(m_Target.m_fYaw - tm.m_fYaw)), Math.Round(m_Target.m_fYawRate), Math.Round(tm.m_fYawRate),
			Math.Round(m_Stick.m_fPitchTarget), Math.Round(tm.m_fPitch), Math.Round(m_Stick.m_fRollTarget), Math.Round(tm.m_fRoll))
			+ string.Format(" fwd=%1/%2 lat=%3/%4 vs=%5/%6 agl=%7 axes=%8 out=%9",
			Math.Round(vector.Dot(m_Target.m_vHorizVel, tm.m_vFwdFlat) * 10) / 10, Math.Round(tm.m_fFwdSpeed * 10) / 10,
			Math.Round(vector.Dot(m_Target.m_vHorizVel, tm.m_vRightFlat) * 10) / 10, Math.Round(tm.m_fLatSpeed * 10) / 10,
			Math.Round(m_Target.m_fVSpeed * 10) / 10, Math.Round(tm.m_fVSpeed * 10) / 10, Math.Round(tm.m_fAgl * 10) / 10, m_Target.m_iAxes, outStr) + aimStr);
		m_Intent.m_fLogMouseX = 0;
		m_Intent.m_fLogMouseY = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Ganchos (ARC_Hooks.c, D-49)
	//------------------------------------------------------------------------------------------------
	//! Depois do super de SCR_HelicopterControllerComponent.OnPrepareControls().
	static void StaticPrepareControls(HelicopterControllerComponent ctrl)
	{
		if (!s_Instance)
			return;
		s_Instance.OnPrepareControls(ctrl);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPrepareControls(HelicopterControllerComponent ctrl)
	{
		if (!m_Session.IsEngaged() || ctrl != m_Session.GetController() || m_eState != ARC_EFlightState.PILOT)
			return;
		ARC_CfgFlight cfg = m_Runtime.GetConfig().flight;
		ApplyCollectiveMode(ctrl, cfg);   // depois do super, que reaplica o modo das configuracoes
		if (cfg.writePoint != "HELI")
			return;
		ARC_HeliActuator act = m_Session.GetActuator();
		if (act)
			act.Write(GetGame().GetInputManager());
	}

	//------------------------------------------------------------------------------------------------
	//! Depois do super de SCR_CharacterControllerComponent.OnPrepareControls (so com flight.writePoint = CHAR).
	static void StaticCharPrepare(IEntity owner, ActionManager am, bool player)
	{
		if (!s_Instance || !player)
			return;
		s_Instance.OnCharPrepare(owner, am);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCharPrepare(IEntity owner, ActionManager am)
	{
		if (!m_Session.IsEngaged() || m_eState != ARC_EFlightState.PILOT)
			return;
		if (m_Runtime.GetConfig().flight.writePoint != "CHAR")
			return;
		if (owner != SCR_PlayerController.GetLocalControlledEntity())
			return;
		ARC_HeliActuator act = m_Session.GetActuator();
		if (act)
			act.Write(am);
	}

	//------------------------------------------------------------------------------------------------
	//! AER-04-T4: antes do super de ProcessCollision. Toque leve da aeronave da sessao nao causa dano.
	static void StaticBeforeCollision(SCR_VehicleDamageManagerComponent dmg, SCR_CollisionDamageContainer collision)
	{
		if (!s_Instance || !dmg || !collision)
			return;
		s_Instance.OnBeforeCollision(dmg, collision);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBeforeCollision(SCR_VehicleDamageManagerComponent dmg, SCR_CollisionDamageContainer collision)
	{
		if (!m_Session.IsActive() || dmg.GetOwner() != m_Session.GetVehicle())
			return;
		ARC_CfgFlight cfg = m_Runtime.GetConfig().flight;
		if (!cfg.touchHook || cfg.touchToleranceMs <= 0 || !m_Runtime.GetSettings().assists.assistedLanding)
			return;
		// velocidade antes do contato = a do ultimo quadro da telemetria (relativa ao chao)
		ARC_HeliTelemetry tm = m_Session.m_Tm;
		if (!tm.m_bValid)
			return;
		float speed = tm.m_vVel.Length();
		if (collision.m_bOtherIsDynamic && collision.m_Other && collision.m_Other.GetPhysics())
			speed = (tm.m_vVel - collision.m_Other.GetPhysics().GetVelocity()).Length();
		if (speed > cfg.touchToleranceMs)
			return;
		collision.m_fDamageShare = 0;
		ARC_Log.Debug("AER", string.Format("Touch tolerated speed=%1", speed));
	}
}
