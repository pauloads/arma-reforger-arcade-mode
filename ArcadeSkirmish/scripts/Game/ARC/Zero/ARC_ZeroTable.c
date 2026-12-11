//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_ZeroTable.c
// Requisitos: INF-07-T2 (D-57)
// Tabela aprendida de uma mira: distancia lida (SetSightsRange) por indice. Nao ha API para
// contar degraus nem ler a tabela, entao o ZER aprende degrau a degrau e guarda em cache.
//------------------------------------------------------------------------------------------------
class ARC_ZeroTable
{
	ref array<float> m_aRange = {};   // distancia lida por indice; -1 = ainda nao lido
	int m_iCeiling = -1;              // primeiro indice que repetiu a distancia do anterior (teto)
	bool m_bNoZero;                   // GetCurrentSightsRange devolveu zero: mira sem degraus
	bool m_bWarned;                   // aviso do limite de passos ja dado para esta chave

	//------------------------------------------------------------------------------------------------
	//! Distancia lida do indice, ou -1 se ainda nao lido.
	float GetRange(int index)
	{
		if (index < 0 || index >= m_aRange.Count())
			return -1;
		return m_aRange[index];
	}

	//------------------------------------------------------------------------------------------------
	void SetRange(int index, float range)
	{
		if (index < 0)
			return;
		while (m_aRange.Count() <= index)
		{
			m_aRange.Insert(-1);
		}
		m_aRange[index] = range;
	}

	//------------------------------------------------------------------------------------------------
	//! Maior indice ja lido, ou -1.
	int HighestRead()
	{
		for (int i = m_aRange.Count() - 1; i >= 0; i--)
		{
			if (m_aRange[i] >= 0)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! A tabela ja basta para escolher: teto conhecido ou algum indice lido com distancia >= alvo.
	bool Covers(float target)
	{
		if (m_iCeiling >= 0)
			return true;
		foreach (float r : m_aRange)
		{
			if (r >= 0 && r >= target)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Indice lido cuja distancia esta mais perto do alvo (-1 se nada lido).
	int Nearest(float target)
	{
		int best = -1;
		float bestDiff = 0;
		foreach (int i, float r : m_aRange)
		{
			if (r < 0)
				continue;
			float diff = Math.AbsFloat(r - target);
			if (best < 0 || diff < bestDiff)
			{
				best = i;
				bestDiff = diff;
			}
		}
		return best;
	}
}
