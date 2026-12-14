# E0 — Prova S4 e medições P10, P11 e P12

> **Objetivo:** responder, pelo log e sem pedir nada de especial ao usuário, as perguntas técnicas que decidem o desenho das armas e do terreno: como são os assentos de porta, se a mira herdada liga neles, para onde aponta a câmera da porta, quanto custa ler o terreno e se a previsão de impacto acerta.
> **Requisitos:** AER-T7 (prova da Fase 2.1). Alimenta AER-07, AER-12, AER-15 e AER-17.
> **Depende de:** Fase 2 E1 em diante já no código (o `ARC_FlightModule`, o `ARC_FlightProbe` e o `ARC_SeatSwitcher` existem). **Não depende da Fase 2 aprovada** (`D-74`): a sonda só age com `debugging.enabled`, e o `tools/jogar.bat` liga a depuração com `-arcDebug`.
> **Saída:** a tabela de resultados da §6 preenchida no "Registro de implementação", e os campos de configuração da §5 com os valores medidos. Nenhuma funcionalidade nova para o jogador.

---

## 1. Por que esta etapa existe

A sabatina 5 deixou quatro perguntas que a documentação não responde (`D-62`, `D-63`, `R-31`, `R-32`):

- **P10:** uma ação `ARC_` lê o movimento do mouse quando ele está desligado do cíclico? O voo manual estabilizado (AER-17) depende disso.
- **P11:** quanto custam `GetSurfaceY` e um `TraceMove` de 300 m? O desvio de terreno (AER-15) depende disso.
- **P12:** como é cada assento de porta do UH-1H e do Mi-8 (tipo de slot, controlador, torre anexada, câmera)? A mira da porta (AER-12) depende disso.
- **S4:** a mira herdada (`ARC_TurretAim`) liga sozinha na porta? A câmera da porta segue o cano? A previsão de impacto por script acerta a 200, 400 e 800 m? A retícula de impacto (AER-07) depende disso.

O código das medições P11 e P12 já existe no `ARC_FlightProbe` da Fase 2, mas os resultados nunca foram anotados. A P10 já foi aprovada na prática: o usuário voa desde 12/12 com o mouse desligado do cíclico, e as ações `ARC_AerMouseX` e `ARC_AerMouseY` movem a câmera. Falta só registrar a linha de log.

**Como o usuário participa:** ele joga normalmente com `tools/jogar.bat`. Basta que, numa mesma sessão, ele pilote um helicóptero armado, troque de assento com U até a porta e atire um pouco de cada assento. A sonda escreve tudo no log. Não há tecla nova nem modo de sonda para escolher.

## 2. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_AerProbe21.c` | **Novo.** Sonda passiva da Fase 2.1 (`AER-T7`). Só age com `ARC_Runtime.GetConfig().debugging.enabled`. Apagado na E8, exceto o que for aproveitado (veja §7). |
| `Flight/ARC_FlightProbe.c` | `MeasureCosts()` e `LogSeats(IEntity)` passam de `protected static` para `static` (públicos), para a sonda nova chamá-los. Nenhuma outra mudança. |
| `Flight/ARC_FlightModule.c` | Duas chamadas, as duas dentro de `if (debugging.enabled)`: `ARC_AerProbe21.Tick(vehicle, player, dt)` no começo do `DoTick`, logo depois do teste do veículo com `VehicleHelicopterSimulation`, e `ARC_AerProbe21.Reset()` no `Shutdown`. |
| `Config/ARC_CfgFlight.c` | Nada nesta etapa. Os campos que recebem os valores medidos nascem na E1 (`flight.gun.*`, `flight.terrain.*`). |

Nenhum `modded` novo. Nenhuma ação de entrada nova.

## 3. API usada

Já verificada no mod (apêndice A ou código que compila): `BaseCompartmentManagerComponent.GetCompartments`, `BaseCompartmentSlot.GetController`, `GetAttachedTurret`, `GetOccupant`, `TurretCompartmentSlot`, `TurretControllerComponent.GetTurretComponent`, `SCR_MuzzleEffectComponent.GetOnWeaponFired()` com a assinatura `(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)` (apêndice A §16), `BaseWorld.GetSurfaceY`, `GetOceanBaseHeight`, `TraceMove`, `TraceParam`, `System.GetTickCount`, `ARC_AimPoint.ComputeInto`.

Nomes novos, **vistos na doc online (versão a confirmar com `python tools/vanilla.py find <nome>` ou no compilador)**:

| Classe | Membro | Uso aqui |
|---|---|---|
| `BaseWeaponManagerComponent` | `GetCurrentWeapon()`, `GetWeapons(out notnull array<BaseWeaponComponent>)` | Arma atual do assento |
| `BaseWeaponComponent` | `GetInitialProjectileSpeed()` (também no apêndice A §16, visto no vanilla), `GetCurrentMuzzle()`, `GetWeaponType()` | Velocidade inicial para o modelo balístico |
| `TurretControllerComponent` | `GetCanAimOnlyInADS()`, `GetUseVehicleCamera()`, `IsWeaponADS()` | Campos extras da P12 |
| `BaseWeatherManagerEntity` | `GetWindSpeed()`, `GetWindDirection()` | Vento no momento do tiro (só registrado) |

`TurretControllerComponent.GetWeaponManager()` e `BaseWeaponManagerComponent.GetCurrentMuzzleTransform(vector[4])` **já compilam no mod**: são usados pela mira herdada em `Legacy/ARC_TurretAim.c:404-406` (`PitchToCameraTarget`). `TurretControllerComponent.SetAimingAngles` recebe **radianos** (`ARC_TurretAim.c:233`).

Se o compilador recusar um desses nomes, ajuste a chamada, registre a divergência no "Registro de implementação" e anote para o apêndice A. Se `GetCurrentMuzzleTransform` devolver `false` no assento do piloto, use a transformação da entidade da arma (`weapon.GetOwner().GetTransform`) e registre que a direção do cano é aproximada.

Para achar o gerenciador de armas do assento:

1. Porta: `TurretControllerComponent.Cast(slot.GetController()).GetWeaponManager()`.
2. Piloto: `HelicopterControllerComponent.GetWeaponManager()` (herdado de `BaseVehicleControllerComponent.GetWeaponManager()`, apêndice A §16, visto no vanilla e ainda não compilado no mod), pegando o controlador como a sessão da Fase 2 já faz (`ARC_HeliSession.GetController()`). Se for nulo, `vehicle.FindComponent(BaseWeaponManagerComponent)`; se ainda for nulo, procurar nos filhos com `GetChildren`/`GetSibling` até 2 níveis. Registrar qual caminho achou (`wmPath=controller|vehicle|child|none`).

## 4. Tarefas

## AER-T7a — P12 ampliada: uma linha por assento

Quando o jogador entra em qualquer assento de um veículo com `VehicleHelicopterSimulation` (troca de `GetCompartment()` do jogador, vista no `Tick`), a sonda chama `ARC_FlightProbe.LogSeats(vehicle)` uma vez por veículo por sessão. Em seguida escreve, para cada slot que tem controlador de torre, uma linha extra:

```
[ARC][AER] Probe21 P12x <prefab> seat <i> canAimOnlyADS=<b> useVehicleCam=<b> wm=<classe|null> weapons=<n> speed0=<m/s>
```

E, para o assento do piloto, uma linha com o caminho do gerenciador:

```
[ARC][AER] Probe21 P12p <prefab> wmPath=<controller|vehicle|child|none> weapons=<n> speed0=<m/s> type=<EWeaponType>
```

**Critério:** pelo menos uma linha `P12` e uma `P12x` para o Mi-8 armado e para o UH-1H armado (os prefabs que a loja vende). Sem critério de aprovação: o resultado só escolhe o caminho da E2.

## AER-T7b — S4.1: a mira herdada liga na porta?

Enquanto o jogador estiver num assento de porta, a cada 1 s:

```
[ARC][AER] Probe21 S4 door seat=<i> legacyTurret=<0|1> thirdPerson=<0|1>
```

`legacyTurret` repete o teste do `ARC_TurretAim.GetTurret` (`Legacy/ARC_TurretAim.c:492-512`, método `protected`, então a sonda copia as quatro condições em vez de chamá-lo): personagem em veículo, terceira pessoa (`IsInThirdPersonView`), slot do compartimento e `TurretControllerComponent.Cast(slot.GetController()) != null`. Esse método não olha a classe do veículo, então, se a P12 mostrar `controller=TurretControllerComponent` na porta, a resposta já é `1`. `legacyMode` não é lido (o campo é `protected`); a linha mostra só `legacyTurret`.

**Critério de leitura:** se aparecer `legacyTurret=1`, a mira herdada liga na porta, e a guarda de uma linha da E2 (`AER-12-T4`) é obrigatória. Se aparecer `legacyTurret=0` em todos os assentos de porta, a porta não é torre para a mira herdada, a guarda não entra e o `ARC_AerGunAim` precisa achar a arma pelo caminho do piloto (gerenciador no veículo) e registrar o desvio.

## AER-T7c — S4.2: a câmera da porta segue o cano?

Enquanto o jogador estiver na porta em terceira pessoa, a cada 0,5 s, com o mouse parado e com o mouse em movimento:

```
[ARC][AER] Probe21 S4 cam camYaw=<°> camPitch=<°> barrelYaw=<°> barrelPitch=<°> diffYaw=<°> diffPitch=<°>
```

`cam*` vem de `GetGame().GetWorld().GetCurrentCamera(cam)`, como na mira herdada (`ARC_TurretAim.c:387`). `barrel*` vem de `GetCurrentMuzzleTransform` do gerenciador da torre. Ângulos no referencial do mundo.

**Critério de leitura:** se `diffPitch` ficar abaixo de 1° com o mouse mexendo, a inclinação da câmera está presa ao cano. Nesse caso a E2 usa o plano B da `AER-12-T2` (prender só o rumo, como o FOLLOW herdado). Se a diferença variar livremente, vale o plano A (câmera estável no mundo, técnica CAMLOCK).

## AER-T7d — S4.3: a previsão de impacto acerta?

Em qualquer assento com arma (piloto ou porta), assina `GetOnWeaponFired` do `SCR_MuzzleEffectComponent` do cano atual. Se o cano não tiver esse componente, registra uma vez `Probe21 S4 noMuzzleFx seat=<i>` e passa ao critério geométrico (AER-T7e).

A cada tiro, **no máximo um tiro rastreado a cada 2 s** (os outros são ignorados):

1. Guarda a matriz do cano (`GetCurrentMuzzleTransform`), a velocidade da aeronave (`Physics.GetVelocity`), `speed0` e o vento.
2. Calcula a **previsão** com o mesmo modelo da E2 (`ARC_ImpactPredictor`, que nasce aqui como função estática e é reaproveitado): passo de 0,05 s, `v += g·dt` com `g = (0, -9,81, 0)`, `p += v·dt`, até cruzar o terreno (`GetSurfaceY`) ou passar de `gun.maxRangeM` (1500 m). Velocidade inicial = direção do cano × `speed0` × `speedScale` + velocidade da aeronave. `speedScale` começa em 1. Vento com coeficiente 0.
3. Calcula também a **previsão em linha reta** (sem gravidade, só para comparar): primeiro ponto do traçado do cano até 1500 m.
4. Se `projectileEntity` não for nulo, segue a entidade **só na depuração**, por quadro, guardando a última posição válida. Quando a entidade some (ou após 6 s), faz **um** `TraceMove` do último ponto na direção do último deslocamento, por até 50 m, para achar o impacto.
5. Escreve:

```
[ARC][AER] Probe21 S4 shot seat=<i> weapon=<nome> dist=<m> err=<m> errStraight=<m> tof=<s> vAir=<km/h> wind=<m/s>
```

`dist` é a distância do cano ao impacto real. `err` é a distância entre o impacto previsto e o real. `errStraight` é a mesma distância para a previsão em linha reta.

**Critério de aprovação (modelo balístico):** em pelo menos 3 tiros em cada faixa (200 ± 50, 400 ± 80 e 800 ± 150 m), `err ≤ max(5 m, 2% de dist)`.

- Se passar: a AER-07 usa o modelo com `speedScale = 1`.
- Se falhar com erro sistemático (o impacto real sempre antes ou depois do previsto, na mesma direção): o implementador ajusta `speedScale` (faixa 0,5–1,2) e, se o vento estiver acima de 3 m/s nos tiros ruins, `windCoef` (faixa 0–1), até passar. Registra os valores. Eles viram o padrão de `flight.gun.speedScale` e `flight.gun.windCoef` na E1.
- Se falhar sem padrão: **plano B** da AER-07 (`R-32`): a retícula mostra a linha reta do cano, com o texto "aprox." ao lado, e a especificação registra o desvio.

## AER-T7e — S4.4: erro geométrico da porta (balas que não viram entidade)

As metralhadoras podem disparar balas sem entidade (`projectileEntity` nulo). Nesse caso não há impacto real para comparar. Mede-se o que importa para a AER-12: **para onde o cano aponta comparado com o ponto que o jogador mira**.

Durante o tiro da porta, a cada 0,5 s:

```
[ARC][AER] Probe21 S4 aim dist=<m> angle=<°> miss=<m>
```

`dist` é a distância até o ponto mirado (`ARC_AimPoint.ComputeInto` pelo centro da tela, descartando a própria aeronave). `angle` é o ângulo entre a direção do cano e a direção cano → ponto mirado. `miss = dist · sen(angle)`.

Nesta etapa a mira nova ainda não existe, então os números só mostram o erro da mira herdada ou da vanilla. O mesmo log é reaproveitado na E2 (`GunAim miss`), com o critério `miss ≤ 10 m a 300 m`.

## AER-T7f — P11: custo do terreno e do traçado

Na primeira vez em cada sessão em que o jogador está no assento do piloto e a aeronave está no ar (`AGL > 20 m`), chama `ARC_FlightProbe.MeasureCosts()` **uma vez**. Isso trava o jogo por alguns milissegundos uma vez só, e só com depuração.

**Critério de leitura:**

| Resultado | Decisão para a E5 |
|---|---|
| 8 `GetSurfaceY` ≤ 40 µs por lote | Varredura de 8 amostras a 5 Hz (padrão) |
| 8 `GetSurfaceY` > 40 µs | 6 amostras a 4 Hz |
| `TraceMove` de 300 m ≤ 150 µs | `flight.terrain.useTrace = true` permitido: um traçado a cada 0,2 s, folga extra de 10 m |
| `TraceMove` > 150 µs | `useTrace = false` (padrão de segurança): só `GetSurfaceY`, folga extra de 25 m |

O critério de 150 µs a 5 Hz dá 0,75 ms por segundo, menos de 0,02 ms por quadro a 60 fps, dentro do teto da `D-47`.

## AER-T7g — P10: registro

A P10 é lida do log de afinação que já existe (`logging.aer = "DEBUG"`): a linha `Tune ... mouse=<x>,<y> lockedCam=1` com valores diferentes de zero enquanto o jogador move o mouse no voo pela câmera. A sonda nova não precisa fazer nada. Se o usuário não usou o nível DEBUG, a sonda escreve uma vez por sessão, ao primeiro valor não nulo de `ARC_AerMouseX` com `lockedCam=1`:

```
[ARC][AER] Probe21 P10 mouse read with aircraft mouse off: x=<v> y=<v>
```

**Critério:** essa linha aparece. Se não aparecer depois de 2 min de voo pela câmera, a E4 usa o plano B da `D-65` (câmera presa com laço de atitude, veja `E4` §6).

## 5. Valores que esta etapa entrega para a E1

| Campo (nasce na E1) | Padrão se a medida não sair | Vem de |
|---|---|---|
| `flight.gun.speedScale` | 1,0 | AER-T7d |
| `flight.gun.windCoef` | 0,0 | AER-T7d |
| `flight.gun.useBallistic` | `true` | AER-T7d (`false` no plano B) |
| `flight.gun.doorCamMode` | `"WORLD"` | AER-T7c (`"YAW_ONLY"` no plano B) |
| `flight.terrain.samples` | 8 | AER-T7f |
| `flight.terrain.useTrace` | `false` | AER-T7f |
| Guarda no `ARC_TurretAim` | entra | AER-T7b |

## 6. Testes

| # | Teste | Esperado (no log) |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | Jogar sem `-arcDebug` | Nenhuma linha `Probe21` |
| 3 | Entrar no Mi-8 armado e no UH-1H armado | Linhas `Probe P12` e `Probe21 P12x`/`P12p` para os dois |
| 4 | Ir à porta (U) em terceira pessoa e mexer o mouse | Linhas `S4 door` e `S4 cam` |
| 5 | Atirar foguetes do piloto em alvos a 200, 400 e 800 m | Pelo menos 3 linhas `S4 shot` por faixa, ou `noMuzzleFx` |
| 6 | Atirar com a porta | Linhas `S4 aim` (e `S4 shot` se a bala virar entidade) |
| 7 | Voar acima de 20 m | Uma linha de cada `Probe P11 ...` por sessão |
| 8 | Voar 2 min no voo pela câmera | `Tune ... mouse=` não nulo ou `Probe21 P10` |
| 9 | Sair do veículo e entrar de novo | Nenhum erro; P12 não se repete para o mesmo prefab |
| 10 | Uma sessão inteira | `Perf` do AER sem salto (a sonda não roda fora da depuração) |

## 7. O que fica depois da E0

- `ARC_ImpactPredictor` (função de previsão) é reaproveitado na E2.
- O log `S4 aim` vira o log `GunAim miss` da E2.
- O resto do `ARC_AerProbe21.c` é apagado na E8, junto com o `ARC_FlightProbe.c` se a Fase 2 já o tiver apagado.

## 8. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E0 (prova S4 e medições)
Pré-condição: build compilado com RESULTADO: OK; jogar com tools/jogar.bat (liga -arcDebug).
Passos (jogue do seu jeito; a ordem não importa):
  1. Numa escaramuça, compre o "Mi-8 armado" e decole.
  2. Atire foguetes em alvos perto (uns 200 m), médios (400 m) e longe (800 m). Uns 3 de cada.
  3. Aperte U até a porta. Em terceira pessoa, mexa o mouse e atire um pouco.
  4. Repita o passo 3 com o "UH-1H armado".
Resultado esperado: nada muda no jogo. O agente lê o log depois.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa, com a tabela abaixo)*

| Medida | Valor lido | Decisão |
|---|---|---|
| P10 | | |
| P11 (1, 8, 32 `GetSurfaceY`; `TraceMove`) | | |
| P12 (por assento, os dois prefabs) | | |
| S4.1 mira herdada na porta | | |
| S4.2 câmera da porta | | |
| S4.3 erro a 200, 400 e 800 m | | |
| S4.4 erro geométrico da porta | | |
