//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_MortarTeam.c
// Requisitos: ART-01-T1, ART-03 (D-66, D-67)
// Estado de um time de morteiro (um por lado) e de uma missao de fogo. Sem logica de jogo: o
// ARC_FireSupportModule decide; aqui ficam so os dados e o retorno do evento de disparo do morteiro.
//------------------------------------------------------------------------------------------------
enum ARC_EMortarState
{
	NONE,        // ainda nao criado (ou criacao falhou; tenta de novo)
	ALIVE,
	DEAD_WAIT    // destruido; espera respawnSec para a recriacao
}

//------------------------------------------------------------------------------------------------
enum ARC_EFireRequest
{
	OK,
	CONFIRM,
	NO_TEAM,
	NO_AMMO,
	BUSY,
	OUT_OF_RANGE,
	TOO_FAR_AIM,
	FAILED
}

//------------------------------------------------------------------------------------------------
enum ARC_EMissionEnd
{
	DONE,
	TIMEOUT,
	TEAM_LOST,
	SKIRMISH_END
}

//------------------------------------------------------------------------------------------------
//! ART-02-T2: missao em andamento.
class ARC_FireMission
{
	int m_iId;
	vector m_vTarget;
	int m_iShotsWanted;
	int m_iShots;
	float m_fStart;
	float m_fDoneAt = -1;               // hora do ultimo tiro pedido (DONE espera impactGraceSec)
	bool m_bPlayerRequested;
	bool m_bSplashWarned;
	int m_iImpacts;
	float m_fNextDiag;                  // prova S5: proximo diagnostico (DEBUG)
	SCR_AIStaticArtilleryBehavior m_Behavior;   // prova S5: acao vanilla do atirador (referencia fraca)
	EAIActionState m_eBehaviorState = -1;
	AIWaypoint m_Waypoint;
	ref array<IEntity> m_aShells = {};  // granadas em voo (somem ao explodir)
	ref array<vector> m_aShellPos = {}; // ultima posicao lida de cada granada (tick)
}

//------------------------------------------------------------------------------------------------
//! ART-01-T1: um time de morteiro.
class ARC_MortarTeam
{
	string m_sFaction;
	bool m_bPlayerSide;
	ResourceName m_sMortarPrefab;
	ResourceName m_sBoxPrefab;
	ResourceName m_sShellPrefab;        // granada HE que a IA busca na caixa
	IEntity m_Mortar;
	IEntity m_Box;
	ref ARC_Squad m_Crew;               // ARC_Squad do ART; NUNCA entra em director.GetSquads() (fora da troca de corpo)
	ref array<IEntity> m_aLeftover = {}; // guarnicao viva de um time perdido: apagada fora da vista; a recriacao espera (D-34)
	SCR_MuzzleEffectComponent m_MuzzleFx;
	int m_iAmmo;
	ARC_EMortarState m_eState = ARC_EMortarState.NONE;
	float m_fRespawnAt;
	float m_fNextSpawnTry;
	bool m_bRespawn;                    // a proxima criacao e recriacao (metade do estoque)
	ref ARC_FireMission m_Mission;
	float m_fLastMissionEnd = -1000;
	bool m_bLastMissionPlayer;
	float m_fNextEnemyMission;
	ARC_FireSupportModule m_Owner;

	//------------------------------------------------------------------------------------------------
	void ARC_MortarTeam(ARC_FireSupportModule owner, string faction, bool playerSide)
	{
		m_Owner = owner;
		m_sFaction = faction;
		m_bPlayerSide = playerSide;
	}

	//------------------------------------------------------------------------------------------------
	bool IsAlive() { return m_eState == ARC_EMortarState.ALIVE; }

	//------------------------------------------------------------------------------------------------
	//! ART-01-T4 passo 6: retorno do SCR_MuzzleEffectComponent do morteiro (padrao SCR_TutorialStageMortars_FireShell.c:36).
	void OnMortarFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)
	{
		if (m_Owner)
			m_Owner.OnTeamFired(this, projectileEntity);
	}

	//------------------------------------------------------------------------------------------------
	void ListenFire()
	{
		m_MuzzleFx = null;
		if (!m_Mortar)
			return;
		SCR_MortarMuzzleComponent muzzle = SCR_MortarMuzzleComponent.Cast(m_Mortar.FindComponent(SCR_MortarMuzzleComponent));
		if (!muzzle)
		{
			ARC_Log.Warn("ART", "Mortar " + m_sMortarPrefab + " has no SCR_MortarMuzzleComponent; shots counted by timeout");
			return;
		}
		m_MuzzleFx = SCR_MuzzleEffectComponent.Cast(muzzle.FindComponent(SCR_MuzzleEffectComponent));
		if (!m_MuzzleFx)
		{
			ARC_Log.Warn("ART", "Mortar muzzle has no SCR_MuzzleEffectComponent; shots counted by timeout");
			return;
		}
		m_MuzzleFx.GetOnWeaponFired().Insert(OnMortarFired);
	}

	//------------------------------------------------------------------------------------------------
	void StopListening()
	{
		if (m_MuzzleFx)
			m_MuzzleFx.GetOnWeaponFired().Remove(OnMortarFired);
		m_MuzzleFx = null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsCrewMember(IEntity e)
	{
		if (!e || !m_Crew)
			return false;
		return m_Crew.m_aMembers.Contains(e);
	}
}
