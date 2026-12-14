# E7 — Estabilização em combate

> **Objetivo:** enquanto o jogador atira, a aeronave fica firme: não desce porque a câmera olha para baixo, não muda de velocidade, não derrapa de lado e muda de atitude devagar. No piloto automático, a órbita fica mais suave para a porta acertar.
> **Requisitos:** AER-16.
> **Depende de:** E1 (gatilho do `ARC_AerWeapons`, filtro 4 do árbitro, `flight.combat.*`, assistência `combatStab`), E4 (modo `STABILIZED`), E5 (o piso do terreno vem antes).
> **Saída:** `Combat stab on/off` no log; enquanto atira com a câmera a −20° no voo pela câmera, `|vs| ≤ 1 m/s` e altitude ±5 m.

---

## 1. Questão `QT-15b` (o que a estabilização acrescenta)

A especificação diz "estabilização em combate", e a `QT-15` pergunta o que ela acrescenta à trava de posição (H longo). O modo ataque da Fase 2 (`D-72`) já mantém a altitude enquanto o nariz segue a mira, cobrindo parte da AER-16. Opções:

| Opção | O que faz ao apertar o gatilho | Padrão |
|---|---|---|
| A — `STABLE` | Plataforma estável: segura altura, velocidade e rumo de deriva; limita a taxa de atitude. O jogador continua voando (pode virar). | **Sim** |
| B — `HOVER` | Pairar armado: com velocidade abaixo de 40 km/h, liga a trava de pairar (`SetHoverLock`) enquanto atira; acima, igual a A. | |
| C — `OFF` | Nada além do que o voo pela câmera e o ataque já fazem. | |

O implementador usa A (`flight.combat.style = "STABLE"`) até o usuário responder.

## 2. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_CombatStab.c` | **Novo.** `ARC_CombatStab`: estado (ativo, congelados), filtro 4 do árbitro. |
| `Flight/ARC_FlightModule.c` | Chama o filtro depois do piso do terreno; passa o gatilho do `ARC_AerWeapons`. |
| `Flight/ARC_FlightGuidance.c` | `StepOrbit` aceita um fator de ganho radial (padrão 1) (AER-16-T3). |
| `Core/ARC_LocTable.c` | Chaves da §7. |

## 3. API

Nenhum nome novo. Usa o `ARC_HeliTarget`, a telemetria e o gatilho da E1.

## AER-16-T1 — Quando liga e desliga

- **Liga** quando o gatilho está apertado (`ARC_AerWeapons.m_bTrigger`) em qualquer assento com arma, `assists.combatStab` ligada e `combat.style != "OFF"`.
- **Desliga** `combat.releaseSec` (1 s) depois do último quadro com o gatilho, com transição de 0,5 s (os valores congelados se misturam de volta ao pedido do jogador).
- Não liga em `LANDING`, `AUTOLAND` nem no chão. No `FLY_TO`, só o passo 4 da T2 vale (a viagem continua).

**Log** (Info, na troca, com no mínimo 2 s entre linhas):

```
[ARC][AER] Combat stab on mode=<modo> style=<STABLE|HOVER> seat=<PILOT_GUNS|DOOR_GUN> alt=<m> speed=<km/h>
[ARC][AER] Combat stab off dAlt=<m> maxVs=<m/s> sec=<duração>
```

`dAlt` é a diferença entre a altitude ao ligar e ao desligar; `maxVs` o maior `|vs|` medido no período. São os números do critério de aceite.

## AER-16-T2 — Filtro no piloto (estilo `STABLE`)

Ao ligar, guarda `altHold = ASL atual`, `speedHold = velocidade para a frente atual` e `yawHold = rumo atual`. Por quadro, depois do guia e do piso do terreno:

1. **Altura:** nos modos `MANUAL`, `ATTACK` e `STABILIZED`, com coletivo neutro (sem Shift/Ctrl; no manual, sem W/S): `t.m_fVSpeed = max(AltHold(m_CombatAltPid, altHold, aslAtual, cfg, dt), floorTerreno)` (o `AltHold` do guia passa de `protected` a público, ou o filtro ganha o seu próprio `ARC_Pid` com o mesmo cálculo). Isso suspende a subida e a descida pela inclinação da câmera (`pathPitchGain`), que é o que faz a aeronave mergulhar quando o jogador mira para baixo. Coletivo apertado: segue o pedido e atualiza `altHold`.
2. **Velocidade:** no `MANUAL`, sem W/S: a componente para a frente de `t.m_vHorizVel` vira `speedHold`. No `STABILIZED` e no `ATTACK` (atitude direta), nada (o jogador controla a inclinação).
3. **Deriva lateral:** no `MANUAL` e no `STABILIZED` sem Q/E: a componente lateral de `t.m_vHorizVel` vira 0 (no `STABILIZED`, isso sai do `m_bAttitudeHold` só no eixo de rolagem: a rolagem alvo vem da malha lateral com alvo 0 + a curva coordenada).
4. **Taxa de atitude:** limita a variação de `m_fPitchHold`, `m_fRollHold` e `m_fYawRate` pedidos a `combat.attitudeRateDegS` (15°/s) por segundo, com memória do último valor. O recuo e os movimentos bruscos do mouse ficam suaves. O viés da atração (E3) passa por esse limite.
5. **Estilo `HOVER`:** se a velocidade horizontal < 40 km/h ao ligar, `SetHoverLock` (se `flightLocks` estiver ligada) e, ao desligar, `ClearLock(tm)` só se foi a estabilização que ligou. Acima de 40 km/h, igual ao `STABLE`.

O piso do terreno (E5) nunca é rebaixado: o filtro 4 roda depois do 3 e usa `max`.

## AER-16-T3 — Filtro no piloto automático (porta atirando)

Com o jogador na porta e `ORBIT` ou `LEVEL` ativo:

- `ORBIT`: o ganho radial da órbita (a correção que puxa a aeronave para o círculo) é multiplicado por `combat.orbitRadialGainScale` (0,5) enquanto atira. A aeronave segue o círculo com menos correções bruscas, e o chão "anda" mais liso na mira.
- `ORBIT` e `LEVEL`: o passo 4 da T2 (taxa de atitude) vale.
- `FLY_TO`: só o passo 4.

## AER-16-T4 — Critério de aceite pelo log

Numa sessão em que o usuário atira do piloto no voo pela câmera, olhando para baixo:

- Cada par `Combat stab on/off` com duração ≥ 2 s e coletivo neutro tem `|dAlt| ≤ 5 m` e `maxVs ≤ 1 m/s` (a linha `Tune` com `logging.aer = "DEBUG"` confirma a câmera em torno de −20°: `aimPitch`).
- Com `combatStab` desligada, o mesmo teste mostra a aeronave descendo (contraprova; o implementador registra `dAlt` lido do `Tune`).

## 4. Teclas

Nenhuma.

## 5. Configuração

Usa `flight.combat.*` (E1). Nenhum campo novo.

## 6. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | Voo pela câmera, olhar 20° para baixo e atirar 3 s | `Combat stab on/off`; `dAlt` ≤ 5 m; `maxVs` ≤ 1 m/s |
| 3 | Mesmo teste com `combatStab` desligada | A aeronave desce; nenhuma linha `Combat` |
| 4 | Atirar e apertar Shift | Sobe; ao soltar Shift, segura a nova altura |
| 5 | Atirar e virar o mouse rápido | Nariz vira devagar (≤ 15°/s) |
| 6 | Voo manual atirando | Altura e deriva lateral seguras; inclinação com o jogador |
| 7 | Modo ataque atirando | Nariz segue a mira, mais suave; altura mantida |
| 8 | Órbita com o jogador na porta atirando | `Combat stab on mode=ORBIT`; órbita mais lisa |
| 9 | `combat.style = "HOVER"` a 20 km/h | Trava de pairar enquanto atira |
| 10 | Atirar voando baixo rumo a um morro | O desvio de terreno ainda sobe |
| 11 | `Perf` | Média ≤ 0,3 ms |

## 7. Chaves de localização

| Chave | pt_br | en |
|---|---|---|
| `aer.combat.on` | ESTÁVEL | STEADY |

`aer.combat.on` aparece na linha de estado do HUD enquanto a estabilização age. Sem `ARC_Notify` (o gatilho é apertado o tempo todo; um aviso por tiro seria ruído).

## 8. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E7 (estabilização em combate)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. Pilotando o Mi-8 armado, olhe para baixo para um alvo e atire uns segundos.
     A aeronave não deve mergulhar nem perder altura.
  2. Faça o mesmo no modo ataque e no voo manual.
  3. Ligue a órbita, vá para a porta e atire.
  4. Desligue "Estabilização em combate" no F11 e compare.
  5. Diga se prefere assim, se prefere que a aeronave pare no ar enquanto atira,
     ou se prefere sem ajuda nenhuma.
Resultado esperado: a aeronave fica firme enquanto você atira.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
