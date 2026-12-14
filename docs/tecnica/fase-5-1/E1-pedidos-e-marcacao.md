# E1 — Pedidos de apoio e marcação (AER-09, primeira parte)

> **Objetivo:** criar o módulo `MSN`, que decide quando um esquadrão aliado em combate pede apoio aéreo ao jogador, escolhe o esquadrão e o alvo, mostra o pedido (texto, ícone no mapa, losango no HUD), atualiza a posição a cada 10 s e encerra o pedido quando ele expira ou é recusado pela roda T. A fumaça, o cumprimento e a recompensa são da E2.
> **Requisitos:** AER-09 (pedido, alvo, marcador, recusar ou ignorar), RNF-05. Tarefas CORE-T36 e AER-09-T1 a AER-09-T5.
> **Decisões:** `D-34`, `D-73`, `D-95`, `D-119`, `D-122`, `D-123`, `D-124`, `D-133`, `D-137`. **Riscos:** `R-99`, `R-100`. **Questões:** `QT-60`, `QT-61`.
> **Depende de:** `fase-5/E1` (registro da aeronave, eventos), `fase-3/E1` (`m_OnKillCredited`, `ARC_Util.IsActive`), `fase-4/E5` (`REQ`) no código. Moles: tabela da `00` §3.
> **Ramo:** `fase-5-1`.
> **Saída:**
> ```
> [ARC][CORE] Module initialized: MSN
> [ARC][MSN] Mission requested id=<n> squad=<nome> type=INFANTRY|VEHICLE|ANTIAIR dist=<m> dir=<NE> seen=<n>
> [ARC][MSN] Marker id=<n> pos=<snap> map=1 hud=1|0
> [ARC][MSN] Mission engaged id=<n> after=<s>
> [ARC][MSN] Mission expired id=<n> | Mission refused id=<n> | Mission failed id=<n> reason=<r>
> [ARC][MSN] No request: <motivo>                                             (DEBUG, no máximo a cada 30 s)
> [ARC][MSN] Summary t=<s> requested=<n> engaged=<n> done=<n> failed=<n> expired=<n> refused=<n> costMs=<ms>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-60` | Infantaria, veículo e antiaéreo; 90 s entre pedidos, o primeiro 60 s depois de decolar armado; texto com esquadrão, tipo, distância, direção e cor da fumaça, por 8 s; lembrete a cada 30 s | `mission.targetTypes`, `intervalSec`, `firstDelaySec`, `notifyDurationSec`, `reminderSec` |
| `QT-61` (parte do marcador) | Ícone no mapa e losango no HUD | `mission.hudMarker` |

## Regras que valem nesta etapa

- **Teto (`D-34`).** O `MSN` nunca cria IA, nunca pede onda nem desvio ao diretor e não muda o foco.
- **Posição do alvo** = última vista pelo esquadrão, arredondada a `markerSnapM` (25 m). Nunca a posição real lida por script.
- **§1.4.** O marcador não reage a acerto nem a morte: só muda quando a posição arredondada muda (a cada 10 s) e some no fim da missão.
- **Rádio (`D-140`, sabatina 9).** Se a classe `ARC_Radio` (`fase-6/E1`) já existir no código, os textos de rádio desta etapa (o pedido `msn.request`, o lembrete e os fins `msn.expired`, `msn.refused`, `msn.failed`) nascem como `ARC_Radio.Say(...)`; senão, no `Notify`, e a `fase-6/E4` os migra.
- **Só em `RUNNING`, uma missão por vez.** Fora da escaramuça, nada.
- **O `AER` não conhece o `MSN`.** O `MSN` lê `ARC_FlightModule.GetPlayerAircraft` e o registro; nada no `Flight/` cita o `MSN`.
- **Tick de 1 s.** Varredura de esquadrões em rodízio (`squadsPerTick` do diretor), sem `TraceMove`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_Config.c` | `ARC_CfgModules.msn`, `ARC_CfgLog.msn`, classe `ARC_CfgMission` e membro `mission`; `ARC_CfgReq.mission` (CORE-T36) |
| `Core/ARC_Events.c` | `ARC_AirMissionFn`, `m_OnAirMissionChanged`, enums `ARC_EAirMissionState`, `ARC_EAirTargetType` (CORE-T36) |
| `Air/ARC_AirMissionModule.c` | **Novo.** Módulo `MSN` (CORE-T36, AER-09-T1 a T5) |
| `Air/ARC_AirMission.c` | **Novo.** Estado de uma missão (id, esquadrão, tipo, posição, estado, horários) |
| `Core/ARC_Core.c` | Registro do `MSN` depois do `AAA`; getter `GetAirMission()` |
| `Air/ARC_AirThreatModule.c` | Leitura `static bool IsAntiAirSoldier(IEntity e)` (para o tipo `ANTIAIR`) |
| `Flight/ARC_FlightModule.c` | `GetPlayerAircraft` (só se a `fase-5/E5` ainda não o escreveu; mesma assinatura) |
| `UI/ARC_AirMap.c` | Ícone da missão (o contrato da `fase-5/E4`; criar aqui se ainda não existir) |
| `Infantry/ARC_MarkModule.c` | Origem `MISSION` e duração opcional (AER-09-T4) |
| `Infantry/ARC_MarkHud.c` | Losango para a origem `MISSION` |
| `UI/ARC_CommandWheelPage.c` | Entrada "Recusar pedido de apoio" (AER-09-T5) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/log.sh` | `MSN` na seção "== Resumo por módulo" |
| `tools/testes/F51-missoes/`, `tools/testes/RNF05-sem-msn/` | **Novos** presets |

## 2. Tarefas

## CORE-T36 — Configuração, evento, módulo e presets

**Configuração** (padrões do relatório §5; `Validate()` com `ARC_CfgCheck`):

| Campo | Faixa |
|---|---|
| `intervalSec` | 60–600 (a especificação pede ≥ 60) |
| `firstDelaySec` | 0–600 |
| `cooldownAfterEndSec` | 0–300 |
| `expireSec` | 30–600 |
| `maxDurationSec` | 60–1.200 |
| `maxRangeM` | 500–5.000 |
| `contactAgeSec` | 5–60 |
| `clearSec` | 10–120 |
| `contributeRangeM` | 200–3.000 |
| `contributeSec` | 5–120 |
| `groundedFailSec` | 5–120 |
| `markerSnapM` | 5–100 |
| `targetTypes` | lista separada por vírgula de `INFANTRY`, `VEHICLE`, `ANTIAIR`; valor desconhecido sai com `Warn`; lista vazia volta ao padrão |
| `smokeColor` | `RED`, `GREEN`, `YELLOW`, `WHITE` |
| `smokeOn` | `TARGET`, `SELF` |
| `notifyDurationSec` | 2–20; `reminderSec` 0–120 (0 = sem lembrete) |
| `summarySec` | 10–600 |
| `req.mission` | 0–10.000 |

`ARC_CfgModules`: `bool msn = true;` (comentário `// Fase 5.1 (AER-09, D-137)`). `ARC_CfgLog`: `string msn = "";`.

**Evento** (`D-133`), no padrão do `ARC_Events.c`:

```c
enum ARC_EAirMissionState { REQUESTED, ENGAGED, DONE, FAILED, EXPIRED, REFUSED }
enum ARC_EAirTargetType { INFANTRY, VEHICLE, ANTIAIR }
void ARC_AirMissionFn(int missionId, int state, int targetType, vector pos);
```

Invocador `m_OnAirMissionChanged`, escritor único `MSN`, disparado depois de o estado estar gravado.

**Módulo `ARC_AirMissionModule : ARC_Module`**, id `"MSN"`, tick 1,0 s, dependência dura `ESC`. Registro no core depois do `AAA`: `..., SEQ, AAA, MSN`. Getter `GetAirMission()`. `Shutdown`: missão ativa vira `FAILED reason=SHUTDOWN` (sem pagamento), marcador solto, `CallLater` removidos.

**`Summary`** a cada `summarySec`, com `costMs`. `tools/log.sh`: `MSN` na seção de resumo.

**Presets:**
- `tools/testes/F51-missoes/`: `config.patch.json` com `{"mission": {"intervalSec": 60, "firstDelaySec": 10}, "logging": {"msn": "DEBUG"}}` (o `intervalSec` não desce de 60 pela validação; o parecer pedia 30, valor que a especificação não permite); `LEIA.txt`: "decole num helicóptero armado e voe sobre a frente por 10 min".
- `tools/testes/RNF05-sem-msn/`: `{"modules": {"msn": false}}`.

**RNF-05:**

| Desligado | Comportamento | Log |
|---|---|---|
| `modules.msn = false` | Sem missões; a roda sem a entrada | `[ARC][CORE] Module disabled by config: MSN` |
| `modules.aer = false` | Sem estado da aeronave: nenhum pedido | `[ARC][MSN] No request: AER absent` (uma vez) |
| `modules.esc = false` | `MSN` descartado pela dependência | mensagem padrão |
| `MRK` ausente | Só o mapa | `[ARC][MSN] Hud marker off: MRK absent` (uma vez) |
| `REQ` ausente | Missão sem pagamento | `[ARC][MSN] Pay off: REQ absent` (uma vez, E2) |

## AER-09-T1 — Quando pedir

A cada tick, sem missão ativa, todas verdadeiras:

1. escaramuça `RUNNING`;
2. `GetPlayerAircraft(vehicle, armed, airborne)` com `armed` (`ARC_AerWeapons.HasMountedWeapons`) e `airborne` (AGL > 5 m), jogador em qualquer assento, aeronave não inutilizada;
3. tempo desde a primeira decolagem armada nesta escaramuça ≥ `firstDelaySec` (60 s); o relógio zera quando o jogador troca de aeronave;
4. tempo desde o último pedido ≥ `intervalSec` (90 s);
5. tempo desde o fim da última missão ≥ `cooldownAfterEndSec` (30 s);
6. existe um esquadrão candidato (T2).

Falhando 1–5: nada. Falhando 6: `No request: no squad in contact` (DEBUG, no máximo a cada 30 s). Sem combate, sem pedido (a ESC-05 já cuida do ritmo).

## AER-09-T2 — Quem pede e qual é o alvo

**Candidatos:** `ARC_Squad` aliados do diretor, **fora** do esquadrão comandado pelo jogador (`INF`) e dos comprados (`m_bPlayerFollower`, `D-112`), com algum membro ativo (`ARC_Util.IsActive`) que viu inimigo há menos de `contactAgeSec` (20 s), pela mesma leitura de percepção que o `ART` usa para escolher alvo (citar arquivo e linha do `ART` no registro), com o líder a até `maxRangeM` (2.000 m) do jogador. Varredura em rodízio, `squadsPerTick` por tick.

**Escolha:** o que mais inimigos vê; empate, o mais perto do jogador.

**Tipo do alvo**, entre os permitidos em `targetTypes`, nesta ordem de preferência:
1. `ANTIAIR`: algum inimigo visto é `ARC_AirThreatModule.IsAntiAirSoldier` (só com o `AAA`);
2. `VEHICLE`: algum inimigo visto é veículo ou está num veículo (classe da Fase 4, se existir; senão, qualquer veículo);
3. `INFANTRY`: o resto.

**Posição:** a última posição vista do inimigo escolhido (o do tipo), arredondada a `markerSnapM` (25 m) em X e Z. Atualizada a cada 10 s enquanto o esquadrão ainda o vê; se não vê, a posição fica.

## AER-09-T3 — Texto do pedido e lembrete

- Ao criar: estado `REQUESTED`, `m_OnAirMissionChanged(id, REQUESTED, tipo, pos)`, log `Mission requested`.
- `ARC_Notify` por `notifyDurationSec` (8 s): `msn.request` com o nome do esquadrão (o nome de exibição que o mod já usa, do roster da INF-06 ou do `ARC_Squad`), o tipo (`msn.type_infantry`, `msn.type_vehicle`, `msn.type_antiair`), a distância arredondada a 50 m, a direção em 8 pontos e a cor da fumaça (`msn.color_<cor>`; com `smokeOn = "SELF"`, `msn.request_self`). Sem fumaça possível (E0), sem a parte da cor (`msn.request_nosmoke`).
- **Lembrete** a cada `reminderSec` (30 s) enquanto `REQUESTED`: `msn.reminder` (curto, 3 s), com a distância atual.

## AER-09-T4 — Marcador no mapa e no HUD

- **Mapa:** `ARC_AirMap` desenha o ícone da missão na posição arredondada (com o filtro do minimapa do `ARC_EnemyIntel`). Some no fim da missão.
- **HUD (com `hudMarker` e o `MRK` presente):** o `MRK` ganha duas pequenas mudanças, sem efeito para quem já o chama:
  - origem nova `MISSION` no enum de origem: **só desenha** (losango), sem compartilhar com esquadrões, sem foco e sem anúncio (pula INF-04-T4 e T5);
  - parâmetro opcional `float durationSec = -1` no `Mark` (−1 = a duração da configuração, como hoje) e método `void Release(ARC_Mark mark)`.
  O `MSN` chama `Mark(null, pos, MISSION, maxDurationSec + expireSec)` ao criar; quando a posição arredondada muda, `Release` e `Mark` de novo; no fim, `Release`.
- Log `Marker id pos map hud` a cada mudança.

## AER-09-T5 — Engajar, expirar, recusar e falhas básicas

**Máquina de estados desta etapa:**

| De | Para | Quando |
|---|---|---|
| `REQUESTED` | `ENGAGED` | aeronave do jogador a até `contributeRangeM` (800 m) da posição |
| `REQUESTED` | `EXPIRED` | `expireSec` (120 s) sem engajar |
| `REQUESTED` ou `ENGAGED` | `REFUSED` | entrada da roda |
| `REQUESTED` ou `ENGAGED` | `FAILED` | esquadrão que pediu sem membro ativo (`REQUESTER_GONE`); fim da escaramuça (`SKIRMISH_END`); `maxDurationSec` (300 s) depois de engajar (`TIMEOUT`) |

As outras falhas e o `DONE` são da E2. Toda troca: evento, log, `ARC_Notify` curto (`msn.expired`, `msn.refused`, `msn.failed`), marcador solto, relógio do `cooldownAfterEndSec` começa. **Nenhuma penalidade.**

**Roda T:** `ARC_CommandWheelPage.BuildEntries` (menu `MAIN`) e a roda só de apoio (jogador não líder, `fase-4-1/E1` SEQ-03-T1) ganham a entrada `msn.wheel_refuse` ("Recusar pedido de apoio") **só** com missão `REQUESTED` ou `ENGAGED`. Escolher chama `ARC_AirMissionModule.Get().Refuse()` e fecha a roda. No assento do piloto com sessão de voo a roda não abre (`D-119`): ali, ignorar basta. Sem tecla nova.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `ARC_FlightModule.GetPlayerAircraft`, `ARC_AerWeapons.HasMountedWeapons` | `fase-5/E1`, `fase-5/E5` |
| Percepção do esquadrão | a leitura do `ART` (arquivo e linha no registro) |
| `ARC_Util.IsActive` | `fase-3/E1` |
| `ARC_MarkModule.Mark`, `Release` | `fase-3/E3` (com a mudança do T4) |
| Roda T | `UI/ARC_CommandWheelPage.c` (`fase-4-1/E1` SEQ-03-T1) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `msn.request` | Esquadrão %1 pede apoio aéreo: %2 a %3 m, %4. Fumaça %5. | Squad %1 requests air support: %2 at %3 m, %4. %5 smoke. |
| `msn.request_self` | Esquadrão %1 pede apoio aéreo: %2 a %3 m, %4. Nossa posição: fumaça %5. | Squad %1 requests air support: %2 at %3 m, %4. Our position: %5 smoke. |
| `msn.request_nosmoke` | Esquadrão %1 pede apoio aéreo: %2 a %3 m, %4. | Squad %1 requests air support: %2 at %3 m, %4. |
| `msn.reminder` | Apoio aéreo pedido: %1 m, %2 | Air support requested: %1 m, %2 |
| `msn.type_infantry` / `msn.type_vehicle` / `msn.type_antiair` | infantaria / veículo / antiaéreo | infantry / vehicle / anti-air |
| `msn.color_red` / `_green` / `_yellow` / `_white` | vermelha / verde / amarela / branca | red / green / yellow / white |
| `msn.expired` | Pedido de apoio expirou | Support request expired |
| `msn.refused` | Pedido de apoio recusado | Support request declined |
| `msn.failed` | Missão de apoio encerrada | Support mission ended |
| `msn.wheel_refuse` | Recusar pedido de apoio | Decline support request |

## 5. Critério → evidência no log

| Critério (AER-09) | Evidência | Como conferir |
|---|---|---|
| Pedido só com aeronave armada no ar e combate | `Mission requested` só depois de `firstDelaySec`, com ≥ `intervalSec` entre pedidos | preset `F51-missoes` |
| Quem pede | `squad=` nunca o comandado nem o comprado (conferir pelo roster) | registro |
| Tipo e posição | `type=` coerente; `Marker pos=` múltiplo de 25 | `grep "MSN\]"` |
| Marcador não segue ninguém | `Marker` só a cada ≥ 10 s e só quando a posição arredondada muda | idem |
| Ignorar e recusar | `Mission expired` 120 s depois sem engajar; `Mission refused` pela roda | sessão livre |
| Sem IA nova | contagem do diretor igual com e sem `MSN` | `bash tools/log.sh` |
| Desligável | `RNF05-sem-msn` sem exceção | `bash tools/fumaca.sh RNF05-sem-msn 120` |
| Custo | `MSN Summary costMs` ≤ 0,05 | `bash tools/log.sh` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5.1 / E1 (pedidos de apoio aéreo)
O que mudou: voando um helicóptero armado sobre a frente, de tempos em tempos um esquadrão aliado em combate
  pede apoio: um texto diz quem, o quê, a que distância e em que direção, e aparecem um ícone no mapa e um
  losango no HUD. Ainda não há fumaça nem recompensa (próxima entrega). Se não quiser ir, recuse pela roda T
  ou ignore: o pedido expira em 2 min.
Experimente à vontade: com o preset F51-missoes, decole armado e voe sobre a frente por 10 min.
Padrões em uso: infantaria, veículo e antiaéreo; 90 s entre pedidos, o primeiro 60 s depois de decolar
  armado; texto por 8 s e lembrete a cada 30 s (QT-60, mission.*); mapa e losango no HUD (QT-61, mission.hudMarker).
O que o agente vai ler: "Mission requested/engaged/expired/refused/failed", "Marker", "Summary" do MSN.
```

## Registro de implementação

*(vazio — preencher ao concluir: leitura de percepção usada (arquivo e linha); nome de exibição do esquadrão; mudança no `MRK`; quadro de evidências marcado)*
