//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Events.c
// Requisitos: CORE-T3 (D-21)
// Barramento de eventos tipados (01-arquitetura.md, secao 7).
//------------------------------------------------------------------------------------------------

void ARC_SquadEventFn(ARC_Squad squad);
typedef func ARC_SquadEventFn;
typedef ScriptInvokerBase<ARC_SquadEventFn> ARC_SquadInvoker;

void ARC_KillEventFn(IEntity victim, IEntity killer, ARC_Squad victimSquad);
typedef func ARC_KillEventFn;
typedef ScriptInvokerBase<ARC_KillEventFn> ARC_KillInvoker;

void ARC_BodyEventFn(IEntity oldBody, IEntity newBody);
typedef func ARC_BodyEventFn;
typedef ScriptInvokerBase<ARC_BodyEventFn> ARC_BodyInvoker;

void ARC_SetupEventFn(ARC_SkirmishSetup setup);
typedef func ARC_SetupEventFn;
typedef ScriptInvokerBase<ARC_SetupEventFn> ARC_SetupInvoker;

void ARC_DestroyedEventFn(IEntity victim, Instigator instigator);
typedef func ARC_DestroyedEventFn;
typedef ScriptInvokerBase<ARC_DestroyedEventFn> ARC_DestroyedInvoker;

void ARC_FireSupportKillFn(IEntity victim, float rewardFactor);
typedef func ARC_FireSupportKillFn;
typedef ScriptInvokerBase<ARC_FireSupportKillFn> ARC_FireSupportKillInvoker;

void ARC_VoidEventFn();
typedef func ARC_VoidEventFn;
typedef ScriptInvokerBase<ARC_VoidEventFn> ARC_VoidInvoker;

//------------------------------------------------------------------------------------------------
//! Quem faz Insert faz Remove no Shutdown(). Eventos sao disparados depois de o estado interno estar consistente.
class ARC_Events
{
	ref ARC_SetupInvoker m_OnSkirmishStarted = new ARC_SetupInvoker();
	ref ARC_VoidInvoker  m_OnSkirmishEnded   = new ARC_VoidInvoker();
	ref ARC_SquadInvoker m_OnSquadSpawned    = new ARC_SquadInvoker();
	ref ARC_SquadInvoker m_OnSquadRemoved    = new ARC_SquadInvoker();
	ref ARC_KillInvoker  m_OnCharacterKilled = new ARC_KillInvoker();   // qualquer soldado de esquadrao ARC
	ref ARC_KillInvoker  m_OnPlayerKilled    = new ARC_KillInvoker();   // corpo atual do jogador
	ref ARC_BodyInvoker  m_OnPlayerBodyChanged = new ARC_BodyInvoker(); // posse concluida
	ref ARC_VoidInvoker  m_OnSettingsChanged = new ARC_VoidInvoker();
	ref ARC_DestroyedInvoker m_OnEntityDestroyed = new ARC_DestroyedInvoker(); // gancho de dano (EM); qualquer cenario
	ref ARC_FireSupportKillInvoker m_OnFireSupportKill = new ARC_FireSupportKillInvoker(); // E11 (D-69): abate por missao de morteiro pedida pelo jogador; a Fase 4 paga
}
