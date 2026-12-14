# E2 — Drone de reconhecimento e lançamento de suprimentos

> **Objetivo:**
> - **Drone.** Por 45 s, os inimigos a 300 m do ponto aparecem marcados, como na marcação da Fase 3. Os aliados recebem o conhecimento e anunciam o contato.
> - **Suprimentos.** Uma caixa de arsenal da facção cai no ponto em até 20 s, ou aparece no chão com fumaça colorida. Ela fica 300 s, dá munição sem custo e recarrega o kit de primeiros socorros a 5 m.
>
> **Requisitos:** SEQ-02. Critérios de aceite:
> - "o drone marca os inimigos a 300 m por 45 s e os aliados os anunciam";
> - "a caixa cai no ponto em até 20 s e tem munição para as armas da facção e kits".
>
> Tarefas SEQ-02-T1 a SEQ-02-T6.
> **Decisões:** `D-118`, `D-99` (`MRK.Mark(..., SUPPORT)` e `WND.RefillKit`), `D-95` (regras da marcação), `D-111`. **Riscos:** `R-78`, `R-80`.
> **Depende de:**
> - E1 (`ARC_Support`, `Call`);
> - E0, linha S17 da tabela de decisão;
> - moles: `MRK` (Fase 3 E3), `AMO` (Fase 3 E2), `WND.RefillKit` (Fase 3 E4). Veja `00-visao-geral.md` §3.
>
> **Ramo:** `fase-4-1`.
> **Saída:**
> ```
> [ARC][SEQ] Drone start pos=<p> radius=300 dur=45
> [ARC][MRK] Mark target=<prefab> kind=SOLDIER ... source=SUPPORT
> [ARC][SEQ] Drone end marked=7 scans=9
> [ARC][SEQ] Supply landed mode=DROP after=11.4s dist=3.2
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `seq.supplyMode` | `"DROP"` se a S17 aprovou a queda; senão `"GROUND_SMOKE"` | `QT-50` |
| `seq.droneDurationSec`, `droneRadiusM` | 45, 300 (números da especificação, sem questão) | — |
| `seq.supplyLifetimeSec` | 300 | — |

## Regras que valem nesta etapa

- **§1.4 (`D-111`, `D-118`).** Uma marca do drone **não** some quando o alvo morre e não muda de cor nem de forma: dura até o fim do drone. Nenhum aviso por abate.
- **Drone abstrato (`D-118`).** Não existe entidade de drone no mundo: nenhuma IA, nenhum veículo. O "drone" é uma varredura periódica a partir do ponto.
- **Sem foco do diretor.** As marcas do drone não chamam `RequestFocus` (Fase 3 E3); passam só o conhecimento.
- **Um anúncio por drone:** na primeira varredura com alvo, uma linha de texto (a voz fica na Fase 6, `D-120`).
- **Caixa sem custo de suprimentos.** Caminho do E11 e da S17(c).
- **Teto:** nada cria IA.
- **Desligável:**
  - sem `MRK`, o drone só passa conhecimento (`Drone: no MRK, knowledge only`, uma vez);
  - sem `WND`, a caixa não recarrega o kit;
  - sem `AMO`, a caixa é um arsenal comum, aberto pelo inventário.
- **Enforce:** listas de marcas e caixas com `ref` e limpas no `Stop` e no `OnSkirmishEnd`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Streak/ARC_SupportDrone.c` | Drone (SEQ-02-T1 a T3) |
| `Streak/ARC_SupportSupply.c` | Caixa (SEQ-02-T4 a T6) |
| `Infantry/ARC_MarkModule.c` (Fase 3) | `Mark(target, pos, source, float durationSec = -1)`; limite próprio para `SUPPORT`; sem foco para `SUPPORT` (SEQ-02-T2) |
| `Core/ARC_Resources.c` | Só os prefabs que a S17 pediu (fumaça; caixa, se não vier do catálogo), por `rdb_lookup.py` |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## SEQ-02-T1 — Drone: começo, varredura, fim

`ARC_SupportDrone`:

```
protected vector m_vPos;
protected float m_fEndAt;
protected float m_fNextScan;
protected int m_iScans; protected int m_iMarked;
protected bool m_bAnnounced;
protected ref set<IEntity> m_Marked = new set<IEntity>();
```

- **`IsAvailable`:** sempre verdadeiro (`why = ""`).
- **`Start(pos, via, why)`:**
  - uma só missão de drone por vez (`why = "busy"` se `IsActive`);
  - guarda o ponto, `m_fEndAt = Now + droneDurationSec`, `m_fNextScan = Now`;
  - log `[ARC][SEQ] Drone start pos=<p> radius=<r> dur=<s>`;
  - aviso `seq.drone_up` ("Drone no ar: 45 s") por 3 s.
- **`Tick`.** A cada `droneScanSec` (5 s), percorre os esquadrões inimigos do diretor e a guarnição do ART inimigo (o getter da Fase 4 E3). Para cada membro `IsActive` a até `droneRadiusM` do ponto, fora de `m_Marked`:
  1. `MRK.Mark(member, member.GetOrigin(), ARC_EMarkSource.SUPPORT, m_fEndAt - Now)`;
  2. põe em `m_Marked`.

  Veículo inimigo com tripulação a até 300 m: marca o veículo, uma vez. Sem `MRK`, passa o conhecimento pelo mesmo caminho que o `MRK` usa no plano A da Fase 3 (`KnowledgeFor` / `AddKnownTarget`, conforme a S10 da Fase 3).
- **Sem traçado.** O drone vê tudo no raio, porque é reconhecimento aéreo.
- **Fim.** Em `m_fEndAt`: `Stop("done")`, com log `[ARC][SEQ] Drone end marked=<n> scans=<n>`. As marcas expiram sozinhas no mesmo instante, pela duração dada.

## SEQ-02-T2 — Marcas de apoio no `MRK`

`Infantry/ARC_MarkModule.c` (Fase 3 E3):
- **Parâmetro novo** `float durationSec = -1` em `Mark`. Com `< 0`, a duração é a de sempre (`mark.durationSec`); com `>= 0`, `m_fExpiresAt = Now + durationSec`.
- **Limite separado:**
  - as marcas `SUPPORT` contam contra `mark.supportMaxActive` (12);
  - as `PLAYER` contam contra `mark.maxActive`, como hoje;
  - com o limite cheio, a mais antiga **da mesma fonte** sai.
- **Sem foco e sem anúncio por marca.** Com `source == SUPPORT`, o `Mark` pula o `RequestFocus` e o anúncio da INF-04-T5. O conhecimento aos aliados (INF-04-T4) continua.
- **Traçado por marca.** As marcas `SUPPORT` não fazem o traçado de linha de visada por tick (INF-04-T3): ficam presas à posição do alvo, sem congelar. Assim as 12 marcas não custam 60 traçados/s. Log DEBUG `[ARC][MRK] Support mark no LOS check`.
- **Log** da Fase 3, com `source=SUPPORT`.

## SEQ-02-T3 — Anúncio e §1.4

- **Anúncio.** Na primeira varredura com `m_iMarked > 0`, o drone avisa uma vez:
  ```
  ARC_Notify.Show(string.Format(ARC_Loc.T("seq.drone_contacts"), m_iMarked, direção, metros), 4)
  ```
  "Drone: 5 contatos, nordeste, 600 metros". A direção e a distância vão do jogador ao ponto, com o ajudante de direção da Fase 3 (`mrk.announce` usa o mesmo).
- **Sem anúncio a cada varredura.**
- **§1.4.** Confira na sessão que uma marca do drone num alvo que morre fica até o fim: nenhuma linha `[ARC][MRK] Expired` antes de `Drone end`.

## SEQ-02-T4 — Caixa: começo e queda

`ARC_SupportSupply`:

```
protected IEntity m_Box;             // não dono (o mundo é); apagado no Stop
protected IEntity m_Smoke;
protected vector m_vPos;
protected float m_fStartAt; protected float m_fLandedAt; protected float m_fEndAt;
protected string m_sMode;
```

- **`IsAvailable`:** verdadeiro se existe uma caixa de arsenal da facção (`BoxCandidates` do ART, `Support/ARC_FireSupportModule.c:226`, extraído para um ajudante estático comum `ARC_SupplyBoxes.Candidates(faction, out list)`). Sem caixa: `why = "no_box"`.
- **`Start(pos, via, why)`**, uma caixa por vez (`busy`):
  1. **Ponto:**
     - `SCR_WorldTools.FindEmptyTerrainPosition(q, pos, 15, 1.5, 2.0)`;
     - sem ponto livre, `why = "no_place"`;
     - na água (`ARC_LandingZoneFinder.IsWater`), `why = "water"`.
  2. **Modo** `seq.supplyMode` (decidido pela S17):
     - `DROP`: cria a caixa a 60 m sobre o ponto e aplica o ajuste de física que a S17(a) provou (`physicsFix`). Sem o ajuste, a caixa cai sozinha;
     - `GROUND_SMOKE`: cria a fumaça colorida no ponto (prefab da S17(b), acionada pelo gatilho) e, 5 s depois (contador no `Tick`), a caixa no chão;
     - `GROUND`: só a caixa no chão, sem fumaça.
  3. **Arsenal sem custo** na caixa criada, pelo caminho da S17(c) e do E11.
  4. Log `[ARC][SEQ] Supply start mode=<m> pos=<p>`. Aviso `seq.supply_inbound` ("Suprimentos a caminho") por 3 s.
- **`Tick`:**
  - **Pouso.** No `DROP`, a caixa a menos de 1 m do chão e parada por 1 s. Nos outros modos, a criação da caixa. Nesse momento: `m_fLandedAt`, `m_fEndAt = m_fLandedAt + supplyLifetimeSec`, log `[ARC][SEQ] Supply landed mode=<m> after=<s>s dist=<distância ao ponto pedido>`.
  - **Atraso.** Se passar `supplyMaxSec` (20 s) sem pouso no `DROP`, põe a caixa no chão no ponto (`SetOrigin`). Log WARN `Supply forced to ground after=20s`, e o registro anota (`R-78`).

## SEQ-02-T5 — Caixa: munição e kit

- **Munição.** Com o `AMO` ligado, a caixa é uma fonte comum do `AMO` (Fase 3 E2), porque tem `SCR_ArsenalInventoryStorageManagerComponent`. Com o cooldown por caixa de sempre. **Não é** caixa de equipe do ART (`IsTeamBox` falso).
- **Kit.** A cada 1 s (contador no `Tick`), se o corpo do jogador está a até `supplyRefillRadiusM` (5 m) da caixa e o `WND` existe: `ARC_WoundModule.Get().RefillKit(body)`. O aviso do kit é o do `WND` (`wnd.kit_refilled`). O cooldown é o do próprio `RefillKit`.
- **Aliados de IA.** Pegam munição da caixa como de qualquer arsenal da facção, pelo comportamento vanilla. Nada a fazer.

## SEQ-02-T6 — Caixa: fim

Em `m_fEndAt` (300 s depois do pouso):
- se a caixa está fora da vista do jogador (`ARC_Visibility.IsHidden`), `ARC_Util.DeleteEntity(m_Box)`;
- senão, tenta de novo a cada 5 s, até 60 s; depois apaga de qualquer jeito;
- log `[ARC][SEQ] Supply removed after=<s>s`.

A fumaça some sozinha (efeito do jogo). `OnSkirmishEnd` apaga a caixa já, sem esperar.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `MRK.Mark` (Fase 3) | `fase-3/E3`, INF-04-T6 |
| `SCR_WorldTools.FindEmptyTerrainPosition` | `World/ARC_PositionFinder.c:278-282` |
| `ARC_LandingZoneFinder.IsWater` | `Flight/ARC_LandingZoneFinder.c:198` |
| Caixa da facção, arsenal sem custo | `Support/ARC_FireSupportModule.c:226-285` (E11) e S17(c) |
| Ajuste de física da caixa | **[doc online, versão a confirmar]**; S17(a) |
| Gatilho da fumaça | **[doc online, versão a confirmar]**; S17(b) |
| `ARC_WoundModule.RefillKit` | `fase-3/E4` (`D-99`) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `seq.drone_up` | Drone no ar: %1 s | Drone up: %1 s |
| `seq.drone_contacts` | Drone: %1 contatos, %2, %3 metros | Drone: %1 contacts, %2, %3 meters |
| `seq.supply_inbound` | Suprimentos a caminho | Supplies inbound |
| `seq.refused_busy` | Esse apoio já está em andamento | That support is already running |
| `seq.refused_no_box` | Sua facção não tem caixa de suprimentos | Your faction has no supply crate |
| `seq.refused_no_place` | Sem lugar no ponto escolhido | No room at that spot |
| `seq.refused_water` | O ponto está na água | That spot is in the water |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Drone marca a 300 m por 45 s (SEQ-02) | `Drone start ... radius=300 dur=45`; `Mark ... source=SUPPORT`; `Drone end` 45 s depois | preset `F41-seq` e pedido pela roda |
| Aliados anunciam (SEQ-02) | uma linha `seq.drone_contacts` por drone; `shared=<≥1>` nas marcas | sessão livre |
| §1.4 | nenhum `Expired` de marca `SUPPORT` antes de `Drone end` | `grep` por intervalo |
| Limite de 12 | no máximo 12 marcas `SUPPORT` ativas (`Summary` do `MRK`) | `logging.mrk = DEBUG` |
| Caixa em até 20 s (SEQ-02) | `Supply landed ... after=<≤20>s` | sessão livre |
| Munição | `[ARC][AMO] Box resupply box=<caixa do apoio>` | sessão livre |
| Kit | `[ARC][WND] Kit refilled` perto da caixa | sessão livre (com a Fase 3) |
| Fim | `Supply removed after=<≥300>s` | sessão longa |
| RNF-05 | `modules.mrk=false`: `Drone: no MRK, knowledge only`, sem exceção | `fumaca.sh` com patch |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E2 (drone e suprimentos)
O que mudou: o drone e a caixa de suprimentos funcionam. Drone: por 45 s, os inimigos a 300 m do ponto
  aparecem marcados (como o botão do meio) e os aliados anunciam o contato; a marca fica até o fim do
  drone, mesmo se o alvo morrer. Caixa: cai do céu no ponto (ou aparece com fumaça colorida), tem
  munição para as armas da facção, recarrega seu kit de primeiros socorros a 5 m e some depois de 5 min.
Experimente à vontade: peça o drone olhando para um vale com inimigos; peça a caixa "no meu local"
  (Espaço) e encoste nela com pouca munição.
Padrões em uso: caixa <cai do céu / aparece com fumaça> (seq.supplyMode, conforme a prova automática).
O que o agente vai ler: "Drone start/end", marcas "source=SUPPORT", "Supply landed ... after=",
  "Box resupply", "Kit refilled".
```

## Registro de implementação

*(vazio — preencher ao concluir: modo da caixa usado; se a caixa precisou do ajuste de física; quantas marcas o drone fez em média; quadro de evidências marcado)*
