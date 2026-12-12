# E2 — Voo pela câmera

> **Objetivo:** no assento do piloto, com `flightCamera` ligado, o helicóptero segue a direção da câmera; W/S definem a velocidade, A/D o deslocamento lateral e Shift/Ctrl a subida e a descida. Pedal, equilíbrio e potência são automáticos, com limites de inclinação, rolagem e altura mínima. Uma retícula mostra a direção desejada e a real.
> **Requisitos:** AER-01.
> **Depende de:** E1. As linhas "decidir na E0" seguem a tabela de decisão da E0.

## Arquivos

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `Flight/ARC_FlightIntent.c` | `ARC_FlightIntent` | Leitura da intenção do jogador (AER-01-T1) |
| `Flight/ARC_FlightGuidance.c` | `ARC_FlightGuidance`, `ARC_EFlightMode` | Alvo por modo de voo (AER-01-T2, T3); as E3–E5 acrescentam modos |
| `Flight/ARC_HeliActuator.c` | (preenche) `ARC_StickActuator` ou `ARC_PhysicsActuator` | AER-01-T4 |
| `Flight/ARC_FlightHud.c` | `ARC_FlightHud` | Retícula e avisos (AER-01-T6) |
| `Flight/ARC_FlightModule.c` | (alteração) | Encadeia intenção → guia → atuador |

---

## AER-01-T1 — Intenção (`ARC_FlightIntent`)

Lida uma vez por quadro no `Tick` do módulo, com `GetGame().GetInputManager()`, depois de ativar o `ARC_FlightContext`. **Só ações próprias, de teclado** (AER-T6): as ações vanilla do cíclico somam o mouse e são as mesmas que o atuador escreve.

| Campo | Cálculo |
|---|---|
| `m_fFwdIn` | `GetActionValue("ARC_AerFwd") - GetActionValue("ARC_AerBack")`, faixa −1..1 |
| `m_fLatIn` | `ARC_AerRight - ARC_AerLeft` |
| `m_fClimbIn` | `ARC_AerUp - ARC_AerDown` |
| `m_bFreeLook` | `charCtrl.IsFreeLookEnabled()` (respeita a opção de segurar ou alternar do jogador) |
| `m_vAimDir` | Direção desejada, vetor unitário no mundo, da **mira virtual** (`D-46`): rumo `m_fAimYaw` e inclinação `m_fAimPitch` do próprio módulo, fixos no mundo, somando a cada quadro `(CharacterAimRight - CharacterAimLeft) × aimSensitivity` e o equivalente vertical (a escala do mouse é aprendida como no `ARC_TurretAim.Learn`, `ARC_TurretAim.c:277`); inclinação limitada a ±60°. Os valores das ações de mira são registrados na E0 (modo C) |

Ao assumir a aeronave, `m_fAimYaw` e `m_fAimPitch` começam no rumo e na inclinação atuais da câmera (`world.GetCurrentCamera`), sem tranco.

**Câmera presa** (escolha do usuário na `QT-06`; vale se a E0 aprovar P7): a cada quadro, no estado `PILOT`, a sessão prende o olhar com `head.SetLimitAnglesOverride(p, p, y, y)` (mínimo igual ao máximo), com `y = m_fAimYaw - rumoDaAeronave` (limitado ao alcance do pescoço, como `CAM_MAX_YAW` em `ARC_TurretAim.c:222-224`) e `p = m_fAimPitch - inclinaçãoDaAeronave`. A câmera continua apontando para o mesmo lugar do mundo enquanto a aeronave gira para ela. É a técnica já provada neste código para a torre (`ARC_TurretAim.c:218-224`). **Plano B** (P7 reprovada): câmera vanilla, que gira com a aeronave, e a direção desejada só na retícula.

**Olhar livre:** ao ligar, guardar `m_vAimDir` em `m_vAimFrozen` e soltar a câmera (`ResetLimitAnglesOverride`), para o jogador olhar em volta como no vanilla. A guia usa `m_vAimFrozen`. Ao desligar, a mira virtual volta a `m_vAimFrozen` e a câmera é presa de novo nela: o rumo não mudou.

**Menus:** com a roda de comandos ou outra página aberta, a intenção fica congelada (AER-T2, passo 7).

## AER-01-T2 — Velocidade desejada (W/S, A/D)

```
se |m_fFwdIn| > 0.1:  m_fSpeedWanted += sinal(m_fFwdIn) * speedRateKmhPerSec / 3.6 * dt
m_fSpeedWanted = clamp(m_fSpeedWanted, 0, maxSpeedKmh / 3.6)
lateral = m_fLatIn * maxLateralMs
```

W apertado acelera e, ao soltar, a velocidade desejada fica. S reduz até 0 (pairar). Não há ré (o requisito pede "desacelera até pairar").

## AER-01-T3 — Guia do modo manual (`ARC_EFlightMode.MANUAL`)

Entrada: intenção, telemetria. Saída: `ARC_HeliTarget`.

1. **Rumo:** `m_fYaw = yaw(m_vAimDir)`. A taxa de curva pedida ao atuador é `clamp(Kψ × erroDeRumo, ±maxYawRateDegS)`; com velocidade acima de 10 m/s, a curva é coordenada: rolagem `φ = atan(V × r / g)`, limitada a `maxRollDeg`.
2. **Velocidade horizontal:** `m_vHorizVel = m_fSpeedWanted × frente(rumoAtual) + lateral × direita(rumoAtual)`. A frente é a da aeronave, não a da câmera: a aeronave vira para a câmera e a velocidade acompanha.
3. **Vertical**, por prioridade:
   1. Shift/Ctrl apertados (`|m_fClimbIn| > 0.1`): `m_fVSpeed = m_fClimbIn × maxClimbMs`, e a altitude segurada é descartada.
   2. Em cruzeiro (velocidade > 10 m/s) e com a câmera inclinada mais de 3° (fora da zona morta): `m_fVSpeed = clamp(V × tan(inclinação) × pathPitchGain, ±maxClimbMs)`.
   3. Senão, **segurar altitude**: ao sair dos casos 1 e 2, guardar `m_fAltHold = asl`; `m_fVSpeed = Palt × (m_fAltHold - asl)`, limitado a `maxClimbMs`.
4. **Altura mínima de cruzeiro:** com velocidade horizontal > 5 m/s e fora do modo de pouso (E4): se `agl < minCruiseAglM`, `m_fVSpeed = max(m_fVSpeed, Pfloor × (minCruiseAglM - agl))`, aviso sonoro (no máximo um a cada 2 s) e texto `aer.low_alt` na retícula. Abaixo de 5 m/s (pairando ou descendo para pousar), não há piso: a E5 cuida.
5. `m_fMaxPitch = maxPitchDeg`, `m_fMaxRoll = maxRollDeg`.
6. `m_iAxes = ALL` (cíclico, pedal e coletivo).

**Eixos (`m_iAxes`).** O alvo diz quais eixos o atuador comanda (`ARC_EHeliAxis`: `CYCLIC = 1`, `PEDAL = 2`, `COLLECTIVE = 4`). Os eixos fora da máscara ficam com o jogador, no voo vanilla. Isso permite que as travas e o pouso funcionem com `flightCamera` desligado (E3, E4): por exemplo, a trava de altitude só comanda o coletivo.

## AER-01-T4 — Atuador

### Manche virtual (`ARC_StickActuator`, se a E0 escolheu)

Escrita no gancho do helicóptero (`D-49`, AER-T3), com `GetGame().GetInputManager().SetActionValue(...)`, a cada quadro, a partir do último alvo calculado no `Tick` e da telemetria do quadro. Se a E0 mostrou que o cíclico é **taxa** (P1c), as malhas de atitude escrevem a variação, não a posição. Malhas em cascata, com os PIDs de `cfg.flight.pid`:

| Malha | Alvo | Medida | Saída |
|---|---|---|---|
| Velocidade frontal | `m_vHorizVel` projetada na frente | `m_fFwdSpeed` | Inclinação desejada (nariz para baixo acelera), limitada a `m_fMaxPitch` |
| Inclinação | Inclinação desejada | `m_fPitch` | Cíclico frente/trás (−1..1) |
| Velocidade lateral | `m_vHorizVel` projetada na direita | `m_fLatSpeed` | Rolagem desejada, somada à rolagem da curva coordenada, limitada a `m_fMaxRoll` |
| Rolagem | Rolagem desejada | `m_fRoll` | Cíclico esquerda/direita |
| Taxa de curva | `m_fYawRate` | `m_fYawRate` medido | Pedal (−1..1); o sinal sai da telemetria (o rotor do Mi-8 gira ao contrário) |
| Velocidade vertical | `m_fVSpeed` | `m_fVSpeed` medido | Coletivo (o termo integral aprende o coletivo de pairar) |

Escrita, só nos eixos de `m_iAxes`: valor positivo vai para a ação "positiva" (`HelicopterCyclicForward`, `HelicopterCyclicRight`, `HelicopterAntiTorqueRight`, `HelicopterCollectiveIncrease`) e zero na oposta; negativo, o contrário, com módulo limitado a 1. A forma exata do coletivo (posição ou taxa) segue a decisão P2 da E0.

### Física direta (`ARC_PhysicsActuator`, se a E0 escolheu)

- Velocidade: `alvo = m_vHorizVel + (0, m_fVSpeed, 0)`; `phys.SetVelocity(v + (alvo - v) × clamp(kLin × dt, 0, 1))`, com `kLin` em `cfg.flight.physics`.
- Atitude: rumo pela taxa pedida; inclinação e rolagem **visuais** (`-kPitchVis × aceleração frontal`, a rolagem da curva), levadas por P à atitude atual com `phys.SetAngularVelocity`, no referencial do mundo (converter das taxas locais com a matriz da aeronave).
- Com o jogador no assento do piloto, `LockPilotControls(true)` enquanto o atuador estiver engatado (se a E0 o escolheu, P1b/P3), para as teclas vanilla não brigarem com a física.
- Variante de sustentação: se a E0 aprovou `RotorSetForceScaleState` (variante d), usá-la como está na decisão.
- Motor: se `!sim.EngineIsOn()`, nada é aplicado (a aeronave cai como no vanilla).

## AER-01-T5 — Liga, desliga e limites

- `flightCamera` desligado no meio do voo: a guia `MANUAL` deixa de existir. Se nenhuma outra assistência estiver ativa naquele momento (trava, órbita, pouso), a sessão é solta (`Session released: assists_off`) e o jogador volta ao voo vanilla no mesmo quadro. Para não despencar, o `OnRelease` liga o autohover se a aeronave estiver no ar (AER-T3).
- Motor desligado ou rotor destruído: a guia não comanda nada (`m_iAxes = 0`), a retícula mostra `aer.no_power`.
- Ao assumir uma aeronave já em voo, `m_fSpeedWanted` começa na velocidade frontal atual e `m_fAltHold` na altitude atual: nenhum tranco.

## AER-01-T6 — Retícula e avisos (`ARC_FlightHud`)

Widgets por código (padrão do `ARC_WorldMarker` e do `ARC_UiKit`), visíveis só no estado `PILOT`:

- **Direção desejada:** um círculo projetado na tela em `posiçãoDaCâmera + m_vAimDir × 1000` (ou `m_vAimFrozen` com olhar livre, com cor diferente). Com a câmera presa, fica no centro da tela; no plano B (câmera vanilla), é o único indicador da direção desejada.
- **Direção real:** uma cruz em `posiçãoDaAeronave + direção da velocidade × 1000` (com velocidade abaixo de 3 m/s, usa a frente da aeronave).
- **Linha de estado** (canto inferior, fonte 18): velocidade desejada e real (km/h), altura sobre o solo (m) e o modo (`aer.mode_manual`; as E3–E5 acrescentam os outros).
- **Aviso de altura baixa:** texto `aer.low_alt` piscando, mais som `SCR_UISoundEntity.SoundEvent(...)` com um evento vanilla escolhido com `tools/vanilla.py grep "SOUND_HUD_"` (padrão de uso: `SCR_CampaignFeedbackComponent.c:193`). Sem um evento adequado, só o texto.

Os widgets são criados ao entrar em `PILOT` e apagados ao sair (nada acumula).

## AER-01-T7 — Ajuste dos ganhos

Com `log.aer = "DEBUG"`, o módulo grava a 4 Hz `[ARC][AER] Tune mode=<m> yawErr=<°> pitch=<°>/<°> roll=<°>/<°> fwd=<m/s>/<m/s> vs=<m/s>/<m/s> agl=<m> out=<c>,<c>,<p>,<col>`. O agente ajusta os ganhos de `cfg.flight.pid` lendo esse log depois de cada teste do usuário, até cumprir os testes 3 e 4. Os ganhos finais viram os padrões no código.

## Chaves de localização (E2)

| Chave | pt_br | en |
|---|---|---|
| `aer.mode_manual` | `Voo pela câmera` | `Camera flight` |
| `aer.low_alt` | `ALTITUDE BAIXA` | `LOW ALTITUDE` |
| `aer.no_power` | `Sem potência` | `No power` |
| `aer.hud_line` | `%1 / %2 km/h · %3 m` | `%1 / %2 km/h · %3 m` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Decolagem | No chão com o motor ligado, segurar Shift: sobe na vertical, sem girar e sem derivar mais de 3 m para os lados até 30 m |
| 2 | Velocidade | W por 3 s: velocidade desejada sobe (linha de estado); soltar: mantém; S até 0: para e paira |
| 3 | Curva (critério 2 de AER-01) | A 150 km/h, girar a câmera 90° de uma vez: curva contínua, perda de altura ≤ 20 m (o agente mede no log `Tune`), rolagem ≤ 35° |
| 4 | Suavidade | 2 min de voo variado: o usuário não percebe oscilação nem trepidação da câmera (nota ≥ 4 de 5) |
| 5 | Altura mínima | Em cruzeiro, apontar a câmera para o chão: a aeronave não desce abaixo de 15 m sobre o terreno, com aviso sonoro |
| 6 | Olhar livre | Segurando Alt, olhar para trás: o rumo não muda; soltar: a aeronave volta a seguir a câmera, com curva suave |
| 7 | Desligar | F11, desligar "Voo pela câmera" em voo: volta ao voo vanilla na hora (mouse no cíclico), a aeronave paira (autohover) e nada fica preso; religar: a assistência volta sem tranco |
| 8 | Câmeras | Testes 3 e 6 em primeira e em terceira pessoa |
| 9 | Mi-8 | Testes 1–3 no Mi-8 (rotor no sentido oposto): sem giro descontrolado |
| 10 | Menu aberto | Em cruzeiro, abrir a roda de comandos (T) e mexer o mouse: a aeronave não vira |
| 11 | RNF-05 | `modules.aer = false`: voo vanilla, sem erro |

## Registro de implementação

**Implementado em 11/12/2026** junto com a E1 (ver o registro da E1, com a tabela de campos do `flight` que recebem as decisões da E0, `D-70`). Compila. Testes pendentes com o usuário (`fase-2/roteiro-gameplay.md`).

### Desvios

1. **A curva coordenada é calculada no atuador, não no guia.** Ela usa `phi = atan(V·r/g)` com a taxa de curva pedida, para o manche e para a física. O `ARC_HeliTarget` não ganhou campo novo.
2. **A escala do mouse da mira virtual começa em 0,1 grau por unidade**, como o `ARC_TurretAim`. Ela é aprendida durante o olhar livre, quando a câmera fica solta, com o mesmo método do `ARC_TurretAim.Learn`. A mira lê o maior valor entre `CharacterAim*` e `Freelook*`. A E0 (modo C) diz qual dos dois o mouse alimenta no piloto.
3. **O som de aviso é `SCR_SoundEvent.ACTION_FAILED`** (`SOUND_HUD_ACTION_CANTPERFORM`), no máximo um a cada 2 s.
4. **O piso de cruzeiro usa um ganho fixo de 1 (m/s por m).** Os documentos citam `Pfloor` sem valor.
5. **Os ganhos padrão dos PIDs são estimativas.** O ajuste fino é pelo log `Tune` (`logging.aer = "DEBUG"`), no primeiro teste (AER-01-T7).
