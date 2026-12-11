# E4 — Ordens dos esquadrões e garantia de ação contínua

> **Objetivo:** cada esquadrão recebe uma ordem coerente com a linha de frente (atacar, defender, reforçar, patrulhar), com a maior parte dos combates perto do jogador. Se o jogador ficar sem contato, o diretor manda inimigos até ele.
> **Requisitos:** ESC-04, ESC-05.
> **Depende de:** E3. Substitui a ordem provisória do ESC-03-T8.

## Arquivos

- `Director/ARC_OrderPlanner.c`: `ARC_OrderPlanner`.
- `Director/ARC_ContactTracker.c`: `ARC_ContactTracker`.
- `Director/ARC_Squad.c`: novo campo `bool m_bDismounted` (o esquadrão motorizado já desembarcou).
- `Director/ARC_Cleanup.c`: novo método `RegisterAbandoned(IEntity vehicle)` (tratado como destroço, com o mesmo tempo de vida).
- `Director/ARC_DirectorModule.c`: cria os dois objetos e os chama no tick, depois de `SpawnStep()`.

---

## ESC-04-T1 — Conjuntos de alvos por facção

`ARC_OrderPlanner.BuildTargets(string f)` monta, a cada chamada (barato: dezenas de setores):

| Conjunto | Regra |
|---|---|
| `attack` | Setores **do inimigo** adjacentes a setores de `f` (`grid.GetAttackTargets(f)` filtrado para dono = inimigo) |
| `reinforce` | Setores **disputados** (`grid.GetContestedSectors`) |
| `defend` | Setores **de `f`** ameaçados: algum soldado inimigo vivo (líderes dos esquadrões inimigos, mais o corpo do jogador se ele for inimigo de `f`) a menos de `cellSize / 2 + cfg.orders.threatRadius` do centro do setor |
| `patrol` | `grid.GetRearSectors(f)`; se vazio, todos os setores de `f` |

## ESC-04-T2 — Foco no jogador

Antes de escolher, calcular para a facção `f`: `inFocus` = número de esquadrões de `f` (sem contar o do jogador nem os com ordem `PLAYER_COMMAND`) cujo `m_vTarget` está a menos de `cfg.orders.focusRadius` do jogador, com ordem `ATTACK`, `REINFORCE`, `DEFEND` ou `DIRECTED`. `total` = número desses esquadrões.

- Se `total == 0` ou `inFocus / (float)total < cfg.orders.focusFraction`: **filtrar** `attack`, `reinforce` e `defend` para os setores cujo centro está a menos de `focusRadius` do jogador. Se depois do filtro **os três** ficarem vazios, desfazer o filtro (não há frente perto do jogador).
- `patrol` nunca é filtrado.

## ESC-04-T3 — Escolha da ordem (`AssignOrder(ARC_Squad s)`)

1. `BuildTargets(s.m_sFaction)` e filtro de foco.
2. Pesos: `ATTACK = weightAttack` (se `attack` não vazio), `REINFORCE = weightReinforce` (se `reinforce` não vazio), `DEFEND = weightDefend` (se `defend` não vazio), `PATROL = weightPatrol` (sempre). Sorteio ponderado com `Math.RandomFloat(0, soma)`.
3. Setor-alvo: entre os do conjunto escolhido, pegar os **3 mais próximos** da posição do esquadrão e sortear um.
4. Waypoints (`ARC_WaypointUtil`):

| Ordem | Waypoint | Posição | Raio |
|---|---|---|---|
| `ATTACK`, `REINFORCE` | `WP_SEARCH_DESTROY` | `grid.RandomPointInSector(alvo)` | `attackCompletionRadius` |
| `DEFEND` | `WP_DEFEND` | centro do setor | `defendRadius` |
| `PATROL` | `WP_MOVE` | `grid.RandomPointInSector(alvo)` | 30 |

5. **Motorizado** (`m_bMotorized && !m_bDismounted && m_Vehicle` vivo) e distância até o alvo maior que `1,5 × motorizedDismountDistance`: ponto de desembarque `d = alvo - direção(esquadrão → alvo) × motorizedDismountDistance` (no chão). Sequência: `Assign(WP_MOVE, d, 30)` → `Append(WP_GET_OUT, d, 30)` → `Append(<waypoint da ordem>, ...)`. Marcar `m_bDismounted = true` quando o esquadrão for visto fora do veículo (no `RefreshSquads`, se nenhum membro `IsInVehicle()`). Ao desembarcar, `cleanup.RegisterAbandoned(m_Vehicle)` e `m_Vehicle = null`.
6. Atualizar `m_eOrder`, `m_iTargetSector`, `m_vTarget`, `m_fOrderTime = Now()`, `m_vStuckRefPos = posição`, `m_fStuckRefTime = Now()`.
7. `Debug("ESC", "Squad <id> order <ORDEM> sector <idx> dist <m> focus=<bool>")`.

## ESC-04-T4 — Quando reatribuir (`Tick` do planejador)

- Esquadrões novos recebem ordem **na hora** em que nascem (`SpawnWaveSquad` chama `AssignOrder`).
- No tick, processar no máximo `cfg.performance.squadsPerTick` esquadrões, em rodízio (índice que avança e volta ao início). Ignorar o esquadrão com `m_eOrder == PLAYER_COMMAND`.
- Reatribuir se:
  1. `m_eOrder == NONE`; ou
  2. o grupo não tem waypoint atual (`m_Group.GetCurrentWaypoint() == null`), ou seja, a ordem terminou; ou
  3. `Now() - m_fOrderTime > orderTimeoutSec`; ou
  4. **parado** (`R-03`): passados `stuckCheckSec` desde `m_fStuckRefTime`, o líder andou menos de `stuckMinMove` e **não há inimigo a menos de 200 m** dele (se houver, ele está lutando, não travado). Se ficou parado em **duas** verificações seguidas e está a mais de 500 m do jogador e fora da visão, `RemoveSquad(s, true)` com `Warn` (esquadrão travado é apagado e o orçamento volta para as ondas). A cada verificação, atualizar `m_vStuckRefPos` e `m_fStuckRefTime`.

## ESC-05-T1 — Detecção de falta de contato (`ARC_ContactTracker`)

Chamado a cada tick do diretor.

1. Se o jogador não tem corpo vivo (morto, trocando de corpo), `m_fLastContact = Now()` e sair.
2. **Contato** (`D-09`) = existe soldado vivo de esquadrão **inimigo da facção do corpo atual** a até `cfg.contact.contactRadius` (400 m) do jogador. Se existe: `m_fLastContact = Now()` e sair.
3. Se `Now() - m_fLastContact >= noContactTimeoutSec` e `Now() >= m_fCooldownUntil`: executar ESC-05-T2.

## ESC-05-T2 — Criar a situação de combate

Em ordem de preferência:

1. **Desviar** um esquadrão inimigo existente: o mais próximo do jogador entre os que (a) não estão com `DIRECTED`, (b) `Now() >= m_fDivertCooldownUntil` e (c) estão a até `divertSearchRadius` (550 m, infantaria) ou a até `divertSearchRadiusMotorized` (1500 m, se motorizado ainda não desembarcado e com veículo vivo). Ordem `DIRECTED`: `WP_SEARCH_DESTROY` na posição do jogador, raio 100 (com a sequência de desembarque do ESC-04-T3 se motorizado, desembarcando a 250 m do jogador). `m_fDivertCooldownUntil = Now() + 180`.
2. Se não houver candidato: **onda direcionada**. `size = AllowedSquadSize(inimigo, desejado)`; se 0, `FreeBudgetFor(squadSizeMin)` e recalcular; se continuar 0, `Warn` e `m_fCooldownUntil = Now() + 30`, sair. Ponto com `FindRingSpawn(inimigo, jogador, directedSpawnMin, directedSpawnMax, false, p)`. Criar com a fábrica, ordem `DIRECTED` como acima.
3. Em caso de sucesso: `m_fCooldownUntil = Now() + cooldownSec` e `m_fLastContact = Now()`. `Info("ESC", "No contact for <n> s: <diverted squad X | directed spawn squad Y at <m> m>")`.

> Por que 550 m: a infantaria da IA anda a cerca de 1,5 m/s; em 90 s cobre ~135 m. Um esquadrão a até ~550 m chega a menos de 400 m no prazo do critério de aceite. Um esquadrão a 1,5 km a pé não chegaria, por isso o caminho normal é a onda direcionada a 300–420 m (`D-27`).

## ESC-05-T3 — Integração

- `DIRECTED` volta ao planejamento normal quando o waypoint termina (ESC-04-T4, item 2) ou no tempo limite.
- O esquadrão do jogador nunca é desviado.

## Ganchos de depuração (E4)

Num6 imprime também, por facção: número de esquadrões por ordem, `inFocus/total` e segundos desde o último contato.

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Ordens variadas | Em 5 minutos, o log mostra ordens `ATTACK`, `REINFORCE`, `DEFEND` e `PATROL`; os alvos de ataque são sempre setores inimigos vizinhos de setores próprios |
| 2 | Foco | Jogador parado perto da linha divisória: depois de 5 minutos, Num6 mostra `inFocus/total` ≥ 0,7 nas duas facções (ou o máximo possível quando há poucos setores perto) |
| 3 | Jogador longe da frente | Jogador a 600 m da linha, no setor próprio: o foco é atendido com setores dentro de 500 m dele se existirem; senão, ordens normais (sem erro) |
| 4 | Ação contínua (critério de ESC-05) | Jogador parado num setor próprio de retaguarda, sem inimigos a 400 m: depois de 60 s, log `No contact...`; em até 90 s depois disso, há um inimigo a menos de 400 m vindo na direção dele (conferir pelo Num6 e visualmente). Repetir 3 vezes |
| 5 | Motorizado | Um esquadrão motorizado com alvo distante dirige até perto do alvo, desembarca e ataca; o veículo abandonado some depois do tempo de limpeza, fora da visão |
| 6 | Travado | Forçar: `stuckCheckSec = 30`. Esquadrões que não se movem sem inimigos por perto são reatribuídos e, se persistirem longe e fora da visão, removidos com `Warn` |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 32–35).

- `ARC_OrderPlanner` (T1 a T4) e `ARC_ContactTracker` (ESC-05-T1 e T2), criados pelo diretor no `OnSkirmishStart` e chamados no tick depois do `SpawnStep()`.
- `ARC_Squad`: `m_bDismounted` e `m_iStuckStrikes`. `ARC_Cleanup.RegisterAbandoned`.
- O diretor ganhou `CreateSquad(fc, pos, size, motorized)` (fábrica + registro + evento + log), usado pelas ondas e pela onda direcionada; a ordem provisória da E3 foi removida.

### Desvios

1. **Ganchos de depuração:** o "Num6" é o **F5** (sem teclado numérico). Linha extra: esquadrões por ordem e `focus inFocus/total` de cada facção, e os segundos sem contato.
2. **Contador de travamento** (`m_iStuckStrikes`): a especificação fala em "duas verificações seguidas" sem dizer onde guardar. A contagem zera quando o esquadrão anda ou tem inimigo a menos de 200 m (inclusive o jogador, se for inimigo).
3. **Onda direcionada sem ponto no anel:** nova tentativa 5 s depois (`m_fCooldownUntil = Now() + 5`). A especificação não tratava o caso; sem isso, o rastreador tentaria a cada tick.
4. **Detecção de contato e alvos de defesa** usam a facção do **corpo atual** do jogador (`GetLocalControlledEntityFaction`), como o ESC-05-T1 pede, também no `defend` do T1.

