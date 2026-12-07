//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_LegacyDetect.c
// Requisitos: LEG-T1 (D-43)
// Detecta se o addon CLD_RIS esta carregado; nesse caso o runtime nao cria VEH, SHP e HUD.
//------------------------------------------------------------------------------------------------
class ARC_LegacyDetect
{
	static const string CLD_RIS_GUID = "03C0A75FF053944B";

	//------------------------------------------------------------------------------------------------
	static bool IsCldRisLoaded()
	{
		array<string> addons = {};
		GameProject.GetLoadedAddons(addons);
		string list;
		foreach (string s : addons)
			list += s + " ";
		ARC_Log.Info("LEG", "Loaded addons: " + list);
		foreach (string a : addons)
		{
			string g = a;
			g.Replace("{", "");
			g.Replace("}", "");
			g.ToUpper();
			if (g == CLD_RIS_GUID)
				return true;
		}
		return false;
	}
}
