# E3 — Descida controlada sem motor (AER-06)

> **Objetivo:** quando o motor falha no ar (barra a 0, ou motor vanilla parado com o dano simplificado desligado), a aeronave não cai: o mod assume uma descida controlada, procura um lugar livre à frente, freia perto do chão e pousa de forma dura, porém sobrevivível. Depois do toque a aeronave fica inutilizada e a IA desembarca.
> **Requisitos:** AER-06 (critérios de aceite, meta de 80% de descidas com sucesso em terreno plano), PRG-04 (`autorotation`). Tarefas AER-06-T1 a AER-06-T7.
> **Decisões:** `D-122`, `D-127`, `D-128`, `D-129`, `D-135`, `D-136`, `D-138`. **Riscos:** `R-87`, `R-89`, `R-91`, `R-103`, `R-107`. **Questão:** `QT-55`.
> **Depende de:** E2; **E0 linha S20 com um método aprovado** (`D-121`). Sem método aprovado (`R-89`), a etapa é registrada como **bloqueada**: `flight.autorot.method = "NONE"`, a falha de motor é a queda vanilla da E2, e a E7 segue sem ela.
> **Ramo:** `fase-5`.
> **Saída:**
> ```
> [ARC][AER] Autorotation start id=<id> reason=BAR_ZERO|VANILLA|FUEL agl=<m> method=FAKE_POWER speed=<kmh>
> [ARC][AER] Autorotation target pos=<x,z> dist=<m> slope=<deg> source=AUTO|PLAYER
> [ARC][AER] Autorotation flare agl=<m> vs=<ms> hs=<ms>
> [ARC][AER] Autorotation end result=OK|HARD|DESTROYED vs=<ms> hs=<ms> slope=<deg> flat=<0|1> crew=<vivos>/<total> sec=<s>
> [ARC][AER] Autorotation skipped reason=LOW_AGL|ROTOR_DESTROYED|SETTING_OFF|METHOD_NONE agl=<m>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-55` | Você dirige pelo modo em uso (câmera ou A/D); a aeronave procura um ponto livre à frente até você mexer; o motor continua soando ligado (potência fingida) | `flight.autorot.steer = "CURRENT"`, `autoTarget = "UNTIL_INPUT"`, `method = "FAKE_POWER"` |

## Regras que valem nesta etapa

- **Modo `AUTOROTATE`, linha 0 do árbitro** (`D-122`): nenhum comando cancela; termina no toque ou com a aeronave destruída. W/S, Q/E, Shift/Ctrl, H, N e J ficam sem efeito durante a descida (log DEBUG `Autorotation ignores <ação>`).
- **Escala só pelo `ARC_RotorScale`**, fonte `AUTOROT`. A fonte `DAMAGE` já saiu na faixa `FAILED` (E2).
- **Exceção "sem motor" nos atuadores** só no `AUTOROTATE` e só nos métodos `ENGINE_OFF_*` (`Flight/ARC_HeliActuator.c:154-155` e `:325`). Em qualquer outro modo os atuadores continuam exigindo motor.
- **Nenhuma IA nova; nenhum piloto de IA** (`D-113`, `D-16`).
- **Por quadro**, só a malha da descida; procura do ponto a 2 Hz, sem `TraceMove` novo por quadro (o teste da área de pouso da `fase-2/E4` roda no máximo uma vez a cada 0,5 s).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_Autorotation.c` | Gatilhos, métodos, malha da descida, frenagem, fim (AER-06-T1 a T6) |
| `Flight/ARC_FlightArbiter.c` (Fase 2.1) | A linha 0 `AUTOROTATE` (já no documento da `fase-2-1/E1`) passa a ter efeito |
| `Flight/ARC_FlightModule.c` | Início de sessão pela descida (mesmo sem sessão); `AnyAssist` já estendido na E1; troca do passo 4 da E2-T3 pelo gatilho; `OnBeforeCollision` com `touchToleranceMs` durante a descida |
| `Flight/ARC_HeliActuator.c` | Exceção "sem motor" restrita ao `AUTOROTATE` dos métodos `ENGINE_OFF_*` |
| `Flight/ARC_FlightHud.c` | Estado `aer.mode_autorotate` na linha de estado |
| `Flight/ARC_AirProbe.c` | `engine_fail` passa a acionar a descida |
| `Config/ARC_Version.c` | `ItemPhase` 8 = `CURRENT_PHASE` (`D-136`) |
| `UI/ARC_SettingsPanel.c` (F11) | O aviso "só na escaramuça" cobre o item 8 quando `flight.scope = "SKIRMISH"` |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F5-falha-motor/` | **Novo** preset (AER-06-T7) |

## 2. Tarefas

## AER-06-T1 — Gatilhos

`ARC_Autorotation.CheckTriggers(state, vehicle, dt)`, por quadro no `AircraftPath` (só leituras baratas):

| Situação | Condição | Resultado |
|---|---|---|
| Barra a 0 (E2) | `m_bEngineFailed` com `BAR_ZERO` acabado de marcar e AGL ≥ `minAglM` (8 m) | Inicia, `reason=BAR_ZERO` |
| Dano simplificado desligado | motor vanilla desligado com a aeronave no ar por mais de `failDetectSec` (0,5 s), sem ação do jogador desligando o motor | Inicia, `reason=VANILLA` (combustível 0 → `FUEL`); marca `m_bEngineFailed` |
| Rotor principal destruído | zona do rotor principal (`SCR_RotorHitZone`, índice 0) destruída | **Não inicia**: `skipped reason=ROTOR_DESTROYED`; queda vanilla |
| Abaixo de 8 m | falha com AGL < `minAglM` | **Não inicia a malha**: `skipped reason=LOW_AGL`; `ARC_RotorScale.Set(AUTOROT, flareScale)` até o toque, depois trava e inutilizada (E2-T3) |
| `autorotation = false` | qualquer falha | `skipped reason=SETTING_OFF`; motor falha e trava (E2-T3), queda vanilla |
| `method = "NONE"` | qualquer falha | `skipped reason=METHOD_NONE`; idem |

- "Ação do jogador desligando o motor" = a ação vanilla de ligar/desligar o motor lida no quadro (nome pela `python tools/vanilla.py grep "EngineToggle\|ToggleEngine" --limit 10`); sem ela, o gatilho `VANILLA` vale só acima de 30 m de AGL (registrar).
- A AGL vem da mesma leitura do voo (`fase-2/E1`), sem `TraceMove` novo.

## AER-06-T2 — Modo `AUTOROTATE` e sessão

- `ARC_FlightArbiter`: a linha 0 `AUTOROTATE` é escolhida enquanto `m_Autorot.IsActive()`, acima de qualquer outro modo, e não aparece na tabela de cancelamento (só termina pelo T6).
- **Sem sessão aberta** (assistências desligadas, ou o jogador fora do piloto): a descida abre uma sessão própria (`StartSession("autorot")`), com o mesmo atuador do piloto automático. `AnyAssist(a) || m_Autorot.IsActive()` (E1) mantém a sessão viva.
- **Jogador fora do piloto** (artilheiro, passageiro): o piloto automático vira a descida (`D-129`); a direção fica automática (`autoTarget` como `ALWAYS`).
- **Sessão destacada** (`D-114`, Fase 4 E2b): se o jogador saiu da aeronave durante a descida, ela continua destacada até o toque, se essa peça existir; senão, a descida termina com `result=ABANDONED` e a aeronave cai pelo vanilla (log).
- `KeepEngineRunning` não religa nada durante a descida (guarda da E1).

## AER-06-T3 — Métodos

Por `flight.autorot.method` (a S20 reescreve o padrão):

| Método | Motor | Quem move | Escala do rotor |
|---|---|---|---|
| `FAKE_POWER` (padrão) | fica ligado por baixo (a trava de partida da E2 não desliga um motor ligado; o plano B de 2 Hz **não** age com esta descida ativa) | o atuador da sessão, normal | fonte `AUTOROT` = `descentScale` (0,35) na descida, `flareScale` (1,0) na frenagem |
| `ENGINE_OFF_STICK` | `ForceStopEngine` no início | manche virtual, com a exceção "sem motor" | fonte `AUTOROT` como acima |
| `ENGINE_OFF_PHYSICS` | `ForceStopEngine` no início | atuador de física com a exceção, **só** com `flight.autopilotActuator = "PHYSICS"` aprovado na `fase-2/E0` (senão cai para `ENGINE_OFF_STICK`, log) | fonte `PHYSICS` do atuador e `AUTOROT` |
| `NONE` | trava | ninguém | — |

- No fim (T6), seja qual for o método: `ARC_RotorScale.Clear(AUTOROT)`, `ForceStopEngine()`, trava, inutilizada.
- `R-103`: com `FAKE_POWER`, o som do motor continua normal. É o padrão de gosto da `QT-55`; registrar a reação do usuário.

## AER-06-T4 — Malha da descida e procura do ponto

Alvos por quadro, entregues ao guia da sessão:

- **Vertical**: descer a `descentMs` (9 m/s), limitado pela escala; o guia nunca pede subida.
- **Horizontal**: manter `forwardKmh` (70 km/h) na direção escolhida.
- **Direção (`steer`)**:
  - `CURRENT`: o mesmo modo em uso antes da falha (câmera: segue o rumo da câmera; manual: A/D giram o rumo);
  - `KEYS`: sempre A/D.
- **Ponto (`autoTarget`)**, procura a 2 Hz até o ponto ficar fixo:
  1. raio de alcance = `Math.Min(glideRatio × AGL, lzSearchMaxM)` (3 × AGL, até 600 m);
  2. candidatos num leque de ±45° à frente, a cada 50 m e 15°;
  3. cada candidato passa pelo mesmo teste de área de pouso do pouso assistido (`fase-2/E4`: inclinação, obstáculos, água), um por chamada;
  4. o primeiro aprovado vira o alvo (`Autorotation target ... source=AUTO`); sem nenhum, segue reto e registra `target none`;
  5. `UNTIL_INPUT`: qualquer comando de direção do jogador solta o alvo (`source=PLAYER`) e a direção fica com ele até o fim; `ALWAYS`: ignora o jogador; `NEVER`: não procura.
- Sem sessão de câmera (manual com o jogador no piloto): o alvo vira a direção que a malha segue até o jogador mexer.

## AER-06-T5 — Frenagem e toque

- A `flareAglM` (15 m): escala `flareScale` (1,0) por até `flareSec` (3 s); o guia levanta o nariz para cortar a velocidade horizontal e pede descida mínima. Log `Autorotation flare agl vs hs`.
- Alvos do toque: vertical ≤ `touchMaxVsMs` (3 m/s), horizontal ≤ `touchMaxHsMs` (5 m/s).
- **Tolerância ao toque durante a descida** (`D-126`): `OnBeforeCollision` (`Flight/ARC_FlightModule.c:897-915`) usa `touchToleranceMs` (8 m/s) em vez da tolerância da AER-04 enquanto `m_Autorot.IsActive()`. Acima disso, o vanilla decide (pode destruir).
- O "toque" é o mesmo detector do pouso assistido (`IsStillOnGround` e velocidade).

## AER-06-T6 — Fim, desembarque e evento

Termina quando:
- **tocou** e ficou parado (< 1 m/s) por 1 s → `result=OK` (velocidades dentro dos alvos) ou `HARD` (fora, mas a aeronave sobreviveu);
- **a aeronave foi destruída** → `result=DESTROYED`;
- **abandonada** (T2) → `result=ABANDONED`.

No fim:
1. `ARC_RotorScale.Clear(vehicle, AUTOROT)`; motor parado e travado; sessão da descida fechada (`Release("autorot_end")`).
2. Aeronave inutilizada (E2-T3), exceto `DESTROYED`.
3. **Desembarque**: com `crewExit`, depois de `crewExitDelaySec` (1 s) parada, cada ocupante de IA vivo sai por `GetOutVehicle(TELEPORT)` (molde do vanilla citado no registro, com arquivo e linha). O jogador sai quando quiser.
4. Contagem da tripulação: vivos (`ARC_Util.IsActive` se existir, senão `IsAlive`) e total no início.
5. `m_OnAutorotationEnded(vehicle, success, crewAlive, crewTotal)`, `success = OK ou HARD`.
6. Log `Autorotation end ... slope flat crew sec`; `flat = 1` se a inclinação no ponto de toque for < 8°.
7. `Summary` do `AER`: `autorot=<sucessos>/<tentativas>` e `flat=<sucessos em plano>/<tentativas em plano>` (meta de 80%, `R-91`).

Notificação no fim: `aer.autorot_done` (só com sucesso; nenhum texto de falha além da destruição vanilla).

## AER-06-T7 — Interface, sonda, preset e F11

- **HUD de voo**: a linha de estado mostra `aer.mode_autorotate` ("DESCIDA SEM MOTOR") enquanto ativa; o `ARC_AircraftHud` mostra `aer.hud_engine_failed` (E2).
- **Som**: prioridade `ENGINE` no `ARC_AlertSound`, um toque no início.
- **Notificação no início**: `aer.autorot_start` (uma vez).
- **Sonda `engine_fail`** (E2-T7) agora aciona a descida; é a ferramenta da meta de 80%.
- **Preset `tools/testes/F5-falha-motor/`**: `config.patch.json` com `{"debugging": {"enabled": true, "airProbe": "engine_fail"}, "logging": {"aer": "DEBUG"}}`; `LEIA.txt`: "suba acima de 60 m e voe por 1 min; o motor vai falhar sozinho; deixe a aeronave descer ou guie você; repita quantas vezes quiser (reinicie a escaramuça)".
- **F11 (`D-136`)**: `ItemPhase` 8 = `CURRENT_PHASE`; aviso "só na escaramuça" cobre o item 8 com `flight.scope = "SKIRMISH"`.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `ForceStopEngine`, `SetEngineStartupChance` | **[doc online, nome a confirmar]**; S20b, S20c |
| `RotorSetForceScaleState` (só pelo `ARC_RotorScale`) | `Flight/ARC_HeliActuator.c` |
| `RotorGetState`, `RotorGetRPM` | **[doc online]**; S20b |
| `GetOutVehicle` com `ECompartmentTeleport`/`TELEPORT` | `python tools/vanilla.py grep "GetOutVehicle" --limit 10`; citar o uso vanilla |
| Teste de área de pouso | `fase-2/E4` (código do mod) |
| Combustível (`GetTotalFuel`) | **[doc online]**; S24 |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `aer.mode_autorotate` | DESCIDA SEM MOTOR | ENGINE-OUT DESCENT |
| `aer.autorot_start` | Falha de motor: descida controlada | Engine failure: controlled descent |
| `aer.autorot_done` | Pouso de emergência | Emergency landing |

## 5. Critério → evidência no log

| Critério (AER-06) | Evidência | Como conferir |
|---|---|---|
| Falha no ar inicia a descida | `Autorotation start reason=BAR_ZERO` (ou `VANILLA`) com `agl >= 8` | preset `F5-falha-motor` |
| Casos sem descida | `Autorotation skipped reason=...` com o motivo certo | sessão livre; F11 |
| Ponto e direção | `Autorotation target ... source=AUTO`, depois `PLAYER` se o usuário mexeu | `grep "Autorotation target"` |
| Frenagem e toque | `Autorotation flare`; `end result=OK vs<=3 hs<=5` | `grep "Autorotation"` |
| Meta de 80% em plano | `Summary ... flat=<a>/<b>` com `a/b >= 0,8` (mínimo de 5 tentativas em plano) | `bash tools/log.sh`; somar as sessões |
| Inutilizada e desembarque | `Aircraft unusable`; IA fora da aeronave 1 s depois | sessão livre |
| Motor não religa | nenhum `KeepEngineRunning` nem motor ligado depois do fim | `grep "Engine"` |
| Sem cancelamento | nenhuma troca de modo durante a descida (`Mode` só `AUTOROTATE`) | `grep "Mode "` |
| Custo | `Perf ... avg=` ≤ 0,3 ms durante a descida | `bash tools/log.sh` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E3 (descida controlada sem motor)
O que mudou: quando o motor falha no ar, o helicóptero não despenca. Ele desce controlado, procura um lugar
  livre à frente, freia perto do chão e pousa duro. Depois ele não liga mais, e a tripulação de IA desce.
Experimente à vontade: com o preset F5-falha-motor, suba acima de 60 m e espere a falha; deixe descer sozinho
  ou guie você (câmera ou A/D). Tente sobre floresta, morro e campo aberto.
Padrões em uso: você dirige pelo modo em uso; a aeronave procura o ponto até você mexer; o motor continua
  soando ligado (QT-55, flight.autorot.steer / autoTarget / method).
O que o agente vai ler: "Autorotation start/target/flare/end", "Summary ... autorot= flat=" (meta de 80% em
  terreno plano) e o Perf.
```

## Registro de implementação

*(vazio — preencher ao concluir: método aprovado na S20 e por quê; ação vanilla de motor usada; arquivo e linha do desembarque vanilla copiado; resultados de cada descida (plano ou não); taxa `flat`; reação do usuário à potência fingida; quadro de evidências marcado)*
