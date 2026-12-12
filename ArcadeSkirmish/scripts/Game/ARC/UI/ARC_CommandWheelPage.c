//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_CommandWheelPage.c
// Requisitos: INF-03-T2 (D-14: selecao por direcao, pronta para o controle na Fase 3), INF-03-T8 (D-55)
// Roda com menu principal (11 entradas) e submenus (formacao, modo de combate, veiculo), sem fundo de tela cheia.
// O alvo foi calculado ao apertar T e continua o mesmo ao trocar de menu.
//------------------------------------------------------------------------------------------------
class ARC_Wheel
{
	//------------------------------------------------------------------------------------------------
	//! Indice do setor (0..count-1) para o vetor (dx, dy) em pixels de tela, com y para baixo.
	//! Setor i centrado no angulo -90 + i * 360/count graus (0 = topo, sentido horario), mesma geometria dos botoes.
	//! Retorna -1 se o vetor for menor que deadZone (nada muda a selecao).
	static int IndexFromAngle(float dx, float dy, int count, float deadZone)
	{
		if (dx * dx + dy * dy < deadZone * deadZone)
			return -1;
		float step = 360.0 / count;                       // float: 360 / count seria divisao inteira
		float deg = Math.Atan2(dy, dx) * Math.RAD2DEG;    // -180..180, 0 = direita, 90 = baixo
		float rel = deg + 90 + step * 0.5;                // 0 passa a ser o inicio do setor 0
		while (rel < 0)
			rel += 360;
		while (rel >= 360)
			rel -= 360;
		int idx = Math.Floor(rel / step);
		if (idx >= count)
			idx = count - 1;
		return idx;
	}

	//------------------------------------------------------------------------------------------------
	//! Teste de mesa do INF-03-T2 e T8 (log, uma vez por sessao, com debugging.enabled).
	static void SelfTest()
	{
		ARC_Log.Debug("INF", string.Format("Wheel self-test: (0,-100)=%1 (100,0)=%2 (0,100)=%3 (-100,0)=%4 (10,10)=%5",
			IndexFromAngle(0, -100, 7, 40), IndexFromAngle(100, 0, 7, 40), IndexFromAngle(0, 100, 7, 40),
			IndexFromAngle(-100, 0, 7, 40), IndexFromAngle(10, 10, 7, 40)));
		ARC_Log.Debug("INF", string.Format("Wheel self-test 11/5 (esperado 0 3 8 0): %1 %2 %3 %4",
			IndexFromAngle(0, -100, 11, 40), IndexFromAngle(100, 0, 11, 40),
			IndexFromAngle(-100, 0, 11, 40), IndexFromAngle(0, -100, 5, 40)));
	}
}

//------------------------------------------------------------------------------------------------
enum ARC_EWheelMenu
{
	MAIN,
	FORMATION,
	COMBAT,
	VEHICLE,
	FIRE        // E11 (INF-03-T12): apoio de fogo (ART)
}

//------------------------------------------------------------------------------------------------
class ARC_WheelEntry
{
	string m_sLabelKey;          // chave ARC_Loc
	ARC_ECommand m_eCommand;     // NONE para abrir submenu ou voltar
	int m_iParam = -1;           // formacao ou modo de combate
	ARC_EWheelMenu m_eSubmenu;   // usado quando m_eCommand == NONE e m_bOpensSubmenu
	bool m_bOpensSubmenu;
	bool m_bBack;
	bool m_bAvailable = true;
	bool m_bCurrent;             // formacao ou modo de combate em vigor (marcado com "● ")
	int m_iFire = -1;            // E11: acao de apoio de fogo (FIRE_*), -1 = nao e de apoio
	string m_sLabel;             // E11: rotulo ja pronto (sobrepoe m_sLabelKey)
}

//------------------------------------------------------------------------------------------------
class ARC_CommandWheelPage : ARC_Page
{
	protected static const float MAIN_RADIUS = 300;
	protected static const float MAIN_BTN_W = 180;
	protected static const float MAIN_BTN_H = 44;
	protected static const int MAIN_FONT = 18;
	protected static const float SUB_RADIUS = 170;
	protected static const float SUB_BTN_W = 190;
	protected static const float SUB_BTN_H = 48;
	protected static const int SUB_FONT = 20;
	protected static const float DEAD_ZONE = 40;
	protected static ref array<int> s_aLastIndex;   // ultimo indice usado em cada menu (4 posicoes)
	protected static bool s_bSelfTestDone;

	protected Widget m_wMenuRoot;
	protected ARC_Squad m_Squad;
	protected ref ARC_AimResult m_Aim;
	protected ARC_EWheelMenu m_eMenu;
	protected ref array<ref ARC_WheelEntry> m_aEntries = {};
	protected ref array<ref ARC_UiButton> m_aWheel = {};
	protected ref ARC_UiButton m_ClickCatcher;
	protected int m_iSel;
	protected bool m_bFireOnly;     // E11 (QT-16): roda so de apoio, quando o jogador nao pode comandar

	protected static const int FIRE_AIM = 0;
	protected static const int FIRE_MAP = 1;
	protected static const int FIRE_DEBUG_DIST = 2;
	protected static const int FIRE_DEBUG_SIM = 3;
	protected static const int MENU_COUNT = 5;

	//------------------------------------------------------------------------------------------------
	void ARC_CommandWheelPage(ARC_Squad squad, ARC_AimResult aim, ARC_EWheelMenu menu = ARC_EWheelMenu.MAIN, bool fireOnly = false)
	{
		m_Squad = squad;
		m_Aim = aim;
		m_eMenu = menu;
		m_bFireOnly = fireOnly;
		if (fireOnly)
			m_eMenu = ARC_EWheelMenu.FIRE;
	}

	//------------------------------------------------------------------------------------------------
	protected static void EnsureLast()
	{
		if (s_aLastIndex)
			return;
		s_aLastIndex = {};
		for (int i = 0; i < MENU_COUNT; i++)
			s_aLastIndex.Insert(0);
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_WheelEntry CmdEntry(ARC_SquadCommandModule inf, ARC_ECommand c, int param = -1)
	{
		ARC_WheelEntry e = new ARC_WheelEntry();
		e.m_eCommand = c;
		e.m_iParam = param;
		e.m_sLabelKey = "cmd." + ARC_SquadCommandModule.CommandKey(c);
		e.m_bAvailable = inf && inf.IsAvailable(c, m_Aim);
		return e;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_WheelEntry SubEntry(string key, ARC_EWheelMenu sub)
	{
		ARC_WheelEntry e = new ARC_WheelEntry();
		e.m_sLabelKey = key;
		e.m_bOpensSubmenu = true;
		e.m_eSubmenu = sub;
		return e;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_WheelEntry BackEntry()
	{
		ARC_WheelEntry e = new ARC_WheelEntry();
		e.m_sLabelKey = "cmd.back";
		e.m_bBack = true;
		return e;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddFormation(ARC_SquadCommandModule inf, int f, int current)
	{
		ARC_WheelEntry e = CmdEntry(inf, ARC_ECommand.FORMATION, f);
		e.m_sLabelKey = ARC_SquadCommandModule.FormationKey(f);
		e.m_bCurrent = (f == current);
		m_aEntries.Insert(e);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddCombat(ARC_SquadCommandModule inf, int m, int current)
	{
		ARC_WheelEntry e = CmdEntry(inf, ARC_ECommand.COMBAT_MODE, m);
		e.m_sLabelKey = ARC_SquadCommandModule.CombatModeKey(m);
		e.m_bCurrent = (m == current);
		m_aEntries.Insert(e);
	}

	//------------------------------------------------------------------------------------------------
	//! E11 (INF-03-T12): entrada de apoio de fogo. Indisponivel: cinza, com o motivo no rotulo.
	protected ARC_WheelEntry FireEntry(ARC_FireSupportModule art, int action, int param, string label, bool showReason)
	{
		ARC_WheelEntry e = new ARC_WheelEntry();
		e.m_iFire = action;
		e.m_iParam = param;
		e.m_sLabel = label;
		string reason = "";
		if (art)
			reason = art.UnavailableReason();
		else
			reason = ARC_Loc.T("art.no_team");
		e.m_bAvailable = reason.IsEmpty();
		if (!e.m_bAvailable && showReason)
			e.m_sLabel = reason;
		return e;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildFireEntries()
	{
		ARC_FireSupportModule art = null;
		if (ARC_Core.Get())
			art = ARC_Core.Get().GetFireSupport();
		int ammo = 0;
		if (art)
			ammo = art.GetPlayerAmmo();
		m_aEntries.Insert(FireEntry(art, FIRE_AIM, -1, string.Format(ARC_Loc.T("art.fire_aim"), ammo), true));
		m_aEntries.Insert(FireEntry(art, FIRE_MAP, -1, ARC_Loc.T("art.fire_map"), false));
		// Prova S5 (ART-02-T0): comando de teste, so com debugging.enabled.
		if (ARC_Runtime.Get().GetConfig().debugging.enabled)
		{
			m_aEntries.Insert(FireEntry(art, FIRE_DEBUG_DIST, 1200, string.Format(ARC_Loc.T("art.debug_fire"), 1200), false));
			m_aEntries.Insert(FireEntry(art, FIRE_DEBUG_DIST, 2500, string.Format(ARC_Loc.T("art.debug_fire"), 2500), false));
			m_aEntries.Insert(FireEntry(art, FIRE_DEBUG_DIST, 4000, string.Format(ARC_Loc.T("art.debug_fire"), 4000), false));
			ARC_WheelEntry sim = new ARC_WheelEntry();
			sim.m_iFire = FIRE_DEBUG_SIM;
			sim.m_sLabel = ARC_Loc.T("art.debug_sim");
			sim.m_bAvailable = art != null;
			m_aEntries.Insert(sim);
		}
		if (!m_bFireOnly)
			m_aEntries.Insert(BackEntry());
	}

	//------------------------------------------------------------------------------------------------
	//! Monta a lista de entradas do menu atual (ordem = sentido horario a partir do topo).
	protected void BuildEntries(ARC_SquadCommandModule inf)
	{
		m_aEntries.Clear();
		if (m_eMenu == ARC_EWheelMenu.MAIN)
		{
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.FOLLOW));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.HOLD));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.ATTACK));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.SUPPRESS));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.GET_IN));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.GET_OUT));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.REGROUP));
			m_aEntries.Insert(SubEntry("cmd.menu_formation", ARC_EWheelMenu.FORMATION));
			m_aEntries.Insert(SubEntry("cmd.menu_combat", ARC_EWheelMenu.COMBAT));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.HEAL));
			m_aEntries.Insert(SubEntry("cmd.menu_vehicle", ARC_EWheelMenu.VEHICLE));
			if (ARC_Core.Get() && ARC_Core.Get().GetFireSupport())
				m_aEntries.Insert(SubEntry("cmd.menu_fire", ARC_EWheelMenu.FIRE));   // E11 (INF-03-T12)
		}
		else if (m_eMenu == ARC_EWheelMenu.FIRE)
		{
			BuildFireEntries();
		}
		else if (m_eMenu == ARC_EWheelMenu.FORMATION)
		{
			int curF = -1;
			if (inf)
				curF = inf.GetPlayerFormation();
			AddFormation(inf, SCR_EAIGroupFormation.Wedge, curF);
			AddFormation(inf, SCR_EAIGroupFormation.Line, curF);
			AddFormation(inf, SCR_EAIGroupFormation.Column, curF);
			AddFormation(inf, SCR_EAIGroupFormation.StaggeredColumn, curF);
			m_aEntries.Insert(BackEntry());
		}
		else if (m_eMenu == ARC_EWheelMenu.COMBAT)
		{
			int curM = -1;
			if (inf)
				curM = inf.GetPlayerCombatMode();
			AddCombat(inf, EAIGroupCombatMode.FIRE_AT_WILL, curM);
			AddCombat(inf, EAIGroupCombatMode.HOLD_FIRE, curM);
			AddCombat(inf, EAIGroupCombatMode.RETURN_FIRE, curM);
			m_aEntries.Insert(BackEntry());
		}
		else
		{
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.GET_IN_TARGET));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.DISMOUNT_NOW));
			m_aEntries.Insert(CmdEntry(inf, ARC_ECommand.UNFLIP));
			m_aEntries.Insert(BackEntry());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string MenuTitle()
	{
		if (m_eMenu == ARC_EWheelMenu.FORMATION)
			return ARC_Loc.T("cmd.title_formation");
		if (m_eMenu == ARC_EWheelMenu.COMBAT)
			return ARC_Loc.T("cmd.title_combat");
		if (m_eMenu == ARC_EWheelMenu.VEHICLE)
			return ARC_Loc.T("cmd.title_vehicle");
		if (m_eMenu == ARC_EWheelMenu.FIRE)
			return ARC_Loc.T("cmd.title_fire");
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Selecao inicial: entrada m_bCurrent num submenu; senao o ultimo usado no menu.
	protected int InitialSel()
	{
		EnsureLast();
		if (m_eMenu != ARC_EWheelMenu.MAIN)
		{
			foreach (int k, ARC_WheelEntry e : m_aEntries)
			{
				if (e.m_bCurrent)
					return k;
			}
		}
		int last = s_aLastIndex[m_eMenu];
		if (last < 0 || last >= m_aEntries.Count())
			last = 0;
		return last;
	}

	//------------------------------------------------------------------------------------------------
	override void Build(Widget menuRoot)
	{
		m_wMenuRoot = menuRoot;
		ARC_Core core = ARC_Core.Get();
		m_wRoot = ARC_UiKit.MakeFrame(menuRoot, 1);
		if (!m_wRoot || !core)
			return;
		ARC_SquadCommandModule inf = core.GetCommand();
		if (!s_bSelfTestDone)
		{
			s_bSelfTestDone = true;
			ARC_Wheel.SelfTest();
		}
		BuildEntries(inf);

		bool isMain = (m_eMenu == ARC_EWheelMenu.MAIN);
		float radius = SUB_RADIUS;
		float btnW = SUB_BTN_W;
		float btnH = SUB_BTN_H;
		int font = SUB_FONT;
		if (isMain)
		{
			radius = MAIN_RADIUS;
			btnW = MAIN_BTN_W;
			btnH = MAIN_BTN_H;
			font = MAIN_FONT;
		}

		WorkspaceWidget ws = GetGame().GetWorkspace();
		float w = ws.DPIUnscale(ws.GetWidth());
		float h = ws.DPIUnscale(ws.GetHeight());
		float cx = w * 0.5;
		float cy = h * 0.5;

		// Clique em qualquer lugar executa a entrada selecionada (atras dos botoes da roda).
		m_ClickCatcher = ARC_UiKit.MakeButton(m_wRoot, 1, 0, 0, w, h, "", "any", this);
		if (m_ClickCatcher && m_ClickCatcher.m_wBg)
			m_ClickCatcher.m_wBg.SetColor(Color.FromInt(ARC_UiKit.COLOR_TRANSPARENT));

		int count = m_aEntries.Count();
		float step = 360.0 / count;
		for (int i = 0; i < count; i++)
		{
			ARC_WheelEntry en = m_aEntries[i];
			float ang = (-90 + i * step) * Math.DEG2RAD;
			float bx = cx + Math.Cos(ang) * radius - btnW * 0.5;
			float by = cy + Math.Sin(ang) * radius - btnH * 0.5;
			string label = en.m_sLabel;
			if (label.IsEmpty())
				label = ARC_Loc.T(en.m_sLabelKey);
			if (en.m_bCurrent)
				label = "● " + label;
			ARC_UiButton b = ARC_UiKit.MakeButton(m_wRoot, 4, bx, by, btnW, btnH, label, "w" + i.ToString(), this);
			if (b)
			{
				if (b.m_wText)
					b.m_wText.SetExactFontSize(font);
				b.SetEnabled(en.m_bAvailable);
			}
			m_aWheel.Insert(b);
		}

		float rectH = 70;
		float sumY = cy;
		if (!isMain)
		{
			rectH = 100;
			sumY = cy + 20;
		}
		ARC_UiKit.MakeRect(m_wRoot, 3, 0, 0, 0.5, 0.5, cx, cy, 260, rectH, ARC_UiKit.COLOR_PANEL);
		if (!isMain)
		{
			TextWidget title = ARC_UiKit.MakeText(m_wRoot, 4, 0, 0, 0.5, 0.5, cx, cy - 22, 20, 250, 30);
			if (title)
			{
				FrameSlot.SetSizeToContent(title, true);
				title.SetText(MenuTitle());
			}
		}
		TextWidget summary = ARC_UiKit.MakeText(m_wRoot, 4, 0, 0, 0.5, 0.5, cx, sumY, 18, 250, 60);
		if (summary)
		{
			FrameSlot.SetSizeToContent(summary, true);
			summary.SetText(TargetSummary());
		}
		string hintKey = "cmd.keys_hint";
		if (!isMain)
			hintKey = "cmd.keys_hint_sub";
		TextWidget hint = ARC_UiKit.MakeText(m_wRoot, 4, 0, 0, 0.5, 0, cx, cy + radius + btnH, 16, 500, 24);
		if (hint)
		{
			FrameSlot.SetSizeToContent(hint, true);
			hint.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
			hint.SetText(ARC_Loc.T(hintKey));
		}
		SetSel(InitialSel());
	}

	//------------------------------------------------------------------------------------------------
	protected string TargetSummary()
	{
		if (!m_Aim)
			return "";
		int d = Math.Round(m_Aim.m_fDistance);
		if (!m_Aim.m_bHit)
			return string.Format(ARC_Loc.T("cmd.target_far"), d);
		if (m_Aim.m_Vehicle)
			return string.Format(ARC_Loc.T("cmd.target_vehicle"), d);
		return string.Format(ARC_Loc.T("cmd.target_point"), d);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetSel(int i)
	{
		int count = m_aEntries.Count();
		if (count == 0)
		{
			m_iSel = 0;
			return;
		}
		m_iSel = (i % count + count) % count;
		foreach (int k, ARC_UiButton b : m_aWheel)
		{
			if (b)
				b.SetHighlighted(k == m_iSel);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RememberSel()
	{
		EnsureLast();
		s_aLastIndex[m_eMenu] = m_iSel;
	}

	//------------------------------------------------------------------------------------------------
	//! Troca de menu sem fechar: destroi os widgets e monta de novo (o alvo m_Aim e o mesmo).
	protected void ShowMenu(ARC_EWheelMenu m)
	{
		RememberSel();
		Widget root = m_wMenuRoot;
		Destroy();
		m_eMenu = m;
		Build(root);
	}

	//------------------------------------------------------------------------------------------------
	//! Selecao pela direcao do cursor em relacao ao centro (pixels reais; zona morta escalada pelo DPI).
	override void Update(float dt)
	{
		int count = m_aEntries.Count();
		if (count == 0)
			return;
		WorkspaceWidget ws = GetGame().GetWorkspace();
		int mx;
		int my;
		WidgetManager.GetMousePos(mx, my);
		float dx = mx - ws.GetWidth() * 0.5;
		float dy = my - ws.GetHeight() * 0.5;
		int i = ARC_Wheel.IndexFromAngle(dx, dy, count, ws.DPIScale(DEAD_ZONE));
		if (i >= 0 && i != m_iSel)
			SetSel(i);
	}

	//------------------------------------------------------------------------------------------------
	protected void ExecuteSelected()
	{
		if (m_iSel < 0 || m_iSel >= m_aEntries.Count())
			return;
		ARC_WheelEntry en = m_aEntries[m_iSel];
		if (en.m_bBack)
		{
			ShowMenu(ARC_EWheelMenu.MAIN);
			return;
		}
		if (en.m_bOpensSubmenu)
		{
			ShowMenu(en.m_eSubmenu);
			return;
		}
		if (!en.m_bAvailable)
			return;   // indisponivel: a roda continua aberta
		if (en.m_iFire >= 0)
		{
			ExecuteFire(en);
			return;
		}
		ARC_SquadCommandModule inf = ARC_Core.Get().GetCommand();
		if (!inf)
			return;
		RememberSel();
		ARC_AimResult aim = m_Aim;
		ARC_ECommand c = en.m_eCommand;
		int param = en.m_iParam;
		ARC_PanelMenu.CloseCurrent();
		inf.Execute(c, aim, true, param);
	}

	//------------------------------------------------------------------------------------------------
	//! E11 (ART-02): pedido de fogo. A roda fecha antes (o mapa abre por cima do jogo).
	protected void ExecuteFire(ARC_WheelEntry en)
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		ARC_FireSupportModule art = core.GetFireSupport();
		if (!art)
			return;
		RememberSel();
		ARC_AimResult aim = m_Aim;
		int action = en.m_iFire;
		int param = en.m_iParam;
		ARC_PanelMenu.CloseCurrent();
		if (action == FIRE_AIM)
		{
			if (aim)
				art.RequestFire(aim.m_vPos, false);
		}
		else if (action == FIRE_MAP)
		{
			art.GetMap().ArmAndOpen();
		}
		else if (action == FIRE_DEBUG_DIST)
		{
			if (aim)
				art.DebugFireAtDistance(aim.m_vPos, param);
		}
		else if (action == FIRE_DEBUG_SIM)
		{
			if (aim)
				art.DebugSimulatedShell(aim.m_vPos);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnButton(string id)
	{
		if (id.IndexOf("w") == 0)
			SetSel(id.Substring(1, id.Length() - 1).ToInt());
		ExecuteSelected();
	}

	//------------------------------------------------------------------------------------------------
	override void OnHover(string id) { }

	//------------------------------------------------------------------------------------------------
	override void OnNavigate(int dx, int dy)
	{
		if (dx != 0)
			SetSel(m_iSel + dx);
	}

	//------------------------------------------------------------------------------------------------
	override void OnConfirm()
	{
		ExecuteSelected();
	}

	//------------------------------------------------------------------------------------------------
	//! Backspace/Esc: no submenu volta ao principal; no principal fecha.
	override void OnBack()
	{
		if (m_eMenu != ARC_EWheelMenu.MAIN && !m_bFireOnly)
		{
			ShowMenu(ARC_EWheelMenu.MAIN);
			return;
		}
		super.OnBack();
	}

	//------------------------------------------------------------------------------------------------
	override void Destroy()
	{
		m_aWheel.Clear();
		m_aEntries.Clear();
		m_ClickCatcher = null;
		super.Destroy();
	}
}
