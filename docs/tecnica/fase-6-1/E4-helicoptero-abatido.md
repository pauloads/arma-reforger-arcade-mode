# E4 — Helicóptero aliado abatido

> **Objetivo:** "QG: helicóptero aliado abatido perto de Lamentin. Há sobreviventes: tragam-nos até um setor nosso." No mapa, um ícone fixo no local. Lá, um destroço e dois tripulantes caídos (ou em pé, sem ferimentos ligados). O jogador os socorre; quando ele chega perto, eles o seguem. Um tripulante vivo dentro de um setor aliado: "+2.000 PR · Tripulação resgatada".
> **Requisitos:** ATM-03 (helicóptero aliado abatido). Tarefa ATM-03-T6.
> **Decisões:** `D-154`, `D-153` (tripulação pelo `CREW`), `D-34`, `D-113` (nenhum voo: o destroço já está no chão). **Riscos:** `R-124`.
> **Depende de:** E1; S32 (`fase-6-1/E0`): `S32_MODE` = `KILL`, `PREFAB` ou `NONE` ("tripulação isolada", sem destroço). **Mole:** `WND` (tripulação caída) e `FRT` (setor de chegada).
> **Ramo:** `fase-6-1`.
> **Saída:**
> ```
> [ARC][EVT] Event start id=<n> type=HELI_DOWN site=<x,z> distPlayer=<m> wreck=KILL|PREFAB|NONE crew=2 downed=<0|1>
> [ARC][EVT] Heli crew follow id=<n> alive=<n> dist=<m>
> [ARC][EVT] Event done id=<n> type=HELI_DOWN reason=rescued alive=<n> after=<s>
> [ARC][EVT] Event failed id=<n> type=HELI_DOWN reason=crew_lost|timeout after=<s>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-71` | Dois tripulantes; o jogador precisa chegar a 50 m para eles o seguirem; um vivo num setor aliado basta; 2.000 PR | `events.escortRangeM = 50`, `req.eventHeliDown = 2000` |

## Regras que valem nesta etapa

- **Teto (`D-153`).** `SetExternalReserve("EVT", 2)` antes do pedido e `AllowedSquadSize(..., CREW)`; o piso `squadSizeMin` não vale. Reserva devolvida no `Cleanup`.
- **Não é o esquadrão do jogador.** Os tripulantes ficam num grupo próprio do `EVT` (`m_sOwner = "EVT"`), fora do roster da INF-06, fora da troca de corpo e fora do planejador. Eles seguem o jogador por ordem de movimento, sem mudar de grupo.
- **Sem abate.** O fim não depende de abate: a recompensa sai na hora do resgate.
- **Nada voa (`D-113`).** O helicóptero já nasce destruído no chão (ou é um destroço); nenhuma IA pilota.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Events/ARC_EventHeliDown.c` | **Novo.** O evento (ATM-03-T6) |
| `Infantry/ARC_WoundModule.c` (Fase 3) | `ForceDowned(IEntity e, float limitSec)` público: o mesmo caminho de entrada no caído da `fase-3/E5`, com atacante nulo e o limite dado (ATM-03-T6) |
| `Core/ARC_Resources.c` | GUID do destroço, se `S32_MODE = PREFAB` (já da E0) |
| `Events/ARC_RandomEventModule.c` | Registra o tipo |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## ATM-03-T6 — Helicóptero abatido e resgate

1. **Local** (`FindCrashSite`):
   - com `FRT`: um ponto num setor disputado ou inimigo vizinho da faixa da frente, a 400–800 m do jogador, a ≥ 300 m de qualquer célula da facção do jogador, fora da vista dele, com chão plano o bastante (`ARC_LandingZoneFinder` em modo de uma passada, só a declividade);
   - sem `FRT`: um ponto no anel de 400–800 m do jogador, na direção oposta ao surgimento aliado, a ≥ 400 m dele;
   - nenhum → `why = "no_site"`.
2. **`CanStart`:** local achado; para `KILL`, um helicóptero na lista de veículos da facção do jogador (`ARC_VehicleClass` `HELI_TRANSPORT` ou `HELI_ARMED`, Fase 4); para `PREFAB`, o GUID do destroço; vaga `CREW` de 2 (`why = "no_budget"`).
3. **`Start`:**
   - destroço: `KILL` → criar o helicóptero no chão, vazio, e `SetHealthScaled(0)` no gerenciador de dano dele (como a S32); `PREFAB` → criar o destroço; `NONE` → nada (texto `evt.heli_down_nowreck`);
   - `SetExternalReserve("EVT", 2)`; `SpawnOwnedSquad("EVT", HELI_CREW, facção do jogador, local a 10–15 m do destroço, 2, local, CREW)`; `null` → apagar o destroço, reserva 0, `false`;
   - com `WND` ligado: `ForceDowned(membro, eventMaxMin × 60)` nos dois (não sangram antes do fim do evento); sem `WND`: em pé, ordem de manter posição no local;
   - anúncio `evt.heli_down_start` (`SECTOR`) com o setor mais perto; marcador no destroço, arredondado a 50 m.
4. **`Step`** (1 s):
   - **seguir:** tripulante vivo e de pé (não `IsDowned`) a até `escortRangeM` do jogador → o grupo recebe a cada 5 s um waypoint de movimento até a posição do jogador (o mesmo waypoint de movimento do diretor; os antigos são apagados). Primeira vez: `Say(COMMAND, "evt.heli_down_follow", ..., <o tripulante>, "EVT")` e log `Heli crew follow`;
   - jogador a mais de `escortRangeM × 4` por 30 s: param no lugar (ordem de manter posição) até ele voltar;
   - **resgatado:** um tripulante vivo numa célula da facção do jogador, ou a até `escortRangeM` de uma (sem `FRT`, a até 50 m do ponto de surgimento aliado) → `DONE reason=rescued` (recompensa na hora);
   - todos mortos → `FAILED reason=crew_lost`; `eventMaxMin` → `FAILED reason=timeout`.
5. **`Cleanup`:** tripulantes vivos ficam parados; 60 s depois, apagados assim que estiverem fora da vista do jogador (`RemoveSquad(s, true)`), e a reserva volta a 0; o destroço é apagado fora da vista. Mortos seguem a limpeza de corpos de hoje.
6. Fim: `evt.heli_down_done` ou `evt.heli_down_failed` (`SECTOR`).

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `SCR_DamageManagerComponent.SetHealthScaled` num helicóptero | apêndice A §5; S32 | Conhecida (efeito pela S32) |
| Caído (`ForceUnconsciousness`, segurar o estado) | `fase-3/E5` INF-01 | Do `WND` |
| `ARC_LandingZoneFinder` (declividade) | `Flight/ARC_LandingZoneFinder.c` | Conhecida |
| Waypoint de movimento, manter posição | Diretor; `INF` | Conhecida |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `evt.heli_down_start` | QG: helicóptero aliado abatido perto de %1. Há sobreviventes: tragam-nos até um setor nosso. | HQ: friendly helicopter down near %1. There are survivors: bring them to one of our sectors. |
| `evt.heli_down_nowreck` | QG: tripulação aliada isolada perto de %1. Tragam-nos até um setor nosso. | HQ: friendly crew stranded near %1. Bring them to one of our sectors. |
| `evt.heli_down_follow` | Estamos com você. | We're with you. |
| `evt.heli_down_done` | QG: tripulação em segurança. | HQ: crew is safe. |
| `evt.heli_down_failed` | QG: perdemos a tripulação. | HQ: we lost the crew. |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Destroço | `Event start ... type=HELI_DOWN ... wreck=<S32_MODE>`; nenhuma morte de tripulante nos 10 s seguintes (`[ARC][WND]` ou `Health`) |
| Teto | `External reserve owner=EVT n=2` antes de `Owned squad ... kind=HELI_CREW ... mode=CREW`; `n=0` depois do fim |
| Caídos | Com `WND`: dois `[ARC][WND] Downed victim=... by=null limit=480` |
| Seguir | `Heli crew follow ... dist ≤ 50`; os tripulantes andam até o jogador (nota de entrega) |
| Resgate | `Event done ... reason=rescued` → `[ARC][REQ] Earn reason=EVENT pts=2000` no mesmo segundo |
| Fora do esquadrão | Nenhum tripulante no roster (`[ARC][INF]` sem mudança de tamanho do esquadrão do jogador) |
| Falha | `crew_lost` sem `Earn` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E4 (helicóptero abatido)
O que mudou: evento novo. Um helicóptero aliado cai longe de você; o QG pede que traga a tripulação até um
  setor seu. Socorra os dois tripulantes caídos; quando você chega perto, eles o seguem.
Experimente à vontade: preset F61-eventos com debugging.forceEvent = "HELI_DOWN".
Padrões em uso: QT-71. Troque em events.escortRangeM e req.eventHeliDown.
O que o agente vai ler: Event start/done/failed, Heli crew follow, [ARC][WND] Downed, Earn reason=EVENT.
Pergunta: a tripulação seguiu bem? O local ficou longe demais?
```

## Registro de implementação

*(vazio — preencher ao concluir: `S32_MODE` usado; como o `ForceDowned` entrou no `WND`; distância média do local ao jogador)*
