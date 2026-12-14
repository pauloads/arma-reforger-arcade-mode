# E5 — Órbita, piloto automático e troca de assento

> **Objetivo:** o jogador marca um ponto e ativa a órbita; pula na hora para a metralhadora da porta ou para o assento de passageiro, e o piloto automático mantém a órbita, o pairar ou o voo reto. Se a aeronave tomar dano crítico com ele fora do assento do piloto, um alarme toca e uma tecla o devolve aos controles.
> **Requisitos:** AER-03.
> **Depende de:** E4 (pouso, usado pelo AUTOLAND e pelos retornos). Atuador do piloto automático, método de troca de assento e plano C: tabela de decisão da E0.

## Arquivos

- `Flight/ARC_FlightGuidance.c`: modos `ORBIT` e `LEVEL`.
- `Flight/ARC_SeatSwitcher.c`: `ARC_SeatSwitcher` (troca instantânea).
- `Flight/ARC_FlightModule.c`: estado `AUTOPILOT`, teclas de órbita e de assento, alarme.
- `Flight/ARC_HeliActuator.c`: atuador do piloto automático (física direta, se a E0 escolheu).
- `Flight/ARC_FlightHud.c`: indicador de órbita e alerta.

---

## AER-03-T1 — Marcar o ponto e ativar (`ARC_AerOrbit`)

1. Só com `settings.assists.orbitAutopilot` e no estado `PILOT`.
2. Ponto: `ARC_AimPoint.Compute(cfg.flight.orbitMarkRangeM)` (padrão 2000 m), o mesmo serviço da roda de comandos (E7 da Fase 1). Se não acertar nada dentro do alcance (`m_bHit == false`) e houver um marcador do jogador no mapa (`ARC_MapMarkers`, usado na configuração da escaramuça), usa o marcador mais recente. Sem ponto válido: `ARC_Notify` `aer.orbit_no_point`.
3. `G` com a órbita ativa: desliga a órbita e volta a `ALT_LOCK` na altitude atual, se `flightLocks` estiver ligado; senão, volta a `MANUAL` (com `flightCamera`) ou solta a sessão com o autohover ligado. Nunca fica num modo cuja assistência está desligada.
4. Ao ativar: `m_vOrbitCenter`, `m_fOrbitRadius = orbitRadiusM`, `m_fOrbitAgl = orbitAglM`, sentido padrão (AER-03-T3). Marcador no mundo no centro (`ARC_WorldMarker`), visível enquanto a órbita durar.

## AER-03-T2 — Guia `ORBIT`

A cada quadro (vale com o jogador no assento do piloto ou fora dele):

1. `d = pos - centro` no plano horizontal; `r = |d|`; `radial = d / r`; `tangente = sentido × (−radial.z, 0, radial.x)` (sentido horário = +1 visto de cima, conferir o sinal no primeiro teste).
2. `m_vHorizVel = tangente × orbitSpeed + radial × Pr × (m_fOrbitRadius − r)`, com o termo radial limitado a `maxLateralMs`. Longe do círculo (`r` fora de `[0,5R, 1,5R]`), a aeronave primeiro voa para o ponto mais próximo do círculo (velocidade de cruzeiro), depois entra na tangente.
3. Vertical: `m_fVSpeed = PID_alt(m_fOrbitAgl, agl)`. A altura sobre o terreno é usada aqui (o requisito fala em "sobre o terreno"), com variação ≤ 15 m (critério de aceite), por isso o PID de altura da órbita é separado do de altitude.
4. Rumo: o nariz segue a tangente (`yaw(tangente)`). A porta escolhida fica voltada para o centro pelo sentido da órbita, não por derrapagem.
5. Ajustes na hora, com o jogador em qualquer assento da aeronave, por **ações próprias** no `ARC_FlightContext`: `ARC_AerOrbitUp`/`ARC_AerOrbitDown` (Num8/Num2) mudam `m_fOrbitAgl` em `orbitAglStepM` por toque (limites `orbitAglMinM`–`orbitAglMaxM`); `ARC_AerOrbitOut`/`ARC_AerOrbitIn` (Num6/Num4) mudam `m_fOrbitRadius` em `orbitRadiusStepM` por toque (limites `orbitRadiusMinM`–`orbitRadiusMaxM`). Notificação com o valor novo. **Não** se usam Shift/Ctrl/A/D: na porta, Shift é a trava da torre herdada (tecla reservada) e A/D giram a metralhadora. No vanilla, Num8/2/4/6 só movem o mapa aberto.
6. No assento do piloto, Shift/Ctrl também mudam a altura da órbita (são as teclas de subir e descer do voo). W/S, durante a órbita: mudam `orbitSpeed` (mesma regra de W/S do `MANUAL`, limitado a 40–200 km/h). Mexer o mouse **não** desfaz a órbita (o jogador mira e olha à vontade).

## AER-03-T3 — Sentido e porta

- Porta "principal": a torre da aeronave (`ECompartmentType.TURRET`) com metralhadora cujo assento está mais longe do eixo longitudinal. O lado é o sinal de `x` da posição do assento no referencial da aeronave (`vehicle.CoordToLocal(slot.GetOwner().GetOrigin())` ou a posição do compartimento; verificar a API no apêndice A antes de escrever).
- Porta à direita → sentido horário (o centro fica à direita); à esquerda → anti-horário. Sem torre: horário.
- `ARC_AerOrbitDir` (I) inverte o sentido. Durante a inversão, a aeronave faz a curva pela guia normal (a taxa de curva é limitada).

## AER-03-T4 — Troca instantânea de assento (`ARC_SeatSwitcher`)

- `ARC_AerSeat` (U) cicla: piloto → porta principal → outra porta → passageiro (`ECompartmentType.CARGO`, o primeiro livre) → piloto. Assentos ocupados ou inexistentes são pulados.
- `ARC_AerPilot` (Y) vai direto ao assento do piloto. Antes de sair do assento do piloto, a sessão desfaz os limites da cabeça (AER-T3), para não interferir no `ARC_TurretAim` herdado da porta.
- Método: o escolhido na E0 (P5, `D-46`): `access.GetInVehicle(slot.GetOwner(), slot, true, -1, ECloseDoorAfterActions.INVALID, false)` direto (o mesmo que o `MoveInVehicleOwner` faz, `SCR_CompartmentAccessComponent.c:306`, sem a RPC com novas tentativas de 1 s do `MoveInVehicle`), ou o plano B (sair e entrar no mesmo quadro), ou a animação vanilla (desvio registrado, `QT-07`). Assentos de outra seção do compartimento (`GetCompartmentSection()`) que a E0 mostrar inacessíveis são pulados.
- A troca só sai do assento do piloto se houver algo para o piloto automático segurar (AER-03-T5). Se a assistência `orbitAutopilot` estiver desligada, `U` é recusado com `aer.no_autopilot`.
- Log: `Info("AER", "Seat switch <de> -> <para> took <ms> ms")`.

## AER-03-T5 — Piloto automático (estado `AUTOPILOT`)

Ao sair do assento do piloto pela troca de assento (ou por qualquer outro meio, com o jogador ainda na aeronave), o piloto automático segura **o último modo**:

| Último modo | O que o piloto automático faz |
|---|---|
| `ORBIT` | Continua a órbita (AER-03-T2) |
| `HOVER_LOCK` | Continua pairando na posição travada |
| `ALT_LOCK` ou `MANUAL` | `LEVEL`: voo reto e nivelado no rumo atual, na velocidade e altitude atuais (piso de `minCruiseAglM`) |

Atuador: o escolhido na E0 para o assento vazio (física direta, na variante aprovada em P4). Se a E0 mostrou que o motor desliga com o assento vazio (P6), o piloto automático mantém o motor (`controller.ForceStartEngine()` ou o padrão cinemático, `sim.EngineStart()` e `sim.SetThrottle(1)`).

Ao voltar ao assento do piloto, a sessão continua no mesmo modo, sem tranco: o atuador pilotado começa com os PIDs zerados e o alvo atual.

**Plano C** (P4 reprovada): o usuário escolhe na `QT-07` entre **C1** (o piloto automático só segura o pairar, pelo autohover, sem órbita com o jogador fora do assento do piloto) e **C2** (metralhadora da porta à distância, depois de uma prova própria). Esta etapa então é reescrita. Piloto de IA: proibido (`D-16`, `D-34`, `D-113`; alcance da `D-113`: vale para toda aeronave do jogador, inclusive no piloto automático e na passagem da TRC-02, e não para a aeronave de apoio da Fase 4.1, que tem tripulação pelo orçamento).

## AER-03-T6 — Alarme de dano crítico

- No estado `AUTOPILOT`, a cada 0,5 s: vida da aeronave (`SCR_DamageManagerComponent.GetDamageManager(vehicle)`; a fração de vida da zona de impacto padrão, a confirmar no apêndice A) abaixo de `criticalHealth`, ou motor ou rotor danificados (`RotorGetState`), ou perda de altura maior que 20 m em 3 s sem comando.
- Efeito: som de alarme repetido a cada 2 s (`SCR_UISoundEntity.SoundEvent`, evento escolhido na E2), texto grande `aer.critical` ("Aperte Y para voltar aos controles", com a tecla real), até o jogador voltar ao assento do piloto ou sair da aeronave.

## AER-03-T7 — Fim da sessão fora do assento do piloto

- O jogador sai da aeronave (ou morre) com o piloto automático ativo: o piloto automático **para** (a sessão é solta). Com a aeronave no ar, o `OnRelease` liga o autohover só se a E0 mostrou que ele segura a aeronave vazia (P6, AER-T3); senão, a aeronave fica com o comportamento vanilla e cai. Isso é aceito: sair de um helicóptero em voo é escolha do jogador.
- Outro personagem entra no assento do piloto (por exemplo, um soldado de IA): a sessão é solta na hora (`Session released: pilot_taken`).

## Chaves de localização (E5)

| Chave | pt_br | en |
|---|---|---|
| `aer.mode_orbit` | `ÓRBITA %1 m · %2 m` | `ORBIT %1 m · %2 m` |
| `aer.mode_level` | `PILOTO AUTOMÁTICO` | `AUTOPILOT` |
| `aer.orbit_no_point` | `Nenhum ponto para orbitar` | `No point to orbit` |
| `aer.no_autopilot` | `Piloto automático desligado nas assistências` | `Autopilot is off in assists` |
| `aer.critical` | `DANO CRÍTICO! Aperte %1 para voltar aos controles` | `CRITICAL DAMAGE! Press %1 to take the controls` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Ativar | Mirar um ponto a 600 m e apertar G: a aeronave entra na órbita de 300 m a 150 m sobre o terreno, com a porta da metralhadora voltada para o centro |
| 2 | Critério de aceite de AER-03 | Em órbita sobre inimigos, U para a metralhadora da porta: 3 voltas sem intervenção, variação de altura ≤ 15 m (o agente mede no log) |
| 3 | Ajustes | Na porta: Num8/Num2 mudam a altura e Num6/Num4 o raio, dentro dos limites; I inverte o sentido; Shift e A/D continuam sendo da torre herdada. **Nota (Fase 2.1, `D-75`):** com a mira nova da porta ligada (`flight.gun.doorAim = true`, padrão da Fase 2.1), Shift da mira herdada não age na porta; este passo vale como escrito só com `doorAim = false` |
| 4 | Ciclo de assentos | U passa por porta, outra porta, passageiro, piloto; Y volta direto; cada troca em ≤ 0,5 s (log) |
| 5 | Pairar e voo reto | Com `HOVER_LOCK`, ir para a porta: a aeronave fica no lugar; com `MANUAL`, ir para a porta: voo reto e nivelado |
| 6 | Dano crítico | Na porta, levar dano até abaixo de 50%: alarme e texto; Y volta ao piloto |
| 7 | Saída | Sair da aeronave em órbita: a sessão é solta; a aeronave paira se P6 aprovou o autohover vazio, senão segue o vanilla, sem erro |
| 8 | Assistência desligada | Com `orbitAutopilot` desligado: G e U são recusados com aviso |
| 9 | Pelo mapa | Sem mirar nada (céu), com um marcador do jogador no mapa a 1 km: G orbita o marcador |
| 10 | Câmeras | Testes 2 e 4 em primeira e em terceira pessoa (a §1.3 da especificação preserva as duas); a mira herdada da torre (`ARC_TurretAim`, que também age na porta do helicóptero) continua funcionando na porta |
| 11 | RNF-05 e roda | `modules.aer = false`: G, U, Y não fazem nada, sem erro. Com a órbita ativa, abrir a roda (T) ou o F11: a aeronave não muda nada |

## Registro de implementação

**Implementado em 11/12/2026** junto com a E1 (ver o registro da E1, com a tabela de campos do `flight` que recebem as decisões da E0, `D-70`). Compila. Testes pendentes com o usuário (`fase-2/roteiro-gameplay.md`).

### Desvios

1. **Lado do assento.** A posição sai de `vehicle.CoordToLocal(slot.GetOwner().GetOrigin())`. Quando o dono do assento é a própria aeronave, sai de `slot.GetPosition()`, que é tratado como posição no mundo se estiver a menos de 30 m da aeronave. A API não documenta o referencial.
2. **O método `VANILLA` de troca usa a mesma chamada da `SCR_SwitchSeatAction`** (`SCR_GetInUserAction.c:47`: `GetInVehicle` sem teletransporte e `RETURN_TO_PREVIOUS_STATE`). Os assentos de outra seção são pulados, como em `SCR_SwitchSeatUserAction.c:39`.
3. **Com `autopilotActuator = AUTOHOVER` (plano C1), o piloto automático só liga o autohover do jogo.** A órbita fora do piloto não é mantida.
4. **O piloto automático mantém o motor ligado com `ForceStartEngine()` e `SetThrottle(1)`.** Isso vale para o caso de a P6 mostrar que o motor desliga sem piloto.
5. **O alarme não usa a queda de altura durante o pouso automático** (correção da revisão).
6. **O sentido horário foi conferido no papel:** ao norte do centro, a aeronave anda para leste. O primeiro teste confirma.
