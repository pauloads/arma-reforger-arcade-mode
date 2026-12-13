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
		ARC_WorldMarker.Update();   // E7 (INF-03-T5)
		ARC_SquadRosterHud.Update();   // E10 (INF-06-T2, PRG-04-T4)
		ARC_EnemyIntel.StaticUpdate();   // D-73: esquadroes inimigos avistados pelos aliados
		ARC_FireSupportMap.StaticUpdate();   // E11 (ART-02-T6): so desenha com o mapa aberto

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
			if (im.GetActionTriggered("ARC_Debug5"))
				ARC_Debug.Action5();   // E2: Insert
			if (im.GetActionTriggered("ARC_DebugFlight"))
				ARC_FlightProbe.Cycle();   // fase-2/E0 (AER-T0): Num8 ou ] (KC_BACKSLASH, sem teclado numerico)
		}
	}

	//------------------------------------------------------------------------------------------------
	// E5: F10 abre a configuracao da escaramuca. E7/E8 trocam os outros pelo comportamento real.
	protected void OnOpenSetup()
	{
		ARC_Log.Info("CORE", "Action ARC_OpenSetup");
		ARC_Core core = ARC_Core.Get();
		if (core)
			core.OpenSetupPage();   // E5 (ESC-01-T8)
	}

	//------------------------------------------------------------------------------------------------
	//! E8 (PRG-04-T1): F11 abre as assistencias, com ou sem escaramuca, se nenhuma pagina estiver aberta.
	protected void OnOpenAssists()
	{
		ARC_Core core = ARC_Core.Get();
		if (ARC_PanelMenu.IsPanelOpen() || (core && core.GetPossession().IsPending()))
			return;
		ARC_PanelMenu.OpenWithPage(new ARC_AssistsPage());
	}

	//------------------------------------------------------------------------------------------------
	//! E7 (INF-03-T2): abre a roda se o jogador lidera um esquadrao com membros vivos.
	protected void OnCommandWheel()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core || !core.IsRunning() || ARC_PanelMenu.IsPanelOpen() || core.GetPossession().IsPending())
			return;
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (!body || !ARC_Util.IsAlive(body))
			return;
		ARC_SquadCommandModule inf = core.GetCommand();
		ARC_DirectorModule director = core.GetDirector();
		ARC_FireSupportModule art = core.GetFireSupport();   // E11 (QT-16): sem comando, T abre a roda so de apoio
		ARC_Squad squad = null;
		if (director)
			squad = director.FindSquadOf(body);
		string refusal = "";
		if (!inf || !director)
			refusal = "-";
		else if (!squad || !squad.m_bPlayerLeads)
			refusal = "cmd.not_leader";
		else
		{
			int others = 0;
			foreach (IEntity m : squad.m_aMembers)
			{
				if (m && m != body && ARC_Util.IsAlive(m))
					others++;
			}
			if (others == 0)
				refusal = "cmd.no_members";
		}
		if (!refusal.IsEmpty())
		{
			if (art)
			{
				ARC_AimResult fireAim = ARC_AimPoint.Compute(core.GetConfig().art.aimMaxRange);
				ARC_PanelMenu.OpenWithPage(new ARC_CommandWheelPage(null, fireAim, ARC_EWheelMenu.FIRE, true));
				return;
			}
			if (refusal != "-")
				core.GetNotify().Show(ARC_Loc.T(refusal));
			return;
		}
		ARC_AimResult aim = ARC_AimPoint.Compute(core.GetConfig().command.maxRange);
		ARC_PanelMenu.OpenWithPage(new ARC_CommandWheelPage(squad, aim));
	}
}
