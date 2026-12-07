//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_BodySwapModule.c
// Requisitos: CORE-T3
// Modulo TRC (troca de corpo). Vazio na E0; a E6 preenche.
//------------------------------------------------------------------------------------------------
class ARC_BodySwapModule : ARC_Module
{
	//------------------------------------------------------------------------------------------------
	override string GetId() { return "TRC"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 0.25; }

	//------------------------------------------------------------------------------------------------
	//! Precisa dos esquadroes aliados e do ponto de surgimento aliado do diretor.
	override void GetDependencies(notnull array<string> outIds)
	{
		outIds.Insert("ESC");
	}
}
