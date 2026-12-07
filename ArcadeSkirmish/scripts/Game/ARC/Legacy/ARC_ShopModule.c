//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_ShopModule.c
// Requisitos: LEG-T5 (EM F4, reduzido pela D-44)
// Port de CLD_RIS.c: HandleKeys (:263-353), CheckCatalog (:359-408), ToggleShop/MoveSelection/JumpCategory
// (:546-590), BuySelected/Buy (:593-653), BuyVehicle (:858-917) e RefreshShop (:1932-2012).
// D-44: so veiculos e sem pontos (toda compra e de graca); sem servicos, armas, caixas, tripulacao,
// modo livre, conserto e chat. Sem SCR_HintManagerComponent (D-12): as instrucoes ficam no proprio painel.
//------------------------------------------------------------------------------------------------
class ARC_ShopModule : ARC_GlobalModule
{
	protected bool m_bShopOpen;
	protected int m_iSelected;	// indice dentro de m_aVisible

	protected ref array<ref ARC_ShopItem> m_aItems = {};	// veiculos (lista fixa)
	protected ref array<ARC_ShopItem> m_aVisible = {};		// o que aparece na loja
	protected bool m_bCatalogChecked;

	protected int m_iNextKeyTime;
	protected TextWidget m_wLastShop;	// para redesenhar quando o HUD cria o widget

	//------------------------------------------------------------------------------------------------
	override string GetId() { return "SHP"; }

	//------------------------------------------------------------------------------------------------
	override void Init(ARC_Runtime runtime)
	{
		ARC_LegacyCatalog.Fill(m_aItems);
		ARC_Log.Info("SHP", "Mod ativo. Itens no catalogo: " + m_aItems.Count().ToString());
	}

	//------------------------------------------------------------------------------------------------
	override void Tick(float dt)
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		TextWidget shop = GetShopText();
		if (shop != m_wLastShop)
		{
			m_wLastShop = shop;
			RefreshShop();
		}

		HandleKeys();
	}

	//------------------------------------------------------------------------------------------------
	bool IsShopOpen() { return m_bShopOpen; }

	//------------------------------------------------------------------------------------------------
	protected TextWidget GetShopText()
	{
		ARC_HudModule hud = ARC_HudModule.Cast(ARC_Runtime.Get().FindGlobal("HUD"));
		if (!hud)
			return null;
		return hud.GetShopText();
	}

	//------------------------------------------------------------------------------------------------
	protected void Msg(string text, int durationMs)
	{
		ARC_Log.Info("SHP", text);
		ARC_Runtime.Get().GetNotify().Show(text, durationMs / 1000.0);
	}

	//------------------------------------------------------------------------------------------------
	// TECLAS
	//------------------------------------------------------------------------------------------------
	protected bool Pressed(string action)
	{
		InputManager im = GetGame().GetInputManager();
		return im && im.GetActionTriggered(action);
	}

	//------------------------------------------------------------------------------------------------
	protected void HandleKeys()
	{
		InputManager im = GetGame().GetInputManager();
		if (!im)
			return;

		// ativa as teclas da loja (definidas em Configs/System/chimeraInputCommon.conf)
		im.ActivateContext("ARC_LegacyContext");

		// navegacao da loja com prioridade alta (na torre, PgUp/PgDn tambem regulam a mira)
		if (m_bShopOpen)
			im.ActivateContext("ARC_LegShopContext");

		int now = System.GetTickCount();
		if (now < m_iNextKeyTime)
			return;

		if (Pressed("ARC_LegShop"))
		{
			ARC_Log.Info("SHP", "F6 pressionado");
			ToggleShop();
			m_iNextKeyTime = now + 300;
			return;
		}

		if (!m_bShopOpen)
			return;

		if (Pressed("ARC_LegNext"))
			MoveSelection(1);
		else if (Pressed("ARC_LegPrev"))
			MoveSelection(-1);
		else if (Pressed("ARC_LegCatNext"))
			JumpCategory(1);
		else if (Pressed("ARC_LegCatPrev"))
			JumpCategory(-1);
		else if (Pressed("ARC_LegBuy"))
		{
			BuySelected();
			m_iNextKeyTime = now + 1000;
		}
	}

	//------------------------------------------------------------------------------------------------
	// LOJA
	//------------------------------------------------------------------------------------------------
	//! Monta a lista da loja (D-44: so os veiculos do catalogo fixo, uma vez).
	protected void CheckCatalog()
	{
		if (m_bCatalogChecked)
			return;

		m_bCatalogChecked = true;
		m_aVisible.Clear();
		m_iSelected = 0;

		int vehicles;
		foreach (ARC_ShopItem item : m_aItems)
		{
			if (item.IsAvailable())
			{
				m_aVisible.Insert(item);
				vehicles++;
			}
		}

		ARC_Log.Info("SHP", string.Format("Loja montada: %1 veiculos de %2", vehicles, m_aItems.Count()));
	}

	//------------------------------------------------------------------------------------------------
	void ToggleShop()
	{
		CheckCatalog();
		m_bShopOpen = !m_bShopOpen;
		RefreshShop();
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveSelection(int delta)
	{
		int count = m_aVisible.Count();
		if (count == 0)
			return;

		m_iSelected = (m_iSelected + delta + count) % count;
		RefreshShop();
	}

	//------------------------------------------------------------------------------------------------
	protected void JumpCategory(int dir)
	{
		int count = m_aVisible.Count();
		if (count == 0)
			return;

		string current = m_aVisible[m_iSelected].m_sCategory;
		int idx = m_iSelected;
		for (int n = 0; n < count; n++)
		{
			idx = (idx + dir + count) % count;
			if (m_aVisible[idx].m_sCategory != current)
				break;
		}

		// ao voltar, vai para o primeiro item da categoria
		if (dir < 0)
		{
			string cat = m_aVisible[idx].m_sCategory;
			while (idx > 0 && m_aVisible[idx - 1].m_sCategory == cat)
				idx--;
		}

		m_iSelected = idx;
		RefreshShop();
	}

	//------------------------------------------------------------------------------------------------
	protected void BuySelected()
	{
		if (m_aVisible.IsEmpty())
		{
			Msg(ARC_Loc.T("legacy.shop_empty"), 5000);
			return;
		}

		Buy(m_aVisible[m_iSelected]);
	}

	//------------------------------------------------------------------------------------------------
	protected void Buy(ARC_ShopItem item)
	{
		if (!Replication.IsServer())
		{
			Msg(ARC_Loc.T("legacy.host_only"), 5000);
			return;
		}

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		BuyVehicle(item, player);
		RefreshShop();
	}

	//------------------------------------------------------------------------------------------------
	protected bool BuyVehicle(ARC_ShopItem item, IEntity player)
	{
		Resource res = item.GetResource();
		if (!res || !res.IsValid())
		{
			Msg(ARC_Loc.T("legacy.vehicle_failed"), 4000);
			return false;
		}

		// distancia de acordo com o tamanho
		float dist = 9;
		if (item.m_sCategory == "Blindados" || item.m_sCategory == "Pesados" || item.m_sCategory == "Caminhoes")
			dist = 13;
		if (item.m_sCategory == "Aereos")
			dist = 18;
		if (CompartmentAccessComponent.GetVehicleIn(player))
			dist += 8;

		vector mat[4];
		player.GetWorldTransform(mat);
		vector fwd = mat[2];
		fwd[1] = 0;
		if (fwd.NormalizeSize() < 0.01)
			fwd = "0 0 1";

		vector pos = mat[3] + fwd * dist;
		BaseWorld world = GetGame().GetWorld();
		pos[1] = world.GetSurfaceY(pos[0], pos[2]) + 0.3;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		// veiculo virado de lado para o jogador (facil de entrar)
		vector right = Vector(fwd[2], 0, -fwd[0]);
		params.Transform[0] = fwd;
		params.Transform[1] = "0 1 0";
		params.Transform[2] = -right;
		params.Transform[3] = pos;

		IEntity vehicle = GetGame().SpawnEntityPrefab(res, world, params);
		if (!vehicle)
		{
			Msg(string.Format(ARC_Loc.T("legacy.vehicle_spawn_failed"), item.m_sName), 4000);
			return false;
		}

		Msg(string.Format(ARC_Loc.T("legacy.bought"), item.m_sName), 4000);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshShop()
	{
		TextWidget wShop = GetShopText();
		if (!wShop)
			return;

		if (!m_bShopOpen)
		{
			wShop.SetText("");
			return;
		}

		string s = ARC_Loc.T("legacy.shop_title") + "\n";

		int count = m_aVisible.Count();
		if (count == 0)
		{
			s += ARC_Loc.T("legacy.shop_nothing");
			wShop.SetText(s);
			return;
		}

		if (m_iSelected >= count)
			m_iSelected = 0;

		int listRows = ARC_Runtime.Get().GetConfig().shop.listRows;
		int first = m_iSelected - listRows / 2;
		if (first > count - listRows)
			first = count - listRows;
		if (first < 0)
			first = 0;

		int last = first + listRows;
		if (last > count)
			last = count;

		if (first > 0)
			s += "     ...\n";

		string lastCat;
		for (int i = first; i < last; i++)
		{
			ARC_ShopItem item = m_aVisible[i];
			if (item.m_sCategory != lastCat)
			{
				s += "  [" + item.m_sCategory + "]\n";
				lastCat = item.m_sCategory;
			}

			string marker = "      ";
			if (i == m_iSelected)
				marker = "  >> ";

			s += string.Format("%1%2. %3\n", marker, i + 1, item.m_sName);
		}

		if (last < count)
			s += "     ...\n";

		// instrucoes no fim do painel (antes iam para a dica de 600 s, CLD_RIS.c:2010)
		s += "\n" + ARC_Loc.T("legacy.shop_help_nav") + "\n" + ARC_Loc.T("legacy.shop_help_buy");
		wShop.SetText(s);
	}
}
