# E1 — Base da Fase 5

> **Objetivo:** deixar no código, sem mudar o que o jogador vê, tudo de que a E2 a E6 precisam: configuração, eventos, o registro de aeronaves, o escritor único da escala do rotor, o caminho da aeronave no `DoTick` (com e sem sessão), o gancho de dano definitivo (ainda sem absorver nada), a fonte única de vida, o HUD da aeronave, o canal de som, o módulo `AAA` vazio, a cota por função no diretor e a leitura de armas montadas. **Conserta dois defeitos do código atual** achados pelo Juiz A: o alarme da AER-03 lê a vida vanilla (ficaria mudo com o dano simplificado) e o atuador de física repõe a escala do rotor a 1 ao soltar (apagaria a perda de potência).
> **Requisitos:** RNF-05 (módulos desligáveis), RNF-01 (custo), base de AER-05, AER-06, AER-08 e AER-10. Tarefas CORE-T32 a CORE-T35 e AER-T13 a AER-T17.
> **Decisões:** `D-122`, `D-123`, `D-125`, `D-127`, `D-128`, `D-133`, `D-134`, `D-135`. **Riscos:** `R-88`, `R-101`, `R-102`.
> **Depende de:**
> - **`fase-2-1/E1` no código e compilando** (`ARC_FlightArbiter`, `ARC_AerWeapons`). Sem ela, pare aqui (`D-121`);
> - E0, linhas S19 (classe do repasse), P15 (tecla) e P16 da tabela de decisão. Sem a P15, use K e registre.
>
> **Ramo:** `fase-5`.
> **Saída:**
> ```
> [ARC][CORE] Module initialized: AAA
> [ARC][AER] Aircraft registered id=<EntityID> prefab=<p> health=<0..1>
> [ARC][AER] RotorScale apply id=<EntityID> scale=<s> sources=PHYSICS:1.00
> [ARC][AER] Alarm source=BAR|VANILLA health=<0..1>
> [ARC][AER] Summary t=<s> aircraft=<n> band=<b> hijack=<n> autorot=0/0 flares=0 rearms=0 costMs=<ms>
> ```

---

## Padrões de gosto em uso

Nenhum novo nesta etapa. A tecla de `ARC_AerFlare` vem da P15 (padrão K, `QT-58`); a ação existe, mas só age na E6.

## Regras que valem nesta etapa

- **Nada muda para o jogador.** O voo é o da Fase 2 com a 2.1. Repetir os testes de toque da `fase-2/E4` e da `fase-2/E5` (registro da etapa).
- **Um escritor da escala do rotor.** Ao fim da etapa, `grep -rn "RotorSetForceScaleState" ArcadeSkirmish/scripts` só acha o `ARC_RotorScale` e a sonda da E0 (que a E7 apaga). Registrar a saída do `grep`.
- **Gancho sem lógica (`D-125`).** O `modded` só chama `super`, testa a bandeira e repassa.
- **O `AER` não conhece o `AAA`.** Nenhuma referência a `ARC_AirThreatModule` dentro de `Flight/`.
- **Desligável (RNF-05).** Tabela no CORE-T35.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_CfgFlight.c` | Subobjetos novos `damage`, `autorot`, `flares`, `rearm` (CORE-T32) |
| `Config/ARC_Config.c` | `ARC_CfgModules.aaa`, `ARC_CfgLog.aaa`, bloco de topo `airThreat` (`ARC_CfgAirThreat`) (CORE-T32) |
| `Core/ARC_Events.c` | Assinaturas, invocadores e enums da Fase 5 (CORE-T33) |
| `Air/ARC_AirThreatModule.c` | **Novo.** Módulo `AAA` vazio (CORE-T34) |
| `Air/ARC_MissileTracker.c` | **Novo.** Classe vazia, preenchida na E5 |
| `Core/ARC_Core.c` | Registro do `AAA` depois do `SEQ`; getter `GetAirThreat()` (CORE-T34) |
| `Director/ARC_DirectorModule.c` | `SetRoleQuota` e a consulta da cota na composição (CORE-T34) |
| `Content/ARC_ContentRules.c` | `ARC_ERole.ANTIAIR` (só o valor; a classificação é da E5) |
| `Flight/ARC_AircraftRegistry.c`, `Flight/ARC_AircraftState.c` | **Novos** (AER-T13) |
| `Flight/ARC_RotorScale.c` | **Novo** (AER-T14) |
| `Flight/ARC_HeliActuator.c` | O atuador de física deixa de chamar `RotorSetForceScaleState` (AER-T14) |
| `Flight/ARC_FlightModule.c` | Limpeza do registro, caminho da aeronave, `AnyAssist` estendido, contexto, alarme, `KeepEngineRunning`, `Perf`, `Summary`, `GetFlightSeconds` (AER-T15, AER-T16, CORE-T35) |
| `Flight/ARC_AircraftDamage.c` | **Novo.** `s_bActive`, `StaticHijack` (só conta nesta etapa), `GetHealth01` (AER-T16) |
| `Core/ARC_Hooks.c` | `HijackDamageHandling` definitivo; comentário da linha 5 corrigido (AER-T16) |
| `UI/ARC_AircraftHud.c`, `UI/ARC_AlertSound.c` | **Novos** (AER-T17) |
| `Flight/ARC_FlightHud.c` | `PlayAlert` passa a chamar o `ARC_AlertSound` (AER-T17) |
| `Flight/ARC_AerWeapons.c` (Fase 2.1) | `HasMountedWeapons`, `CollectMountedWeapons` (AER-T17) |
| `Flight/ARC_Autorotation.c`, `ARC_Countermeasures.c`, `ARC_RearmService.c` | **Novos**, vazios, com `IsActive()` devolvendo `false` (preenchidos na E3, E6 e E4) |
| `ArcadeSkirmish/Configs/System/chimeraInputCommon.conf` | Contexto `ARC_AircraftContext` e ação `ARC_AerFlare` (tecla da P15). Depois, `powershell -File tools/empacotar.ps1` |
| `Core/ARC_Input.c` | Ativa o `ARC_AircraftContext` quando o `AER` pedir (AER-T15) |
| `tools/log.sh` | `AER` e `AAA` na seção "== Resumo por módulo" (CORE-T35) |
| `tools/testes/RNF05-sem-aer/`, `RNF05-sem-dano/`, `RNF05-sem-descida/`, `RNF05-sem-aaa/` | **Novos** presets (CORE-T35) |
| `Core/ARC_LocTable.c` | Nenhuma chave nova nesta etapa |

## 2. Tarefas

## CORE-T32 — Configuração e validação

Em `Config/ARC_CfgFlight.c`, quatro classes novas, cada uma com `Validate()`, e quatro membros `ref` no `ARC_CfgFlight` (`damage`, `autorot`, `flares`, `rearm`), validados no `ARC_CfgFlight.Validate()` existente. Padrões do relatório §5.

| Classe | Campo | Faixa |
|---|---|---|
| `ARC_CfgFlightDamage` | `kineticScale`, `explosiveScale`, `collisionScale` | 0–10 |
| | `rotorStrikeScale` | 0–20 |
| | `instantKillDamage` | ≥ 0 (0 = não medido: a E2 escreve) |
| | `crashPassThroughMs` | 5–40 |
| | `bandDamaged`, `bandCritical` | 0,05–0,95, com `bandCritical < bandDamaged` (senão volta aos padrões, com `Warn`) |
| | `powerDamaged`, `powerCritical` | 0,1–1, com `powerCritical ≤ powerDamaged` |
| | `powerMode` | `OneOf("ROTOR_AND_GUIDE", "GUIDE_ONLY")` |
| | `smoke` | `OneOf` entre `AUTO`, `PARTICLE`, `ENGINE_ZONE`, `OFF` (o helper `OneOf` de três valores ganha um parâmetro opcional, ou dois testes) |
| | `unusableVanillaHealth` | 0,05–0,5 |
| | `alarmRepeatCriticalSec` | 0–60 (0 = não repete) |
| | `hudSegments` | 5–20 |
| `ARC_CfgAutorot` | `method` | `FAKE_POWER`, `ENGINE_OFF_STICK`, `ENGINE_OFF_PHYSICS`, `NONE` |
| | `minAglM` | 3–50 |
| | `failDetectSec` | 0,1–3 |
| | `descentMs` | 4–15 |
| | `forwardKmh` | 0–150 |
| | `descentScale`, `flareScale` | 0,05–1, com `descentScale < flareScale` |
| | `glideRatio` | 1–8 |
| | `lzSearchMaxM` | 100–2.000 |
| | `steer` | `OneOf("CURRENT", "KEYS")` |
| | `autoTarget` | `OneOf("UNTIL_INPUT", "ALWAYS", "NEVER")` |
| | `flareAglM` | 5–40; `flareSec` 0,5–8 |
| | `touchMaxVsMs`, `touchMaxHsMs`, `touchToleranceMs` | 1–15 |
| | `crewExitDelaySec` | 0–10 |
| `ARC_CfgFlares` | `charges` | 0–10; `perPress` 1–3; `rechargeSec` 1–120 |
| | `windowSec` | 0,5–5; `activeSec` 0,2–5; `successChance` 0–1 |
| | `defeatMode` | `OneOf("DELETE", "DEFLECT", "ABSORB")` |
| | `decoyDistM` | 10–300; `lockBeepSec`, `launchBeepSec` 0,1–3 |
| `ARC_CfgRearm` | `radiusM` | 5–200; `maxSpeedMs` 0,2–5 |
| | `supplySec`, `healthSec` | 1–120 |
| | `cost` | ≥ 0 |
| | `enemyBlockM` | 0–500 (0 = desligado) |
| | `notifyBelowHealth` | 0–1; `notifyRangeM` 100–5.000 |

Em `Config/ARC_Config.c`:
- `ARC_CfgModules`: `bool aaa = true;` (comentário `// Fase 5 (AER-08, D-123): ameaca antiaerea, so na escaramuca`).
- `ARC_CfgLog`: `string aaa = "";`.
- Classe nova `ARC_CfgAirThreat` e membro `ref ARC_CfgAirThreat airThreat` no `ARC_Config`, com `Validate()`: `maxActiveLow/Medium/High` 0–4; `lockSec` 0,2–10; `lockLostSec` 0,5–10; `lockRangeM` 300–6.000; `maxTracked` 1–4; `scanRadiusM` 300–3.000; `debugNearM` ≥ 0; `summarySec` 10–600.

**Critério:** um `config.json` com `flight.damage.bandCritical = 0.9` registra `Warn` e volta aos padrões; um `config.json` sem os blocos novos carrega com os padrões, sem erro.

## CORE-T33 — Eventos, enums e tempo de voo

Em `Core/ARC_Events.c`, no padrão do arquivo (assinatura, `typedef func`, `typedef ScriptInvokerBase<...>`):

```c
// Fase 5 (D-133). Disparados depois de o estado estar consistente.
enum ARC_EAirBand { NORMAL, DAMAGED, CRITICAL, FAILED }
enum ARC_EMissileStage { LOCK, LOCK_LOST, LAUNCH, DEFEATED, HIT, LOST }
enum ARC_EAirFailReason { BAR_ZERO, VANILLA, FUEL, DEBUG }

void ARC_AirBandFn(IEntity vehicle, int band);                                    // band: ARC_EAirBand
void ARC_AutorotEndFn(IEntity vehicle, bool success, int crewAlive, int crewTotal);
void ARC_MissileFn(IEntity vehicle, int stage, vector sourcePos);                 // stage: ARC_EMissileStage
void ARC_FlareFn(IEntity vehicle, int chargesLeft);
```

Invocadores no `ARC_Events` do runtime: `m_OnAircraftBandChanged`, `m_OnAutorotationEnded`, `m_OnMissileWarning`, `m_OnFlareFired`. Escritores únicos: `ARC_AircraftDamage` (faixa), `ARC_Autorotation` (fim), `ARC_AirThreatModule` (míssil), `ARC_Countermeasures` (despistador). Nesta etapa ninguém dispara; a E2 a E6 disparam.

`ARC_FlightModule.GetFlightSeconds()`: soma de `dt` com o jogador em qualquer assento de uma aeronave registrada, fora do chão (`!IsStillOnGround`). Só leitura (gancho da PRG-01, Fase 6).

## CORE-T34 — Módulo `AAA` vazio, função antiaérea e cota no diretor

**`ARC_AirThreatModule : ARC_Module`**, id `"AAA"`, tick 0,2 s, dependência dura `ESC` (`GetDependencies` devolve `{"ESC"}`, como o `ART`). Nesta etapa:
- `Init`: lê `airThreat`; log `[ARC][AAA] Init lockRange=<m> quota=<l>/<m>/<h>`;
- `OnSkirmishStart`: pede a cota (abaixo) para a facção inimiga com `maxActive` pela intensidade da escaramuça (`maxActiveLow`, `Medium`, `High`); como nada classifica `ANTIAIR` ainda, o diretor não troca vaga;
- `Tick`: nada; `Summary` a cada `summarySec` (CORE-T35);
- `Shutdown`: `SetRoleQuota("AAA", ANTIAIR, faction, 0)`.

Registro no `ARC_Core`, **depois do `SEQ`**: `..., FRT, REQ, SEQ, AAA`. Getter `GetAirThreat()`. Com `modules.aaa = false`: `[ARC][CORE] Module disabled by config: AAA`.

**`ARC_ERole.ANTIAIR`**: valor novo no fim do enum (`Content/ARC_ContentRules.c`), antes de `EXCLUDED` se a ordem for usada como índice; conferir os `switch` sobre `ARC_ERole` e acrescentar o caso (cai no mesmo trecho de `RIFLEMAN` até a E5).

**`ARC_DirectorModule.SetRoleQuota(string owner, ARC_ERole role, string faction, int maxActive)`** (molde da reserva por dono, `D-112`):

```
protected ref map<string, int> m_mRoleQuota;   // chave = owner + "|" + role + "|" + faction
void SetRoleQuota(string owner, ARC_ERole role, string faction, int maxActive);   // 0 apaga
int RoleQuota(ARC_ERole role, string faction);   // soma dos donos
```

Log: `[ARC][ESC] Role quota owner=<o> role=<r> faction=<f> max=<n>`. A composição (`BuildSquadComposition`, `Content/ARC_ContentCatalog.c:83-98`) ganha, nesta etapa, só o ponto de consulta: `RoleQuota(ANTIAIR, faction)` lido uma vez por composição; a troca de vaga é da E5. **O tamanho do esquadrão e a porta `AllowedSquadSize` não mudam** (`D-34`).

## CORE-T35 — `Summary`, `Perf`, presets, recursos e comentário

- **`[ARC][AER] Summary`** a cada 60 s, com o jogador em qualquer assento de aeronave registrada no último minuto: `t=<s> aircraft=<registrados> band=<faixa da atual> hijack=<n> absorbed=<v> passThrough=<n> autorot=<ok>/<n> flat=<okFlat>/<nFlat> flares=<n> rearms=<n> flightSec=<s> costMs=<média>`. Os contadores das etapas seguintes começam em 0.
- **`[ARC][AAA] Summary`** a cada `airThreat.summarySec`: `t=<s> active=<n> quota=<n> locks=<n> launches=<n> defeated=<n> hits=<n> costMs=<ms>`.
- **`Perf` do `AER`** (`Flight/ARC_FlightModule.c:158`): passa a medir o quadro quando há sessão **ou** quando o caminho da aeronave rodou (AER-T15). Teto 0,3 ms mantido (`D-47`). Linha nova no `Perf`: `aircraftMs=<média só do caminho da aeronave>`.
- **`tools/log.sh`**: `AER` e `AAA` na seção "== Resumo por módulo" (último `Summary` de cada um).
- **Presets** (`tools/testes/`), cada um com `LEIA.txt` e `config.patch.json`:
  - `RNF05-sem-aer`: `{"modules": {"aer": false}}`;
  - `RNF05-sem-dano`: `settings.patch.json` com `{"assists": {"simplifiedHeliDamage": false}}`;
  - `RNF05-sem-descida`: `settings.patch.json` com `{"assists": {"autorotation": false}}`;
  - `RNF05-sem-aaa`: `{"modules": {"aaa": false}}`.
- **`Core/ARC_Resources.c`**: as constantes de prefab achadas na E0 (fumaça, faíscas, explosão sem dano), com o GUID do `python tools/rdb_lookup.py`, nunca de memória. Vazias se a E0 não achou (as etapas tratam o vazio).
- **`Core/ARC_Hooks.c:5`**: o comentário passa a dizer que o `SCR_DamageManagerComponent` e o `SCR_ChatPanelManager` não migraram (`D-44`), e lista os métodos que o arquivo tem.

**Tabela RNF-05 (cada linha conferida pelo preset ou pelo F11, sem exceção com `ARC` na pilha):**

| Desligado | Comportamento | Log (uma vez) |
|---|---|---|
| `modules.aer = false` | Nada das Fases 5 e 5.1 do lado da aeronave; o gancho passa direto (`s_bActive = false`). O `AAA` continua pondo antiaéreos (eles atiram pelo vanilla), sem alerta | `[ARC][AAA] No aircraft side: AER absent` |
| `simplifiedHeliDamage = false` | Dano vanilla. A descida ainda dispara pela falha vanilla do motor | `[ARC][AER] Damage model=VANILLA` |
| `autorotation = false` | Falha de motor = motor travado e queda vanilla | `[ARC][AER] Autorotation off: vanilla fall` ao falhar |
| `flight.flares.enabled = false` | Sem tecla, sem cargas; o alerta continua | — |
| `flight.rearm.enabled = false` | Sem áreas, sem ícones | — |
| `modules.aaa = false` | Cota 0; sem travamento, disparo seguido nem alerta; o despistador solta e nunca engana | `[ARC][CORE] Module disabled by config: AAA` |
| `modules.esc = false` | `AAA` descartado pela dependência (`01` §5.2) | mensagem padrão |
| `FRT`, `REQ`, Fase 3 ausentes | Tabela de moles da `00` §3 | idem |

## AER-T13 — Registro de aeronaves

```
class ARC_AircraftState
{
    EntityID m_Id;
    IEntity m_Vehicle;               // cache; conferido pelo FindEntityByID na limpeza
    float m_fBar = 1;                // barra 0..1 (E2)
    int m_iBand;                     // ARC_EAirBand
    bool m_bEngineFailed, m_bUnusable;
    int m_iFailReason;               // ARC_EAirFailReason
    float m_fSavedStartupChance = -1;
    int m_iFlares;                   // cargas (E6)
    float m_fFlareRecharge;
    float m_fRearmSupply, m_fRearmHealth;   // progresso 0..1 (E4)
    IEntity m_Smoke;                 // partícula (E2)
}

class ARC_AircraftRegistry
{
    protected ref map<EntityID, ref ARC_AircraftState> m_mStates;
    protected float m_fCleanupAcc;

    ARC_AircraftState Find(IEntity vehicle);
    ARC_AircraftState Register(IEntity vehicle);   // idempotente
    void Cleanup(float dt);                        // a cada 5 s
    void ForEach(...);                             // para a restauração do vanilla (E2)
    int Count();
    void Clear();
}
```

- **Quem entra (`D-126`):** a aeronave em que o jogador está, em qualquer assento, com `VehicleHelicopterSimulation`, no escopo (`D-124`: `flight.scope`). Registrada na primeira vez; a barra começa em `GetHealthScaled()` da aeronave. Log `[ARC][AER] Aircraft registered id=<id> prefab=<p> health=<v>`.
- **Quem nunca entra:** o helicóptero de apoio da 4.1 (`D-113`; conferir pelo `SEQ`, se existir, com `ARC_Core.Get()` e teste de `null`) e qualquer aeronave sem o jogador a bordo.
- **Aeronave de apoio, mesmo com o jogador a bordo (sabatina 9, `D-155`; a `D-126` passa a dizer "aeronave de apoio nunca entra no registro, mesmo com o jogador a bordo").** `static void ExcludeSupport(IEntity vehicle)` guarda o `EntityID` num conjunto à parte, e o `Register` devolve `null` para ele. Quem cria aeronave de apoio a marca logo depois de criá-la: o `SEQ` (`fase-4-1/E5`) e o `INS` (`fase-6-1/E6`, o jogador vai como passageiro). Com `null`, o `AircraftPath` sai cedo: sem barra, sem despistador, sem rearme. A limpeza de 5 s tira também do conjunto as entidades que sumiram.
- **Limpeza:** a cada 5 s, no **começo** do `DoTick` (antes do teste do veículo do jogador): `GetGame().GetWorld().FindEntityByID(id)`; nula ou destruída sai. Também no `Shutdown` e no `OnSkirmishDetached`. Log DEBUG `Aircraft unregistered id=<id> reason=<gone|destroyed>`.
- **Chave `EntityID`** (`D-123`): uma entidade apagada não deixa chave pendurada.

## AER-T14 — `ARC_RotorScale`, escritor único

```
enum ARC_ERotorSource { PHYSICS, DAMAGE, AUTOROT, PROBE }

class ARC_RotorScale
{
    // por aeronave: fator de cada fonte (ausente = 1)
    protected static ref map<EntityID, ref map<int, float>> s_mFactors;
    static void Set(IEntity vehicle, ARC_ERotorSource src, float factor);   // aplica na hora
    static void Clear(IEntity vehicle, ARC_ERotorSource src);               // remove a fonte; aplica
    static float Product(IEntity vehicle);
    static float PowerFactor(IEntity vehicle);    // só a fonte DAMAGE (para o teto do guia)
    static void ClearAll();                        // Shutdown: repõe 1 em todas
    protected static void Apply(IEntity vehicle);  // ÚNICA chamada a RotorSetForceScaleState no código
}
```

- `Apply`: `VehicleHelicopterSimulation sim`; `sim.RotorSetForceScaleState(0, Product(vehicle))`. Sem fonte, `Product = 1`. Log DEBUG `RotorScale apply id=<id> scale=<s> sources=<FONTE:fator,...>`, só quando o produto muda.
- **Atuador de física** (`Flight/ARC_HeliActuator.c`):
  - `Begin` (linhas 315-318): em vez de `RotorSetForceScaleState(0, cfg.rotorForceScale)`, `ARC_RotorScale.Set(vehicle, PHYSICS, cfg.rotorForceScale)` (só se `≠ 1`, como hoje);
  - `End` (linhas 368-369): em vez de repor 1, `ARC_RotorScale.Clear(vehicle, PHYSICS)`. **É o conserto:** a fonte `DAMAGE` continua valendo depois de soltar a sessão.
- **Segunda camada (guia):** onde o guia lê `maxClimb` e `maxSpeed` (limites de subida e velocidade do `ARC_FlightGuidance`), multiplica por `ARC_RotorScale.PowerFactor(vehicle)`. Com `flight.damage.powerMode = "GUIDE_ONLY"`, a fonte `DAMAGE` não chama `Apply` (só o guia vale).
- A sonda da E0 passa a usar a fonte `PROBE` (troca a chamada direta).

**Critério:** o `grep` da regra da etapa; com o atuador de física, entrar e sair do piloto automático registra `sources=PHYSICS:<f>` e depois `scale=1.00`.

## AER-T15 — Caminho da aeronave no `DoTick` e `AnyAssist`

Ordem final do `DoTick` (atualiza a `fase-2-1/E1` §3, `D-134`):

```
0. (Fase 5) m_Registry.Cleanup(dt)                                   // a cada 5 s
1. jogador num veículo com VehicleHelicopterSimulation; ARC_AirProbe (só depuração);
   ARC_FlightProbe.IsActive -> Release("probe"); destruído -> Release("destroyed"); InScope
2. (2.1) armas: m_Weapons.Update, mira da porta, retícula, busca de alvos
3. (Fase 5) AircraftPath(vehicle, player, dt):
   a. state = m_Registry.Register(vehicle)
   b. a 2 Hz: ARC_AircraftDamage.UpdateBands(state)            (E2)
              trava do motor (D-128)                              (E2)
              ARC_RearmService.Update(state, dt)                  (E4)
              recarga dos despistadores                           (E6)
   c. por quadro: gatilhos da descida (ARC_Autorotation.CheckTriggers)   (E3)
                  m_bAircraftContext = escaramuça && sem painel && flares.enabled  (E6 lê a tecla)
                  ARC_AircraftHud.Update(state, dt)               (desenho)
4. AnyAssist(assists) || m_Autorot.IsActive(); IsSupported
5. em diante, como hoje; o árbitro escolhe AUTOROTATE antes de tudo (E3)
```

- `AircraftPath` roda com o jogador em **qualquer assento**, com ou sem sessão, e mede o próprio custo para o `Perf` (`aircraftMs`).
- **`IsDetachedOn` (sabatina 9, `D-155`).** No passo 1, se `IsDetachedOn(vehicle)` (método da `fase-4/E2b`) for verdadeiro, a aeronave é a da sessão destacada com o jogador como passageiro: o `DoTick` não abre sessão do jogador nem lê teclas de voo nela. O `ARC_SeatSwitcher` faz o mesmo teste e não oferece ciclo de assentos nessa aeronave. Sem a `fase-4/E2b` no código, o teste não existe e nada muda.
- `AnyAssist` (`Flight/ARC_FlightModule.c:124-126`): o teste do `DoTick` passa a `if (!AnyAssist(a) && !m_Autorot.IsActive()) { Release("assists_off"); return; }`. Nesta etapa `IsActive()` é sempre `false`.
- **Contexto `ARC_AircraftContext`:** declarado no `.conf` com a ação `ARC_AerFlare` (clique, tecla da P15). O `ARC_Input` ativa o contexto em todo quadro em que `ARC_FlightModule.WantsAircraftContext()` for verdadeiro (padrão do `ARC_FlightContext`). Nesta etapa, a ação só registra DEBUG `Flare key (inactive until E6)`.

## AER-T16 — Gancho de dano definitivo, vida única, alarme e motor

**Gancho (`D-125`), forma final:**

```c
// Core/ARC_Hooks.c, dentro do modded SCR_VehicleDamageManagerComponent existente
override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
{
	if (super.HijackDamageHandling(damageContext))
		return true;
	if (ARC_AirProbe.s_bHookOn)                                   // só com debugging.airProbe (E0); some na E7
		return ARC_AirProbe.OnVehicleDamage(this, damageContext);
	if (!ARC_AircraftDamage.s_bActive)                            // AER ligado, no escopo, simplifiedHeliDamage, >= 1 aeronave
		return false;
	return ARC_AircraftDamage.StaticHijack(this, damageContext);  // só aeronave registrada; senão false
}
```

Com o plano B da S19, o mesmo corpo vai na subclasse registrada na tabela de decisão, e só nela. Nenhum outro método.

**`ARC_AircraftDamage`** (nesta etapa):
- `static bool s_bActive`: recalculado a 2 Hz pelo `AER` = `modules.aer` && `InScope` && `assists.simplifiedHeliDamage` && `m_Registry.Count() > 0`.
- `static bool StaticHijack(SCR_VehicleDamageManagerComponent dmg, BaseDamageContext ctx)`: acha o estado pelo `EntityID` do dono; sem estado, `false`. Nesta etapa só conta (`hijack`) e devolve `false`. A E2 preenche.
- `static float GetHealth01(IEntity vehicle)`: com o estado e `simplifiedHeliDamage`, `m_fBar`; senão, `GetHealthScaled()` do gerenciador de dano.

**Alarme da AER-03** (`CheckAlarm`, `Flight/ARC_FlightModule.c:709-735`): troca `dmg.GetHealthScaled() < cfg.criticalHealth` por `ARC_AircraftDamage.GetHealth01(vehicle) < cfg.criticalHealth`. Log INFO uma vez por sessão: `[ARC][AER] Alarm source=<BAR|VANILLA> health=<v>`. **É o conserto do segundo defeito.**

**`KeepEngineRunning`** (`:400-410`): antes de `ForceStartEngine`, `if (state && (state.m_bEngineFailed || state.m_bUnusable)) return;` e `if (m_Autorot.IsActive()) return;`. Nesta etapa os campos são sempre `false`.

## AER-T17 — HUD da aeronave, canal de som e leitura de armas

**`ARC_AircraftHud`** (camada **9510**, `ARC_UiKit.MakeRootFrame(9510)`, padrão do `ARC_FlightHud`):
- existe com o jogador em qualquer assento de aeronave registrada (`hudAllSeats`; com `false`, só no piloto), com ou sem sessão; some ao sair;
- regiões (que não se sobrepõem ao `ARC_FlightHud`): barra e cargas sob a linha de estado (canto inferior esquerdo); seta de míssil na borda; texto "MÍSSIL!" no alto ao centro; progresso de rearme ao centro, embaixo;
- nesta etapa, só a raiz e os widgets vazios; nada visível;
- glifos só ASCII (`#`, `-`, `<`, `>`, `^`, `v`), como o `ARC_FlightHud`.

**`ARC_AlertSound`** (substitui o `PlayAlert` de intervalo compartilhado):

```
enum ARC_EAlertPrio { LAUNCH, LOCK, ENGINE, BAND, GENERIC }   // menor = mais urgente

class ARC_AlertSound
{
    static void Request(ARC_EAlertPrio prio, string soundEvent, float periodSec);  // pede um ritmo
    static void Stop(ARC_EAlertPrio prio);
    static void Tick(float dt);           // toca só o pedido de maior prioridade, no ritmo dele
}
```

- Um canal só: o pedido mais urgente cala os outros enquanto durar (`LAUNCH` > `LOCK` > motor > faixa).
- `ARC_FlightHud.PlayAlert()` passa a `ARC_AlertSound.Request(GENERIC, "ACTION_FAILED", 2)` (mesmo efeito de hoje).
- Som por `SCR_UISoundEntity.SoundEvent(...)`; o nome vem da P15. Log DEBUG `Alert sound=<nome> prio=<p>`.

**`ARC_AerWeapons`** (classe da 2.1, `D-122`), dois métodos estáticos de leitura, sem estado:
- `static int CollectMountedWeapons(IEntity vehicle, out array<BaseWeaponComponent> weapons)`: o gerenciador de armas do assento do piloto (apêndice §16) e, para cada assento com torre (`GetAttachedTurret`), o gerenciador da torre; devolve o número de armas;
- `static bool HasMountedWeapons(IEntity vehicle)`: `CollectMountedWeapons(...) > 0`, com cache por `EntityID` (a montagem não muda em voo).

## 3. API usada

| Chamada | Fonte |
|---|---|
| `HijackDamageHandling`, `BaseDamageContext` | **[doc online, versão a confirmar]**; S19 |
| `RotorSetForceScaleState` | `Flight/ARC_HeliActuator.c:315-318` |
| `GetWorld().FindEntityByID`, `GetID()` | API de script (`EntityID`) |
| `GetHealthScaled` | `Flight/ARC_FlightModule.c:720-722` |
| `SCR_UISoundEntity.SoundEvent` | `Flight/ARC_FlightHud.c:273` |
| `GetAttachedTurret`, gerenciador de armas | apêndice §15, §16; `fase-2-1/E1` (AER-T9) |
| `ScriptInvokerBase` | `Core/ARC_Events.c` |

## 4. Chaves de texto

Nenhuma nesta etapa.

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Módulo e RNF-05 | `Module initialized: AAA`; com cada preset `RNF05-*`, a linha da tabela do CORE-T35 e nenhuma exceção com `ARC` | `bash tools/fumaca.sh RNF05-sem-<x> 120` |
| Configuração | `[ARC][AAA] Init lockRange=1500 quota=1/2/3` | `grep "AAA\] Init"` |
| Registro sem sessão | `Aircraft registered` com as quatro assistências de voo desligadas no F11 | sessão livre |
| Escritor único | saída do `grep` da regra da etapa; `RotorScale apply ... sources=PHYSICS:<f>` e depois `scale=1.00` com o atuador de física | registro da etapa |
| Alarme | `Alarm source=BAR` (com `simplifiedHeliDamage`) ou `VANILLA` (sem) | sessão livre |
| Cota | `[ARC][ESC] Role quota owner=AAA role=ANTIAIR faction=<f> max=<n>` no início da escaramuça | `grep "Role quota"` |
| Sem regressão de voo | testes de toque da `fase-2/E4` e piloto automático da `fase-2/E5` iguais (o usuário não nota diferença) | sessão livre e nota do usuário |
| Custo | `Perf ... avg=` ≤ 0,3 ms; `aircraftMs=` registrado; `AER Summary ... costMs=` | `bash tools/log.sh` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E1 (base)
O que mudou: nada que você veja. Por baixo: o mod passa a lembrar de cada helicóptero em que você
  embarca, prepara a barra de vida, o canal de som dos alarmes e a tecla do despistador (ainda sem
  efeito), e corrige duas coisas do voo: o alarme de dano grave e a potência depois do piloto automático.
Experimente à vontade: voe como sempre, inclusive com as assistências de voo desligadas no F11, e use o
  piloto automático e o pouso assistido. Nada deve mudar.
Padrões em uso: nenhum novo.
O que o agente vai ler: "Aircraft registered", "RotorScale apply", "Alarm source=", "Module initialized: AAA",
  "Summary" do AER e do AAA, e o Perf.
```

## Registro de implementação

*(vazio — preencher ao concluir: classe do repasse (S19); saída do `grep` de `RotorSetForceScaleState`; tecla de `ARC_AerFlare`; testes de toque refeitos; quadro de evidências marcado)*
