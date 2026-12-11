//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_AimPoint.c
// Requisitos: INF-03-T1
// Ponto e entidade no centro da mira, ate maxRange. Tracado excluindo o jogador e o veiculo dele:
// copia do padrao de CLD_RIS.c:1075-1099 (apendice A, 13.2).
//------------------------------------------------------------------------------------------------
class ARC_AimResult
{
	bool m_bHit;            // o tracado acertou algo dentro do alcance
	vector m_vPos;          // ponto do alvo (no chao quando nao acertou)
	IEntity m_HitEntity;    // entidade raiz acertada (ou null)
	IEntity m_Vehicle;      // veiculo acertado (raiz com SCR_BaseCompartmentManagerComponent) ou null
	float m_fDistance;      // distancia da camera ao ponto
}

//------------------------------------------------------------------------------------------------
class ARC_AimPoint
{
	protected static ref TraceParam s_Tp;                 // INF-07-T3: reaproveitados por ComputeInto
	protected static ref array<IEntity> s_aExclude;
	protected static int s_iDefaultMask;                  // LayerMask de um TraceParam novo

	//------------------------------------------------------------------------------------------------
	static ARC_AimResult Compute(float maxRange)
	{
		ARC_AimResult r = new ARC_AimResult();
		ComputeInto(r, maxRange);
		return r;
	}

	//------------------------------------------------------------------------------------------------
	//! INF-07-T3: mesmo algoritmo do Compute, sem alocar (TraceParam e array estaticos).
	//! layerMask >= 0 grava tp.LayerMask; -1 mantem o padrao. Devolve res.m_bHit.
	static bool ComputeInto(ARC_AimResult res, float maxRange, int layerMask = -1)
	{
		res.m_bHit = false;
		res.m_vPos = vector.Zero;
		res.m_HitEntity = null;
		res.m_Vehicle = null;
		res.m_fDistance = 0;
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return false;
		vector cam[4];
		world.GetCurrentCamera(cam);
		vector start = cam[3];
		vector end = cam[3] + cam[2] * maxRange;

		if (!s_aExclude)
			s_aExclude = {};
		s_aExclude.Clear();
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player)
		{
			s_aExclude.Insert(player);
			IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(player);
			if (vehicle)
				s_aExclude.Insert(vehicle);
		}

		if (!s_Tp)
		{
			s_Tp = new TraceParam();
			s_iDefaultMask = s_Tp.LayerMask;
		}
		s_Tp.Start = start;
		s_Tp.End = end;
		s_Tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
		s_Tp.ExcludeArray = s_aExclude;
		s_Tp.TraceEnt = null;
		if (layerMask >= 0)
			s_Tp.LayerMask = layerMask;
		else
			s_Tp.LayerMask = s_iDefaultMask;
		float f = world.TraceMove(s_Tp, null);
		if (f < 1)
		{
			res.m_bHit = true;
			res.m_vPos = start + (end - start) * f;
			IEntity root = s_Tp.TraceEnt;
			while (root && root.GetParent())
			{
				root = root.GetParent();
			}
			res.m_HitEntity = root;
			if (root && root.FindComponent(SCR_BaseCompartmentManagerComponent))
				res.m_Vehicle = root;
		}
		else
		{
			res.m_bHit = false;
			res.m_vPos = ARC_Util.SnapToGround(end);
		}
		res.m_fDistance = vector.Distance(start, res.m_vPos);
		return res.m_bHit;
	}
}
