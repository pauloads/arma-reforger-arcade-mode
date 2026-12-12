//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_HeliTelemetry.c
// Requisitos: AER-T4 (fase-2/E1)
// Leitura do estado da aeronave, uma vez por quadro. Os angulos saem dos eixos da matriz do mundo (nao de
// angulos de Euler), o que evita depender da ordem e dos sinais da convencao do motor (desvio 5 da E0):
// - rumo: 0 = norte (+Z), cresce para leste (+X), em graus;
// - inclinacao: positiva com o nariz para cima;
// - rolagem: positiva com a asa direita para baixo;
// - taxa de curva: derivada do rumo (graus/s), positiva para a direita. O sinal do pedal sai dela (Mi-8).
//------------------------------------------------------------------------------------------------
class ARC_HeliTelemetry
{
	vector m_vPos;
	vector m_vRight;
	vector m_vUp;
	vector m_vFwd;
	vector m_vFwdFlat;        // frente no plano horizontal, normalizada
	vector m_vRightFlat;
	float m_fYaw;
	float m_fPitch;
	float m_fRoll;
	vector m_vVel;
	vector m_vAngVel;
	float m_fFwdSpeed;
	float m_fLatSpeed;
	float m_fHorizSpeed;
	float m_fVSpeed;
	float m_fYawRate;
	float m_fPitchRate;
	float m_fRollRate;
	float m_fAgl;
	float m_fAsl;
	bool m_bEngineOn;
	float m_fRotorRpm;
	bool m_bRotorOk = true;
	bool m_bValid;
	protected bool m_bHavePrev;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_bHavePrev = false;
		m_bValid = false;
	}

	//------------------------------------------------------------------------------------------------
	void Update(IEntity vehicle, VehicleHelicopterSimulation sim, float dt)
	{
		m_bValid = false;
		if (!vehicle)
			return;
		vector m[4];
		vehicle.GetWorldTransform(m);
		m_vRight = m[0];
		m_vUp = m[1];
		m_vFwd = m[2];
		m_vPos = m[3];
		m_vFwdFlat = ARC_FlightMath.Flat(m_vFwd);
		m_vRightFlat = Vector(m_vFwdFlat[2], 0, -m_vFwdFlat[0]);

		float yaw = ARC_FlightMath.Heading(m_vFwdFlat);
		float pitch = Math.Asin(Math.Clamp(m_vFwd[1], -1, 1)) * Math.RAD2DEG;
		float roll = -Math.Asin(Math.Clamp(m_vRight[1], -1, 1)) * Math.RAD2DEG;
		if (m_bHavePrev && dt > 0.0001)
		{
			m_fYawRate = ARC_FlightMath.Wrap180(yaw - m_fYaw) / dt;
			m_fPitchRate = (pitch - m_fPitch) / dt;
			m_fRollRate = (roll - m_fRoll) / dt;
		}
		else
		{
			m_fYawRate = 0;
			m_fPitchRate = 0;
			m_fRollRate = 0;
		}
		m_fYaw = yaw;
		m_fPitch = pitch;
		m_fRoll = roll;
		m_bHavePrev = true;

		Physics phys = vehicle.GetPhysics();
		if (phys)
		{
			m_vVel = phys.GetVelocity();
			m_vAngVel = phys.GetAngularVelocity();
		}
		else
		{
			m_vVel = vector.Zero;
			m_vAngVel = vector.Zero;
		}
		m_fFwdSpeed = vector.Dot(m_vVel, m_vFwdFlat);
		m_fLatSpeed = vector.Dot(m_vVel, m_vRightFlat);
		m_fHorizSpeed = Vector(m_vVel[0], 0, m_vVel[2]).Length();
		m_fVSpeed = m_vVel[1];
		m_fAsl = m_vPos[1];
		m_fAgl = m_vPos[1];
		m_bEngineOn = false;
		m_fRotorRpm = 0;
		m_bRotorOk = true;
		if (sim)
		{
			m_fAgl = sim.GetAltitudeAGL();
			m_bEngineOn = sim.EngineIsOn();
			if (sim.RotorCount() > 0)
			{
				m_fRotorRpm = sim.RotorGetRPM(0);
				m_bRotorOk = sim.RotorGetState(0) != RotorState.DESTROYED;
			}
			for (int i = 1; i < sim.RotorCount(); i++)
			{
				if (sim.RotorGetState(i) == RotorState.DESTROYED)
					m_bRotorOk = false;
			}
		}
		m_bValid = true;
	}
}

//------------------------------------------------------------------------------------------------
//! Funcoes de vetor e angulo do voo (estaticas).
class ARC_FlightMath
{
	//------------------------------------------------------------------------------------------------
	static vector Flat(vector v)
	{
		v[1] = 0;
		float len = v.Length();
		if (len < 0.001)
			return vector.Forward;
		return v / len;
	}

	//------------------------------------------------------------------------------------------------
	//! Rumo em graus de um vetor horizontal: 0 = +Z, 90 = +X.
	static float Heading(vector flat)
	{
		return Math.Atan2(flat[0], flat[2]) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! Vetor horizontal unitario de um rumo em graus.
	static vector HeadingDir(float yawDeg)
	{
		float r = yawDeg * Math.DEG2RAD;
		return Vector(Math.Sin(r), 0, Math.Cos(r));
	}

	//------------------------------------------------------------------------------------------------
	static float Wrap180(float a)
	{
		while (a > 180)
			a -= 360;
		while (a < -180)
			a += 360;
		return a;
	}

	//------------------------------------------------------------------------------------------------
	static vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! Limita o comprimento horizontal de v.
	static vector ClampLen(vector v, float maxLen)
	{
		float len = v.Length();
		if (len > maxLen && len > 0.0001)
			return v * (maxLen / len);
		return v;
	}

	//------------------------------------------------------------------------------------------------
	static float Sign(float v)
	{
		if (v < 0)
			return -1;
		return 1;
	}
}
