# E4 — Rearme e reparo automáticos (AER-10)

> **Objetivo:** pousar e parar a aeronave numa área aliada de rearme enche combustível, munição, foguetes e despistadores em 10 s e conserta a barra em 20 s, ao mesmo tempo, sem tecla. As áreas aparecem no mapa; com a barra baixa, um aviso diz onde fica a mais próxima.
> **Requisitos:** AER-10 (critérios de aceite). Tarefas AER-10-T1 a AER-10-T6.
> **Decisões:** `D-122`, `D-124`, `D-128`, `D-132`, `D-134`. **Riscos:** `R-97`, `R-98`. **Questão:** `QT-59`.
> **Depende de:** E2; E0 linha S24 (itens que valem, helipontos por mapa). **Moles:** `FRT` (Fase 4 E3: dono do setor), `REQ` (Fase 4 E5 e E6: ponto de surgimento de aeronaves e custo). Sem elas, ver a tabela da `00` §3.
> **Ramo:** `fase-5`.
> **Saída:**
> ```
> [ARC][AER] Rearm zones n=<n> helipads=<h> spawn=<s> req=<r>
> [ARC][AER] Rearm start zone=<tipo>:<idx> id=<id> bar=<b> fuel=<f>
> [ARC][AER] Rearm paused reason=MOVING|AIRBORNE|ENEMY_NEAR|LEFT_ZONE
> [ARC][AER] Rearm supply done id=<id> fuel=<f> weapons=<n> rockets=<n> flares=<n> skipped=<itens>
> [ARC][AER] Rearm health done id=<id> bar=1.00 zones=<n>
> [ARC][AER] Rearm refused id=<id> reason=UNUSABLE|NO_FUNDS
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-59` | Helipontos em setor aliado, ponto de surgimento aliado e ponto de surgimento das aeronaves da loja; raio 25 m; suprimentos em 10 s e barra em 20 s, em paralelo, com barra de progresso; grátis; ícone no mapa sempre; aviso abaixo de 50% | `flight.rearm.radiusM`, `useHelipads`, `useAlliedSpawn`, `useReqSpawn`, `supplySec`, `healthSec`, `parallel`, `cost`, `mapIcons`, `notifyBelowHealth` |

## Regras que valem nesta etapa

- **Só aeronave, só na escaramuça, com o jogador a bordo** (`D-124`, `D-132`). Veículo terrestre nunca (§1.4; a F9 herdada continua sendo o que é).
- **Nenhuma tecla. F9 continua reservada** (`D-132`).
- **Inutilizada não se conserta** (`D-128`). Ocupantes não são curados (a cura é da Fase 3/INF).
- **Item que a S24 reprovar sai com log**, nunca com gambiarra: `Rearm item disabled <item> reason=S24`.
- **Lista de armas só pelo `ARC_AerWeapons.CollectMountedWeapons`** (`D-122`).
- **2 Hz.** Nenhuma consulta por quadro; nenhum `TraceMove`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_RearmService.c` | Áreas, condições, progresso, aplicação, custo, aviso (AER-10-T1 a T5) |
| `Flight/ARC_FlightModule.c` | `m_Rearm.Update(state, dt)` a 2 Hz no `AircraftPath`; `OnSkirmishStart/End` repassados ao serviço |
| `Flight/ARC_AircraftState.c` | `m_fRearmSupply`, `m_fRearmHealth` (já da E1), `m_iRearmZone`, `m_bRearmPaid` |
| `UI/ARC_AirMap.c` | **Novo.** Ícones das áreas no mapa (camada 9410) (AER-10-T6) |
| `UI/ARC_AircraftHud.c` | Barra de progresso (AER-10-T6) |
| `Flight/ARC_Countermeasures.c` | `Refill(state)` (cargas ao máximo; o resto é da E6) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## AER-10-T1 — Áreas de rearme

`ARC_RearmService.BuildZones()`, no `OnSkirmishStart`, a cada mudança de dono de setor (evento da `FRT`, se existir) e a cada 30 s:

| Tipo | Fonte | Condição |
|---|---|---|
| `HELIPAD` | helipontos do mapa (como a S24 os achou: classe, componente ou nome de prefab, registrados na tabela da E0) | `useHelipads`; o setor do heliponto é do lado do jogador (`FRT`; sem ela, a grade estática da `D-05`) |
| `SPAWN` | ponto de surgimento aliado do `TRC` | `useAlliedSpawn`; sempre existe (`R-98`) |
| `REQ` | ponto de surgimento de aeronaves do `REQ` (Fase 4) | `useReqSpawn` e `REQ` presente; nenhum veículo de serviço é criado |

- Cada área é um centro e o raio `radiusM` (25 m). Áreas a menos de `radiusM` uma da outra viram uma só.
- Log `Rearm zones n helipads spawn req` quando a lista muda.
- **Com o core ausente** (`flight.scope = "ANYWHERE"` fora da escaramuça): nenhuma área (`D-124`).

## AER-10-T2 — Condições e progresso

`ARC_RearmService.Update(state, dt)` a 2 Hz:

1. Jogador a bordo (qualquer assento), escaramuça `RUNNING`, `flight.rearm.enabled`.
2. Aeronave dentro de uma área (distância 2D ao centro ≤ `radiusM`).
3. No chão (`IsStillOnGround`) e velocidade < `maxSpeedMs` (1 m/s).
4. Nenhum inimigo **ativo** a `enemyBlockM` (100 m): pela lista de esquadrões inimigos do diretor (posição dos membros vivos, `ARC_Util.IsActive` se existir, senão `IsAlive`), sem varredura física. 0 desliga o teste.
5. Aeronave não inutilizada (senão `Rearm refused reason=UNUSABLE`, uma vez por pouso).
6. Custo (T5) permite começar.

Com tudo verdadeiro: `m_fRearmSupply += dt / supplySec` e `m_fRearmHealth += dt / healthSec` (com `parallel = false`, a barra só começa depois dos suprimentos). Log `Rearm start` na primeira passagem.

- Condição 3 ou 4 falhou: **pausa** (o progresso fica; log `Rearm paused reason`).
- Saiu da área ou decolou: **zera** o progresso (log `paused reason=LEFT_ZONE|AIRBORNE`).
- Item que já está cheio não conta tempo: com tanque, armas e cargas cheios, `m_fRearmSupply` vai direto a 1; com a barra em 1 e as zonas vanilla inteiras, `m_fRearmHealth` vai direto a 1.

## AER-10-T3 — Suprimentos (ao chegar a 1)

Cada item pelo que a S24 aprovou (registro da E0). Item reprovado sai com log `Rearm item disabled`.

| Item | Como | Fonte |
|---|---|---|
| Combustível | para cada nó de `FuelManagerComponent.GetFuelNodesList`, `SetFuel(GetMaxFuel())` | S24; molde `CLD_RIS.c:1299-1355` (citar a linha exata) |
| Munição | para cada arma de `ARC_AerWeapons.CollectMountedWeapons(vehicle)`, recarregar todos os carregadores pelo caminho que a S24 aprovou | S24 |
| Foguetes | para cada `RocketEjectorMuzzleComponent`, `ReloadNextBarrel` até `CanReloadNextBarrel()` ser falso | S24 |
| Despistadores | `ARC_Countermeasures.Refill(state)`: cargas = `flight.flares.charges` | código do mod |

Log `Rearm supply done ... skipped=<itens>`. Notificação `aer.rearm_supply_done` (uma vez).

## AER-10-T4 — Reparo (ao chegar a 1)

1. `state.m_fBar = 1`; `UpdateBands` (E2) volta a `NORMAL`: limpa a fonte `DAMAGE`, apaga a fumaça. **Subir de faixa não toca som** (E2-T2).
2. Zonas vanilla: o caminho de conserto que a S24 aprovou (`HealHitZones` ou `SetHealthScaled(1)` em cada zona, rotor incluído; `UpdateRotorState` depois de consertar o rotor, se a S24 mostrar que precisa).
3. Se o motor estava marcado em falha sem estar inutilizado (caso raro: falha abaixo de 8 m e pouso antes de parar), `m_bEngineFailed = false` e a chance de partida restaurada.
4. Log `Rearm health done`; notificação `aer.rearm_health_done`.

Com `simplifiedHeliDamage = false`: só o passo 2 (a barra é a vanilla).

## AER-10-T5 — Custo

- `cost = 0` (padrão): grátis.
- `cost > 0` e `REQ` presente: antes de começar, o saldo precisa cobrir o custo (getter de leitura do `REQ`); senão `Rearm refused reason=NO_FUNDS` e `aer.rearm_no_funds` (uma vez por pouso). Ao terminar os suprimentos, `TrySpend(cost, ...)` com o motivo de serviço que o `REQ` já tem; se falhar ali, o serviço fica feito e o log registra `Warn` (o jogador não perde o que recebeu).
- `cost > 0` sem `REQ`: grátis, log INFO uma vez `Rearm cost ignored: REQ absent`.
- Cobrança uma vez por pouso (`m_bRearmPaid`).

## AER-10-T6 — Mapa, progresso e aviso

- **`ARC_AirMap`** (camada 9410): com `mapIcons`, um ícone por área quando o mapa abre. Seguir o molde de desenho no mapa que o mod já tem (o desenho de setores da `fase-4/E3` ou os marcadores do `ART`), citando arquivo e linha; sem molde no código, procurar o vanilla (`python tools/vanilla.py grep "SCR_MapEntity" --glob "*Marker*" --limit 20`) e citar. Rótulo `aer.rearm_zone`.
- **Progresso** no `ARC_AircraftHud`: com o serviço em curso, "REARME ####------" e "REPARO ##--------" (rótulos `aer.hud_rearm`, `aer.hud_repair`), centro embaixo; some ao terminar ou sair.
- **Aviso** abaixo de `notifyBelowHealth` (50%), com a área mais próxima a até `notifyRangeM` (1.000 m): `aer.rearm_hint` com distância arredondada a 50 m e rumo em 8 pontos cardeais. Uma vez por entrada de faixa; nunca durante a descida da E3.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `FuelManagerComponent.GetFuelNodesList`, `BaseFuelNode.SetFuel`, `GetMaxFuel` | **[doc online]**; S24; `CLD_RIS.c:1299-1355` |
| `RocketEjectorMuzzleComponent.CanReloadNextBarrel`, `ReloadNextBarrel` | **[doc online]**; S24 |
| `HealHitZones` / `SetHealthScaled`, `UpdateRotorState` | **[doc online]**; S24 |
| `ARC_AerWeapons.CollectMountedWeapons` | E1 |
| `TrySpend` do `REQ` | `fase-4/E5` |
| Desenho no mapa | molde existente no mod; ou vanilla citado |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `aer.rearm_zone` | Rearme | Rearm |
| `aer.hud_rearm` | REARME | REARM |
| `aer.hud_repair` | REPARO | REPAIR |
| `aer.rearm_supply_done` | Aeronave reabastecida e rearmada | Aircraft refueled and rearmed |
| `aer.rearm_health_done` | Aeronave reparada | Aircraft repaired |
| `aer.rearm_no_funds` | Pontos insuficientes para o rearme | Not enough points to rearm |
| `aer.rearm_hint` | Área de rearme a %1 m, %2 | Rearm area %1 m, %2 |

(Os pontos cardeais usam as chaves que o mod já tem para rumo; se não houver, `dir.n`, `dir.ne`, ... `dir.nw` em pt_br e en.)

## 5. Critério → evidência no log

| Critério (AER-10) | Evidência | Como conferir |
|---|---|---|
| Áreas existem em todo mapa | `Rearm zones n>=1` em Everon e em Arland | `grep "Rearm zones"` |
| Pousar e parar rearma sem tecla | `Rearm start` → `Rearm supply done` ~10 s depois → `Rearm health done` ~20 s depois do início | `grep "Rearm"` (preset `F5-dano` ajuda: barra a 70%) |
| Pausa com inimigo perto ou em movimento | `Rearm paused reason=ENEMY_NEAR|MOVING` | sessão livre |
| Inutilizada recusa | `Rearm refused reason=UNUSABLE` | depois de uma descida da E3 |
| Itens reprovados | `Rearm item disabled <item> reason=S24` (se houver) | registro da etapa |
| Nenhuma tecla | nenhuma ação nova no `.conf`; F9 sem mudança | `git diff` do `.conf` |
| Custo | sem `REQ` ou `cost = 0`: nenhuma linha de gasto | `grep "Spend"` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E4 (rearme e reparo automáticos)
O que mudou: pouse e pare numa área de rearme aliada (helipontos do seu lado, seu ponto de surgimento e o ponto
  das aeronaves da loja): em 10 s a aeronave enche combustível, munição, foguetes e despistadores, e em 20 s a
  barra volta a 100%, sem apertar nada. As áreas aparecem no mapa; com a barra abaixo de 50%, um aviso diz
  onde fica a mais perto.
Experimente à vontade: gaste munição, leve dano, pouse num heliponto; tente com inimigo perto.
Padrões em uso: helipontos, surgimento aliado e ponto da loja, raio 25 m; 10 s e 20 s em paralelo; grátis;
  ícone sempre e aviso abaixo de 50% (QT-59, flight.rearm.*).
O que o agente vai ler: "Rearm zones", "Rearm start/paused/supply done/health done/refused".
```

## Registro de implementação

*(vazio — preencher ao concluir: como os helipontos foram achados por mapa; itens que valem e os que saíram; molde de mapa usado (arquivo e linha); quadro de evidências marcado)*
