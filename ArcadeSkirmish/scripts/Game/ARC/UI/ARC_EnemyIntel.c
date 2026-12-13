// ARC_EnemyIntel.c — marcadores de esquadrão inimigo no HUD, como um relato de rádio do time (pedidos do usuário,
// 12/12/2026: primeiro no helicóptero, depois em todo lugar, D-73). Chave nas assistências (assists.enemyIntel).
// Atualizado a cada quadro pelo ARC_Input (padrão do ARC_SquadRosterHud).
// Um marcador por esquadrão inimigo que alguma IA aliada percebe (PerceptionComponent, alvos ENEMY vistos
// há menos de flight.intelMaxAgeSec), como se a infantaria aliada informasse a posição. Posição do líder com
// última posição vista (BaseTarget.GetLastSeenPosition, nunca a posição atual) e um erro fixo por esquadrão
// (flight.intelErrorM). Padrão de percepção copiado de
// Support/ARC_FireSupportModule.c:1008-1033 (TickEnemyInitiative), com os lados trocados.
// Coleta a cada flight.intelUpdateSec; desenho por quadro (só projeção de até MAX_MARKERS textos).

class ARC_EnemyIntel
{
	protected ref array<vector> m_aPos = {};
	protected ref array<TextWidget> m_aIcon = {};
	protected ref array<TextWidget> m_aDist = {};
	protected Widget m_wRoot;
	protected float m_fNextScan;
	protected bool m_bHidden = true;

	protected static const int MAX_MARKERS = 12;
	protected static const int ALLY_SCAN_MAX = 60;   // percepções lidas por coleta
	protected static const int ROOT_SORT = 9490;
	protected static ref ARC_EnemyIntel s_Instance;

	//------------------------------------------------------------------------------------------------
	//! Chamado a cada quadro pelo ARC_Input. So na escaramuca, com a chave ligada e sem painel aberto.
	static void StaticUpdate()
	{
		ARC_Runtime rt = ARC_Runtime.Get();
		ARC_Core core = ARC_Core.Get();
		if (!core && s_Instance)
		{
			StaticDestroy();   // mundo trocado sem EndSkirmish: nao reusa widgets do mundo anterior
			return;
		}
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		bool show = rt && core && core.IsRunning() && player && rt.GetSettings().assists.enemyIntel && !ARC_PanelMenu.IsPanelOpen();
		// mapa aberto: a projecao pela camera do mundo cairia em lugar errado sobre o mapa (padrao de ARC_FireSupportMap.c:252)
		// Minimapa no HUD nao conta (teste de 13/12: o mod A3MiniMap abre o SCR_MapEntity em modo MINIMAP o tempo
		// todo e os marcadores so apareciam com o minimapa suspenso, ao abrir menus ou o mapa). Filtro de modo como
		// em ARC_FireSupportMap.OnMapOpen.
		if (IsScreenMapOpen())
			show = false;
		if (!s_Instance)
		{
			if (!show)
				return;
			s_Instance = new ARC_EnemyIntel();
		}
		if (!show)
		{
			s_Instance.Hide();
			return;
		}
		s_Instance.Update(true, rt.GetConfig().flight, player.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	//! Mapa aberto cobrindo a tela (qualquer modo menos o minimapa do HUD). SCR_MapEntity.GetMapConfig, SCR_MapEntity.c:116.
	protected static bool IsScreenMapOpen()
	{
		SCR_MapEntity mapEnt = SCR_MapEntity.GetMapInstance();
		if (!mapEnt || !mapEnt.IsOpen())
			return false;
		MapConfiguration cfg = mapEnt.GetMapConfig();
		if (cfg && cfg.MapEntityMode == EMapEntityMode.MINIMAP)
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void StaticDestroy()
	{
		if (s_Instance)
			s_Instance.Destroy();
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Coleta (no intervalo) e desenha. 'show' = falso esconde tudo.
	void Update(bool show, ARC_CfgFlight cfg, vector heliPos)
	{
		if (!show || !cfg.enemyIntel)
		{
			Hide();
			return;
		}
		float now = ARC_Util.Now();
		if (now >= m_fNextScan)
		{
			m_fNextScan = now + cfg.intelUpdateSec;
			Scan(cfg);
		}
		m_bHidden = false;
		m_fMinDist = cfg.intelMinDistM;
		Draw(heliPos);
	}

	//------------------------------------------------------------------------------------------------
	protected void Scan(ARC_CfgFlight cfg)
	{
		m_aPos.Clear();
		ARC_Core core = ARC_Core.Get();
		if (!core || !core.IsRunning())
			return;
		ARC_DirectorModule director = core.GetDirector();
		if (!director)
			return;
		string mine = director.GetPlayerFaction();
		if (mine.IsEmpty())
			return;   // sem faccao do jogador, todo esquadrao pareceria inimigo
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();

		// esquadroes inimigos percebidos por algum aliado: a visao mais recente de cada um
		array<ARC_Squad> known = {};
		array<vector> seenPos = {};
		array<float> seenAge = {};
		int scanned = 0;
		foreach (ARC_Squad s : director.GetSquads())
		{
			if (s.m_sFaction != mine)
				continue;
			foreach (IEntity mem : s.m_aMembers)
			{
				if (!mem || mem == player || scanned >= ALLY_SCAN_MAX)
					continue;
				scanned++;
				PerceptionComponent perc = PerceptionComponent.Cast(mem.FindComponent(PerceptionComponent));
				if (!perc)
					continue;
				array<BaseTarget> targets = {};
				perc.GetTargetsList(targets, ETargetCategory.ENEMY);
				foreach (BaseTarget bt : targets)
				{
					if (!bt || bt.GetTimeSinceSeen() >= cfg.intelMaxAgeSec)
						continue;
					ARC_Squad enemy = director.FindSquadOf(bt.GetTargetEntity());
					if (!enemy || enemy.m_sFaction == mine)
						continue;
					float age = bt.GetTimeSinceSeen();
					int k = known.Find(enemy);
					if (k < 0)
					{
						known.Insert(enemy);
						seenPos.Insert(bt.GetLastSeenPosition());
						seenAge.Insert(age);
					}
					else if (age < seenAge[k])
					{
						seenPos[k] = bt.GetLastSeenPosition();
						seenAge[k] = age;
					}
				}
			}
		}
		int bySight = known.Count();

		// contato por proximidade (teste de 13/12: a pe, os marcadores sumiam). O jogo reduz a simulacao da IA
		// longe da camera (LOD a cada 100 m, SCR_AIGroup.c:118): a percepcao dos aliados distantes para de
		// atualizar e o alvo envelhece. Esquadrao inimigo a ate intelContactM de um esquadrao aliado conta como
		// informado, na posicao atual do lider (o erro fixo continua).
		if (cfg.intelContactM > 0)
		{
			float c2 = cfg.intelContactM * cfg.intelContactM;
			array<vector> allyPos = {};
			foreach (ARC_Squad a : director.GetSquads())
			{
				if (a.m_sFaction == mine && a.GetLeader())   // sem lider, GetPosition cai no alvo da ordem (posicao velha)
					allyPos.Insert(a.GetPosition());
			}
			foreach (ARC_Squad en : director.GetSquads())
			{
				if (en.m_sFaction == mine || !en.GetLeader() || known.Find(en) >= 0)
					continue;
				vector ep = en.GetPosition();
				foreach (vector ap : allyPos)
				{
					if (vector.DistanceSq(ap, ep) <= c2)
					{
						known.Insert(en);
						seenPos.Insert(ep);
						seenAge.Insert(0);
						break;
					}
				}
			}
		}
		if (ARC_Log.IsDebug("AER"))
			ARC_Log.Debug("AER", string.Format("Intel squads=%1 sight=%2 contact=%3", known.Count(), bySight, known.Count() - bySight));

		foreach (int i, ARC_Squad e : known)
		{
			if (m_aPos.Count() >= MAX_MARKERS)
				break;
			vector p = seenPos[i];
			// erro fixo por esquadrao (derivado do id): o marcador nao pula a cada coleta
			float ang = (e.m_iId * 137.5) * Math.DEG2RAD;
			int h = e.m_iId * 7919;
			h = h - (h / 100) * 100;   // sem operador % no Enforce
			float r = cfg.intelErrorM * (0.4 + 0.6 * h / 100.0);
			p[0] = p[0] + Math.Cos(ang) * r;
			p[2] = p[2] + Math.Sin(ang) * r;
			m_aPos.Insert(p);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected float m_fMinDist = 100;

	protected void Draw(vector heliPos)
	{
		if (!m_wRoot)
			Create();
		if (!m_wRoot)
			return;
		WorkspaceWidget ws = GetGame().GetWorkspace();
		BaseWorld world = GetGame().GetWorld();
		if (!ws || !world)
			return;
		for (int i = 0; i < MAX_MARKERS; i++)
		{
			TextWidget icon = m_aIcon[i];
			TextWidget dist = m_aDist[i];
			bool vis = false;
			vector s;
			// perto demais o erro de posicao engana (o marcador pode cair atras do jogador); ali ele ve o inimigo
			if (i < m_aPos.Count() && vector.Distance(heliPos, m_aPos[i]) >= m_fMinDist)
			{
				s = ws.ProjWorldToScreen(m_aPos[i] + Vector(0, 2, 0), world);
				vis = s[2] > 0;
			}
			if (icon)
			{
				icon.SetVisible(vis);
				if (vis)
					FrameSlot.SetPos(icon, s[0], s[1]);
			}
			if (dist)
			{
				dist.SetVisible(vis);
				if (vis)
				{
					FrameSlot.SetPos(dist, s[0], s[1] + 20);
					dist.SetText(string.Format("%1 m", Math.Round(vector.Distance(heliPos, m_aPos[i]))));
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Create()
	{
		m_wRoot = ARC_UiKit.MakeRootFrame(ROOT_SORT);
		if (!m_wRoot)
			return;
		for (int i = 0; i < MAX_MARKERS; i++)
		{
			TextWidget icon = ARC_UiKit.MakeText(m_wRoot, 1, 0, 0, 0.5, 0.5, 0, 0, 26, 40, 40);
			if (icon)
			{
				FrameSlot.SetSizeToContent(icon, true);
				icon.SetColor(Color.FromInt(ARC_UiKit.COLOR_ENEMY));
				icon.SetText("V");   // "X" e o marcador da orbita/pouso
				icon.SetVisible(false);
			}
			TextWidget dist = ARC_UiKit.MakeText(m_wRoot, 1, 0, 0, 0.5, 0, 0, 0, 14, 120, 20);
			if (dist)
			{
				FrameSlot.SetSizeToContent(dist, true);
				dist.SetColor(Color.FromInt(ARC_UiKit.COLOR_ENEMY));
				dist.SetVisible(false);
			}
			m_aIcon.Insert(icon);
			m_aDist.Insert(dist);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (m_bHidden)
			return;   // ja escondido: nada a fazer a cada quadro
		m_bHidden = true;
		m_aPos.Clear();
		m_fNextScan = 0;
		foreach (TextWidget t : m_aIcon)
		{
			if (t)
				t.SetVisible(false);
		}
		foreach (TextWidget d : m_aDist)
		{
			if (d)
				d.SetVisible(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Destroy()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_aIcon.Clear();
		m_aDist.Clear();
		m_aPos.Clear();
		m_fNextScan = 0;
	}
}
