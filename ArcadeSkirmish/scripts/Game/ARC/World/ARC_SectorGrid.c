//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SectorGrid.c
// Requisitos: FRT-01-T1, FRT-01-T2, FRT-01-T3 (antecipados na E2); base de ESC-02 e ESC-04 (D-05)
// Grade de setores da area circular, com dono estatico (faccao A, faccao B ou disputado) dado por uma
// linha divisoria aleatoria. A Fase 4 acrescenta captura (SetOwner) e visualizacao.
// Todas as distancias sao no plano XZ.
//------------------------------------------------------------------------------------------------
class ARC_Sector
{
	int m_iIndex;          // indice no array da grade
	int m_iGridX;          // coluna
	int m_iGridZ;          // linha
	vector m_vCenter;      // centro com altura do terreno
	string m_sOwner;       // FactionKey do dono; "" = disputado
	ref array<int> m_aNeighbors = {};  // indices dos vizinhos (4-vizinhanca), so setores validos

	//------------------------------------------------------------------------------------------------
	bool IsContested() { return m_sOwner == ""; }
}

//------------------------------------------------------------------------------------------------
class ARC_SectorGrid
{
	protected ref array<ref ARC_Sector> m_aSectors = {};
	protected ref map<int, int> m_mCellToIndex = new map<int, int>();   // chave = gridZ * CELL_KEY + gridX
	protected vector m_vCenter;
	protected float m_fRadius;
	protected float m_fCell;
	protected float m_fOriginX;    // canto minimo da grade (x)
	protected float m_fOriginZ;    // canto minimo da grade (z)
	protected int m_iCells;        // celulas por lado
	protected vector m_vLinePoint; // ponto da linha divisoria
	protected vector m_vLineNormal;// normal da linha no plano XZ (y = 0, normalizada)
	protected float m_fLineAngleDeg;
	protected string m_sSideA;     // faccao do lado positivo da normal
	protected string m_sSideB;
	protected string m_sFactionA;  // faccao do jogador (para o mapa ASCII)
	protected string m_sFactionB;
	protected ref array<int> m_aBoundary = {};  // setores de fronteira (cache)
	protected bool m_bBoundaryDirty = true;

	protected static const int CELL_KEY = 1000;
	protected static const int MIN_OWNED = 2;
	protected static const int LINE_ATTEMPTS = 10;
	protected static const float LAND_MARGIN_M = 0.5;
	protected static const float RANDOM_POINT_FRAC = 0.35;

	//------------------------------------------------------------------------------------------------
	//! FRT-01-T2. center ja no chao; factionA = faccao do jogador, factionB = inimiga.
	//! Retorna false se a area nao comporta duas frentes (cada faccao precisa de MIN_OWNED setores).
	bool Build(vector center, float radius, float cellSize, string factionA, string factionB)
	{
		Clear();
		ARC_Config cfg = ARC_Runtime.Get().GetConfig();
		m_vCenter = center;
		m_fRadius = radius;
		m_fCell = cellSize;
		m_sFactionA = factionA;
		m_sFactionB = factionB;
		m_fOriginX = center[0] - radius;
		m_fOriginZ = center[2] - radius;
		m_iCells = Math.Ceil(2 * radius / cellSize);

		BaseWorld world = GetGame().GetWorld();
		if (!world)
		{
			ARC_Log.Error("ESC", "Grid: no world");
			return false;
		}

		// 1-2. Celulas dentro do circulo e sobre terra
		for (int gz = 0; gz < m_iCells; gz++)
		{
			for (int gx = 0; gx < m_iCells; gx++)
			{
				float cx = m_fOriginX + (gx + 0.5) * cellSize;
				float cz = m_fOriginZ + (gz + 0.5) * cellSize;
				if (ARC_Util.DistXZ(Vector(cx, 0, cz), center) > radius)
					continue;
				if (!IsLandCell(world, cx, cz, cellSize))
					continue;

				ARC_Sector s = new ARC_Sector();
				s.m_iIndex = m_aSectors.Count();
				s.m_iGridX = gx;
				s.m_iGridZ = gz;
				s.m_vCenter = Vector(cx, world.GetSurfaceY(cx, cz), cz);
				m_aSectors.Insert(s);
				m_mCellToIndex.Set(gz * CELL_KEY + gx, s.m_iIndex);
			}
		}

		// 3. Vizinhos (4-vizinhanca)
		foreach (ARC_Sector sec : m_aSectors)
		{
			AddNeighbor(sec, sec.m_iGridX + 1, sec.m_iGridZ);
			AddNeighbor(sec, sec.m_iGridX - 1, sec.m_iGridZ);
			AddNeighbor(sec, sec.m_iGridX, sec.m_iGridZ + 1);
			AddNeighbor(sec, sec.m_iGridX, sec.m_iGridZ - 1);
		}

		// 4-7. Linha divisoria com garantia minima de setores por faccao
		bool ok = false;
		for (int attempt = 0; attempt < LINE_ATTEMPTS; attempt++)
		{
			bool lastTry = attempt == LINE_ATTEMPTS - 1;
			PlaceLine(cfg.area.lineOffsetMaxFrac, lastTry);
			AssignOwners();
			if (CountOwned(m_sSideA) >= MIN_OWNED && CountOwned(m_sSideB) >= MIN_OWNED)
			{
				ok = true;
				break;
			}
		}

		m_bBoundaryDirty = true;
		if (!ok)
		{
			ARC_Log.Warn("ESC", string.Format("Grid: area too small (%1 sectors, radius %2, cell %3): each faction needs %4 own sectors",
				m_aSectors.Count(), radius, cellSize, MIN_OWNED));
			DumpAscii();
			return false;
		}

		// 8. Log
		array<int> contested = {};
		GetContestedSectors(contested);
		ARC_Log.Info("ESC", string.Format("Grid built: %1 sectors (%2 %3, %4 %5, %6 contested), line %7 deg, radius %8, cell %9",
			m_aSectors.Count(), factionA, CountOwned(factionA), factionB, CountOwned(factionB), contested.Count(),
			Math.Round(m_fLineAngleDeg), radius, cellSize));
		// 9. Mapa ASCII (so com log em DEBUG)
		DumpAscii();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Clear()
	{
		m_aSectors.Clear();
		m_mCellToIndex.Clear();
		m_aBoundary.Clear();
		m_bBoundaryDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Terra se pelo menos 3 de 5 pontos (centro e +-cell/3 em x e z) estao acima do mar.
	protected bool IsLandCell(BaseWorld world, float cx, float cz, float cellSize)
	{
		if (!world.IsOcean())
			return true;
		float sea = world.GetOceanBaseHeight() + LAND_MARGIN_M;
		float d = cellSize / 3;
		int land = 0;
		if (world.GetSurfaceY(cx, cz) > sea)
			land++;
		if (world.GetSurfaceY(cx + d, cz) > sea)
			land++;
		if (world.GetSurfaceY(cx - d, cz) > sea)
			land++;
		if (world.GetSurfaceY(cx, cz + d) > sea)
			land++;
		if (world.GetSurfaceY(cx, cz - d) > sea)
			land++;
		return land >= 3;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddNeighbor(ARC_Sector sec, int gx, int gz)
	{
		if (gx < 0 || gz < 0 || gx >= m_iCells || gz >= m_iCells)
			return;
		int idx;
		if (m_mCellToIndex.Find(gz * CELL_KEY + gx, idx))
			sec.m_aNeighbors.Insert(idx);
	}

	//------------------------------------------------------------------------------------------------
	//! Passos 4-5: angulo e deslocamento aleatorios; sorteio do lado de cada faccao.
	protected void PlaceLine(float offsetMaxFrac, bool throughCenter)
	{
		float theta = Math.RandomFloat(0, Math.PI2);
		m_fLineAngleDeg = theta * Math.RAD2DEG;
		m_vLineNormal = Vector(Math.Cos(theta), 0, Math.Sin(theta));

		m_vLinePoint = m_vCenter;
		if (!throughCenter)
		{
			float off = Math.RandomFloat(0, offsetMaxFrac * m_fRadius);
			float dir = Math.RandomFloat(0, Math.PI2);
			m_vLinePoint[0] = m_vCenter[0] + Math.Cos(dir) * off;
			m_vLinePoint[2] = m_vCenter[2] + Math.Sin(dir) * off;
		}

		if (Math.RandomInt(0, 2) == 0)
		{
			m_sSideA = m_sFactionA;
			m_sSideB = m_sFactionB;
		}
		else
		{
			m_sSideA = m_sFactionB;
			m_sSideB = m_sFactionA;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Passo 6: dono pela distancia com sinal a linha.
	protected void AssignOwners()
	{
		float half = m_fCell / 2;
		foreach (ARC_Sector s : m_aSectors)
		{
			vector rel = s.m_vCenter - m_vLinePoint;
			rel[1] = 0;
			float d = vector.Dot(rel, m_vLineNormal);
			if (Math.AbsFloat(d) <= half)
				s.m_sOwner = "";
			else if (d > 0)
				s.m_sOwner = m_sSideA;
			else
				s.m_sOwner = m_sSideB;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int CountOwned(string key)
	{
		int n = 0;
		foreach (ARC_Sector s : m_aSectors)
		{
			if (s.m_sOwner == key)
				n++;
		}
		return n;
	}

	//------------------------------------------------------------------------------------------------
	//! Mapa ASCII no log em DEBUG: norte em cima. A = faccao do jogador, B = inimiga, = disputado, . sem setor.
	void DumpAscii(bool force = false)
	{
		if (force)
		{
			DumpAsciiInfo();
			return;
		}
		ARC_Log.Debug("ESC", string.Format("Grid map (%1x%2, north up): A=%3 B=%4 '='=contested '.'=none", m_iCells, m_iCells, m_sFactionA, m_sFactionB));
		for (int gz = m_iCells - 1; gz >= 0; gz--)
		{
			string line = "";
			for (int gx = 0; gx < m_iCells; gx++)
			{
				int idx;
				if (!m_mCellToIndex.Find(gz * CELL_KEY + gx, idx))
				{
					line += ".";
					continue;
				}
				string owner = m_aSectors[idx].m_sOwner;
				if (owner == "")
					line += "=";
				else if (owner == m_sFactionA)
					line += "A";
				else
					line += "B";
			}
			ARC_Log.Debug("ESC", "Grid | " + line);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Mesmo mapa em nivel INFO (F5 de debug).
	protected void DumpAsciiInfo()
	{
		ARC_Log.Info("ESC", string.Format("Grid map (%1x%2, north up, line %3 deg): A=%4 B=%5 '='=contested '.'=none",
			m_iCells, m_iCells, Math.Round(m_fLineAngleDeg), m_sFactionA, m_sFactionB));
		for (int gz = m_iCells - 1; gz >= 0; gz--)
		{
			string line = "";
			for (int gx = 0; gx < m_iCells; gx++)
			{
				int idx;
				if (!m_mCellToIndex.Find(gz * CELL_KEY + gx, idx))
					line += ".";
				else if (m_aSectors[idx].m_sOwner == "")
					line += "=";
				else if (m_aSectors[idx].m_sOwner == m_sFactionA)
					line += "A";
				else
					line += "B";
			}
			ARC_Log.Info("ESC", "Grid | " + line);
		}
	}

	//------------------------------------------------------------------------------------------------
	// FRT-01-T3 — Consultas
	//------------------------------------------------------------------------------------------------
	int GetSectorIndexAt(vector pos)
	{
		if (m_fCell <= 0)
			return -1;
		int gx = Math.Floor((pos[0] - m_fOriginX) / m_fCell);
		int gz = Math.Floor((pos[2] - m_fOriginZ) / m_fCell);
		if (gx < 0 || gz < 0 || gx >= m_iCells || gz >= m_iCells)
			return -1;
		int idx;
		if (m_mCellToIndex.Find(gz * CELL_KEY + gx, idx))
			return idx;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	ARC_Sector GetSector(int index)
	{
		if (index < 0 || index >= m_aSectors.Count())
			return null;
		return m_aSectors[index];
	}

	//------------------------------------------------------------------------------------------------
	//! FactionKey do dono, "" se disputado, "?" se fora da grade.
	string GetOwnerAt(vector pos)
	{
		int idx = GetSectorIndexAt(pos);
		if (idx < 0)
			return "?";
		return m_aSectors[idx].m_sOwner;
	}

	//------------------------------------------------------------------------------------------------
	bool IsInArea(vector pos)
	{
		return ARC_Util.DistXZ(pos, m_vCenter) <= m_fRadius;
	}

	//------------------------------------------------------------------------------------------------
	void GetOwnedSectors(string key, notnull out array<int> outIdx)
	{
		outIdx.Clear();
		foreach (ARC_Sector s : m_aSectors)
		{
			if (s.m_sOwner == key)
				outIdx.Insert(s.m_iIndex);
		}
	}

	//------------------------------------------------------------------------------------------------
	void GetContestedSectors(notnull out array<int> outIdx)
	{
		GetOwnedSectors("", outIdx);
	}

	//------------------------------------------------------------------------------------------------
	//! Fronteira = disputados + setores com algum vizinho de dono diferente.
	void GetBoundarySectors(notnull out array<int> outIdx)
	{
		if (m_bBoundaryDirty)
			RebuildBoundary();
		outIdx.Clear();
		outIdx.InsertAll(m_aBoundary);
	}

	//------------------------------------------------------------------------------------------------
	protected void RebuildBoundary()
	{
		m_aBoundary.Clear();
		foreach (ARC_Sector s : m_aSectors)
		{
			bool boundary = s.IsContested();
			if (!boundary)
			{
				foreach (int n : s.m_aNeighbors)
				{
					if (m_aSectors[n].m_sOwner != s.m_sOwner)
					{
						boundary = true;
						break;
					}
				}
			}
			if (boundary)
				m_aBoundary.Insert(s.m_iIndex);
		}
		m_bBoundaryDirty = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Menor distancia XZ de pos aos centros dos setores de fronteira (metros). Sem fronteira: um valor grande.
	float DistanceToFront(vector pos)
	{
		if (m_bBoundaryDirty)
			RebuildBoundary();
		float best = float.MAX;
		foreach (int idx : m_aBoundary)
		{
			float d = ARC_Util.DistXZ(pos, m_aSectors[idx].m_vCenter);
			if (d < best)
				best = d;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Setores que nao sao de key (inimigos ou disputados) com pelo menos 1 vizinho de key (FRT-02).
	void GetAttackTargets(string key, notnull out array<int> outIdx)
	{
		outIdx.Clear();
		foreach (ARC_Sector s : m_aSectors)
		{
			if (s.m_sOwner == key)
				continue;
			foreach (int n : s.m_aNeighbors)
			{
				if (m_aSectors[n].m_sOwner == key)
				{
					outIdx.Insert(s.m_iIndex);
					break;
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Setores de key a pelo menos 2 celulas da frente.
	void GetRearSectors(string key, notnull out array<int> outIdx)
	{
		outIdx.Clear();
		float minDist = 2 * m_fCell;
		foreach (ARC_Sector s : m_aSectors)
		{
			if (s.m_sOwner == key && DistanceToFront(s.m_vCenter) >= minDist)
				outIdx.Insert(s.m_iIndex);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Ponto no chao: centro + ate +-0,35 x celula em x e z.
	vector RandomPointInSector(int index)
	{
		ARC_Sector s = GetSector(index);
		if (!s)
			return vector.Zero;
		float r = RANDOM_POINT_FRAC * m_fCell;
		float x = s.m_vCenter[0] + Math.RandomFloat(-r, r);
		float z = s.m_vCenter[2] + Math.RandomFloat(-r, r);
		BaseWorld world = GetGame().GetWorld();
		float y = s.m_vCenter[1];
		if (world)
			y = world.GetSurfaceY(x, z);
		return Vector(x, y, z);
	}

	//------------------------------------------------------------------------------------------------
	//! Gancho da Fase 4 (FRT): muda o dono. Sem uso na Fase 1.
	void SetOwner(int index, string key)
	{
		ARC_Sector s = GetSector(index);
		if (!s)
			return;
		s.m_sOwner = key;
		m_bBoundaryDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	vector GetCenter() { return m_vCenter; }
	float GetRadius() { return m_fRadius; }
	float GetCellSize() { return m_fCell; }
	float GetLineAngleDeg() { return m_fLineAngleDeg; }
	int Count() { return m_aSectors.Count(); }
	bool IsBuilt() { return !m_aSectors.IsEmpty(); }
}
