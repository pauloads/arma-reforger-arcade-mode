# E6 — Inserção por helicóptero (AER-11)

> **Objetivo:** no F6, na categoria "Apoios", a linha "Inserção por helicóptero". Com o jogador num setor aliado e sem inimigo a 200 m, um helicóptero de transporte aliado chega e pousa perto dele; ele e o esquadrão embarcam; ele marca o destino no mapa; o helicóptero voa evitando setores inimigos, avisa se a zona de pouso estiver sob fogo, pousa rápido no ponto livre mais perto do destino, espera o jogador descer e vai embora. O jogador é **passageiro**: nunca pilota essa aeronave pelo mod.
> **Requisitos:** AER-11 (inserção por helicóptero). Tarefas CORE-T44, AER-11-T1 a AER-11-T6.
> **Decisões:** `D-155` (inserção e guardas), `D-156` (`ARC_SupportHeli`), `D-153` (`CREW`), `D-157` (sem tecla nova), `D-113` (nenhuma IA pilota a aeronave **do jogador**; aeronave de apoio pode ter tripulação de IA pelo orçamento), `D-114` (revista: "sem o jogador no assento do piloto"), `D-126` (revista: apoio nunca entra no registro), `D-34`, `D-162`. **Riscos:** `R-126`, `R-127`, `R-128`, `R-129`.
> **Depende de:** `fase-4-1/E5` (`ARC_SupportGunship`, `FindAirSpawn`, reserva por dono), `fase-5/E1` (`ARC_AircraftRegistry`), `fase-6/E1` (`ARC_MatchRules`, `ARC_Radio`) no código; **e** um piloto: `S31_PASSED = true` (piloto de IA) **ou** o portão do `PHYSICS` aprovado pela `fase-2/E0` e `StartFlyTo` da `fase-2-1/E6` no código (piloto `AER`). Sem nenhum dos dois: registrar "bloqueada: sem piloto" e parar. **Mole:** `FRT` (setor aliado, rota), `REQ` (a linha do F6), `ARC_MapPick` (S6).
> **Ramo:** `fase-6-1`.
> **Saída:**
> ```
> [ARC][INS] Insertion refused why=not_allied_sector|enemy_near|cooldown|busy|no_heli|no_pilot|no_budget|no_req|rules_off
> [ARC][INS] Insertion requested heli=<prefab> pilot=AI|AER crew=<n> from=<x,z> lz=<x,z>
> [ARC][INS] Insertion pickup landed t=<s> dist=<m>
> [ARC][INS] Insertion boarded player=<b> squad=<n>/<m> t=<s>
> [ARC][INS] Insertion destination pos=<x,z> source=MAP|MARKER route=<setores> avoided=<n>
> [ARC][INS] Insertion lz hot enemies=<n> -> alt=<x,z>
> [ARC][INS] Insertion landed dist=<m> ground=<s>
> [ARC][INS] Insertion ended reason=DONE|pilot_taken|shot_down|player_not_boarded|skirmish_end|lost
> [ARC][INS] Summary n=<pedidos> done=<n> refused=<n> costMs=<ms>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-73` | Pedido pelo F6, grátis, recarga de 180 s, uma por vez; só num setor aliado sem inimigo a 200 m; espera o embarque até 45 s; destino por clique no mapa (S6), senão o marcador do jogador; pouso rápido de até 5 s no destino; espera o jogador descer até 30 s | `insertion.*` |

## Regras que valem nesta etapa

- **O jogador nunca pilota pelo mod (`D-113`, `D-155`).** Com a aeronave em `ARC_FlightModule.IsDetachedOn(v)` ou com piloto de IA do `INS`: nenhuma sessão `AER` abre nela, nenhuma tecla `ARC_Aer*` age e o ciclo de assentos (U/Y, `ARC_SeatSwitcher`) fica desligado. Se o jogador sentar no piloto pelo vanilla, a inserção acaba com `pilot_taken` e o voo passa a ser dele (sem IA no assento).
- **Fora do registro (`D-126` revista).** A aeronave entra em `ARC_AircraftRegistry.ExcludeSupport(v)` antes de qualquer tripulante; dano simplificado, descida controlada, rearme e despistadores do `AER` não valem nela, mesmo com o jogador a bordo.
- **Teto (`D-34`, `D-153`).** A tripulação passa por `AllowedSquadSize(f, n, CREW)` com `SetExternalReserve("INS", n)` antes; a reserva cai quando os tripulantes somem. O esquadrão do jogador não muda de dono nem de conta.
- **§1.4.** A inserção não paga nada nem conta abate; o rádio da inserção fala de rota e pouso, nunca de abates.
- **Nenhuma tecla nova (`D-157`).** Pedido pelo F6; destino pelo mapa (camada 9430); descida pela tecla vanilla de sair do veículo.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Insertion/ARC_InsertionModule.c` | **Novo.** Módulo `INS` (tick 0,5 s, depende de `ESC`), máquina de estados, pedido, recarga, `Summary` (CORE-T44, AER-11-T1, T4, T5, T6) |
| `Config/ARC_CfgEvents.c` | `ARC_CfgInsertion` com as chaves da §5 e faixas (CORE-T44) |
| `Streak/ARC_SupportHeli.c` | Roteiro `INSERT` (AER-11-T2). Se a `fase-4-1/E5` foi codificada sem esta classe, **extrair aqui** (`D-156`) |
| `Streak/ARC_SupportGunship.c` (Fase 4.1) | Só se houver extração: passa a usar `ARC_SupportHeli` (roteiro `ORBIT`) |
| `Flight/ARC_DetachedFlight.c` (Fase 4 E2b) | Modo novo `StartRoute(vehicle, points, altitudeAgl)` (AER-11-T3, só com piloto `AER`) |
| `Flight/ARC_FlightModule.c`, `Flight/ARC_SeatSwitcher.c` | Guarda `IsDetachedOn` também para o roteiro `INSERT` com piloto de IA (`IsSupportAircraft(v)`) (AER-11-T6) |
| `Flight/ARC_AircraftRegistry.c` (Fase 5) | `ExcludeSupport(v)` e `IsSupportAircraft(v)`, se a `fase-4-1/E5` corrigida ainda não os criou (AER-11-T2) |
| `Economy/ARC_ReqShopProvider.c`, `Economy/ARC_ReqCatalog.c`, `Economy/ARC_RequisitionModule.c` | Linha "Inserção por helicóptero" na categoria "Apoios" do F6, no molde da `fase-4-1/E1` (REQ-02-T9, T10) (AER-11-T1) |
| `UI/ARC_InsertionMap.c` | **Novo.** Escolha do destino, camada 9430, molde do `ARC_MapPick` (AER-11-T4) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F61-insercao/`, `RNF05-sem-ins/` | **Novos** presets (CORE-T44, AER-11-T6) |

## 2. Tarefas

## CORE-T44 — Módulo, configuração e RNF-05

1. `ARC_InsertionModule : ARC_Module`, id `INS`, `GetTickInterval() = 0.5`, dependência `ESC`. Registrado depois de `EVT` (`D-141`). Desligado (`modules.ins = false`): a linha do F6 não aparece; nenhuma linha `[ARC][INS]` além de `Module ... disabled`.
2. `ARC_CfgInsertion` com as chaves da §5 e as faixas: `cooldownSec` 0–1800, `enemyBlockM` 50–500, `boardMaxSec` 15–120, `groundMaxSec` 2–20, `waitPlayerMaxSec` 10–120, `lzHotM` 50–400, `lzSearchM` 50–400, `cost` 0–5000, `pilot` em `AUTO|AI|AER`, `destination` em `AUTO|MAP|MARKER`. Fora da faixa: `Warn "Config insertion.<k> clamped"`.
3. `Summary` a cada `summarySec`: `n= done= refused= costMs=`.
4. Preset `RNF05-sem-ins`: `modules.ins = false`; sessão de 10 min sem erro.

## AER-11-T1 — Pedido

1. **Linha no F6.** `REQ` mostra "Inserção por helicóptero" em "Apoios" com o custo `insertion.cost` (padrão 0, "grátis") e o estado ("pronta", "em recarga 1:20", "em curso"). Comprar chama `ARC_InsertionModule.Request(out string why)`; recusada, o `REQ` não cobra e mostra `ins.refused_<why>`. Sem `REQ`: `Insertion refused why=no_req` uma vez no início, e a inserção fica indisponível (`D-162`).
2. **`Request`** recusa, na ordem:
   - `rules_off`: `!ARC_MatchRules.m_bInsertionAllowed` (sobrevivência);
   - `busy`: já há inserção em curso;
   - `cooldown`: `Now < m_fLastEndAt + cooldownSec`;
   - `not_allied_sector`: com `FRT`, o setor do jogador não é da facção dele; sem `FRT`, o jogador a mais de 300 m do surgimento aliado;
   - `enemy_near`: um inimigo vivo conhecido (percepção, molde da E1) a ≤ `enemyBlockM` do jogador;
   - `no_pilot`: `ResolvePilot()` devolve nada (AER-11-T3);
   - `no_heli`: o `ARC_ContentCatalog` não tem helicóptero de transporte da facção (o mesmo filtro do REQ-02 para aeronaves, com assentos de carga ≥ tamanho do esquadrão do jogador + 1);
   - `no_budget`: `AllowedSquadSize(f, n, CREW) < n`.
3. Aceita: `Insertion requested ...` e `Say(SECTOR, "ins.requested", ...)` ("QG: helicóptero a caminho, aguarde na zona de pouso").

## AER-11-T2 — `ARC_SupportHeli`, roteiro `INSERT`

1. **Extração (`D-156`).** Se `grep -rn "class ARC_SupportHeli" ArcadeSkirmish/scripts` não achar nada, extrair do `ARC_SupportGunship` a parte comum (criação no `FindAirSpawn`, tripulação, reserva por dono, piloto, saída fora da vista, limpeza, `pilot_taken`, `shot_down`) para `Streak/ARC_SupportHeli.c` com roteiro `ORBIT`, e refazer o quadro "Critério → evidência" da `fase-4-1/E5` como regressão (`R-128`). Registrar.
2. **Roteiro `INSERT`.** `ARC_SupportHeli.Start(owner = "INS", faction, prefab, pilotMode, script = INSERT, out why)`:
   - lugar por `ARC_ReqSpawner.FindAirSpawn` (heliponto ou fundo aliado); sem lugar: `no_heli`;
   - `ARC_AircraftRegistry.ExcludeSupport(v)` **antes** de pôr gente;
   - tripulação: piloto de IA (se `AI`) mais tripulantes de porta que o prefab peça como `PILOT` ou `GUNNER` ocupados no vanilla; `n` = esse total; `SetExternalReserve("INS", n)` e `SpawnOwnedSquad("INS", HELI_CREW, f, pos, n, pos, CREW)` (E1);
   - falha no meio: apaga o que criou, `SetExternalReserve("INS", 0)`, `why = "spawn_failed"`.
3. `IsSupportAircraft(v)` verdadeiro enquanto a aeronave existir, mesmo depois de `pilot_taken` (a aeronave nunca volta ao registro).

## AER-11-T3 — Piloto

1. **`ResolvePilot()`** com `insertion.pilot`:
   - `AUTO`: `AI` se `S18_PASSED && S31_PASSED`; senão `AER` se `flight.autopilotActuator == "PHYSICS"` aprovado e `ARC_DetachedFlight.StartRoute` existe; senão nada (`no_pilot`);
   - `AI` ou `AER` forçados: o mesmo teste só daquele caminho.
2. **IA** (molde da S31, `fase-6-1/E0`): waypoint de movimento até o ponto, depois o waypoint de espera que a S31 registrou (pouso com motor ligado), depois `SCR_BoardingEntityWaypoint` para o esquadrão do jogador (AER-11-T4), depois movimento até cada ponto da rota e pouso no destino; ordem `WP_GET_OUT` só ao esquadrão do jogador (a tripulação fica).
3. **`AER`** (sem IA no piloto, `D-113`): `ARC_DetachedFlight.StartRoute(v, points, altitudeAgl)`, modo novo:
   - para cada ponto, `m_Guide.StartFlyTo(p)` (`fase-2-1/E6`) até a menos de 80 m; no último, `LandNow("route_end")` (`fase-4/E2b`);
   - no pouso de embarque, `LandNow` e espera no chão com o motor ligado; volta a voar com `StartFlyTo` do primeiro ponto da rota;
   - `Release("pilot_taken")` e `Release("destroyed")` como na E2b.
   - O `oldBody` do `Start` é nulo (o jogador nunca pilotou); a E2b aceita nulo só neste modo. Registrar se a guia precisar de trecho nivelado (`StartLevel`) antes.

## AER-11-T4 — Embarque e destino

1. **Zona de embarque.** Ponto livre a ≤ `lzSearchM` do jogador pelo `ARC_LandingZoneFinder` que já existe (`Flight/ARC_LandingZoneFinder.c`: `Start(origin, radius, vehicle, rotorRadius)`, `Step(budget, maxSlopeDeg)` em passos a cada tick do `INS`, `IsDone`/`IsFailed`/`GetResult`). Falhou: o próprio ponto do jogador. Marcador fixo no `ARC_EventMap` (id fixo da inserção, ícone de pouso).
2. **Pouso de embarque.** `Insertion pickup landed` quando no chão a ≤ 40 m do ponto. Ordem de embarque ao esquadrão do jogador por `SCR_BoardingEntityWaypoint` (assentos `CARGO`). Conta `boarded` pelos ocupantes `CARGO`.
3. **Prazo.** Decola quando o jogador está a bordo e todo o esquadrão vivo embarcou, ou `boardMaxSec` depois do pouso com o jogador a bordo (quem ficou, fica). Sem o jogador a bordo em `boardMaxSec`: `ended reason=player_not_boarded`.
4. **Destino.** `destination = AUTO`: com `ARC_MapPick` (S6) aprovado, abre o `ARC_InsertionMap` assim que o jogador embarca ("Clique no destino"); um clique fixa o destino. Sem S6, `MARKER`, ou o mapa fechado sem clique em 20 s: a posição do marcador do jogador no mapa (`ARC_MapMarkers.GetPlayerMarker`, `World/ARC_MapMarkers.c:10`); sem marcador, `ins.no_destination` e o helicóptero espera no chão até `boardMaxSec` antes de `ended reason=lost`. `Insertion destination ... source=`.

## AER-11-T5 — Rota, zona quente, pouso e saída

1. **Rota.** Busca em largura na grade de setores (`ARC_SectorGrid`) do setor de embarque ao do destino, sem passar por setor de dono inimigo; os pontos são os centros dos setores, mais o destino. Sem caminho sem inimigo, ou sem `FRT`: linha reta. `route=<setores> avoided=<n>`. Altitude de cruzeiro `flight.*` do destacado ou a da S31.
2. **Zona quente.** A 600 m do destino, conta inimigos conhecidos a ≤ `lzHotM` do ponto: ≥ 1 → `Say(THREAT, "ins.lz_hot", ...)` e procura ponto livre a 150–300 m do destino no lado oposto aos inimigos (`ARC_LandingZoneFinder` com origem deslocada); `Insertion lz hot ... -> alt=`. Sem alternativa, pousa no destino mesmo.
3. **Pouso rápido.** Ponto achado de novo pelo `ARC_LandingZoneFinder` a ≤ `lzSearchM` do destino (falhou: o destino). No chão no máximo `groundMaxSec` antes de abrir a saída; `WP_GET_OUT` ao esquadrão; `Say(SECTOR, "ins.landed", ...)`. O helicóptero espera até `waitPlayerMaxSec` o jogador descer; descido (ou o prazo acabado), decola. Com o jogador ainda a bordo no prazo: decola com ele e volta ao ponto de embarque (`ended reason=DONE` só quando ele descer; o jogador desce na próxima parada).
4. **Saída.** Rumo ao ponto de criação; fora da vista do jogador e a > 800 m dele, ou 60 s depois disso, apaga aeronave e tripulação e `SetExternalReserve("INS", 0)` (molde do `done` da `fase-4-1/E5`). Recarga começa em `ended`.

## AER-11-T6 — Guardas, fins e conferência

1. **Guardas.** `ARC_FlightModule`: `IsDetachedOn(v) || ARC_AircraftRegistry.IsSupportAircraft(v)` → nenhuma sessão abre, nenhuma tecla `ARC_Aer*` age (log DEBUG `Session refused vehicle=support`). `ARC_SeatSwitcher`: o ciclo de assentos (U/Y) fica desligado nessa aeronave (log DEBUG `Seat cycle refused vehicle=support`).
2. **Fins.**

| Motivo | Gatilho | Efeito |
|---|---|---|
| `DONE` | jogador desceu no destino | saída normal, recarga |
| `pilot_taken` | o jogador sentou no piloto pelo vanilla (IA morta ou destacado) | `Release("pilot_taken")` no `AER`; o apoio acaba; a aeronave fica com o jogador, **fora do registro**; tripulantes vivos ficam como sobra do `INS` até morrerem ou sumirem fora da vista |
| `shot_down` | aeronave destruída | sobras como na `fase-4-1/E5`; `Say(THREAT, "ins.shot_down", ...)` |
| `player_not_boarded` | AER-11-T4.3 | saída normal, recarga |
| `skirmish_end` | `DECIDED` ou `OnSkirmishDetached` | sem rádio; apaga fora da vista; com o jogador a bordo, pousa no ponto livre mais perto antes |
| `lost` | sem destino, aeronave presa (sem avanço de 50 m em 60 s no ar) | saída normal |

3. **Preset `F61-insercao`:** área pequena, `insertion.cooldownSec = 30`, `events.firstSec = 1800` (sem eventos no caminho), `profile.file = "profile-test.json"`.

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `ARC_SupportHeli`, `FindAirSpawn`, reserva por dono | `fase-4-1/E5`, `fase-4/E6` | Conhecida pelo documento; código a conferir no portão |
| `ARC_DetachedFlight` (`Start`, `LandNow`, `Release`), `IsDetachedOn` | `fase-4/E2b` | Conhecida pelo documento |
| `StartFlyTo` | `fase-2-1/E6` | Conhecida pelo documento |
| `ARC_LandingZoneFinder`, `ARC_MapMarkers.GetPlayerMarker` | `Flight/ARC_LandingZoneFinder.c:32-57`, `World/ARC_MapMarkers.c:10` | No código |
| `ExcludeSupport`, `IsSupportAircraft` | `fase-5/E1` corrigida (relatório §7) | Nova se faltar |
| Waypoint de espera e `SCR_BoardingEntityWaypoint`, `WP_GET_OUT` | S31 | [doc online, versão a confirmar] até a E0 |
| Assentos `CARGO`, ocupantes | `fase-4-1/E5`, S31 | Conhecida pela S31 |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `req.item_insertion` | Inserção por helicóptero | Helicopter insertion |
| `ins.requested` | QG: helicóptero a caminho. Aguarde na zona de pouso marcada. | HQ: helicopter inbound. Wait at the marked landing zone. |
| `ins.pick_destination` | Clique no destino da inserção. | Click the insertion destination. |
| `ins.no_destination` | Marque um destino no mapa. | Mark a destination on the map. |
| `ins.lz_hot` | Piloto: zona de pouso quente, desviando! | Pilot: hot LZ, diverting! |
| `ins.landed` | Piloto: no chão, desembarquem! | Pilot: on the ground, get out! |
| `ins.shot_down` | QG: perdemos o helicóptero de inserção! | HQ: we lost the insertion helicopter! |
| `ins.refused_<why>` | (uma por motivo da AER-11-T1) "Inserção indisponível: …" | "Insertion unavailable: …" |

## 5. Configuração

```
insertion:  pilot="AUTO", cost=0, cooldownSec=180, enemyBlockM=200, boardMaxSec=45,
            groundMaxSec=5, waitPlayerMaxSec=30, lzHotM=150, lzSearchM=150, destination="AUTO",
            summarySec=60
modules:    ins=true
logging:    ins=""
```

## 6. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Módulo e RNF-05 | `Module initialized: INS`; com `RNF05-sem-ins`, nenhuma linha `[ARC][INS]` e nenhum erro |
| Recusas | `Insertion refused why=` para cada motivo provocado (setor inimigo, inimigo perto, recarga) |
| Pedido e teto | `Insertion requested ... pilot= crew=`; `Owned squad owner=INS ... mode=CREW`; `Health ... total` ≤ teto |
| Embarque | `pickup landed` → `boarded player=1 squad=<n>/<m>` em ≤ `boardMaxSec` |
| Destino e rota | `destination ... source=MAP` (com S6) ou `MARKER`; `route=` sem setor inimigo quando há caminho |
| Zona quente | `lz hot enemies=<n> -> alt=` quando provocado |
| Pouso rápido | `landed ... ground=<s>` com `s ≤ groundMaxSec + 1` |
| Jogador passageiro | Nenhuma `[ARC][AER] Session start` com o veículo de apoio; `Seat cycle refused vehicle=support` ao tentar U/Y |
| Fora do registro | Nenhuma linha `[ARC][AER]` de dano, descida ou despistador para o veículo de apoio |
| Fins | `ended reason=DONE`; `pilot_taken` e `shot_down` quando acontecerem; depois `SetExternalReserve` a 0 (`[ARC][ESC] External reserve owner=INS n=0`) |
| Sem ganho | Nenhum `Points +` nem `Kill credited` com origem `INS` |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E6 (inserção por helicóptero)
O que mudou: no F6, "Apoios", a linha "Inserção por helicóptero". Num setor seu e sem inimigo por perto,
  um helicóptero pousa perto de você; embarque com o esquadrão, clique o destino no mapa (ou use o seu
  marcador), e ele leva vocês desviando de setores inimigos. Você é passageiro: as teclas de voo não
  agem nele. Se sentar no piloto, o voo é seu e a inserção acaba.
Experimente à vontade: o preset F61-insercao tem recarga de 30 s.
Padrões em uso: QT-73. Troque em insertion.*.
Piloto em uso: <IA do jogo / piloto automático do mod>, conforme a prova automática.
O que o agente vai ler: Insertion requested/boarded/destination/landed/ended.
Pergunta: o pouso foi perto o bastante? A espera para embarcar e para descer ficou boa?
```

## Registro de implementação

*(vazio — preencher ao concluir: piloto resolvido e por quê; se houve extração do `ARC_SupportHeli` e o resultado da regressão da `fase-4-1/E5`; se o `StartRoute` precisou de `StartLevel`; ou "bloqueada: sem piloto", com o resultado da S31 e do portão do `PHYSICS`)*
