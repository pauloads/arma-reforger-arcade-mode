// ArcadeSkirmish - ARC_Drive.c
// Requisitos: LEG-T4 (EM F1). Port fiel de CLD_RIS_Drive.c (trocas mecanicas: prefixo, contexto/acoes, INVERT_STEERING do ARC_Config).
// CLD RIS - Dirigir o veiculo sozinho a partir do posto de artilheiro (estilo Arma 3)
// Funciona quando voce esta numa torre/arma e o banco do motorista esta VAZIO.
// W acelera, S freia / da re, A e D viram. Sem teclas o veiculo vai parando.

class ARC_Drive
{
	// Port: as constantes de ajuste vem do ARC_Config (EM secao 4), com os mesmos valores padrao.
	void ARC_Drive()
	{
		ARC_Config cfg = ARC_Runtime.Get().GetConfig();
		INVERT_STEERING = cfg.drive.invertSteering;
	}

	// Se as rodas virarem para o lado errado, troque para true
	protected bool INVERT_STEERING = false;

	static const int STATE_OFF = 0;
	static const int STATE_ON = 1;
	static const int STATE_STARTED = 2;	// acabou de entrar no modo (para mostrar a dica)

	protected IEntity m_Vehicle;
	protected bool m_bActive;
	protected int m_iGear = 2;
	protected int m_iNextShift;

	//------------------------------------------------------------------------------------------------
	int Update(IEntity player, InputManager im)
	{
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(player);
		if (!vehicle || !CanDrive(player, vehicle))
		{
			Release();
			return STATE_OFF;
		}

		int state = STATE_ON;
		if (vehicle != m_Vehicle || !m_bActive)
		{
			Release();
			m_Vehicle = vehicle;
			m_iGear = 2;
			state = STATE_STARTED;
		}

		m_bActive = true;
		im.ActivateContext("ARC_LegDriveContext");

		float throttleIn = im.GetActionValue("ARC_LegDrvFwd") - im.GetActionValue("ARC_LegDrvBack");
		float steer = im.GetActionValue("ARC_LegDrvRight") - im.GetActionValue("ARC_LegDrvLeft");
		if (INVERT_STEERING)
			steer = -steer;

		// W/A/S/D tambem giram a torre pelo teclado: tenta anular isso enquanto dirige
		im.SetActionValue("TurretRotateUp", 0);
		im.SetActionValue("TurretRotateDown", 0);
		im.SetActionValue("TurretRotateLeft", 0);
		im.SetActionValue("TurretRotateRight", 0);

		Apply(vehicle, throttleIn, steer);
		return state;
	}

	//------------------------------------------------------------------------------------------------
	bool IsActive()
	{
		return m_bActive;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanDrive(IEntity player, IEntity vehicle)
	{
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(player.FindComponent(CompartmentAccessComponent));
		if (!access)
			return false;

		BaseCompartmentSlot mySlot = access.GetCompartment();
		if (!mySlot || mySlot.GetType() != ECompartmentType.TURRET)
			return false;

		// helicopteros: nao
		if (vehicle.FindComponent(VehicleHelicopterSimulation))
			return false;

		BaseVehicleControllerComponent controller = BaseVehicleControllerComponent.Cast(vehicle.FindComponent(BaseVehicleControllerComponent));
		if (!controller)
			return false;

		PilotCompartmentSlot pilot = controller.GetPilotCompartmentSlot();
		if (!pilot || pilot.GetOccupant())
			return false;

		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.GetDamageManager(vehicle);
		if (dmg && dmg.IsDestroyed())
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Apply(IEntity vehicle, float throttleIn, float steer)
	{
		BaseVehicleControllerComponent controller = BaseVehicleControllerComponent.Cast(vehicle.FindComponent(BaseVehicleControllerComponent));
		if (!controller)
			return;

		// velocidade para frente (m/s, negativa = de re)
		float forwardSpeed;
		Physics phys = vehicle.GetPhysics();
		if (phys)
		{
			vector mat[4];
			vehicle.GetWorldTransform(mat);
			forwardSpeed = vector.Dot(phys.GetVelocity(), mat[2]);
		}

		bool pressing = throttleIn != 0 || steer != 0;
		if (pressing && !controller.IsEngineOn())
			controller.ForceStartEngine();

		float throttle;
		float brake;
		if (throttleIn > 0)
		{
			if (forwardSpeed < -0.5)
				brake = 1;
			else
			{
				throttle = throttleIn;
				if (m_iGear < 2)
					m_iGear = 2;
			}
		}
		else if (throttleIn < 0)
		{
			if (forwardSpeed > 0.5)
				brake = 1;
			else
			{
				throttle = 0.7;
				m_iGear = 0;	// re
			}
		}
		else
		{
			brake = 0.15;	// sem tecla: vai parando
		}

		bool handbrake = !pressing && Math.AbsFloat(forwardSpeed) < 0.5;

		CarControllerComponent car = CarControllerComponent.Cast(controller);
		if (car)
		{
			VehicleWheeledSimulation sim = car.GetSimulation();
			if (!sim)
				return;

			car.SetPersistentHandBrake(false);
			AutoShift(sim.EngineGetRPM(), sim.EngineGetRPMPeakPower(), sim.EngineGetRPMPeakTorque(), sim.GearboxGearsCount());
			if (sim.GetGear() != m_iGear)
				sim.SetGear(m_iGear);

			sim.SetClutch(1);
			sim.SetThrottle(throttle);
			sim.SetSteering(steer);
			sim.SetBreak(brake, handbrake);
			return;
		}

		TrackedControllerComponent tracked = TrackedControllerComponent.Cast(controller);
		if (tracked)
		{
			VehicleTrackedSimulation tsim = tracked.GetSimulation();
			if (!tsim)
				return;

			// esteira: girar parado precisa de um pouco de acelerador
			if (steer != 0 && throttle == 0 && brake < 1)
			{
				throttle = 0.5;
				brake = 0;
				if (m_iGear < 2 && m_iGear != 0)
					m_iGear = 2;
			}

			AutoShift(tsim.EngineGetRPM(), tsim.EngineGetRPMPeakPower(), tsim.EngineGetRPMPeakTorque(), tsim.GearboxGearsCount());
			if (tsim.GetGear() != m_iGear)
				tsim.SetGear(m_iGear);

			tsim.SetClutch(1);
			tsim.SetThrottle(throttle);
			float signedThrottle = throttle;
			if (m_iGear == 0)
				signedThrottle = -throttle;
			tsim.SetInputs(steer, signedThrottle);
			tsim.SetBreak(brake, handbrake);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Cambio automatico simples (marcha 0 = re, 1 = neutro, 2+ = frente)
	protected void AutoShift(float rpm, float rpmPower, float rpmTorque, int gearCount)
	{
		if (m_iGear < 2)
			return;

		int now = System.GetTickCount();
		if (now < m_iNextShift)
			return;

		if (rpm > rpmPower && m_iGear < gearCount - 1)
		{
			m_iGear++;
			m_iNextShift = now + 900;
		}
		else if (rpm < rpmTorque * 0.6 && m_iGear > 2)
		{
			m_iGear--;
			m_iNextShift = now + 900;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Saiu do modo: solta o acelerador e puxa o freio de mao
	void Release()
	{
		if (m_bActive && m_Vehicle)
		{
			BaseVehicleControllerComponent controller = BaseVehicleControllerComponent.Cast(m_Vehicle.FindComponent(BaseVehicleControllerComponent));
			CarControllerComponent car = CarControllerComponent.Cast(controller);
			TrackedControllerComponent tracked = TrackedControllerComponent.Cast(controller);

			// so mexe nos controles se ninguem assumiu o volante
			PilotCompartmentSlot pilot;
			if (controller)
				pilot = controller.GetPilotCompartmentSlot();

			if (!pilot || !pilot.GetOccupant())
			{
				if (car && car.GetSimulation())
				{
					car.GetSimulation().SetThrottle(0);
					car.GetSimulation().SetSteering(0);
					car.GetSimulation().SetBreak(1, true);
					car.SetPersistentHandBrake(true);
				}
				else if (tracked && tracked.GetSimulation())
				{
					tracked.GetSimulation().SetThrottle(0);
					tracked.GetSimulation().SetInputs(0, 0);
					tracked.GetSimulation().SetBreak(1, true);
				}
			}
		}

		m_bActive = false;
		m_Vehicle = null;
	}
}
