//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Debug.c
// Requisitos: CORE-T10
// Teclas de depuracao (F3/F4/F5/Delete), so com debug.enabled = true. A E9 desliga debug.enabled.
//------------------------------------------------------------------------------------------------
class ARC_Debug
{
	protected static ref ARC_Debug s_Instance;

	protected IEntity m_LastTestSoldier;
	protected bool m_bSpawnIfMissing;   // true so na troca agendada pelo Delete

	protected static const float TEST_SPAWN_DISTANCE_M = 8;
	protected static const int KILL_SWAP_DELAY_MS = 2000;

	//------------------------------------------------------------------------------------------------
	protected static ARC_Debug Inst()
	{
		if (!s_Instance)
			s_Instance = new ARC_Debug();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado no Shutdown do core: remove o CallLater pendente e esquece o soldado de teste.
	static void Reset()
	{
		if (!s_Instance)
			return;
		GetGame().GetCallqueue().Remove(s_Instance.PossessLast);
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	//! F3: cria um soldado de teste da faccao do corpo atual a 8 m a frente da camera, num grupo novo.
	static void Action1()
	{
		Inst().SpawnTestSoldier();
	}

	//------------------------------------------------------------------------------------------------
	//! F4: pede a posse do ultimo soldado de teste.
	static void Action2()
	{
		ARC_Debug d = Inst();
		d.m_bSpawnIfMissing = false;
		d.PossessLast();
	}

	//------------------------------------------------------------------------------------------------
	//! F5: tres notificacoes de teste e despejo do estado no log.
	static void Action3()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		// Tres textos com acentos ja existentes na tabela (teste 7 e conferencia da fonte).
		core.GetNotify().Show(ARC_Loc.T("debug.notify_1"));
		core.GetNotify().Show(ARC_Loc.T("debug.notify_2"));
		core.GetNotify().Show(ARC_Loc.T("debug.notify_3"));

		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		ARC_Log.Info("CORE", string.Format("Debug state: method=%1 controlled=%2 thirdPerson=%3 pending=%4",
			core.GetConfig().possession.method, body, ARC_PossessionService.IsThirdPerson(body), core.GetPossession().IsPending()));
	}

	//------------------------------------------------------------------------------------------------
	//! Delete: mata o corpo atual e, 2 s depois, pede a posse do ultimo soldado de teste (simula a troca por morte).
	static void Action4()
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!ch || !ch.GetDamageManager())
		{
			ARC_Log.Warn("CORE", "Debug kill: no controlled character");
			return;
		}
		ch.GetDamageManager().SetHealthScaled(0);
		ARC_Log.Info("CORE", "Debug kill: current body killed");
		ARC_Debug d = Inst();
		GetGame().GetCallqueue().Remove(d.PossessLast);
		d.m_bSpawnIfMissing = true;   // so o Delete cria soldado quando falta; o F4 nao
		GetGame().GetCallqueue().CallLater(d.PossessLast, KILL_SWAP_DELAY_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnTestSoldier()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;
		vector mat[4];
		world.GetCurrentCamera(mat);
		// mat[2] = frente da camera; a altura e corrigida pelo SnapToGround em SpawnCharacterWithGroup.
		vector pos = mat[3] + mat[2] * TEST_SPAWN_DISTANCE_M;

		Faction faction = SCR_PlayerController.GetLocalControlledEntityFaction();
		ResourceName prefab = ARC_Resources.CHAR_US_RIFLEMAN;
		if (faction && faction.GetFactionKey() == "USSR")
			prefab = ARC_Resources.CHAR_USSR_RIFLEMAN;

		SCR_AIGroup group;
		m_LastTestSoldier = ARC_Util.SpawnCharacterWithGroup(prefab, pos, faction, group);
		if (m_LastTestSoldier)
			ARC_Log.Info("CORE", "Debug: test soldier spawned at " + m_LastTestSoldier.GetOrigin().ToString());
		else
			ARC_Log.Error("CORE", "Debug: test soldier spawn failed");
	}

	//------------------------------------------------------------------------------------------------
	protected void PossessLast()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		// Sem soldado de teste vivo e livre (nunca criado, morto ou ja e o corpo atual): cria um agora.
		IEntity current = SCR_PlayerController.GetLocalControlledEntity();
		if (ARC_PossessionService.IsDeadOrNull(m_LastTestSoldier) || m_LastTestSoldier == current)
		{
			if (!m_bSpawnIfMissing)
			{
				ARC_Log.Warn("CORE", "Debug: no free test soldier (press F3 first)");
				return;
			}
			ARC_Log.Info("CORE", "Debug: no free test soldier; spawning one");
			SpawnTestSoldier();
			if (!m_LastTestSoldier)
				return;
		}
		if (!core.GetPossession().Possess(m_LastTestSoldier))
			core.GetNotify().Show(ARC_Loc.T("core.possess_failed"));
	}
}
