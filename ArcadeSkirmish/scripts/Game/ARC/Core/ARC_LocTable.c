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
		ARC_Loc.Add("debug.notify_1", "Teste de notificação 1", "Notification test 1");
		ARC_Loc.Add("debug.notify_2", "Teste de notificação 2", "Notification test 2");
		ARC_Loc.Add("debug.notify_3", "Teste de notificação 3", "Notification test 3");
		ARC_Loc.Add("debug.test_soldier", "Soldado de teste %1: %2 (%3)", "Test soldier %1: %2 (%3)");
		ARC_Loc.Add("debug.catalog_empty", "Catálogo sem soldados para a facção %1.", "Catalog has no soldiers for faction %1.");
		ARC_Loc.Add("cat.no_factions", "Nenhum par de facções inimigas jogáveis foi encontrado.", "No pair of hostile playable factions found.");
		// --- E2 ---
		ARC_Loc.Add("area.too_small", "A área escolhida não comporta duas frentes. Aumente o raio ou mude o centro.", "The chosen area cannot hold two fronts. Increase the radius or move the center.");
		ARC_Loc.Add("debug.skirmish_started", "Escaramuça %1 x %2: %3 setores (%4 seus, %5 inimigos, %6 disputados), raio %7 m.", "Skirmish %1 vs %2: %3 sectors (%4 yours, %5 enemy, %6 contested), radius %7 m.");
		ARC_Loc.Add("debug.sector_own", "Você entrou num setor seu (%1).", "You entered one of your sectors (%1).");
		ARC_Loc.Add("debug.sector_enemy", "Você entrou num setor inimigo (%1).", "You entered an enemy sector (%1).");
		ARC_Loc.Add("debug.sector_contested", "Você entrou num setor disputado.", "You entered a contested sector.");
		ARC_Loc.Add("debug.sector_out", "Você saiu da área da escaramuça.", "You left the skirmish area.");
		ARC_Loc.Add("debug.sector_front", "Frente a %1 m.", "Front %1 m away.");
		// --- E5 ---
		ARC_Loc.Add("setup.title", "Configurar escaramuça", "Skirmish setup");
		ARC_Loc.Add("setup.center", "Centro da área", "Area center");
		ARC_Loc.Add("setup.center_player", "Posição atual", "Current position");
		ARC_Loc.Add("setup.center_marker", "Marcador do mapa", "Map marker");
		ARC_Loc.Add("setup.center_marker_found", "(encontrado)", "(found)");
		ARC_Loc.Add("setup.center_marker_missing", "(nenhum — ponha um marcador no mapa)", "(none — place a marker on the map)");
		ARC_Loc.Add("setup.center_random", "Aleatório", "Random");
		ARC_Loc.Add("setup.radius", "Raio", "Radius");
		ARC_Loc.Add("setup.player_faction", "Sua facção", "Your faction");
		ARC_Loc.Add("setup.enemy_faction", "Facção inimiga", "Enemy faction");
		ARC_Loc.Add("setup.intensity", "Intensidade", "Intensity");
		ARC_Loc.Add("setup.int_low", "Baixa", "Low");
		ARC_Loc.Add("setup.int_medium", "Média", "Medium");
		ARC_Loc.Add("setup.int_high", "Alta", "High");
		ARC_Loc.Add("setup.int_extreme", "Extrema", "Extreme");
		ARC_Loc.Add("setup.difficulty", "Dificuldade", "Difficulty");
		ARC_Loc.Add("setup.difficulty_soon", "Normal (disponível na Fase 6)", "Normal (available in Phase 6)");
		ARC_Loc.Add("setup.mode", "Modo de jogo", "Game mode");
		ARC_Loc.Add("setup.mode_free", "Escaramuça livre", "Free skirmish");
		ARC_Loc.Add("setup.time", "Hora do dia", "Time of day");
		ARC_Loc.Add("setup.weather", "Clima", "Weather");
		ARC_Loc.Add("setup.current", "Atual do mapa", "Map default");
		ARC_Loc.Add("setup.random_value", "Aleatório", "Random");
		ARC_Loc.Add("setup.random", "Aleatório", "Randomize");
		ARC_Loc.Add("setup.start", "Iniciar", "Start");
		ARC_Loc.Add("setup.confirm_restart", "Reiniciar a escaramuça", "Restart skirmish");
		ARC_Loc.Add("setup.keys_hint", "Setas: escolher e mudar · Enter: iniciar · Espaço: aleatório · Backspace: fechar · F10: reabrir", "Arrows: select and change · Enter: start · Space: randomize · Backspace: close · F10: reopen");
		ARC_Loc.Add("setup.err_water", "O centro está na água ou fora do mapa. Escolha outro ponto.", "The center is on water or off the map. Pick another point.");
		ARC_Loc.Add("setup.err_no_marker", "Nenhum marcador no mapa. Abra o mapa (M) e ponha um marcador.", "No map marker. Open the map (M) and place one.");
		ARC_Loc.Add("setup.err_random_failed", "Não foi possível sortear um centro em terra. Tente de novo.", "Could not find a random land center. Try again.");
		ARC_Loc.Add("setup.no_factions", "Iniciar indisponível: faltam facções inimigas jogáveis.", "Start unavailable: no hostile playable factions.");
		// --- E6 ---
		ARC_Loc.Add("swap.title", "Você caiu", "You are down");
		ARC_Loc.Add("swap.subtitle", "Escolha um soldado aliado para assumir", "Choose a friendly soldier to take over");
		ARC_Loc.Add("swap.squad", "Esq.", "Sqd.");
		ARC_Loc.Add("swap.in_vehicle", " — em veículo", " — in vehicle");
		ARC_Loc.Add("swap.take", "Assumir", "Take over");
		ARC_Loc.Add("swap.nearest_front", "Mais próximo da frente", "Nearest to the front");
		ARC_Loc.Add("swap.keys_hint", "Setas: escolher · Enter: assumir · Espaço: mais próximo da frente", "Arrows: select · Enter: take over · Space: nearest to the front");
		ARC_Loc.Add("swap.reinforce_countdown", "Nenhum aliado disponível. Reforços em %1 s.", "No allies available. Reinforcements in %1 s.");
		ARC_Loc.Add("swap.reinforce_delayed", "Reforços a caminho. Aguardando uma posição segura.", "Reinforcements inbound. Waiting for a safe position.");
		ARC_Loc.Add("swap.cannot_close", "Escolha um soldado para continuar.", "Choose a soldier to continue.");
		ARC_Loc.Add("swap.no_longer_eligible", "Esse soldado não está mais disponível.", "That soldier is no longer available.");
		ARC_Loc.Add("role.leader", "Líder", "Leader");
		ARC_Loc.Add("role.rifleman", "Fuzileiro", "Rifleman");
		ARC_Loc.Add("role.mg", "Metralhador", "Machine gunner");
		ARC_Loc.Add("role.at", "Antitanque", "Anti-tank");
		ARC_Loc.Add("role.medic", "Médico", "Medic");
		ARC_Loc.Add("role.other", "Soldado", "Soldier");
		// --- E7 ---
		ARC_Loc.Add("cmd.follow", "Seguir", "Follow");
		ARC_Loc.Add("cmd.hold", "Segurar posição", "Hold position");
		ARC_Loc.Add("cmd.attack", "Atacar ali", "Attack there");
		ARC_Loc.Add("cmd.suppress", "Suprimir ali", "Suppress there");
		ARC_Loc.Add("cmd.get_in", "Entrar no veículo", "Get in vehicle");
		ARC_Loc.Add("cmd.get_out", "Sair do veículo", "Get out");
		ARC_Loc.Add("cmd.regroup", "Reagrupar", "Regroup");
		ARC_Loc.Add("cmd.target_vehicle", "Veículo — %1 m", "Vehicle — %1 m");
		ARC_Loc.Add("cmd.target_point", "Ponto — %1 m", "Point — %1 m");
		ARC_Loc.Add("cmd.target_far", "Fora de alcance — usando %1 m", "Out of range — using %1 m");
		ARC_Loc.Add("cmd.keys_hint", "Clique ou setas + Enter · Backspace: cancelar", "Click or arrows + Enter · Backspace: cancel");
		ARC_Loc.Add("cmd.not_leader", "Você não lidera este esquadrão.", "You are not leading this squad.");
		ARC_Loc.Add("cmd.no_members", "Seu esquadrão não tem mais soldados.", "Your squad has no soldiers left.");
		ARC_Loc.Add("cmd.ack_follow", "Esquadrão: seguindo você.", "Squad: following you.");
		ARC_Loc.Add("cmd.ack_hold", "Esquadrão: segurando posição.", "Squad: holding position.");
		ARC_Loc.Add("cmd.ack_attack", "Esquadrão: atacando ali (%1 m).", "Squad: attacking there (%1 m).");
		ARC_Loc.Add("cmd.ack_suppress", "Esquadrão: suprimindo ali (%1 m).", "Squad: suppressing there (%1 m).");
		ARC_Loc.Add("cmd.ack_get_in", "Esquadrão: embarcando.", "Squad: getting in.");
		ARC_Loc.Add("cmd.ack_get_out", "Esquadrão: desembarcando.", "Squad: getting out.");
		ARC_Loc.Add("cmd.ack_regroup", "Esquadrão: reagrupando em você.", "Squad: regrouping on you.");
		// --- E8 ---
		ARC_Loc.Add("assist.title", "Assistências", "Assists");
		ARC_Loc.Add("assist.on", "Ligado", "On");
		ARC_Loc.Add("assist.off", "Desligado", "Off");
		ARC_Loc.Add("assist.coming_phase", "Disponível na Fase %1", "Available in Phase %1");
		ARC_Loc.Add("assist.auto_swap", "Troca automática de corpo", "Automatic body swap");
		ARC_Loc.Add("assist.auto_ammo", "Recolha automática de munição", "Automatic ammo pickup");
		ARC_Loc.Add("assist.regen", "Regeneração fora de combate", "Out-of-combat regeneration");
		ARC_Loc.Add("assist.flight_camera", "Voo pela câmera", "Camera-directed flight");
		ARC_Loc.Add("assist.flight_locks", "Trava de altitude e posição", "Altitude and position lock");
		ARC_Loc.Add("assist.orbit_autopilot", "Piloto automático em órbita", "Orbit autopilot");
		ARC_Loc.Add("assist.assisted_landing", "Pouso assistido", "Assisted landing");
		ARC_Loc.Add("assist.simplified_heli_damage", "Dano simplificado de aeronaves", "Simplified aircraft damage");
		ARC_Loc.Add("assist.autorotation", "Descida controlada automática", "Automatic controlled descent");
		ARC_Loc.Add("assist.impact_reticle_pilot", "Retícula de impacto: armas do piloto", "Impact reticle: pilot weapons");
		ARC_Loc.Add("assist.impact_reticle_door_guns", "Retícula de impacto: metralhadoras de porta", "Impact reticle: door guns");
		ARC_Loc.Add("assist.dynamic_music", "Música dinâmica", "Dynamic music");
		ARC_Loc.Add("assist.radio_subtitles", "Legendas do rádio", "Radio subtitles");
		ARC_Loc.Add("assist.language", "Idioma", "Language");
		ARC_Loc.Add("assist.keys_hint", "Setas: escolher · Enter ou ←/→: mudar · Backspace: fechar", "Arrows: select · Enter or ←/→: toggle · Backspace: close");
		// E10 (Fase 1.1)
		ARC_Loc.Add("cmd.menu_formation", "Formação ▸", "Formation ▸");
		ARC_Loc.Add("cmd.menu_combat", "Modo de combate ▸", "Combat mode ▸");
		ARC_Loc.Add("cmd.menu_vehicle", "Veículo ▸", "Vehicle ▸");
		ARC_Loc.Add("cmd.back", "◂ Voltar", "◂ Back");
		ARC_Loc.Add("cmd.heal", "Curar", "Heal");
		ARC_Loc.Add("cmd.title_formation", "Formação", "Formation");
		ARC_Loc.Add("cmd.title_combat", "Modo de combate", "Combat mode");
		ARC_Loc.Add("cmd.title_vehicle", "Veículo", "Vehicle");

		// E11 (ART-01..04, INF-03-T12)
		ARC_Loc.Add("cmd.menu_fire", "Apoio de fogo ▸", "Fire support ▸");
		ARC_Loc.Add("cmd.title_fire", "Apoio de fogo", "Fire support");
		ARC_Loc.Add("art.fire_aim", "Fogo no ponto mirado (%1)", "Fire at aim point (%1)");
		ARC_Loc.Add("art.fire_map", "Fogo pelo mapa", "Fire via map");
		ARC_Loc.Add("art.map_entry", "Pedir morteiro aqui", "Call mortar here");
		ARC_Loc.Add("art.map_armed", "Mapa: botão direito no alvo > Pedir morteiro aqui.", "Map: right-click the target > Call mortar here.");
		ARC_Loc.Add("art.map_armed_click", "Mapa: clique no alvo para pedir o morteiro.", "Map: click the target to call the mortar.");
		ARC_Loc.Add("art.request_ok", "Morteiro: pedido recebido, %1 granadas.", "Mortar: request received, %1 rounds.");
		ARC_Loc.Add("art.shot", "Morteiro: disparando.", "Mortar: shot out.");
		ARC_Loc.Add("art.splash", "Granadas chegando!", "Splash!");
		ARC_Loc.Add("art.incomplete", "Morteiro: missão incompleta (%1/%2).", "Mortar: mission incomplete (%1/%2).");
		ARC_Loc.Add("art.confirm", "Alvo perto de você! Peça de novo em %1 s para confirmar.", "Target close to you! Request again within %1 s to confirm.");
		ARC_Loc.Add("art.busy", "Morteiro ocupado com outra missão.", "Mortar busy with another mission.");
		ARC_Loc.Add("art.no_ammo", "Morteiro sem granadas.", "Mortar out of rounds.");
		ARC_Loc.Add("art.no_team", "Sem time de morteiro.", "No mortar team.");
		ARC_Loc.Add("art.no_team_wait", "Sem time de morteiro. Novo time em %1 s.", "No mortar team. New team in %1 s.");
		ARC_Loc.Add("art.out_of_range", "Fora do alcance do morteiro (%1 m; alcance %2–%3 m).", "Out of mortar range (%1 m; range %2–%3 m).");
		ARC_Loc.Add("art.too_far_aim", "Ponto mirado longe demais (máx. %1 m). Use o mapa.", "Aim point too far (max %1 m). Use the map.");
		ARC_Loc.Add("art.team_lost", "Time de morteiro perdido! Novo time em %1 s.", "Mortar team lost! New team in %1 s.");
		ARC_Loc.Add("art.team_back", "Novo time de morteiro pronto, %1 granadas.", "New mortar team ready, %1 rounds.");
		ARC_Loc.Add("art.enemy_incoming", "Morteiro inimigo! Procure abrigo.", "Enemy mortar! Take cover.");
		ARC_Loc.Add("art.map_status", "Morteiro: volta em %1 s", "Mortar: back in %1 s");
		ARC_Loc.Add("art.map_ready", "Morteiro: %1 granadas", "Mortar: %1 rounds");
		ARC_Loc.Add("art.no_director", "Apoio de fogo indisponível sem o diretor.", "Fire support unavailable without the director.");
		ARC_Loc.Add("art.debug_fire", "DEBUG: fogo a %1 m", "DEBUG: fire at %1 m");
		ARC_Loc.Add("art.debug_sim", "DEBUG: granada simulada", "DEBUG: simulated shell");
		ARC_Loc.Add("cmd.formation_wedge", "Cunha", "Wedge");
		ARC_Loc.Add("cmd.formation_line", "Linha", "Line");
		ARC_Loc.Add("cmd.formation_column", "Coluna", "Column");
		ARC_Loc.Add("cmd.formation_staggered", "Coluna escalonada", "Staggered column");
		ARC_Loc.Add("cmd.combat_fire_at_will", "Atirar à vontade", "Fire at will");
		ARC_Loc.Add("cmd.combat_hold_fire", "Segurar fogo", "Hold fire");
		ARC_Loc.Add("cmd.combat_return_fire", "Só revidar", "Return fire only");
		ARC_Loc.Add("cmd.get_in_target", "Entrar no veículo mirado", "Get in targeted vehicle");
		ARC_Loc.Add("cmd.dismount_now", "Desembarque imediato", "Dismount now");
		ARC_Loc.Add("cmd.unflip", "Desvirar veículo", "Unflip vehicle");
		ARC_Loc.Add("cmd.keys_hint_sub", "Clique ou setas + Enter · Backspace: voltar", "Click or arrows + Enter · Backspace: back");
		ARC_Loc.Add("cmd.ack_formation", "Esquadrão: formação em %1.", "Squad: %1 formation.");
		ARC_Loc.Add("cmd.ack_combat", "Esquadrão: %1.", "Squad: %1.");
		ARC_Loc.Add("cmd.ack_heal", "Esquadrão: socorrendo o ferido (%1 m).", "Squad: treating the wounded (%1 m).");
		ARC_Loc.Add("cmd.ack_get_in_target", "Esquadrão: embarcando no veículo mirado (%1 m).", "Squad: getting in the targeted vehicle (%1 m).");
		ARC_Loc.Add("cmd.ack_dismount_now", "Esquadrão: desembarque imediato.", "Squad: dismounting now.");
		ARC_Loc.Add("cmd.ack_unflip", "Esquadrão: desvirando o veículo (%1 m).", "Squad: unflipping the vehicle (%1 m).");
		ARC_Loc.Add("roster.header", "Esquadrão %1/%2", "Squad %1/%2");
		ARC_Loc.Add("roster.you", " (você)", " (you)");
		ARC_Loc.Add("roster.unnamed", "%1 %2", "%1 %2");
		ARC_Loc.Add("zero.distance", "%1 m", "%1 m");
		ARC_Loc.Add("zero.no_range", "— m", "— m");
		ARC_Loc.Add("assist.squad_roster", "Lista do esquadrão", "Squad roster");
		ARC_Loc.Add("assist.auto_zero", "Zeragem automática da mira", "Automatic sight zeroing");
		ARC_Loc.Add("assist.enemy_intel", "Inimigos avistados pelos aliados", "Enemies spotted by allies");
		// --- Fase 2 (AER-01..04) ---
		ARC_Loc.Add("aer.session_on", "Voo assistido ligado", "Assisted flight on");
		ARC_Loc.Add("aer.session_off", "Voo assistido desligado", "Assisted flight off");
		ARC_Loc.Add("aer.unsupported", "Este helicóptero não é compatível com o voo assistido", "This helicopter does not support assisted flight");
		ARC_Loc.Add("aer.mode_manual", "Voo pela câmera", "Camera flight");
		ARC_Loc.Add("aer.low_alt", "ALTITUDE BAIXA", "LOW ALTITUDE");
		ARC_Loc.Add("aer.no_power", "Sem potência", "No power");
		ARC_Loc.Add("aer.hud_line", "Velocidade: alvo %1 · atual %2 km/h · Altura do solo: %3 m", "Speed: target %1 · now %2 km/h · Height above ground: %3 m");
		ARC_Loc.Add("aer.lock_alt", "ALTITUDE TRAVADA: %1 m · atual %2 m (acima do mar)", "ALTITUDE LOCK: %1 m · now %2 m (above sea level)");
		ARC_Loc.Add("aer.lock_hover", "PAIRAR TRAVADO: %1 m · atual %2 m (acima do mar)", "HOVER LOCK: %1 m · now %2 m (above sea level)");
		ARC_Loc.Add("aer.unlocked", "Trava solta", "Lock released");
		ARC_Loc.Add("aer.gpi", "Altura %1 m · descida %2 m/s", "Height %1 m · descent %2 m/s");
		ARC_Loc.Add("aer.slope", "TERRENO INCLINADO", "SLOPE TOO STEEP");
		ARC_Loc.Add("aer.water", "ÁGUA", "WATER");
		ARC_Loc.Add("aer.mode_landing", "POUSO ASSISTIDO", "ASSISTED LANDING");
		ARC_Loc.Add("aer.mode_autoland", "POUSO AUTOMÁTICO", "AUTO LANDING");
		ARC_Loc.Add("aer.no_lz", "Nenhum lugar plano e livre por perto", "No clear flat spot nearby");
		ARC_Loc.Add("aer.landed", "Pousado", "Landed");
		ARC_Loc.Add("aer.mode_orbit", "ÓRBITA · raio %1 m · altura do solo %2 m", "ORBIT · radius %1 m · height above ground %2 m");
		ARC_Loc.Add("aer.mode_level", "PILOTO AUTOMÁTICO", "AUTOPILOT");
		ARC_Loc.Add("aer.mode_attack", "ATAQUE: o nariz segue a mira", "ATTACK: the nose follows the aim");
		ARC_Loc.Add("aer.reticle_heading", "RUMO", "HEADING");
		ARC_Loc.Add("aer.reticle_aim", "MIRA", "AIM");
		ARC_Loc.Add("aer.orbit_moved", "Órbita no novo ponto", "Orbit moved to the new point");
		ARC_Loc.Add("aer.orbit_off", "Órbita desligada", "Orbit off");
		ARC_Loc.Add("aer.orbit_off_alt", "Órbita desligada · altitude travada (Shift/Ctrl soltam)", "Orbit off · altitude locked (Shift/Ctrl release it)");
		ARC_Loc.Add("aer.orbit_no_point", "Nenhum ponto para orbitar", "No point to orbit");
		ARC_Loc.Add("aer.no_autopilot", "Piloto automático desligado nas assistências", "Autopilot is off in assists");
		ARC_Loc.Add("aer.critical", "DANO CRÍTICO! Aperte %1 para voltar aos controles", "CRITICAL DAMAGE! Press %1 to take the controls");
		ARC_Loc.Add("assist.flight_skirmish_only", "Vale só na escaramuça", "Skirmish only");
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
