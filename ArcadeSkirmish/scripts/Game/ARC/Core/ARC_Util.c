//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Util.c
// Requisitos: CORE-T10
// Utilitarios matematicos e de entidade (so metodos estaticos). A E3 acrescenta IsAlive.
//------------------------------------------------------------------------------------------------
class ARC_Util
{
	//------------------------------------------------------------------------------------------------
	//! Cria um personagem do prefab em 'pos', ja num grupo de IA novo da faccao dada, com IA ativa.
	static IEntity SpawnCharacterWithGroup(ResourceName prefab, vector pos, Faction faction, out SCR_AIGroup outGroup)
	{
		outGroup = null;
		pos = SnapToGround(pos);

		Resource groupRes = Resource.Load(ARC_Resources.GROUP_BASE);
		if (!groupRes || !groupRes.IsValid())
		{
			ARC_Log.Error("CORE", "Invalid group prefab: " + ARC_Resources.GROUP_BASE);
			return null;
		}
		SCR_AIGroup group = SCR_AIGroup.Cast(SpawnAt(groupRes, pos, "0 0 1"));
		if (!group)
		{
			ARC_Log.Error("CORE", "Group spawn failed");
			return null;
		}
		if (faction)
			group.SetFaction(faction);

		Resource charRes = Resource.Load(prefab);
		if (!charRes || !charRes.IsValid())
		{
			ARC_Log.Error("CORE", "Invalid character prefab: " + prefab);
			SCR_EntityHelper.DeleteEntityAndChildren(group);
			return null;
		}
		IEntity character = SpawnAt(charRes, pos, "0 0 1");
		if (!character)
		{
			ARC_Log.Error("CORE", "Character spawn failed: " + prefab);
			SCR_EntityHelper.DeleteEntityAndChildren(group);
			return null;
		}

		AIControlComponent ai = AIControlComponent.Cast(character.FindComponent(AIControlComponent));
		if (ai && !ai.IsAIActivated())
			ai.ActivateAI();
		if (!group.AddAIEntityToGroup(character))
			ARC_Log.Warn("CORE", "AddAIEntityToGroup failed");

		outGroup = group;
		return character;
	}

	//------------------------------------------------------------------------------------------------
	//! Cria a entidade com orientacao. Copia de CLD_RIS.SpawnAt (CLD_RIS.c:673-683).
	static IEntity SpawnAt(Resource res, vector pos, vector fwd)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector right = Vector(fwd[2], 0, -fwd[0]);
		params.Transform[0] = right;
		params.Transform[1] = "0 1 0";
		params.Transform[2] = fwd;
		params.Transform[3] = pos;
		return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! Mesmo x, z; altura do terreno.
	static vector SnapToGround(vector p)
	{
		BaseWorld world = GetGame().GetWorld();
		if (world)
			p[1] = world.GetSurfaceY(p[0], p[2]);
		return p;
	}

	//------------------------------------------------------------------------------------------------
	//! Entidade nomeada ARC_StagingPoint no mundo (H-04), ou null.
	static IEntity FindStagingPoint()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return null;
		return world.FindEntityByName("ARC_StagingPoint");
	}

	//------------------------------------------------------------------------------------------------
	static Faction GetFactionByKey(string key)
	{
		FactionManager fm = GetGame().GetFactionManager();
		if (!fm)
			return null;
		return fm.GetFactionByKey(key);
	}
}
