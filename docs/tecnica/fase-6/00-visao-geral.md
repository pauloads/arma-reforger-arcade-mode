# Fase 6 — Atmosfera e meta (marco M6, primeira parte)

> **Requisitos:** PRG-03 (dificuldade), PRG-01 (perfil persistente), ATM-02 (rádio e legendas), ATM-01 (música dinâmica) e PRG-02 nos modos que não precisam de eventos aleatórios (livre e conquista). ATM-03 (eventos aleatórios), os modos sobrevivência e caça ao oficial e a AER-11 (inserção por helicóptero) ficam na Fase 6.1 ([`../fase-6-1/00-visao-geral.md`](../fase-6-1/00-visao-geral.md)).
>
> **Resultado jogável:** na tela F10 o jogador escolhe "Conquista" e "Difícil" com as setas e começa só com o setor do surgimento aliado. Andando, ouve uma música calma do próprio jogo. Um soldado do esquadrão dele diz "Contato, frente!" pelo rádio e a linha "Ivanov: Contato, frente!" aparece no canto; a música sobe para a faixa de tensão e, quando o tiroteio aperta, para a de combate, sempre com transição suave. Ele manda o esquadrão avançar e ouve a confirmação. Captura setor após setor; o QG avisa cada um. Ao capturar o último, a tela de resultado mostra "+1.340 XP", o nível subindo de 4 para 5 e a medalha "Capturar 5 setores numa escaramuça". Um botão "Perfil" na F10 mostra as estatísticas das partidas encerradas e os desbloqueios: no nível 6, o kit de médico ganhou outra arma da mesma função. Durante a partida, nada disso aparece.
>
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 9 ([`../18-sabatina-9-2026-12-14.md`](../18-sabatina-9-2026-12-14.md)). Decisões `D-139` a `D-153`, `D-157` a `D-162`, riscos `R-108` a `R-123`, `R-129` a `R-132` e questões `QT-63` a `QT-70` e `QT-74`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório.**
> **Pré-requisito (`D-139`, quinta exceção ao portão das fases):**
> - O trabalho fica no ramo `fase-6`, criado do `fase-5-1`.
> - A **E0 roda já**. É uma sonda (`ARC_MetaProbe`), só com `debugging.metaProbe`. S27, S28 e S33 rodam sozinhas pelo `tools/fumaca.sh`; S25, S26 e P17 pedem uma sessão livre do usuário com o preset `F6-E0`.
> - A **E1 a E6 só começam com `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código e compilando** (a Fase 6 assina eventos e chama métodos dessas etapas; `D-140`).
> - A **E7 (ligações com a Fase 5) só com `fase-5/E1` e `fase-5-1/E1` no código.** Sem elas, a E7 fica registrada como pendente e o resto da fase vale.
> - O **teste integrado (E8) só corre com as Fases 3, 4 e 4.1 aprovadas**. O **merge no `master`** segue a cadeia de ramos: só depois do merge da Fase 5.1.

---

## 0. Como esta fase é implementada (processo assíncrono, `D-87`)

Valem as seis regras da [`../fase-4/00-visao-geral.md`](../fase-4/00-visao-geral.md) §0, com duas diferenças:
- nenhuma decisão de arquitetura na implementação;
- gosto ao usuário, com padrão;
- provas no começo. **Diferença:** S25 (música), S26 (voz) e P17 (custo) precisam de ouvido e de combate; rodam na sessão livre do usuário com o preset `F6-E0`, e a sonda só observa ou toca sons curtos com volta garantida;
- aceite pelo log. **Diferença:** música e voz também são conferidas de ouvido pelo usuário; o agente pergunta na nota de entrega "a música trocou sem corte?" e "você ouviu as falas?", e uma resposta "não" vale como defeito;
- nota de entrega;
- definição de pronto revista.

### 0.1 A sessão de trabalho do implementador

A mesma da Fase 5 (§0.1 de lá), com três diferenças:

1. **Ramo.** No começo da sessão: `git checkout fase-6` e `git merge fase-5-1`. O merge corre só nesse sentido.
2. **Portão.** Para a E1 em diante, confira as três peças: `grep -rn "class ARC_BehaviorModule\|class ARC_KitCatalog\|class ARC_MapPick" ArcadeSkirmish/scripts` (as três precisam aparecer: `BHV` é da `fase-3/E6`, o catálogo de kits da `fase-4/E6`, o alvo pelo mapa da `fase-4-1/E4`). Se faltar alguma, faça só a E0 e pare. Para a E7: `grep -rn "class ARC_AircraftRegistry\|m_OnAirMissionChanged" ArcadeSkirmish/scripts`; sem as duas, pule a E7 e registre "pendente".
3. **Commit.** Com os IDs das tarefas (`PRG-03-T2: ...`, `CORE-T39: ...`).

**Perfil de teste.** Todo preset desta fase grava `profile.file = "profile-test.json"`; a sonda grava em `profile-probe.json`. Antes de qualquer sessão, anote a data do `profile.json` real (`ls -l --time-style=full-iso`); depois, confira que não mudou (`R-117`).

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| `[ARC][ATM] Summary` e `[ARC][PRG] Summary` por minuto, com `costMs` | E1 | Contar falas, descartes, trocas de música, gravações e custo, sem roteiro |
| `ATM` e `PRG` na seção "== Resumo por módulo" do `tools/log.sh` | E1 | Mostrar o último `Summary` de cada um |
| Linha "== Perfil" no `tools/log.sh` | E1 | Mostrar arquivo de perfil carregado, versão, nível, `pending` e a data do `profile.json` real |
| Preset `tools/testes/F6-E0-auto` (`debugging.metaProbe = "S27,S28,S33"`) | E0 | Provas sem o usuário, pelo `fumaca.sh` |
| Preset `tools/testes/F6-E0` (`debugging.metaProbe = "S25,S26,P17"`) | E0 | Provas da sessão livre |
| Preset `tools/testes/F6-dificuldade` (dificuldade `EASY` gravada no `settings.json`) | E2 | Ver fatores diferentes de 1,0 no log |
| Preset `tools/testes/F6-perfil` (`profile.autosaveSec = 60`, `xpPerLevel = 50`) | E3 | Subir de nível e gravar várias vezes numa sessão curta |
| Preset `tools/testes/F6-radio` (`atm.radio.contactRepeatSec = 15`) | E4 | Mais falas de contato numa sessão curta |
| Preset `tools/testes/F6-musica` (`atm.music.tensionAt = 10`, `combatAt = 30`) | E5 | Trocas de música mais fáceis de provocar |
| Preset `tools/testes/F6-conquista` (`settings.lastSetup.gameMode = "CONQUEST"`, área pequena) | E6 | Conquista que termina numa sessão |
| Presets `tools/testes/RNF05-sem-atm`, `RNF05-sem-prg` | E1 | RNF-05 |

## 1. O que o jogador vê na Fase 6 (fluxo completo)

1. **Tela F10.** As linhas "Modo" e "Dificuldade" ganham setas. Modos: "Escaramuça livre" e "Conquista" (só se o `FRT` estiver ligado). Dificuldades: Fácil, Normal, Difícil, Personalizado. O "Aleatório" não mexe nas duas (`QT-64`). Um botão "Perfil" abre a página de perfil.
2. **Dificuldade.** "Normal" joga como hoje. "Fácil": inimigos erram mais e demoram mais a reagir, o jogador leva menos dano e fica caído mais tempo, ganha mais PR. "Difícil": o contrário. Vale a partida inteira (`QT-63`).
3. **Rádio.** Toda frase de rádio que hoje é texto (confirmação de comando, morteiro, setores, marcação) passa a sair como fala: com voz do jogo onde a S26 aprovou, senão com um bipe curto. A legenda é a linha "Quem: texto" no canto de sempre. Novas falas: "Contato!" quando um inimigo é visto a até 100 m, "Fulano está caído!" quando um aliado do esquadrão cai a até 300 m. Uma fala por vez; as de ameaça passam na frente (`QT-66`, `QT-67`).
4. **Música.** Três níveis do próprio jogo: exploração, tensão, combate. Sobe quando o combate começa, desce 20 s depois que ele acaba, nunca troca duas vezes em 15 s, com transição de pelo menos 4 s. Silêncio na tela de troca. Liga e desliga no F11 (`QT-65`).
5. **Conquista.** Começa com 1 setor; vence ao capturar todos; as ondas inimigas ficam mais frequentes à medida que o jogador avança. A tela de resultado oferece só "Recomeçar" (`QT-70`).
6. **Fim da partida.** A tela de resultado mostra XP ganho (um número), o nível e a barra, as medalhas novas e os desbloqueios que valem a partir da próxima partida. Nunca número de abates.
7. **Página de perfil.** Nível, XP, título, medalhas, desbloqueios e estatísticas das partidas encerradas (mortes, setores, resgates, partidas e vitórias, abates por tipo de alvo). Botão "Zerar perfil" com duas confirmações (`QT-68`, `QT-69`).

**Fora da Fase 6** (não implementar):

- eventos aleatórios, sobrevivência, caça ao oficial e inserção por helicóptero (Fase 6.1);
- qualquer XP, medalha, estatística ou aviso de progresso **durante** a partida (§1.4, `D-144`);
- estatística de abates por arma (`D-149`);
- fala, música ou som disparado por abate ou por queda de inimigo;
- voz gerada, baixada ou copiada; música de terceiros (`D-145`);
- controle (gamepad) (`D-159`);
- `modded` novo (`D-142`);
- mudança no HUD, na retícula ou nos avisos herdados do `CLD_RIS` (RNF-07; a loja F6 continua no `Notify` direto).

## 2. Princípios técnicos da fase

1. **Serviços, não módulos, para o que tem de valer sempre (`D-141`).** `ARC_MatchRules` (core), `ARC_Radio` e `ARC_ProfileStore` (runtime). Com `PRG` ou `ATM` desligado, dificuldade, modo e o caminho do rádio continuam.
2. **Dois módulos:** `ATM` (`ARC_AtmosphereModule`, `Atmosphere/`, tick 0,1 s com saída cedo, sem dependência dura) e `PRG` (`ARC_ProgressModule`, `Progress/`, tick 2 s, no lugar da casca `Assists/ARC_AssistsModule.c`, id `PRG` mantido). Ordem: `..., MSN, ATM` (o `PRG` mantém o lugar que já tem).
3. **Nenhum ponto de entrada novo (`D-142`).** Só chamadas públicas.
4. **Escritor único da habilidade da IA (`D-146`):** `ARC_SquadFactory.ApplyDifficulty`. Nenhum outro arquivo chama `SetAISkill` ou `SetPerceptionFactor`.
5. **Um caminho para o rádio (`D-143`, `D-150`):** todo texto de rádio vira `ARC_Radio.Say`. Os avisos herdados da loja não migram (`D-42`).
6. **Fonte única do perfil (`D-148`):** só o `ARC_ProfileStore` lê e grava o arquivo. O `PRG` acumula num buffer (`ARC_SessionStats`) e entrega ao store no fim.
7. **§1.4 (`D-144`):** nada do buffer aparece em `RUNNING`; o rádio e a música não assinam evento de abate. Conferência por `grep` nos quadros.
8. **Teto (`D-34`, `D-153`):** nenhuma IA nova nesta fase (a sonda S27 cria IA pelo orçamento, com reserva `PRB`).
9. **Áudio (`D-145`):** só recursos do jogo base por GUID do `rdb_lookup.py`, sem `--all-addons`; arquivos do usuário só em `Sounds/ARC/User/`, fora do Git.
10. **Desempenho:** `ATM` ≤ 0,1 ms médio por tick (sai cedo sem fila nem troca); nota da música a 1 Hz; fade a 10 Hz só na troca; nenhum traçado; gravação do perfil fora do tick (fim e a cada 300 s), medida no log.
11. **Mensagens pelo `ARC_Notify` (via `ARC_Radio` para as falas), textos pelo `ARC_Loc`, logs pelo `ARC_Log`** (`[ARC][ATM]`, `[ARC][PRG]`, `[ARC][CORE]`, `[ARC][ESC]`; na E0, `[ARC][PRB]`).
12. **Enforce:** sem ternário, sem sobrecarga, `ref` nos membros donos, `override` nas sobrescritas, `super` em todo método `modded`, `CallLater` removido no `Shutdown` (`00` §7.1).

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando, desligável e jogável.

| Etapa | Arquivo | Conteúdo | Tarefas | Portão |
|---|---|---|---|---|
| E0 | [`E0-provas-tecnicas.md`](E0-provas-tecnicas.md) | `ARC_MetaProbe`; S25 (música), S26 (voz), S27 (habilidade), S28 (arquivo), S33 (uniforme), P17 (custo) | ATM-01-T0, ATM-02-T0, PRG-03-T0, PRG-01-T0 | — (já) |
| E1 | [`E1-base.md`](E1-base.md) | Configuração; `settings.audio`; `ARC_MatchRules`; F10 com setas; `ARC_Radio` e migração; `ARC_ProfileStore`; `PRG` renomeado; `ATM` vazio; `CREW` se faltar; `Summary`, `log.sh`, presets | CORE-T37 a CORE-T40 | `fase-3/E6`, `fase-4/E6`, `fase-4-1/E4` no código; S28 |
| E2 | [`E2-dificuldade.md`](E2-dificuldade.md) | PRG-03 | PRG-03-T1 a PRG-03-T5 | E1; S27 |
| E3 | [`E3-perfil-e-progressao.md`](E3-perfil-e-progressao.md) | PRG-01 | PRG-01-T1 a PRG-01-T8 | E2; S33 só para o uniforme |
| E4 | [`E4-radio-e-legendas.md`](E4-radio-e-legendas.md) | ATM-02 | ATM-02-T1 a ATM-02-T6 | E1; S26 |
| E5 | [`E5-musica-dinamica.md`](E5-musica-dinamica.md) | ATM-01 | ATM-01-T1 a ATM-01-T6 | E4; S25, P17 |
| E6 | [`E6-modo-conquista.md`](E6-modo-conquista.md) | PRG-02 livre e conquista | PRG-02-T1 a PRG-02-T4 | E1 |
| E7 | [`E7-ligacoes-com-a-fase-5.md`](E7-ligacoes-com-a-fase-5.md) | Tempo de voo, missões, três medalhas, falas do míssil e do pedido | PRG-01-T9, PRG-01-T10, ATM-02-T7 | E3, E4; `fase-5/E1`, `fase-5-1/E1` no código |
| E8 | [`E8-teste-integrado.md`](E8-teste-integrado.md) | Sessões longas, quadros, custo, RNF-05, perfil real intacto | F6-E8-T1 a F6-E8-T6 | Fases 3, 4 e 4.1 aprovadas |

**Por que esta ordem.**
- A base vem antes de tudo porque cria os três serviços: as etapas seguintes só leem campos e chamam `Say`.
- A dificuldade vem antes do perfil: o XP multiplica pelo fator da dificuldade, e a medalha "Vencer no Difícil" lê a dificuldade da partida.
- O rádio vem antes da música: a fila e o tick de 0,1 s do `ATM` nascem com o rádio; a música só acrescenta o diretor e a nota.
- A conquista é independente das outras (só `ARC_MatchRules` e `FRT`) e fica no fim para não segurar o rádio e a música, que pedem ouvido.
- A E7 é separada porque é a única com portão nas Fases 5 e 5.1, que podem chegar depois.

**Dependências moles** (módulo desligado em tempo de jogo; o código existe pelo portão).

| Peça | Usada em | Sem ela |
|---|---|---|
| `WND` ligado | E2 (dano e caído), E3 (resgates, medalha), E4 (aliado caído) | `dmg=n/a downed=n/a` no log; resgates = 0; sem a fala |
| `REQ` ligado | E2 (fator de PR), E3 (variantes de kit) | Sem multiplicador; sem variantes (log DEBUG uma vez) |
| `FRT` ligado | E3 (setores), E4 (falas de setor), E6 (conquista) | Setores = 0; sem fala; conquista fora da lista da F10 |
| `SEQ` ligado | E4 (fala do apoio a caminho) | Sem a fala |
| `ESC` ligado | E4 (esquadrão do jogador, quem fala), E5 (ameaça do esquadrão) | "QG" fala tudo; nota só com o jogador |
| `ART` ligado | E4 (falas do morteiro) | Sem as falas |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (provas) S25–S28, S33, P17 | ATM-01-T0, ATM-02-T0, PRG-03-T0, PRG-01-T0 | E0 | `[ARC][PRB] S25 ...` … `P17 ...` |
| RNF-05 (`ATM`, `PRG`) | CORE-T40 | E1, E8 | `Module initialized: ATM`; presets `RNF05-sem-*` |
| Base (`D-141`, `D-143`, `D-148`) | CORE-T37 a CORE-T40 | E1 | `Match rules mode=`; `Radio sink=NONE`; `Profile load file=` |
| PRG-03 | PRG-03-T1 a PRG-03-T5 | E2 | `Difficulty applied preset=`; `AI skill set n=` |
| PRG-01 | PRG-01-T1 a PRG-01-T10 | E3, E7 | `Session merged xp=+ ... medals=+`; `Unlocks level=` |
| ATM-02 | ATM-02-T1 a ATM-02-T7 | E4, E7 | `Radio say cls=`; `Radio dropped`; `Radio dedup` |
| ATM-01 | ATM-01-T1 a ATM-01-T6 | E5 | `Music level=EXPLORE->TENSION`; `Vanilla music restored` |
| PRG-02 (livre, conquista) | PRG-02-T1 a PRG-02-T4 | E6 | `Match rules mode=CONQUEST`; `Wave interval factor=` |
| §1.4 | PRG-01-T5, ATM-02-T5, ATM-01-T3 | E3, E4, E5 | nenhuma linha de progresso em `RUNNING`; `grep` vazios |

## 5. Padrões de gosto em uso (questões da fase)

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-63` | "Normal" e a tabela; aliados | Normal = hoje; Fácil e Difícil da tabela do relatório; aliados com a IA do jogo | `difficulty.easy/normal/hard.*`, `difficulty.applyToAllies = false` | E2 |
| `QT-64` | "Aleatório" e "Personalizado" | Não sorteia modo nem dificuldade; "Personalizado" com os valores do `config.json` | `ui.randomizeModeAndDifficulty = false`, `difficulty.custom.*` | E1, E2 |
| `QT-65` | Música | Do jogo; exploração com painel aberto; silêncio na troca; 60% | `atm.music.source = "VANILLA"`, `inPanels = "EXPLORE"`, `onSwapScreen = "SILENT"`, `settings.audio.musicVolume = 0.6` | E5 |
| `QT-66` | Voz e quem fala | Voz do jogo onde houver, bipe no resto; soldado do esquadrão / "QG" | `atm.radio.voice = "AUTO"`, `atm.radio.squadSpeaker = true` | E4 |
| `QT-67` | Quanto fala; legendas desligadas | Todas as classes; caído a até 300 m; legendas escondem só texto de fala com voz | `atm.radio.classes`, `atm.radio.downedRangeM = 300`, `assists.radioSubtitles` | E4 |
| `QT-68` | XP e níveis | Tabela própria; 30 níveis; 1.000 × n | `profile.xp.*`, `profile.maxLevel = 30`, `profile.xpPerLevel = 1000` | E3 |
| `QT-69` | Medalhas, desbloqueios, estatísticas, zerar | 8 medalhas no fim; variantes de kit, título, cor, uniforme (S33); abates por tipo no perfil; zerar com duas confirmações | `profile.unlock*`, `profile.showKillStats = true` | E3 |
| `QT-70` | Conquista | 1 setor inicial; ondas até 2× | `modes.conquest.initialSectors = 1`, `waveSpeedupMax = 2.0` | E6 |
| `QT-74` | Gamepad | Fora | — | — |

## 6. Configuração da fase (nomes e padrões que valem, relatório §5)

```
modules:    atm=true                                          // prg ja existe
logging:    atm="", prg=""
settings.json (ARC_Settings): audio { musicVolume=0.6 }
atm.music:  source="VANILLA", path="AUTO", trackExplore="", trackTension="", trackCombat="",
            windowSec=20, tensionAt=25, combatAt=60, minSwitchSec=15, downHoldSec=20, fadeSec=4,
            wSeen=6, wDamage=2, wThreat=8, wShots=1, seenMaxAgeSec=20, muteVanilla=true,
            inPanels="EXPLORE", onSwapScreen="SILENT", summarySec=60
atm.radio:  voice="AUTO", classes="THREAT,COMMAND,SECTOR,AMBIENT", maxQueue=6,
            dropAmbientSec=5, dropSectorSec=5, dropCommandSec=8, dropThreatSec=10, dedupSec=6,
            contactRangeM=100, contactRepeatSec=60, downedRangeM=300, squadSpeaker=true, beep=true
profile:    file="profile.json", autosaveSec=300, maxLevel=30, xpPerLevel=1000, showKillStats=true,
            xp { infantry=10, light=25, armor=75, air=100, sector=50, squadSector=25, revive=15,
                 airMission=75, victory=200, played10min=50 },
            unlockKitLevels="3,6,9,12,15,18", unlockTitleLevels="2,5,10,20,30",
            unlockColorLevels="5,15,25", unlockUniformLevel=8, summarySec=60
difficulty: easy   { aiAccuracy=0.6, aiReactionAdd=0.5, aiSkillStepUp=0, playerDamage=0.6,  downed=1.33, points=1.5, xp=0.8 },
            normal { aiAccuracy=1.0, aiReactionAdd=0.0, aiSkillStepUp=0, playerDamage=1.0,  downed=1.0,  points=1.0, xp=1.0 },
            hard   { aiAccuracy=1.0, aiReactionAdd=0.0, aiSkillStepUp=1, playerDamage=1.25, downed=0.67, points=0.8, xp=1.3 },
            custom { = normal }, applyToAllies=false, reactionMode="SKILL", reactionRangeM=300
modes:      conquest { initialSectors=1, waveSpeedupMax=2.0 }
ui:         randomizeModeAndDifficulty=false
debugging:  metaProbe=""
```

As faixas estão na E1 (CORE-T37). **`ARC_Assists`: nenhuma chave nova** (`dynamicMusic` e `radioSubtitles` já existem, `Config/ARC_Settings.c:57-58`).

## 7. Mapa de teclas da fase

Nenhuma tecla nova (`D-157`). A página de perfil abre por botão na F10; o volume da música (se existir) é uma linha do F11. As teclas das páginas (`ARC_PanelMenu`) seguem as da Fase 1.

## 8. Critério de saída da Fase 6

1. E0–E8 prontas pela definição de pronto revista. A E7 pronta ou registrada como "pendente: Fase 5 sem código". A E5 pronta ou registrada como "sem caminho de música aprovado na S25" (plano C).
2. Critérios de aceite de PRG-03, PRG-01, ATM-02, ATM-01 e PRG-02 (livre e conquista) verificados pelo log, de ouvido e sem objeção do usuário.
3. Sessões livres de 30 min em Everon e em Arland sem erro de script do mod; `costMs` de `ATM` e `PRG` dentro do orçamento da E8.
4. Presets `RNF05-sem-atm` e `RNF05-sem-prg` sem erro; o `profile.json` real com a mesma data de antes dos presets.
5. Testes de ouro da EM repetidos sem regressão (a loja F6 e o HUD herdado não mudam).
6. Fases 3, 4 e 4.1 aprovadas antes da E8; merge no `master` só depois do da Fase 5.1 (`D-139`).
7. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o resultado da E0; respostas às `QT-63` a `QT-70` registradas.
