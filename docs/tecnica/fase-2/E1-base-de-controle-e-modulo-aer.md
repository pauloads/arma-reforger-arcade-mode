# E1 — Base de controle e módulo AER

> **Objetivo:** montar a infraestrutura do voo sem nenhuma assistência ainda: a base comum extraída da direção herdada, o módulo `AER`, a sessão de controle que sempre devolve a aeronave ao vanilla, a telemetria, o PID, a configuração e as teclas.
> **Requisitos:** AER-T1 a AER-T6, `D-35` (revista), `D-47`, `D-48`, `D-49`, `D-51`, RNF-05, RNF-07.
> **Depende de:** E0 (tabela de decisão) **e** Fase 1 aprovada no teste integrado (`D-50`).

## Arquivos

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `Vehicle/ARC_VehicleControlBase.c` | `ARC_VehicleControlBase` | Ciclo assumir e soltar, comum à direção e ao voo (AER-T1) |
| `Legacy/ARC_Drive.c` | (alteração) `ARC_Drive : ARC_VehicleControlBase` | Só a herança e os nomes do ciclo; comportamento idêntico |
| `Flight/ARC_FlightModule.c` | `ARC_FlightModule : ARC_GlobalModule` (ID `AER`) | Estado, alcance, teclas, sessão (AER-T2) |
| `Flight/ARC_HeliSession.c` | `ARC_HeliSession : ARC_VehicleControlBase` | Uma aeronave acompanhada; engata e desengata o estado vanilla (AER-T3) |
| `Flight/ARC_HeliTelemetry.c` | `ARC_HeliTelemetry` | Estado da aeronave a cada quadro (AER-T4) |
| `Flight/ARC_Pid.c` | `ARC_Pid` | PID com limite de integral e derivada na medida (AER-T5) |
| `Flight/ARC_HeliActuator.c` | `ARC_HeliActuator`, `ARC_StickActuator`, `ARC_PhysicsActuator`, `ARC_HeliTarget` | Contrato do atuador (AER-T5); a E2 preenche |
| `Config/ARC_Config.c` | (alteração) `ARC_CfgFlight`, `modules.aer`, `log.aer` | AER-T6 |
| `Core/ARC_Hooks.c` | (alteração) gancho do manche, se a E0 escolheu o manche (`D-49`) | AER-T3 |
| `Configs/System/chimeraInputCommon.conf` | (alteração) contexto `ARC_FlightContext` e ações `ARC_Aer*` | AER-T6 |

O código de prova da E0 (`ARC_FlightProbe`, modos, tecla `ARC_DebugFlight`, ganchos de log) é apagado nesta etapa. Ficam só os ganchos que a decisão da E0 aproveitou, com a forma definitiva.

---

## AER-T1 — `ARC_VehicleControlBase` (`D-35` revista)

Extrair do `ARC_Drive` **só** o esqueleto do ciclo. A leitura de entrada **não** vai para a base: a direção lê `ARC_LegDrv*` e o voo lê `ARC_Aer*`, cada um no seu contexto (`D-35` revista na sabatina 3). A direção continua igual, linha por linha.

```c
class ARC_VehicleControlBase
{
	protected IEntity m_Vehicle;
	protected bool m_bActive;

	//! Chamado quando o controle comeca neste veiculo (troca de veiculo inclusa).
	protected void OnAcquire(IEntity vehicle) { }

	//! Chamado ao soltar. Deve testar vehicle (pode ser nulo ou ja apagado) e nunca falhar.
	protected void OnRelease(IEntity vehicle) { }

	//! Comeca ou continua o controle. Retorna true se acabou de assumir.
	bool Acquire(IEntity vehicle)
	{
		if (vehicle == m_Vehicle && m_bActive)
			return false;
		Release();
		m_Vehicle = vehicle;
		m_bActive = true;
		OnAcquire(vehicle);
		return true;
	}

	//! Solta o controle. Idempotente.
	void Release()
	{
		if (m_bActive)
			OnRelease(m_Vehicle);
		m_bActive = false;
		m_Vehicle = null;
	}

	bool IsActive() { return m_bActive; }
	IEntity GetVehicle() { return m_Vehicle; }
}
```

Mudanças no `ARC_Drive` (mecânicas, `D-40`):

- `class ARC_Drive : ARC_VehicleControlBase`; remover os membros `m_Vehicle` e `m_bActive` e o método `IsActive()` (`ARC_Drive.c:66-69`), que vêm da base.
- O bloco de `Update` que troca de veículo (`ARC_Drive.c:39-45`) vira `if (Acquire(vehicle)) { m_iGear = 2; state = STATE_STARTED; }`.
- O corpo atual de `Release()` (`ARC_Drive.c:226-258`, sem as duas últimas linhas) vira `override protected void OnRelease(IEntity vehicle)`, **mantendo** o teste `if (vehicle)` que hoje é `m_bActive && m_Vehicle`.
- **Testes de ouro** (`fase-1/EM-migracao-cld-ris.md` §7, os que valem pelo escopo da `D-44`): testes **2, 6, 7 e 12**, nos contextos **(a)** e **(b)** da mesma seção. Qualquer diferença é regressão (RNF-07).

## AER-T2 — Módulo `ARC_FlightModule` (ID `AER`)

- **Módulo global** (`ARC_GlobalModule`, `D-47`, `D-48`), criado pelo `ARC_Runtime` depois de `SHP`, `VEH` e `HUD` (ordem `SHP`, `VEH`, `HUD`, `AER`), só se `cfg.modules.aer`. Tick a cada quadro.
- **Alcance** (`cfg.flight.scope`, `QT-04`, respondida pelo usuário: só na escaramuça): `"SKIRMISH"` (padrão) só age com `ARC_Core.Get()` em `RUNNING`; fora disso, solta a sessão e o tick **retorna sem custo**. `"ANYWHERE"` age em qualquer cenário (exceção explícita à `D-37`, só por escolha do usuário).
- **`CLD_RIS` carregado** (`D-43`): o `AER` não é herdado e é criado mesmo assim (a direção do `CLD_RIS` exclui helicópteros, mesmo teste de `ARC_Drive.c:83-84`).
- **Assistências:** lê `ARC_Runtime.Get().GetSettings().assists` a cada quadro. Com as quatro (`flightCamera`, `flightLocks`, `orbitAutopilot`, `assistedLanding`) desligadas, nenhuma sessão.
- **Por quadro, só a malha** intenção → guia → atuador. O alarme (E5), a busca de pouso e a inclinação (E4) usam temporizadores próprios. Com `log.aer = "DEBUG"`, mede o tempo do quadro do `AER` (`System.GetTickCount`); o teto é 0,3 ms (`D-47`).

Estados:

```c
enum ARC_EFlightState
{
	IDLE,        // fora de helicoptero, assistencias desligadas ou fora do alcance
	PILOT,       // jogador no assento do piloto; sessao acompanhando a aeronave
	AUTOPILOT    // jogador em outro assento da mesma aeronave; piloto automatico segura o ultimo modo (E5)
}
```

Tick (cada quadro):

1. `player = SCR_PlayerController.GetLocalControlledEntity()`; `vehicle = CompartmentAccessComponent.GetVehicleIn(player)`.
2. Sem `vehicle`, sem `VehicleHelicopterSimulation`, aeronave destruída (`SCR_DamageManagerComponent.GetDamageManager(vehicle).IsDestroyed()`), modelo recusado (`R-16`), fora do alcance ou assistências desligadas: `m_Session.Release()`, `IDLE`.
3. Jogador no assento do piloto (`controller.GetPilotCompartmentSlot().GetOccupant() == player`): `m_Session.Acquire(vehicle)`, `PILOT`.
4. Jogador em outro assento da **mesma** aeronave da sessão e com modo que o piloto automático segura (E5): `AUTOPILOT`. Antes da E5: `Release()`.
5. Outro personagem no assento do piloto da aeronave da sessão: `Release()` com motivo `pilot_taken`.
6. Telemetria (AER-T4) e, a partir da E2, intenção, guia e atuador.
7. **Roda de comandos ou qualquer página do `ARC_PanelMenu` aberta:** a intenção é congelada (sem novos comandos de movimento e a direção desejada parada, como no olhar livre), para o mouse do menu não virar a aeronave.

Eventos: assina `OnPlayerBodyChanged` e solta a sessão. `Shutdown()` e `OnSkirmishDetached()` chamam `Release()`.

Log: `Info("AER", "Session acquired: <prefab> scope=<scope>")`, `Info("AER", "Session released: <motivo>")`. Motivos: `exit`, `assists_off`, `scope`, `destroyed`, `body_changed`, `shutdown`, `seat`, `pilot_taken`, `unsupported`.

## AER-T3 — Sessão (`ARC_HeliSession`, `D-51`)

**Acompanhar não é engatar.** `Acquire` só passa a acompanhar a aeronave (telemetria, retícula). O estado vanilla só muda quando um **modo assume eixos** (`m_iAxes != 0`, E2): é o **engate**. Sem modo com eixos, o jogador está no voo vanilla puro, como manda o PRG-04 ("Voo pela câmera — se desligado, volta ao voo padrão do jogo").

| O quê | Quando muda | Como | Como volta |
|---|---|---|---|
| Mouse no cíclico (`CharacterControllerComponent.SetMouseControlAircraft`, estático) | Só com `flightCamera` ligado e o estado `PILOT` | `false`, **reafirmado a cada quadro** (o `SCR_PlayerController.SetGameUserSettings`, `SCR_PlayerController.c:266-282`, reaplica a opção do jogador quando ele muda as configurações e quando o corpo controlado muda, linha 234) | Pela configuração do jogador (`m_bMouseControlAircraft` em `SCR_GameplaySettings`, lido como em `SCR_PlayerController.c:281-282`), nunca por um valor guardado |
| Modo do coletivo | Engatado com o coletivo na máscara | Fixado a cada quadro no gancho do helicóptero, depois do `super` (`D-49`) | Não precisa: basta parar de fixar, o vanilla reaplica a cada quadro (`SCR_HelicopterControllerComponent.c:72-93`) |
| Autohover | Engatado | `SetAutohoverEnabled(false)` (a assistência faz o papel dele) | Ver "ao soltar" abaixo |
| Travamento dos controles do piloto | Só se a E0 escolheu a física com piloto (P1b/P3) | `LockPilotControls(true)` | `LockPilotControls(false)` |
| Escala de força do rotor | Só se a E0 escolheu a variante (d) | `RotorSetForceScaleState(i, f)` | Valor 1 |
| Limites da cabeça (câmera presa, se a E0 aprovou P7) | Estado `PILOT` com `flightCamera` | `head.SetLimitAnglesOverride(p, p, y, y)` a cada quadro | `ResetLimitAnglesOverride()` **ao sair de `PILOT`** (antes de qualquer outro assento). Nunca chamar o reset com o `ARC_TurretAim` ativo |
| Freio de roda persistente | Toque do pouso (E4) | `SetPersistentWheelBrake(true)` | Valor guardado |

**Ao desengatar ou soltar**, nesta ordem: o atuador para de escrever (no próximo quadro, o vanilla volta a mandar), a escala do rotor volta a 1, os controles são destravados, o freio volta ao valor guardado, o mouse volta à configuração do jogador, os limites da cabeça são desfeitos (se ainda não foram). **Autohover:** com a aeronave no ar (`agl > 2`) e o jogador ainda no assento do piloto, liga o autohover, para a aeronave não despencar. Com a aeronave **vazia** (o jogador saiu ou morreu), liga o autohover só se a E0 mostrou que ele segura a aeronave vazia (P6); senão, a aeronave fica com o comportamento vanilla. Com `vehicle` nulo ou apagado, só o mouse.

**Gancho do manche** (`Core/ARC_Hooks.c`, `D-49`), no ponto que a E0 aprovou. Preferido:

```c
modded class SCR_HelicopterControllerComponent
{
	//------------------------------------------------------------------------------------------------
	override protected event void OnPrepareControls()
	{
		super.OnPrepareControls();
		ARC_FlightModule.StaticPrepareControls(this);
	}
}
```

`StaticPrepareControls(controller)` não faz nada se o módulo não existir, se não houver sessão engatada ou se `controller` não for o da aeronave da sessão. Com a sessão engatada: fixa o modo do coletivo e chama o atuador, que escreve as ações com `GetGame().GetInputManager().SetActionValue(...)`. Alternativa, se a E0 só aprovou o personagem: `modded SCR_CharacterControllerComponent.OnPrepareControls(owner, am, dt, player)`, com a escrita depois do `super` e só com `player == true`.

## AER-T4 — Telemetria (`ARC_HeliTelemetry`)

Preenchida uma vez por quadro, com a aeronave da sessão:

| Campo | Fonte |
|---|---|
| `m_vPos`, `m_vRight`, `m_vUp`, `m_vFwd` | `GetWorldTransform(m)`: `m[3]`, `m[0]`, `m[1]`, `m[2]` |
| `m_fYaw`, `m_fPitch`, `m_fRoll` (graus) | `Math3D.MatrixToAngles(m)` (ordem e sinais confirmados na E0) |
| `m_vVel`, `m_vAngVel` | `phys.GetVelocity()`, `phys.GetAngularVelocity()` (referencial confirmado na E0) |
| `m_fFwdSpeed`, `m_fLatSpeed` | Velocidade no plano horizontal projetada no rumo (frente e direita), m/s |
| `m_fVSpeed` | `m_vVel[1]` |
| `m_fYawRate` | Componente vertical da velocidade angular, °/s. O sinal do pedal sai daqui, nunca de constante (o rotor do Mi-8 gira ao contrário do UH-1H) |
| `m_fAgl`, `m_fAsl` | `sim.GetAltitudeAGL()`, `m_vPos[1]` |
| `m_bEngineOn`, `m_fRotorRpm` | `sim.EngineIsOn()`, `sim.RotorGetRPM(0)` |

## AER-T5 — PID e contrato do atuador

```c
class ARC_Pid
{
	float m_fKp, m_fKi, m_fKd, m_fIMax, m_fOutMax;
	protected float m_fI;
	protected float m_fLastMeas;
	protected bool m_bFirst = true;

	//! Saida limitada a +-m_fOutMax. Derivada na medida (sem chute ao mudar o alvo). Integral limitada a +-m_fIMax.
	float Step(float target, float meas, float dt) { ... }
	void Reset() { m_fI = 0; m_bFirst = true; }
}

enum ARC_EHeliAxis
{
	CYCLIC = 1,
	PEDAL = 2,
	COLLECTIVE = 4,
	ALL = 7
}

//! O que o guia pede ao atuador (referencial do mundo).
class ARC_HeliTarget
{
	int m_iAxes;           // ARC_EHeliAxis: eixos comandados; os demais ficam com o jogador no vanilla
	vector m_vHorizVel;    // velocidade horizontal desejada (m/s, y = 0)
	float m_fVSpeed;       // velocidade vertical desejada (m/s)
	float m_fYaw;          // rumo desejado (graus)
	float m_fYawRate;      // taxa de curva pedida (graus/s), ja limitada pelo guia
	float m_fMaxPitch;     // limites desta passada (graus)
	float m_fMaxRoll;
}

class ARC_HeliActuator
{
	void Begin(ARC_HeliSession s) { }
	//! Chamado a cada quadro com o alvo e a telemetria atuais.
	void Apply(ARC_HeliTarget t, ARC_HeliTelemetry tm, float dt) { }
	void End() { }
}
```

`ARC_StickActuator` e `ARC_PhysicsActuator` existem desde a E1, vazios. A E2 preenche o escolhido na E0 para o voo pilotado; a E5 preenche o do piloto automático. Toda suavização usa `dt` (nada de passo fixo por quadro), por causa da variação de FPS (`D-47`).

## AER-T6 — Configuração e teclas

`ARC_CfgFlight` em `config.json`, chave `flight` (padrões nos inicializadores; `Validate()` com clamp e `Warn`):

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `scope` | `"SKIRMISH"` | `SKIRMISH`, `ANYWHERE` | AER-T2, `QT-04` |
| `maxPitchDeg` / `maxRollDeg` | 30 / 35 | 10–45 / 10–60 | AER-01 |
| `minCruiseAglM` | 15 | 5–50 | AER-01 |
| `maxSpeedKmh` / `speedRateKmhPerSec` | 200 / 25 | 50–300 / 5–100 | AER-01 (W/S) |
| `maxLateralMs` / `maxClimbMs` | 8 / 8 | 2–20 | AER-01 (A/D, subir/descer) |
| `maxYawRateDegS` | 30 | 10–90 | AER-01 |
| `pathPitchGain` | 1.0 | 0–2 | AER-01 (câmera inclinada vira subida ou descida) |
| `aimSensitivity` | 1.0 | 0.1–5 | AER-01 (mira virtual) |
| `lockLongPressSec` | 0.5 | 0.2–2 | AER-02 |
| `orbitRadiusM` / `orbitRadiusMinM` / `orbitRadiusMaxM` / `orbitRadiusStepM` | 300 / 150 / 800 / 50 | — | AER-03 |
| `orbitAglM` / `orbitAglMinM` / `orbitAglMaxM` / `orbitAglStepM` | 150 / 50 / 500 / 25 | — | AER-03 |
| `orbitSpeedKmh` / `orbitMarkRangeM` | 90 / 2000 | 40–200 / 300–5000 | AER-03 |
| `criticalHealth` | 0.5 | 0.1–0.9 | AER-03 (alarme) |
| `gpiAglM` / `finalAglM` / `finalMaxDescentMs` | 30 / 10 / 2 | 10–60 / 5–20 / 0.5–5 | AER-04 |
| `maxSlopeDeg` / `autoLandRadiusM` | 12 / 100 | 5–25 / 30–300 | AER-04 |
| `touchToleranceMs` | 5 | 0–10 | AER-04 |
| `landTracesPerTick` | 24 | 4–64 | AER-04 (orçamento a cada 0,2 s) |
| `pid` | objeto com `Kp`, `Ki`, `Kd`, `iMax` para `yaw`, `pitch`, `roll`, `vspeed`, `speed`, `lateral`, `alt`, `pos`, `orbitAlt` | — | Padrões vindos da E0 e ajustados na E2 |
| `physics` | `kLin`, `kAng`, `kPitchVis` | — | Atuador de física (E2/E5) |

Também: `modules.aer = true` e `log.aer = ""`.

**Teclas** (aprovadas pelo usuário, `QT-05`, 07/12/2026; o agente confere de novo os conflitos no patch vanilla antes de pedir o teste). Contexto `ARC_FlightContext`, ativado pelo módulo só nos estados `PILOT` e `AUTOPILOT`. **O movimento usa ações próprias, só de teclado**, porque as ações vanilla do cíclico somam o mouse (`chimeraInputCommon.conf:6199, 6237, 6275, 6313`) e são as mesmas que o atuador escreve (precedente: `ARC_LegDrv*` da direção herdada, `ARC_Drive.c:50-51`).

| Ação | Estado | Tipo | Padrão | Alternativa | Uso |
|---|---|---|---|---|---|
| `ARC_AerFwd` / `ARC_AerBack` | `PILOT` | Valor | W / S | — | AER-01 (velocidade) |
| `ARC_AerLeft` / `ARC_AerRight` | `PILOT` | Valor | A / D | — | AER-01 (lateral) |
| `ARC_AerUp` / `ARC_AerDown` | `PILOT` | Valor | Shift esquerdo / Ctrl esquerdo | — | AER-01 (subir e descer) |
| `ARC_AerLock` | `PILOT` | Segurar (toque curto ou longo) | H | Num* | AER-02 |
| `ARC_AerOrbit` | `PILOT` | Clique | N (era G; `D-73`) | Num/ | AER-03 (liga e desliga) |
| `ARC_AerOrbitDir` | os dois | Clique | I | Num. | AER-03 (sentido) |
| `ARC_AerOrbitUp` / `ARC_AerOrbitDown` | os dois | Clique | Num8 / Num2 | — | AER-03 (altura da órbita) |
| `ARC_AerOrbitOut` / `ARC_AerOrbitIn` | os dois | Clique | Num6 / Num4 | — | AER-03 (raio) |
| `ARC_AerSeat` | os dois | Clique | U | — | AER-03 (próximo assento) |
| `ARC_AerPilot` | `AUTOPILOT` | Clique | Y | — | AER-03 (voltar ao piloto) |
| `ARC_AerAutoLand` | os dois | Clique | J | — | AER-04 |

- **Olhar livre:** `charCtrl.IsFreeLookEnabled()` (respeita a opção do jogador de segurar ou alternar), não a ação `Freelook`.
- **Teclas reservadas:** W/A/S/D e Shift só são reservados no posto de artilheiro (direção e trava da torre herdadas); aqui valem só no assento do piloto, e nenhum ajuste do estado `AUTOPILOT` usa Shift ou WASD.
- **Conflitos conferidos no vanilla:** X sai do veículo e V troca a arma da torre (descartados). H = dicas e flaps de avião; G = menu de voz (multijogador); I = inspecionar item; U = aceitar convite de grupo; Y = editor do Game Master (pesa só com `ANYWHERE` em cenários de Game Master); J = tarefas (segurar); Num8/2/4/6 = mover o mapa aberto. C (autohover vanilla) fica com o vanilla, mas a sessão engatada desliga o autohover a cada quadro (AER-T3); usar C como trava é a alternativa da `QT-05`.

## Chaves de localização (E1)

| Chave | pt_br | en |
|---|---|---|
| `aer.session_on` | `Voo assistido ligado` | `Assisted flight on` |
| `aer.session_off` | `Voo assistido desligado` | `Assisted flight off` |
| `aer.unsupported` | `Este helicóptero não é compatível com o voo assistido` | `This helicopter does not support assisted flight` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Testes de ouro (EM §7, testes 2, 6, 7 e 12, contextos a e b) | Idênticos aos da EM |
| 2 | Sessão | Entrar no assento do piloto: `Session acquired`; sair: `Session released: exit`. Sem modo engatado (ainda não há assistência), o voo é o vanilla puro: o mouse continua no cíclico, o autohover (C) funciona |
| 3 | Restauração | Depois de sair, Configurações > Jogabilidade mostram as opções do jogador intactas; mudar a opção de controle pelo mouse com a sessão ativa não quebra nada |
| 4 | Alcance | `scope = "SKIRMISH"`: fora da escaramuça (antes de Iniciar), nenhuma sessão. `"ANYWHERE"`: sessão em qualquer momento |
| 5 | Morte, troca e IA | Morrer no assento do piloto: `body_changed`; um soldado de IA entra no assento do piloto: `pilot_taken`; nenhum erro |
| 6 | RNF-05 | `modules.aer = false`: nenhum erro, voo vanilla |

## Registro de implementação

**Implementado em 11/12/2026** no ramo `fase-2-e0`, junto com as etapas E2 a E5 e a parte de código da E6, **antes de a prova E0 ser jogada** (`D-70`). Compila ("RESULTADO: OK"); o `.rdb` foi regenerado (ações novas). Duas revisões adversariais (subagentes) foram feitas; os achados reais foram corrigidos (lista no fim).

**Como a E0 entra sem bloquear (`D-70`).** Cada escolha da tabela "Decisão" da E0 virou um campo de `flight` no `config.json`. Os padrões são as opções preferidas dos documentos. Quando a prova for jogada, o agente só troca os padrões (e o código morto do plano não escolhido pode sair):

| Campo | Padrão | Pergunta da E0 | Alternativas |
|---|---|---|---|
| `actuator` | `STICK` | P1, P3 | `PHYSICS` (R-18) |
| `writePoint` | `HELI` | P1 | `CHAR` |
| `collectiveMode` | `""` (o do jogador) | P2 | um valor de `CollectiveMode` |
| `lockPilotControls` | `false` | P1b, P3 | `true` |
| `rotorForceScale` | `1` | P3, P4 (variante d) | `2` |
| `autopilotActuator` | `PHYSICS` | P4 | `AUTOHOVER` (plano C1, `QT-07`) |
| `emptyAutohover` | `true` | P6 | `false` |
| `cameraLock` | `true` | P7 | `false` (câmera vanilla + retícula) |
| `seatSwitch` | `DIRECT` | P5 | `OUT_IN`, `VANILLA` |
| `touchHook` | `true` | P9 | `false` |

**Arquivos novos:**
- `Vehicle/ARC_VehicleControlBase.c` (AER-T1).
- `Config/ARC_CfgFlight.c`: `ARC_CfgFlight`, `ARC_CfgFlightPid`, `ARC_CfgPid`, `ARC_CfgFlightPhysics` (AER-T6).
- `Flight/ARC_FlightModule.c` (AER-T2): estados, teclas, órbita, troca de assento, pouso automático, alarme, HUD, log `Tune` e medida de tempo.
- `Flight/ARC_HeliSession.c` (AER-T3).
- `Flight/ARC_HeliTelemetry.c` (AER-T4), com `ARC_FlightMath`.
- `Flight/ARC_Pid.c` e `Flight/ARC_HeliActuator.c` (AER-T5): `ARC_HeliTarget`, `ARC_EHeliAxis`, `ARC_StickActuator`, `ARC_PhysicsActuator`.
- `Flight/ARC_FlightIntent.c`, `ARC_FlightGuidance.c`, `ARC_FlightHud.c` (E2 a E5), `ARC_LandingZoneFinder.c` (E4), `ARC_SeatSwitcher.c` (E5).

**Arquivos alterados:**
- `Legacy/ARC_Drive.c`: herda da base; troca mecânica. A revisão confirmou o mesmo comportamento.
- `Core/ARC_Hooks.c`: os três `modded` chamam o `ARC_FlightModule` (`StaticPrepareControls`, `StaticCharPrepare`, `StaticBeforeCollision`).
- `Core/ARC_Runtime.c`: cria o `AER` por último, com `modules.aer`, mesmo com o CLD_RIS carregado.
- `Config/ARC_Config.c`, `Core/ARC_Log.c`: `modules.aer`, `logging.aer`, bloco `flight`.
- `Core/ARC_LocTable.c`: chaves `aer.*` e `assist.flight_skirmish_only`.
- `Core/ARC_Version.c`: `CURRENT_PHASE = 2` (PRG-04-T4).
- `UI/ARC_AssistsPage.c`: nota "Vale só na escaramuça".
- `Configs/System/chimeraInputCommon.conf`: as 16 ações `ARC_Aer*`, mais os contextos `ARC_FlightContext` (piloto) e `ARC_FlightAutoContext` (fora do piloto).
- `Flight/ARC_FlightProbe.c`: `IsActive()`.

### Desvios

1. **A sonda da E0 não foi apagada.** Ela continua só com `debugging.enabled`. Com um modo da sonda ligado, a sessão é solta (motivo `probe`), para os dois não escreverem ao mesmo tempo. Sai depois da decisão da E0.
2. **Os ângulos da telemetria saem dos eixos da matriz, não de `Math3D.MatrixToAngles`.** A taxa de curva vem da derivada do rumo. Assim a ordem e os sinais da convenção de Euler do motor não importam (mesma linha do desvio 5 da E0). O sinal do pedal continua vindo da telemetria (Mi-8).
3. **As teclas alternativas `Num*`, `Num/` e `Num.` não foram criadas.** Os nomes dessas teclas não aparecem no `chimeraInputCommon.conf` vanilla, e não se usa nome não verificado. Valem H, G e I.
4. **Há um contexto `ARC_FlightAutoContext` fora do piloto.** Ele só tem as teclas de órbita, assento e pouso automático. W/A/S/D/Shift ficam com a torre herdada na porta (E5, teste 3).
5. **Conflito de documento.** O `01-arquitetura.md` (perto da linha 404) diz que o movimento vem das ações vanilla do helicóptero. A E1, a E2 e a `QT-05` dizem ações próprias `ARC_Aer*`. Foram usadas as ações próprias, porque as vanilla somam o mouse. O documento de arquitetura está defasado nesse ponto.
6. **Campos a mais no `flight`:**
   - os da tabela acima;
   - `headingGain` (1,5/s), o ganho do erro de rumo para a taxa pedida, que os documentos citam como `Kpsi` sem valor.
   Faixas do `orbit*`, que os documentos não davam: raio 50–3000 m, altura 20–2000 m, passos 5–500 m e 5–200 m.
7. **`ApplyCollectiveMode` só fixa o modo quando `collectiveMode` não é vazio.** Sem a P2 respondida, vale o modo do jogador (`LocalYOffsetAuto` por padrão no teclado). A malha de velocidade vertical tem integral, o que funciona com coletivo de posição ou de taxa.

### Correções das revisões adversariais

Primeira revisão, 17 achados; os reais foram corrigidos:

1. O piloto automático decolava de novo depois de um pouso automático com o jogador na porta. Agora `m_bGrounded` encerra o piloto automático e a sessão é solta.
2. O `Release` era chamado no meio do tick. Agora vira um pedido, aplicado pelo `DoTick` fora do passo, e o `OnAcquire` desengata o atuador antigo.
3. Ao soltar o olhar livre, a mira não voltava à direção guardada.
4. No pouso sem a câmera, o mod prendia o coletivo na descida atual. Agora só freia acima do limite.
5. A leitura do cíclico do jogador incluía o que o próprio mod escrevia.
6. A média de tempo usava divisão inteira.
7. O toque usava AGL fixa de 0,5 m. Agora a AGL de repouso é calibrada ao assumir parado no chão.
8. O texto `aer.no_power` nunca aparecia.
9. O alarme disparava falso no pouso automático.
10. O limite da cabeça era reaplicado durante a troca de assento.
11. O aviso de incompatível aparecia a passageiros.
12. O `Release` rodava a cada quadro fora do alcance.
13. O freio de rodas não voltava na decolagem.
14. O contexto do piloto automático não era ativado.
15. A nota da F11 testava só a existência do `ARC_Core`.
16. A integral do PID de altitude não era zerada.

Ficou como está: o pouso pela câmera continua descendo se a câmera subir depois de entrar. Essa condição vale só na entrada, como diz a E2.

Segunda revisão (só das correções): 12 pontos, 11 corrigidos.
- "No chão" deixa de valer em qualquer comando que tire a aeronave do chão (H, G, J).
- Pairar parado em efeito solo não conta como "no chão": exige motor desligado ou AGL abaixo de 1,5 m.
- A AGL de repouso volta ao padrão a cada sessão e também é calibrada no toque. O toque vale ainda com a aeronave parada abaixo de 3 m.
- A máscara de eixos do quadro anterior é gravada em toda saída do guia.
- A leitura do cíclico do jogador é zerada com menu aberto.
- O retorno do olhar livre só vale com a câmera presa.
- O freio do coletivo no pouso sem câmera ficou com histerese.
- A soltura cancela a troca de assento pendente e a tecla H.
- O freio do toque fica quando a sessão é solta com a aeronave pousada.
- O histórico do alarme é zerado na troca de estado.

A limitação da segunda revisão foi corrigida: com `flightCamera` desligado, o mouse devolve o cíclico ao jogador na final do pouso. A leitura é do movimento bruto pelas ações próprias `ARC_AerMouseX` e `ARC_AerMouseY` (`mouse:x_rel` e `mouse:y_rel`, mesma técnica do `ARC_DebugMouseX` da E0), que não incluem o que o mod escreve. O limiar está em `flight.mouseTakeover`.

Terceira revisão (correções e mouse): 6 pontos, 5 corrigidos.
- O freio deixado por uma sessão pousada volta ao valor original na decolagem da sessão seguinte, na mesma aeronave.
- "Parado no chão" vale só com motor desligado (abaixo de 3 m) ou abaixo de `flight.groundAglMaxM` (1,5 m; a E0 mede a AGL de repouso real), sem velocidade, no `Engage` e no toque. Pairar em efeito solo não vira toque.
- O freio do coletivo do pouso sem câmera é zerado ao sair do pouso.
- O limiar do mouse foi para o config.

O ponto não corrigido é cosmético: cancelar uma troca de assento pendente na soltura só para de registrar a troca no log. Risco a conferir no jogo: as ações de mouse do contexto de voo não podem tirar o mouse do vanilla (passo 8 do roteiro).

Correções dos testes de jogo de 12/12/2026:
- Mira: no assento do piloto, as ações `CharacterAim*`/`Freelook*` chegam zeradas. A mira passou a usar `ARC_AerMouseX/Y`.
- Olhar livre: `IsFreeLookEnabled()` fica verdadeiro o voo inteiro no assento do piloto, e isso congelava a mira. O olhar livre do mod passou a ser a ação vanilla `Freelook` (segurar Alt).
- HUD: os glifos "◯"/"◆" não aparecem na fonte do jogo e foram trocados por "O"/"X"; o marcador de inimigo é "V".
- No chão, o mod não segura mais o cíclico: o Mi-8 pousa de nariz alto, e segurar a atitude ali levava o cíclico todo para a frente. Ao soltar o cíclico, o mod escreve 0 uma vez.
- Ajustes da `D-71`: curva até 60° e marcadores de esquadrão inimigo (`ARC_EnemyIntel`).
- Pendente de medir no log `Tune`: perda de altura em curva de 60°. Não há compensação `1/cos(rolagem)` no coletivo; o integrador do PID de velocidade vertical é quem corrige.
- O operador `%` não existe no Enforce Script: use `h - (h / n) * n`.
- `D-72` (segundo teste de 12/12): A/D fazem curva e Q/E deslizam; modo ataque no botão do meio (`ARC_AerAttack`, `ARC_HeliTarget.m_bPitchHold`); retícula com rótulo e pontos. O botão do meio é `mouse:button2` e os laterais são `mouse:button3`/`button4` (nomes conferidos no `chimeraInputCommon.conf` vanilla). Mouses cujos botões laterais o Windows não reconhece precisam do programa do fabricante, mapeando o botão para "clique do meio".
