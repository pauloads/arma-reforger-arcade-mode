//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Pid.c
// Requisitos: AER-T5 (fase-2/E1)
// PID com derivada na medida (sem chute na troca de alvo), integral limitada e saida limitada.
//------------------------------------------------------------------------------------------------
class ARC_Pid
{
	float m_fKp;
	float m_fKi;
	float m_fKd;
	float m_fIMax;
	float m_fOutMax;
	protected float m_fI;
	protected float m_fLastMeas;
	protected bool m_bFirst = true;

	//------------------------------------------------------------------------------------------------
	void ARC_Pid(float outMax = 1)
	{
		m_fOutMax = outMax;
	}

	//------------------------------------------------------------------------------------------------
	//! Copia os ganhos do config (chamado a cada quadro: o config pode mudar com a sessao aberta).
	void SetGains(ARC_CfgPid g, float outMax)
	{
		m_fKp = g.Kp;
		m_fKi = g.Ki;
		m_fKd = g.Kd;
		m_fIMax = g.iMax;
		m_fOutMax = outMax;
	}

	//------------------------------------------------------------------------------------------------
	float Step(float target, float meas, float dt)
	{
		float err = target - meas;
		float d = 0;
		if (!m_bFirst && dt > 0.0001)
			d = -(meas - m_fLastMeas) / dt;
		m_bFirst = false;
		m_fLastMeas = meas;
		if (dt > 0)
			m_fI = Math.Clamp(m_fI + err * m_fKi * dt, -m_fIMax, m_fIMax);
		return Math.Clamp(m_fKp * err + m_fI + m_fKd * d, -m_fOutMax, m_fOutMax);
	}

	//------------------------------------------------------------------------------------------------
	//! Como Step, mas o erro ja vem calculado (rumo, com volta em 360 graus). Sem termo derivado.
	float StepError(float err, float dt)
	{
		m_bFirst = true;
		if (dt > 0)
			m_fI = Math.Clamp(m_fI + err * m_fKi * dt, -m_fIMax, m_fIMax);
		return Math.Clamp(m_fKp * err + m_fI, -m_fOutMax, m_fOutMax);
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_fI = 0;
		m_bFirst = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Pre-carrega a integral (troca de atuador sem tranco).
	void SetIntegral(float i)
	{
		m_fI = Math.Clamp(i, -m_fIMax, m_fIMax);
	}

	//------------------------------------------------------------------------------------------------
	float GetIntegral() { return m_fI; }
}
