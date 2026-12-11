//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SquadRosterHud.c
// Requisitos: INF-06-T2, PRG-04-T4 (D-56)
// Lista do esquadrao no canto inferior esquerdo, raiz propria na camada 9500. So le o ARC_SquadRoster
// do INF; nao escreve estado. Atualizada a cada quadro pelo ARC_Input; redesenha so quando m_iVersion
// muda ou quando a lista volta a aparecer. Fora do ARC_Notify (estado, nao mensagem).
//------------------------------------------------------------------------------------------------
class ARC_SquadRosterHud
{
	protected static Widget s_wRoot;
	protected static TextWidget s_wHeader;
	protected static ref array<TextWidget> s_aLines;
	protected static bool s_bShown;
	protected static ARC_SquadRoster s_DrawnRoster;   // referencia nao dona: so para detectar troca de objeto
	protected static int s_iDrawnVersion = -1;

	protected static const int ROOT_SORT = 9500;
	protected static const int MAX_LINES = 12;
	protected static const float MARGIN_LEFT = 24;
	protected static const float MARGIN_BOTTOM = 160;
	protected static const float LINE_H = 22;
	protected static const float HEADER_H = 26;
	protected static const float LINE_W = 480;
	protected static const int HEADER_FONT = 18;
	protected static const int LINE_FONT = 16;

	//------------------------------------------------------------------------------------------------
	//! Chamado a cada quadro pelo ARC_Input.Update (logo depois do ARC_WorldMarker).
	static void Update()
	{
		ARC_SquadRoster roster = FindVisibleRoster();
		if (!roster)
		{
			Hide();
			return;
		}
		EnsureWidgets();
		if (!s_wRoot)
			return;
		if (!s_bShown)
		{
			// Voltou a aparecer: forca redesenho, o texto antigo pode estar defasado.
			s_wRoot.SetVisible(true);
			s_bShown = true;
			s_DrawnRoster = null;
		}
		if (roster == s_DrawnRoster && roster.m_iVersion == s_iDrawnVersion)
			return;
		Draw(roster);
	}

	//------------------------------------------------------------------------------------------------
	//! Esconde sem destruir. Nulo quando a lista nao deve aparecer.
	protected static ARC_SquadRoster FindVisibleRoster()
	{
		ARC_Runtime rt = ARC_Runtime.Get();
		ARC_Core core = ARC_Core.Get();
		if (!rt || !core || !core.IsRunning())
			return null;
		if (!rt.GetSettings().assists.squadRoster)
			return null;
		// A loja herdada ocupa a esquerda da tela: a lista some enquanto ela estiver aberta.
		ARC_ShopModule shop = ARC_ShopModule.Cast(rt.FindGlobal("SHP"));
		if (shop && shop.IsShopOpen())
			return null;
		ARC_SquadCommandModule inf = core.GetCommand();
		if (!inf)
			return null;
		ARC_SquadRoster roster = inf.GetRoster();
		if (!roster || roster.m_aLines.Count() == 0)
			return null;
		return roster;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Hide()
	{
		if (s_bShown && s_wRoot)
			s_wRoot.SetVisible(false);
		s_bShown = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Cria a raiz e os widgets uma vez. Ancora no canto inferior esquerdo; as posicoes crescem para cima.
	protected static void EnsureWidgets()
	{
		if (s_wRoot)
			return;
		s_wRoot = ARC_UiKit.MakeRootFrame(ROOT_SORT);
		if (!s_wRoot)
			return;
		s_wHeader = ARC_UiKit.MakeText(s_wRoot, ROOT_SORT + 1, 0, 1, 0, 1, MARGIN_LEFT, -MARGIN_BOTTOM, HEADER_FONT, LINE_W, HEADER_H);
		if (s_wHeader)
			s_wHeader.SetColor(Color.FromInt(ARC_UiKit.COLOR_FRIENDLY));
		s_aLines = new array<TextWidget>();
		for (int i = 0; i < MAX_LINES; i++)
		{
			TextWidget t = ARC_UiKit.MakeText(s_wRoot, ROOT_SORT + 1, 0, 1, 0, 1, MARGIN_LEFT, -MARGIN_BOTTOM, LINE_FONT, LINE_W, LINE_H);
			t.SetVisible(false);
			s_aLines.Insert(t);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Texto e posicao de cada linha. Linha 0 e a do topo; a ultima fica mais perto da margem inferior.
	protected static void Draw(ARC_SquadRoster roster)
	{
		int n = roster.m_aLines.Count();
		if (n > MAX_LINES)
			n = MAX_LINES;

		if (s_wHeader)
		{
			s_wHeader.SetText(string.Format(ARC_Loc.T("roster.header"), roster.m_iAlive, roster.m_iTotal));
			FrameSlot.SetPos(s_wHeader, MARGIN_LEFT, -(MARGIN_BOTTOM + n * LINE_H));
		}

		for (int i = 0; i < MAX_LINES; i++)
		{
			TextWidget t = s_aLines[i];
			if (!t)
				continue;
			if (i >= n)
			{
				t.SetVisible(false);
				continue;
			}
			ARC_RosterLine line = roster.m_aLines[i];
			string text = line.m_sName + " — " + ARC_Loc.T(ARC_ContentCatalog.RoleLocKey(line.m_eRole));
			int color = ARC_UiKit.COLOR_TEXT;
			if (line.m_bPlayer)
			{
				text = text + ARC_Loc.T("roster.you");
				color = ARC_UiKit.COLOR_BUTTON_HL;
			}
			t.SetText(text);
			t.SetColor(Color.FromInt(color));
			FrameSlot.SetPos(t, MARGIN_LEFT, -(MARGIN_BOTTOM + (n - 1 - i) * LINE_H));
			t.SetVisible(true);
		}

		s_DrawnRoster = roster;
		s_iDrawnVersion = roster.m_iVersion;
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado pelo INF no Shutdown, como o marcador.
	static void Destroy()
	{
		if (s_wRoot)
			s_wRoot.RemoveFromHierarchy();
		s_wRoot = null;
		s_wHeader = null;
		s_aLines = null;
		s_bShown = false;
		s_DrawnRoster = null;
		s_iDrawnVersion = -1;
	}
}
