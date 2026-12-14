# E2 — Fumaça, cumprimento e recompensa (AER-09, segunda parte)

> **Objetivo:** completar a missão de apoio: fumaça colorida marcando o alvo quando o jogador engaja, regra única de cumprimento ("o esquadrão ficou 30 s sem ver inimigo e o jogador contribuiu"), as falhas que faltam e o pagamento de 750 PR pelo `REQ`.
> **Requisitos:** AER-09 (fumaça, cumprida ou falha, recompensa), §1.4 da especificação. Tarefas AER-09-T6 a AER-09-T10 e REQ-01-T7.
> **Decisões:** `D-34`, `D-106`, `D-108`, `D-111`, `D-120`, `D-133`, `D-137`. **Riscos:** `R-100`. **Questões:** `QT-61`, `QT-62`.
> **Depende de:** E1; E0 (tabela de decisão da fumaça). Moles: `BHV` (`fase-3/E6`), S17b (`fase-4-1/E0`), estado `DECIDED` da Fase 4.
> **Ramo:** `fase-5-1`.
> **Saída:**
> ```
> [ARC][MSN] Smoke id=<n> by=BHV|SCRIPT|NONE color=<c> at=TARGET|SELF dist=<m>
> [ARC][MSN] Contribution id=<n> kind=KILL|PRESENCE reason=<motivo do crédito> t=<s>
> [ARC][MSN] Mission done id=<n> clearSec=30 contrib=KILL|PRESENCE after=<s>
> [ARC][MSN] Mission failed id=<n> reason=NO_CONTRIBUTION|PLAYER_LEFT|GROUNDED|AIRCRAFT_LOST|DECIDED
> [ARC][REQ] Earn reason=MISSION pts=750 total=<n>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-61` (parte da fumaça) | Fumaça vermelha no alvo | `mission.smokeColor = "RED"`, `mission.smokeOn = "TARGET"` |
| `QT-62` | "+750 PR · Missão cumprida" por 4 s, só quando o esquadrão confirma "sem ameaça" | `mission.notifyDone = true`, `req.mission = 750` |

## Regras que valem nesta etapa

- **§1.4 (`D-111`, `R-100`).** O fim da missão sai por **uma regra só**, "sem ameaça há `clearSec`", nunca por "alvo destruído". Assim o aviso sai no mínimo 30 s depois do último inimigo visto, nunca no quadro de uma explosão. Nenhum texto de abate; o marcador não reage à morte do alvo.
- **Rádio (`D-140`, sabatina 9).** Se a classe `ARC_Radio` (`fase-6/E1`) já existir no código, os textos de rádio desta etapa (`msn.request_nosmoke`, `msn.done` sem `REQ`, `msn.failed`) nascem como `ARC_Radio.Say(...)`; senão, no `Notify`, e a `fase-6/E4` os migra.
- **O `MSN` não chama o `REQ`.** Ele dispara `m_OnAirMissionChanged(DONE)`; o `REQ` assina e paga (`Earn` é `protected`, `D-108`).
- **Teto (`D-34`).** A fumaça é jogada por quem já existe ou criada como objeto; nunca um soldado.
- **Morteiro nunca** (`D-137`): a fumaça não gasta estoque do `ART`.
- **Falha sem penalidade.**

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Air/ARC_AirMissionModule.c` | Fumaça, contribuição, cumprimento, falhas (AER-09-T6 a T9) |
| `Behavior/ARC_BehaviorModule.c` (Fase 3, `BHV`) | Método público `bool RequestSmoke(ARC_Squad squad, vector pos, string reason)` (AER-09-T6) |
| `Economy/ARC_RequisitionModule.c` (Fase 4; nome da `fase-4/E1` e do `01` §3) | Assina `m_OnAirMissionChanged`; paga `MISSION` (REQ-01-T7) |
| `Core/ARC_Resources.c` | Prefabs da E0 (já) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## AER-09-T6 — Fumaça

**Quando:** uma vez ao passar a `ENGAGED`; de novo a cada 90 s enquanto `ENGAGED` (a fumaça vanilla dura cerca de 1 min).

**Onde:** `smokeOn = "TARGET"` → na posição da missão (arredondada); `"SELF"` → 15 m à frente do líder do esquadrão que pediu, na direção do alvo.

**Como (ordem da E0):**
1. **`BHV`**: só se o ponto estiver a até 40 m de um membro ativo do esquadrão que pediu (o alcance de arremesso vanilla, `MAX_DISTANCE_TO_TARGET_POS`, `fase-3/E6` INF-05-T4). `RequestSmoke(squad, pos, "MISSION")`: o caminho do INF-05-T4 (`Execute` ou waypoint, conforme a S11), **ignorando** o prazo de espera do `BHV`. Se o líder não tem granada da cor pedida e há prefab dela (E0), dar uma ao líder antes, pelo mesmo `TrySpawnPrefabToStorage` do INF-05-T4. Com `smokeOn = "SELF"` este caminho é o normal.
2. **Script (S17b)**: para o alvo distante (o caso comum com `TARGET`) ou com o caminho 1 falhando: criar a granada de fumaça da cor (prefab da E0) a 1 m do chão no ponto e acionar pelo gatilho, exatamente como a S17b fez. Sem S17b aprovada, este caminho não existe.
3. **Nenhuma**: `Smoke ... by=NONE` e o texto da E1 já saiu sem a cor (`msn.request_nosmoke`).

Log `Smoke id by color at dist`. Cor real diferente da pedida (sem prefab dela): o log mostra a real, e o texto usou a real (E1).

## AER-09-T7 — Contribuição do jogador

A missão guarda `m_bContributed` e `m_eContribKind`. Conta como contribuição:

- **Abate (`KILL`):** um `m_OnKillCredited` creditado ao jogador (qualquer motivo: arma da aeronave, `SUPPORT`, `ART`, a pé) cuja vítima era membro do esquadrão inimigo do alvo (o `ARC_Squad` do inimigo escolhido no T2 da E1), ou estava a até 100 m da posição da missão quando morreu (alvo sem esquadrão conhecido, como um veículo vazio);
- **Presença (`PRESENCE`):** `contributeSec` (20 s) somados com a aeronave do jogador no ar a até `contributeRangeM` (800 m) da posição.

Log `Contribution` na primeira vez. A contribuição não gera aviso nenhum (§1.4).

## AER-09-T8 — Cumprimento ("sem ameaça")

A cada tick, com a missão `ENGAGED`:

1. `lastSeen` = o maior "visto há" entre os membros ativos do esquadrão que pediu (a mesma leitura de percepção da E1);
2. se `agora − lastSeen ≥ clearSec` (30 s):
   - com contribuição → `DONE`: evento `m_OnAirMissionChanged(id, DONE, tipo, pos)`, log `Mission done ... after`;
   - sem contribuição → `FAILED reason=NO_CONTRIBUTION`.
3. Marcador solto, relógio do `cooldownAfterEndSec`.

"Alvo eliminado" não é gatilho separado: eliminado o alvo, o esquadrão para de vê-lo e a regra fecha 30 s depois. Isso cumpre o texto da especificação ("eliminado ou sem ameaça") sem virar confirmação de abate.

**Conferência §1.4 no registro:** em cada `Mission done`, a diferença entre o último `[ARC][CORE] Kill credited` de uma vítima do alvo e o `Mission done` é ≥ `clearSec`. Anotar os casos.

## AER-09-T9 — Falhas que faltam

| Motivo | Quando |
|---|---|
| `PLAYER_LEFT` | jogador fora de qualquer assento da aeronave por mais de `groundedFailSec` (30 s) |
| `GROUNDED` | aeronave no chão (AGL ≤ 5 m) por mais de `groundedFailSec` (pousar para rearmar e voltar em menos de 30 s não falha) |
| `AIRCRAFT_LOST` | aeronave destruída, ou inutilizada (`m_bUnusable` do registro da `fase-5`) |
| `DECIDED` | a escaramuça foi decidida (Fase 4), se esse estado existir |

Mais as da E1 (`REQUESTER_GONE`, `SKIRMISH_END`, `TIMEOUT`). Toda falha: evento, log, `msn.failed`, sem pagamento, sem penalidade.

## AER-09-T10 — Avisos e `Summary`

- `DONE` com `notifyDone`: o aviso é o do `REQ` (REQ-01-T7), "+750 PR · Missão cumprida". Sem `REQ`: `msn.done` ("Missão de apoio cumprida") pelo `ARC_Notify`, por 4 s.
- `DONE` sem `notifyDone`: nenhum aviso (o `REQ` paga sem rótulo).
- `Summary` do `MSN` com `done`, `failed` por motivo (`failedNoContrib=`, ...), `smokeBhv=`, `smokeScript=`.

## REQ-01-T7 — Pagamento do motivo `MISSION`

No `ARC_RequisitionModule` (Fase 4 E5):
- chave nova `req.mission = 750` (`ARC_CfgReq`, faixa 0–10.000);
- no `OnSkirmishStart` (ou onde o `REQ` assina os outros eventos), assinar `m_OnAirMissionChanged`, com teste de `null` do `MSN`; soltar no `Shutdown`;
- no estado `DONE`: `Earn(ARC_EPointsReason.MISSION, cfg.req.mission, "id=<n>", label)`, com `label = ARC_Loc.T("req.label_mission")` se `mission.notifyDone`, senão `""`. O `Earn` já aplica o multiplicador e escreve `[ARC][REQ] Earn reason=MISSION pts=...`;
- o aviso usa a duração de 4 s do `REQ` para rótulos (a mesma do "+500 PR · Setor"); se a duração do `REQ` for outra, usar a dele e registrar.

`ARC_EPointsReason.MISSION` já existe sem uso (`fase-4/E5`, `D-120`): esta tarefa é o primeiro uso.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `SCR_AIActivitySmokeCoverFeature.Execute` ou waypoint de fumaça | `fase-3/E6` INF-05-T4; S11 |
| `TrySpawnPrefabToStorage` | `fase-3/E6` INF-05-T4 **[doc online]** |
| Criar e acionar granada | `fase-4-1/E0` S17b |
| `m_OnKillCredited` | `fase-3/E1` |
| `Earn` do `REQ` | `fase-4/E5` |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `req.label_mission` | Missão cumprida | Mission complete |
| `msn.done` | Missão de apoio cumprida | Support mission complete |

## 5. Critério → evidência no log

| Critério (AER-09) | Evidência | Como conferir |
|---|---|---|
| Fumaça marca o alvo | `Smoke ... by=SCRIPT|BHV color=RED at=TARGET` depois do `Mission engaged` | preset `F51-missoes` |
| Cumprida só por "sem ameaça" com contribuição | `Contribution` antes; `Mission done clearSec=30` | `grep "MSN\]"` |
| §1.4 | ≥ 30 s entre o último `Kill credited` no alvo e o `Mission done` | registro (casos anotados) |
| Recompensa | `[ARC][REQ] Earn reason=MISSION pts=750` logo depois do `Mission done` | `grep "reason=MISSION"` |
| Falha sem penalidade | `Mission failed reason=...`; nenhum `Spend` nem perda de pontos | `grep "MSN\]\|REQ\]"` |
| Sem IA nova | contagem do diretor igual | `bash tools/log.sh` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5.1 / E2 (fumaça, cumprimento e recompensa)
O que mudou: quando você chega perto de um pedido de apoio, sobe uma fumaça vermelha no alvo. Ataque; quando
  o esquadrão que pediu passar meio minuto sem ver inimigo, e você tiver ajudado (um abate ali ou 20 s
  sobrevoando perto), aparece "+750 PR · Missão cumprida". Se você sair, pousar por muito tempo ou não ajudar,
  a missão só termina, sem perda.
Experimente à vontade: com o preset F51-missoes, atenda alguns pedidos, ignore um e recuse outro.
Padrões em uso: fumaça vermelha no alvo (QT-61, mission.smokeColor / smokeOn); "+750 PR · Missão cumprida"
  por 4 s (QT-62, mission.notifyDone, req.mission).
O que o agente vai ler: "Smoke", "Contribution", "Mission done/failed", "[ARC][REQ] Earn reason=MISSION".
```

## Registro de implementação

*(vazio — preencher ao concluir: caminho de fumaça usado na prática (BHV ou script) e cor real; casos de §1.4 com os tempos; duração do aviso do `REQ`; quadro de evidências marcado)*
