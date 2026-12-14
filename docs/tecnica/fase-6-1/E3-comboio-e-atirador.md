# E3 — Comboio inimigo e atirador de elite

> **Objetivo:** os dois eventos ligados a abate. **Comboio:** 2 a 4 veículos inimigos atravessam a área por estrada; uma seta fixa no mapa mostra a rota. Se todos pararem e o jogador tiver contribuído, "+1.500 PR · Comboio interrompido", pelo menos 40 s depois do último abate creditado e com tudo quieto. **Atirador de elite:** um atirador inimigo num ponto alto com visão do jogador; o mapa só mostra a área depois do primeiro tiro, por 2 min fixos. Eliminado: "+750 PR · Atirador fora de combate", com o mesmo atraso.
> **Requisitos:** ATM-03 (comboio, atirador). Tarefas ATM-03-T4, ATM-03-T5.
> **Decisões:** `D-154`, `D-162` (`confirmDelaySec = 40`, `sniperMarkerSec = 120`), `D-144`, `D-153` (atirador pelo `CREW`), `D-34`. **Riscos:** `R-119`, `R-125`.
> **Depende de:** E1; S29 (estrada e coluna, `fase-6-1/E0`). Com a S29 reprovada, o comboio usa o plano B; sem rota nem no plano B, fica fora da lista.
> **Ramo:** `fase-6-1`.
> **Saída:**
> ```
> [ARC][EVT] Event start id=<n> type=CONVOY from=<lugar> to=<lugar> vehicles=<n> route=ROAD|SECTORS column=<0|1>
> [ARC][EVT] Convoy state moving=<n> stopped=<n> destroyed=<n> escaped=<n>
> [ARC][EVT] Event confirming id=<n> lastCredit=<s> noThreat=<s>
> [ARC][EVT] Event done|ended|failed id=<n> type=CONVOY reason=stopped|escaped|timeout contrib=<0|1> after=<s>
> [ARC][EVT] Event start id=<n> type=SNIPER pos=<x,z> agl=<m> los=<0|1> traces=<n> fallback=<0|1>
> [ARC][EVT] Sniper revealed id=<n> marker=<x,z> until=<s>
> [ARC][EVT] Event done|ended|failed id=<n> type=SNIPER reason=down|timeout contrib=<0|1> after=<s>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-71` | Comboio de 2 a 4 veículos, 1.500 PR; atirador revelado só depois do primeiro tiro, área por 2 min, 750 PR; os dois pagos ≥ 40 s depois do último abate e com tudo quieto | `req.eventConvoy = 1500`, `req.eventSniper = 750`, `events.sniperMarkerSec = 120`, `events.confirmDelaySec = 40` |

## Regras que valem nesta etapa

- **§1.4 (`D-144`, `D-162`).** O fim sai só pela regra de confirmação da E1 (CORE-T42, item 6). Nenhum aviso por veículo destruído; o marcador do comboio não muda; o do atirador some só no fim dos 120 s, nunca na morte dele.
- **Teto (`D-34`, `D-153`).** Comboio pela porta `SpawnOwnedSquad` com `DIRECTOR`; atirador com `CREW` e `SetExternalReserve("EVT", 1)` antes do pedido, devolvido quando ele morre ou no `Cleanup`.
- **Traçados só do orçamento do diretor (`01` §13).** No máximo 6, uma vez, ao escolher o ponto do atirador.
- **Contribuição.** Um `m_OnKillCredited` de um membro ou veículo do evento. Sem contribuição, o evento termina `ENDED` (sem pagamento), pela mesma regra de confirmação.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Events/ARC_EventConvoy.c` | **Novo.** Comboio (ATM-03-T4) |
| `Events/ARC_EventSniper.c` | **Novo.** Atirador (ATM-03-T5) |
| `Events/ARC_RoadRoute.c` | **Novo** (sem estado). Rota por estrada da S29, ou por centros de setores (plano B) (ATM-03-T4) |
| `Events/ARC_RandomEventModule.c` | Registra os dois tipos |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## ATM-03-T4 — Comboio inimigo

1. **Rota** (`ARC_RoadRoute.Build(area, playerPos, out array<vector> pts, out string kind)`):
   - com `S29_PASSED`: o caminho da S29 (`GetRoadsInAABB` na caixa da área; dois pontos de estrada perto de bordas opostas, a ≥ 600 m do jogador e fora da vista; pontos intermediários a cada ~300 m pela estrada); `kind = "ROAD"`;
   - plano B: centros de setores de bordas opostas, na malha de veículos, com 1 a 3 centros intermediários pela grade; `kind = "SECTORS"`;
   - sem rota: `CanStart` falso, `why = "no_route"`.
2. **`CanStart`:** facção inimiga com transporte (`fc.m_aTransports` não vazio; senão `why = "no_transport"`) e rota.
3. **`Start`:**
   - `n = Math.RandomInt(2, 5)` veículos;
   - primeiro `SpawnOwnedSquad("EVT", MOTORIZED, inimiga, início, squadSizeMin, fim, DIRECTOR)` na hora; os outros a cada 20 s no mesmo ponto (`CallLater`, removidos no `Cleanup`); com a coluna da S29 reprovada, a cada 30 s;
   - se, no fim da criação, menos de 2 existirem, o evento apaga o que criou (fora da vista: ainda está no início) e devolve `false` com `why = "no_budget"`; se o primeiro já falhar, `false` na hora;
   - cada esquadrão recebe waypoints de movimento pelos pontos da rota, em ordem (os mesmos waypoints de movimento que o diretor usa);
   - anúncio `evt.convoy_start` (`SECTOR`) com os nomes dos setores de início e fim (sem `FRT`, a direção em 8 pontos, `mrk.dir_*`); marcador com seta do início ao fim, arredondados a 50 m.
4. **`Step`** (1 s), por veículo, guardando posição a cada 10 s:
   - **destruído**: o `m_OnEntityDestroyed` do veículo, ou ele sem motorista vivo;
   - **parado**: andou < 5 m nos últimos 30 s;
   - **escapou**: a ≤ 50 m do fim.
   Log `Convoy state` a cada mudança.
5. **Fins:**
   - todos parados ou destruídos → `CONFIRMING`; se algum andar > 20 m de novo, volta a `ACTIVE`. Pela regra da E1: `DONE` com contribuição, `ENDED` sem;
   - um veículo escapou → `FAILED reason=escaped`, `evt.convoy_failed`;
   - `eventMaxMin` → `FAILED reason=timeout`.
6. **`Cleanup`:** veículo que escapou é apagado com o esquadrão quando estiver fora da vista do jogador (`RemoveSquad(s, true)`); os outros esquadrões vivos voltam ao diretor (`m_sOwner = ""`).
7. Fim: `evt.convoy_done` ("QG: o comboio não passa mais.") ou `evt.convoy_ended` (mesmo texto, sem recompensa); o pagamento sai pelo aviso do `REQ` ("+1.500 PR · Comboio interrompido").

## ATM-03-T5 — Atirador de elite

1. **Ponto** (`FindPerch`, uma vez, no `CanStart`):
   - 24 pontos num anel de 250–450 m do jogador, dentro da área e fora da vista dele (o mesmo teste do ESC-02);
   - altura do chão de cada um (`GetSurfaceY`, sem traçado); ficam os 8 mais altos que o terreno do jogador em ≥ 10 m;
   - para os mais altos, em ordem, até 6 traçados pelo orçamento do diretor (`01` §13), do ponto a 1,7 m de altura até o peito do jogador: o primeiro sem obstáculo vence (`los=1`);
   - nenhum com visão: o mais alto, `los=0` (o atirador ainda pode reposicionar pela IA vanilla);
   - nenhum ponto: `why = "no_position"`.
2. **`CanStart`:** ponto achado; vaga `CREW` de 1 (sem ela, `why = "no_budget"`).
3. **`Start`:**
   - `SetExternalReserve("EVT", 1)`; `SpawnOwnedSquad("EVT", SHARPSHOOTER, inimiga, ponto, 1, posição do jogador, CREW)`; `null` → reserva 0 e `false`;
   - ordem de manter posição no ponto pelo mesmo caminho de "segurar posição" que o código já usa (nome no registro);
   - assina o disparo da arma dele (`GetOnWeaponFired` do gerenciador de armas, molde da `fase-5/E5` AAA T2 e do morteiro);
   - anúncio `evt.sniper_start` (`SECTOR`): "QG: atirador de elite inimigo na sua área." **Sem marcador** (`Event marker ... hidden=1`).
4. **Revelação:** no primeiro disparo, e de novo em todo disparo depois que o marcador expirou: marcador com círculo de 75 m em volta da posição dele arredondada a 50 m, **fixo** por `sniperMarkerSec`; `Say(THREAT, "evt.sniper_revealed", ..., null, "EVT")` com a direção. O marcador sai só no fim do prazo. Log `Sniper revealed`.
5. **Fins:**
   - ele morreu (`m_OnEntityDestroyed`): reserva 0; `CONFIRMING`; pela regra da E1, `DONE` com contribuição (o crédito dele), `ENDED` sem; o marcador continua até o fim do prazo dele;
   - `eventMaxMin` → `FAILED reason=timeout`; ele é apagado quando estiver fora da vista do jogador; reserva 0.
6. Fim: `evt.sniper_done` ("QG: atirador fora de combate."), `evt.sniper_failed` ("QG: perdemos o atirador de vista."). Pagamento pelo aviso do `REQ`.

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `SpawnOwnedSquad`, regra de confirmação, `ARC_EventMap` | E1 | Conhecida |
| `RoadNetworkManager.GetRoadsInAABB`, `GetClosestRoad`, `BaseRoad` | S29 (`fase-6-1/E0`) | [doc online, versão a confirmar] até a S29 |
| Traçado pelo orçamento do diretor | `01` §13 | Conhecida |
| `GetOnWeaponFired` (gerenciador de armas do soldado) | `fase-5/E5` (S22) e `Support/ARC_FireSupportModule.c` | Conhecida pelo molde |
| Fora da vista | ESC-02 (`ARC_PositionFinder`) | Conhecida |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `evt.convoy_start` | QG: comboio inimigo saindo de %1 rumo a %2. | HQ: enemy convoy leaving %1 towards %2. |
| `evt.convoy_done` | QG: o comboio não passa mais. | HQ: the convoy is not getting through. |
| `evt.convoy_failed` | QG: o comboio escapou. | HQ: the convoy got away. |
| `evt.sniper_start` | QG: atirador de elite inimigo na sua área. | HQ: enemy sniper in your area. |
| `evt.sniper_revealed` | Atirador, %1! | Sniper, %1! |
| `evt.sniper_done` | QG: atirador fora de combate. | HQ: sniper out of action. |
| `evt.sniper_failed` | QG: perdemos o atirador de vista. | HQ: we lost track of the sniper. |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Rota | `Event start ... type=CONVOY ... route=ROAD` (ou `SECTORS` no plano B); seta no mapa (nota de entrega) |
| 2 a 4 veículos pelo teto | 2–4 `Owned squad owner=EVT kind=MOTORIZED ... mode=DIRECTOR`; `Health` nunca acima do teto |
| §1.4 no comboio | `Event done ... type=CONVOY` ≥ 40 s depois do último `Kill credited` de membro ou veículo do comboio; nenhum `Radio say`/`Notify:` entre o primeiro crédito e o `Event done` com chave do comboio |
| Sem contribuição | Comboio parado por outros → `Event ended ... contrib=0`; nenhum `Earn reason=EVENT` |
| Escapou | `Convoy state ... escaped=1` → `Event failed ... reason=escaped` |
| Atirador escondido | `Event marker ... type=SNIPER hidden=1` no começo; nenhum marcador até o `Sniper revealed` |
| Revelação fixa | `Sniper revealed ... until=<t+120>`; o `ClearMarker` sai em `t+120`, mesmo com a morte antes |
| Teto do atirador | `External reserve owner=EVT n=1` antes do `Owned squad ... kind=SHARPSHOOTER ... mode=CREW`; `n=0` depois do fim |
| §1.4 no atirador | `Event done ... type=SNIPER` ≥ 40 s depois do `Kill credited` dele e com `noThreat ≥ 20` |
| Traçados | `traces ≤ 6` no `Event start` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E3 (comboio e atirador)
O que mudou: dois eventos novos. Um comboio inimigo de 2 a 4 veículos atravessa a área por estrada (uma seta
  no mapa mostra de onde para onde). Pare todos e, um tempo depois de tudo quieto, ganhe 1.500 PR. E um
  atirador de elite pode aparecer num morro: você só vê a área no mapa depois que ele atira.
Experimente à vontade: preset F61-eventos com debugging.forceEvent = "CONVOY" ou "SNIPER".
Padrões em uso: QT-71. Troque em req.eventConvoy, req.eventSniper, events.sniperMarkerSec.
O que o agente vai ler: Event start/confirming/done, Convoy state, Sniper revealed, Earn reason=EVENT.
Pergunta: o atraso até a recompensa (40 s com tudo quieto) incomodou?
```

## Registro de implementação

*(vazio — preencher ao concluir: rota usada (S29 ou plano B); caminho de "manter posição"; quantos atiradores vieram da lista `SHARPSHOOTER` e quantos do plano B)*
