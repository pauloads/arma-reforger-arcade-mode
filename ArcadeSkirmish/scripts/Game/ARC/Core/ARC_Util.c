//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Util.c
// Requisitos: CORE-T10
// Utilitarios matematicos e de entidade (so metodos estaticos). E2: DistXZ. E3: Now, GetPlayerPos, IsAlive, DeleteEntity, IsLand.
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
	//! E2: distancia no plano XZ (ignora a altura).
	static float DistXZ(vector a, vector b)
	{
		float dx = a[0] - b[0];
		float dz = a[2] - b[2];
		return Math.Sqrt(dx * dx + dz * dz);
	}

	//------------------------------------------------------------------------------------------------
	//! E3: segundos de jogo.
	static float Now()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		return world.GetWorldTime() / 1000.0;
	}

	//------------------------------------------------------------------------------------------------
	//! E3: origem do corpo controlado; sem corpo, a posicao da camera.
	static vector GetPlayerPos()
	{
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (body)
			return body.GetOrigin();
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return vector.Zero;
		vector mat[4];
		world.GetCurrentCamera(mat);
		return mat[3];
	}

	//------------------------------------------------------------------------------------------------
	//! E3: personagem vivo, ou veiculo nao destruido (padrao do CLD_RIS).
	static bool IsAlive(IEntity e)
	{
		if (!e)
			return false;
		ChimeraCharacter ch = ChimeraCharacter.Cast(e);
		if (ch)
		{
			CharacterControllerComponent cc = ch.GetCharacterController();
			return cc && !cc.IsDead();
		}
		SCR_DamageManagerComponent dm = SCR_DamageManagerComponent.GetDamageManager(e);
		if (dm)
			return !dm.IsDestroyed();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void DeleteEntity(IEntity e)
	{
		if (e)
			SCR_EntityHelper.DeleteEntityAndChildren(e);
	}

	//------------------------------------------------------------------------------------------------
	//! E3: mesmo teste de terra da grade (E2).
	static bool IsLand(vector p)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world || !world.IsOcean())
			return true;
		return world.GetSurfaceY(p[0], p[2]) > world.GetOceanBaseHeight() + 0.5;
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
