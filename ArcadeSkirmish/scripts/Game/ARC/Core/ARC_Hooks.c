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
