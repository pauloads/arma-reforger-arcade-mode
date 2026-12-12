//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_LandingZoneFinder.c
// Requisitos: AER-04-T3, AER-04-T5 (fase-2/E4), D-47 (nada de TraceMove por quadro)
// Busca do lugar de pouso em duas fases, com orcamento por passo (o modulo chama Step a cada 0,2 s):
// 1. espiral a partir da posicao, passo de 15 m ate o raio; inclinacao por 4 GetSurfaceY nos cantos de um
//    quadrado de 6 m; agua pelo nivel do oceano; aprovados ordenados por distancia (sem tracado);
// 2. so os 3 melhores: QueryEntitiesBySphere (raio do rotor + 2 m) sem obstaculo, mais 1 tracado vertical.
// Tambem mede a inclinacao sob a aeronave durante o pouso assistido (4 tracados, AER-04-T3).
//------------------------------------------------------------------------------------------------
class ARC_LandingZoneFinder
{
	protected ref array<vector> m_aCandidates = {};
	protected ref array<float> m_aDist = {};
	protected int m_iPhase;          // 0 parado, 1 gerando, 2 confirmando, 3 pronto, 4 falhou
	protected int m_iRing;
	protected int m_iRingStep;
	protected int m_iChecked;
	protected vector m_vOrigin;
	protected float m_fRadius;
	protected float m_fClearRadius;
	protected IEntity m_Vehicle;
	protected vector m_vResult;
	protected int m_iStartMs;
	protected bool m_bBlocked;
	protected ref TraceParam m_Tp;

	protected static const float STEP_M = 15;
	protected static const float HALF_SQUARE = 3;
	protected static const int CONFIRM_BEST = 3;

	//------------------------------------------------------------------------------------------------
	void Start(vector origin, float radius, IEntity vehicle, float rotorRadius)
	{
		m_aCandidates.Clear();
		m_aDist.Clear();
		m_vOrigin = origin;
		m_fRadius = radius;
		m_Vehicle = vehicle;
		m_fClearRadius = rotorRadius + 2;
		m_iRing = 0;
		m_iRingStep = 0;
		m_iChecked = 0;
		m_iPhase = 1;
		m_iStartMs = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	void Cancel() { m_iPhase = 0; }
	bool IsRunning() { return m_iPhase == 1 || m_iPhase == 2; }
	bool IsDone() { return m_iPhase == 3; }
	bool IsFailed() { return m_iPhase == 4; }
	vector GetResult() { return m_vResult; }
	int GetElapsedMs() { return System.GetTickCount() - m_iStartMs; }

	//------------------------------------------------------------------------------------------------
	//! Um passo com orcamento de 'budget' consultas.
	void Step(int budget, float maxSlopeDeg)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
		{
			m_iPhase = 4;
			return;
		}
		if (m_iPhase == 1)
			StepGenerate(world, budget, maxSlopeDeg);
		else if (m_iPhase == 2)
			StepConfirm(world, budget);
	}

	//------------------------------------------------------------------------------------------------
	protected void StepGenerate(BaseWorld world, int budget, float maxSlopeDeg)
	{
		// cada candidato custa 4 GetSurfaceY (baratos, P11); o orcamento conta candidatos * 4
		int done = 0;
		while (done < budget * 4)
		{
			float ringR = m_iRing * STEP_M;
			if (ringR > m_fRadius)
			{
				SortCandidates();
				m_iPhase = 2;
				m_iChecked = 0;
				return;
			}
			int count = 1;
			if (m_iRing > 0)
				count = Math.Max(6, Math.Round(2 * Math.PI * ringR / STEP_M));
			float a = 2 * Math.PI * m_iRingStep / count;
			vector p = m_vOrigin + Vector(Math.Sin(a) * ringR, 0, Math.Cos(a) * ringR);
			float slope;
			if (SlopeAt(world, p, slope) && slope <= maxSlopeDeg && !IsWater(world, p))
			{
				p[1] = world.GetSurfaceY(p[0], p[2]);
				m_aCandidates.Insert(p);
				m_aDist.Insert(ringR);
			}
			done += 4;
			m_iRingStep++;
			if (m_iRingStep >= count)
			{
				m_iRingStep = 0;
				m_iRing++;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Os candidatos ja saem em ordem crescente de anel; a ordem dentro do anel nao importa.
	protected void SortCandidates()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void StepConfirm(BaseWorld world, int budget)
	{
		int used = 0;
		while (used < budget)
		{
			if (m_iChecked >= m_aCandidates.Count() || m_iChecked >= CONFIRM_BEST)
			{
				m_iPhase = 4;
				return;
			}
			vector p = m_aCandidates[m_iChecked];
			m_iChecked++;
			used += 2;
			m_bBlocked = false;
			world.QueryEntitiesBySphere(p + Vector(0, 1, 0), m_fClearRadius, OnQueryEntity, null, EQueryEntitiesFlags.STATIC | EQueryEntitiesFlags.DYNAMIC);
			if (m_bBlocked)
				continue;
			// confirma o chao com um tracado vertical (pode haver um telhado sem fisica de terreno)
			float groundY;
			if (!TraceDown(world, p, groundY) || Math.AbsFloat(groundY - p[1]) > 1.5)
				continue;
			p[1] = groundY;
			m_vResult = p;
			m_iPhase = 3;
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! true = continuar a consulta.
	protected bool OnQueryEntity(IEntity e)
	{
		if (!e || GenericTerrainEntity.Cast(e))
			return true;
		IEntity root = e.GetRootParent();
		if (root == m_Vehicle || e == m_Vehicle)
			return true;
		if (!e.GetPhysics())
			return true;
		m_bBlocked = true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool TraceDown(BaseWorld world, vector p, out float groundY)
	{
		if (!m_Tp)
			m_Tp = new TraceParam();
		m_Tp.Start = p + Vector(0, 40, 0);
		m_Tp.End = p + Vector(0, -10, 0);
		m_Tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
		m_Tp.Exclude = m_Vehicle;
		m_Tp.TraceEnt = null;
		float f = world.TraceMove(m_Tp, null);
		if (f >= 1)
			return false;
		groundY = m_Tp.Start[1] + (m_Tp.End[1] - m_Tp.Start[1]) * f;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Inclinacao (graus) pelos 4 cantos de um quadrado de 6 m no terreno.
	static bool SlopeAt(BaseWorld world, vector p, out float slopeDeg)
	{
		float h1 = world.GetSurfaceY(p[0] - HALF_SQUARE, p[2] - HALF_SQUARE);
		float h2 = world.GetSurfaceY(p[0] + HALF_SQUARE, p[2] - HALF_SQUARE);
		float h3 = world.GetSurfaceY(p[0] - HALF_SQUARE, p[2] + HALF_SQUARE);
		float h4 = world.GetSurfaceY(p[0] + HALF_SQUARE, p[2] + HALF_SQUARE);
		slopeDeg = SlopeFromCorners(h1, h2, h3, h4);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Angulo da normal do plano medio pelos 4 cantos (lado 2 * HALF_SQUARE).
	static float SlopeFromCorners(float h1, float h2, float h3, float h4)
	{
		float side = 2 * HALF_SQUARE;
		float gx = ((h2 + h4) - (h1 + h3)) * 0.5 / side;
		float gz = ((h3 + h4) - (h1 + h2)) * 0.5 / side;
		return Math.Atan2(Math.Sqrt(gx * gx + gz * gz), 1) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsWater(BaseWorld world, vector p)
	{
		return !ARC_Util.IsLand(p);
	}

	//------------------------------------------------------------------------------------------------
	//! AER-04-T3: inclinacao do chao sob a aeronave por 4 tracados verticais (com objetos, nao so terreno).
	//! Devolve false se algum tracado nao achou chao.
	bool SlopeUnder(IEntity vehicle, vector pos, out float slopeDeg, out bool water)
	{
		BaseWorld world = GetGame().GetWorld();
		slopeDeg = 0;
		water = false;
		if (!world)
			return false;
		m_Vehicle = vehicle;
		array<float> hs = {};
		for (int i = 0; i < 4; i++)
		{
			float sx = -1;
			if (i == 1 || i == 3)
				sx = 1;
			float sz = -1;
			if (i >= 2)
				sz = 1;
			vector p = Vector(pos[0] + sx * HALF_SQUARE, world.GetSurfaceY(pos[0] + sx * HALF_SQUARE, pos[2] + sz * HALF_SQUARE), pos[2] + sz * HALF_SQUARE);
			float y;
			if (!TraceDownFrom(world, Vector(p[0], pos[1], p[2]), y))
				return false;
			hs.Insert(y);
		}
		slopeDeg = SlopeFromCorners(hs[0], hs[1], hs[2], hs[3]);
		water = IsWater(world, pos);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool TraceDownFrom(BaseWorld world, vector from, out float groundY)
	{
		if (!m_Tp)
			m_Tp = new TraceParam();
		m_Tp.Start = from;
		m_Tp.End = from + Vector(0, -80, 0);
		m_Tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
		m_Tp.Exclude = m_Vehicle;
		m_Tp.TraceEnt = null;
		float f = world.TraceMove(m_Tp, null);
		if (f >= 1)
			return false;
		groundY = m_Tp.Start[1] + (m_Tp.End[1] - m_Tp.Start[1]) * f;
		return true;
	}
}
