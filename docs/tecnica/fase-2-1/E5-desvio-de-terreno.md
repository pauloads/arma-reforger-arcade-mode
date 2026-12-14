# E5 — Desvio de terreno

> **Objetivo:** em voo para a frente, a aeronave sobe sozinha antes de um morro, sem o jogador precisar olhar para cima. Se não der para subir a tempo, ela reduz a velocidade.
> **Requisitos:** AER-15.
> **Depende de:** E1 (árbitro, filtro 3, `flight.terrain.*`, assistência `terrainAvoid`). Resultado da P11 na E0 (número de amostras e uso de traçado).
> **Saída:** `Terrain floorVs=...` no log quando age; nenhuma colisão com o terreno em voo reto a 150 km/h e 30 m de altura na direção de um morro; `Perf` ≤ 0,3 ms.

---

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_TerrainScan.c` | **Novo.** `ARC_TerrainScan`: leitura do terreno à frente a 5 Hz; produz `m_fFloorVs` (velocidade vertical mínima) e `m_fMaxSpeed` (limite de velocidade). |
| `Flight/ARC_FlightModule.c` | `ARC_TerrainScan.Scan(...)` no `StepSlow` de 5 Hz; filtro 3 depois do guia (AER-15-T2). |
| `Flight/ARC_FlightHud.c` | Aviso "TERRENO À FRENTE" pela linha de aviso já existente (`UpdateWarn`). |
| `Core/ARC_LocTable.c` | Chaves da §6. |

## 2. API

Já compilam no mod: `BaseWorld.GetSurfaceY`, `IsOcean`, `GetOceanBaseHeight` (apêndice A §1), `TraceMove`, `ARC_HeliTelemetry` (velocidade, AGL, ASL). Nenhum nome novo.

## AER-15-T1 — Leitura do terreno a 5 Hz

A cada `1 / terrain.scanHz` s (padrão 0,2 s), se a assistência `terrainAvoid` está ligada, o modo vale (§3) e a velocidade horizontal passa de `terrain.minSpeedKmh` (30 km/h):

1. Direção: a da **velocidade horizontal** (não a do nariz), normalizada. Assim a leitura segue para onde a aeronave vai, inclusive de lado.
2. Distância máxima: `L = clamp(V × terrain.lookAheadSec, terrain.minLookM, terrain.maxLookM)` (padrão 8 s, de 50 a 400 m).
3. `n = terrain.samples` amostras (padrão 8; 6 se a P11 mostrou `GetSurfaceY` caro), em `d_i = minLookM + (L − minLookM) × i / (n − 1)`.
4. Para cada amostra: `solo_i = GetSurfaceY(x_i, z_i)`; se `IsOcean()`, `solo_i = max(solo_i, GetOceanBaseHeight())`. Tempo até lá: `t_i = d_i / V`.
5. Folga: `folga = flight.minCruiseAglM + terrain.clearanceExtraM` (padrão 15 + 25 = 40 m). A folga extra cobre árvores e prédios, que o `GetSurfaceY` não vê (`R-41`).
6. Velocidade vertical necessária para cada amostra: `need_i = (solo_i + folga − aslAtual) / t_i`. `floorVs = max(need_i)`, limitado a `[−∞, flight.maxClimbMs]`.
7. Se `floorVs` precisou ser limitado (subida máxima não basta para alguma amostra), calcula a velocidade com que a subida máxima basta: `vMax_i = d_i × maxClimbMs / (solo_i + folga − aslAtual)`, e `m_fMaxSpeed = min(vMax_i)` (mínimo de 15 m/s). Senão `m_fMaxSpeed = sem limite`.

**Traçado opcional (`terrain.useTrace`, decidido pela P11):** a cada 0,2 s (na mesma varredura), um `TraceMove` do nariz até 300 m à frente na direção da velocidade, 10 m abaixo da altura atual no fim, com `TraceFlags.WORLD | TraceFlags.ENTS`, excluindo a aeronave. Se acertar, o ponto vira mais uma amostra com folga `flight.minCruiseAglM + terrain.traceExtraM` (prédios e árvores grandes). Com o traçado ligado, `clearanceExtraM` cai para `traceExtraM` nas amostras do `GetSurfaceY` também.

**Custo:** 8 `GetSurfaceY` (e no máximo 1 `TraceMove`) a cada 0,2 s. Com a P11, isso fica na casa de dezenas de µs por segundo.

## AER-15-T2 — Filtro depois do guia (por quadro)

Por quadro, só interpolação (sem leitura do mundo):

1. `floorNow = lerp(floorAnterior, floorNovo, (agora − tVarredura) / 0,2 s)`, para não dar degrau.
2. Se o eixo do coletivo está no alvo (`t.m_iAxes & COLLECTIVE`): `t.m_fVSpeed = max(t.m_fVSpeed, floorNow)`.
3. Se `m_fMaxSpeed` tem limite e o eixo do cíclico está no alvo e não há `m_bAttitudeHold`/`m_bPitchHold`: o módulo de `t.m_vHorizVel` é limitado a `m_fMaxSpeed`. No `STABILIZED` e no `ATTACK` (atitude direta), o limite vira inclinação máxima para a frente de 5° enquanto durar, para o jogador não acelerar contra o morro.
4. O jogador sempre pode subir mais (o filtro só levanta o piso), e a descida pedida (Ctrl, câmera para baixo) só vale até o piso.

**Modos em que vale:** `MANUAL`, `ATTACK`, `STABILIZED`, `FLY_TO`, e `LEVEL`/`ORBIT` se `terrain.inAutopilot` (padrão `true`, `QT-23`). Nunca em `LANDING`, `AUTOLAND`, `HOVER_LOCK` (pairando, a velocidade é baixa) nem no chão.

**Aviso:** quando `floorNow > 2 m/s` (o desvio está subindo a aeronave), a linha de aviso do HUD mostra `aer.terrain.ahead` piscando, com a prioridade abaixo de "ALTITUDE BAIXA". Sem som (o som fica para o alarme crítico).

**Log** (Info quando começa e termina de agir, com no mínimo 2 s entre linhas; Debug a 2 Hz com os números):

```
[ARC][AER] Terrain avoid on floorVs=<m/s> look=<m> speedCap=<km/h|none> mode=<modo>
[ARC][AER] Terrain avoid off
[ARC][AER] Terrain scan ms=<custo> samples=<n> trace=<0|1>     (Debug)
```

## 3. Interações

- **Voo pela câmera:** a subida pela inclinação da câmera (`pathPitchGain`) continua. O piso só age quando a câmera pede menos do que o morro exige.
- **Estabilização em combate (E7):** ela suspende a descida pela câmera enquanto o jogador atira, mas **não** suspende o piso do terreno. O filtro 3 vem antes do 4 e o 4 não pode baixar `m_fVSpeed` abaixo do piso.
- **Voo até ponto (E6):** a altura de cruzeiro é a do `FLY_TO`; o desvio age como segurança extra.
- **Piso de cruzeiro da Fase 2 (`minCruiseAglM`):** continua. Ele olha o chão embaixo; o desvio olha à frente.

## 4. Teclas

Nenhuma.

## 5. Configuração

Usa `flight.terrain.*` (E1). Nenhum campo novo.

## 6. Chaves de localização

| Chave | pt_br | en |
|---|---|---|
| `aer.terrain.ahead` | TERRENO À FRENTE | TERRAIN AHEAD |

## 7. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | Voo pela câmera, 150 km/h a 30 m, câmera na horizontal, rumo a um morro alto | Sobe antes; `Terrain avoid on`; "TERRENO À FRENTE"; sem colisão |
| 3 | Mesmo teste a 200 km/h contra um paredão | `speedCap` aparece; a aeronave reduz e passa |
| 4 | Mesmo teste com `terrainAvoid` desligado no F11 | Nenhuma linha `Terrain`; colide se o jogador não subir |
| 5 | Voo manual (E4), rumo a um morro | Sobe sozinha; nariz limitado a 5° para baixo enquanto age |
| 6 | Órbita sobre um vale entre morros | Sobe na parte da órbita voltada ao morro (`inAutopilot = true`) |
| 7 | Voo sobre o mar | Folga medida do nível do mar; sem subida falsa |
| 8 | Pairando, pousando | Nenhuma linha `Terrain` |
| 9 | Câmera para baixo em voo baixo sobre terreno que sobe | Não desce abaixo do piso |
| 10 | `Perf` em 5 min de voo baixo | Média ≤ 0,3 ms; `Terrain scan ms` ≤ 0,1 |

## 8. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E5 (desvio de terreno)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. Voe baixo e rápido (uns 30 m) em direção a morros, sem olhar para cima.
  2. Faça o mesmo no voo manual, se estiver usando.
  3. Ligue a órbita num vale e veja se ela passa por cima dos morros.
  4. Diga se a aeronave sobe cedo demais, tarde demais ou na hora certa.
Resultado esperado: a aeronave nunca bate no morro voando reto; o aviso "TERRENO À FRENTE" aparece.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
