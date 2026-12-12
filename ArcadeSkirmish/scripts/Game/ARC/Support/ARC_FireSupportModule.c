//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FireSupportModule.c
// Requisitos: ART-01 (T1-T5), ART-02 (T0-T4), ART-03, ART-04; CORE-T12 (chamada); D-66 a D-69, QT-16
// Modulo ART: um time de morteiro por lado. So o jogador pede fogo do time aliado (roda e mapa).
// Tiro real pela IA vanilla (AIWaypoint_ArtillerySupport + AddUsableVehicle); estoque do modulo, descontado
// no evento de disparo do morteiro. A guarnicao fica fora do diretor (fora da troca de corpo) e e contada
// no teto pela reserva externa do diretor (D-67).
//------------------------------------------------------------------------------------------------
class ARC_FireSupportModule : ARC_Module
{
	protected ARC_Core m_Core;
	protected ref ARC_MortarTeam m_PlayerTeam;
	protected ref ARC_MortarTeam m_EnemyTeam;
	protected ref ARC_FireSupportMap m_Map;
	protected string m_sPlayerFaction;
	protected string m_sEnemyFaction;
	protected bool m_bActive;
	protected bool m_bNoDirectorLogged;
	protected int m_iNextMissionId = 1;

	// Confirmacao de alvo perto (QT-16)
	protected vector m_vConfirmPos;
	protected float m_fConfirmUntil = -1;

	// Prova S5: custo do tick (ms acumulados numa janela de 10 s) e granada simulada (plano B)
	protected int m_iCostMs;
	protected int m_iCostTicks;
	protected float m_fCostWindowStart;
	protected IEntity m_SimShell;
	protected float m_fSimShellCheckAt = -1;

	protected static const float SPAWN_RETRY_SEC = 5;
	protected static const float CONFIRM_RADIUS = 25;
	protected static const float CREW_BEHIND = 2;
	protected static const int ENEMY_SCAN_MAX = 8;
	protected static const float ENEMY_CLUSTER_RADIUS = 50;
	protected static const float ENEMY_RETRY_SEC = 10;
	protected static const float SIM_SHELL_HEIGHT = 150;

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "ART"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 0.5; }

	//------------------------------------------------------------------------------------------------
	protected ARC_CfgArt Cfg() { return ARC_Runtime.Get().GetConfig().art; }

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Core core)
	{
		m_Core = core;
		m_Map = new ARC_FireSupportMap(this);
		m_Map.Init();
		core.GetEvents().m_OnEntityDestroyed.Insert(OnEntityDestroyed);
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishStart(ARC_SkirmishSetup setup)
	{
		ClearTeams();
		m_sPlayerFaction = setup.playerFaction;
		m_sEnemyFaction = setup.enemyFaction;
		m_PlayerTeam = new ARC_MortarTeam(this, m_sPlayerFaction, true);
		m_EnemyTeam = new ARC_MortarTeam(this, m_sEnemyFaction, false);
		m_EnemyTeam.m_fNextEnemyMission = ARC_Util.Now() + Cfg().enemyCooldownSec;
		m_fConfirmUntil = -1;
		m_fCostWindowStart = ARC_Util.Now();
		m_iCostMs = 0;
		m_iCostTicks = 0;
		m_bActive = true;

		ARC_DirectorModule director = m_Core.GetDirector();
		if (director)
			director.SetExternalReserve(Cfg().crewSize * 2);   // CORE-T12 (D-67)
		if (Cfg().fireMode == "SIMULATED")
			ARC_Log.Warn("ART", "art.fireMode SIMULATED is the S5 plan B and is not implemented yet; using REAL");

		TrySpawnTeam(m_PlayerTeam);
		TrySpawnTeam(m_EnemyTeam);
	}

	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		if (!m_bActive)
			return;
		int t0 = System.GetTickCount();

		TickTeam(m_PlayerTeam, dt);
		TickTeam(m_EnemyTeam, dt);
		if (Cfg().enemyInitiative)
			TickEnemyInitiative();
		TickSimShell();

		int cost = System.GetTickCount() - t0;
		m_iCostMs += cost;
		m_iCostTicks++;
		float now = ARC_Util.Now();
		if (now - m_fCostWindowStart >= 10)
		{
			if (ARC_Log.IsDebug("ART") && m_iCostTicks > 0)
				ARC_Log.Debug("ART", string.Format("tick cost=%1 ms over %2 ticks (avg %3 ms)", m_iCostMs, m_iCostTicks, m_iCostMs / (float)m_iCostTicks));
			m_fCostWindowStart = now;
			m_iCostMs = 0;
			m_iCostTicks = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishEnd()
	{
		m_bActive = false;
		ClearTeams();
		ARC_DirectorModule director = m_Core.GetDirector();
		if (director)
			director.SetExternalReserve(0);
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		m_bActive = false;
		ClearTeams();
		if (m_Core)
		{
			m_Core.GetEvents().m_OnEntityDestroyed.Remove(OnEntityDestroyed);
			ARC_DirectorModule director = m_Core.GetDirector();
			if (director)
				director.SetExternalReserve(0);
		}
		if (m_Map)
			m_Map.Shutdown();
	}

	//------------------------------------------------------------------------------------------------
	// Getters para a UI (roda e mapa)
	//------------------------------------------------------------------------------------------------
	ARC_FireSupportMap GetMap() { return m_Map; }
	ARC_MortarTeam GetPlayerTeam() { return m_PlayerTeam; }
	bool HasDirector() { return m_Core && m_Core.GetDirector() != null; }
	bool IsActive() { return m_bActive; }

	//------------------------------------------------------------------------------------------------
	//! Motivo de a entrada "Fogo" estar cinza (texto ja traduzido), ou "" se disponivel.
	string UnavailableReason()
	{
		if (!HasDirector())
			return ARC_Loc.T("art.no_director");
		if (!m_PlayerTeam || !m_PlayerTeam.IsAlive())
		{
			int wait = RespawnRemaining();
			if (wait > 0)
				return string.Format(ARC_Loc.T("art.no_team_wait"), wait);
			return ARC_Loc.T("art.no_team");
		}
		if (m_PlayerTeam.m_iAmmo <= 0)
			return ARC_Loc.T("art.no_ammo");
		if (m_PlayerTeam.m_Mission)
			return ARC_Loc.T("art.busy");
		return "";
	}

	//------------------------------------------------------------------------------------------------
	int GetPlayerAmmo()
	{
		if (!m_PlayerTeam)
			return 0;
		return m_PlayerTeam.m_iAmmo;
	}

	//------------------------------------------------------------------------------------------------
	//! Segundos ate a recriacao do time aliado (0 se nao estiver esperando).
	int RespawnRemaining()
	{
		if (!m_PlayerTeam || m_PlayerTeam.m_eState != ARC_EMortarState.DEAD_WAIT)
			return 0;
		return Math.Max(0, Math.Ceil(m_PlayerTeam.m_fRespawnAt - ARC_Util.Now()));
	}

	//------------------------------------------------------------------------------------------------
	//! Area da missao aliada em andamento (para o mapa). false se nao ha.
	bool GetPlayerMissionTarget(out vector target)
	{
		if (!m_PlayerTeam || !m_PlayerTeam.m_Mission)
			return false;
		target = m_PlayerTeam.m_Mission.m_vTarget;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// ART-01-T2..T4 — Criacao do time
	//------------------------------------------------------------------------------------------------
	protected bool ResolveMortar(ARC_MortarTeam t, ARC_FactionContent fc)
	{
		SCR_Faction sf = SCR_Faction.Cast(fc.m_Faction);
		if (sf)
		{
			SCR_EntityCatalog cat = sf.GetFactionEntityCatalogOfType(EEntityCatalogType.WEAPONS_TRIPOD, false);
			if (cat)
			{
				array<SCR_EntityCatalogEntry> list = {};
				cat.GetEntityList(list);
				foreach (SCR_EntityCatalogEntry e : list)
				{
					if (!e)
						continue;
					ResourceName p = e.GetPrefab();
					if (p.Contains("Mortars/"))
					{
						t.m_sMortarPrefab = p;
						ARC_Log.Info("ART", "Mortar for " + t.m_sFaction + " = " + p + " (catalog)");
						return true;
					}
				}
			}
		}
		// D-66: a FIA nao tem morteiro no catalogo; usa o 2B14 (excecao documentada em ARC_Resources.c).
		t.m_sMortarPrefab = ARC_Resources.MORTAR_2B14;
		ARC_Log.Info("ART", "Mortar for " + t.m_sFaction + " = " + t.m_sMortarPrefab + " (fallback)");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Caixas candidatas: a da faccao primeiro, depois as outras.
	protected void BoxCandidates(string faction, notnull array<ResourceName> outList)
	{
		outList.Clear();
		if (faction == "US")
			outList.Insert(ARC_Resources.MORTAR_BOX_US);
		else if (faction == "USSR")
			outList.Insert(ARC_Resources.MORTAR_BOX_USSR);
		else if (faction == "FIA")
			outList.Insert(ARC_Resources.MORTAR_BOX_FIA);
		if (!outList.Contains(ARC_Resources.MORTAR_BOX_US))
			outList.Insert(ARC_Resources.MORTAR_BOX_US);
		if (!outList.Contains(ARC_Resources.MORTAR_BOX_USSR))
			outList.Insert(ARC_Resources.MORTAR_BOX_USSR);
		if (!outList.Contains(ARC_Resources.MORTAR_BOX_FIA))
			outList.Insert(ARC_Resources.MORTAR_BOX_FIA);
	}

	//------------------------------------------------------------------------------------------------
	//! Cria a caixa que tem a granada da IA. Guarda a escolhida para as recriacoes.
	protected IEntity SpawnBox(ARC_MortarTeam t, vector pos, vector fwd)
	{
		array<ResourceName> candidates = {};
		if (!t.m_sBoxPrefab.IsEmpty())
			candidates.Insert(t.m_sBoxPrefab);
		else
			BoxCandidates(t.m_sFaction, candidates);

		foreach (int i, ResourceName boxRes : candidates)
		{
			Resource res = Resource.Load(boxRes);
			if (!res || !res.IsValid())
				continue;
			IEntity box = ARC_Util.SpawnAt(res, pos, fwd);
			if (!box)
				continue;
			SCR_ArsenalInventoryStorageManagerComponent arsenal = SCR_ArsenalInventoryStorageManagerComponent.Cast(box.FindComponent(SCR_ArsenalInventoryStorageManagerComponent));
			bool hasShell = arsenal && !t.m_sShellPrefab.IsEmpty() && arsenal.IsPrefabInArsenalStorage(t.m_sShellPrefab);
			if (hasShell || !t.m_sBoxPrefab.IsEmpty())
			{
				if (i > 0)
					ARC_Log.Warn("ART", "Mortar box for " + t.m_sFaction + " lacks the shell; using " + boxRes);
				t.m_sBoxPrefab = boxRes;
				// Caixa sem custo de suprimentos (teste de 11/12/2026: a IA falhava com NO_AMMO porque
				// SCR_AITakeItemFromArsenal pede suprimentos que a caixa nao tem). Mesmo ajuste do atributo do Zeus
				// (SCR_EntityEnableResourceEditorAttribute.c:54). O estoque e o do modulo (D-65).
				SCR_ArsenalComponent arsComp = SCR_ArsenalComponent.FindArsenalComponent(box);
				bool before = arsComp && arsComp.IsArsenalUsingSupplies();
				SCR_ResourceComponent resComp = SCR_ResourceComponent.FindResourceComponent(box);
				if (resComp)
					resComp.SetResourceTypeEnabled(false, EResourceType.SUPPLIES);
				bool supplies = arsComp && arsComp.IsArsenalUsingSupplies();
				if (supplies)
					ARC_Log.Warn("ART", "Mortar box still uses supplies (change not allowed); the AI may fail with NO_AMMO");
				ARC_Log.Debug("ART", string.Format("box %1 arsenal=%2 hasShell=%3 usesSupplies=%4->%5 shell=%6", boxRes, arsenal != null, hasShell, before, supplies, t.m_sShellPrefab));
				return box;
			}
			ARC_Log.Debug("ART", string.Format("box %1 rejected (arsenal=%2, shell %3 not in storage)", boxRes, arsenal != null, t.m_sShellPrefab));
			ARC_Util.DeleteEntity(box);
		}
		ARC_Log.Error("ART", "No mortar box holds " + t.m_sShellPrefab + "; team " + t.m_sFaction + " not created");
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Direcao no plano XZ de pos para o centro do setor de fronteira mais proximo.
	protected vector FacingToFront(vector pos)
	{
		ARC_SectorGrid grid = m_Core.GetGrid();
		vector best = pos + Vector(0, 0, 1);
		float bestD = -1;
		if (grid)
		{
			array<int> boundary = {};
			grid.GetBoundarySectors(boundary);
			foreach (int idx : boundary)
			{
				ARC_Sector s = grid.GetSector(idx);
				if (!s)
					continue;
				float d = ARC_Util.DistXZ(s.m_vCenter, pos);
				if (bestD < 0 || d < bestD)
				{
					bestD = d;
					best = s.m_vCenter;
				}
			}
		}
		vector dir = best - pos;
		dir[1] = 0;
		if (dir.Length() < 0.01)
			return Vector(0, 0, 1);
		return dir.Normalized();
	}

	//------------------------------------------------------------------------------------------------
	protected void TrySpawnTeam(ARC_MortarTeam t)
	{
		if (!t || t.m_eState != ARC_EMortarState.NONE)
			return;
		ARC_DirectorModule director = m_Core.GetDirector();
		if (!director)
		{
			if (!m_bNoDirectorLogged)
			{
				m_bNoDirectorLogged = true;
				ARC_Log.Info("ART", "No director, mortar teams disabled (D-67)");
			}
			return;
		}
		float now = ARC_Util.Now();
		if (now < t.m_fNextSpawnTry)
			return;
		t.m_fNextSpawnTry = now + SPAWN_RETRY_SEC;

		ARC_FactionContent fc = m_Core.GetContent().Find(t.m_sFaction);
		if (!fc)
		{
			ARC_Log.Warn("ART", "No catalog content for faction " + t.m_sFaction);
			return;
		}
		if (t.m_sMortarPrefab.IsEmpty() && !ResolveMortar(t, fc))
			return;

		vector pos;
		ARC_PositionFinder finder = m_Core.GetPositionFinder();
		if (!finder.FindRearSpawn(t.m_sFaction, Cfg().minFrontDistance, Cfg().maxFrontDistance, pos))
		{
			if (!finder.FindRearSpawn(t.m_sFaction, Cfg().minFrontDistance, -1, pos))
				return;
		}
		vector fwd = FacingToFront(pos);

		// Morteiro
		Resource mortarRes = Resource.Load(t.m_sMortarPrefab);
		if (!mortarRes || !mortarRes.IsValid())
		{
			ARC_Log.Error("ART", "Invalid mortar prefab " + t.m_sMortarPrefab);
			return;
		}
		IEntity mortar = ARC_Util.SpawnAt(mortarRes, ARC_Util.SnapToGround(pos), fwd);
		if (!mortar)
			return;
		SCR_AIStaticArtilleryVehicleUsageComponent artUse = SCR_AIStaticArtilleryVehicleUsageComponent.Cast(mortar.FindComponent(SCR_AIStaticArtilleryVehicleUsageComponent));
		if (!artUse)
		{
			ARC_Log.Error("ART", t.m_sMortarPrefab + " has no SCR_AIStaticArtilleryVehicleUsageComponent; team " + t.m_sFaction + " not created");
			ARC_Util.DeleteEntity(mortar);
			return;
		}
		t.m_sShellPrefab = artUse.GetAmmoResourceName(SCR_EAIArtilleryAmmoType.HIGH_EXPLOSIVE);

		// Caixa ao lado
		vector right = Vector(fwd[2], 0, -fwd[0]);
		IEntity box = SpawnBox(t, ARC_Util.SnapToGround(pos + right * Cfg().boxOffset), fwd);
		if (!box)
		{
			ARC_Util.DeleteEntity(mortar);
			return;
		}

		// Guarnicao (vagas ja reservadas no diretor, D-67)
		array<IEntity> members = {};
		SCR_AIGroup group = director.SpawnSupportCrew(fc, pos - fwd * CREW_BEHIND, Cfg().crewSize, fwd, members);
		if (!group)
		{
			ARC_Log.Warn("ART", "Crew spawn failed for " + t.m_sFaction);
			ARC_Util.DeleteEntity(mortar);
			ARC_Util.DeleteEntity(box);
			return;
		}

		// Morteiro registrado no grupo (sem isso a atividade de artilharia nao o acha)
		IEntity useOwner;
		SCR_AIVehicleUsageComponent use = SCR_AIVehicleUsageComponent.FindOnNearestParent(mortar, useOwner);
		SCR_AIGroupUtilityComponent gu = group.GetGroupUtilityComponent();
		if (use && gu)
			gu.AddUsableVehicle(use);
		else
			ARC_Log.Warn("ART", string.Format("AddUsableVehicle skipped (usage=%1, groupUtility=%2)", use != null, gu != null));

		// Atirador ja sentado no morteiro (padrao SCR_EditableCharacterComponent.c:448). A atividade vanilla aceita
		// operador do grupo ja dentro (SCR_AIStaticArtilleryActivity.c:56-66), sem depender de caminho na navmesh,
		// que pode nao estar carregada atras da linha (teste de 11/12/2026: 0 tiros em 120 s, navmesh loaded=0).
		SeatGunner(members[0], mortar);

		ARC_Squad crew = new ARC_Squad();
		crew.m_iId = -1;
		if (!t.m_bPlayerSide)
			crew.m_iId = -2;
		crew.m_sFaction = t.m_sFaction;
		crew.m_Group = group;
		foreach (IEntity m : members)
			crew.m_aMembers.Insert(m);
		crew.m_iInitialSize = members.Count();

		t.m_Mortar = mortar;
		t.m_Box = box;
		t.m_Crew = crew;
		t.ListenFire();
		if (t.m_bRespawn)
			t.m_iAmmo = Math.Floor(Cfg().stock * Cfg().respawnStockFactor);
		else
			t.m_iAmmo = Cfg().stock;
		t.m_eState = ARC_EMortarState.ALIVE;
		t.m_Mission = null;

		ARC_Log.Info("ART", string.Format("Mortar team %1 at %2 front=%3 ammo=%4 crew=%5 respawn=%6", t.m_sFaction, pos,
			Math.Round(m_Core.GetGrid().DistanceToFront(pos)), t.m_iAmmo, members.Count(), t.m_bRespawn));
		if (t.m_bPlayerSide && t.m_bRespawn)
			m_Core.GetNotify().Show(string.Format(ARC_Loc.T("art.team_back"), t.m_iAmmo));
	}

	//------------------------------------------------------------------------------------------------
	//! Granadas da missao direto no inventario da guarnicao (teste de 11/12/2026: a IA saia do morteiro e a acao
	//! falhava sem disparar). A arvore StaticArtilleryBehavior.bt usa primeiro o que o soldado carrega
	//! (SCR_AIFindItemInInventory) e so depois vai a caixa; SCR_AITakeItemFromArsenal falha sem suprimentos na caixa.
	//! O estoque continua sendo o do modulo: so contam os tiros disparados.
	protected void StockCrew(ARC_MortarTeam t, int n)
	{
		if (t.m_sShellPrefab.IsEmpty())
			return;
		foreach (IEntity c : t.m_Crew.m_aMembers)
		{
			if (!c || !ARC_Util.IsAlive(c))
				continue;
			InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(c.FindComponent(InventoryStorageManagerComponent));
			if (!inv)
				continue;
			int have = inv.GetDepositItemCountByResource(c, t.m_sShellPrefab);
			int added = 0;
			for (int i = have; i < n; i++)
			{
				if (!inv.TrySpawnPrefabToStorage(t.m_sShellPrefab, null, -1, EStoragePurpose.PURPOSE_DEPOSIT, null, 1))
					break;
				added++;
			}
			ARC_Log.Debug("ART", string.Format("crew shells had=%1 added=%2 now=%3", have, added, inv.GetDepositItemCountByResource(c, t.m_sShellPrefab)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Prova S5: segue a acao vanilla do atirador (SCR_AIStaticArtilleryBehavior) e registra cada mudanca de estado,
	//! com o motivo da falha (EAIActionFailReason) e os tiros contados por ela.
	protected void WatchBehavior(ARC_MortarTeam t, ARC_FireMission m)
	{
		if (!t.m_Crew)
			return;
		foreach (IEntity c : t.m_Crew.m_aMembers)
		{
			if (!c)
				continue;
			AIControlComponent aic = AIControlComponent.Cast(c.FindComponent(AIControlComponent));
			if (!aic || !aic.GetControlAIAgent())
				continue;
			SCR_AIUtilityComponent u = SCR_AIUtilityComponent.Cast(aic.GetControlAIAgent().FindComponent(SCR_AIUtilityComponent));
			if (!u)
				continue;
			SCR_AIStaticArtilleryBehavior b = SCR_AIStaticArtilleryBehavior.Cast(u.GetCurrentAction());
			if (b && b != m.m_Behavior)
			{
				m.m_Behavior = b;
				m.m_eBehaviorState = -1;
				ARC_Log.Info("ART", string.Format("mission %1 behavior picked up: %2", m.m_iId, b.GetActionDebugInfo()));
			}
		}
		if (!m.m_Behavior)
			return;
		EAIActionState st = m.m_Behavior.GetActionState();
		if (st == m.m_eBehaviorState)
			return;
		m.m_eBehaviorState = st;
		ARC_Log.Info("ART", string.Format("mission %1 behavior state=%2 failReason=%3 shots=%4 t=%5", m.m_iId,
			typename.EnumToString(EAIActionState, st), typename.EnumToString(EAIActionFailReason, m.m_Behavior.GetFailReason()),
			m.m_Behavior.GetShotCount(), Math.Round(ARC_Util.Now() - m.m_fStart)));
	}

	//------------------------------------------------------------------------------------------------
	protected void SeatGunner(IEntity gunner, IEntity mortar)
	{
		if (!gunner || !mortar)
			return;
		SCR_CompartmentAccessComponent ca = SCR_CompartmentAccessComponent.Cast(gunner.FindComponent(SCR_CompartmentAccessComponent));
		bool ok = false;
		if (ca)
			ok = ca.MoveInVehicle(mortar, ECompartmentType.TURRET);
		ARC_Log.Info("ART", string.Format("gunner seated in mortar: %1 (access=%2)", ok, ca != null));
	}

	//------------------------------------------------------------------------------------------------
	//! Prova S5: estado da IA durante a missao (a cada ~5 s, so DEBUG), para achar onde a falha silenciosa para.
	protected void LogMissionDiag(ARC_MortarTeam t, ARC_FireMission m)
	{
		if (!ARC_Log.IsDebug("ART") || !t.m_Crew || !t.m_Crew.m_Group)
			return;
		SCR_AIGroup g = t.m_Crew.m_Group;
		AIWaypoint cur = g.GetCurrentWaypoint();
		string action = "none";
		SCR_AIGroupUtilityComponent gu = g.GetGroupUtilityComponent();
		if (gu && gu.GetCurrentAction())
			action = gu.GetCurrentAction().ClassName();
		string occupant = "none";
		IEntity useOwner;
		SCR_AIVehicleUsageComponent use = null;
		if (t.m_Mortar)
			use = SCR_AIVehicleUsageComponent.FindOnNearestParent(t.m_Mortar, useOwner);
		if (use && use.GetTurretCompartmentSlot())
		{
			IEntity occ = use.GetTurretCompartmentSlot().GetOccupant();
			if (occ)
			{
				occupant = "other";
				if (t.IsCrewMember(occ))
					occupant = "crew";
			}
		}
		string crew = "";
		foreach (IEntity c : t.m_Crew.m_aMembers)
		{
			if (!c)
				continue;
			string agentAction = "?";
			AIControlComponent aic = AIControlComponent.Cast(c.FindComponent(AIControlComponent));
			if (aic && aic.GetControlAIAgent())
			{
				SCR_AIUtilityComponent u = SCR_AIUtilityComponent.Cast(aic.GetControlAIAgent().FindComponent(SCR_AIUtilityComponent));
				if (u && u.GetCurrentAction())
					agentAction = u.GetCurrentAction().ClassName();
			}
			int shells = -1;
			InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(c.FindComponent(InventoryStorageManagerComponent));
			if (inv)
				shells = inv.GetDepositItemCountByResource(c, t.m_sShellPrefab);
			crew += string.Format(" [shells=%1]", shells);
			crew += string.Format(" [d=%1 inVeh=%2 act=%3]", Math.Round(ARC_Util.DistXZ(c.GetOrigin(), t.m_Mortar.GetOrigin())),
				ChimeraCharacter.Cast(c) && ChimeraCharacter.Cast(c).IsInVehicle(), agentAction);
		}
		ARC_Log.Debug("ART", string.Format("mission %1 diag t=%2 curWpIsOurs=%3 groupAction=%4 usable=%5 occupant=%6 crew:%7", m.m_iId,
			Math.Round(ARC_Util.Now() - m.m_fStart), cur != null && cur == m.m_Waypoint, action, use != null && gu && gu.IsUsableVehicle(useOwner), occupant, crew));
	}

	//------------------------------------------------------------------------------------------------
	// ART-01-T5 — Vida do time
	//------------------------------------------------------------------------------------------------
	protected void TickTeam(ARC_MortarTeam t, float dt)
	{
		if (!t)
			return;
		if (t.m_eState == ARC_EMortarState.NONE)
		{
			TrySpawnTeam(t);
			return;
		}
		if (t.m_eState == ARC_EMortarState.DEAD_WAIT)
		{
			PurgeLeftover(t);
			if (ARC_Util.Now() >= t.m_fRespawnAt && t.m_aLeftover.IsEmpty())
			{
				t.m_eState = ARC_EMortarState.NONE;
				t.m_bRespawn = true;
				t.m_fNextSpawnTry = 0;
				TrySpawnTeam(t);
			}
			return;
		}

		ARC_Cleanup cleanup = null;
		ARC_DirectorModule director = m_Core.GetDirector();
		if (director)
			cleanup = director.GetCleanup();
		for (int k = t.m_Crew.m_aMembers.Count() - 1; k >= 0; k--)
		{
			IEntity m = t.m_Crew.m_aMembers[k];
			if (!m)
			{
				t.m_Crew.m_aMembers.Remove(k);
				continue;
			}
			if (!ARC_Util.IsAlive(m))
			{
				t.m_Crew.m_aMembers.Remove(k);
				if (cleanup)
					cleanup.RegisterBody(m);
			}
		}
		bool mortarOk = t.m_Mortar && ARC_Util.IsAlive(t.m_Mortar);
		if (t.m_Crew.m_aMembers.IsEmpty() || !mortarOk)
		{
			TeamLost(t, mortarOk);
			return;
		}
		if (t.m_Mission)
			TickMission(t, dt);
	}

	//------------------------------------------------------------------------------------------------
	protected void TeamLost(ARC_MortarTeam t, bool mortarOk)
	{
		if (t.m_Mission)
			EndMission(t, ARC_EMissionEnd.TEAM_LOST);
		t.StopListening();
		ARC_Cleanup cleanup = null;
		ARC_DirectorModule director = m_Core.GetDirector();
		if (director)
			cleanup = director.GetCleanup();
		if (t.m_Crew)
		{
			ARC_WaypointUtil.Clear(t.m_Crew);
			// Guarnicao que sobrou (morteiro destruido): apagada quando sair da vista; ate la a reserva a cobre
			// e a recriacao espera (D-34, teto sem excecao).
			foreach (IEntity m : t.m_Crew.m_aMembers)
			{
				if (m)
					t.m_aLeftover.Insert(m);
			}
		}
		if (cleanup)
		{
			if (t.m_Mortar)
				cleanup.RegisterWreck(t.m_Mortar);
			if (t.m_Box)
				cleanup.RegisterWreck(t.m_Box);
		}
		t.m_Crew = null;
		t.m_Mortar = null;
		t.m_Box = null;
		t.m_eState = ARC_EMortarState.DEAD_WAIT;
		t.m_fRespawnAt = ARC_Util.Now() + Cfg().respawnSec;
		ARC_Log.Info("ART", string.Format("Mortar team %1 lost (mortarOk=%2); respawn in %3 s", t.m_sFaction, mortarOk, Cfg().respawnSec));
		if (t.m_bPlayerSide)
			m_Core.GetNotify().Show(string.Format(ARC_Loc.T("art.team_lost"), Math.Round(Cfg().respawnSec)));
	}

	//------------------------------------------------------------------------------------------------
	//! Apaga a guarnicao que sobrou de um time perdido assim que ela estiver fora da vista do jogador.
	protected void PurgeLeftover(ARC_MortarTeam t)
	{
		for (int i = t.m_aLeftover.Count() - 1; i >= 0; i--)
		{
			IEntity m = t.m_aLeftover[i];
			if (!m)
			{
				t.m_aLeftover.Remove(i);
				continue;
			}
			if (!ARC_Util.IsAlive(m))
			{
				t.m_aLeftover.Remove(i);
				ARC_DirectorModule director = m_Core.GetDirector();
				if (director && director.GetCleanup())
					director.GetCleanup().RegisterBody(m);
				continue;
			}
			if (m_Core.GetVisibility().IsHidden(m.GetOrigin(), 1.5, true))
			{
				ARC_Util.DeleteEntity(m);
				t.m_aLeftover.Remove(i);
				ARC_Log.Debug("ART", "leftover crew member deleted out of view");
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearTeams()
	{
		DeleteTeam(m_PlayerTeam);
		DeleteTeam(m_EnemyTeam);
		m_PlayerTeam = null;
		m_EnemyTeam = null;
		if (m_SimShell)
			ARC_Util.DeleteEntity(m_SimShell);
		m_SimShell = null;
		m_fSimShellCheckAt = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteTeam(ARC_MortarTeam t)
	{
		if (!t)
			return;
		if (t.m_Mission)
			EndMission(t, ARC_EMissionEnd.SKIRMISH_END);
		t.StopListening();
		foreach (IEntity lo : t.m_aLeftover)
			ARC_Util.DeleteEntity(lo);
		t.m_aLeftover.Clear();
		if (t.m_Crew)
		{
			ARC_WaypointUtil.Clear(t.m_Crew);
			foreach (IEntity m : t.m_Crew.m_aMembers)
				ARC_Util.DeleteEntity(m);
			if (t.m_Crew.m_Group)
				ARC_Util.DeleteEntity(t.m_Crew.m_Group);
		}
		ARC_Util.DeleteEntity(t.m_Mortar);
		ARC_Util.DeleteEntity(t.m_Box);
		t.m_Crew = null;
		t.m_Mortar = null;
		t.m_Box = null;
		t.m_eState = ARC_EMortarState.NONE;
	}

	//------------------------------------------------------------------------------------------------
	// ART-02-T1 — Pedido
	//------------------------------------------------------------------------------------------------
	//! Pedido do jogador (roda ou mapa). ignoreRange so no comando de teste da S5 (DEBUG).
	ARC_EFireRequest RequestFire(vector target, bool fromMap, bool ignoreRange = false)
	{
		ARC_Notify notify = m_Core.GetNotify();
		target = ARC_Util.SnapToGround(target);
		ARC_MortarTeam t = m_PlayerTeam;
		if (!m_bActive || !t || !t.IsAlive() || !t.m_Mortar)
		{
			int wait = RespawnRemaining();
			if (wait > 0)
				notify.Show(string.Format(ARC_Loc.T("art.no_team_wait"), wait));
			else if (!HasDirector())
				notify.Show(ARC_Loc.T("art.no_director"));
			else
				notify.Show(ARC_Loc.T("art.no_team"));
			LogRequest("NO_TEAM", target, fromMap);
			return ARC_EFireRequest.NO_TEAM;
		}
		if (t.m_iAmmo <= 0)
		{
			notify.Show(ARC_Loc.T("art.no_ammo"));
			LogRequest("NO_AMMO", target, fromMap);
			return ARC_EFireRequest.NO_AMMO;
		}
		if (t.m_Mission)
		{
			notify.Show(ARC_Loc.T("art.busy"));
			LogRequest("BUSY", target, fromMap);
			return ARC_EFireRequest.BUSY;
		}
		float dist = ARC_Util.DistXZ(t.m_Mortar.GetOrigin(), target);
		if (!ignoreRange && (dist < Cfg().minRange || dist > Cfg().maxRange))
		{
			notify.Show(string.Format(ARC_Loc.T("art.out_of_range"), Math.Round(dist), Math.Round(Cfg().minRange), Math.Round(Cfg().maxRange)));
			LogRequest("OUT_OF_RANGE", target, fromMap);
			return ARC_EFireRequest.OUT_OF_RANGE;
		}
		vector playerPos = ARC_Util.GetPlayerPos();
		float fromPlayer = ARC_Util.DistXZ(playerPos, target);
		if (!fromMap && !ignoreRange && fromPlayer > Cfg().aimMaxRange)
		{
			notify.Show(string.Format(ARC_Loc.T("art.too_far_aim"), Math.Round(Cfg().aimMaxRange)));
			LogRequest("TOO_FAR_AIM", target, fromMap);
			return ARC_EFireRequest.TOO_FAR_AIM;
		}
		float now = ARC_Util.Now();
		if (fromPlayer < Cfg().dangerClose)
		{
			bool confirmed = m_fConfirmUntil >= now && ARC_Util.DistXZ(m_vConfirmPos, target) <= CONFIRM_RADIUS;
			if (!confirmed)
			{
				m_vConfirmPos = target;
				m_fConfirmUntil = now + Cfg().confirmWindowSec;
				notify.Show(string.Format(ARC_Loc.T("art.confirm"), Math.Round(Cfg().confirmWindowSec)));
				LogRequest("CONFIRM", target, fromMap);
				return ARC_EFireRequest.CONFIRM;
			}
		}
		m_fConfirmUntil = -1;

		int n = Math.Min(Cfg().shotsPerMission, t.m_iAmmo);
		if (!SendMission(t, target, n, true))
		{
			notify.Show(ARC_Loc.T("art.no_team"));
			return ARC_EFireRequest.FAILED;
		}
		notify.Show(string.Format(ARC_Loc.T("art.request_ok"), n));
		return ARC_EFireRequest.OK;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogRequest(string result, vector target, bool fromMap)
	{
		ARC_Log.Debug("ART", string.Format("request %1 target=%2 fromMap=%3", result, target, fromMap));
	}

	//------------------------------------------------------------------------------------------------
	// ART-02-T2/T3 — Missao
	//------------------------------------------------------------------------------------------------
	protected bool SendMission(ARC_MortarTeam t, vector target, int n, bool playerRequested)
	{
		if (!t.m_Crew || !t.m_Crew.m_Group || !t.m_Mortar)
			return false;
		StockCrew(t, n);
		AIWaypoint wp = ARC_WaypointUtil.Create(ARC_Resources.WP_ARTILLERY, target, 10, false);
		SCR_AIWaypointArtillerySupport aw = SCR_AIWaypointArtillerySupport.Cast(wp);
		if (!aw)
		{
			ARC_Log.Error("ART", "Artillery waypoint spawn failed: " + ARC_Resources.WP_ARTILLERY);
			ARC_Util.DeleteEntity(wp);
			return false;
		}
		aw.SetAmmoType(SCR_EAIArtilleryAmmoType.HIGH_EXPLOSIVE, false);
		aw.SetTargetShotCount(n, false);
		aw.SetActive(true, false);
		ARC_WaypointUtil.Clear(t.m_Crew);
		t.m_Crew.m_Group.AddWaypoint(aw);
		t.m_Crew.m_aWaypoints.Insert(aw);

		ARC_FireMission m = new ARC_FireMission();
		m.m_iId = m_iNextMissionId;
		m_iNextMissionId++;
		m.m_vTarget = aw.GetOrigin();
		m.m_iShotsWanted = n;
		m.m_fStart = ARC_Util.Now();
		m.m_bPlayerRequested = playerRequested;
		m.m_Waypoint = aw;
		t.m_Mission = m;

		float dist = ARC_Util.DistXZ(t.m_Mortar.GetOrigin(), m.m_vTarget);
		ARC_Log.Info("ART", string.Format("mission %1 (%2) request target=%3 dist=%4 shots=%5 ammoLeft=%6 player=%7", m.m_iId, t.m_sFaction,
			m.m_vTarget, Math.Round(dist), n, t.m_iAmmo, playerRequested));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Retorno do evento de disparo do morteiro (ARC_MortarTeam.OnMortarFired).
	void OnTeamFired(ARC_MortarTeam t, IEntity projectile)
	{
		if (!t)
			return;
		ARC_FireMission m = t.m_Mission;
		if (!m)
		{
			ARC_Log.Debug("ART", "shot outside a mission (" + t.m_sFaction + "); stock unchanged");
			return;
		}
		m.m_iShots++;
		t.m_iAmmo = Math.Max(0, t.m_iAmmo - 1);
		if (projectile)
		{
			m.m_aShells.Insert(projectile);
			m.m_aShellPos.Insert(projectile.GetOrigin());
		}
		float elapsed = ARC_Util.Now() - m.m_fStart;
		ARC_Log.Debug("ART", string.Format("mission %1 shot %2/%3 t=%4 projectile=%5", m.m_iId, m.m_iShots, m.m_iShotsWanted, elapsed, projectile != null));
		if (m.m_iShots == 1)
		{
			if (t.m_bPlayerSide && m.m_bPlayerRequested)
				m_Core.GetNotify().Show(ARC_Loc.T("art.shot"));
			else if (!t.m_bPlayerSide)
				m_Core.GetNotify().Show(ARC_Loc.T("art.enemy_incoming"));
		}
		if (m.m_iShots >= m.m_iShotsWanted && m.m_fDoneAt < 0)
			m.m_fDoneAt = ARC_Util.Now();
	}

	//------------------------------------------------------------------------------------------------
	protected void TickMission(ARC_MortarTeam t, float dt)
	{
		ARC_FireMission m = t.m_Mission;
		float now = ARC_Util.Now();
		WatchBehavior(t, m);
		if (now >= m.m_fNextDiag)
		{
			m.m_fNextDiag = now + 5;
			LogMissionDiag(t, m);
		}

		// Granadas em voo: aviso de chegada (a primeira em voo) e impacto (sumiu da lista).
		bool checkedSplash = false;
		for (int i = 0; i < m.m_aShells.Count(); i++)
		{
			IEntity s = m.m_aShells[i];
			vector prev = m.m_aShellPos[i];
			if (!s)
			{
				m.m_iImpacts++;
				ARC_Log.Debug("ART", string.Format("mission %1 impact %2 at %3 miss=%4", m.m_iId, m.m_iImpacts, prev, Math.Round(ARC_Util.DistXZ(prev, m.m_vTarget))));
				m.m_aShells.Remove(i);
				m.m_aShellPos.Remove(i);
				i--;
				if (!m.m_bSplashWarned)
					WarnSplash(t, m);
				continue;
			}
			vector p = s.GetOrigin();
			if (!checkedSplash && !m.m_bSplashWarned && dt > 0)
			{
				checkedSplash = true;
				float vy = (p[1] - prev[1]) / dt;
				if (vy < -1)
				{
					float height = p[1] - m.m_vTarget[1];
					if (height / -vy <= Cfg().splashWarnSec)
						WarnSplash(t, m);
				}
			}
			m.m_aShellPos[i] = p;
		}

		if (m.m_fDoneAt >= 0)
		{
			// Termina quando a ultima granada cair (teste de 11/12/2026: voo de ~17 s a 700 m; com so 10 s de espera
			// os 2 ultimos impactos ficavam fora da missao). impactGraceSec e so o teto.
			if (m.m_aShells.IsEmpty() || now - m.m_fDoneAt >= Cfg().impactGraceSec)
				EndMission(t, ARC_EMissionEnd.DONE);
			return;
		}
		if (now - m.m_fStart >= Cfg().missionTimeoutSec)
			EndMission(t, ARC_EMissionEnd.TIMEOUT);
	}

	//------------------------------------------------------------------------------------------------
	protected void WarnSplash(ARC_MortarTeam t, ARC_FireMission m)
	{
		m.m_bSplashWarned = true;
		if (t.m_bPlayerSide && m.m_bPlayerRequested)
			m_Core.GetNotify().Show(ARC_Loc.T("art.splash"));
	}

	//------------------------------------------------------------------------------------------------
	protected void EndMission(ARC_MortarTeam t, ARC_EMissionEnd reason)
	{
		ARC_FireMission m = t.m_Mission;
		if (!m)
			return;
		float elapsed = ARC_Util.Now() - m.m_fStart;
		ARC_Log.Info("ART", string.Format("mission %1 end reason=%2 shots=%3/%4 impacts=%5 elapsed=%6 ammo=%7", m.m_iId,
			typename.EnumToString(ARC_EMissionEnd, reason), m.m_iShots, m.m_iShotsWanted, m.m_iImpacts, Math.Round(elapsed), t.m_iAmmo));
		if (reason == ARC_EMissionEnd.TIMEOUT && m.m_iShots < m.m_iShotsWanted)
		{
			// R-29: a falha vanilla (alcance, municao, guarnicao) e silenciosa.
			ARC_Log.Warn("ART", string.Format("mission %1 incomplete: %2/%3 shots", m.m_iId, m.m_iShots, m.m_iShotsWanted));
			if (t.m_bPlayerSide && m.m_bPlayerRequested)
				m_Core.GetNotify().Show(string.Format(ARC_Loc.T("art.incomplete"), m.m_iShots, m.m_iShotsWanted));
		}
		if (t.m_Crew)
			ARC_WaypointUtil.Clear(t.m_Crew);
		t.m_fLastMissionEnd = ARC_Util.Now();
		t.m_bLastMissionPlayer = m.m_bPlayerRequested;
		t.m_Mission = null;
	}

	//------------------------------------------------------------------------------------------------
	// ART-02-T4 — Credito de abate (D-69)
	//------------------------------------------------------------------------------------------------
	protected void OnEntityDestroyed(IEntity victim, Instigator instigator)
	{
		if (!m_bActive || !m_PlayerTeam || !instigator)
			return;
		SCR_ChimeraCharacter vc = SCR_ChimeraCharacter.Cast(victim);
		if (!vc)
			return;
		IEntity killer = instigator.GetInstigatorEntity();
		if (!killer)
			return;
		if (!m_PlayerTeam.IsCrewMember(killer) && killer != m_PlayerTeam.m_Mortar)
			return;
		string vf = vc.GetFactionKey();
		if (vf == m_sPlayerFaction)
		{
			ARC_Log.Info("ART", "mortar friendly-fire kill (no credit)");
			return;
		}
		bool missionActive = m_PlayerTeam.m_Mission && m_PlayerTeam.m_Mission.m_bPlayerRequested;
		bool recent = m_PlayerTeam.m_bLastMissionPlayer && ARC_Util.Now() - m_PlayerTeam.m_fLastMissionEnd <= Cfg().creditWindowSec;
		if (!missionActive && !recent)
			return;
		ARC_Log.Info("ART", string.Format("mortar kill credited (factor %1)", Cfg().rewardFactor));
		m_Core.GetEvents().m_OnFireSupportKill.Invoke(victim, Cfg().rewardFactor);
	}

	//------------------------------------------------------------------------------------------------
	// ART-04 — Morteiro inimigo (D-68)
	//------------------------------------------------------------------------------------------------
	protected void TickEnemyInitiative()
	{
		ARC_MortarTeam t = m_EnemyTeam;
		if (!t || !t.IsAlive() || !t.m_Mortar || t.m_Mission || t.m_iAmmo <= 0)
			return;
		float now = ARC_Util.Now();
		if (now < t.m_fNextEnemyMission)
			return;
		ARC_DirectorModule director = m_Core.GetDirector();
		if (!director)
			return;

		// Alvos percebidos pela IA inimiga (nunca a posicao do jogador lida por script).
		array<vector> seen = {};
		array<vector> enemyPos = {};
		int scanned = 0;
		foreach (ARC_Squad s : director.GetSquads())
		{
			if (s.m_sFaction != m_sEnemyFaction)
				continue;
			foreach (IEntity mem : s.m_aMembers)
			{
				if (!mem)
					continue;
				enemyPos.Insert(mem.GetOrigin());
				if (scanned >= ENEMY_SCAN_MAX)
					continue;
				scanned++;
				PerceptionComponent perc = PerceptionComponent.Cast(mem.FindComponent(PerceptionComponent));
				if (!perc)
					continue;
				array<BaseTarget> targets = {};
				perc.GetTargetsList(targets, ETargetCategory.ENEMY);
				foreach (BaseTarget bt : targets)
				{
					if (bt && bt.GetTimeSinceSeen() < Cfg().enemyTargetMaxAgeSec)
						seen.Insert(bt.GetLastSeenPosition());
				}
			}
		}

		vector best;
		int bestCount = 0;
		vector mortarPos = t.m_Mortar.GetOrigin();
		foreach (vector p : seen)
		{
			float d = ARC_Util.DistXZ(mortarPos, p);
			if (d < Cfg().minRange || d > Cfg().maxRange)
				continue;
			bool nearOwn = false;
			foreach (vector q : enemyPos)
			{
				if (ARC_Util.DistXZ(p, q) < Cfg().dangerClose)
				{
					nearOwn = true;
					break;
				}
			}
			if (nearOwn)
				continue;
			int count = 0;
			foreach (vector o : seen)
			{
				if (ARC_Util.DistXZ(p, o) <= ENEMY_CLUSTER_RADIUS)
					count++;
			}
			if (count > bestCount)
			{
				bestCount = count;
				best = p;
			}
		}
		if (bestCount == 0)
		{
			t.m_fNextEnemyMission = now + ENEMY_RETRY_SEC;
			return;
		}
		int n = Math.Min(Cfg().enemyShotsPerMission, t.m_iAmmo);
		if (SendMission(t, best, n, false))
			ARC_Log.Info("ART", string.Format("enemy mortar mission on perceived position %1 (%2 targets)", best, bestCount));
		t.m_fNextEnemyMission = now + Cfg().enemyCooldownSec;
	}

	//------------------------------------------------------------------------------------------------
	// Prova S5 — comando de teste (so DEBUG)
	//------------------------------------------------------------------------------------------------
	//! Missao a 'dist' m do jogador na direcao de 'aimPos', sem os limites de alcance (mede o alcance real da IA).
	void DebugFireAtDistance(vector aimPos, float dist)
	{
		vector from = ARC_Util.GetPlayerPos();
		vector dir = aimPos - from;
		dir[1] = 0;
		if (dir.Length() < 1)
			dir = Vector(0, 0, 1);
		vector target = from + dir.Normalized() * dist;
		ARC_Log.Debug("ART", string.Format("S5 debug fire at %1 m from player (%2)", dist, target));
		RequestFire(target, true, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Plano B da S5: uma granada criada 150 m acima do ponto. O log diz se ela caiu e explodiu.
	void DebugSimulatedShell(vector aimPos)
	{
		if (!m_PlayerTeam || m_PlayerTeam.m_sShellPrefab.IsEmpty())
		{
			ARC_Log.Warn("ART", "S5 simulated shell: no shell prefab known yet");
			return;
		}
		Resource res = Resource.Load(m_PlayerTeam.m_sShellPrefab);
		if (!res || !res.IsValid())
			return;
		vector p = ARC_Util.SnapToGround(aimPos) + Vector(0, SIM_SHELL_HEIGHT, 0);
		m_SimShell = ARC_Util.SpawnAt(res, p, Vector(0, 0, 1));
		m_fSimShellCheckAt = ARC_Util.Now() + 10;
		ARC_Log.Debug("ART", string.Format("S5 simulated shell spawned=%1 at %2 (%3)", m_SimShell != null, p, m_PlayerTeam.m_sShellPrefab));
	}

	//------------------------------------------------------------------------------------------------
	protected void TickSimShell()
	{
		if (m_fSimShellCheckAt < 0 || ARC_Util.Now() < m_fSimShellCheckAt)
			return;
		m_fSimShellCheckAt = -1;
		if (!m_SimShell)
		{
			ARC_Log.Debug("ART", "S5 simulated shell gone after 10 s (exploded or deleted)");
			return;
		}
		ARC_Log.Debug("ART", string.Format("S5 simulated shell still exists at %1 (did not fall/explode)", m_SimShell.GetOrigin()));
		ARC_Util.DeleteEntity(m_SimShell);
		m_SimShell = null;
	}
}
