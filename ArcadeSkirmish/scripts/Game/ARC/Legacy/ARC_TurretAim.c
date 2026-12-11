// ArcadeSkirmish - ARC_TurretAim.c
// Requisitos: LEG-T4 (EM F2), LEG-T9 (D-54). Port fiel de CLD_RIS_TurretAim.c (trocas mecanicas: prefixo, contexto/acoes, Print -> ARC_Log, constantes 13-22 do ARC_Config).
// CLD RIS - Mexer a torre com o mouse em terceira pessoa
// No posto de artilheiro, em terceira pessoa:
//  - SEGURE SHIFT ESQUERDO: a camera fica travada e o mouse mexe a torre (mira "+" mostra o cano)
//  - SEGURE CAPS LOCK: igual, mas a camera acompanha devagar
// Soltou: a camera volta a ficar livre e a torre fica onde parou.
//
// Por que assim: nessas torres a camera do jogo = direcao da torre + desvio do mouse.
// Mandar a torre "seguir a camera" vira um ciclo sem fim (a torre gira sem parar).

class ARC_TurretAim
{
	// Port: as constantes de ajuste vem do ARC_Config (EM secao 4), com os mesmos valores padrao.
	void ARC_TurretAim()
	{
		ARC_Config cfg = ARC_Runtime.Get().GetConfig();
		SENSITIVITY = cfg.turret.sensitivity;
		TRAVERSE_TRACKED = cfg.turret.traverseTracked;
		TRAVERSE_WHEELED = cfg.turret.traverseWheeled;
		ELEVATION_SPEED = cfg.turret.elevationSpeed;
		MAX_LEAD = cfg.turret.maxLead;
		LOOK_PITCH_LIMIT = cfg.turret.lookPitchLimit;
		CAM_SLOW_FACTOR = cfg.turret.camSlowFactor;
		CAM_MAX_YAW = cfg.turret.camMaxYaw;
		FINE_FACTOR = cfg.turret.fineAimFactor;
	}

	// Ajuste se a torre ficar lenta (aumente) ou rapida demais (diminua)
	protected float SENSITIVITY = 1.0;

	// Velocidade maxima da torre (graus por segundo), como numa torre real
	protected float TRAVERSE_TRACKED = 25;	// tanques / esteira (360 graus em ~15 s)
	protected float TRAVERSE_WHEELED = 40;	// blindados de roda (BTR, LAV...)
	protected float ELEVATION_SPEED = 15;	// cano subindo/descendo
	protected float MAX_LEAD = 45;			// quanto o alvo do mouse pode ficar a frente da torre
	protected float LOOK_PITCH_LIMIT = 60;	// quanto a camera pode olhar para cima/baixo segurando Shift
	protected float CAM_SLOW_FACTOR = 0.3;	// modo Caps Lock: a camera anda 30% do que o mouse manda
	protected float CAM_MAX_YAW = 170;		// quanto a camera pode ficar virada em relacao a torre
	protected float FINE_FACTOR = 0.3;		// LEG-T9 (D-54): Shift+Ctrl deixa a mira com essa fracao da sensibilidade

	// modos (teclas para testar)
	static const int MODE_NONE = 0;
	static const int MODE_FOLLOW = 1;	// so quando a camera e grudada no cano (sem tecla propria)
	static const int MODE_CAMLOCK = 2;	// Shift: camera parada, so a torre mexe
	static const int MODE_CAMSLOW = 3;	// Caps Lock: camera mexe pouco, torre mexe normal

	protected TurretControllerComponent m_Turret;
	protected bool m_bActive;
	protected int m_iMode;
	protected int m_iRequested;	// tecla que estava apertada quando comecou
	protected float m_fCamYaw;		// direcao da camera no mundo (Shift / Caps Lock)
	protected float m_fCamPitch;

	// angulos pedidos para a torre (graus, relativos a base dela)
	protected float m_fYaw;		// alvo (onde o mouse mandou)
	protected float m_fPitch;
	protected float m_fCmdYaw;	// onde a torre esta indo agora (limitado pela velocidade)
	protected float m_fCmdPitch;
	protected float m_fTraverse;
	protected int m_iLastTick;
	protected bool m_bCameraPitchFree;	// camera sobe/desce sozinha (nao depende do cano)

	protected ref TraceParam m_Trace = new TraceParam();
	protected ref array<IEntity> m_aExclude = {};

	// sentido dos angulos do jogo (descoberto sozinho)
	protected float m_fYawSign = 1;
	protected float m_fPitchSign = 1;
	protected int m_iNextCheck;

	// quantos graus o mouse gira por unidade de movimento (aprendido com a camera livre)
	protected float m_fScaleX = 0.1;
	protected float m_fScaleY = 0.1;
	protected vector m_vLastLook;
	protected bool m_bHaveLastLook;

	//------------------------------------------------------------------------------------------------
	//! \return true enquanto a torre esta presa no mouse
	bool Update(IEntity player, InputManager im)
	{
		TurretControllerComponent turret = GetTurret(player);
		if (!turret)
		{
			Stop(player);
			m_Turret = null;
			m_bHaveLastLook = false;
			return false;
		}

		if (turret != m_Turret)
		{
			Stop(player);
			m_Turret = turret;
			m_fYawSign = 1;
			m_fPitchSign = 1;
			m_bHaveLastLook = false;
		}

		CharacterHeadAimingComponent head = GetHead(player);
		float dx = MouseX(im);
		float dy = MouseY(im);

		im.ActivateContext("ARC_LegTurretContext");
		int mode = MODE_NONE;
		if (!turret.IsWeaponADS())
		{
			if (im.GetActionValue("ARC_LegTurretLock") > 0.5)
				mode = MODE_CAMLOCK;
			else if (im.GetActionValue("ARC_LegCamSlow") > 0.5)
				mode = MODE_CAMSLOW;
		}

		// trocou de tecla no meio: recomeca no modo novo
		if (m_bActive && mode != m_iRequested)
			Stop(player);

		if (mode == MODE_NONE)
		{
			Stop(player);
			Learn(head, dx, dy);
			IdleTrace(turret, head, dx, dy);
			return false;
		}

		// LEG-T9 (D-54): mira fina so no modo Shift. O modo pedido continua MODE_CAMLOCK mesmo quando a
		// camera e grudada no cano (MODE_FOLLOW forcado), entao vale nos dois casos. Depois do Learn: a escala
		// aprendida com a camera livre nao e contaminada.
		bool fine = mode == MODE_CAMLOCK && im.GetActionValue("ARC_LegTurretFine") > 0.5;
		if (fine)
		{
			dx = dx * FINE_FACTOR;
			dy = dy * FINE_FACTOR;
		}

		TurretComponent aiming = turret.GetTurretComponent();
		IEntity base = GetBase(turret);
		if (!aiming || !base || !head)
			return false;

		vector actual = base.VectorToLocal(aiming.GetAimingDirectionWorld()).VectorToAngles();
		float aYaw = Wrap180(actual[0]);
		float aPitch = Wrap180(actual[1]);

		if (!m_bActive)
		{
			// comecou agora: a torre vai para onde a camera estava olhando
			vector look = head.GetLookAngles();
			m_fYaw = Wrap180(aYaw + look[0]);
			m_fPitch = Wrap180(aPitch + look[1]);
			m_fCmdYaw = aYaw;
			m_fCmdPitch = aPitch;
			m_fTraverse = TraverseSpeed(turret);
			m_iLastTick = System.GetTickCount();

			// Nessas torres a camera = giro da torre + desvio do mouse. O giro lateral precisa ficar
			// preso (senao vira ciclo). A inclinacao da camera so fica livre quando ela nao depende
			// do cano (torres que so miram pela otica, ou com olhar livre ligado).
			CharacterControllerComponent charCtrl = ChimeraCharacter.Cast(player).GetCharacterController();
			m_bCameraPitchFree = turret.GetCanAimOnlyInADS() || (charCtrl && charCtrl.IsFreeLookEnabled());

			m_iRequested = mode;

			// Shift/Caps so funcionam quando a camera nao e grudada no cano
			if (!m_bCameraPitchFree)
				mode = MODE_FOLLOW;
			m_iMode = mode;

			if (mode == MODE_FOLLOW)
			{
				if (m_bCameraPitchFree)
					head.SetLimitAnglesOverride(-LOOK_PITCH_LIMIT, LOOK_PITCH_LIMIT, 0, 0);	// (baixo, cima, esq, dir)
				else
					head.SetLimitAnglesOverride(0, 0, 0, 0);
			}
			else
			{
				// camera fica onde estava; a torre nao da o pulo inicial
				vector turretWorld = aiming.GetAimingDirectionWorld().VectorToAngles();
				m_fCamYaw = Wrap180(turretWorld[0] + look[0]);
				m_fCamPitch = Math.Clamp(Wrap180(look[1]), -LOOK_PITCH_LIMIT, LOOK_PITCH_LIMIT);
				m_fYaw = aYaw;
				m_fPitch = aPitch;
			}
			m_bActive = true;
			m_iNextCheck = System.GetTickCount() + 500;
		}
		else if (m_iMode != MODE_FOLLOW)
		{
			// Shift/Caps: mouse mexe a torre (giro e cano); a camera fica parada (Shift) ou anda pouco (Caps)
			MoveTargetYaw(dx);
			MoveTargetPitch(dy);
			if (m_iMode == MODE_CAMSLOW)
			{
				m_fCamYaw = Wrap180(m_fCamYaw + dx * m_fScaleX * SENSITIVITY * CAM_SLOW_FACTOR);
				m_fCamPitch = Math.Clamp(m_fCamPitch + dy * m_fScaleY * SENSITIVITY * CAM_SLOW_FACTOR, -LOOK_PITCH_LIMIT, LOOK_PITCH_LIMIT);
			}
		}
		else
		{
			MoveTargetYaw(dx);
			if (!m_bCameraPitchFree)
				MoveTargetPitch(dy);
		}

		// Shift com camera livre na vertical: o cano sobe/desce para acertar o que esta no centro da tela
		if (m_iMode == MODE_FOLLOW && m_bCameraPitchFree)
		{
			float camPitch;
			if (PitchToCameraTarget(player, turret, base, camPitch))
				m_fPitch = camPitch;
		}

		ClampToLimits(aiming);

		// a torre anda ate o alvo na velocidade maxima dela
		int now = System.GetTickCount();
		float dt = Math.Clamp((now - m_iLastTick) / 1000.0, 0, 0.1);
		m_iLastTick = now;

		// LEG-T9: com Ctrl a velocidade maxima da torre tambem cai. So escalar o mouse nao basta: o alvo fica
		// a frente da torre e ela anda sempre na velocidade maxima, entao a reducao nao se sente.
		float speedFactor = 1;
		if (fine)
			speedFactor = FINE_FACTOR;
		float stepYaw = m_fTraverse * speedFactor * dt;
		float diffYaw = Wrap180(m_fYaw - m_fCmdYaw);
		m_fCmdYaw = Wrap180(m_fCmdYaw + Math.Clamp(diffYaw, -stepYaw, stepYaw));

		float stepPitch = ELEVATION_SPEED * speedFactor * dt;
		m_fCmdPitch = m_fCmdPitch + Math.Clamp(m_fPitch - m_fCmdPitch, -stepPitch, stepPitch);

		turret.SetAimingAngles(m_fYawSign * m_fCmdYaw * Math.DEG2RAD, m_fPitchSign * m_fCmdPitch * Math.DEG2RAD);
		CheckSigns(aYaw, aPitch);
		DebugTrace(now, fine, dx, dy, aYaw, aPitch, dt);

		// Shift/Caps: camera do jogo = giro da torre + olhar. Prendo o olhar no valor que deixa a camera
		// apontando para m_fCamYaw/m_fCamPitch, nao importa para onde a torre va.
		if (m_iMode != MODE_FOLLOW)
		{
			float turretWorldYaw = aiming.GetAimingDirectionWorld().VectorToAngles()[0];
			float lookYaw = Math.Clamp(Wrap180(m_fCamYaw - turretWorldYaw), -CAM_MAX_YAW, CAM_MAX_YAW);
			head.SetLimitAnglesOverride(m_fCamPitch, m_fCamPitch, lookYaw, lookYaw);
		}

		m_bHaveLastLook = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Diagnostico do tremor na torre (so com debug, 10 por segundo): alvo, comando e angulo real.
	protected int m_iNextTrace;
	protected void DebugTrace(int now, bool fine, float dx, float dy, float aYaw, float aPitch, float dt)
	{
		if (now < m_iNextTrace || !ARC_Log.IsDebug("VEH"))
			return;
		m_iNextTrace = now + 100;
		string a = string.Format("turret mode=%1 fine=%2 pitchFree=%3 dx=%4 dy=%5 dt=%6", m_iMode, fine, m_bCameraPitchFree, dx, dy, dt);
		string b = string.Format(" yaw=%1 cmdYaw=%2 aYaw=%3 pitch=%4 cmdPitch=%5 aPitch=%6", m_fYaw, m_fCmdYaw, aYaw, m_fPitch, m_fCmdPitch, aPitch);
		ARC_Log.Debug("VEH", a + b);
	}

	//------------------------------------------------------------------------------------------------
	//! Diagnostico da torre "travada" depois de soltar o Shift (09/12/2026, so com debug, 2 por segundo):
	//! a torre continua sobrescrita pelo SetAimingAngles? O olhar e o mouse mexem, e a torre nao?
	protected int m_iNextIdleTrace;
	protected void IdleTrace(TurretControllerComponent turret, CharacterHeadAimingComponent head, float dx, float dy)
	{
		int now = System.GetTickCount();
		if (now < m_iNextIdleTrace || !ARC_Log.IsDebug("VEH"))
			return;
		m_iNextIdleTrace = now + 500;

		TurretComponent aiming = turret.GetTurretComponent();
		IEntity base = GetBase(turret);
		float aYaw;
		float aPitch;
		if (aiming && base)
		{
			vector actual = base.VectorToLocal(aiming.GetAimingDirectionWorld()).VectorToAngles();
			aYaw = Wrap180(actual[0]);
			aPitch = Wrap180(actual[1]);
		}
		vector look;
		if (head)
			look = head.GetLookAngles();
		ARC_Log.Debug("VEH", string.Format("turret idle overridden=%1 reload=%2 aYaw=%3 aPitch=%4 look=%5 dx=%6 dy=%7", turret.GetIsOverridden(), turret.GetReloadingState(), aYaw, aPitch, look, dx, dy));
	}

	//------------------------------------------------------------------------------------------------
	//! Texto do HUD
	string GetModeName()
	{
		if (m_iMode == MODE_CAMLOCK)
			return "TORRE NO MOUSE (camera travada)";
		if (m_iMode == MODE_CAMSLOW)
			return "TORRE NO MOUSE (camera lenta)";
		return "TORRE NO MOUSE (camera segue)";
	}

	//------------------------------------------------------------------------------------------------
	//! Mouse move o alvo do giro, sem deixar ele disparar muito a frente da torre
	protected void MoveTargetYaw(float dx)
	{
		float newYaw = Wrap180(m_fYaw + dx * m_fScaleX * SENSITIVITY);
		float oldLead = Math.AbsFloat(Wrap180(m_fYaw - m_fCmdYaw));
		float newLead = Math.AbsFloat(Wrap180(newYaw - m_fCmdYaw));
		if (newLead <= MAX_LEAD || newLead < oldLead)
			m_fYaw = newYaw;
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveTargetPitch(float dy)
	{
		float newPitch = m_fPitch + dy * m_fScaleY * SENSITIVITY;
		float newLead = Math.AbsFloat(newPitch - m_fCmdPitch);
		if (newLead <= MAX_LEAD * 0.5 || newLead < Math.AbsFloat(m_fPitch - m_fCmdPitch))
			m_fPitch = newPitch;
	}

	//------------------------------------------------------------------------------------------------
	// Port: publico (era protected) para o VEH encerrar a mira na troca de corpo (LEG-T4, S-02).
	void Stop(IEntity player)
	{
		if (!m_bActive)
			return;

		m_bActive = false;
		CharacterHeadAimingComponent head = GetHead(player);
		if (head)
			head.ResetLimitAnglesOverride();
	}

	//------------------------------------------------------------------------------------------------
	//! Com a camera livre, compara o movimento do mouse com o giro da camera para saber a escala
	protected void Learn(CharacterHeadAimingComponent head, float dx, float dy)
	{
		if (!head)
			return;

		vector look = head.GetLookAngles();
		if (m_bHaveLastLook)
		{
			float dYaw = Wrap180(look[0] - m_vLastLook[0]);
			float dPitch = Wrap180(look[1] - m_vLastLook[1]);

			if (Math.AbsFloat(dx) > 0.5 && Math.AbsFloat(dYaw) > 0.05 && Math.AbsFloat(dYaw) < 30)
				m_fScaleX = Math.Lerp(m_fScaleX, dYaw / dx, 0.1);

			if (Math.AbsFloat(dy) > 0.5 && Math.AbsFloat(dPitch) > 0.05 && Math.AbsFloat(dPitch) < 30)
				m_fScaleY = Math.Lerp(m_fScaleY, dPitch / dy, 0.1);
		}

		m_vLastLook = look;
		m_bHaveLastLook = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Se a torre foi para o lado oposto do pedido, inverte o sentido
	protected void CheckSigns(float aYaw, float aPitch)
	{
		int now = System.GetTickCount();
		if (now < m_iNextCheck)
			return;

		m_iNextCheck = now + 500;

		if (Math.AbsFloat(m_fCmdYaw) > 15 && Math.AbsFloat(Wrap180(aYaw - m_fCmdYaw)) > 20 && Math.AbsFloat(Wrap180(aYaw + m_fCmdYaw)) < 10)
		{
			m_fYawSign = -m_fYawSign;
			ARC_Log.Info("VEH", "Torre: sentido horizontal invertido");
		}

		if (Math.AbsFloat(m_fCmdPitch) > 6 && Math.AbsFloat(aPitch - m_fCmdPitch) > 8 && Math.AbsFloat(aPitch + m_fCmdPitch) < 4)
		{
			m_fPitchSign = -m_fPitchSign;
			ARC_Log.Info("VEH", "Torre: sentido vertical invertido");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Inclinacao que o cano precisa para acertar o ponto no centro da tela
	protected bool PitchToCameraTarget(IEntity player, TurretControllerComponent turret, IEntity base, out float pitch)
	{
		BaseWorld world = GetGame().GetWorld();
		vector cam[4];
		world.GetCurrentCamera(cam);

		m_aExclude.Clear();
		m_aExclude.Insert(player);
		IEntity root = base.GetRootParent();
		if (root)
			m_aExclude.Insert(root);

		m_Trace.Start = cam[3];
		m_Trace.End = cam[3] + cam[2] * 1500;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD | TraceFlags.OCEAN;
		m_Trace.LayerMask = EPhysicsLayerPresets.Projectile;
		m_Trace.Exclude = null;
		m_Trace.ExcludeArray = m_aExclude;
		float hit = world.TraceMove(m_Trace, null);
		// bateu em algo colado na camera (peca do proprio veiculo)? mira longe na mesma direcao
		if (hit * 1500 < 20)
			hit = 1;
		vector target = m_Trace.Start + (m_Trace.End - m_Trace.Start) * hit;

		vector origin = turret.GetOwner().GetOrigin();
		vector muzzle[4];
		BaseWeaponManagerComponent weapons = turret.GetWeaponManager();
		if (weapons && weapons.GetCurrentMuzzleTransform(muzzle))
			origin = muzzle[3];

		vector dir = target - origin;
		if (dir.LengthSq() < 1)
			return false;

		pitch = Wrap180(base.VectorToLocal(dir.Normalized()).VectorToAngles()[1]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Esteira gira mais devagar que roda
	protected float TraverseSpeed(TurretControllerComponent turret)
	{
		IEntity turretEnt = turret.GetOwner();
		if (!turretEnt)
			return TRAVERSE_WHEELED;

		IEntity root = turretEnt.GetRootParent();
		if (root && root.FindComponent(TrackedControllerComponent))
			return TRAVERSE_TRACKED;

		return TRAVERSE_WHEELED;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClampToLimits(TurretComponent aiming)
	{
		vector horiz, vert;
		aiming.GetAimingLimits(horiz, vert);

		// limite horizontal so se a torre nao gira 360
		if (horiz[1] - horiz[0] < 359)
			m_fYaw = Math.Clamp(m_fYaw, horiz[0], horiz[1]);

		if (vert[1] > vert[0])
			m_fPitch = Math.Clamp(m_fPitch, vert[0], vert[1]);
	}

	//------------------------------------------------------------------------------------------------
	protected float MouseX(InputManager im)
	{
		float right = Math.Max(im.GetActionValue("TurretAimRight"), im.GetActionValue("FreelookRight"));
		float left = Math.Max(im.GetActionValue("TurretAimLeft"), im.GetActionValue("FreelookLeft"));
		return right - left;
	}

	//------------------------------------------------------------------------------------------------
	protected float MouseY(InputManager im)
	{
		float up = Math.Max(im.GetActionValue("TurretAimUp"), im.GetActionValue("FreelookUp"));
		float down = Math.Max(im.GetActionValue("TurretAimDown"), im.GetActionValue("FreelookDown"));
		return up - down;
	}

	//------------------------------------------------------------------------------------------------
	protected CharacterHeadAimingComponent GetHead(IEntity player)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(player);
		if (!character)
			return null;

		return CharacterHeadAimingComponent.Cast(character.FindComponent(CharacterHeadAimingComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Peca onde a torre esta montada (casco ou outra torre)
	protected IEntity GetBase(TurretControllerComponent turret)
	{
		IEntity turretEnt = turret.GetOwner();
		if (!turretEnt)
			return null;

		IEntity base = turretEnt.GetParent();
		if (!base)
			base = turretEnt;

		return base;
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent GetTurret(IEntity player)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(player);
		if (!character || !character.IsInVehicle())
			return null;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || !controller.IsInThirdPersonView())
			return null;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return null;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot)
			return null;

		return TurretControllerComponent.Cast(slot.GetController());
	}

	//------------------------------------------------------------------------------------------------
	protected static float Wrap180(float a)
	{
		while (a > 180)
			a -= 360;
		while (a < -180)
			a += 360;
		return a;
	}
}
