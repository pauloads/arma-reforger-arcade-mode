# Snapshot de sessão — Fase 2: controles de voo, modo ataque, intel inimiga, órbita

- **Data:** 2026-12-13 00:38
- **Diretório:** C:\Users\Paulo\dev\game\arma-reforger-arcade-mode
- **Branch/commit:** `fase-2-e0`, HEAD `88c508f`. Tudo foi enviado para `origin/fase-2-e0` (https://github.com/pauloads/arma-reforger-arcade-mode.git). Árvore limpa, exceto `.claude/` e `tools/__pycache__/`, que não estão rastreados.

## Objetivo
/goal ativo: **"implementar a fase 2 completa, respeitando as premissas; use sempre sub agents em modelos mais baratos para leituras longas ; peça sempre review adversarial"**, e também "Ao concluir a meta, envie tudo para o GitHub" (`git push`; sem `gh`; não fazer merge em master sem perguntar).

A fase só fica pronta depois de:
- a prova técnica E0 jogada (parte A de `docs/tecnica/fase-2/roteiro-gameplay.md`);
- os critérios AER-01..04 verificados em jogo;
- o teste de 30 min.

Tudo isso depende do usuário jogar. Um Stop hook repete que a meta não foi cumprida. Responda em uma linha ("Aguardando o seu teste de jogo.") e sugira `/goal` para pausar.

## Pedidos e decisões do usuário
- Responder sempre em português com acentos. O usuário só faz testes de jogo; o agente compila, empacota, lê logs, faz commit e push.
- Curva até 60° de inclinação (D-71, antes desta parte).
- Marcadores de esquadrão inimigo na Fase 2 (D-71).
- Modo ataque, aceito na opção recomendada — "Eu aceito a sua sugestão, porém, durante o modo de voo normal, você poderia trocar as teclas de inclinação… eu quero apertar A e D para fazer curvas em vez de usar o mouse."
  - O botão direito ficou de fora: "o botão direito controla o zoom na posição do piloto". Sugestão dele: "Talvez o botão do meio do mouse. O meu mouse é um Logitech G403… teclas extras laterais… não funcionam nativamente no Windows."
- Ataque por clique, não por segurar: "o botão do meio é muito desconfortável para segurar… ligar e desligar ele com um clique."
- Intel para toda a tripulação: "deve ser compartilhada com toda a tripulação do helicóptero… com os atiradores também nas portas."
- Intel no time inteiro, escolhida via AskUserQuestion como "Sim, agora, em todo lugar (Recomendado)" — "como se estivéssemos nos comunicando por rádio".
- Tecla G: "a tecla G parece que conflita com um seletor de frequência de rádio… eu não entendi… quando eu pressiono aparece órbita ou altitude travada". Escolheu **N** para a órbita.
- Bug a pé: "a marcação aparece e some. Eu abro o Zeus, ela aparece. Aí eu fecho o Zeus, ela fica ativa por um tempo e some."
- Órbita na porta: "estando da posição do atirador com o helicóptero orbitando… deveria ser possível redesignar o centro da órbita. E também… ajustar a altura da aeronave."
- **Sem teclado numérico:** "como eu disse anteriormente, eu não tenho teclado numérico". Escolheu ", . e ; ç (Recomendado)". O `;` virou `~` por conflito com o chat (explicado a ele).
- Feedback de jogo até agora: "Ficou bem legal, gostei" (modo ataque). Antes disso: "foi bem legal… Funcionou certinho", com confusão sobre o círculo azul, já resolvida com rótulo e pontos.

## Concluído
Commits desta parte, todos compilados (`RESULTADO: OK`), com revisão adversarial por subagente Sonnet e push feito:
- `aab3240` D-72:
  - modo ataque: `ARC_AerAttack`, `ARC_HeliTarget.m_bPitchHold/m_fPitchHold`, enum `ARC_EFlightMode.ATTACK`;
  - A/D giram a mira no voo pela câmera (`flight.keyTurnRateDegS` 40, `keyTurnLeadDeg` 30), deslize lateral em Q/E (`ARC_AerStrafeLeft/Right`);
  - HUD com rótulo RUMO/MIRA e 6 pontos da cruz ao círculo; no ataque, círculo vermelho e cruz no nariz;
  - correções da revisão: passo de tecla sem puxar a mira do mouse; PID de velocidade com integral pré-carregada `-tm.m_fPitch`; carência `ATTACK_LAND_GRACE` de 1,5 s antes do pouso pela câmera; `m_bAttackOn` zerado no Engage; cíclico do jogador usa `m_fStrafeIn` com a câmera.
- `2a46341`:
  - ataque por clique (`Type Digital` + `InputFilterClick`, nos botões do mouse 2/3/4);
  - desliga sozinho fora do ATTACK, exceto no chão (fica armado);
  - GUIDs corrigidos de 17 para 16 dígitos.
- `72e9ac8` D-73:
  - `ARC_EnemyIntel` movido para `UI/`, com instância estática e `StaticUpdate()` chamado em `ARC_Input.Update`; `StaticDestroy()` em `ARC_Core.EndSkirmish`;
  - chave `assists.enemyIntel` (página F11, item 15; idioma na linha 16; `ITEM_COUNT` 17; `PANEL_H` 840);
  - some com painel ou mapa aberto e a menos de `flight.intelMinDistM` (100 m);
  - órbita trocada de G para N; ao desligar, mostra "Órbita desligada · altitude travada".
- `1b5fcb1`:
  - segunda fonte da intel: esquadrão inimigo a até `flight.intelContactM` (300 m) de um esquadrão aliado conta como informado. Causa do bug: o LOD da IA reduz a percepção longe da câmera (`SCR_AIGroup.c:118`);
  - log de depuração `Intel squads=%1 sight=%2 contact=%3`;
  - ignora facção vazia e esquadrões sem líder.
- `5693c64`:
  - N fora do piloto inicia a órbita no ponto mirado ou só recentra (`ARC_FlightGuidance.RecenterOrbit`), aviso `aer.orbit_moved`;
  - acerto a menos de 30 m ou na própria aeronave não vale; no chão, a porta não decola.
- `88c508f`:
  - órbita sem numérico: `.`/`,` para altura (`KC_PERIOD`/`KC_COMMA`), `ç`/`~` para raio (`KC_SEMICOLON`/`KC_APOSTROPHE`, posição física ABNT2); o Num continua valendo;
  - sonda E0: `]` (`KC_BACKSLASH`) além do Num8.
- Documentação:
  - D-72 e D-73 em `docs/tecnica/02-decisoes-riscos-questoes.md`;
  - tabela de teclas e nota de intel em `docs/tecnica/fase-2/roteiro-gameplay.md`;
  - registro E1 em `fase-2/E1-base-de-controle-e-modulo-aer.md`.
- Memória: `memory/no-numpad-keyboard.md`, mais a linha no `MEMORY.md`.

## Estado atual
Nada em andamento; o código está todo commitado e enviado. Nenhuma das mudanças desde `aab3240` foi testada em jogo, exceto o modo ataque segurando o botão, que o usuário aprovou. O usuário ainda testava a versão antiga (com a órbita no G). A última resposta listou as teclas novas e ofereceu trocar também as teclas Num1/3/7/9 da loja herdada (F6), que exige refazer os testes de referência da EM. **Ele ainda não respondeu essa oferta.**

## Próximos passos
1. Esperar o teste do usuário. Quando ele relatar, ler o log:
   - `bash tools/log.sh`, ou `grep -a "\[ARC\]\[AER\]"` no `script.log` mais novo em `C:\Users\Paulo\Documents\My Games\ArmaReforger\logs\`;
   - linhas `Intel squads=… sight=… contact=…`, `Orbit start/recenter`, `Tune`, `Perf`.
2. Conferir em jogo:
   - A/D fazem curva;
   - Q/E deslizam sem girar o rumo (risco: Q/E também são o pedal vanilla);
   - modo ataque por clique no botão do meio;
   - "V" estáveis a pé;
   - N no piloto e na porta;
   - `.` `,` `ç` `~` funcionam no ABNT2.
3. Se o usuário aceitar, trocar as teclas Num da loja herdada e refazer os testes de referência da EM (RNF-07).
4. Depois: a prova E0 (parte A do roteiro, sonda com `]`), o roteiro parte B completo e o teste de 30 min; então definir os padrões E0 e ajustar os PIDs.
5. A cada mudança: compilar, fazer revisão adversarial (subagente Sonnet), commit com trailers e `git push`.

## Arquivos tocados
| Arquivo | Ação | Resumo da mudança |
|---|---|---|
| ArcadeSkirmish/Configs/System/chimeraInputCommon.conf | editado | `ARC_AerAttack` (clique, mouse 2/3/4, GUIDs `…21301-21307`), `ARC_AerStrafeLeft/Right` (Q/E, `…214xx`/`…215xx`); `ARC_AerOrbit` em `KC_N` e também no `ARC_FlightAutoContext`; OrbitUp/Down/Out/In com fontes extras (`…20A04/05`…`20D04/05`); DebugFlight com `KC_BACKSLASH` (`…1604/1605`) |
| ArcadeSkirmish/resourceDatabase.rdb | regerado | `tools/empacotar.ps1` após cada mudança no `.conf` |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_FlightIntent.c | editado | `m_fStrafeIn`, `m_bAttack` (alternado por `GetActionTriggered`); `Read(im, player, frozen, lockedCamera, cfg, heliYaw, dt)`; giro por A/D com limite de avanço; sem câmera presa, A/D deslizam |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_FlightGuidance.c | editado | enum `ATTACK`; `m_bAttackOn`, `m_fSinceAttack`, `ATTACK_LAND_GRACE`; ramo de ataque (pitch hold, HOVER→ALT); strafe em Q/E; `byCamera` com carência; `RecenterOrbit` |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_HeliActuator.c | editado | `ARC_HeliTarget.m_bPitchHold/m_fPitchHold`; stick: pitch hold mais integral pré-carregada; physics: `noseDown` pelo pitch hold |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_FlightModule.c | editado | nova chamada do Read; HUD de ataque; ModeText ATTACK; desliga ataque rejeitado; sem `m_Intel`; N no piloto e fora dele; avisos `orbit_off`/`orbit_off_alt`/`orbit_moved`; StartOrbit rejeita acerto próprio ou a menos de 30 m e recentra se já há órbita |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_FlightHud.c | editado | `m_wWantedLabel`, `m_aDots` (6), `m_iLabelState`; `UpdateReticles(..., attack)`; `ScreenOf`/`Place`/`SetDotsVisible` |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_EnemyIntel.c → UI/ARC_EnemyIntel.c | movido (git mv) e editado | `StaticUpdate`/`StaticDestroy`, mapa/painel/`!core`, `m_bHidden`, `m_fMinDist`, fonte por contato e log de depuração |
| ArcadeSkirmish/scripts/Game/ARC/Config/ARC_CfgFlight.c | editado | `keyTurnRateDegS`, `keyTurnLeadDeg`, `intelMinDistM`, `intelContactM` com limites |
| ArcadeSkirmish/scripts/Game/ARC/Config/ARC_Settings.c | editado | `assists.enemyIntel = true` |
| ArcadeSkirmish/scripts/Game/ARC/UI/ARC_AssistsPage.c | editado | item 15 `enemy_intel`, `LANGUAGE_ROW` 16, `ITEM_COUNT` 17, `PANEL_H` 840 |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_LocTable.c | editado | `aer.mode_attack`, `aer.reticle_heading/aim`, `assist.enemy_intel`, `aer.orbit_off`, `aer.orbit_off_alt`, `aer.orbit_moved` |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_Core.c | editado | `ARC_EnemyIntel.StaticDestroy()` no EndSkirmish |
| ArcadeSkirmish/scripts/Game/ARC/Input/ARC_Input.c | editado | `ARC_EnemyIntel.StaticUpdate()`; comentário da sonda (Num8 ou `]`) |
| docs/tecnica/02-decisoes-riscos-questoes.md | editado | linhas D-72 e D-73 (com adendos: contato, órbita na porta, teclas sem numérico) |
| docs/tecnica/fase-2/roteiro-gameplay.md | editado | tabela de teclas (A/D curva, Q/E desliza, botão do meio ataque, N órbita, `.` `,` `ç` `~`), nota de intel, sonda com `]` |
| docs/tecnica/fase-2/E1-base-de-controle-e-modulo-aer.md | editado | registro D-72; tabela de ações com N |
| C:\Users\Paulo\.claude\projects\C--Users-Paulo-dev-game-arma-reforger-arcade-mode\memory\no-numpad-keyboard.md e MEMORY.md | criado/editado | o usuário não tem teclado numérico |
| Scratchpad C:\Users\Paulo\AppData\Local\Temp\claude\s\563838184875\scratchpad\ | criados | `fix_attack.py`, `fix_hud.py`, `fix_review_attack.py`, `fix_toggle.py`, `docs_d72.py`, `fix_intel_team.py`, `fix_orbit_key.py`, `docs_d73.py`, `fix_intel_contact.py`, `fix_orbit_gunner.py`, `fix_orbit_keys.py` (`ed.py` = `edit(path, pairs)`, seguro para CRLF) |

## Ambiente e comandos
- Compilar: `powershell -NoProfile -Command "& .\tools\compilar.ps1"`, a partir da raiz do repo. Confie só na linha `RESULTADO`.
- Depois de mexer no `.conf`: `powershell -NoProfile -File tools/empacotar.ps1`.
- Comandos longos no Bash falham ("too long"): grave um `.py` no scratchpad com Write e rode `python <arquivo>`.
- Teclas vanilla: analisar com Python o `vanilla/Configs/System/chimeraInputCommon.conf` (regex `Action (\w+) {`). Nomes de `KeyCode` ficam em `docs/EnfusionScriptAPI/html/group__Input.html`.
- Commits terminam com `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` e `Claude-Session: https://claude.ai/code/session_01W7WVN78ZHxqwskUH8AnFRn`.
- Config do perfil: `C:\Users\Paulo\Documents\My Games\ArmaReforger\profile\ArcadeSkirmish\config.json`, com `logging.aer = "DEBUG"`. Campos novos assumem o padrão do código.

## Erros, tentativas e lições
- Comando Bash longo foi recusado → script `.py` no scratchpad.
- O formatador de GUID tinha um zero a mais (17 dígitos) → corrigido em `2a46341`. Confira sempre 16 dígitos e unicidade.
- O `assert` de contagem de GUIDs falhou (8, não 10) → nada foi gravado; o script foi refeito.
- `if (x) ;` dá o aviso "condition with no body" → mover a condição para o `else if`.
- Edição em `ApplyLanding` trocou A/D por strafe também sem a câmera → corrigido com `sideIn` dependente de `flightCamera`.
- G conflita com `VONMenu` vanilla; `KC_SLASH` (o `;` do ABNT2) é o `ChatToggle` vanilla → evitar.
- N também é `ARC_ZeroRemeasure`, mas só a pé mirando, então não conflita.
- Intel sumia longe da câmera: o LOD da IA corta a percepção → fonte por contato.
- O botão do meio vanilla é `HelicopterSightDeploy`, só ativo com o zoom (ADS) ligado → aceitável.
- A lição de memória "sem numérico" foi esquecida antes → agora está gravada.

## Questões em aberto
- Trocar as teclas Num1/3/7/9 da loja herdada (F6)? Oferecido; o usuário não respondeu.
- Q/E também acionam o pedal vanilla? Pode girar o rumo ao deslizar; verificar no teste.
- As teclas `ç`/`~`/`]` funcionam no ABNT2? Os KeyCodes seguem a posição física (estilo DIK); verificar.
- Pendências antigas de medição no log `Tune`:
  - perda de altura em curva de 60° (falta compensação `1/cos` no coletivo);
  - sensação da escala da mira;
  - perf de 3 ms no início.

## Trechos essenciais
- Teclas atuais do voo pela câmera:

  | Tecla | Função |
  |---|---|
  | W/S | velocidade |
  | A/D | curva |
  | Q/E | desliza |
  | Shift/Ctrl | sobe/desce |
  | Alt | olhar livre |
  | botão do meio (clique; laterais 4/5) | liga/desliga ataque |
  | H | trava (toque altitude, segurar pairar) |
  | N | órbita (piloto: liga/desliga; porta: inicia ou recentra) |
  | I | inverte a órbita |
  | `.` `,` | altura da órbita |
  | `ç` `~` | raio da órbita |
  | U | próximo assento |
  | Y | volta ao piloto |
  | J | pouso automático |
  | `]` ou Num8 | sonda E0 (só com debug) |

- Últimos GUIDs usados: `A7C00000000213xx` (attack, 01-07), `…214xx`, `…215xx`, `…20A04-20D05`, `…1604/1605`.
