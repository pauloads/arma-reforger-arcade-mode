# E1 — Base comum da Fase 3

> **Objetivo:** deixar no código, antes de qualquer funcionalidade, tudo o que as etapas E2–E6 compartilham: os quatro módulos vazios e desligáveis, a configuração, os eventos, o crédito de abate com a fonte de destruição consertada, o predicado do caído com as regras que já valem, o contexto de teclas `ARC_InfContext` e a linha de resumo por minuto.
> **Requisitos:** CORE-T15 (módulos e configuração, RNF-05), CORE-T16 (eventos, `ARC_KillCredit`, produtor de destruição), CORE-T17 (`IsDowned`/`IsActive` e regras do caído), CORE-T18 (`ARC_InfContext`), CORE-T19 (resumo por módulo, `log.sh`, presets).
> **Decisões:** `D-86`, `D-87`, `D-88`, `D-89` (conserta a `D-69`), `D-92`, `D-93`, `D-99`. **Riscos:** `R-46`, `R-47`, `R-50`, `R-53`, `R-60`, `R-62`.
> **Depende de:** E0 (linhas P7 e P8 da tabela de decisão).
> **Ramo:** `fase-3`.
> **Saída:** com tudo ligado, o log mostra `Module initialized: WND`, `AMO`, `MRK`, `BHV` e uma `Summary` por minuto de cada um, sem efeito no jogo. A morte de um inimigo pelo jogador escreve `[ARC][CORE] Kill credited: reason=DIRECT`.

---

## Padrões de gosto em uso

| Chave ou tecla | Padrão | Questão |
|---|---|---|
| `ARC_InfAct` (segurar) | H; substitutas J → K → `,` (escolha da P7) | `QT-29` |
| `ARC_Mark` (clique) | botão do meio (`mouse:button2`); substitutas K → `.` (escolha da P7) | `QT-34` |

As demais chaves de gosto entram no `config.json` nesta etapa, com o padrão do `00-visao-geral.md` §5, mas só têm efeito nas etapas seguintes.

## Regras que valem nesta etapa

- **Nenhuma funcionalidade nova visível.** Os quatro módulos fazem só `Init`, `Tick` vazio e `Summary`.
- **Teto de IA (`D-34`):** nada desta etapa cria IA.
- **§1.4:** o crédito de abate é só evento e log; nada aparece na tela.
- **Teclas reservadas e F5/Insert:** proibidas para as duas ações novas (`D-93`).
- **Desligável (RNF-05):** `modules.wnd/amo/mrk/bhv = false` não gera erro; `modules.esc = false` desliga o `BHV` pela dependência (`Module BHV disabled: missing dependency ESC`).
- **Enforce:** sem ternário; arrays inicializados; `ref` nos membros donos; `override`; `CallLater` removido no `Shutdown`; `int / int` é divisão inteira.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_CfgInfantry.c` | **Novo.** DTOs `ARC_CfgWounds`, `ARC_CfgAmmo`, `ARC_CfgMark`, `ARC_CfgBehavior` |
| `Config/ARC_Config.c` | `ARC_CfgModules`: `wnd`, `amo`, `mrk`, `bhv` (todos `true`). `ARC_CfgLog`: `wnd`, `amo`, `mrk`, `bhv` (texto, padrão `""`) com `ValidLogLevel(..., true, ...)`. Raiz: `ref ARC_CfgWounds wounds`, `ref ARC_CfgAmmo ammo`, `ref ARC_CfgMark mark`, `ref ARC_CfgBehavior behavior`, com `Validate()` chamado depois de `flight.Validate()` (`Config/ARC_Config.c:637`) |
| `Core/ARC_Log.c` | `SetModule("WND", cfg.wnd)`, `("AMO", cfg.amo)`, `("MRK", cfg.mrk)`, `("BHV", cfg.bhv)` no `Configure` (`Core/ARC_Log.c:27-36`) |
| `Core/ARC_Module.c` | Registro: depois do `art` (`:58`), na ordem `wnd`, `amo`, `mrk`, `bhv` (`D-88`) |
| `Infantry/ARC_WoundModule.c` | **Novo** (casca). `GetId()` = `"WND"`, `GetTickInterval()` = `cfg.wounds.tickSec` |
| `Infantry/ARC_AmmoPickupModule.c` | **Novo** (casca). `"AMO"`, `cfg.ammo.scanSec` |
| `Infantry/ARC_MarkModule.c` | **Novo** (casca). `"MRK"`, 0,2 s (constante `TICK_SEC`, `D-88`) |
| `Behavior/ARC_AiBehaviorModule.c` | **Novo** (casca, pasta nova). `"BHV"`, 1 s, `GetDependencies` → `"ESC"` |
| `Core/ARC_ModuleStats.c` | **Novo.** Contadores, `costMs` e a linha `Summary` (CORE-T19) |
| `Core/ARC_KillCredit.c` | **Novo.** Serviço de crédito (CORE-T16) |
| `Core/ARC_Events.c` | Tipos e invocadores novos (CORE-T16) |
| `Core/ARC_SkirmishGameModeComponent.c` | `OnControllableDestroyed` (`:22-33`) passa a produzir o evento de destruição (plano A da P8) |
| `Core/ARC_Core.c` | Cria e destrói o `ARC_KillCredit`; getter `GetKillCredit()` junto dos outros (`:664-671`); linha `Health` ganha `down=` (`:198-227`) |
| `Core/ARC_Util.c` | `IsDowned(IEntity)` e `IsActive(IEntity)` ao lado de `IsAlive` (`:125-139`) |
| `Director/ARC_ContactTracker.c`, `UI/ARC_EnemyIntel.c`, `Director/ARC_Squad.c`, `Input/ARC_Input.c`, `Support/ARC_FireSupportModule.c`, `Player/ARC_BodySwapModule.c` | Regras do caído que já valem (CORE-T17) |
| `Configs/System/chimeraInputCommon.conf` | Contexto `ARC_InfContext` e ações `ARC_InfAct`, `ARC_Mark` (CORE-T18) |
| `Input/ARC_Input.c` | Ativa o `ARC_InfContext` e repassa as ações (CORE-T18) |
| `Flight/ARC_FlightModule.c` | Getter novo `bool IsPilotSessionActive()` que devolve `m_Session.IsActive()` (`:23`); nada mais muda |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/log.sh`, `tools/fumaca.sh` | Seção "== Resumo por módulo" (CORE-T19) |
| `tools/testes/RNF05-sem-wnd`, `-amo`, `-mrk`, `-bhv` | **Novos** presets (CORE-T19) |

Cabeçalho de cada arquivo novo no molde dos existentes (`// Requisitos: CORE-T15 (D-88)` etc.).

## 2. Tarefas

## CORE-T15 — Módulos desligáveis e configuração

**Cascas.** Cada módulo herda `ARC_Module` (`Core/ARC_Module.c:6-37`) e, nesta etapa, faz só:

```
override string GetId() { return "WND"; }
override float GetTickInterval() { return m_Core.GetConfig().wounds.tickSec; }
override void Init(ARC_Core core) { m_Core = core; m_Stats = new ARC_ModuleStats("WND", cfg.wounds.summarySec); }
override void Tick(float dt) { m_Stats.Begin(); /* E2–E6 */ m_Stats.End(); m_Stats.MaybeLog(); }
override void OnSkirmishEnd() { m_Stats.Reset(); }
override void Shutdown() { }
```

Cada módulo guarda uma instância estática (`static ARC_WoundModule Get()`), no molde do `ARC_FlightModule.Get()` (`Flight/ARC_FlightModule.c:93`), zerada no `Shutdown`. A UI e os outros módulos sempre testam `null` (módulo desligado).

**Configuração.** Os quatro DTOs ficam em `Config/ARC_CfgInfantry.c`, membros públicos sem `m_`, padrões nos inicializadores, `Validate()` com `ARC_CfgCheck` (`Config/ARC_JsonFile.c:49-105`). Para as chaves de texto, cada DTO tem o seu `protected string OneOf(string v, string a, string b, string c, string name)`, cópia do `Config/ARC_CfgFlight.c:153-159` (o primeiro valor é o padrão). Nomes e padrões: `00-visao-geral.md` §6 (relatório §5). Faixas:

| DTO | Chave | Faixa |
|---|---|---|
| `wounds` | `tickSec` | 0,1–1 |
| | `woundedThreshold`, `regenCap`, `medkitCap`, `reviveHealth` | 0,05–1 |
| | `woundedAimDamage`, `bandageHeal`, `headLethalMinFraction` | 0–1 |
| | `bleedPerSec`, `regenPerSec` | 0–1 |
| | `floorHealth` | 0,001–0,1 |
| | `bandageHoldSec`, `giveUpHoldSec` | 0,5–10 |
| | `medkitHoldSec`, `reviveHoldSec` | 1–20 |
| | `kitUses` (int) | 0–20 |
| | `medkitsStart` (int) | 0–5 |
| | `regenDelaySec` | 0–120 |
| | `downedTimeSec`, `aiDownedTimeSec` | 5–300 |
| | `reviveRangeM` | 1–5 |
| | `aiReviveSearchM` | 0–200 |
| | `playerDamageScale` | 0,1–3 |
| | `downedView` | `"EDGES"`, `"VANILLA"`, `"NONE"` |
| | `hudMode` | `"ICON_EDGES"`, `"EDGES"`, `"ICON_HEALTH"` |
| | `summarySec` (nos quatro DTOs) | 10–600 |
| `ammo` | `radiusM` | 0,5–5 |
| | `scanSec` | 0,1–5 |
| | `maxSourcesPerScan` (int) | 1–16 |
| | `maxItemsPerScan` (int) | 1–20 |
| | `minFillFraction` | 0–1 |
| | `boxCooldownSec` | 0–600 |
| | `notifyMode` | `"GROUPED"`, `"EACH"`, `"NONE"` |
| | `notifyGroupSec` | 0–10 |
| | `notifyDurationSec` | 1–10 |
| `mark` | `rangeM` | 50–2000 |
| | `soldierSec`, `vehicleSec`, `pointSec` | 1–120 |
| | `pickToleranceDeg` | 0–5 |
| | `allyRadiusM` | 0–2000 |
| | `losHz` | 1–10 |
| | `lostAfterSec` | 0,5–30 |
| | `maxActive` (int) | 1–10 |
| | `focusSec`, `announceCooldownSec` | 0–600 |
| | `style` | `"BRACKETS"`, `"DIAMOND"`, `"MAP_ONLY"` |
| | `color` (int ARGB) | sem faixa |
| `behavior` | `enemyFrequencyFactor` | 0,25–4 |
| | `nearPlayerM` | 50–1000 |
| | `suppressThreshold`, `abandonHealth` | 0–1 |
| | `suppressedFireRateCoef` | 0,1–1 |
| | `flankMinMembers` (int) | 2–12 |
| | `flankCooldownSec`, `smokeCooldownSec` | 5–1200 |
| | `flankMaxConcurrent` (int) | 0–6 |
| | `flankOffsetM` | 20–300 |
| | `flankTimeoutSec` | 20–600 |
| | `smokeMinMoveM` | 0–500 |

As chaves `bool` não têm validação. Os valores fora da faixa viram o limite com o aviso padrão do `ARC_CfgCheck`.

**Assistências.** Nenhuma chave nova. `ARC_Version.CURRENT_PHASE` **continua 2 nesta etapa**: a E2 troca para 3 junto com o efeito do `autoAmmo` (`UI/ARC_AssistsPage.c:23-29, 92`).

## CORE-T16 — Eventos, `ARC_KillCredit` e a fonte de destruição

**Tipos novos em `Core/ARC_Events.c`** (no molde das linhas 7-33; nomes do parecer B §B3 e da `D-99`):

```c
void ARC_KillCreditFn(IEntity victim, int reason, float factor);   // reason: ARC_EKillCredit
typedef func ARC_KillCreditFn;
typedef ScriptInvokerBase<ARC_KillCreditFn> ARC_KillCreditInvoker;

void ARC_DownedEventFn(IEntity victim, IEntity attacker);
typedef func ARC_DownedEventFn;
typedef ScriptInvokerBase<ARC_DownedEventFn> ARC_DownedInvoker;

void ARC_RevivedEventFn(IEntity revived, IEntity reviver);
typedef func ARC_RevivedEventFn;
typedef ScriptInvokerBase<ARC_RevivedEventFn> ARC_RevivedInvoker;

void ARC_MarkEventFn(IEntity target, vector pos, int source);   // source: ARC_EMarkSource
typedef func ARC_MarkEventFn;
typedef ScriptInvokerBase<ARC_MarkEventFn> ARC_MarkInvoker;

enum ARC_EKillCredit { DIRECT, DOWNED_LATER, FIRE_SUPPORT }
enum ARC_EMarkSource { PLAYER, SUPPORT }
```

Na classe `ARC_Events`: `m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnCharacterRevived`, `m_OnTargetMarked`. Comentário em cada um: quem dispara (E1/E5/E3) e quem vai escutar (Fase 4 REQ-01, PRG-01, Fase 6 ATM-02). Nenhum módulo desta fase assina `m_OnKillCredited` (só a Fase 4 vai pagar).

**Produtor (plano A da `D-89`, se a P8 aprovou).** Em `ARC_SkirmishGameModeComponent.OnControllableDestroyed` (`Core/ARC_SkirmishGameModeComponent.c:22-33`), depois do `super` e do repasse ao `ARC_Core`:

```
Instigator inst = <getter confirmado na P8>;      // plano: Instigator.CreateInstigator(data.GetKillerEntity())
ARC_Runtime runtime = ARC_Runtime.Get();
if (runtime)
    runtime.NotifyEntityDestroyed(data.GetVictimEntity(), inst);   // Core/ARC_Runtime.c:51-55
```

Isso faz o `m_OnEntityDestroyed` disparar pela primeira vez. O `ARC_FireSupportModule` já o assina (`Support/ARC_FireSupportModule.c:55, 964-990`) e passa a creditar os abates do morteiro sem mudar uma linha (conserta `R-46`). Conferir no log a linha do `ART` que antes nunca aparecia.

**Plano B (a P8 reprovou).** `modded class SCR_DamageManagerComponent` em `Core/ARC_Hooks.c` com só `OnDamageStateChanged` (assinatura do apêndice A §13.8), `super` primeiro, e, quando o novo estado é destruído: `ARC_Runtime.NotifyEntityDestroyed(GetOwner(), GetInstigator())`. Com o plano B, o `OnControllableDestroyed` **não** chama o `NotifyEntityDestroyed`. Registrar qual dos dois ficou.

**`ARC_KillCredit` (`Core/ARC_KillCredit.c`).** Serviço sem tick, criado pelo `ARC_Core` no início da escaramuça e destruído no fim (assina no construtor, remove no `Shutdown`).

1. Assina `m_OnEntityDestroyed` e `m_OnFireSupportKill`.
2. `OnDestroyed(victim, instigator)`: se a vítima não é personagem nem veículo, sai. Se a vítima já está no conjunto de creditadas, sai. Depois, nesta ordem:
   1. **Morte depois de cair** (só com o `WND` ligado): `ARC_WoundModule.Get().GetDeathCause(victim)` é `BLED_OUT` (fim do tempo de caído) ou `GAVE_UP` → se `WasDownedByPlayer(victim)`, dispara `DOWNED_LATER` com fator 1,0; senão, não credita. Precisa vir antes do teste do instigador, porque o `WND` mata com `Kill(último instigador)`, que é o jogador nesse caso. A E5 implementa os dois getters; na casca da E1 eles devolvem `NONE`/`false`.
   2. **Abate direto:** `instigator.GetInstigatorEntity()` é o corpo atual do jogador (`SCR_PlayerController.GetLocalControlledEntity()`), ou o veículo em que ele está e que ele opera (mesmo teste do `Support/ARC_FireSupportModule.c:964-990`) → `DIRECT` com fator 1,0.
3. `OnFireSupportKill(victim, factor)`: dispara `FIRE_SUPPORT` com o fator recebido (se a vítima ainda não foi creditada).
4. Guarda a vítima num `ref set<IEntity>`; limpa o conjunto a cada 60 s (`CallLater`, removido no `Shutdown`).
5. Log (INFO): `[ARC][CORE] Kill credited: reason=DIRECT victim=<prefab> factor=1.0`.

Este serviço não paga nada: o pagamento é da Fase 4. Não existe hoje recompensa por abate no código (carteira e recompensa saíram na `D-44`; o `01-arquitetura.md` ainda as cita, correção da `D-100`).

## CORE-T17 — Predicado do caído e regras que já valem (`D-92`)

**Em `Core/ARC_Util.c`**, ao lado de `IsAlive` (`:125-139`):

```
//! Caído: estado INCAPACITATED (apêndice A §5). Morto ou nulo não é caído.
static bool IsDowned(IEntity e);
//! Ativo: vivo e não caído. Toda regra de combate e de ordem usa este.
static bool IsActive(IEntity e);
```

`IsDowned(e)` = o `WND` diz que está caído (`ARC_WoundModule.Get()` não nulo e `IsDowned(e)`; a casca da E1 devolve `false` e a E5 implementa, cobrindo também o caído simulado do plano B da S7(d)) **ou** `ChimeraCharacter` → `GetCharacterController().GetLifeState() == ECharacterLifeState.INCAPACITATED` (cobre a inconsciência vanilla com o `WND` desligado ou com `wounds.applyToEnemyAI = false`; parecer B §B8). `IsActive(e)` = `IsAlive(e) && !IsDowned(e)`. `IsAlive` **não muda** (o caído continua vivo; o teto conta o caído, `D-34`). Nesta etapa ninguém fica caído (o `WND` só faz isso na E5), então as regras abaixo já ficam certas sem efeito visível.

| Regra (`D-92`) | Onde | Mudança |
|---|---|---|
| O caído não conta como contato | `Director/ARC_ContactTracker.c:61-73` (`EnemyWithin`) | Pular membro com `!ARC_Util.IsActive(m)`; somar os pulados num contador do `ARC_ContactTracker` (getter `GetDownedIgnored()`, zerado a cada leitura), que sai na linha `Health` como `contactDownedIgnored=<n>` (o rastreador não tem linha própria de contato e roda a cada tick: nada de log por tick) |
| O caído não informa nem é informado no "V" | `UI/ARC_EnemyIntel.c:162-187` | Esquadrão sem nenhum membro ativo não conta como aliado que informa nem como inimigo informado |
| O caído não lidera | `Director/ARC_Squad.c:45-58` (`GetLeader`) | O primeiro membro `IsActive` (hoje `IsAlive`) |
| O jogador caído não abre a roda (T) | `Input/ARC_Input.c` (`OnCommandWheel`, perto da linha 102) | Trocar o teste de vivo por `IsActive` |
| A equipe do morteiro com todos caídos está indisponível | `Support/ARC_FireSupportModule.c:598-608` | O laço da equipe tira `!IsActive`; o motivo novo `art.team_down` entra no `UnavailableReason` (`:146-162`) |
| A troca de corpo não escolhe caído | `Player/ARC_BodySwapModule.c:248` | Já exige `ALIVE`; deixar explícito com `!ARC_Util.IsDowned(e)` no `IsEligibleInternal` (a TRC-03-T3 da E5 cria a linha `Candidates ... excludedDowned=`) |
| Linha de saúde | `Core/ARC_Core.c:198-227` | Acrescentar ao fim `" down=<n> contactDownedIgnored=<n>"` (caídos entre os membros dos esquadrões, por `IsDowned`) |

O planejador do diretor, o socorro e o resto das regras do caído ficam na E5 (INF-01-T12).

## CORE-T18 — Contexto de teclas `ARC_InfContext`

**No `.conf`** (`Configs/System/chimeraInputCommon.conf`), seguindo o molde das ações `ARC_Aer*`:

| Ação | ID (faixa nova da Fase 3) | Entrada padrão | Filtro |
|---|---|---|---|
| `ARC_InfAct` | `{A7C0000000030101}` (e seguintes para as entradas) | `keyboard:KC_H` (ou a substituta da P7) | nenhum (segurar; lido com `GetActionValue`, como `Flight/ARC_FlightIntent.c:81`) |
| `ARC_Mark` | `{A7C0000000030201}` (e seguintes) | `mouse:button2` (ou a substituta da P7), igual ao `ARC_AerAttack` | `InputFilterClick` |

O maior ID usado hoje é `{A7C0000000021502}`; a faixa `A7C000000003xxxx` está livre (regra de IDs da LEG-T2). Contexto: `ActionContext ARC_InfContext { Priority 10 Flags 1 ActionRefs { "ARC_InfAct" "ARC_Mark" } }`, no molde dos contextos do mod. Depois de editar: `powershell -File tools/empacotar.ps1` (regenera o `.rdb`).

**Em `Input/ARC_Input.c`**, depois do bloco do `ARC_Context` (`:48-55`):

```
if (core.IsRunning() && !ARC_PanelMenu.IsPanelOpen() && !core.GetPossession().IsPending() && !PilotSession())
{
    im.ActivateContext("ARC_InfContext");
    float act = im.GetActionValue("ARC_InfAct");
    bool mark = im.GetActionTriggered("ARC_Mark");
    ARC_InfInput.Set(act > 0.5, mark);      // estado do quadro, lido pelos módulos no tick
}
else
    ARC_InfInput.Set(false, false);
```

`PilotSession()` = `ARC_FlightModule.Get()` não nulo e `IsPilotSessionActive()`. `ARC_InfInput` é uma classe estática pequena (no mesmo arquivo) com `static bool IsActHeld()`, `static bool ConsumeMark()` (devolve `true` uma vez por clique) e `static float GetHeldSec()` (acumulado por quadro enquanto segura; zera ao soltar). Assim a lógica dos módulos fica no tick e nunca lê o `InputManager` (regra de UI e lógica).

**Caído (E5).** Com o jogador caído, só a desistência usa a `ARC_InfAct`, e o `ARC_Mark` é ignorado. A regra fica no `WND`/`MRK`, não aqui.

**Log (uma vez, no `Init` do core):** `[ARC][CORE] InfContext keys act=<tecla> mark=<tecla>` (texto fixo no código com a escolha da P7).

## CORE-T19 — Resumo por módulo, `log.sh` e presets

**`ARC_ModuleStats` (`Core/ARC_ModuleStats.c`).**

```
class ARC_ModuleStats
{
    void ARC_ModuleStats(string module, float summarySec);
    void Begin();                         // marca System.GetTickCount()
    void End();                           // soma o tempo gasto e conta o tick
    void Add(string counter, int n = 1);  // contadores nomeados (ordem de inserção preservada)
    void Set(string counter, int v);      // valores instantâneos (ex.: active=)
    void MaybeLog();                      // a cada summarySec: [ARC][<MOD>] Summary t=<s> <contadores> costMs=<média por tick>
    void Reset();
}
```

Molde da medição: `Flight/ARC_FlightModule.c:151-172`. `t=` é o tempo desde o início da escaramuça. Os contadores são **acumulados** desde o início (a última linha da sessão é o total). `costMs` é a média por tick no último intervalo, com 2 casas.

Formatos que cada módulo vai preencher (parecer B §C):

```
[ARC][WND] Summary t=600s downed=9 revived=4 bledOut=3 headKills=2 playerDowned=1 active=6 costMs=0.20
[ARC][AMO] Summary t=600s pickups=7 items=19 sources=5 full=1 costMs=0.10
[ARC][MRK] Summary t=600s marks=6 sharedTo=14 announced=5 losLost=2 costMs=0.10
[ARC][BHV] Summary t=600s flanks=5 flanksNear=3 smokes=4 smokesNear=3 rescues=2 abandons=1 suppressed=19 costMs=0.40
```

Nesta etapa os contadores existem com zero.

**`tools/log.sh`.** Seção nova depois da "== Linhas [ARC]":

```bash
echo "== Resumo por módulo (último Summary)"
for m in WND AMO MRK BHV ART AER; do grep -a "\[ARC\]\[$m\] Summary" "$S" | tail -1; done
```

**`tools/fumaca.sh`.** Na seção "== resumo", o mesmo laço do `log.sh` (último `Summary` de `WND`, `AMO`, `MRK`, `BHV`), para as conferências automáticas.

**Presets** `tools/testes/RNF05-sem-wnd`, `-amo`, `-mrk`, `-bhv`, cada um com `LEIA.txt` e `config.patch.json` no molde do `tools/testes/RNF05-sem-inf/config.patch.json` (`{"modules": {"wnd": false}}` etc.).

## 3. API usada

Tudo já compila no mod ou está no apêndice A, exceto:

| Chamada | Fonte |
|---|---|
| getter do `Instigator` no `SCR_InstigatorContextData` | **[doc online, versão a confirmar]**; nome confirmado na P8 |
| `Instigator.CreateInstigator(IEntity)` | **[doc online, versão a confirmar]**; só se a P8 mandar |
| `ECharacterLifeState.INCAPACITATED`, `GetLifeState` | apêndice A §5 |
| `InputManager.GetActionValue`, `GetActionTriggered`, `ActivateContext` | já compilam (`Flight/ARC_FlightIntent.c:81`, `Input/ARC_Input.c:48`) |
| `System.GetTickCount` | já compila (`Flight/ARC_FlightModule.c:151-172`) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `art.team_down` | Equipe de morteiro fora de combate | Mortar team out of action |
| `assist.auto_ammo`, `assist.regen` | (já existem em `Core/ARC_LocTable.c:110-111`; não mudam) | — |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Módulos registrados na ordem | `Module initialized: ESC`…`ART`, depois `WND`, `AMO`, `MRK`, `BHV` | `grep "Module initialized"` |
| Resumo por minuto | uma `[ARC][WND|AMO|MRK|BHV] Summary` por minuto, com `costMs=` | `bash tools/log.sh`, seção nova |
| RNF-05 | presets `RNF05-sem-*`: nenhuma linha `Module initialized: <X>`, nenhuma exceção com `ARC_` na pilha | `bash tools/fumaca.sh RNF05-sem-wnd 120` (e os outros três) |
| `BHV` sem `ESC` | com `modules.esc = false`: `Module BHV disabled: missing dependency ESC`, sem exceção | `fumaca.sh` com patch manual |
| Fonte de destruição viva | `[ARC][CORE] Kill credited: reason=DIRECT victim=... factor=1.0` a cada inimigo morto pelo jogador | sessão de 10 min |
| Morteiro creditado (conserto da `D-69`) | `Kill credited: reason=FIRE_SUPPORT ...` depois de uma missão que mata | sessão com uma missão |
| Uma vez por vítima | nenhuma vítima repetida nas linhas `Kill credited` | `grep "Kill credited" | sort | uniq -d` vazio |
| Teclas | `[ARC][CORE] InfContext keys act=H mark=MMB` (ou a escolha da P7) | uma linha por partida |
| Saúde | `Health t=... wp=<n> down=0 contactDownedIgnored=0` | `grep "Health t="` |
| Sem efeito visível | nenhuma mudança relatada pelo usuário | nota de entrega |
| Fora da escaramuça | no cenário vanilla, nenhuma linha `[ARC][WND|AMO|MRK|BHV]` | sessão no cenário vanilla |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E1 (base)
O que mudou: nada que você veja. Entraram as peças comuns da fase (módulos vazios, configuração,
  teclas novas reservadas). O morteiro agora registra os abates dele (antes não registrava).
Experimente à vontade: jogue uma escaramuça normal de 10 min; mate alguns inimigos e, se quiser,
  peça uma missão de morteiro.
Padrões em uso: tecla de ação de ferimento = <H>; tecla de marcar = <botão do meio>.
  (Ainda não fazem nada. Para trocar: diga a tecla e eu troco no arquivo de teclas.)
O que o agente vai ler: "Kill credited" a cada abate seu; um "Summary" por minuto de cada módulo novo;
  nenhum erro com os módulos desligados (o agente roda isso sozinho).
```

## Registro de implementação

*(vazio — preencher ao concluir: plano A ou B da fonte de destruição; tecla escolhida e motivo; divergências de assinatura; quadro de evidências marcado)*
