# E0 — Prova técnica de voo (bloqueante)

> **Objetivo:** responder, dentro do jogo, às perguntas que decidem como o mod controla o helicóptero. O resultado escolhe o atuador do voo pilotado e o do piloto automático, o ponto de escrita do manche, o modo do coletivo, o método de troca de assento e a câmera.
> **Requisitos:** AER-T0 (prova técnica prevista no `03-roteiro-de-fases.md`).
> **Depende de:** Fase 1 compilando. **Não** depende do teste integrado da Fase 1 (`D-50`).
> **Ramo:** feita no ramo `fase-2-e0`, **sem merge** no `master` antes de o protocolo P3 (desempenho) da Fase 1 passar, para que os ganchos por quadro não contaminem a medida (`D-50`).
> **Tudo nesta etapa é código de depuração:** só age com `debugging.enabled = true` e é apagado na E1, exceto o que a decisão aproveitar.

## Por que é bloqueante

A `VehicleHelicopterSimulation` só aceita por script o acelerador (`SetThrottle`), o motor, a escala de força e torque dos rotores (`RotorSetForceScaleState`, `RotorSetTorqueScaleState`) e a leitura da altura sobre o solo (`GetAltitudeAGL`). **Não existe** `SetCyclic`, `SetPedal` nem `SetCollective`, como existe `SetSteering` nos carros (`CLD_RIS_Drive.c:156-157`). Não há piloto automático nativo utilizável: `HelicopterAutopilotHelperComponent` e `BaseAutopilotHelperComponent` estão `[Obsolete]` e vazios, e o `AIHelicopterMovementComponent` exige um agente de IA pilotando, o que esbarra em `D-16` e `D-34`.

Restam dois caminhos, **nenhum provado em uso real** nesta versão:

- **Manche virtual:** escrever os valores das ações vanilla do helicóptero com `SetActionValue`. O único uso vanilla de `SetActionValue` é um componente de exemplo, não usado (`SCR_CharacterControllerComponent_Test.c:9-13`), que escreve uma ação do próprio personagem antes do `super`. O `ARC_Drive` herdado já escreve ações da torre pelo `InputManager` no tick global (`ARC_Drive.c:53-56`).
- **Física direta:** `Physics.SetVelocity` e `SetAngularVelocity`. O vanilla usa `SetVelocity` em helicóptero só como **pulso a cada 2 s** e mantém a sustentação com `RotorSetForceScaleState(0, 2)` com o assento vazio (`SCR_HelicopterCinematicFlyComponent.c:24-32, 57-60`), não a cada quadro.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `Flight/ARC_FlightProbe.c` | `ARC_FlightProbe` (estático): modos da prova, registro em log |
| `Core/ARC_Hooks.c` | (alteração, temporária) `modded class SCR_HelicopterControllerComponent` (`OnPrepareControls()`), `modded class SCR_CharacterControllerComponent` (`OnPrepareControls(owner, am, dt, player)`) e `modded class SCR_VehicleDamageManagerComponent` (`ProcessCollision`). Os três chamam `super` primeiro e só repassam ao `ARC_FlightProbe` com `debugging.enabled` |
| `Core/ARC_Debug.c` | (alteração) tecla `ARC_DebugFlight` (Num8 no contexto de depuração) cicla os modos; o modo atual aparece no `ARC_Notify` |
| `Configs/System/chimeraInputCommon.conf` | (alteração) ação `ARC_DebugFlight` |

O `CLD_RIS` não modda nenhuma dessas classes (conferido na sabatina 3).

## AER-T0 — Telemetria comum

Todo modo grava `[ARC][AER] Probe <modo> f=<quadro> t=<s> ...` a cada 0,25 s (e a cada quadro durante um pulso), com: AGL (`sim.GetAltitudeAGL()`), velocidade no referencial da aeronave (frente, lado, vertical), rumo, inclinação e rolagem (`Math3D.MatrixToAngles` da matriz do mundo), velocidade angular (`phys.GetAngularVelocity()`, no referencial em que vier, registrado como tal), RPM do rotor 0, motor ligado, ocupante do assento do piloto, `GetCollectiveMode()`, `GetAutohoverEnabled()`, `ArePilotControlsLocked()`, FPS do quadro.

**Leitura antes da escrita.** Nos modos de manche, cada ação escrita é lida antes (`GetActionValue`) e o valor lido vai para o log (`read=<v> wrote=<v>`).

## AER-T0 — Modos da prova

Ciclo da tecla: `OFF → A1 → A1H → A2 → A3 → P1 → P2 → S → C → OFF`.

| Modo | O que faz | Pergunta |
|---|---|---|
| **A1** — manche pelo personagem | Jogador no assento do piloto, motor ligado, pairando. No `OnPrepareControls` do **personagem** (só com `player == true` e o personagem no assento do piloto de um helicóptero), depois do `super`, pulsos de 2 s em cada ação, um de cada vez, com 3 s de pausa: `HelicopterCyclicForward = 0.3`, `HelicopterCyclicLeft = 0.3`, `HelicopterAntiTorqueLeft = 0.5`, `HelicopterCollectiveIncrease = 0.5`, `HelicopterCollectiveDecrease = 0.5`; depois `HelicopterCyclicForward` com 0,15 e 0,6. Registra o quadro da escrita e o primeiro quadro com efeito (latência), e a velocidade angular **durante e depois** do pulso (para saber se o cíclico é posição ou taxa: a ação é `AnalogRelative`) | **P1** |
| **A1H** — manche pelo helicóptero | Os mesmos pulsos, escritos no `OnPrepareControls()` do **controlador do helicóptero** (gancho que "é chamado antes de as entradas serem coletadas", `HelicopterControllerComponent.c:34-35`), depois do `super`, com `GetGame().GetInputManager().SetActionValue(...)` | **P1** (ponto de escrita preferido) |
| **A2** — anular o jogador | Escreve `0` nas oito ações do helicóptero a cada quadro, no ponto que funcionou em A1/A1H. O testador aperta W, A, Q e Shift. Registra `read` (o que o jogador apertou) e `wrote` | **P1b** |
| **A3** — modo do coletivo | No `OnPrepareControls()` do helicóptero, **depois** do `super` (que reaplica o modo das configurações do jogador a cada chamada, `SCR_HelicopterControllerComponent.c:72-93`), fixa `SetCollectiveMode` em cada valor (`LocalYOffsetAuto`, `LocalYOffsetManual`, `Sticky`, `Direct`, `LocalY`, `WorldY`), 4 s cada, com coletivo constante em 0,5. Fixar o modo fora desse gancho daria falso negativo (o vanilla desfaz a cada quadro) | **P2** |
| **P1** — física com piloto | Jogador no assento do piloto. No tick global, a cada quadro: `SetVelocity(v + (vAlvo - v) × clamp(4 × dt, 0, 1))` com `vAlvo` = 15 m/s para a frente, vertical 0; `SetAngularVelocity` levando inclinação e rolagem a 0 e o rumo ao inicial (P = 2 rad/s por rad). Quatro variantes de 8 s: (a) autohover desligado; (b) autohover ligado; (c) com `LockPilotControls(true)`; (d) com `RotorSetForceScaleState(0, 2)`. Pedir ao testador para repetir a 30 FPS (limite de FPS do jogo) e sem limite | **P3** |
| **P2** — física sem piloto | Igual a P1 (variantes a, b, d), com o testador **já** na metralhadora da porta, levado pela troca **vanilla** de assento (este modo não depende do modo S) | **P4** |
| **S** — troca de assento | Do assento do piloto, pairando: `access.GetInVehicle(slot.GetOwner(), slot, true, -1, ECloseDoorAfterActions.INVALID, false)` direto para a primeira torre livre (o que `MoveInVehicleOwner` faz, `SCR_CompartmentAccessComponent.c:306`, sem a RPC com novas tentativas de 1 s do `MoveInVehicle`); 5 s depois, de volta ao piloto. Registra o tempo até `access.GetCompartment()` mudar, `IsSwitchingSeatsAnim()`, `controller.CanSwitchSeat()`, a seção dos dois assentos (`GetCompartmentSection()`), e, durante os 5 s fora, motor, rotor, AGL e autohover (uma vez com o autohover ligado, outra desligado). Se falhar, plano B: `GetOutVehicle_NoDoor(transform do assento, false, false)` e `GetInVehicle(...)` no mesmo quadro (registrar que a ocupação chega a 0 por um instante e o veículo entra e sai do `SCR_GarbageSystem`, `VehicleControllerComponent.c:82-89`) | **P5**, **P6** |
| **C** — câmera e mouse | `CharacterControllerComponent.SetMouseControlAircraft(false)`. Registra o rumo e a inclinação da câmera no mundo (`world.GetCurrentCamera(cam)`), o rumo da aeronave, `head.GetLookAngles()`, os valores de `HelicopterCyclic*` e de `CharacterAimLeft/Right/Up/Down` **mexendo só o mouse**. Depois, liga a **câmera presa**: a mesma técnica do `ARC_TurretAim` (`ARC_TurretAim.c:218-224`), `head.SetLimitAnglesOverride(p, p, y, y)` com mínimo igual ao máximo, calculados a cada quadro para manter a câmera num rumo e inclinação fixos do mundo, enquanto o testador gira a aeronave com Q/E, em primeira e em terceira pessoa. Ao sair do modo, restaura o mouse pela configuração do jogador (`m_bMouseControlAircraft`) e chama `ResetLimitAnglesOverride` | **P7** |

**Ganchos de log:** o `OnPrepareControls` do personagem e o do helicóptero registram uma vez por segundo `Probe hook <qual> pilot=<b> dt=<dt> frame=<f>` (provam que rodam, em que ordem e com que frequência). O `ProcessCollision` registra, para helicópteros, `collision.m_fDamageShare` e os demais campos públicos do `SCR_CollisionDamageContainer` (`SCR_CollisionDamageContainer.c:3-12`) e a vida do veículo antes e depois. Também registra os toques leves que **não** chegam ao `ProcessCollision`, comparando com a AGL (o `FilterContact` descarta impulsos abaixo de `MIN_IMPULSE_THRESHOLD`, `SCR_VehicleDamageManagerComponent.c:1332`).

## Perguntas e como cada uma é decidida

| # | Pergunta | Aprovado se | Se reprovar |
|---|---|---|---|
| P1 | O manche virtual move o helicóptero? Onde escrever? | Em A1H (preferido) ou A1, cada pulso muda a atitude ou a altura no sentido certo e de forma proporcional ao valor, com latência ≤ 2 quadros | **Física direta para tudo** (`R-18`) |
| P1b | O valor escrito vence o jogador? | Em A2, as teclas do jogador não têm efeito e `read` mostra o valor delas | Se o vanilla somar: escrever `alvo − lido`. Se nem isso: `LockPilotControls(true)` durante a assistência e o atuador de física |
| P1c | O cíclico é posição ou taxa? | (Informativo) Pela velocidade angular durante e depois do pulso | Se for taxa, a malha de atitude da E2 comanda a taxa (o PID de atitude escreve a variação) |
| P2 | Qual modo do coletivo dá posição direta? | Um modo em que coletivo constante → AGL estável depois de 2 s | Usar o modo em que o valor é taxa e fechar a malha de altura sobre a taxa |
| P3 | Física com piloto é suave? | Velocidade frontal estabiliza em 15 ± 1 m/s em até 4 s, a 30 FPS e sem limite, sem oscilação visível (nota do testador ≥ 4 de 5) em alguma variante | A física fica só para o piloto automático |
| P4 | Física sem piloto segura a aeronave? | Em alguma variante, 20 s com AGL variando menos de 5 m e rotor girando | Ver P6 e o plano C |
| P5 | Troca de assento instantânea? | O assento muda em até 0,5 s, sem animação longa | Plano B (sair e entrar no mesmo quadro). Se também reprovar: animação vanilla, registrada como desvio de AER-03 (`QT-07`) |
| P6 | O que acontece com o assento vazio, sem controle nosso? | (Informativo) Se o autohover segura a aeronave **vazia** e se o motor desliga | Define o `OnRelease` (E1) e o fim da sessão fora do assento do piloto (E5). Se o motor desligar, o piloto automático usa `ForceStartEngine` ou o padrão cinemático (`EngineStart` e `SetThrottle(1)`) |
| P7 | Câmera presa no mundo funciona? | Com a câmera presa, o mouse parado e a aeronave girando, a câmera fica no mesmo rumo do mundo (±2°), em primeira e em terceira pessoa; e, com `SetMouseControlAircraft(false)`, o mouse não aparece em `HelicopterCyclic*` | Plano B: câmera vanilla (gira com a aeronave, `CharacterCamera3rdPersonVehicle.c:296-318`) e a direção desejada só na retícula (`QT-06`) |
| P8 | Helicópteros do jogo base e de mod | A1H (ou A1) e P2 dão o mesmo resultado no **Mi-8** (rotor no sentido oposto) e no UH-60 do AUS; o controlador do UH-60 herda de `SCR_HelicopterControllerComponent` (senão o gancho do helicóptero não pega nele) | Registrar no `R-16` e recusar o modelo com `aer.unsupported` |
| P9 | Tolerância a toques | `ProcessCollision` chamado no toque de 3–7 m/s, e zerar `collision.m_fDamageShare` antes do `super` (teste rápido no próprio modo) anula o dano | A tolerância vem só da descida limitada (E4) |
| P10 | (Anexa, `D-62`, para a AER-17 da Fase 2.1) Uma ação própria `ARC_` lê o eixo do mouse com o mouse desligado do cíclico (`SetMouseControlAircraft(false)`, modo C)? | (Informativo) Log do valor lido por quadro com o mouse em movimento | Plano B do voo manual: câmera presa com laço de atitude (`D-65`) |
| P11 | (Anexa, `D-62`, para a AER-15) Quanto custam 1, 8 e 32 `GetSurfaceY` e um `TraceMove` de 300 m? | (Informativo) Tempo em µs no probe do AER-T0 | Só folga fixa sobre o terreno, sem traçado de obstáculos |
| P12 | (Anexa, `D-62`, para a AER-12) Em cada assento de porta do UH-1H e do Mi-8: tipo de slot, `slot.GetController()`, `GetAttachedTurret()` e câmera ativa | (Informativo) Uma linha de log por assento (modo S) | Alimenta a prova S4 da Fase 2.1 (`R-31`) |

## Decisão (o agente preenche depois da prova)

| Ponto | Opções | Decisão | Por quê |
|---|---|---|---|
| Atuador do voo pilotado (AER-01, AER-02, AER-04) | Manche virtual (preferido) / física direta | | |
| Ponto de escrita do manche | `OnPrepareControls()` do helicóptero (preferido) / do personagem | | |
| Cíclico | Posição / taxa | | |
| Modo do coletivo | Um valor de `CollectiveMode`, fixado no gancho do helicóptero | | |
| Atuador do piloto automático (AER-03, assento vazio) | Física direta, com a variante aprovada (preferido) / plano C1 / plano C2 | | |
| Autohover com a aeronave vazia | Segura / não segura | | |
| Troca de assento | `GetInVehicle` direto / sair e entrar no mesmo quadro / animação vanilla | | |
| Câmera | Presa no mundo (preferido) / vanilla com retícula | | |
| Tolerância a toques | `m_fDamageShare = 0` / só descida limitada | | |
| Helicópteros aceitos | UH-1H, Mi-8, UH-60 (AUS), outros | | |

**Plano C** (só se P4 reprovar), em dois degraus. O agente **não** escolhe sozinho: vai ao usuário (`QT-07`) antes da E5.
- **C1:** o piloto automático só segura o pairar (pelo autohover, se P6 mostrar que ele segura a aeronave vazia). Sem órbita com o jogador fora do assento do piloto.
- **C2:** o jogador fica no assento do piloto e controla a metralhadora da porta à distância. Não há API vista para disparar uma torre sem atirador, então C2 exige uma prova própria antes de ser prometido.
- Proibido: piloto de IA (`D-16`, `D-34`, `D-113`). A `D-113` dá o alcance: nenhum soldado de IA pilota a aeronave do jogador, nem no voo assistido, nem no piloto automático, nem na passagem da troca voluntária (TRC-02); só uma aeronave de apoio (SEQ-02 na Fase 4.1, AER-11 na Fase 6) pode ter tripulação de IA, pelo orçamento do diretor.

Depois da prova, as decisões entram em `02-decisoes-riscos-questoes.md` (completando `D-45` e `D-46`), as assinaturas confirmadas e as divergências no apêndice A, e as linhas "decidir na E0" das etapas E1–E5 são reescritas **depois de a Fase 1 passar no teste integrado** (`D-50`).

## Testes da etapa (pedido ao usuário)

```
PEDIDO DE TESTE — AER-T0 (prova técnica de voo)
Pré-requisitos: ramo fase-2-e0 compilado pelo agente ("RESULTADO: OK"); tools/jogar.bat (passa -arcDebug).
1. Abrir "Arcade Skirmish — Everon" (não precisa iniciar a escaramuça).
2. F6, categoria "Aéreos", comprar o UH-1H transporte. Entrar no assento do piloto, ligar o motor, subir até uns 30 m e ligar o autohover (C).
3. Num8 até "Probe A1". Soltar todas as teclas e esperar ~30 s (pulsos automáticos). Anotar o que a aeronave fez.
4. Num8 → "A1H". Esperar ~30 s. Anotar.
5. Num8 → "A2". Apertar W, A, Q e Shift, um de cada vez. Anotar se a aeronave obedeceu.
6. Num8 → "A3". Esperar ~30 s sem tocar em nada.
7. Num8 → "P1". Esperar ~35 s (4 variantes). Dar uma nota de 1 a 5 para a suavidade de cada variante. Repetir com o limite de FPS do jogo em 30.
8. Trocar para a metralhadora da porta pelo menu do jogo. Num8 até "P2". Esperar ~25 s. Anotar se a aeronave caiu.
9. Voltar ao piloto, pairar. Num8 → "S". Esperar 15 s. Anotar se houve animação longa.
10. Num8 → "C". Mexer só o mouse por 5 s. Depois, sem tocar no mouse, girar a aeronave com Q/E por 5 s. Repetir em terceira pessoa (V). Anotar se a câmera girou junto com a aeronave.
11. Num8 → "OFF". Pousar com uma batida leve e depois uma mais forte.
12. Repetir 3–4 e 8 com o Mi-8 transporte e com o "UH-60 Black Hawk" da loja.
Devolver: as anotações de cada passo. O agente lê o log sozinho.
```

## Registro de implementação

**Implementado em 11/12/2026** no ramo `fase-2-e0`, criado a partir do `fase-1-e1-e10` com a E11 fechada. A Fase 1 já foi aprovada (`D-58`), então a condição de merge da `D-50` está cumprida. Compila ("RESULTADO: OK"); o `.rdb` foi regenerado por causa das ações novas.

**Arquivos:**
- `Flight/ARC_FlightProbe.c` (novo): modos, telemetria, ganchos e medições.
- `Core/ARC_Hooks.c`: três `modded` temporários, cada um chama `super` primeiro:
  - `SCR_HelicopterControllerComponent.OnPrepareControls()`;
  - `SCR_CharacterControllerComponent.OnPrepareControls(owner, am, dt, player)`;
  - `SCR_VehicleDamageManagerComponent.ProcessCollision`, que registra antes e depois do `super`.
- `Core/ARC_Runtime.c`: `ARC_FlightProbe.Tick(dt)` a cada quadro.
- `Input/ARC_Input.c` e `chimeraInputCommon.conf`: ações `ARC_DebugFlight` (Num8) e `ARC_DebugMouseX` (`mouse:x_rel`, para a P10), as duas no `ARC_DebugContext`.

### Desvios

1. **Modo novo `T` (toques), depois do `C`.** O modo T zera `m_fDamageShare` antes do `super`. Os outros modos só registram a colisão. Assim o passo 11 compara uma batida em OFF (com dano) com outra em T (sem dano), em vez de misturar o teste com outros modos.
2. **A2 escreve 0 nos dois ganchos ao mesmo tempo**, porque o ponto que funciona só se conhece depois de A1/A1H. O log separa o que cada gancho leu (`heli`/`char`).
3. **A P11 é medida uma vez, ao entrar em A1.** São 1000 lotes de 1, 8 e 32 `GetSurfaceY` e 200 `TraceMove` de 300 m. O script só tem relógio de ms, então o custo em µs por chamada sai da divisão.
4. **A ação de C passa a ser feita na escaramuça ou fora dela.** O helicóptero é achado pelo veículo do jogador, em qualquer assento.
5. **A física de P1/P2 usa produto vetorial para nivelar e para o rumo** (`w = cima × CIMA + frente × frenteRef`, ganho 2), em vez de ângulos de Euler. Isso evita erro de sinal entre convenções.
6. **P2 e S pedem um helicóptero com metralhadora de porta** ("UH-1H armado", "Mi-8 armado"). O transporte talvez não tenha torre.
