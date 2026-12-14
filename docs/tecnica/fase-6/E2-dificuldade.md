# E2 — Dificuldade (PRG-03)

> **Objetivo:** as predefinições Fácil, Normal, Difícil e Personalizado mudam, durante a partida inteira, a precisão e a reação da IA **inimiga**, o dano que o jogador recebe, o tempo dele no estado caído, os PR ganhos e o XP (este, guardado para a E3). "Normal" joga exatamente como hoje.
> **Requisitos:** PRG-03. Tarefas PRG-03-T1 a PRG-03-T5.
> **Decisões:** `D-146`, `D-147`, `D-162`; `D-99` (ganchos da Fase 3), `D-34`. **Riscos:** `R-113`, `R-114`, `R-118`.
> **Depende de:** E1 (`ARC_MatchRules`); E0, linhas S27 da tabela de decisão (níveis, reação, persistência). Sem a S27 (`skill=MISSING`), faça as tarefas T2 a T5 e registre a T1 como "sem efeito na IA" (plano D).
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][CORE] Match rules mode=FREE difficulty=EASY ai=0.60 react=0.50 dmg=0.60 downed=1.33 pts=1.50 xp=0.80 live=1
> [ARC][PRG] Difficulty applied preset=EASY skillLevel=<nível> reaction=SKILL|PERCEPTION|NONE
> [ARC][ESC] AI skill set n=<k> faction=<inimiga> level=<nível>
> [ARC][WND] Player hit scale=<wounds x dmg>
> [ARC][REQ] Earn reason=<r> pts=<base x earn x pts>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-63` | Normal = hoje (tudo 1,0, nada chamado na IA). Fácil: IA 0,6, reação +0,5, dano 0,6, caído ×1,33 (60 s), PR 1,5×, XP 0,8×. Difícil: IA um nível acima do padrão do jogo (se a S27 achar), dano 1,25, caído ×0,67 (30 s), PR 0,8×, XP 1,3×. Aliados com a IA do jogo | `difficulty.easy.*`, `normal.*`, `hard.*`, `difficulty.applyToAllies = false` |
| `QT-64` | "Personalizado" = linha da F10 com os valores de `difficulty.custom` (padrão = Normal) | `difficulty.custom.*` |

A tabela da especificação (Normal = IA 80%, reação +20%, dano 80%) fica escrita na `QT-63`. Se o usuário a escolher, só os números de `difficulty.normal` mudam.

## Regras que valem nesta etapa

- **Escritor único (`D-146`).** Só `ARC_SquadFactory.ApplyDifficulty` chama `SetAISkill`, `ResetAISkill` ou `SetPerceptionFactor`. Ao fim da etapa, `grep -rn "SetAISkill\|ResetAISkill\|SetPerceptionFactor" ArcadeSkirmish/scripts` só acha `Director/ARC_SquadFactory.c` e a sonda. Registrar a saída.
- **Nada com fator 1,0.** No Normal, nenhuma chamada na IA (o log diz `skill=untouched`).
- **Só inimigo.** Nenhuma chamada para a facção do jogador, a não ser com `applyToAllies = true`.
- **Toda criação de soldado inimigo passa pelo `ARC_SquadFactory`** (`R-114`). Conferência: `grep -rn "SpawnEntityPrefab\|SpawnCharacterInCompartment" ArcadeSkirmish/scripts/Game/ARC` e, para cada achado fora do `ARC_SquadFactory`, anotar no registro se cria inimigo (e, se criar, chamar `ARC_SquadFactory.ApplyDifficulty` no mesmo lugar). Guarnição do `ART` e tripulações de apoio (`SEQ`) são aliadas.
- **Vale a partida inteira.** Mudar a dificuldade na F10 só vale no próximo início ou recomeço. O F11 não mostra a dificuldade.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_MatchRules.c` | `m_bDifficultyLive = true`; `Build` aplica o preset; `SkillLevelFor(...)` (PRG-03-T1) |
| `Director/ARC_SquadFactory.c` | `static void ApplyDifficulty(IEntity agent, string faction)`, chamado nos três caminhos de criação (`:48-56`, `:115-121`, `:183-189`) e no `SpawnMotorized` (`:70`); plano B da reação (PRG-03-T1, T2) |
| `Director/ARC_DirectorModule.c` | Chama `ARC_SquadFactory.TickReaction()` a 1 Hz, só com `reactionMode = "PERCEPTION"` (PRG-03-T2) |
| `Infantry/ARC_WoundModule.c` (Fase 3) | Dano do jogador × `PlayerDamageMult()`; `GetDownedTime(true)` × `DownedMult()` (PRG-03-T3) |
| `Economy/ARC_RequisitionModule.c` (Fase 4, dono do `Earn`) | `basePts × req.earnMultiplier × PointsMult()` (PRG-03-T3) |
| `UI/ARC_SetupPage.c` | Linha "Dificuldade" com setas: Fácil, Normal, Difícil, Personalizado (PRG-03-T4) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F6-dificuldade/` | **Novo** preset (PRG-03-T5) |

## 2. Tarefas

## PRG-03-T1 — Precisão da IA inimiga pelo nível de habilidade

1. `ARC_MatchRules.SkillLevelFor(float aiAccuracy, int stepUp)`: devolve o nível de `EAISkill` a usar, ou `-1` para "não mexer". Tabela fixa escrita a partir da S27 (§8 da E0): o fator mais próximo da taxa de acerto medida por nível, relativa ao padrão. `aiAccuracy = 1,0` e `stepUp = 0` → `-1`. `stepUp = 1` → um nível acima do padrão, se existir; senão `-1` com `Warn "Difficulty stepUp unavailable"` uma vez.
2. `ARC_SquadFactory.ApplyDifficulty(IEntity agent, string faction)`:
   ```c
   static void ApplyDifficulty(IEntity agent, string faction)
   {
   	ARC_Core core = ARC_Core.Get();
   	if (!core || !agent)
   		return;
   	ARC_MatchRules r = core.GetRules();
   	if (!r || !r.m_bDifficultyLive)
   		return;
   	if (faction == core.GetPlayerFaction() && !core.GetConfig().difficulty.applyToAllies)
   		return;
   	int level = r.SkillLevelFor(r.m_fAiAccuracy, r.m_iAiSkillStepUp);
   	if (level < 0)
   		return;                                   // Normal: nada chamado (D-147)
   	SCR_AICombatComponent comb = SCR_AICombatComponent.Cast(agent.FindComponent(SCR_AICombatComponent));
   	if (comb)
   		comb.SetAISkill(level);                   // [doc online]; onde fica o componente: S27
   	s_iSkillSet++;
   }
   ```
3. Chamado logo depois de cada soldado criado nos três caminhos de criação e nas tripulações do `SpawnMotorized`. Um `Info` por esquadrão (não por soldado): `[ARC][ESC] AI skill set n=<k> faction=<f> level=<nível>`.
4. Se a S27 mostrou `persist=RESET`: o mesmo nível é reaplicado no rodízio da reação (T2), a 1 Hz, só nos soldados a até `reactionRangeM`.
5. No `StartSkirmish`, uma linha: `[ARC][PRG] Difficulty applied preset=<p> skillLevel=<nível|untouched> reaction=<modo>`.

## PRG-03-T2 — Reação

- `reactionMode = "SKILL"` (padrão, se a S27 mediu o tempo até o primeiro tiro mudando com o nível): nada a mais; a linha "reação" da tabela usa o mesmo nível (desvio registrado: um parâmetro físico para duas linhas).
- `reactionMode = "PERCEPTION"` (plano B, se a S27 mostrou `perception=OVERWRITTEN` mas o nível não mudou a reação): `ARC_SquadFactory.TickReaction()` a 1 Hz, chamado pelo tick do diretor, percorre só os soldados inimigos vivos a até `reactionRangeM` do jogador e faz `SetPerceptionFactor(GetPerceptionFactor() / (1 + aiReactionAdd))`. Custo medido no `Summary` do `ESC` (`reactMs=`).
- `reactionMode = "NONE"` (plano C): nada; `Warn "Difficulty reaction unavailable"` uma vez.

## PRG-03-T3 — Dano, caído e PR

1. **Dano do jogador** (`WND`, `fase-3/E4`, onde hoje está `ctx.damageValue *= wounds.playerDamageScale`): passa a `ctx.damageValue *= wounds.playerDamageScale * rules.PlayerDamageMult()`. DEBUG por golpe: `[ARC][WND] Player hit scale=<produto>`.
2. **Caído** (`WND.GetDownedTime(bool isPlayer)`, `fase-3/E5`): para o jogador, `wounds.downedTimeSec * rules.DownedMult()`, limitado a 5–300 s. A IA continua com `aiDownedTimeSec`. Log no momento da queda: `[ARC][WND] Downed limit=<s> player=1`.
3. **PR** (`Earn`, `fase-4/E5`): `pts = Math.Round(basePts * cfg.req.earnMultiplier * rules.PointsMult())`. A linha `Earn reason=` já traz `pts=`.
4. **XP**: só guardado (`rules.XpMult()`); a E3 aplica.
5. Sem `WND`: a linha de regras escreve `dmg=n/a downed=n/a`. Sem `REQ`: `pts=n/a`.

## PRG-03-T4 — Linha "Dificuldade" na F10

1. Setas sobre `EASY`, `NORMAL`, `HARD`, `CUSTOM`; texto pelas chaves da §4. A chave antiga "Normal (disponível na Fase 6)" sai.
2. Sob a linha, uma frase curta do preset escolhido (chave `setup.diff_hint_<p>`), sem números.
3. `CUSTOM` usa `difficulty.custom` do `config.json` (o usuário edita lá; nenhuma tela de valores).
4. O valor vai para `lastSetup.difficulty` no `MakeSetup` e vale no próximo `StartSkirmish`.

## PRG-03-T5 — Preset `F6-dificuldade`

`tools/testes/F6-dificuldade/`: `settings.patch.json` com `lastSetup.difficulty = "EASY"`; `config.patch.json` com `profile.file = "profile-test.json"` e `logging.wnd = "DEBUG"`. `LEIA.txt`: "Partida em Fácil; jogue e leve uns tiros".

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `SCR_AICombatComponent.SetAISkill(EAISkill)`, `GetAISkillDefault`, `ResetAISkill` | [doc online, versão a confirmar] | S27; plano D: sem efeito na IA |
| `SCR_AICombatComponent.SetPerceptionFactor`, `GetPerceptionFactor` | [doc online, versão a confirmar] | S27; só no plano B |
| `IEntity.FindComponent` | apêndice A | Conhecida |
| Ganchos do `WND` e o `Earn` | `fase-3/E4`, `fase-3/E5`, `fase-4/E5` (no código pelo portão) | Conhecidos |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `setup.diff_EASY` | Fácil | Easy |
| `setup.diff_NORMAL` | Normal | Normal |
| `setup.diff_HARD` | Difícil | Hard |
| `setup.diff_CUSTOM` | Personalizado | Custom |
| `setup.diff_hint_EASY` | Inimigos menos certeiros; você aguenta mais. | Enemies less accurate; you last longer. |
| `setup.diff_hint_NORMAL` | O jogo como ele é. | The game as it is. |
| `setup.diff_hint_HARD` | Inimigos mais certeiros; você aguenta menos. | Enemies more accurate; you last less. |
| `setup.diff_hint_CUSTOM` | Valores do arquivo de configuração. | Values from the config file. |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Normal = hoje | Com `NORMAL`: `Match rules ... ai=1.00 ... live=1`, `Difficulty applied ... skillLevel=untouched`, nenhuma `AI skill set` |
| Só inimigo | Com `EASY`: `AI skill set n=<k> faction=<inimiga>` em cada esquadrão inimigo; nenhuma com a facção do jogador |
| Escritor único | `grep` da regra só acha `ARC_SquadFactory.c` e a sonda (registro) |
| Dano | Com `EASY` e `logging.wnd = "DEBUG"`: `Player hit scale=0.60` (× `wounds.playerDamageScale`) |
| Caído | `Downed limit=60 player=1` no Fácil; `30` no Difícil; `45` no Normal |
| PR | `Earn reason=SECTOR pts=<base × 1,5>` no Fácil |
| Vale a partida | Trocar a dificuldade na F10 no meio da partida não muda `Match rules` até o próximo `Skirmish started` |
| Custo | Com `PERCEPTION`: `[ARC][ESC] Summary ... reactMs=<ms>` < 0,1 |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E2 (dificuldade)
O que mudou: a linha "Dificuldade" da F10 tem setas: Fácil, Normal, Difícil, Personalizado. Normal é o
  jogo de hoje. No Fácil os inimigos erram mais e demoram mais a reagir, você leva menos dano, fica
  caído mais tempo e ganha mais PR; no Difícil, o contrário. Vale a partida inteira (muda no recomeço).
Experimente à vontade: uma partida em Fácil e outra em Difícil, uns 10 min cada.
Padrões em uso: QT-63 (Normal = hoje; Fácil e Difícil em volta; aliados com a IA do jogo), QT-64
  (Personalizado = valores do config.json). Troque em difficulty.* no config.json.
O que o agente vai ler: Match rules, Difficulty applied, AI skill set, Player hit scale, Downed limit,
  Earn reason.
Pergunta: a diferença entre Fácil e Difícil se sentiu? A tabela da especificação (Normal mais fácil
  que hoje) seria melhor?
```

## Registro de implementação

*(vazio — preencher ao concluir: tabela fator → nível escrita a partir da S27; modo de reação usado; saída dos `grep` das regras; lista dos lugares que criam soldado fora do `ARC_SquadFactory` e o que cada um cria)*
