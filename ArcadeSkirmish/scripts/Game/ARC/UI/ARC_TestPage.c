//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_TestPage.c
// Requisitos: CORE-T9 (removido na E9)
// Pagina de teste do ARC_PanelMenu: fundo, titulo com acentos e tres botoes (teste 6 da E0).
//------------------------------------------------------------------------------------------------
class ARC_TestPage : ARC_Page
{
	protected static const float BUTTON_X = 80;
	protected static const float BUTTON_Y = 160;
	protected static const float BUTTON_W = 320;
	protected static const float BUTTON_H = 48;
	protected static const float BUTTON_GAP = 12;

	//------------------------------------------------------------------------------------------------
	override void Build(Widget menuRoot)
	{
		m_wRoot = ARC_UiKit.MakeFrame(menuRoot, 1);
		if (!m_wRoot)
		{
			ARC_Log.Error("CORE", "TestPage: root frame not created");
			return;
		}
		// Fundo em tela cheia.
		ImageWidget bg = ARC_UiKit.MakeRect(m_wRoot, 1, 0, 0, 0, 0, 0, 0, 0, 0, ARC_UiKit.COLOR_PANEL);
		if (bg)
		{
			FrameSlot.SetAnchorMin(bg, 0, 0);
			FrameSlot.SetAnchorMax(bg, 1, 1);
			FrameSlot.SetOffsets(bg, 0, 0, 0, 0);
		}

		TextWidget title = ARC_UiKit.MakeText(m_wRoot, 2, 0, 0, 0, 0, BUTTON_X, 80, 36, 900, 50);
		if (title)
			title.SetText(ARC_Loc.T("ui.test_page_title"));

		AddButton(0, "A", "A");
		AddButton(1, "B", "B");
		AddButton(2, ARC_Loc.T("ui.close"), "close");
		Select(0);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddButton(int index, string label, string id)
	{
		float y = BUTTON_Y + index * (BUTTON_H + BUTTON_GAP);
		ARC_UiButton b = ARC_UiKit.MakeButton(m_wRoot, 3, BUTTON_X, y, BUTTON_W, BUTTON_H, label, id, this);
		if (b)
			m_aButtons.Insert(b);
	}

	//------------------------------------------------------------------------------------------------
	override void OnButton(string id)
	{
		if (id == "close")
		{
			ARC_PanelMenu.CloseCurrent();
			return;
		}
		ARC_Log.Info("CORE", "TestPage button " + id);
	}
}
