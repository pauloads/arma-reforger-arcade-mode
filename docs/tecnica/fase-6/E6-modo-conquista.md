# E6 — Modo conquista (PRG-02, livre e conquista)

> **Objetivo:** a F10 oferece dois modos. "Escaramuça livre" é a de hoje (Fase 4). "Conquista" começa com o jogador dono de um setor só (o do surgimento aliado), vence ao capturar todos e acelera as ondas inimigas à medida que ele avança; a tela de resultado só oferece "Recomeçar".
> **Requisitos:** PRG-02 (modos livre e conquista; sobrevivência e caça ao oficial são da Fase 6.1). Tarefas PRG-02-T1 a PRG-02-T4.
> **Decisões:** `D-141`, `D-152`; `D-108` (só o `FRT` escreve dono de setor), `D-111`, `D-34`. **Riscos:** `R-123`.
> **Depende de:** E1 (`ARC_MatchRules`, linha "Modo"). Mole: `FRT` ligado (sem ele, a conquista não aparece na F10).
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][CORE] Match rules mode=CONQUEST difficulty=<d> ... initialSectors=1
> [ARC][FRT] Conquest initial owner sectors=<n> player=1 enemy=<n-1>
> [ARC][ESC] Wave interval factor=<f> progress=<p>
> [ARC][FRT] Decided winner=<f> t=<s> sectorsWithPlayer=<n>
> [ARC][CORE] Mode unavailable mode=CONQUEST why=frt_off
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-70` | Começa só com o setor do surgimento aliado; vence com 100%; ondas inimigas até 2× mais frequentes no fim; sem "Contraofensiva" | `modes.conquest.initialSectors = 1`, `modes.conquest.waveSpeedupMax = 2.0` |
| `QT-64` | O "Aleatório" não sorteia o modo | `ui.randomizeModeAndDifficulty = false` |

## Regras que valem nesta etapa

- **Nenhum `if (mode == ...)` espalhado** (`D-152`). Os módulos leem campos do `ARC_MatchRules` (`m_iInitialPlayerSectors`, `WaveIntervalFactor`, `m_bCounterOffensiveAllowed`). Conferência: `grep -rn "CONQUEST" ArcadeSkirmish/scripts` só acha `Core/ARC_MatchRules.c` e `UI/ARC_SetupPage.c`.
- **Um escritor de dono de setor** (`D-108`): a posse inicial da conquista é escrita pelo `FRT`.
- **Teto** (`D-34`): a aceleração só mexe no intervalo das ondas; o tamanho e o teto não mudam.
- **Modo indisponível não aparece** na F10 (nem cinza).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_MatchRules.c` | `AvailableModes(core)` com `CONQUEST` se o `FRT` estiver ligado; campos da conquista no `Build`; `WaveIntervalFactor(progress)` (PRG-02-T1, T3) |
| `UI/ARC_SetupPage.c` | Lista de modos com `CONQUEST`; texto curto do modo (PRG-02-T1) |
| `Front/ARC_FrontModule.c` (Fase 4) | Posse inicial pela regra; progresso para o diretor (PRG-02-T2, T3) |
| `Director/ARC_DirectorModule.c` | Intervalo de onda inimiga × `WaveIntervalFactor` (PRG-02-T3) |
| `UI/ARC_ResultPage.c` (Fase 4) | "Contraofensiva" só com `m_bCounterOffensiveAllowed` (PRG-02-T4) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F6-conquista/` | **Novo** preset (PRG-02-T4) |

## 2. Tarefas

## PRG-02-T1 — Lista de modos e regras

1. `ARC_MatchRules.AvailableModes(ARC_Core core, array<string> out)`: `FREE` sempre; `CONQUEST` só com o `FRT` registrado e ligado. Modo pedido e indisponível no `Build` → `FREE` com `Warn "Mode unavailable mode=CONQUEST why=frt_off"`.
2. `Build` com `CONQUEST`: `m_iInitialPlayerSectors = cfg.modes.conquest.initialSectors`; `m_fWaveSpeedupMax = cfg.modes.conquest.waveSpeedupMax`; `m_bCounterOffensiveAllowed = false`. Com `FREE`: os padrões de hoje (`0`, `1`, `true`).
3. F10: setas sobre a lista; texto `setup.mode_<m>` e uma dica curta `setup.mode_hint_<m>`.

## PRG-02-T2 — Posse inicial

1. No `FRT.OnSkirmishStart`, depois de construir a grade e os nomes (FRT-01) e **antes** de o diretor surgir pela primeira vez: se `rules.m_iInitialPlayerSectors > 0`, ordenar os setores pela distância ao ponto de surgimento aliado; os `N` primeiros ficam do jogador, todos os outros do inimigo, por `SetOwner` com `flags = 0` (sem `PLAYER_PRESENT`: nenhum XP, nenhuma fala). Log `Conquest initial owner sectors=<n> player=<N> enemy=<n−N>`.
2. A faixa disputada (`FRT-01-T3`) passa a ser a borda entre o setor do jogador e os vizinhos. O planejador do diretor lê os donos como já faz.
3. O ponto de surgimento aliado e o do `TRC` continuam onde estão (dentro do setor do jogador por construção).

## PRG-02-T3 — Ondas aceleram com o progresso

1. `progress` = (setores do jogador − `m_iInitialPlayerSectors`) / (total − `m_iInitialPlayerSectors`), entre 0 e 1; o `FRT` recalcula a cada `m_OnSectorOwnerChanged` e o expõe em `GetPlayerProgress()`.
2. `WaveIntervalFactor(progress) = 1 / (1 + (m_fWaveSpeedupMax − 1) × progress)` (1,0 no começo; `1/waveSpeedupMax` com tudo capturado). Na livre, sempre 1,0.
3. O diretor multiplica o intervalo de onda da facção **inimiga** do jogador pelo fator (junto do `losingWaveFactor` da `D-23`), sem mudar tamanho nem teto. Log a cada mudança: `[ARC][ESC] Wave interval factor=<f> progress=<p>`.

## PRG-02-T4 — Resultado, preset e conferência

1. Vitória e derrota são o caminho `DECIDED` da Fase 4 (um lado sem setores). Na conquista, a `ARC_ResultPage` não mostra "Contraofensiva" (`m_bCounterOffensiveAllowed = false`) e o atalho Espaço não faz nada.
2. O bloco de progresso da E3 aparece igual.
3. `tools/testes/F6-conquista/`: `settings.patch.json` com `lastSetup.gameMode = "CONQUEST"` e raio pequeno (6 a 8 setores); `config.patch.json` com `profile.file = "profile-test.json"`. `LEIA.txt`: "Conquiste os setores; a partida deve acabar em uns 20 min".

## 3. API usada

Nenhuma nova: `ARC_SectorGrid.SetOwner`, `m_OnSectorOwnerChanged`, `SetDecided` e o intervalo de onda do diretor (`Config/ARC_Config.c:126`, `waveIntervalSec`) são das Fases 1 e 4.

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `setup.mode_hint_FREE` | Sem fim obrigatório. | No set ending. |
| `setup.mode_hint_CONQUEST` | Comece com um setor e capture todos. | Start with one sector and take them all. |

(`setup.mode_free` e `setup.mode_conquest` vieram na E1.)

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Modo escolhido | `Match rules mode=CONQUEST ... initialSectors=1` |
| Posse inicial | `Conquest initial owner sectors=<n> player=1 enemy=<n−1>` antes do primeiro `Squad spawned` |
| Sem XP na posse inicial | Nenhum `Session merged` com setores ganhos só pela posse inicial (os `m_OnSectorOwnerChanged` iniciais têm `flags=0`) |
| Aceleração | `Wave interval factor=` cai de 1,00 até perto de 0,50 à medida que `progress` sobe |
| Vitória | `[ARC][FRT] Decided winner=<facção do jogador>`; a tela de resultado sem "Contraofensiva" |
| Sem `FRT` | `RNF05` com `modules.frt = false`: a F10 não mostra a conquista; com `settings` pedindo `CONQUEST`, `Mode unavailable mode=CONQUEST why=frt_off` e a partida começa livre |
| Livre igual | Com `FREE`: `Wave interval factor` nunca aparece; resultado com "Contraofensiva" como na Fase 4 |
| Escritor único | `grep` da regra (registro) |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E6 (conquista)
O que mudou: a linha "Modo" da F10 tem dois modos. "Conquista": você começa com um setor só (o do
  surgimento aliado) e vence ao capturar todos; as ondas inimigas ficam mais frequentes à medida que você
  avança. No fim, só "Recomeçar". A escaramuça livre continua igual.
Experimente à vontade: uma conquista numa área pequena (o preset F6-conquista já ajusta).
Padrões em uso: QT-70 (1 setor inicial; ondas até 2×). Troque em modes.conquest.* no config.json.
O que o agente vai ler: Match rules, Conquest initial owner, Wave interval factor, Decided.
Pergunta: a conquista ficou longa ou curta demais? As ondas apertaram demais no fim?
```

## Registro de implementação

*(vazio — preencher ao concluir: duração de uma conquista no preset; fator final de onda; saída do `grep`)*
