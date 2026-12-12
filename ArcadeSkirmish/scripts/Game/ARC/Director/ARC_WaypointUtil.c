//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_WaypointUtil.c
// Requisitos: ESC-03-T8 (ordem provisoria da E3; a E4 reutiliza)
// Trocar a ordem de um grupo por um waypoint: padrao de CLD_RIS.c:1102-1130 (apendice A, 13.3).
//------------------------------------------------------------------------------------------------
class ARC_WaypointUtil
{
	//------------------------------------------------------------------------------------------------
	//! Apaga os waypoints atuais do esquadrao e atribui um novo. Retorna o waypoint ou null.
	static AIWaypoint Assign(ARC_Squad squad, ResourceName prefab, vector pos, float radius, bool playerPriority)
	{
		Clear(squad);
		return Append(squad, prefab, pos, radius, playerPriority);
	}

	//------------------------------------------------------------------------------------------------
	//! Acrescenta um waypoint ao fim da fila (sequencias: mover -> desembarcar -> atacar).
	static AIWaypoint Append(ARC_Squad squad, ResourceName prefab, vector pos, float radius, bool playerPriority)
	{
		AIWaypoint wp = Create(prefab, pos, radius, playerPriority);
		if (!wp)
		{
			ARC_Log.Warn("ESC", "Waypoint spawn failed: " + prefab);
			return null;
		}
		if (squad.m_Group)
		{
			squad.m_Group.AddWaypoint(wp);
			squad.m_aWaypoints.Insert(wp);
		}
		else
		{
			ARC_Util.DeleteEntity(wp);
			return null;
		}
		return wp;
	}

	//------------------------------------------------------------------------------------------------
	static void Clear(ARC_Squad squad)
	{
		if (squad.m_Group)
		{
			array<AIWaypoint> current = {};
			squad.m_Group.GetWaypoints(current);
			foreach (AIWaypoint w : current)
				squad.m_Group.RemoveWaypoint(w);
		}
		foreach (IEntity e : squad.m_aWaypoints)
			ARC_Util.DeleteEntity(e);
		squad.m_aWaypoints.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! E11: publico, para o ART criar o waypoint de artilharia antes de ajusta-lo.
	static AIWaypoint Create(ResourceName prefab, vector pos, float radius, bool playerPriority)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = ARC_Util.SnapToGround(pos);
		AIWaypoint wp = AIWaypoint.Cast(GetGame().SpawnEntityPrefabLocal(res, null, params));   // world null, como no CLD_RIS
		if (!wp)
			return null;
		wp.SetCompletionRadius(radius);
		SCR_AIWaypoint swp = SCR_AIWaypoint.Cast(wp);
		if (swp && playerPriority)
			swp.SetPriorityLevel(SCR_AIActionBase.PRIORITY_LEVEL_PLAYER);
		return wp;
	}
}
