//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_ContentRules.c
// Requisitos: CAT-T1 (RNF-06)
// Classificacao de prefabs de personagem (papel) e de veiculo (transporte de esquadrao).
// Rotulos reais (CAT-T0) lidos do fonte vanilla: Editor/Enums/EEditableEntityLabel.c.
//------------------------------------------------------------------------------------------------
enum ARC_ERole
{
	LEADER,
	RIFLEMAN,
	MACHINEGUNNER,
	ANTITANK,
	MEDIC,
	OTHER,      // combatente sem funcao especial (granadeiro, engenheiro, radio, municiador...)
	EXCLUDED    // nao usar em esquadroes de linha
}

class ARC_ContentRules
{
	// Regra 1 do nome. Desvio da E1: vale ANTES dos rotulos (um prefab de tripulante ou civil nunca entra,
	// mesmo que algum mod lhe de um rotulo de funcao).
	protected static const ref array<string> NAME_EXCLUDED = {"unarmed", "crew", "helicrew", "helipilot", "pilot", "base", "baseloadout", "civ", "civilian", "prisoner", "diver", "sniper", "spotter", "officer"};
	protected static const ref array<string> NAME_LEADER = {"sl", "tl", "pl", "squadleader", "teamleader", "sergeant", "leader"};
	protected static const ref array<string> NAME_MG = {"mg", "ar", "machinegunner", "autorifleman", "lmg"};
	protected static const ref array<string> NAME_AT = {"lat", "at", "antitank", "rpg", "hat"};
	protected static const ref array<string> NAME_MEDIC = {"medic", "corpsman"};
	protected static const ref array<string> NAME_RIFLEMAN = {"rifleman", "randomized", "rifle"};

	protected static const ref array<string> VEH_YES = {"transport", "covered", "uaz469", "ural4320", "m923a1", "m151a2", "m998", "btr70", "brdm2", "lav25", "m1025", "s1203"};
	protected static const ref array<string> VEH_NO = {"heli", "uh1h", "mi8", "boat", "tank", "fuel", "repair", "ammo", "command", "trailer", "static", "mortar", "bicycle"};

	//------------------------------------------------------------------------------------------------
	//! Nome do arquivo sem pasta e sem extensao, em minusculas ("character_us_mg").
	static string BaseName(ResourceName prefab)
	{
		string s = FilePath.StripExtension(FilePath.StripPath(prefab));
		s.ToLower();
		return s;
	}

	//------------------------------------------------------------------------------------------------
	//! Token = palavra entre sublinhados: nome igual, termina com _token ou contem _token_.
	static bool HasToken(string name, string token)
	{
		string padded = "_" + name + "_";
		return padded.Contains("_" + token + "_");
	}

	//------------------------------------------------------------------------------------------------
	static bool HasAnyToken(string name, array<string> tokens)
	{
		foreach (string t : tokens)
		{
			if (HasToken(name, t))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Papel de um personagem. labels pode vir vazio (o mod nao rotulou o prefab).
	static ARC_ERole ClassifyCharacter(ResourceName prefab, array<EEditableEntityLabel> labels)
	{
		string name = BaseName(prefab);
		if (HasAnyToken(name, NAME_EXCLUDED))
			return ARC_ERole.EXCLUDED;

		// 1. Por rotulo
		if (labels)
		{
			if (labels.Contains(EEditableEntityLabel.TRAIT_UNARMED) || labels.Contains(EEditableEntityLabel.ROLE_SHARPSHOOTER))
				return ARC_ERole.EXCLUDED;
			if (labels.Contains(EEditableEntityLabel.ROLE_LEADER))
				return ARC_ERole.LEADER;
			if (labels.Contains(EEditableEntityLabel.ROLE_MACHINEGUNNER))
				return ARC_ERole.MACHINEGUNNER;
			if (labels.Contains(EEditableEntityLabel.ROLE_ANTITANK))
				return ARC_ERole.ANTITANK;
			if (labels.Contains(EEditableEntityLabel.ROLE_MEDIC))
				return ARC_ERole.MEDIC;
			if (labels.Contains(EEditableEntityLabel.ROLE_RIFLEMAN))
				return ARC_ERole.RIFLEMAN;
			if (labels.Contains(EEditableEntityLabel.ROLE_GRENADIER) || labels.Contains(EEditableEntityLabel.ROLE_RADIOOPERATOR)
				|| labels.Contains(EEditableEntityLabel.ROLE_AMMOBEARER) || labels.Contains(EEditableEntityLabel.ROLE_SCOUT)
				|| labels.Contains(EEditableEntityLabel.ROLE_SAPPER) || labels.Contains(EEditableEntityLabel.ROLE_GUARD))
				return ARC_ERole.OTHER;
		}

		// 2. Por nome
		if (HasAnyToken(name, NAME_LEADER))
			return ARC_ERole.LEADER;
		if (HasAnyToken(name, NAME_MG))
			return ARC_ERole.MACHINEGUNNER;
		if (HasAnyToken(name, NAME_AT))
			return ARC_ERole.ANTITANK;
		if (HasAnyToken(name, NAME_MEDIC))
			return ARC_ERole.MEDIC;
		if (HasAnyToken(name, NAME_RIFLEMAN))
			return ARC_ERole.RIFLEMAN;
		return ARC_ERole.OTHER;
	}

	//------------------------------------------------------------------------------------------------
	//! Serve para levar um esquadrao? (os assentos sao conferidos no surgimento, E3)
	static bool IsTransport(ResourceName prefab, array<EEditableEntityLabel> labels)
	{
		string name = BaseName(prefab);
		// Desvio da E1: os tokens negativos valem sempre (caminhao de combustivel/reparo/municao tem rotulo TRUCK).
		if (HasAnyToken(name, VEH_NO))
			return false;

		if (labels)
		{
			bool air = labels.Contains(EEditableEntityLabel.VEHICLE_HELICOPTER) || labels.Contains(EEditableEntityLabel.VEHICLE_AIRPLANE);
			bool service = labels.Contains(EEditableEntityLabel.TRAIT_REFUELING) || labels.Contains(EEditableEntityLabel.TRAIT_REPAIRING)
				|| labels.Contains(EEditableEntityLabel.TRAIT_REARMING);
			bool ground = labels.Contains(EEditableEntityLabel.VEHICLE_CAR) || labels.Contains(EEditableEntityLabel.VEHICLE_TRUCK)
				|| labels.Contains(EEditableEntityLabel.VEHICLE_APC);
			if (air || service)
				return false;
			if (ground)
				return true;
		}

		return HasAnyToken(name, VEH_YES);
	}

	//------------------------------------------------------------------------------------------------
	static string RoleName(ARC_ERole role)
	{
		return typename.EnumToString(ARC_ERole, role);
	}
}
