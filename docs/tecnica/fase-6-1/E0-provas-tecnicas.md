# E0 — Provas técnicas da Fase 6.1

> **Objetivo:** confirmar no PC do usuário, pelo log, os comportamentos da engine que decidem três eventos e a inserção:
> - **S29:** se o script acha a malha de estradas da área e se um esquadrão motorizado inimigo anda por ela de uma borda à outra (e se dois andam em coluna);
> - **S30:** se o conteúdo base tem animação e ação de descida por corda;
> - **S31:** se o piloto de IA vanilla leva um helicóptero de transporte até um ponto, pousa, espera com o motor ligado, recebe o esquadrão do jogador nos assentos de carga, decola e pousa num segundo ponto;
> - **S32:** se um helicóptero "abatido" pode ficar no chão como destroço sem explodir em cadeia nem matar quem está a 15 m.
>
> **Requisitos:** ATM-03-T0a (S29), AER-11-T0a (S30), AER-11-T0b (S31), ATM-03-T0b (S32). Alimenta a E3, a E4 e a E6.
> **Decisões:** `D-139`, `D-142` (nenhum `modded`), `D-153` (a S31 cria IA pelo orçamento), `D-155`, `D-158`; `D-34`. **Riscos:** `R-125`, `R-126`.
> **Depende de:** `fase-6/E0` (a classe `ARC_MetaProbe` e o modo `debugging.metaProbe`). Roda no código de hoje: S29 usa `SpawnMotorized` (`Director/ARC_SquadFactory.c:70`), S31 usa o caminho de piloto da S18 (`fase-4-1/E0`, SEQ-02-T0c) e a porta de orçamento que existir. **Não depende** das Fases 3 a 6.
> **Ramo:** `fase-6-1`.
> **Saída:**
> - a **Tabela de decisão da E0** (§8) preenchida no "Registro de implementação";
> - as constantes `S29_PASSED`, `S31_PASSED`, `S32_MODE` no `Core/ARC_Resources.c`;
> - os GUIDs de destroço e de documento (para a E5) anotados, sempre achados pelo `python tools/rdb_lookup.py` **sem** `--all-addons`;
> - as divergências de assinatura anotadas para o apêndice A §11.
>
> **Nenhuma funcionalidade nova para o jogador.**

---

## Padrões de gosto em uso

Nenhum.

## 1. Por que esta etapa existe

Os juízes viram os caminhos de estrada, de pouso da IA e de destroço só na documentação online. Cada um muda uma etapa:
- sem API de estrada, o comboio anda por pontos entre dois setores na malha de veículos (`R-125`), e com a coluna falhando, cada veículo vai sozinho, com 30 s entre eles;
- se a IA vanilla não pousa nem espera no ponto pedido, a inserção só existe com o piloto `AER` (portão do `PHYSICS`), e sem ele fica bloqueada (`R-126`);
- se o helicóptero destruído explode em cadeia ou some, o evento usa um prefab de destroço, ou vira "tripulação isolada" sem destroço;
- a S30 só registra: a descida por corda não entra nesta fase em nenhum caso (relatório §8).

## 2. Como as provas rodam

| Prova | Como | Quem |
|---|---|---|
| S30 e a parte estática das outras | `python tools/vanilla.py ...` e `python tools/rdb_lookup.py --regex ...`, sem jogo | Agente |
| S29, S31, S32 | Automáticas, pelo `bash tools/fumaca.sh F61-E0 720 - -arcIntensity 0` (Everon, intensidade baixa, para sobrar vaga no teto), uma depois da outra: S32, S29, S31 | Agente |

Nenhuma prova grava o perfil: a sonda força `profile.file = "profile-probe.json"` (como na `fase-6/E0`). Toda IA da sonda vem pelo orçamento com reserva `PRB`, devolvida no fim.

## 3. Arquivos

| Arquivo | O que muda |
|---|---|
| `Progress/ARC_MetaProbe.c` | Quatro provas novas: `RunS29`, `RunS30`, `RunS31`, `RunS32`; `IsOn("S29")` etc. |
| `Core/ARC_Resources.c` | Constantes `S29_PASSED`, `S31_PASSED`, `S32_MODE` (`"KILL"`, `"PREFAB"`, `"NONE"`) e os GUIDs achados, depois da prova |
| `tools/testes/F61-E0/` | **Novo** preset: `LEIA.txt`; `config.patch.json` com `{"debugging": {"enabled": true, "autoStart": true, "metaProbe": "S29,S30,S31,S32"}, "profile": {"file": "profile-probe.json"}}`; `settings.patch.json` com `{"lastSetup": {"centerMode": "PLAYER", "radius": 1500.0, "intensity": 0}}` |

## 4. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `ARC_SquadFactory.SpawnMotorized`, waypoint de movimento | `Director/ARC_SquadFactory.c:70`; apêndice A §4 | Conhecida |
| `ARC_PositionFinder.FindRingSpawn`, fora da vista | `World/ARC_PositionFinder.c:95` | Conhecida |
| `SCR_BoardingEntityWaypoint.SetEntity` (embarque do esquadrão) | `Command/ARC_SquadCommandModule.c:407-424`; apêndice A §4 | Conhecida |
| `BaseCompartmentManagerComponent.GetCompartments`, tipo `CARGO` | apêndice A §5 | Conhecida |
| `SCR_TimedWaypoint.SetHoldingTime` | apêndice A §4 | Conhecida (uso com helicóptero: S31) |
| `SCR_DamageManagerComponent.SetHealthScaled` | apêndice A §5 | Conhecida (efeito num helicóptero: S32) |
| `RoadNetworkManager.GetRoadsInAABB`, `GetClosestRoad`, `BaseRoad` (pontos), como obter o gerenciador | [doc online, versão a confirmar] | S29 |
| `SCR_BoardingWaypoint`, `SCR_BoardingTimedWaypoint`, `HelipadComponent`, waypoint de pouso | [doc online, versão a confirmar] | S31 |
| Ordem de desembarque `WP_GET_OUT` | [doc online, versão a confirmar] | S31 |

**Antes de escrever cada chamada:** `python tools/vanilla.py class <classe>` e `python tools/vanilla.py grep "<método>" --limit 20`. Sem uso real, a prova registra `api=MISSING` e segue para o plano B.

## 5. Provas

## ATM-03-T0a — S29: estradas e comboio

**(a) estático.**

```bash
python tools/vanilla.py find GetRoadNetworkManager
python tools/vanilla.py class RoadNetworkManager
python tools/vanilla.py grep "GetRoadsInAABB\|GetClosestRoad" --limit 20
```

Linha no registro: `S29a manager=<caminho|MISSING> api=<OK|MISSING>`.

**(b) dinâmico.**
1. `GetRoadsInAABB` na caixa da área da escaramuça. Escolher dois pontos de estrada perto de bordas opostas da área, a ≥ 600 m do jogador e fora da vista. Log `S29b roads=<n> start=<p> end=<p> dist=<m>`. Sem dois pontos: `S29b roads=0` e a (c) usa dois centros de setores de bordas opostas (plano B).
2. Dois esquadrões motorizados inimigos pelo `SpawnMotorized`, com reserva `PRB`, 30 s um depois do outro, no ponto de início, com waypoints de movimento ao longo da estrada (um a cada ~300 m, pelos pontos da estrada; no plano B, só o ponto final).
3. A cada 2 s, para cada veículo: distância ao ponto de estrada mais perto (`GetClosestRoad`) ≤ 8 m conta "na estrada".

| Marco | Aprova se | Linha |
|---|---|---|
| chegou | o primeiro veículo a ≤ 50 m do fim em < 6 min | `S29c arrived=<b> t=<s>` |
| estrada | ≥ 70% das amostras "na estrada" | `S29d onRoad=<p>` |
| coluna | o segundo também chega, sem bater no primeiro nem ficar parado > 60 s | `S29e column=<b>` |

No fim, apaga veículos e tripulações fora da vista e devolve a reserva.

**Resultado.** `S29 PASS|FAIL roads=<n> arrived=<b> onRoad=<p> column=<b>`.
- **Escolha:** `S29_PASSED` (estrada e chegada); coluna sim/não.
- **Plano B:** sem estrada, rota por centros de setores na malha de veículos; sem coluna, cada veículo do comboio vai sozinho, com 30 s entre eles; sem chegada nem no plano B, o comboio fica fora da lista (`why=no_route`).

## AER-11-T0a — S30: descida por corda

Só estático:

```bash
python tools/rdb_lookup.py --regex "(?i)(fastrope|rope)" --limit 40
python tools/vanilla.py grep "(?i)rope" --limit 40
```

Linha `S30 anim=<n> action=<n> files=<lista curta>`. **Resultado:** só registro. A inserção usa pouso rápido em todos os casos; se houver animação **e** ação, o registro sugere a corda como refinação nova (relatório §8).

## AER-11-T0b — S31: a IA vanilla pousa, espera e leva passageiros

Roda só se a S18 da `fase-4-1/E0` estiver registrada como `PASS` (a IA voa). Sem a S18, ou com ela reprovada: `S31 SKIP reason=s18`.

**(a) estático.**

```bash
python tools/vanilla.py grep "SCR_BoardingTimedWaypoint\|SCR_BoardingWaypoint\|HelipadComponent" --limit 30
python tools/rdb_lookup.py --regex "AIWaypoint.*(Board|GetOut|Land|Timed).*\.et$" --limit 40
```

Linha `S31a waypoints=<lista>`.

**(b) dinâmico** (intensidade 0; IA pelo orçamento):
1. Helicóptero de transporte aliado (`ARC_VehicleClass.HELI_TRANSPORT` se existir no código, senão o primeiro helicóptero da facção com assentos `CARGO`) num setor aliado de fundo, fora da vista; piloto criado no assento (caminho da S18); reserva `PRB` de 1 (modo `CREW` se existir; senão a regra provisória da `D-153`).
2. Ponto A: um lugar livre a 300 m do jogador, achado pelo `ARC_LandingZoneFinder`. Waypoint de movimento até A, depois o waypoint de espera que a (a) achou (ordem de tentativa: `SCR_BoardingTimedWaypoint`, `SCR_TimedWaypoint` com `SetHoldingTime(45)`, `SCR_BoardingWaypoint`).
3. Quando a aeronave estiver no chão em A: o esquadrão do jogador recebe `SCR_BoardingEntityWaypoint.SetEntity(heli)` (molde de `Command/ARC_SquadCommandModule.c:407-424`). O jogador não precisa embarcar.
4. Depois de 45 s (ou com todos a bordo): waypoint de movimento até o ponto B, a 1 km, com zona achada pelo `ARC_LandingZoneFinder`; depois o mesmo waypoint de espera; ao tocar, ordem `WP_GET_OUT` ao esquadrão.

| Marco | Aprova se | Linha |
|---|---|---|
| pousou em A | no chão (`IsStillOnGround` ou altura < 1 m e velocidade < 1 m/s) a ≤ 40 m de A em < 180 s | `S31b landedA=<b> dist=<m> t=<s>` |
| esperou | ficou no chão ≥ 30 s, com o motor ligado | `S31c held=<s> engine=<b>` |
| embarcou | ≥ 1 membro do esquadrão em assento `CARGO` | `S31d boarded=<n>/<m>` |
| levou | pousou a ≤ 60 m de B e o esquadrão desceu | `S31e landedB=<b> getOut=<n>` |

Ao fim (ou falha em qualquer marco): o esquadrão do jogador recebe de volta a ordem anterior (o mesmo caminho do "seguir" do `INF`), a aeronave sai e é apagada fora da vista; reserva devolvida.

**Resultado.** `S31 PASS|FAIL landedA=<b> held=<s> boarded=<n> landedB=<b> waypoint=<nome>`.
- **Escolha:** `S31_PASSED`; o nome do waypoint de espera que funcionou.
- **Plano B:** piloto `AER` (sessão destacada da `fase-4/E2b` com voo até ponto da `fase-2-1/E6`), só com o portão do `PHYSICS`. Sem os dois, a E6 fica bloqueada (`R-126`).

## ATM-03-T0b — S32: destroço que fica

**(a) estático.** `python tools/rdb_lookup.py --regex "(?i)wreck" --limit 40`. Linha `S32a wreckPrefabs=<n> heli=<lista curta>`. Na mesma passada, para a E5 (documentos da caça ao oficial): `python tools/rdb_lookup.py --regex "(?i)(intel|document)" --limit 40`, linha `S32a docs=<n> pick=<prefab>` (o prefab de item que se pode pegar; sem nenhum, a E5 usa o plano B dela).

**(b) dinâmico** (fora da vista, a ≥ 600 m do jogador):
1. Modo `KILL`: helicóptero de transporte aliado criado no chão, vazio; `SetHealthScaled(0)` no gerenciador de dano dele. Dois soldados aliados criados a 15 m (reserva `PRB` de 2).
2. Por 30 s: a aeronave explodiu? Pegou fogo? Continua existindo? Os soldados vivem?
3. Se o `KILL` reprovar e houver prefab de destroço de helicóptero: modo `PREFAB`, criar o destroço e repetir 2.

| Marco | Aprova se | Linha |
|---|---|---|
| fica | a entidade existe aos 30 s | `S32b mode=<m> exists=<b>` |
| seguro | os dois soldados vivos aos 30 s | `S32c alive=<n>/2 burned=<b>` |

**Resultado.** `S32 PASS|FAIL mode=KILL|PREFAB|NONE`. **Escolha:** `S32_MODE`. **Plano B:** sem nenhum modo, o evento vira "tripulação isolada" (dois tripulantes sem destroço; o texto do anúncio muda para `evt.heli_down_nowreck`).

## 6. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Sonda liga só com a chave | Sem `debugging.metaProbe`: nenhuma linha `[ARC][PRB] S29`…`S32`; com ela: `MetaProbe start tests=S29,S30,S31,S32 profile=profile-probe.json` |
| S29 | `S29a`…`S29e`; `S29 PASS|FAIL ...` |
| S30 | `S30 anim=... action=...` |
| S31 | `S31a`…`S31e`; `S31 PASS|FAIL|SKIP ...` |
| S32 | `S32a`…`S32c`; `S32 PASS|FAIL mode=` |
| Teto | `TotalAlive` nunca acima do teto; `External reserve owner=PRB` na entrada e com `n=0` na saída |
| Nada sobra | `MetaProbe stop cleaned ai=<n> files=<n>`; o esquadrão do jogador de volta à ordem anterior |
| Perfil real intacto | data do `profile.json` igual antes e depois |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E0 (provas técnicas)
O que mudou: nada para você. O agente rodou sozinho sessões automáticas para ver se o mod acha as
  estradas e se um comboio inimigo anda nelas, se a IA do jogo pousa um helicóptero, espera e leva o seu
  esquadrão, e se um helicóptero destruído fica no chão sem matar quem está perto.
Experimente à vontade: jogue como sempre. A sonda só liga com o preset de prova.
Padrões em uso: nenhum (esta etapa só mede).
O que o agente leu: as linhas [ARC][PRB] S29 a S32. Resultado na tabela de decisão da E0.
```

## 8. Tabela de decisão da E0

*(preencher com o resultado; cada linha reescreve a etapa indicada)*

| Prova | Resultado (PASS/FAIL e números) | Escolha | Etapas reescritas |
|---|---|---|---|
| S29 estrada | | `S29_PASSED`; rota por estrada ou por centros de setores | E3 |
| S29 coluna | | comboio em coluna ou um veículo por vez, 30 s entre eles | E3 |
| S30 | | só registro (corda fica fora) | — |
| S31 | | `S31_PASSED`; waypoint de espera; `insertion.pilot = "AUTO"` resolve para `AI` ou `AER` | E6 |
| S32 | | `S32_MODE` = `KILL` / `PREFAB` / `NONE` (tripulação isolada) | E4 |

## Registro de implementação

*(vazio — preencher ao concluir: sessões usadas (data, mapa, duração); tabela de decisão; GUIDs usados e de onde vieram; divergências de assinatura)*
