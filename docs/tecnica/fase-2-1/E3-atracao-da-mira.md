# E3 — Atração da mira nas armas da aeronave

> **Objetivo:** perto de um inimigo, a mira das armas da aeronave é puxada de leve para ele. Na porta, o ponto que a torre persegue se desloca. Nas armas fixas do piloto, o rumo ganha um viés de no máximo 2,5°, só com o gatilho apertado. A atração cede quando o jogador move o mouse com força.
> **Requisitos:** AER-13. Exceção estreita à §1.4 da especificação (`D-61`).
> **Depende de:** E1 (`ARC_AerWeapons`, gatilho, guarda `IsAircraftWeaponSeat`), E2 (`ARC_AerGunAim`, ponto mirado).
> **Saída:** linhas `Assist target ...` e `Assist bias ...` no log; viés nunca acima de 3°; nada fora de um assento de arma da aeronave.

---

## 1. Limites da exceção (`D-61`, `R-33`)

A §1.4 da especificação proíbe atração de mira. A `D-61` abre uma exceção só para armas montadas na aeronave. O código deve garantir:

1. **Só em assento de arma da aeronave:** `ARC_AerWeapons.IsAircraftWeaponSeat(slot)` é a única porta de entrada. Nenhum outro arquivo chama o código da atração.
2. **Só na escaramuça:** a busca de alvos usa os esquadrões do diretor (`ARC_Core.Get().GetDirector()`). Sem escaramuça, não há alvos e nada acontece, mesmo com `flight.scope = "ANYWHERE"` (`D-80`).
3. **Só inimigos:** facção do esquadrão diferente da `director.GetPlayerFaction()` e `Faction.IsFactionEnemy` (como o `ARC_ContentCatalog`).
4. **Nunca na arfagem das armas fixas:** o viés das armas fixas só mexe no rumo.
5. **Desligada no modo vanilla:** sem nenhuma assistência de voo ligada (`AnyAssist` falso), as armas fixas não recebem viés. A porta só recebe atração com `doorAim` ligado.
6. **Assistência própria no F11:** `assists.aimAssistAir` (padrão ligado, PRG-04).

## 2. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_AerAimAssist.c` | **Novo.** `ARC_AerAimAssist`: busca de alvos a 5 Hz, escolha do alvo, deslocamento da porta, viés das armas fixas. |
| `Flight/ARC_AerGunAim.c` | Antes de calcular os ângulos da torre, pede o ponto deslocado (AER-13-T3). |
| `Flight/ARC_FlightModule.c` | Chama `ARC_AerAimAssist.Scan` no passo 3 do `DoTick` (temporizador) e aplica o viés no filtro 1 do árbitro (E1). |
| `Flight/ARC_FlightIntent.c` | Guarda o movimento bruto do mouse do quadro (`m_fMouseMove`, já existe) para o teste de "cede". |

## 3. API

Já compilam no mod: `ARC_DirectorModule.GetSquads()`, `GetPlayerFaction()`, `ARC_Squad.m_sFaction`, `m_aMembers`, `ARC_Util.IsAlive`, `FactionManager`/`Faction.IsFactionEnemy` (uso no `ARC_ContentCatalog`), `BaseWorld.TraceMove`. Nenhum nome novo.

## AER-13-T1 — Busca de alvos a 5 Hz

A cada `1 / aimAssist.scanHz` s (padrão 0,2 s), só se `m_eSeat != NONE`, `assists.aimAssistAir` e o jogador está na escaramuça:

1. Direção de referência: na porta, a direção cano → ponto mirado (`ARC_AerGunAim`); no piloto, a direção do cano atual (`GetCurrentMuzzleTransform`).
2. Percorre `director.GetSquads()`, pulando esquadrões aliados, e os membros vivos (`ARC_Util.IsAlive`), até `aimAssist.maxScanned` membros por busca (padrão 80). Se houver mais, continua de onde parou na busca seguinte (índice circular guardado).
3. Para cada membro: posição do peito (origem + 1,2 m). Descarta se a distância passa de `aimAssist.rangeM` (800 m) ou se o ângulo com a direção de referência passa de `aimAssist.coneDeg` (3°).
4. Ordena os candidatos pelo ângulo. Para os primeiros `aimAssist.maxLosTraces` (4), faz um `TraceMove` do cano até o peito, excluindo a aeronave. O primeiro com linha de visada limpa (acerto a menos de 2 m do alvo, ou no próprio alvo ou no veículo dele) é o alvo.
5. Guarda `m_Target`, `m_vTargetPos` e o ângulo. Se nenhum passar, `m_Target = null`.

O alvo guardado vale até a busca seguinte. Por quadro, só se usa a posição guardada mais a velocidade do alvo × idade (se o alvo for veículo; para infantaria, sem antecipação).

**Log** (Info na troca de alvo; nunca por quadro):

```
[ARC][AER] Assist target <id|none> dist=<m> angle=<°> scanned=<n> traces=<n>
```

E, com `logging.aer = "DEBUG"`, a 1 Hz: `Assist scan ms=<custo>`.

## AER-13-T2 — Quando a atração cede

A atração vale no quadro só se todas forem verdade:

- há alvo guardado;
- `m_fMouseMove` do quadro ≤ `aimAssist.yieldMouse` (padrão 2): mouse forte significa que o jogador está mirando em outro lugar;
- nas armas fixas, o gatilho está apertado (`ARC_AerWeapons.m_bTrigger`).

Quando o mouse forte faz a atração ceder, ela fica desligada por 0,5 s, para não puxar de volta no meio do movimento.

## AER-13-T3 — Porta: deslocar o ponto que a torre persegue

No `ARC_AerGunAim`, antes do passo 2 da AER-12-T3:

```
float k = aimAssist.strength * (1 - angle / aimAssist.coneDeg);   // 0 no limite do cone, strength no centro
vector dAim = (m_vAimPoint - origem).Normalized();
vector dTgt = (m_vTargetPos - origem).Normalized();
vector d = ARC_AerAimAssist.Slerp(dAim, dTgt, k);   // interpolação esférica simples, 3 linhas (acos, sen)
pontoPerseguido = origem + d * m_fAimDist;
```

`Slerp` vai no próprio `ARC_AerAimAssist` como função estática (não existe no mod; não procurar na engine). A câmera não é mexida: só o ponto que a torre persegue. O jogador vê o cano (e o "+" do cano) indo para o alvo enquanto a câmera fica onde ele deixou. Assim a atração nunca rouba a câmera.

## AER-13-T4 — Armas fixas: viés de rumo

No filtro 1 do árbitro (antes do guia), só nos modos `MANUAL`, `ATTACK` e `STABILIZED`, nunca em `ORBIT`, `LEVEL`, `FLY_TO` ou pouso:

1. `erroRumo = Wrap180(rumoDoAlvo − rumoDoCano)`, em graus, no plano horizontal.
2. `bias = clamp(erroRumo, −aimAssist.fixedMaxDeg, +aimAssist.fixedMaxDeg)` (padrão 2,5°; a config não deixa passar de 3°).
3. `MANUAL` e `ATTACK`: soma `bias` no rumo pedido pelo intent (`m_fAimYaw` usado pelo `GuideYaw()`), **só no valor passado ao guia**, não no valor guardado do intent. Assim, ao soltar o gatilho, o rumo volta ao que o jogador pediu sem salto acumulado.
4. `STABILIZED` (E4): soma `bias × headingGain` na taxa de guinada pedida, limitado a 10°/s.
5. A arfagem nunca recebe viés. No `ATTACK`, `m_fPitchHold` continua vindo só da mira do jogador.

**Log** (Debug, a 2 Hz enquanto age):

```
[ARC][AER] Assist bias mode=<MANUAL|ATTACK|STABILIZED> deg=<v> target=<id>
```

**Critério de aceite:** nenhuma linha `Assist bias` com `|deg| > 3`. Nenhuma linha `Assist` com assento `NONE`, fora da escaramuça ou com `aimAssistAir = false`.

## 4. Conflito conhecido (`R-27`)

No voo pela câmera, a câmera é o rumo. O viés de rumo faz o nariz sair um pouco da câmera enquanto o gatilho está apertado. Com 2,5° isso aparece como a cruz do nariz saindo do círculo de leve. Se o usuário achar estranho, `aimAssist.fixedMaxDeg = 0` desliga só o viés das armas fixas (a porta continua). Registrar a impressão dele no "Registro de implementação".

## 5. Teclas

Nenhuma tecla nova (`D-64`).

## 6. Configuração

Usa `flight.aimAssist.*` (E1). Nenhum campo novo.

## 7. Chaves de localização

Nenhuma além de `assist.aimAssistAir` (E1).

## 8. Testes

| # | Teste | Esperado |
|---|---|---|
| 1 | Compilar | `RESULTADO: OK` |
| 2 | Porta em órbita, mirar perto (≤ 3°) de um inimigo visível a 300 m | `Assist target`; o cano vai para o inimigo; a câmera fica |
| 3 | Mesma situação, mexendo o mouse com força | A atração cede; o cano segue o mouse |
| 4 | Mirar perto de um aliado | Nenhum alvo |
| 5 | Inimigo atrás de um morro | Nenhum alvo (traçado bloqueado) |
| 6 | Piloto, voo pela câmera, gatilho perto de um inimigo | `Assist bias` ≤ 2,5°; nariz corrige de leve no rumo; nunca na arfagem |
| 7 | Piloto sem gatilho | Nenhum viés |
| 8 | `assists.aimAssistAir = false` | Nenhuma linha `Assist` |
| 9 | `flight.scope = "ANYWHERE"`, fora da escaramuça, atirando | Nenhuma linha `Assist` |
| 10 | Infantaria a pé, BTR, carro armado | Nenhuma atração (só o log de assento `NONE`) |
| 11 | `Perf` com 60+ inimigos no mapa | Média ≤ 0,3 ms; `Assist scan ms` ≤ 1 por busca |

## 9. Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E3 (atração da mira)
Pré-condição: RESULTADO: OK.
Passos (do seu jeito):
  1. Ataque inimigos pela porta, em órbita. Mire perto deles e veja se a arma "gruda" de leve.
  2. Mexa o mouse rápido para outro lugar: a arma deve obedecer na hora.
  3. Pilotando o Mi-8 armado, atire perto de um inimigo. O nariz pode corrigir um pouco para o lado.
  4. Diga se a força está boa (fraca, boa, forte demais) e se a correção do nariz incomoda.
Resultado esperado: a ajuda é sutil e só aparece perto de inimigos que você vê.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa)*
