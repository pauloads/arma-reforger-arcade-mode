# E4 — Pouso assistido

> **Objetivo:** abaixo de 30 m aparece o indicador de proximidade do solo; com o pouso assistido, a descida fica limitada a 2 m/s nos últimos 10 m e a aeronave nivela e freia antes do toque, com aviso de terreno inclinado. Uma tecla pousa sozinha no ponto livre e plano mais próximo, num raio de 100 m. Toques no solo a até 5 m/s não causam dano relevante.
> **Requisitos:** AER-04.
> **Depende de:** E3. Tolerância a toques: decisão da E0 (P8, gancho `ProcessCollision`).

## Arquivos

- `Flight/ARC_FlightGuidance.c`: modos `LANDING` e `AUTOLAND`.
- `Flight/ARC_LandingZoneFinder.c`: `ARC_LandingZoneFinder` (busca de ponto plano com orçamento).
- `Flight/ARC_FlightHud.c`: indicador de proximidade e avisos.
- `Core/ARC_Hooks.c`: (alteração, se a E0 aprovou) `modded class SCR_VehicleDamageManagerComponent` com `ProcessCollision`.

---

## AER-04-T1 — Indicador de proximidade

Com `agl < gpiAglM` e o jogador no assento do piloto (com qualquer assistência ligada): painel no centro inferior com a altura (m, uma casa decimal abaixo de 10 m) e a velocidade de descida (m/s), em amarelo acima de `finalMaxDescentMs` nos últimos `finalAglM`, e verde abaixo.

## AER-04-T2 — Modo `LANDING` (pouso assistido)

Entra sozinho, com `settings.assists.assistedLanding`, quando `agl < gpiAglM`, velocidade horizontal < 8 m/s e o jogador está descendo: `m_fClimbIn < -0.1` ou, só com `flightCamera` ligado, a câmera inclinada para baixo com velocidade ~0. Com `flightCamera` desligado, entra só pelo coletivo (Ctrl, ou velocidade vertical medida < −0,5 m/s). Sai quando `agl > gpiAglM + 5`, com Shift, ou ao tocar o solo (AER-04-T4).

- Vertical: a descida pedida pelo jogador é limitada por `limite(agl) = lerp(finalMaxDescentMs, maxClimbMs, (agl - finalAglM) / (gpiAglM - finalAglM))` acima de `finalAglM`, e por `finalMaxDescentMs` abaixo.
- Horizontal: abaixo de `finalAglM`, `m_vHorizVel` é levada a 0 ("frenagem"), salvo comando do jogador com A/D/W/S, que fica limitado a 2 m/s.
- Atitude: abaixo de `finalAglM`, `m_fMaxPitch` e `m_fMaxRoll` caem linearmente até 3° no toque ("nivelar").
- Com `flightCamera` desligado: `m_iAxes = COLLECTIVE` acima de `finalAglM` (só limita a descida) e `ALL` abaixo, quando o jogador não estiver mexendo no cíclico; se mexer, `COLLECTIVE` (o jogador manda no cíclico). A troca entre `ALL` e `COLLECTIVE` tem histerese: o cíclico precisa ficar parado (|valor| < 0,05) por 0,3 s para o mod assumir, porque o cíclico pelo mouse é analógico e trepidaria.
- O piso de altura de cruzeiro (AER-01-T3, passo 4) não vale neste modo.

## AER-04-T3 — Inclinação do terreno

A cada 0,2 s no modo `LANDING` (máximo 5 Hz, `D-47`): 4 traçados verticais (`TraceMove`, padrão do `ARC_AimPoint`, excluindo a aeronave) nos cantos de um quadrado de 6 m centrado sob a aeronave, para pegar também telhados e objetos; inclinação = ângulo da normal do plano pelos 4 pontos. Acima de `maxSlopeDeg`: texto `aer.slope` no indicador e o som de aviso (no máximo um a cada 2 s). Água sob a aeronave (`TraceFlags.OCEAN` acertou primeiro, ou o terreno abaixo de `world.GetOceanBaseHeight()`): texto `aer.water`.

## AER-04-T4 — Toque e tolerância

- Toque: `agl < 0.5` e velocidade vertical ≥ −0,3 m/s por 0,5 s. Efeito: modo vai para `ALT_LOCK` desligado, `m_fSpeedWanted = 0`, freio de roda persistente ligado se a aeronave tiver rodas (`SetPersistentWheelBrake(true)`, guardado e restaurado pela sessão) e coletivo levado ao mínimo pelo atuador por 1 s. Log `Info("AER", "Touchdown vs=<m/s> slope=<°>")`.
- **Tolerância** (se a E0 aprovou, P9; `D-49`): em `modded SCR_VehicleDamageManagerComponent.ProcessCollision(notnull SCR_CollisionDamageContainer collision)`, para a aeronave da sessão, com `assistedLanding` ligado, se a velocidade relativa do contato for ≤ `touchToleranceMs`: `collision.m_fDamageShare = 0` **antes** do `super` (o campo é público, `SCR_CollisionDamageContainer.c:11`; a conta de dano em `SCR_VehicleDamageManagerComponent.c:1580-1629` passa a dar 0 para a aeronave e para os ocupantes), e depois `super.ProcessCollision(collision)`, sempre. Não toca no caminho de destruição (`D-41`). Toques muito leves nem chegam aqui (o `FilterContact` descarta impulsos abaixo de `MIN_IMPULSE_THRESHOLD = 5`, `SCR_VehicleDamageManagerComponent.c:278, 1335`). Sem o gancho: a tolerância vem só da descida limitada (2 m/s no toque); registrar como desvio.

## AER-04-T5 — Pouso automático (`ARC_AerAutoLand`, modo `AUTOLAND`)

1. J com `assistedLanding` ligado, no estado `PILOT` ou `AUTOPILOT`. J de novo cancela: volta a `HOVER_LOCK` no lugar se `flightLocks` estiver ligado; senão, a sessão é solta com o autohover ligado (nenhum modo sem a assistência correspondente).
2. **Busca** (`ARC_LandingZoneFinder`), em duas fases, para caber em 2 s (a sabatina 3 mostrou que traçar todos os ~140 candidatos levaria ~14 s):
   1. **Terreno, barato e sem traçado:** candidatos numa espiral a partir da posição atual (passo de 15 m, até `autoLandRadiusM`). Para cada um, a inclinação vem de 4 alturas `world.GetSurfaceY(x, z)` nos cantos de um quadrado de 6 m, e a água de `world.GetOceanBaseHeight()`. Os aprovados (inclinação ≤ `maxSlopeDeg`, fora da água) são ordenados pela distância.
   2. **Obstáculos, só para os 3 melhores:** `world.QueryEntitiesBySphere(ponto, sim.RotorGetRadius(0) + 2, ...)` aceitando o ponto se não houver entidade estática ou veículo (árvore, casa, poste, outro veículo; padrão de uso em `SCR_AIFindAvailableVehicle.c:69`), mais 1 traçado vertical para confirmar o chão. Orçamento: `landTracesPerTick` consultas a cada 0,2 s.
   Ganha o primeiro candidato aprovado. Nenhum: `aer.no_lz` e volta a `HOVER_LOCK` (ou, sem `flightLocks`, solta a sessão com o autohover ligado).
3. **Aproximação:** voa para o ponto a `max(agl atual, 30 m)`, velocidade proporcional à distância (máximo 60 km/h), nariz para o ponto.
4. **Descida:** a menos de 5 m do ponto na horizontal, `HOVER_LOCK` sobre o ponto com descida pelo perfil do `LANDING`.
5. **Toque:** AER-04-T4. Notificação `aer.landed`.

Marcador no mundo no ponto escolhido durante o `AUTOLAND`.

## AER-04-T6 — Modo na retícula

`aer.mode_landing` e `aer.mode_autoland` na linha de estado.

## Chaves de localização (E4)

| Chave | pt_br | en |
|---|---|---|
| `aer.gpi` | `%1 m · %2 m/s` | `%1 m · %2 m/s` |
| `aer.slope` | `TERRENO INCLINADO` | `SLOPE TOO STEEP` |
| `aer.water` | `ÁGUA` | `WATER` |
| `aer.mode_landing` | `POUSO ASSISTIDO` | `ASSISTED LANDING` |
| `aer.mode_autoland` | `POUSO AUTOMÁTICO` | `AUTO LANDING` |
| `aer.no_lz` | `Nenhum lugar plano e livre por perto` | `No clear flat spot nearby` |
| `aer.landed` | `Pousado` | `Landed` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Indicador | Abaixo de 30 m: altura e velocidade de descida aparecem; acima, somem |
| 2 | Descida limitada | Segurar Ctrl a 30 m: nos últimos 10 m a descida não passa de 2 m/s (log `Tune`) |
| 3 | Frenagem | Chegar a 15 m com 20 km/h e descer: a aeronave para na horizontal antes do toque e nivela |
| 4 | Inclinação | Descer sobre uma encosta forte: aviso de terreno inclinado |
| 5 | Pouso automático | J em voo a 50 m sobre uma vila: escolhe um ponto livre e plano a ≤ 100 m e pousa sozinha; log mostra o tempo da busca ≤ 2 s |
| 6 | Tolerância | Tocar o solo a ~4 m/s e depois a ~5 m/s (o limite de `touchToleranceMs`; pouso vanilla brusco com a assistência ligada): sem dano relevante (vida da aeronave cai < 5%). A ~7 m/s, dano vanilla normal |
| 7 | Critério 1 de AER-01 (ensaio) | Decolar, voar 2 km até um marcador e pousar perto dele só com as assistências (o teste com um iniciante é na E6) |
| 8 | RNF-05 | `modules.aer = false`: J não faz nada, sem erro |

## Registro de implementação

**Implementado em 11/12/2026** junto com a E1 (ver o registro da E1, com a tabela de campos do `flight` que recebem as decisões da E0, `D-70`). Compila. Testes pendentes com o usuário (`fase-2/roteiro-gameplay.md`).

### Desvios

1. **O toque usa a AGL de repouso calibrada.** A sessão mede a AGL ao assumir com a aeronave parada no chão, porque a origem fica acima dos esquis e das rodas. O toque vale abaixo dessa AGL + 0,5 m.
2. **Depois do toque, a aeronave "fica no chão".** O alvo é -1 m/s e a atitude fica limitada a 3°, até Shift ou até subir 2 m. O freio de rodas volta ao valor guardado na decolagem.
3. **Sem a câmera, o pouso assistido só freia o coletivo quando a descida passa do limite** (correção da revisão). A E4 dizia "entra pelo coletivo"; prender o coletivo do jogador o impedia de parar a descida.
4. **A tolerância ao toque mede a velocidade do contato pela telemetria do último quadro.** É a velocidade relativa ao outro corpo quando ele é dinâmico. Os campos de velocidade do `SCR_CollisionDamageContainer` são protegidos.
5. **A busca do lugar de pouso conta cada candidato da fase 1 como 4 consultas no orçamento `landTracesPerTick`.** A fase 2 confere no máximo 3 candidatos; os candidatos saem em ordem de anel (distância).
