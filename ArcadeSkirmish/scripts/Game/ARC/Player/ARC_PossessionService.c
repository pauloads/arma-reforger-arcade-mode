//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_PossessionService.c
// Requisitos: CORE-T10 (D-07, R-01)
// Assumir o controle de um personagem. Tres metodos atras de uma classe; o teste 8 da E0 decide qual fica.
//------------------------------------------------------------------------------------------------
class ARC_PossessionService
{
	protected IEntity m_PendingTarget;
	protected IEntity m_PreviousBody;
	protected float m_fPendingElapsed;
	protected bool m_bPendingThirdPerson;
	protected string m_sPendingMethod;

	//------------------------------------------------------------------------------------------------
	//! Pede a posse de 'target'. Retorna false se o pedido nem pode ser feito.
	//! A conclusao e confirmada em Update(), que dispara ARC_Events.m_OnPlayerBodyChanged.
	bool Possess(IEntity target)
	{
		if (!target || IsDeadOrNull(target))
			return false;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return false;

		m_PreviousBody = SCR_PlayerController.GetLocalControlledEntity();
		m_bPendingThirdPerson = IsThirdPerson(m_PreviousBody);
		SetPlayerFaction(pc, target);

		string method = ARC_Core.Get().GetConfig().possession.method;
		bool requested = false;
		if (method == "REQUEST_SPAWN")
			requested = PossessByRequestSpawn(pc, target);
		else if (method == "SET_POSSESSED")
			requested = PossessBySetPossessed(pc, target);
		else
			requested = PossessBySetControlled(pc, target);

		if (!requested)
		{
			ARC_Log.Error("TRC", "Possession request failed, method=" + method);
			return false;
		}
		m_PendingTarget = target;
		m_fPendingElapsed = 0;
		m_sPendingMethod = method;
		ARC_Log.Debug("TRC", "Possession requested, method=" + method);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool IsPending() { return m_PendingTarget != null; }

	//------------------------------------------------------------------------------------------------
	//! Chamado a cada quadro pelo core.
	void Update(float dt)
	{
		if (!m_PendingTarget)
			return;
		m_fPendingElapsed += dt;
		if (SCR_PlayerController.GetLocalControlledEntity() == m_PendingTarget)
		{
			IEntity newBody = m_PendingTarget;
			IEntity oldBody = m_PreviousBody;
			m_PendingTarget = null;
			SetThirdPerson(newBody, m_bPendingThirdPerson);
			ARC_Log.Info("TRC", string.Format("Possession done in %1 s (method=%2)", m_fPendingElapsed, m_sPendingMethod));
			LogPreviousBody(oldBody);
			ARC_Core.Get().GetEvents().m_OnPlayerBodyChanged.Invoke(oldBody, newBody);
			return;
		}
		if (m_fPendingElapsed > ARC_Core.Get().GetConfig().possession.timeoutSec)
		{
			ARC_Log.Error("TRC", "Possession timed out, method=" + m_sPendingMethod);
			ARC_Core.Get().GetNotify().Show(ARC_Loc.T("core.possess_failed"));
			m_PendingTarget = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Prova de posse (teste 8): o corpo anterior continua no mundo? com IA ativa? (importa para TRC-04)
	protected void LogPreviousBody(IEntity oldBody)
	{
		if (!oldBody)
		{
			ARC_Log.Info("TRC", "Previous body: none or deleted");
			return;
		}
		bool aiActive = false;
		AIControlComponent ai = AIControlComponent.Cast(oldBody.FindComponent(AIControlComponent));
		if (ai)
			aiActive = ai.IsAIActivated();
		ARC_Log.Info("TRC", string.Format("Previous body: alive=%1 aiActive=%2", !IsDeadOrNull(oldBody), aiActive));
	}

	//------------------------------------------------------------------------------------------------
	// --- Metodo A: sistema de respawn vanilla com dados de posse ---
	protected bool PossessByRequestSpawn(PlayerController pc, IEntity target)
	{
		SCR_RespawnComponent rc = SCR_RespawnComponent.Cast(pc.FindComponent(SCR_RespawnComponent));
		if (!rc)
		{
			ARC_Log.Warn("TRC", "SCR_RespawnComponent not found on player controller");
			return false;
		}
		SCR_PossessSpawnData data = SCR_PossessSpawnData.FromEntity(target);
		if (!data)
			return false;
		return rc.RequestSpawn(data);
	}

	//------------------------------------------------------------------------------------------------
	// --- Metodo B: posse estilo Game Master ---
	protected bool PossessBySetPossessed(PlayerController pc, IEntity target)
	{
		SCR_PlayerController spc = SCR_PlayerController.Cast(pc);
		if (!spc)
			return false;
		spc.SetPossessedEntity(target);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// --- Metodo C: troca direta da entidade controlada ---
	protected bool PossessBySetControlled(PlayerController pc, IEntity target)
	{
		AIControlComponent targetAi = AIControlComponent.Cast(target.FindComponent(AIControlComponent));
		if (targetAi)
			targetAi.DeactivateAI();
		bool ok = pc.SetControlledEntity(target);
		IEntity old = m_PreviousBody;
		if (ok && old && !IsDeadOrNull(old))
		{
			AIControlComponent oldAi = AIControlComponent.Cast(old.FindComponent(AIControlComponent));
			if (oldAi)
				oldAi.ActivateAI();
		}
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPlayerFaction(PlayerController pc, IEntity target)
	{
		SCR_ChimeraCharacter ch = SCR_ChimeraCharacter.Cast(target);
		if (!ch)
			return;
		Faction f = ch.GetFaction();
		SCR_PlayerFactionAffiliationComponent pfac = SCR_PlayerFactionAffiliationComponent.Cast(pc.FindComponent(SCR_PlayerFactionAffiliationComponent));
		if (pfac && f)
			pfac.SetAffiliatedFaction(f);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsDeadOrNull(IEntity e)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(e);
		if (!ch)
			return true;
		CharacterControllerComponent cc = ch.GetCharacterController();
		return !cc || cc.IsDead();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsThirdPerson(IEntity body)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(body);
		if (!ch || !ch.GetCharacterController())
			return false;
		return ch.GetCharacterController().IsInThirdPersonView();
	}

	//------------------------------------------------------------------------------------------------
	static void SetThirdPerson(IEntity body, bool thirdPerson)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(body);
		if (!ch || !ch.GetCharacterController())
			return;
		ch.GetCharacterController().SetInThirdPersonView(thirdPerson);
	}
}
