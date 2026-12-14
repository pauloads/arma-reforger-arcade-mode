# E4 — Voo manual estabilizado

> **Objetivo:** um terceiro jeito de voar, para quem quer o controle "de manche" sem a dificuldade da vanilla. O mouse inclina e rola a aeronave, A/D giram (pedal), W/S sobem e descem (coletivo). Sem torque para corrigir. Ao soltar o mouse, a aeronave nivela; com o manche no centro por um instante, freia e paira.
> **Requisitos:** AER-17. Desenho da `D-65` (um atuador, árbitro de intenções).
> **Depende de:** E1 (árbitro, modo `STABILIZED`, `flight.manual.*`, assistência `flightManual`). Resultado da P10 na E0.
> **Saída:** `Arbiter mode ... -> STABILIZED`, `Manual level ...` e `Manual brake ...` no log; o usuário consegue voar 1 km e pairar em até 3 tentativas (critério da especificação).

---

## 1. Como o jogador escolhe o modo

- F11 > "Voo manual estabilizado" (`assists.flightManual`, padrão desligado, `QT-20`).
- Com ele ligado, no assento do piloto, o estilo base é `STABILIZED` mesmo com o voo pela câmera ligado (`D-78`). Para voltar ao voo pela câmera, desliga-se o item no F11.
- Travas (H), órbita (N), piloto automático, pouso (J), voo até ponto (E6) e modo ataque (clique do meio) funcionam por cima, como no voo pela câmera. Ao sair de um especial, volta para `STABILIZED`.
- O modo ataque, com `STABILIZED` ligado, continua sendo o do `D-72` (o nariz segue a mira). Ao desligar o ataque, volta ao manche.

## 2. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_ManualStick.c` | **Novo.** `ARC_ManualStick`: manche virtual (posição `sx`, `sy` entre −1 e 1), retorno ao centro, freio. |
| `Flight/ARC_FlightGuidance.c` | Caso `STABILIZED` no `switch` do `Step` (AER-17-T2). |
| `Flight/ARC_HeliActuator.c` | `ARC_StickActuator` e `ARC_PhysicsActuator` passam a usar `m_bAttitudeHold`/`m_fRollHold` (AER-17-T3). |
| `Flight/ARC_FlightIntent.c` | No `STABILIZED`, o mouse vai para o manche e não para a mira (AER-17-T1). |
| `Flight/ARC_HeliSession.c` | `LockHead` olhando para a frente no `STABILIZED`, exceto com Alt (AER-17-T4). |
| `Flight/ARC_FlightHud.c` | Indicador do manche (AER-17-T4). |
| `Core/ARC_LocTable.c` | Chaves da §7. |

## 3. API

Nenhum nome novo. Usa as ações já existentes `ARC_AerMouseX`/`ARC_AerMouseY` (`Type Motion`), `ARC_AerFwd`/`Back`/`Left`/`Right`/`Up`/`Down`/`StrafeLeft`/`StrafeRight`, a ação vanilla `Freelook` (lida pelo `ARC_FlightIntent`) e as funções de sessão da Fase 2 (`SetMouseTaken`, `LockHead`, `UnlockHead`).

## AER-17-T1 — Manche virtual

**Leitura do mouse.** O mouse está desligado do cíclico desde a Fase 2 (`SetMouseTaken`, `SetMouseControlAircraft(false)`), e as ações `ARC_AerMouseX`/`Y` leem o movimento bruto (P10). No `STABILIZED`, sem Alt apertado:

```
sx = clamp(sx + mouseX * manual.stickGain, -1, 1)
sy = clamp(sy + mouseY * manual.stickGain * (invertY ? -1 : 1), -1, 1)
```

Sem movimento do mouse no quadro, o manche volta ao centro com decaimento exponencial: `s *= exp(-dt / manual.returnSec)`. Com Alt (olhar livre), o manche fica parado onde estava e o mouse move a cabeça.

**Por que um manche que volta.** O mouse não tem posição fixa como um manche de verdade. Somar o movimento e deixar voltar ao centro dá a sensação de "segurar" a inclinação enquanto mexe e de "soltar" quando para. É o que permite "soltar o mouse e a aeronave nivela".

**Atitude pedida:**

```
pitchWant = -sy * manual.maxPitchDeg      // mouse para a frente (sy > 0) = nariz para baixo = acelera
rollWant  =  sx * manual.maxRollDeg
```

**Pedal:** A/D (`m_fLatIn`) e Q/E (`m_fStrafeIn`) somados, limitados a ±1, viram taxa de guinada `yawRate = pedal * manual.pedalRateDegS`. Com rolagem e sem pedal, a curva coordenada já sai do atuador (`turnRoll`), e o guia pede a taxa de guinada que combina com a rolagem: `yawRate = g * tan(roll) / V` (graus/s), só acima de 10 m/s, para o nariz acompanhar a curva sem o jogador usar o pedal.

**Coletivo:** W/S (`m_fFwdIn`) e Shift/Ctrl (`m_fClimbIn`) somados, limitados a ±1, viram velocidade vertical `vs = coletivo * manual.climbMs`. Coletivo neutro **segura a altitude** (a mesma `AltHold` do guia). Observação: no voo pela câmera, W/S mudam a velocidade (Fase 2). No manual, mudam a altura, como na vanilla. A `QT-27` pergunta ao usuário; o padrão segue a especificação (W/S no coletivo).

## AER-17-T2 — Guia no `STABILIZED`

```
case ARC_EFlightMode.STABILIZED:
    t.m_iAxes = CYCLIC | PEDAL | COLLECTIVE;
    if (stick.IsBraking())
    {
        t.m_bAttitudeHold = false;          // malha de velocidade normal
        t.m_vHorizVel = vector.Zero;        // freia até pairar
    }
    else
    {
        t.m_bAttitudeHold = true;
        t.m_fPitchHold = pitchWant;
        t.m_fRollHold = rollWant;
    }
    t.m_fYawRate = yawRate;
    if (coletivo != 0) t.m_fVSpeed = vs;               // Enforce Script não tem ternário
    else t.m_fVSpeed = AltHold(m_AltPid, m_fManualAlt, tm.m_fAsl, cfg, dt);   // m_fManualAlt: ASL ao soltar o coletivo
    t.m_fMaxPitch = manual.maxPitchDeg; t.m_fMaxRoll = manual.maxRollDeg;
```

**Freio (`manual.autoBrake`, padrão ligado, `QT-21`):** se `|sx| < 0,05` e `|sy| < 0,05` por `manual.brakeAfterSec` (0,8 s), o manche entra em freio: a malha de velocidade leva a velocidade horizontal a 0 (pairar). Qualquer movimento do mouse acima de 0,05 sai do freio no mesmo quadro. Com `autoBrake = false`, ao centralizar a aeronave só nivela e continua na velocidade que tinha (sem freio), perdendo velocidade devagar pelo arrasto.

**Piso de cruzeiro:** o `minCruiseAglM` da Fase 2 continua valendo acima de 30 km/h, e o desvio de terreno (E5) também.

**Log** (Info na troca; Debug a 4 Hz no `Tune` já existente, com `mode=STABILIZED sx=.. sy=..`):

```
[ARC][AER] Manual level speed=<km/h>       // manche voltou ao centro
[ARC][AER] Manual brake start speed=<km/h>
[ARC][AER] Manual brake done hoverDrift=<m/s>
```

## AER-17-T3 — Atuador com atitude

**`ARC_StickActuator.Apply`**, no bloco do cíclico:

- `if (t.m_bAttitudeHold)`: `m_fPitchTarget = clamp(t.m_fPitchHold, ±maxPitch)` (o mesmo caminho do `m_bPitchHold` do ataque, com o mesmo truque de `m_SpeedPid.SetIntegral(-tm.m_fPitch)` para não dar tranco ao sair); `m_fRollTarget = clamp(t.m_fRollHold, ±maxRoll)`, sem `m_LatPid` (que é resetado como o `m_SpeedPid`). Pedal e coletivo seguem como hoje.
- `else`: exatamente o código atual.

O `m_bPitchHold` do ataque continua existindo; `m_bAttitudeHold` implica os dois eixos. Não unificar os dois nesta etapa (risco de regressão no ataque).

**`ARC_PhysicsActuator.Apply`** (atuador de reserva, `flight.actuator = "PHYSICS"`): `noseDown = -m_fPitchHold` (como no ataque) e a aceleração lateral vem de `g * tan(m_fRollHold)`. Plano B se o resultado for ruim no teste: o `STABILIZED` exige `STICK`, e com `PHYSICS` o árbitro cai para `MANUAL` com um `Warn` uma vez.

**Malha de rolagem nova (`R-39`).** Hoje a rolagem alvo só vem da malha lateral e da curva coordenada, e nunca passou de 60° com a câmera. No manual, o jogador pede a rolagem direto. O PID de rolagem (`pid.roll`) é o mesmo. Se oscilar, o implementador reduz `manual.maxRollDeg` para 35 e registra; não muda o `pid.roll` (ele vale para os outros modos).

## AER-17-T4 — Câmera e tela

- **Cabeça:** sem Alt, `LockHead(player, heliYaw, -5)` (para a frente, um pouco para baixo), para o jogador ver o horizonte. Com Alt, `UnlockHead` enquanto segurar. `manual.freeLookHold = false` deixa a cabeça sempre livre (a vanilla decide).
- **HUD:** o círculo e a cruz do voo pela câmera somem no `STABILIZED`. Aparece um "o" pequeno, verde, que se move num quadrado de 80 px no centro inferior da tela, na posição `(sx, sy)` do manche. Quando o manche está no freio, o "o" fica cinza e a linha de estado diz `FREIO`. A linha de estado mostra `MANUAL` no lugar do modo.
- **Primeira vez:** ao entrar no `STABILIZED` pela primeira vez na sessão, um `ARC_Notify` com `aer.manual.help`.

## 4. Plano B (P10 reprovada)

Se a E0 não registrou leitura do mouse com ele desligado do cíclico (improvável: o voo pela câmera já depende disso), o manche lê o movimento da câmera em vez do mouse: a câmera fica livre com cabeça presa por `SetLimitAnglesOverride` num cone de ±20°, e o manche é a posição da câmera dentro do cone (`D-65`, plano B). Registrar o desvio.

## 5. Teclas

Nenhuma tecla nova. No `STABILIZED`: mouse = manche; A/D e Q/E = pedal; W/S e Shift/Ctrl = coletivo; Alt = olhar livre (vanilla). As outras (H, N, J, U, Y, `.`, `,`, `ç`, `~`, `]`, clique do meio) mantêm a função da Fase 2.

## 6. Configuração

Usa `flight.manual.*` (E1). Nenhum campo novo.

## 7. Chaves de localização

| Chave | pt_br | en |
|---|---|---|
| `aer.mode.manual` | MANUAL | MANUAL |
| `aer.manual.brake` | FREIO | BRAKE |
| `aer.manual.help` | Voo manual: o mouse inclina, A/D giram, W/S sobem e descem. Solte o mouse para nivelar e pairar. | Manual flight: mouse tilts, A/D yaw, W/S climb and descend. Let go of the mouse to level and hover. |
| `aer.manual.needStick` | O voo manual precisa do atuador STICK. Usando o voo pela câmera. | Manual flight needs the STICK actuator. Using camera flight. |

## 8. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | F11: ligar "Voo manual estabilizado"; entrar como piloto | `Arbiter mode ... -> STABILIZED`; aviso de ajuda uma vez |
| 3 | Decolar com W, mouse para a frente | Nariz abaixa até no máximo 30°; acelera |
| 4 | Mouse para o lado | Rola até no máximo 45°; o nariz acompanha a curva sem pedal |
| 5 | Soltar o mouse | `Manual level`; em ~1 s `Manual brake start`; depois `brake done` com `hoverDrift` ≤ 1 m/s |
| 6 | A/D parado no ar | Gira no lugar, sem derivar |
| 7 | Coletivo neutro em voo | Altitude ±5 m (linha `Tune`) |
| 8 | Alt + mouse | Cabeça livre; manche parado |
| 9 | H, N, J, clique do meio no manual | Funcionam; ao sair, volta ao `STABILIZED` |
| 10 | Desligar o item no F11 em voo | `reason=ASSIST_OFF`; voo pela câmera sem tranco |
| 11 | `flight.actuator = "PHYSICS"` | `Warn` uma vez; usa voo pela câmera |
| 12 | Usuário sem prática: voar 1 km e pairar | Em até 3 tentativas (aceite da especificação) |
| 13 | `Perf` | Média ≤ 0,3 ms |

## 9. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E4 (voo manual estabilizado)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. No F11, ligue "Voo manual estabilizado". Pegue um helicóptero.
  2. Suba com W. Empurre o mouse para a frente para acelerar e para os lados para fazer curvas.
  3. Solte o mouse: a aeronave deve nivelar e, logo depois, frear até parar no ar.
  4. Tente voar até um ponto a 1 km e parar em cima dele.
  5. Diga: o mouse está rápido ou lento demais? Quer o eixo vertical invertido?
     O freio automático ao soltar ajuda ou atrapalha? W/S para subir está bom?
Resultado esperado: o voo é fácil, sem a aeronave girar sozinha.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
