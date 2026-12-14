# E6 — Voo até um ponto do mapa

> **Objetivo:** o jogador põe um marcador no mapa vanilla e segura N. A aeronave vira para o marcador e voa sozinha, na altura e na velocidade de cruzeiro, desviando dos morros. Ao chegar, paira (padrão). Qualquer comando de movimento cancela. Funciona também com o jogador na porta.
> **Requisitos:** AER-14.
> **Depende de:** E1 (árbitro, modo `FLY_TO`, `flight.flyTo.*`), E5 (desvio de terreno). Usa o `ARC_MapMarkers.GetPlayerMarker` da Fase 1.
> **Saída:** linhas `FlyTo start/arrive/cancel` no log; a aeronave chega a menos de `arriveRadiusM` do marcador; a órbita (N curto) continua funcionando igual.

---

## 1. Questões ao usuário que esta etapa usa

| Marcador | Pergunta | Padrão usado até a resposta |
|---|---|---|
| `QT-15a` | O que a aeronave faz ao chegar? | Pairar sobre o ponto (`arrival = "HOVER"`) |
| `QT-19` | Qual tecla liga o voo até ponto? | Segurar N por 0,6 s (`key = "HOLD_N"`) |
| `QT-25` | Altura e velocidade de cruzeiro? | 100 m sobre o terreno, 150 km/h |

## 2. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_FlightGuidance.c` | `StartFlyTo(pos)`, `StopFlyTo()`, `StepFlyTo(...)` e o caso `FLY_TO` no `switch` (AER-14-T2). |
| `Flight/ARC_FlightModule.c` | Leitura da tecla (AER-14-T1), ajustes `.`/`,` no `FLY_TO`, chegada (AER-14-T3), marcador no HUD. |
| `Configs/System/chimeraInputCommon.conf` | `ARC_AerOrbit` perde o `Filter InputFilterClick` (passa a ser lida por valor, como `ARC_AerLock`). Só se `key = "HOLD_N"` for o padrão aceito; veja §5. |
| `Flight/ARC_FlightHud.c` | Marcador do destino com `UpdateMarker` (já existe) e distância. |
| `Core/ARC_LocTable.c` | Chaves da §8. |

## 3. API

Já compilam no mod: `ARC_MapMarkers.GetPlayerMarker(out pos, out label)` (copiado do CLD_RIS; `pos[1] = 0`), `BaseWorld.GetSurfaceY`, `ARC_FlightHud.UpdateMarker`. As funções do guia da Fase 2: `HeadingTo`, `AltHold`, `PosHold`, `SetHoverLock`, `StartOrbit`, `ClearSpecial`. Nenhum nome novo.

## AER-14-T1 — Tecla: N curto e N longo

Hoje `ARC_AerOrbit` (N) tem `InputFilterClick` e é lida com `GetActionTriggered`. Para distinguir curto de longo, ela passa a ser lida por valor, **com a mesma técnica do H** (`HandleLockKey`, `ARC_FlightModule.c:504`):

```
bool down = im.GetActionValue("ARC_AerOrbit") > 0.5;
apertou agora      -> guarda m_fNDownAt, m_bNConsumed = false
segurando >= holdSec e !consumed -> consumed = true; FlyToPressed()
soltou e !consumed -> OrbitPressed()   // o código atual da órbita, sem mudança
```

`OrbitPressed()` é o corpo atual dos dois ramos (piloto e outros assentos) de `HandleKeys`, movido para uma função. **Consequência:** a órbita passa a ligar ao **soltar** o N, não ao apertar. O atraso é o tempo do toque (menos de 0,3 s). Se o usuário notar, `R-42` e `QT-19` (alternativa: tecla própria).

**Alternativa `key = "K"`:** uma ação nova `ARC_AerFlyTo` com `KC_K` e `InputFilterClick`, nos dois contextos de voo; N continua como hoje. Antes de usar, o implementador confere se K está livre na vanilla nos contextos de veículo: `python tools/vanilla.py grep "KC_K" --glob "*chimeraInputCommon*"`. Se estiver ocupada, registra e fica com `HOLD_N`.

**Ligar (`FlyToPressed`):**

1. Se `FLY_TO` já está ativo: cancela (`reason=KEY`) e mostra `aer.flyto.off`.
2. `ARC_MapMarkers.GetPlayerMarker(pos, label)`. Sem marcador: `ARC_Notify` com `aer.flyto.noMarker` e nada mais.
3. Distância horizontal > `flyTo.maxDistM`: `aer.flyto.tooFar`.
4. Aeronave no chão (`IsGrounded`) e jogador fora do assento do piloto: recusa (como a órbita).
5. `m_Guide.StartFlyTo(pos)`; `ARC_Notify` com `aer.flyto.on` (distância em km).

Vale com a assistência `orbitAutopilot` ligada (o voo até ponto é uma forma de piloto automático; não ganha chave própria no F11). Sem ela: `aer.no_autopilot`, como a órbita.

## AER-14-T2 — Guia no `FLY_TO`

Por quadro (o rumo e a distância são aritmética simples):

1. `toTarget = destino − posição` no plano; `dist = |toTarget|`.
2. **Rumo:** `HeadingTo(rumoDe(toTarget), tm, cfg, t)` (a mesma função protegida do guia que a órbita e o piloto automático usam; ela escreve `t.m_fYawRate`).
3. **Velocidade:** `vWant = flyTo.cruiseSpeedKmh / 3,6`. Freio: `vWant = min(vWant, sqrt(2 × 1,5 × max(0, dist − arriveRadiusM)))` (desaceleração de 1,5 m/s²) e só depois de `dist < brakeDistM`. A velocidade alvo aponta para o destino: `t.m_vHorizVel = toTarget.Normalized() × vWant`. Enquanto o erro de rumo passar de 30°, `vWant` cai para 15 m/s (vira primeiro, acelera depois).
4. **Altura:** alvo `solo + flyTo.cruiseAglM`, com o solo do **`StepSlow` de 2 Hz** (uma amostra embaixo e a do desvio de terreno à frente); `t.m_fVSpeed = AltHold(m_FlyToAltPid, alvo, aslAtual, cfg, dt)` (um `ARC_Pid` próprio, como `m_OrbitAltPid`). O desvio de terreno (E5) age por cima como piso.
5. Eixos: `CYCLIC | PEDAL | COLLECTIVE`, como a órbita. Limites: `maxPitchDeg` e `maxRollDeg` da Fase 2.

**Cancelamento** (tabela do árbitro, E1): W/S, A/D, Q/E, Shift/Ctrl, H, N curto, J, e o mouse forte no `STABILIZED`. O mouse no voo pela câmera não cancela: o jogador pode olhar em volta durante a viagem. `.` e `,` mudam a altura de cruzeiro em `cruiseAglStepM` (os mesmos atalhos da altura da órbita, `ARC_AerOrbitUp`/`Down`, lidos quando `m_eSpecial == FLY_TO`). Ao cancelar, o árbitro volta ao estilo base; o jogador continua de onde está, sem tranco (os PIDs não são zerados na troca, como na saída da órbita).

**Log:**

```
[ARC][AER] FlyTo start dist=<m> label=<texto> agl=<m> speed=<km/h> seat=<PILOT|OTHER>
[ARC][AER] FlyTo cancel reason=<CMD|KEY|ASSIST_OFF|SEAT|DESTROYED> dist=<m>
[ARC][AER] FlyTo arrive dist=<m> arrival=<HOVER|ORBIT|LAND> -> <modo efetivo>
```

## AER-14-T3 — Chegada (`QT-15a`)

Quando `dist < arriveRadiusM` e a velocidade horizontal < 5 m/s:

| `arrival` | Faz | Se não puder |
|---|---|---|
| `HOVER` (padrão) | `SetHoverLock` no ponto (assistência `flightLocks`) | Sem `flightLocks`: estilo base com velocidade alvo 0 (o voo pela câmera ou o manual seguram); sem nenhum estilo ligado (piloto na porta, tudo desligado): solta os eixos com o autohover da Fase 2 (`emptyAutohover`). Sempre registrar qual foi |
| `ORBIT` | `StartOrbit` com centro no destino | Sem `orbitAutopilot` não chega aqui (já recusou ao ligar) |
| `LAND` | `StartAutoland` com centro no destino (zona de pouso da Fase 2) | Sem `assistedLanding`: como `HOVER` |

`ARC_Notify` com `aer.flyto.arrived`. A regra `D-51` vale: nenhum modo fica ativo com a assistência dele desligada.

## AER-14-T4 — Tela

- O marcador do destino aparece no mundo com `UpdateMarker` (o mesmo "X" da órbita e do pouso), com a distância em km e o texto do marcador do mapa (cortado em 20 caracteres).
- A linha de estado mostra `aer.mode.flyto` e a distância.
- Se o jogador estiver na porta, o marcador e a distância também aparecem (o HUD de voo já aparece para os outros assentos no piloto automático).

## 4. Escopo

O voo até ponto aceita qualquer marcador no mapa, inclusive fora da área da escaramuça. Sair da área tem as consequências que a escaramuça já tem (o diretor não protege a aeronave fora da área). Se o usuário quiser limitar, `QT-28`; padrão: sem limite (`R-44`).

## 5. Teclas

| Tecla | Contexto | Ação |
|---|---|---|
| N curto | `ARC_FlightContext` e `ARC_FlightAutoContext` | Órbita, como antes (agora ao soltar) |
| N segurado 0,6 s | os dois | Voo até o marcador do mapa (liga e desliga) |
| `.` / `,` | os dois, com `FLY_TO` ativo | Altura de cruzeiro ± 25 m |

A ação `ARC_ZeroRemeasure`, que também usa N em outro contexto, não muda.

## 6. Configuração

Usa `flight.flyTo.*` (E1). Nenhum campo novo.

## 7. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | N curto como piloto | Órbita como antes |
| 3 | N curto na porta, com e sem órbita | Liga a órbita no ponto mirado ou muda o centro, como antes |
| 4 | Marcador a 2 km; segurar N | `FlyTo start`; vira e voa a ~150 km/h, ~100 m sobre o terreno |
| 5 | Sem marcador; segurar N | Aviso "Coloque um marcador no mapa"; nada mais |
| 6 | Durante o voo, `.` e `,` | Altura muda 25 m por toque; aviso com a altura |
| 7 | Durante o voo, W, A ou Shift | `FlyTo cancel reason=CMD`; controle volta sem tranco |
| 8 | Durante o voo, mexer o mouse (voo pela câmera) | Não cancela |
| 9 | Chegada com `arrival = "HOVER"` | `FlyTo arrive`; paira sobre o ponto (± `arriveRadiusM`) |
| 10 | `arrival = "ORBIT"` e `"LAND"` | Orbita o ponto; pousa perto dele |
| 11 | Segurar N na porta, com a aeronave no ar | A aeronave vai sozinha; o jogador atira pela porta |
| 12 | Morro no caminho | Sobe antes (E5); sem colisão |
| 13 | Desligar `orbitAutopilot` no F11 durante o voo | `reason=ASSIST_OFF`; estilo base |
| 14 | `Perf` | Média ≤ 0,3 ms |

## 8. Chaves de localização

| Chave | pt_br | en |
|---|---|---|
| `aer.mode.flyto` | VOO ATÉ PONTO | FLY TO POINT |
| `aer.flyto.on` | Voando até o marcador (%1 km) | Flying to marker (%1 km) |
| `aer.flyto.off` | Voo até ponto cancelado | Fly to point cancelled |
| `aer.flyto.noMarker` | Coloque um marcador no mapa (M) | Place a marker on the map (M) |
| `aer.flyto.tooFar` | Marcador longe demais | Marker too far |
| `aer.flyto.arrived` | Chegou ao marcador | Arrived at marker |
| `aer.flyto.alt` | Cruzeiro a %1 m | Cruise at %1 m |

## 9. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E6 (voo até ponto)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. Abra o mapa (M), coloque um marcador a uns 2 km e feche o mapa.
  2. Em voo, segure N por meio segundo. A aeronave deve ir sozinha até lá.
  3. Durante a viagem, mude a altura com . e , e olhe em volta com o mouse.
  4. Numa outra viagem, aperte W ou A no meio: o controle deve voltar para você.
  5. Faça uma viagem pela porta (U) e atire no caminho.
  6. Diga se o N curto (órbita) ficou lento, e o que prefere que aconteça ao chegar
     (pairar, orbitar o ponto ou pousar).
Resultado esperado: a aeronave chega e paira sobre o marcador.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
