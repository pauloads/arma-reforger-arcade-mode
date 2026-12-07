//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_HudModule.c
// Requisitos: LEG-T6 (EM F9, reduzido pela D-44)
// Widgets herdados na camada 10000 (CLD_RIS.c:1731-1800): painel da loja e reticula.
// D-44: sem pontos, navegacao nem mensagens (as mensagens vao para o ARC_Notify).
//------------------------------------------------------------------------------------------------
class ARC_HudModule : ARC_GlobalModule
{
	protected Widget m_wRoot;
	protected TextWidget m_wShop;
	protected TextWidget m_wCross;		// mira em terceira pessoa
	protected bool m_bWelcomeShown;

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "HUD"; }

	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
		{
			SetUIVisible(false);
			return;
		}

		if (!m_wRoot)
			CreateUI();

		if (!m_wRoot)
			return;

		SetUIVisible(true);

		if (!m_bWelcomeShown)
		{
			m_bWelcomeShown = true;
			if (ARC_Runtime.Get().FindGlobal("SHP"))
				ARC_Runtime.Get().GetNotify().Show(ARC_Loc.T("legacy.welcome"), 8);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Shutdown()
	{
		DestroyUI();
	}

	//------------------------------------------------------------------------------------------------
	TextWidget GetShopText() { return m_wShop; }
	TextWidget GetCrossText() { return m_wCross; }

	//------------------------------------------------------------------------------------------------
	protected TextWidget MakeText(float anchorX, float anchorY, float alignX, float alignY, float posX, float posY, int size, float width, float height)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		TextWidget t = TextWidget.Cast(workspace.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 10001, m_wRoot));
		if (!t)
			return null;

		t.SetFont(ARC_Resources.FONT_REGULAR);
		t.SetExactFontSize(size);
		t.SetShadow(2, 0xFF000000, 1, 1, 1);
		FrameSlot.SetAnchor(t, anchorX, anchorY);
		FrameSlot.SetAlignment(t, alignX, alignY);
		FrameSlot.SetPos(t, posX, posY);
		FrameSlot.SetSizeToContent(t, false);
		FrameSlot.SetSize(t, width, height);
		t.SetText("");
		return t;
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateUI()
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;

		m_wRoot = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 10000);
		if (!m_wRoot)
			return;

		FrameSlot.SetAnchorMin(m_wRoot, 0, 0);
		FrameSlot.SetAnchorMax(m_wRoot, 1, 1);
		FrameSlot.SetOffsets(m_wRoot, 0, 0, 0, 0);

		ARC_CfgTurret cfg = ARC_Runtime.Get().GetConfig().turret;
		m_wShop = MakeText(0, 0.22, 0, 0, 24, 0, 19, 700, 700);
		m_wCross = MakeText(0, 0, 0.5, 0.5, 0, 0, cfg.crossSize, 60, 60);
		if (m_wCross)
		{
			FrameSlot.SetSizeToContent(m_wCross, true);
			m_wCross.SetColor(Color.FromInt(cfg.crossColor));
			m_wCross.SetText(cfg.crossText);
			m_wCross.SetVisible(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyUI()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();

		m_wRoot = null;
		m_wShop = null;
		m_wCross = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetUIVisible(bool visible)
	{
		if (m_wRoot)
			m_wRoot.SetVisible(visible);
	}
}
