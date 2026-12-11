//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_ContactTracker.c
// Requisitos: ESC-05-T1, ESC-05-T2 (D-09, D-27)
// Garantia de acao continua: sem contato por noContactTimeoutSec, desvia um esquadrao inimigo para o jogador
// ou cria uma onda direcionada num anel de 300-420 m (sempre pelo orcamento do diretor, D-34).
//------------------------------------------------------------------------------------------------
class ARC_ContactTracker
{
	protected ARC_Core m_Core;
	protected ARC_DirectorModule m_Director;
	protected float m_fLastContact;
	protected float m_fCooldownUntil;

	protected static const float DIVERT_COOLDOWN_SEC = 180;
	protected static const float NO_BUDGET_RETRY_SEC = 30;

	//------------------------------------------------------------------------------------------------
	void ARC_ContactTracker(ARC_Core core, ARC_DirectorModule director)
	{
		m_Core = core;
		m_Director = director;
		Reset();
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_fLastContact = ARC_Util.Now();
		m_fCooldownUntil = 0;
	}

	//------------------------------------------------------------------------------------------------
	float SecondsSinceContact() { return ARC_Util.Now() - m_fLastContact; }

	//------------------------------------------------------------------------------------------------
	//! ESC-05-T1: chamado a cada tick do diretor.
	void Tick()
	{
		float now = ARC_Util.Now();
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		Faction bodyFaction = SCR_PlayerController.GetLocalControlledEntityFaction();
		if (!body || !bodyFaction || !ARC_Util.IsAlive(body))
		{
			m_fLastContact = now;
			return;
		}
		string mine = bodyFaction.GetFactionKey();
		vector playerPos = body.GetOrigin();
		ARC_CfgContact cc = Cfg().contact;
		if (EnemyWithin(mine, playerPos, cc.contactRadius))
		{
			m_fLastContact = now;
			return;
		}
		if (now - m_fLastContact < cc.noContactTimeoutSec || now < m_fCooldownUntil)
			return;
		CreateCombat(mine, playerPos);
	}

	//------------------------------------------------------------------------------------------------
	protected bool EnemyWithin(string mine, vector pos, float radius)
	{
		foreach (ARC_Squad s : m_Director.GetSquads())
		{
			if (s.m_sFaction == mine)
				continue;
			foreach (IEntity m : s.m_aMembers)
			{
				if (m && ARC_Util.DistXZ(m.GetOrigin(), pos) <= radius)
					return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-05-T2: desviar um esquadrao; senao, onda direcionada.
	protected void CreateCombat(string mine, vector playerPos)
	{
		float now = ARC_Util.Now();
		int silence = Math.Round(now - m_fLastContact);
		ARC_CfgContact cc = Cfg().contact;
		ARC_OrderPlanner planner = m_Director.GetPlanner();

		// 1. Desviar
		ARC_Squad best;
		float bestDist = float.MAX;
		foreach (ARC_Squad s : m_Director.GetSquads())
		{
			if (s.m_sFaction == mine || s.m_bPlayerSquad || s.m_eOrder == ARC_EOrder.DIRECTED || s.m_eOrder == ARC_EOrder.PLAYER_COMMAND)
				continue;
			if (now < s.m_fDivertCooldownUntil)
				continue;
			float limit = cc.divertSearchRadius;
			if (s.m_bMotorized && !s.m_bDismounted && s.m_Vehicle && ARC_Util.IsAlive(s.m_Vehicle))
				limit = cc.divertSearchRadiusMotorized;
			float d = ARC_Util.DistXZ(s.GetPosition(), playerPos);
			if (d <= limit && d < bestDist)
			{
				best = s;
				bestDist = d;
			}
		}
		if (best)
		{
			planner.AssignDirected(best, playerPos);
			best.m_fDivertCooldownUntil = now + DIVERT_COOLDOWN_SEC;
			Success(string.Format("No contact for %1 s: diverted squad %2 (%3 m)", silence, best.m_iId, Math.Round(bestDist)));
			return;
		}

		// 2. Onda direcionada
		string enemy = m_Director.OtherFaction(mine);
		ARC_FactionContent fc = m_Core.GetContent().Find(enemy);
		ARC_CfgIntensityLevel lvl = m_Director.GetIntensity();
		if (!fc || !lvl)
			return;
		int wanted = Math.RandomInt(lvl.squadSizeMin, lvl.squadSizeMax + 1);
		int size = m_Director.AllowedSquadSize(enemy, wanted);
		if (size == 0)
		{
			m_Director.FreeBudgetFor(lvl.squadSizeMin);
			size = m_Director.AllowedSquadSize(enemy, wanted);
		}
		if (size == 0)
		{
			ARC_Log.Warn("ESC", string.Format("No contact for %1 s: no budget for a directed wave", silence));
			m_fCooldownUntil = now + NO_BUDGET_RETRY_SEC;
			return;
		}
		vector p;
		if (!m_Core.GetPositionFinder().FindRingSpawn(enemy, playerPos, cc.directedSpawnMin, cc.directedSpawnMax, false, p))
		{
			ARC_Log.Debug("ESC", "Directed wave: no ring spawn point " + m_Core.GetPositionFinder().RejectSummary());
			m_fCooldownUntil = now + 5;   // tenta de novo logo (pode ter sido so a visao)
			return;
		}
		ARC_Squad squad = m_Director.CreateSquad(fc, p, size, false);
		if (!squad)
			return;
		planner.AssignDirected(squad, playerPos);
		Success(string.Format("No contact for %1 s: directed spawn squad %2 at %3 m", silence, squad.m_iId, Math.Round(ARC_Util.DistXZ(p, playerPos))));
	}

	//------------------------------------------------------------------------------------------------
	protected void Success(string msg)
	{
		float now = ARC_Util.Now();
		m_fCooldownUntil = now + Cfg().contact.cooldownSec;
		m_fLastContact = now;
		ARC_Log.Info("ESC", msg);
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Config Cfg() { return ARC_Runtime.Get().GetConfig(); }
}
