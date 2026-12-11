//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Squad.c
// Requisitos: ESC-03-T1; E4: m_bDismounted, m_iStuckStrikes
// Registro de esquadrao. A lista de membros e mantida so com vivos pelo diretor (RefreshSquads).
//------------------------------------------------------------------------------------------------
enum ARC_EOrder
{
	NONE,
	ATTACK,
	DEFEND,
	REINFORCE,
	PATROL,
	DIRECTED,          // ESC-05: mandado contra o jogador
	PLAYER_COMMAND     // esquadrao liderado pelo jogador (INF-03); o diretor nao da ordens
}

//------------------------------------------------------------------------------------------------
class ARC_Squad
{
	int m_iId;
	string m_sFaction;
	SCR_AIGroup m_Group;
	ref array<IEntity> m_aMembers = {};     // personagens vivos; inclui o corpo do jogador se o esquadrao for dele
	IEntity m_Vehicle;                      // transporte do esquadrao motorizado (ou null)
	bool m_bMotorized;
	bool m_bPlayerSquad;                    // o corpo atual do jogador pertence a este esquadrao
	bool m_bPlayerLeads;                    // o jogador lidera (INF-03)
	int m_iInitialSize;                     // E10 INF-06: membros ao surgir (total da lista)
	ARC_EOrder m_eOrder = ARC_EOrder.NONE;
	int m_iTargetSector = -1;
	vector m_vTarget;
	float m_fOrderTime;
	vector m_vStuckRefPos;
	float m_fStuckRefTime;
	float m_fDivertCooldownUntil;
	ref array<IEntity> m_aWaypoints = {};   // waypoints criados pelo mod para este grupo
	bool m_bDismounted;                     // E4: o esquadrao motorizado ja desembarcou
	int m_iStuckStrikes;                    // E4 (R-03): verificacoes seguidas em que ficou parado

	//------------------------------------------------------------------------------------------------
	int AliveCount() { return m_aMembers.Count(); }

	//------------------------------------------------------------------------------------------------
	//! Lider do grupo se vivo; senao o primeiro membro vivo; senao null.
	IEntity GetLeader()
	{
		if (m_Group)
		{
			IEntity leader = m_Group.GetLeaderEntity();
			if (leader && ARC_Util.IsAlive(leader) && Contains(leader))
				return leader;
		}
		foreach (IEntity m : m_aMembers)
		{
			if (ARC_Util.IsAlive(m))
				return m;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Origem do lider; sem lider, o alvo da ordem.
	vector GetPosition()
	{
		IEntity leader = GetLeader();
		if (leader)
			return leader.GetOrigin();
		return m_vTarget;
	}

	//------------------------------------------------------------------------------------------------
	bool Contains(IEntity e) { return m_aMembers.Find(e) != -1; }
}
