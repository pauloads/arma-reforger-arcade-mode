//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SquadCommandModule.c
// Requisitos: INF-03-T3, INF-03-T4, INF-03-T5, INF-03-T6 (R-11), INF-03-T7, INF-03-T9, INF-03-T10, INF-03-T11 (E10), INF-06-T1 (D-56)
// Modulo INF: comandos do esquadrao liderado pelo jogador (roda da tecla T) e manutencao no tick.
// Waypoints com prioridade de ordem do jogador (padrao de CLD_RIS.c:1102-1130).
//------------------------------------------------------------------------------------------------
enum ARC_ECommand
{
	NONE,
	FOLLOW,
	HOLD,
	ATTACK,
	SUPPRESS,
	GET_IN,
	GET_OUT,
	REGROUP,
	FORMATION,
	COMBAT_MODE,
	HEAL,
	GET_IN_TARGET,
	DISMOUNT_NOW,
	UNFLIP
}

//------------------------------------------------------------------------------------------------
class ARC_SquadCommandModule : ARC_Module
{
	protected ARC_Core m_Core;
	protected ARC_Squad m_Squad;            // esquadrao do jogador, se ele lidera
	protected ARC_ECommand m_eCommand = ARC_ECommand.NONE;
	protected float m_fCommandTime;
	protected vector m_vCommandPos;
	protected IEntity m_CommandVehicle;
	protected vector m_vLastFollowPos;      // posicao do jogador na ultima ordem de seguir
	protected vector m_vStillRefPos;
	protected float m_fPlayerStillSince;    // instante em que o jogador parou
	protected bool m_bFollowHolding;        // seguir: o esquadrao esta abrigado (jogador parado)
	protected vector m_vRegroupPos;
	protected float m_fMaintAccum;
	protected bool m_bGetInForced;
	protected bool m_bSuppressWarned;
	protected IEntity m_DetachedBody;       // plano B do R-11: corpo do jogador fora do grupo de IA
	protected bool m_bHealUnavailable;      // INF-03-T10: o waypoint de curar nao e SCR_EntityWaypoint
	protected int m_iPlayerFormation = -1;  // -1 = o jogador ainda nao escolheu (nao mexe)
	protected int m_iPlayerCombatMode = -1;
	protected int m_iSnapCombatMode = -1;   // modo do esquadrao ao ser assumido (D-55)
	protected bool m_bSnapTaken;
	protected float m_fFormationCheckAccum;
	// INF-06-T1: lista do esquadrao
	protected ref ARC_SquadRoster m_Roster = new ARC_SquadRoster();
	protected ref map<IEntity, string> m_mNames = new map<IEntity, string>();
	protected int m_iNamesSquadId = -1;
	protected bool m_bRosterDirty = true;
	protected float m_fRosterAccum;

	protected static const float BEHIND_DIST = 8;
	protected static const float FOLLOW_REISSUE_DIST = 10;
	protected static const float STILL_MOVE = 1;
	protected static const float STILL_SEC = 4;
	protected static const float GET_IN_RANGE = 150;
	protected static const float GET_IN_FORCE_SEC = 45;
	protected static const float GET_IN_FORCE_DIST = 60;
	protected static const float GET_OUT_RADIUS = 15;
	protected static const float REGROUP_REISSUE_SEC = 2;
	protected static const float REGROUP_REISSUE_DIST = 15;
	protected static const float REGROUP_TIMEOUT_SEC = 60;
	protected static const float ATTACK_MIN_SEC = 3;
	protected static const float UNFLIP_RANGE = 150;
	protected static const float HEAL_MIN_SEC = 3;
	protected static const float FORMATION_CHECK_SEC = 2;
	protected static const float ROSTER_SEC = 1;

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "INF"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 0.1; }

	//------------------------------------------------------------------------------------------------
	//! Sem esquadroes nao ha o que comandar.
	override void GetDependencies(notnull array<string> outIds)
	{
		outIds.Insert("ESC");
	}

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Core core)
	{
		m_Core = core;
		ARC_Events ev = ARC_Runtime.Get().GetEvents();
		ev.m_OnPlayerBodyChanged.Insert(OnPlayerBodyChanged);
		ev.m_OnPlayerKilled.Insert(OnPlayerKilled);
		ev.m_OnCharacterKilled.Insert(OnCharacterKilled);
		ev.m_OnSquadSpawned.Insert(OnSquadChanged);
		ev.m_OnSquadRemoved.Insert(OnSquadChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		ARC_Runtime rt = ARC_Runtime.Get();
		if (rt && rt.GetEvents())
		{
			rt.GetEvents().m_OnPlayerBodyChanged.Remove(OnPlayerBodyChanged);
			rt.GetEvents().m_OnPlayerKilled.Remove(OnPlayerKilled);
			rt.GetEvents().m_OnCharacterKilled.Remove(OnCharacterKilled);
			rt.GetEvents().m_OnSquadSpawned.Remove(OnSquadChanged);
			rt.GetEvents().m_OnSquadRemoved.Remove(OnSquadChanged);
		}
		Release();
		ARC_WorldMarker.Destroy();
		ARC_SquadRosterHud.Destroy();
	}

	//------------------------------------------------------------------------------------------------
	override void OnSkirmishEnd()
	{
		Release();
		m_iPlayerFormation = -1;
		m_iPlayerCombatMode = -1;
		m_bRosterDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	ARC_Squad GetSquad() { return m_Squad; }
	ARC_ECommand GetCommand() { return m_eCommand; }
	int GetPlayerFormation() { return m_iPlayerFormation; }
	int GetPlayerCombatMode() { return m_iPlayerCombatMode; }
	ARC_SquadRoster GetRoster() { return m_Roster; }

	//------------------------------------------------------------------------------------------------
	//! Chamado pela E6 (TRC-01-T6) ao assumir a lideranca: comando Seguir.
	void IssueDefaultFollow(ARC_Squad squad)
	{
		if (!squad)
			return;
		m_Squad = squad;
		TakeSnapshot();
		ApplyGroupPlanB(SCR_PlayerController.GetLocalControlledEntity());
		Execute(ARC_ECommand.FOLLOW, null, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Release()
	{
		RestoreDetachedBody();
		RestoreSnapshot();
		m_Squad = null;
		m_eCommand = ARC_ECommand.NONE;
	}

	//------------------------------------------------------------------------------------------------
	// INF-03-T9 — instantaneo de formacao e modo de combate (D-55)
	//------------------------------------------------------------------------------------------------
	protected SCR_AIGroupUtilityComponent GroupUtility(SCR_AIGroup group)
	{
		if (!group)
			return null;
		return SCR_AIGroupUtilityComponent.Cast(group.FindComponent(SCR_AIGroupUtilityComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeSnapshot()
	{
		if (!m_Squad || !m_Squad.m_Group)
			return;
		SCR_AIGroupUtilityComponent util = GroupUtility(m_Squad.m_Group);
		if (util)
		{
			m_iSnapCombatMode = util.GetCombatModeExternal();
			m_bSnapTaken = true;
			ARC_Log.Debug("INF", string.Format("Snapshot taken: squad %1 combat=%2", m_Squad.m_iId, typename.EnumToString(EAIGroupCombatMode, m_iSnapCombatMode)));
		}
		if (m_iPlayerFormation >= 0)
			ApplyFormation(m_Squad.m_Group, m_iPlayerFormation);
		if (m_iPlayerCombatMode >= 0)
			ApplyCombatMode(m_Squad.m_Group, m_iPlayerCombatMode);
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreSnapshot()
	{
		if (!m_bSnapTaken)
			return;
		m_bSnapTaken = false;
		if (!m_Squad || !m_Squad.m_Group)
			return;
		ClearFormation(m_Squad.m_Group);
		SCR_AIGroupUtilityComponent util = GroupUtility(m_Squad.m_Group);
		if (util && m_iSnapCombatMode >= 0)
			util.SetCombatMode(m_iSnapCombatMode);
		ARC_Log.Debug("INF", string.Format("Snapshot restored: squad %1 combat=%2", m_Squad.m_iId, typename.EnumToString(EAIGroupCombatMode, m_iSnapCombatMode)));
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyFormation(SCR_AIGroup group, SCR_EAIGroupFormation f)
	{
		SCR_AIGroupSettingsComponent settings = SCR_AIGroupSettingsComponent.Cast(group.FindComponent(SCR_AIGroupSettingsComponent));
		if (settings)
			settings.AddSetting(SCR_AIGroupFormationSetting.Create(SCR_EAISettingOrigin.COMMANDING, f), false, true);
		string name = typename.EnumToString(SCR_EAIGroupFormation, f);
		AIFormationComponent form = group.GetFormationComponent();
		if (form)
			form.SetFormation(name);
		// Efeito imediato nos move handlers (copia do SCR_AISetGroupFormation, SCR_AISetGroupFromation.c:47-61)
		AIGroupMovementComponent move = AIGroupMovementComponent.Cast(group.FindComponent(AIGroupMovementComponent));
		if (move)
		{
			int handlerId = 0;
			while (move.GetMoveHandlerAgentCount(handlerId) != -1)
			{
				move.SetFormationDefinition(handlerId, name);
				handlerId++;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearFormation(SCR_AIGroup group)
	{
		SCR_AIGroupSettingsComponent settings = SCR_AIGroupSettingsComponent.Cast(group.FindComponent(SCR_AIGroupSettingsComponent));
		if (settings)
			settings.RemoveSettingsOfTypeAndOrigin(SCR_AIGroupFormationSetting, SCR_EAISettingOrigin.COMMANDING);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyCombatMode(SCR_AIGroup group, EAIGroupCombatMode mode)
	{
		SCR_AIGroupUtilityComponent util = GroupUtility(group);
		if (util)
			util.SetCombatMode(mode);
		// Segurar fogo cancela supressao (SCR_SetCombatModeGroupCommand.c:27-34)
		if (mode == EAIGroupCombatMode.HOLD_FIRE)
		{
			array<AIWaypoint> wps = {};
			group.GetWaypoints(wps);
			foreach (AIWaypoint w : wps)
			{
				if (SCR_SuppressWaypoint.Cast(w))
					group.RemoveWaypoint(w);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPlayerBodyChanged(IEntity oldBody, IEntity newBody)
	{
		if (m_DetachedBody && m_DetachedBody != newBody)
			RestoreDetachedBody();
		if (m_Squad && (!m_Squad.Contains(newBody) || !m_Squad.m_bPlayerLeads))
		{
			RestoreSnapshot();
			m_Squad = null;
			m_eCommand = ARC_ECommand.NONE;
		}
		m_bRosterDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCharacterKilled(IEntity victim, IEntity killer, ARC_Squad victimSquad)
	{
		m_bRosterDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSquadChanged(ARC_Squad squad)
	{
		m_bRosterDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPlayerKilled(IEntity victim, IEntity killer, ARC_Squad victimSquad)
	{
		Release();
	}

	//------------------------------------------------------------------------------------------------
	// INF-03-T6 — plano B (R-11): corpo do jogador fora do grupo de IA, so com command.playerOutsideAIGroup
	//------------------------------------------------------------------------------------------------
	protected void ApplyGroupPlanB(IEntity body)
	{
		if (!PlanB() || !body || !m_Squad || !m_Squad.m_Group || m_DetachedBody == body)
			return;
		AIControlComponent ai = AIControlComponent.Cast(body.FindComponent(AIControlComponent));
		if (!ai)
			return;
		AIAgent agent = ai.GetControlAIAgent();
		if (!agent)
			return;
		m_Squad.m_Group.RemoveAgent(agent);
		m_DetachedBody = body;
		ARC_Log.Info("INF", "Plan B (R-11): player body removed from AI group of squad " + m_Squad.m_iId.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreDetachedBody()
	{
		if (!m_DetachedBody)
			return;
		IEntity body = m_DetachedBody;
		m_DetachedBody = null;
		if (!ARC_Util.IsAlive(body))
			return;
		ARC_DirectorModule director = m_Core.GetDirector();
		ARC_Squad sq;
		if (director)
			sq = director.FindSquadOf(body);
		if (sq && sq.m_Group)
		{
			sq.m_Group.AddAIEntityToGroup(body);
			ARC_Log.Info("INF", "Plan B (R-11): body returned to AI group of squad " + sq.m_iId.ToString());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool PlanB()
	{
		return Cfg().command.playerOutsideAIGroup || System.IsCLIParam("arcGroupPlanB");
	}

	//------------------------------------------------------------------------------------------------
	// INF-03-T4 — Comandos
	//------------------------------------------------------------------------------------------------
	//! Aplica o comando. aim pode ser null (Seguir, Segurar, Sair, Reagrupar, formacao, modo, curar). ack = mostrar a confirmacao.
	//! param: SCR_EAIGroupFormation (FORMATION) ou EAIGroupCombatMode (COMBAT_MODE).
	bool Execute(ARC_ECommand c, ARC_AimResult aim, bool ack = true, int param = -1)
	{
		if (!m_Squad || !m_Squad.m_Group)
			return false;
		ARC_CfgCommand cc = Cfg().command;
		vector playerPos = ARC_Util.GetPlayerPos();
		float now = ARC_Util.Now();
		float dist = 0;
		bool marker = false;

		// INF-03-T9: configuracoes, nao ordens (nao mexem em m_eCommand nem em waypoints)
		if (c == ARC_ECommand.FORMATION)
		{
			if (param < 0 || param > SCR_EAIGroupFormation.StaggeredColumn)
				return false;
			m_iPlayerFormation = param;
			ApplyFormation(m_Squad.m_Group, param);
			ARC_Log.Info("INF", string.Format("Squad %1 formation %2", m_Squad.m_iId, typename.EnumToString(SCR_EAIGroupFormation, param)));
			if (ack)
				m_Core.GetNotify().Show(string.Format(ARC_Loc.T("cmd.ack_formation"), ARC_Loc.T(FormationKey(param)).ToLower()), 3);
			return true;
		}
		if (c == ARC_ECommand.COMBAT_MODE)
		{
			if (param < 0 || param > EAIGroupCombatMode.RETURN_FIRE)
				return false;
			m_iPlayerCombatMode = param;
			ApplyCombatMode(m_Squad.m_Group, param);
			ARC_Log.Info("INF", string.Format("Squad %1 combat mode %2", m_Squad.m_iId, typename.EnumToString(EAIGroupCombatMode, param)));
			if (param == EAIGroupCombatMode.HOLD_FIRE && m_eCommand == ARC_ECommand.SUPPRESS)
				Execute(ARC_ECommand.HOLD, null, false);
			if (ack)
				m_Core.GetNotify().Show(string.Format(ARC_Loc.T("cmd.ack_combat"), ARC_Loc.T(CombatModeKey(param))), 3);
			return true;
		}

		if (c == ARC_ECommand.FOLLOW)
		{
			ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_MOVE, PointBehind(), cc.followCompletionRadius, true);
			m_vLastFollowPos = playerPos;
			m_vStillRefPos = playerPos;
			m_fPlayerStillSince = now;
			m_bFollowHolding = false;
			m_vCommandPos = playerPos;
		}
		else if (c == ARC_ECommand.HOLD)
		{
			m_vCommandPos = Centroid();
			ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_DEFEND, m_vCommandPos, cc.holdRadius, true);
		}
		else if (c == ARC_ECommand.ATTACK)
		{
			if (!aim)
				return false;
			m_vCommandPos = aim.m_vPos;
			ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_SEARCH_DESTROY, m_vCommandPos, cc.attackRadius, true);
			dist = aim.m_fDistance;
			marker = true;
		}
		else if (c == ARC_ECommand.SUPPRESS)
		{
			if (!aim)
				return false;
			m_vCommandPos = aim.m_vPos;
			AIWaypoint wp = ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_SUPPRESS, m_vCommandPos, cc.attackRadius, true);
			if (!wp)
			{
				if (!m_bSuppressWarned)
				{
					m_bSuppressWarned = true;
					ARC_Log.Warn("INF", "Suppress waypoint unavailable; using Attack there");
				}
				return Execute(ARC_ECommand.ATTACK, aim, ack);
			}
			SCR_TimedWaypoint tw = SCR_TimedWaypoint.Cast(wp);
			if (tw)
				tw.SetHoldingTime(cc.suppressDurationSec);
			ARC_Log.Debug("INF", "Suppress waypoint class: " + wp.ClassName());
			dist = aim.m_fDistance;
			marker = true;
		}
		else if (c == ARC_ECommand.GET_IN || c == ARC_ECommand.GET_IN_TARGET)
		{
			IEntity vehicle;
			if (c == ARC_ECommand.GET_IN)
				vehicle = VehicleTarget(aim);
			else
				vehicle = AimedVehicle(aim);
			if (!vehicle)
				return false;
			m_CommandVehicle = vehicle;
			m_vCommandPos = vehicle.GetOrigin();
			m_bGetInForced = false;
			AIWaypoint gw = ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_GET_IN_SELECTED, m_vCommandPos, 10, true);
			SCR_BoardingEntityWaypoint bw = SCR_BoardingEntityWaypoint.Cast(gw);
			if (bw)
				bw.SetEntity(vehicle);
			else
				ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_GET_IN_NEAREST, m_vCommandPos, 10, true);
			dist = vector.Distance(playerPos, m_vCommandPos);
			marker = true;
		}
		else if (c == ARC_ECommand.HEAL)
		{
			if (m_bHealUnavailable)
				return false;
			IEntity target = HealTarget(aim);
			if (!target)
				return false;
			m_vCommandPos = target.GetOrigin();
			AIWaypoint hw = ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_HEAL, m_vCommandPos, 5, true);
			if (!hw)
				return false;
			ARC_Log.Debug("INF", "Heal waypoint class: " + hw.ClassName());
			SCR_EntityWaypoint ew = SCR_EntityWaypoint.Cast(hw);
			if (!ew)
			{
				m_bHealUnavailable = true;
				ARC_Log.Warn("INF", "Heal waypoint is not SCR_EntityWaypoint; heal command disabled");
				return false;
			}
			ew.SetEntity(target);
			dist = vector.Distance(playerPos, m_vCommandPos);
			marker = true;
		}
		else if (c == ARC_ECommand.DISMOUNT_NOW)
		{
			if (!AnyMemberInVehicle())
				return false;
			DismountNow();
			m_vCommandPos = Centroid();
			ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_DEFEND, m_vCommandPos, cc.holdRadius, true);
			m_eCommand = ARC_ECommand.HOLD;
			m_fCommandTime = now;
			m_fMaintAccum = 0;
			m_Squad.m_eOrder = ARC_EOrder.PLAYER_COMMAND;
			ARC_Log.Info("INF", string.Format("Squad %1 command DISMOUNT_NOW", m_Squad.m_iId));
			if (ack)
				m_Core.GetNotify().Show(ARC_Loc.T("cmd.ack_dismount_now"), 3);
			return true;
		}
		else if (c == ARC_ECommand.UNFLIP)
		{
			IEntity flipped = FlippedVehicle(aim);
			if (!flipped)
				return false;
			m_CommandVehicle = flipped;
			m_vCommandPos = flipped.GetOrigin();
			AIWaypoint uw = ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_UNFLIP, m_vCommandPos, 10, true);
			if (!uw)
				return false;
			ARC_Log.Debug("INF", "Unflip waypoint class: " + uw.ClassName());
			SCR_EntityWaypoint uew = SCR_EntityWaypoint.Cast(uw);
			if (uew)
				uew.SetEntity(flipped);
			dist = vector.Distance(playerPos, m_vCommandPos);
			marker = true;
		}
		else if (c == ARC_ECommand.GET_OUT)
		{
			m_vCommandPos = Centroid();
			ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_GET_OUT, m_vCommandPos, GET_OUT_RADIUS, true);
			ARC_WaypointUtil.Append(m_Squad, ARC_Resources.WP_DEFEND, m_vCommandPos, cc.holdRadius, true);
		}
		else if (c == ARC_ECommand.REGROUP)
		{
			m_vRegroupPos = playerPos;
			m_vCommandPos = playerPos;
			ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_FORCED_MOVE, playerPos, cc.regroupRadius, true);
			marker = true;
		}
		else
			return false;

		m_eCommand = c;
		m_fCommandTime = now;
		m_fMaintAccum = 0;
		m_Squad.m_eOrder = ARC_EOrder.PLAYER_COMMAND;
		ARC_Log.Info("INF", string.Format("Squad %1 command %2 at %3", m_Squad.m_iId, typename.EnumToString(ARC_ECommand, c), m_vCommandPos.ToString()));

		if (ack)
		{
			string key = "cmd.ack_" + CommandKey(c);
			m_Core.GetNotify().Show(string.Format(ARC_Loc.T(key), Math.Round(dist)), 3);
			if (marker)
				ARC_WorldMarker.Show(m_vCommandPos);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Disponibilidade dos comandos (a roda deixa cinza os indisponiveis).
	bool IsAvailable(ARC_ECommand c, ARC_AimResult aim)
	{
		if (c == ARC_ECommand.GET_IN)
			return VehicleTarget(aim) != null;
		if (c == ARC_ECommand.GET_OUT || c == ARC_ECommand.DISMOUNT_NOW)
			return AnyMemberInVehicle();
		if (c == ARC_ECommand.GET_IN_TARGET)
			return AimedVehicle(aim) != null;
		if (c == ARC_ECommand.HEAL)
			return !m_bHealUnavailable && HealTarget(aim) != null;
		if (c == ARC_ECommand.UNFLIP)
			return FlippedVehicle(aim) != null;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! INF-03-T11: veiculo mirado, vivo, a ate command.vehicleTargetRange do jogador (sem cair no veiculo do jogador).
	protected IEntity AimedVehicle(ARC_AimResult aim)
	{
		if (!aim || !aim.m_Vehicle || !ARC_Util.IsAlive(aim.m_Vehicle))
			return null;
		if (vector.Distance(aim.m_Vehicle.GetOrigin(), ARC_Util.GetPlayerPos()) > Cfg().command.vehicleTargetRange)
			return null;
		return aim.m_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	//! INF-03-T11: veiculo mirado a ate 150 m e virado.
	protected IEntity FlippedVehicle(ARC_AimResult aim)
	{
		if (!aim || !aim.m_Vehicle)
			return null;
		if (vector.Distance(aim.m_Vehicle.GetOrigin(), ARC_Util.GetPlayerPos()) > UNFLIP_RANGE)
			return null;
		if (!SCR_AIVehicleUsability.IsVehicleFlipped(aim.m_Vehicle))
			return null;
		return aim.m_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsWounded(IEntity e)
	{
		if (!e || !ARC_Util.IsAlive(e))
			return false;
		SCR_CharacterDamageManagerComponent dm = SCR_CharacterDamageManagerComponent.Cast(e.FindComponent(SCR_CharacterDamageManagerComponent));
		return dm && dm.CanBeHealed(true);
	}

	//------------------------------------------------------------------------------------------------
	//! INF-03-T10: o mirado se for do esquadrao e ferido; senao o ferido do esquadrao mais proximo do jogador (inclui o jogador).
	protected IEntity HealTarget(ARC_AimResult aim)
	{
		if (!m_Squad)
			return null;
		if (aim && aim.m_HitEntity)
		{
			ChimeraCharacter hit = ChimeraCharacter.Cast(aim.m_HitEntity);
			if (hit && m_Squad.Contains(hit) && IsWounded(hit))
				return hit;
		}
		vector pp = ARC_Util.GetPlayerPos();
		IEntity best;
		float bestDist = 1000000;
		foreach (IEntity m : m_Squad.m_aMembers)
		{
			if (!IsWounded(m))
				continue;
			float d = vector.Distance(m.GetOrigin(), pp);
			if (d < bestDist)
			{
				bestDist = d;
				best = m;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! INF-03-T11: cada membro embarcado (exceto o jogador) sai na hora (padrao de SCR_DisembarkContextAction.c:79).
	protected void DismountNow()
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		int n = 0;
		foreach (IEntity m : m_Squad.m_aMembers)
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(m);
			if (!ch || m == body || !ch.IsInVehicle())
				continue;
			CompartmentAccessComponent access = ch.GetCompartmentAccessComponent();
			if (access && access.GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false))
				n++;
		}
		ARC_Log.Info("INF", string.Format("Dismount now: %1 members out", n));
	}

	//------------------------------------------------------------------------------------------------
	//! Veiculo mirado a menos de 150 m do jogador; senao, o veiculo em que o jogador esta.
	IEntity VehicleTarget(ARC_AimResult aim)
	{
		if (aim && aim.m_Vehicle && vector.Distance(aim.m_Vehicle.GetOrigin(), ARC_Util.GetPlayerPos()) < GET_IN_RANGE)
			return aim.m_Vehicle;
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (body)
			return CompartmentAccessComponent.GetVehicleIn(body);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AnyMemberInVehicle()
	{
		if (!m_Squad)
			return false;
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		foreach (IEntity m : m_Squad.m_aMembers)
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(m);
			if (ch && m != body && ch.IsInVehicle())
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Posicao do jogador menos a direcao do olhar (XZ) x 8 m, no chao.
	protected vector PointBehind()
	{
		vector p = ARC_Util.GetPlayerPos();
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return p;
		vector cam[4];
		world.GetCurrentCamera(cam);
		vector fwd = cam[2];
		fwd[1] = 0;
		if (fwd.Length() < 0.01)
			return ARC_Util.SnapToGround(p);
		fwd.Normalize();
		return ARC_Util.SnapToGround(p - fwd * BEHIND_DIST);
	}

	//------------------------------------------------------------------------------------------------
	//! Media das posicoes dos membros vivos, exceto o jogador (sem membros: a posicao do jogador).
	protected vector Centroid()
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		vector sum = vector.Zero;
		int n = 0;
		if (m_Squad)
		{
			foreach (IEntity m : m_Squad.m_aMembers)
			{
				if (!m || m == body)
					continue;
				sum = sum + m.GetOrigin();
				n++;
			}
		}
		if (n == 0)
			return ARC_Util.GetPlayerPos();
		return ARC_Util.SnapToGround(sum / n);
	}

	//------------------------------------------------------------------------------------------------
	static string CommandKey(ARC_ECommand c)
	{
		switch (c)
		{
			case ARC_ECommand.FOLLOW: return "follow";
			case ARC_ECommand.HOLD: return "hold";
			case ARC_ECommand.ATTACK: return "attack";
			case ARC_ECommand.SUPPRESS: return "suppress";
			case ARC_ECommand.GET_IN: return "get_in";
			case ARC_ECommand.GET_OUT: return "get_out";
			case ARC_ECommand.REGROUP: return "regroup";
			case ARC_ECommand.FORMATION: return "formation";
			case ARC_ECommand.COMBAT_MODE: return "combat";
			case ARC_ECommand.HEAL: return "heal";
			case ARC_ECommand.GET_IN_TARGET: return "get_in_target";
			case ARC_ECommand.DISMOUNT_NOW: return "dismount_now";
			case ARC_ECommand.UNFLIP: return "unflip";
		}
		return "follow";
	}

	//------------------------------------------------------------------------------------------------
	//! Chave ARC_Loc da formacao (SCR_EAIGroupFormation).
	static string FormationKey(int f)
	{
		switch (f)
		{
			case SCR_EAIGroupFormation.Wedge: return "cmd.formation_wedge";
			case SCR_EAIGroupFormation.Line: return "cmd.formation_line";
			case SCR_EAIGroupFormation.Column: return "cmd.formation_column";
			case SCR_EAIGroupFormation.StaggeredColumn: return "cmd.formation_staggered";
		}
		return "cmd.formation_wedge";
	}

	//------------------------------------------------------------------------------------------------
	//! Chave ARC_Loc do modo de combate (EAIGroupCombatMode).
	static string CombatModeKey(int m)
	{
		switch (m)
		{
			case EAIGroupCombatMode.FIRE_AT_WILL: return "cmd.combat_fire_at_will";
			case EAIGroupCombatMode.HOLD_FIRE: return "cmd.combat_hold_fire";
			case EAIGroupCombatMode.RETURN_FIRE: return "cmd.combat_return_fire";
		}
		return "cmd.combat_fire_at_will";
	}

	//------------------------------------------------------------------------------------------------
	// Manutencao (tabela do INF-03-T4)
	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		// INF-06-T1: a lista e atualizada mesmo sem o jogador liderar
		m_fRosterAccum += dt;
		if (m_bRosterDirty || m_fRosterAccum >= ROSTER_SEC)
		{
			m_fRosterAccum = 0;
			m_bRosterDirty = false;
			RebuildRoster();
		}

		if (!m_Squad)
			return;
		if (!m_Squad.m_bPlayerLeads || m_Squad.AliveCount() == 0)
		{
			Release();
			return;
		}
		FormationCheck(dt);
		m_fMaintAccum += dt;
		float now = ARC_Util.Now();
		float elapsed = now - m_fCommandTime;
		ARC_CfgCommand cc = Cfg().command;
		vector playerPos = ARC_Util.GetPlayerPos();

		if (m_eCommand == ARC_ECommand.FOLLOW)
		{
			if (m_fMaintAccum < 1)
				return;
			m_fMaintAccum = 0;
			if (ARC_Util.DistXZ(playerPos, m_vStillRefPos) >= STILL_MOVE)
			{
				m_vStillRefPos = playerPos;
				m_fPlayerStillSince = now;
			}
			if (ARC_Util.DistXZ(playerPos, m_vLastFollowPos) > FOLLOW_REISSUE_DIST)
			{
				ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_MOVE, PointBehind(), cc.followCompletionRadius, true);
				m_vLastFollowPos = playerPos;
				m_bFollowHolding = false;
				return;
			}
			if (!m_bFollowHolding && now - m_fPlayerStillSince >= STILL_SEC)
			{
				ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_DEFEND, playerPos, cc.holdRadius, true);
				m_bFollowHolding = true;
			}
			return;
		}

		if (m_eCommand == ARC_ECommand.ATTACK)
		{
			if (elapsed >= ATTACK_MIN_SEC && !m_Squad.m_Group.GetCurrentWaypoint())
			{
				ARC_Log.Info("INF", "Attack done; back to follow");
				Execute(ARC_ECommand.FOLLOW, null, false);
			}
			return;
		}

		if (m_eCommand == ARC_ECommand.SUPPRESS)
		{
			if (elapsed >= cc.suppressDurationSec)
			{
				ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_DEFEND, Centroid(), cc.holdRadius, true);
				m_eCommand = ARC_ECommand.HOLD;
			}
			return;
		}

		if (m_eCommand == ARC_ECommand.HEAL)
		{
			if (elapsed >= cc.healTimeoutSec || (elapsed >= HEAL_MIN_SEC && !m_Squad.m_Group.GetCurrentWaypoint()))
			{
				ARC_Log.Info("INF", "Heal done; back to follow");
				Execute(ARC_ECommand.FOLLOW, null, false);
			}
			return;
		}

		if (m_eCommand == ARC_ECommand.UNFLIP)
		{
			if (m_fMaintAccum < 1)
				return;
			m_fMaintAccum = 0;
			if (elapsed >= cc.unflipTimeoutSec || !m_CommandVehicle || !SCR_AIVehicleUsability.IsVehicleFlipped(m_CommandVehicle))
			{
				ARC_Log.Info("INF", "Unflip done; back to follow");
				Execute(ARC_ECommand.FOLLOW, null, false);
			}
			return;
		}

		if (m_eCommand == ARC_ECommand.GET_IN || m_eCommand == ARC_ECommand.GET_IN_TARGET)
		{
			if (m_bGetInForced || elapsed < GET_IN_FORCE_SEC)
				return;
			m_bGetInForced = true;
			ForceBoard();
			m_eCommand = ARC_ECommand.HOLD;
			return;
		}

		if (m_eCommand == ARC_ECommand.REGROUP)
		{
			if (ARC_Util.DistXZ(Centroid(), playerPos) < cc.regroupRadius + 10 || elapsed >= REGROUP_TIMEOUT_SEC)
			{
				Execute(ARC_ECommand.FOLLOW, null, false);
				return;
			}
			if (m_fMaintAccum < REGROUP_REISSUE_SEC)
				return;
			m_fMaintAccum = 0;
			if (ARC_Util.DistXZ(playerPos, m_vRegroupPos) > REGROUP_REISSUE_DIST)
			{
				m_vRegroupPos = playerPos;
				ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_FORCED_MOVE, playerPos, cc.regroupRadius, true);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! INF-03-T7: a cada 2 s em Debug, o estado da formacao do grupo (prova S2).
	protected void FormationCheck(float dt)
	{
		m_fFormationCheckAccum += dt;
		if (m_fFormationCheckAccum < FORMATION_CHECK_SEC)
			return;
		m_fFormationCheckAccum = 0;
		SCR_AIGroup group = m_Squad.m_Group;
		if (!group)
			return;
		string compName = "none";
		AIFormationComponent form = group.GetFormationComponent();
		if (form)
		{
			AIFormationDefinition def = form.GetFormation();
			if (def)
				compName = def.GetName();
		}
		string setting = "none";
		SCR_AIGroupSettingsComponent settings = SCR_AIGroupSettingsComponent.Cast(group.FindComponent(SCR_AIGroupSettingsComponent));
		if (settings)
		{
			SCR_AIGroupFormationSettingBase fs = SCR_AIGroupFormationSettingBase.Cast(settings.GetCurrentSetting(SCR_AIGroupFormationSettingBase));
			if (fs && fs.GetOrigin() == SCR_EAISettingOrigin.COMMANDING)
				setting = "COMMANDING";
			else if (fs)
				setting = typename.EnumToString(SCR_EAISettingOrigin, fs.GetOrigin());
		}
		ARC_Log.Debug("INF", string.Format("Formation check: squad %1 component=%2 setting=%3", m_Squad.m_iId, compName, setting));
	}

	//------------------------------------------------------------------------------------------------
	// INF-06-T1 — lista do esquadrao (D-56)
	//------------------------------------------------------------------------------------------------
	protected void RebuildRoster()
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		ARC_Squad sq;
		ARC_DirectorModule director;
		if (m_Core)
			director = m_Core.GetDirector();
		if (director && body)
			sq = director.FindSquadOf(body);

		if (!sq)
		{
			if (m_Roster.m_aLines.Count() > 0 || m_Roster.m_iSquadId != -1)
			{
				m_Roster.m_aLines.Clear();
				m_Roster.m_iSquadId = -1;
				m_Roster.m_iAlive = 0;
				m_Roster.m_iTotal = 0;
				m_Roster.m_iVersion++;
			}
			m_mNames.Clear();
			m_iNamesSquadId = -1;
			return;
		}
		if (m_iNamesSquadId != sq.m_iId)
		{
			m_mNames.Clear();
			m_iNamesSquadId = sq.m_iId;
		}

		array<IEntity> alive = {};
		if (body && sq.Contains(body) && ARC_Util.IsAlive(body))
			alive.Insert(body);
		foreach (IEntity m : sq.m_aMembers)
		{
			if (m && m != body && ARC_Util.IsAlive(m))
				alive.Insert(m);
		}

		bool changed = m_Roster.m_iSquadId != sq.m_iId || m_Roster.m_aLines.Count() != alive.Count();
		if (!changed)
		{
			foreach (int i, IEntity e : alive)
			{
				ARC_RosterLine old = m_Roster.m_aLines[i];
				if (old.m_Entity != e || old.m_bPlayer != (e == body))
				{
					changed = true;
					break;
				}
			}
		}

		int total = sq.m_iInitialSize;
		if (total < alive.Count())
			total = alive.Count();
		if (m_Roster.m_iAlive != alive.Count() || m_Roster.m_iTotal != total)
			changed = true;
		if (!changed)
			return;

		m_Roster.m_aLines.Clear();
		foreach (int j, IEntity ent : alive)
		{
			ARC_RosterLine line = new ARC_RosterLine();
			line.m_Entity = ent;
			line.m_bPlayer = (ent == body);
			line.m_eRole = RoleOf(ent);
			line.m_sName = RosterName(ent, line.m_eRole, j);
			m_Roster.m_aLines.Insert(line);
		}
		m_Roster.m_iSquadId = sq.m_iId;
		m_Roster.m_iAlive = alive.Count();
		m_Roster.m_iTotal = total;
		m_Roster.m_iVersion++;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_ERole RoleOf(IEntity e)
	{
		ARC_ERole role = ARC_ERole.OTHER;
		if (!m_Core || !m_Core.GetContent())
			return role;
		EntityPrefabData pd = e.GetPrefabData();
		if (pd)
			role = m_Core.GetContent().ClassifyPrefab(pd.GetPrefabName());
		return role;
	}

	//------------------------------------------------------------------------------------------------
	//! Nome lido uma vez por entidade (R-24); plano B: "funcao + numero".
	protected string RosterName(IEntity e, ARC_ERole role, int index)
	{
		string cached;
		if (m_mNames.Find(e, cached))
			return cached;
		string text;
		SCR_CharacterIdentityComponent id = SCR_CharacterIdentityComponent.Cast(e.FindComponent(SCR_CharacterIdentityComponent));
		if (id)
		{
			string format, name, alias, surname;
			id.GetFormattedFullName(format, name, alias, surname);
			if (!format.IsEmpty())
				text = WidgetManager.Translate(format, name, alias, surname);
		}
		if (text.IsEmpty() || text.StartsWith("#"))
			text = string.Format(ARC_Loc.T("roster.unnamed"), ARC_Loc.T(ARC_ContentCatalog.RoleLocKey(role)), index + 1);
		m_mNames.Set(e, text);
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Embarque direto de quem ficou a menos de 60 m do veiculo (IA sem caminho ate a porta).
	protected void ForceBoard()
	{
		if (!m_CommandVehicle || !ARC_Util.IsAlive(m_CommandVehicle))
			return;
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		int moved = 0;
		foreach (IEntity m : m_Squad.m_aMembers)
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(m);
			if (!ch || m == body || ch.IsInVehicle())
				continue;
			if (vector.Distance(ch.GetOrigin(), m_CommandVehicle.GetOrigin()) > GET_IN_FORCE_DIST)
				continue;
			SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(ch.GetCompartmentAccessComponent());
			if (!access)
				continue;
			if (access.MoveInVehicle(m_CommandVehicle, ECompartmentType.CARGO) || access.MoveInVehicle(m_CommandVehicle, ECompartmentType.TURRET))
				moved++;
		}
		ARC_Log.Info("INF", string.Format("Get in: %1 members moved in directly after %2 s", moved, GET_IN_FORCE_SEC));
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Config Cfg() { return ARC_Runtime.Get().GetConfig(); }
}
