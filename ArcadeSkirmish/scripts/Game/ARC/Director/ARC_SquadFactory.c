//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SquadFactory.c
// Requisitos: ESC-03-T2, ESC-03-T3 (aviso de limite de IA, R-05)
// Cria esquadroes a pe (formacao 4 colunas) e motorizados (tripulacao embarcada).
// Ativar a IA do grupo: CLD_RIS.c:949-950. Tripulante no assento: CLD_RIS.c:997 (apendice A, 13.4).
// O tamanho ja vem autorizado pelo orcamento do diretor (AllowedSquadSize, D-34): a fabrica nunca cria mais.
//------------------------------------------------------------------------------------------------
class ARC_SquadFactory
{
	protected ref set<string> m_WarnedAILimit = new set<string>();

	protected static const int FORMATION_COLUMNS = 4;
	protected static const float FORMATION_SPACING = 2.5;

	//------------------------------------------------------------------------------------------------
	ARC_Squad SpawnInfantry(ARC_FactionContent fc, vector pos, int size, vector facingTarget)
	{
		vector fwd = FacingDir(pos, facingTarget);
		SCR_AIGroup group = SpawnGroup(fc, pos, fwd);
		if (!group)
		{
			ARC_Log.Error("ESC", "Group spawn failed for " + fc.m_sKey);
			return null;
		}

		array<ResourceName> prefabs = {};
		fc.BuildSquadComposition(size, prefabs);

		ARC_Squad squad = new ARC_Squad();
		squad.m_sFaction = fc.m_sKey;
		squad.m_Group = group;
		squad.m_bMotorized = false;

		vector right = Vector(fwd[2], 0, -fwd[0]);
		foreach (int i, ResourceName prefab : prefabs)
		{
			int col = i % FORMATION_COLUMNS;
			int row = i / FORMATION_COLUMNS;
			vector p = pos + right * ((col - (FORMATION_COLUMNS - 1) * 0.5) * FORMATION_SPACING) - fwd * (row * FORMATION_SPACING);
			p = ARC_Util.SnapToGround(p);

			Resource res = Resource.Load(prefab);
			if (!res || !res.IsValid())
			{
				ARC_Log.Warn("ESC", "Invalid character prefab: " + prefab);
				continue;
			}
			IEntity ch = ARC_Util.SpawnAt(res, p, fwd);
			if (!ch)
				continue;
			AIControlComponent ai = AIControlComponent.Cast(ch.FindComponent(AIControlComponent));
			if (ai && !ai.IsAIActivated())
				ai.ActivateAI();
			group.AddAIEntityToGroup(ch);
			squad.m_aMembers.Insert(ch);
			CheckAILimit(fc.m_sKey);
		}

		if (squad.m_aMembers.IsEmpty())
		{
			ARC_Util.DeleteEntity(group);
			return null;
		}
		squad.m_iInitialSize = squad.m_aMembers.Count();   // E10 INF-06
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	//! Transporte com motorista e tripulacao embarcados. Sem transporte, sem assentos suficientes ou sem motorista: a pe.
	ARC_Squad SpawnMotorized(ARC_FactionContent fc, vector pos, int size, vector facingTarget, int minSeats)
	{
		if (fc.m_aTransports.IsEmpty())
			return SpawnInfantry(fc, pos, size, facingTarget);

		ResourceName vehPrefab = fc.m_aTransports.GetRandomElement();
		Resource vehRes = Resource.Load(vehPrefab);
		if (!vehRes || !vehRes.IsValid())
		{
			ARC_Log.Warn("ESC", "Invalid vehicle prefab: " + vehPrefab);
			return SpawnInfantry(fc, pos, size, facingTarget);
		}
		vector fwd = FacingDir(pos, facingTarget);
		IEntity vehicle = ARC_Util.SpawnAt(vehRes, ARC_Util.SnapToGround(pos), fwd);
		if (!vehicle)
			return SpawnInfantry(fc, pos, size, facingTarget);

		array<BaseCompartmentSlot> seats = {};
		CollectSeats(vehicle, seats);
		if (seats.Count() < minSeats)
		{
			ARC_Log.Debug("ESC", string.Format("Vehicle %1 has %2 free seats (< %3); infantry instead", vehPrefab, seats.Count(), minSeats));
			ARC_Util.DeleteEntity(vehicle);
			return SpawnInfantry(fc, pos, size, facingTarget);
		}
		size = Math.Min(size, seats.Count());

		SCR_AIGroup group = SpawnGroup(fc, pos, fwd);
		if (!group)
		{
			ARC_Util.DeleteEntity(vehicle);
			ARC_Log.Error("ESC", "Group spawn failed for " + fc.m_sKey);
			return null;
		}

		array<ResourceName> prefabs = {};
		fc.BuildSquadComposition(size, prefabs);

		ARC_Squad squad = new ARC_Squad();
		squad.m_sFaction = fc.m_sKey;
		squad.m_Group = group;
		AIGroup aiGroup = group;
		IEntity driver;
		foreach (int i, ResourceName prefab : prefabs)
		{
			IEntity ch = seats[i].SpawnCharacterInCompartment(prefab, aiGroup);
			if (ch && i == 0)
				driver = ch;
			if (ch)
			{
				squad.m_aMembers.Insert(ch);
				CheckAILimit(fc.m_sKey);
			}
		}

		// O motorista precisa existir (o primeiro assento e o PILOT, se houver). E9: vale o retorno do surgimento, porque
		// o GetInVehicle com teleporte pode registrar o ocupante so depois (GetOccupant() ainda nulo neste quadro).
		if (seats[0].GetType() != ECompartmentType.PILOT || !driver)
		{
			ARC_Log.Debug("ESC", "Motorized squad without driver; infantry instead: " + vehPrefab);
			foreach (IEntity m : squad.m_aMembers)
				ARC_Util.DeleteEntity(m);
			ARC_Util.DeleteEntity(group);
			ARC_Util.DeleteEntity(vehicle);
			return SpawnInfantry(fc, pos, size, facingTarget);
		}

		squad.m_Vehicle = vehicle;
		squad.m_bMotorized = true;
		squad.m_iInitialSize = squad.m_aMembers.Count();   // E10 INF-06
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	//! Assentos livres e acessiveis: PILOT, depois TURRET, depois CARGO.
	protected void CollectSeats(IEntity vehicle, notnull array<BaseCompartmentSlot> outSeats)
	{
		outSeats.Clear();
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!mgr)
			return;
		array<BaseCompartmentSlot> all = {};
		mgr.GetCompartments(all);
		array<ECompartmentType> order = {ECompartmentType.PILOT, ECompartmentType.TURRET, ECompartmentType.CARGO};
		foreach (ECompartmentType type : order)
		{
			foreach (BaseCompartmentSlot slot : all)
			{
				if (slot && slot.GetType() == type && slot.IsCompartmentAccessible() && !slot.GetOccupant())
					outSeats.Insert(slot);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! E11 (ART-01-T4): guarnicao de apoio (so fuzileiros), sem ARC_Squad do diretor. As vagas ja estao na reserva
	//! externa do diretor (CORE-T12, D-67). Retorna o grupo, ou null.
	SCR_AIGroup SpawnCrew(ARC_FactionContent fc, vector pos, int size, vector fwd, notnull array<IEntity> outMembers)
	{
		outMembers.Clear();
		SCR_AIGroup group = SpawnGroup(fc, pos, fwd);
		if (!group)
			return null;
		vector right = Vector(fwd[2], 0, -fwd[0]);
		for (int i = 0; i < size; i++)
		{
			ResourceName prefab = fc.PickRole(ARC_ERole.RIFLEMAN);
			if (prefab.IsEmpty())
				prefab = fc.PickRole(ARC_ERole.OTHER);
			Resource res = Resource.Load(prefab);
			if (!res || !res.IsValid())
				continue;
			vector p = ARC_Util.SnapToGround(pos + right * ((i - (size - 1) * 0.5) * FORMATION_SPACING));
			IEntity ch = ARC_Util.SpawnAt(res, p, fwd);
			if (!ch)
				continue;
			AIControlComponent ai = AIControlComponent.Cast(ch.FindComponent(AIControlComponent));
			if (ai && !ai.IsAIActivated())
				ai.ActivateAI();
			group.AddAIEntityToGroup(ch);
			outMembers.Insert(ch);
		}
		if (outMembers.IsEmpty())
		{
			ARC_Util.DeleteEntity(group);
			return null;
		}
		return group;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_AIGroup SpawnGroup(ARC_FactionContent fc, vector pos, vector fwd)
	{
		Resource res = Resource.Load(ARC_Resources.GROUP_BASE);
		if (!res || !res.IsValid())
			return null;
		SCR_AIGroup group = SCR_AIGroup.Cast(ARC_Util.SpawnAt(res, ARC_Util.SnapToGround(pos), fwd));
		if (!group)
			return null;
		group.SetFaction(fc.m_Faction);
		group.SetDeleteWhenEmpty(true);
		if (!group.IsAIActivated())
			group.ActivateAI();
		return group;
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-03-T3: avisa uma vez por faccao se a engine recusaria mais IA.
	protected void CheckAILimit(string factionKey)
	{
		if (m_WarnedAILimit.Contains(factionKey))
			return;
		SCR_AIWorld aiWorld = SCR_AIWorld.Cast(GetGame().GetAIWorld());
		if (!aiWorld || aiWorld.CanLimitedAIBeAddedForFaction(factionKey))
			return;
		m_WarnedAILimit.Insert(factionKey);
		ARC_Log.Warn("ESC", string.Format("Engine AI limit reached for %1 (limit %2)", factionKey, aiWorld.GetAILimitForFaction(factionKey)));
	}

	//------------------------------------------------------------------------------------------------
	//! Direcao no plano XZ de pos para target (normalizada); norte se coincidirem.
	protected vector FacingDir(vector pos, vector target)
	{
		vector d = target - pos;
		d[1] = 0;
		if (d.Length() < 0.1)
			return "0 0 1";
		return d.Normalized();
	}
}
