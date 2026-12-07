//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - ARC_LocTable.c
// Requisitos: CORE-T7 (D-13)
// Tabela de textos. Cada etapa acrescenta as suas chaves numa secao comentada.
// Os acentos dos textos de interface ficam so neste arquivo (UTF-8).
//------------------------------------------------------------------------------------------------
class ARC_LocTable
{
	//------------------------------------------------------------------------------------------------
	static void Fill()
	{
		// --- E0 ---
		ARC_Loc.Add("core.module_missing_dep", "Módulo %1 desligado: depende de %2.", "Module %1 disabled: requires %2.");
		ARC_Loc.Add("core.config_corrupt", "Configuração corrompida: valores padrão restaurados.", "Corrupted config: defaults restored.");
		ARC_Loc.Add("core.config_upgraded", "Configuração atualizada para a nova versão (cópia salva).", "Config upgraded to the new version (backup saved).");
		ARC_Loc.Add("core.possess_failed", "Não foi possível assumir o soldado.", "Could not take control of the soldier.");
		ARC_Loc.Add("ui.back", "Voltar", "Back");
		ARC_Loc.Add("ui.close", "Fechar", "Close");
		ARC_Loc.Add("ui.test_page_title", "Painel de teste ARC", "ARC test panel");
		ARC_Loc.Add("debug.notify_1", "Teste de notificação 1", "Notification test 1");
		ARC_Loc.Add("debug.notify_2", "Teste de notificação 2", "Notification test 2");
		ARC_Loc.Add("debug.notify_3", "Teste de notificação 3", "Notification test 3");
		// --- EM (D-44) ---
		ARC_Loc.Add("legacy.welcome", "Loja ativa! Aperte F6 para abrir a loja.", "Shop active! Press F6 to open the shop.");
		ARC_Loc.Add("legacy.drive_start", "Banco do motorista vazio: dirija daqui com W/A/S/D (S freia e dá ré).", "Driver seat empty: drive from here with W/A/S/D (S brakes and reverses).");
		ARC_Loc.Add("legacy.turret_lock", "Segurando SHIFT: a torre segue a câmera.", "Holding SHIFT: the turret follows the camera.");
		ARC_Loc.Add("legacy.cld_ris_loaded", "CLD_RIS carregado: loja, direção e mira do ArcadeSkirmish desligadas. Remova o CLD_RIS.", "CLD_RIS loaded: ArcadeSkirmish shop, driving and turret aim disabled. Remove CLD_RIS.");
		ARC_Loc.Add("legacy.reload_no_mag", "Arma sem carregador.", "Weapon has no magazine.");
		ARC_Loc.Add("legacy.reload_full", "Carregador já está cheio.", "Magazine is already full.");
		ARC_Loc.Add("legacy.reload_no_reserve", "Sem munição reserva no veículo.", "No reserve ammo in the vehicle.");
		ARC_Loc.Add("legacy.reload_done", "Recarregado: +%1 tiros (%2/%3).", "Reloaded: +%1 rounds (%2/%3).");
		ARC_Loc.Add("legacy.shop_empty", "Nada disponível na loja.", "Nothing available in the shop.");
		ARC_Loc.Add("legacy.host_only", "A loja só funciona para quem hospeda a partida (ou single player).", "The shop only works for the host (or single player).");
		ARC_Loc.Add("legacy.vehicle_failed", "Não foi possível criar o veículo.", "Could not create the vehicle.");
		ARC_Loc.Add("legacy.vehicle_spawn_failed", "Falha ao criar %1.", "Failed to create %1.");
		ARC_Loc.Add("legacy.bought", "Comprado: %1  (à sua frente)", "Bought: %1  (in front of you)");
		ARC_Loc.Add("legacy.shop_title", "===== LOJA =====", "===== SHOP =====");
		ARC_Loc.Add("legacy.shop_nothing", "Nada disponível.", "Nothing available.");
		ARC_Loc.Add("legacy.shop_help_nav", "PgUp/PgDn (ou - e =) escolher | Home/End pular categoria", "PgUp/PgDn (or - and =) select | Home/End jump category");
		ARC_Loc.Add("legacy.shop_help_buy", "F7 comprar | F6 fechar", "F7 buy | F6 close");
	}
}
