//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Debug.c
// Requisitos: CORE-T10
// E1: F3 usa o catalogo de conteudo; F5 mostra o resumo do catalogo.
// E2: Insert reinicia a escaramuca no lugar do jogador; aviso ao mudar de setor; F5 tambem despeja a grade.
// Teclas de depuracao (F3/F4/F5/Delete/Insert), so com debug.enabled = true. A E9 desliga debug.enabled.
//------------------------------------------------------------------------------------------------
class ARC_Debug
{
	protected static ref ARC_Debug s_Instance;

	protected IEntity m_LastTestSoldier;
	protected bool m_bSpawnIfMissing;   // true so na troca agendada pelo Delete
	protected int m_iSquadSlot;         // E1: posicao do proximo soldado de teste num esquadrao de 8 (D-06)
	protected int m_iLastSector = -2;   // E2: setor do jogador no ultimo tick (-1 = fora da grade, -2 = desconhecido)
	protected string m_sLastOwner;
	protected float m_fSectorAccum;

	protected static const float TEST_SPAWN_DISTANCE_M = 8;
	protected static const int KILL_SWAP_DELAY_MS = 2000;
	protected static const int TEST_SQUAD_SIZE = 8;
	protected static const float SECTOR_CHECK_S = 0.5;

	//------------------------------------------------------------------------------------------------
	protected static ARC_Debug Inst()
	{
		if (!s_Instance)
			s_Instance = new ARC_Debug();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! Chamado no Shutdown do core: remove o CallLater pendente e esquece o soldado de teste.
	static void Reset()
	{
		if (!s_Instance)
			return;
		GetGame().GetCallqueue().Remove(s_Instance.PossessLast);
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Insert (E2): encerra a escaramuca atual e inicia outra centrada no jogador (mesma regra do autoStart).
	static void Action5()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		ARC_Log.Info("CORE", "Debug: restart skirmish here");
		core.DebugAutoStart();
	}

	//------------------------------------------------------------------------------------------------
	//! E2: chamado pelo core quando a escaramuca comeca (so com debug ligado). Resumo na tela.
	static void OnSkirmishStarted(notnull ARC_Core core, notnull ARC_SkirmishSetup setup)
	{
		ARC_Debug d = Inst();
		d.m_iLastSector = -2;
		d.m_fSectorAccum = SECTOR_CHECK_S;
		ARC_SectorGrid grid = core.GetGrid();
		array<int> mine = {};
		array<int> enemy = {};
		array<int> contested = {};
		grid.GetOwnedSectors(setup.playerFaction, mine);
		grid.GetOwnedSectors(setup.enemyFaction, enemy);
		grid.GetContestedSectors(contested);
		core.GetNotify().Show(string.Format(ARC_Loc.T("debug.skirmish_started"), setup.playerFaction, setup.enemyFaction,
			grid.Count(), mine.Count(), enemy.Count(), contested.Count(), Math.Round(setup.radius)), 10);
	}

	//------------------------------------------------------------------------------------------------
	//! E2: chamado pelo core a cada quadro com a escaramuca rodando (so com debug ligado).
	//! Avisa quando o jogador muda de dono de setor.
	static void Tick(float dt)
	{
		ARC_Debug d = Inst();
		d.m_fSectorAccum += dt;
		if (d.m_fSectorAccum < SECTOR_CHECK_S)
			return;
		d.m_fSectorAccum = 0;
		d.CheckPlayerSector();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPlayerSector()
	{
		ARC_Core core = ARC_Core.Get();
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (!core || !body || !core.GetActiveSetup())
			return;
		ARC_SectorGrid grid = core.GetGrid();
		vector pos = body.GetOrigin();
		int idx = grid.GetSectorIndexAt(pos);
		if (!grid.IsInArea(pos))
			idx = -1;
		string owner = "?";
		if (idx >= 0)
			owner = grid.GetSector(idx).m_sOwner;
		if (idx == m_iLastSector)
			return;
		bool firstCheck = m_iLastSector == -2;
		bool ownerChanged = owner != m_sLastOwner;
		m_iLastSector = idx;
		m_sLastOwner = owner;
		ARC_Log.Debug("ESC", string.Format("Debug: player in sector %1 owner '%2' front %3 m", idx, owner, Math.Round(grid.DistanceToFront(pos))));
		if (!ownerChanged && !firstCheck)
			return;

		string msg;
		if (owner == "?")
			msg = ARC_Loc.T("debug.sector_out");
		else if (owner == "")
			msg = ARC_Loc.T("debug.sector_contested");
		else if (owner == core.GetActiveSetup().playerFaction)
			msg = string.Format(ARC_Loc.T("debug.sector_own"), owner);
		else
			msg = string.Format(ARC_Loc.T("debug.sector_enemy"), owner);
		if (owner != "?")
			msg = msg + " " + string.Format(ARC_Loc.T("debug.sector_front"), Math.Round(grid.DistanceToFront(pos)));
		core.GetNotify().Show(msg, 5);
	}

	//------------------------------------------------------------------------------------------------
	//! F3: cria um soldado de teste da faccao do corpo atual a 8 m a frente da camera, num grupo novo.
	static void Action1()
	{
		Inst().SpawnTestSoldier();
	}

	//------------------------------------------------------------------------------------------------
	//! F4: pede a posse do ultimo soldado de teste.
	static void Action2()
	{
		ARC_Debug d = Inst();
		d.m_bSpawnIfMissing = false;
		d.PossessLast();
	}

	//------------------------------------------------------------------------------------------------
	//! F5: resumo do catalogo na tela (uma linha por faccao) e, no log, os enums (CAT-T0), a lista completa da
	//! faccao do jogador e uma composicao de 8 (teste 4 da E1).
	static void Action3()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		ARC_ContentCatalog content = core.GetContent();
		foreach (ARC_FactionContent fc : content.GetEligibleFactions())
			core.GetNotify().Show(content.SummaryLine(fc), 10);
		if (content.GetEligibleFactions().IsEmpty())
			core.GetNotify().Show(ARC_Loc.T("cat.no_factions"), 10);
		content.DumpEnums();
		// E2: com a escaramuca rodando, o mapa ASCII da grade vai para o log (forcado, sem depender do nivel DEBUG).
		if (core.IsRunning())
			core.GetGrid().DumpAscii(true);
		// E3: estado do diretor (teto, faccoes, esquadroes, limpeza, tracados) na tela e no log.
		ARC_DirectorModule director = core.GetDirector();
		if (director && director.IsActive())
		{
			string status = director.StatusLine();
			core.GetNotify().Show(status, 10);
			ARC_Log.Info("ESC", "Debug status: " + status);
			// E4: ordens e foco por faccao, e segundos sem contato
			string orders = director.OrdersLine(director.GetPlayerFaction()) + " || " + director.OrdersLine(director.GetEnemyFaction());
			string contact = string.Format("no contact %1 s", Math.Round(director.GetContactTracker().SecondsSinceContact()));
			core.GetNotify().Show(orders + " | " + contact, 10);
			ARC_Log.Info("ESC", "Debug orders: " + orders + " | " + contact);
		}
		Faction playerFaction = SCR_PlayerController.GetLocalControlledEntityFaction();
		if (playerFaction)
		{
			ARC_FactionContent mine = content.Find(playerFaction.GetFactionKey());
			if (mine)
			{
				content.DumpFaction(mine);
				array<ResourceName> prefabs = {};
				array<ARC_ERole> roles = {};
				mine.BuildSquadComposition(TEST_SQUAD_SIZE, prefabs, roles);
				foreach (int i, ResourceName p : prefabs)
					ARC_Log.Info("CORE", string.Format("Debug composition %1/%2: %3 %4", i + 1, prefabs.Count(), ARC_ContentRules.RoleName(roles[i]), p));
			}
		}

		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		ARC_Log.Info("CORE", string.Format("Debug state: method=%1 controlled=%2 thirdPerson=%3 pending=%4",
			core.GetConfig().possession.method, body, ARC_PossessionService.IsThirdPerson(body), core.GetPossession().IsPending()));
	}

	//------------------------------------------------------------------------------------------------
	//! Delete: mata o corpo atual e, 2 s depois, pede a posse do ultimo soldado de teste (simula a troca por morte).
	static void Action4()
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!ch || !ch.GetDamageManager())
		{
			ARC_Log.Warn("CORE", "Debug kill: no controlled character");
			return;
		}
		ch.GetDamageManager().SetHealthScaled(0);
		ARC_Log.Info("CORE", "Debug kill: current body killed");
		// E6: com a escaramuca rodando e o TRC ligado, a troca e do modulo (tela de troca); o debug nao disputa a posse.
		ARC_Core core = ARC_Core.Get();
		if (core && core.IsRunning() && core.GetBodySwap())
			return;
		ARC_Debug d = Inst();
		GetGame().GetCallqueue().Remove(d.PossessLast);
		d.m_bSpawnIfMissing = true;   // so o Delete cria soldado quando falta; o F4 nao
		GetGame().GetCallqueue().CallLater(d.PossessLast, KILL_SWAP_DELAY_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnTestSoldier()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;
		vector mat[4];
		world.GetCurrentCamera(mat);
		// mat[2] = frente da camera; a altura e corrigida pelo SnapToGround em SpawnCharacterWithGroup.
		vector pos = mat[3] + mat[2] * TEST_SPAWN_DISTANCE_M;

		// E1: o prefab vem do catalogo da faccao do corpo atual, na ordem de um esquadrao de 8 (lider, MG, AT, medico...).
		Faction faction = SCR_PlayerController.GetLocalControlledEntityFaction();
		ResourceName prefab;
		ARC_Core core = ARC_Core.Get();
		if (faction && core && core.GetContent())
		{
			ARC_FactionContent fc = core.GetContent().Find(faction.GetFactionKey());
			if (fc)
			{
				int slot = m_iSquadSlot % TEST_SQUAD_SIZE;
				m_iSquadSlot++;
				ARC_ERole role = ARC_FactionContent.RoleForSlot(slot, TEST_SQUAD_SIZE);
				prefab = fc.PickRole(role);
				if (!prefab.IsEmpty())
					core.GetNotify().Show(string.Format(ARC_Loc.T("debug.test_soldier"), string.Format("%1/%2", slot + 1, TEST_SQUAD_SIZE),
						ARC_ContentRules.RoleName(role), ARC_ContentRules.BaseName(prefab)), 6);
			}
		}
		if (prefab.IsEmpty())
		{
			string key = "?";
			if (faction)
				key = faction.GetFactionKey();
			ARC_Log.Warn("CORE", "Debug: catalog has no soldier for faction " + key + "; using fallback prefab");
			if (core)
				core.GetNotify().Show(string.Format(ARC_Loc.T("debug.catalog_empty"), key));
			prefab = ARC_Resources.CHAR_US_RIFLEMAN;
			if (faction && faction.GetFactionKey() == "USSR")
				prefab = ARC_Resources.CHAR_USSR_RIFLEMAN;
		}

		SCR_AIGroup group;
		m_LastTestSoldier = ARC_Util.SpawnCharacterWithGroup(prefab, pos, faction, group);
		if (m_LastTestSoldier)
			ARC_Log.Info("CORE", "Debug: test soldier spawned at " + m_LastTestSoldier.GetOrigin().ToString());
		else
			ARC_Log.Error("CORE", "Debug: test soldier spawn failed");
	}

	//------------------------------------------------------------------------------------------------
	protected void PossessLast()
	{
		ARC_Core core = ARC_Core.Get();
		if (!core)
			return;
		// Sem soldado de teste vivo e livre (nunca criado, morto ou ja e o corpo atual): cria um agora.
		IEntity current = SCR_PlayerController.GetLocalControlledEntity();
		if (ARC_PossessionService.IsDeadOrNull(m_LastTestSoldier) || m_LastTestSoldier == current)
		{
			if (!m_bSpawnIfMissing)
			{
				ARC_Log.Warn("CORE", "Debug: no free test soldier (press F3 first)");
				return;
			}
			ARC_Log.Info("CORE", "Debug: no free test soldier; spawning one");
			SpawnTestSoldier();
			if (!m_LastTestSoldier)
				return;
		}
		if (!core.GetPossession().Possess(m_LastTestSoldier))
			core.GetNotify().Show(ARC_Loc.T("core.possess_failed"));
	}
}
