# E2 — Mira em terceira pessoa na porta e retícula de impacto

> **Objetivo:** na metralhadora da porta, em terceira pessoa, a arma aponta para o centro da tela, com a câmera parada no mundo mesmo com a aeronave girando. Nas armas do piloto, um "+" mostra onde os foguetes e as balas vão cair.
> **Requisitos:** AER-12 (mira em terceira pessoa nas armas da aeronave), AER-07 (retícula de ponto de impacto).
> **Depende de:** E1. Resultados da E0: P12 (tipo de slot e controlador da porta), S4.1 (mira herdada liga?), S4.2 (câmera segue o cano?), S4.3 (modelo balístico aprovado?).
> **Saída:** `GunAim on ...` e `GunAim miss ...` no log com erro ≤ 10 m a 300 m; `Impact model=...` e a retícula visível no assento do piloto; testes de ouro da mira herdada aprovados.

---

## 0. Duas observações de desenho

- **Armas do piloto.** Foguetes e canhões fixos não giram: apontam para onde o nariz aponta. Para eles, a "mira em terceira pessoa" da AER-12 é a retícula de impacto da AER-07 (o "+" mostra onde o tiro vai cair, em qualquer câmera), junto com o modo ataque da Fase 2 (`D-72`), que já faz o nariz seguir a mira. Nenhuma tarefa nova para o piloto além da AER-07.
- **Guarda na mira herdada (`D-63` × `D-75`).** A `D-63` diz "`return` precoce para veículos com `HelicopterControllerComponent`". Esta etapa propõe a guarda **condicional** (`IsOwning`): a mira herdada só sai da porta quando a mira nova está de fato ativa. Com `modules.aer = false`, `doorAim = false` ou fora do escopo do voo, a porta continua com a mira herdada, que é global (`D-37`). A guarda incondicional deixaria a porta sem mira nenhuma nesses casos. Decidido na `D-75`: o implementador usa a condicional.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_AerGunAim.c` | **Novo.** `ARC_AerGunAim`: mira em terceira pessoa na porta (AER-12-T1 a T3). |
| `Flight/ARC_ImpactPredictor.c` | **Novo** (nasce da função da E0). `ARC_ImpactPredictor`: previsão de impacto a 5 Hz (AER-07-T1). |
| `Flight/ARC_GunHud.c` | **Novo.** `ARC_GunHud`: retícula de impacto e "+" do cano da porta (AER-07-T2). |
| `Legacy/ARC_TurretAim.c` | **Uma linha** no começo de `GetTurret`, se a E0 mostrou `legacyTurret=1` (AER-12-T4). |
| `Flight/ARC_FlightModule.c` | Cria e chama os três objetos no passo 3 do `DoTick` (E1 §3). Libera no `Shutdown`. |
| `Core/ARC_LocTable.c` | Chaves da §6. |

## 2. API

Já compilam no mod: `TurretControllerComponent.SetAimingAngles(yawRad, pitchRad)`, `GetTurretComponent()`, `GetWeaponManager()`, `TurretComponent.GetAimingLimits(out horiz, out vert)`, `GetAimingDirectionWorld()`, `BaseWeaponManagerComponent.GetCurrentMuzzleTransform(vector[4])`, `CharacterHeadAimingComponent.SetLimitAnglesOverride`, `GetLookAngles`, `BaseWorld.GetCurrentCamera`, `GetSurfaceY`, `TraceMove`, `WorkspaceWidget.ProjWorldToScreen`, `Physics.GetVelocity`, `ARC_AimPoint.ComputeInto`.

Vistos na doc online (versão a confirmar com `python tools/vanilla.py find` ou no compilador): `BaseWeaponComponent.GetInitialProjectileSpeed()`, `BaseWeaponManagerComponent.GetCurrentWeapon()`, `BaseWeatherManagerEntity.GetWindSpeed()`/`GetWindDirection()` (só se `windCoef > 0`; o caminho até o gerenciador de clima é achado com `python tools/vanilla.py grep "GetWindSpeed" --limit 20`).

## AER-12-T1 — Câmera estável no mundo na porta

**Quando age** (padrão ligado, `QT-17`): `ARC_AerWeapons.m_eSeat == DOOR_GUN`, terceira pessoa, `flight.gun.doorAim == true`, `ARC_AerWeapons.IsAircraftWeaponSeat(slot)`. Na primeira pessoa e na mira pela colimadora nada muda (a vanilla mira pelo cano).

**Técnica (copiada do modo CAMLOCK do `ARC_TurretAim`, `Legacy/ARC_TurretAim.c:180-245`):**

1. Ao entrar no assento, a direção da câmera no mundo (`m_fCamYaw`, `m_fCamPitch`) começa igual à direção atual da câmera (`GetCurrentCamera`).
2. Por quadro, o mouse (`TurretAim*` e `Freelook*`, como na mira herdada: `MouseX`/`MouseY`) soma em `m_fCamYaw` e `m_fCamPitch`, com a escala aprendida por `Learn` (mesmo cálculo da herdada). `m_fCamPitch` fica entre −80° e +60°.
3. A cabeça é presa para que a câmera aponte para `m_fCamYaw`/`m_fCamPitch`, compensando o giro da torre: `lookYaw = clamp(Wrap180(m_fCamYaw − turretWorldYaw), ±170)` e `SetLimitAnglesOverride(m_fCamPitch, m_fCamPitch, lookYaw, lookYaw)`. Assim a aeronave pode girar na órbita e a câmera fica parada.
4. Ao sair do assento, da terceira pessoa ou ao desligar `doorAim`: `ResetLimitAnglesOverride()` uma vez.

**Plano B (`flight.gun.doorCamMode = "YAW_ONLY"`, se a S4.2 mostrou a inclinação da câmera presa ao cano):** o passo 3 prende só o rumo (como o FOLLOW herdado). A inclinação da câmera fica com a vanilla, e a torre persegue o ponto do centro da tela na vertical (o mesmo que o `PitchToCameraTarget` da herdada faz, mas a 5 Hz pelo AER-12-T2, não por quadro).

## AER-12-T2 — Ponto mirado a 5 Hz

A cada `1 / gun.aimRefreshHz` s (padrão 0,2 s), e não por quadro (`D-47`: temporizadores de no máximo 5 Hz):

1. `ARC_AimPoint.ComputeInto(m_Aim, gun.maxRangeM, EPhysicsLayerPresets.Projectile)` a partir do centro da tela.
2. Descarta o acerto se `m_Aim.m_Vehicle` for a própria aeronave, se `m_HitEntity` tiver a aeronave como `GetRootParent()`, ou se `m_fDistance < 30` (mesma regra da órbita, `ARC_FlightModule`). Nesse caso usa a direção da câmera com a última distância válida (ou `maxRangeM` se não houver).
3. Guarda `m_vAimPoint` (mundo) e `m_fAimDist`.

Por quadro, só se usa o ponto guardado. Para a mira não ficar "aos saltos" entre duas leituras, o ponto guardado é **atualizado por quadro sem traçado**: a direção da câmera muda com o mouse a cada quadro, e o ponto do quadro é `câmera + direçãoAtual × m_fAimDist` (a distância da última leitura). O traçado de 5 Hz só corrige a distância. Como a distância ao chão muda devagar, o erro é pequeno e não acumula.

## AER-12-T3 — A torre persegue o ponto

Por quadro (só aritmética, sem traçado):

1. `base = GetBase(turret)` (técnica da herdada, `ARC_TurretAim.c:478`). Origem = `GetCurrentMuzzleTransform(m)[3]`; se falhar, a origem da entidade da torre.
2. `dir = base.VectorToLocal((m_vAimPoint − origem).Normalized())`; `wantYaw = Wrap180(dir.VectorToAngles()[0])`, `wantPitch = Wrap180(dir.VectorToAngles()[1])`.
3. `ClampToLimits` com `GetAimingLimits` (técnica da herdada, `ARC_TurretAim.c:437`).
4. Anda até lá com no máximo `gun.traverseDegS × dt` por eixo (como `m_fCmdYaw` da herdada).
5. `turret.SetAimingAngles(yawSign × cmdYaw × DEG2RAD, pitchSign × cmdPitch × DEG2RAD)`.
6. `CheckSigns` (técnica da herdada, `ARC_TurretAim.c:360`, a cada 0,5 s) corrige o sinal se a torre for para o lado oposto.
7. Se o ponto estiver fora dos limites da torre, o "+" do cano fica cinza (AER-07-T2), para o jogador entender que a arma não alcança.

**Mira fina (opcional, padrão ligado):** com Ctrl (`ARC_LegTurretFine`, a mesma ação da herdada, no mesmo contexto) a sensibilidade do mouse cai para 0,3. Ctrl não é uma tecla nova para a porta: já é a mira fina da herdada.

**Log** (Info, ao ligar e desligar; Debug a 2 Hz enquanto atira):

```
[ARC][AER] GunAim on seat=<i> camMode=<WORLD|YAW_ONLY> limits=<h0>..<h1>/<v0>..<v1>
[ARC][AER] GunAim off reason=<SEAT|FIRST_PERSON|CONFIG>
[ARC][AER] GunAim miss dist=<m> angle=<°> miss=<m> clamped=<0|1>
```

`miss` usa a mesma fórmula da E0 (AER-T7e): ângulo entre a direção do cano e a direção cano → ponto mirado. Mede o erro de apontar, não o da bala.

**Critério de aceite:** com o jogador atirando de uma porta em órbita (N), as linhas `GunAim miss` com `dist` entre 200 e 400 m e `clamped=0` têm `miss ≤ 10 m` em pelo menos 80% das amostras.

## AER-12-T4 — Guarda na mira herdada (só se a E0 mostrou `legacyTurret=1`)

Primeira linha de `ARC_TurretAim.GetTurret`, depois de obter o slot e antes do `return`:

```
TurretControllerComponent t = TurretControllerComponent.Cast(slot.GetController());
if (t && ARC_AerGunAim.IsOwning(t))
    return null;   // AER-12-T4 (D-63, D-75): a porta do helicóptero é do AER
return t;
```

`ARC_AerGunAim.IsOwning(t)` é estático e devolve `true` só quando a instância ativa do AER está mirando aquela torre (`doorAim` ligado, assento de porta, guarda da `D-61`). Assim:

- com `modules.aer = false`, `doorAim = false` ou fora do escopo do voo, a mira herdada continua funcionando na porta como hoje (Shift/Caps);
- em qualquer veículo de chão, nada muda.

A mudança é numa função herdada, então os **testes de ouro da EM 6, 7 e 12, contextos a e b** (`fase-1/EM-migracao-cld-ris.md`) são repetidos (RNF-07). O teste 3 da Fase 2 E5 e o passo 20 do roteiro da Fase 2 esperam Shift da herdada na porta: com a guarda, esses passos passam a valer só com `doorAim = false`. A nota já está no teste 3 da `fase-2/E5` e no passo 20 do roteiro da Fase 2.

Se a E0 mostrou `legacyTurret=0`, esta tarefa não existe e a mira herdada não é tocada.

## AER-07-T1 — Previsão de impacto (`ARC_ImpactPredictor`)

A cada `1 / gun.predictHz` s (padrão 0,2 s), com arma no assento (`PILOT_GUNS` ou `DOOR_GUN` com a retícula da porta ligada):

1. `wm.GetCurrentMuzzleTransform(m)`: origem `m[3]`, direção `m[2]` (eixo da frente; se a E0 mostrou outro eixo, usar o registrado).
2. `v = m[2] × speed0 × gun.speedScale + velocidadeDaAeronave`. `speed0` vem do `ARC_AerWeapons` (cache). Se `speed0 ≤ 0`, usa 800 m/s para balas e 600 m/s para foguetes e registra `Warn` uma vez.
3. Se `gun.windCoef > 0`: `v += vento × windCoef` (uma vez, não por passo).
4. Integra com passo `gun.predictStepSec`: `v += g·dt`, `p += v·dt`, até `|p − origem| > maxRangeM` ou até 200 passos.
5. Interseção com o chão: a cada passo, compara `p[1]` com `GetSurfaceY(p[0], p[2])` (e com `GetOceanBaseHeight()` se `IsOcean()`). Quando cruza, interpola entre os dois últimos pontos. Isso dá no máximo 200 `GetSurfaceY` a 5 Hz; com a medida da P11 (8 chamadas na casa de dezenas de µs), fica bem abaixo do teto. Se a P11 mostrou `GetSurfaceY` caro (> 5 µs cada), usar passo 0,1 s.
6. **Um** `TraceMove` por previsão, do penúltimo ponto ao ponto de impacto, para pegar prédios e veículos. Excluir a aeronave.
7. Guarda o resultado **no referencial da aeronave**: direção `dirLocal = heli.VectorToLocal(impacto − origem).Normalized()` e distância. Por quadro, o HUD reconstrói o ponto no mundo a partir da transformação atual da aeronave. Assim o "+" não treme entre duas previsões, mesmo com a aeronave girando.

**Plano B (`gun.useBallistic = false`, `R-32`):** os passos 2 a 5 são trocados pelo primeiro acerto do traçado em linha reta do cano até `maxRangeM`, e o HUD mostra "aprox." ao lado do "+".

**Log** (Info, uma vez por troca de arma):

```
[ARC][AER] Impact model=<BALLISTIC|STRAIGHT> weapon=<nome> speed0=<m/s> scale=<v> wind=<v>
```

E, com `logging.aer = "DEBUG"`, a 1 Hz: `Impact dist=<m> tof=<s> steps=<n> ms=<custo do passo>`.

## AER-07-T2 — Retícula (`ARC_GunHud`)

Mesma técnica do `ARC_FlightHud` (texto em `TextWidget`, `ROOT_SORT` 9500, `ProjWorldToScreen`). Só glifos ASCII, porque "◯" e "◆" não aparecem na fonte do jogo:

| Símbolo | Cor | Onde | Quando |
|---|---|---|---|
| `+` | amarelo `0xFFFFD040` | ponto de impacto previsto | assento do piloto com arma e `assists.impactReticlePilot`; porta com `assists.impactReticleDoorGuns` |
| `+` | cinza `0xFFB0B0B0` | mesmo ponto | ponto fora do alcance, atrás da câmera ou torre limitada |
| `aprox.` | amarelo, pequeno | ao lado do `+` | plano B (`useBallistic = false`) |

**Com o modo ataque** (`D-72`): o círculo vermelho "MIRA" e a cruz do nariz continuam. O "+" amarelo é desenhado por cima. Os três podem aparecer juntos: a cruz mostra o nariz, o círculo mostra para onde o jogador quer o nariz e o "+" mostra onde a arma acerta. Se o usuário achar poluído, `QT-24` decide (padrão: os três visíveis).

O `ARC_GunHud` é criado na primeira vez que o assento tem arma e destruído no `Shutdown` do módulo. Ele não depende de `AnyAssist` (as armas funcionam com as assistências de voo desligadas).

## AER-07-T3 — Retícula da porta (opcional)

`assists.impactReticleDoorGuns` (já existe, padrão `false`) liga a mesma previsão na porta. Com a mira da AER-12, o cano já aponta para o centro da tela; a retícula mostra a queda da bala, útil acima de 400 m. Padrão desligado para não poluir (`D-58`, mantido; `QT-18`).

## 3. Teclas

Nenhuma tecla nova (`D-64`). A mira da porta usa o mouse; Ctrl é a mira fina herdada.

## 4. Configuração

Usa `flight.gun.*` (E1). Nenhum campo novo.

## 5. Desempenho

| Parte | Frequência | Custo esperado |
|---|---|---|
| Câmera e torre da porta | por quadro | aritmética, ≤ 0,02 ms |
| Ponto mirado da porta | 5 Hz | 1 `TraceMove` |
| Previsão de impacto | 5 Hz | ≤ 200 `GetSurfaceY` + 1 `TraceMove` |
| Retícula | por quadro | 1 `ProjWorldToScreen` |

O tempo dos temporizadores entra no `Perf` do AER (a medição já cobre o `DoTick` inteiro). Teto: média ≤ 0,3 ms.

## 6. Chaves de localização

| Chave | pt_br | en |
|---|---|---|
| `aer.gun.approx` | aprox. | approx. |
| `aer.gun.outOfRange` | Fora do alcance da arma | Out of weapon arc |

`aer.gun.outOfRange` é usado por `ARC_Notify` só uma vez por assento, quando o ponto mirado fica fora dos limites da torre por mais de 1 s.

## 7. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | Porta do UH-1H, terceira pessoa, mexer o mouse | Câmera move; a arma vai para o centro da tela; `GunAim on` |
| 3 | Porta em órbita (N) atirando num alvo a ~300 m | Câmera não gira com a aeronave; `GunAim miss` ≤ 10 m em 80% |
| 4 | Mirar para dentro da aeronave | Arma para no limite; `+` cinza; aviso uma vez |
| 5 | Primeira pessoa na porta | Comportamento vanilla; `GunAim off reason=FIRST_PERSON` |
| 6 | `flight.gun.doorAim = false` | Mira herdada (Shift/Caps) na porta como antes |
| 7 | Testes de ouro EM 6, 7 e 12 (a e b) num BTR e num carro armado | Iguais ao aceite da EM |
| 8 | Piloto do Mi-8 armado em voo | `+` amarelo no chão; `Impact model=BALLISTIC` |
| 9 | Atirar foguetes em alvos a 200, 400 e 800 m | O foguete cai perto do `+` (o usuário confirma; o log da E0 mede) |
| 10 | Modo ataque + `+` | Cruz, círculo vermelho e `+` visíveis juntos |
| 11 | `assists.impactReticlePilot = false` | Sem `+` |
| 12 | `modules.aer = false` | Sem erro; mira herdada na porta |
| 13 | `Perf` com tudo ligado | Média ≤ 0,3 ms |

## 8. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E2 (mira da porta e retícula)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. Pilote o Mi-8 armado e veja o "+" amarelo no chão. Atire foguetes e veja se caem perto dele.
  2. Ligue o modo ataque (botão do meio) e veja se a tela fica clara com a cruz, o círculo e o "+".
  3. Ligue a órbita (N) e aperte U até a porta. Em terceira pessoa, mire com o mouse e atire.
     A câmera deve ficar parada mesmo com o helicóptero girando, e a arma deve apontar para o centro.
  4. Dirija um BTR e use Shift e Caps na torre, como sempre (a mira antiga não pode ter mudado).
Resultado esperado: como acima. Diga se a câmera da porta ficou confortável.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
