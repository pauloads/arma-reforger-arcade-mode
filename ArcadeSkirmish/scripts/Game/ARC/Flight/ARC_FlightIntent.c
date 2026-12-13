//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FlightIntent.c
// Requisitos: AER-01-T1 (fase-2/E2), D-46
// O que o jogador quer, lido uma vez por quadro. Movimento so das acoes proprias ARC_Aer* (teclado; as acoes
// vanilla do helicoptero somam o mouse, QT-05). A mira virtual fica no mundo: o mouse a move, a aeronave nao.
//------------------------------------------------------------------------------------------------
class ARC_FlightIntent
{
	float m_fFwdIn;           // -1..1 (W - S)
	float m_fLatIn;           // -1..1 (D - A); no voo pela camera, A/D giram a mira (D-72)
	float m_fStrafeIn;        // -1..1 (E - Q): deslize lateral no voo pela camera (D-72)
	bool m_bAttack;           // modo ataque ligado (clique no botao do meio ou laterais alterna): o nariz segue a mira (D-72)
	float m_fClimbIn;         // -1..1 (Shift - Ctrl)
	float m_fPlayerCyclic;    // maior |valor| das acoes vanilla de ciclico (E4: o jogador mexe no manche?)
	float m_fMouseMove;       // |movimento bruto do mouse| (ARC_AerMouseX/Y): nao inclui o que o mod escreve
	float m_fLogMouseX;       // soma do movimento usado na mira desde o ultimo log Tune (calibracao)
	float m_fLogMouseY;
	bool m_bLogLockedCam;     // ultimo 'lockedCamera' lido (log Tune: qual ramo da mira rodou)
	bool m_bFreeLook;
	bool m_bFrozen;           // menu ou roda aberta: sem comandos de movimento, direcao parada
	float m_fAimYaw;          // graus, mundo
	float m_fAimPitch;        // graus, mundo (+ cima)
	float m_fFrozenYaw;       // olhar livre: direcao guardada
	float m_fFrozenPitch;
	protected bool m_bWasFreeLook;
	protected bool m_bAimInit;
	protected float m_fScaleX = 0.1;   // graus por unidade de mouse (aprendida como ARC_TurretAim.Learn)
	protected float m_fScaleY = 0.1;
	protected vector m_vLastLook;
	protected bool m_bHaveLastLook;

	protected static const float AIM_PITCH_LIMIT = 60;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_bAimInit = false;
		m_bWasFreeLook = false;
		m_bHaveLastLook = false;
		m_fFwdIn = 0;
		m_fLatIn = 0;
		m_fStrafeIn = 0;
		m_bAttack = false;
		m_fClimbIn = 0;
		m_fPlayerCyclic = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Mira inicial = para onde a camera olha agora (sem tranco ao assumir).
	void InitAimFromCamera()
	{
		vector cam[4];
		GetGame().GetWorld().GetCurrentCamera(cam);
		vector ang = cam[2].VectorToAngles();
		m_fAimYaw = ARC_FlightMath.Heading(ARC_FlightMath.Flat(cam[2]));
		m_fAimPitch = Math.Clamp(ARC_FlightMath.Wrap180(ang[1]), -AIM_PITCH_LIMIT, AIM_PITCH_LIMIT);
		m_fFrozenYaw = m_fAimYaw;
		m_fFrozenPitch = m_fAimPitch;
		m_bAimInit = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Le as acoes. 'lockedCamera' = a camera esta presa pela sessao (a mira anda pelo mouse).
	//! 'heliYaw' = rumo atual do nariz (as teclas A/D giram a mira ate keyTurnLeadDeg a frente dele).
	void Read(InputManager im, IEntity player, bool frozen, bool lockedCamera, ARC_CfgFlight cfg, float heliYaw, float dt)
	{
		m_bFrozen = frozen;
		if (!m_bAimInit)
			InitAimFromCamera();
		if (frozen)
		{
			m_fPlayerCyclic = 0;
			m_fMouseMove = 0;
			m_fFwdIn = 0;
			m_fLatIn = 0;
			m_fStrafeIn = 0;
			m_fClimbIn = 0;
			m_bHaveLastLook = false;
			return;
		}
		m_fFwdIn = Math.Clamp(im.GetActionValue("ARC_AerFwd") - im.GetActionValue("ARC_AerBack"), -1, 1);
		m_fLatIn = Math.Clamp(im.GetActionValue("ARC_AerRight") - im.GetActionValue("ARC_AerLeft"), -1, 1);
		m_fClimbIn = Math.Clamp(im.GetActionValue("ARC_AerUp") - im.GetActionValue("ARC_AerDown"), -1, 1);
		m_fStrafeIn = Math.Clamp(im.GetActionValue("ARC_AerStrafeRight") - im.GetActionValue("ARC_AerStrafeLeft"), -1, 1);
		// usuario, 12/12: segurar o botao do meio cansa; um clique liga, outro desliga
		if (!lockedCamera)
			m_bAttack = false;
		else if (im.GetActionTriggered("ARC_AerAttack"))
			m_bAttack = !m_bAttack;
		// com a camera vanilla (mira = camera), A/D nao giram a mira: continuam deslizando
		if (!lockedCamera)
			m_fStrafeIn = Math.Clamp(m_fStrafeIn + m_fLatIn, -1, 1);
		m_fPlayerCyclic = 0;
		m_fMouseMove = Math.AbsFloat(im.GetActionValue("ARC_AerMouseX")) + Math.AbsFloat(im.GetActionValue("ARC_AerMouseY"));
		foreach (string a : ARC_StickActuator.HeliActions())
		{
			if (a.Contains("Cyclic"))
				m_fPlayerCyclic = Math.Max(m_fPlayerCyclic, Math.AbsFloat(im.GetActionValue(a)));
		}

		CharacterControllerComponent charCtrl;
		ChimeraCharacter ch = ChimeraCharacter.Cast(player);
		if (ch)
			charCtrl = ch.GetCharacterController();
		// IsFreeLookEnabled() fica true o tempo todo no assento do piloto (teste de 12/12, 20:35: free=1 no voo
		// inteiro, a mira congelada). O olhar livre do mod e so a tecla Alt (acao vanilla "Freelook", segurar).
		m_bFreeLook = im.GetActionValue("Freelook") > 0.5;
		if (m_bFreeLook != m_bWasFreeLook)
			m_bHaveLastLook = false;   // a primeira amostra depois da troca compararia cabeca solta com presa

		float dx = Math.Max(im.GetActionValue("CharacterAimRight"), im.GetActionValue("FreelookRight"))
			- Math.Max(im.GetActionValue("CharacterAimLeft"), im.GetActionValue("FreelookLeft"));
		float dy = Math.Max(im.GetActionValue("CharacterAimUp"), im.GetActionValue("FreelookUp"))
			- Math.Max(im.GetActionValue("CharacterAimDown"), im.GetActionValue("FreelookDown"));

		// no assento do piloto as acoes de mira do personagem nao chegam (teste de 12/12: a mira ficava parada).
		// Sem elas, a mira usa o movimento bruto (ARC_AerMouseX/Y, mesma entrada mouse:x_rel/y_rel).
		if (Math.AbsFloat(dx) < 0.0001 && Math.AbsFloat(dy) < 0.0001)
		{
			dx = im.GetActionValue("ARC_AerMouseX");
			dy = -im.GetActionValue("ARC_AerMouseY");   // y_rel+ = mouse para baixo (CharacterAimDown)
		}
		m_bLogLockedCam = lockedCamera;
		m_fLogMouseX += dx;
		m_fLogMouseY += dy;

		if (m_bFreeLook)
		{
			// olhar livre: a direcao desejada fica guardada; a camera solta ensina a escala do mouse
			if (!m_bWasFreeLook)
			{
				m_fFrozenYaw = m_fAimYaw;
				m_fFrozenPitch = m_fAimPitch;
			}
			Learn(player, dx, dy);
		}
		else
		{
			bool restored = m_bWasFreeLook && lockedCamera;   // com a camera vanilla, a mira e a propria camera
			if (restored)
			{
				m_fAimYaw = m_fFrozenYaw;
				m_fAimPitch = m_fFrozenPitch;
			}
			m_bHaveLastLook = false;
			if (lockedCamera || restored)
			{
				m_fAimYaw = ARC_FlightMath.Wrap180(m_fAimYaw + dx * m_fScaleX * cfg.aimSensitivity);
				m_fAimPitch = Math.Clamp(m_fAimPitch + dy * m_fScaleY * cfg.aimSensitivity, -AIM_PITCH_LIMIT, AIM_PITCH_LIMIT);
				// A/D giram a mira (usuario, 12/12: curva pelas teclas, D-72); a mira fica no maximo keyTurnLeadDeg
				// a frente do nariz, para a curva parar logo ao soltar a tecla
				if (lockedCamera && Math.AbsFloat(m_fLatIn) > 0.1)
				{
					// so o passo da tecla e limitado: a mira posta longe pelo mouse nao salta para perto do nariz
					float lead0 = ARC_FlightMath.Wrap180(m_fAimYaw - heliYaw);
					float lead = lead0 + m_fLatIn * cfg.keyTurnRateDegS * dt;
					float limit = Math.Max(cfg.keyTurnLeadDeg, Math.AbsFloat(lead0));
					lead = Math.Clamp(lead, -limit, limit);
					m_fAimYaw = ARC_FlightMath.Wrap180(heliYaw + lead);
				}
			}
			else
			{
				// camera vanilla (plano B da P7): a mira e a propria camera
				vector cam[4];
				GetGame().GetWorld().GetCurrentCamera(cam);
				m_fAimYaw = ARC_FlightMath.Heading(ARC_FlightMath.Flat(cam[2]));
				m_fAimPitch = Math.Clamp(ARC_FlightMath.Wrap180(cam[2].VectorToAngles()[1]), -AIM_PITCH_LIMIT, AIM_PITCH_LIMIT);
			}
		}
		m_bWasFreeLook = m_bFreeLook;
	}

	//------------------------------------------------------------------------------------------------
	//! Escala graus/unidade a partir do olhar livre (mesma tecnica de ARC_TurretAim.Learn).
	protected void Learn(IEntity player, float dx, float dy)
	{
		CharacterHeadAimingComponent head = CharacterHeadAimingComponent.Cast(player.FindComponent(CharacterHeadAimingComponent));
		if (!head)
			return;
		vector look = head.GetLookAngles();
		if (m_bHaveLastLook)
		{
			float dYaw = ARC_FlightMath.Wrap180(look[0] - m_vLastLook[0]);
			float dPitch = ARC_FlightMath.Wrap180(look[1] - m_vLastLook[1]);
			if (Math.AbsFloat(dx) > 0.5 && Math.AbsFloat(dYaw) > 0.05 && Math.AbsFloat(dYaw) < 30 && dYaw / dx > 0)
				m_fScaleX = Math.Clamp(Math.Lerp(m_fScaleX, dYaw / dx, 0.1), 0.02, 1);
			if (Math.AbsFloat(dy) > 0.5 && Math.AbsFloat(dPitch) > 0.05 && Math.AbsFloat(dPitch) < 30 && dPitch / dy > 0)
				m_fScaleY = Math.Clamp(Math.Lerp(m_fScaleY, dPitch / dy, 0.1), 0.02, 1);
		}
		m_vLastLook = look;
		m_bHaveLastLook = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Direcao usada pelo guia: a guardada durante o olhar livre.
	float GuideYaw()
	{
		if (m_bFreeLook)
			return m_fFrozenYaw;
		return m_fAimYaw;
	}

	//------------------------------------------------------------------------------------------------
	float GuidePitch()
	{
		if (m_bFreeLook)
			return m_fFrozenPitch;
		return m_fAimPitch;
	}

	//------------------------------------------------------------------------------------------------
	static vector DirOf(float yaw, float pitch)
	{
		float cp = Math.Cos(pitch * Math.DEG2RAD);
		vector h = ARC_FlightMath.HeadingDir(yaw);
		return Vector(h[0] * cp, Math.Sin(pitch * Math.DEG2RAD), h[2] * cp);
	}
}
