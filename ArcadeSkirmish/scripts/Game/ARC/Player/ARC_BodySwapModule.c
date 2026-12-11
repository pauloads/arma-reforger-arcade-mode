//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_BodySwapModule.c
// Requisitos: TRC-01 (T1, T2, T4, T6), TRC-03 (T1 a T3), TRC-04-T1, TRC-05 (T1, T2); D-34
// Modulo TRC: ao morrer, o jogador escolhe um aliado elegivel (ou a troca e automatica) e o assume.
// Sem elegiveis, chega um esquadrao de reforco, sempre pelo orcamento com reserva do diretor (teto rigido).
//------------------------------------------------------------------------------------------------
enum ARC_ESwapState
{
	ALIVE,            // jogador num corpo vivo
	DEAD_DELAY,       // morreu; esperando openDelaySec
	CHOOSING,         // tela de troca aberta
	WAITING_REINFORCE,// sem elegiveis; contagem regressiva (TRC-05)
	POSSESSING        // posse pedida, aguardando conclusao
}

//------------------------------------------------------------------------------------------------
class ARC_BodySwapModule : ARC_Module
{
	protected ARC_Core m_Core;
	protected ARC_ESwapState m_eState = ARC_ESwapState.ALIVE;
	protected float m_fStateTime;
	protected vector m_vDeathPos;
	protected IEntity m_DeadBody;
	protected bool m_bLastThirdPerson;
	protected float m_fSelectTime;
	protected float m_fRefreshAccum;
	protected bool m_bTargetWasLeader;      // T6: o alvo era o lider do grupo antes da posse
	protected int m_iReinforceAttempts;
	protected float m_fReinforceStart;
	protected bool m_bReinforceDelayed;     // sem vaga no teto: a pagina mostra swap.reinforce_delayed
	protected ref array<IEntity> m_aCandidates = {};

	protected static const float REFRESH_SEC = 1.0;
	protected static const float SEEN_RECENT_SEC = 3;
	protected static const int MAX_EYE_TRACES = 20;
	protected static const float EYE_HEIGHT = 1.6;
	protected static const float CREATE_RETRY_SEC = 5;

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "TRC"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 0.25; }

	//------------------------------------------------------------------------------------------------
	//! Precisa dos esquadroes aliados e do ponto de surgimento aliado do diretor.
	override void GetDependencies(notnull array<string> outIds)
	{
		outIds.Insert("ESC");
	}

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Core core)
	{
		m_Core = core;
		ARC_Runtime.Get().GetEvents().m_OnPlayerBodyChanged.Insert(OnPlayerBodyChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		ARC_Runtime rt = ARC_Runtime.Get();
		if (rt && rt.GetEvents())
			rt.GetEvents().m_OnPlayerBodyChanged.Remove(OnPlayerBodyChanged);
		CloseSwapPage();
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishStart(ARC_SkirmishSetup setup)
	{
		SetState(ARC_ESwapState.ALIVE);
		m_aCandidates.Clear();
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishEnd()
	{
		CloseSwapPage();
		SetState(ARC_ESwapState.ALIVE);
		m_aCandidates.Clear();
	}

	//------------------------------------------------------------------------------------------------
	// TRC-01-T1 — Tick
	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		float now = ARC_Util.Now();
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();

		if (m_eState == ARC_ESwapState.ALIVE)
		{
			if (body && !ARC_PossessionService.IsDeadOrNull(body))
			{
				m_bLastThirdPerson = ARC_PossessionService.IsThirdPerson(body);
				return;
			}
			// Rede de seguranca: o corpo morreu sem o evento do game mode.
			if (body && !m_Core.GetPossession().IsPending())
				OnPlayerKilled(body, null);
			return;
		}

		if (m_eState == ARC_ESwapState.DEAD_DELAY)
		{
			if (now - m_fStateTime >= Cfg().swap.openDelaySec)
				ChooseOrReinforce();
			return;
		}

		m_fRefreshAccum += dt;
		bool refreshNow = m_fRefreshAccum >= REFRESH_SEC;
		if (refreshNow)
			m_fRefreshAccum = 0;

		if (m_eState == ARC_ESwapState.CHOOSING)
		{
			if (!refreshNow)
				return;
			RefreshCandidates();
			if (m_aCandidates.IsEmpty())
				StartReinforce();
			return;
		}

		if (m_eState == ARC_ESwapState.WAITING_REINFORCE)
		{
			if (refreshNow)
			{
				RefreshCandidates();
				if (!m_aCandidates.IsEmpty())
				{
					ARC_Log.Info("TRC", "Ally became eligible while waiting for reinforcement");
					ChooseOrReinforce();
					return;
				}
			}
			if (now - m_fStateTime >= Cfg().swap.noAlliesWaitSec)
				SpawnReinforcementAndPossess();
			return;
		}

		if (m_eState == ARC_ESwapState.POSSESSING)
		{
			if (now - m_fStateTime > Cfg().possession.timeoutSec + 1)
			{
				ARC_Log.Warn("TRC", "Possession did not complete; retrying");
				SetState(ARC_ESwapState.DEAD_DELAY);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Fluxo do DEAD_DELAY: troca automatica, tela de troca ou reforco.
	protected void ChooseOrReinforce()
	{
		RefreshCandidates();
		if (m_aCandidates.IsEmpty())
		{
			StartReinforce();
			return;
		}
		if (m_Core.GetSettings().assists.autoSwap)
		{
			CloseSwapPage();
			SwapTo(NearestTo(m_vDeathPos));
			return;
		}
		SetState(ARC_ESwapState.CHOOSING);
		if (!IsSwapPageOpen())
			ARC_PanelMenu.OpenWithPage(new ARC_SwapPage());
	}

	//------------------------------------------------------------------------------------------------
	// TRC-01-T2 — Morte do jogador
	//------------------------------------------------------------------------------------------------
	void OnPlayerKilled(IEntity victim, IEntity killer)
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (!victim || victim != body || m_eState != ARC_ESwapState.ALIVE)
			return;
		m_vDeathPos = victim.GetOrigin();
		m_DeadBody = victim;
		ARC_DirectorModule director = m_Core.GetDirector();
		ARC_Squad sq;
		if (director)
			sq = director.FindSquadOf(victim);
		m_Core.GetEvents().m_OnPlayerKilled.Invoke(victim, killer, sq);
		if (sq)
		{
			if (sq.m_eOrder == ARC_EOrder.PLAYER_COMMAND)
				sq.m_eOrder = ARC_EOrder.NONE;   // o diretor replaneja e o esquadrao segue lutando
			sq.m_bPlayerLeads = false;
			sq.m_bPlayerSquad = false;
		}
		ARC_Log.Info("TRC", "Player killed at " + m_vDeathPos.ToString());
		SetState(ARC_ESwapState.DEAD_DELAY);
	}

	//------------------------------------------------------------------------------------------------
	// TRC-03 — Elegibilidade
	//------------------------------------------------------------------------------------------------
	void RefreshCandidates()
	{
		m_aCandidates.Clear();
		ARC_DirectorModule director = m_Core.GetDirector();
		ARC_SkirmishSetup setup = m_Core.GetActiveSetup();
		if (!director || !setup)
			return;
		int traceBudget = MAX_EYE_TRACES;
		foreach (ARC_Squad s : director.GetSquads())
		{
			if (s.m_sFaction != setup.playerFaction)
				continue;
			foreach (IEntity m : s.m_aMembers)
			{
				if (IsEligibleInternal(m, director, setup.playerFaction, traceBudget))
					m_aCandidates.Insert(m);
			}
		}
		SortByDistance(m_aCandidates, m_vDeathPos);
	}

	//------------------------------------------------------------------------------------------------
	//! Revalidacao de um soldado (SwapTo).
	bool IsEligible(IEntity e)
	{
		ARC_DirectorModule director = m_Core.GetDirector();
		ARC_SkirmishSetup setup = m_Core.GetActiveSetup();
		if (!director || !setup)
			return false;
		ARC_Squad s = director.FindSquadOf(e);
		if (!s || s.m_sFaction != setup.playerFaction)
			return false;
		int budget = MAX_EYE_TRACES;
		return IsEligibleInternal(e, director, setup.playerFaction, budget);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsEligibleInternal(IEntity e, ARC_DirectorModule director, string faction, inout int traceBudget)
	{
		if (!e || e == m_DeadBody)
			return false;
		ChimeraCharacter ch = ChimeraCharacter.Cast(e);
		if (!ch)
			return false;
		CharacterControllerComponent cc = ch.GetCharacterController();
		if (!cc || cc.GetLifeState() != ECharacterLifeState.ALIVE)
			return false;
		return !EnemyVisibleNear(ch, director, faction, traceBudget);
	}

	//------------------------------------------------------------------------------------------------
	//! Algum inimigo visivel para o soldado a menos de minEnemyDistance? Percepcao; plano B por tracado olho a olho.
	protected bool EnemyVisibleNear(ChimeraCharacter ch, ARC_DirectorModule director, string faction, inout int traceBudget)
	{
		float minDist = Cfg().swap.minEnemyDistance;
		vector pos = ch.GetOrigin();
		PerceptionComponent perc = PerceptionComponent.Cast(ch.FindComponent(PerceptionComponent));
		if (perc)
		{
			array<BaseTarget> targets = {};
			perc.GetTargetsList(targets, ETargetCategory.ENEMY);
			foreach (BaseTarget t : targets)
			{
				if (!t || t.GetTimeSinceSeen() >= SEEN_RECENT_SEC)
					continue;
				IEntity te = t.GetTargetEntity();
				if (te && ARC_Util.DistXZ(te.GetOrigin(), pos) < minDist)
					return true;
			}
			return false;
		}

		// Plano B
		BaseWorld world = GetGame().GetWorld();
		foreach (ARC_Squad s : director.GetSquads())
		{
			if (s.m_sFaction == faction)
				continue;
			foreach (IEntity m : s.m_aMembers)
			{
				if (!m || ARC_Util.DistXZ(m.GetOrigin(), pos) >= minDist)
					continue;
				if (traceBudget <= 0)
					return true;   // sem orcamento: inelegivel
				traceBudget--;
				TraceParam trace = new TraceParam();
				trace.Start = pos + Vector(0, EYE_HEIGHT, 0);
				trace.End = m.GetOrigin() + Vector(0, EYE_HEIGHT, 0);
				trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
				array<IEntity> exclude = {};
				exclude.Insert(ch);
				exclude.Insert(m);
				trace.ExcludeArray = exclude;
				if (world.TraceMove(trace, null) >= 0.99)
					return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void SortByDistance(array<IEntity> list, vector from)
	{
		for (int a = 1; a < list.Count(); a++)
		{
			IEntity v = list[a];
			float dv = ARC_Util.DistXZ(v.GetOrigin(), from);
			int b = a - 1;
			while (b >= 0 && ARC_Util.DistXZ(list[b].GetOrigin(), from) > dv)
			{
				list[b + 1] = list[b];
				b--;
			}
			list[b + 1] = v;
		}
	}

	//------------------------------------------------------------------------------------------------
	IEntity NearestTo(vector pos)
	{
		IEntity best;
		float bestD = float.MAX;
		foreach (IEntity e : m_aCandidates)
		{
			if (!e)
				continue;
			float d = ARC_Util.DistXZ(e.GetOrigin(), pos);
			if (d < bestD)
			{
				bestD = d;
				best = e;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! TRC-01: o candidato com menor distancia a frente.
	IEntity NearestToFront()
	{
		ARC_SectorGrid grid = m_Core.GetGrid();
		IEntity best;
		float bestD = float.MAX;
		foreach (IEntity e : m_aCandidates)
		{
			if (!e)
				continue;
			float d = grid.DistanceToFront(e.GetOrigin());
			if (d < bestD)
			{
				bestD = d;
				best = e;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	// TRC-01-T4 — Executar a troca
	//------------------------------------------------------------------------------------------------
	void SwapTo(IEntity target)
	{
		if (!target || !IsEligible(target))
		{
			m_Core.GetNotify().Show(ARC_Loc.T("swap.no_longer_eligible"));
			RefreshCandidates();
			return;
		}
		ARC_DirectorModule director = m_Core.GetDirector();
		ARC_Squad sq = director.FindSquadOf(target);
		m_bTargetWasLeader = false;
		if (sq && sq.m_Group && sq.m_Group.GetLeaderEntity() == target)
			m_bTargetWasLeader = true;
		m_fSelectTime = ARC_Util.Now();
		CloseSwapPage();
		SetState(ARC_ESwapState.POSSESSING);
		if (!m_Core.GetPossession().Possess(target))
		{
			m_Core.GetNotify().Show(ARC_Loc.T("core.possess_failed"));
			SetState(ARC_ESwapState.DEAD_DELAY);
		}
	}

	//------------------------------------------------------------------------------------------------
	// TRC-01-T6 — Esquadrao do jogador e lideranca (qualquer posse)
	//------------------------------------------------------------------------------------------------
	protected void OnPlayerBodyChanged(IEntity oldBody, IEntity newBody)
	{
		ARC_DirectorModule director = m_Core.GetDirector();
		if (director && m_Core.IsRunning())
		{
			ARC_Squad oldSq = director.FindSquadOf(oldBody);
			ARC_Squad newSq = director.FindSquadOf(newBody);
			if (oldSq && oldSq != newSq)
			{
				oldSq.m_bPlayerSquad = false;
				oldSq.m_bPlayerLeads = false;
				if (oldSq.m_eOrder == ARC_EOrder.PLAYER_COMMAND)
					oldSq.m_eOrder = ARC_EOrder.NONE;
			}
			if (newSq)
				ApplyLeadership(newSq, newBody);
		}

		if (m_eState == ARC_ESwapState.POSSESSING)
		{
			ARC_PossessionService.SetThirdPerson(newBody, m_bLastThirdPerson);
			ARC_Log.Info("TRC", string.Format("Swap took %1 s", ARC_Util.Now() - m_fSelectTime));
		}
		if (m_eState != ARC_ESwapState.ALIVE)
		{
			SetState(ARC_ESwapState.ALIVE);
			m_DeadBody = null;
		}
		m_bTargetWasLeader = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyLeadership(ARC_Squad sq, IEntity newBody)
	{
		sq.m_bPlayerSquad = true;
		bool wasLeader = m_bTargetWasLeader || sq.m_eOrder == ARC_EOrder.PLAYER_COMMAND;
		bool leads = Cfg().swap.alwaysLeadOnTakeover || wasLeader;
		ARC_SquadCommandModule inf = m_Core.GetCommand();
		if (leads && inf)
		{
			sq.m_bPlayerLeads = true;
			sq.m_eOrder = ARC_EOrder.PLAYER_COMMAND;
			inf.IssueDefaultFollow(sq);
		}
		else
		{
			sq.m_bPlayerLeads = false;
			if (sq.m_eOrder == ARC_EOrder.PLAYER_COMMAND)
				sq.m_eOrder = ARC_EOrder.NONE;   // o diretor volta a dar ordens
		}
		ARC_Log.Info("TRC", string.Format("Player in squad %1 (leads=%2)", sq.m_iId, sq.m_bPlayerLeads));
	}

	//------------------------------------------------------------------------------------------------
	// TRC-05 — Reforco
	//------------------------------------------------------------------------------------------------
	protected void StartReinforce()
	{
		if (m_eState == ARC_ESwapState.WAITING_REINFORCE)
			return;
		m_iReinforceAttempts = 0;
		m_bReinforceDelayed = false;
		m_fReinforceStart = ARC_Util.Now();
		SetState(ARC_ESwapState.WAITING_REINFORCE);
		ARC_Log.Info("TRC", "No eligible allies; reinforcement countdown");
		if (!IsSwapPageOpen())
			m_Core.GetNotify().Show(string.Format(ARC_Loc.T("swap.reinforce_countdown"), Math.Round(Cfg().swap.noAlliesWaitSec)), 4);
	}

	//------------------------------------------------------------------------------------------------
	//! TRC-05-T2: libera vaga (D-22, depois sem a distancia minima), cria o esquadrao do jogador e assume o lider.
	protected void SpawnReinforcementAndPossess()
	{
		ARC_DirectorModule director = m_Core.GetDirector();
		ARC_SkirmishSetup setup = m_Core.GetActiveSetup();
		if (!director || !setup || !director.GetIntensity())
			return;
		string f = setup.playerFaction;
		int need = director.GetIntensity().squadSizeMin;
		if (director.AllowedSquadSize(f, need, true) == 0)
			director.FreeBudgetFor(need);
		if (director.AllowedSquadSize(f, need, true) == 0)
			director.FreeBudgetFor(need, true);
		if (director.AllowedSquadSize(f, need, true) == 0)
		{
			WaitForBudget(director);
			return;
		}

		ARC_Squad sq = director.CreatePlayerSquad();
		if (!sq || !sq.GetLeader())
		{
			if (director.AllowedSquadSize(f, need, true) == 0)
			{
				WaitForBudget(director);
				return;
			}
			ARC_Log.Warn("TRC", "Reinforcement squad creation failed with budget available; retrying");
			m_fStateTime = ARC_Util.Now() - Cfg().swap.noAlliesWaitSec + CREATE_RETRY_SEC;
			return;
		}
		ARC_Log.Info("TRC", string.Format("Reinforcement after %1 s, %2 attempts", ARC_Util.Now() - m_fReinforceStart, m_iReinforceAttempts + 1));
		m_bTargetWasLeader = true;
		m_fSelectTime = ARC_Util.Now();
		CloseSwapPage();
		SetState(ARC_ESwapState.POSSESSING);
		if (!m_Core.GetPossession().Possess(sq.GetLeader()))
		{
			m_Core.GetNotify().Show(ARC_Loc.T("core.possess_failed"));
			SetState(ARC_ESwapState.DEAD_DELAY);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForBudget(ARC_DirectorModule director)
	{
		m_iReinforceAttempts++;
		m_fStateTime = ARC_Util.Now() - Cfg().swap.noAlliesWaitSec + Cfg().swap.reinforceRetrySec;
		if (m_iReinforceAttempts == 1)
		{
			m_bReinforceDelayed = true;
			m_Core.GetNotify().Show(ARC_Loc.T("swap.reinforce_delayed"));
		}
		if (m_iReinforceAttempts == 1 || m_iReinforceAttempts % 5 == 0)
			ARC_Log.Warn("TRC", string.Format("Reinforcement waiting for budget: attempt %1, alive %2/%3", m_iReinforceAttempts,
				director.TotalAlive(), director.GetCap()));
	}

	//------------------------------------------------------------------------------------------------
	// Acesso (ARC_SwapPage)
	//------------------------------------------------------------------------------------------------
	array<IEntity> GetCandidates() { return m_aCandidates; }
	vector GetDeathPos() { return m_vDeathPos; }
	ARC_ESwapState GetState() { return m_eState; }
	bool IsReinforceDelayed() { return m_bReinforceDelayed; }

	//------------------------------------------------------------------------------------------------
	//! Segundos ate o reforco (contagem da tela).
	float ReinforceSecondsLeft()
	{
		return Math.Max(0, Cfg().swap.noAlliesWaitSec - (ARC_Util.Now() - m_fStateTime));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetState(ARC_ESwapState s)
	{
		m_eState = s;
		m_fStateTime = ARC_Util.Now();
		m_fRefreshAccum = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsSwapPageOpen()
	{
		return ARC_SwapPage.Cast(ARC_PanelMenu.GetCurrentPage()) != null;
	}

	//------------------------------------------------------------------------------------------------
	protected void CloseSwapPage()
	{
		if (IsSwapPageOpen())
			ARC_PanelMenu.CloseCurrent();
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Config Cfg() { return ARC_Runtime.Get().GetConfig(); }
}
