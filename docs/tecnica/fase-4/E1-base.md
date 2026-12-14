# E1 — Base comum da Fase 4

> **Requisitos:**
> - CORE-T21: módulos e configuração (RNF-05);
> - CORE-T22: eventos, enums e a carteira no `REQ`;
> - CORE-T23: teto (`ARC_EBudgetMode` e reserva por dono);
> - CORE-T24: costura do fornecedor da loja;
> - CORE-T25: ação `ARC_VoluntarySwap`;
> - CORE-T26: resumo por módulo, `log.sh`, presets e a tabela RNF-05.
>
> **Decisões:** `D-102`, `D-103`, `D-104`, `D-105`, `D-107`, `D-108`, `D-112`, `D-115`. **Riscos:** `R-72`, `R-75`, `R-76`.
> **Depende de:** E0 (linha P13 da tabela de decisão) e da **`fase-3/E1` no código** (portão de início, `D-103`). Confira antes de começar:
> ```bash
> grep -rn "m_OnKillCredited\|static bool IsActive\|class ARC_ModuleStats" ArcadeSkirmish/scripts | head
> ```
> Sem as três, **pare**: faça só a E0.
> **Ramo:** `fase-4`.
> **Saída:** com tudo ligado, o log mostra `Module initialized: FRT`, `Module initialized: REQ` e uma `Summary` por minuto de cada um, sem efeito no jogo. A carteira nasce no início da escaramuça (`[ARC][REQ] Wallet reset start=1000`). O ART reserva pelo dono (`External reserve owner=ART`).

---

## Padrões de gosto em uso

| Chave ou tecla | Padrão | Questão |
|---|---|---|
| `ARC_VoluntarySwap` (clique) | F1; substitutas F2 → Num5 (escolha da P13) | `QT-47` |

As demais chaves de gosto entram no `config.json` nesta etapa, com o padrão do `00-visao-geral.md` §5, mas só têm efeito nas etapas seguintes.

## Regras que valem nesta etapa

- **Nenhuma funcionalidade nova visível.** `FRT` e `REQ` fazem só `Init`, `Tick` vazio, `Summary`, e o `REQ` cria a carteira. A ação `ARC_VoluntarySwap` só escreve um log até a E2.
- **Teto de IA (`D-34`):** nada desta etapa cria IA. A troca de `bool forPlayerSquad` por `ARC_EBudgetMode` não muda nenhum número: `PLAYER_REINFORCEMENT` é exatamente o antigo `true`.
- **RNF-07:** a loja herdada não muda nesta etapa. A costura do fornecedor fica sem fornecedor registrado até a E6, e o caminho sem fornecedor é o código atual.
- **Teclas reservadas e F5/Insert:** proibidas para a ação nova (`D-115`).
- **Desligável (RNF-05):**
  - `modules.frt/req = false` não gera erro;
  - `modules.esc = false` desliga o `FRT` pela dependência (`Module FRT disabled: missing dependency ESC`).
- **Enforce:**
  - sem ternário;
  - arrays e mapas inicializados;
  - `ref` nos membros donos;
  - `override`;
  - `CallLater` removido no `Shutdown`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_CfgBattle.c` | **Novo.** DTOs `ARC_CfgFront`, `ARC_CfgReq`, `ARC_CfgReqPrice` |
| `Config/ARC_Config.c` | `ARC_CfgModules`: `frt`, `req` (`true`). `ARC_CfgLog`: `frt`, `req` (texto, `""`). `ARC_CfgSwap` (`:294`): campos `voluntary*`, `showDistance`, `airbornePilot`, `detachedOrbitSec`. `ARC_CfgPossession` (`:83`): `voluntaryMethod`. `ARC_CfgDebug` (`:55`): `frtProbe` (o `battleProbe` veio na E0). Raiz: `ref ARC_CfgFront front`, `ref ARC_CfgReq req`, com `Validate()` chamado depois dos DTOs da Fase 3 |
| `Core/ARC_Log.c` | `SetModule("FRT", cfg.frt)` e `SetModule("REQ", cfg.req)` no `Configure` |
| `Core/ARC_Module.c` | Registro: depois do `bhv`, na ordem `frt`, `req` (`D-104`) |
| `Front/ARC_FrontModule.c` | **Novo** (casca, pasta nova). `GetId()` = `"FRT"`, `GetTickInterval()` = 1,0 (constante `TICK_SEC`), `GetDependencies` → `"ESC"` |
| `Economy/ARC_RequisitionModule.c` | **Novo** (casca, pasta nova). `"REQ"`, 0,5 s (constante `TICK_SEC`) |
| `Economy/ARC_Wallet.c` | **Movido** de `Core/ARC_Wallet.c` (`git mv`) e preenchido (CORE-T22) |
| `Core/ARC_Runtime.c` | Remove `m_Wallet` (`:15`) e `GetWallet()` (`:176`), com o comentário `// D-105: a carteira e do REQ` |
| `Core/ARC_Core.c` | Getters novos junto dos outros (`:650-671`): `GetFront()`, `GetRequisition()`, `GetWallet()` (delega ao `REQ`; pode ser `null`) |
| `Core/ARC_Events.c` | Enums, tipos e invocadores novos (CORE-T22) |
| `Director/ARC_DirectorModule.c` | `ARC_EBudgetMode`, reserva por dono (CORE-T23) |
| `Player/ARC_BodySwapModule.c` | As quatro chamadas `AllowedSquadSize(f, need, true)` (`:468-481`) passam a `ARC_EBudgetMode.PLAYER_REINFORCEMENT` |
| `Support/ARC_FireSupportModule.c` | `SetExternalReserve(n)` (`:75`, `:117`, `:130`) passa a `SetExternalReserve("ART", n)` |
| `Legacy/ARC_ShopProvider.c` | **Novo.** Classe-base do fornecedor (CORE-T24) |
| `Legacy/ARC_ShopItem.c` | Campos novos (CORE-T24) |
| `Legacy/ARC_ShopModule.c` | Costura do fornecedor (CORE-T24) |
| `Configs/System/chimeraInputCommon.conf` | Ação `ARC_VoluntarySwap` no `ARC_Context` (CORE-T25) |
| `Input/ARC_Input.c` | Repassa a ação ao `TRC` (CORE-T25) |
| `Player/ARC_BodySwapModule.c` | Método novo `RequestVoluntary()`; nesta etapa só escreve o log (CORE-T25) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/log.sh`, `tools/fumaca.sh` | `FRT` e `REQ` no laço do "Resumo por módulo" (CORE-T26) |
| `tools/testes/RNF05-sem-frt`, `RNF05-sem-req` | **Novos** presets (CORE-T26) |

O cabeçalho de cada arquivo novo segue o molde dos existentes (`// Requisitos: CORE-T21 (D-104)` etc.).

## 2. Tarefas

## CORE-T21 — Módulos desligáveis e configuração

**Cascas.** Cada módulo herda `ARC_Module` (`Core/ARC_Module.c:6-37`), no molde das cascas da `fase-3/E1` (CORE-T15):

```
override string GetId() { return "FRT"; }
override float GetTickInterval() { return TICK_SEC; }
override void GetDependencies(out array<string> deps) { deps.Insert("ESC"); }   // só o FRT; usar a assinatura do BHV
override void Init(ARC_Core core) { m_Core = core; m_Stats = new ARC_ModuleStats("FRT", cfg.front.summarySec); s_Instance = this; }
override void OnSkirmishStart(ARC_SkirmishSetup setup) { }
override void Tick(float dt) { m_Stats.Begin(); /* E3–E4 */ m_Stats.End(); m_Stats.MaybeLog(); }
override void OnSkirmishEnd() { m_Stats.Reset(); }
override void Shutdown() { s_Instance = null; }
static ARC_FrontModule Get() { return s_Instance; }
```

O `REQ` é igual, com `"REQ"`, `cfg.req.summarySec` e sem dependência. A UI e os outros módulos sempre testam `null` (módulo desligado).

**Configuração.** Os DTOs ficam em `Config/ARC_CfgBattle.c`, com membros públicos sem `m_`, padrões nos inicializadores e `Validate()` com `ARC_CfgCheck`. As chaves de texto usam um `protected string OneOf(...)`, cópia do `Config/ARC_CfgFlight.c:153-159`; o primeiro valor é o padrão. `ARC_CfgReq` tem `ref ARC_CfgReqPrice price = new ARC_CfgReqPrice();`, que o JSON lê como `req.price`. Nomes e padrões: `00-visao-geral.md` §6. Faixas:

| DTO | Chave | Faixa |
|---|---|---|
| `front` | `maxSectors` (int) | 50–600 |
| | `captureRatio` | 1,1–5 |
| | `captureTimeSec` | 5–600 |
| | `captureGraceSec` | 0–10 |
| | `captureMinPresence` (int) | 1–10 |
| | `playerWeight` (int) | 1–10 |
| | `airborneAglM` | 1–50 |
| | `lastStandSectors` (int) | 0–10 |
| | `mapStyle` | `"FILL"`, `"LINE"` |
| | `mapAlpha` | 0,05–1 |
| | `blinkPeriodSec` | 0,2–5 |
| | `notifyRadiusM` | 0–5000 |
| | `notifyDurationSec` | 1–10 |
| | `counterReturnFrac` | 0,1–0,5 |
| | `counterKeepFromPlayerM` | 0–2000 |
| | `resultDelaySec` | 0–30 |
| | `summarySec` (nos dois DTOs) | 10–600 |
| `req` | `startPoints` (int) | 0–1.000.000 |
| | `earnMultiplier` | 0–10 |
| | `kill*`, `sectorCapture`, `squadCapture`, `revive` (int) | 0–100.000 |
| | `notifyDurationSec` | 1–10 |
| | `buyEnemyMinM` | 0–1000 |
| | `groundSpawnMaxM` | 10–200 |
| | `helipadSearchM` | 0–5000 |
| | `airSpawnMinFrontM` | 0–3000 |
| | `maxBoughtVehicles` (int) | 1–10 |
| | `maxBoughtSquads` (int) | 0–3 |
| | `abandonedCleanupM` | 100–3000 |
| | `abandonedCleanupSec` | 10–1200 |
| | `followRefreshSec` | 2–60 |
| `req.price` | todos (int) | 0–1.000.000 |
| `swap` | `voluntaryCooldownSec` | 0–600 |
| | `voluntaryEnemyBlockM` | 0–500 (0 = desligado) |
| | `airbornePilot` | `"ORBIT_THEN_LAND"`, `"LAND"`, `"REFUSE"` |
| | `detachedOrbitSec` | 0–600 |
| `possession` | `voluntaryMethod` | `""`, `"REQUEST_SPAWN"`, `"SET_POSSESSED"`, `"SET_CONTROLLED"` |
| `debugging` | `frtProbe` | `""`, `"capture"`, `"victory"` |

As chaves `bool` não têm validação.

**Invariante de preços (REQ-02).** Depois das faixas, `ARC_CfgReqPrice.Validate()` confere `armedHeli >= 10 × max(kit*)`. Se não valer, ele avisa e sobe o `armedHeli` para o mínimo: `ARC_Log.Warn("REQ", "Config req.price.armedHeli below 10x the dearest kit; set to <n>")`.

**Assistências.** Nenhuma chave nova. `ARC_Version.CURRENT_PHASE` passa a 4 na E3 (primeira funcionalidade da frente).

## CORE-T22 — Eventos, enums e a carteira no `REQ`

**`Core/ARC_Events.c`** (no molde dos tipos existentes: `void XFn(...); typedef func XFn; typedef ScriptInvokerBase<XFn> XInvoker;`):

```
enum ARC_ESectorFlag { PLAYER_PRESENT = 1, LED_SQUAD_PRESENT = 2, COUNTER_OFFENSIVE = 4, PROBE = 8 }
enum ARC_EPointsReason { KILL, SECTOR, SQUAD_SECTOR, REVIVE, MISSION, PURCHASE, REFUND, RESET }

void ARC_SectorChangeFn(int index, string oldOwner, string newOwner, int flags);
void ARC_DecidedFn(string winner);
void ARC_PointsFn(int delta, int reason, int total);

ref ARC_SectorChangeInvoker m_OnSectorOwnerChanged = new ARC_SectorChangeInvoker();   // escritor: FRT
ref ARC_DecidedInvoker m_OnSkirmishDecided = new ARC_DecidedInvoker();                // escritor: FRT
ref ARC_PointsInvoker m_OnPointsChanged = new ARC_PointsInvoker();                    // escritor: ARC_Wallet
```

`oldOwner` e `newOwner` usam a mesma chave do `ARC_Sector.m_sOwner` (`""` = disputado). O `reason` vai como `int` (valor de `ARC_EPointsReason`), porque o invocador não leva enum de outro arquivo sem problema de ordem.

**`Economy/ARC_Wallet.c`:**

```
class ARC_Wallet
{
    protected int m_iBalance;
    protected ARC_Events m_Events;               // não dono
    void ARC_Wallet(ARC_Events events, int start);   // m_iBalance = start; dispara (start, RESET, start)
    int Get();
    void Add(int delta, ARC_EPointsReason reason);   // delta <= 0 é ignorado; dispara o evento; log DEBUG
    bool TrySpend(int cost, ARC_EPointsReason reason = ARC_EPointsReason.PURCHASE);  // false se faltar; dispara (-cost)
    void Refund(int amount);                     // Add com REFUND
}
```

- **Criação.** O `REQ` cria a carteira no `OnSkirmishStart` com `cfg.req.startPoints` e a solta no `OnSkirmishEnd`. Log: `[ARC][REQ] Wallet reset start=1000`.
- **Quando não zera.** A contraofensiva (E4) não chama `StartSkirmish`, logo não zera. O recomeço chama, logo zera (`D-105`).
- **Escopo.** O `earnMultiplier` é aplicado por quem ganha (E5), não pela carteira.
- **`ARC_Core.GetWallet()`** devolve `ARC_RequisitionModule.Get().GetWallet()`, ou `null` com o `REQ` desligado.

## CORE-T23 — Teto: `ARC_EBudgetMode` e reserva por dono

Em `Director/ARC_DirectorModule.c`:

```
enum ARC_EBudgetMode { DIRECTOR, PLAYER_REINFORCEMENT, PURCHASE }

protected ref map<string, int> m_mExternalReserve = new map<string, int>();   // substitui m_iExternalReserve (:22)

int ExternalReserveTotal();                       // soma dos valores do mapa
int GetExternalReserve(string owner);             // 0 se não houver
void SetExternalReserve(string owner, int n);     // n <= 0 remove a chave
int AllowedSquadSize(string faction, int wanted, ARC_EBudgetMode mode = ARC_EBudgetMode.DIRECTOR);
```

- `ReservedSlots()` (`:148`) passa a `squadSizeMin × reinforcementReserveSquads + ExternalReserveTotal()`.
- `SetExternalReserve` escreve `[ARC][ESC] External reserve owner=<owner> n=<n> total=<total>`, que substitui a linha `External reserve set to` (`:156`).
- `AllowedSquadSize`:
  - `DIRECTOR`: o ramo `else` atual (`:178-190`), sem mudança.
  - `PLAYER_REINFORCEMENT`: o ramo `forPlayerSquad` atual (`:173-177`), com `ExternalReserveTotal()` no lugar de `m_iExternalReserve`.
  - `PURCHASE`: `free = cap - ReservedSlots() - TotalAlive()`, `size = Math.Min(wanted, free)`, **sem** o teste de equilíbrio. Log DEBUG `[ARC][ESC] Budget mode=PURCHASE wanted=<n> allowed=<n>`.
  - O piso `squadSizeMin` (`:191-193`) vale nos três modos.
  - **Nota (sabatina 9):** o piso não vale no modo `CREW` (`D-153`), criado na `fase-4-1/E1`.
- `OnSkirmishEnd` limpa o mapa.
- **Chamadores:**
  - `Player/ARC_BodySwapModule.c:468-481` e `Director/ARC_DirectorModule.c:474` passam a `ARC_EBudgetMode.PLAYER_REINFORCEMENT`;
  - `Director/ARC_ContactTracker.c:119-123` e `:406` ficam com o padrão;
  - o ART passa o dono `"ART"`.

  Confira com `grep -rn "AllowedSquadSize(\|SetExternalReserve(" ArcadeSkirmish/scripts`: nenhuma chamada com `true` pode sobrar.

**Métodos novos do diretor, usados pela E2 e pela E6** (escritos aqui, sem chamador nesta etapa):

```
//! Move um membro vivo de um ARC_Squad para outro: m_aMembers dos dois e o SCR_AIGroup (AddAIEntityToGroup).
//! Não cria nem apaga IA; TotalAlive não muda. Remove o esquadrão de origem se ficar vazio (RemoveSquad sem apagar membros).
bool MoveMember(IEntity member, ARC_Squad from, ARC_Squad to);
//! Cria um ARC_Squad de 1 membro em volta de um corpo que já existe (grupo novo da facção, sem soldado novo).
ARC_Squad AdoptBody(IEntity body, string faction);
```

`AdoptBody` cria o `SCR_AIGroup` pelo mesmo prefab de grupo que o `CreateSquad` usa (`ARC_Resources`). Ele põe o corpo nele com `AddAIEntityToGroup` e registra o esquadrão com `m_iInitialSize = 1` e ordem `NONE`, deixando o planejador dar a próxima. Log: `[ARC][ESC] Adopted body squad=<id> faction=<f>`.

## CORE-T24 — Costura do fornecedor da loja

**`Legacy/ARC_ShopProvider.c`** (classe-base com métodos vazios; o `SHP` não conhece o `REQ`):

```
class ARC_ShopProvider
{
    string GetHeader() { return ""; }                                    // linha de topo (saldo)
    bool ProvidesItems() { return false; }                               // false = só o cabeçalho; os itens são os da lista fixa (E5)
    void FillItems(notnull array<ARC_ShopItem> outItems) { }              // lista do momento, já ordenada por categoria
    string ItemLabel(ARC_ShopItem item) { return item.m_sName; }          // nome com preço e motivo de indisponível
    string TryBuy(ARC_ShopItem item) { return "req.refused_generic"; }    // "" = comprou; senão chave de texto do motivo
    string GetName() { return "none"; }
}
```

**`Legacy/ARC_ShopItem.c`:** campos novos `string m_sId` (identificador estável, como `kit.MG` ou `veh.armor.2`), `string m_sReason` (motivo de indisponível, chave de texto, `""` = disponível) e constantes `KIND_KIT = 6`, `KIND_SQUAD = 7`, `KIND_SUPPORT = 8` (a última só na 4.1). Nada muda nos itens da lista fixa.

**`Legacy/ARC_ShopModule.c`:**
- Campo `protected static ARC_ShopProvider s_Provider;` (não dono; o `REQ` é o dono), com `static void SetProvider(ARC_ShopProvider p)`, que escreve `[ARC][SHP] provider=<p.GetName()|none>`.
- `protected ARC_ShopProvider ActiveProvider()` devolve `s_Provider` só se `ARC_Core.Get()` existe e `IsRunning()`. Senão devolve `null`.
- `ToggleShop()`: ao abrir, se `ActiveProvider()` mudou desde a última abertura, refaz o `m_aVisible`. Com fornecedor que `ProvidesItems()`, por `FillItems`; com fornecedor só de cabeçalho, pela lista fixa. Sem fornecedor, pelo caminho atual do `CheckCatalog` (lista fixa). Log DEBUG `[ARC][SHP] open provider=<nome> items=<n>`.
- `RefreshShop()`: com fornecedor, a primeira linha depois do título é `GetHeader()`, e cada item usa `ItemLabel(item)` no lugar de `item.m_sName`. O resto (seleção, categorias, ajuda) não muda.
- `Buy(item)`: com fornecedor que `ProvidesItems()`, `string r = p.TryBuy(item)`. Com `r` vazio, nada mais, porque o `REQ` já avisou. Com `r` não vazio, `Msg(ARC_Loc.T(r), 4000)`. Depois, `m_aVisible` é refeito por `FillItems` (saldo e motivos mudam) e vem o `RefreshShop()`. Sem fornecedor, o código atual, intacto.

Nesta etapa ninguém chama `SetProvider`. A loja se comporta exatamente como antes. Testes de ouro 2, 11 e 12 no contexto (b), fora da escaramuça, para provar.

## CORE-T25 — Ação `ARC_VoluntarySwap`

**`.conf`** (no molde da `ARC_CommandWheel`, IDs da faixa `A7C000000004xxxx`, reservada à Fase 4):

```
  Action ARC_VoluntarySwap {
   Type Digital
   InputSource InputSourceSum "{A7C0000000040101}" {
    Sources {
     InputSourceValue "{A7C0000000040102}" {
      Input "keyboard:KC_F1"
      Filter InputFilterClick "{A7C0000000040103}" {
      }
     }
    }
   }
  }
```

A tecla é a da P13. Acrescente `"ARC_VoluntarySwap"` às `ActionRefs` do `ARC_Context`. Depois rode `powershell -File tools/empacotar.ps1`.

**`Input/ARC_Input.c`:** depois do `ARC_CommandWheel` (`:53-54`):

```
if (im.GetActionTriggered("ARC_VoluntarySwap"))
    OnVoluntarySwap();
```

`OnVoluntarySwap()` sai cedo sem core em `RUNNING`, com painel aberto ou com posse pendente (mesmos testes do `OnCommandWheel`, `:98-99`). Fora disso chama `core.GetBodySwap().RequestVoluntary("key")`, com teste de `null`.

**`ARC_BodySwapModule.RequestVoluntary(string via)`:** nesta etapa só escreve `[ARC][TRC] Voluntary requested via=<via>` (INFO). A E2 preenche.

Uma linha por partida, no `StartSkirmish`: `[ARC][CORE] Context keys voluntarySwap=<tecla>`. A tecla vem do registro da P13, como constante em `ARC_Input`.

## CORE-T26 — Resumo por módulo, `log.sh`, presets e RNF-05

**Formatos** (preenchidos nas etapas seguintes; nesta, contadores em zero):

```
[ARC][FRT] Summary t=600s sectors=212 ally=96 enemy=88 contested=28 captures=7 lost=3 stall=4 encircled=2 costMs=0.08
[ARC][REQ] Summary t=600s total=2350 earned=1850 spent=500 purchases=2 refused=1 costMs=0.02
```

- `stall` é o maior intervalo, em minutos, sem nenhuma captura.
- `encircled` é o número de setores cercados no momento.

**`tools/log.sh` e `tools/fumaca.sh`:** acrescentar `FRT` e `REQ` ao laço da seção "== Resumo por módulo" (criada na `fase-3/E1`): `for m in WND AMO MRK BHV FRT REQ ART AER; do ...`.

**Presets** `tools/testes/RNF05-sem-frt` e `RNF05-sem-req`, cada um com `LEIA.txt` e `config.patch.json` (`{"modules": {"frt": false}}` e `{"modules": {"req": false}}`), no molde do `tools/testes/RNF05-sem-inf`.

**Tabela RNF-05 (o que vale com cada módulo desligado; cada etapa respeita).**

| Desligado | Comportamento |
|---|---|
| `FRT` | Setores estáticos (os donos iniciais), sem captura, sem vitória, sem mapa de setores, sem ganho por setor. A restrição de compra "setor aliado" lê os donos iniciais. Plano da tela de troca como hoje |
| `REQ` | Sem carteira (`GetWallet()` = `null`), sem ganhos, sem kits. F6 abre a loja herdada de 42 veículos, de graça, também na escaramuça. A tela de resultado não mostra pontos |
| `TRC` | `ARC_VoluntarySwap` sem efeito (o `GetBodySwap()` é `null`); a entrada da roda não aparece |
| `ESC` | `FRT` desligado pela dependência; no `REQ`, a categoria "Esquadrão" some (sem diretor) e a restrição de inimigo perto vale "sem inimigo" |
| `ART` | Nenhuma reserva do dono `ART`; nada mais muda |
| `WND` (Fase 3) | Sem ganho por resgate (`Revive earn off: no WND`, uma vez) |
| `AER`, ou o portão do `PHYSICS` fechado | Troca voluntária no ar recusada (`reason=airborne_pilot`) |

## 3. API usada

Tudo já compila no mod ou está no apêndice A:

| Chamada | Fonte |
|---|---|
| `map<string, int>.Set`, `Get`, `Remove`, `Count`, `GetElement`, `Contains` | API de script (`Core/ARC_Config` e `ARC_SectorGrid` já usam `map`) |
| `InputManager.GetActionTriggered`, `ActivateContext` | `Input/ARC_Input.c:48` |
| `SCR_AIGroup.AddAIEntityToGroup` | `Core/ARC_Util.c:10` |
| `System.GetTickCount` | `Flight/ARC_FlightModule.c:151-172` |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `req.refused_generic` | Compra recusada | Purchase refused |
| `req.points_header` | Pontos: %1 | Points: %1 |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Módulos registrados na ordem | `Module initialized: ...` `BHV`, depois `FRT`, `REQ` | `grep "Module initialized"` |
| Resumo por minuto | uma `[ARC][FRT|REQ] Summary` por minuto, com `costMs=` | `bash tools/log.sh`, seção "Resumo por módulo" |
| RNF-05 | presets `RNF05-sem-frt` e `-req`: nenhuma `Module initialized: <X>`, nenhuma exceção com `ARC_` na pilha | `bash tools/fumaca.sh RNF05-sem-frt 120` e `-req` |
| `FRT` sem `ESC` | com `modules.esc = false`: `Module FRT disabled: missing dependency ESC`, sem exceção | `fumaca.sh` com patch manual |
| Carteira | `[ARC][REQ] Wallet reset start=1000` uma vez por `StartSkirmish` | `grep "Wallet reset"` |
| Reserva por dono | `[ARC][ESC] External reserve owner=ART n=<2×crew> total=<n>` no início; `n=0` no fim | `grep "External reserve"` |
| Nenhum `forPlayerSquad` sobrando | `grep -rn "AllowedSquadSize(.*true" ArcadeSkirmish/scripts` vazio | estático |
| Tecla | `[ARC][CORE] Context keys voluntarySwap=F1` (ou a da P13); `Voluntary requested via=key` ao apertar | sessão de 10 min |
| Loja herdada intacta | testes de ouro 2, 11, 12 no contexto (b); `[ARC][SHP] provider=` não aparece | registro |
| Sem efeito visível | nenhuma mudança relatada pelo usuário | nota de entrega |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E1 (base)
O que mudou: nada que você veja. Entraram as peças comuns da fase (módulos da frente e dos pontos,
  ainda vazios; a carteira de pontos; a tecla da troca voluntária, que ainda não troca).
Experimente à vontade: jogue uma escaramuça normal de 10 min; aperte <F1> uma vez; abra a loja F6
  fora da escaramuça e compre um veículo, como sempre.
Padrões em uso: tecla da troca voluntária = <F1>. (Para trocar: diga a tecla e eu troco no arquivo de teclas.)
O que o agente vai ler: "Wallet reset start=1000" no início; um "Summary" por minuto de FRT e REQ;
  "Voluntary requested" quando você apertar a tecla; nenhum erro com os módulos desligados.
```

## Registro de implementação

*(vazio — preencher ao concluir: tecla escolhida e motivo; chamadas de `AllowedSquadSize` trocadas; divergências de assinatura; quadro de evidências marcado)*
