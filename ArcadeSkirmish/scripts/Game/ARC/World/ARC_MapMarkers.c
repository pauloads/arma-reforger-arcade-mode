//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_MapMarkers.c
// Requisitos: ESC-01-T4 (centro = marcador do mapa); LEG-T6 (a EM nao o portou: navegacao ficou fora da D-44)
// Copia de CLD_RIS.GetMarkerPos (CLD_RIS.c:1201-1240): marcadores colocados (PLACED_CUSTOM, PLACED_MILITARY,
// PLACED_RECON), preferindo os do jogador local.
//------------------------------------------------------------------------------------------------
class ARC_MapMarkers
{
	//------------------------------------------------------------------------------------------------
	//! Ultimo marcador colocado pelo jogador no mapa (ou qualquer marcador colocado). pos tem y = 0.
	static bool GetPlayerMarker(out vector pos, out string label)
	{
		SCR_MapMarkerManagerComponent markers = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markers)
			return false;

		array<SCR_MapMarkerBase> list = markers.GetStaticMarkers();
		if (!list)
			return false;

		int localId = SCR_PlayerController.GetLocalPlayerId();
		SCR_MapMarkerBase best;
		SCR_MapMarkerBase anyPlaced;
		foreach (SCR_MapMarkerBase m : list)
		{
			if (!m)
				continue;

			SCR_EMapMarkerType type = m.GetType();
			if (type != SCR_EMapMarkerType.PLACED_CUSTOM && type != SCR_EMapMarkerType.PLACED_MILITARY && type != SCR_EMapMarkerType.PLACED_RECON)
				continue;

			anyPlaced = m;
			if (m.GetMarkerOwnerID() == localId)
				best = m;
		}

		if (!best)
			best = anyPlaced;

		if (!best)
			return false;

		int xy[2];
		best.GetWorldPos(xy);
		pos = Vector(xy[0], 0, xy[1]);
		label = best.GetCustomText();
		return true;
	}
}
