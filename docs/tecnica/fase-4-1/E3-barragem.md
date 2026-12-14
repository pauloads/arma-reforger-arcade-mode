# E3 — Barragem de morteiro

> **Objetivo:** "Rádio: barragem a caminho, 10 segundos." A área aparece no mapa. Oito granadas HE do morteiro da facção caem uma a cada 1,5 s, espalhadas 40 m em volta do ponto. Fogo amigo é possível. Os abates da barragem pagam metade e não contam na sequência. **Nenhuma IA**: a barragem não usa o time de morteiro do ART (especificação, ART: "independente").
> **Requisitos:** SEQ-02 (critério: "a barragem dispara 8 projéteis com dispersão de 40 m a partir de 10 s depois do pedido, a área aparece no mapa, e o rádio avisa"). Tarefas SEQ-02-T7 a SEQ-02-T9.
> **Decisões:** `D-118` (modo pela S16, instigador = jogador, crédito `SUPPORT`), `D-120` (rádio em texto). **Riscos:** `R-78`.
> **Depende de:**
> - E1;
> - E0, linha S16 da tabela de decisão. Com a S16 reprovada, esta etapa só registra "barragem fora" e confere que a roda e a loja a escondem;
> - `ARC_FrontMap` (Fase 4 E4), para a área no mapa. Sem ele, a área não aparece; registre.
>
> **Ramo:** `fase-4-1`.
> **Saída:**
> ```
> [ARC][SEQ] Barrage start pos=<p> shells=8 spread=40 delay=10 mode=LAUNCH
> [ARC][SEQ] Barrage shell n=1/8 at=<p> mode=LAUNCH
> [ARC][SEQ] Barrage end fired=8 kills=<n>
> [ARC][CORE] Kill credited: reason=SUPPORT victim=<prefab> factor=0.5
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `seq.barrageIntervalSec` | 1,5 | `QT-49` |
| `seq.confirmWithinM` | 100 (alvo a menos de 100 m do jogador pede confirmação: pedir de novo em 5 s) | `QT-49` |
| `seq.barrageShells`, `barrageSpreadM`, `barrageDelaySec` | 8, 40, 10 (números da especificação) | — |
| `seq.barrageMode` | o modo aprovado na S16 (sem gosto) | — |

## Regras que valem nesta etapa

- **Sem IA e sem o ART.** Nada do `ARC_FireSupportModule` é chamado, salvo ajudantes estáticos de leitura de prefab.
- **Instigador = jogador** nos modos `LAUNCH` e `TRIGGER`. Mesmo assim, o crédito é `SUPPORT` pela janela de área e tempo (`OwnsKill`, E1 CORE-T29), testado antes do `DIRECT`. Por isso o abate paga metade e não conta na sequência.
- **Fogo amigo possível** (SEQ-02): nenhum filtro de aliado no ponto. A confirmação perto do jogador é a única proteção.
- **Uma barragem por vez.**
- **Por quadro, nada.** As granadas saem no tick de 0,25 s do `SEQ`, com o relógio da barragem. Com o intervalo de 1,5 s, o erro máximo é 0,25 s.
- **Desligável.** Com a S16 reprovada, `IsAvailable` dá `disabled`, e a barragem some da roda e da loja (E1).
- **Enforce:** nenhum `CallLater`. Tudo corre pelo `Tick` do apoio.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Streak/ARC_SupportBarrage.c` | Barragem (SEQ-02-T7 a T9) |
| `Streak/ARC_ShellSpawner.c` | **Novo** (sem estado). Cria uma granada pelo modo da S16 (SEQ-02-T8) |
| `Front/ARC_FrontMap.c` (Fase 4 E4) | Camada de áreas de apoio (SEQ-02-T9) |
| `Core/ARC_Resources.c` | Só o prefab de constante da S16, se a facção não tiver morteiro no catálogo |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## SEQ-02-T7 — Começo e confirmação

`ARC_SupportBarrage`:

```
protected vector m_vPos;
protected float m_fFirstAt;            // Now + barrageDelaySec
protected float m_fNextAt;
protected int m_iFired;
protected int m_iKills;
protected float m_fLastShellAt;
protected ResourceName m_sShell;
protected vector m_vPendingConfirm; protected float m_fConfirmUntil;
```

**`IsAvailable`:**
- `why = "disabled"` com a S16 reprovada (constante `S16_PASSED` em `ARC_SupportBarrage`, escrita no registro da E0);
- `why = "no_shell"` sem prefab de granada para a facção.

O prefab vem do morteiro da facção, como no ART (`Support/ARC_FireSupportModule.c:375`, `GetAmmoResourceName(HIGH_EXPLOSIVE)`). Ele é lido uma vez por partida, sem criar entidade, com o mesmo plano B da S16 (constante de facção).

**`Start(pos, via, why)`:**
1. `busy` se ativa.
2. **Confirmação** (`QT-49`). Se `confirmWithinM > 0` e o alvo está a menos de `confirmWithinM` do corpo do jogador:
   - se não há confirmação pendente, ou ela expirou (`Now > m_fConfirmUntil`), ou o alvo novo está a mais de 30 m do pendente:
     - guarda `m_vPendingConfirm = pos` e `m_fConfirmUntil = Now + 5`;
     - aviso `seq.barrage_confirm` ("Alvo perto de você: peça de novo em 5 s para confirmar");
     - devolve falso com `why = "confirm"`. O `SEQ` **não** gasta o estoque e não avisa a recusa, porque o aviso já saiu;
   - senão, segue (confirmado).
3. `m_vPos = pos` com Y do chão; `m_fFirstAt = Now + barrageDelaySec`; `m_fNextAt = m_fFirstAt`; contadores a zero.
4. **Aviso de rádio** (`D-120`): `seq.barrage_radio` ("Rádio: barragem a caminho, %1 segundos"), por 4 s.
5. Registra a área no mapa (SEQ-02-T9).
6. Log `[ARC][SEQ] Barrage start pos=<p> shells=<n> spread=<m> delay=<s> mode=<modo> confirmed=<b>`.

No `ARC_StreakModule.Call` (E1), a recusa com `why = "confirm"` não escreve `Call refused`. Escreve `[ARC][SEQ] Call awaiting confirm type=BARRAGE dist=<m>`.

## SEQ-02-T8 — As granadas

**`Tick(dt)`.** Enquanto `Now >= m_fNextAt` e `m_iFired < barrageShells`:

1. **Ponto aleatório** uniforme no disco de raio `barrageSpreadM`:
   ```
   float a = Math.RandomFloat(0, Math.PI2);
   float r = barrageSpreadM * Math.Sqrt(Math.RandomFloat01());
   ```
   Y = `GetSurfaceY`.
2. `ARC_ShellSpawner.Spawn(m_sShell, p, cfg.seq.barrageMode, playerBody, cfg.seq.barrageDropHeightM)`.
3. `m_iFired++`; `m_fLastShellAt = Now`; `m_fNextAt += barrageIntervalSec`.
4. Log `[ARC][SEQ] Barrage shell n=<i>/<n> at=<p> mode=<m>`; com o spawner falhando, `ok=false` (WARN).

**`Streak/ARC_ShellSpawner.c`.** Um método por modo, pelo caminho exato que a S16 aprovou: copie o código da sonda, não reescreva.

| Modo | Como |
|---|---|
| `LAUNCH` | Cria a granada a `dropHeight` sobre o ponto e chama `ProjectileMoveComponent.Launch` para baixo, com o jogador como atirador |
| `TRIGGER` | Cria a granada a 1 m do chão e aciona o gatilho com `Instigator.CreateInstigator(playerBody)` |
| `EXPLOSION` | Cria o prefab de explosão no chão. Aqui não há instigador; o crédito `SUPPORT` vem só da janela |

Com `LAUNCH`, a granada leva alguns segundos para cair: a S16 mediu `t`. O primeiro disparo sai em `m_fFirstAt - t`, para a primeira explosão bater com os 10 s (`barrageDelaySec`). Guarde `t` como constante `LAUNCH_FALL_SEC`, com o valor da S16.

## SEQ-02-T9 — Área no mapa, crédito e fim

**Área no mapa.** `ARC_FrontMap` (Fase 4 E4) ganha uma camada de áreas de apoio:

```
//! Desenhada por cima dos setores, com a cor do ART (COLOR_AREA de ARC_FireSupportMap, :31). Chave = id do apoio.
static void SetSupportArea(string id, vector center, float radius, float untilTime);
static void ClearSupportArea(string id);
```

A barragem chama `SetSupportArea("BARRAGE", m_vPos, barrageSpreadM, m_fFirstAt + barrageShells × barrageIntervalSec + 5)` no `Start`. O desenho é o `FilledCircle` do ART (`Support/ARC_FireSupportMap.c:315-326`), copiado para o `ARC_FrontMap`. O redesenho acontece quando a área entra ou sai (marca `m_bDirty`). Sem `FRT`, não desenha.

**Crédito.** `OwnsKill(victim, pos)` (E1, CORE-T29) é verdadeiro se:
- `pos` está a menos de `barrageSpreadM + 25` de `m_vPos`;
- e `Now` está entre `m_fFirstAt - 1` e `m_fLastShellAt + 10`.

O `SEQ` conta `m_iKills` quando o `ARC_KillCredit` devolve `SUPPORT` para esta barragem: ele assina `m_OnKillCredited` e compara a posição.

**Fim.** Com `m_iFired == barrageShells`, espera 10 s (a janela de crédito) e chama `Stop("done")`. Log `[ARC][SEQ] Barrage end fired=<n> kills=<k>`. O `Stop` também limpa a área do mapa.

`OnSkirmishEnd` e `DECIDED` (Fase 4 E4) param a barragem: `Stop("scope")`. As granadas no ar caem.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `GetAmmoResourceName(SCR_EAIArtilleryAmmoType.HIGH_EXPLOSIVE)` | `Support/ARC_FireSupportModule.c:375` |
| `ProjectileMoveComponent.Launch` | **[doc online, versão a confirmar]**; S16 `LAUNCH` |
| Gatilho com instigador | **[doc online, versão a confirmar]**; S16 `TRIGGER` |
| `Instigator.CreateInstigator` | **[doc online, versão a confirmar]**; `fase-3/E1` (P8) |
| `FilledCircle`, `PolygonDrawCommand` | `Support/ARC_FireSupportMap.c:315-326` |
| `Math.RandomFloat`, `RandomFloat01`, `Sqrt` | API de script |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `seq.barrage_radio` | Rádio: barragem a caminho, %1 segundos | Radio: barrage inbound, %1 seconds |
| `seq.barrage_confirm` | Alvo perto de você: peça de novo em 5 s para confirmar | Target close to you: call again within 5 s to confirm |
| `seq.refused_disabled` | Barragem indisponível | Barrage unavailable |
| `seq.refused_no_shell` | Sua facção não tem morteiro | Your faction has no mortar |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| 8 projéteis, 40 m, começando 10 s depois (SEQ-02) | `Barrage start ... delay=10`; oito `Barrage shell n=`, a primeira ~10 s depois do `start`; `at=` a ≤ 40 m do ponto | `grep "Barrage"` |
| Área no mapa (SEQ-02) | redesenho do `ARC_FrontMap` com a área (DEBUG `Map draw ... areas=1`) | sessão com o mapa aberto |
| Aviso de rádio (SEQ-02) | a linha `seq.barrage_radio` na tela | nota do usuário |
| Crédito metade, fora da sequência | `Kill credited: reason=SUPPORT ... factor=0.5`; `Earn ... credit=SUPPORT`; nenhum `Streak count=` no mesmo segundo | sessão livre |
| Confirmação | `Call awaiting confirm` e depois `Barrage start ... confirmed=true` | sessão livre |
| Sem IA | nenhum `[ARC][ART]` e nenhum `Spawned` ligados à barragem | `grep` |
| Fim | `Barrage end fired=8` | `grep` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E3 (barragem)
O que mudou: a barragem de morteiro funciona. Escolha na roda olhando para o ponto: aparece o aviso de
  rádio, a área fica marcada no mapa, e 10 s depois caem 8 granadas espalhadas 40 m, uma a cada 1,5 s.
  Cuidado: pega aliados também. Se o ponto estiver a menos de 100 m de você, peça de novo em 5 s para
  confirmar. Os abates da barragem pagam metade e não contam para a sequência.
Experimente à vontade: peça uma barragem sobre um grupo inimigo; abra o mapa durante a barragem;
  peça uma perto de você para ver a confirmação.
Padrões em uso: 1,5 s entre granadas (seq.barrageIntervalSec); confirmação abaixo de 100 m (seq.confirmWithinM).
O que o agente vai ler: "Barrage start/shell/end", "Kill credited: reason=SUPPORT", "Call awaiting confirm".
```

## Registro de implementação

*(vazio — preencher ao concluir: modo usado e o tempo de queda medido; se o instigador chegou como o jogador; quadro de evidências marcado)*
