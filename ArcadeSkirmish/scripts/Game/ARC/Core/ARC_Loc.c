//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Loc.c
// Requisitos: CORE-T7 (D-13)
// Textos de interface em pt_br e en. As chaves ficam em ARC_LocTable.c.
//------------------------------------------------------------------------------------------------
class ARC_Loc
{
	protected static ref map<string, string> s_mPt = new map<string, string>();
	protected static ref map<string, string> s_mEn = new map<string, string>();
	protected static bool s_bEnglish = false;

	//------------------------------------------------------------------------------------------------
	//! Carrega a tabela e escolhe o idioma ("pt_br" ou "en").
	static void Init(string language)
	{
		s_bEnglish = (language == "en");
		s_mPt.Clear();
		s_mEn.Clear();
		ARC_LocTable.Fill();
	}

	//------------------------------------------------------------------------------------------------
	static void Add(string key, string pt, string en)
	{
		s_mPt.Set(key, pt);
		s_mEn.Set(key, en);
	}

	//------------------------------------------------------------------------------------------------
	//! Texto da chave no idioma atual. Chave inexistente: retorna a propria chave e registra Warn.
	static string T(string key)
	{
		string value;
		bool found;
		if (s_bEnglish)
			found = s_mEn.Find(key, value);
		else
			found = s_mPt.Find(key, value);
		if (!found)
		{
			ARC_Log.Warn("CORE", "Missing loc key: " + key);
			return key;
		}
		return value;
	}
}
