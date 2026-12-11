//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SquadRoster.c
// Requisitos: INF-06-T1 (D-56)
// Dados da lista do esquadrao, mantidos pelo modulo INF. Sem widget: a UI (ARC_SquadRosterHud) so le.
//------------------------------------------------------------------------------------------------
class ARC_RosterLine
{
	IEntity m_Entity;
	string m_sName;      // ja traduzido, lido uma vez
	ARC_ERole m_eRole;
	bool m_bPlayer;
}

//------------------------------------------------------------------------------------------------
class ARC_SquadRoster
{
	int m_iSquadId = -1;
	int m_iAlive;
	int m_iTotal;                              // ARC_Squad.m_iInitialSize (conta o jogador)
	ref array<ref ARC_RosterLine> m_aLines = {};
	int m_iVersion;                            // sobe a cada mudanca; a UI so redesenha quando muda
}
