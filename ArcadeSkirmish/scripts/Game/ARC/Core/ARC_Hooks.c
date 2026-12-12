//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Hooks.c
// Requisitos: CORE-T3, CORE-T11
// Todos os modded do mod (lista fechada, 01-arquitetura.md 4.1). Padrao de CLD_RIS_Hooks.c:4-41.
// A etapa EM acrescenta SCR_DamageManagerComponent e SCR_ChatPanelManager (LEG-T7).
//------------------------------------------------------------------------------------------------
modded class ArmaReforgerScripted
{
	//------------------------------------------------------------------------------------------------
	override void OnUpdate(BaseWorld world, float timeslice)
	{
		super.OnUpdate(world, timeslice);
		ARC_Runtime.StaticTick(timeslice);   // servicos, modulos globais e depois ARC_Core.StaticTick
	}

	//------------------------------------------------------------------------------------------------
	override void OnGameEnd()
	{
		ARC_Core.Destroy();
		ARC_Runtime.Destroy();
		super.OnGameEnd();
	}
}

//------------------------------------------------------------------------------------------------
// Fase 2 (D-49): pontos de entrada do voo assistido. Chamam super primeiro (o ProcessCollision ajusta o
// container antes do super, como manda a AER-04-T4) e repassam ao ARC_FlightModule. As chamadas ao
// ARC_FlightProbe (E0, so com debugging.enabled) ficam ate a prova ser jogada e decidida.
//------------------------------------------------------------------------------------------------
modded class SCR_HelicopterControllerComponent
{
	//------------------------------------------------------------------------------------------------
	override protected event void OnPrepareControls()
	{
		super.OnPrepareControls();
		ARC_FlightModule.StaticPrepareControls(this);
		ARC_FlightProbe.OnHeliPrepare(this);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		super.OnPrepareControls(owner, am, dt, player);
		ARC_FlightModule.StaticCharPrepare(owner, am, player);
		ARC_FlightProbe.OnCharPrepare(owner, am, dt, player);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_VehicleDamageManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override void ProcessCollision(notnull SCR_CollisionDamageContainer collision)
	{
		ARC_FlightProbe.OnCollision(this, collision, true);
		ARC_FlightModule.StaticBeforeCollision(this, collision);   // AER-04-T4: toque leve sem dano
		super.ProcessCollision(collision);
		ARC_FlightProbe.OnCollision(this, collision, false);
	}
}
