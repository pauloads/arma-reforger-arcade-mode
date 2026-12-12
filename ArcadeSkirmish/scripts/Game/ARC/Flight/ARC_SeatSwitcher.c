//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SeatSwitcher.c
// Requisitos: AER-03-T3, AER-03-T4 (fase-2/E5), D-46
// Ciclo de assentos (U): piloto -> porta principal -> outra porta -> passageiro -> piloto; Y volta ao piloto.
// Metodo pelo config flight.seatSwitch (prova E0, P5):
// - DIRECT: GetInVehicle com teletransporte (o que MoveInVehicleOwner faz, SCR_CompartmentAccessComponent.c:306);
// - OUT_IN: sair sem porta e entrar no mesmo quadro (plano B);
// - VANILLA: GetInVehicle sem teletransporte, como SCR_SwitchSeatAction (SCR_GetInUserAction.c:47), com animacao.
// Como no vanilla (SCR_SwitchSeatUserAction.c:39), assentos de outra secao sao pulados.
//------------------------------------------------------------------------------------------------
class ARC_SeatSwitcher
{
	protected BaseCompartmentSlot m_Pending;
	protected int m_iPendingMs;
	protected string m_sPendingFrom;

	//------------------------------------------------------------------------------------------------
	static void GetSlots(IEntity vehicle, notnull array<BaseCompartmentSlot> outSlots)
	{
		outSlots.Clear();
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (mgr)
			mgr.GetCompartments(outSlots);
	}

	//------------------------------------------------------------------------------------------------
	//! Lado do assento no referencial da aeronave: > 0 direita, < 0 esquerda.
	static float SideOf(IEntity vehicle, BaseCompartmentSlot slot)
	{
		IEntity owner = slot.GetOwner();
		if (owner && owner != vehicle)
			return vehicle.CoordToLocal(owner.GetOrigin())[0];
		// dono e a propria aeronave: GetPosition pode vir no mundo ou no local; perto da aeronave = mundo
		vector p = slot.GetPosition();
		if (vector.Distance(p, vehicle.GetOrigin()) < 30)
			return vehicle.CoordToLocal(p)[0];
		return p[0];
	}

	//------------------------------------------------------------------------------------------------
	//! Torres com metralhadora, da mais afastada do eixo longitudinal para a mais proxima (AER-03-T3).
	static void GetDoorGuns(IEntity vehicle, notnull array<BaseCompartmentSlot> outDoors)
	{
		outDoors.Clear();
		array<BaseCompartmentSlot> slots = {};
		GetSlots(vehicle, slots);
		array<float> dist = {};
		foreach (BaseCompartmentSlot s : slots)
		{
			if (s.GetType() != ECompartmentType.TURRET)
				continue;
			float d = Math.AbsFloat(SideOf(vehicle, s));
			int at = 0;
			while (at < dist.Count() && dist[at] >= d)
				at++;
			dist.InsertAt(d, at);
			outDoors.InsertAt(s, at);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Sentido da orbita pela porta principal: direita -> horario (+1); esquerda -> anti-horario; sem torre, horario.
	static float OrbitDirFor(IEntity vehicle)
	{
		array<BaseCompartmentSlot> doors = {};
		GetDoorGuns(vehicle, doors);
		if (doors.IsEmpty())
			return 1;
		if (SideOf(vehicle, doors[0]) < 0)
			return -1;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Proximo assento do ciclo depois de 'current'. Pula ocupados, inexistentes e de outra secao.
	static BaseCompartmentSlot NextSeat(IEntity vehicle, BaseCompartmentSlot current, PilotCompartmentSlot pilot)
	{
		array<BaseCompartmentSlot> cycle = {};
		cycle.Insert(pilot);
		array<BaseCompartmentSlot> doors = {};
		GetDoorGuns(vehicle, doors);
		foreach (BaseCompartmentSlot d : doors)
			cycle.Insert(d);
		array<BaseCompartmentSlot> slots = {};
		GetSlots(vehicle, slots);
		foreach (BaseCompartmentSlot s : slots)
		{
			if (s.GetType() == ECompartmentType.CARGO && !s.GetOccupant())
			{
				cycle.Insert(s);
				break;
			}
		}
		int idx = cycle.Find(current);
		int section = -1;
		if (current)
			section = current.GetCompartmentSection();
		for (int k = 1; k <= cycle.Count(); k++)
		{
			BaseCompartmentSlot cand = cycle[(idx + k) % cycle.Count()];
			if (!cand || cand == current || cand.GetOccupant())
				continue;
			if (section >= 0 && cand.GetCompartmentSection() != section)
				continue;
			return cand;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Pede a troca. Devolve false se o metodo recusou na hora.
	bool SwitchTo(IEntity player, BaseCompartmentSlot target, string method)
	{
		if (!player || !target)
			return false;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(player.FindComponent(CompartmentAccessComponent));
		if (!access || access.IsSwitchingSeatsAnim())
			return false;
		BaseCompartmentSlot from = access.GetCompartment();
		bool ok;
		if (method == "VANILLA")
			ok = access.GetInVehicle(target.GetOwner(), target, false, -1, ECloseDoorAfterActions.RETURN_TO_PREVIOUS_STATE, false);
		else
		{
			ok = access.GetInVehicle(target.GetOwner(), target, true, -1, ECloseDoorAfterActions.INVALID, false);
			if (!ok && method == "OUT_IN")
			{
				vector m[4];
				player.GetWorldTransform(m);
				access.GetOutVehicle_NoDoor(m, false, false);
				ok = access.GetInVehicle(target.GetOwner(), target, true, -1, ECloseDoorAfterActions.INVALID, false);
			}
		}
		if (ok)
		{
			m_Pending = target;
			m_iPendingMs = System.GetTickCount();
			m_sPendingFrom = SlotName(from);
		}
		else
			ARC_Log.Warn("AER", string.Format("Seat switch %1 -> %2 refused (method %3)", SlotName(from), SlotName(target), method));
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	//! A cada quadro: registra quanto a troca levou (log da E5).
	void Update(IEntity player)
	{
		if (!m_Pending || !player)
			return;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(player.FindComponent(CompartmentAccessComponent));
		int ms = System.GetTickCount() - m_iPendingMs;
		if (access && access.GetCompartment() == m_Pending)
		{
			ARC_Log.Info("AER", string.Format("Seat switch %1 -> %2 took %3 ms", m_sPendingFrom, SlotName(m_Pending), ms));
			m_Pending = null;
		}
		else if (ms > 5000)
		{
			ARC_Log.Warn("AER", string.Format("Seat switch %1 -> %2 not done after %3 ms", m_sPendingFrom, SlotName(m_Pending), ms));
			m_Pending = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	bool IsPending() { return m_Pending != null; }

	//------------------------------------------------------------------------------------------------
	void Cancel() { m_Pending = null; }

	//------------------------------------------------------------------------------------------------
	static string SlotName(BaseCompartmentSlot s)
	{
		if (!s)
			return "none";
		return typename.EnumToString(ECompartmentType, s.GetType());
	}
}
