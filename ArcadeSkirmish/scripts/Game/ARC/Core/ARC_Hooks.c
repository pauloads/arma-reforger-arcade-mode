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
// fase-2/E0 (AER-T0, D-49): ganchos TEMPORARIOS da prova de voo. Chamam super primeiro e so repassam ao
// ARC_FlightProbe com debugging.enabled (o probe confere). Revistos na E1 conforme a decisao da prova.
//------------------------------------------------------------------------------------------------
modded class SCR_HelicopterControllerComponent
{
	//------------------------------------------------------------------------------------------------
	override protected event void OnPrepareControls()
	{
		super.OnPrepareControls();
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
		super.ProcessCollision(collision);
		ARC_FlightProbe.OnCollision(this, collision, false);
	}
}
