//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Page.c
// Requisitos: CORE-T9 (D-10)
// Classe-base de pagina hospedada pelo ARC_PanelMenu. Navegacao por cursor e por teclado.
//------------------------------------------------------------------------------------------------
class ARC_Page
{
	protected Widget m_wRoot;                               // filho da raiz do menu
	protected ref array<ref ARC_UiButton> m_aButtons = {};
	protected int m_iSelected = 0;

	//------------------------------------------------------------------------------------------------
	void Build(Widget menuRoot) { }

	//------------------------------------------------------------------------------------------------
	void Update(float dt) { }

	//------------------------------------------------------------------------------------------------
	void Destroy()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_aButtons.Clear();
	}

	//------------------------------------------------------------------------------------------------
	void OnButton(string id) { }

	//------------------------------------------------------------------------------------------------
	void OnHover(string id)
	{
		SelectById(id);
	}

	//------------------------------------------------------------------------------------------------
	//! Padrao: cima/baixo movem a selecao entre botoes.
	void OnNavigate(int dx, int dy)
	{
		if (dy != 0)
			Select(m_iSelected + dy);
	}

	//------------------------------------------------------------------------------------------------
	void OnConfirm()
	{
		if (m_iSelected >= 0 && m_iSelected < m_aButtons.Count())
			OnButton(m_aButtons[m_iSelected].m_sId);
	}

	//------------------------------------------------------------------------------------------------
	void OnBack()
	{
		ARC_PanelMenu.CloseCurrent();
	}

	//------------------------------------------------------------------------------------------------
	void OnQuick() { }

	//------------------------------------------------------------------------------------------------
	//! Limita a [0, Count-1] e atualiza o destaque.
	protected void Select(int index)
	{
		int count = m_aButtons.Count();
		if (count == 0)
		{
			m_iSelected = 0;
			return;
		}
		if (index < 0)
			index = 0;
		if (index > count - 1)
			index = count - 1;
		m_iSelected = index;
		foreach (int i, ARC_UiButton b : m_aButtons)
			b.SetHighlighted(i == m_iSelected);
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectById(string id)
	{
		foreach (int i, ARC_UiButton b : m_aButtons)
		{
			if (b.m_sId == id)
			{
				Select(i);
				return;
			}
		}
	}
}
