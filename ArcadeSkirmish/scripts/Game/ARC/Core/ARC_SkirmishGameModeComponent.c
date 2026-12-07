//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SkirmishGameModeComponent.c
// Requisitos: CORE-T3 (D-03)
// Ponto de entrada da escaramuca: cria o ARC_Core no prefab ARC_GameMode_Skirmish.et.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "ArcadeSkirmish", description: "Arcade Skirmish core bootstrap")]
class ARC_SkirmishGameModeComponentClass : SCR_BaseGameModeComponentClass
{
}

//------------------------------------------------------------------------------------------------
class ARC_SkirmishGameModeComponent : SCR_BaseGameModeComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnWorldPostProcess(World world)
	{
		super.OnWorldPostProcess(world);
		ARC_Core.Create(this);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerKilled(notnull SCR_InstigatorContextData instigatorContextData)
	{
		super.OnPlayerKilled(instigatorContextData);
		ARC_Core core = ARC_Core.Get();
		if (core)
			core.HandlePlayerKilled(instigatorContextData);
	}

	//------------------------------------------------------------------------------------------------
	override void OnControllableDestroyed(notnull SCR_InstigatorContextData instigatorContextData)
	{
		super.OnControllableDestroyed(instigatorContextData);
		ARC_Core core = ARC_Core.Get();
		if (core)
			core.HandleControllableDestroyed(instigatorContextData);
	}
}
