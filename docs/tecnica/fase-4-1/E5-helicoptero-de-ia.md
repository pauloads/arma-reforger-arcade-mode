# E5 — Helicóptero armado de apoio

> **Objetivo:** pedido o apoio, um helicóptero armado aliado aparece atrás da linha, voa até o ponto, orbita por 90 s, e os artilheiros de porta atacam os inimigos que veem. Abatido, o apoio acaba. No fim, ele vai embora e some fora da vista. A tripulação passa pelo orçamento de IA. O piloto é a IA vanilla, se a S18 provou que ela voa; senão, é a sessão destacada do voo assistido (`fase-4/E2b`).
> **Requisitos:** SEQ-02 (critério: "o helicóptero orbita o ponto por 90 s e ataca os inimigos detectados; se for abatido, o apoio acaba"). Tarefas SEQ-02-T10 a SEQ-02-T13.
> **Decisões:** `D-113` (piloto de IA só em aeronave de apoio, nunca na do jogador), `D-114` (sessão destacada), `D-112` e `D-34` (tripulação pelo orçamento, reserva do dono `SEQ`), `D-118`. **Riscos:** `R-79`, `R-81`.
> **Depende de:**
> - **Portão (`D-102`):** `fase-2/E0` aprovada com `flight.autopilotActuator = "PHYSICS"`. Sem ele, **não comece**: registre "esperando o portão do `PHYSICS`" e mantenha o helicóptero indisponível (`why = "gate"`, E1).
> - E0, linha S18 da tabela de decisão.
> - Se `gunshipPilot` resolver para `AER`: `fase-4/E2b` no código (`ARC_DetachedFlight`).
> - E1 (`ARC_Support`, `Call`, `OwnsKill`).
>
> **Ramo:** `fase-4-1`.
> **Saída:**
> ```
> [ARC][SEQ] Gunship spawned prefab=<p> pilot=AI|AER crew=3 where=HELIPAD|REAR dist=<m>
> [ARC][ESC] External reserve owner=SEQ n=3 total=<n>
> [ARC][SEQ] Gunship on station after=<s>s
> [ARC][SEQ] Gunship ended reason=done|shot_down|pilot_taken kills=<n> after=<s>s
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `seq.gunshipDurationSec` | 90 (especificação) | — |
| `seq.gunshipOrbitRadiusM`, `gunshipAltitudeM` | 300, 150 | — |
| `seq.gunshipDoorGunners` | 2 | — |
| `seq.gunshipPilot` | `"AUTO"` (`AI` se a S18 passou; senão `AER`) | — |
| `seq.tier10Fallback` | `"NONE"` até esta etapa ligar o helicóptero | `QT-52` |

## Regras que valem nesta etapa

- **`D-113`:** o piloto de IA só existe nesta aeronave de apoio, nunca numa aeronave que o jogador pilota ou pilotou. Com `pilot = AER`, o assento do piloto fica vazio.
- **Teto (`D-34`, `D-112`, `D-153`).** A tripulação (piloto, se `AI`, mais os artilheiros) passa por `AllowedSquadSize(f, n, ARC_EBudgetMode.CREW)` (tudo ou nada, sem o piso `squadSizeMin`, que recusaria uma tripulação de 3; `fase-4-1/E1`, CORE-T27). A reserva `SetExternalReserve("SEQ", n)` vale enquanto houver tripulante vivo. **Sem vaga, o `Start` falha com `no_budget`, e o apoio volta ao estoque** (`D-118`), porque o `Call` só gasta no sucesso.
- **A tripulação não entra no diretor** (como a guarnição do ART, `Support/ARC_MortarTeam.c:68`). O `SEQ` é dono dela. A presença da frente (Fase 4 E3) a conta como peso 0, porque está no ar.
- **Um helicóptero de apoio por vez.**
- **Por quadro**, só a sessão destacada do `AER`, se for o piloto, dentro do teto de 0,3 ms da `D-47`. O `SEQ` corre a 0,25 s.
- **Desligável:**
  - sem o portão, ou com `modules.aer = false` e `pilot = AER`, fica indisponível (`gate`);
  - `modules.seq = false`: nada roda.
- **Enforce:** tripulação em `ref array<IEntity>` limpa no `Stop` e no `OnSkirmishEnd`; reserva devolvida em todo caminho de fim.
- **Parte comum em `ARC_SupportHeli` (`D-156`, sabatina 9).** A criação no `FindAirSpawn`, a tripulação, a reserva por dono, o piloto, a saída fora da vista, a limpeza e os fins `pilot_taken` e `shot_down` ficam numa classe sem tick, `Streak/ARC_SupportHeli.c`, com o roteiro `ORBIT`; o `ARC_SupportGunship` passa a usá-la e guarda só o que é do apoio armado (órbita, ataque, crédito). A `fase-6-1/E6` (inserção, AER-11) acrescenta o roteiro `INSERT` sobre a mesma classe.
- **Fora do registro da Fase 5 (`D-155`).** Se a `fase-5/E1` estiver no código (`ARC_AircraftRegistry`), o `SEQ` marca a aeronave de apoio com `ARC_AircraftRegistry.ExcludeSupport(vehicle)` logo depois de criá-la: ela nunca ganha barra nem despistador, mesmo com o jogador a bordo.
- **Rádio (`D-140`).** Se a classe `ARC_Radio` (`fase-6/E1`) já existir no código, os avisos desta etapa (`seq.gunship_*`) nascem como `ARC_Radio.Say(...)`; senão, no `Notify`, e a `fase-6/E4` os migra.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Streak/ARC_SupportGunship.c` | Disponibilidade, criação, voo, ataque, fim (SEQ-02-T10 a T13), sobre o `ARC_SupportHeli` |
| `Streak/ARC_SupportHeli.c` | **Novo** (`D-156`). Parte comum dos helicópteros de apoio, sem tick: criação no `FindAirSpawn`, tripulação, reserva por dono, piloto, saída fora da vista, limpeza, `pilot_taken`, `shot_down`; roteiro `ORBIT` (SEQ-02-T11 a T13) |
| `Flight/ARC_DetachedFlight.c` (Fase 4 E2b) | Modo novo `StartOrbitAt` (SEQ-02-T12, só com `pilot = AER`) |
| `Economy/ARC_ReqSpawner.c` (Fase 4 E6) | `FindAirSpawn` público (heliponto ou fundo), reaproveitado (SEQ-02-T11) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## SEQ-02-T10 — Disponibilidade e piloto

`IsAvailable(out why)`, na ordem:

| `why` | Teste |
|---|---|
| `gate` | `flight.autopilotActuator != "PHYSICS"`, ou a constante `GATE_PHYSICS_OK` falsa. Ela é escrita no registro desta etapa com a data da aprovação |
| `no_heli` | nenhum prefab `HELI_ARMED` na facção do jogador (`ARC_VehicleClass`, Fase 4 E5). O plano B é um `HELI_TRANSPORT` com metralhadoras de porta (`ARC_SeatSwitcher.GetDoorGuns` no prefab, lido sem criar). Sem nenhum dos dois, `no_heli` |
| `gate` | piloto resolvido `AER` e sem `ARC_DetachedFlight` no código (`fase-4/E2b` não feita) ou `modules.aer = false` |
| `busy` | um helicóptero de apoio já ativo, ou a sessão destacada do `AER` ocupada (passagem da TRC-02 em curso) |

**Piloto:**
- `gunshipPilot = "AUTO"` resolve pela constante `S18_PASSED` (registro da E0 da 4.1): `AI` se verdadeira, `AER` se falsa;
- `"AI"` e `"AER"` forçam.

O valor resolvido entra no log de criação.

## SEQ-02-T11 — Criação

`Start(pos, via, why)`:

1. **Tripulação.**
   - `n = doorGunners + (pilot == AI ? 1 : 0)`, escrito sem ternário: `n = doorGunners; if (pilotIsAi) n++;`;
   - `doorGunners` vai até o número de metralhadoras de porta do prefab;
   - `allowed = director.AllowedSquadSize(f, n, CREW)` (`D-153`). Se `allowed < n`, `why = "no_budget"` e falha. Não há tripulação menor: o piloto é obrigatório no modo `AI`, e um artilheiro sozinho não justifica o apoio.
2. **Lugar.** `ARC_ReqSpawner.FindAirSpawn(faction, out pos, out where)`: heliponto aliado a até `req.helipadSearchM`; senão, fundo aliado a ≥ `req.airSpawnMinFrontM` da frente (Fase 4 E6, REQ-02-T4). Sem lugar: `no_place`.
3. **Reserva:** `director.SetExternalReserve("SEQ", n)`.
4. **Criação.**
   - Helicóptero pelo caminho de criação de veículo da Fase 4 (`ARC_ShopModule.SpawnVehicleAt`).
   - Grupo `SCR_AIGroup` da facção, pelo prefab que o diretor usa.
   - Personagens da facção (o fuzileiro do `ARC_ContentCatalog`) criados direto nos assentos: piloto, se `AI`, e uma metralhadora de porta por artilheiro. Use o caminho do ART para pôr a guarnição na arma (`SeatGunner`, `Support/ARC_FireSupportModule.c:503`) ou o da S18, o que a E0 provou.
   - O `SEQ` guarda helicóptero, grupo e tripulação.
5. **Falha no meio.** Se algo falhar depois da criação começar: apaga o que criou, devolve a reserva (`SetExternalReserve("SEQ", 0)`), `why = "spawn_failed"`.
6. Log `[ARC][SEQ] Gunship spawned prefab=<p> pilot=<AI|AER> crew=<n> where=<w> dist=<m do alvo>`. Aviso `seq.gunship_inbound` ("Helicóptero de apoio a caminho") por 4 s.

## SEQ-02-T12 — Voo e ataque

**Piloto `AI`:**
- waypoint de movimento até o ponto, a `gunshipAltitudeM`, pelo tipo que a S18 usou;
- ao chegar (a menos de `gunshipOrbitRadiusM` do ponto), waypoint de patrulha ou órbita em volta do ponto. Sem waypoint de órbita, quatro waypoints de movimento em cruz, a `gunshipOrbitRadiusM`, em ciclo, refeitos quando o grupo completa o último;
- `m_fOnStationAt = Now` e log `Gunship on station after=<s>s`.

**Piloto `AER`:**
- `ARC_DetachedFlight.StartOrbitAt(vehicle, center, radius, altitudeAgl, holdSec)`, modo novo da sessão destacada;
- é o `Start` da E2b com o centro dado, raio e altura da órbita trocados pelos parâmetros (`m_Guide.StartOrbit` com o `m_fOrbitRadius` e o `m_fOrbitAgl` ajustados antes do `Engage`), sem pouso no fim;
- se a guia não levar a aeronave até o círculo partindo de longe, use antes um trecho de voo nivelado (`StartLevel`) com rumo ao centro, até 1,5 × raio, e registre;
- o fim chama `Release("support_done")` só depois da saída (T13).

**Ataque.** Os artilheiros de porta são IA vanilla e atiram no que percebem. Para "ataca os inimigos detectados", a cada 5 s o `SEQ` passa a eles o conhecimento dos inimigos a até 400 m do ponto, pelo mesmo caminho que o drone usa sem `MRK` (E2, plano A da S10 da Fase 3). Não há marca na tela.

**Crédito.** `OwnsKill(victim, pos)` (E1, CORE-T29): verdadeiro se o instigador é o helicóptero ou um tripulante; ou se a vítima está a até 400 m do ponto, entre `m_fOnStationAt` e o fim + 10 s, e o instigador não é o jogador nem um soldado do diretor. O crédito é `SUPPORT` (0,5) e não conta na sequência.

## SEQ-02-T13 — Fim

| Fim | Quando | Ação | Log |
|---|---|---|---|
| `done` | `Now >= m_fOnStationAt + gunshipDurationSec` | Saída: `AI` com waypoint até o ponto de criação; `AER` com `StartLevel` rumo ao fundo aliado. Quando a aeronave está fora da vista do jogador e a mais de 800 m dele, ou 60 s depois da saída fora da vista, apaga a aeronave e a tripulação e devolve a reserva | `Gunship ended reason=done kills=<n> after=<s>s`; depois `Gunship removed` |
| `shot_down` | aeronave destruída (dano destruído) | O apoio acaba já. Tripulantes vivos no chão ficam como sobra (molde do `m_aLeftover` do ART): apagados fora da vista. A reserva cai ao número de sobras e vai a 0 quando a última some | `Gunship ended reason=shot_down` |
| `pilot_taken` | só com `AER`: alguém sentou no piloto (o jogador) | A destacada solta (E2b). O apoio acaba; a aeronave fica com quem pilota. Os artilheiros ficam a bordo como sobra do `SEQ` (reserva mantida) até morrerem ou a aeronave ficar vazia de jogador e fora da vista | `Gunship ended reason=pilot_taken` |
| `crew_lost` | todos os tripulantes mortos, aeronave inteira | O apoio acaba; a aeronave vazia é apagada fora da vista. No modo `AER`, antes disso a destacada pousa (`LandNow`) | `Gunship ended reason=crew_lost` |
| `scope` | `OnSkirmishEnd` ou `DECIDED` | Apaga tudo já, inclusive na vista, e devolve a reserva | `Gunship ended reason=scope` |

Aviso no fim: `seq.gunship_done` ou `seq.gunship_down`, por 4 s. É um aviso de fim de apoio, não de abate (§1.4).

**`tier10Fallback`.** Com esta etapa pronta e o helicóptero disponível, o 10º abate libera o helicóptero (E1, SEQ-01-T3), e a `QT-52` deixa de valer. Registre no `02` que ela foi fechada pela E5.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `AllowedSquadSize(..., CREW)`, `SetExternalReserve(owner, n)` | Fase 4 E1 (CORE-T23); modo `CREW` da `fase-4-1/E1` (CORE-T27, `D-153`) |
| `FindAirSpawn` (heliponto ou fundo) | Fase 4 E6 (REQ-02-T4) |
| Assento na arma (`SeatGunner`) | `Support/ARC_FireSupportModule.c:503` |
| Waypoints de aeronave | S18 (prefabs por `rdb_lookup.py`) |
| `ARC_DetachedFlight` | Fase 4 E2b |
| `ARC_SeatSwitcher.GetDoorGuns` | `Flight/ARC_SeatSwitcher.c:42` |
| `SCR_DamageManagerComponent.IsDestroyed` | `Flight/ARC_FlightModule.c:200` |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `seq.gunship_inbound` | Helicóptero de apoio a caminho | Gunship inbound |
| `seq.gunship_on_station` | Helicóptero de apoio no ponto: %1 s | Gunship on station: %1 s |
| `seq.gunship_done` | Helicóptero de apoio saindo | Gunship leaving |
| `seq.gunship_down` | Helicóptero de apoio abatido | Gunship shot down |
| `seq.refused_gate` | Helicóptero ainda não disponível | Gunship not available yet |
| `seq.refused_no_heli` | Sua facção não tem helicóptero armado | Your faction has no gunship |
| `seq.refused_no_budget` | Sem vaga para a tripulação agora | No room for the crew right now |
| `seq.refused_spawn_failed` | O helicóptero não pôde ser criado | The gunship could not be created |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Orbita o ponto por 90 s (SEQ-02) | `Gunship on station`, e 90 s depois `Gunship ended reason=done` | preset `F41-seq` e pedido pela roda |
| Ataca os inimigos detectados (SEQ-02) | `Kill credited: reason=SUPPORT` durante a missão, ou tiros dos artilheiros (nota do usuário) | sessão livre |
| Abatido, acaba (SEQ-02) | `Gunship ended reason=shot_down` logo depois da destruição | sessão livre (oportunidade) |
| Teto | `External reserve owner=SEQ n=<crew>` no começo e `n=0` no fim; `Health total` nunca acima do teto | `grep` |
| Sem vaga, volta ao estoque | `Call refused ... reason=no_budget` e o estoque continua (`Summary ... stock=...G1`) | intensidade extrema |
| `D-113` | nenhum piloto de IA em aeronave do jogador; com `AER`, o assento do piloto vazio até o fim | registro |
| Custo | com `AER`, a linha de custo do `AER` < 0,3 ms | `logging.aer = DEBUG` |
| Sem sobra | `Gunship removed` e nenhuma entidade da missão depois de 2 min | `Health chars` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E5 (helicóptero de apoio)
O que mudou: o 10º abate seguido (ou a compra no F6) libera o helicóptero armado. Pedido na roda,
  ele sai de trás da linha, voa até o ponto, orbita por 90 s e os artilheiros atiram nos inimigos
  que veem. Se for abatido, o apoio acaba. Depois ele vai embora e some.
Experimente à vontade: peça o helicóptero sobre uma posição inimiga e observe; peça com muita IA
  na tela (intensidade extrema) para ver a recusa por falta de vaga.
Padrões em uso: 90 s, órbita de 300 m a 150 m de altura, 2 artilheiros (seq.gunship*);
  piloto <IA do jogo / piloto automático do mod> (seq.gunshipPilot, conforme a prova automática).
O que o agente vai ler: "Gunship spawned/on station/ended", "External reserve owner=SEQ",
  "Kill credited: reason=SUPPORT".
```

## Registro de implementação

*(vazio — preencher ao concluir: data e linha da aprovação do `PHYSICS`; resultado da S18 e piloto usado; prefab usado por facção; se o voo até o círculo precisou do trecho nivelado; quadro de evidências marcado; `QT-52` fechada)*
