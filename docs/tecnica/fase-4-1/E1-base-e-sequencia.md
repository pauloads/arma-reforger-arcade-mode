# E1 — Base da Fase 4.1, sequência de abates e pedido de apoio

> **Objetivo:**
> - Nasce o módulo `SEQ`. Ele conta os abates seguidos do jogador, libera os apoios em 3, 5, 7 e 10 e os guarda, um de cada.
> - O jogador pede um apoio pela roda T ("Apoios"), mirando o ponto ou com "no meu local".
> - O F6 ganha a categoria "Apoios".
> - Os apoios em si são cascas: cada um recusa com "ainda não disponível" até a etapa dele (E2, E3, E5).
>
> **Requisitos:**
> - SEQ-01 (critério: "3 abates seguidos liberam o drone; morrer zera a contagem");
> - SEQ-03 (critério: "a roda mostra os apoios disponíveis; o alvo é o ponto olhado até 1.500 m"; o mapa fica na E4);
> - a categoria "Apoios" da REQ-02.
>
> Tarefas CORE-T27 a CORE-T30, SEQ-01-T1 a SEQ-01-T4, SEQ-03-T1 a SEQ-03-T3, REQ-02-T9 e REQ-02-T10.
> **Decisões:** `D-104`, `D-108`, `D-111`, `D-117`, `D-118` (motivo `SUPPORT`), `D-119`. **Riscos:** `R-80`, `R-72`.
> **Depende de:** `fase-4/E6` no código (loja de requisição, carteira, fornecedor); `fase-3/E1` (`m_OnKillCredited`, `ARC_KillCredit`).
> **Ramo:** `fase-4-1`.
> **Saída:**
> ```
> [ARC][SEQ] Streak count=3 best=3
> [ARC][SEQ] Unlocked type=DRONE at=3
> [ARC][SEQ] Call type=DRONE via=AIM dist=612 -> refused reason=not_implemented
> [ARC][SEQ] Streak reset reason=death count=4
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `seq.notifyUnlockSec` | 5 (aviso "Apoio liberado: ...", sem som) | `QT-49` |
| `seq.allowFromPilotSeat` | `false` | `QT-51` |
| `seq.selfTargetTypes` | `"DRONE,SUPPLY"` (Espaço na roda = "no meu local") | `QT-51` |
| `seq.tier10Fallback` | `"NONE"` (sem helicóptero, o 10º abate não libera nada; `"BARRAGE"` dá uma barragem, se a sua não estiver guardada) | `QT-52` |
| `req.price.drone`, `supply`, `barrage`, `gunship` | 400, 300, 800, 2500 | `QT-46` |

## Regras que valem nesta etapa

- **§1.4 (`D-111`):** a contagem não aparece na tela a cada abate. Só a liberação avisa. A tela de resultado mostra a **melhor** sequência (`front.resultShowStreak`), nunca abates.
- **Um escritor (`D-108`):** `m_OnStreakChanged`, `m_OnSupportUnlocked` e `m_OnSupportCalled`, só pelo `SEQ`.
- **Sem cópia de evento (`D-103`):** o `SEQ` ouve `m_OnKillCredited` e `m_OnPlayerKilled` como estão.
- **Teto:** nada nesta etapa cria IA.
- **Fechar a roda não gasta** (`D-119`). O apoio só sai do estoque quando o `Start` dele dá certo.
- **Desligável:**
  - `modules.seq = false`: sem contagem, sem submenu na roda, sem categoria na loja, sem o motivo `SUPPORT` (o `ARC_KillCredit` testa `null`);
  - `modules.req = false`: os apoios só vêm da sequência.
- **Enforce:** sem ternário; `ref array<ref ARC_Support>` inicializado; nenhum `CallLater` sem remoção.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_CfgBattle.c` | `ARC_CfgSeq`; em `ARC_CfgReqPrice`, `drone`, `supply`, `barrage`, `gunship`; em `ARC_CfgMark` (Fase 3), `supportMaxActive` (CORE-T27) |
| `Config/ARC_Config.c` | `modules.seq`, `logging.seq`, `debugging.seqProbe`, raiz `ref ARC_CfgSeq seq` (CORE-T27) |
| `Core/ARC_Module.c`, `Core/ARC_Log.c` | Registro do `SEQ` depois do `REQ`; `SetModule("SEQ", ...)` |
| `Director/ARC_DirectorModule.c` (Fase 4) | `CREW` no fim do `ARC_EBudgetMode` e o ramo dele no `AllowedSquadSize` (CORE-T27, `D-153`) |
| `Streak/ARC_StreakModule.c` | **Novo** (pasta nova). Contagem, estoque, pedido, zonas de crédito (CORE-T27 a T29, SEQ-01, SEQ-03) |
| `Streak/ARC_Support.c` | **Novo.** Classe-base dos apoios e as quatro cascas (CORE-T28) |
| `Core/ARC_Events.c` | `ARC_ESupport`, `ARC_StreakFn`, `ARC_SupportFn`, três invocadores (CORE-T28) |
| `Core/ARC_KillCredit.c` (Fase 3) | Motivo `SUPPORT` antes do `DIRECT` (CORE-T29) |
| `Core/ARC_Events.c` | `ARC_EKillCredit` ganha `SUPPORT` no fim (CORE-T29) |
| `UI/ARC_CommandWheelPage.c` | Submenu `SUPPORT`, alvo de apoio, `OnQuick` (SEQ-03) |
| `Input/ARC_Input.c` | `OnCommandWheel` calcula o alvo de apoio e abre a roda só de apoio também com o `SEQ` (SEQ-03-T1) |
| `Economy/ARC_ReqShopProvider.c`, `Economy/ARC_ReqCatalog.c` | Categoria "Apoios" (REQ-02-T9, T10) |
| `UI/ARC_ResultPage.c` | Linha "Melhor sequência" (CORE-T30) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/log.sh`, `tools/fumaca.sh` | `SEQ` no laço do "Resumo por módulo" |
| `tools/testes/F41-seq/`, `tools/testes/RNF05-sem-seq/` | **Novos** presets (CORE-T30) |

## 2. Tarefas

## CORE-T27 — Módulo `SEQ` e configuração

**Casca**, no molde do `FRT` e do `REQ` (`fase-4/E1`, CORE-T21): `GetId()` = `"SEQ"`, `GetTickInterval()` = 0,25, sem dependência, `ARC_ModuleStats("SEQ", cfg.seq.summarySec)` e `static ARC_StreakModule Get()`.

**`ARC_CfgSeq`** (membros públicos, padrões do `00-visao-geral.md` §6). Faixas:

| Chave | Faixa |
|---|---|
| `thresholds` (`ref array<int>`) | 4 valores, cada um 1–50, crescentes; fora disso volta ao padrão com aviso |
| `killRewardFactor` | 0–1 |
| `notifyUnlockSec` | 1–10 |
| `aimMaxRange` | 100–3000 |
| `selfTargetTypes` | lista de `DRONE`, `BARRAGE`, `SUPPLY`, `GUNSHIP`, separada por vírgula; nomes desconhecidos são ignorados com aviso |
| `droneDurationSec` | 10–300 |
| `droneRadiusM` | 50–1000 |
| `droneScanSec` | 1–30 |
| `barrageMode` | `"LAUNCH"`, `"TRIGGER"`, `"EXPLOSION"` |
| `barrageShells` | 1–30 |
| `barrageSpreadM` | 0–200 |
| `barrageDelaySec` | 0–60 |
| `barrageIntervalSec` | 0,2–10 |
| `barrageDropHeightM` | 50–1000 |
| `confirmWithinM` | 0–500 |
| `supplyMode` | `"DROP"`, `"GROUND_SMOKE"`, `"GROUND"` |
| `supplyMaxSec` | 5–60 |
| `supplyLifetimeSec` | 30–1800 |
| `supplyRefillRadiusM` | 1–20 |
| `gunshipDurationSec` | 30–300 |
| `gunshipOrbitRadiusM` | 100–1000 |
| `gunshipAltitudeM` | 50–500 |
| `gunshipDoorGunners` | 0–2 |
| `gunshipPilot` | `"AUTO"`, `"AI"`, `"AER"` |
| `tier10Fallback` | `"NONE"`, `"BARRAGE"` |
| `summarySec` | 10–600 |

Mais:
- `mark.supportMaxActive`: 1–30;
- `debugging.seqProbe`: `""`, `"streak"`.

`ARC_CfgReqPrice.Validate()` confere também `gunship >= 10 × max(kit*)` (a mesma regra do `armedHeli`, porque o apoio é um helicóptero armado).

**Modo de orçamento `CREW` (`D-153`, sabatina 9).** O piso `squadSizeMin` da `fase-4/E1` (CORE-T23) recusaria a tripulação do helicóptero de apoio (E5). Acrescente `CREW` **ao fim** do `enum ARC_EBudgetMode` (`{ DIRECTOR, PLAYER_REINFORCEMENT, PURCHASE, CREW }`) e, no `AllowedSquadSize`, o ramo dele **antes** do piso e do teste de equilíbrio:

```c
if (mode == ARC_EBudgetMode.CREW)
{
	int free = cap - TotalAlive() - ReservedSlots();   // free = teto - vivos - reservas
	int granted = 0;
	if (free >= wanted)
		granted = wanted;                              // tudo ou nada
	ARC_Log.Info("ESC", string.Format("Budget CREW wanted=%1 free=%2 granted=%3", wanted, free, granted));
	return granted;
}
```

Tudo ou nada: devolve `wanted` ou 0, **sem** o piso `squadSizeMin` e **sem** o equilíbrio entre facções; respeita o teto e as reservas. Só para tripulações de dono (`SEQ`; depois `EVT` e `INS` na Fase 6.1 e `PRB` nas sondas). Quem pede `CREW` reserva com `SetExternalReserve(owner, n)` até a tripulação morrer ou ser apagada. Log `[ARC][ESC] Budget CREW wanted=<n> free=<k> granted=<n|0>` (o mesmo da `fase-6/E1`, CORE-T40, que só acrescenta o modo se esta etapa não o trouxe).

## CORE-T28 — Eventos, `ARC_ESupport` e a classe-base dos apoios

**`Core/ARC_Events.c`:**

```
enum ARC_ESupport { DRONE, BARRAGE, SUPPLY, GUNSHIP }        // ordem = seq.thresholds

void ARC_StreakFn(int count, int best);
void ARC_SupportFn(int type, vector pos);
ref ARC_StreakInvoker m_OnStreakChanged = new ARC_StreakInvoker();     // escritor: SEQ
ref ARC_SupportInvoker m_OnSupportUnlocked = new ARC_SupportInvoker(); // escritor: SEQ; pos = corpo do jogador
ref ARC_SupportInvoker m_OnSupportCalled = new ARC_SupportInvoker();   // escritor: SEQ; pos = alvo
```

**`Streak/ARC_Support.c`:**

```
class ARC_Support
{
    protected ARC_StreakModule m_Owner;
    ARC_ESupport GetType();
    string GetNameKey();                         // "seq.name_drone" etc.
    bool IsAvailable(out string why);            // "" = pode; senão a chave curta
    bool Start(vector pos, string via, out string why);
    void Tick(float dt);                         // chamado pelo SEQ a 0,25 s, só se IsActive
    bool IsActive();
    void Stop(string reason);                    // fim natural, abate, fim da partida
    bool OwnsKill(IEntity victim, vector pos);   // CORE-T29
}
class ARC_SupportDrone : ARC_Support { ... }     // E2
class ARC_SupportSupply : ARC_Support { ... }    // E2
class ARC_SupportBarrage : ARC_Support { ... }   // E3
class ARC_SupportGunship : ARC_Support { ... }   // E5
```

Nesta etapa, cada subclasse devolve `IsAvailable = false` com `why = "not_implemented"`. Cada uma fica em seu arquivo (`ARC_SupportDrone.c` etc.), para a etapa dela só preencher.

**Exceções de disponibilidade**, válidas para sempre:
- a barragem fica indisponível com a S16 reprovada (`why = "disabled"`);
- o helicóptero fica indisponível sem o portão do `PHYSICS` e sem a S18 (`why = "gate"`), até a E5.

O `SEQ` é dono das quatro (`ref array<ref ARC_Support> m_aSupports`, uma por tipo, na ordem do enum) e as cria no `Init`.

## CORE-T29 — Motivo de crédito `SUPPORT`

`ARC_EKillCredit` ganha `SUPPORT` **no fim**, para não mudar os valores da Fase 3.

Em `ARC_KillCredit.OnDestroyed` (`fase-3/E1`, CORE-T16), **antes** do teste de abate direto:

```
ARC_StreakModule seq = ARC_StreakModule.Get();
if (seq && seq.IsSupportKill(victim, victim.GetOrigin()))
{
    Credit(victim, ARC_EKillCredit.SUPPORT, ARC_Core.Get().GetConfig().seq.killRewardFactor);
    return;
}
```

`IsSupportKill(victim, pos)` pergunta a cada apoio ativo, ou terminado há menos de 10 s, `OwnsKill(victim, pos)`:
- **barragem:** `pos` dentro de `barrageSpreadM + 25` do alvo, entre a primeira granada e 10 s depois da última;
- **helicóptero:** o instigador é o helicóptero ou um tripulante dele (o `ARC_KillCredit` passa o instigador), ou a vítima está a 400 m da órbita durante a missão e o instigador não é o jogador;
- **drone e suprimentos:** nunca.

Log da Fase 3, com o motivo novo: `[ARC][CORE] Kill credited: reason=SUPPORT victim=<prefab> factor=0.5`.

O `REQ` (Fase 4 E5) já paga `base × fator` para qualquer motivo; nada muda nele. O `SEQ` **não** conta `SUPPORT` (SEQ-01-T1).

## CORE-T30 — `Summary`, resultado, presets

**`Summary`:**
```
[ARC][SEQ] Summary t=<s>s count=<n> best=<n> unlocked=<n> bought=<n> called=<n> refused=<n> stock=D1B0S1G0 costMs=<ms>
```

**Tela de resultado.** `ARC_ResultPage` (Fase 4 E4) mostra `frt.result_streak` com `SEQ.GetBest()` quando `front.resultShowStreak` e o `SEQ` existe.

**Preset `F41-seq`:**
- `config.patch.json`:
  ```
  {"debugging": {"enabled": true, "seqProbe": "streak"}}
  ```
- `LEIA.txt`: "Aos 20 s, a sonda soma 10 abates à sequência (um por segundo), sem matar ninguém, e libera os quatro apoios. Rodar `bash tools/fumaca.sh F41-seq 180`. Procure `Unlocked type=` quatro vezes."
- Com `seqProbe = "streak"`, o `SEQ` chama o mesmo `OnCounted()` interno de um abate, com log `[ARC][SEQ] Probe streak +1`.

**Preset `RNF05-sem-seq`:** `{"modules": {"seq": false}}`.

## SEQ-01-T1 — Contagem

O `SEQ` assina `events.m_OnKillCredited` no `OnSkirmishStart`. Em `OnKillCredited(victim, reason, factor)`:
- conta só se `reason` é `DIRECT` ou `DOWNED_LATER` (`D-117`), a vítima é **personagem** (`ChimeraCharacter`) e é de facção hostil (o mesmo teste do `REQ`, E5 da Fase 4);
- veículo não conta: os tripulantes dele contam um por um;
- `FIRE_SUPPORT` e `SUPPORT` não contam.

`OnCounted()`:
- `m_iCount++`;
- `m_iBest = Math.Max(m_iBest, m_iCount)`;
- dispara `m_OnStreakChanged(count, best)`;
- log `[ARC][SEQ] Streak count=<n> best=<n>`;
- chama `CheckUnlock()`.

## SEQ-01-T2 — Quando zera

| Situação | Zera? | Log |
|---|---|---|
| Morte do corpo atual (`m_OnPlayerKilled`), inclusive desistir caído (o `WND` mata o corpo) | Sim | `Streak reset reason=death count=<n>` |
| `StartSkirmish` (inclusive o "Recomeçar") | Sim, junto com o estoque | `Streak reset reason=start` |
| Troca voluntária (Fase 4 E2) | Não | — |
| Contraofensiva (Fase 4 E4) | Não | — |
| Caído sem morrer | Não | — |

O **estoque** não zera na morte (SEQ-01: "ficam guardados"). Só zera no `StartSkirmish`.

## SEQ-01-T3 — Limiares e ciclos

`CheckUnlock()`:
1. Para cada tipo `i` (0..3), com limiar `t = thresholds[i]`: libera se `m_iCount == t`.
2. Com `repeatAfterMax` e `m_iCount > max(thresholds)`, libera também se `(m_iCount - t) % max(thresholds) == 0`. Com os padrões: 13, 15, 17, 20, 23… (`D-117`).
3. `Unlock(type, "streak")`.

**Helicóptero indisponível** (`IsAvailable` falso com `why = "gate"` ou `"not_implemented"`):
- `tier10Fallback = "NONE"`: nada; log DEBUG `Unlock skipped type=GUNSHIP reason=<why>`;
- `"BARRAGE"`: `Unlock(BARRAGE, "fallback")`, se a barragem estiver disponível e não guardada.

## SEQ-01-T4 — Estoque e aviso

```
protected ref array<bool> m_aStock = {false, false, false, false};
bool HasStock(ARC_ESupport t);
bool AddToStock(ARC_ESupport t, string via);     // false se já guardado (comprar um já guardado é recusado, E1 REQ-02-T10)
```

`Unlock(type, via)`:
- se já está guardado: log DEBUG `Unlock ignored type=<t> reason=stocked` e mais nada (`D-117`);
- senão:
  - `m_aStock[type] = true`;
  - dispara `m_OnSupportUnlocked(type, corpo)`;
  - log `[ARC][SEQ] Unlocked type=<t> at=<count> via=<via>`;
  - aviso `string.Format(ARC_Loc.T("seq.unlocked"), ARC_Loc.T(nome))` por `notifyUnlockSec`, sem som. O `ARC_Notify` não toca som.

**§1.4:** nenhum aviso em `OnCounted`. Confira com `grep -n "Notify" Streak/ARC_StreakModule.c`: só em `Unlock`, `Call` (recusas) e nas classes de apoio.

## SEQ-03-T1 — Submenu "Apoios" na roda T

`UI/ARC_CommandWheelPage.c`:
- `ARC_EWheelMenu` ganha `SUPPORT` no fim; `MENU_COUNT` passa a 6 (`:97`). O `s_aLastIndex` (`:80`) cresce junto (`EnsureLast`, `:111`).
- `BuildEntries` (menu `MAIN`, `:216`) ganha `SubEntry("cmd.menu_support", ARC_EWheelMenu.SUPPORT)`, logo depois de `"cmd.menu_fire"`, com o `SEQ` presente.
- `BuildFireEntries` (`:188`) ganha a mesma entrada.
- `BuildSupportEntries()`: uma entrada por tipo, na ordem do enum, com id `"sup<i>"`:
  - texto: `ARC_Loc.T(nome)` mais `"  ✓"` se guardado, ou `"  —"` se não;
  - helicóptero: some se `IsAvailable` der `gate` e o `tier10Fallback` for `"NONE"`; nos outros casos aparece com "—".
- Escolher uma entrada: `seq.Call(type, m_SupportAim, "AIM")`, e a roda fecha.

`Input/ARC_Input.c`, `OnCommandWheel` (`:96-140`):
- calcula `ARC_AimResult supportAim = ARC_AimPoint.Compute(core.GetConfig().seq.aimMaxRange)` **ao abrir**, só com o `SEQ` presente, e passa à página por `page.SetSupportAim(supportAim)`;
- na recusa de comando (jogador não líder), abre a roda só de apoio também quando o `SEQ` existe (hoje, só com o ART). Sem ART, a roda só de apoio mostra "Apoios" e "Trocar de corpo" (Fase 4 E2).

## SEQ-03-T2 — `Call`: validar e começar

```
//! via: "AIM" | "SELF" | "MAP" (E4). Devolve "" se começou; senão a chave curta do motivo.
string Call(ARC_ESupport type, ARC_AimResult aim, string via, vector mapPos = vector.Zero);
```

Ordem dos testes. Cada recusa avisa `seq.refused_<motivo>` por 3 s e escreve `[ARC][SEQ] Call refused type=<t> via=<v> reason=<r>`:

| Motivo | Teste |
|---|---|
| `decided` | `core.IsDecided()` |
| `state` | corpo nulo ou não `IsActive` |
| `pilot` | `!allowFromPilotSeat` e o corpo no assento do piloto com sessão do `AER` (`ARC_VehicleSeat.IsPilotSeat` e `ARC_FlightModule.Get()` ativo) |
| `not_stocked` | `!HasStock(type)` |
| `unavailable` | `!support.IsAvailable(why)`; o log leva o `why` |
| `no_target` | `via = "AIM"` e `!aim.m_bHit` |
| `out_of_area` | alvo fora da área da escaramuça (`grid.IsInArea`) |
| (do apoio) | `support.Start(pos, via, why)` falso, com o `why` do apoio |

**Alvo:**
- `AIM`: `aim.m_vPos`;
- `SELF`: a origem do corpo;
- `MAP`: `mapPos`.

**Sucesso:**
- `m_aStock[type] = false`;
- dispara `m_OnSupportCalled(type, pos)`;
- log `[ARC][SEQ] Call type=<t> via=<v> dist=<m>`.

A confirmação da barragem perto do jogador é da própria barragem (E3, `Start` devolve `confirm` na primeira vez).

## SEQ-03-T3 — "No meu local" (Espaço)

`ARC_CommandWheelPage.OnQuick()`: hoje a roda não sobrescreve (`fase-4/00` §2). No submenu `SUPPORT`, com uma entrada selecionada cujo tipo está em `seq.selfTargetTypes`, chama `seq.Call(type, null, "SELF")`. Para os outros tipos, mostra `seq.self_not_allowed`. Fora do submenu `SUPPORT`, o `OnQuick` chama `super`.

## REQ-02-T9 — Categoria "Apoios" na loja

`ARC_ReqCatalog.Build` (Fase 4 E6) ganha, com o `SEQ` presente, a categoria `req.cat_support`, entre "Veículos" e "Esquadrão", com um item por tipo:
- `m_sId = "support.<TIPO>"`, `m_iKind = KIND_SUPPORT`;
- preço `req.price.<tipo>`;
- nome `seq.name_<tipo>`.

O helicóptero só entra com `IsAvailable` verdadeiro. A barragem com a S16 reprovada não entra. Como a categoria é refeita a cada abertura do F6 (`FillItems`), o helicóptero aparece sozinho quando a E5 o liga.

## REQ-02-T10 — Comprar um apoio

`ARC_ReqShopProvider.Reason(item)`, para `KIND_SUPPORT`:
- valem as restrições gerais (setor aliado, inimigo a 100 m, pontos);
- mais `req.refused_stocked` se `SEQ.HasStock(type)` ("Apoio já guardado").

`TryBuy` de um apoio: `seq.AddToStock(type, "purchase")` e débito, como na Fase 4 E6 (T7). Log `[ARC][REQ] Purchase item=support.<T> paid=<p> total=<t>` e `[ARC][SEQ] Unlocked type=<t> via=purchase`. O aviso "Apoio liberado" **não** sai na compra: o `Msg` "Comprado: ..." do `SHP` basta.

## 3. API usada

Tudo já compila no mod ou vem das Fases 3 e 4:
- `ARC_AimPoint.Compute` (`Player/ARC_AimPoint.c`; usado em `Input/ARC_Input.c:133-137`);
- `ARC_CommandWheelPage` (`UI/`), `ARC_PanelMenu`;
- `ARC_KillCredit` e `m_OnKillCredited` (Fase 3 E1);
- `ARC_SectorGrid.IsInArea` (`World/ARC_SectorGrid.c:331`).

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `cmd.menu_support` | Apoios | Support |
| `seq.name_drone` | Drone de reconhecimento | Recon drone |
| `seq.name_barrage` | Barragem de morteiro | Mortar barrage |
| `seq.name_supply` | Lançamento de suprimentos | Supply drop |
| `seq.name_gunship` | Helicóptero armado | Gunship |
| `seq.unlocked` | Apoio liberado: %1 | Support unlocked: %1 |
| `seq.refused_decided` | A escaramuça terminou | The skirmish is over |
| `seq.refused_state` | Não dá para pedir agora | Can't call it now |
| `seq.refused_pilot` | Não dá para pedir pilotando | Can't call it while flying |
| `seq.refused_not_stocked` | Apoio não disponível | Support not available |
| `seq.refused_unavailable` | Apoio ainda não disponível | Support not available yet |
| `seq.refused_no_target` | Sem alvo | No target |
| `seq.refused_out_of_area` | Alvo fora da área | Target outside the area |
| `seq.self_not_allowed` | Este apoio precisa de um alvo | This support needs a target |
| `req.cat_support` | Apoios | Support |
| `req.refused_stocked` | Apoio já guardado | Support already stored |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| 3 abates liberam o drone (SEQ-01) | `Streak count=3` seguido de `Unlocked type=DRONE at=3` | sessão livre; preset `F41-seq` |
| Morrer zera (SEQ-01) | `Streak reset reason=death count=<n>` depois de `[ARC][TRC] Player killed` | sessão livre |
| Troca voluntária não zera | `Voluntary swap ...` sem `Streak reset` no mesmo segundo | sessão livre |
| Guardado não acumula | `Unlock ignored ... reason=stocked` (DEBUG) | `F41-seq` com `logging.seq = DEBUG` |
| Ciclo depois de 10 | `Unlocked ... at=13` (drone), se a sequência chegar lá | `F41-seq` com 20 passos (registro) |
| Roda mostra os apoios (SEQ-03) | `Call type=... via=AIM dist=<≤1500>` ou `Call refused ... reason=no_target` | sessão livre |
| "No meu local" | `Call ... via=SELF` | sessão livre |
| `SUPPORT` antes do `DIRECT` | (E3, E5) `Kill credited: reason=SUPPORT` | depois das etapas |
| Loja | `Purchase item=support.DRONE` e `Unlocked ... via=purchase`; segunda compra `reason=stocked` | preset `F4-carteira` |
| §1.4 | nenhum aviso entre `Streak count=` e o próximo `Unlocked` | `logging.hud = DEBUG` |
| RNF-05 | `RNF05-sem-seq`: nenhuma `[ARC][SEQ]`, roda sem "Apoios", loja sem a categoria, nenhuma exceção | `fumaca.sh RNF05-sem-seq 120` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E1 (sequência e pedido)
O que mudou: abates seguidos liberam apoios (3 drone, 5 barragem, 7 suprimentos, 10 helicóptero), um de
  cada guardado; morrer zera a contagem, trocar de corpo não. A roda T tem "Apoios": escolha um olhando
  para o ponto (até 1.500 m) ou aperte Espaço para "no meu local". O F6 tem a categoria "Apoios".
  Os apoios em si ainda respondem "ainda não disponível" (chegam nas próximas etapas).
Experimente à vontade: faça 3 abates sem morrer e veja o aviso; abra a roda e escolha o drone; compre
  um apoio no F6 e tente comprar de novo.
Padrões em uso: aviso de 5 s sem som (seq.notifyUnlockSec); sem pedido do piloto (seq.allowFromPilotSeat);
  "no meu local" para drone e suprimentos (seq.selfTargetTypes); sem helicóptero, o 10º abate não libera
  nada (seq.tier10Fallback).
O que o agente vai ler: "Streak count=", "Unlocked type=", "Streak reset reason=", "Call ...".
```

## Registro de implementação

*(vazio — preencher ao concluir: como a roda ficou com o submenu novo; o que a sonda `streak` mostrou; quadro de evidências marcado)*
