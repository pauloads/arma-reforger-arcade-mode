//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_UiKit.c
// Requisitos: CORE-T8 (D-10)
// Fabrica de widgets por codigo. Padrao provado de CLD_RIS.c:1728-1765 (MakeText, CreateUI).
//------------------------------------------------------------------------------------------------
class ARC_UiKit
{
	static const int COLOR_PANEL = 0xC0101418;
	static const int COLOR_BUTTON = 0xE0283038;
	static const int COLOR_BUTTON_HL = 0xE04A6A30;
	static const int COLOR_TEXT = 0xFFFFFFFF;
	static const int COLOR_TEXT_DIM = 0xFF8A8A8A;
	static const int COLOR_FRIENDLY = 0xFF4A90E2;
	static const int COLOR_ENEMY = 0xFFE24A4A;
	static const int COLOR_WARN = 0xFFE2B84A;
	static const int COLOR_TRANSPARENT = 0x00000000;

	//------------------------------------------------------------------------------------------------
	//! FrameWidget em tela cheia na raiz do workspace.
	static Widget MakeRootFrame(int sort)
	{
		return MakeFrame(null, sort);
	}

	//------------------------------------------------------------------------------------------------
	//! FrameWidget que ocupa todo o 'parent' (ou a tela, com parent null).
	static Widget MakeFrame(Widget parent, int sort)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return null;
		Widget w = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), sort, parent);
		if (!w)
			return null;
		FrameSlot.SetAnchorMin(w, 0, 0);
		FrameSlot.SetAnchorMax(w, 1, 1);
		FrameSlot.SetOffsets(w, 0, 0, 0, 0);
		return w;
	}

	//------------------------------------------------------------------------------------------------
	//! Igual ao CLD_RIS.MakeText, com a fonte ARC_Resources.FONT_REGULAR e sombra.
	static TextWidget MakeText(Widget parent, int sort, float anchorX, float anchorY, float alignX, float alignY, float posX, float posY, int fontSize, float width, float height)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return null;
		TextWidget t = TextWidget.Cast(workspace.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), sort, parent));
		if (!t)
			return null;
		t.SetFont(ARC_Resources.FONT_REGULAR);
		t.SetExactFontSize(fontSize);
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
	//! Retangulo solido: ImageWidget sem textura, tingido com 'argb'.
	static ImageWidget MakeRect(Widget parent, int sort, float anchorX, float anchorY, float alignX, float alignY, float posX, float posY, float width, float height, int argb)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return null;
		ImageWidget img = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.BLEND, Color.FromInt(argb), sort, parent));
		if (!img)
			return null;
		img.SetColor(Color.FromInt(argb));
		FrameSlot.SetAnchor(img, anchorX, anchorY);
		FrameSlot.SetAlignment(img, alignX, alignY);
		FrameSlot.SetPos(img, posX, posY);
		FrameSlot.SetSize(img, width, height);
		return img;
	}

	//------------------------------------------------------------------------------------------------
	//! Botao: fundo (MakeRect) + texto centralizado + ButtonWidget transparente por cima, que recebe o clique.
	//! Posicao em pixels a partir do canto superior esquerdo do 'parent'.
	static ARC_UiButton MakeButton(Widget parent, int sort, float x, float y, float width, float height, string label, string id, ARC_Page page)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return null;

		ARC_UiButton b = new ARC_UiButton();
		b.m_sId = id;
		b.m_wBg = MakeRect(parent, sort, 0, 0, 0, 0, x, y, width, height, COLOR_BUTTON);
		b.m_wText = MakeText(parent, sort + 1, 0, 0, 0.5, 0.5, x + width * 0.5, y + height * 0.5, 22, width, height);
		if (b.m_wText)
		{
			FrameSlot.SetSizeToContent(b.m_wText, true);
			b.m_wText.SetText(label);
		}

		b.m_wButton = ButtonWidget.Cast(workspace.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE, Color.FromInt(COLOR_TRANSPARENT), sort + 2, parent));
		if (b.m_wButton)
		{
			FrameSlot.SetAnchor(b.m_wButton, 0, 0);
			FrameSlot.SetAlignment(b.m_wButton, 0, 0);
			FrameSlot.SetPos(b.m_wButton, x, y);
			FrameSlot.SetSize(b.m_wButton, width, height);
			b.m_wButton.SetColor(Color.FromInt(COLOR_TRANSPARENT));
			b.m_Handler = new ARC_ButtonHandler(page, id);
			b.m_wButton.AddHandler(b.m_Handler);
		}
		return b;
	}
}

//------------------------------------------------------------------------------------------------
class ARC_ButtonHandler : ScriptedWidgetEventHandler
{
	protected ARC_Page m_Page;
	protected string m_sId;

	//------------------------------------------------------------------------------------------------
	void ARC_ButtonHandler(ARC_Page page, string id)
	{
		m_Page = page;
		m_sId = id;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (m_Page)
			m_Page.OnButton(m_sId);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (m_Page)
			m_Page.OnHover(m_sId);
		return false;
	}
}

//------------------------------------------------------------------------------------------------
class ARC_UiButton
{
	string m_sId;
	ButtonWidget m_wButton;
	ImageWidget m_wBg;
	TextWidget m_wText;
	ref ARC_ButtonHandler m_Handler;   // guardar ref: o widget nao segura o handler sozinho
	protected bool m_bEnabled = true;

	//------------------------------------------------------------------------------------------------
	void SetHighlighted(bool on)
	{
		if (!m_wBg)
			return;
		if (on)
			m_wBg.SetColor(Color.FromInt(ARC_UiKit.COLOR_BUTTON_HL));
		else
			m_wBg.SetColor(Color.FromInt(ARC_UiKit.COLOR_BUTTON));
	}

	//------------------------------------------------------------------------------------------------
	void SetLabel(string text)
	{
		if (m_wText)
			m_wText.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	//! Desligado: texto cinza. A pagina decide se ignora o clique (IsEnabled).
	void SetEnabled(bool on)
	{
		m_bEnabled = on;
		if (!m_wText)
			return;
		if (on)
			m_wText.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT));
		else
			m_wText.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
	}

	//------------------------------------------------------------------------------------------------
	bool IsEnabled() { return m_bEnabled; }
}
