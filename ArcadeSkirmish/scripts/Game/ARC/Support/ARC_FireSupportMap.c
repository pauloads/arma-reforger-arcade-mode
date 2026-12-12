//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_FireSupportMap.c
// Requisitos: ART-02-T5 (prova S6, pedido pelo mapa), ART-02-T6 (desenho no mapa); R-34
// UI do mapa vanilla: entrada no menu radial do mapa (plano A, padrao SCR_SetRallyPointCommand.c:57-66) ou
// clique simples armado pela roda (plano B, GetOnSelection + ScreenToWorld). Desenho num CanvasWidget proprio
// (padrao SCR_MapDescriptorManualCameraComponent.c:67-95), so com o mapa aberto. Sem modded (D-60).
//------------------------------------------------------------------------------------------------
class ARC_FireSupportMap
{
	protected ARC_FireSupportModule m_Owner;
	protected bool m_bOpen;
	protected bool m_bOpenedByMenu;             // aberto sem o item mapa: fecha sozinho apos o pedido
	protected bool m_bArmed;                    // pedido pelo mapa armado pela roda (plano B usa so assim)
	protected SCR_SelectionMenuEntry m_Entry;
	protected SCR_MapRadialUI m_Radial;
	protected Widget m_wRoot;
	protected CanvasWidget m_wCanvas;
	protected TextWidget m_wStatus;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref LineDrawCommand m_RangeMax;
	protected ref LineDrawCommand m_RangeMin;
	protected ref PolygonDrawCommand m_Marker;
	protected ref PolygonDrawCommand m_Area;
	protected bool m_bLoggedDraw;

	protected static const int ROOT_SORT = 9400;
	protected static const int CIRCLE_SEGMENTS = 48;
	protected static const int COLOR_RANGE = 0xC04A90E2;
	protected static const int COLOR_RANGE_MIN = 0x904A90E2;
	protected static const int COLOR_MARKER = 0xFF4A90E2;
	protected static const int COLOR_AREA = 0x60E24A4A;
	protected static const float MARKER_PX = 8;

	//------------------------------------------------------------------------------------------------
	void ARC_FireSupportMap(ARC_FireSupportModule owner)
	{
		m_Owner = owner;
	}

	//------------------------------------------------------------------------------------------------
	void Init()
	{
		SCR_MapEntity.GetOnMapOpen().Insert(OnMapOpen);
		SCR_MapEntity.GetOnMapClose().Insert(OnMapClose);
	}

	//------------------------------------------------------------------------------------------------
	void Shutdown()
	{
		SCR_MapEntity.GetOnMapOpen().Remove(OnMapOpen);
		SCR_MapEntity.GetOnMapClose().Remove(OnMapClose);
		Detach();
	}

	//------------------------------------------------------------------------------------------------
	//! Entrada "Fogo pelo mapa" da roda: arma o pedido e abre o mapa vanilla.
	void ArmAndOpen()
	{
		m_bArmed = true;
		// Pelo item mapa do personagem (padrao SCR_TaskManagerUIComponent.c:197-205): assim o M fecha o mapa como
		// sempre. Aberto direto pelo MenuManager, o M nao fechava (teste de 11/12/2026).
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		SCR_GadgetManagerComponent gm = null;
		if (player)
			gm = SCR_GadgetManagerComponent.GetGadgetManager(player);
		IEntity mapGadget = null;
		if (gm)
			mapGadget = gm.GetGadgetByType(EGadgetType.MAP);
		if (mapGadget)
		{
			m_bOpenedByMenu = false;
			gm.SetGadgetMode(mapGadget, EGadgetMode.IN_HAND);
			ARC_Log.Debug("ART", "map request armed; opening map via gadget");
			return;
		}
		// Sem item mapa: abre a tela direto e a fecha sozinho depois do pedido.
		m_bOpenedByMenu = true;
		ARC_Log.Debug("ART", "map request armed; no map gadget, opening MapMenu directly");
		MenuBase menu = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.MapMenu);
		if (!menu)
			ARC_Log.Warn("ART", "OpenMenu(MapMenu) returned null (R-34)");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMapOpen(MapConfiguration config)
	{
		if (config && config.MapEntityMode != EMapEntityMode.FULLSCREEN)
			return;
		if (!m_Owner || !m_Owner.IsActive())
			return;
		m_bOpen = true;
		m_Radial = SCR_MapRadialUI.GetInstance();
		if (m_Radial)
		{
			m_Radial.GetOnMenuInitInvoker().Insert(OnRadialInit);
			m_Radial.GetOnEntryPerformedInvoker().Insert(OnRadialPerformed);
		}
		else
		{
			SCR_MapEntity.GetOnSelection().Insert(OnSelection);
		}
		ARC_Log.Debug("ART", string.Format("map open radial=%1 config=%2 armed=%3", m_Radial != null, config != null, m_bArmed));
		if (m_bArmed)
		{
			if (m_Radial)
				ARC_Runtime.Get().GetNotify().Show(ARC_Loc.T("art.map_armed"));
			else
				ARC_Runtime.Get().GetNotify().Show(ARC_Loc.T("art.map_armed_click"));
		}
		CreateCanvas();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMapClose(MapConfiguration config)
	{
		if (config && config.MapEntityMode != EMapEntityMode.FULLSCREEN)
			return;
		Detach();
	}

	//------------------------------------------------------------------------------------------------
	protected void Detach()
	{
		if (m_Radial)
		{
			m_Radial.GetOnMenuInitInvoker().Remove(OnRadialInit);
			m_Radial.GetOnEntryPerformedInvoker().Remove(OnRadialPerformed);
		}
		SCR_MapEntity.GetOnSelection().Remove(OnSelection);
		m_Radial = null;
		m_Entry = null;
		m_bOpen = false;
		m_bArmed = false;
		DestroyCanvas();
	}

	//------------------------------------------------------------------------------------------------
	//! Plano A: o radial se preenche ao abrir (SCR_MapRadialUI.c:142); a entrada e recriada a cada vez.
	protected void OnRadialInit()
	{
		if (!m_Radial)
			return;
		m_Entry = m_Radial.AddRadialEntry(ARC_Loc.T("art.map_entry"));
	}

	//------------------------------------------------------------------------------------------------
	protected void OnRadialPerformed(SCR_SelectionMenuEntry entry, float worldPos[2])
	{
		if (!entry || entry != m_Entry || !m_Owner)
			return;
		Pick(worldPos[0], worldPos[1], "RADIAL");
	}

	//------------------------------------------------------------------------------------------------
	//! Plano B: clique simples (coordenadas de tela escaladas, SCR_MapEntity.c:848), so com o pedido armado.
	protected void OnSelection(vector selectionPos)
	{
		if (!m_bArmed || !m_Owner)
			return;
		SCR_MapEntity mapEnt = SCR_MapEntity.GetMapInstance();
		if (!mapEnt)
			return;
		float wx;
		float wz;
		mapEnt.ScreenToWorld(selectionPos[0], selectionPos[1], wx, wz);
		m_bArmed = false;
		Pick(wx, wz, "SELECTION");
	}

	//------------------------------------------------------------------------------------------------
	protected void Pick(float wx, float wz, string via)
	{
		vector target = ARC_Util.SnapToGround(Vector(wx, 0, wz));
		vector player = ARC_Util.GetPlayerPos();
		ARC_Log.Debug("ART", string.Format("map pick world=%1,%2 player=%3,%4 dist=%5 via=%6", Math.Round(wx), Math.Round(wz),
			Math.Round(player[0]), Math.Round(player[2]), Math.Round(ARC_Util.DistXZ(player, target)), via));
		m_Owner.RequestFire(target, true);
		if (m_bOpenedByMenu)
		{
			m_bOpenedByMenu = false;
			GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.MapMenu);
		}
	}

	//------------------------------------------------------------------------------------------------
	// ART-02-T6 — Desenho
	//------------------------------------------------------------------------------------------------
	protected void CreateCanvas()
	{
		DestroyCanvas();
		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;
		m_wRoot = ARC_UiKit.MakeRootFrame(ROOT_SORT);
		if (!m_wRoot)
			return;
		m_wCanvas = CanvasWidget.Cast(ws.CreateWidget(GameLibWidgetType.CanvasWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 1, m_wRoot));
		if (m_wCanvas)
		{
			FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
			FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
			FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		}
		else
			ARC_Log.Warn("ART", "CanvasWidget creation failed; no map drawing (R-34)");
		m_wStatus = ARC_UiKit.MakeText(m_wRoot, 2, 0, 1, 0, 1, 40, -40, 20, 500, 30);

		m_RangeMax = new LineDrawCommand();
		m_RangeMax.m_iColor = COLOR_RANGE;
		m_RangeMax.m_fWidth = 2;
		m_RangeMax.m_bShouldEnclose = true;
		m_RangeMin = new LineDrawCommand();
		m_RangeMin.m_iColor = COLOR_RANGE_MIN;
		m_RangeMin.m_fWidth = 1;
		m_RangeMin.m_bShouldEnclose = true;
		m_Marker = new PolygonDrawCommand();
		m_Marker.m_iColor = COLOR_MARKER;
		m_Area = new PolygonDrawCommand();
		m_Area.m_iColor = COLOR_AREA;
		m_bLoggedDraw = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyCanvas()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wCanvas = null;
		m_wStatus = null;
		m_aCommands.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado a cada quadro pelo ARC_Input; so trabalha com o mapa aberto.
	static void StaticUpdate()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		ARC_FireSupportModule art = core.GetFireSupport();
		if (!art || !art.GetMap())
			return;
		art.GetMap().Update();
	}

	//------------------------------------------------------------------------------------------------
	void Update()
	{
		if (!m_bOpen || !m_wRoot)
			return;
		SCR_MapEntity mapEnt = SCR_MapEntity.GetMapInstance();
		if (!mapEnt || !mapEnt.IsOpen())
			return;

		m_aCommands.Clear();
		ARC_MortarTeam team = m_Owner.GetPlayerTeam();
		ARC_CfgArt cfg = ARC_Runtime.Get().GetConfig().art;
		bool alive = team && team.IsAlive() && team.m_Mortar;
		if (alive)
		{
			vector mp = team.m_Mortar.GetOrigin();
			Circle(mapEnt, mp, cfg.maxRange, m_RangeMax);
			m_aCommands.Insert(m_RangeMax);
			Circle(mapEnt, mp, cfg.minRange, m_RangeMin);
			m_aCommands.Insert(m_RangeMin);
			int sx;
			int sy;
			mapEnt.WorldToScreen(mp[0], mp[2], sx, sy, true);
			m_Marker.m_Vertices = {sx, sy - MARKER_PX, sx + MARKER_PX, sy, sx, sy + MARKER_PX, sx - MARKER_PX, sy};
			m_aCommands.Insert(m_Marker);
			if (!m_bLoggedDraw)
			{
				m_bLoggedDraw = true;
				WorkspaceWidget ws = GetGame().GetWorkspace();
				ARC_Log.Debug("ART", string.Format("map draw mortar world=%1,%2 screen=%3,%4 dpiScale(100)=%5", Math.Round(mp[0]), Math.Round(mp[2]), sx, sy, ws.DPIScale(100)));
			}
		}
		vector target;
		if (m_Owner.GetPlayerMissionTarget(target))
		{
			FilledCircle(mapEnt, target, cfg.areaRadius, m_Area);
			m_aCommands.Insert(m_Area);
		}
		if (m_wCanvas)
			m_wCanvas.SetDrawCommands(m_aCommands);

		if (m_wStatus)
		{
			if (alive)
				m_wStatus.SetText(string.Format(ARC_Loc.T("art.map_ready"), team.m_iAmmo));
			else
				m_wStatus.SetText(string.Format(ARC_Loc.T("art.map_status"), m_Owner.RespawnRemaining()));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Circulo (contorno fechado) em pixels de tela.
	protected void Circle(SCR_MapEntity mapEnt, vector c, float r, LineDrawCommand cmd)
	{
		array<float> v = {};
		int sx;
		int sy;
		for (int i = 0; i < CIRCLE_SEGMENTS; i++)
		{
			float a = Math.PI2 * i / CIRCLE_SEGMENTS;
			mapEnt.WorldToScreen(c[0] + Math.Cos(a) * r, c[2] + Math.Sin(a) * r, sx, sy, true);
			v.Insert(sx);
			v.Insert(sy);
		}
		cmd.m_Vertices = v;
	}

	//------------------------------------------------------------------------------------------------
	protected void FilledCircle(SCR_MapEntity mapEnt, vector c, float r, PolygonDrawCommand cmd)
	{
		array<float> v = {};
		int sx;
		int sy;
		for (int i = 0; i < CIRCLE_SEGMENTS; i++)
		{
			float a = Math.PI2 * i / CIRCLE_SEGMENTS;
			mapEnt.WorldToScreen(c[0] + Math.Cos(a) * r, c[2] + Math.Sin(a) * r, sx, sy, true);
			v.Insert(sx);
			v.Insert(sy);
		}
		cmd.m_Vertices = v;
	}
}
