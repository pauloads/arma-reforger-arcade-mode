//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_OrderPlanner.c
// Requisitos: ESC-04-T1 a T4 (D-26, R-03); ESC-05-T3
// Ordens dos esquadroes da IA coerentes com a frente, com a maior parte dos combates perto do jogador.
//------------------------------------------------------------------------------------------------
class ARC_OrderPlanner
{
	protected ARC_Core m_Core;
	protected ARC_DirectorModule m_Director;
	protected int m_iCursor;    // rodizio do Tick

	// Conjuntos da ultima BuildTargets
	protected ref array<int> m_aAttack = {};
	protected ref array<int> m_aReinforce = {};
	protected ref array<int> m_aDefend = {};
	protected ref array<int> m_aPatrol = {};

	protected static const int NEAREST_CHOICES = 3;
	protected static const float PATROL_RADIUS = 30;
	protected static const float MOVE_RADIUS = 30;
	protected static const float DIRECTED_RADIUS = 100;
	protected static const float STUCK_ENEMY_RADIUS = 200;
	protected static const float STUCK_DELETE_MIN_DIST = 500;
	protected static const float STUCK_HIDE_RADIUS = 15;
	protected static const float DISMOUNT_FACTOR = 1.5;

	//------------------------------------------------------------------------------------------------
	void ARC_OrderPlanner(ARC_Core core, ARC_DirectorModule director)
	{
		m_Core = core;
		m_Director = director;
	}

	//------------------------------------------------------------------------------------------------
	// ESC-04-T1 — Conjuntos de alvos
	//------------------------------------------------------------------------------------------------
	void BuildTargets(string f)
	{
		ARC_SectorGrid grid = m_Core.GetGrid();
		string enemy = m_Director.OtherFaction(f);

		// attack: setores do inimigo vizinhos de setores de f
		array<int> candidates = {};
		grid.GetAttackTargets(f, candidates);
		m_aAttack.Clear();
		foreach (int idx : candidates)
		{
			if (grid.GetSector(idx).m_sOwner == enemy)
				m_aAttack.Insert(idx);
		}

		grid.GetContestedSectors(m_aReinforce);

		// defend: setores de f com inimigo vivo perto do centro
		array<vector> threats = {};
		CollectThreats(f, threats);
		float threatDist = grid.GetCellSize() / 2 + Cfg().orders.threatRadius;
		array<int> mine = {};
		grid.GetOwnedSectors(f, mine);
		m_aDefend.Clear();
		foreach (int s : mine)
		{
			vector c = grid.GetSector(s).m_vCenter;
			foreach (vector t : threats)
			{
				if (ARC_Util.DistXZ(c, t) < threatDist)
				{
					m_aDefend.Insert(s);
					break;
				}
			}
		}

		grid.GetRearSectors(f, m_aPatrol);
		if (m_aPatrol.IsEmpty())
			m_aPatrol.InsertAll(mine);
	}

	//------------------------------------------------------------------------------------------------
	//! Lideres dos esquadroes inimigos de f, mais o corpo do jogador se ele for inimigo de f.
	protected void CollectThreats(string f, notnull array<vector> outPos)
	{
		outPos.Clear();
		foreach (ARC_Squad s : m_Director.GetSquads())
		{
			if (s.m_sFaction == f)
				continue;
			IEntity leader = s.GetLeader();
			if (leader)
				outPos.Insert(leader.GetOrigin());
		}
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		Faction bodyFaction = SCR_PlayerController.GetLocalControlledEntityFaction();
		if (body && bodyFaction && bodyFaction.GetFactionKey() != f && ARC_Util.IsAlive(body))
			outPos.Insert(body.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	// ESC-04-T2 — Foco no jogador
	//------------------------------------------------------------------------------------------------
	//! inFocus/total dos esquadroes da IA de f (sem o do jogador e sem PLAYER_COMMAND).
	void FocusStats(string f, out int inFocus, out int total)
	{
		inFocus = 0;
		total = 0;
		vector playerPos = ARC_Util.GetPlayerPos();
		float focusRadius = Cfg().orders.focusRadius;
		foreach (ARC_Squad s : m_Director.GetSquads())
		{
			if (s.m_sFaction != f || s.m_bPlayerSquad || s.m_eOrder == ARC_EOrder.PLAYER_COMMAND)
				continue;
			total++;
			bool combatOrder = s.m_eOrder == ARC_EOrder.ATTACK || s.m_eOrder == ARC_EOrder.REINFORCE
				|| s.m_eOrder == ARC_EOrder.DEFEND || s.m_eOrder == ARC_EOrder.DIRECTED;
			if (combatOrder && ARC_Util.DistXZ(s.m_vTarget, playerPos) < focusRadius)
				inFocus++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Filtra attack/reinforce/defend para perto do jogador se o foco nao esta atendido. Retorna true se filtrou.
	protected bool ApplyFocus(string f)
	{
		int inFocus;
		int total;
		FocusStats(f, inFocus, total);
		float totalF = total;
		if (total > 0 && inFocus / totalF >= Cfg().orders.focusFraction)
			return false;

		vector playerPos = ARC_Util.GetPlayerPos();
		float r = Cfg().orders.focusRadius;
		array<int> a = {};
		array<int> rf = {};
		array<int> d = {};
		FilterNear(m_aAttack, playerPos, r, a);
		FilterNear(m_aReinforce, playerPos, r, rf);
		FilterNear(m_aDefend, playerPos, r, d);
		if (a.IsEmpty() && rf.IsEmpty() && d.IsEmpty())
			return false;   // nao ha frente perto do jogador: desfaz o filtro
		m_aAttack.Copy(a);
		m_aReinforce.Copy(rf);
		m_aDefend.Copy(d);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void FilterNear(array<int> src, vector pos, float radius, notnull array<int> outIdx)
	{
		ARC_SectorGrid grid = m_Core.GetGrid();
		outIdx.Clear();
		foreach (int idx : src)
		{
			if (ARC_Util.DistXZ(grid.GetSector(idx).m_vCenter, pos) < radius)
				outIdx.Insert(idx);
		}
	}

	//------------------------------------------------------------------------------------------------
	// ESC-04-T3 — Escolha da ordem
	//------------------------------------------------------------------------------------------------
	void AssignOrder(ARC_Squad s)
	{
		if (!s || s.m_eOrder == ARC_EOrder.PLAYER_COMMAND)
			return;
		BuildTargets(s.m_sFaction);
		bool focus = ApplyFocus(s.m_sFaction);

		ARC_CfgOrders co = Cfg().orders;
		float wA = 0;
		float wR = 0;
		float wD = 0;
		if (!m_aAttack.IsEmpty())
			wA = co.weightAttack;
		if (!m_aReinforce.IsEmpty())
			wR = co.weightReinforce;
		if (!m_aDefend.IsEmpty())
			wD = co.weightDefend;
		float wP = co.weightPatrol;
		if (m_aPatrol.IsEmpty())
			wP = 0;
		float sum = wA + wR + wD + wP;
		if (sum <= 0)
		{
			ARC_Log.Debug("ESC", string.Format("Squad %1: no order targets", s.m_iId));
			return;
		}

		float roll = Math.RandomFloat(0, sum);
		ARC_EOrder order;
		array<int> pool;
		if (roll < wA)
		{
			order = ARC_EOrder.ATTACK;
			pool = m_aAttack;
		}
		else if (roll < wA + wR)
		{
			order = ARC_EOrder.REINFORCE;
			pool = m_aReinforce;
		}
		else if (roll < wA + wR + wD)
		{
			order = ARC_EOrder.DEFEND;
			pool = m_aDefend;
		}
		else
		{
			order = ARC_EOrder.PATROL;
			pool = m_aPatrol;
		}

		int target = PickNearest(pool, s.GetPosition());
		if (target < 0)
			return;
		ARC_SectorGrid grid = m_Core.GetGrid();
		vector pos;
		if (order == ARC_EOrder.DEFEND)
			pos = grid.GetSector(target).m_vCenter;
		else
			pos = grid.RandomPointInSector(target);

		IssueOrder(s, order, target, pos);
		ARC_Log.Debug("ESC", string.Format("Squad %1 order %2 sector %3 dist %4 focus=%5", s.m_iId, typename.EnumToString(ARC_EOrder, order),
			target, Math.Round(ARC_Util.DistXZ(pos, s.GetPosition())), focus));
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-05-T2: SearchAndDestroy na posicao do jogador (com desembarque a 250 m se motorizado).
	void AssignDirected(ARC_Squad s, vector target)
	{
		IssueOrder(s, ARC_EOrder.DIRECTED, m_Core.GetGrid().GetSectorIndexAt(target), target);
	}

	//------------------------------------------------------------------------------------------------
	//! Waypoints da ordem, com a sequencia de desembarque do motorizado (passo 5) e o registro (passo 6).
	protected void IssueOrder(ARC_Squad s, ARC_EOrder order, int sector, vector pos)
	{
		ARC_CfgOrders co = Cfg().orders;
		ResourceName wp = ARC_Resources.WP_SEARCH_DESTROY;
		float radius = co.attackCompletionRadius;
		if (order == ARC_EOrder.DEFEND)
		{
			wp = ARC_Resources.WP_DEFEND;
			radius = co.defendRadius;
		}
		else if (order == ARC_EOrder.PATROL)
		{
			wp = ARC_Resources.WP_MOVE;
			radius = PATROL_RADIUS;
		}
		else if (order == ARC_EOrder.DIRECTED)
		{
			radius = DIRECTED_RADIUS;
		}

		vector from = s.GetPosition();
		bool mounted = s.m_bMotorized && !s.m_bDismounted && s.m_Vehicle && ARC_Util.IsAlive(s.m_Vehicle);
		float dist = ARC_Util.DistXZ(from, pos);
		if (mounted && dist > DISMOUNT_FACTOR * co.motorizedDismountDistance)
		{
			vector dir = pos - from;
			dir[1] = 0;
			dir.Normalize();
			vector d = ARC_Util.SnapToGround(pos - dir * co.motorizedDismountDistance);
			ARC_WaypointUtil.Assign(s, ARC_Resources.WP_MOVE, d, MOVE_RADIUS, false);
			ARC_WaypointUtil.Append(s, ARC_Resources.WP_GET_OUT, d, MOVE_RADIUS, false);
			ARC_WaypointUtil.Append(s, wp, pos, radius, false);
		}
		else
			ARC_WaypointUtil.Assign(s, wp, pos, radius, false);

		float now = ARC_Util.Now();
		s.m_eOrder = order;
		s.m_iTargetSector = sector;
		s.m_vTarget = pos;
		s.m_fOrderTime = now;
		s.m_vStuckRefPos = from;
		s.m_fStuckRefTime = now;
		s.m_iStuckStrikes = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Sorteia um entre os 3 setores mais proximos de pos.
	protected int PickNearest(array<int> pool, vector pos)
	{
		if (!pool || pool.IsEmpty())
			return -1;
		ARC_SectorGrid grid = m_Core.GetGrid();
		array<int> best = {};
		array<float> bestD = {};
		foreach (int idx : pool)
		{
			float d = ARC_Util.DistXZ(grid.GetSector(idx).m_vCenter, pos);
			int at = bestD.Count();
			for (int i = 0; i < bestD.Count(); i++)
			{
				if (d < bestD[i])
				{
					at = i;
					break;
				}
			}
			if (at >= NEAREST_CHOICES)
				continue;
			best.InsertAt(idx, at);
			bestD.InsertAt(d, at);
			if (best.Count() > NEAREST_CHOICES)
			{
				best.Remove(NEAREST_CHOICES);
				bestD.Remove(NEAREST_CHOICES);
			}
		}
		return best.GetRandomElement();
	}

	//------------------------------------------------------------------------------------------------
	// ESC-04-T4 — Reatribuicao
	//------------------------------------------------------------------------------------------------
	void Tick()
	{
		array<ref ARC_Squad> squads = m_Director.GetSquads();
		int n = squads.Count();
		if (n == 0)
			return;
		int budget = Math.Min(Cfg().performance.squadsPerTick, n);
		float now = ARC_Util.Now();
		ARC_CfgOrders co = Cfg().orders;
		for (int k = 0; k < budget; k++)
		{
			if (squads.IsEmpty())
				return;
			if (m_iCursor >= squads.Count())
				m_iCursor = 0;
			ARC_Squad s = squads[m_iCursor];
			m_iCursor++;
			// TRC-01-T6: o esquadrao do jogador que nao o lidera continua recebendo ordens do diretor.
			if (s.m_eOrder == ARC_EOrder.PLAYER_COMMAND || s.m_bPlayerLeads)
				continue;

			if (s.m_eOrder == ARC_EOrder.NONE || !s.m_Group || !s.m_Group.GetCurrentWaypoint() || now - s.m_fOrderTime > co.orderTimeoutSec)
			{
				AssignOrder(s);
				continue;
			}

			// Parado (R-03)
			if (now - s.m_fStuckRefTime < co.stuckCheckSec)
				continue;
			IEntity leader = s.GetLeader();
			if (!leader)
				continue;
			vector lp = leader.GetOrigin();
			bool moved = ARC_Util.DistXZ(lp, s.m_vStuckRefPos) >= co.stuckMinMove;
			s.m_vStuckRefPos = lp;
			s.m_fStuckRefTime = now;
			if (moved || m_Director.HasEnemyNear(s.m_sFaction, lp, STUCK_ENEMY_RADIUS) || PlayerEnemyNear(s.m_sFaction, lp, STUCK_ENEMY_RADIUS))
			{
				s.m_iStuckStrikes = 0;
				continue;
			}
			s.m_iStuckStrikes++;
			if (s.m_iStuckStrikes >= 2 && ARC_Util.DistXZ(lp, ARC_Util.GetPlayerPos()) > STUCK_DELETE_MIN_DIST
				&& m_Core.GetVisibility().IsHidden(lp, STUCK_HIDE_RADIUS, s.m_Vehicle != null))
			{
				ARC_Log.Warn("ESC", string.Format("Squad %1 stuck twice at %2; removed", s.m_iId, lp.ToString()));
				m_Director.RemoveSquad(s, true);
				m_iCursor--;
				continue;
			}
			ARC_Log.Debug("ESC", string.Format("Squad %1 stuck (strike %2); reassigning", s.m_iId, s.m_iStuckStrikes));
			int strikes = s.m_iStuckStrikes;
			AssignOrder(s);
			s.m_iStuckStrikes = strikes;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool PlayerEnemyNear(string f, vector pos, float radius)
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		Faction bodyFaction = SCR_PlayerController.GetLocalControlledEntityFaction();
		if (!body || !bodyFaction || bodyFaction.GetFactionKey() == f)
			return false;
		return ARC_Util.DistXZ(body.GetOrigin(), pos) < radius;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Config Cfg() { return ARC_Runtime.Get().GetConfig(); }
}
