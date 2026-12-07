//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_PanelMenu.c
// Requisitos: CORE-T9 (D-10)
// Menu generico que hospeda uma ARC_Page. Preset registrado pelo humano em chimeraMenus.conf (H-02).
//------------------------------------------------------------------------------------------------
modded enum ChimeraMenuPreset
{
	ARC_PanelMenu
}

//------------------------------------------------------------------------------------------------
class ARC_PanelMenu : ChimeraMenuBase
{
	protected static ref ARC_Page s_PendingPage;
	protected static ARC_PanelMenu s_Current;
	protected ref ARC_Page m_Page;

	//------------------------------------------------------------------------------------------------
	//! Abre o menu com a pagina dada (fecha o atual, se houver).
	static void OpenWithPage(ARC_Page page)
	{
		if (IsPanelOpen())
			CloseCurrent();
		s_PendingPage = page;
		GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.ARC_PanelMenu);
	}

	//------------------------------------------------------------------------------------------------
	static void CloseCurrent()
	{
		GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.ARC_PanelMenu);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsPanelOpen()
	{
		return s_Current != null;
	}

	//------------------------------------------------------------------------------------------------
	static ARC_Page GetCurrentPage()
	{
		if (s_Current)
			return s_Current.m_Page;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		s_Current = this;
		m_Page = s_PendingPage;
		s_PendingPage = null;
		if (m_Page)
			m_Page.Build(GetRootWidget());
		// Esc/Backspace: a acao vanilla MenuBack fica ativa com o menu aberto; o contexto ARC_MenuContext nao recebia a tecla.
		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnVanillaMenuBack);
		ARC_Log.Debug("CORE", "PanelMenu opened");
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_Page)
			m_Page.Update(tDelta);
	}

	//------------------------------------------------------------------------------------------------
	//------------------------------------------------------------------------------------------------
	protected void OnVanillaMenuBack(float value = 0, EActionTrigger reason = 0)
	{
		if (m_Page)
			m_Page.OnBack();
		else
			CloseCurrent();
	}

	override void OnMenuClose()
	{
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnVanillaMenuBack);
		if (m_Page)
			m_Page.Destroy();
		m_Page = null;
		if (s_Current == this)
			s_Current = null;
		ARC_Log.Debug("CORE", "PanelMenu closed");
		super.OnMenuClose();
	}
}
