//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_HeliSession.c
// Requisitos: AER-T3 (fase-2/E1), D-51 ("acompanhar nao e engatar")
// Sessao do jogador com uma aeronave. Acquire so acompanha (telemetria, HUD). O estado vanilla so muda quando
// um modo assume eixos (engate). Tudo o que muda volta na soltura, nesta ordem: o atuador para de escrever,
// escala do rotor = 1, destrava os controles, freio ao valor guardado, mouse pela configuracao do jogador,
// limites da cabeca desfeitos; autohover ligado se a aeronave estiver no ar (vazia so se a E0/P6 aprovar).
//------------------------------------------------------------------------------------------------
class ARC_HeliSession : ARC_VehicleControlBase
{
	protected HelicopterControllerComponent m_Ctrl;
	protected VehicleHelicopterSimulation m_Sim;
	ref ARC_HeliTelemetry m_Tm = new ARC_HeliTelemetry();

	protected bool m_bEngaged;
	protected bool m_bMouseTaken;
	protected bool m_bHeadLocked;
	protected bool m_bBrakeSaved;
	protected bool m_bBrakeOrig;
	protected IEntity m_HeadOwner;       // personagem cujos limites da cabeca foram mudados
	protected ARC_HeliActuator m_Actuator;
	protected string m_sReleaseReason = "exit";
	protected bool m_bKeepBrake;          // soltura com a aeronave pousada: o freio do toque fica
	protected static IEntity s_KeptBrakeVehicle;   // aeronave que ficou com o freio do toque (valor original abaixo)
	protected static bool s_bKeptBrakeOrig;

	//------------------------------------------------------------------------------------------------
	HelicopterControllerComponent GetController() { return m_Ctrl; }
	VehicleHelicopterSimulation GetSim() { return m_Sim; }
	bool IsEngaged() { return m_bEngaged; }
	ARC_HeliActuator GetActuator() { return m_Actuator; }

	//------------------------------------------------------------------------------------------------
	void SetReleaseReason(string reason) { m_sReleaseReason = reason; }

	//------------------------------------------------------------------------------------------------
	void SetKeepBrake(bool keep) { m_bKeepBrake = keep; }

	//------------------------------------------------------------------------------------------------
	override protected void OnAcquire(IEntity vehicle)
	{
		m_Ctrl = HelicopterControllerComponent.Cast(vehicle.FindComponent(HelicopterControllerComponent));
		if (m_Ctrl)
			m_Sim = m_Ctrl.GetSimulation();
		m_Tm.Reset();
		Disengage();
		m_sReleaseReason = "exit";
		// freio deixado por uma sessao anterior pousada: volta ao valor original na decolagem
		if (vehicle == s_KeptBrakeVehicle && m_Ctrl)
		{
			m_bBrakeSaved = true;
			m_bBrakeOrig = s_bKeptBrakeOrig;
		}
		s_KeptBrakeVehicle = null;
		string scope = ARC_Runtime.Get().GetConfig().flight.scope;
		ARC_Log.Info("AER", string.Format("Session acquired: %1 scope=%2", PrefabName(vehicle), scope));
	}

	//------------------------------------------------------------------------------------------------
	static string PrefabName(IEntity e)
	{
		if (!e || !e.GetPrefabData())
			return "?";
		return e.GetPrefabData().GetPrefabName();
	}

	//------------------------------------------------------------------------------------------------
	//! Telemetria do quadro.
	void UpdateTelemetry(float dt)
	{
		m_Tm.Update(m_Vehicle, m_Sim, dt);
	}

	//------------------------------------------------------------------------------------------------
	//! Liga ou desliga o engate (modo com eixos) e troca o atuador quando muda.
	void SetEngaged(bool engaged, ARC_HeliActuator actuator, bool pilotIsPlayer)
	{
		if (engaged && (!m_bEngaged || actuator != m_Actuator))
		{
			if (m_Actuator && m_Actuator != actuator)
				m_Actuator.End();
			m_Actuator = actuator;
			if (m_Actuator && !m_Actuator.IsBegun())
				m_Actuator.Begin(m_Vehicle, m_Ctrl, m_Sim, pilotIsPlayer);
			if (!m_bEngaged)
				ARC_Log.Debug("AER", "Session engaged actuator=" + actuator.GetName());
			m_bEngaged = true;
		}
		else if (!engaged && m_bEngaged)
		{
			Disengage();
			ARC_Log.Debug("AER", "Session disengaged");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Disengage()
	{
		if (m_Actuator)
			m_Actuator.End();
		m_Actuator = null;
		m_bEngaged = false;
	}

	//------------------------------------------------------------------------------------------------
	//! A cada quadro com o engate: o vanilla reaplica o autohover pela tecla C; a sessao o mantem desligado.
	void HoldEngagedState()
	{
		if (!m_bEngaged || !m_Ctrl)
			return;
		if (m_Ctrl.GetAutohoverEnabled())
			m_Ctrl.SetAutohoverEnabled(false);
	}

	//------------------------------------------------------------------------------------------------
	//! Mouse fora do ciclico: so com flightCamera e no piloto; reafirmado a cada quadro (o vanilla reaplica
	//! a opcao em SCR_PlayerController.SetGameUserSettings).
	void SetMouseTaken(bool take)
	{
		if (take)
		{
			CharacterControllerComponent.SetMouseControlAircraft(false);
			m_bMouseTaken = true;
		}
		else if (m_bMouseTaken)
		{
			RestoreMouse();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Volta pela configuracao do jogador, como SCR_PlayerController.c:281-282 (nunca por valor guardado).
	static void RestoreMouseFromSettings()
	{
		bool mouse = true;
		BaseContainer gs = GetGame().GetGameUserSettings().GetModule("SCR_GameplaySettings");
		if (gs)
			gs.Get("m_bMouseControlAircraft", mouse);
		CharacterControllerComponent.SetMouseControlAircraft(mouse);
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreMouse()
	{
		RestoreMouseFromSettings();
		m_bMouseTaken = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Camera presa no mundo (P7, QT-06): limites da cabeca com minimo = maximo, como ARC_TurretAim.c:243.
	void LockHead(IEntity player, float aimYaw, float aimPitch)
	{
		CharacterHeadAimingComponent head = HeadOf(player);
		if (!head)
			return;
		float lookYaw = Math.Clamp(ARC_FlightMath.Wrap180(aimYaw - m_Tm.m_fYaw), -170, 170);
		float lookPitch = Math.Clamp(aimPitch - m_Tm.m_fPitch, -80, 80);
		head.SetLimitAnglesOverride(lookPitch, lookPitch, lookYaw, lookYaw);
		m_bHeadLocked = true;
		m_HeadOwner = player;
	}

	//------------------------------------------------------------------------------------------------
	void UnlockHead()
	{
		if (!m_bHeadLocked)
			return;
		CharacterHeadAimingComponent head = HeadOf(m_HeadOwner);
		if (head)
			head.ResetLimitAnglesOverride();
		m_bHeadLocked = false;
		m_HeadOwner = null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsHeadLocked() { return m_bHeadLocked; }

	//------------------------------------------------------------------------------------------------
	static CharacterHeadAimingComponent HeadOf(IEntity player)
	{
		if (!player)
			return null;
		return CharacterHeadAimingComponent.Cast(player.FindComponent(CharacterHeadAimingComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Freio de rodas persistente no toque (E4); o valor original volta na soltura.
	void SetWheelBrake(bool on)
	{
		if (!m_Ctrl || !m_Sim || m_Sim.LandingGearGetType() != LandingGearType.WHEEL)
			return;
		if (!m_bBrakeSaved)
		{
			m_bBrakeOrig = m_Ctrl.GetPersistentWheelBrake();
			m_bBrakeSaved = true;
		}
		m_Ctrl.SetPersistentWheelBrake(on);
	}

	//------------------------------------------------------------------------------------------------
	//! Decolou depois do toque: o freio volta ao valor guardado.
	void RestoreWheelBrake()
	{
		if (!m_bBrakeSaved || !m_Ctrl)
			return;
		m_Ctrl.SetPersistentWheelBrake(m_bBrakeOrig);
		m_bBrakeSaved = false;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnRelease(IEntity vehicle)
	{
		bool wasEngaged = m_bEngaged;
		Disengage();
		if (vehicle && m_Ctrl)
		{
			if (m_bBrakeSaved && !m_bKeepBrake)
				m_Ctrl.SetPersistentWheelBrake(m_bBrakeOrig);
			else if (m_bBrakeSaved && m_bKeepBrake)
			{
				s_KeptBrakeVehicle = vehicle;
				s_bKeptBrakeOrig = m_bBrakeOrig;
			}
			if (wasEngaged)
			{
				IEntity player = SCR_PlayerController.GetLocalControlledEntity();
				PilotCompartmentSlot pilot = m_Ctrl.GetPilotCompartmentSlot();
				bool playerIsPilot = pilot && player && pilot.GetOccupant() == player;
				bool empty = !pilot || !pilot.GetOccupant();
				bool inAir = m_Tm.m_bValid && m_Tm.m_fAgl > 2;
				if (inAir && (playerIsPilot || (empty && ARC_Runtime.Get().GetConfig().flight.emptyAutohover)))
					m_Ctrl.SetAutohoverEnabled(true);
			}
		}
		m_bBrakeSaved = false;
		m_bKeepBrake = false;
		if (m_bMouseTaken)
			RestoreMouse();
		UnlockHead();
		ARC_Log.Info("AER", "Session released: " + m_sReleaseReason);
		m_Ctrl = null;
		m_Sim = null;
		m_Tm.Reset();
	}
}
