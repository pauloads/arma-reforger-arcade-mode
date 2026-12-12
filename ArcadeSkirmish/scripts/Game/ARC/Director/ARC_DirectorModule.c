//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_DirectorModule.c
// Requisitos: ESC-02, ESC-03 (T3 a T7), ESC-04, ESC-05, RNF-01, RNF-03; D-15, D-22, D-23, D-24, D-34
// Modulo ESC (diretor): orcamento com teto rigido, equilibrio entre faccoes, povoamento inicial, ondas,
// ciclo dos esquadroes e limpeza. Todo soldado da IA nasce aqui, via AllowedSquadSize (D-34, sem excecao).
// E4: ordens pelo ARC_OrderPlanner (substitui a ordem provisoria da E3) e acao continua pelo ARC_ContactTracker.
//------------------------------------------------------------------------------------------------
class ARC_DirectorModule : ARC_Module
{
	protected ARC_Core m_Core;
	protected ref array<ref ARC_Squad> m_aSquads = {};
	protected ref ARC_SquadFactory m_Factory = new ARC_SquadFactory();
	protected ref ARC_Cleanup m_Cleanup;
	protected string m_sPlayerFaction;
	protected string m_sEnemyFaction;
	protected ARC_CfgIntensityLevel m_Intensity;
	protected int m_iIntensityIndex;
	protected int m_iNextSquadId = 1;
	protected bool m_bActive;
	protected ref ARC_OrderPlanner m_Planner;       // E4 (ESC-04)
	protected ref ARC_ContactTracker m_Contact;     // E4 (ESC-05)
	protected int m_iExternalReserve;               // E11 (CORE-T12, D-67): vagas reservadas por outros modulos (ART)

	// T5b
	protected bool m_bInitialFill;
	protected int m_iFillTurn;          // 0 = jogador, 1 = inimigo
	protected int m_iFillFailures;
	protected float m_fNextWavePlayer;
	protected float m_fNextWaveEnemy;

	protected static const int INITIAL_FILL_MAX_FAILURES = 30;
	protected static const float WAVE_RETRY_SEC = 5;
	protected static const float FREE_MIN_DISTANCE = 1000;
	protected static const float FREE_HIDE_RADIUS = 15;

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "ESC"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 1.0; }

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Core core)
	{
		m_Core = core;
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishStart(ARC_SkirmishSetup setup)
	{
		RemoveAllSquads();
		m_sPlayerFaction = setup.playerFaction;
		m_sEnemyFaction = setup.enemyFaction;
		m_iIntensityIndex = Math.ClampInt(setup.intensity, 0, 3);
		m_Intensity = IntensityLevel(m_iIntensityIndex);
		m_Cleanup = new ARC_Cleanup(m_Core.GetVisibility());
		m_Planner = new ARC_OrderPlanner(m_Core, this);
		m_Contact = new ARC_ContactTracker(m_Core, this);
		m_bInitialFill = true;
		m_iFillTurn = 0;
		m_iFillFailures = 0;
		m_bActive = true;

		// ESC-03-T3 (R-05): limite de IA da engine = teto + margem
		SCR_AIWorld aiWorld = SCR_AIWorld.Cast(GetGame().GetAIWorld());
		int wanted = m_Intensity.maxSoldiers + Cfg().director.aiLimitMargin;
		if (aiWorld)
		{
			if (aiWorld.GetLimitOfActiveAIs() < wanted)
				aiWorld.SetLimitOfActiveAIs(wanted);
			ARC_Log.Info("ESC", string.Format("AI world limit %1 (wanted %2)", aiWorld.GetLimitOfActiveAIs(), wanted));
		}
		else
			ARC_Log.Warn("ESC", "No SCR_AIWorld; engine AI limit not adjusted");

		ARC_Log.Info("ESC", string.Format("Director start: %1 vs %2, intensity %3 (cap %4, squads %5-%6, wave %7 s, motorized %8), reserve %9",
			m_sPlayerFaction, m_sEnemyFaction, m_iIntensityIndex, m_Intensity.maxSoldiers, m_Intensity.squadSizeMin,
			m_Intensity.squadSizeMax, m_Intensity.waveIntervalSec, m_Intensity.motorizedChance, ReservedSlots()));
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishEnd()
	{
		m_bActive = false;
		RemoveAllSquads();
		if (m_Cleanup)
			m_Cleanup.Flush();   // E5 (ESC-01-T7): apaga o que estiver fora da visao e esquece o resto
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		OnSkirmishEnd();
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-03-T5: a cada 1 s.
	override void Tick(float dt)
	{
		if (!m_bActive)
			return;
		m_Core.GetVisibility().ResetBudget();
		RefreshSquads();
		m_Cleanup.Tick(dt);
		SpawnStep();
		m_Planner.Tick();
		m_Contact.Tick();
	}

	//------------------------------------------------------------------------------------------------
	// ESC-03-T4 — Orcamento e equilibrio
	//------------------------------------------------------------------------------------------------
	int GetCap()
	{
		if (!m_Intensity)
			return 0;
		return m_Intensity.maxSoldiers;
	}

	//------------------------------------------------------------------------------------------------
	//! Vivos da faccao nos esquadroes, mais o peso do jogador quando o corpo dele nao e de nenhum esquadrao (D-15).
	int CountAlive(string faction)
	{
		int n = 0;
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.m_sFaction == faction)
				n += s.AliveCount();
		}
		if (faction == m_sPlayerFaction)
		{
			IEntity body = SCR_PlayerController.GetLocalControlledEntity();
			if (body && ARC_Util.IsAlive(body) && !FindSquadOf(body))
				n += Cfg().director.playerBudgetWeight;
		}
		return n;
	}

	//------------------------------------------------------------------------------------------------
	int TotalAlive() { return CountAlive(m_sPlayerFaction) + CountAlive(m_sEnemyFaction); }

	//------------------------------------------------------------------------------------------------
	//! Vagas do teto que so o esquadrao do jogador pode usar (D-34).
	int ReservedSlots()
	{
		if (!m_Intensity)
			return 0;
		return m_Intensity.squadSizeMin * Cfg().director.reinforcementReserveSquads + m_iExternalReserve;
	}

	//------------------------------------------------------------------------------------------------
	//! E11 (CORE-T12, D-67): vagas do teto reservadas por outro modulo (guarnicao do ART), sempre contadas.
	void SetExternalReserve(int n)
	{
		m_iExternalReserve = Math.Max(0, n);
		ARC_Log.Info("ESC", string.Format("External reserve set to %1", m_iExternalReserve));
	}

	//------------------------------------------------------------------------------------------------
	SCR_AIGroup SpawnSupportCrew(ARC_FactionContent fc, vector pos, int size, vector fwd, notnull array<IEntity> outMembers)
	{
		return m_Factory.SpawnCrew(fc, pos, size, fwd, outMembers);
	}

	//------------------------------------------------------------------------------------------------
	//! Tamanho autorizado pelo teto e pelo equilibrio; 0 se menor que squadSizeMin. Unica porta de entrada de IA (D-34).
	int AllowedSquadSize(string faction, int wanted, bool forPlayerSquad = false)
	{
		if (!m_Intensity)
			return 0;
		int cap = m_Intensity.maxSoldiers;
		int size;
		if (forPlayerSquad)
		{
			int freeAll = cap - TotalAlive() - m_iExternalReserve;   // E11 (CORE-T12): a guarnicao do ART tambem e reservada
			size = Math.Min(wanted, freeAll);
		}
		else
		{
			int free = cap - ReservedSlots() - TotalAlive();
			string otherFaction = m_sEnemyFaction;
			if (faction == m_sEnemyFaction)
				otherFaction = m_sPlayerFaction;
			int other = CountAlive(otherFaction);
			int floorVal = m_Intensity.squadSizeMax;
			// E9: + folga de um esquadrao (teste 5 da E3). Sem ela, com as duas faccoes perto de squadSizeMax, nenhuma crescia
			// (ex.: floor(8 * 1.3) - 8 = 2 < squadSizeMin) e o povoamento travava em ~15 soldados.
			int allowedForFaction = Math.Floor(Math.Max(other, floorVal) * (1 + Cfg().director.maxImbalance)) + m_Intensity.squadSizeMax - CountAlive(faction);
			size = Math.Min(wanted, Math.Min(free, allowedForFaction));
		}
		if (size >= m_Intensity.squadSizeMin)
			return size;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	ARC_Squad FindSquadOf(IEntity e)
	{
		if (!e)
			return null;
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.Contains(e))
				return s;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	ARC_Squad GetSquadById(int id)
	{
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.m_iId == id)
				return s;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Algum soldado vivo de esquadrao de outra faccao a menos de 'radius' de pos (ESC-02-T2, D-25).
	bool HasEnemyNear(string faction, vector pos, float radius)
	{
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.m_sFaction == faction)
				continue;
			foreach (IEntity m : s.m_aMembers)
			{
				if (m && ARC_Util.DistXZ(m.GetOrigin(), pos) < radius)
					return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// ESC-03-T5a — Ciclo dos esquadroes
	//------------------------------------------------------------------------------------------------
	protected void RefreshSquads()
	{
		for (int i = m_aSquads.Count() - 1; i >= 0; i--)
		{
			ARC_Squad s = m_aSquads[i];
			for (int k = s.m_aMembers.Count() - 1; k >= 0; k--)
			{
				IEntity m = s.m_aMembers[k];
				if (!m)
				{
					s.m_aMembers.Remove(k);
					continue;
				}
				if (!ARC_Util.IsAlive(m))
				{
					s.m_aMembers.Remove(k);
					m_Cleanup.RegisterBody(m);
					m_Core.GetEvents().m_OnCharacterKilled.Invoke(m, null, s);
				}
			}
			if (s.m_Vehicle && !ARC_Util.IsAlive(s.m_Vehicle))
			{
				m_Cleanup.RegisterWreck(s.m_Vehicle);
				s.m_Vehicle = null;
			}
			// E4 (ESC-04-T3, passo 5): motorizado visto fora do veiculo = desembarcou; o veiculo vira abandonado.
			if (s.m_bMotorized && !s.m_bDismounted && s.m_Vehicle && s.AliveCount() > 0 && NoneInVehicle(s))
			{
				s.m_bDismounted = true;
				m_Cleanup.RegisterAbandoned(s.m_Vehicle);
				ARC_Log.Debug("ESC", string.Format("Squad %1 dismounted", s.m_iId));
				s.m_Vehicle = null;
			}
			if (s.AliveCount() == 0)
				RemoveSquad(s, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool NoneInVehicle(ARC_Squad s)
	{
		foreach (IEntity m : s.m_aMembers)
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(m);
			if (ch && ch.IsInVehicle())
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void RemoveSquad(ARC_Squad s, bool deleteMembers)
	{
		ARC_WaypointUtil.Clear(s);
		if (deleteMembers)
		{
			foreach (IEntity m : s.m_aMembers)
			{
				if (m != SCR_PlayerController.GetLocalControlledEntity())
					ARC_Util.DeleteEntity(m);
			}
			s.m_aMembers.Clear();
			ARC_Util.DeleteEntity(s.m_Vehicle);
			s.m_Vehicle = null;
		}
		if (s.m_Group && (deleteMembers || s.m_Group.GetAgentsCount() == 0))
			ARC_Util.DeleteEntity(s.m_Group);
		ARC_Squad keep = s;   // referencia local mantem o objeto vivo durante o evento
		m_aSquads.RemoveItem(s);
		m_Core.GetEvents().m_OnSquadRemoved.Invoke(keep);
		ARC_Log.Debug("ESC", string.Format("Squad %1 removed (deleteMembers=%2)", keep.m_iId, deleteMembers));
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveAllSquads()
	{
		for (int i = m_aSquads.Count() - 1; i >= 0; i--)
		{
			RemoveSquad(m_aSquads[i], true);
		}
	}

	//------------------------------------------------------------------------------------------------
	// ESC-03-T5b — Surgimento (no maximo 1 esquadrao novo por tick)
	//------------------------------------------------------------------------------------------------
	protected void SpawnStep()
	{
		if (m_bInitialFill)
		{
			string f = m_sPlayerFaction;
			if (m_iFillTurn == 1)
				f = m_sEnemyFaction;
			m_iFillTurn = 1 - m_iFillTurn;

			float goal = m_Intensity.maxSoldiers * Cfg().director.initialFillFraction / 2;
			if (CountAlive(f) < goal)
			{
				if (!SpawnWaveSquad(f))
					m_iFillFailures++;
			}
			bool done = CountAlive(m_sPlayerFaction) >= goal && CountAlive(m_sEnemyFaction) >= goal;
			if (done || m_iFillFailures >= INITIAL_FILL_MAX_FAILURES)
			{
				m_bInitialFill = false;
				float now = ARC_Util.Now();
				m_fNextWavePlayer = now + m_Intensity.waveIntervalSec;
				m_fNextWaveEnemy = now + m_Intensity.waveIntervalSec;
				ARC_Log.Info("ESC", string.Format("Initial fill done: %1 %2, %3 %4, failures %5",
					m_sPlayerFaction, CountAlive(m_sPlayerFaction), m_sEnemyFaction, CountAlive(m_sEnemyFaction), m_iFillFailures));
			}
			return;
		}

		// Ondas: a faccao com menos vivos primeiro
		array<string> order = {m_sPlayerFaction, m_sEnemyFaction};
		if (CountAlive(m_sEnemyFaction) < CountAlive(m_sPlayerFaction))
			order = {m_sEnemyFaction, m_sPlayerFaction};
		float t = ARC_Util.Now();
		foreach (string fac : order)
		{
			if (t < NextWave(fac))
				continue;
			bool ok = SpawnWaveSquad(fac);
			float interval = WAVE_RETRY_SEC;
			if (ok)
			{
				interval = m_Intensity.waveIntervalSec;
				string other = m_sEnemyFaction;
				if (fac == m_sEnemyFaction)
					other = m_sPlayerFaction;
				if (CountAlive(fac) < CountAlive(other))
					interval = interval * Cfg().director.losingWaveFactor;   // D-23
			}
			SetNextWave(fac, t + interval);
			if (ok)
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected float NextWave(string f)
	{
		if (f == m_sPlayerFaction)
			return m_fNextWavePlayer;
		return m_fNextWaveEnemy;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetNextWave(string f, float t)
	{
		if (f == m_sPlayerFaction)
			m_fNextWavePlayer = t;
		else
			m_fNextWaveEnemy = t;
	}

	//------------------------------------------------------------------------------------------------
	protected bool SpawnWaveSquad(string f)
	{
		ARC_FactionContent fc = m_Core.GetContent().Find(f);
		if (!fc)
		{
			ARC_Log.Warn("ESC", "No catalog content for faction " + f);
			return false;
		}
		int wanted = Math.RandomInt(m_Intensity.squadSizeMin, m_Intensity.squadSizeMax + 1);
		int size = AllowedSquadSize(f, wanted);
		if (size == 0)
		{
			ARC_Log.Debug("ESC", string.Format("Spawn %1 refused: budget (total %2/%3, reserve %4, %5 %6, %7 %8)", f, TotalAlive(),
				m_Intensity.maxSoldiers, ReservedSlots(), m_sPlayerFaction, CountAlive(m_sPlayerFaction), m_sEnemyFaction, CountAlive(m_sEnemyFaction)));
			return false;
		}

		bool motorized = Math.RandomFloat01() < m_Intensity.motorizedChance && !fc.m_aTransports.IsEmpty();
		ARC_PositionFinder finder = m_Core.GetPositionFinder();
		vector pos;
		bool found = finder.FindSquadSpawn(f, motorized, pos);
		if (!found && motorized)
		{
			motorized = false;
			found = finder.FindSquadSpawn(f, false, pos);
		}
		if (!found)
			return false;

		ARC_Squad squad = CreateSquad(fc, pos, size, motorized);
		if (!squad)
			return false;
		m_Planner.AssignOrder(squad);   // E4: ordem na hora em que nasce (ESC-04-T4)
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Cria pela fabrica e registra (ID, lista, evento, log). 'size' ja deve vir de AllowedSquadSize (D-34).
	//! Usado pelas ondas e pela onda direcionada (ESC-05). Nao da ordem.
	ARC_Squad CreateSquad(ARC_FactionContent fc, vector pos, int size, bool motorized)
	{
		if (!m_Intensity || size <= 0)
			return null;
		vector facing = m_Core.GetGrid().GetCenter();
		ARC_Squad squad;
		if (motorized)
			squad = m_Factory.SpawnMotorized(fc, pos, size, facing, m_Intensity.squadSizeMin);
		else
			squad = m_Factory.SpawnInfantry(fc, pos, size, facing);
		if (!squad)
			return null;

		squad.m_iId = m_iNextSquadId;
		m_iNextSquadId++;
		m_aSquads.Insert(squad);
		m_Core.GetEvents().m_OnSquadSpawned.Invoke(squad);
		ARC_Log.Info("ESC", string.Format("Squad %1 spawned faction=%2 size=%3 motorized=%4 at %5 dist=%6 (total %7/%8)",
			squad.m_iId, fc.m_sKey, squad.AliveCount(), squad.m_bMotorized, pos.ToString(), Math.Round(ARC_Util.DistXZ(pos, ARC_Util.GetPlayerPos())),
			TotalAlive(), m_Intensity.maxSoldiers));
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	// E5 — Esquadrao do jogador e reinicio
	//------------------------------------------------------------------------------------------------
	//! ESC-01-T5: esquadrao aliado perto da frente, pelo orcamento com a reserva (forPlayerSquad = true, D-34).
	//! Sem vaga: Warn e null, sem criar ninguem. A posse do lider e feita pelo core.
	ARC_Squad CreatePlayerSquad()
	{
		if (!m_bActive || !m_Intensity)
			return null;
		ARC_FactionContent fc = m_Core.GetContent().Find(m_sPlayerFaction);
		if (!fc)
		{
			ARC_Log.Warn("ESC", "CreatePlayerSquad: no catalog content for " + m_sPlayerFaction);
			return null;
		}
		int size = AllowedSquadSize(m_sPlayerFaction, Math.RandomInt(m_Intensity.squadSizeMin, m_Intensity.squadSizeMax + 1), true);
		if (size == 0)
		{
			ARC_Log.Warn("ESC", "No budget for player squad");
			return null;
		}
		vector pos;
		if (!m_Core.GetPositionFinder().FindFriendlyFrontSpawn(m_sPlayerFaction, pos))
			return null;
		ARC_Squad squad = CreateSquad(fc, pos, size, false);
		if (!squad)
			return null;
		squad.m_bPlayerSquad = true;
		squad.m_bPlayerLeads = Cfg().swap.alwaysLeadOnTakeover;
		if (squad.m_bPlayerLeads)
		{
			squad.m_eOrder = ARC_EOrder.PLAYER_COMMAND;
			ARC_WaypointUtil.Clear(squad);
		}
		else
			m_Planner.AssignOrder(squad);
		ARC_Log.Info("ESC", string.Format("Player squad %1 created (%2 soldiers, leads=%3)", squad.m_iId, squad.AliveCount(), squad.m_bPlayerLeads));
		return squad;
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-01-T7: tira o corpo atual do esquadrao dele (sem apagar) e o devolve; o core o apaga depois da nova posse.
	IEntity DetachPlayerBodyForRestart()
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (!body)
			return null;
		ARC_Squad sq = FindSquadOf(body);
		if (sq)
		{
			sq.m_aMembers.RemoveItem(body);
			sq.m_bPlayerSquad = false;
		}
		return body;
	}

	//------------------------------------------------------------------------------------------------
	// ESC-03-T7 — Liberar orcamento (D-22)
	//------------------------------------------------------------------------------------------------
	//! Libera pelo menos 'needed' vagas apagando esquadroes inteiros longe e fora da visao.
	//! Preferencia: faccao com mais soldados; dentro dela, o esquadrao mais distante do jogador.
	//! Nunca apaga o esquadrao do jogador. Sem ignoreMinDistance, nunca apaga esquadroes a menos de 1000 m dele.
	int FreeBudgetFor(int needed, bool ignoreMinDistance = false)
	{
		int freed = 0;
		vector playerPos = ARC_Util.GetPlayerPos();
		while (freed < needed)
		{
			string bigger = m_sPlayerFaction;
			if (CountAlive(m_sEnemyFaction) > CountAlive(m_sPlayerFaction))
				bigger = m_sEnemyFaction;
			ARC_Squad victim = PickFreeable(bigger, playerPos, ignoreMinDistance);
			if (!victim)
			{
				string smaller = m_sEnemyFaction;
				if (bigger == m_sEnemyFaction)
					smaller = m_sPlayerFaction;
				victim = PickFreeable(smaller, playerPos, ignoreMinDistance);
			}
			if (!victim)
				break;
			int n = victim.AliveCount();
			ARC_Log.Info("ESC", string.Format("FreeBudget: removing squad %1 (%2 soldiers, %3 m)", victim.m_iId, n,
				Math.Round(ARC_Util.DistXZ(victim.GetPosition(), playerPos))));
			RemoveSquad(victim, true);
			freed += n;
		}
		return freed;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Squad PickFreeable(string faction, vector playerPos, bool ignoreMinDistance)
	{
		ARC_Squad best;
		float bestDist = -1;
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.m_sFaction != faction || s.m_bPlayerSquad || s.m_bPlayerLeads)
				continue;
			float d = ARC_Util.DistXZ(s.GetPosition(), playerPos);
			if (!ignoreMinDistance && d < FREE_MIN_DISTANCE)
				continue;
			if (d <= bestDist || !SquadHidden(s))
				continue;
			best = s;
			bestDist = d;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Todos os membros e o veiculo fora da visao.
	protected bool SquadHidden(ARC_Squad s)
	{
		ARC_Visibility vis = m_Core.GetVisibility();
		IEntity leader = s.GetLeader();
		if (leader && !vis.IsHidden(leader.GetOrigin(), FREE_HIDE_RADIUS, false))
			return false;
		foreach (IEntity m : s.m_aMembers)
		{
			if (m && m != leader && ARC_Util.DistXZ(m.GetOrigin(), s.GetPosition()) > FREE_HIDE_RADIUS && !vis.IsHidden(m.GetOrigin(), 2, false))
				return false;
		}
		if (s.m_Vehicle && !vis.IsHidden(s.m_Vehicle.GetOrigin(), 4, true))
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Acesso
	//------------------------------------------------------------------------------------------------
	array<ref ARC_Squad> GetSquads() { return m_aSquads; }
	ARC_Cleanup GetCleanup() { return m_Cleanup; }
	ARC_SquadFactory GetFactory() { return m_Factory; }
	ARC_OrderPlanner GetPlanner() { return m_Planner; }
	ARC_ContactTracker GetContactTracker() { return m_Contact; }
	ARC_CfgIntensityLevel GetIntensity() { return m_Intensity; }

	//------------------------------------------------------------------------------------------------
	string OtherFaction(string f)
	{
		if (f == m_sEnemyFaction)
			return m_sPlayerFaction;
		return m_sEnemyFaction;
	}

	//------------------------------------------------------------------------------------------------
	//! E4 (depuracao): esquadroes por ordem e foco de uma faccao. "US: A3 R1 D0 P1 X0 C0 focus 3/5".
	string OrdersLine(string f)
	{
		array<int> counts = {0, 0, 0, 0, 0, 0, 0};
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.m_sFaction == f)
				counts[s.m_eOrder] = counts[s.m_eOrder] + 1;
		}
		int inFocus;
		int total;
		if (m_Planner)
			m_Planner.FocusStats(f, inFocus, total);
		return string.Format("%1: A%2 R%3 D%4 P%5 X%6 none%7 | focus %8/%9", f, counts[ARC_EOrder.ATTACK], counts[ARC_EOrder.REINFORCE],
			counts[ARC_EOrder.DEFEND], counts[ARC_EOrder.PATROL], counts[ARC_EOrder.DIRECTED], counts[ARC_EOrder.NONE], inFocus, total);
	}
	string GetPlayerFaction() { return m_sPlayerFaction; }
	string GetEnemyFaction() { return m_sEnemyFaction; }
	bool IsActive() { return m_bActive; }
	bool IsInitialFill() { return m_bInitialFill; }

	//------------------------------------------------------------------------------------------------
	//! Linha de estado para o debug (F5) e o log.
	string StatusLine()
	{
		if (!m_bActive)
			return "Director idle";
		int bodies = 0;
		int entries = 0;
		if (m_Cleanup)
		{
			bodies = m_Cleanup.CountBodies();
			entries = m_Cleanup.Count();
		}
		int motorized = 0;
		foreach (ARC_Squad s : m_aSquads)
		{
			if (s.m_bMotorized)
				motorized++;
		}
		return string.Format("AI %1/%2 (reserve %3) | %4 %5 | %6 %7 | squads %8 (%9 motorized)", TotalAlive(), GetCap(), ReservedSlots(),
			m_sPlayerFaction, CountAlive(m_sPlayerFaction), m_sEnemyFaction, CountAlive(m_sEnemyFaction), m_aSquads.Count(), motorized)
			+ string.Format(" | cleanup %1 (%2 bodies) | traces %3", entries, bodies, m_Core.GetVisibility().GetTracesLastTick());
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_CfgIntensityLevel IntensityLevel(int index)
	{
		ARC_CfgIntensity ci = Cfg().intensity;
		if (index == 0)
			return ci.low;
		if (index == 2)
			return ci.high;
		if (index == 3)
			return ci.extreme;
		return ci.medium;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Config Cfg() { return ARC_Runtime.Get().GetConfig(); }
}
