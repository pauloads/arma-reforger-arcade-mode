//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Visibility.c
// Requisitos: ESC-02-T1 (RNF-02)
// "O jogador pode estar vendo este ponto?" Resposta conservadora: na duvida, visivel.
// Tracado excluindo o jogador e o veiculo dele: padrao de CLD_RIS.c:1075-1099 (apendice A, 13.2).
//------------------------------------------------------------------------------------------------
class ARC_Visibility
{
	protected int m_iTracesThisTick;
	protected int m_iTracesLastTick;
	protected ref array<IEntity> m_aExclude = {};

	protected static const float FOV_COS = 0.2588;      // cos(75 graus)
	protected static const float SCREEN_MARGIN = 0.1;
	protected static const float CLEAR_FRACTION = 0.99;
	protected static const float LOW_H = 0.3;
	protected static const float HIGH_H = 1.8;
	protected static const float TALL_H = 3.0;

	//------------------------------------------------------------------------------------------------
	//! O diretor chama no inicio de cada tick: zera o orcamento de tracados e remonta a lista de exclusao.
	void ResetBudget()
	{
		m_iTracesLastTick = m_iTracesThisTick;
		m_iTracesThisTick = 0;
		m_aExclude.Clear();
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player)
		{
			m_aExclude.Insert(player);
			IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(player);
			if (vehicle)
				m_aExclude.Insert(vehicle);
		}
	}

	//------------------------------------------------------------------------------------------------
	int GetTracesLastTick() { return m_iTracesLastTick; }
	int GetTracesThisTick() { return m_iTracesThisTick; }

	//------------------------------------------------------------------------------------------------
	//! true se nenhum ponto de teste esta visivel. 'radius' = raio do grupo; 'tall' = inclui ponto a 3 m (veiculos).
	bool IsHidden(vector ground, float radius, bool tall)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return false;
		vector cam[4];
		world.GetCurrentCamera(cam);

		WorkspaceWidget ws = GetGame().GetWorkspace();
		float w = 0;
		float h = 0;
		if (ws)
		{
			w = ws.DPIUnscale(ws.GetWidth());
			h = ws.DPIUnscale(ws.GetHeight());
		}

		int traceBudget = ARC_Runtime.Get().GetConfig().performance.maxTracesPerTick;
		array<vector> offsets = {vector.Zero, Vector(0, 0, radius), Vector(0, 0, -radius), Vector(radius, 0, 0), Vector(-radius, 0, 0)};
		array<float> heights = {LOW_H, HIGH_H};
		if (tall)
			heights.Insert(TALL_H);

		foreach (vector off : offsets)
		{
			float x = ground[0] + off[0];
			float z = ground[2] + off[2];
			float y = world.GetSurfaceY(x, z);
			foreach (float hh : heights)
			{
				vector t = Vector(x, y + hh, z);
				if (!InView(t, cam[3], cam[2], ws, world, w, h))
					continue;
				if (m_iTracesThisTick >= traceBudget)
					return false;   // sem orcamento: tratar como visivel
				m_iTracesThisTick++;
				if (LineClear(world, cam[3], t))
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Cone de 75 graus em volta da frente da camera, ou projecao dentro da tela com 10% de margem.
	protected bool InView(vector t, vector camPos, vector camFwd, WorkspaceWidget ws, BaseWorld world, float w, float h)
	{
		vector dir = t - camPos;
		float len = dir.Length();
		if (len < 0.01)
			return true;
		if (vector.Dot(dir / len, camFwd) >= FOV_COS)
			return true;
		if (!ws || w <= 0 || h <= 0)
			return false;
		vector s = ws.ProjWorldToScreen(t, world);
		if (s[2] <= 0)
			return false;
		return s[0] >= -SCREEN_MARGIN * w && s[0] <= (1 + SCREEN_MARGIN) * w && s[1] >= -SCREEN_MARGIN * h && s[1] <= (1 + SCREEN_MARGIN) * h;
	}

	//------------------------------------------------------------------------------------------------
	protected bool LineClear(BaseWorld world, vector from, vector to)
	{
		TraceParam trace = new TraceParam();
		trace.Start = from;
		trace.End = to;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.ExcludeArray = m_aExclude;
		float fraction = world.TraceMove(trace, null);
		return fraction >= CLEAR_FRACTION;
	}
}
