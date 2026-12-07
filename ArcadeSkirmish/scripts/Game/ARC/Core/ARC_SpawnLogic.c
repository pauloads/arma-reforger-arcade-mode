//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SpawnLogic.c
// Requisitos: CORE-T3 (D-08)
// Logica de spawn que nao abre o menu de deploy e nao renasce sozinha.
// O humano a seleciona no SCR_RespawnSystemComponent do prefab (H-03).
//------------------------------------------------------------------------------------------------
[BaseContainerProps(category: "Respawn")]
class ARC_SpawnLogic : SCR_SpawnLogic
{
	protected static const int RETRY_MS = 500;

	//------------------------------------------------------------------------------------------------
	override void OnPlayerRegistered_S(int playerId)
	{
		super.OnPlayerRegistered_S(playerId);
		NotifyCore(playerId);
	}

	//------------------------------------------------------------------------------------------------
	protected void NotifyCore(int playerId)
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
		{
			// O core nasce em OnWorldPostProcess; se o jogador registrar antes, tenta de novo.
			GetGame().GetCallqueue().CallLater(NotifyCore, RETRY_MS, false, playerId);
			return;
		}
		core.HandlePlayerRegistered(playerId);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerKilled_S(int playerId, IEntity playerEntity, IEntity killerEntity, notnull Instigator killer)
	{
		super.OnPlayerKilled_S(playerId, playerEntity, killerEntity, killer);
		// Nada: a troca de corpo (TRC) cuida do jogador morto.
		// Plano B (teste 8): se aparecer menu de deploy ou renascimento, remover o super e registrar.
	}

	//------------------------------------------------------------------------------------------------
	protected override void OnPlayerEntityLost_S(int playerId)
	{
		super.OnPlayerEntityLost_S(playerId);
		// Nada: idem.
	}
}
