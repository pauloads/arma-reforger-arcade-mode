//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FlightHud.c
// Requisitos: AER-01-T6 (E2), AER-02-T4 (E3), AER-04-T1/T6 (E4), AER-03-T6 (E5)
// HUD do voo, por codigo (padrao ARC_WorldMarker/ARC_UiKit), camada 9500. Criado ao entrar no piloto (ou no
// piloto automatico) e apagado ao sair. Nenhuma logica aqui: o ARC_FlightModule passa os valores.
//------------------------------------------------------------------------------------------------
class ARC_FlightHud
{
	protected Widget m_wRoot;
	protected TextWidget m_wWanted;     // circulo: direcao desejada
	protected TextWidget m_wReal;       // cruz: direcao real (no ataque, o nariz)
	protected TextWidget m_wWantedLabel;   // "RUMO" / "MIRA" sob o circulo (usuario, 12/12: o circulo parecia solto)
	protected ref array<TextWidget> m_aDots = {};   // pontos da cruz ate o circulo
	protected int m_iLabelState = -1;              // 0 = RUMO, 1 = MIRA (o texto so muda na troca)
	protected TextWidget m_wLine;       // linha de estado
	protected TextWidget m_wMode;
	protected TextWidget m_wWarn;       // ALTITUDE BAIXA / TERRENO INCLINADO / AGUA
	protected TextWidget m_wGpi;        // indicador de pouso
	protected TextWidget m_wCritical;   // alarme do piloto automatico
	protected TextWidget m_wMarker;     // centro da orbita / ponto de pouso
	protected TextWidget m_wMarkerDist;
	protected float m_fBlink;
	protected float m_fNextSound;

	protected static const int ROOT_SORT = 9500;
	protected static const int COLOR_OK = 0xFF5AD25A;
	protected static const int COLOR_FROZEN = 0xFFB0B0B0;
	protected static const int DOT_COUNT = 6;
	protected static const float DOT_MIN_GAP_PX = 60;   // cruz e circulo juntos: sem pontos

	//------------------------------------------------------------------------------------------------
	void Create()
	{
		if (m_wRoot)
			return;
		m_wRoot = ARC_UiKit.MakeRootFrame(ROOT_SORT);
		if (!m_wRoot)
			return;
		// glifos ASCII: o teste de 12/12 nao mostrou o "◯" (a fonte do jogo nao tem o caractere)
		m_wWanted = MakeSymbol("O", 40, ARC_UiKit.COLOR_FRIENDLY);
		m_wReal = MakeSymbol("+", 30, ARC_UiKit.COLOR_TEXT);
		m_wWantedLabel = MakeSymbol(ARC_Loc.T("aer.reticle_heading"), 14, ARC_UiKit.COLOR_FRIENDLY);
		m_aDots.Clear();
		for (int i = 0; i < DOT_COUNT; i++)
		{
			TextWidget dot = MakeSymbol(".", 26, ARC_UiKit.COLOR_FRIENDLY);
			if (dot)
				m_aDots.Insert(dot);
		}
		m_wMarker = MakeSymbol("X", 30, ARC_UiKit.COLOR_WARN);
		m_wMarkerDist = ARC_UiKit.MakeText(m_wRoot, 1, 0, 0, 0.5, 0, 0, 0, 16, 160, 24);
		if (m_wMarkerDist)
		{
			FrameSlot.SetSizeToContent(m_wMarkerDist, true);
			m_wMarkerDist.SetColor(Color.FromInt(ARC_UiKit.COLOR_WARN));
		}
		m_wLine = ARC_UiKit.MakeText(m_wRoot, 2, 0.5, 1, 0.5, 1, 0, -60, 18, 700, 26);
		m_wMode = ARC_UiKit.MakeText(m_wRoot, 2, 0.5, 1, 0.5, 1, 0, -86, 18, 700, 26);
		m_wWarn = ARC_UiKit.MakeText(m_wRoot, 2, 0.5, 0.5, 0.5, 0.5, 0, 120, 26, 700, 34);
		m_wGpi = ARC_UiKit.MakeText(m_wRoot, 2, 0.5, 1, 0.5, 1, 0, -130, 24, 400, 32);
		m_wCritical = ARC_UiKit.MakeText(m_wRoot, 3, 0.5, 0.3, 0.5, 0.5, 0, 0, 30, 1100, 44);
		array<TextWidget> centered = {m_wLine, m_wMode, m_wWarn, m_wGpi, m_wCritical};
		foreach (TextWidget t : centered)
		{
			if (t)
				FrameSlot.SetSizeToContent(t, true);   // caixa do tamanho do texto, centrada pelo alinhamento 0,5
		}
		if (m_wWarn)
			m_wWarn.SetColor(Color.FromInt(ARC_UiKit.COLOR_WARN));
		if (m_wCritical)
			m_wCritical.SetColor(Color.FromInt(ARC_UiKit.COLOR_ENEMY));
		HideAll();
	}

	//------------------------------------------------------------------------------------------------
	protected TextWidget MakeSymbol(string s, int size, int color)
	{
		TextWidget t = ARC_UiKit.MakeText(m_wRoot, 1, 0, 0, 0.5, 0.5, 0, 0, size, 40, 40);
		if (!t)
			return null;
		FrameSlot.SetSizeToContent(t, true);
		t.SetColor(Color.FromInt(color));
		t.SetText(s);
		return t;
	}

	//------------------------------------------------------------------------------------------------
	protected void HideAll()
	{
		array<TextWidget> all = {m_wWanted, m_wReal, m_wWantedLabel, m_wLine, m_wMode, m_wWarn, m_wGpi, m_wCritical, m_wMarker, m_wMarkerDist};
		foreach (TextWidget t : all)
		{
			if (t)
				t.SetVisible(false);
		}
		SetDotsVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	void Destroy()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wWanted = null;
		m_wReal = null;
		m_wWantedLabel = null;
		m_iLabelState = -1;
		m_aDots.Clear();
		m_wLine = null;
		m_wMode = null;
		m_wWarn = null;
		m_wGpi = null;
		m_wCritical = null;
		m_wMarker = null;
		m_wMarkerDist = null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsCreated() { return m_wRoot != null; }

	//------------------------------------------------------------------------------------------------
	//! Projeta um ponto do mundo na tela; devolve false se atras da camera.
	protected bool Project(TextWidget t, vector world)
	{
		if (!t)
			return false;
		WorkspaceWidget ws = GetGame().GetWorkspace();
		BaseWorld w = GetGame().GetWorld();
		if (!ws || !w)
			return false;
		vector s = ws.ProjWorldToScreen(world, w);
		bool visible = s[2] > 0;
		t.SetVisible(visible);
		if (visible)
			FrameSlot.SetPos(t, s[0], s[1]);
		return visible;
	}

	//------------------------------------------------------------------------------------------------
	//! Retículas do voo pela camera. 'wantedDir' = direcao desejada; 'frozen' = olhar livre (outra cor);
	//! 'attack' = modo ataque (D-72): o circulo vira a mira (vermelho) e a cruz e o nariz.
	void UpdateReticles(bool show, vector camPos, vector wantedDir, bool frozen, vector heliPos, vector realDir, bool attack)
	{
		if (!m_wRoot)
			return;
		if (!show)
		{
			if (m_wWanted) m_wWanted.SetVisible(false);
			if (m_wReal) m_wReal.SetVisible(false);
			if (m_wWantedLabel) m_wWantedLabel.SetVisible(false);
			SetDotsVisible(false);
			return;
		}
		int color = ARC_UiKit.COLOR_FRIENDLY;
		if (attack)
			color = ARC_UiKit.COLOR_ENEMY;
		else if (frozen)
			color = COLOR_FROZEN;
		vector sW;
		vector sR;
		bool okW = ScreenOf(camPos + wantedDir * 1000, sW);
		bool okR = ScreenOf(heliPos + realDir * 1000, sR);
		if (m_wWanted)
		{
			m_wWanted.SetColor(Color.FromInt(color));
			Place(m_wWanted, okW, sW[0], sW[1]);
		}
		if (m_wWantedLabel)
		{
			int labelState = 0;
			if (attack)
				labelState = 1;
			if (labelState != m_iLabelState)
			{
				m_iLabelState = labelState;
				if (attack)
					m_wWantedLabel.SetText(ARC_Loc.T("aer.reticle_aim"));
				else
					m_wWantedLabel.SetText(ARC_Loc.T("aer.reticle_heading"));
			}
			m_wWantedLabel.SetColor(Color.FromInt(color));
			Place(m_wWantedLabel, okW, sW[0], sW[1] + 30);
		}
		Place(m_wReal, okR, sR[0], sR[1]);
		// pontos da cruz ate o circulo: mostram que o circulo puxa o nariz
		float gx = sW[0] - sR[0];
		float gy = sW[1] - sR[1];
		bool dots = okW && okR && Math.Sqrt(gx * gx + gy * gy) > DOT_MIN_GAP_PX;
		int n = m_aDots.Count();
		for (int i = 0; i < n; i++)
		{
			TextWidget dot = m_aDots[i];
			if (!dot)
				continue;
			float f = (i + 1) / (n + 1.0);
			dot.SetColor(Color.FromInt(color));
			Place(dot, dots, sR[0] + gx * f, sR[1] + gy * f);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Ponto do mundo na tela (mesma projecao de Project); false se atras da camera.
	protected bool ScreenOf(vector world, out vector s)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		BaseWorld w = GetGame().GetWorld();
		if (!ws || !w)
			return false;
		s = ws.ProjWorldToScreen(world, w);
		return s[2] > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Place(TextWidget t, bool visible, float x, float y)
	{
		if (!t)
			return;
		t.SetVisible(visible);
		if (visible)
			FrameSlot.SetPos(t, x, y);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetDotsVisible(bool v)
	{
		foreach (TextWidget d : m_aDots)
		{
			if (d)
				d.SetVisible(v);
		}
	}

	//------------------------------------------------------------------------------------------------
	void UpdateLine(string line, string mode)
	{
		if (m_wLine)
		{
			m_wLine.SetVisible(!line.IsEmpty());
			m_wLine.SetText(line);
		}
		if (m_wMode)
		{
			m_wMode.SetVisible(!mode.IsEmpty());
			m_wMode.SetText(mode);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Aviso piscando, com som no maximo a cada 2 s.
	void UpdateWarn(string text, float dt)
	{
		if (!m_wWarn)
			return;
		if (text.IsEmpty())
		{
			m_wWarn.SetVisible(false);
			return;
		}
		m_fBlink += dt;
		m_wWarn.SetText(text);
		m_wWarn.SetVisible(m_fBlink - Math.Floor(m_fBlink / 0.8) * 0.8 < 0.5);
		PlayAlert();
	}

	//------------------------------------------------------------------------------------------------
	void PlayAlert()
	{
		float now = ARC_Util.Now();
		if (now < m_fNextSound)
			return;
		m_fNextSound = now + 2;
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.ACTION_FAILED);
	}

	//------------------------------------------------------------------------------------------------
	//! Indicador de pouso: altura e descida; amarelo acima do limite nos ultimos metros, verde abaixo.
	void UpdateGpi(bool show, float agl, float vs, bool tooFast)
	{
		if (!m_wGpi)
			return;
		m_wGpi.SetVisible(show);
		if (!show)
			return;
		string h;
		if (agl < 10)
			h = (Math.Round(agl * 10) / 10).ToString();
		else
			h = Math.Round(agl).ToString();
		string d = (Math.Round(-vs * 10) / 10).ToString();
		m_wGpi.SetText(string.Format(ARC_Loc.T("aer.gpi"), h, d));
		int color = COLOR_OK;
		if (tooFast)
			color = ARC_UiKit.COLOR_WARN;
		m_wGpi.SetColor(Color.FromInt(color));
	}

	//------------------------------------------------------------------------------------------------
	void UpdateCritical(string text)
	{
		if (!m_wCritical)
			return;
		m_wCritical.SetVisible(!text.IsEmpty());
		m_wCritical.SetText(text);
		if (!text.IsEmpty())
			PlayAlert();
	}

	//------------------------------------------------------------------------------------------------
	void UpdateMarker(bool show, vector pos, vector from)
	{
		if (!m_wMarker)
			return;
		if (!show)
		{
			m_wMarker.SetVisible(false);
			if (m_wMarkerDist)
				m_wMarkerDist.SetVisible(false);
			return;
		}
		bool vis = Project(m_wMarker, pos + Vector(0, 2, 0));
		if (m_wMarkerDist)
		{
			m_wMarkerDist.SetVisible(vis);
			if (vis)
			{
				vector s = GetGame().GetWorkspace().ProjWorldToScreen(pos + Vector(0, 2, 0), GetGame().GetWorld());
				FrameSlot.SetPos(m_wMarkerDist, s[0], s[1] + 18);
				m_wMarkerDist.SetText(string.Format("%1 m", Math.Round(vector.Distance(from, pos))));
			}
		}
	}
}
