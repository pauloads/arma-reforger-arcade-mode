//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SwapPage.c
// Requisitos: TRC-01-T3 (D-10), TRC-05-T1/T2 (contagem e espera do reforco)
// Tela de troca: plano tatico (setores coloridos, local da morte, aliados numerados; nenhum inimigo) e lista.
// Enter = assumir; Espaco = mais proximo da frente; Backspace nao fecha (o jogador esta morto).
//------------------------------------------------------------------------------------------------
class ARC_SwapPage : ARC_Page
{
	protected static const float PLANE = 640;
	protected static const float PLANE_LEFT = 60;
	protected static const float LIST_W = 480;
	protected static const float LIST_GAP = 60;
	protected static const float ROW_H = 34;
	protected static const int MAX_ROWS = 12;
	protected static const float DOT = 18;
	protected static const float DOT_SEL = 26;
	protected static const float REFRESH_SEC = 1.0;
	protected static const float CANNOT_CLOSE_SEC = 2.0;

	protected float m_fPlaneX;
	protected float m_fPlaneY;
	protected float m_fListX;
	protected float m_fListY;
	protected float m_fRefreshAccum;
	protected float m_fCannotCloseLeft;
	protected IEntity m_Selected;

	protected ref array<IEntity> m_aShown = {};                  // candidatos mostrados (mesma ordem dos numeros)
	protected ref array<Widget> m_aDynamic = {};                 // widgets reconstruidos a cada atualizacao
	protected ref array<ref ARC_UiButton> m_aDynButtons = {};
	protected TextWidget m_wCountdown;
	protected TextWidget m_wMessage;
	protected ref array<ref ARC_UiButton> m_aFixedButtons = {};

	//------------------------------------------------------------------------------------------------
	override void Build(Widget menuRoot)
	{
		ARC_Core core = ARC_Core.Get();
		m_wRoot = ARC_UiKit.MakeFrame(menuRoot, 1);
		if (!m_wRoot || !core)
			return;
		WorkspaceWidget ws = GetGame().GetWorkspace();
		float screenH = ws.DPIUnscale(ws.GetHeight());
		m_fPlaneX = PLANE_LEFT;
		m_fPlaneY = (screenH - PLANE) * 0.5;
		m_fListX = PLANE_LEFT + PLANE + LIST_GAP;
		m_fListY = m_fPlaneY;

		ImageWidget bg = ARC_UiKit.MakeRect(m_wRoot, 1, 0, 0, 0, 0, 0, 0, 0, 0, ARC_UiKit.COLOR_PANEL);
		if (bg)
		{
			FrameSlot.SetAnchorMin(bg, 0, 0);
			FrameSlot.SetAnchorMax(bg, 1, 1);
			FrameSlot.SetOffsets(bg, 0, 0, 0, 0);
		}
		ARC_UiKit.MakeRect(m_wRoot, 2, 0, 0, 0, 0, m_fPlaneX, m_fPlaneY, PLANE, PLANE, 0xE0080A0C);
		BuildSectors(core);

		TextWidget title = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, m_fListX, m_fListY, 32, LIST_W, 44);
		if (title)
			title.SetText(ARC_Loc.T("swap.title"));
		TextWidget sub = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, m_fListX, m_fListY + 46, 20, LIST_W, 30);
		if (sub)
		{
			sub.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
			sub.SetText(ARC_Loc.T("swap.subtitle"));
		}
		m_wCountdown = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, m_fListX, m_fListY + 100, 22, LIST_W, 60);
		if (m_wCountdown)
			m_wCountdown.SetColor(Color.FromInt(ARC_UiKit.COLOR_WARN));

		float by = m_fListY + 100 + MAX_ROWS * ROW_H + 20;
		ARC_UiButton take = ARC_UiKit.MakeButton(m_wRoot, 4, m_fListX, by, 220, 48, ARC_Loc.T("swap.take"), "take", this);
		ARC_UiButton front = ARC_UiKit.MakeButton(m_wRoot, 4, m_fListX + 240, by, 240, 48, ARC_Loc.T("swap.nearest_front"), "front", this);
		if (take)
			m_aFixedButtons.Insert(take);
		if (front)
			m_aFixedButtons.Insert(front);

		TextWidget hint = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, m_fListX, by + 60, 16, LIST_W, 24);
		if (hint)
		{
			hint.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
			hint.SetText(ARC_Loc.T("swap.keys_hint"));
		}
		m_wMessage = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, m_fListX, by + 90, 20, LIST_W, 30);
		if (m_wMessage)
			m_wMessage.SetColor(Color.FromInt(ARC_UiKit.COLOR_WARN));

		Rebuild();
	}

	//------------------------------------------------------------------------------------------------
	//! Mundo -> plano, norte para cima.
	protected void ToPlane(vector p, out float px, out float py)
	{
		ARC_SectorGrid grid = ARC_Core.Get().GetGrid();
		vector c = grid.GetCenter();
		float r = Math.Max(grid.GetRadius(), 1);
		px = m_fPlaneX + (p[0] - (c[0] - r)) / (2 * r) * PLANE;
		py = m_fPlaneY + ((c[2] + r) - p[2]) / (2 * r) * PLANE;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildSectors(ARC_Core core)
	{
		ARC_SectorGrid grid = core.GetGrid();
		ARC_SkirmishSetup setup = core.GetActiveSetup();
		if (!grid || !setup || grid.Count() == 0)
			return;
		float scale = PLANE / (2 * Math.Max(grid.GetRadius(), 1));
		float side = Math.Max(2, grid.GetCellSize() * scale - 2);
		for (int i = 0; i < grid.Count(); i++)
		{
			ARC_Sector s = grid.GetSector(i);
			int color = 0x50E2B84A;                    // disputado
			if (s.m_sOwner == setup.playerFaction)
				color = 0x504A90E2;
			else if (s.m_sOwner == setup.enemyFaction)
				color = 0x50E24A4A;
			float px;
			float py;
			ToPlane(s.m_vCenter, px, py);
			ARC_UiKit.MakeRect(m_wRoot, 3, 0, 0, 0.5, 0.5, px, py, side, side, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Reconstroi a parte dinamica (local da morte, pontos e linhas), mantendo a selecao pelo personagem.
	protected void Rebuild()
	{
		ClearDynamic();
		ARC_Core core = ARC_Core.Get();
		ARC_BodySwapModule trc = core.GetBodySwap();
		if (!trc)
			return;

		float dx;
		float dy;
		ToPlane(trc.GetDeathPos(), dx, dy);
		TextWidget x = ARC_UiKit.MakeText(m_wRoot, 5, 0, 0, 0.5, 0.5, dx, dy, 24, 30, 30);
		if (x)
		{
			FrameSlot.SetSizeToContent(x, true);
			x.SetColor(Color.FromInt(ARC_UiKit.COLOR_ENEMY));
			x.SetText("X");
			m_aDynamic.Insert(x);
		}

		m_aShown.Clear();
		foreach (IEntity e : trc.GetCandidates())
		{
			if (e && m_aShown.Count() < MAX_ROWS)
				m_aShown.Insert(e);
		}
		if (m_aShown.Find(m_Selected) < 0)
		{
			m_Selected = null;
			if (!m_aShown.IsEmpty())
				m_Selected = m_aShown[0];
		}

		ARC_DirectorModule director = core.GetDirector();
		foreach (int i, IEntity c : m_aShown)
		{
			bool sel = c == m_Selected;
			float size = DOT;
			if (sel)
				size = DOT_SEL;
			float px;
			float py;
			ToPlane(c.GetOrigin(), px, py);
			ARC_UiButton dot = ARC_UiKit.MakeButton(m_wRoot, 6, px - size * 0.5, py - size * 0.5, size, size, (i + 1).ToString(), "c" + i.ToString(), this);
			if (dot)
			{
				if (dot.m_wText)
					dot.m_wText.SetExactFontSize(14);
				dot.SetHighlighted(sel);
				m_aDynButtons.Insert(dot);
			}

			float ry = m_fListY + 100 + i * ROW_H;
			ARC_UiButton row = ARC_UiKit.MakeButton(m_wRoot, 4, m_fListX, ry, LIST_W, ROW_H - 4, LineText(i, c, trc, director), "row" + i.ToString(), this);
			if (row)
			{
				if (row.m_wText)
					row.m_wText.SetExactFontSize(18);
				row.SetHighlighted(sel);
				m_aDynButtons.Insert(row);
			}
		}
		UpdateCountdown();
	}

	//------------------------------------------------------------------------------------------------
	//! "<n>. <funcao> — <distancia> m — Esq. <id>< — em veiculo>"
	protected string LineText(int i, IEntity c, ARC_BodySwapModule trc, ARC_DirectorModule director)
	{
		ARC_Core core = ARC_Core.Get();
		ARC_ERole role = ARC_ERole.OTHER;
		EntityPrefabData pd = c.GetPrefabData();
		if (pd)
			role = core.GetContent().ClassifyPrefab(pd.GetPrefabName());
		string text = string.Format("%1. %2 — %3 m", i + 1, ARC_Loc.T(ARC_ContentCatalog.RoleLocKey(role)), Math.Round(ARC_Util.DistXZ(c.GetOrigin(), trc.GetDeathPos())));
		ARC_Squad sq;
		if (director)
			sq = director.FindSquadOf(c);
		if (sq)
			text += " — " + ARC_Loc.T("swap.squad") + " " + sq.m_iId.ToString();
		ChimeraCharacter ch = ChimeraCharacter.Cast(c);
		if (ch && ch.IsInVehicle())
			text += ARC_Loc.T("swap.in_vehicle");
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearDynamic()
	{
		foreach (Widget w : m_aDynamic)
		{
			if (w)
				w.RemoveFromHierarchy();
		}
		m_aDynamic.Clear();
		foreach (ARC_UiButton b : m_aDynButtons)
		{
			if (!b)
				continue;
			if (b.m_wButton)
				b.m_wButton.RemoveFromHierarchy();
			if (b.m_wText)
				b.m_wText.RemoveFromHierarchy();
			if (b.m_wBg)
				b.m_wBg.RemoveFromHierarchy();
		}
		m_aDynButtons.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateCountdown()
	{
		if (!m_wCountdown)
			return;
		ARC_BodySwapModule trc = ARC_Core.Get().GetBodySwap();
		if (!trc || trc.GetState() != ARC_ESwapState.WAITING_REINFORCE)
		{
			m_wCountdown.SetText("");
			return;
		}
		if (trc.IsReinforceDelayed())
			m_wCountdown.SetText(ARC_Loc.T("swap.reinforce_delayed"));
		else
			m_wCountdown.SetText(string.Format(ARC_Loc.T("swap.reinforce_countdown"), Math.Ceil(trc.ReinforceSecondsLeft())));
	}

	//------------------------------------------------------------------------------------------------
	override void Update(float dt)
	{
		m_fRefreshAccum += dt;
		if (m_fRefreshAccum >= REFRESH_SEC)
		{
			m_fRefreshAccum = 0;
			Rebuild();
		}
		else
			UpdateCountdown();

		if (m_fCannotCloseLeft > 0)
		{
			m_fCannotCloseLeft -= dt;
			if (m_fCannotCloseLeft <= 0 && m_wMessage)
				m_wMessage.SetText("");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectEntity(IEntity e)
	{
		if (!e || e == m_Selected)
			return;
		m_Selected = e;
		Rebuild();
	}

	//------------------------------------------------------------------------------------------------
	override void OnButton(string id)
	{
		ARC_BodySwapModule trc = ARC_Core.Get().GetBodySwap();
		if (!trc)
			return;
		if (id == "take")
		{
			if (m_Selected)
				trc.SwapTo(m_Selected);
			return;
		}
		if (id == "front")
		{
			IEntity f = trc.NearestToFront();
			if (f)
				trc.SwapTo(f);
			return;
		}
		int idx = -1;
		if (id.IndexOf("row") == 0)
			idx = id.Substring(3, id.Length() - 3).ToInt();
		else if (id.IndexOf("c") == 0)
			idx = id.Substring(1, id.Length() - 1).ToInt();
		if (idx < 0 || idx >= m_aShown.Count())
			return;
		IEntity target = m_aShown[idx];
		if (target == m_Selected)
			trc.SwapTo(target);   // segundo clique no mesmo = assumir
		else
			SelectEntity(target);
	}

	//------------------------------------------------------------------------------------------------
	override void OnHover(string id) { }

	//------------------------------------------------------------------------------------------------
	override void OnNavigate(int dx, int dy)
	{
		if (dy == 0 || m_aShown.IsEmpty())
			return;
		int i = m_aShown.Find(m_Selected) + dy;
		i = Math.ClampInt(i, 0, m_aShown.Count() - 1);
		SelectEntity(m_aShown[i]);
	}

	//------------------------------------------------------------------------------------------------
	override void OnConfirm()
	{
		OnButton("take");
	}

	//------------------------------------------------------------------------------------------------
	override void OnQuick()
	{
		OnButton("front");
	}

	//------------------------------------------------------------------------------------------------
	//! Nao fecha: o jogador esta morto.
	override void OnBack()
	{
		if (m_wMessage)
			m_wMessage.SetText(ARC_Loc.T("swap.cannot_close"));
		m_fCannotCloseLeft = CANNOT_CLOSE_SEC;
	}

	//------------------------------------------------------------------------------------------------
	override void Destroy()
	{
		ClearDynamic();
		m_aFixedButtons.Clear();
		super.Destroy();
	}
}
