# E5 — Ferimentos: caído, tiro na cabeça e socorro

> **Objetivo:** vida zerada sem tiro letal na cabeça deixa o soldado (jogador ou IA) **caído** por 45 s; um aliado pode reanimá-lo em 5 s; a IA aliada próxima vem socorrer o jogador; o tiro letal na cabeça mata na hora. Completa as regras do caído no diretor, na troca de corpo, na roda e na lista do esquadrão, e protege o herdado (`VEH`) e o voo (`AER`) do jogador caído.
> **Requisitos:** INF-01 (caído, reanimar, IA socorre o jogador, dano na cabeça, troca de corpo só no fim), TRC-03 (caído não é elegível), INF-03 ("Curar" pelo `WND`), INF-06 (" · caído"), RNF-07. Tarefas INF-01-T7 a INF-01-T12, TRC-03-T3, INF-03-T13, INF-06-T4, LEG-T10.
> **Decisões:** `D-89` (crédito `DOWNED_LATER`), `D-91`, `D-92`, `D-93` (caído: só desistir e F11), `D-98` (guarda do `VEH`/`AER`), `D-99` (`GetDownedTime(isPlayer)`). **Riscos:** `R-49` (inconsciência vanilla), `R-50` (caídos no teto), `R-55` (caído dirigindo ou pilotando), `R-60` (líder caído).
> **Depende de:** E4; E1 (`IsDowned`/`IsActive`, `ARC_KillCredit`, eventos); E0, linhas S7(d), (e), (f), S8 e P8 da tabela de decisão.
> **Ramo:** `fase-3`.
> **Saída:** `[ARC][WND] Downed victim=player by=<prefab>`, a tela de caído com o tempo e quem vem, `Revived victim=player by=<prefab> after=<s>`, e `[ARC][CORE] Kill credited: reason=DOWNED_LATER` quando um inimigo derrubado pelo jogador sangra até morrer.

---

## Padrões de gosto em uso

| Chave ou tecla | Padrão | Questão |
|---|---|---|
| `ARC_InfAct` | H (desistir, reanimar) | `QT-29` |
| `wounds.downedView` | `"EDGES"` (`"VANILLA"`, `"NONE"`) | `QT-30` |
| `wounds.offerSwapWhenAlone` | `false` (espera o tempo ou desiste) | `QT-30` |
| `wounds.giveUpKeepsBody` | `false` (ao desistir, o corpo morre) | `QT-30` |
| `wounds.rosterShowDowned` | `true` | `QT-31` |

## Regras que valem nesta etapa

- **§1.4 (sem exceção):** **nada visível muda num inimigo que cai ou morre.** Nenhum ícone, cor, som ou texto sobre o caído inimigo; o marcador da INF-04 não muda; o "V" não muda. O " · caído" da lista é só do esquadrão do próprio jogador. A tela de caído é só do jogador.
- **Teto (`D-34`):** o caído **ocupa vaga** até morrer. Nada aqui cria IA; o socorro usa soldados que já existem.
- **Teclas (`D-93`):** caído, só funcionam desistir (`ARC_InfAct`) e F11. F10, T e `ARC_Mark` são ignorados.
- **Um tiro num caído mata** (a guarda só age em `ALIVE`).
- **Toda morte decidida pelo mod** (fim do tempo, desistência) usa `Kill(último Instigator)`.
- **Desligável:** com `modules.wnd = false`, ninguém fica caído pelo mod; `IsDowned` cai no `INCAPACITATED` vanilla; o "Curar" volta ao waypoint de hoje; a guarda do `VEH`/`AER` continua (usa `IsActive`, que funciona sem o `WND`).
- **Lógica no tick, UI só lê** `GetPlayerView()`.
- **Enforce:** sem ternário; `override`; `super` em todo `modded`; nenhum `CallLater` novo (os prazos são comparados no tick).

**Testes de ouro da EM (RNF-07, `D-98`).** A guarda toca o `VEH` e o `AER`, que são globais. Refazer os testes de ouro **2, 6, 7 e 12 nos contextos (a) e (b)** como na E4 (o 12 pelos presets; os 2, 6 e 7 na nota de entrega, conferidos pelo log).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Infantry/ARC_WoundModule.c` | Caído, cabeça, desistir, reanimar, socorro do jogador, crédito |
| `Infantry/ARC_WoundState.c` | Campos do caído |
| `Infantry/ARC_WoundHud.c` | Tela de caído e dica de reanimar |
| `Behavior/ARC_AiRead.c` | **Novo.** Leituras de IA compartilhadas com a E6: supressão de um soldado, inimigo visto perto |
| `Input/ARC_Input.c` | Caído: só F11 e a `ARC_InfAct` |
| `Player/ARC_BodySwapModule.c` | TRC-03-T3 |
| `Command/ARC_SquadCommandModule.c` | INF-03-T13 |
| `Command/ARC_SquadRoster.c`, `UI/ARC_SquadRosterHud.c` | INF-06-T4 |
| `Director/ARC_OrderPlanner.c`, `Director/ARC_ContactTracker.c` | INF-01-T12 |
| `Legacy/ARC_VehicleModule.c`, `Flight/ARC_FlightModule.c` | LEG-T10 |
| `ArcadeSkirmish/Prefabs/.../ARC_GameMode_Skirmish.et` | Só se a S7(d) mandou (permissão de inconsciência) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## INF-01-T7 — Caído

**Campos novos no `ARC_WoundState`:** `bool m_bDowned`, `float m_fDownedAt`, `float m_fDownedLimit`, `IEntity m_DownedBy`, `bool m_bDownedByPlayer`, `int m_eDeathCause` (`ARC_EDeathCause`: `NONE`, `BLED_OUT`, `GAVE_UP`, `SHOT`, `HEAD`), `float m_fReviveAccum`, `ARC_Squad m_RescueSquad`, `float m_fNextRescueDecision`.

**Entrar em caído** (no tick, quando a vida chega a `floorHealth` com o personagem em `ALIVE`, ou há `m_bDownPending`) — **substitui o "Floor reached: killed" provisório da E4**:

1. `m_bDowned = true`, `m_bBleeding = false`, `m_fDownedAt = agora`, `m_fDownedLimit = GetDownedTime(m_bPlayer)`.
2. `m_DownedBy = m_LastInstigator.GetInstigatorEntity()` (pode ser nulo); `m_bDownedByPlayer` = esse atacante é o corpo do jogador ou um veículo que ele opera (mesmo teste da E1).
3. `m_Dm.ForceUnconsciousness(0)` **[doc online, versão a confirmar]** (S7(d)).
4. `m_OnCharacterDowned.Invoke(owner, m_DownedBy)`.
5. Log `[ARC][WND] Downed victim=<player|prefab> by=<prefab|null> limit=<s>`. Contadores `downed`, `playerDowned`.

**Enquanto caído** (cada tick):

- **Segura o estado:** `m_Dm.GetResilienceHitZone().SetHealthScaled(0)` **[doc online]**. Se a S7(d) mostrou que acorda mesmo assim: se o `GetLifeState()` voltou a `ALIVE` sem reanimação, `ForceUnconsciousness(0)` de novo.
- **Caído simulado** (plano da S7(d) se o jogador morre ao cair e o prefab não resolve): o jogador fica `ALIVE`, mas `WND.IsDowned` é verdadeiro; o `WND` trava a entrada do personagem pelo mesmo mecanismo que a Fase 2 usa no `modded SCR_CharacterControllerComponent` (`Core/ARC_Hooks.c:42`), sem tela preta. Registrar se cair aqui.
- **Fim do tempo:** `agora − m_fDownedAt ≥ m_fDownedLimit` → `m_eDeathCause = BLED_OUT`, `m_Dm.Kill(m_LastInstigator)` **[doc online]** (`Instigator.CreateInstigator(null)` se nulo). Log `Bled out after <s>s victim=<...>`. Contador `bledOut`.
- **Tiro no caído:** o `StaticHijack` não guarda (só em `ALIVE`); se o tiro mata, o `StaticLifeState` vê `INCAPACITATED → DEAD` sem causa marcada e põe `SHOT`.

**Morte e limpeza:** o corpo morto entra na limpeza pelo caminho de hoje (`RefreshSquads` registra o corpo, `Director/ARC_DirectorModule.c:240-276`). Se a P8 mostrou que a morte pelo `Kill` não passa pelo `OnControllableDestroyed`, o `WND` chama `director.GetCleanup().RegisterBody(e)` (`:591`) e registra.

**Getters (`D-99`, crédito):**

```
bool IsDowned(IEntity e);
float GetDownedTime(bool isPlayer);     // wounds.downedTimeSec ou aiDownedTimeSec; a PRG-03 (Fase 6) troca por dificuldade
int GetDeathCause(IEntity victim);      // mantém a causa por 5 s depois da morte (map pequeno limpo no tick)
bool WasDownedByPlayer(IEntity victim);
```

**Notas da sabatina 9:**
- `GetDownedTime(true)` (só o jogador) multiplica por `ARC_MatchRules.DownedMult()` (`D-146`; 1,0 até a `fase-6/E2`; o `ARC_MatchRules` nasce na `fase-6/E1`, e até lá o fator é 1,0).
- A `fase-6-1/E4` acrescenta ao `ARC_WoundModule` o método público `ForceDowned(e, limitSec)` (tripulação do helicóptero abatido), pelo mesmo caminho de entrada no estado caído desta tarefa.

## INF-01-T8 — Tiro na cabeça

No `StaticHijack` (E4, passo 4), quando o tiro na cabeça passa intacto por ser letal, marca `m_bHeadLethal = true`. No `StaticLifeState(ALIVE → DEAD)` com essa marca: `m_eDeathCause = HEAD`, log `Head kill (no downed) victim=<...>`, contador `headKills`. Nada mais: o vanilla mata e o crédito é `DIRECT` se foi o jogador.

`wounds.headLethalMinFraction` (padrão 0) endurece a regra (o tiro precisa tirar pelo menos essa fração da vida da cabeça); com 0, vale só "destruiria a cabeça" (S7(f)).

## INF-01-T9 — Tela de caído e desistir

**`GetPlayerView` ganha:** `m_fDownedLeft`, `m_sReviverName`, `m_fReviverDist`, `m_eHint` (`GIVE_UP`, `REVIVE`).

**`ARC_WoundHud` com o jogador caído** (`wounds.downedView`):

| Modo | Bordas (9300) | Centro-baixo (9500) |
|---|---|---|
| `"EDGES"` | fortes (não pretas), fixas | `wnd.state_downed` com os segundos (inteiro, arredondado para cima); embaixo `wnd.reviver_coming` (nome e metros) ou `wnd.no_reviver`; embaixo `wnd.hint_give_up` com a tecla |
| `"VANILLA"` | nenhuma (fica o efeito do jogo, se houver) | só `wnd.state_downed` e `wnd.hint_give_up` |
| `"NONE"` | nenhuma | nada |

O ícone da E4 mostra `wnd.state_downed` sem os segundos (a lista do esquadrão continua visível).

**Entrada caído (`D-93`)** em `Input/ARC_Input.c`: com `ARC_Util.IsDowned(corpo do jogador)`, não chama `OnOpenSetup` (F10) nem `OnCommandWheel` (T); o F11 continua. O `ARC_InfContext` continua ativo (desistir). O `MRK` ignora `ConsumeMark()` com o jogador caído.

**Desistir:** segurar `ARC_InfAct` por `wounds.giveUpHoldSec` (barra na tela, se `hudProgressBar`). Ao completar:

- `giveUpKeepsBody = false` (padrão): `m_eDeathCause = GAVE_UP`, `Kill(m_LastInstigator)`. O `TRC` segue o fluxo normal de morte (`OnPlayerKilled` pelo modo de jogo, `DEAD_DELAY`, troca).
- `giveUpKeepsBody = true`: o corpo continua caído (vira IA caída, conta no teto, pode ser reanimado ou morrer no tempo) e o `WND` chama `ARC_BodySwapModule.OnPlayerKilled(corpo, m_DownedBy)` (`Player/ARC_BodySwapModule.c:177`, público), que começa a troca sem morte (o corpo fica em `m_DeadBody` e não é candidato). Se a troca não completar em 10 s (o `TRC` loga `Possession did not complete`), cair no padrão (matar o corpo) e registrar.

**Sozinho** (`offerSwapWhenAlone = true`): se no começo do caído, ou numa decisão de socorro (INF-01-T10), não houver nenhum candidato a socorrista, faz o mesmo que desistir. Com o padrão `false`, espera o tempo.

Log `Gave up after <s>s keepsBody=<b>`.

## INF-01-T10 — Reanimar e socorro ao jogador

**`Revive(IEntity patient, IEntity reviver)`:**

1. `m_Dm.GetResilienceHitZone().SetHealthScaled(1)`; vida em `wounds.reviveHealth` (`SetHealthScaled` na hitzone padrão ou `m_fHp`); `m_Dm.UpdateConsciousness()` **[doc online]** (S7(d)).
2. Limpa o caído (`m_bDowned = false`, `m_fReviveAccum = 0`, `m_RescueSquad` liberado).
3. `m_OnCharacterRevived.Invoke(patient, reviver)`; log `Revived victim=<...> by=<player|prefab> after=<s>`; contador `revived`.

**O jogador reanima** (situação nova no topo da `ARC_InfAct`, antes do curativo): se há um caído do mesmo lado a ≤ `wounds.reviveRangeM` (2,5 m) do jogador, dentro de 30° da direção da câmera (constante `REVIVE_CONE_DEG = 30`), o mais próximo do centro. Dica `wnd.hint_revive` com o nome (`GetFormattedFullName`, apêndice A §15). Segurar `wounds.reviveHoldSec` (5 s; `cancelOnFire` vale) → `Revive(patient, player)`. Não gasta kit.

**Conclusão pela IA (todos os caídos):** no tick, se algum soldado **IA ativo do mesmo lado** está a ≤ `wounds.reviveRangeM` do caído, `m_fReviveAccum += dt`; ao chegar a `wounds.reviveHoldSec` → `Revive(patient, esse soldado)`. O acumulado não zera se o socorrista sair e voltar. (O raio é o mesmo `reviveRangeM` da tecla, em vez dos 2 m do relatório, para não criar um número solto; registrar.)

**Socorro ao jogador caído** (decisão a cada 2 s, constante `RESCUE_DECIDE_SEC = 2`):

1. Esquadrão de socorro = o esquadrão do jogador (`m_bPlayerSquad`). Candidato = o membro IA **ativo** mais próximo, a ≤ `wounds.aiReviveSearchM` (40 m), **e seguro**: `ARC_AiRead.GetSuppression(m) < behavior.suppressThreshold` **ou** nenhum inimigo visto a menos de 30 m (`ARC_AiRead.EnemySeenWithin(m, 30, 10)`, padrão de percepção de `Player/ARC_BodySwapModule.c:255-271`).
2. Sem candidato: `m_sReviverName` vazio (tela mostra `wnd.no_reviver`); tenta de novo em 2 s.
3. Com candidato e sem ordem de socorro ativa:
   - **o jogador lidera** o esquadrão: `ARC_SquadCommandModule.ExecuteHealOn(corpo do jogador)` (INF-03-T13), que usa a máquina de estados do "Curar" e volta ao Seguir ao terminar (`Command/ARC_SquadCommandModule.c:802-808`);
   - **o jogador não lidera**: `ARC_WaypointUtil.Assign(squad, ARC_Resources.WP_HEAL, pos, 5, true)` + `SCR_EntityWaypoint.SetEntity(corpo)` (padrão de `Command/ARC_SquadCommandModule.c:436-447`) e `squad.m_fPlannerHoldUntil = agora + tempo restante` (trava do planejador da E3);
   - plano B (S8 reprovou o `WP_HEAL`): `WP_MOVE` até o caído com raio 1,5 m.
4. Na tela: nome e distância do membro ativo do esquadrão de socorro mais perto do jogador.
5. Fim (reanimado, morto, ou o esquadrão ficou sem ativos): limpa a trava (`m_fPlannerHoldUntil = 0`) e, se o jogador lidera, o INF volta ao Seguir.

Logs `[ARC][WND] Rescue start squad=<id> patient=player dist=<m> wp=HEAL|MOVE`, `Rescue done after=<s>`, `Rescue abort reason=DEAD|NO_ACTIVE|TIMEOUT`.

**`ARC_AiRead` (`Behavior/ARC_AiRead.c`, estático):**

```
static float GetSuppression(IEntity soldier);         // SCR_AIUtilityComponent pelo AIControlComponent (Support/ARC_FireSupportModule.c:477-480)
                                                      // e m_ThreatSystem.GetSuppressionMeasure() [doc online]; -1 se não der
static bool EnemySeenWithin(IEntity soldier, float radiusM, float seenSec);   // PerceptionComponent (apêndice A §6)
```

A E6 reusa os dois.

## INF-01-T11 — Crédito `DOWNED_LATER`

Os getters `GetDeathCause` e `WasDownedByPlayer` (INF-01-T7) alimentam o `ARC_KillCredit` (E1, CORE-T16, passo 2.1). Nada mais a fazer aqui. Conferir no log:

- inimigo derrubado pelo jogador que sangra até morrer → `Kill credited: reason=DOWNED_LATER victim=<prefab> factor=1.0`;
- inimigo derrubado pelo jogador e morto depois por outro soldado → nenhum crédito ao jogador (o instigador do tiro final não é o jogador);
- inimigo derrubado pelo jogador e morto depois por outro tiro do jogador → `DIRECT`.

## INF-01-T12 — Regras do caído no diretor (`D-92`, parte que faltava)

| Regra | Onde | Mudança |
|---|---|---|
| Esquadrão conta "combatentes" | `Director/ARC_OrderPlanner.c` (laço `:329-375`) | Esquadrão com **zero membros ativos** (`ARC_Util.IsActive`) não recebe ordem nova nem verificação de parado (`continue` logo depois do teste da linha 338) |
| Desvio por contato | `Director/ARC_ContactTracker.c` | Esquadrão sem ativos não é escolhido para desvio nem para onda dirigida |
| Líder | `Director/ARC_Squad.c:45-58` | Já feito na E1 (`IsActive`); conferir com o resultado da S8 |
| Contagem | `Core/ARC_Core.c` (`Health`) | Já feito na E1 (`down=`) |

O teto não muda (`CountAlive` conta o caído).

## TRC-03-T3 — Caído não é elegível

`Player/ARC_BodySwapModule.c:240-252` (`IsEligibleInternal`): além do `GetLifeState() == ALIVE` que já existe, `!ARC_Util.IsDowned(e)` (cobre o caído simulado). No `RefreshCandidates` (`:225`), contar os descartados por caído e escrever `[ARC][TRC] Candidates n=<n> excludedDowned=<n>` (INFO, uma vez por abertura da troca).

## INF-03-T13 — "Curar" pelo `WND`

Em `Command/ARC_SquadCommandModule.c`:

1. Método público novo `bool ExecuteHealOn(IEntity patient)`: o mesmo ramo `HEAL` de `:428-450`, mas com o alvo dado (sem `HealTarget`). Devolve `false` se o esquadrão não existe ou o waypoint falhar.
2. No ramo `HEAL` do comando da roda: com `ARC_WoundModule.Get()` não nulo, o alvo pode ser também um **caído** do esquadrão (o `IsWounded` de `:558-564` aceita `ARC_Util.IsDowned(e)` além de `CanBeHealed`), e depois de pôr o waypoint chama `ARC_WoundModule.Get().RequestTreat(medic: null, patient)`.
3. `RequestTreat(IEntity medic, IEntity patient)` no `WND`: marca o paciente como "em tratamento". Se caído, vale a conclusão por proximidade da INF-01-T10. Se só ferido ou sangrando, quando um IA ativo do mesmo lado fica a ≤ `reviveRangeM` por `bandageHoldSec` acumulados, o `WND` aplica o curativo (para o sangramento e soma `bandageHeal`; não gasta o kit do jogador). Log `[ARC][INF] Heal via WND patient=<...> downed=<b>`.
4. Ao reanimar ou tratar, o ramo `HEAL` termina como hoje (volta ao Seguir, `:802-808`).

Sem o `WND`, nada muda no "Curar".

## INF-06-T4 — " · caído" na lista do esquadrão

- `Command/ARC_SquadRoster.c`: `ARC_RosterLine` ganha `bool m_bDowned`.
- `RebuildRoster` (`Command/ARC_SquadCommandModule.c:888-962`): preenche `m_bDowned = ARC_Util.IsDowned(m)` e incrementa `m_iVersion` quando algum `m_bDowned` muda (o caído continua contando em `m_iAlive`, porque está vivo).
- `UI/ARC_SquadRosterHud.c` (`:130-140`): com `wounds.rosterShowDowned` e `m_bDowned`, acrescenta `ARC_Loc.T("wnd.roster_downed")` à linha, na cor `ARC_UiKit.COLOR_WARN`.

Só o esquadrão do próprio jogador (é o único que a lista mostra), então não fere a §1.4.

## LEG-T10 — Guarda do `VEH` e do `AER` (`D-98`)

- **`VEH`** (`Legacy/ARC_VehicleModule.c:52-56`, começo do `Tick`): depois de pegar o `player`, se `!ARC_Util.IsActive(player)`: na transição, `m_Drive.Release()` e `m_TurretAim.Stop(player)` (os mesmos de `:45-47`) e log `[ARC][VEH] Guard: player not ALIVE, inherited input off`; depois, `return` a cada tick até voltar a ativo (`Guard: player active again`).
- **`AER`** (`Flight/ARC_FlightModule.c:184`, depois de achar o `player`): se `!ARC_Util.IsActive(player)` e a sessão está ativa: `Release("downed")` (sai `[ARC][AER] Session released: downed`) e `return`. Sem sessão, só `return`.
- Os dois funcionam fora da escaramuça: lá o `IsActive` lê só o estado vanilla.
- **Testes de ouro 2, 6, 7 e 12, contextos (a) e (b):** ver "Regras que valem nesta etapa".

## 3. API usada

| Chamada | Fonte |
|---|---|
| `ForceUnconsciousness`, `GetResilienceHitZone`, `UpdateConsciousness`, `GetPermitUnconsciousness` | **[doc online, versão a confirmar]** (S7(d)) |
| `SCR_GameModeHealthSettings.IsUnconsciousnessPermitted/GetIfKillIndefiniteUnconscious` | **[doc online, versão a confirmar]** (S7(d)) |
| `Kill(notnull Instigator)`, `Instigator.CreateInstigator`, `GetInstigatorEntity` | **[doc online]** (S7(e)); `GetInstigatorEntity` já compila (`Support/ARC_FireSupportModule.c:974`) |
| `GetHeadHitZone` | **[doc online]** (S7(f)) |
| `GetLifeState`, `ECharacterLifeState` | apêndice A §5 |
| `WP_HEAL`, `SCR_EntityWaypoint.SetEntity`, `WP_MOVE` | apêndice A §4, §15; já compila (`Command/ARC_SquadCommandModule.c:436-447`) |
| `SCR_AIUtilityComponent` pelo `AIControlComponent` | já compila (`Support/ARC_FireSupportModule.c:477-480`) |
| `SCR_AIUtilityComponent.m_ThreatSystem`, `SCR_AIThreatSystem.GetSuppressionMeasure` | **[doc online, versão a confirmar]** (S11) |
| `PerceptionComponent.GetTargetsList`, `BaseTarget` | apêndice A §6 |
| `GetFormattedFullName` | apêndice A §15 |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `wnd.state_downed` | Caído · %1 s | Down · %1 s |
| `wnd.reviver_coming` | %1 vem te socorrer · %2 m | %1 is coming · %2 m |
| `wnd.no_reviver` | Nenhum aliado por perto | No ally nearby |
| `wnd.hint_give_up` | Segure %1 para desistir | Hold %1 to give up |
| `wnd.hint_revive` | Segure %1: reanimar %2 | Hold %1: revive %2 |
| `wnd.roster_downed` | · caído | · down |

## 5. Linhas de log

| Nível | Linha |
|---|---|
| INFO | `[ARC][WND] Downed victim=<player|prefab> by=<prefab|null> limit=<s>` |
| INFO | `[ARC][WND] Revived victim=<...> by=<player|prefab> after=<s>` |
| INFO | `[ARC][WND] Bled out after <s>s victim=<...>` |
| INFO | `[ARC][WND] Head kill (no downed) victim=<...>` |
| INFO | `[ARC][WND] Gave up after <s>s keepsBody=<b>` |
| INFO | `[ARC][WND] Rescue start|done|abort ...` (socorro ao jogador) |
| WARN | `[ARC][WND] Woke up while downed; forcing again victim=<...>` |
| INFO | `[ARC][CORE] Kill credited: reason=DOWNED_LATER victim=<prefab> factor=1.0` |
| INFO | `[ARC][TRC] Candidates n=<n> excludedDowned=<n>` |
| INFO | `[ARC][INF] Heal via WND patient=<...> downed=<b>` |
| INFO | `[ARC][VEH] Guard: player not ALIVE, inherited input off` / `Guard: player active again` |
| INFO | `[ARC][AER] Session released: downed` |
| INFO | `[ARC][WND] Summary t=... downed= revived= bledOut= headKills= playerDowned= hits= bandages= medkits= regenStarts= aiBandages= active= costMs=` |

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| Vida zero sem cabeça → caído | `Downed victim=...` (IA e jogador) | ≥ 3 por sessão |
| Nenhuma morte fora da cabeça sem passar pelo caído | toda morte de personagem aplicado tem antes `Downed` da mesma vítima, ou `Head kill` | conferir 10 mortes |
| Cabeça mata na hora | `Head kill (no downed)` | ≥ 1 em sessão longa (`R-56`) |
| Morre no tempo | `Bled out after 45.0s` (±0,3 s) | ≥ 1 |
| Reanimar em 5 s com 30% | `Revived ... after=` e a vida 0,30 na próxima mudança de estado | ≥ 1 |
| IA socorre o jogador | `Rescue start ... patient=player` e depois `Revived victim=player by=<prefab>` | ≥ 1 quando o jogador cair com aliado a ≤ 40 m |
| Troca só no fim ou ao desistir | nenhum `Player killed at` do `TRC` entre `Downed victim=player` e `Bled out`/`Gave up` | sempre |
| Caído não é elegível | `Candidates ... excludedDowned=` | quando houver caído aliado |
| Crédito `DOWNED_LATER` | `Kill credited: reason=DOWNED_LATER` | ≥ 1 em sessão longa |
| Caído não age | nenhum `Execute` do `INF` nem abertura do F10 com o jogador caído | revisão do log |
| Guarda `VEH`/`AER` | `Guard: player not ALIVE` quando cair no posto de artilheiro; `Session released: downed` se cair pilotando | se acontecer |
| §1.4 | nenhuma linha de UI ou notificação sobre caído inimigo | revisão do código + relato |
| Teto | `Health ... total=<n>/<cap>` nunca acima do teto com caídos | sempre |
| Custo | `WND Summary ... costMs ≤ 0.10` | último `Summary` |
| RNF-05 | `RNF05-sem-wnd`: nenhuma exceção; "Curar" funciona | `fumaca.sh` + relato |
| Testes de ouro 2, 6, 7, 12 (a) e (b) | registro OK/FALHOU | todos OK |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E5 (caído e socorro)
O que mudou: com a vida em zero (sem tiro na cabeça) você cai. Aparecem o tempo (45 s), quem vem te
  socorrer e "Segure H para desistir". Um colega que chega e fica 5 s do seu lado te levanta com 30%.
  Tiro na cabeça mata na hora. Você também reanima colegas caídos: mire em um a até 2,5 m e segure H 5 s.
  Inimigos também caem e podem ser socorridos pelos colegas deles. Caído, só F11 e desistir funcionam.
  "Curar" na roda (T) agora também levanta caídos do esquadrão. A lista do esquadrão mostra " · caído".
Experimente à vontade: caia longe e perto do seu esquadrão; desista; espere o tempo acabar; reanime
  um colega; caia dentro de um blindado no posto de artilheiro e pilotando um helicóptero.
  Também, à vontade (conferência do herdado): no ARC_Eden sem escaramuça e num cenário do jogo base,
  abra a loja (F6), dirija um blindado pelo assento do artilheiro e mire e recarregue a torre.
Padrões em uso (diga se quiser outro):
  - tela de caído: visão normal com bordas, tempo e quem vem (wounds.downedView)
  - sem aliado por perto: espera o tempo ou desiste (wounds.offerSwapWhenAlone)
  - ao desistir, o corpo morre (wounds.giveUpKeepsBody)
  - " · caído" na lista (wounds.rosterShowDowned)
O que o agente vai ler: "Downed", "Revived", "Bled out", "Head kill", "Rescue", "Kill credited ...
  DOWNED_LATER", a guarda do veículo e do helicóptero, e o resumo do minuto (WND Summary).
```

## Registro de implementação

*(vazio — preencher ao concluir: caminho do caído (vanilla, prefab do modo de jogo ou simulado); `WP_HEAL` ou `WP_MOVE`; raio de conclusão; desistir com corpo; testes de ouro 2, 6, 7, 12 (a)/(b); quadro de evidências marcado)*
