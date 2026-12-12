//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Log.c
// Requisitos: CORE-T6, RNF-10
// Log com niveis por modulo. Toda linha comeca com [ARC][<MODULO>].
//------------------------------------------------------------------------------------------------
enum ARC_ELogLevel
{
	ERROR,    // 0
	WARN,     // 1
	INFO,     // 2
	DEBUG,    // 3
	VERBOSE   // 4
}

//------------------------------------------------------------------------------------------------
class ARC_Log
{
	protected static ARC_ELogLevel s_eDefault = ARC_ELogLevel.INFO;
	protected static ref map<string, int> s_mModuleLevel = new map<string, int>();

	//------------------------------------------------------------------------------------------------
	//! Aplica os niveis do config.json. Antes disso vale INFO.
	static void Configure(ARC_CfgLog cfg)
	{
		s_eDefault = Parse(cfg.level, ARC_ELogLevel.INFO);
		s_mModuleLevel.Clear();
		SetModule("CORE", cfg.core);
		SetModule("ESC", cfg.esc);
		SetModule("TRC", cfg.trc);
		SetModule("INF", cfg.inf);
		SetModule("PRG", cfg.prg);
		SetModule("VEH", cfg.veh);
		SetModule("SHP", cfg.shp);
		SetModule("HUD", cfg.hud);
		SetModule("LEG", cfg.leg);
		SetModule("AER", cfg.aer);
	}

	//------------------------------------------------------------------------------------------------
	//! true se 's' e um dos cinco niveis validos.
	static bool IsValidLevel(string s)
	{
		return s == "ERROR" || s == "WARN" || s == "INFO" || s == "DEBUG" || s == "VERBOSE";
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetModule(string module, string level)
	{
		if (level != "")
			s_mModuleLevel.Set(module, Parse(level, s_eDefault));
	}

	//------------------------------------------------------------------------------------------------
	protected static ARC_ELogLevel Parse(string s, ARC_ELogLevel fallback)
	{
		if (s == "ERROR")
			return ARC_ELogLevel.ERROR;
		if (s == "WARN")
			return ARC_ELogLevel.WARN;
		if (s == "INFO")
			return ARC_ELogLevel.INFO;
		if (s == "DEBUG")
			return ARC_ELogLevel.DEBUG;
		if (s == "VERBOSE")
			return ARC_ELogLevel.VERBOSE;
		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Enabled(string module, ARC_ELogLevel level)
	{
		int limit = s_eDefault;
		if (s_mModuleLevel.Contains(module))
			limit = s_mModuleLevel.Get(module);
		return level <= limit;
	}

	//------------------------------------------------------------------------------------------------
	// DEBUG e VERBOSE usam LogLevel.NORMAL de proposito: o Print pode esconder niveis abaixo de NORMAL.
	static void Error(string module, string msg)
	{
		if (Enabled(module, ARC_ELogLevel.ERROR))
			Print("[ARC][" + module + "] " + msg, LogLevel.ERROR);
	}

	//------------------------------------------------------------------------------------------------
	static void Warn(string module, string msg)
	{
		if (Enabled(module, ARC_ELogLevel.WARN))
			Print("[ARC][" + module + "] " + msg, LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	static void Info(string module, string msg)
	{
		if (Enabled(module, ARC_ELogLevel.INFO))
			Print("[ARC][" + module + "] " + msg, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Sobe o nivel padrao (nunca desce). Usado pelo -arcDebug: as provas dependem das linhas DEBUG.
	static void RaiseDefault(ARC_ELogLevel level)
	{
		if (level > s_eDefault)
			s_eDefault = level;
	}

	//------------------------------------------------------------------------------------------------
	//! Para evitar montar textos caros quando o DEBUG do modulo esta desligado.
	static bool IsDebug(string module)
	{
		return Enabled(module, ARC_ELogLevel.DEBUG);
	}

	//------------------------------------------------------------------------------------------------
	static void Debug(string module, string msg)
	{
		if (Enabled(module, ARC_ELogLevel.DEBUG))
			Print("[ARC][" + module + "] " + msg, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void Verbose(string module, string msg)
	{
		if (Enabled(module, ARC_ELogLevel.VERBOSE))
			Print("[ARC][" + module + "] " + msg, LogLevel.NORMAL);
	}
}
