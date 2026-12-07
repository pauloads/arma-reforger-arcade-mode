//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_JsonFile.c
// Requisitos: CORE-T5, RNF-04, RNF-09
// Leitura e gravacao de JSON em $profile:ArcadeSkirmish/ e auxiliares de validacao dos DTOs.
//------------------------------------------------------------------------------------------------
class ARC_JsonFile
{
	static const string DIR = "$profile:ArcadeSkirmish";

	//------------------------------------------------------------------------------------------------
	static void EnsureDir()
	{
		if (!FileIO.FileExists(DIR))
			FileIO.MakeDirectory(DIR);
	}

	//------------------------------------------------------------------------------------------------
	//! Grava 'obj' em 'path'. Retorna false se a serializacao ou a gravacao falhar.
	static bool Save(string path, Managed obj)
	{
		EnsureDir();
		SCR_JsonSaveContext ctx = new SCR_JsonSaveContext();
		if (!ctx.WriteValue("", obj))
		{
			ARC_Log.Error("CORE", "JSON serialize failed: " + path);
			return false;
		}
		bool ok = ctx.SaveToFile(path);
		if (!ok)
			ARC_Log.Error("CORE", "JSON save failed: " + path);
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	//! Copia o arquivo ruim para <path sem .json>.corrupt.json
	static void BackupCorrupt(string path)
	{
		string backup = path;
		backup.Replace(".json", ".corrupt.json");
		FileIO.CopyFile(path, backup);
	}
}

//------------------------------------------------------------------------------------------------
//! Limites usados pelos Validate() dos DTOs: corrigem o valor e registram Warn.
class ARC_CfgCheck
{
	//------------------------------------------------------------------------------------------------
	static float ClampF(float v, float min, float max, string name)
	{
		if (v < min)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1 = %2 below %3; clamped", name, v, min));
			return min;
		}
		if (v > max)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1 = %2 above %3; clamped", name, v, max));
			return max;
		}
		return v;
	}

	//------------------------------------------------------------------------------------------------
	static int ClampI(int v, int min, int max, string name)
	{
		if (v < min)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1 = %2 below %3; clamped", name, v, min));
			return min;
		}
		if (v > max)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1 = %2 above %3; clamped", name, v, max));
			return max;
		}
		return v;
	}

	//------------------------------------------------------------------------------------------------
	//! Distancias e tempos: >= 0.
	static float NonNeg(float v, string name)
	{
		if (v < 0)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1 = %2 negative; set to 0", name, v));
			return 0;
		}
		return v;
	}

	//------------------------------------------------------------------------------------------------
	static int NonNegI(int v, string name)
	{
		if (v < 0)
		{
			ARC_Log.Warn("CORE", string.Format("Config %1 = %2 negative; set to 0", name, v));
			return 0;
		}
		return v;
	}

	//------------------------------------------------------------------------------------------------
	//! Nivel de log: um dos cinco valores, ou vazio se 'allowEmpty'; senao "INFO".
	static string ValidLogLevel(string v, bool allowEmpty, string name)
	{
		if (allowEmpty && v == "")
			return v;
		if (ARC_Log.IsValidLevel(v))
			return v;
		ARC_Log.Warn("CORE", string.Format("Config %1 = '%2' invalid; set to INFO", name, v));
		return "INFO";
	}
}
