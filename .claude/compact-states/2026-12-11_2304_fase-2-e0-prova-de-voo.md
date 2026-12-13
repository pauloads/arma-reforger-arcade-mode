# Snapshot de sessão — E11 fechada; E0 da Fase 2 (prova de voo) aguardando teste do usuário

- **Data:** 2026-12-11 23:04
- **Diretório:** C:\Users\Paulo\dev\game\arma-reforger-arcade-mode
- **Branch/commit:** `fase-2-e0` @ `9dc9909`. Criado a partir de `fase-1-e1-e10` @ `97707bf`. Nada foi enviado ao remoto; não há merge em `master`.

## Objetivo
Mod ArcadeSkirmish para Arma Reforger 1.9. Na sessão, a Fase 1.2 (E11, apoio de morteiro) foi implementada, depurada e fechada. Depois começou a Fase 2: a E0 (prova técnica de voo, AER-T0) está implementada, compila e foi entregue ao usuário com o pedido de teste.

**Próximo marco:** o usuário roda o teste da E0. O agente lê o log, preenche a tabela "Decisão" de `docs/tecnica/fase-2/E0-prova-tecnica-de-voo.md` e registra as decisões (completar `D-45` e `D-46` em `02-decisoes-riscos-questoes.md`, apêndice A). Depois reescreve as linhas "decidir na E0" das etapas E1–E5.

## Pedidos e decisões do usuário
- QT-16 (wheel do morteiro): todos os padrões recomendados (submenu próprio; roda só de apoio sem comando; alvo a menos de 100 m confirmado pedindo de novo em 5 s; pedido durante missão recusado com "ocupado").
- O morteiro deve ficar em local plano: "A posição deve ser de preferência plana para representar com o mínimo de fidelidade um local de disparo de morteiro."
- Regra permanente: "Nota, sempre verificar como o jogo faz antes de implementar." Está gravada na memória `vanilla-pattern-first.md` e no `CLAUDE.md`.
- Fechamento da E11: "Beleza, esse teste é suficiente. Por enquanto, deixe os outros como pendentes. E só lembre quando eu perguntar. Dito isso, vamos para a próxima fase." Está gravado na memória `pending-tests-on-request.md`.
- Regras de sempre:
  - responder em português com acentos;
  - o usuário só faz testes de gameplay, o agente compila (`tools\compilar.ps1`) e cria os recursos;
  - commits com as linhas `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` e `Claude-Session: https://claude.ai/code/session_01W7WVN78ZHxqwskUH8AnFRn`.

## Concluído
**E11 (morteiro).**
- Implementado em `e4f1e09`, com várias correções depois de testes reais.
- A prova S5 foi aprovada no teste das 22:33: 6/6 tiros, 14 s até o primeiro tiro, ~4,8 s entre tiros, erro de 8 a 27 m, estoque de 24 para 18.
- Correções, na ordem:
  1. Local aberto e plano: `ARC_PositionFinder.OpenFlatStep`. Trace de cima para baixo a 40 m no centro e a 4 m em cruz. Aceita na hora com desnível ≤ 0,8 m; senão usa o melhor até 1,5 m.
  2. Atirador nascido já sentado: `SeatGunner`, com `MoveInVehicle(TURRET)`.
  3. Granadas no inventário da guarnição: `StockCrew`. Só ajuda um pouco, porque a mochila cabe 1 granada.
  4. **Causa raiz:** a caixa cobrava suprimentos. `SCR_ResourceComponent.SetResourceTypeEnabled(false, SUPPLIES)` em `SpawnBox`. O log mostra `usesSupplies=1->0`.
  5. A missão termina quando a última granada cai. `impactGraceSec` passou de 10 para 40 (teto); o `config.json` do perfil também foi atualizado para 40.
  6. "Fogo pelo mapa" abre o mapa pelo item mapa do personagem (`SCR_GadgetManagerComponent.SetGadgetMode(mapGadget, IN_HAND)`), para o M fechar. Sem item mapa, usa `OpenMenu` e fecha sozinho depois do pedido.
  7. Sondas de diagnóstico: `LogMissionDiag` a cada 5 s e `WatchBehavior`, que registra o estado e o `failReason` da `SCR_AIStaticArtilleryBehavior`.
- Documentos: registro, desvios, correções, "Prova S5 — APROVADA" e "Fechamento (11/12/2026)" com a lista de pendentes em `docs/tecnica/fase-1/E11-fase-1-2.md`. Linha 1.2 do `03-roteiro-de-fases.md` marcada como fechada. `CLAUDE.md` atualizado: E11 fechada, E0 da Fase 2 é a próxima, e a regra "Mirror how the game does it".

**E0 da Fase 2** (commit `9dc9909`). Compila e o `.rdb` foi regenerado com `tools/empacotar.ps1`.
- Novo `ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_FlightProbe.c` (~835 linhas). Modos em ciclo pela tecla Num8: `OFF → A1 → A1H → A2 → A3 → P1 → P2 → S → C → T → OFF`.
  - **A1 / A1H:** pulsos no manche virtual (7 pulsos de 2 s, período de 5 s), escritos no gancho do personagem (A1) ou no do helicóptero (A1H). Registra a latência do efeito.
  - **A2:** escreve 0 nas 8 ações nos dois ganchos e registra o que foi lido.
  - **A3:** percorre os 6 `CollectiveMode`, 4 s cada, com coletivo em 0,5.
  - **P1 / P2:** física direta, variantes de 8 s (a = autohover desligado, b = autohover ligado, c = `LockPilotControls`, d = `RotorSetForceScaleState(0, 2)`). Nivelamento e rumo por produto vetorial, ganho 2; velocidade alvo 15 m/s com blend 4·dt.
  - **S:** troca de assento direta (`GetInVehicle` ida e volta, com autohover ligado e depois desligado). Plano B depois de 2 s. Registra a câmera e uma linha P12 por assento.
  - **C:** `SetMouseControlAircraft(false)` reafirmado a cada quadro. Câmera presa depois de 5 s (`SetLimitAnglesOverride`). Registra P10 com a ação `ARC_DebugMouseX`.
  - **T:** zera `m_fDamageShare` (P9).
  - **P11:** medido ao entrar em A1.
  - **Telemetria:** a cada 0,25 s, e a cada quadro durante os pulsos.
  - `LeaveMode` restaura autohover, trava dos controles, escala do rotor e mouse/câmera.
- `Core/ARC_Hooks.c`: três `modded` temporários, todos chamando `super`:
  - `SCR_HelicopterControllerComponent.OnPrepareControls()` → `OnHeliPrepare`;
  - `SCR_CharacterControllerComponent.OnPrepareControls(owner, am, dt, player)` → `OnCharPrepare`;
  - `SCR_VehicleDamageManagerComponent.ProcessCollision` → `OnCollision`, antes e depois do `super`.
- `Core/ARC_Runtime.c`: `ARC_FlightProbe.Tick(dt)` depois de `ARC_Core.StaticTick`.
- `Input/ARC_Input.c`: Num8 → `ARC_FlightProbe.Cycle()`.
- `Configs/System/chimeraInputCommon.conf`:
  - `ARC_DebugFlight` (KC_NUMPAD8, GUIDs `{A7C0000000001601..03}`);
  - `ARC_DebugMouseX` (`mouse:x_rel`, `{A7C0000000001701..02}`);
  - as duas no `ARC_DebugContext`.
- `docs/tecnica/fase-2/E0-prova-tecnica-de-voo.md`: "Registro de implementação" com 6 desvios.

## Estado atual
O pedido de teste da E0 foi entregue ao usuário, que ainda não testou. Nenhum código pela metade.

## Próximos passos
1. Quando o usuário responder, ler o log da última partida:
   ```bash
   L=$(ls -td "/c/Users/Paulo/Documents/My Games/ArmaReforger/logs/"*/ | head -1)
   grep -n "\[ARC\]\[AER\]" "$L/script.log"
   ```
   Procurar as linhas `Probe ...`: pulse, effect latency, write read/after, A2 read, A3 collectiveMode, variant, S step, P12, C locked/drift, collision, P11.
2. Responder P1–P12 na tabela "Decisão" da E0 (atuador, ponto de escrita, cíclico posição/taxa, modo do coletivo, piloto automático, autohover vazio, troca de assento, câmera, tolerância a toques, helicópteros aceitos). Registrar em `02-decisoes-riscos-questoes.md` (D-45, D-46), mover as APIs do apêndice A §14 para as seções confirmadas e anotar as divergências.
3. Se P4 reprovar (física sem piloto), o plano C vai para o usuário (QT-07). Não escolher sozinho; piloto de IA é proibido.
4. Depois: reescrever as linhas "decidir na E0" das etapas `fase-2/E1`–`E5` e seguir para a E1. Antes, decidir com o usuário o merge de `fase-1-e1-e10`/`fase-2-e0` no `master`; a D-58 libera a condição da D-50.
5. Pendentes da E11 (passos 92–110, prova S6 etc.): mencionar **só se o usuário perguntar**.

## Arquivos tocados
| Arquivo | Ação | Resumo da mudança |
|---|---|---|
| ArcadeSkirmish/scripts/Game/ARC/Support/ARC_FireSupportModule.c | criado/editado | Módulo ART; correções StockCrew, SeatGunner, WatchBehavior, LogMissionDiag, caixa sem suprimentos, fim pela última granada |
| ArcadeSkirmish/scripts/Game/ARC/Support/ARC_MortarTeam.c | criado/editado | Classes do time e da missão; campos m_aLeftover, m_fNextDiag, m_Behavior, m_eBehaviorState |
| ArcadeSkirmish/scripts/Game/ARC/Support/ARC_FireSupportMap.c | criado/editado | Mapa: radial e plano B, desenho no canvas, ArmAndOpen pelo item mapa, m_bOpenedByMenu |
| ArcadeSkirmish/scripts/Game/ARC/World/ARC_PositionFinder.c | editado | FindRearSpawn + OpenFlatStep (céu livre, plano) |
| ArcadeSkirmish/scripts/Game/ARC/UI/ARC_CommandWheelPage.c | editado | Menu FIRE, roda só de apoio, entradas DEBUG |
| ArcadeSkirmish/scripts/Game/ARC/Input/ARC_Input.c | editado | Roda só de apoio, StaticUpdate do mapa, Num8 da sonda |
| ArcadeSkirmish/scripts/Game/ARC/Config/ARC_Config.c | editado | ARC_CfgArt (impactGraceSec 40), modules.art |
| ArcadeSkirmish/scripts/Game/ARC/Core/{ARC_Events,ARC_Resources,ARC_LocTable,ARC_Module,ARC_Core}.c | editado | Peças do ART (evento, GUIDs, textos, registro, getter) |
| ArcadeSkirmish/scripts/Game/ARC/Director/{ARC_DirectorModule,ARC_SquadFactory,ARC_WaypointUtil}.c | editado | Reserva externa, SpawnSupportCrew/SpawnCrew, Create público |
| ArcadeSkirmish/scripts/Game/ARC/Flight/ARC_FlightProbe.c | criado | Sonda E0 |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_Hooks.c | editado | 3 modded temporários da E0 |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_Runtime.c | editado | Tick da sonda |
| ArcadeSkirmish/Configs/System/chimeraInputCommon.conf | editado | ARC_DebugFlight, ARC_DebugMouseX |
| ArcadeSkirmish/resourceDatabase.rdb | regenerado | Ações novas |
| docs/tecnica/fase-1/E11-fase-1-2.md | editado | Registro, correções, S5 aprovada, fechamento e pendentes |
| docs/tecnica/fase-1/roteiro-gameplay.md | editado | Seção E11 (passos 91–110) |
| docs/tecnica/fase-2/E0-prova-tecnica-de-voo.md | editado | Registro de implementação |
| docs/tecnica/03-roteiro-de-fases.md | editado | 1.2 fechada |
| CLAUDE.md | editado | E11 fechada, E0 é a próxima, regra "Mirror how the game does it" |
| C:\Users\Paulo\Documents\My Games\ArmaReforger\profile\ArcadeSkirmish\config.json | editado | art.impactGraceSec 10 → 40 |
| memória: vanilla-pattern-first.md, pending-tests-on-request.md, MEMORY.md | criado/editado | Regras novas do usuário |

## Ambiente e comandos
- Compilar (PowerShell): `& tools\compilar.ps1`. Vale só a linha "RESULTADO: OK/FALHOU"; os erros vanilla `SpinningWidget`/`Tuple2` aparecem em cascata quando o ARC falha.
- Regenerar o `.rdb` depois de mexer no `.conf` de input: `powershell -File tools/empacotar.ps1`.
- O usuário joga pelo `tools\jogar.bat`, que passa `-arcDebug`.
- APIs vanilla: `python tools/vanilla.py class|grep|enum|find`.
- `.bt` e outros arquivos fora de `scripts/` e `Configs/` saem do `.pak` com o script descartável `C:\Users\Paulo\AppData\Local\Temp\claude\s\563838184875\scratchpad\bt_extract.py`:
  ```bash
  python bt_extract.py tools vanilla "<padrão>"
  ```
  O `StaticArtilleryBehavior.bt` já foi extraído para `vanilla/AI/BehaviorTrees/...`.
- Scripts longos vão para o scratchpad. Arquivos `.c` editados por Python às vezes ficam com quebras de linha misturadas: normalizar com `.replace('\r\n','\n')` antes do assert e voltar para CRLF depois.

## Erros, tentativas e lições
- Morteiro sem disparar:
  1. Dentro de uma pedra: o `FindEmptyTerrainPosition` não vê a pedra quando começa dentro dela.
  2. Navmesh não carregada.
  3. NO_AMMO: a caixa cobrava suprimentos e `SCR_AITakeItemFromArsenal` falhava. Esta era a causa raiz.
- Granadas dadas ao atirador sentado: `TrySpawnPrefabToStorage` devolve true, mas a contagem fica 0. A mochila comporta 1 granada.
- Granada simulada (DEBUG): o projétil criado no ar fica parado. O plano B não funciona assim; não importa enquanto o tiro real funcionar.
- `OpenMenu(MapMenu)` direto: nem M nem Esc fecham. É preciso abrir pelo item mapa (lição que virou a regra do usuário).
- Compilador:
  - variável chamada `map` conflita com o tipo;
  - `out` é palavra reservada;
  - `int % int` dentro de expressão float/Vector dá "Unknown operator '%'" (usar variável int antes).
- **Achado não corrigido:** `ARC_Runtime.NotifyEntityDestroyed` nunca é chamado em lugar nenhum. O evento `m_OnEntityDestroyed` não dispara, então o crédito de abate do morteiro (D-69) não funciona. O usuário foi avisado; não é da E0.

## Questões em aberto
- Resultado do teste da E0 (P1–P12).
- Merge dos ramos no `master`: perguntar quando for oportuno.
- O que fazer com o `NotifyEntityDestroyed` sem chamador. Investigar quando houver pedido ou na fase de recompensas.

## Trechos essenciais
Pedido de teste da E0 entregue ao usuário (resumo):
1. F6 → Aéreos → UH-1H armado; piloto, motor, 30 m, autohover (C).
2. A1 (~35 s).
3. A1H (~35 s).
4. A2 (W, A, Q, Shift).
5. A3 (~25 s).
6. P1 (~35 s, nota de 1 a 5, repetir a 30 FPS).
7. P2 na metralhadora da porta (~25 s, caiu?).
8. S (15 s, animação?).
9. C (mouse 5 s; Q/E 5 s; terceira pessoa).
10. T: batida leve e forte; depois OFF com as mesmas batidas; houve dano?
11. Repetir 2, 3 e 7 com o Mi-8 armado e o UH-60 Black Hawk.

Log do sucesso do morteiro (22:33): `mission 1 end reason=DONE shots=6/6 impacts=4 elapsed=49 ammo=18`.
