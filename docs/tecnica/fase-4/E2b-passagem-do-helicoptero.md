# E2b — Passagem do helicóptero na troca voluntária

> **Objetivo:** pilotando um helicóptero no ar, o jogador aperta F1 e troca de corpo. A aeronave não cai: o corpo antigo vai a um assento de passageiro e o voo assistido continua sem ninguém a bordo controlando (sessão destacada do `AER`). A aeronave orbita por 2 min e pousa sozinha. **Nenhum soldado de IA pilota** (`D-113`): o "piloto de IA" do critério da TRC-02 é o piloto automático do mod.
> **Requisitos:** TRC-02, critério "ao trocar pilotando, o piloto de IA assume". Tarefas TRC-02-T8 a TRC-02-T11.
> **Decisões:** `D-102` (portão), `D-113`, `D-114`, `D-115`; `D-47`/`D-48` (ajustadas pela `D-114`); `D-76` (árbitro da Fase 2.1). **Riscos:** `R-79`, `R-81` (destacada × árbitro), `R-65`.
> **Depende de:**
> - **Portão (`D-102`):** a `fase-2/E0` aprovada com `flight.autopilotActuator = "PHYSICS"`, registrada no `02-decisoes-riscos-questoes.md`. Sem isso, **não comece**: a E2 continua recusando a troca no ar. Se a E0 escolher `AUTOHOVER`, esta etapa é cancelada, e a recusa vira o comportamento final (registre na `D-114`).
> - E2 (troca voluntária).
> - Fase 2 E5 no código (órbita, pouso automático, troca de assento, estado `AUTOPILOT`).
>
> **Ramo:** `fase-4`, ou o ramo em que a Fase 2 estiver quando o portão abrir. Registre qual.
> **Saída:**
> ```
> [ARC][AER] Session detached vehicle=<prefab> mode=ORBIT_THEN_LAND orbit=120s
> [ARC][AER] Detached autoland start
> [ARC][AER] Detached landed after=<s>s vs=<m/s>
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `swap.airbornePilot` | `"ORBIT_THEN_LAND"` (`"LAND"`: pousa já; `"REFUSE"`: mantém a recusa da E2) | `QT-48` |
| `swap.detachedOrbitSec` | 120 (0 = pousa já, igual a `"LAND"`) | `QT-48` |

## Regras que valem nesta etapa

- **`D-113`:** o assento do piloto fica vazio durante toda a sessão destacada. Nenhum código desta etapa põe personagem no assento do piloto, nem o corpo antigo.
- **No máximo uma sessão destacada (`D-114`).** Se já existe uma, a troca no ar é recusada (`reason=detached_busy`).
- **Nota (sabatina 9, `D-155`):** a `D-114` passa a dizer "sem o jogador **no assento do piloto**" (em vez de "sem o jogador a bordo"): a sessão destacada admite o jogador como passageiro de uma aeronave de apoio (inserção da `fase-6-1/E6`). Nesta etapa nada muda: o jogador já saiu do corpo antigo.
- **Só com o core em `RUNNING`.** `OnSkirmishDetached`, `DECIDED` sem recomeço e o fim da escaramuça soltam a destacada (`Release("scope")`). A aeronave cai como cairia sem o mod; registre se acontecer.
- **Custo (`D-47`):** a destacada e a sessão do jogador, somadas, ficam abaixo de 0,3 ms por quadro, sem `TraceMove` por quadro. A busca de pouso usa o `ARC_LandingZoneFinder` em passos, como na Fase 2.
- **Por quadro, só com sessão.** Sem sessão do jogador e sem destacada, o tick do `AER` continua saindo cedo.
- **Árbitro da Fase 2.1 (`D-76`).** Se a `fase-2-1/E1` estiver no código, a destacada entra como intenção de menor prioridade e nunca pede o mouse nem a câmera. Sem a Fase 2.1, nada a fazer.
- **Desligável:**
  - `swap.airbornePilot = "REFUSE"`, `modules.aer = false` ou `flight.autopilotActuator != "PHYSICS"`: volta a recusa da E2, sem erro.
  - `modules.trc = false`: nada desta etapa roda.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_DetachedFlight.c` | **Novo.** Sessão destacada: sessão, guia, atuador físico, busca de pouso próprios (TRC-02-T8) |
| `Flight/ARC_FlightModule.c` | `CanDetach`, `Detach`, `IsDetachedOn`, `GetDetached`; tick da destacada; `OnBodyChanged` não solta a destacada (TRC-02-T8, T10) |
| `Player/ARC_BodySwapModule.c` | Ramo aéreo da troca voluntária (TRC-02-T9) |
| `Player/ARC_VehicleSeat.c` | `IsAirbornePilotCase` passa a separar "recusa" de "passagem" (TRC-02-T9) |
| `Director/ARC_DirectorModule.c` | `ARC_Squad.m_bHold` respeitado pelo planejador (TRC-02-T10) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## TRC-02-T8 — Sessão destacada no `AER`

**`Flight/ARC_DetachedFlight.c`** reaproveita as peças da Fase 2, sem copiar lógica:

```
class ARC_DetachedFlight
{
    protected ref ARC_HeliSession m_Session = new ARC_HeliSession();
    protected ref ARC_FlightGuidance m_Guide = new ARC_FlightGuidance();
    protected ref ARC_FlightIntent m_Intent = new ARC_FlightIntent();     // sempre neutra
    protected ref ARC_HeliTarget m_Target = new ARC_HeliTarget();
    protected ref ARC_PhysicsActuator m_Physics = new ARC_PhysicsActuator();
    protected ref ARC_LandingZoneFinder m_Lz = new ARC_LandingZoneFinder();
    protected float m_fStartedAt;
    protected float m_fOrbitUntil;     // 0 = pousar já
    protected IEntity m_OldBody;       // não dono; só para o log e para a volta ao esquadrão

    bool Start(IEntity vehicle, IEntity oldBody, string mode, float orbitSec, ARC_CfgFlight cfg);
    void Step(float dt, ARC_CfgFlight cfg);     // chamado pelo AER a cada quadro
    void Release(string reason);
    bool IsActive();
    IEntity GetVehicle();
    void LandNow(string why);                    // corta a órbita e começa o pouso
}
```

`Start`:
1. `m_Session.Acquire(vehicle)` e telemetria.
2. `m_Guide.Engage(tm)`.
3. Com `mode = "ORBIT_THEN_LAND"` e `orbitSec > 0`: `m_Guide.StartOrbit(tm.m_vPos com Y no chão, ARC_SeatSwitcher.OrbitDirFor(vehicle), cfg, tm)` e `m_fOrbitUntil = Now + orbitSec`. O centro é o ponto sob a aeronave, para não seguir a mira de um jogador que já não está a bordo.
4. Sem órbita: `LandNow("mode")`.
5. `m_Session.SetEngaged(true, m_Physics, false)` (piloto não é o jogador).
6. Log `[ARC][AER] Session detached vehicle=<prefab> mode=<m> orbit=<s>s agl=<m>`.

`Step(dt, cfg)` (no lugar da cadeia intenção → guia → atuador do `DoTick`, sem teclas nem HUD):
- Solta se:
  - a aeronave foi destruída (`Release("destroyed")`);
  - alguém sentou no piloto (`Release("pilot_taken")`, caso tratado na T10);
  - passou `ARC_HeliSession` inválida (`Release("lost")`).
- Ao chegar o `m_fOrbitUntil`, chama `LandNow("orbit_done")`.
- **Pouso.** `LandNow` chama `m_Guide.StartAutoland(tm)` e `m_Lz.Start(...)`, como o `StartAutoland` do módulo (`Flight/ARC_FlightModule.c:627-636`). O passo do `m_Lz` é o mesmo do módulo, com o orçamento da `flight.*`.
  - Se o `m_Lz` falhar: tenta de novo com raio dobrado, uma vez. Se falhar de novo, pousa no lugar com a descida lenta do `StartAutoland` (o que a Fase 2 faz sem lugar).
  - Log: `[ARC][AER] Detached autoland start` e, se for o caso, `Detached autoland no zone; landing in place`.
- **Toque.** `IsStillOnGround` (`ARC_FlightGuidance.c:634`) por 2 s:
  - liga o freio;
  - desliga o motor pelo caminho que a Fase 2 usa ao soltar no chão (`SetKeepBrake(true)`);
  - log `[ARC][AER] Detached landed after=<s>s vs=<m/s>`;
  - `Release("landed")`.
- **Logs de soltura.** Toda soltura escreve `[ARC][AER] Detached released reason=<r> after=<s>s`.

**`ARC_FlightModule`:**
- `protected ref ARC_DetachedFlight m_Detached = new ARC_DetachedFlight();`
- `bool CanDetach(IEntity vehicle, out string why)`. Verdadeiro só se:
  - `flight.autopilotActuator == "PHYSICS"` (senão `why = "actuator"`);
  - o `ARC_Core` está `RUNNING` (`why = "scope"`);
  - `!m_Detached.IsActive()` (`why = "busy"`);
  - `m_Session.IsActive()` e `m_Session.GetVehicle() == vehicle` (`why = "no_session"`);
  - `IsSupported(vehicle)` (`why = "unsupported"`).
- `bool Detach(IEntity vehicle, IEntity oldBody, string mode, float orbitSec)`:
  - solta a sessão do jogador com `Release("detached")` **sem** devolver o controle ao vanilla (o freio e o motor ficam como estão);
  - chama `m_Detached.Start(...)`.
- `bool IsDetachedOn(IEntity vehicle)` e `static ARC_DetachedFlight GetDetached()`.
- **Nota (sabatina 9, `D-155`):** a `fase-6-1/E6` acrescenta ao `ARC_DetachedFlight` o modo `StartRoute(vehicle, points, altitudeAgl)` (rota da inserção) e, só nele, aceita `oldBody` nulo (aeronave de apoio que o jogador nunca pilotou). O `Start` desta etapa continua exigindo o corpo antigo.
- **Tick.** `Tick(dt)`: depois do `DoTick` do jogador, `if (m_Detached.IsActive()) m_Detached.Step(dt, cfg)`. A saída cedo do `DoTick` ("jogador fora de helicóptero") **não** pula a destacada. O contador de custo (`m_iPerfMs`) soma os dois.
- `Shutdown()` e `OnSkirmishDetached()` chamam também `m_Detached.Release(...)`.

## TRC-02-T9 — O ramo aéreo da troca

`ARC_VehicleSeat.AirborneCase(IEntity body)` devolve:
- `"NONE"`: fora do ar;
- `"PILOT"`: no piloto, no ar;
- `"EMPTY_PILOT"`: passageiro, piloto vazio, no ar.

Fica o `IsAirbornePilotCase(body) = AirborneCase(body) != "NONE"`.

Em `VoluntaryBlockReason()`, o motivo `airborne_pilot` passa a valer só quando:
- `swap.airbornePilot == "REFUSE"`;
- ou `!AER.CanDetach(vehicle, why)`. Nesse caso o motivo é `airborne_pilot`, com `why` no log: `Voluntary refused reason=airborne_pilot why=<why>`. Com `why = busy`, o aviso é `swap.refused_detached_busy`.

No caso `EMPTY_PILOT` sem sessão do jogador (piloto automático sem sessão não existe), recusa com `why = no_session`.

**Na conclusão do `SwapTo` voluntário** (TRC-02-T3 da E2), com `AirborneCase(m_VoluntaryOrigin) != "NONE"` guardado **antes** da posse:

1. Se o caso é `"PILOT"`, o corpo do jogador sai do piloto **antes** da posse: `ARC_SeatSwitcher.SwitchTo(player, passengerSlot, cfg.flight.seatSwitchMethod)`, para o primeiro assento livre que não seja piloto nem metralhadora de porta.
   - Isso é o mesmo que a tecla de troca de assento da Fase 2 faz.
   - O `AER` passa a `AUTOPILOT` e segura o voo enquanto a troca não acaba, mas só se houver modo que o piloto automático segure. Por isso, antes do `SwitchTo`, peça `m_Guide.SetHoverLock(tm)` pelo método público novo `AER.HoldForHandoff()`.
   - Espere o `SwitchTo` terminar (`m_Seats.IsPending() == false`, no máximo 3 s; senão, cancela a troca com `Voluntary swap failed method=seat`).
   - Sem assento livre: recusa com `reason=no_seat` antes de abrir a tela. Esse teste entra no `VoluntaryBlockReason`.
2. `AER.Detach(vehicle, playerBody, cfg.swap.airbornePilot, cfg.swap.detachedOrbitSec)`. Se falhar, cancela a troca (`Voluntary swap failed method=detach`), e o jogador continua no assento de passageiro, com o `AUTOPILOT` normal.
3. Só então `Possess(target, voluntaryMethod)`.
4. O `AER.OnBodyChanged` solta só a sessão do jogador (`body_changed`), nunca a destacada.

Log da passagem: `[ARC][TRC] Airborne handoff case=PILOT|EMPTY_PILOT vehicle=<prefab> agl=<m>`.

## TRC-02-T10 — O corpo antigo e as interrupções

**Corpo antigo durante o voo.** No `HandleOldBody` (E2), se o corpo está numa aeronave com destacada:
- `director.AdoptBody(old, faction)` com `m_bHold = true` (`via=HOLD`);
- o planejador do diretor pula esquadrões `m_bHold`: um teste no topo do laço de planejamento, sem outra lógica;
- isso evita uma ordem de movimento que faça a IA desembarcar no ar.

Ao pousar (`Detached landed`), `MoveMember(old, holdSquad, NearestAlliedSquadWithRoom(...))`. Se não houver esquadrão com vaga, o de 1 só perde o `m_bHold`. Log `[ARC][TRC] Old body released from hold -> squad=<id>`.

**Interrupções:**

| Situação | Comportamento | Log |
|---|---|---|
| O jogador (corpo novo) senta no piloto da aeronave destacada | A destacada solta (`pilot_taken`) e a sessão normal do jogador assume no mesmo quadro (o `DoTick` adquire) | `Detached released reason=pilot_taken`; `Session on` |
| O jogador assume o piloto de **outra** aeronave | A destacada chama `LandNow("player_flying")` (`D-114`). As duas sessões coexistem até o toque | `Detached autoland start why=player_flying` |
| O corpo antigo sai da aeronave no ar | Só log, sem ação: `[ARC][TRC] Old body left aircraft agl=<m>` (`R-65`) | |
| Aeronave destruída | `Release("destroyed")` | |
| Escaramuça decidida ou encerrada | `Release("scope")`. Com "Recomeçar", tudo some com a limpeza do `StartSkirmish` | |
| Nova troca no ar com a destacada ativa | Recusa `detached_busy` | `Voluntary refused reason=airborne_pilot why=busy` |

## TRC-02-T11 — Custo, presets e critério

- **Custo.** Com `logging.aer = DEBUG`, a linha de custo do `AER` (`m_iPerfMs`) passa a mostrar `detached=<ms>`. A soma das duas sessões tem de ficar abaixo de 0,3 ms em média.
- **Sem preset novo.** O teste é a sessão livre, com um helicóptero comprado (E6) ou pela loja herdada fora da escaramuça. A passagem só vale **na** escaramuça, porque o core precisa estar `RUNNING`.
- **Estado do portão.** No registro, a linha "Portão `PHYSICS`: data da aprovação da `fase-2/E0` e linha do `02`".

## 3. API usada

Tudo vem da Fase 2 e já compila:
- `ARC_HeliSession`, `ARC_FlightGuidance` (`StartOrbit`, `StartAutoland`, `SetHoverLock`, `IsStillOnGround`), `ARC_PhysicsActuator`, `ARC_LandingZoneFinder` e `ARC_SeatSwitcher` (`GetSlots`, `GetDoorGuns`, `SwitchTo`, `OrbitDirFor`): `Flight/`;
- `CompartmentAccessComponent.GetVehicleIn`: `Flight/ARC_FlightModule.c:183`;
- `PilotCompartmentSlot.GetOccupant`: `:219`.

Nenhuma chamada nova ao motor.

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `swap.refused_detached_busy` | Outra aeronave ainda está pousando sozinha | Another aircraft is still landing by itself |
| `swap.refused_no_seat` | Sem assento livre para deixar o piloto | No free seat to leave the pilot in |
| `swap.handoff_notice` | A aeronave segue no piloto automático e vai pousar | The aircraft stays on autopilot and will land |

`swap.handoff_notice` aparece 3 s depois da posse, pelo `ARC_Notify`. **Rádio (`D-140`):** se a classe `ARC_Radio` (`fase-6/E1`) já existir no código, o aviso nasce como `ARC_Radio.Say(...)`; senão, no `Notify`, e a `fase-6/E4` o migra.

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| "Ao trocar pilotando, o piloto de IA assume" (lido pela `D-113`) | `Airborne handoff case=PILOT` → `Session detached` → `Voluntary swap ... took=<2s` → `Detached landed` | sessão livre com helicóptero |
| A aeronave não cai | nenhum `Detached released reason=destroyed` sem dano de combate no log | `grep "Detached released"` |
| Nenhum piloto de IA | depois de `Session detached`, nenhum ocupante no piloto até `landed` ou `pilot_taken` | registro (log DEBUG do `Step`) |
| Corpo antigo seguro | `Old body -> squad=<id> via=HOLD`, depois `released from hold`; nenhum `Old body left aircraft` | `grep "Old body"` |
| Retomada | `Detached released reason=pilot_taken` seguida de `Session on` | sessão livre |
| Custo (`D-47`) | `detached=` + sessão < 0,3 ms | `logging.aer = DEBUG` |
| Portão | sem `PHYSICS`: `why=actuator` e nenhuma `Session detached` | `config.patch` com `AUTOHOVER` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E2b (passagem do helicóptero)
O que mudou: pilotando no ar, F1 agora troca de corpo. Você vai para o novo soldado; o helicóptero
  fica orbitando por 2 min no piloto automático do mod (sem piloto de IA) e pousa sozinho por perto.
  O soldado que você deixou fica sentado como passageiro até o pouso.
Experimente à vontade: troque pilotando alto e baixo; volte para o helicóptero e assuma o piloto
  durante a órbita; troque e depois pilote outro helicóptero.
Padrões em uso: órbita de 120 s e pouso (swap.airbornePilot = "ORBIT_THEN_LAND", swap.detachedOrbitSec);
  "LAND" pousa já; "REFUSE" volta a pedir "Pouse antes de trocar".
O que o agente vai ler: "Session detached", "Detached landed after=", nenhum piloto de IA, custo < 0,3 ms.
```

## Registro de implementação

*(vazio — preencher ao concluir: data e linha da aprovação do `PHYSICS`; ramo usado; se o corpo antigo tentou desembarcar; custo medido; quadro de evidências marcado)*
