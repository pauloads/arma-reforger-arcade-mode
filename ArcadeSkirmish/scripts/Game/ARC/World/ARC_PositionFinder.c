//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_PositionFinder.c
// Requisitos: ESC-02-T2 (RNF-02, R-03)
// Pontos de surgimento validos: setor certo, distancia ao jogador, terra, espaco livre, navmesh,
// sem inimigo perto e fora da visao.
//------------------------------------------------------------------------------------------------
enum ARC_ESpawnReject
{
	DISTANCE,
	WATER,
	SPACE,
	NAVMESH,
	ENEMY,
	VISIBLE,
	SECTOR
}

//------------------------------------------------------------------------------------------------
class ARC_PositionFinder
{
	protected ARC_Core m_Core;
	protected bool m_bNavWarned;
	protected int m_iNavDiagCount;
	protected float m_fNextNavDiag;
	protected int m_iNavUnloadedAccepted;
	protected ref array<int> m_aReject = {0, 0, 0, 0, 0, 0, 0};   // contagem por ARC_ESpawnReject na ultima chamada

	protected static const string NAVMESH_NAME = "Soldiers";
	protected static const int MAX_SECTORS_PER_CALL = 6;
	protected static const int TRIES_PER_SECTOR = 3;
	protected static const int RING_TRIES = 12;
	protected static const float HIDE_RADIUS = 10;
	protected static const float NAV_SEARCH = 10;

	//------------------------------------------------------------------------------------------------
	void ARC_PositionFinder(ARC_Core core)
	{
		m_Core = core;
	}

	//------------------------------------------------------------------------------------------------
	//! Ponto para um esquadrao NOVO da faccao, em setor proprio, fora da visao (ESC-02).
	bool FindSquadSpawn(string faction, bool vehicle, out vector outPos)
	{
		ResetRejects();
		ARC_SectorGrid grid = m_Core.GetGrid();
		array<int> ownSectors = {};
		grid.GetOwnedSectors(faction, ownSectors);
		if (ownSectors.IsEmpty())
			return false;

		// Ordena pela distancia a frente e fica com a metade mais proxima (pelo menos 1), embaralhada.
		SortByFrontDistance(grid, ownSectors);
		int keep = Math.Max(1, ownSectors.Count() / 2);
		while (ownSectors.Count() > keep)
		{
			ownSectors.Remove(ownSectors.Count() - 1);
		}
		Shuffle(ownSectors);

		vector playerPos = ARC_Util.GetPlayerPos();
		float maxDist = grid.GetRadius() + Cfg().director.spawnExtraBeyondRadius;
		int sectors = Math.Min(ownSectors.Count(), MAX_SECTORS_PER_CALL);
		for (int i = 0; i < sectors; i++)
		{
			for (int t = 0; t < TRIES_PER_SECTOR; t++)
			{
				vector p = grid.RandomPointInSector(ownSectors[i]);
				float d = ARC_Util.DistXZ(p, playerPos);
				if (d < Cfg().director.spawnMinDistance || d > maxDist)
				{
					m_aReject[ARC_ESpawnReject.DISTANCE] = m_aReject[ARC_ESpawnReject.DISTANCE] + 1;
					continue;
				}
				if (CheckPoint(faction, vehicle, true, p))
				{
					outPos = p;
					return true;
				}
			}
		}
		ARC_Log.Debug("ESC", "No spawn point for " + faction + " " + RejectSummary());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Ponto num anel [minDist, maxDist] em volta de 'around', fora da visao (ESC-05). Aceita setor proprio ou disputado.
	bool FindRingSpawn(string faction, vector around, float minDist, float maxDist, bool vehicle, out vector outPos)
	{
		ResetRejects();
		ARC_SectorGrid grid = m_Core.GetGrid();
		for (int t = 0; t < RING_TRIES; t++)
		{
			float a = Math.RandomFloat(0, Math.PI2);
			float dist = Math.RandomFloat(minDist, maxDist);
			vector p = Vector(around[0] + Math.Cos(a) * dist, 0, around[2] + Math.Sin(a) * dist);
			p = ARC_Util.SnapToGround(p);
			if (!grid.IsInArea(p))
			{
				m_aReject[ARC_ESpawnReject.DISTANCE] = m_aReject[ARC_ESpawnReject.DISTANCE] + 1;
				continue;
			}
			string owner = grid.GetOwnerAt(p);
			if (owner == "?" || (owner != "" && owner != faction))
			{
				m_aReject[ARC_ESpawnReject.SECTOR] = m_aReject[ARC_ESpawnReject.SECTOR] + 1;
				continue;
			}
			if (CheckPoint(faction, vehicle, true, p))
			{
				outPos = p;
				return true;
			}
		}
		ARC_Log.Debug("ESC", "No ring spawn point for " + faction + " " + RejectSummary());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! E11 (ART-01-T3): ponto em setor de 'faction' a [minFront, maxFront] m da frente, mais perto da frente primeiro,
	//! com espaco de veiculo (morteiro e caixa), navmesh, sem inimigo perto e fora da visao. maxFront < 0 = sem limite.
	bool FindRearSpawn(string faction, float minFront, float maxFront, out vector outPos)
	{
		ResetRejects();
		ARC_SectorGrid grid = m_Core.GetGrid();
		if (!grid)
			return false;
		array<int> ownSectors = {};
		grid.GetOwnedSectors(faction, ownSectors);
		SortByFrontDistance(grid, ownSectors);
		int tried = 0;
		foreach (int idx : ownSectors)
		{
			ARC_Sector s = grid.GetSector(idx);
			if (!s)
				continue;
			float front = grid.DistanceToFront(s.m_vCenter);
			if (front < minFront || (maxFront >= 0 && front > maxFront))
			{
				m_aReject[ARC_ESpawnReject.DISTANCE] = m_aReject[ARC_ESpawnReject.DISTANCE] + 1;
				continue;
			}
			tried++;
			if (tried > MAX_SECTORS_PER_CALL)
				break;
			for (int t = 0; t < 4; t++)
			{
				vector p = grid.RandomPointInSector(idx);
				if (CheckPoint(faction, true, true, p))
				{
					outPos = p;
					return true;
				}
			}
		}
		ARC_Log.Debug("ART", "No rear spawn for " + faction + " " + RejectSummary());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Ponto para reforco do jogador (E5/E6): setor proprio mais proximo da frente; visibilidade nao exigida.
	bool FindFriendlyFrontSpawn(string faction, out vector outPos)
	{
		ResetRejects();
		ARC_SectorGrid grid = m_Core.GetGrid();
		array<int> ownSectors = {};
		grid.GetOwnedSectors(faction, ownSectors);
		SortByFrontDistance(grid, ownSectors);
		foreach (int idx : ownSectors)
		{
			for (int t = 0; t < TRIES_PER_SECTOR; t++)
			{
				vector p = grid.RandomPointInSector(idx);
				if (CheckPoint(faction, false, false, p))
				{
					outPos = p;
					return true;
				}
			}
		}
		vector q;
		if (SCR_WorldTools.FindEmptyTerrainPosition(q, grid.GetCenter(), 50, 1.0, 2.0))
		{
			ARC_Log.Warn("ESC", "FindFriendlyFrontSpawn: no own sector worked; using area center");
			outPos = q;
			return true;
		}
		ARC_Log.Warn("ESC", "FindFriendlyFrontSpawn failed for " + faction);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Terra, espaco livre, navmesh e (se strict) sem inimigo perto e fora da visao. Ajusta p ao espaco livre.
	protected bool CheckPoint(string faction, bool vehicle, bool strict, inout vector p)
	{
		if (!ARC_Util.IsLand(p))
		{
			m_aReject[ARC_ESpawnReject.WATER] = m_aReject[ARC_ESpawnReject.WATER] + 1;
			return false;
		}
		vector q;
		bool space;
		if (vehicle)
			space = SCR_WorldTools.FindEmptyTerrainPosition(q, p, 25, 4.0, 3.0);
		else
			space = SCR_WorldTools.FindEmptyTerrainPosition(q, p, 15, 1.0, 2.0);
		if (!space)
		{
			m_aReject[ARC_ESpawnReject.SPACE] = m_aReject[ARC_ESpawnReject.SPACE] + 1;
			return false;
		}
		p = q;
		if (!OnNavmesh(p))
		{
			m_aReject[ARC_ESpawnReject.NAVMESH] = m_aReject[ARC_ESpawnReject.NAVMESH] + 1;
			return false;
		}
		if (!strict)
			return true;
		ARC_DirectorModule director = m_Core.GetDirector();
		if (director && director.HasEnemyNear(faction, p, Cfg().director.spawnEnemyClearRadius))
		{
			m_aReject[ARC_ESpawnReject.ENEMY] = m_aReject[ARC_ESpawnReject.ENEMY] + 1;
			return false;
		}
		if (!m_Core.GetVisibility().IsHidden(p, HIDE_RADIUS, vehicle))
		{
			m_aReject[ARC_ESpawnReject.VISIBLE] = m_aReject[ARC_ESpawnReject.VISIBLE] + 1;
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Navmesh de soldados. Usa so o bool de GetReachablePoint (apendice A, divergencias). Sem navmesh: Warn uma vez e aceita (R-03).
	protected bool OnNavmesh(vector p)
	{
		SCR_AIWorld aiWorld = SCR_AIWorld.Cast(GetGame().GetAIWorld());
		NavmeshWorldComponent nav;
		if (aiWorld)
			nav = aiWorld.GetNavmeshWorldComponent(NAVMESH_NAME);
		if (!nav)
		{
			if (!m_bNavWarned)
			{
				m_bNavWarned = true;
				ARC_Log.Warn("ESC", "Navmesh '" + NAVMESH_NAME + "' not found; navmesh check skipped (R-03)");
			}
			return true;
		}
		vector unused;
		if (nav.GetReachablePoint(p, NAV_SEARCH, unused))
			return true;
		// E9 (R-03): com streaming, o tile longe do jogador pode nao estar carregado; GetReachablePoint falha mesmo em
		// terreno valido. Tile nao carregado: pede o carregamento e aceita (agua e espaco ja foram checados).
		bool loaded = nav.IsTileLoaded(p);
		// Diagnostico: na primeira falha e de novo 30 s depois (o streaming do navmesh pode estar carregando no inicio).
		float nowDiag = ARC_Util.Now();
		if (m_iNavDiagCount < 2 && nowDiag >= m_fNextNavDiag)
		{
			m_iNavDiagCount++;
			m_fNextNavDiag = nowDiag + 30;
			vector reach;
			bool playerOk = nav.GetReachablePoint(ARC_Util.GetPlayerPos(), NAV_SEARCH, reach);
			ARC_Log.Info("ESC", string.Format("Navmesh diag at %1: loaded=%2 valid=%3 requested=%4; player point reachable=%5",
				p.ToString(), loaded, nav.IsTileValid(p), nav.IsTileRequested(p), playerOk));
		}
		if (!loaded)
		{
			m_iNavUnloadedAccepted++;
			nav.LoadTileIn(p);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! E9: pontos aceitos com o tile de navmesh ainda nao carregado (diagnostico do R-03).
	int GetNavUnloadedAccepted() { return m_iNavUnloadedAccepted; }

	//------------------------------------------------------------------------------------------------
	protected void SortByFrontDistance(ARC_SectorGrid grid, array<int> idx)
	{
		array<float> keys = {};
		foreach (int i : idx)
			keys.Insert(grid.DistanceToFront(grid.GetSector(i).m_vCenter));
		// insercao: as listas tem dezenas de itens
		for (int a = 1; a < idx.Count(); a++)
		{
			int vi = idx[a];
			float vk = keys[a];
			int b = a - 1;
			while (b >= 0 && keys[b] > vk)
			{
				idx[b + 1] = idx[b];
				keys[b + 1] = keys[b];
				b--;
			}
			idx[b + 1] = vi;
			keys[b + 1] = vk;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Shuffle(array<int> list)
	{
		for (int i = list.Count() - 1; i > 0; i--)
		{
			int j = Math.RandomInt(0, i + 1);
			int tmp = list[i];
			list[i] = list[j];
			list[j] = tmp;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ResetRejects()
	{
		for (int i = 0; i < m_aReject.Count(); i++)
		{
			m_aReject[i] = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! "(distance=3 water=0 ...)" da ultima chamada.
	string RejectSummary()
	{
		string s = "(";
		for (int i = 0; i < m_aReject.Count(); i++)
		{
			if (i > 0)
				s += " ";
			string name = typename.EnumToString(ARC_ESpawnReject, i);
			name.ToLower();
			s += name + "=" + m_aReject[i].ToString();
		}
		return s + " navUnloadedAccepted=" + m_iNavUnloadedAccepted.ToString() + ")";
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_Config Cfg() { return ARC_Runtime.Get().GetConfig(); }
}
