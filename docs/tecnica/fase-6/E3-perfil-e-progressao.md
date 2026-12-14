# E3 — Perfil e progressão (PRG-01)

> **Objetivo:** o jogador ganha XP, sobe de nível, conquista medalhas e desbloqueia variantes de kit e cosméticos, tudo guardado no perfil entre sessões. Nada disso aparece durante a partida: o resultado da partida (XP, nível, medalhas) aparece só na tela de resultado, e o perfil acumulado numa página própria, aberta pela F10. O perfil pode ser zerado com confirmação dupla.
> **Requisitos:** PRG-01 (menos o tempo de voo, as missões aéreas e três medalhas, que são da E7). Tarefas PRG-01-T1 a PRG-01-T8.
> **Decisões:** `D-144`, `D-148`, `D-149`, `D-157`, `D-160`; `D-111` (resultado sem abates), `D-116` (molde do uniforme). **Riscos:** `R-115`, `R-116`, `R-117`, `R-119`, `R-130`.
> **Depende de:** E1 (`ARC_ProfileStore`, `ARC_ProgressModule`), E2 (`XpMult`, dificuldade da partida). E0: S28 (formato), S33 (uniforme; sem ela, o uniforme fica fora e o registro diz isso).
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][PRG] Profile autosave pending=1 seq=<n>
> [ARC][PRG] Session merged reason=END|DECIDED|SHUTDOWN xp=+<n> level=<a>-><b> medals=+<lista|none> unlocks=+<lista|none>
> [ARC][PRG] Pending session recovered xp=+<n>
> [ARC][PRG] Unlocks level=<n> items=<lista>
> [ARC][REQ] Kit variant added role=<r> weapon=<prefab>
> [ARC][PRG] Profile reset backup=<base>.reset.json
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-68` | XP: infantaria 10, veículo leve 25, blindado 75, aeronave 100, setor com você 50, setor do esquadrão 25, resgate 15, vitória 200, partida de 10 min ou mais 50 (missão aérea 75 na E7), tudo × fator de XP da dificuldade; 30 níveis; do nível n ao n+1, 1.000 × n XP | `profile.xp.*`, `profile.maxLevel = 30`, `profile.xpPerLevel = 1000` |
| `QT-69` | 8 medalhas, avaliadas e mostradas só no fim; variante de arma da mesma função no kit, uma função por nível (3, 6, 9, 12, 15, 18: fuzileiro, médico, metralhador, sapador, antitanque, atirador); títulos nos níveis 2, 5, 10, 20, 30; cor de destaque das telas do mod nos níveis 5, 15, 25; uniforme no nível 8 se a S33 deixar; abates por tipo de alvo só na página de perfil; zerar por botão com duas confirmações | `profile.unlockKitLevels`, `unlockTitleLevels`, `unlockColorLevels`, `unlockUniformLevel`, `profile.showKillStats = true` |

**As 8 medalhas** (lista ao usuário, "com aprovação da direção criativa"):

| Id | Nome (pt_br) | Condição | Etapa |
|---|---|---|---|
| `ten_one_life` | 10 abates numa única vida | 10 créditos `m_OnKillCredited` entre duas mortes do jogador, numa partida | E3 |
| `five_sectors` | Capturar 5 setores numa escaramuça | 5 setores com `PLAYER_PRESENT` numa partida | E3 |
| `first_win` | Primeira vitória | primeira partida decidida a favor do jogador | E3 |
| `ten_revives` | Resgatar 10 aliados | 10 resgates na carreira | E3 |
| `hard_win` | Vencer no Difícil | vitória com `difficulty = HARD` | E3 |
| `autorot_crew` | Descida controlada com toda a tripulação viva | E7 | E7 |
| `ten_air_missions` | Cumprir 10 missões de apoio aéreo | E7 | E7 |
| `one_hour_flight` | 1 hora de voo | E7 | E7 |

## Regras que valem nesta etapa

- **§1.4 (`D-144`).** Entre `Skirmish started` e `Session merged`, nenhuma linha `[ARC][PRG]` com `xp=` ou `medal`, nenhum `Notify:` com texto de progresso, nada no F6 ou no HUD. O buffer não aparece na página de perfil. O `grep -n "kill" UI/ARC_ResultPage.c UI/ARC_ProfilePage.c` continua vazio (as chaves usam `ten_one_life`, `killsInfantry` fica só no DTO e na tabela de estatística, com rótulo pela chave `prg.stat_infantry`).
- **Sem estatística por arma (`D-149`).** O `m_OnKillCredited` não muda; nenhuma leitura de arma.
- **Desbloqueio vale da escaramuça seguinte.** A lista de variantes do `REQ` é montada no `OnSkirmishStart` com o perfil somado.
- **Nada no HUD herdado** (RNF-07): título e cor só nas páginas do mod (`ARC_PanelMenu`).
- **Gravação fora do tick.** Só no fim, a cada `autosaveSec` e no `Shutdown`, sempre pelo `ARC_ProfileStore.SaveSafe`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Progress/ARC_SessionStats.c` | **Novo.** Buffer da partida (PRG-01-T1) |
| `Progress/ARC_XpTable.c` | **Novo.** XP por fonte e curva de níveis (PRG-01-T2) |
| `Progress/ARC_MedalBook.c` | **Novo.** As 8 medalhas e a avaliação no fim (PRG-01-T3) |
| `Progress/ARC_Unlocks.c` | **Novo.** Desbloqueios por nível (PRG-01-T6) |
| `Progress/ARC_ProgressModule.c` | Assina eventos; buffer; autosave; merge (PRG-01-T1, T4, T8) |
| `Config/ARC_ProfileStore.c` | `SavePending`, `Merge`, `RecoverPending`, `Reset` (PRG-01-T4, T7) |
| `Economy/ARC_KitCatalog.c` (Fase 4) | Variantes por função quando desbloqueadas (PRG-01-T6) |
| `Economy/ARC_ReqCatalog.c` (Fase 4) | Item de kit da variante (e do uniforme, se a S33 deixar) (PRG-01-T6) |
| `UI/ARC_ResultPage.c` (Fase 4) | Bloco de progresso (PRG-01-T5) |
| `UI/ARC_ProfilePage.c` | **Novo.** Página de perfil e "Zerar" (PRG-01-T7) |
| `UI/ARC_SetupPage.c` | Botão "Perfil" (PRG-01-T7) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F6-perfil/` | **Novo** preset (PRG-01-T8) |

## 2. Tarefas

## PRG-01-T1 — Buffer da partida (`ARC_SessionStats`)

```c
// Progress/ARC_SessionStats.c (PRG-01-T1) - esboco
class ARC_SessionStats
{
	ref ARC_ProfileStats m_Stats = new ARC_ProfileStats();   // mesmo DTO do perfil
	int m_iRawXp;                    // antes do fator da dificuldade
	int m_iLifeCredits;              // creditos desde a ultima morte (medalha ten_one_life)
	int m_iMatchSectors;             // setores com PLAYER_PRESENT nesta partida
	ref array<string> m_aMatchFlags = {};   // "ten_one_life", "five_sectors", "won", "won_hard", ...
	float m_fStartedAt;
	string m_sDifficulty;
	void Reset(string difficulty);
}
```

O `ARC_ProgressModule` assina no `OnSkirmishStart` e remove no `OnSkirmishEnd` e no `Shutdown`:

| Evento (dono) | O que soma | XP bruto |
|---|---|---|
| `m_OnKillCredited(victim, reason, factor)` (Fase 3) | personagem → `killsInfantry`; veículo → `ARC_VehicleClass.OfEntity`: `LIGHT`/`TRANSPORT` → `killsLight`, `ARMOR` → `killsArmor`, `HELI_*` → `killsAir`; `UNKNOWN` não conta. `m_iLifeCredits++`; ao chegar a 10, flag `ten_one_life` | `xp.infantry/light/armor/air` × `factor` (arredondado) |
| `m_OnPlayerKilled` (Fase 1) | `deaths++`; `m_iLifeCredits = 0` | — |
| `m_OnSectorOwnerChanged(i, old, new, flags)` (Fase 4) | `new` = facção do jogador e `flags & PLAYER_PRESENT` → `sectors++`, `m_iMatchSectors++` (5 → flag `five_sectors`); só `LED_SQUAD_PRESENT` → nada a contar | `xp.sector` / `xp.squadSector` |
| `m_OnCharacterRevived(revived, reviver)` (Fase 3) | `reviver` = corpo do jogador → `revives++` | `xp.revive` |
| `m_OnSkirmishDecided(winner)` (Fase 4) | vencedor = facção do jogador → `wins++`, flag `won`; com `HARD`, `hardWins++` e flag `won_hard`. Dispara o merge (T4) | `xp.victory` |

Nenhum aviso, nenhum log com valor durante a partida: só DEBUG sem número (`[ARC][PRG] Session event src=<evento>`), desligado por padrão.

## PRG-01-T2 — XP e níveis (`ARC_XpTable`)

1. `static int LevelFor(int xp, ARC_CfgProfile cfg)`: soma `xpPerLevel × n` para n = 1, 2, … até passar o XP; limite `maxLevel`.
2. `static int XpToNext(int xp, ARC_CfgProfile cfg)` e `Progress01(...)` para a barra.
3. No merge: `xpGanho = Math.Round(m_iRawXp × rules.XpMult())`; partida com `≥ 600 s` (de `Skirmish started` ao merge) soma `xp.played10min` antes do fator.

## PRG-01-T3 — Medalhas (`ARC_MedalBook`)

1. Tabela fixa das 8 (§ "Padrões"). `static void Evaluate(ARC_Profile afterMerge, ARC_SessionStats s, array<string> outNew)`: as de partida pelas flags do buffer; as de carreira pelos totais do perfil já somado (`revives ≥ 10`, `wins ≥ 1`). Só entram em `outNew` as que o perfil ainda não tem.
2. As três da E7 ficam na tabela com a condição "sempre falsa" até a E7 (comentário `// E7`).

## PRG-01-T4 — Merge, autosave e recuperação

1. **Autosave.** No tick de 2 s, a cada `profile.autosaveSec` com o core em `RUNNING`: `store.SavePending(buffer.m_Stats, buffer.m_iRawXp, buffer.m_aMatchFlags)` copia o buffer para o bloco `pending` do DTO (sem somar), `hasPending = true`, `SaveSafe("autosave")`. Log `[ARC][PRG] Profile autosave pending=1 seq=<n>` (sem XP).
2. **Merge.** Uma vez por partida (`m_bMerged`), no primeiro destes: `m_OnSkirmishDecided`, `OnSkirmishEnd`, `Shutdown`. Passos: XP com o fator (T2); `profile.xp += xp`; `profile.stats.Add(buffer)` com `matches++`; nível novo; medalhas novas (T3); desbloqueios novos (T6); `hasPending = false`; `SaveSafe(reason)`. Log `Session merged reason=<r> xp=+<n> level=<a>-><b> medals=+<lista> unlocks=+<lista>`. O resultado fica em `ARC_ProgressModule.GetLastResult()` (XP ganho, nível antes e depois, progresso da barra, medalhas novas, desbloqueios novos) para a tela de resultado.
3. **Contraofensiva e recomeço** (Fase 4): começam outra partida; o `OnSkirmishStart` zera o buffer e o `m_bMerged`.
4. **Recuperação.** No `OnInit` do `PRG` (fora de partida), se o perfil carregado tem `hasPending`: soma o `pending` como no merge (sem medalhas de partida, que dependem da partida inteira), `Info "Pending session recovered xp=+<n>"`, grava.
5. **Sem a S28 `onGameEnd`:** o merge do `Shutdown` pode não chegar ao disco; o `pending` da última gravação periódica cobre (perda máxima de `autosaveSec`).

## PRG-01-T5 — Tela de resultado

Na `ARC_ResultPage` (`fase-4/E4`), abaixo de setores, pontos e "Melhor sequência", um bloco só com `PRG` ligado e com `GetLastResult()` válido:
- "+<n> XP" (um número só, sem detalhar fonte);
- "Nível <a> → <b>" e uma barra de 10 segmentos do progresso até o próximo;
- "Medalhas: <nomes>" (só as novas; nada se nenhuma);
- "Desbloqueado para a próxima partida: <itens>" (só os novos).

Nunca número de abates, nem por tipo. O `grep -n "kill" UI/ARC_ResultPage.c` continua vazio.

## PRG-01-T6 — Desbloqueios

1. `ARC_Unlocks.ForLevel(int level, ARC_CfgProfile cfg, array<string> out)`: ids na ordem dos níveis: `kit.RIFLEMAN.variant` (3), `kit.MEDIC.variant` (6), `kit.MG.variant` (9), `kit.SAPPER.variant` (12), `kit.AT.variant` (15), `kit.SNIPER.variant` (18); `title.<n>` nos níveis de título; `color.<n>` nos de cor; `uniform` no `unlockUniformLevel` (só se a S33 aprovou; senão nunca entra).
2. No merge, os ids novos vão para `profile.unlocks`; log `Unlocks level=<n> items=<lista>`.
3. **Variante de kit** (`ARC_KitCatalog.Build`, `fase-4/E6`): para cada função com `ARC_ProfileStore.IsUnlocked("kit.<ROLE>.variant")`, procurar no catálogo da facção outra arma principal **do mesmo tipo de arsenal** que a do kit padrão (fuzil para fuzil, metralhadora para metralhadora, fuzil de precisão para atirador). Achou: um segundo `ARC_Kit` com a mesma função, os mesmos itens e munição da arma nova; `[ARC][REQ] Kit variant added role=<r> weapon=<prefab>`. Não achou: DEBUG `Kit variant none role=<r>` uma vez. Nunca uma arma de outro tipo (`R-130`).
4. No `ARC_ReqCatalog`, o kit variante vira um item a mais na categoria de kits, com o mesmo preço, nome "Kit de <função> (variante)".
5. **Uniforme** (só com a S33): item "Uniforme alternativo" na categoria de kits, grátis, que troca só jaqueta e calça do corpo atual pelo caminho da S33, a pé, num setor aliado; não segue a troca de corpo (molde da `D-116`).
6. **Título e cor:** a página de perfil mostra o último título ganho; a cor de destaque (`color.<n>`, três tons fixos no código) muda só a cor do título das páginas do `ARC_PanelMenu`.

## PRG-01-T7 — Página de perfil e "Zerar"

1. `UI/ARC_ProfilePage.c`, uma `ARC_Page` no `ARC_PanelMenu`, aberta pelo botão "Perfil" (id `profile`) na F10, que só aparece com `PRG` ligado.
2. Conteúdo, lido de `ARC_ProfileStore.GetProfile()` (perfil somado; o buffer nunca aparece):
   - nível, título, XP e barra;
   - medalhas (as 8; as que faltam em cinza, com a condição);
   - desbloqueios;
   - estatísticas: partidas, vitórias, mortes, setores, resgates; tempo de voo e missões aéreas (a partir da E7); abates por tipo de alvo (infantaria, veículo leve, blindado, aeronave), só com `profile.showKillStats`.
3. **Zerar.** Botão "Zerar perfil" (id `reset`). Primeiro toque: o texto vira "Tem certeza? Toque de novo em 3 s" e o botão fica desligado por 3 s. Segundo toque (entre 3 e 10 s depois): caixa de confirmação "Apagar nível, XP, medalhas, desbloqueios e estatísticas? As assistências e o idioma ficam." com "Apagar" e "Cancelar". "Apagar": `store.Reset()` copia o principal para `<base>.reset.json`, cria perfil novo, grava; não toca no `settings.json` (`D-160`). Log `Profile reset backup=<base>.reset.json`. Passados 10 s sem o segundo toque, o botão volta ao normal.
4. Com uma partida em andamento, a página mostra o perfil somado das partidas encerradas e uma linha "A partida atual entra no perfil quando terminar."

## PRG-01-T8 — `Summary` e preset `F6-perfil`

1. `[ARC][PRG] Summary t=<s> saves=<n> pendingSaves=<n> costMs=<ms>` (sem XP durante a partida).
2. `tools/testes/F6-perfil/`: `profile.autosaveSec = 60`, `profile.xpPerLevel = 50`, `profile.file = "profile-test.json"`. `LEIA.txt`: "Jogue até ganhar ou perder um setor; feche o jogo pelo menu no meio de uma segunda partida".

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| Eventos das Fases 1, 3 e 4 | `01` §7; no código pelo portão | Conhecidos |
| `ARC_VehicleClass.OfEntity` | `fase-4/E5` (REQ-01-T2) | Conhecida |
| `ARC_KitCatalog`, `ARC_ReqCatalog`, `ARC_ResultPage` | `fase-4/E4`, `E6` | Conhecidas |
| Troca de jaqueta e calça | [doc online, versão a confirmar] | S33 |
| `ARC_PanelMenu`, `ARC_Page` | `01` §8 | Conhecida |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `prg.result_xp` | +%1 XP | +%1 XP |
| `prg.result_level` | Nível %1 → %2 | Level %1 → %2 |
| `prg.result_medals` | Medalhas: %1 | Medals: %1 |
| `prg.result_unlocks` | Desbloqueado para a próxima partida: %1 | Unlocked for the next match: %1 |
| `prg.page_title` | Perfil | Profile |
| `prg.current_match` | A partida atual entra no perfil quando terminar. | The current match is added when it ends. |
| `prg.stat_matches` / `_wins` / `_deaths` / `_sectors` / `_revives` | Partidas / Vitórias / Mortes / Setores capturados / Resgates | Matches / Wins / Deaths / Sectors captured / Revives |
| `prg.stat_infantry` / `_light` / `_armor` / `_air` | Infantaria / Veículos leves / Blindados / Aeronaves | Infantry / Light vehicles / Armor / Aircraft |
| `prg.medal_ten_one_life` | 10 abates numa única vida | 10 takedowns in a single life |
| `prg.medal_five_sectors` | Capturar 5 setores numa escaramuça | Capture 5 sectors in one skirmish |
| `prg.medal_first_win` | Primeira vitória | First victory |
| `prg.medal_ten_revives` | Resgatar 10 aliados | Revive 10 allies |
| `prg.medal_hard_win` | Vencer no Difícil | Win on Hard |
| `prg.reset` | Zerar perfil | Reset profile |
| `prg.reset_wait` | Tem certeza? Toque de novo em 3 s | Are you sure? Press again in 3 s |
| `prg.reset_confirm` | Apagar nível, XP, medalhas, desbloqueios e estatísticas? As assistências e o idioma ficam. | Erase level, XP, medals, unlocks and statistics? Assists and language stay. |
| `prg.kit_variant` | Kit de %1 (variante) | %1 kit (variant) |
| `prg.title_<n>` | Recruta, Soldado, Cabo, Sargento, Veterano | Recruit, Private, Corporal, Sergeant, Veteran |
| `setup.profile` | Perfil | Profile |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Buffer e merge | `Session merged reason=DECIDED xp=+<n> level=<a>-><b> ...` uma vez por partida; com `F6-perfil`, `level` sobe |
| §1.4 | Nenhuma `[ARC][PRG]` com `xp=` ou `medal` entre `Skirmish started` e `Session merged`; nenhum `Notify:` de progresso em `RUNNING`; `grep -n "kill" UI/ARC_ResultPage.c UI/ARC_ProfilePage.c` vazio (registro) |
| Autosave | `Profile autosave pending=1` a cada 60 s com o preset |
| Recuperação | Depois de fechar o jogo no meio da partida: `Pending session recovered xp=+<n>` na sessão seguinte (ou `Session merged reason=SHUTDOWN` se a S28 `onGameEnd=OK`) |
| Desbloqueios | `Unlocks level=<n> items=kit.RIFLEMAN.variant` ao passar do nível 3; na partida seguinte, `Kit variant added role=RIFLEMAN weapon=<p>` |
| Zerar | `Profile reset backup=profile-test.reset.json`; `settings.json` com a mesma data de antes |
| Perfil real intacto | Seção "== Perfil" do `log.sh` |
| Custo | `Profile saved ... ms=<ms>` < 20; `[ARC][PRG] Summary ... costMs=<ms>` < 0,05 |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E3 (perfil e progressão)
O que mudou: o mod guarda um perfil entre sessões. No fim de cada partida, a tela de resultado mostra o XP
  ganho, o nível e as medalhas novas. A F10 tem um botão "Perfil" com nível, medalhas, desbloqueios e
  estatísticas das partidas já encerradas. A cada 3 níveis, um kit da loja ganha uma variante de arma da
  mesma função. Durante a partida nada disso aparece.
Experimente à vontade: duas partidas; feche o jogo pelo menu no meio da segunda e abra de novo.
Padrões em uso: QT-68 (tabela de XP; 30 níveis; 1.000 × n), QT-69 (8 medalhas; variantes de kit, título,
  cor; abates por tipo só na página de perfil). Troque em profile.* no config.json.
O que o agente vai ler: Session merged, Profile autosave, Pending session recovered, Unlocks, Kit variant
  added; e que nada de progresso apareceu durante a partida.
Pergunta: a lista de medalhas e de desbloqueios está boa? As estatísticas de abate na página de perfil
  incomodam?
```

## Registro de implementação

*(vazio — preencher ao concluir: formato do DTO usado (S28); uniforme sim ou não (S33); variantes achadas por facção; saída dos `grep` da §1.4; tempo de gravação)*
