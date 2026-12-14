# E2 — Troca voluntária (no chão e em veículo terrestre)

> **Objetivo:** vivo e ativo, o jogador aperta F1 (ou escolhe "Trocar de corpo" na roda T). Abre a mesma tela de troca da morte, e ele assume um aliado em até 2 s. O corpo antigo continua no mundo como IA, no esquadrão dele.
> **Requisitos:** TRC-02. Critérios de aceite:
> - "trocar para um soldado a 400 m leva menos de 2 s";
> - "o corpo antigo continua lutando como IA".
>
> O do helicóptero ("ao trocar pilotando, o piloto de IA assume") fica na E2b. Tarefas TRC-02-T1 a TRC-02-T7.
> **Decisões:** `D-112`, `D-113`, `D-115`; `D-92` (bloqueio caído), `D-93` (teclas). **Riscos:** `R-65` (corpo antigo), `R-74` (corpo fora do teto), `R-77` (página de resultado × troca), `R-83` (tecla no piloto).
> **Depende de:** E1 (ação, `RequestVoluntary`, `ARC_EBudgetMode`, `MoveMember`, `AdoptBody`); E0, linhas S12 e P13 da tabela de decisão.
> **Ramo:** `fase-4`.
> **Saída:** `[ARC][TRC] Voluntary swap from=<id> to=<id> dist=412 took=1.3s`. Depois, `[ARC][TRC] Old body -> squad=<id> via=OWN aiActive=true`. Recusas com `Voluntary refused reason=<motivo>` e o aviso na tela.

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `ARC_VoluntarySwap` | F1 (ou a da P13) | `QT-47` |
| `swap.voluntaryShowCooldown` | `true` (a tela mostra "Troca disponível em N s" quando a recarga não acabou) | `QT-47` |
| `swap.showDistance` | `true` (cada linha da lista mostra a distância até o jogador) | `QT-47` |
| `swap.voluntaryCooldownSec` | 30 | `QT-47` |
| `swap.voluntaryEnemyBlockM` | 50 (0 desliga o bloqueio) | `QT-47` |
| `swap.airbornePilot` | até a E2b, sempre recusa no ar | `QT-48` |

## Regras que valem nesta etapa

- **Quando vale.** Escaramuça `RUNNING` (e não `DECIDED`, E4), estado `ALIVE` do `TRC`, corpo `ARC_Util.IsActive` (vivo e não caído, `D-92`), sem posse pendente, `swap.voluntaryEnabled = true`.
- **`assists.autoSwap` não se aplica:** a troca automática continua só na morte (`D-115`).
- **No ar, recusa** até a E2b: personagem dentro de um helicóptero a mais de `front.airborneAglM` (5 m) do chão, quando:
  - está no assento do piloto;
  - o assento do piloto está vazio;
  - ou o `AER` tem sessão ativa nessa aeronave.

  Como passageiro de um helicóptero no chão, a troca vale.
- **Teto (`D-34`, `D-112`).** A troca não cria nem apaga IA. O `TotalAlive` do diretor é o mesmo antes e depois, e o corpo antigo nunca fica fora de um `ARC_Squad`.
- **Fim da escaramuça.** A página de resultado (E4) tem prioridade: com `DECIDED`, F1 é recusado (`reason=decided`).
- **A sequência (4.1) não zera** na troca voluntária. Nesta etapa, nada a fazer; o `SEQ` ouve só `m_OnPlayerKilled`.
- **Teclas:** só a `ARC_VoluntarySwap` da E1 e a entrada da roda. Na tela, as teclas de sempre (Enter, Espaço, setas e, agora, Backspace para fechar).
- **Desligável:**
  - `modules.trc = false`: a ação não faz nada e a entrada some da roda;
  - `swap.voluntaryEnabled = false`: o mesmo, com `[ARC][TRC] Voluntary swap disabled by config` uma vez por partida.
- **Enforce:** sem ternário; `ref` só no que o módulo é dono; nenhum `CallLater` novo (a recarga é contada no `Tick` do `TRC`).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Player/ARC_BodySwapModule.c` | `RequestVoluntary`, filtros, modo voluntário, recarga, destino do corpo antigo (TRC-02-T1 a T5) |
| `Player/ARC_PossessionService.c` | `Possess(target, string methodOverride = "")` (TRC-02-T3) |
| `Player/ARC_VehicleSeat.c` | **Novo** (sem estado). `IsAirbornePilotCase(IEntity body)` e `SeatOf(IEntity body)` (TRC-02-T6) |
| `UI/ARC_SwapPage.c` | Modo voluntário: Backspace fecha, linha da recarga, distância por linha (TRC-02-T2) |
| `UI/ARC_CommandWheelPage.c` | Entrada "Trocar de corpo" (TRC-02-T7) |
| `Input/ARC_Input.c` | `OnCommandWheel` abre a roda só de apoio também com o `TRC` ligado (TRC-02-T7) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## TRC-02-T1 — Pedido e filtros

`ARC_BodySwapModule`:

```
protected float m_fVoluntaryReadyAt;        // ARC_Util.Now() a partir do qual vale de novo; 0 na partida
protected bool m_bVoluntary;                // a troca em curso (CHOOSING/POSSESSING) é voluntária
protected IEntity m_VoluntaryOrigin;        // corpo de onde saiu (não dono)
protected int m_iVoluntaryCount;            // para o Summary e o registro
protected int m_iVoluntaryRefused;

void RequestVoluntary(string via);          // "key" | "wheel"
string VoluntaryBlockReason();              // "" = pode; senão o motivo (chave curta)
float VoluntaryCooldownLeft();              // Math.Max(0, m_fVoluntaryReadyAt - ARC_Util.Now())
bool IsVoluntary() { return m_bVoluntary; }
```

`VoluntaryBlockReason()` testa, nesta ordem, e devolve o primeiro motivo:

| Motivo | Teste |
|---|---|
| `disabled` | `!Cfg().swap.voluntaryEnabled` |
| `not_running` | `!m_Core.IsRunning()` |
| `decided` | `m_Core.IsDecided()` (existe da E4; até lá, `false`) |
| `state` | `m_eState != ARC_ESwapState.ALIVE` |
| `pending` | `m_Core.GetPossession().IsPending()` |
| `downed` | `!ARC_Util.IsActive(body)` |
| `cooldown` | `VoluntaryCooldownLeft() > 0` |
| `enemy_near` | inimigo ativo a menos de `voluntaryEnemyBlockM` do corpo (abaixo); 0 = não testa |
| `airborne_pilot` | `ARC_VehicleSeat.IsAirbornePilotCase(body)` (TRC-02-T6) e a E2b ainda não ligada |
| `no_candidates` | `RefreshCandidatesFrom(body)` deixa a lista vazia |

O inimigo perto reaproveita a lista de esquadrões do diretor, sem traçado: algum membro `IsActive` de esquadrão de facção hostil, ou da guarnição do ART inimigo, a menos de `voluntaryEnemyBlockM` (`ARC_Util.DistXZ`). Isso é O(soldados), uma vez por pedido.

`RequestVoluntary(via)`:

1. `string r = VoluntaryBlockReason()`.
2. Com `r` não vazio:
   - `m_iVoluntaryRefused++`;
   - `ARC_Log.Info("TRC", "Voluntary refused reason=" + r + " via=" + via)`;
   - mostra `ARC_Loc.T("swap.refused_" + r)` pelo `ARC_Notify` (3 s). No caso `cooldown`, o texto leva os segundos: `string.Format(ARC_Loc.T("swap.refused_cooldown"), Math.Ceil(VoluntaryCooldownLeft()))`.
   - Os motivos `not_running` e `state` não avisam: a tecla simplesmente não faz nada.
3. Sem motivo:
   - `m_bVoluntary = true`, `m_VoluntaryOrigin = body`;
   - `SetState(ARC_ESwapState.CHOOSING)`;
   - abre `ARC_PanelMenu.OpenWithPage(new ARC_SwapPage())`;
   - `ARC_Log.Info("TRC", "Voluntary open via=" + via + " candidates=" + m_aCandidates.Count())`.

**Candidatas.** `RefreshCandidates()` hoje usa `m_vDeathPos` e exclui `m_DeadBody`. Generalize para `RefreshCandidatesFrom(IEntity origin)`:
- a posição de referência passa a ser `origin.GetOrigin()`;
- o corpo atual é excluído pelo mesmo teste que hoje exclui o `m_DeadBody` (acrescente `e == m_VoluntaryOrigin` ao `IsEligibleInternal`);
- `RefreshCandidates()` continua chamando com o corpo morto, sem mudança de comportamento.

O filtro de inimigo visível (`swap.minEnemyDistance`) vale igual para o **destino**.

**Recarga.** `m_fVoluntaryReadyAt = ARC_Util.Now() + voluntaryCooldownSec`, gravado **só** quando uma troca voluntária termina (TRC-02-T3). Morte, reforço e troca por morte não mexem nele. Zera no `OnSkirmishStart`.

## TRC-02-T2 — A tela de troca no modo voluntário

`ARC_SwapPage` lê `trc.IsVoluntary()` no `Build` e a cada `Rebuild`:

- **`OnBack()`.** No modo voluntário, fecha: `trc.CancelVoluntary("back")`, que faz `m_bVoluntary = false`, `SetState(ALIVE)`, fecha a página e escreve `[ARC][TRC] Voluntary cancelled via=back`. No modo da morte, continua como hoje (`swap.cannot_close`). Atualize o comentário do cabeçalho do arquivo (`:5`).
- **Título.** `swap.title_voluntary` ("Trocar de corpo") no lugar do título atual.
- **Marca no plano.** O ponto de referência é o corpo atual, desenhado como o local da morte, mas com a chave `swap.you_are_here`.
- **Distância.** Com `swap.showDistance = true`, cada linha da lista termina com `"  412 m"`, medido do corpo de origem, inteiro. No modo da morte, a mesma coluna mede do local da morte.
- **Recarga.** Com `voluntaryShowCooldown = true`, `m_wCountdown` mostra `swap.cooldown_left` enquanto `VoluntaryCooldownLeft() > 0`. Na prática isso só aparece se a tela foi aberta pela roda durante a recarga, porque a tecla já recusa antes. Sem isso, o texto fica vazio.
- **Escaramuça decidida.** Se `m_Core.IsDecided()` virar verdadeiro com a página aberta, a página fecha sozinha (`CancelVoluntary("decided")`), antes da `ARC_ResultPage` (E4, `R-77`).
- **Corpo de origem caído.** Se o corpo de origem cair ou morrer com a tela aberta, o pedido vira o fluxo da morte: `m_bVoluntary = false`. A página continua aberta, e o `OnPlayerKilled` normal assume. O `TRC` já entra em `DEAD_DELAY` pela morte; no caso de queda, `CancelVoluntary("downed")`.

## TRC-02-T3 — Executar a troca voluntária

`SwapTo(target)` ganha o ramo voluntário, sem mudar o da morte:

1. Revalida `IsEligible(target)`, como hoje.
2. `m_bTargetWasLeader`, `m_fSelectTime` e `CloseSwapPage()`, como hoje.
3. Antes da posse, guarda o destino do corpo antigo (TRC-02-T4): `m_OldBodySquad = director.FindSquadOf(m_VoluntaryOrigin)`.
4. `SetState(POSSESSING)` e `m_Core.GetPossession().Possess(target, Cfg().possession.voluntaryMethod)`.
   - O segundo parâmetro, vazio, usa o `possession.method` de sempre.
   - O `Possess` passa a aceitar `methodOverride`: `string method = methodOverride`; se vazio, lê a configuração, como hoje (`:29`).
5. Se a posse falhar:
   - aviso `core.possess_failed`;
   - `SetState(ALIVE)` (não `DEAD_DELAY`: o jogador continua no corpo antigo);
   - `m_bVoluntary = false`;
   - `[ARC][TRC] Voluntary swap failed method=<m>`.

**Conclusão.** Em `OnPlayerBodyChanged(old, new)`, com `m_bVoluntary`:
- `ARC_Log.Info("TRC", string.Format("Voluntary swap from=%1 to=%2 dist=%3 took=%4s", ...))`, com o id do esquadrão de origem e o de destino, a distância XZ inteira e o tempo desde `m_fSelectTime`;
- `m_fVoluntaryReadyAt = Now + cooldown`;
- `m_iVoluntaryCount++`;
- `HandleOldBody(old)` (TRC-02-T4);
- `m_bVoluntary = false`.

O resto do `OnPlayerBodyChanged` (liderança, terceira pessoa, estado `ALIVE`) vale igual.

**Correção da S12(c).** Se a E0 registrou que o corpo antigo fica com a IA parada (`aiActive=false`), aplique a correção da S12 em `HandleOldBody`:

```
AIControlComponent ai = AIControlComponent.Cast(old.FindComponent(AIControlComponent));
if (ai && !ai.IsAIActivated())
    ai.ActivateAI();
```

Depois, `AddAIEntityToGroup` no grupo do esquadrão de destino. Se a S12 passou sem correção, o código fica, mas só age quando `IsAIActivated()` é falso. Log DEBUG `[ARC][TRC] Old body AI reactivated`.

## TRC-02-T4 — Destino do corpo antigo (nunca fora de um `ARC_Squad`)

`HandleOldBody(IEntity old)` (`D-112`):

1. Sai se `old` é nulo ou não `IsAlive` (morreu na transição: a limpeza normal cuida).
2. Se `m_OldBodySquad` existe e o corpo continua nos `m_aMembers` dele: `via=OWN`. O esquadrão perde o líder humano pelo caminho de hoje (`oldSq.m_bPlayerSquad = false`, ordem `NONE`); o planejador do diretor volta a dar ordens.
3. Se não, `ARC_Squad dst = director.NearestAlliedSquadWithRoom(old.GetOrigin(), faction)`, com vaga = `m_aMembers.Count() < squadSizeMax`, dentro de 300 m (constante `OLD_BODY_JOIN_M`). Se existe: `director.MoveMember(old, null, dst)` (`via=JOIN`).
4. Se não: `director.AdoptBody(old, faction)` (`via=ADOPT`).
5. Log `[ARC][TRC] Old body -> squad=<id> via=OWN|JOIN|ADOPT aiActive=<bool>`.

`NearestAlliedSquadWithRoom` é método novo e público do diretor, O(esquadrões).

**Por que o caso 3 existe.** O corpo de origem pode não estar em esquadrão: veio de um reforço adotado, ou o esquadrão foi dissolvido. Nenhum dos três caminhos cria IA. O `TotalAlive` já conta o corpo, porque ele era o jogador: confira que `TotalAlive` conta personagens dos `ARC_Squad`, com o jogador dentro; se contar só IA, o corpo antigo passa a contar e o líder novo deixa de contar, e o saldo é zero. Registre o que viu.

## TRC-02-T5 — Teto e diretor

- **Teto.** Nenhuma chamada a `AllowedSquadSize` nesta etapa. Teste no registro: `TotalAlive` antes e depois de 5 trocas, pelo `[ARC][ESC] Summary`. Deve ser igual, com os mortos descontados.
- **Liderança.** `ApplyLeadership` (`:421`) já decide se o jogador lidera o novo esquadrão (`alwaysLeadOnTakeover` ou o destino era líder). Nada muda.
- **Esquadrão de origem.** Quando o jogador deixa um esquadrão que comandava, as ordens `PLAYER_COMMAND` voltam a `NONE` (`:400`). As ordens dadas pela roda nesse esquadrão expiram pelo caminho de hoje.

## TRC-02-T6 — Veículo terrestre e o caso aéreo

`Player/ARC_VehicleSeat.c` (sem estado):

```
static IEntity VehicleOf(IEntity body);                 // ChimeraCharacter.IsInVehicle() + CompartmentAccessComponent.GetCompartment().GetOwner()
static bool IsHelicopter(IEntity vehicle);              // tem SCR_HelicopterControllerComponent (como em ARC_FlightModule)
static bool IsPilotSeat(IEntity body);                  // compartimento PilotCompartmentSlot
static bool PilotSeatEmpty(IEntity vehicle);            // ARC_SeatSwitcher.GetSlots: o slot do piloto sem ocupante
static float HeightAboveGround(IEntity vehicle);        // origem Y - SurfaceY (molde do AER: ARC_FlightModule, sem TraceMove)
static bool IsAirbornePilotCase(IEntity body);
```

`IsAirbornePilotCase(body)` devolve verdadeiro quando o corpo está num helicóptero a mais de `front.airborneAglM` do chão e alguma destas vale:
- o corpo está no assento do piloto;
- o assento do piloto está vazio;
- `ARC_FlightModule.Get()` tem sessão ativa nesse helicóptero.

**Veículo terrestre** (`D-115`). Nada especial: o corpo antigo fica no assento e a IA dele assume o papel desse assento. Isso inclui o motorista. O CLD_RIS portado não interfere: o `VEH` só age com o jogador no assento do artilheiro e solta o controle quando o corpo muda (log do `VEH` como hoje). Confira na sessão livre: trocar estando de artilheiro num veículo que o jogador dirigia pelo `VEH` deixa o veículo parado com a IA no assento. Isso é esperado; registre.

**Aéreo.** Recusa com `airborne_pilot` e o aviso `swap.refused_airborne_pilot` ("Pouse antes de trocar"). A E2b troca essa recusa pela passagem.

## TRC-02-T7 — Entrada na roda T

`UI/ARC_CommandWheelPage.c`:
- **Entrada nova.** `BuildEntries` (menu `MAIN`) ganha `"cmd.swap_body"` como última entrada antes de `"cmd.menu_fire"`, com id `"swap"`. `BuildFireEntries` (roda só de apoio) ganha a mesma entrada no fim.
- **Quando aparece.** Só se `core.GetBodySwap()` existe e `swap.voluntaryEnabled`.
- **Escolha.** Fecha a roda e chama `trc.RequestVoluntary("wheel")`. Se houver motivo de recusa, o aviso aparece depois de a roda fechar.

`Input/ARC_Input.c`, `OnCommandWheel` (`:96-140`): hoje, um jogador que não é líder só abre a roda (só de apoio) se o ART existe. Passe a abrir também se o `TRC` existe e `voluntaryEnabled`. Sem ART, a roda só de apoio mostra só "Trocar de corpo".

A roda é contada em fatias pelo número de entradas. Confira que `MAIN` com 13 entradas continua legível; se não, registre e mova "Trocar de corpo" para o menu de formação (o mesmo nível de profundidade).

**`Summary` do `TRC`.** Se o `TRC` ainda não tem `Summary`, não crie uma. Os contadores `m_iVoluntaryCount` e `m_iVoluntaryRefused` vão a uma linha no `OnSkirmishEnd`: `[ARC][TRC] Voluntary total=<n> refused=<n>`.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `SCR_PlayerController.SetPossessedEntity`, `PlayerController.SetControlledEntity` | `Player/ARC_PossessionService.c:113-135` (compila) |
| `AIControlComponent.IsAIActivated`, `ActivateAI` | `IsAIActivated` em `Player/ARC_PossessionService.c:91`; `ActivateAI` pela S12 (apêndice A depois da E0) |
| `SCR_AIGroup.AddAIEntityToGroup` | `Core/ARC_Util.c:10` |
| `ChimeraCharacter.IsInVehicle`, `CompartmentAccessComponent.GetCompartment` | apêndice A §5; `Flight/ARC_SeatSwitcher.c` |
| `PilotCompartmentSlot` | `Flight/ARC_SeatSwitcher.c` (`GetSlots`) |
| `BaseWorld.GetSurfaceY` | `Flight/ARC_FlightModule.c` (altura sobre o chão) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `cmd.swap_body` | Trocar de corpo | Switch body |
| `swap.title_voluntary` | Trocar de corpo | Switch body |
| `swap.you_are_here` | Você | You |
| `swap.cooldown_left` | Troca disponível em %1 s | Switch available in %1 s |
| `swap.refused_disabled` | Troca de corpo desligada | Body switch is off |
| `swap.refused_decided` | A escaramuça terminou | The skirmish is over |
| `swap.refused_pending` | Troca em andamento | Switch in progress |
| `swap.refused_downed` | Não dá para trocar caído | Can't switch while down |
| `swap.refused_cooldown` | Troca disponível em %1 s | Switch available in %1 s |
| `swap.refused_enemy_near` | Inimigo perto demais para trocar | Enemy too close to switch |
| `swap.refused_airborne_pilot` | Pouse antes de trocar | Land before switching |
| `swap.refused_no_candidates` | Nenhum aliado disponível | No ally available |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Troca a 400 m em menos de 2 s (TRC-02) | `Voluntary swap ... dist=<≥ 300> took=<< 2.0>s` | `grep "Voluntary swap from"` |
| Corpo antigo luta como IA (TRC-02) | `Old body -> squad=<id> via=... aiActive=true`; o mesmo corpo aparece depois em `[ARC][ESC]` como membro vivo, ou em `m_OnKillCredited` como atirador | `grep "Old body"`; sessão livre |
| Corpo nunca fora de esquadrão (`D-112`) | toda linha `Old body` tem `squad=` com número; nenhum `squad=-1` | `grep "Old body" \| grep -c "squad=-1"` = 0 |
| Teto | `TotalAlive` do `Summary` do `ESC` sem salto depois das trocas | `bash tools/log.sh` |
| Recarga | duas tentativas em menos de 30 s: `Voluntary refused reason=cooldown` | sessão livre |
| Inimigo perto | `reason=enemy_near` com inimigo a menos de 50 m | sessão livre |
| Caído | `reason=downed` (com a Fase 3 no código) | sessão livre |
| No ar | `reason=airborne_pilot`; nenhum `Voluntary swap` com helicóptero no ar | sessão com helicóptero |
| Backspace | `Voluntary cancelled via=back` | sessão livre |
| Roda | `Voluntary open via=wheel` | sessão livre |
| RNF-05 | `modules.trc=false` ou `voluntaryEnabled=false`: nenhuma exceção; F1 sem efeito | `fumaca.sh` com patch manual |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E2 (troca voluntária)
O que mudou: vivo, você pode trocar de corpo quando quiser. Aperte <F1> (ou "Trocar de corpo" na roda T):
  abre a tela de troca de sempre, agora com a distância de cada aliado; Enter assume; Backspace fecha.
  O corpo que você deixou continua lutando como IA, no esquadrão dele.
Experimente à vontade: troque para alguém longe (400 m ou mais); troque de novo logo em seguida;
  tente trocar com inimigo bem perto; troque estando de motorista ou de artilheiro num veículo;
  tente trocar pilotando um helicóptero no ar.
Padrões em uso: tecla <F1>; recarga 30 s (swap.voluntaryCooldownSec); bloqueio com inimigo a 50 m
  (swap.voluntaryEnemyBlockM, 0 desliga); distância visível (swap.showDistance). No ar, por enquanto,
  "Pouse antes de trocar" (a passagem do helicóptero vem depois do teste de voo da Fase 2).
O que o agente vai ler: "Voluntary swap ... took=" abaixo de 2 s; "Old body -> squad=" com IA ativa;
  "Voluntary refused reason=" quando a troca for recusada.
```

## Registro de implementação

*(vazio — preencher ao concluir: método de posse usado e se a correção da S12(c) foi necessária; como o `TotalAlive` conta o jogador; legibilidade da roda com 13 entradas; quadro de evidências marcado)*
