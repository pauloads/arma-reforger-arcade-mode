//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SquadCommandModule.c
// Requisitos: CORE-T3
// Modulo INF (comandos de esquadrao). Vazio na E0; a E7 preenche.
//------------------------------------------------------------------------------------------------
class ARC_SquadCommandModule : ARC_Module
{
	//------------------------------------------------------------------------------------------------
	override string GetId() { return "INF"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 0.1; }
}
