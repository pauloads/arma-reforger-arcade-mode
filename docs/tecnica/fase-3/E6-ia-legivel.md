# E6 — IA legível

> **Objetivo:** fazer a IA aliada e inimiga, perto do jogador, mostrar comportamentos que se leem de longe: segurar o fogo sob supressão, flanquear (parte fixa, parte contorna), jogar fumaça para atravessar e para socorrer, socorrer o caído e abandonar o veículo antes de ele explodir.
> **Requisitos:** INF-05 (critério de aceite: "num teste de 10 minutos em intensidade média, um observador consegue identificar ao menos 3 flanqueios e 3 usos de fumaça"). Tarefas INF-05-T1 a INF-05-T7. As **falas** da INF-05 ficam para a Fase 6 (`D-97`, desvio aceito).
> **Decisões:** `D-34` (teto), `D-88` (módulo `BHV`, 1 s, depende do `ESC`), `D-96` (IA legível sobre o vanilla), `D-97`. **Riscos:** `R-47`, `R-54` (dividir o grupo), `R-56` (comportamentos raros), `R-61` (LOD da IA distante), `R-64` (facção sem fumaça).
> **Depende de:** E1; E3 (`m_fPlannerHoldUntil`, `RequestFocus`); E5 (caído, conclusão da reanimação, `ARC_AiRead`); E0, linhas S8 e S11 da tabela de decisão.
> **Ramo:** `fase-3`.
> **Saída:** linhas `[ARC][BHV] Flank start ...`, `Smoke ...`, `Rescue ...`, `Abandon ...`, `Suppressed ...` e, por minuto, `[ARC][BHV] Summary t=... flanksNear=... smokesNear=...`.

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `behavior.applyToAllies` | `true` | `QT-37` |
| `behavior.applyToEnemies` | `true` | `QT-37` |
| `behavior.enemyFrequencyFactor` | 1,0 (a opção "inimigos com mais frequência" = 1,5) | `QT-37` |
| `behavior.smokeSupplyIfNone` | `true` (dar 1 fumaça ao líder de esquadrão sem nenhuma) | `QT-38` |

## Regras que valem nesta etapa

- **Teto de IA (`D-34`), sem exceção:** **nada desta etapa cria soldado.** O plano B do flanqueio divide um esquadrão em dois grupos com **os mesmos soldados**; o `CountAlive` não muda. Se a S11 mostrou que a divisão conta acima do teto, o plano B fica proibido e vale só o plano A. Fumaça faltando nunca se resolve criando soldado.
- **Esquadrão que o jogador lidera** (`m_bPlayerLeads`) ou com `ARC_EOrder.PLAYER_COMMAND`: o `BHV` **não divide nem dá ordens**. Ali só valem o socorro ao jogador caído (E5) e o abandono de veículo. O plano B do flanqueio também nunca vale para o esquadrão em que o corpo do jogador está (`m_bPlayerSquad`, `R-54`) nem para a equipe de morteiro do `ART`.
- **Só a até `behavior.nearPlayerM` (300 m) do jogador** para agir e ler supressão (`R-61`). A contagem de flanqueio do plano A observa até 500 m (constante `OBSERVE_M = 500`), mas `flanksNear` só conta até 300 m.
- **§1.4:** nenhuma linha de UI. Tudo é comportamento visível no mundo e log.
- **Habilidade da IA (sabatina 9, `D-146`):** `SetAISkill` e `SetPerceptionFactor` só pelo `ARC_SquadFactory` (`ApplyDifficulty`, `fase-6/E2`). Nada desta etapa os chama.
- **Nenhum rastreio de projétil por script.** A supressão vem do `SCR_AIThreatSystem` vanilla.
- **Custo:** tick de 1 s; no máximo `performance.squadsPerTick` esquadrões por tick, em rodízio; nenhum traçado além do orçamento do `ARC_Visibility`.
- **Desligável:** `modules.bhv = false` → nenhuma exceção; a supressão volta à cadência vanilla (o `Shutdown` restaura `SetFireRateCoef(1)` dos soldados ainda vivos); flanqueios em curso são desfeitos (reunião). `modules.esc = false` desliga o `BHV` pela dependência.
- **Enforce:** sem ternário; `ref array<ref ARC_FlankPlan>`; `ref map` inicializados; `override`; `CallLater` nenhum.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Behavior/ARC_AiBehaviorModule.c` | Lógica (casca da E1) |
| `Behavior/ARC_FlankPlan.c` | **Novo.** Plano B do flanqueio (só se a S11 mandou) |
| `Behavior/ARC_AiRead.c` | (E5) acrescenta `GetCurrentActionClass(ARC_Squad)` e `HasSmoke(IEntity)` |
| `Director/ARC_Squad.c` | Campos `SCR_AIGroup m_FlankGroup`, `float m_fNextFlankAt`, `float m_fNextSmokeAt` |
| `World/ARC_PositionFinder.c` | Método público `bool IsOnNavmesh(vector p)` que chama o `OnNavmesh` protegido (`:313`) |
| `Support/ARC_FireSupportModule.c` | Getter `bool IsTeamSquad(ARC_Squad s)` |
| `Infantry/ARC_MarkModule.c` | "Livre" também exige `s.m_FlankGroup == null` (E3, INF-04-T4) |
| `Player/ARC_BodySwapModule.c` | Nada: o `BHV` desfaz os flanqueios no `m_OnPlayerBodyChanged` |
| `Core/ARC_Resources.c` | Prefab do waypoint de fumaça (S11) e granadas de fumaça por facção, achados com `tools/rdb_lookup.py` |
| `tools/testes/F3-bhv/` | **Novo** preset |

## 2. Tarefas

## INF-05-T1 — Módulo, escolha dos esquadrões e resumo

No `Tick` (1 s):

1. Sai cedo se o jogador não tem corpo.
2. Monta a lista de esquadrões observados: líder ativo (`GetLeader()`, E1) a ≤ `OBSERVE_M` do jogador; lado permitido (`applyToAllies` para a facção do jogador, `applyToEnemies` para a outra).
3. Processa até `performance.squadsPerTick` deles por tick, em rodízio (mesmo padrão do `Director/ARC_OrderPlanner.c:326-335`).
4. Para cada um, na ordem: supressão (T2), flanqueio (T3), fumaça (T4), socorro (T5), abandono (T6). "Perto" = líder a ≤ `nearPlayerM`; só a observação do plano A do flanqueio vale além disso.
5. **Frequência por lado:** todo prazo de espera (`flankCooldownSec`, `smokeCooldownSec`) de esquadrão inimigo é dividido por `enemyFrequencyFactor`.
6. **"Visto" (`seen=`):** no começo de cada acontecimento, `!m_Core.GetVisibility().IsHidden(posição do líder, 5, false)` (`World/ARC_Visibility.c:43`), dentro do orçamento do tick; sem orçamento, `seen=?`.
7. **Resumo** (`ARC_ModuleStats`, E1): `[ARC][BHV] Summary t=<s> flanks=<n> flanksNear=<n> smokes=<n> smokesNear=<n> smokeSkipped=<n> rescues=<n> abandons=<n> suppressed=<n> costMs=<...>`.
8. Uma vez por partida: `[ARC][BHV] Plans flank=A|B smoke=EXECUTE|WAYPOINT rescue=HEAL|MOVE`.

## INF-05-T2 — Reação à supressão

Para cada esquadrão perto, para até 6 membros ativos (`ARC_Util.IsActive`):

1. `s = ARC_AiRead.GetSuppression(m)` (E5: `SCR_AIUtilityComponent` pelo `AIControlComponent`, padrão de `Support/ARC_FireSupportModule.c:477-480`, e `m_ThreatSystem.GetSuppressionMeasure()` **[doc online, versão a confirmar]**).
2. `s ≥ behavior.suppressThreshold` (0,33, o `ALERTED` vanilla): `SCR_AICombatComponent.SetFireRateCoef(behavior.suppressedFireRateCoef, false)` **[doc online]** (componente no personagem ou no agente, conforme a S11). Abaixo: `SetFireRateCoef(1, false)`. Só na **mudança** de estado (guardado num `ref map<IEntity, bool>`, limpo de nulos).
3. Média do esquadrão ≥ limiar e antes estava abaixo: log `[ARC][BHV] Suppressed squad=<id> side=ALLY|ENEMY avg=<f> dist=<m>`; contador `suppressed`.

Não mexer em `SetAISkill` (é da dificuldade, Fase 6). Não vale para o corpo do jogador (sem IA).

## INF-05-T3 — Flanqueio

**Plano A (S11 aprovou: ≥ 3 ataques com duas equipes em 10 min):** o vanilla flanqueia; o mod provoca (conhecimento pela marcação, ordens de ataque do diretor) e **registra**.

- Para cada esquadrão observado: `ARC_AiRead.GetCurrentActionClass(squad)` (`SCR_AIGroupUtilityComponent.GetCurrentAction().ClassName()`; o utilitário do grupo pelo padrão de `Command/ARC_SquadCommandModule.c:155-159`).
- Entrou em `SCR_AIAttackClusterActivity`, com as duas equipes não vazias (`GetSpecificFireteams` **[doc online]**; se a S11 não conseguiu ler as equipes, conta a atividade com `fix=? move=?`), e o último fim foi há mais de 10 s (constante `FLANK_A_MIN_GAP_SEC = 10`, para não contar oscilação): `Flank start squad=<id> side=<...> fix=<n> move=<n> dist=<m> seen=<0|1> plan=A`. Contadores `flanks` e, se `dist ≤ nearPlayerM`, `flanksNear`.
- Saiu da atividade: `Flank end squad=<id> result=REJOINED dur=<s>` (ou `WIPED` se ficou sem ativos).

**Plano B (S11 reprovou o vanilla e aprovou a divisão sem passar do teto) — `ARC_FlankPlan`:**

*Quem pode:* esquadrão perto, não excluído (ver "Regras"), a pé (`!m_Vehicle || m_bDismounted`), com ≥ `flankMinMembers` ativos, sem `m_FlankGroup`, com `agora ≥ m_fNextFlankAt`, com menos de `flankMaxConcurrent` flanqueios em curso, e com um alvo inimigo visto há menos de 10 s por algum membro (percepção, apêndice A §6; constante `SEEN_RECENT_SEC = 10`) a uma distância do líder entre `flankOffsetM` e `nearPlayerM`.

*Começo:*

1. Ponto de contorno: `alvo + perpendicular(líder → alvo) × flankOffsetM`, nos dois lados; fica o primeiro que passa em `ARC_Util.IsLand` (`Core/ARC_Util.c:150`) e `m_Core.GetPositionFinder().IsOnNavmesh` (novo, público). Nenhum passa: desiste, `m_fNextFlankAt = agora + 30`.
2. `SCR_AIGroup g` de `ARC_Resources.GROUP_BASE` por `ARC_Util.SpawnAt` (`Core/ARC_Util.c:57`), mesma facção (como o `ARC_SquadFactory` faz). **Não é IA nova: é um grupo vazio.**
3. Metade dos ativos (arredondado para baixo), **sem o líder**, passa para `g`: `squad.m_Group.RemoveAgent(agente)` + `g.AddAIEntityToGroup(personagem)` (apêndice A §4). Os soldados **continuam** em `squad.m_aMembers` (assim `FindSquadOf`, `CountAlive`, a lista e o teto não mudam).
4. Fixação: `ARC_WaypointUtil.Assign(squad, ARC_Resources.WP_SUPPRESS, alvo, 30, false)` (`Core/ARC_Resources.c:16`).
5. Contorno: `ARC_WaypointUtil.Create(WP_MOVE, ponto, 10, false)` e `Create(WP_SEARCH_DESTROY, alvo, 30, false)`, adicionados a `g` com `AddWaypoint`, guardados no `ARC_FlankPlan` (para apagar no fim).
6. `squad.m_FlankGroup = g`; `squad.m_fPlannerHoldUntil = agora + flankTimeoutSec + 10` (o planejador não reatribui).
7. Gatilho de fumaça `CROSSING` no grupo de contorno (T4), se o esquadrão estiver sob supressão.
8. Log `Flank start ... plan=B fix=<n> move=<n>`; contadores como no plano A.

*Fim (qualquer um):* o grupo de contorno ficou sem waypoint (chegou e terminou a busca) → `REJOINED`; passou `flankTimeoutSec` → `TIMEOUT`; o grupo de contorno ficou com ≤ 1 ativo → `WIPED`; e, sempre, em `m_OnPlayerBodyChanged`, `m_OnSquadRemoved` do esquadrão, `OnSkirmishEnd` e `Shutdown`.

*Reunião:* cada personagem vivo de `g` volta: `g.RemoveAgent` + `squad.m_Group.AddAIEntityToGroup`; apaga os waypoints do plano; `g.SetDeleteWhenEmpty(true)` (apêndice A §4); `squad.m_FlankGroup = null`; `m_fPlannerHoldUntil = 0`; `m_fNextFlankAt = agora + flankCooldownSec` (÷ fator para inimigos). Log `Flank end squad=<id> result=<...> dur=<s>`.

## INF-05-T4 — Fumaça

**Quem tem fumaça:** `ARC_AiRead.HasSmoke(m)` = `SCR_AICombatComponent.HasWeaponOfType(EWeaponType.WT_SMOKEGRENADE)` **[doc online]** (S11 diz se o componente fica no personagem ou no agente).

**Entrega (`QT-38`):** com `behavior.smokeSupplyIfNone`, no `m_OnSquadSpawned`: se nenhum membro tem fumaça, dar 1 granada ao líder com `TrySpawnPrefabToStorage(prefab)` **[doc online]** no inventário dele. O prefab é o da granada de fumaça da facção, achado com `python tools/rdb_lookup.py --regex "Smoke.*\.et$" --limit 50` e guardado em `ARC_Resources` por chave de facção (nunca de memória). Facção sem prefab conhecido: não dá e registra. Log `Smoke supplied squad=<id> leader=<prefab>`.

**Gatilhos** (esquadrão perto, `agora ≥ m_fNextSmokeAt`):

| Motivo | Condição | Onde a fumaça cai |
|---|---|---|
| `CROSSING` | Esquadrão em contato (alvo visto há < 10 s), média de supressão ≥ `suppressThreshold`, e o waypoint atual do grupo (ou do grupo de contorno) mudou neste tick ou no anterior e está a ≥ `smokeMinMoveM` do líder | 15 m do líder na direção do inimigo conhecido mais próximo (dentro dos 40 m do `MAX_DISTANCE_TO_TARGET_POS` vanilla) |
| `RESCUE` | O `BHV` (T5) ou o `WND` (E5) mandou socorrer e o socorrista está sob supressão | Posição do caído |

**Execução:**

- **Plano A (S11):** `SCR_AIActivitySmokeCoverFeature f = new SCR_AIActivitySmokeCoverFeature();` e `f.Execute(gu, pos, props, avoid, exclude)` com `props = new SCR_AIActivitySmokeCoverFeatureProperties()` (ou o que a S11 mostrou que precisa) e dois arrays vazios **[doc online]**.
- **Plano B (S11):** waypoint de fumaça (prefab da S11 em `ARC_Resources`) com prioridade de jogador (`ARC_WaypointUtil.Create(..., true)`), posto **na frente** da fila com `AddWaypointAt(wp, 0)` **[doc online, versão a confirmar]**; sem esse método, `Assign` do waypoint de fumaça seguido de `Append` da ordem que havia (o mesmo prefab e `m_vTarget`). `SCR_DeploySmokeCoverWaypoint.SetMaxGrenadeCount(1)` **[doc online]**.
- Sem ninguém com fumaça: não executa; contador `smokeSkipped` (`reason=noGrenade` no `DEBUG`).

Depois: `m_fNextSmokeAt = agora + smokeCooldownSec` (÷ fator para inimigos). Log `Smoke squad=<id> side=<...> reason=CROSSING|RESCUE dist=<m> seen=<0|1> plan=A|B`; contadores `smokes` e, se `dist ≤ nearPlayerM`, `smokesNear`.

## INF-05-T5 — Socorro IA → IA

Para cada membro **caído** (`ARC_WoundModule.Get().IsDowned`) de um esquadrão perto que **não** é liderado pelo jogador (o caído do esquadrão do jogador é socorrido pela ordem "Curar", INF-03-T13, e o próprio jogador pelo `WND`, E5), a cada 2 s:

1. Socorrista: o membro ativo mais próximo do **mesmo esquadrão**, a ≤ `wounds.aiReviveSearchM`, e seguro (`ARC_AiRead.GetSuppression < suppressThreshold` **ou** `!ARC_AiRead.EnemySeenWithin(m, 30, 10)`).
2. Ordem: `WP_HEAL` + `SCR_EntityWaypoint.SetEntity(caído)` (plano B da S8: `WP_MOVE` a 1,5 m) no esquadrão, e `m_fPlannerHoldUntil = agora + tempo restante do caído`.
3. Se o socorrista está sob supressão: gatilho `RESCUE` de fumaça (T4).
4. A conclusão é do `WND` (E5, INF-01-T10: soldado ativo do mesmo lado a ≤ `reviveRangeM` por `reviveHoldSec` acumulados).
5. Fim: reanimado → `Rescue done`; caído morreu ou o socorrista caiu → `Rescue abort reason=DEAD|MEDIC_DOWN`; limpa a trava.

Só com `behavior.rescueEnabled` e o `WND` ligado. Logs `[ARC][BHV] Rescue start medic=<prefab> patient=<prefab> dist=<m> squad=<id>`, `Rescue done|abort ...`; contador `rescues` (só os `done`).

## INF-05-T6 — Abandono de veículo danificado

Para cada esquadrão (qualquer lado permitido, **inclusive o do jogador**: é sobrevivência) com `m_Vehicle` e algum membro dentro (`IsInVehicle`, apêndice A §5):

1. Fora: o veículo em que o corpo do jogador está; helicópteros (`FindComponent(VehicleHelicopterSimulation)`, como `Flight/ARC_FlightModule.c:186`); veículos já marcados como abandonados por este módulo.
2. `dm = SCR_DamageManagerComponent.GetDamageManager(veh)` (apêndice A §5); `dm.GetHealthScaled() < behavior.abandonHealth` (já compila, `Flight/ARC_FlightModule.c:722`) **ou** (`abandonOnFire` e `dm.IsOnFire()` **[doc online]**).
3. Ordem: `ARC_WaypointUtil.Assign(squad, ARC_Resources.WP_GET_OUT, posição do veículo, 5, playerLeads)` e `Append(squad, ARC_Resources.WP_DEFEND, posição do veículo, 30, playerLeads)` (`Core/ARC_Resources.c:13, 19`); `m_fPlannerHoldUntil = agora + 60` (constante `ABANDON_HOLD_SEC = 60`). Com o jogador liderando, o INF volta ao Seguir depois (como no "Curar").
4. O `RefreshSquads` (`Director/ARC_DirectorModule.c:240-276`) já marca `m_bDismounted` e registra o veículo abandonado.
5. Plano B (ninguém saiu em 10 s): `GetOutVehicle(EGetOutType.TELEPORT, ...)` por membro, como `Command/ARC_SquadCommandModule.c:607`.
6. Log `Abandon vehicle=<prefab> crew=<n> health=<f> fire=<b> squad=<id>`; contador `abandons`.

`abandonHealth` (0,3) é calibrado pela S11 (vida dos veículos atingidos até a destruição); registrar o valor final.

## INF-05-T7 — Preset `F3-bhv` (`R-56`)

`tools/testes/F3-bhv/`: `LEIA.txt`; `config.patch.json` com `{"behavior": {"flankCooldownSec": 40, "smokeCooldownSec": 20}}`; `settings.patch.json` com `{"lastSetup": {"intensity": 2}}` (alta). Serve para uma sessão curta e livre em que o usuário veja os comportamentos sem roteiro. **Não** vale para o aceite da INF-05 (que é em intensidade média com os padrões).

## 3. API usada

| Chamada | Fonte |
|---|---|
| `SCR_AIGroupUtilityComponent` pelo grupo; `GetCurrentAction().ClassName()` | já compila (`Command/ARC_SquadCommandModule.c:155-159`, `Support/ARC_FireSupportModule.c:546-553`) |
| `SCR_AIUtilityComponent` pelo `AIControlComponent` | já compila (`Support/ARC_FireSupportModule.c:477-480`) |
| `AIGroup.RemoveAgent`, `SCR_AIGroup.AddAIEntityToGroup`, `SetDeleteWhenEmpty`, `AddWaypoint`, `GetLeaderEntity` | apêndice A §4 |
| `ARC_Util.SpawnAt`, `IsLand`; `ARC_WaypointUtil.Assign/Append/Create`; `WP_MOVE`, `WP_SUPPRESS`, `WP_SEARCH_DESTROY`, `WP_GET_OUT`, `WP_DEFEND`, `WP_HEAL`, `GROUP_BASE` | já compilam (`Core/ARC_Util.c:57, 150`; `Director/ARC_WaypointUtil.c`; `Core/ARC_Resources.c:9-20`) |
| `SCR_DamageManagerComponent.GetDamageManager`, `GetHealthScaled` | apêndice A §5; já compila (`Flight/ARC_FlightModule.c:722`) |
| `GetOutVehicle(EGetOutType.TELEPORT, ...)` | apêndice A §15 |
| `PerceptionComponent.GetTargetsList`, `BaseTarget` | apêndice A §6 |
| `m_ThreatSystem.GetSuppressionMeasure`, `SCR_AICombatComponent.SetFireRateCoef/HasWeaponOfType`, `EWeaponType.WT_SMOKEGRENADE` | **[doc online, versão a confirmar]** (S11) |
| `SCR_AIAttackClusterActivity`, `GetSpecificFireteams` | **[doc online, versão a confirmar]** (S11) |
| `SCR_AIActivitySmokeCoverFeature.Execute`, `SCR_AIActivitySmokeCoverFeatureProperties`, `SCR_DeploySmokeCoverWaypoint.SetMaxGrenadeCount`, `AIGroup.AddWaypointAt` | **[doc online, versão a confirmar]** (S11) |
| `TrySpawnPrefabToStorage` | **[doc online, versão a confirmar]** (S9) |
| `IsOnFire` | **[doc online, versão a confirmar]** (S11) |

## 4. Chaves de texto

Nenhuma (o `BHV` não mostra nada na tela).

## 5. Linhas de log

| Nível | Linha |
|---|---|
| INFO | `[ARC][BHV] Plans flank=A|B smoke=EXECUTE|WAYPOINT rescue=HEAL|MOVE` |
| INFO | `[ARC][BHV] Suppressed squad=<id> side=<...> avg=<f> dist=<m>` |
| INFO | `[ARC][BHV] Flank start squad=<id> side=<...> fix=<n> move=<n> dist=<m> seen=<0|1> plan=A|B` |
| INFO | `[ARC][BHV] Flank end squad=<id> result=REJOINED|TIMEOUT|WIPED dur=<s>` |
| INFO | `[ARC][BHV] Smoke squad=<id> side=<...> reason=CROSSING|RESCUE dist=<m> seen=<0|1> plan=A|B` |
| INFO | `[ARC][BHV] Smoke supplied squad=<id> leader=<prefab>` |
| INFO | `[ARC][BHV] Rescue start|done|abort medic=<...> patient=<...> dist=<m>` |
| INFO | `[ARC][BHV] Abandon vehicle=<prefab> crew=<n> health=<f> fire=<b> squad=<id>` |
| DEBUG | `[ARC][BHV] Tick squads=<n> ms=<f>` / `Smoke skipped squad=<id> reason=noGrenade|cooldown` |
| INFO | `[ARC][BHV] Summary t=... flanks= flanksNear= smokes= smokesNear= smokeSkipped= rescues= abandons= suppressed= costMs=` |

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| **INF-05 (aceite)** | último `[ARC][BHV] Summary` de uma sessão de 10 min em intensidade média, padrões | `flanksNear ≥ 3` **e** `smokesNear ≥ 3`, e o usuário não discorda. Fumaça faltando por falta de granada (`smokeSkipped` alto e `smokesNear < 3`) é desvio registrado, não falha |
| Supressão | `Suppressed ...` | ≥ 1 por sessão com combate perto |
| Flanqueio | `Flank start ...` com `seen=1` em pelo menos um | — |
| Fumaça | `Smoke ... reason=CROSSING` e `reason=RESCUE` | ao menos um de cada em sessão longa |
| Socorro IA→IA | `Rescue start` → `[ARC][WND] Revived victim=<...> by=<prefab>` | ≥ 1 |
| Abandono | `Abandon vehicle=... health=<0.3` antes da destruição do mesmo veículo | se houver veículo atingido |
| Esquadrão do jogador | nenhum `Flank start` nem `Smoke` com o id do esquadrão que o jogador lidera | sempre |
| Teto | `Health ... total=<n>/<cap>` nunca acima do teto; `alive` igual antes e depois de cada `Flank start plan=B` | sempre |
| Falas | — | desvio aceito até a Fase 6 (`D-97`) |
| Custo | `BHV Summary ... costMs ≤ 0.50` | último `Summary` |
| RNF-05 | `RNF05-sem-bhv`: nenhuma exceção | `fumaca.sh` |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E6 (IA legível)
O que mudou: perto de você (até 300 m), aliados e inimigos agora: atiram menos quando estão sob fogo
  pesado; parte do esquadrão segura o fogo enquanto a outra contorna; jogam fumaça antes de atravessar
  campo aberto e para socorrer; vão até o colega caído e o levantam; saem do blindado antes de ele
  explodir. O seu esquadrão, quando você lidera, só obedece a você (e ainda te socorre).
Experimente à vontade: jogue 10 min em intensidade média, perto de combates; se quiser ver mais vezes,
  peça o preset "F3-bhv" (intensidade alta, flanqueio e fumaça mais frequentes).
Padrões em uso (diga se quiser outro):
  - vale para os dois lados, com a mesma frequência (behavior.applyToAllies, applyToEnemies,
    enemyFrequencyFactor; 1.5 = inimigos com mais frequência)
  - esquadrão sem granada de fumaça recebe uma no líder (behavior.smokeSupplyIfNone)
  As falas da IA (rádio, "recarregando") ficam para uma fase futura.
O que o agente vai ler: o resumo do minuto (BHV Summary): flanksNear e smokesNear ≥ 3 numa sessão de
  10 min em intensidade média; cada "Flank", "Smoke", "Rescue", "Abandon".
```

## Registro de implementação

*(vazio — preencher ao concluir: plano A ou B do flanqueio e da fumaça; prefab das granadas por facção; `abandonHealth` calibrado; resultado do aceite da INF-05; quadro de evidências marcado)*
