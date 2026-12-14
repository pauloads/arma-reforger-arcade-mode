# E0 — Provas técnicas da Fase 5

> **Objetivo:** confirmar no PC do usuário, pelo log, os comportamentos da engine que decidem o desenho das aeronaves:
> - **S19:** o `HijackDamageHandling` do veículo recebe o dano da aeronave (tiro, explosão, colisão, rotor), com que tipo e valor; descartar o contexto deixa os ocupantes imunes?
> - **S20:** a escala de força do rotor tira sustentação; o rotor mantém rotação sem motor; a trava de partida segura; o atuador de física segue a velocidade sem motor;
> - **S21:** a facção inimiga tem lançador antiaéreo portátil ou função antiaérea (Q2)?
> - **S22:** a IA usa o lançador contra helicóptero; o disparo entrega o projétil; dá para apagar ou desviar o projétil em voo?
> - **S23:** existe despistador nativo; que prefabs servem para fumaça de motor, faíscas e explosão sem dano;
> - **S24:** combustível, munição, foguetes, conserto de zonas e helipontos por script;
> - **P15:** qual tecla está livre para o despistador e quais sons de interface tocam;
> - **P16:** quanto custam o gancho de dano e a sonda.
>
> **Requisitos:** CORE-T31 (sonda), AER-05-T0 (S19), AER-06-T0 (S20), AER-08-T0a (S21), AER-08-T0b (S22), AER-08-T0c (S23 e P15), AER-10-T0 (S24). Alimenta a E1 a E6.
> **Decisões:** `D-121`, `D-125` (gancho só registrando), `D-135`; `D-34` (a sonda não cria IA). **Riscos:** `R-85`, `R-86`, `R-87`, `R-89`, `R-90`, `R-92` a `R-97`.
> **Depende de:** nada da Fase 5. O código de voo da Fase 2 (E1–E6) já está no ramo. **Não depende** da Fase 2 aprovada nem da 2.1: a sonda só age com `debugging.airProbe`.
> **Ramo:** `fase-5`.
> **Saída:**
> - a **Tabela de decisão da E0** (§8) preenchida no "Registro de implementação";
> - os padrões de `flight.autorot.method`, `flight.damage.powerMode`, `flight.damage.smoke`, `flight.flares.defeatMode`, `airThreat.lockRangeM` e a tecla de `ARC_AerFlare` decididos;
> - os prefabs (fumaça, faíscas, explosão sem dano, lançador) anotados para o `ARC_Resources.c` da E1, sempre achados pelo `python tools/rdb_lookup.py`;
> - as divergências de assinatura anotadas para o apêndice A §11.
>
> **Nenhuma funcionalidade nova para o jogador.**

---

## Padrões de gosto em uso

Nenhum. A P15 só produz a lista de sons e a tecla livre que a `QT-57` e a `QT-58` usam como padrão.

## 1. Por que esta etapa existe

Os dois juízes só tinham a documentação online (`R-47`). A Fase 5 depende de oito coisas que ninguém viu funcionar nesta versão:

| Pergunta | Prova | Etapa que depende |
|---|---|---|
| O dano da aeronave passa pelo `HijackDamageHandling` do veículo? Tipos e valores por arma? Ocupantes ficam imunes? | S19 | E2 |
| `RotorSetForceScaleState` tira sustentação no manche e no vanilla? O rotor gira sem motor? A trava segura? | S20 | E2, E3 |
| A facção inimiga tem lançador portátil (Q2)? | S21 | E5 |
| A IA atira o lançador num helicóptero? Dá para apagar ou desviar o projétil? | S22 | E5, E6 |
| Há despistador nativo? Prefabs de efeito? | S23 | E2, E6 |
| Combustível, munição, foguetes e zonas por script? Helipontos? | S24 | E4 |
| Tecla livre e sons | P15 | E6 |
| Custo do gancho e da sonda | P16 | E1, E7 |

## 2. Como as provas rodam

**Sem jogo (o agente sozinho).** S21 (parte estática) e P15 (teclas): comandos de `tools/vanilla.py` e `tools/rdb_lookup.py`, com o resultado copiado no registro.

**Pelo `tools/fumaca.sh` (sem o usuário).** S21 (parte em jogo) e P15 (sons):
1. `bash tools/fumaca.sh F5-E0 240` (Everon) e `bash tools/fumaca.sh F5-E0 240 arland`.
2. Ler com `grep -a "\[ARC\]\[PRB\]" "$L/script.log"`.

**Na sessão livre do usuário (preset `F5-E0-voo`).** S19, S20, S22, S23 (parte em jogo), S24 e P16 precisam do jogador numa aeronave. O agente instala o preset e escreve na nota de entrega o que pedir ao usuário, em uma linha: "voe um helicóptero armado por uns 15 min na frente, pouse uma vez num heliponto, e deixe o motor desligado no chão por 10 s no fim". A sonda faz o resto sozinha, com estas proteções:

| Prova | Quando age | Volta garantida |
|---|---|---|
| S19 | Sempre que a aeronave do jogador recebe dano | Só registra. A S19b descarta o dano por 60 s, uma vez, e só depois de 3 min de S19 |
| S20a | Com o jogador no piloto, `HOVER_LOCK` ativo e AGL > 80 m | Escala 0,8 / 0,5 / 0,35 por 5 s cada; volta a 1 ao fim, ao sair do `HOVER_LOCK` ou se AGL < 50 m |
| S20b | Uma vez, com o jogador no piloto e AGL > 300 m | Motor desligado por até 20 s; religado (`ForceStartEngine`) aos 20 s ou se AGL < 150 m, o que vier primeiro |
| S20c | Uma vez, com a aeronave no chão, parada e motor desligado há 10 s | Chance de partida 0 por 15 s; valor antigo restaurado |
| S20d | Só com `flight.autopilotActuator = "PHYSICS"` aprovado na `fase-2/E0` e o atuador de física ativo, AGL > 300 m | Igual à S20b |
| S22 | Com o jogador no ar, a cada 3 min, até 6 tentativas | O lançador dado é apagado do inventário do soldado em 90 s; os projéteis alternam `DELETE` e `DEFLECT` |
| S24 | Uma vez, com a aeronave no chão, parada e motor desligado há 10 s, depois de ter voado | Só enche e conserta a aeronave do jogador |

Antes de cada ação que o jogador sente (S20a, S20b, S20c, S19b, S22), a sonda mostra pelo `ARC_Notify` "Prova técnica: <o quê> (<n> s)" (chave `prb.air_test`). Com `tools/jogar.bat` sem o preset, a sonda **não age** (`debugging.airProbe` vazio).

## 3. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_AirProbe.c` | **Novo.** Classe estática `ARC_AirProbe`, código de depuração (CORE-T31). Só age com `debugging.enabled` **e** `debugging.airProbe` não vazio. Fica até a E7, que a apaga (exceto as sondas por valor `engine_fail` e `damage30`, que a E2 e a E3 aproveitam; registrar). Separada da `ARC_FlightProbe`, que solta a sessão (`Release("probe")`) e é da decisão da `fase-2/E0` (`D-135`) |
| `Config/ARC_Config.c` | `ARC_CfgDebug`: campo novo `string airProbe = "";`. Lista separada por vírgula (`S19,S20,...`, `all`, `engine_fail`, `damage30`). Sem validação além de `Trim` |
| `Flight/ARC_FlightModule.c` | No `DoTick`, logo depois do teste do veículo com `VehicleHelicopterSimulation` e **antes** do teste `ARC_FlightProbe.IsActive()`, só com `debugging.enabled`: `ARC_AirProbe.TickAircraft(vehicle, player, dt)`. No `Shutdown`: `ARC_AirProbe.Reset()` |
| `Core/ARC_Core.c` | No `StaticTick`, depois do tick dos módulos e só com `debugging.enabled`: `ARC_AirProbe.TickCore(dt)` (S21 em jogo, S22, P15 sons). No `EndSkirmish` e no `Destroy`: `ARC_AirProbe.Reset()` |
| `Core/ARC_Hooks.c` | No `modded SCR_VehicleDamageManagerComponent` existente, o método novo `HijackDamageHandling` **só registrando** (AER-05-T0). Corrigir também o comentário da linha 5 (`D-44`; Juiz B, F17) |
| `tools/testes/F5-E0/` | **Novo.** `LEIA.txt`; `config.patch.json` com `{"debugging": {"enabled": true, "autoStart": true, "airProbe": "S21,P15"}, "logging": {"level": "INFO"}}`; `settings.patch.json` com `{"lastSetup": {"centerMode": "PLAYER", "radius": 1500.0, "intensity": 1}}` |
| `tools/testes/F5-E0-voo/` | **Novo.** `LEIA.txt` (o pedido de uma linha da §2 e as proteções); `config.patch.json` com `{"debugging": {"enabled": true, "airProbe": "S19,S20,S22,S23,S24,P16"}, "logging": {"level": "INFO", "aer": "DEBUG"}}`; sem `settings.patch.json` (o usuário escolhe o mapa e o centro) |
| `tools/fumaca.sh` | Nada a mudar se a Fase 4 já pôs o `grep "\[ARC\]\[PRB\]"` no resumo. Senão, acrescentar `grep -a "\[ARC\]\[PRB\]" "$L/script.log" \| cut -c1-240 \| tail -80` |
| `Core/ARC_LocTable.c` | Chave `prb.air_test` (pt_br "Prova técnica: %1 (%2 s)"; en "Technical probe: %1 (%2 s)") |

Nenhuma ação de entrada nova. **Nenhuma IA criada pela sonda** (`D-34`): a S22 dá um lançador a um fuzileiro inimigo que o diretor já criou.

## 4. API usada

**Já no apêndice A ou já compilando no mod:**
- `VehicleHelicopterSimulation`, `RotorSetForceScaleState` (`Flight/ARC_HeliActuator.c:315-318`), `EngineIsOn`, `ForceStartEngine` (`Flight/ARC_FlightModule.c:400-410`), `GetHealthScaled` (`:720-722`);
- `ARC_HeliTelemetry` (AGL, velocidades, `IsStillOnGround`, `Flight/ARC_FlightGuidance.c:634-641`);
- `SCR_MuzzleEffectComponent.GetOnWeaponFired` (apêndice §16; uso no ART);
- `GetTargetsList`, `GetTimeSinceSeen`, `GetLastSeenPosition` (`Support/ARC_FireSupportModule.c:1008-1033`);
- `TrySpawnPrefabToStorage` (`Support/ARC_FireSupportModule.c:458`);
- `BaseMagazineComponent.SetAmmoCount`, `GetMaxAmmoCount` (`Legacy/ARC_VehicleModule.c:256-298`);
- `QueryEntitiesBySphere` (apêndice §1); `SCR_EntityHelper.DeleteEntityAndChildren` (apêndice §5);
- `SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.ACTION_FAILED)` (`Flight/ARC_FlightHud.c:273`);
- `CompartmentAccessComponent.GetOutVehicle(EGetOutType.TELEPORT, ...)` (apêndice §15).

**[doc online, versão a confirmar]** (parecer A, achados 1, 2, 7, 9, 10; §B1, §B6, §C3, §D5–§D11, §F4). Antes de escrever, `python tools/vanilla.py find <Nome>` ou `class <Classe> <filtro>`:

| Classe | Membro | Prova |
|---|---|---|
| `SCR_DamageManagerComponent` | `bool HijackDamageHandling(notnull BaseDamageContext damageContext)` (herdado pelo `SCR_VehicleDamageManagerComponent`) | S19 |
| `BaseDamageContext` | `damageType`, `damageValue`, `struckHitZone`, `instigator`, `damageSource`, `hitPosition`, `impactVelocity`, `colliderID` | S19 |
| `EDamageType` | valores (`python tools/vanilla.py enum EDamageType`) | S19 |
| `SCR_RotorHitZone`, `SCR_EngineHitZone` | a classe (para reconhecer a zona atingida); `UpdateRotorState`; `GetEfficiency` | S19, S24 |
| `SCR_DamageManagerComponent` | `HandlePassengerDamage(EDamageType, float, Instigator)` (público?) | S19b |
| `VehicleHelicopterSimulation` | `RotorGetState`, `RotorGetRPM(int)`, `RotorGetRPMTarget(int)` | S20b |
| `BaseVehicleControllerComponent` | `ForceStopEngine()`, `SetEngineStartupChance(float)`, `GetEngineStartupChance()`, `StartEngine()` (nome a confirmar) | S20b, S20c |
| `ProjectileMoveComponent`, `MissileMoveComponent` | `GetVelocity`, `SetVelocity`, `GetCurrentFlightMode` | S22 |
| `BaseMissileGuidanceComponent` | a classe (reconhecer míssil guiado) | S22 |
| `FuelManagerComponent`, `BaseFuelNode` | `GetFuelNodesList(out array<BaseFuelNode>)`, `GetTotalFuel`, `SetFuel(float)`, `GetMaxFuel()` | S24 |
| `RocketEjectorMuzzleComponent` | `CanReloadNextBarrel()`, `ReloadNextBarrel(IEntity)`, `GetDefaultMagazineOrProjectileName()` | S24 |
| `SCR_DamageManagerComponent` | `HealHitZones(float)`, `FullHeal()` | S24 |
| `HelipadComponent` | a classe (só achar as entidades que a têm) | S24 |
| `SCR_SoundEvent` | `SOUND_RESPAWN_COUNTDOWN`, `SOUND_RESPAWN_COUNTDOWN_END`, `SOUND_ENGINE_START_FAILED`, `ERROR`, `HINT` | P15 |

Se o compilador recusar um nome, ajustar pela assinatura do índice, registrar a divergência e seguir. Se a classe não existir, a prova reprova com o motivo `API_MISSING` e vale o plano B. Para o conserto, o `CLD_RIS.c:1299-1355` (o único conserto que compila nesta versão) é a **referência citada**, não um port: ler antes, citar arquivo e linha, não reabrir os testes de ouro (`D-44`).

## 5. Tarefas

## CORE-T31 — Sonda `ARC_AirProbe`, presets e P16

```
class ARC_AirProbe
{
    static bool s_bHookOn;                       // S19 ou S22 na lista: o gancho chama OnVehicleDamage
    protected static ref set<string> s_aOn;      // provas ligadas (S19, S20, ...)
    protected static ref map<string, bool> s_mDone;
    protected static float s_fAirborneSec, s_fGroundIdleSec, s_fSince22;
    protected static int s_iHookCalls; protected static float s_fHookUs;   // P16

    static void Init();                          // lê debugging.airProbe; log "[ARC][PRB] AirProbe on: <lista>"
    static bool IsOn(string id);
    static void TickAircraft(IEntity vehicle, IEntity player, float dt);   // S19b, S20, S23, S24, P16
    static void TickCore(float dt);                                        // S21, S22, P15
    static bool OnVehicleDamage(SCR_VehicleDamageManagerComponent dmg, BaseDamageContext ctx);
    static void Reset();                         // desfaz o que estiver em curso (escala, trava, lançador, motor)
}
```

- `Init` é chamado na primeira vez que `TickAircraft` ou `TickCore` rodam. `s_bHookOn = IsOn("S19") || IsOn("S22")`.
- `Reset` restaura tudo que a sonda mudou e registra `[ARC][PRB] AirProbe reset restored=<lista>`.
- **P16:** `OnVehicleDamage` mede o próprio tempo com `System.GetTickCount()` (ou o relógio que o `Perf` do `AER` já usa) e soma em `s_iHookCalls`/`s_fHookUs`. `TickAircraft` mede o próprio custo. A cada 60 s: `[ARC][PRB] P16 hookCalls=<n> hookUsAvg=<us> probeMsAvg=<ms>`.

## AER-05-T0 — S19: o gancho de dano da aeronave

**Código do gancho (fica assim só na E0):**

```c
// Core/ARC_Hooks.c, dentro do modded SCR_VehicleDamageManagerComponent existente (Fase 5, D-125)
override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
{
	if (super.HijackDamageHandling(damageContext))
		return true;                                  // o vanilla ja redirecionou ou descartou
	if (ARC_AirProbe.s_bHookOn)                       // E0: so com debugging.airProbe
		return ARC_AirProbe.OnVehicleDamage(this, damageContext);
	return false;
}
```

**`OnVehicleDamage`:**
1. Dono = `dmg.GetOwner()`. Só segue se o dono tiver `VehicleHelicopterSimulation` **e** for a aeronave em que o jogador está (`CompartmentAccessComponent.GetVehicleIn` do jogador). Senão `false`.
2. Registra `[ARC][PRB] S19 ctx type=<EDamageType> value=<v> hz=<classe da struckHitZone> src=<prefab do damageSource ou "-"> inst=<prefab do instigador ou "-"> frame=<n>`. Para uma explosão, vários contextos no mesmo quadro: o resumo do quadro sai uma vez, `S19 hit frame=<n> src=<id> sum=<v> ctx=<k>`.
3. Conta por tipo. A cada 60 s com contextos: `[ARC][PRB] S19 class=<classe do dmg> hijackHit=<n> types=<KINETIC:n,EXPLOSIVE:n,COLLISION:n,...> maxExpl=<v> maxKin=<v> rotorHits=<n>`.
4. **S22 (`ABSORB`):** se `ctx.damageSource` está na lista de projéteis marcados pela S22, devolve `true` e registra `S22 absorb src=<id> value=<v>`.
5. **S19b:** depois de 3 min de S19 e uma única vez, por 60 s, todo contexto que não seja de colisão devolve `true`. Antes, `prb.air_test` ("dano descartado", 60). Durante a janela, a sonda guarda a vida do personagem do jogador (`SCR_CharacterDamageManagerComponent.GetHealthScaled`) a cada contexto explosivo e registra `S19b discarded=<n> healthAfter=<vida vanilla da aeronave> occupantHit=<0|1>` ao fim. `occupantHit=1` se a vida do jogador caiu num quadro com contexto explosivo descartado.
6. Senão `false`.

**Critério:** `hijackHit > 0` com tiro e explosão. `S19 PASS class=<c>` ou `S19 FAIL reason=<NO_CALLS|NO_EXPLOSIVE|API_MISSING>`.
**Plano B (`D-125`):** se não chega nenhum contexto do helicóptero, procurar a subclasse do gerenciador de dano no prefab (`python tools/vanilla.py grep "VehicleDamageManagerComponent" --glob "*Helicopter*" --limit 20` e o log `class=` dos contextos de veículos terrestres). Se houver subclasse que sobrescreve sem `super`, a E1 põe o mesmo repasse nela, e só nela; registrar o nome. **Nenhum outro método.** Sem nenhuma das duas, a AER-05 cai no plano C (ler a vida vanilla) e a destruição só por explosivo pesado vira desvio registrado.

## AER-06-T0 — S20: sem motor

**S20a (escala).** Com o jogador no piloto, `HOVER_LOCK` ativo, AGL > 80 m, sessão sem o atuador de física: `prb.air_test` ("potência reduzida", 15). Aplica `RotorSetForceScaleState(0, s)` com `s` = 0,8, 0,5, 0,35, 5 s cada, e mede a velocidade vertical média dos últimos 2 s e o coletivo que o PID pediu. Registra `S20a scale=<s> vs=<m/s> coll=<0..1> sat=<0|1>`. Volta a 1. Critério: `vs` cai de forma monótona com `s`, e a 0,5 a aeronave ainda paira com o coletivo saturado ou desce devagar (> −2 m/s); a 0,35 ela desce (< −3 m/s). `S20a PASS|FAIL`.
- Com o atuador de física ativo, a S20a não roda (o atuador escreve a escala; log `S20a skip reason=physics`).

**S20b (rotação sem motor).** Uma vez, jogador no piloto, AGL > 300 m: `prb.air_test` ("motor desligado", 20). `ForceStopEngine()`; o manche virtual escreve o coletivo no mínimo. A cada 1 s: `S20b t=<s> rpm0=<RotorGetRPM(0)> target=<RotorGetRPMTarget(0)> vs=<m/s> agl=<m>`. Aos 20 s ou com AGL < 150 m: `ForceStartEngine()`, `S20b end rpmStart=<r> rpmEnd=<r> ratio=<rpmEnd/rpmStart>`. Critério do método `ENGINE_OFF_STICK`: `ratio ≥ 0,8` por 20 s.

**S20c (trava).** Uma vez, aeronave no chão, parada, motor desligado há 10 s: guarda `GetEngineStartupChance()`, aplica `SetEngineStartupChance(0)`, `prb.air_test` ("partida travada", 15). Por 15 s, a cada 0,5 s: se `EngineIsOn()`, registra `S20c engineOn=1 at=<s>`. Tenta também `StartEngine()` (o nome que o índice mostrar) uma vez aos 2 s. Ao fim, restaura e registra `S20c locked=<1|0> restartBlocked=<1|0> chanceApi=<1|0>`. Plano B da trava (sem `SetEngineStartupChance`): `ForceStopEngine` a 2 Hz; a S20c registra `chanceApi=0` e mede se o 2 Hz segura (`held=1`).

**S20d (física sem motor).** Só com o portão do `PHYSICS`: igual à S20b, com o atuador de física recebendo `SetVelocity` de descida 9 m/s e avanço 70 km/h apesar do motor desligado (a sonda chama o `Apply` com a exceção temporária). `S20d vsErr=<m/s> rpmHalfSec=<s>`.

**Tabela de decisão (§8):**
- `S20a PASS` → `flight.autorot.method = "FAKE_POWER"` e `flight.damage.powerMode = "ROTOR_AND_GUIDE"`;
- `S20a FAIL` e `S20b ratio ≥ 0,8` → `"ENGINE_OFF_STICK"`, `powerMode = "GUIDE_ONLY"`;
- os dois reprovados e `S20d` com `vsErr ≤ 1` → `"ENGINE_OFF_PHYSICS"`;
- nada → `"NONE"`; a E3 fica bloqueada (`R-89`).

## AER-08-T0a — S21: a Q2

**Parte estática** (o agente, sem jogo), copiada no registro:
1. `python tools/rdb_lookup.py --regex "(?i)prefabs/weapons/.*(igla|strela|stinger|fim.?92|9k3[28]|manpad|_aa_|sa.?7|sa.?18).*\.et$" --limit 100`;
2. `python tools/vanilla.py enum EEditableEntityLabel ROLE_` (existe rótulo antiaéreo?) e `python tools/vanilla.py enum SCR_EArsenalItemType` (existe tipo de lançador antiaéreo?);
3. `python tools/rdb_lookup.py --regex "(?i)prefabs/(weapons|vehicles)/.*(tripod|dshk|m2|nsv|zu.?23).*\.et$" --limit 60` (montadas).

**Parte em jogo** (preset `F5-E0`): no primeiro `RUNNING`, para cada facção do `ARC_ContentCatalog`:
- conta personagens com rótulo antiaéreo (se o passo 2 achou um) ou com token de nome (`aa`, `manpads`, `igla`, `strela`, `stinger`);
- conta itens de arsenal de lançador cujo prefab casa com o regex do passo 1 (mesmo caminho de leitura de arsenal da S14 da `fase-4/E0`, se já existir; senão, só os prefabs de personagem);
- conta veículos com torre de metralhadora pesada e entradas `WEAPONS_TRIPOD`.

Registra `[ARC][PRB] S21 faction=<f> manpads=<n> roleAA=<n> mountedAA=<n> list=<até 5 prefabs>` e `S21 rdb manpadsPrefabs=<n>`. Não há PASS/FAIL: é dado. A §8 registra a resposta da Q2 por facção.

## AER-08-T0b — S22: a IA, o lançador e o projétil

Na sessão livre (`F5-E0-voo`), com o jogador no ar (AGL > 30 m) numa aeronave, a cada 3 min, até 6 tentativas:
1. **Lançador.** O primeiro prefab de lançador antiaéreo da S21 (de qualquer facção carregada; é prova). Sem nenhum, o lançador antitanque do arsenal da facção inimiga (RPG): registra `guided=0` e mede só o disparo e o projétil.
2. **Atirador.** Um fuzileiro inimigo **que o diretor já criou**, ativo, a 600–1.200 m do jogador, com linha de visão provável (não oculto pelo `ARC_Visibility`). `prb.air_test` ("antiaéreo de prova", 90). Dá o lançador e 2 munições por `TrySpawnPrefabToStorage` no inventário dele. Assina `GetOnWeaponFired` da arma nova.
3. **Registro por 90 s, a 2 Hz:** `S22 t=<s> weapon=<prefab da arma atual> target=<0|1> seen=<s> dist=<m>` (`GetCurrentWeapon`; aeronave do jogador na `GetTargetsList` do soldado; `GetTimeSinceSeen`).
4. **Disparo:** `S22 fired=1 proj=<prefab> class=<classe do move component> guided=<0|1> speed=<m/s> dist=<m>`. `guided=1` se o projétil tem `BaseMissileGuidanceComponent`.
5. **Projétil, alternando entre tentativas:**
   - `DELETE`: a 1,5 s do impacto estimado (distância ÷ velocidade de aproximação, lida a 5 Hz), `SCR_EntityHelper.DeleteEntityAndChildren`. Registra `S22 delete ok=<1|0> err=<texto do erro de script, se houver>`;
   - `DEFLECT`: no mesmo instante, `SetVelocity(direção 60° fora da aeronave × |v|)`. Registra a menor distância à aeronave nos 2 s seguintes: `S22 deflect missM=<m>`;
   - `ABSORB`: sem ação no projétil; ele fica marcado, e o gancho descarta o dano dele (AER-05-T0, passo 4). Só se `DELETE` e `DEFLECT` falharem nas duas primeiras tentativas.
6. Ao fim (90 s ou disparo resolvido): apaga o lançador e as munições do inventário do soldado; desassina. `S22 try=<k> result=<FIRED|NO_FIRE|NO_SHOOTER>`.

**Critério:** `fired=1` em pelo menos 3 de 6 tentativas (`R-93`); `delete ok=1` em todas as tentativas `DELETE` sem erro de script, ou `deflect missM ≥ 30` (`R-94`). `S22 PASS fire=<k>/6 defeat=<DELETE|DEFLECT|ABSORB>` ou `FAIL reason=<NO_FIRE|NO_DEFEAT|NO_LAUNCHER>`.
**Decisão:** `flight.flares.defeatMode` = o primeiro que passou, nesta ordem: `DELETE`, `DEFLECT`, `ABSORB`. `airThreat.lockRangeM` = max(1.500, maior `dist` de disparo + 200). `NO_FIRE` → plano B da E5 (foco no grupo); se o plano B também falhar na E5, plano C (sem disparo; `Warn`).

## AER-08-T0c — S23 e P15: efeitos, tecla e sons

**S23, parte estática:**
1. `python tools/vanilla.py grep "(?i)countermeasure|chaff|decoy" --limit 20`;
2. `python tools/rdb_lookup.py --regex "(?i)(flare|countermeasure|decoy).*\.(et|ptc)$" --limit 40` (faíscas);
3. `python tools/rdb_lookup.py --regex "(?i)particles/.*(smoke|engine|burn).*\.ptc$" --limit 40` (fumaça de motor);
4. `python tools/vanilla.py grep "ParticleEffectEntity" --limit 20` (como criar e prender partícula; achar o exemplo vanilla e citar arquivo e linha);
5. a explosão do próprio míssil (prefab do projétil da S22 → seu efeito de impacto), para o `DELETE`.

**S23, parte em jogo** (`F5-E0-voo`): na primeira aeronave registrada, lista os componentes cujo nome de classe contém `Counter`, `Flare` ou `Decoy` e registra `S23 nativeCM=<0|1> comps=<lista>`. Cria, presa à aeronave por 5 s, a primeira partícula de fumaça achada e registra `S23 engineSmoke=<prefab> attached=<1|0>`.

**P15, teclas (estática):**
1. `python tools/vanilla.py grep "(?i)countermeasure|flare" --glob "*chimeraInputCommon*" --limit 20`: existe ação vanilla de despistador? Em que contexto?
2. Para K, B e Z: `python tools/vanilla.py grep "KC_K\b|KC_B\b|KC_Z\b" --glob "*chimeraInputCommon*" --limit 40` e conferir os contextos de veículo, helicóptero e personagem em veículo;
3. ler o registro da P7 (`fase-3/E0`) e da P13 (`fase-4/E0`): K foi tomada pela `ARC_InfAct` ou pela `ARC_Mark`? (O `ARC_InfContext` fica ativo fora da sessão de piloto, inclusive num assento de passageiro.)
4. Escolha: a ação vanilla, se existir num contexto de helicóptero; senão a primeira livre de K → B → Z. L fica fora (provável luz de veículo). F5, Insert, F6–F9 e as herdadas nunca.

Registro: `P15 vanillaCM=<ação|none> K=<free|vanilla:<ctx>|arc:<ação>> B=<...> Z=<...> chosen=<tecla>`.

**P15, sons** (`F5-E0`, pelo `fumaca.sh`): no primeiro `RUNNING`, toca, com 2 s entre eles, `SOUND_RESPAWN_COUNTDOWN`, `SOUND_RESPAWN_COUNTDOWN_END`, `SOUND_ENGINE_START_FAILED`, `ERROR`, `HINT`, `ACTION_FAILED` por `SCR_UISoundEntity.SoundEvent`. O nome que não compilar sai da lista (registrar). Registra `P15 sound=<nome> ok=1` para cada um que compilou e tocou sem erro. A escolha pelo ouvido é da `QT-57`; o padrão técnico é `SOUND_RESPAWN_COUNTDOWN` para o travamento e `SOUND_RESPAWN_COUNTDOWN_END` para o disparo; sem eles, `ACTION_FAILED` em dois ritmos.

## AER-10-T0 — S24: serviço

Uma vez, com a aeronave do jogador no chão, parada (`IsStillOnGround`), motor desligado há 10 s e depois de pelo menos 3 min de voo: `prb.air_test` ("rearme de prova", 5).
1. **Combustível:** `GetFuelManager()` → `GetFuelNodesList(nodes)`; para cada nó, `SetFuel(GetMaxFuel())`. Registra `S24 fuel=<antes>-><depois> nodes=<n>`.
2. **Munição das armas montadas:** para cada assento com torre (`GetAttachedTurret`) e para o gerenciador de armas do piloto, cada carregador: `SetAmmoCount(GetMaxAmmoCount())`. `S24 ammo=<mags>`.
3. **Foguetes:** cada `RocketEjectorMuzzleComponent`: enquanto `CanReloadNextBarrel()`, cria `GetDefaultMagazineOrProjectileName()` e chama `ReloadNextBarrel(entidade)`, no máximo 40 vezes. `S24 rockets=<recarregados>/<antes vazios>`.
4. **Zonas:** registra a vida de cada zona (`SCR_RotorHitZone`, `SCR_EngineHitZone`, padrão), chama `HealHitZones(1.0)`, registra de novo, depois `FullHeal()`, registra de novo. `S24 repairZones=<1|0> repairRotor=<1|0> rotorState=<RotorGetState(0)> engineOn=<0|1>`.
5. **Helipontos:** no primeiro `RUNNING`, uma consulta `QueryEntitiesBySphere` de 3.000 m em volta do centro da escaramuça, contando entidades com `HelipadComponent`. `S24 helipads=<n> nearest=<m>`.

**Critério:** cada item é decidido sozinho. Item que falhar sai do rearme na E4 com log `Rearm item off: <x>` (`R-97`). `S24 PASS items=<lista>`.

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| Sonda ligada só com o preset | `[ARC][PRB] AirProbe on: <lista>` só nas sessões com `F5-E0` ou `F5-E0-voo` | nenhuma nas sessões sem preset |
| S19 | `S19 ctx ...`; `S19 class= hijackHit= types=`; `S19b discarded= healthAfter= occupantHit=`; `S19 PASS|FAIL` | §5 AER-05-T0 |
| S20 | `S20a scale= vs=`; `S20b end ratio=`; `S20c locked= restartBlocked= chanceApi=`; `S20d` se o portão abriu | §5 AER-06-T0 |
| S21 | `S21 faction= manpads= roleAA= mountedAA=` por facção; `S21 rdb` | dado |
| S22 | `S22 fired= proj= guided=`; `delete ok=` / `deflect missM=`; `S22 PASS|FAIL` | §5 AER-08-T0b |
| S23 | `S23 nativeCM=`; `S23 engineSmoke= attached=` | dado |
| P15 | `P15 vanillaCM= K= B= Z= chosen=`; `P15 sound= ok=` | uma tecla escolhida |
| S24 | `S24 fuel= ammo= rockets= repairZones= repairRotor= helipads=`; `S24 PASS items=` | §5 AER-10-T0 |
| P16 | `P16 hookCalls= hookUsAvg= probeMsAvg=` | `hookUsAvg` registrado (sem limite nesta etapa) |
| Volta garantida | `AirProbe reset restored=` ao fim de cada sessão; nenhuma escala ≠ 1 nem trava depois dele | — |
| Teto | `TotalAlive` nunca acima do teto; nenhum `Spawned` ligado à sonda | — |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E0 (provas técnicas)
O que mudou: nada no jogo normal. Com o preset F5-E0-voo instalado, uma sonda observa o helicóptero em que
  você está e faz alguns testes curtos, sempre avisando na tela ("Prova técnica: ...").
Experimente à vontade: voe um helicóptero armado por uns 15 min perto da frente; pouse uma vez num
  heliponto; no fim, deixe o motor desligado no chão por 10 s. Durante a sessão: a potência pode cair por
  15 s (pairando alto), o motor pode desligar por até 20 s (acima de 300 m; ele volta sozinho), e um
  soldado inimigo pode ganhar um lançador e atirar em você.
Padrões em uso: nenhum (esta etapa só mede).
O que o agente vai ler: as linhas [ARC][PRB] S19 a S24, P15 e P16. Resultado na tabela de decisão da E0.
Pergunta, se houver: <só se a descida sem motor ou o míssil ficaram sem caminho>.
```

## 8. Tabela de decisão da E0

*(preencher com o resultado; cada linha reescreve a etapa indicada)*

| Prova | Resultado (PASS/FAIL e números) | Escolha | Etapas reescritas |
|---|---|---|---|
| S19 gancho | | Classe do repasse: `SCR_VehicleDamageManagerComponent` / subclasse `<nome>` / plano C (ler a vanilla) | E1, E2 |
| S19 valores | | `instantKillDamage` (entre o maior golpe de foguete/RPG e o menor de míssil; sem míssil, maior foguete × 1,5); `kineticScale`, `explosiveScale` para "~150 tiros de fuzil ou 2 foguetes → 25%" | E2 |
| S19b ocupantes | | repassar `HandlePassengerDamage` (sim/não) | E2 |
| S20 | | `flight.autorot.method` = `FAKE_POWER` / `ENGINE_OFF_STICK` / `ENGINE_OFF_PHYSICS` / `NONE`; `flight.damage.powerMode` | E2, E3 |
| S20c trava | | `SetEngineStartupChance` / 2 Hz | E2 |
| S21 Q2 | | por facção: `manpads`, `roleAA`; resposta da Q2 | E5 |
| S22 | | disparo (sim/não; plano B/C da E5); `flight.flares.defeatMode`; `airThreat.lockRangeM` | E5, E6 |
| S23 | | despistador nativo (sim/não); prefabs de fumaça, faíscas e explosão; `flight.damage.smoke` = `PARTICLE` / `ENGINE_ZONE` / `OFF` | E2, E6 |
| S24 | | itens do rearme que valem; helipontos por mapa | E4 |
| P15 | | tecla de `ARC_AerFlare`; sons para `soundLock` e `soundLaunch` | E1, E6 |
| P16 | | custo do gancho | E1, E7 |

## Registro de implementação

*(vazio — preencher ao concluir: sessões usadas (data, mapa, duração); tabela de decisão; prefabs usados e de onde vieram; divergências de assinatura)*
