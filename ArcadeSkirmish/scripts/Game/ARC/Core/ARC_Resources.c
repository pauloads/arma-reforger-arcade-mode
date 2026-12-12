//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_Resources.c
// Requisitos: CORE-T9
// TODAS as constantes {GUID}caminho usadas pelo mod. Conferidas com tools/rdb_lookup.py em 06/12/2026.
//------------------------------------------------------------------------------------------------
class ARC_Resources
{
	static const ResourceName FONT_REGULAR = "{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt";
	static const ResourceName GROUP_BASE = "{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et";
	static const ResourceName WP_MOVE = "{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et";
	static const ResourceName WP_FORCED_MOVE = "{06E1B6EBD480C6E0}Prefabs/AI/Waypoints/AIWaypoint_ForcedMove.et";
	static const ResourceName WP_SEARCH_DESTROY = "{B3E7B8DC2BAB8ACC}Prefabs/AI/Waypoints/AIWaypoint_SearchAndDestroy.et";
	static const ResourceName WP_DEFEND = "{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et";
	static const ResourceName WP_PATROL = "{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et";
	static const ResourceName WP_FOLLOW = "{A0509D3C4DD4475E}Prefabs/AI/Waypoints/AIWaypoint_Follow.et";
	static const ResourceName WP_SUPPRESS = "{70AAB1ABF7469613}Prefabs/AI/Waypoints/AIWaypoint_Suppress_Commanding.et";
	static const ResourceName WP_GET_IN_SELECTED = "{8AD8C82346156494}Prefabs/AI/Waypoints/AIWaypoint_GetInSelected.et";
	static const ResourceName WP_GET_IN_NEAREST = "{B049D4C74FBC0C4D}Prefabs/AI/Waypoints/AIWaypoint_GetInNearest.et";
	static const ResourceName WP_GET_OUT = "{C40316EE26846CAB}Prefabs/AI/Waypoints/AIWaypoint_GetOut.et";
	static const ResourceName WP_HEAL = "{36ED7C150D5BB654}Prefabs/AI/Waypoints/AIWaypoint_Heal.et";                     // E10 INF-03-T10
	static const ResourceName WP_UNFLIP = "{158B09C431AA2D91}Prefabs/AI/Waypoints/AIWaypoint_UnflipVehicle.et";          // E10 INF-03-T11
	static const ResourceName WP_ARTILLERY = "{C524700A27CFECDD}Prefabs/AI/Waypoints/AIWaypoint_ArtillerySupport.et";    // E11 ART-02
	// E11 ART-01: morteiro so para a FIA (excecao documentada da D-66: a FIA nao tem morteiro no catalogo WEAPONS_TRIPOD).
	// US e USSR pegam o morteiro do catalogo da faccao (RNF-06).
	static const ResourceName MORTAR_2B14 = "{D1FFE458E8AC4BDB}Prefabs/Weapons/Mortars/2B14/Mortar_2B14.et";
	// E11 ART-01-T4: caixas-arsenal de granadas (a IA de artilharia busca a granada numa caixa perto do morteiro).
	static const ResourceName MORTAR_BOX_US = "{E1FD1ACDA98123AE}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Mortar_US.et";
	static const ResourceName MORTAR_BOX_USSR = "{2351FA1249150AE6}Prefabs/Props/Military/Arsenal/AmmoBoxes/USSR/AmmoBoxArsenal_Mortar_USSR.et";
	static const ResourceName MORTAR_BOX_FIA = "{BE4DAABB924C83AF}Prefabs/Props/Military/Arsenal/AmmoBoxes/FIA/AmmoBoxArsenal_Mortar_FIA.et";
	// Somente para a prova de posse (E0) e corpo de preparacao de reserva:
	static const ResourceName CHAR_US_RIFLEMAN = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const ResourceName CHAR_USSR_RIFLEMAN = "{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et";
}
