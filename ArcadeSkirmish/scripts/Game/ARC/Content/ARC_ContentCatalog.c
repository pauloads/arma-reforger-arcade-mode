//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_ContentCatalog.c
// Requisitos: CAT-T0, CAT-T2, CAT-T3 (RNF-06; prepara ESC-01 e ESC-03)
// Descobre, no conteudo carregado, as faccoes que podem lutar, os soldados de cada uma por funcao
// e os veiculos de transporte. Nada de faccao, soldado ou veiculo fixado no codigo.
//------------------------------------------------------------------------------------------------
class ARC_FactionContent
{
	string m_sKey;
	string m_sDisplayName;
	Faction m_Faction;
	ref array<ResourceName> m_aLeaders = {};
	ref array<ResourceName> m_aRiflemen = {};
	ref array<ResourceName> m_aMachineGunners = {};
	ref array<ResourceName> m_aAntiTank = {};
	ref array<ResourceName> m_aMedics = {};
	ref array<ResourceName> m_aOthers = {};
	ref array<ResourceName> m_aTransports = {};

	//------------------------------------------------------------------------------------------------
	//! Uma faccao pode lutar se tem pelo menos 1 fuzileiro ou 1 "outro".
	bool IsEligible()
	{
		return m_aRiflemen.Count() + m_aOthers.Count() > 0;
	}

	//------------------------------------------------------------------------------------------------
	array<ResourceName> GetList(ARC_ERole role)
	{
		switch (role)
		{
			case ARC_ERole.LEADER: return m_aLeaders;
			case ARC_ERole.RIFLEMAN: return m_aRiflemen;
			case ARC_ERole.MACHINEGUNNER: return m_aMachineGunners;
			case ARC_ERole.ANTITANK: return m_aAntiTank;
			case ARC_ERole.MEDIC: return m_aMedics;
			case ARC_ERole.OTHER: return m_aOthers;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName PickFrom(array<ResourceName> list)
	{
		if (!list || list.IsEmpty())
			return ResourceName.Empty;
		return list[Math.RandomInt(0, list.Count())];
	}

	//------------------------------------------------------------------------------------------------
	//! Escolhe um prefab da funcao pedida. Cadeia de reserva: funcao -> RIFLEMAN -> OTHER.
	ResourceName PickRole(ARC_ERole role)
	{
		ResourceName r = PickFrom(GetList(role));
		if (r.IsEmpty())
			r = PickFrom(m_aRiflemen);
		if (r.IsEmpty())
			r = PickFrom(m_aOthers);
		return r;
	}

	//------------------------------------------------------------------------------------------------
	//! Papel da posicao 'index' num esquadrao de 'size' soldados (D-06):
	//! 0 = LEADER; 1 = MACHINEGUNNER (size >= 4); 2 = ANTITANK (size >= 5); 3 = MEDIC (size >= 6);
	//! restante = 70% RIFLEMAN / 30% OTHER.
	static ARC_ERole RoleForSlot(int index, int size)
	{
		if (index == 0)
			return ARC_ERole.LEADER;
		if (index == 1 && size >= 4)
			return ARC_ERole.MACHINEGUNNER;
		if (index == 2 && size >= 5)
			return ARC_ERole.ANTITANK;
		if (index == 3 && size >= 6)
			return ARC_ERole.MEDIC;
		if (Math.RandomFloat01() < 0.7)
			return ARC_ERole.RIFLEMAN;
		return ARC_ERole.OTHER;
	}

	//------------------------------------------------------------------------------------------------
	//! Composicao de um esquadrao de 'size' soldados (D-06). outRoles e opcional (depuracao).
	void BuildSquadComposition(int size, notnull out array<ResourceName> outPrefabs, array<ARC_ERole> outRoles = null)
	{
		outPrefabs.Clear();
		if (outRoles)
			outRoles.Clear();
		for (int i = 0; i < size; i++)
		{
			ARC_ERole role = RoleForSlot(i, size);
			ResourceName prefab = PickRole(role);
			if (prefab.IsEmpty())
				continue;
			outPrefabs.Insert(prefab);
			if (outRoles)
				outRoles.Insert(role);
		}
	}
}

//------------------------------------------------------------------------------------------------
class ARC_ContentCatalog
{
	protected ref array<ref ARC_FactionContent> m_aFactions = {};
	protected int m_iExcluded;	// so para o resumo

	//------------------------------------------------------------------------------------------------
	void Build()
	{
		m_aFactions.Clear();
		FactionManager fm = GetGame().GetFactionManager();
		if (!fm)
		{
			ARC_Log.Error("CORE", "Content: no FactionManager in this world");
			return;
		}

		array<Faction> factions = {};
		fm.GetFactionsList(factions);
		foreach (Faction f : factions)
		{
			SCR_Faction sf = SCR_Faction.Cast(f);
			if (!sf)
				continue;
			string key = sf.GetFactionKey();
			// E9: sem filtro por IsPlayable. O FactionManager_Editor traz US/USSR/FIA com m_bIsPlayable 0 (o Game Master
			// as liga depois); a elegibilidade fica com o catalogo de personagens e com o par hostil.
			ARC_Log.Debug("CORE", string.Format("Content: faction %1 playable=%2", key, sf.IsPlayable()));

			SCR_EntityCatalog chars = sf.GetFactionEntityCatalogOfType(EEntityCatalogType.CHARACTER, false);
			if (!chars)
			{
				ARC_Log.Info("CORE", "Content: faction " + key + " skipped, no character catalog");
				continue;
			}

			ARC_FactionContent fc = new ARC_FactionContent();
			fc.m_sKey = key;
			fc.m_sDisplayName = sf.GetFactionName();
			fc.m_Faction = sf;
			FillCharacters(fc, chars);

			SCR_EntityCatalog vehs = sf.GetFactionEntityCatalogOfType(EEntityCatalogType.VEHICLE, false);
			if (vehs)
				FillTransports(fc, vehs);

			if (!fc.IsEligible())
			{
				ARC_Log.Info("CORE", "Content: faction " + key + " skipped, no rifleman/other");
				continue;
			}
			m_aFactions.Insert(fc);
		}

		DumpSummary();

		if (!GetDefaultPlayerFaction())
		{
			ARC_Log.Error("CORE", "Content: no pair of hostile eligible factions");
			ARC_Runtime.Get().GetNotify().Show(ARC_Loc.T("cat.no_factions"));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Loads(ResourceName prefab)
	{
		if (prefab.IsEmpty())
			return false;
		Resource r = Resource.Load(prefab);
		return r && r.IsValid();
	}

	//------------------------------------------------------------------------------------------------
	protected void FillCharacters(ARC_FactionContent fc, SCR_EntityCatalog catalog)
	{
		array<SCR_EntityCatalogEntry> entries = {};
		catalog.GetEntityList(entries);
		array<EEditableEntityLabel> labels = {};
		foreach (SCR_EntityCatalogEntry e : entries)
		{
			ResourceName prefab = e.GetPrefab();
			labels.Clear();
			e.GetEditableEntityLabels(labels);
			ARC_ERole role = ARC_ContentRules.ClassifyCharacter(prefab, labels);
			if (role == ARC_ERole.EXCLUDED)
			{
				m_iExcluded++;
				ARC_Log.Debug("CORE", "Content: excluded " + prefab);
				continue;
			}
			array<ResourceName> list = fc.GetList(role);
			if (!list || list.Contains(prefab) || !Loads(prefab))
				continue;
			list.Insert(prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FillTransports(ARC_FactionContent fc, SCR_EntityCatalog catalog)
	{
		array<SCR_EntityCatalogEntry> entries = {};
		catalog.GetEntityList(entries);
		array<EEditableEntityLabel> labels = {};
		foreach (SCR_EntityCatalogEntry e : entries)
		{
			ResourceName prefab = e.GetPrefab();
			labels.Clear();
			e.GetEditableEntityLabels(labels);
			if (!ARC_ContentRules.IsTransport(prefab, labels))
				continue;
			if (fc.m_aTransports.Contains(prefab) || !Loads(prefab))
				continue;
			fc.m_aTransports.Insert(prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! So as elegiveis (Build ja descartou as outras).
	array<ref ARC_FactionContent> GetEligibleFactions()
	{
		return m_aFactions;
	}

	//------------------------------------------------------------------------------------------------
	//! E6: papel de um prefab de personagem. Procura nas listas do catalogo; se nao estiver, usa as regras (CAT-T1) pelo nome.
	ARC_ERole ClassifyPrefab(ResourceName prefab)
	{
		array<ARC_ERole> roles = {ARC_ERole.LEADER, ARC_ERole.MACHINEGUNNER, ARC_ERole.ANTITANK, ARC_ERole.MEDIC, ARC_ERole.RIFLEMAN, ARC_ERole.OTHER};
		foreach (ARC_FactionContent fc : m_aFactions)
		{
			foreach (ARC_ERole r : roles)
			{
				array<ResourceName> list = fc.GetList(r);
				if (list && list.Contains(prefab))
					return r;
			}
		}
		return ARC_ContentRules.ClassifyCharacter(prefab, null);
	}

	//------------------------------------------------------------------------------------------------
	//! E6: chave de localizacao do papel (role.*).
	static string RoleLocKey(ARC_ERole r)
	{
		switch (r)
		{
			case ARC_ERole.LEADER: return "role.leader";
			case ARC_ERole.RIFLEMAN: return "role.rifleman";
			case ARC_ERole.MACHINEGUNNER: return "role.mg";
			case ARC_ERole.ANTITANK: return "role.at";
			case ARC_ERole.MEDIC: return "role.medic";
		}
		return "role.other";
	}

	//------------------------------------------------------------------------------------------------
	ARC_FactionContent Find(string key)
	{
		foreach (ARC_FactionContent fc : m_aFactions)
		{
			if (fc.m_sKey == key)
				return fc;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Faccoes elegiveis inimigas de 'playerKey' (Faction.IsFactionEnemy).
	void GetEnemiesOf(string playerKey, notnull out array<ARC_FactionContent> outList)
	{
		outList.Clear();
		ARC_FactionContent me = Find(playerKey);
		if (!me)
			return;
		foreach (ARC_FactionContent fc : m_aFactions)
		{
			if (fc != me && me.m_Faction.IsFactionEnemy(fc.m_Faction))
				outList.Insert(fc);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Primeira elegivel que tenha pelo menos 1 inimiga elegivel; "" se nao houver.
	string GetDefaultPlayerFaction()
	{
		array<ARC_FactionContent> enemies = {};
		foreach (ARC_FactionContent fc : m_aFactions)
		{
			GetEnemiesOf(fc.m_sKey, enemies);
			if (!enemies.IsEmpty())
				return fc.m_sKey;
		}
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Primeira inimiga elegivel de 'playerKey'; "" se nao houver.
	string GetDefaultEnemyFaction(string playerKey)
	{
		array<ARC_FactionContent> enemies = {};
		GetEnemiesOf(playerKey, enemies);
		if (enemies.IsEmpty())
			return "";
		return enemies[0].m_sKey;
	}

	//------------------------------------------------------------------------------------------------
	//! Linha curta por faccao, para a tela (F5): "US: L3 R4 MG2 AT2 MED1 O6 TR7".
	string SummaryLine(ARC_FactionContent fc)
	{
		return string.Format("%1: L%2 R%3 MG%4 AT%5 MED%6 O%7 TR%8", fc.m_sKey, fc.m_aLeaders.Count(), fc.m_aRiflemen.Count(),
			fc.m_aMachineGunners.Count(), fc.m_aAntiTank.Count(), fc.m_aMedics.Count(), fc.m_aOthers.Count(), fc.m_aTransports.Count());
	}

	//------------------------------------------------------------------------------------------------
	//! CAT-T3: uma linha por faccao elegivel.
	void DumpSummary()
	{
		ARC_Log.Info("CORE", string.Format("Content: %1 eligible factions, %2 excluded character entries", m_aFactions.Count(), m_iExcluded));
		array<ARC_FactionContent> enemies = {};
		foreach (ARC_FactionContent fc : m_aFactions)
		{
			GetEnemiesOf(fc.m_sKey, enemies);
			string enemyList;
			foreach (int i, ARC_FactionContent en : enemies)
			{
				if (i > 0)
					enemyList += ",";
				enemyList += en.m_sKey;
			}
			ARC_Log.Info("CORE", string.Format("Faction %1 (%2): L=%3 R=%4 MG=%5 AT=%6 MED=%7 O=%8 TR=%9", fc.m_sKey, fc.m_sDisplayName,
				fc.m_aLeaders.Count(), fc.m_aRiflemen.Count(), fc.m_aMachineGunners.Count(), fc.m_aAntiTank.Count(),
				fc.m_aMedics.Count(), fc.m_aOthers.Count(), fc.m_aTransports.Count()) + " enemies=" + enemyList);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Lista completa (prefab por papel) de uma faccao, no log.
	void DumpFaction(ARC_FactionContent fc)
	{
		for (int r = ARC_ERole.LEADER; r <= ARC_ERole.OTHER; r++)
		{
			foreach (ResourceName p : fc.GetList(r))
				ARC_Log.Info("CORE", string.Format("  %1 %2 %3", fc.m_sKey, ARC_ContentRules.RoleName(r), p));
		}
		foreach (ResourceName t : fc.m_aTransports)
			ARC_Log.Info("CORE", string.Format("  %1 TRANSPORT %2", fc.m_sKey, t));
	}

	//------------------------------------------------------------------------------------------------
	//! CAT-T0: tipos de catalogo e rotulos de cada entrada, por faccao (no maximo 40 entradas por catalogo).
	void DumpEnums()
	{
		FactionManager fm = GetGame().GetFactionManager();
		if (!fm)
			return;
		array<Faction> factions = {};
		fm.GetFactionsList(factions);
		foreach (Faction f : factions)
		{
			SCR_Faction sf = SCR_Faction.Cast(f);
			if (!sf)
				continue;
			ARC_Log.Info("CORE", string.Format("Faction %1 playable=%2", sf.GetFactionKey(), sf.IsPlayable()));
			DumpCatalog(sf, EEntityCatalogType.CHARACTER);
			DumpCatalog(sf, EEntityCatalogType.VEHICLE);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpCatalog(SCR_Faction sf, EEntityCatalogType type)
	{
		SCR_EntityCatalog cat = sf.GetFactionEntityCatalogOfType(type, false);
		if (!cat)
			return;
		array<SCR_EntityCatalogEntry> entries = {};
		cat.GetEntityList(entries);
		ARC_Log.Info("CORE", string.Format("  catalog %1: %2 entries", typename.EnumToString(EEntityCatalogType, type), entries.Count()));
		array<EEditableEntityLabel> labels = {};
		foreach (int i, SCR_EntityCatalogEntry e : entries)
		{
			if (i >= 40)
				break;
			labels.Clear();
			e.GetEditableEntityLabels(labels);
			string labelText;
			foreach (EEditableEntityLabel l : labels)
				labelText += typename.EnumToString(EEditableEntityLabel, l) + " ";
			ARC_Log.Info("CORE", "    " + e.GetPrefab() + " | " + labelText);
		}
	}
}
