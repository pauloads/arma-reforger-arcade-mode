//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Cleanup.c
// Requisitos: ESC-03-T6 (RNF-03, R-13)
// Limpeza de corpos e destrocos fora da visao, e das armas soltas em volta dos corpos.
//------------------------------------------------------------------------------------------------
class ARC_CleanupEntry
{
	IEntity m_Entity;
	float m_fTime;
	bool m_bWreck;
}

//------------------------------------------------------------------------------------------------
class ARC_Cleanup
{
	protected ref array<ref ARC_CleanupEntry> m_aEntries = {};
	protected ref array<IEntity> m_aFoundWeapons = {};
	protected float m_fAccum;
	protected ARC_Visibility m_Visibility;

	protected static const float WEAPON_RADIUS = 3;
	protected static const float HIDE_RADIUS = 1.5;

	//------------------------------------------------------------------------------------------------
	void ARC_Cleanup(ARC_Visibility visibility)
	{
		m_Visibility = visibility;
	}

	//------------------------------------------------------------------------------------------------
	void RegisterBody(IEntity e) { Register(e, false); }
	void RegisterWreck(IEntity e) { Register(e, true); }
	void RegisterAbandoned(IEntity vehicle) { Register(vehicle, true); }   // E4: veiculo largado no desembarque

	//------------------------------------------------------------------------------------------------
	protected void Register(IEntity e, bool wreck)
	{
		if (!e)
			return;
		foreach (ARC_CleanupEntry entry : m_aEntries)
		{
			if (entry.m_Entity == e)
				return;
		}
		ARC_CleanupEntry n = new ARC_CleanupEntry();
		n.m_Entity = e;
		n.m_fTime = ARC_Util.Now();
		n.m_bWreck = wreck;
		m_aEntries.Insert(n);
	}

	//------------------------------------------------------------------------------------------------
	int Count() { return m_aEntries.Count(); }
	void Clear() { m_aEntries.Clear(); }

	//------------------------------------------------------------------------------------------------
	//! E5 (ESC-01-T7): no fim da escaramuca, apaga as entidades registradas fora da visao e esquece todas.
	void Flush()
	{
		foreach (ARC_CleanupEntry e : m_aEntries)
		{
			if (!e.m_Entity)
				continue;
			if (m_Visibility.IsHidden(e.m_Entity.GetOrigin(), HIDE_RADIUS, e.m_bWreck))
				ARC_Util.DeleteEntity(e.m_Entity);
		}
		m_aEntries.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Numero de corpos registrados (sem os destrocos).
	int CountBodies()
	{
		int n = 0;
		foreach (ARC_CleanupEntry e : m_aEntries)
		{
			if (!e.m_bWreck)
				n++;
		}
		return n;
	}

	//------------------------------------------------------------------------------------------------
	void Tick(float dt)
	{
		ARC_CfgCleanup cfg = ARC_Runtime.Get().GetConfig().cleanup;
		m_fAccum += dt;
		if (m_fAccum < cfg.intervalSec)
			return;
		m_fAccum = 0;

		// 1. Entradas ja apagadas por outro sistema
		for (int i = m_aEntries.Count() - 1; i >= 0; i--)
		{
			if (!m_aEntries[i].m_Entity)
				m_aEntries.Remove(i);
		}

		// 2-3. Da mais antiga para a mais nova (a lista e mantida em ordem de registro)
		int bodies = CountBodies();
		float now = ARC_Util.Now();
		vector playerPos = ARC_Util.GetPlayerPos();
		int deleted = 0;
		int k = 0;
		while (k < m_aEntries.Count())
		{
			ARC_CleanupEntry e = m_aEntries[k];
			float age = now - e.m_fTime;
			bool expired;
			if (e.m_bWreck)
				expired = age >= cfg.wreckLifetimeSec;
			else
				expired = age >= cfg.bodyLifetimeSec || bodies > cfg.bodyLimit;
			if (!expired || !CanDelete(e, playerPos, cfg))
			{
				k++;
				continue;
			}

			vector pos = e.m_Entity.GetOrigin();
			ARC_Util.DeleteEntity(e.m_Entity);
			if (!e.m_bWreck)
			{
				bodies--;
				DeleteLooseWeapons(pos);
			}
			m_aEntries.Remove(k);
			deleted++;
		}
		if (deleted > 0)
			ARC_Log.Debug("ESC", string.Format("Cleanup: %1 deleted, %2 registered (%3 bodies)", deleted, m_aEntries.Count(), bodies));
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanDelete(ARC_CleanupEntry e, vector playerPos, ARC_CfgCleanup cfg)
	{
		vector pos = e.m_Entity.GetOrigin();
		if (ARC_Util.DistXZ(pos, playerPos) < cfg.minDistanceFromPlayer)
			return false;
		return m_Visibility.IsHidden(pos, HIDE_RADIUS, e.m_bWreck);
	}

	//------------------------------------------------------------------------------------------------
	//! Armas sem pai num raio de 3 m (RNF-03, R-13).
	protected void DeleteLooseWeapons(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;
		m_aFoundWeapons.Clear();
		world.QueryEntitiesBySphere(pos, WEAPON_RADIUS, CollectWeapon);
		foreach (IEntity w : m_aFoundWeapons)
			ARC_Util.DeleteEntity(w);
		m_aFoundWeapons.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectWeapon(IEntity e)
	{
		if (e && !e.GetParent() && e.FindComponent(WeaponComponent))
			m_aFoundWeapons.Insert(e);
		return true;
	}
}
