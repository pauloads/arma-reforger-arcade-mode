# E1 — Árbitro de intenções e base das armas

> **Objetivo:** preparar o terreno para as etapas seguintes sem mudar o voo que o usuário já aprovou: um árbitro que diz qual intenção manda em cada eixo, um leitor de armas e gatilho para cada assento, os campos de configuração e as chaves do F11.
> **Requisitos:** AER-T8 (árbitro, `D-65`), AER-T9 (armas e gatilho), AER-T10 (configuração), PRG-04-T5 (itens novos no F11).
> **Depende de:** E0 com o "Registro de implementação" preenchido. **Fase 2 aprovada pelo usuário** (`D-59`).
> **Saída:** o jogo voa exatamente como na Fase 2 (regressão zero), com o árbitro escrevendo `Arbiter mode ...` no log, o leitor escrevendo `Weapons seat=...` e o F11 mostrando 4 itens novos.

---

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_FlightArbiter.c` | **Novo.** `ARC_FlightArbiter`: escolhe o modo do quadro a partir das intenções; diz o que cancela o quê. |
| `Flight/ARC_AerWeapons.c` | **Novo.** `ARC_AerWeapons`: tipo de assento, gerenciador de armas, arma atual, gatilho, guarda da `D-61`. |
| `Flight/ARC_FlightGuidance.c` | Novos valores em `ARC_EFlightMode`: `FLY_TO` (E6) e `STABILIZED` (E4), no fim do enum. O `Step` passa a receber o modo escolhido pelo árbitro em vez de decidir a prioridade sozinho (veja AER-T8). |
| `Flight/ARC_HeliActuator.c` | `ARC_HeliTarget` ganha `m_bAttitudeHold` (bool) e `m_fRollHold` (graus). Reaproveita `m_fPitchHold`. O atuador ainda não usa os campos novos (E4). |
| `Flight/ARC_FlightModule.c` | Cria e chama o árbitro e o leitor de armas. Ordem no `DoTick` na §3. |
| `Config/ARC_CfgFlight.c` | Novos subobjetos `gun`, `aimAssist`, `manual`, `terrain`, `flyTo`, `combat` (§4). |
| `Config/ARC_Settings.c` | Quatro assistências novas em `ARC_Assists` (§5). |
| `UI/ARC_AssistsPage.c` | 4 linhas novas; `ITEM_COUNT` 17 → 21; altura do painel (§5). |
| `Core/ARC_LocTable.c` | Chaves novas (§7). |

## 2. API

Nenhuma chamada de engine nova além das da E0. A leitura do gatilho usa `InputManager.GetActionValue(nome)`, já usada pelo mod. O nome da ação vanilla de tiro **não está verificado**: o implementador roda `python tools/vanilla.py grep "Fire" --glob "*chimeraInputCommon*" --limit 40` e escolhe a ação de tiro dos contextos de veículo e de torre (o nome provável contém `Fire`, por exemplo `TurretFire` ou `CharacterFire`; **não usar sem ver no arquivo**). Registra o nome achado.

## AER-T8 — Árbitro de intenções (`D-65`)

Hoje a prioridade dos modos está espalhada no `ARC_FlightGuidance.Step` (órbita > pouso automático > piloto automático > chão > rumo e velocidade > HOVER > vertical > pouso > piso). A Fase 2.1 acrescenta dois modos e três filtros. Para não espalhar mais, a escolha vai para um lugar só.

### Desenho

```
class ARC_FlightArbiter
{
    ARC_EFlightMode m_eMode;        // modo escolhido no quadro
    ARC_EFlightMode m_eLastMode;    // para o log de troca
    ARC_EFlightMode Choose(ARC_FlightGuidance g, ARC_FlightIntent intent, ARC_Assists a, bool pilot);
    void Cancel(ARC_EFlightMode special, string reason);    // registra e chama o Stop do modo
    bool PlayerCommand(ARC_FlightIntent intent);            // houve comando de movimento neste quadro
}
```

**Tabela de prioridade** (a primeira linha que valer decide o modo):

| Ordem | Camada | Modo | Condição |
|---|---|---|---|
| 0 | Especial | `AUTOROTATE` | descida controlada ativa; Fase 5 (`D-122`); nenhum efeito até lá |
| 1 | Especial | `AUTOLAND` | pouso automático ativo |
| 2 | Especial | `LANDING` | pouso assistido ativo |
| 3 | Especial | `FLY_TO` | voo até ponto ativo (E6) |
| 4 | Especial | `ORBIT` | órbita ativa |
| 5 | Especial | `LEVEL` | piloto automático reto e nivelado ativo |
| 6 | Trava | `HOVER_LOCK` / `ALT_LOCK` | trava ativa (ela continua sendo combinada com o estilo, como hoje) |
| 7 | Estilo base | `ATTACK` | modo ataque ligado (`D-72`) |
| 8 | Estilo base | `STABILIZED` | assistência `flightManual` ligada e jogador no assento do piloto (E4) |
| 9 | Estilo base | `MANUAL` | assistência `flightCamera` ligada |
| 10 | — | `NONE` | nada ligado: voo vanilla |

`STABILIZED` vence `MANUAL` quando as duas assistências estão ligadas (`D-78`). O modo ataque continua alternado pelo clique do meio e vale nos dois estilos (`D-72`).

**Regra de cancelamento** (o comando do jogador sempre cancela o automático, `D-65`):

| Especial ativo | Cancela com | Não cancela com |
|---|---|---|
| `FLY_TO` | W/S, A/D, Q/E, Shift/Ctrl do coletivo, H, N curto, J, mouse forte no `STABILIZED` (acima de `flight.mouseTakeover`) | mouse no voo pela câmera (move só a câmera), `.`/`,` (mudam a altura de cruzeiro) |
| `ORBIT`, `LEVEL`, `AUTOLAND`, `LANDING` | o que já cancela hoje (sem mudança) | — |
| `AUTOROTATE` (Fase 5, `D-122`) | nenhum comando | todos; termina no toque ou com a aeronave destruída |

`PlayerCommand` lê os mesmos campos do `ARC_FlightIntent` que a Fase 2 já usa (`m_fFwdIn`, `m_fLatIn`, `m_fStrafeIn`, `m_fClimbIn`, `m_fPlayerCyclic`).

**Filtros depois da escolha** (`D-76`; ordem fixa, cada um só age se a sua assistência estiver ligada):

1. Antes do guia: viés de rumo da atração nas armas fixas (AER-13, E3) soma no rumo pedido.
2. Guia (`ARC_FlightGuidance.Step` com o modo escolhido) produz o `ARC_HeliTarget`.
3. Depois do guia: piso de velocidade vertical do terreno (AER-15, E5): `t.m_fVSpeed = max(t.m_fVSpeed, floorVs)`.
4. Depois do guia: modificador de combate (AER-16, E7).
5. Atuador.

**Modos ainda vazios.** Nesta etapa, `FLY_TO` nunca é escolhido (nada o liga) e `STABILIZED` cai no mesmo trecho do `MANUAL` dentro do `switch`, com um comentário `// E4`. Assim ligar `flightManual` no F11 antes da E4 não quebra nada.

**Migração sem regressão.** O `Step` atual decide a prioridade com uma cadeia de `if`. A tarefa troca a cadeia por um `switch (mode)` que chama os mesmos trechos, na mesma ordem. Nenhum ganho, limite ou cálculo muda. O caso "aeronave no chão" continua dentro do modo (não é um modo próprio).

**Log** (Info, só na troca):

```
[ARC][AER] Arbiter mode <ANTERIOR> -> <NOVO> reason=<CMD|KEY|ASSIST_OFF|ARRIVED|SEAT>
```

**Critério de aceite:** numa sessão de voo com órbita, trava, ataque e pouso automático, o log mostra as trocas, e o comportamento é o mesmo da Fase 2 (o usuário não nota diferença). Nenhum `Arbiter` repetido no mesmo quadro.

## AER-T9 — Leitor de armas e gatilho (`ARC_AerWeapons`)

```
enum ARC_EAerSeat { NONE, PILOT_GUNS, DOOR_GUN }

class ARC_AerWeapons
{
    ARC_EAerSeat m_eSeat;
    TurretControllerComponent m_Turret;       // só na porta
    BaseWeaponManagerComponent m_Wm;          // do piloto ou da torre
    BaseWeaponComponent m_Weapon;             // arma atual
    float m_fSpeed0;                          // GetInitialProjectileSpeed, cacheado
    bool m_bTrigger;                          // gatilho apertado neste quadro
    float m_fSinceShot;                       // segundos desde o último tiro visto

    void Update(IEntity vehicle, IEntity player, InputManager im, float dt);
    static bool IsAircraftWeaponSeat(BaseCompartmentSlot slot);   // guarda da D-61
}
```

**Tipo de assento** (refeito só quando o compartimento do jogador muda; nada disso roda por quadro):

1. Se o slot do jogador é o do piloto (`PilotCompartmentSlot`) e o veículo tem gerenciador de armas pelo caminho registrado na E0 (`wmPath`; o preferido é `ctrl.GetWeaponManager()`, apêndice A §16) com pelo menos uma arma: `PILOT_GUNS`.
2. Se o slot tem `TurretControllerComponent` como controlador (P12) e o veículo tem `HelicopterControllerComponent`: `DOOR_GUN`.
3. Senão: `NONE`.

**Guarda da `D-61`** (um lugar só, usado pela E2 e pela E3):

```
static bool IsAircraftWeaponSeat(BaseCompartmentSlot slot)
{
    if (!slot) return false;
    IEntity owner = slot.GetOwner();     // nome já usado no mod; confirmar na compilação
    if (!owner || !owner.FindComponent(HelicopterControllerComponent)) return false;
    return TurretControllerComponent.Cast(slot.GetController()) != null || <slot é o do piloto>;
}
```

`slot.GetOwner()` já é usado no `ARC_SeatSwitcher.c:30`. O teste "slot do piloto" é `PilotCompartmentSlot.Cast(slot) != null`, como no `ARC_SeatSwitcher.NextSeat`.

**Gatilho.** Plano A: `im.GetActionValue(<ação de tiro achada>) > 0.5` no contexto ativo. Plano B (se a ação não for legível no assento do piloto, `R-37`): assinar `GetOnWeaponFired` do cano atual (mesma técnica da E0) e considerar o gatilho apertado se houve tiro nos últimos `gun.triggerHoldSec` (0,3 s). O implementador testa o plano A pelo log (linha abaixo) e passa ao B se `trigger=1` nunca aparecer atirando.

**Log** (Info, na troca de assento):

```
[ARC][AER] Weapons seat=<PILOT_GUNS|DOOR_GUN|NONE> weapon=<nome|null> speed0=<m/s> trigger=<ACTION:nome|FIRED_EVENT>
```

E, com `logging.aer = "DEBUG"`, a 1 Hz enquanto houver arma: `Weapons trigger=<0|1> sinceShot=<s>`.

**Onde roda.** No `DoTick`, depois do teste do veículo com `VehicleHelicopterSimulation`, do teste de destruído e do `InScope`, e **antes** do teste `AnyAssist`. Assim a mira da porta e a retícula funcionam mesmo com as assistências de voo desligadas. O `Update` só lê o gatilho por quadro (um `GetActionValue`); o resto é refeito na troca de assento.

## AER-T10 — Configuração

Novos subobjetos em `ARC_CfgFlight`. Todos validados com `ARC_CfgCheck.ClampF` no `Validate`, como os campos atuais. O nome `flyTo` evita `goto`, que pode ser palavra reservada do Enforce Script.

### `flight.gun` (AER-12, AER-07)

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `doorAim` | `true` | — | Liga a mira em terceira pessoa na porta (AER-12, `QT-17`) |
| `doorCamMode` | `"WORLD"` | `WORLD` \| `YAW_ONLY` | Plano A ou plano B da câmera da porta (E0, AER-T7c) |
| `traverseDegS` | 90 | 20–360 | Velocidade máxima com que a torre persegue o ponto mirado |
| `aimRefreshHz` | 5 | 2–5 | Atualização do ponto mirado da porta (teto de 5 Hz da `D-47`) |
| `maxRangeM` | 1500 | 300–3000 | Alcance da previsão e do ponto mirado |
| `useBallistic` | `true` | — | `false` = retícula em linha reta com "aprox." (plano B, `R-32`) |
| `speedScale` | 1,0 | 0,5–1,2 | Ajuste da velocidade inicial (medido na E0) |
| `windCoef` | 0,0 | 0–1 | Peso do vento na previsão (medido na E0) |
| `predictHz` | 5 | 2–5 | Atualização da previsão de impacto (teto de 5 Hz da `D-47`) |
| `predictStepSec` | 0,05 | 0,02–0,2 | Passo da integração |
| `triggerHoldSec` | 0,3 | 0,1–1 | Janela do gatilho pelo evento de tiro (plano B) |

### `flight.aimAssist` (AER-13)

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `coneDeg` | 3 | 1–8 | Ângulo máximo entre a mira e o alvo para atrair |
| `rangeM` | 800 | 200–1500 | Distância máxima do alvo |
| `strength` | 0,35 | 0–1 | Força da atração na porta (`QT-26`) |
| `fixedMaxDeg` | 2,5 | 0–3 | Viés máximo de rumo nas armas fixas (`D-61`: no máximo 3°) |
| `yieldMouse` | 2 | 0,5–10 | Movimento do mouse acima do qual a atração cede no quadro |
| `scanHz` | 5 | 1–5 | Busca de alvos (`D-61`: 5 Hz) |
| `maxScanned` | 80 | 10–200 | Membros examinados por busca |
| `maxLosTraces` | 4 | 0–8 | Traçados de visibilidade por busca |

### `flight.manual` (AER-17)

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `maxPitchDeg` | 30 | 10–45 | Inclinação máxima com o manche no fim |
| `maxRollDeg` | 45 | 15–60 | Rolagem máxima (`D-79`: 45, não 60 como no voo pela câmera) |
| `stickGain` | 0,004 | 0,001–0,02 | Quanto um ponto de mouse move o manche virtual |
| `returnSec` | 0,6 | 0,1–3 | Tempo para o manche voltar ao centro sem mouse |
| `invertY` | `false` | — | Mouse para a frente inclina para baixo (`false`) ou o contrário (`QT-22`) |
| `autoBrake` | `true` | — | Ao centralizar, freia até pairar (`QT-21`) |
| `brakeAfterSec` | 0,8 | 0–3 | Tempo com o manche no centro antes de frear |
| `pedalRateDegS` | 45 | 10–90 | Taxa de guinada com A/D (e Q/E) |
| `climbMs` | 6 | 2–10 | Velocidade vertical com W/S no fim |
| `freeLookHold` | `true` | — | Alt solta a cabeça; sem Alt a câmera olha para a frente |

### `flight.terrain` (AER-15)

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `scanHz` | 5 | 2–10 | Varredura do terreno à frente |
| `samples` | 8 | 4–16 | Amostras por varredura (E0, P11) |
| `lookAheadSec` | 8 | 3–15 | Distância à frente = velocidade × este tempo |
| `minLookM` | 50 | 20–200 | Primeira amostra |
| `maxLookM` | 400 | 100–1000 | Última amostra |
| `clearanceExtraM` | 25 | 0–100 | Folga acima de `minCruiseAglM` sem traçado (árvores, prédios) |
| `useTrace` | `false` | — | Um `TraceMove` a cada 0,2 s (E0, P11) |
| `traceExtraM` | 10 | 0–50 | Folga extra com traçado |
| `minSpeedKmh` | 30 | 0–100 | Abaixo disso, o desvio não age |
| `inAutopilot` | `true` | — | Vale também em `LEVEL` e `ORBIT` (`QT-23`) |

### `flight.flyTo` (AER-14)

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `cruiseAglM` | 100 | 30–500 | Altura de cruzeiro sobre o terreno (`QT-25`) |
| `cruiseAglStepM` | 25 | 5–100 | Passo de `.`/`,` |
| `cruiseSpeedKmh` | 150 | 60–250 | Velocidade de cruzeiro (`QT-25`) |
| `brakeDistM` | 400 | 100–1500 | Começa a frear a esta distância |
| `arriveRadiusM` | 40 | 10–200 | Chegou |
| `arrival` | `"HOVER"` | `HOVER` \| `ORBIT` \| `LAND` | O que faz ao chegar (`QT-15a`) |
| `holdSec` | 0,6 | 0,3–2 | Tempo segurando N para ligar (`QT-19`) |
| `key` | `"HOLD_N"` | `HOLD_N` \| `K` | Tecla do voo até ponto (`QT-19`) |
| `maxDistM` | 8000 | 500–20000 | Marcador mais longe que isso é recusado |

### `flight.combat` (AER-16)

| Chave | Padrão | Faixa | Uso |
|---|---|---|---|
| `style` | `"STABLE"` | `STABLE` \| `HOVER` \| `OFF` | Plataforma estável, pairar armado ou nada (`QT-15b`) |
| `attitudeRateDegS` | 15 | 5–60 | Taxa máxima de mudança de atitude enquanto atira |
| `releaseSec` | 1,0 | 0,2–3 | Tempo depois do último tiro para voltar ao normal |
| `orbitRadialGainScale` | 0,5 | 0,1–1 | Redução do ganho radial da órbita enquanto atira |

**Critério de aceite:** com um `config.json` sem nenhum desses campos, o log mostra `Config flight ... ok` e os padrões; com um valor fora da faixa, um `Warn` de `ARC_CfgCheck` com o valor corrigido.

## PRG-04-T5 — Itens novos no F11

Quatro assistências novas em `ARC_Assists` (`settings.json`, por jogador):

| Chave | Padrão | Requisito | Rótulo (chave `ARC_Loc`) |
|---|---|---|---|
| `aimAssistAir` | `true` | AER-13 | `assist.aimAssistAir` |
| `terrainAvoid` | `true` | AER-15 | `assist.terrainAvoid` |
| `combatStab` | `true` | AER-16 | `assist.combatStab` |
| `flightManual` | `false` | AER-17 | `assist.flightManual` (`QT-20`) |

A AER-12 e a AER-14 não têm chave no F11: a mira da porta liga pelo `flight.gun.doorAim` (é uma forma de mirar, não uma ajuda) e o voo até ponto só age quando o jogador pede. A AER-07 já tem `impactReticlePilot` e `impactReticleDoorGuns`.

**Página F11 (`ARC_AssistsPage`):**

- `ITEM_COUNT` 17 → 21. Os 4 itens novos entram no fim do grupo de voo, nesta ordem: `flightManual`, `terrainAvoid`, `combatStab`, `aimAssistAir`.
- Altura: com 21 linhas de 40 a partir de `TOP` 70, a página passa de 840. Usar `ROW_H` 34 (21 × 34 + 70 = 784, cabe no `PANEL_H` 840). Se o texto ficar cortado, voltar `ROW_H` a 40 e subir `PANEL_H` para 940.
- `ItemPhase`: os 4 itens novos e os dois itens da AER-07 (hoje com fase 5) passam a fase 2. `ARC_Version.CURRENT_PHASE` continua 2 (a Fase 2.1 não muda o número da fase).
- `ItemKey`: as 4 chaves novas.

**Regra `D-51`:** ao desligar `flightManual` com o modo `STABILIZED` ativo, o árbitro cai para `MANUAL` (se `flightCamera` estiver ligada) ou `NONE`, no mesmo quadro, com `Arbiter ... reason=ASSIST_OFF`. Desligar `terrainAvoid`, `combatStab` ou `aimAssistAir` só para de aplicar o filtro.

## 3. Ordem no `DoTick` (depois da E1)

1. Veículo com `VehicleHelicopterSimulation`; sonda da E0 (só depuração); destruído; `InScope`.
2. **`m_Weapons.Update(...)`** (novo).
3. **Mira da porta e retícula** (E2) e **busca de alvos** (E3), que dependem só do assento e das armas.
3a. **Fase 5 (`D-122`, `D-134`): caminho da aeronave** (registro, faixas e potência a 2 Hz, trava, gatilhos da descida, despistador, rearme, HUD), entre as armas e o `AnyAssist`; ver [`fase-5/E1`](../fase-5/E1-base.md).
4. `AnyAssist` (agora com as 4 assistências de voo da Fase 2 e `flightManual`, `terrainAvoid`, `combatStab`; na Fase 5, também com a descida controlada ativa); `IsSupported`.
5. Estado, contextos, `Intent.Read`, `HandleKeys`.
6. `StepSlow` (5 Hz e 2 Hz; aqui entram a varredura de terreno da E5 e a checagem do voo até ponto da E6).
7. **`m_Arbiter.Choose(...)`** (novo); filtro de atração antes do guia (E3).
8. `Guide.Step(mode, ...)`; filtros depois do guia (E5, E7).
9. `PickActuator`, `SetEngaged`, `SetMouseTaken`, `LockHead`, `UpdateHud`, `Tune`, `Perf`.

## 4. Teclas

Nenhuma tecla nova nesta etapa.

## 5. Chaves de localização

| Chave | pt_br | en |
|---|---|---|
| `assist.aimAssistAir` | Atração da mira (aeronave) | Aim assist (aircraft) |
| `assist.terrainAvoid` | Desvio de terreno | Terrain avoidance |
| `assist.combatStab` | Estabilização em combate | Combat stabilization |
| `assist.flightManual` | Voo manual estabilizado | Stabilized manual flight |

## 6. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | Voar como na Fase 2 (câmera, H, N, J, ataque) | Mesmo comportamento; linhas `Arbiter mode ...` nas trocas |
| 3 | Trocar de assento com U e Y no Mi-8 armado | `Weapons seat=PILOT_GUNS` e `Weapons seat=DOOR_GUN` |
| 4 | Atirar do piloto e da porta | `trigger=1` com `logging.aer = "DEBUG"`; senão passar ao plano B e registrar |
| 5 | Abrir o F11 | 21 linhas legíveis; os 4 itens novos com os padrões da tabela |
| 6 | Ligar `flightManual` no F11 e desligar no ar | `Arbiter mode MANUAL -> STABILIZED` e depois `... -> MANUAL reason=ASSIST_OFF`; o voo não muda (o `STABILIZED` ainda usa o trecho do `MANUAL`) |
| 7 | `config.json` com `flight.gun.traverseDegS = 9999` | `Warn` e valor 360 |
| 8 | `modules.aer = false` | Nenhum erro; nenhuma linha `[ARC][AER]` além da de módulo desligado |
| 9 | `Perf` com `logging.aer = "DEBUG"` | Média ≤ 0,3 ms |

## 7. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E1 (árbitro e base)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. Voe com o Mi-8 armado como já voava: órbita (N), trava (H), ataque (botão do meio), pouso (J).
  2. Troque de assento com U e Y e atire um pouco de cada um.
  3. Abra o F11 e veja os 4 itens novos. Ligue "Voo manual estabilizado" e desligue em voo.
Resultado esperado: o voo continua igual ao da Fase 2. Nada novo acontece além dos itens do F11
  (o voo manual ainda não existe; ligá-lo não muda nada até a E4).
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
