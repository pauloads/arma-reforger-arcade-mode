//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_WorldMarker.c
// Requisitos: INF-03-T5
// Marcador temporario no mundo (losango e distancia) no ponto do comando. Um por vez; 4 s.
// Raiz propria na camada 9500 (HUD do mod), criada no primeiro uso. Atualizado a cada quadro pelo ARC_Input.
//------------------------------------------------------------------------------------------------
class ARC_WorldMarker
{
	protected static Widget s_wRoot;
	protected static TextWidget s_wIcon;
	protected static TextWidget s_wDist;
	protected static vector s_vPos;
	protected static float s_fUntil;

	protected static const float DURATION_SEC = 4;
	protected static const int ROOT_SORT = 9500;

	//------------------------------------------------------------------------------------------------
	static void Show(vector pos)
	{
		if (!s_wRoot)
		{
			s_wRoot = ARC_UiKit.MakeRootFrame(ROOT_SORT);
			if (!s_wRoot)
				return;
			s_wIcon = ARC_UiKit.MakeText(s_wRoot, 1, 0, 0, 0.5, 0.5, 0, 0, 28, 40, 40);
			s_wDist = ARC_UiKit.MakeText(s_wRoot, 1, 0, 0, 0.5, 0, 0, 0, 16, 120, 24);
			if (s_wIcon)
			{
				FrameSlot.SetSizeToContent(s_wIcon, true);
				s_wIcon.SetColor(Color.FromInt(ARC_UiKit.COLOR_FRIENDLY));
				s_wIcon.SetText("◆");
			}
			if (s_wDist)
			{
				FrameSlot.SetSizeToContent(s_wDist, true);
				s_wDist.SetColor(Color.FromInt(ARC_UiKit.COLOR_FRIENDLY));
			}
		}
		s_vPos = pos;
		s_fUntil = ARC_Util.Now() + DURATION_SEC;
		s_wRoot.SetVisible(true);
		Update();
	}

	//------------------------------------------------------------------------------------------------
	static void Update()
	{
		if (!s_wRoot || !s_wRoot.IsVisible())
			return;
		if (ARC_Util.Now() >= s_fUntil)
		{
			s_wRoot.SetVisible(false);
			return;
		}
		WorkspaceWidget ws = GetGame().GetWorkspace();
		BaseWorld world = GetGame().GetWorld();
		if (!ws || !world)
			return;
		vector s = ws.ProjWorldToScreen(s_vPos + Vector(0, 1, 0), world);
		bool visible = s[2] > 0;
		if (s_wIcon)
		{
			s_wIcon.SetVisible(visible);
			FrameSlot.SetPos(s_wIcon, s[0], s[1]);
		}
		if (s_wDist)
		{
			s_wDist.SetVisible(visible);
			FrameSlot.SetPos(s_wDist, s[0], s[1] + 18);
			s_wDist.SetText(string.Format("%1 m", Math.Round(vector.Distance(ARC_Util.GetPlayerPos(), s_vPos))));
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Destroy()
	{
		if (s_wRoot)
			s_wRoot.RemoveFromHierarchy();
		s_wRoot = null;
		s_wIcon = null;
		s_wDist = null;
		s_fUntil = 0;
	}
}
