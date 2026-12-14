# E2 — Contra-ataque e bombardeio de artilharia

> **Objetivo:** os dois eventos que usam peças já provadas. **Contra-ataque:** pouco depois de o jogador capturar um setor, dois esquadrões inimigos extras vão contra ele; se o setor ficar com o jogador por 3 min, "+1.000 PR · Setor resistiu". **Bombardeio:** "Artilharia inimiga chegando em Morton, 10 segundos!", a área aparece no mapa e oito granadas caem num setor aliado a mais de 150 m do jogador. Sem recompensa.
> **Requisitos:** ATM-03 (contra-ataque, bombardeio). Tarefas ATM-03-T2, ATM-03-T3.
> **Decisões:** `D-154`, `D-108` (o `FRT` é o único escritor de dono), `D-118` (barragem sem IA), `D-34`, `D-144`. **Riscos:** `R-124`.
> **Depende de:** E1. **Mole:** `FRT` ligado (sem ele, o contra-ataque sai da lista e o bombardeio mira o ponto de surgimento aliado); bombardeio só com a `fase-4-1/E3` no código (`grep -rn "class ARC_ShellSpawner" ArcadeSkirmish/scripts`) e a S16 aprovada.
> **Ramo:** `fase-6-1`.
> **Saída:**
> ```
> [ARC][EVT] Event start id=<n> type=COUNTERATTACK at=<setor> squads=<n> ai=<n>
> [ARC][EVT] Counter hold sector=<setor> held=<s>/<s>
> [ARC][EVT] Event done id=<n> type=COUNTERATTACK reason=held after=<s>
> [ARC][EVT] Event start id=<n> type=BOMBARDMENT at=<setor> distPlayer=<m> shells=8 spread=40 warn=10 mode=<m>
> [ARC][EVT] Bombard shell n=<i>/<n> at=<p> ok=<b>
> [ARC][EVT] Event ended id=<n> type=BOMBARDMENT reason=fired after=<s>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-71` | Contra-ataque: dois esquadrões, setor capturado há até 2 min, segurar 3 min, 1.000 PR. Bombardeio: num setor aliado a mais de 150 m do jogador, aviso de 10 s, as 8 granadas e os 40 m da barragem da 4.1 | `events.counterHoldSec = 180`, `req.eventCounterattack = 1000`, `events.bombardWarnSec = 10`, `events.bombardMinPlayerM = 150`, `seq.barrageShells`, `seq.barrageSpreadM`, `seq.barrageIntervalSec` |

## Regras que valem nesta etapa

- **Teto (`D-34`).** Os esquadrões do contra-ataque saem da porta `SpawnOwnedSquad` com modo `DIRECTOR`; o bombardeio não cria IA.
- **Sem crédito para ninguém.** As granadas do bombardeio são inimigas: instigador `null`, nenhuma janela de crédito `SUPPORT` (essa é do `SEQ`). Uma morte causada por elas nunca vira `Kill credited`.
- **Nenhum aviso ligado a abate.** O contra-ataque termina pelo tempo com o setor, não pela morte dos atacantes; o bombardeio termina pelo número de granadas.
- **Um escritor de dono (`D-108`).** O `EVT` só **lê** donos e assina `m_OnSectorOwnerChanged`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Events/ARC_EventCounterattack.c` | **Novo.** Contra-ataque (ATM-03-T2) |
| `Events/ARC_EventBombardment.c` | **Novo.** Bombardeio (ATM-03-T3) |
| `Events/ARC_RandomEventModule.c` | Assina `m_OnSectorOwnerChanged` e guarda a hora da última captura do jogador por setor; registra os dois tipos (ATM-03-T2, T3) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## ATM-03-T2 — Contra-ataque

1. **Capturas recentes.** O `EVT` assina `m_OnSectorOwnerChanged(index, oldOwner, newOwner, flags)` (Fase 4). Com `newOwner` = facção do jogador e `flags & (PLAYER_PRESENT | LED_SQUAD_PRESENT)`: `m_aCapturedAt[index] = Now`.
2. **`CanStart`:**
   - `why = "no_front"` sem `FRT`;
   - com `rules.m_bWaveMode` (sobrevivência, E5): o setor defendido é sempre o alvo;
   - senão: o setor capturado pelo jogador mais recente, há até 120 s, ainda do jogador; nenhum → `why = "no_recent_capture"`.
3. **`Start`:**
   - dois pontos de surgimento pela onda dirigida da ESC-05 (`ARC_PositionFinder.FindRingSpawn`, `World/ARC_PositionFinder.c:95`), do lado inimigo, fora da vista, a 400–700 m do centro do setor;
   - dois `SpawnOwnedSquad("EVT", INFANTRY, inimiga, pos, tamanho, centro, DIRECTOR)`, com o tamanho sorteado como numa onda normal (`squadSizeMin`–`squadSizeMax`); se a facção tiver transporte, o segundo pode ser `MOTORIZED` com a mesma chance de uma onda;
   - nenhum criado → `false` (`why = "no_budget"`); um só → o evento segue com um;
   - cada esquadrão recebe a ordem de ataque ao setor pelo mesmo caminho que a onda dirigida da ESC-05 usa (`Director/ARC_ContactTracker.c`), chamado pelo `EVT` porque o esquadrão com dono está fora do planejador (o nome do método fica no registro);
   - anúncio `evt.counterattack_start` (`SECTOR`) com o nome do setor; marcador no centro do setor.
4. **`Step`:** conta `m_fHeld` só enquanto o dono do setor é a facção do jogador. `m_fHeld ≥ counterHoldSec` → `DONE reason=held` (recompensa na hora: não depende de abate). Dono virou a facção inimiga → `FAILED reason=lost`. Log a cada 30 s `Counter hold sector=<s> held=<s>/<s>`.
5. **`Cleanup`:** os esquadrões vivos do evento voltam ao diretor (`m_sOwner = ""`): o planejador passa a ordená-los como qualquer onda. Nenhum soldado é apagado (é IA dentro do teto, já em combate).
6. Fim: `evt.counterattack_done` ou `evt.counterattack_failed` (`SECTOR`).

## ATM-03-T3 — Bombardeio de artilharia

1. **`CanStart`:**
   - `why = "no_s16"` sem a S16 aprovada (`S16_PASSED` da `fase-4-1`) ou sem `ARC_ShellSpawner` no código;
   - `why = "no_shell"` sem prefab de granada HE do morteiro da facção **inimiga**, lido como a `fase-4-1/E3` lê o da facção do jogador (`Support/ARC_FireSupportModule.c:375`, `GetAmmoResourceName(HIGH_EXPLOSIVE)`), uma vez por partida;
   - alvo: um setor da facção do jogador com centro a ≥ `bombardMinPlayerM` do jogador, sorteado entre os que têm algum aliado vivo dentro (senão qualquer um); sem `FRT`, o ponto de surgimento aliado, se estiver a essa distância; nenhum → `why = "no_target"`.
2. **`Start`:** anúncio `evt.bombardment_start` pela classe `THREAT` (texto na hora, `fase-6/E4`), com o setor e `bombardWarnSec`; marcador com círculo de raio `seq.barrageSpreadM`; `m_fFirstAt = Now + bombardWarnSec` (com o modo `LAUNCH`, menos o `LAUNCH_FALL_SEC` da `fase-4-1/E3`).
3. **`Step`** (pelo tick de 1 s, até `seq.barrageIntervalSec` de 1,5 s pedir passo menor: o `EVT` agenda as granadas com `CallLater` a partir do `m_fFirstAt`, removidos no `Cleanup`): para cada granada, ponto uniforme no disco (mesma fórmula da `fase-4-1/E3`, SEQ-02-T8), `ARC_ShellSpawner.Spawn(m_sShell, p, cfg.seq.barrageMode, null, cfg.seq.barrageDropHeightM)`. Se o modo aprovado exigir instigador, passe `null` mesmo assim e registre o que a engine fez com isso; nenhuma morte pode creditar o jogador. Log `Bombard shell n=<i>/<n> at=<p> ok=<b>`.
4. Fim: 5 s depois da última granada → `ENDED reason=fired`; `evt.bombardment_end` (`SECTOR`): "QG: o bombardeio em <setor> parou." O marcador sai.
5. **Escaramuça decidida** no meio: os `CallLater` restantes são removidos, nenhuma granada a mais.

## 3. API usada

Nenhuma nova. `m_OnSectorOwnerChanged` e `ARC_ESectorFlag` (`fase-4/E1`), `FindRingSpawn` (`World/ARC_PositionFinder.c:95`), onda dirigida (`Director/ARC_ContactTracker.c`), `ARC_ShellSpawner.Spawn` e `LAUNCH_FALL_SEC` (`fase-4-1/E3`), `GetAmmoResourceName` (`Support/ARC_FireSupportModule.c:375`).

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `evt.counterattack_start` | QG: contra-ataque inimigo contra %1! Segurem o setor por %2 minutos. | HQ: enemy counterattack on %1! Hold the sector for %2 minutes. |
| `evt.counterattack_done` | QG: %1 resistiu. Bom trabalho. | HQ: %1 held. Good work. |
| `evt.counterattack_failed` | QG: perdemos %1. | HQ: we lost %1. |
| `evt.bombardment_start` | QG: artilharia inimiga chegando em %1, %2 segundos! | HQ: enemy artillery incoming on %1, %2 seconds! |
| `evt.bombardment_end` | QG: o bombardeio em %1 parou. | HQ: the bombardment on %1 has stopped. |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Contra-ataque só depois de captura | `Event start ... type=COUNTERATTACK at=<s>` sempre ≤ 120 s depois de um `[ARC][FRT] Captured ... new=<facção do jogador> ... flags=PLAYER_PRESENT` (ou `LED_SQUAD_PRESENT`); sem `FRT`, `why=no_front` |
| Teto | Dois `Owned squad owner=EVT kind=INFANTRY|MOTORIZED ... mode=DIRECTOR`; `Health ... total` nunca acima do teto |
| Segurou | `Counter hold ... held=180/180` → `Event done ... reason=held` → `[ARC][REQ] Earn reason=EVENT pts=1000` no mesmo segundo |
| Perdeu | `Captured ... new=<inimiga>` no setor → `Event failed ... reason=lost`; nenhum `Earn` |
| Devolução | Depois do fim, os esquadrões do evento recebem ordem do planejador (`Squad <id> order ... sector`, DEBUG do `ESC`) |
| Bombardeio longe do jogador | `Event start ... type=BOMBARDMENT at=<s>` com o setor a ≥ 150 m do jogador naquele segundo (o log traz `distPlayer=`) |
| Aviso antes | Primeira `Bombard shell` ≥ 10 s depois do `Radio say cls=THREAT key=evt.bombardment_start` (com `LAUNCH`, a explosão aos 10 s) |
| Sem crédito | Nenhum `Kill credited` entre a primeira granada e 15 s depois da última com vítima perto do alvo |
| Fim | `Event ended ... reason=fired`; nenhum `Earn reason=EVENT` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E2 (contra-ataque e bombardeio)
O que mudou: dois eventos de verdade. Depois de você capturar um setor, o inimigo pode contra-atacar:
  segure o setor por 3 min e ganhe 1.000 PR. E a artilharia inimiga pode bater um setor seu longe de você,
  com 10 s de aviso pelo rádio e a área no mapa.
Experimente à vontade: capture um setor com o preset F61-eventos (e debugging.forceEvent =
  "COUNTERATTACK" ou "BOMBARDMENT" para ver um de cada).
Padrões em uso: QT-71. Troque em events.counterHoldSec, events.bombardMinPlayerM, events.bombardWarnSec.
O que o agente vai ler: Event start/done/failed/ended, Counter hold, Bombard shell, Earn reason=EVENT.
```

## Registro de implementação

*(vazio — preencher ao concluir: método da onda dirigida usado; o que a engine fez com instigador `null` no modo da S16; contagem de eventos na sessão)*
