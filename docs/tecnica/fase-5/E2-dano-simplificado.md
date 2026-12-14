# E2 — Dano simplificado da aeronave (AER-05)

> **Objetivo:** a aeronave em que o jogador embarca passa a ter **uma barra de vida só**, visível em qualquer assento. Tiros e explosões tiram barra (sem pane de peça por peça); a 50% e a 25% ela perde potência e solta fumaça; a 0 o motor falha (a descida controlada é da E3). Só um explosivo pesado (míssil) ou uma batida forte destrói de uma vez. Desligar a chave volta tudo ao vanilla sem destruir a aeronave.
> **Requisitos:** AER-05 (critérios de aceite da especificação), PRG-04 (`simplifiedHeliDamage`). Tarefas AER-05-T1 a AER-05-T7.
> **Decisões:** `D-125`, `D-126`, `D-127`, `D-128`, `D-134`, `D-136`, `D-138`. **Riscos:** `R-85`, `R-86`, `R-90`, `R-104`, `R-105`, `R-106`, `R-107`. **Questões:** `QT-53`, `QT-54`.
> **Depende de:** E1; E0 linhas S19 (classe do repasse e valores), S19b (ocupantes), S20a e S20c (potência e trava), S23 (fumaça). **Com a S19 em plano C** (o gancho não recebe o dano), esta etapa vira só leitura: a barra mostra a vida vanilla, faixas e potência continuam, nada é absorvido; registrar.
> **Ramo:** `fase-5`.
> **Saída:**
> ```
> [ARC][AER] Damage hit id=<id> type=<t> src=<s> raw=<v> bar=<b0>-><b1>          (DEBUG)
> [ARC][AER] Damage band NORMAL->DAMAGED id=<id> bar=0.49 power=0.80
> [ARC][AER] Instant kill id=<id> type=EXPLOSIVE sum=<v> threshold=<t>
> [ARC][AER] Engine failed id=<id> reason=BAR_ZERO agl=<m>
> [ARC][AER] Engine lock id=<id> method=STARTUP_CHANCE|FORCE_STOP
> [ARC][AER] Aircraft unusable id=<id> vanillaHealth=0.20
> [ARC][AER] Restored vanilla id=<id> reason=<SETTING|SKIRMISH_END|SCOPE|SHUTDOWN> bar=<b> zone=<z>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-53` | ~150 tiros de fuzil ou 2 foguetes levam de 100% a 25%; RPG só tira barra; míssil antiaéreo destrói | `flight.damage.kineticScale`, `explosiveScale`, `instantKillDamage` |
| `QT-54` | 10 segmentos e %, sob a linha de estado, em qualquer assento; branco, amarelo (< 50%), vermelho (< 25%); som ao entrar em cada faixa e a cada 10 s abaixo de 25% | `flight.damage.hudSegments`, `hudShowPercent`, `hudAllSeats`, `alarmRepeatCriticalSec` |

## Regras que valem nesta etapa

- **§1.4 (`D-134`).** A barra muda de valor **sem piscar e sem som por golpe**. Som só ao entrar numa faixa (e a repetição abaixo de 25%). Nenhum texto por acerto. Nenhum efeito em veículo terrestre: tudo exige `VehicleHelicopterSimulation` e estado no registro.
- **A barra a 0 nunca destrói por si.** Destruição só por explosivo acima de `instantKillDamage`, batida acima de `crashPassThroughMs` ou dano vanilla depois de "inutilizada".
- **O gancho continua sem lógica** (`D-125`); toda a lógica fica no `ARC_AircraftDamage`.
- **Escrita da potência só pelo `ARC_RotorScale`**, fonte `DAMAGE`.
- **Tolerância a toques da AER-04 não muda** (`OnBeforeCollision`, `Flight/ARC_FlightModule.c:897-915`): uma colisão que ela já absorveu não chega à barra.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_AircraftDamage.c` | `StaticHijack` completo; faixas; potência; falha e trava do motor; inutilizada; restauração (AER-05-T1 a T4, T6) |
| `Flight/ARC_AircraftState.c` | Campos de soma por quadro (`m_iSumFrame`, `m_SumSource`, `m_fSum`), `m_fNextCriticalBeep`, `m_bVanillaRestored` |
| `Flight/ARC_FlightModule.c` | Chamadas a 2 Hz no `AircraftPath`; restauração no `Shutdown`, na saída do escopo e na troca da chave; sonda `damage30` e `engine_fail` |
| `UI/ARC_AircraftHud.c` | Barra, cor e percentual (AER-05-T5) |
| `Flight/ARC_AirProbe.c` | Modos por valor `damage30` e `engine_fail` (AER-05-T7) |
| `Core/ARC_Resources.c` | Prefab da fumaça (S23), se achado |
| `Config/ARC_Version.c` (ou onde estiver `ItemPhase`) | `ItemPhase` 7 = `CURRENT_PHASE` (`D-136`) |
| `UI/ARC_SettingsPanel.c` (F11) | O aviso "só na escaramuça" cobre o item 7 quando `flight.scope = "SKIRMISH"` |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F5-dano/` | **Novo** preset (AER-05-T7) |

## 2. Tarefas

## AER-05-T1 — Interceptação e soma do golpe

`ARC_AircraftDamage.StaticHijack(SCR_VehicleDamageManagerComponent dmg, BaseDamageContext ctx)`:

```
1. state = registro.FindById(dmg.GetOwner().GetID()); sem estado -> return false
2. state.m_bUnusable -> return false                                 (dano vanilla)
3. sem VehicleHelicopterSimulation no dono -> return false            (guarda §1.4)
4. tipo = ctx.damageType; valor = ctx.damageValue; fonte = ctx.damageSource
5. soma por quadro e por fonte (R-105):
     se state.m_iSumFrame != frame atual ou state.m_SumSource != fonte: zera a soma
     state.m_fSum += valor
6. passagem ao vanilla (destrói de uma vez):
     a. tipo explosivo e instantKillDamage > 0 e state.m_fSum >= instantKillDamage
     b. tipo colisão e velocidade da aeronave no quadro >= crashPassThroughMs
   -> ctx.struckHitZone = zona padrão; ctx.damageValue = vida máxima da zona padrão x 2
      (o instigador fica como veio); log "Instant kill"; return false
   plano B (se a S19 mostrar que mudar o contexto não pega): dmg.GetDefaultHitZone().SetHealthScaled(0); return true
7. fator: cinético -> kineticScale; explosivo/fragmento/incêndio -> explosiveScale;
          colisão -> collisionScale, ou rotorStrikeScale se ctx.struckHitZone for SCR_RotorHitZone
          outros tipos -> 1 (log DEBUG uma vez por tipo)
8. perda = valor x fator / vida máxima da zona padrão
9. state.m_fBar = Math.Max(0, state.m_fBar - perda); contador hijack++, absorbed += perda
10. ocupantes (só se a S19b mostrou imunidade): dmg.HandlePassengerDamage(tipo, valor, ctx.instigator)
11. return true                                                     (o vanilla não aplica nada)
```

- **Quais tipos são "explosivo" e "cinético"**: pelos valores de `EDamageType` lidos na E0 (`python tools/vanilla.py enum EDamageType`), copiados para o registro. Nada de número mágico.
- `instantKillDamage = 0` (não medido) desliga o item 6a: nada destrói de uma vez por explosivo. Registrar `Warn` uma vez: `Damage instantKill not calibrated`.
- O passo 6b usa a velocidade da aeronave (`GetPhysics().GetVelocity().Length()`), não o `impactVelocity` (a S19 diz qual dos dois é confiável; registrar).
- **Custo (`R-102`):** o passo 1 é uma consulta ao `map`; nada de `FindComponent` antes dele. O teste do `s_bActive` já vem do gancho.

**Calibração pela S19 (feita nesta tarefa, antes de escrever os padrões):**
- `kineticScale`: com o dano médio de um tiro de fuzil `d` e a vida máxima `H` da zona padrão, `kineticScale = (0,75 × H) / (150 × d)`.
- `explosiveScale`: com o dano somado de um foguete `f`, `explosiveScale = (0,75 × H) / (2 × f)`.
- `instantKillDamage`: entre o maior golpe somado de foguete ou RPG e o menor de míssil antiaéreo; sem míssil medido, maior foguete × 1,5.
- Os três valores entram no padrão em código (`ARC_CfgFlightDamage`) e no registro, com a conta.

**Critério:** cada golpe gera uma linha DEBUG `Damage hit`; uma rajada longa de fuzil leva a barra de 100% a 25% em torno de 150 tiros; um foguete leva ~37%.

## AER-05-T2 — Faixas e potência (2 Hz)

`ARC_AircraftDamage.UpdateBands(ARC_AircraftState state)`, chamado a 2 Hz pelo `AircraftPath`:

| Barra | Faixa | Fator de potência (`DAMAGE`) |
|---|---|---|
| > `bandDamaged` (0,5) | `NORMAL` | 1 (fonte limpa) |
| ≤ 0,5 e > `bandCritical` (0,25) | `DAMAGED` | `powerDamaged` (0,8) |
| ≤ 0,25 e > 0 | `CRITICAL` | `powerCritical` (0,5) |
| 0 ou motor em falha | `FAILED` | a fonte `DAMAGE` sai; a E3 põe a `AUTOROT` |

- Ao mudar de faixa: `ARC_RotorScale.Set(vehicle, DAMAGE, fator)` (ou `Clear`), log INFO `Damage band <de>-><para> id bar power`, `m_OnAircraftBandChanged(vehicle, faixa)` **depois** de o estado estar gravado.
- Som (pelo `ARC_AlertSound`, prioridade `BAND`): ao entrar em `DAMAGED`, `CRITICAL` ou `FAILED`; abaixo de 25%, repete a cada `alarmRepeatCriticalSec` (0 = não repete). **Subir de faixa** (rearme da E4) não toca.
- O alarme da AER-03 (que já lê `GetHealth01` desde a E1) continua; os dois pedem o mesmo canal, e o `ARC_AlertSound` toca só um.
- **Com `powerMode = "GUIDE_ONLY"`** (S20a reprovada): o `ARC_RotorScale` não chama `Apply` para a fonte `DAMAGE`; só o teto do guia vale (fora de sessão, sem perda de potência; registrar como desvio aceito).
- **Histerese**: nenhuma (a barra só desce, exceto no rearme).

**Critério:** `Damage band NORMAL->DAMAGED ... power=0.80`, `RotorScale apply ... sources=DAMAGE:0.80`; o usuário nota a aeronave mais pesada (subida mais lenta) no piloto automático e no manual.

## AER-05-T3 — Falha do motor, trava e "inutilizada"

**Barra a 0** (no `UpdateBands`, ou na hora em que a sonda `engine_fail` zera):
1. `state.m_bEngineFailed = true`, `m_iFailReason = BAR_ZERO`; log `Engine failed id reason agl`.
2. Faixa `FAILED` (T2); notificação `aer.engine_failed` (uma vez).
3. **Trava (`D-128`)**: guarda `GetEngineStartupChance()` em `m_fSavedStartupChance`; `SetEngineStartupChance(0)`; log `Engine lock method=STARTUP_CHANCE`. **Plano B** (S20c reprovada): a 2 Hz, se o motor estiver ligado e não houver descida `FAKE_POWER` ativa, `ForceStopEngine()`; log `method=FORCE_STOP` uma vez.
4. **Até a E3 entrar** (ou com `autorotation = false`, ou acima/abaixo dos gatilhos da E3): `ForceStopEngine()` e queda vanilla. A E3 troca este passo pelo gatilho da descida.

**Inutilizada (`D-128`)**: quando a aeronave com motor em falha estiver no chão e parada (< 1 m/s por 1 s), ou quando a E3 terminar a descida:
- `state.m_bUnusable = true`; zona padrão `SetHealthScaled(Math.Max(bar, unusableVanillaHealth))`; motor travado; log `Aircraft unusable`;
- com o `ARC_Core` presente, `ARC_Cleanup.RegisterAbandoned(vehicle)` (teste de `null`);
- **não se conserta** (a E4 recusa); o gancho passa direto (passo 2 do T1), então a aeronave ainda pode ser destruída pelo vanilla.

**Critério:** `Engine failed`, `Engine lock`, e nenhuma linha `KeepEngineRunning` religando o motor depois; com o jogador tentando ligar o motor (tecla vanilla), o motor não pega.

## AER-05-T4 — Fumaça por faixa

Por `flight.damage.smoke` (padrão `AUTO` = o que a S23 aprovou: `PARTICLE`, senão `ENGINE_ZONE`, senão `OFF`):

| Modo | `DAMAGED` | `CRITICAL` e `FAILED` | Ao subir para `NORMAL` ou restaurar |
|---|---|---|---|
| `PARTICLE` | partícula leve presa ao motor (prefab da S23, `ARC_Resources`) | partícula densa | apaga a entidade (`SCR_EntityHelper.DeleteEntityAndChildren`) |
| `ENGINE_ZONE` | espelha a faixa na zona do motor vanilla (`SetHealthScaled` 0,45) para o jogo pôr a fumaça dele | 0,2 | volta ao valor guardado |
| `OFF` | nada | nada | nada |

- `ENGINE_ZONE` mexe na potência vanilla (`R-104`): medir na sessão; se mudar a potência, o `ARC_RotorScale` compensa com um fator na fonte `DAMAGE` (registrar o número) ou o modo cai para `OFF`.
- A partícula fica em `state.m_Smoke`; o registro apaga na limpeza.

**Critério:** `Damage smoke mode=<m> band=<b>` (DEBUG); o usuário vê fumaça a partir de 50%.

## AER-05-T5 — Barra no HUD

`ARC_AircraftHud` (camada 9510, criada na E1):
- `hudSegments` (10) blocos ASCII (`#` cheio, `-` vazio) e, com `hudShowPercent`, o número inteiro: `AERONAVE ######---- 62%` (rótulo `aer.hud_bar`);
- cor: branco acima de `bandDamaged`, amarelo até `bandCritical`, vermelho abaixo; `FAILED` mostra `aer.hud_engine_failed` em vermelho no lugar do percentual;
- em qualquer assento com `hudAllSeats` (senão só no piloto); some ao desembarcar;
- **atualização sem efeito**: o texto muda; nada pisca, nada cresce, nenhum som por golpe (§1.4);
- com `simplifiedHeliDamage = false`: mostra `GetHealth01` (vanilla), sem faixas nem fumaça do mod.

**Critério:** a barra aparece no piloto e no artilheiro; nenhuma linha `Alert` por golpe.

## AER-05-T6 — Volta ao vanilla e §1.4

`ARC_AircraftDamage.RestoreVanilla(state, reason)`, chamado:
- quando `simplifiedHeliDamage` passa a `false` no F11 (`SETTING`);
- no `OnSkirmishEnd` e no `Destroy` do core quando `flight.scope = "SKIRMISH"` (`SKIRMISH_END`);
- ao sair do escopo (`SCOPE`) e no `Shutdown` do `AER` (`SHUTDOWN`), para **todas** as aeronaves do registro (`ForEach`).

Passos (uma vez por aeronave, `m_bVanillaRestored`):
1. zona padrão `SetHealthScaled(bar)`; com motor em falha, `Math.Max(bar, unusableVanillaHealth)` (`R-107`: nunca 0);
2. `ARC_RotorScale.Clear(vehicle, DAMAGE)`;
3. chance de partida restaurada (`m_fSavedStartupChance`, se ≥ 0);
4. fumaça apagada (ou zona do motor restaurada);
5. log `Restored vanilla id reason bar zone`.

**Uma descida em curso (E3) continua até o toque** mesmo com a chave desligada (`R-107`).

Ao religar a chave com a aeronave ainda registrada, a barra recomeça em `GetHealthScaled()` (log `Aircraft re-armed bar=<v>`).

**Conferência §1.4 no registro da etapa:** `grep -rn "aer\.\(hit\|flare_ok\)" ArcadeSkirmish/scripts` vazio; nenhuma chamada ao `ARC_AlertSound` dentro do `StaticHijack`.

## AER-05-T7 — Sondas por valor, preset e F11

- `debugging.airProbe = "damage30"`: uma vez, depois de 60 s com a aeronave do jogador no ar, tira 0,30 da barra pelo mesmo caminho do T1 (tipo `KINETIC`, fonte nula); log `[ARC][PRB] damage30 applied`.
- `debugging.airProbe = "engine_fail"`: uma vez, depois de 45 s acima de 60 m de AGL, barra a 0; log `[ARC][PRB] engine_fail applied agl=<m>`. Até a E3 entrar, gera a queda vanilla: usar só em altura e com o usuário avisado no `LEIA.txt`.
- **Preset `tools/testes/F5-dano/`**: `config.patch.json` com `{"debugging": {"enabled": true, "airProbe": "damage30"}, "logging": {"aer": "DEBUG"}}`; `LEIA.txt`: "voe um helicóptero na frente por 10 min; aos 60 s no ar a barra cai 30%".
- **F11 (`D-136`)**: `ItemPhase` 7 = `ARC_Version.CURRENT_PHASE`; o aviso "só na escaramuça" passa a cobrir o item 7 quando `flight.scope = "SKIRMISH"`.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `BaseDamageContext` (`damageType`, `damageValue`, `struckHitZone`, `instigator`, `damageSource`) | **[doc online, versão a confirmar]**; S19 |
| `EDamageType` | `python tools/vanilla.py enum EDamageType` |
| `GetDefaultHitZone`, `GetMaxHealth`, `SetHealthScaled` | `python tools/vanilla.py class SCR_HitZone --all`; confirmar antes |
| `HandlePassengerDamage(EDamageType, float, Instigator)` | **[doc online]**; S19b; só se pública |
| `SCR_RotorHitZone` | vanilla; S19 |
| `GetEngineStartupChance`, `SetEngineStartupChance`, `ForceStopEngine` | **[doc online, nome a confirmar]**; S20c |
| `SCR_EntityHelper.DeleteEntityAndChildren` | apêndice A |
| `ARC_Cleanup.RegisterAbandoned` | código do core |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `aer.hud_bar` | AERONAVE | AIRCRAFT |
| `aer.hud_engine_failed` | MOTOR | ENGINE |
| `aer.engine_failed` | Falha de motor | Engine failure |
| `aer.unusable` | Aeronave inutilizada | Aircraft disabled |

## 5. Critério → evidência no log

| Critério (AER-05) | Evidência | Como conferir |
|---|---|---|
| Uma barra só; golpes tiram barra | `Damage hit ... bar=<b0>-><b1>` em sequência; `Summary ... hijack=<n> absorbed=<v>` | `grep "Damage hit"` (DEBUG, preset `F5-dano`) |
| Faixas e potência | `Damage band NORMAL->DAMAGED ... power=0.80`; `RotorScale apply ... DAMAGE:0.80`; `CRITICAL ... 0.50` | `grep "Damage band\|RotorScale"` |
| Barra a 0 = falha de motor, sem destruir | `Engine failed reason=BAR_ZERO`; `Engine lock`; nenhuma destruição sem `Instant kill` | `grep "Engine\|Instant kill\|destroyed"` |
| Destruição imediata só com explosivo pesado ou batida forte | `Instant kill type=EXPLOSIVE sum>=threshold` ou `type=COLLISION speed>=15` | sessão livre; contar |
| Inutilizada | `Aircraft unusable`; nenhuma linha de rearme dela (E4) | `grep "unusable"` |
| Volta ao vanilla sem destruir | `Restored vanilla reason=SETTING bar=<b> zone=<z>` com `zone >= 0.20` | trocar a chave no F11 em voo |
| §1.4 | nenhuma linha `Alert` com `reason=hit`; som só em `Damage band` | `bash tools/log.sh` |
| Custo | `Perf ... avg=` ≤ 0,3 ms; `aircraftMs=` | `bash tools/log.sh` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E2 (dano simplificado da aeronave)
O que mudou: o helicóptero em que você embarca tem uma barra de vida só (canto inferior esquerdo, em qualquer
  assento). Tiros tiram barra; a 50% e a 25% ele fica mais fraco e solta fumaça, com um som de aviso; a 0 o
  motor falha (por enquanto ele cai como no jogo normal; a descida controlada vem na próxima entrega). Só um
  míssil ou uma batida forte destrói de uma vez.
Experimente à vontade: voe na frente e deixe o inimigo atirar; pouse com a barra baixa; desligue "dano
  simplificado" no F11 em voo e veja que nada explode.
Padrões em uso: ~150 tiros de fuzil ou 2 foguetes levam a 25%; RPG só tira barra; míssil destrói (QT-53,
  flight.damage.kineticScale / explosiveScale / instantKillDamage); barra de 10 segmentos com %, som ao
  entrar em cada faixa e a cada 10 s abaixo de 25% (QT-54, flight.damage.hudSegments / alarmRepeatCriticalSec).
O que o agente vai ler: "Damage band", "Engine failed", "Engine lock", "Instant kill", "Restored vanilla",
  "Summary" do AER e o Perf.
```

## Registro de implementação

*(vazio — preencher ao concluir: valores da calibração com a conta; tipos de `EDamageType` usados; modo de fumaça; trava usada; resultado da S19b; conferência §1.4; quadro de evidências marcado)*
