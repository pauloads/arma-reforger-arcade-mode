//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_ZeroModule.c
// Requisitos: INF-07-T0 (prova S1), INF-07-T1 (modulo), INF-07-T2 (controlador por degraus),
//             INF-07-T3 (medida), INF-07-T4 (indicador), INF-07-T5 (nova medida com N). Decisao D-57.
// Zeragem automatica da mira: ao mirar (ADS) a pe, mede a distancia ao centro da reticula e escolhe o
// degrau de SetSightsRange mais proximo. Modulo global (qualquer cenario), tick todo quadro.
//------------------------------------------------------------------------------------------------
enum ARC_EZeroState
{
	IDLE,
	MEASURE,
	STEP,
	HOLD
}

//------------------------------------------------------------------------------------------------
class ARC_ZeroModule : ARC_GlobalModule
{
	protected static const int MAX_STEPS = 40;
	protected static const float HOLD_CHECK_SEC = 0.25;
	protected static const float HOLD_EPSILON = 0.5;
	protected static const int ROOT_SORT = 9500;

	protected ARC_Runtime m_Runtime;
	protected ARC_EZeroState m_eState = ARC_EZeroState.IDLE;

	// Medida
	protected ref ARC_AimResult m_Result = new ARC_AimResult();
	protected float m_fTarget;
	protected bool m_bHasTarget;

	// Mira em uso
	protected BaseSightsComponent m_Sights;
	protected string m_sKey;
	protected ref ARC_ZeroTable m_Table;
	protected ref map<string, ref ARC_ZeroTable> m_mCache = new map<string, ref ARC_ZeroTable>();

	// Controlador
	protected int m_iReq = -1;          // indice pedido e ainda nao lido
	protected int m_iLast = -1;         // ultimo indice enviado ao SetSightsRange
	protected int m_iChosen = -1;
	protected int m_iWait;              // quadros de espera restantes
	protected int m_iSteps;
	protected float m_fHoldTimer;
	protected bool m_bNoAdjust;         // HOLD sem ajuste (sem alvo ou mira sem degraus)

	// Indicador (INF-07-T4)
	protected Widget m_wRoot;
	protected TextWidget m_wText;
	protected string m_sShown;

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "ZER"; }

	//------------------------------------------------------------------------------------------------
	override float GetTickInterval() { return 0; }

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Runtime runtime)
	{
		m_Runtime = runtime;
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		DestroyUI();
		m_mCache.Clear();
		m_Table = null;
		m_Sights = null;
	}

	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		if (!m_Runtime)
			return;
		if (!IsActive())
		{
			GoIdle();
			return;
		}

		ChimeraCharacter ch = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		CharacterControllerComponent ctrl = null;
		if (ch)
			ctrl = ch.GetCharacterController();
		// Torres ficam fora (D-57): em veiculo o ZER nao age.
		if (!ctrl || !ctrl.IsWeaponADS() || ch.IsInVehicle())
		{
			GoIdle();
			return;
		}

		BaseSightsComponent cur = GetCurrentSights(ctrl);
		if (!cur)
		{
			GoIdle();
			return;
		}

		if (m_eState == ARC_EZeroState.IDLE)
		{
			// Mirando, a pe, com arma e mira validas: MEASURE (um traco) e segue para STEP ou HOLD.
			m_eState = ARC_EZeroState.MEASURE;
			Measure();
			BindSights(ctrl, cur);
			BeginStep(ctrl);
			return;
		}

		// INF-07-T5: N mede de novo e refaz a zeragem sem sair da mira.
		InputManager im = GetGame().GetInputManager();
		if (im)
		{
			im.ActivateContext("ARC_ZeroContext");
			if (im.GetActionTriggered("ARC_ZeroRemeasure"))
			{
				Measure();
				ARC_Log.Debug("ZER", "remeasure target=" + m_fTarget.ToString() + " hasTarget=" + m_bHasTarget.ToString());
				if (cur != m_Sights)
					BindSights(ctrl, cur);
				BeginStep(ctrl);
				return;
			}
		}

		// STEP / HOLD: se a mira ou a arma mudou, recomeca com o mesmo alvo.
		if (cur != m_Sights)
		{
			BindSights(ctrl, cur);
			m_iLast = -1;
			BeginStep(ctrl);
			return;
		}

		if (m_eState == ARC_EZeroState.STEP)
			StepTick(ctrl);
		else if (m_eState == ARC_EZeroState.HOLD)
			HoldTick(ctrl, dt);
	}

	//------------------------------------------------------------------------------------------------
	//! Ligado e no escopo certo. Le as chaves no momento do uso (E8).
	protected bool IsActive()
	{
		ARC_Settings st = m_Runtime.GetSettings();
		if (!st || !st.assists.autoZero)
			return false;
		if (m_Runtime.GetConfig().zero.scope == "SKIRMISH")
		{
			ARC_Core core = ARC_Core.Get();
			if (!core || !core.IsRunning())
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseSightsComponent GetCurrentSights(CharacterControllerComponent ctrl)
	{
		BaseWeaponManagerComponent wm = ctrl.GetWeaponManagerComponent();
		if (!wm)
			return null;
		BaseWeaponComponent weapon = wm.GetCurrentWeapon();
		if (!weapon)
			return null;
		return weapon.GetSights();
	}

	//------------------------------------------------------------------------------------------------
	protected void GoIdle()
	{
		if (m_eState == ARC_EZeroState.IDLE)
			return;
		m_eState = ARC_EZeroState.IDLE;
		m_Sights = null;
		m_iReq = -1;
		m_iLast = -1;
		m_iChosen = -1;
		HideIndicator();
	}

	//------------------------------------------------------------------------------------------------
	//! INF-07-T3: um traco ao entrar na mira. Sem acerto ou a menos de minRange mantem o alvo anterior.
	protected void Measure()
	{
		ARC_CfgZero cfg = m_Runtime.GetConfig().zero;
		if (ARC_AimPoint.ComputeInto(m_Result, cfg.maxRange, EPhysicsLayerPresets.Projectile) && m_Result.m_fDistance >= cfg.minRange)
		{
			m_fTarget = m_Result.m_fDistance;
			m_bHasTarget = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Guarda a mira e acha (ou cria) a tabela dela no cache. Chave: prefab da arma|classe da mira|FOV*10.
	protected void BindSights(CharacterControllerComponent ctrl, BaseSightsComponent s)
	{
		m_Sights = s;
		string prefab = "";
		BaseWeaponManagerComponent wm = ctrl.GetWeaponManagerComponent();
		if (wm)
		{
			BaseWeaponComponent weapon = wm.GetCurrentWeapon();
			if (weapon)
			{
				EntityPrefabData pd = weapon.GetOwner().GetPrefabData();
				if (pd)
					prefab = pd.GetPrefabName();
			}
		}
		int fov10 = Math.Round(s.GetFOV() * 10);
		m_sKey = prefab + "|" + s.ClassName() + "|" + fov10.ToString();
		m_Table = m_mCache.Get(m_sKey);
		if (!m_Table)
		{
			m_Table = new ARC_ZeroTable();
			m_mCache.Set(m_sKey, m_Table);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Entrada em STEP (ou em HOLD sem ajuste, se nao ha alvo ou a mira nao tem degraus).
	protected void BeginStep(CharacterControllerComponent ctrl)
	{
		m_iSteps = 0;
		m_iReq = -1;
		m_iChosen = -1;
		m_bNoAdjust = false;
		m_fHoldTimer = 0;

		if (!m_bHasTarget || !m_Table || m_Table.m_bNoZero)
		{
			EnterHold(-1, true);
			return;
		}

		m_eState = ARC_EZeroState.STEP;
		UpdateIndicator();

		// A tabela ja cobre o alvo: escolhe direto, sem passos.
		if (m_Table.Covers(m_fTarget))
		{
			Choose(ctrl, m_Table.Nearest(m_fTarget));
			return;
		}
		// Senao comeca em 0 ou logo apos o maior indice ja lido.
		RequestIndex(ctrl, m_Table.HighestRead() + 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void RequestIndex(CharacterControllerComponent ctrl, int index)
	{
		ctrl.SetSightsRange(index);
		m_iLast = index;
		m_iReq = index;
		m_iWait = m_Runtime.GetConfig().zero.settleFrames;
	}

	//------------------------------------------------------------------------------------------------
	//! INF-07-T2: um passo por quadro, depois de esperar settleFrames quadros do ultimo SetSightsRange.
	protected void StepTick(CharacterControllerComponent ctrl)
	{
		if (m_iReq < 0)
			return;
		m_iWait--;
		if (m_iWait > 0)
			return;

		vector sr = m_Sights.GetCurrentSightsRange();
		int i = m_iReq;
		m_iReq = -1;
		m_iSteps++;

		if (sr == vector.Zero)
		{
			// Mira sem degraus: marca a chave e nao tenta de novo.
			m_Table.m_bNoZero = true;
			ARC_Log.Debug("ZER", "step sights=" + m_sKey + " index=" + i.ToString() + " range=0 anim=0 (no zeroing)");
			EnterHold(-1, true);
			return;
		}

		float y = sr[1];
		float anim = sr[0];
		m_Table.SetRange(i, y);
		ARC_Log.Debug("ZER", "step sights=" + m_sKey + " index=" + i.ToString() + " range=" + y.ToString() + " anim=" + anim.ToString());

		if (i > 0 && y == m_Table.GetRange(i - 1))
		{
			// Repetiu a distancia do anterior: este indice e o teto.
			m_Table.m_iCeiling = i;
			Choose(ctrl, m_Table.Nearest(m_fTarget));
			return;
		}
		// So para num trecho crescente: o indice 0 pode ser um degrau de combate alto ("P" do AK-74).
		if (y >= m_fTarget && m_Table.RisingAt(i))
		{
			Choose(ctrl, m_Table.Nearest(m_fTarget));
			return;
		}
		if (m_iSteps >= MAX_STEPS)
		{
			if (!m_Table.m_bWarned)
			{
				m_Table.m_bWarned = true;
				ARC_Log.Warn("ZER", "step limit reached for " + m_sKey + "; staying at index " + i.ToString());
			}
			Choose(ctrl, i);
			return;
		}
		RequestIndex(ctrl, i + 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Aplica o indice escolhido (se diferente do ultimo pedido) e vai para HOLD.
	protected void Choose(CharacterControllerComponent ctrl, int chosen)
	{
		if (chosen < 0)
			chosen = 0;
		if (chosen != m_iLast)
		{
			ctrl.SetSightsRange(chosen);
			m_iLast = chosen;
		}
		ARC_Log.Debug("ZER", "done sights=" + m_sKey + " target=" + m_fTarget.ToString() + " chosen=" + chosen.ToString() + " range=" + m_Table.GetRange(chosen).ToString() + " steps=" + m_iSteps.ToString());
		EnterHold(chosen, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void EnterHold(int chosen, bool noAdjust)
	{
		m_eState = ARC_EZeroState.HOLD;
		m_iChosen = chosen;
		m_bNoAdjust = noAdjust;
		m_iReq = -1;
		m_fHoldTimer = 0;
		UpdateIndicator();
	}

	//------------------------------------------------------------------------------------------------
	//! A cada 0,25 s confere se a distancia da mira ainda e a escolhida; se o jogador mexeu, a automatica vence.
	protected void HoldTick(CharacterControllerComponent ctrl, float dt)
	{
		if (m_bNoAdjust)
			return;
		m_fHoldTimer += dt;
		if (m_fHoldTimer < HOLD_CHECK_SEC)
			return;
		m_fHoldTimer = 0;
		vector sr = m_Sights.GetCurrentSightsRange();
		float expected = m_Table.GetRange(m_iChosen);
		if (Math.AbsFloat(sr[1] - expected) > HOLD_EPSILON)
		{
			m_iLast = -1;
			BeginStep(ctrl);
		}
	}

	//------------------------------------------------------------------------------------------------
	// INF-07-T4: indicador de distancia
	//------------------------------------------------------------------------------------------------
	protected void UpdateIndicator()
	{
		if (!m_wRoot)
		{
			m_wRoot = ARC_UiKit.MakeRootFrame(ROOT_SORT);
			if (!m_wRoot)
				return;
			m_wText = ARC_UiKit.MakeText(m_wRoot, 1, 0.5, 0.5, 0, 0, 70, 40, 16, 140, 24);
			if (m_wText)
			{
				FrameSlot.SetSizeToContent(m_wText, true);
				m_wText.SetColor(Color.FromInt(0xCCFFFFFF));
			}
		}
		m_wRoot.SetVisible(true);
		if (!m_wText)
			return;
		string s;
		if (m_bHasTarget)
		{
			float r = Math.Round(m_fTarget / 5) * 5;
			int d = r;
			s = string.Format(ARC_Loc.T("zero.distance"), d.ToString());
		}
		else
		{
			s = ARC_Loc.T("zero.no_range");
		}
		if (s != m_sShown)
		{
			m_sShown = s;
			m_wText.SetText(s);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void HideIndicator()
	{
		if (m_wRoot)
			m_wRoot.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyUI()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wText = null;
		m_sShown = "";
	}
}
