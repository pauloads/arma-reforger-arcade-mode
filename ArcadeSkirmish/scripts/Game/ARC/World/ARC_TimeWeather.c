//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_TimeWeather.c
// Requisitos: ESC-01-T6 (D-29)
// Hora do dia e clima da escaramuca. Clima: BaseWeatherManagerEntity (EnfusionScriptAPI) e
// TimeAndWeatherManagerEntity.ForceWeatherTo com setLooping = true, para o estado escolhido permanecer.
//------------------------------------------------------------------------------------------------
class ARC_TimeWeather
{
	protected static const int RANDOM_HOUR_MIN = 5;
	protected static const int RANDOM_HOUR_MAX = 20;

	//------------------------------------------------------------------------------------------------
	static TimeAndWeatherManagerEntity GetManager()
	{
		ChimeraWorld cw = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!cw)
			return null;
		return cw.GetTimeAndWeatherManager();
	}

	//------------------------------------------------------------------------------------------------
	//! Identificadores e nomes legiveis dos estados de clima do mapa (nome vazio -> identificador).
	static void ListStates(notnull array<string> outIds, notnull array<string> outNames)
	{
		outIds.Clear();
		outNames.Clear();
		TimeAndWeatherManagerEntity tw = GetManager();
		if (!tw)
			return;
		array<ref WeatherState> states = {};
		tw.GetWeatherStatesList(states);
		foreach (WeatherState st : states)
		{
			if (!st)
				continue;
			string id = st.GetStateName();
			if (id.IsEmpty())
				continue;
			string name = st.GetLocalizedName();
			if (name.IsEmpty())
				name = id;
			outIds.Insert(id);
			outNames.Insert(name);
		}
		if (outIds.IsEmpty())
			ARC_Log.Warn("ESC", "Weather state list is empty; only CURRENT available");
	}

	//------------------------------------------------------------------------------------------------
	//! Aplica hora e clima do setup. RANDOM e resolvido aqui e gravado no setup (timeHour, weatherId).
	static void Apply(notnull ARC_SkirmishSetup s)
	{
		TimeAndWeatherManagerEntity tw = GetManager();
		if (!tw)
		{
			ARC_Log.Warn("ESC", "No TimeAndWeatherManagerEntity; time and weather not applied");
			return;
		}

		if (s.timeMode == "RANDOM")
			s.timeHour = Math.RandomIntInclusive(RANDOM_HOUR_MIN, RANDOM_HOUR_MAX);
		if (s.timeMode == "FIXED" || s.timeMode == "RANDOM")
		{
			tw.SetTimeOfTheDay(s.timeHour, true);
			ARC_Log.Info("ESC", string.Format("Time set to %1:00 (%2)", s.timeHour, s.timeMode));
		}

		string weather;
		if (s.weatherMode == "FIXED")
			weather = s.weatherId;
		else if (s.weatherMode == "RANDOM")
		{
			array<string> ids = {};
			array<string> names = {};
			ListStates(ids, names);
			if (!ids.IsEmpty())
				weather = ids.GetRandomElement();
		}
		if (!weather.IsEmpty())
		{
			tw.ForceWeatherTo(true, weather, 0);
			ARC_Log.Info("ESC", "Weather forced to " + weather + " (" + s.weatherMode + ")");
		}
	}
}
