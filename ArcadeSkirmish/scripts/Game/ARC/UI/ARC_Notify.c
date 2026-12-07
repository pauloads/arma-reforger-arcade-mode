//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Notify.c
// Requisitos: CORE-T8 (D-12, D-42)
// Notificacoes curtas no canto inferior direito. Unico canal de mensagens do mod.
//------------------------------------------------------------------------------------------------
class ARC_NotifyLine
{
	string m_sText;
	float m_fRemaining;
	TextWidget m_wText;
}

//------------------------------------------------------------------------------------------------
class ARC_Notify
{
	protected static const int SORT = 9600;
	protected static const int FONT_SIZE = 20;
	protected static const float LINE_WIDTH = 600;
	protected static const float LINE_HEIGHT = 26;
	protected static const float MARGIN_BOTTOM = 40;
	protected static const float MARGIN_RIGHT = 40;

	// Chaves geradas antes de a UI existir (config corrompida).
	protected static ref array<string> s_aStartupKeys = {};

	protected Widget m_wRoot;
	protected ref array<ref ARC_NotifyLine> m_aLines = {};    // a mais antiga primeiro

	//------------------------------------------------------------------------------------------------
	//! Guarda uma chave de localizacao para exibir assim que a UI puder ser criada.
	static void QueueStartupMessage(string locKey)
	{
		s_aStartupKeys.Insert(locKey);
	}

	//------------------------------------------------------------------------------------------------
	//! Acrescenta uma linha. durationSec < 0 usa cfg.ui.notifyDurationSec.
	void Show(string text, float durationSec = -1)
	{
		ARC_Log.Info("CORE", "Notify: " + text);
		ARC_CfgUi cfg = GetCfg();
		if (durationSec < 0)
		{
			durationSec = 4;
			if (cfg)
				durationSec = cfg.notifyDurationSec;
		}

		ARC_NotifyLine line = new ARC_NotifyLine();
		line.m_sText = text;
		line.m_fRemaining = durationSec;
		m_aLines.Insert(line);

		int maxLines = 4;
		if (cfg)
			maxLines = cfg.notifyMaxLines;
		while (m_aLines.Count() > maxLines && m_aLines.Count() > 0)
		{
			RemoveLine(0);
		}
		// Sem workspace (ainda), a linha fica guardada sem widget e e criada em Update.
		EnsureWidgets();
		Layout();
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado a cada quadro pelo ARC_Runtime: envelhece as linhas e reposiciona.
	void Update(float dt)
	{
		if (s_aStartupKeys.Count() > 0 && EnsureRoot())
		{
			array<string> keys = {};
			keys.Copy(s_aStartupKeys);
			s_aStartupKeys.Clear();
			foreach (string key : keys)
				Show(ARC_Loc.T(key));
		}

		if (m_aLines.IsEmpty())
			return;

		bool changed = false;
		for (int i = m_aLines.Count() - 1; i >= 0; i--)
		{
			ARC_NotifyLine line = m_aLines[i];
			line.m_fRemaining -= dt;
			if (line.m_fRemaining <= 0)
			{
				RemoveLine(i);
				changed = true;
			}
		}
		if (EnsureWidgets())
			changed = true;
		if (changed)
			Layout();
	}

	//------------------------------------------------------------------------------------------------
	//! Remove a raiz e todas as linhas.
	void Destroy()
	{
		m_aLines.Clear();
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
	}

	//------------------------------------------------------------------------------------------------
	protected ARC_CfgUi GetCfg()
	{
		ARC_Runtime runtime = ARC_Runtime.Get();
		if (!runtime || !runtime.GetConfig())
			return null;
		return runtime.GetConfig().ui;
	}

	//------------------------------------------------------------------------------------------------
	// A raiz nasce na primeira mensagem, nao no construtor (o runtime pode nascer no menu principal).
	protected bool EnsureRoot()
	{
		if (m_wRoot)
			return true;
		if (!GetGame().GetWorkspace())
			return false;
		m_wRoot = ARC_UiKit.MakeRootFrame(SORT);
		return m_wRoot != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Cria os widgets das linhas que ainda nao tem. Retorna true se criou algum.
	protected bool EnsureWidgets()
	{
		bool created = false;
		foreach (ARC_NotifyLine line : m_aLines)
		{
			if (line.m_wText)
				continue;
			if (!EnsureRoot())
				return created;
			line.m_wText = ARC_UiKit.MakeText(m_wRoot, SORT + 1, 1, 1, 1, 1, -MARGIN_RIGHT, -MARGIN_BOTTOM, FONT_SIZE, LINE_WIDTH, LINE_HEIGHT);
			if (line.m_wText)
			{
				// Caixa do tamanho do texto: com alinhamento (1,1) o texto fica encostado a direita.
				FrameSlot.SetSizeToContent(line.m_wText, true);
				line.m_wText.SetText(line.m_sText);
				created = true;
			}
		}
		return created;
	}

	//------------------------------------------------------------------------------------------------
	//! A mais nova embaixo, 26 px entre linhas.
	protected void Layout()
	{
		int n = m_aLines.Count();
		for (int i = 0; i < n; i++)
		{
			TextWidget w = m_aLines[i].m_wText;
			if (!w)
				continue;
			int fromBottom = n - 1 - i;
			FrameSlot.SetPos(w, -MARGIN_RIGHT, -MARGIN_BOTTOM - fromBottom * LINE_HEIGHT);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveLine(int index)
	{
		ARC_NotifyLine line = m_aLines[index];
		if (line.m_wText)
			line.m_wText.RemoveFromHierarchy();
		m_aLines.RemoveOrdered(index);
	}
}
