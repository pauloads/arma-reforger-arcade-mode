# E3 — Marcação de inimigos

> **Objetivo:** com um clique (padrão: botão do meio), marcar o soldado, o veículo ou o ponto para onde o jogador olha; mostrar a marca no mundo e no mapa; passar o alvo aos esquadrões aliados próximos, que o atacam se estiverem livres; anunciar em texto.
> **Requisitos:** INF-04 (critério de aceite: "marcar um inimigo visível com a tecla dedicada faz esquadrões aliados próximos o engajarem e um marcador aparece na tela e no mapa"). Tarefas INF-04-T1 a INF-04-T6.
> **Decisões:** `D-88` (módulo `MRK`, tick 0,2 s), `D-93` (tecla), `D-95` (regras da marcação), `D-97` (anúncio em texto; corrige a `D-73`), `D-99` (API `Mark(..., SUPPORT)`, evento `m_OnTargetMarked`). **Riscos:** `R-52` (sem API de conhecimento), `R-63` (mapa herda o `R-34`), `R-47`.
> **Depende de:** E1 (`ARC_InfInput.ConsumeMark()`, `mark.*`, `m_OnTargetMarked`); E0, linha S10 da tabela de decisão.
> **Ramo:** `fase-3`.
> **Saída:** `[ARC][MRK] Mark target=<prefab> kind=SOLDIER dist=430 shared=3 announced=1`, colchetes amarelos no alvo, ponto amarelo no mapa, e o esquadrão aliado próximo mudando de ordem.

---

## Padrões de gosto em uso

| Chave ou tecla | Padrão | Questão |
|---|---|---|
| `ARC_Mark` | botão do meio (`mouse:button2`); substitutas K → `.` (P7) | `QT-34` |
| `mark.style` | `"BRACKETS"` (`"DIAMOND"`, `"MAP_ONLY"`) | `QT-35` |
| `mark.color` | `0xFFFFD23C` (amarelo) | `QT-35` |
| `mark.hideIntelOfMarkedSquad` | `true` (o "V" do esquadrão marcado some enquanto a marca durar) | `QT-36` |

## Regras que valem nesta etapa

- **§1.4 (sem exceção):** o marcador **não reage a acerto, queda nem morte**. Dura o tempo fixo; se o alvo cair ou morrer, a marca continua igual, no corpo ou na última posição vista, até o tempo acabar. Nenhuma cor, som ou forma muda.
- **A tolerância de 1,5° só escolhe o alvo.** Não move a mira, não muda o tiro, não é assistência de mira.
- **Teto de IA:** nada cria IA. Passar conhecimento e dar ordem a esquadrões que já existem.
- **O esquadrão que o jogador lidera não recebe ordem** da marcação (ele dá as ordens pela roda); recebe só o conhecimento (plano A).
- **Traçados:** um no clique (mais um de confirmação, se a tolerância escolheu o alvo) e, por marca ativa, um a cada tick (5 Hz). No máximo `mark.maxActive` (3) marcas = 15 traçados/s. **Nenhum traçado por quadro.**
- **Por quadro, só projeção** no `ARC_MarkHud` e desenho no `ARC_MarkMap`, lendo `GetActiveMarks()`. A lógica não toca em widget.
- **Caído não marca** (E5 confirma; nesta etapa o teste `IsActive` já fica no código).
- **Desligável:** `modules.mrk = false` não gera erro; o `ARC_EnemyIntel` e o `ART` testam `ARC_MarkModule.Get()` antes de chamar.
- **Enforce:** sem ternário; `ref array<ref ARC_Mark>`; `override`; nenhum `CallLater` (tudo no tick).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Infantry/ARC_MarkModule.c` | Lógica (casca da E1) e classe de dados `ARC_Mark` |
| `Infantry/ARC_MarkHud.c` | **Novo.** Desenho no mundo, camada 9500, molde do `UI/ARC_WorldMarker.c` e do `UI/ARC_EnemyIntel.c:210-248` |
| `Infantry/ARC_MarkMap.c` | **Novo.** Desenho no mapa, cópia do padrão do `Support/ARC_FireSupportMap.c` (citar linhas no cabeçalho). **Não refatorar o mapa do `ART`** (`R-63`, `R-34`) |
| `Input/ARC_Input.c` | `ARC_MarkHud.StaticUpdate()` e `ARC_MarkMap.StaticUpdate()` junto dos outros (`:15-18`) |
| `Director/ARC_DirectorModule.c` | `RequestFocus(ARC_Squad s, vector pos, float durationSec)` |
| `Director/ARC_Squad.c` | Campo `float m_fPlannerHoldUntil` |
| `Director/ARC_OrderPlanner.c` | Pular o esquadrão com `now < s.m_fPlannerHoldUntil` (no laço, junto do teste da linha 338) |
| `UI/ARC_EnemyIntel.c` | Esconder o "V" do esquadrão marcado (INF-04-T6) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## INF-04-T1 — Clique e escolha do alvo

No `Tick` do `MRK`, se `ARC_InfInput.ConsumeMark()` (E1) e o corpo do jogador está ativo (`ARC_Util.IsActive`):

1. `ARC_AimResult res = new ARC_AimResult(); ARC_AimPoint.ComputeInto(res, mark.rangeM)` (`Player/ARC_AimPoint.c:34`; já compila). Se não acertou nada até `mark.rangeM`: aviso `mrk.no_target` (2 s) e sai.
2. **Classificação** (parecer A §D2):
   1. `res.m_HitEntity` é `ChimeraCharacter`, `ARC_Util.IsAlive`, e `director.FindSquadOf(e)` (`Director/ARC_DirectorModule.c:197`) devolve esquadrão de outra facção → **SOLDIER**, `mark.soldierSec`. (Caído também é vivo; marcar caído é permitido e não revela nada que o jogador não veja.)
   2. `res.m_Vehicle` (`Player/ARC_AimPoint.c:86-87`) com algum ocupante inimigo (`BaseCompartmentManagerComponent.GetCompartments` + `GetOccupant`, apêndice A §5) ou igual ao `m_Vehicle` de um esquadrão inimigo → **VEHICLE**, `mark.vehicleSec`.
   3. Personagem aliado ou qualquer outra coisa → **POINT** em `res.m_vPos`, `mark.pointSec`.
3. **Tolerância** (só se o passo 2 deu POINT e o raio não acertou personagem): entre os membros ativos de esquadrões inimigos a ≤ `mark.rangeM`, o de menor ângulo entre a direção da câmera e a direção até `membro + 1,5 m`, se o ângulo ≤ `mark.pickToleranceDeg`. Confirmar com **um** traçado de linha de visão (INF-04-T2, `IsVisible`). Se visível → SOLDIER nesse membro. A busca usa os `m_aMembers` dos esquadrões (sem consulta de esfera).
4. **Marcar de novo o mesmo alvo** (mesma entidade, ou ponto a menos de 10 m de um ponto marcado) renova o tempo e não cria outra marca.
5. **Limite:** com `mark.maxActive` marcas, a mais antiga sai.
6. Chama `Mark(target, pos, ARC_EMarkSource.PLAYER)` (INF-04-T6).

## INF-04-T2 — Linha de visão e congelamento

`ARC_Mark` (dados):

```
class ARC_Mark
{
    IEntity m_Target;            // null no ponto
    vector m_vPos;               // posição atual ou congelada
    int m_eKind;                 // ARC_EMarkKind: SOLDIER, VEHICLE, POINT
    int m_eSource;               // ARC_EMarkSource
    float m_fExpiresAt;
    float m_fLastSeen;
    bool m_bFrozen;
    ARC_Squad m_Squad;           // esquadrão do alvo (para o "V" e o anúncio), pode ser null
}
```

No `Tick` (0,2 s), para cada marca com alvo e não congelada:

1. `IsVisible(target)`: origem na câmera (`GetGame().GetWorld().GetCurrentCamera(mat)`, apêndice A §1), destino `target.GetOrigin() + 1,5 m` em Y; `TraceParam` com `TraceFlags.WORLD | TraceFlags.ENTS` e exclusão do corpo do jogador e do veículo dele (padrão de `World/ARC_Visibility.c:22-34`); `TraceMove` (apêndice A §1). Visível se a fração ≥ 0,99 **ou** se a `TraceEnt`, subida à raiz (`GetRootParent()`), é o alvo.
2. Visível: `m_vPos = target.GetOrigin()`, `m_fLastSeen = agora`.
3. Não visível por mais de `mark.lostAfterSec`: `m_bFrozen = true` e a marca fica em `m_vPos` até expirar. Log `LOS lost <s>s: frozen at <pos>`.
4. O alvo foi apagado (corpo limpo pela limpeza): a marca fica no último `m_vPos` (congela) até expirar. **Morte e queda não mudam nada** (§1.4).

A marca expira em `m_fExpiresAt` e sai da lista. Sem marcas, o tick sai logo (custo ≈ 0).

## INF-04-T3 — Marcador no mundo e no mapa

**`ARC_MarkHud`** (camada 9500, `ROOT_SORT` próprio; molde do `ARC_WorldMarker`):

- `StaticUpdate()` por quadro, só projeção (`ProjWorldToScreen`, apêndice A §9) das marcas de `ARC_MarkModule.Get().GetActiveMarks()`; some com painel aberto, com o mapa de tela cheia aberto (mesmo teste `IsScreenMapOpen` do `UI/ARC_EnemyIntel.c`) e sem `MRK`.
- `"BRACKETS"`: texto `[   ]` centrado no ponto de mira (alvo + 1 m), cor `mark.color`, e a distância em metros embaixo (`%1 m`, inteiro). `"DIAMOND"`: `◆` acima do alvo (se a fonte não tiver o glifo, registrar e usar `<>`). `"MAP_ONLY"`: nada no mundo.
- Marca atrás da câmera: não desenha (sem seta na borda nesta fase).
- Até `mark.maxActive` conjuntos de widgets, criados uma vez e reusados.

**`ARC_MarkMap`** (cópia do padrão do `Support/ARC_FireSupportMap.c`):

- Assina `SCR_MapEntity.GetOnMapOpen()`/`GetOnMapClose()` (`:43-50`, `:85`); com o mapa aberto em modo de tela cheia, cria um `CanvasWidget` próprio (`:197-205`, apêndice A §16) e desenha um ponto `mark.color` por marca, convertendo a posição do mundo para a tela do mapa do mesmo jeito que o `ARC_FireSupportMap` faz.
- Se o `CanvasWidget` falhar: `[ARC][MRK] CanvasWidget creation failed; no map drawing (R-63)` uma vez, e só o marcador do mundo.
- Na E7, a dívida "classe comum para os desenhos do mapa do `ART` e do `MRK`" fica registrada, para depois da S6.

## INF-04-T4 — Conhecimento e prioridade para a IA aliada

Para cada esquadrão aliado (mesma facção do jogador) com líder ativo (`GetLeader()`, E1) a ≤ `mark.allyRadiusM` do **alvo**:

**Plano A (S10 aprovou), só SOLDIER e VEHICLE:**

```
SCR_AIGroupUtilityComponent gu = SCR_AIGroupUtilityComponent.Cast(squad.m_Group.FindComponent(SCR_AIGroupUtilityComponent));
gu.m_Perception.AddOrUpdateGunshot(target, pos, targetFaction, timestamp, false);
```

Molde do `gu` em `Command/ARC_SquadCommandModule.c:155-159`. Assinatura **[doc online, versão a confirmar]**; `timestamp` na unidade e no relógio que a S10 achou no chamador vanilla. O ponto (POINT) não injeta (o `shooter` é `notnull`). Vale também para o esquadrão que o jogador lidera.

**Ordem com prazo (sempre, A ou B; `D-95`):** só para esquadrões **livres**:

- não é o esquadrão do jogador (`m_bPlayerSquad`, `m_bPlayerLeads`), nem está em `ARC_EOrder.PLAYER_COMMAND`, nem em missão do `ART` (equipe de morteiro);
- nenhum membro viu um inimigo há menos de 10 s (constante `BUSY_SEEN_SEC = 10`, mesmo padrão de percepção de `Player/ARC_BodySwapModule.c:255-271`; no máximo 6 membros lidos por esquadrão).

Esquadrão livre: `director.RequestFocus(squad, pos, mark.focusSec)`:

```
void RequestFocus(ARC_Squad s, vector pos, float durationSec)
{
    ARC_WaypointUtil.Assign(s, ARC_Resources.WP_SEARCH_DESTROY, pos, 30, false);   // Director/ARC_WaypointUtil.c:10
    s.m_fPlannerHoldUntil = ARC_Util.Now() + durationSec;
    ARC_Log.Info("ESC", string.Format("Focus squad=%1 pos=%2 sec=%3", s.m_iId, pos.ToString(), durationSec));
}
```

O `ARC_OrderPlanner` pula o esquadrão enquanto `now < m_fPlannerHoldUntil` (o mesmo campo serve à trava do flanqueio da E6). Ao expirar, o planejador volta a mandar sozinho.

**Contagem:** `shared=<n>` = esquadrões que receberam o conhecimento (plano A) ou a ordem; `focused=<n>` = os que receberam a ordem.

## INF-04-T5 — Anúncio em texto

Se `mark.announce` e passou `mark.announceCooldownSec` desde o último anúncio e algum esquadrão aliado recebeu (`shared ≥ 1`):

1. Quem fala: o líder do esquadrão aliado mais próximo do jogador entre os que receberam; nome por `SCR_CharacterIdentityComponent.GetFormattedFullName` (apêndice A §15). Sem identidade: não anuncia.
2. Direção do jogador ao alvo em 8 pontos (`mrk.dir_n` … `mrk.dir_nw`; 0° = norte, faixas de 45° centradas), pelo ângulo no plano XZ.
3. Distância do jogador ao alvo arredondada a 50 m (constante de apresentação `ROUND_M = 50`; mínimo 50).
4. `ARC_Notify.Show(string.Format(ARC_Loc.T("mrk.announce"), nome, direção, metros))`.
5. Marca de ponto também anuncia ("Contato" vale para o ponto que o jogador apontou).

Sem aliado por perto: sem anúncio; a marca aparece mesmo assim. A voz fica para a Fase 6 (`D-97`); o `m_OnTargetMarked` é o gancho.

## INF-04-T6 — API pública, convivência com o "V" e resumo

**API (`D-99`):**

```
//! Marca um alvo. source = PLAYER (tecla) ou SUPPORT (drone da SEQ-02, Fase 4).
//! target pode ser null (ponto). Devolve a marca criada ou renovada.
ARC_Mark Mark(IEntity target, vector pos, int source);
void GetActiveMarks(notnull array<ARC_Mark> outMarks);   // a UI só lê
bool IsSquadMarked(ARC_Squad s);                          // alguma marca ativa com m_Squad == s
static ARC_MarkModule Get();
```

`Mark` cria/renova a marca, faz INF-04-T4 e T5, dispara `m_OnTargetMarked(target, pos, source)` e escreve o log. Nesta fase, só a tecla chama com `PLAYER`.

**Convivência com o "V" (`D-73`, `QT-36`):** em `ARC_EnemyIntel`, no laço que monta os esquadrões inimigos conhecidos (`UI/ARC_EnemyIntel.c:137-145` e `:177-187`): se `mark.hideIntelOfMarkedSquad` e `ARC_MarkModule.Get()` não nulo e `IsSquadMarked(enemy)`, pular esse esquadrão. A marca dura pouco; o "V" volta sozinho quando ela expira.

**Resumo:** `[ARC][MRK] Summary t=<s> marks=<n> sharedTo=<soma de shared> announced=<n> losLost=<n> costMs=<...>`.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `ARC_AimPoint.ComputeInto`, `ARC_AimResult` | já compila (`Player/ARC_AimPoint.c:10-12, 34, 86-87`) |
| `GetCurrentCamera`, `TraceParam`, `TraceMove`, `TraceFlags` | apêndice A §1 |
| `ProjWorldToScreen` | apêndice A §9 |
| `CanvasWidget`, `SCR_MapEntity.GetOnMapOpen` | apêndice A §16; já compila (`Support/ARC_FireSupportMap.c:43-50, 197`) |
| `GetCompartments`, `GetOccupant` | apêndice A §5 |
| `PerceptionComponent.GetTargetsList`, `BaseTarget.GetTimeSinceSeen` | apêndice A §6; já compila (`UI/ARC_EnemyIntel.c:128-131`) |
| `SCR_CharacterIdentityComponent.GetFormattedFullName` | apêndice A §15 |
| `SCR_AIGroupUtilityComponent` pelo grupo | já compila (`Command/ARC_SquadCommandModule.c:155-159`) |
| `SCR_AIGroupUtilityComponent.m_Perception`, `SCR_AIGroupPerception.AddOrUpdateGunshot` | **[doc online, versão a confirmar]** (S10) |
| `ARC_WaypointUtil.Assign`, `ARC_Resources.WP_SEARCH_DESTROY` | já compila (`Director/ARC_WaypointUtil.c:10`, `Core/ARC_Resources.c:12`) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `mrk.announce` | %1: Contato, %2, %3 metros! | %1: Contact, %2, %3 meters! |
| `mrk.dir_n` | norte | north |
| `mrk.dir_ne` | nordeste | northeast |
| `mrk.dir_e` | leste | east |
| `mrk.dir_se` | sudeste | southeast |
| `mrk.dir_s` | sul | south |
| `mrk.dir_sw` | sudoeste | southwest |
| `mrk.dir_w` | oeste | west |
| `mrk.dir_nw` | noroeste | northwest |
| `mrk.no_target` | Nada para marcar | Nothing to mark |
| `mrk.distance` | %1 m | %1 m |

## 5. Linhas de log

| Nível | Linha |
|---|---|
| INFO | `[ARC][MRK] Mark target=<prefab|point> kind=SOLDIER|VEHICLE|POINT dist=<m> picked=DIRECT|TOLERANCE shared=<n> focused=<n> announced=0|1 source=PLAYER` |
| INFO | `[ARC][MRK] Renew target=<prefab|point> sec=<s>` |
| INFO | `[ARC][MRK] LOS lost <s>s: frozen at <pos>` |
| INFO | `[ARC][MRK] Expired target=<prefab|point> frozen=<b>` |
| INFO | `[ARC][MRK] Knowledge plan=A|B groups=<n>` (uma vez por partida, no primeiro `Mark`) |
| INFO | `[ARC][ESC] Focus squad=<id> pos=<pos> sec=<s>` |
| DEBUG | `[ARC][MRK] LOS traces=<n> ms=<f>` |
| INFO | `[ARC][MRK] Summary t=... marks= sharedTo= announced= losLost= costMs=` |

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| INF-04: marcar inimigo visível | `Mark ... kind=SOLDIER` com `dist` coerente | ≥ 3 marcas numa sessão |
| Aliados próximos engajam | `shared ≥ 1` e `[ARC][ESC] Focus squad=...`; depois, contato desse esquadrão com o alvo (linhas do `ESC` de contato ou a ação do grupo) | em ≥ 1 marca com aliado a ≤ 300 m |
| Marcador na tela e no mapa | relato do usuário; nenhuma linha `CanvasWidget creation failed` | — |
| Some da vista por 3 s | `LOS lost 3.0s: frozen at ...` | quando o alvo some |
| §1.4 | nenhuma linha do `MRK` entre a morte do alvo e o `Expired` (o `Expired` sai no tempo, não na morte) | conferir 1 caso |
| Limite de 3 | nunca mais de 3 marcas ativas (DEBUG `LOS traces ≤ 3`) | — |
| "V" escondido | o usuário não vê o "V" sobre o esquadrão marcado | relato |
| Custo | `MRK Summary ... costMs ≤ 0.10` | último `Summary` |
| RNF-05 | `RNF05-sem-mrk`: nenhuma exceção; o "V" continua funcionando | `fumaca.sh` |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E3 (marcação de inimigos)
O que mudou: apertar <botão do meio> marca o inimigo, o veículo ou o ponto para onde você olha.
  Aparecem colchetes amarelos com a distância e um ponto amarelo no mapa. Um aliado anuncia em texto,
  e os esquadrões aliados livres a até 300 m vão atrás do alvo.
Experimente à vontade: marque inimigos perto e longe (até 1000 m), um blindado, um ponto no chão;
  deixe o alvo sumir atrás de um morro; marque de novo o mesmo alvo; marque 4 coisas seguidas.
Padrões em uso (diga se quiser outro):
  - tecla: botão do meio (tecla ARC_Mark)
  - estilo: colchetes amarelos com distância e ponto no mapa (mark.style, mark.color)
  - o "V" do grupo marcado some enquanto a marca durar (mark.hideIntelOfMarkedSquad)
  Nota: a marca não muda quando o alvo morre; ela some só quando o tempo acaba (regra do mod, sem
  confirmação de abate).
O que o agente vai ler: cada "Mark", "Focus", "LOS lost" e o resumo do minuto (MRK Summary).
```

## Registro de implementação

*(vazio — preencher ao concluir: plano A ou B do conhecimento; unidade do `timestamp`; glifo do losango; mapa; quadro de evidências marcado)*
