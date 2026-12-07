// ArcadeSkirmish - ARC_ShopItem.c
// Requisitos: LEG-T5 (EM F4). Copia de CLD_RIS_Item (CLD_RIS.c:24-76); trocas: prefixo.
// D-44: a loja so vende veiculos; os outros KIND_* ficam por fidelidade, sem uso.

class ARC_ShopItem
{
	static const int KIND_VEHICLE = 0;
	static const int KIND_SOLDIER = 1;
	static const int KIND_WEAPON = 2;
	static const int KIND_BOX = 3;
	static const int KIND_AMMO = 4;
	static const int KIND_VEHAMMO = 5;

	string m_sCategory;
	string m_sName;
	int m_iPrice;
	ResourceName m_sPrefab;
	int m_iKind;

	protected bool m_bChecked;
	protected bool m_bAvailable;
	protected ref Resource m_Resource;

	//------------------------------------------------------------------------------------------------
	void ARC_ShopItem(string category, string name, int price, ResourceName prefab, int kind = 0)
	{
		m_sCategory = category;
		m_sName = name;
		m_iPrice = price;
		m_sPrefab = prefab;
		m_iKind = kind;
	}

	//------------------------------------------------------------------------------------------------
	//! Verifica (uma vez) se o mod que tem este item esta ativado
	bool IsAvailable()
	{
		if (m_sPrefab.IsEmpty())
			return true;

		if (!m_bChecked)
		{
			m_bChecked = true;
			m_Resource = Resource.Load(m_sPrefab);
			m_bAvailable = m_Resource && m_Resource.IsValid();
		}

		return m_bAvailable;
	}

	//------------------------------------------------------------------------------------------------
	Resource GetResource()
	{
		IsAvailable();
		return m_Resource;
	}
}
