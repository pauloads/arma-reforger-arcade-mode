//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Input.c
// Requisitos: CORE-T9 (D-18)
// Leitura por sondagem das acoes ARC_* a cada quadro. Padrao de CLD_RIS.c:256-283.
//------------------------------------------------------------------------------------------------
class ARC_Input
{
	//------------------------------------------------------------------------------------------------
	//! Chamado a cada quadro pelo ARC_Runtime.
	void Update()
	{
		InputManager im = GetGame().GetInputManager();
		if (!im)
			return;
		ARC_Core core = ARC_Core.Get();

		if (ARC_PanelMenu.IsPanelOpen())
		{
			im.ActivateContext("ARC_MenuContext");
			ARC_Page page = ARC_PanelMenu.GetCurrentPage();
			if (!page)
				return;
			if (im.GetActionTriggered("ARC_MenuUp"))
				page.OnNavigate(0, -1);
			if (im.GetActionTriggered("ARC_MenuDown"))
				page.OnNavigate(0, 1);
			if (im.GetActionTriggered("ARC_MenuLeft"))
				page.OnNavigate(-1, 0);
			if (im.GetActionTriggered("ARC_MenuRight"))
				page.OnNavigate(1, 0);
			if (im.GetActionTriggered("ARC_MenuConfirm"))
				page.OnConfirm();
			if (im.GetActionTriggered("ARC_MenuBack"))
				page.OnBack();
			if (im.GetActionTriggered("ARC_MenuQuick"))
				page.OnQuick();
			return;
		}

		// F10, F11 e T so existem nos mundos do mod (com ARC_Core). Em outros cenarios so as teclas herdadas (EM) funcionam.
		if (!core)
			return;

		im.ActivateContext("ARC_Context");
		if (im.GetActionTriggered("ARC_OpenSetup"))
			OnOpenSetup();
		if (im.GetActionTriggered("ARC_OpenAssists"))
			OnOpenAssists();
		if (im.GetActionTriggered("ARC_CommandWheel"))
			OnCommandWheel();

		if (core.GetConfig().debugging.enabled)
		{
			im.ActivateContext("ARC_DebugContext");
			if (im.GetActionTriggered("ARC_Debug1"))
				ARC_Debug.Action1();
			if (im.GetActionTriggered("ARC_Debug2"))
				ARC_Debug.Action2();
			if (im.GetActionTriggered("ARC_Debug3"))
				ARC_Debug.Action3();
			if (im.GetActionTriggered("ARC_Debug4"))
				ARC_Debug.Action4();
		}
	}

	//------------------------------------------------------------------------------------------------
	// E0: so registram em log e abrem a pagina de teste. E5/E7/E8 trocam pelo comportamento real.
	protected void OnOpenSetup()
	{
		ARC_Log.Info("CORE", "Action ARC_OpenSetup");
		ARC_PanelMenu.OpenWithPage(new ARC_TestPage());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnOpenAssists()
	{
		ARC_Log.Info("CORE", "Action ARC_OpenAssists");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCommandWheel()
	{
		ARC_Log.Info("CORE", "Action ARC_CommandWheel");
	}
}
