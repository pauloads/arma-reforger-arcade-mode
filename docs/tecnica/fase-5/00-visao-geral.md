# Fase 5 — Aeronaves completas (marco M5, primeira parte)

> **Requisitos:** AER-05 (dano simplificado), AER-06 (descida controlada automática), AER-08 (ameaça antiaérea, alerta de míssil e despistadores) e AER-10 (rearme e reparo rápidos). A AER-09 (missões de apoio aéreo) fica na Fase 5.1 ([`../fase-5-1/00-visao-geral.md`](../fase-5-1/00-visao-geral.md)).
>
> **Resultado jogável:** o jogador voa um UH-1H sobre a frente. Tiros de fuzil tiram pedaços de uma barra "[#######---] 70%" no canto da tela; abaixo de 50%, sai fumaça e a aeronave sobe mais devagar; abaixo de 25%, um alarme toca e ela mal sobe. Um bipe lento: um soldado inimigo com lançador travou. Um bipe rápido e "MÍSSIL!" piscando, com uma seta na borda: o míssil saiu. Ele aperta K a 1 s do impacto e o alarme para. Mais tarde, a barra chega a zero: "DESCIDA SEM MOTOR". A aeronave desce sozinha para um campo à frente, freia perto do chão e toca. A tripulação desce; a aeronave ficou inutilizada. Com outra aeronave, ele pousa num heliponto aliado: em 20 s, combustível, munição, despistadores e barra voltam ao máximo.
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 8 ([`../16-sabatina-8-2026-12-14.md`](../16-sabatina-8-2026-12-14.md)). Decisões `D-121` a `D-136` e `D-138`, riscos `R-85` a `R-98`, `R-101` a `R-107` e questões `QT-53` a `QT-59`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório.**
> **Pré-requisito (`D-121`, quarta exceção ao portão das fases):**
> - O trabalho fica no ramo `fase-5`, criado do `fase-4-1`.
> - A **E0 roda já**. É uma sonda passiva (`ARC_AirProbe`), só com `debugging.airProbe`. A S21 e a parte de teclas da P15 rodam sem jogo; as outras rodam numa sessão livre do usuário com o preset `F5-E0-voo`, como a E0 da Fase 2.1.
> - A **E1 em diante só começa com a `fase-2-1/E1` no código e compilando** (árbitro da `D-76` e `ARC_AerWeapons`). Isso implica a Fase 2 aprovada pelo usuário (`D-74`).
> - A **E3 (descida controlada) também espera a S20 aprovar um método** (`flight.autorot.method`). Sem nenhum, a E3 fica registrada como bloqueada e a falha de motor cai na queda vanilla.
> - O **teste integrado (E7) só corre com a Fase 2.1 aprovada**. O **merge no `master`** segue a cadeia de ramos: só depois do merge da Fase 4.1.

---

## 0. Como esta fase é implementada (processo assíncrono, `D-87`)

Valem as seis regras da [`../fase-4/00-visao-geral.md`](../fase-4/00-visao-geral.md) §0, com uma diferença na regra 3:
- nenhuma decisão de arquitetura na implementação;
- gosto ao usuário, com padrão;
- provas no começo. **Diferença:** a maior parte das provas desta fase precisa de uma aeronave no ar com o jogador a bordo. Elas rodam na sessão livre do usuário, com o preset `F5-E0-voo`, e a sonda só observa ou faz testes curtos com volta garantida (E0 §2). Só a S21 e as teclas da P15 rodam sem jogo, e os sons da P15 rodam pelo `tools/fumaca.sh`;
- aceite pelo log;
- nota de entrega;
- definição de pronto revista.

### 0.1 A sessão de trabalho do implementador

A mesma da Fase 4 (§0.1 de lá), com três diferenças:

1. **Ramo.** No começo da sessão: `git checkout fase-5` e `git merge fase-4-1`. O merge corre só nesse sentido.
2. **Portão.** Para a E1 em diante, confira que o árbitro e o leitor de armas da 2.1 existem e compilam: `grep -rn "class ARC_FlightArbiter\|class ARC_AerWeapons" ArcadeSkirmish/scripts`. Se não existirem, faça só a E0 e pare. Para a E3, confira na tabela de decisão da E0 (§8 da E0) que a S20 aprovou um método.
3. **Commit.** Com os IDs das tarefas (`AER-05-T3: ...`, `AER-T14: ...`).

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| `[ARC][AER] Summary` por minuto (novo nesta fase) e `[ARC][AAA] Summary`, com `costMs` | E1 | Contar faixas, descidas, despistadores, rearmes, travamentos, disparos e custo, sem roteiro |
| `AER` e `AAA` na seção "== Resumo por módulo" do `tools/log.sh` | E1 | Mostrar o último `Summary` de cada um |
| Preset `tools/testes/F5-E0` (`debugging.airProbe = "S21,P15"`) | E0 | Provas sem jogo e os sons da P15 pelo `fumaca.sh` |
| Preset `tools/testes/F5-E0-voo` (`debugging.airProbe = "S19,S20,S22,S23,S24,P16"`) | E0 | Provas que precisam do jogador voando, na sessão livre |
| Preset `tools/testes/F5-falha-motor` (`debugging.airProbe = "engine_fail"`) | E3 | Na primeira vez que o jogador passa 45 s acima de 60 m numa aeronave registrada, a barra vai a 0 |
| Preset `tools/testes/F5-dano` (`debugging.airProbe = "damage30"`) | E2 | Tira 30% da barra uma vez, depois de 60 s no ar |
| Preset `tools/testes/F5-antiaereo` (`airThreat.debugNearM = 600`, `airThreat.lockSec = 0.5`) | E5 | Antiaéreos mais perto e mais rápidos, para ver o alerta numa sessão curta |
| Presets `tools/testes/RNF05-sem-aer`, `RNF05-sem-dano`, `RNF05-sem-descida`, `RNF05-sem-aaa` | E1 | RNF-05 |

## 1. O que o jogador vê na Fase 5 (fluxo completo)

1. **Barra da aeronave.** Em qualquer assento de uma aeronave em que ele embarcou: `[#######---] 70%` sob a linha de estado do HUD de voo, branca acima de 50%, amarela entre 50% e 25%, vermelha abaixo. Existe com ou sem as assistências de voo ligadas. A barra muda de valor; não pisca nem toca a cada golpe.
2. **Faixas.**
   - Abaixo de 50%: fumaça na aeronave, potência máxima 80% (sobe mais devagar), um som ao entrar na faixa.
   - Abaixo de 25%: potência 50%, som ao entrar e a cada 10 s.
   - A 0%: falha do motor.
3. **Destruição.** Tiros de fuzil e metralhadora nunca destroem a aeronave de uma vez. Um míssil antiaéreo acertando em cheio, ou uma queda acima de 15 m/s, destroem como no jogo.
4. **Descida controlada.** Com o motor em falha acima de 8 m: "DESCIDA SEM MOTOR". A aeronave desce a ~9 m/s, avança, procura um ponto livre à frente (marcado no HUD) até o jogador mexer na direção (câmera ou A/D), freia a 15 m e toca. Nenhuma tecla cancela. Depois do toque, o motor fica travado (inutilizada), e a tripulação de IA desembarca em 1 s.
5. **Ameaça antiaérea.** Se a facção inimiga da partida tem lançador antiaéreo portátil, alguns soldados inimigos o carregam (1, 2 ou 3 ativos, conforme a intensidade). Se não tem, o log avisa e só as metralhadoras que o jogo já põe atiram.
6. **Alerta de míssil.** Bipe lento: um antiaéreo travou. Bipe rápido, "MÍSSIL!" piscando e uma seta na borda da tela: o míssil saiu. Em qualquer assento.
7. **Despistadores.** Uma tecla (padrão K, conferida pela P15), de qualquer assento. Três cargas, 20 s para cada uma voltar. Apertada até 2 s antes do impacto, engana o míssil em 85% das vezes. Nenhum texto de sucesso: o alarme para.
8. **Rearme.** Pousado e parado num heliponto aliado, no ponto de surgimento aliado ou no ponto das aeronaves da loja (25 m), sem inimigo a 100 m: "REARME 60%". Combustível, munição, foguetes e despistadores em 10 s; barra em 20 s; tudo em paralelo, grátis. Decolar interrompe e guarda o feito. Ícone das áreas no mapa; aviso da área mais perto quando a barra cai abaixo de 50%. A aeronave inutilizada não se conserta.

**Fora da Fase 5** (não implementar):

- missões de apoio aéreo (AER-09, Fase 5.1);
- helicóptero aliado autônomo (AER-11) e voz de rádio (ATM-02), Fase 6: os avisos saem em texto e som de interface;
- qualquer aviso por acerto (§1.4): nada pisca, soa ou aparece a cada golpe, nem "míssil despistado";
- dano simplificado, fumaça, potência ou rearme em veículo terrestre (§1.4);
- tecla de rearme, ou função nova na F9 (`D-132`);
- posição antiaérea montada criada pelo mod, ou lançador de outra facção dado ao inimigo (`QT-56`);
- piloto de IA na aeronave do jogador (`D-113`).

## 2. Princípios técnicos da fase

1. **Lado da aeronave no `AER` global, sem tick próprio (`D-123`).** Classes chamadas pelo `DoTick`: `ARC_AircraftRegistry` e `ARC_AircraftState`, `ARC_AircraftDamage`, `ARC_RotorScale`, `ARC_Autorotation`, `ARC_Countermeasures`, `ARC_RearmService`; UI `ARC_AircraftHud` (camada 9510), `ARC_AirMap` (9410), `ARC_AlertSound`.
2. **Um módulo novo no `ARC_Core`:** `AAA` (`ARC_AirThreatModule` e `ARC_MissileTracker`, pasta `Air/`, tick 0,2 s, registrado depois do `SEQ`, dependência dura do `ESC`). `modules.aaa = false` não gera erro: sem antiaéreo, sem alerta; o despistador solta e nunca engana.
3. **Um ponto de entrada a mais (`D-125`):** `HijackDamageHandling` no `modded SCR_VehicleDamageManagerComponent` que já existe, repasse puro atrás de `ARC_AircraftDamage.s_bActive`. Nenhum outro `modded`.
4. **Escritor único da escala do rotor (`D-127`):** só o `ARC_RotorScale` chama `RotorSetForceScaleState`. O atuador de física deixa de escrever.
5. **Fonte única da vida da aeronave (`D-128`):** `ARC_AircraftDamage.GetHealth01(vehicle)`. O alarme da AER-03 passa a lê-la.
6. **O `AER` não conhece o `AAA`.** Eles falam por eventos: o `AAA` escreve `m_OnMissileWarning`; o `AER` escreve `m_OnFlareFired`. O `AAA` consulta o `AER` por métodos estáticos de leitura (direção core → global, `01` §5.4).
7. **Eventos com um escritor só (`D-133`):** `m_OnAircraftBandChanged`, `m_OnAutorotationEnded`, `m_OnFlareFired` (`AER`) e `m_OnMissileWarning` (`AAA`). Mais a leitura `ARC_FlightModule.GetFlightSeconds()`.
8. **Teto (`D-34`, `D-130`):** nenhuma IA nova. O antiaéreo é uma função numa vaga de esquadrão normal, por cota pedida ao diretor.
9. **Alcance (`D-124`):** dano simplificado e descida seguem o `flight.scope`; ameaça, alerta, despistadores e rearme só na escaramuça.
10. **§1.4 (`D-134`):** barra sem efeito por golpe; som só na troca de faixa; nenhum texto de engano. Guarda `VehicleHelicopterSimulation` no gancho, na fumaça, na potência e no rearme.
11. **Desempenho (`D-47`):** por quadro, só a malha da descida, a leitura da tecla do despistador e o desenho do HUD. Faixas, potência, trava e rearme a 2 Hz; travamento, mísseis e seta a 5 Hz. Nenhum `TraceMove` novo. O `Perf` do `AER` passa a contar também o caminho da aeronave sem sessão.
12. **Mensagens pelo `ARC_Notify`, textos pelo `ARC_Loc`, logs pelo `ARC_Log`** (`[ARC][AER]`, `[ARC][AAA]`, `[ARC][ESC]`, `[ARC][CORE]`; na E0, `[ARC][PRB]`).
13. **Enforce:** sem ternário, sem sobrecarga, `ref` nos membros donos, `override` nas sobrescritas, `super` em todo método `modded`, `CallLater` removido no `Shutdown` (`00` §7.1).

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando, desligável e jogável.

| Etapa | Arquivo | Conteúdo | Tarefas | Portão |
|---|---|---|---|---|
| E0 | [`E0-provas-tecnicas.md`](E0-provas-tecnicas.md) | `ARC_AirProbe`; gancho só registrando; S19 (dano), S20 (sem motor), S21 (Q2), S22 (míssil), S23 (efeitos), S24 (serviço), P15 (teclas e sons), P16 (custo) | CORE-T31, AER-05-T0, AER-06-T0, AER-08-T0a, AER-08-T0b, AER-08-T0c, AER-10-T0 | Nenhum |
| E1 | [`E1-base.md`](E1-base.md) | Configuração; eventos; registro; `ARC_RotorScale`; caminho da aeronave no `DoTick`; `GetHealth01` no alarme; guarda do `KeepEngineRunning`; HUD e som; `AAA` vazio; `SetRoleQuota`; leitura de armas; `Summary`, presets | CORE-T32 a CORE-T35, AER-T13 a AER-T17 | `fase-2-1/E1` no código |
| E2 | [`E2-dano-simplificado.md`](E2-dano-simplificado.md) | AER-05 | AER-05-T1 a AER-05-T7 | E1; S19, S20a, S23 |
| E3 | [`E3-descida-controlada.md`](E3-descida-controlada.md) | AER-06 | AER-06-T1 a AER-06-T7 | E2; S20 com um método aprovado |
| E4 | [`E4-rearme-e-reparo.md`](E4-rearme-e-reparo.md) | AER-10 e `ARC_AirMap` | AER-10-T1 a AER-10-T6 | E2; S24 |
| E5 | [`E5-ameaca-antiaerea.md`](E5-ameaca-antiaerea.md) | AER-08, lado inimigo (`AAA`) | AER-08-T1 a AER-08-T6 | E1; S21, S22 |
| E6 | [`E6-alerta-e-despistadores.md`](E6-alerta-e-despistadores.md) | AER-08, lado da aeronave | AER-08-T7 a AER-08-T11 | E5; S22, S23, P15 |
| E7 | [`E7-teste-integrado.md`](E7-teste-integrado.md) | Sessões longas, quadros, custo, RNF-05, testes de ouro, meta de 80% | F5-E7-T1 a F5-E7-T6 | Fase 2.1 aprovada |

**Por que esta ordem.**
- A base vem antes de tudo porque conserta dois defeitos do código atual (alarme e escala do rotor) que qualquer etapa seguinte pisaria.
- O dano vem antes da descida: a barra a 0 é o gatilho principal da descida.
- O rearme vem antes da ameaça: ele repõe a barra e os despistadores, e a E5 e a E6 ficam testáveis sem morrer a cada sessão.
- A AER-08 fica em duas etapas: a E5 produz o evento (`Lock`, `Launch`) e é verificável sozinha pelo log; a E6 consome. Uma falha da S22 não bloqueia o despistador nem o rearme.

**Dependências moles.**

| Peça | Usada em | Sem ela |
|---|---|---|
| `FRT` (Fase 4 E3) | E4: setor aliado do heliponto | Dono do setor pela grade estática da `D-05` |
| `REQ` (Fase 4 E5, E6) | E4: ponto de surgimento de aeronaves e custo | Só helipontos e o ponto do `TRC`; rearme grátis |
| `ARC_Util.IsActive` (Fase 3 E1) | E5: contar antiaéreos ativos; E3: tripulação viva | `IsAlive`; log DEBUG uma vez |
| Sessão destacada (Fase 4 E2b, `D-114`) | E3: descida sem o jogador a bordo | Nada a fazer |
| `ARC_Cleanup` (core) | E3: aeronave inutilizada | Fora da escaramuça, a aeronave fica onde parou |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (provas) S19–S24, P15, P16 | CORE-T31, AER-05-T0, AER-06-T0, AER-08-T0a/b/c, AER-10-T0 | E0 | `[ARC][PRB] S19 ...`, `S20a ...`, ..., `P16 ...` |
| RNF-05 (`AAA`, chaves do `AER`) | CORE-T34, CORE-T35 | E1, E7 | `Module initialized: AAA`; presets `RNF05-sem-*` |
| Base do `AER` (`D-127`, `D-128`) | AER-T13 a AER-T17 | E1 | `Aircraft registered`; `RotorScale apply`; `Alarm source=` |
| AER-05 | AER-05-T1 a AER-05-T7 | E2 | `Damage band NORMAL->DAMAGED`; `Instant kill`; `Restored vanilla` |
| AER-06 | AER-06-T1 a AER-06-T7 | E3 | `Autorotation start`; `Autorotation end result=OK`; `Summary ... flat=` |
| AER-10 | AER-10-T1 a AER-10-T6 | E4 | `Rearm start zone=`; `Rearm done` |
| AER-08 (inimigo) | AER-08-T1 a AER-08-T6 | E5 | `[ARC][AAA] Content`; `Lock`; `Launch`; `Missile end` |
| AER-08 (aeronave) | AER-08-T7 a AER-08-T11 | E6 | `Flare n=`; `Flare roll`; `Missile warning stage=` |
| §1.4 | AER-05-T6, AER-08-T10 | E2, E6 | nenhuma `Alert reason=hit`; nenhuma chave `aer.flare_ok` |

## 5. Padrões de gosto em uso (questões da fase)

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-53` | Quanto aguenta; RPG destrói? | ~150 tiros de fuzil ou 2 foguetes → 25%; RPG só tira barra; míssil destrói | `flight.damage.kineticScale`, `explosiveScale`, `instantKillDamage` | E2 |
| `QT-54` | Barra e alarme de dano | 10 segmentos e %, sob a linha de estado, qualquer assento; som na entrada da faixa e a cada 10 s abaixo de 25% | `flight.damage.hudSegments = 10`, `hudShowPercent = true`, `hudAllSeats = true`, `alarmRepeatCriticalSec = 10` | E2 |
| `QT-55` | Controle sem motor; ponto automático; som do motor | Direção do modo em uso; procura até você mexer; potência fingida | `flight.autorot.steer = "CURRENT"`, `autoTarget = "UNTIL_INPUT"`, `method = "FAKE_POWER"` | E3 |
| `QT-56` | Sem míssil portátil: lançador de outra facção? posições montadas? | Não e não | `airThreat.crossFactionWeapons = false`, `airThreat.mountedFallback = false` | E5 |
| `QT-57` | Indicador e sons do alerta | Seta e "MÍSSIL!" piscando; bipe lento e rápido | `flight.flares.warnArrow`, `warnText`, `lockBeepSec = 1.0`, `launchBeepSec = 0.25`, `soundLock`, `soundLaunch` | E6 |
| `QT-58` | Despistadores | Tecla da P15 (K), qualquer assento; 1 toque = 1 carga; 3; 20 s; nunca automático | `ARC_AerFlare` no `.conf`; `flight.flares.charges`, `perPress`, `rechargeSec`, `autoFromAutopilot` | E6 |
| `QT-59` | Rearme | Helipontos, surgimento aliado, ponto da loja; 25 m; 10/20 s em paralelo; grátis; ícone e aviso abaixo de 50% | `flight.rearm.*` | E4 |

## 6. Configuração da fase (nomes e padrões que valem, relatório §5)

```
modules:   aaa=true
logging:   aaa=""
flight.damage:  kineticScale=1.0, explosiveScale=1.0, collisionScale=1.0, rotorStrikeScale=3.0,
                instantKillDamage=0, crashPassThroughMs=15, bandDamaged=0.5, bandCritical=0.25,
                powerDamaged=0.8, powerCritical=0.5, powerMode="ROTOR_AND_GUIDE", smoke="AUTO",
                unusableVanillaHealth=0.2, alarmRepeatCriticalSec=10, hudSegments=10, hudShowPercent=true, hudAllSeats=true
flight.autorot: method="FAKE_POWER", minAglM=8, failDetectSec=0.5, descentMs=9, forwardKmh=70, descentScale=0.35,
                glideRatio=3, lzSearchMaxM=600, steer="CURRENT", autoTarget="UNTIL_INPUT",
                flareAglM=15, flareScale=1.0, flareSec=3, touchMaxVsMs=3, touchMaxHsMs=5, touchToleranceMs=8,
                crewExit=true, crewExitDelaySec=1
flight.flares:  enabled=true, charges=3, perPress=1, rechargeSec=20, windowSec=2, activeSec=1, successChance=0.85,
                defeatMode="DELETE", decoyDistM=60, autoFromAutopilot=false, warnArrow=true, warnText=true,
                lockBeepSec=1.0, launchBeepSec=0.25, soundLock="", soundLaunch=""
flight.rearm:   enabled=true, radiusM=25, maxSpeedMs=1, supplySec=10, healthSec=20, parallel=true, cost=0,
                enemyBlockM=100, useHelipads=true, useAlliedSpawn=true, useReqSpawn=true, mapIcons=true,
                notifyBelowHealth=0.5, notifyRangeM=1000
airThreat:      maxActiveLow=1, maxActiveMedium=2, maxActiveHigh=3, lockSec=1.5, lockLostSec=2, lockRangeM=1500,
                maxTracked=2, scanUnknown=false, scanRadiusM=1500, crossFactionWeapons=false, mountedFallback=false,
                debugNearM=0, summarySec=60
debugging:      airProbe=""
```

As faixas estão na E1 (CORE-T32). **`ARC_Assists`: nenhuma chave nova** (`simplifiedHeliDamage` e `autorotation` já existem, `Config/ARC_Settings.c:53-54`).

## 7. Mapa de teclas da fase

| Ação | Contexto | Tecla | Quando |
|---|---|---|---|
| `ARC_AerFlare` (clique) | **`ARC_AircraftContext`** (novo) | A da P15: ação vanilla de despistador, se houver; senão K → B → Z (L, F5, Insert, F6–F9 e as herdadas nunca) | Jogador em qualquer assento de aeronave registrada, na escaramuça, sem painel aberto, com ou sem sessão de voo |

- Rearme: nenhuma tecla (automático). **F9 continua reservada** (`D-132`).
- Descida controlada: nenhuma tecla nova; W/S, Q/E, Shift/Ctrl, H, N, J ficam sem efeito durante ela (log DEBUG).
- A `01` §10 ganha a linha "Qualquer assento de aeronave registrada (escaramuça): tecla do despistador" (relatório §7).

## 8. Critério de saída da Fase 5

1. E0–E7 prontas pela definição de pronto revista. A E3 pronta ou registrada como "sem método aprovado na S20".
2. Critérios de aceite de AER-05, AER-06 (meta de 80% em terreno plano), AER-08 e AER-10 verificados pelo log e sem objeção do usuário. Com a Q2 em 0 lançadores, a parte de míssil da AER-08 fica registrada como "sem atirador" (`R-92`), e o resto vale.
3. Sessões livres de 30 min em Everon e em Arland sem erro de script do mod; `Perf` do `AER` ≤ 0,3 ms por quadro; `costMs` do `AAA` dentro do orçamento da E7.
4. Presets `RNF05-sem-aer`, `RNF05-sem-dano`, `RNF05-sem-descida` e `RNF05-sem-aaa` sem erro.
5. Testes de toque da `fase-2/E4` e testes de ouro da EM repetidos sem regressão.
6. Fase 2.1 aprovada antes da E7; merge no `master` só depois do da Fase 4.1 (`D-121`).
7. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o resultado da E0; respostas às `QT-53` a `QT-59` registradas.
