# E0 — Provas técnicas automáticas da Fase 4.1

> **Objetivo:** confirmar no PC do usuário, pelo log e sem pedir nada a ele, os três comportamentos que decidem o desenho dos apoios:
> - **S16:** uma granada de morteiro criada pelo script cai e explode, por um de três modos;
> - **S17:** uma caixa criada pelo script cai do céu, a fumaça colorida funciona, e o arsenal da facção dá munição sem custo de suprimentos;
> - **S18:** a IA vanilla voa um helicóptero nesta versão do jogo.
>
> **Requisitos:** SEQ-02-T0a (S16), SEQ-02-T0b (S17), SEQ-02-T0c (S18). Alimenta a E2, a E3 e a E5.
> **Decisões:** `D-102`, `D-113`, `D-118`; `D-34` (a S18 cria IA pelo orçamento). **Riscos:** `R-78`, `R-79`.
> **Depende de:** a sonda `ARC_BattleProbe` da `fase-4/E0` (CORE-T20). Pode rodar no ramo `fase-4`, na mesma sessão da E0 da Fase 4. **Não depende** da Fase 3 nem de nenhuma etapa da Fase 4.
> **Ramo:** `fase-4` ou `fase-4-1`. Registre qual.
> **Saída:**
> - a **Tabela de decisão da E0** (§8) preenchida no "Registro de implementação";
> - `seq.barrageMode`, `seq.supplyMode` e `seq.gunshipPilot` com o padrão decidido;
> - as divergências de assinatura anotadas para o apêndice A §11.
>
> **Nenhuma funcionalidade nova para o jogador.**

---

## Padrões de gosto em uso

Nenhum. A `QT-50` (caixa que cai ou fumaça) depende da S17: se ela reprovar a queda, o padrão passa a `"GROUND_SMOKE"` sem perguntar.

## 1. Por que esta etapa existe

Na S5 da Fase 1.2, uma entidade criada pelo script ficou parada no ar: granadas e caixas não caíram (relatório da sabatina 7, achado 3; `R-78`). Os apoios da 4.1 dependem de três coisas que a documentação online sugere, mas que ninguém viu funcionar nesta versão:

| Pergunta | Prova | Etapa que depende |
|---|---|---|
| Uma granada HE do morteiro, criada pelo script, cai e explode? Com que instigador? | S16 | E3 |
| Uma caixa de arsenal cai do céu? Uma granada de fumaça colorida solta fumaça? O arsenal dá munição sem suprimentos? | S17 | E2 |
| Um piloto de IA vanilla decola, voa até um ponto e orbita? | S18 | E5 |

## 2. Como as provas rodam (sem o usuário)

1. O agente compila e roda `bash tools/fumaca.sh F41-E0 420 - -arcIntensity 0` (Everon, intensidade baixa, para sobrar vaga no teto para a S18).
2. Repete em Arland: `bash tools/fumaca.sh F41-E0 420 arland -arcIntensity 0`.
3. Se uma prova não juntar amostra (por exemplo, nenhum ponto livre), repete com 600 s e registra.
4. Lê o log com `grep -a "\[ARC\]\[PRB\]" "$L/script.log"` e preenche a §8.

Com `tools/jogar.bat` sem o preset, a sonda **não age**.

## 3. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_BattleProbe.c` | Três provas novas: `RunS16`, `RunS17`, `RunS18`. `IsOn("S16")` etc. Ordem: S17, S16, S18 |
| `Core/ARC_Resources.c` | Só se a S16 ou a S17 precisarem de um prefab que não se lê do catálogo (prefab de explosão no modo `EXPLOSION`; granada de fumaça). Sempre por `python tools/rdb_lookup.py`, nunca de memória |
| `tools/testes/F41-E0/` | **Novo.** `LEIA.txt`; `config.patch.json` com `{"debugging": {"enabled": true, "autoStart": true, "battleProbe": "S16,S17,S18"}, "logging": {"level": "INFO"}}`; `settings.patch.json` com `{"lastSetup": {"centerMode": "PLAYER", "radius": 1500.0, "intensity": 0}}` |

**Ponto de prova.** S16 e S17 usam um ponto em setor inimigo da fronteira:
- a mais de 150 m de qualquer aliado e do jogador;
- com terreno plano (`ARC_LandingZoneFinder.SlopeAt` < 10°), fora d'água.

Sem ponto assim, `S16 SKIP no_point`. As granadas da S16 podem matar inimigos; isso é desejado (amostra do instigador).

**IA da S18** (`D-34`):
- passa por `AllowedSquadSize(playerFaction, 3, ARC_EBudgetMode.PURCHASE)`, se a Fase 4 E1 já estiver no código; senão, por `AllowedSquadSize(f, 3, PLAYER_REINFORCEMENT)`;
  - **regra provisória (`D-153`, sabatina 9):** com o piso `squadSizeMin`, um pedido de 3 por esses modos sempre recebe 0. Por isso a sonda pede `max(n, squadSizeMin)` por `PURCHASE`, cria só `n` e reserva só `n`. Se o modo `CREW` já existir no código (`fase-4-1/E1`), use `AllowedSquadSize(playerFaction, 3, ARC_EBudgetMode.CREW)`;
- fica com a reserva `SetExternalReserve("PRB", 3)` até o fim da prova;
- sem vaga: `S18 SKIP no_budget`, e a prova repete em intensidade 0 num raio menor.

## 4. API usada

**Já no apêndice A ou já compilando no mod:**
- `SCR_MortarComponent` e `GetAmmoResourceName(SCR_EAIArtilleryAmmoType.HIGH_EXPLOSIVE)` (`Support/ARC_FireSupportModule.c:375`);
- `DebugSimulatedShell` (`:1097`, molde de granada simulada);
- caixas candidatas da facção (`BoxCandidates`, `:226`), `IsArsenalUsingSupplies` (`:272-276`);
- `GetGame().SpawnEntityPrefab`, `ARC_Util.DeleteEntity`;
- `BaseWorld.GetSurfaceY`;
- `SCR_AIGroup`, `AddAIEntityToGroup`, waypoints pelo `ARC_WaypointUtil`;
- `HelicopterControllerComponent`, `PilotCompartmentSlot`, `ARC_SeatSwitcher.GetSlots` e `GetDoorGuns`.

**[doc online, versão a confirmar]** (parecer A §H4, §H8, §H9; parecer B §H). Antes de escrever, `python tools/vanilla.py find <Nome>`:

| Classe | Membro | Prova |
|---|---|---|
| `ProjectileMoveComponent` | `Launch(vector direction, vector parentVelocity, float initSpeedCoef, IEntity projectileEntity, IEntity gunner, IEntity parentEntity, IEntity lockedTarget, IEntity weaponComponent)` (ordem e tipos a confirmar) | S16 (`LAUNCH`) |
| `BaseTriggerComponent` | `OnUserTriggerOverrideInstigator(IEntity owner, notnull Instigator instigator)` ou o nome que o índice mostrar | S16 (`TRIGGER`), S17(b) |
| `Instigator` | `CreateInstigator(IEntity)` | S16 |
| `Physics` | `GetPhysics()`, `SetActive(...)`, `EnableGravity(bool)`, `SetVelocity(vector)` | S17(a) |
| `SCR_ArsenalComponent` | `SetResourceTypeEnabled(...)`, ou o caminho do E11 (`IsArsenalUsingSupplies`) | S17(c) |
| `AIWaypoint` para aeronave | prefabs `AIWaypoint_Move` com altura, e algum de órbita/patrulha de helicóptero, se existir (`python tools/rdb_lookup.py --regex "AIWaypoint.*Heli\|Orbit"`) | S18 |
| Árvores de comportamento de piloto | `python tools/vanilla.py grep "Helicopter" --glob "*.bt" --limit 30` | S18 |

Se o compilador recusar um nome, ajustar pela assinatura do índice, registrar a divergência e seguir. Se a classe não existir, o modo reprova com `API_MISSING`.

## 5. Tarefas

## SEQ-02-T0a — S16: a granada criada pelo script cai e explode

**Prefab.** A granada HE do morteiro da facção do jogador, lida como o ART lê (`:375`). Sem morteiro no catálogo da facção: prefab por constante de facção em `ARC_Resources.c` (`R-78`), via `rdb_lookup.py`. Log `S16 shell=<prefab> source=CATALOG|CONST`.

Três modos, um depois do outro, com 15 s entre eles, no ponto de prova:

| Modo | O que a sonda faz | Aprova se | Linha |
|---|---|---|---|
| `LAUNCH` | Cria a granada a `barrageDropHeightM` (250 m) sobre o ponto e chama `ProjectileMoveComponent.Launch` com direção (0, −1, 0), o jogador como atirador e velocidade inicial da granada | em até 15 s, a entidade some (explodiu) com a última altura conhecida a menos de 5 m do chão | `S16a mode=LAUNCH fell=<b> exploded=<b> t=<s> lastAgl=<m>` |
| `TRIGGER` | Cria a granada a 1 m do chão e chama o gatilho com o jogador como instigador | a entidade some em até 3 s | `S16b mode=TRIGGER exploded=<b> t=<s>` |
| `EXPLOSION` | Cria o prefab de explosão do projétil (ou o de constante) no chão | a entidade de explosão aparece e some, sem erro | `S16c mode=EXPLOSION ok=<b>` |

**(d) instigador.** Nos 10 s depois de cada explosão, cada morte num raio de 25 m é anotada com o instigador que o `m_OnEntityDestroyed` trouxe, se a Fase 3 estiver no código. Linha `S16d mode=<m> deaths=<n> instigatorIsPlayer=<n>`. Sem amostra, `NO_SAMPLE`: não reprova, porque o crédito `SUPPORT` (`D-118`) vale por área e tempo, não pelo instigador.

**Resultado.** `S16 PASS|FAIL mode=<o primeiro modo que passou, na ordem LAUNCH, TRIGGER, EXPLOSION>`.
- **Escolha:** `seq.barrageMode` com o padrão desse modo.
- **Plano B:** nenhum modo passa. A barragem não entra na 4.1. O item "Barragem" some da roda e da loja, com log `Barrage disabled: S16 failed`. O registro leva o desvio ao usuário.

## SEQ-02-T0b — S17: caixa que cai, fumaça, arsenal sem suprimentos

| Item | O que a sonda faz | Aprova se | Linha |
|---|---|---|---|
| (a) queda | Cria uma caixa de arsenal da facção (a primeira de `BoxCandidates`) a 60 m sobre o ponto. Se em 2 s a altura não mudou, tenta ativar a física (`SetActive`, `EnableGravity(true)`, `SetVelocity((0, −1, 0))`) | em até 20 s a caixa está a menos de 1 m do chão, inteira | `S17a fell=<b> t=<s> physicsFix=<b>` |
| (b) fumaça | Cria uma granada de fumaça colorida da facção (catálogo de itens ou constante em `ARC_Resources.c`) a 1 m do chão e aciona pelo gatilho, como no `TRIGGER` da S16 | a entidade de efeito de fumaça aparece; nenhum erro | `S17b smoke=<prefab> ok=<b>` |
| (c) arsenal sem suprimentos | Na caixa da (a), ou numa criada no chão, aplica o caminho do E11 (arsenal sem custo) e lê `IsArsenalUsingSupplies` | `false` depois do ajuste; o arsenal lista ao menos um carregador da arma principal da facção | `S17c supplies=<b> mags=<n>` |

**Resultado.** `S17 PASS|FAIL drop=<b> smoke=<b> noSupplies=<b>`.
- **Escolha:**
  - `seq.supplyMode = "DROP"` se (a) passou;
  - senão, `"GROUND_SMOKE"`, se (b) passou;
  - senão, `"GROUND"`: valor novo e sem gosto, só caixa no chão, com o ponto marcado no mapa por 20 s.
- **Plano B de (c):** se a caixa insiste em cobrar suprimentos, a caixa de suprimentos fica igual à do ART (com suprimentos cheios), e o registro anota.

## SEQ-02-T0c — S18: a IA vanilla voa helicóptero

**(a) estático.** Antes de rodar:

```bash
python tools/vanilla.py grep "Helicopter" --glob "*.bt" --limit 30
python tools/vanilla.py grep "PilotCompartment" --glob "*AI*" --limit 30
python tools/rdb_lookup.py --regex "AIWaypoint.*\.et$" --limit 60
```

Linha no registro: `S18a behaviorTrees=<n> heliWaypoints=<lista>`. Sem árvore de piloto de helicóptero no índice, a (b) roda mesmo assim, mas a expectativa é `FAIL`.

**(b) dinâmico** (intensidade 0; IA pelo orçamento, §3):
1. Num setor aliado de fundo, a ≥ 300 m da frente e fora da vista: o helicóptero armado da facção, se houver (`ARC_VehicleClass.HELI_ARMED`, Fase 4 E5); senão, o de transporte.
2. Um grupo da facção com piloto e, se houver lugar, dois artilheiros de porta, criados direto nos assentos (o mesmo caminho do `SeatGunner` do ART, `:503`).
3. Waypoint de movimento a 500 m, na direção da frente, a 150 m de altura, se o waypoint aceitar altura.

| Marco | Aprova se | Linha |
|---|---|---|
| decolou | altura sobre o chão > 20 m em até 60 s | `S18b takeoff=<b> t=<s>` |
| voou | andou > 200 m em XZ em até 120 s | `S18c moved=<m> t=<s>` |
| manteve | ficou acima de 30 m por 60 s depois de chegar, sem bater | `S18d hold=<b> crashed=<b>` |

No fim, apaga helicóptero e tripulação fora da vista e devolve a reserva (`SetExternalReserve("PRB", 0)`).

**Resultado.** `S18 PASS|FAIL takeoff=<b> moved=<m> hold=<b>`.
- **Escolha:** `seq.gunshipPilot = "AUTO"` resolve para `AI` se passou e para `AER` se reprovou (`D-113`).
- **Plano B:** com `AER`, a E5 depende também da `fase-4/E2b` (sessão destacada). Sem as duas, o helicóptero não existe, e o 10º abate segue a `QT-52`.

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| Sonda ligada só com o preset | `[ARC][PRB] BattleProbe on: S16,S17,S18` só nas sessões do `fumaca.sh` | nenhuma nas sessões do usuário |
| S16 | `S16a`…`S16d`; `S16 PASS|FAIL mode=` | §5 |
| S17 | `S17a`…`S17c`; `S17 PASS|FAIL drop= smoke= noSupplies=` | §5 |
| S18 | `S18a` (registro); `S18b`…`S18d`; `S18 PASS|FAIL` | §5 |
| Teto | `TotalAlive` nunca acima do teto; `External reserve owner=PRB` na entrada e com `n=0` na saída | — |
| Sem sobra | nenhuma entidade da sonda depois do `Reset` (`Health ... chars` volta ao nível de antes) | — |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E0 (provas técnicas)
O que mudou: nada para você. O agente rodou sozinho sessões automáticas (fumaca.sh) em Everon e Arland
  para ver se uma granada de morteiro criada pelo mod cai e explode, se uma caixa cai do céu, se a
  fumaça colorida funciona e se a IA do jogo consegue pilotar um helicóptero.
Experimente à vontade: jogue como sempre. A sonda só liga com o preset de prova.
Padrões em uso: nenhum (esta etapa só mede).
O que o agente leu: as linhas [ARC][PRB] S16, S17 e S18. Resultado na tabela de decisão da E0.
Pergunta, se houver: <só se a barragem ou o helicóptero ficaram sem caminho>.
```

## 8. Tabela de decisão da E0

*(preencher com o resultado; cada linha reescreve a etapa indicada)*

| Prova | Resultado (PASS/FAIL e números) | Escolha | Etapas reescritas |
|---|---|---|---|
| S16 granada | | `seq.barrageMode` = `LAUNCH` / `TRIGGER` / `EXPLOSION` / barragem fora | E3 |
| S17(a) queda | | `seq.supplyMode` = `DROP` / `GROUND_SMOKE` / `GROUND` | E2 |
| S17(c) arsenal | | sem suprimentos / suprimentos cheios | E2 |
| S18 piloto | | `seq.gunshipPilot` `AUTO` → `AI` / `AER` | E5 |

## Registro de implementação

*(vazio — preencher ao concluir: ramo usado; tabela de decisão; prefabs usados e de onde vieram; divergências de assinatura)*
