//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_SetupPage.c
// Requisitos: ESC-01-T2, ESC-01-T3, ESC-01-T7 (confirmacao de reinicio) (D-10, D-28)
// Pagina de configuracao da escaramuca, em tela cheia, hospedada pelo ARC_PanelMenu.
// Teclado: cima/baixo = linha; esquerda/direita = valor; Enter = Iniciar; Espaco = Aleatorio; Backspace = Fechar.
//------------------------------------------------------------------------------------------------
class ARC_SetupPage : ARC_Page
{
	// Campos (ordem da tabela do ESC-01-T2)
	protected static const int F_CENTER = 0;
	protected static const int F_RADIUS = 1;
	protected static const int F_PLAYER = 2;
	protected static const int F_ENEMY = 3;
	protected static const int F_INTENSITY = 4;
	protected static const int F_DIFFICULTY = 5;
	protected static const int F_MODE = 6;
	protected static const int F_TIME = 7;
	protected static const int F_WEATHER = 8;
	protected static const int FIELD_COUNT = 9;

	protected static const float BLOCK_W = 760;
	protected static const float LABEL_W = 250;
	protected static const float ARROW_W = 44;
	protected static const float ROW_H = 44;
	protected static const float ROW_GAP = 4;
	protected static const float TOP_Y = 140;
	protected static const float FOOT_W = 200;
	protected static const float FOOT_H = 48;
	protected static const float FOOT_GAP = 20;

	protected ref array<string> m_aCenterModes = {"PLAYER", "MARKER", "RANDOM"};
	protected ref array<float> m_aRadii = {};
	protected ref array<string> m_aPlayerFactions = {};
	protected ref array<string> m_aEnemyFactions = {};
	protected ref array<int> m_aHours = {0, 3, 6, 9, 12, 15, 18, 21};   // depois de CURRENT e RANDOM
	protected ref array<string> m_aWeatherIds = {};
	protected ref array<string> m_aWeatherNames = {};

	// Indices atuais por campo
	protected ref array<int> m_aValue = {0, 0, 0, 0, 1, 0, 0, 0, 0};

	protected int m_iRow;
	protected bool m_bConfirming;
	protected float m_fX0;
	protected float m_fFootY;

	protected ref array<ImageWidget> m_aRowBg = {};
	protected ref array<TextWidget> m_aRowValue = {};
	protected ref array<ref ARC_UiButton> m_aArrows = {};   // 2 por linha (l, r)
	protected TextWidget m_wError;
	protected ref array<ref ARC_UiButton> m_aFooter = {};

	//------------------------------------------------------------------------------------------------
	override void Build(Widget menuRoot)
	{
		ARC_Core core = ARC_Core.Get();
		m_wRoot = ARC_UiKit.MakeFrame(menuRoot, 1);
		if (!m_wRoot || !core)
		{
			ARC_Log.Error("CORE", "SetupPage: root frame or core missing");
			return;
		}
		WorkspaceWidget ws = GetGame().GetWorkspace();
		float screenW = ws.DPIUnscale(ws.GetWidth());
		float screenH = ws.DPIUnscale(ws.GetHeight());
		m_fX0 = (screenW - BLOCK_W) * 0.5;

		ImageWidget bg = ARC_UiKit.MakeRect(m_wRoot, 1, 0, 0, 0, 0, 0, 0, 0, 0, ARC_UiKit.COLOR_PANEL);
		if (bg)
		{
			FrameSlot.SetAnchorMin(bg, 0, 0);
			FrameSlot.SetAnchorMax(bg, 1, 1);
			FrameSlot.SetOffsets(bg, 0, 0, 0, 0);
		}
		TextWidget title = ARC_UiKit.MakeText(m_wRoot, 2, 0, 0, 0.5, 0, screenW * 0.5, 60, 32, BLOCK_W, 50);
		if (title)
		{
			FrameSlot.SetSizeToContent(title, true);
			title.SetText(ARC_Loc.T("setup.title"));
		}

		BuildLists(core);
		LoadFromSettings(core);

		for (int i = 0; i < FIELD_COUNT; i++)
			BuildRow(i);

		m_fFootY = TOP_Y + FIELD_COUNT * (ROW_H + ROW_GAP) + 60;
		m_wError = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0.5, 0, screenW * 0.5, m_fFootY - 44, 22, BLOCK_W, 32);
		if (m_wError)
		{
			FrameSlot.SetSizeToContent(m_wError, true);
			m_wError.SetColor(Color.FromInt(ARC_UiKit.COLOR_WARN));
		}
		BuildFooter();

		TextWidget hint = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0.5, 0, screenW * 0.5, m_fFootY + FOOT_H + 24, 16, BLOCK_W, 24);
		if (hint)
		{
			FrameSlot.SetSizeToContent(hint, true);
			hint.SetColor(Color.FromInt(ARC_UiKit.COLOR_TEXT_DIM));
			hint.SetText(ARC_Loc.T("setup.keys_hint"));
		}

		if (m_aPlayerFactions.IsEmpty())
			ShowError(ARC_Loc.T("setup.no_factions"));
		RefreshAll();
		SelectRow(0);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildLists(ARC_Core core)
	{
		ARC_CfgArea area = core.GetConfig().area;
		for (float r = area.radiusMin; r <= area.radiusMax + 0.1; r += 100)
			m_aRadii.Insert(r);

		ARC_ContentCatalog content = core.GetContent();
		foreach (ARC_FactionContent fc : content.GetEligibleFactions())
		{
			array<ARC_FactionContent> enemies = {};
			content.GetEnemiesOf(fc.m_sKey, enemies);
			if (!enemies.IsEmpty())
				m_aPlayerFactions.Insert(fc.m_sKey);
		}
		ARC_TimeWeather.ListStates(m_aWeatherIds, m_aWeatherNames);
	}

	//------------------------------------------------------------------------------------------------
	//! "A configuracao mais recente vem preenchida" (ESC-01); valores que nao existem mais caem no padrao.
	protected void LoadFromSettings(ARC_Core core)
	{
		ARC_SkirmishSetup last = core.GetSettings().lastSetup;
		ARC_ContentCatalog content = core.GetContent();

		m_aValue[F_CENTER] = Math.Max(0, m_aCenterModes.Find(last.centerMode));
		m_aValue[F_RADIUS] = NearestRadius(last.radius);

		int pi = m_aPlayerFactions.Find(last.playerFaction);
		if (pi < 0)
			pi = Math.Max(0, m_aPlayerFactions.Find(content.GetDefaultPlayerFaction()));
		m_aValue[F_PLAYER] = pi;
		RebuildEnemies(last.enemyFaction);

		m_aValue[F_INTENSITY] = Math.ClampInt(last.intensity, 0, 3);

		if (last.timeMode == "RANDOM")
			m_aValue[F_TIME] = 1;
		else if (last.timeMode == "FIXED")
		{
			int hour = Math.Round(last.timeHour);
			int hi = m_aHours.Find(hour);
			if (hi >= 0)
				m_aValue[F_TIME] = 2 + hi;
		}

		if (last.weatherMode == "RANDOM")
			m_aValue[F_WEATHER] = 1;
		else if (last.weatherMode == "FIXED")
		{
			int wi = m_aWeatherIds.Find(last.weatherId);
			if (wi >= 0)
				m_aValue[F_WEATHER] = 2 + wi;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int NearestRadius(float r)
	{
		int best = 0;
		float bestD = float.MAX;
		foreach (int i, float v : m_aRadii)
		{
			float d = Math.AbsFloat(v - r);
			if (d < bestD)
			{
				bestD = d;
				best = i;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Recalcula as inimigas da faccao do jogador; mantem 'keep' se ainda for inimiga.
	protected void RebuildEnemies(string keep)
	{
		m_aEnemyFactions.Clear();
		ARC_Core core = ARC_Core.Get();
		string player = CurrentPlayerFaction();
		if (core && !player.IsEmpty())
		{
			array<ARC_FactionContent> enemies = {};
			core.GetContent().GetEnemiesOf(player, enemies);
			foreach (ARC_FactionContent e : enemies)
				m_aEnemyFactions.Insert(e.m_sKey);
		}
		int ei = m_aEnemyFactions.Find(keep);
		if (ei < 0 && core)
			ei = m_aEnemyFactions.Find(core.GetContent().GetDefaultEnemyFaction(player));
		m_aValue[F_ENEMY] = Math.Max(0, ei);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildRow(int i)
	{
		float y = TOP_Y + i * (ROW_H + ROW_GAP);
		ImageWidget rowBg = ARC_UiKit.MakeRect(m_wRoot, 2, 0, 0, 0, 0, m_fX0 - 8, y, BLOCK_W + 16, ROW_H, ARC_UiKit.COLOR_TRANSPARENT);
		m_aRowBg.Insert(rowBg);

		TextWidget label = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0, 0.5, m_fX0, y + ROW_H * 0.5, 22, LABEL_W, ROW_H);
		if (label)
		{
			FrameSlot.SetSizeToContent(label, true);
			label.SetText(FieldLabel(i));
		}

		float lx = m_fX0 + LABEL_W;
		float rx = m_fX0 + BLOCK_W - ARROW_W;
		ARC_UiButton left = ARC_UiKit.MakeButton(m_wRoot, 4, lx, y, ARROW_W, ROW_H, "<", "l" + i.ToString(), this);
		ARC_UiButton right = ARC_UiKit.MakeButton(m_wRoot, 4, rx, y, ARROW_W, ROW_H, ">", "r" + i.ToString(), this);
		m_aArrows.Insert(left);
		m_aArrows.Insert(right);

		float vx = (lx + ARROW_W + rx) * 0.5;
		TextWidget value = ARC_UiKit.MakeText(m_wRoot, 3, 0, 0, 0.5, 0.5, vx, y + ROW_H * 0.5, 22, rx - lx - ARROW_W, ROW_H);
		if (value)
			FrameSlot.SetSizeToContent(value, true);
		m_aRowValue.Insert(value);

		if (i == F_DIFFICULTY || i == F_MODE)
		{
			if (left)
				left.SetEnabled(false);
			if (right)
				right.SetEnabled(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Rodape: Aleatorio / Iniciar / Fechar, ou (confirmando reinicio) Reiniciar / Voltar.
	protected void BuildFooter()
	{
		foreach (ARC_UiButton old : m_aFooter)
			DestroyButton(old);
		m_aFooter.Clear();

		WorkspaceWidget ws = GetGame().GetWorkspace();
		float screenW = ws.DPIUnscale(ws.GetWidth());
		array<string> labels = {};
		array<string> ids = {};
		if (m_bConfirming)
		{
			labels = {ARC_Loc.T("setup.confirm_restart"), ARC_Loc.T("ui.back")};
			ids = {"confirm", "back"};
		}
		else
		{
			labels = {ARC_Loc.T("setup.random"), ARC_Loc.T("setup.start"), ARC_Loc.T("ui.close")};
			ids = {"random", "start", "close"};
		}
		float w = FOOT_W;
		if (m_bConfirming)
			w = FOOT_W + 60;
		float total = ids.Count() * w + (ids.Count() - 1) * FOOT_GAP;
		float x = (screenW - total) * 0.5;
		foreach (int i, string id : ids)
		{
			ARC_UiButton b = ARC_UiKit.MakeButton(m_wRoot, 4, x + i * (w + FOOT_GAP), m_fFootY, w, FOOT_H, labels[i], id, this);
			if (b)
				m_aFooter.Insert(b);
		}
		if (m_bConfirming && !m_aFooter.IsEmpty())
			m_aFooter[0].SetHighlighted(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyButton(ARC_UiButton b)
	{
		if (!b)
			return;
		if (b.m_wButton)
			b.m_wButton.RemoveFromHierarchy();
		if (b.m_wText)
			b.m_wText.RemoveFromHierarchy();
		if (b.m_wBg)
			b.m_wBg.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	// Textos
	//------------------------------------------------------------------------------------------------
	protected string FieldLabel(int i)
	{
		array<string> keys = {"setup.center", "setup.radius", "setup.player_faction", "setup.enemy_faction", "setup.intensity",
			"setup.difficulty", "setup.mode", "setup.time", "setup.weather"};
		if (i < 0 || i >= keys.Count())
			return "";
		return ARC_Loc.T(keys[i]);
	}

	//------------------------------------------------------------------------------------------------
	protected string FieldValue(int i)
	{
		int v = m_aValue[i];
		if (i == F_CENTER)
		{
			string mode = m_aCenterModes[v];
			if (mode == "MARKER")
			{
				vector p;
				string label;
				if (ARC_MapMarkers.GetPlayerMarker(p, label))
					return ARC_Loc.T("setup.center_marker") + " " + ARC_Loc.T("setup.center_marker_found");
				return ARC_Loc.T("setup.center_marker") + " " + ARC_Loc.T("setup.center_marker_missing");
			}
			if (mode == "RANDOM")
				return ARC_Loc.T("setup.center_random");
			return ARC_Loc.T("setup.center_player");
		}
		if (i == F_RADIUS)
		{
			if (m_aRadii.IsEmpty())
				return "-";
			return string.Format("%1 m", Math.Round(m_aRadii[v]));
		}
		if (i == F_PLAYER)
			return FactionText(CurrentPlayerFaction());
		if (i == F_ENEMY)
			return FactionText(CurrentEnemyFaction());
		if (i == F_INTENSITY)
		{
			array<string> keys = {"setup.int_low", "setup.int_medium", "setup.int_high", "setup.int_extreme"};
			return ARC_Loc.T(keys[v]);
		}
		if (i == F_DIFFICULTY)
			return ARC_Loc.T("setup.difficulty_soon");
		if (i == F_MODE)
			return ARC_Loc.T("setup.mode_free");
		if (i == F_TIME)
		{
			if (v == 0)
				return ARC_Loc.T("setup.current");
			if (v == 1)
				return ARC_Loc.T("setup.random_value");
			return m_aHours[v - 2].ToString(2) + ":00";
		}
		if (i == F_WEATHER)
		{
			if (v == 0)
				return ARC_Loc.T("setup.current");
			if (v == 1)
				return ARC_Loc.T("setup.random_value");
			return m_aWeatherNames[v - 2];
		}
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected string FactionText(string key)
	{
		if (key.IsEmpty())
			return "-";
		Faction f = ARC_Util.GetFactionByKey(key);
		if (f && !f.GetFactionName().IsEmpty() && f.GetFactionName() != key)
			return key + " (" + f.GetFactionName() + ")";
		return key;
	}

	//------------------------------------------------------------------------------------------------
	protected string CurrentPlayerFaction()
	{
		if (m_aPlayerFactions.IsEmpty())
			return "";
		return m_aPlayerFactions[Math.ClampInt(m_aValue[F_PLAYER], 0, m_aPlayerFactions.Count() - 1)];
	}

	//------------------------------------------------------------------------------------------------
	protected string CurrentEnemyFaction()
	{
		if (m_aEnemyFactions.IsEmpty())
			return "";
		return m_aEnemyFactions[Math.ClampInt(m_aValue[F_ENEMY], 0, m_aEnemyFactions.Count() - 1)];
	}

	//------------------------------------------------------------------------------------------------
	protected int ValueCount(int i)
	{
		if (i == F_CENTER)
			return m_aCenterModes.Count();
		if (i == F_RADIUS)
			return m_aRadii.Count();
		if (i == F_PLAYER)
			return m_aPlayerFactions.Count();
		if (i == F_ENEMY)
			return m_aEnemyFactions.Count();
		if (i == F_INTENSITY)
			return 4;
		if (i == F_TIME)
			return 2 + m_aHours.Count();
		if (i == F_WEATHER)
		{
			if (m_aWeatherIds.IsEmpty())
				return 1;   // so CURRENT
			return 2 + m_aWeatherIds.Count();
		}
		return 1;   // dificuldade e modo: so leitura
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshAll()
	{
		for (int i = 0; i < FIELD_COUNT; i++)
		{
			if (i < m_aRowValue.Count() && m_aRowValue[i])
				m_aRowValue[i].SetText(FieldValue(i));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowError(string text)
	{
		if (m_wError)
			m_wError.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	// Edicao
	//------------------------------------------------------------------------------------------------
	protected void Change(int field, int delta)
	{
		int count = ValueCount(field);
		if (count <= 1)
			return;
		int v = m_aValue[field] + delta;
		if (field == F_RADIUS || field == F_INTENSITY)
			v = Math.ClampInt(v, 0, count - 1);   // escalas: sem dar a volta
		else
			v = (v + count) % count;
		m_aValue[field] = v;
		if (field == F_PLAYER)
			RebuildEnemies(CurrentEnemyFaction());
		ShowError("");
		if (m_bConfirming)
			SetConfirming(false);
		RefreshAll();
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectRow(int row)
	{
		m_iRow = Math.ClampInt(row, 0, FIELD_COUNT - 1);
		foreach (int i, ImageWidget w : m_aRowBg)
		{
			if (!w)
				continue;
			if (i == m_iRow)
				w.SetColor(Color.FromInt(ARC_UiKit.COLOR_BUTTON_HL));
			else
				w.SetColor(Color.FromInt(ARC_UiKit.COLOR_TRANSPARENT));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! ESC-01-T3: sorteia todos os campos editaveis (centro aleatorio, raio de 500 a 1500 m). Nao inicia.
	protected void Randomize()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		m_aValue[F_CENTER] = m_aCenterModes.Find("RANDOM");
		ARC_CfgArea area = core.GetConfig().area;
		float rMin = Math.Max(area.radiusMin, 500);
		float rMax = Math.Min(area.radiusMax, 1500);
		int steps = Math.Floor((rMax - rMin) / 100);
		m_aValue[F_RADIUS] = NearestRadius(rMin + Math.RandomIntInclusive(0, Math.Max(0, steps)) * 100);
		if (!m_aPlayerFactions.IsEmpty())
			m_aValue[F_PLAYER] = Math.RandomInt(0, m_aPlayerFactions.Count());
		RebuildEnemies("");
		if (!m_aEnemyFactions.IsEmpty())
			m_aValue[F_ENEMY] = Math.RandomInt(0, m_aEnemyFactions.Count());
		m_aValue[F_INTENSITY] = Math.RandomInt(0, 4);
		m_aValue[F_TIME] = 1;
		if (m_aWeatherIds.IsEmpty())
			m_aValue[F_WEATHER] = 0;
		else
			m_aValue[F_WEATHER] = 1;
		ShowError("");
		if (m_bConfirming)
			SetConfirming(false);
		RefreshAll();
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_SkirmishSetup MakeSetup()
	{
		ARC_SkirmishSetup s = new ARC_SkirmishSetup();
		s.centerMode = m_aCenterModes[m_aValue[F_CENTER]];
		if (!m_aRadii.IsEmpty())
			s.radius = m_aRadii[m_aValue[F_RADIUS]];
		s.playerFaction = CurrentPlayerFaction();
		s.enemyFaction = CurrentEnemyFaction();
		s.intensity = m_aValue[F_INTENSITY];
		s.difficulty = "NORMAL";
		s.gameMode = "FREE";
		int t = m_aValue[F_TIME];
		if (t == 0)
			s.timeMode = "CURRENT";
		else if (t == 1)
			s.timeMode = "RANDOM";
		else
		{
			s.timeMode = "FIXED";
			s.timeHour = m_aHours[t - 2];
		}
		int w = m_aValue[F_WEATHER];
		if (w == 0 || m_aWeatherIds.IsEmpty())
			s.weatherMode = "CURRENT";
		else if (w == 1)
			s.weatherMode = "RANDOM";
		else
		{
			s.weatherMode = "FIXED";
			s.weatherId = m_aWeatherIds[w - 2];
		}
		return s;
	}

	//------------------------------------------------------------------------------------------------
	//! Iniciar. Com a escaramuca rodando, pede confirmacao (ESC-01-T7).
	protected void OnStart(bool confirmed)
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		if (m_aPlayerFactions.IsEmpty())
		{
			ShowError(ARC_Loc.T("setup.no_factions"));
			return;
		}
		if (core.IsRunning() && !confirmed)
		{
			SetConfirming(true);
			return;
		}
		string err;
		if (!core.RequestStart(MakeSetup(), true, err))
		{
			SetConfirming(false);
			ShowError(ARC_Loc.T(err));
		}
		// Sucesso: o RequestStart ja fechou a pagina.
	}

	//------------------------------------------------------------------------------------------------
	protected void SetConfirming(bool on)
	{
		if (m_bConfirming == on)
			return;
		m_bConfirming = on;
		BuildFooter();
	}

	//------------------------------------------------------------------------------------------------
	// Entrada (ARC_Input e botoes)
	//------------------------------------------------------------------------------------------------
	override void OnButton(string id)
	{
		if (id == "random")
			Randomize();
		else if (id == "start")
			OnStart(false);
		else if (id == "confirm")
			OnStart(true);
		else if (id == "back")
			SetConfirming(false);
		else if (id == "close")
			ARC_PanelMenu.CloseCurrent();
		else if (id.Length() >= 2)
		{
			string kind = id.Substring(0, 1);
			int field = id.Substring(1, id.Length() - 1).ToInt();
			SelectRow(field);
			if (kind == "l")
				Change(field, -1);
			else if (kind == "r")
				Change(field, 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnHover(string id) { }

	//------------------------------------------------------------------------------------------------
	override void OnNavigate(int dx, int dy)
	{
		if (dy != 0)
			SelectRow(m_iRow + dy);
		if (dx != 0)
			Change(m_iRow, dx);
	}

	//------------------------------------------------------------------------------------------------
	override void OnConfirm()
	{
		OnStart(m_bConfirming);
	}

	//------------------------------------------------------------------------------------------------
	override void OnQuick()
	{
		Randomize();
	}

	//------------------------------------------------------------------------------------------------
	override void OnBack()
	{
		if (m_bConfirming)
		{
			SetConfirming(false);
			return;
		}
		ARC_PanelMenu.CloseCurrent();
	}

	//------------------------------------------------------------------------------------------------
	override void Destroy()
	{
		m_aArrows.Clear();
		m_aFooter.Clear();
		m_aRowBg.Clear();
		m_aRowValue.Clear();
		super.Destroy();
	}
}
