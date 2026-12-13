//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_AssistsPage.c
// Requisitos: PRG-04-T1, PRG-04-T2, PRG-04-T4 (E10: lista do esquadrao e zeragem)
// Menu unico de assistencias (F11): uma chave por item da PRG-04 e o idioma. Salva a cada mudanca.
// Na Fase 1 so autoSwap tem efeito; as demais ficam salvas para as fases seguintes.
//------------------------------------------------------------------------------------------------
class ARC_AssistsPage : ARC_Page
{
	protected static const float PANEL_W = 640;
	protected static const float PANEL_H = 840;
	protected static const float ROW_H = 40;
	protected static const float TOP = 70;
	protected static const int LANGUAGE_ROW = 16;   // indice do idioma = indice do botao no laco (ultima linha)
	protected static const int ITEM_COUNT = 17;

	protected Widget m_wMenuRoot;
	protected ref array<ref ARC_UiButton> m_aToggles = {};
	protected ref ARC_UiButton m_Close;
	protected int m_iRow;

	//------------------------------------------------------------------------------------------------
	//! Fase em que cada item passa a ter efeito (mesma ordem de ItemKey). Cada fase atualiza o seu.
	static int ItemPhase(int i)
	{
		switch (i)
		{
			case 0: return 1;    // autoSwap
			case 1: return 3;    // autoAmmo
			case 2: return 3;    // regen
			case 3: return 2;    // flightCamera
			case 4: return 2;    // flightLocks
			case 5: return 2;    // orbitAutopilot
			case 6: return 2;    // assistedLanding
			case 7: return 5;    // simplifiedHeliDamage
			case 8: return 5;    // autorotation
			case 9: return 5;    // impactReticlePilot
			case 10: return 5;   // impactReticleDoorGuns
			case 11: return 6;   // dynamicMusic
			case 12: return 6;   // radioSubtitles
			case 13: return 1;   // squadRoster (E10, INF-06)
			case 14: return 1;   // autoZero (E10, INF-07)
			case 15: return 2;   // enemyIntel (D-73)
		}
		return 1;                // language
	}

	//------------------------------------------------------------------------------------------------
	static string ItemKey(int i)
	{
		switch (i)
		{
			case 0: return "auto_swap";
			case 1: return "auto_ammo";
			case 2: return "regen";
			case 3: return "flight_camera";
			case 4: return "flight_locks";
			case 5: return "orbit_autopilot";
			case 6: return "assisted_landing";
			case 7: return "simplified_heli_damage";
			case 8: return "autorotation";
			case 9: return "impact_reticle_pilot";
			case 10: return "impact_reticle_door_guns";
			case 11: return "dynamic_music";
			case 12: return "radio_subtitles";
			case 13: return "squad_roster";
			case 14: return "auto_zero";
			case 15: return "enemy_intel";
		}
		return "language";
	}

	//------------------------------------------------------------------------------------------------
	override void Build(Widget menuRoot)
	{
		m_wMenuRoot = menuRoot;
		m_wRoot = ARC_UiKit.MakeFrame(menuRoot, 1);
		if (!m_wRoot)
			return;
		WorkspaceWidget ws = GetGame().GetWorkspace();
		float x0 = (ws.DPIUnscale(ws.GetWidth()) - PANEL_W) * 0.5;
		float y0 = (ws.DPIUnscale(ws.GetHeight()) - PANEL_H) * 0.5;

		ARC_UiKit.MakeRect(m_wRoot, 1, 0, 0, 0, 0, x0, y0, PANEL_W, PANEL_H, ARC_UiKit.COLOR_PANEL);
		TextWidget title = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, x0 + 24, y0 + 16, 28, PANEL_W - 48, 40);
		if (title)
			title.SetText(ARC_Loc.T("assist.title"));

		m_aToggles.Clear();
		for (int i = 0; i < ITEM_COUNT; i++)
		{
			float y = y0 + TOP + i * ROW_H;
			bool future = ItemPhase(i) > ARC_Version.CURRENT_PHASE;
			// Fase 2 (PRG-04-T4): com flight.scope = SKIRMISH, os itens de voo avisam fora da escaramuca
			bool skirmishOnly = !future && i >= 3 && i <= 6 && !(ARC_Core.Get() && ARC_Core.Get().IsRunning()) && ARC_Runtime.Get().GetConfig().flight.scope == "SKIRMISH";
			float labelY = y + 6;
			if (future || skirmishOnly)
				labelY = y;
			TextWidget label = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, x0 + 24, labelY, 20, PANEL_W - 200, 24);
			if (label)
				label.SetText(ARC_Loc.T("assist." + ItemKey(i)));
			if (future)
			{
				TextWidget note = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, x0 + 24, y + 22, 14, PANEL_W - 200, 18);
				if (note)
				{
					note.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
					note.SetText(string.Format(ARC_Loc.T("assist.coming_phase"), ItemPhase(i)));
				}
			}
			else if (skirmishOnly)
			{
				TextWidget soNote = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, x0 + 24, y + 22, 14, PANEL_W - 200, 18);
				if (soNote)
				{
					soNote.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
					soNote.SetText(ARC_Loc.T("assist.flight_skirmish_only"));
				}
			}
			ARC_UiButton b = ARC_UiKit.MakeButton(m_wRoot, 4, x0 + PANEL_W - 164, y + 4, 140, 32, "", "t" + i.ToString(), this);
			if (b && b.m_wText)
				b.m_wText.SetExactFontSize(18);
			m_aToggles.Insert(b);
		}

		float fy = y0 + TOP + ITEM_COUNT * ROW_H + 20;
		m_Close = ARC_UiKit.MakeButton(m_wRoot, 4, x0 + 24, fy, 160, 40, ARC_Loc.T("ui.close"), "close", this);
		TextWidget hint = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0, x0 + 200, fy + 10, 16, PANEL_W - 220, 24);
		if (hint)
		{
			hint.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
			hint.SetText(ARC_Loc.T("assist.keys_hint"));
		}
		RefreshValues();
	}

	//------------------------------------------------------------------------------------------------
	//! Ligado = cor de destaque no botao; a linha escolhida pelo teclado tem o texto do botao em amarelo.
	protected void RefreshValues()
	{
		ARC_Settings st = ARC_Runtime.Get().GetSettings();
		foreach (int i, ARC_UiButton b : m_aToggles)
		{
			if (!b)
				continue;
			if (i == LANGUAGE_ROW)
			{
				if (st.language == "en")
					b.SetLabel("English");
				else
					b.SetLabel("Português");
				b.SetHighlighted(false);
			}
			else
			{
				bool on = GetValue(st.assists, i);
				if (on)
					b.SetLabel(ARC_Loc.T("assist.on"));
				else
					b.SetLabel(ARC_Loc.T("assist.off"));
				b.SetHighlighted(on);
			}
			if (b.m_wText)
			{
				if (i == m_iRow)
					b.m_wText.SetColor(Color.FromInt(ARC_UiKit.COLOR_WARN));
				else
					b.m_wText.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT));
			}
		}
		if (m_Close)
			m_Close.SetHighlighted(m_iRow == ITEM_COUNT);
	}

	//------------------------------------------------------------------------------------------------
	static bool GetValue(ARC_Assists a, int i)
	{
		switch (i)
		{
			case 0: return a.autoSwap;
			case 1: return a.autoAmmo;
			case 2: return a.regen;
			case 3: return a.flightCamera;
			case 4: return a.flightLocks;
			case 5: return a.orbitAutopilot;
			case 6: return a.assistedLanding;
			case 7: return a.simplifiedHeliDamage;
			case 8: return a.autorotation;
			case 9: return a.impactReticlePilot;
			case 10: return a.impactReticleDoorGuns;
			case 11: return a.dynamicMusic;
			case 12: return a.radioSubtitles;
			case 13: return a.squadRoster;
			case 14: return a.autoZero;
			case 15: return a.enemyIntel;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static void SetValue(ARC_Assists a, int i, bool v)
	{
		if (i == 0)
			a.autoSwap = v;
		else if (i == 1)
			a.autoAmmo = v;
		else if (i == 2)
			a.regen = v;
		else if (i == 3)
			a.flightCamera = v;
		else if (i == 4)
			a.flightLocks = v;
		else if (i == 5)
			a.orbitAutopilot = v;
		else if (i == 6)
			a.assistedLanding = v;
		else if (i == 7)
			a.simplifiedHeliDamage = v;
		else if (i == 8)
			a.autorotation = v;
		else if (i == 9)
			a.impactReticlePilot = v;
		else if (i == 10)
			a.impactReticleDoorGuns = v;
		else if (i == 11)
			a.dynamicMusic = v;
		else if (i == 12)
			a.radioSubtitles = v;
		else if (i == 13)
			a.squadRoster = v;
		else if (i == 14)
			a.autoZero = v;
		else if (i == 15)
			a.enemyIntel = v;
	}

	//------------------------------------------------------------------------------------------------
	//! PRG-04-T2: muda na hora, salva e avisa. Idioma: reconstroi a pagina.
	protected void Toggle(int i)
	{
		ARC_Runtime rt = ARC_Runtime.Get();
		ARC_Settings st = rt.GetSettings();
		bool languageChanged = false;
		if (i == LANGUAGE_ROW)
		{
			if (st.language == "en")
				st.language = "pt_br";
			else
				st.language = "en";
			languageChanged = true;
		}
		else if (i >= 0 && i < LANGUAGE_ROW)
			SetValue(st.assists, i, !GetValue(st.assists, i));
		else
			return;
		ARC_Log.Info("PRG", "Assist changed: " + ItemKey(i));
		rt.ApplySettings(languageChanged);
		if (languageChanged)
			Rebuild();
		else
			RefreshValues();
	}

	//------------------------------------------------------------------------------------------------
	protected void Rebuild()
	{
		int row = m_iRow;
		Destroy();
		m_iRow = row;
		Build(m_wMenuRoot);
	}

	//------------------------------------------------------------------------------------------------
	override void OnButton(string id)
	{
		if (id == "close")
		{
			ARC_PanelMenu.CloseCurrent();
			return;
		}
		if (id.IndexOf("t") != 0)
			return;
		int i = id.Substring(1, id.Length() - 1).ToInt();
		m_iRow = i;
		Toggle(i);
	}

	//------------------------------------------------------------------------------------------------
	override void OnHover(string id) { }

	//------------------------------------------------------------------------------------------------
	override void OnNavigate(int dx, int dy)
	{
		if (dy != 0)
		{
			m_iRow = Math.ClampInt(m_iRow + dy, 0, ITEM_COUNT);
			RefreshValues();
			return;
		}
		if (dx != 0 && m_iRow < ITEM_COUNT)
			Toggle(m_iRow);
	}

	//------------------------------------------------------------------------------------------------
	override void OnConfirm()
	{
		if (m_iRow == ITEM_COUNT)
			ARC_PanelMenu.CloseCurrent();
		else
			Toggle(m_iRow);
	}

	//------------------------------------------------------------------------------------------------
	override void Destroy()
	{
		m_aToggles.Clear();
		m_Close = null;
		super.Destroy();
	}
}
