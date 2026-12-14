# Fase 6 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seções "== Resumo por módulo" e "== Perfil"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-63` a `QT-70` e `QT-74` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Seu perfil de verdade só é usado quando você joga sem preset; os presets `F6-*` gravam num perfil de teste. Para ver mais falas, trocas de música ou subidas de nível numa sessão curta, peça ao agente os presets `F6-radio`, `F6-musica`, `F6-perfil`, `F6-dificuldade` ou `F6-conquista`. As provas da E0 o agente roda sozinho, salvo o pedido de uma linha da nota de entrega da E0 (`F6-E0`); não fazem parte deste roteiro.

| # | Experimente | O que você deve ver (e ouvir) | O que o log deve mostrar |
|---|---|---|---|
| 1 | Abra a F10 e use as setas de "Modo" e "Dificuldade" | "Escaramuça livre" / "Conquista"; Fácil, Normal, Difícil, Personalizado | `Match rules mode=<m> difficulty=<d>` ao começar |
| 2 | Comece no "Normal" | O jogo como antes da fase | `Match rules ... difficulty=NORMAL`; nenhum `AI skill set` |
| 3 | Comece no "Fácil" e troque tiros | Inimigos erram mais; você aguenta mais; caído dura mais | `Difficulty applied preset=EASY`; `[ARC][ESC] AI skill set ... faction=<inimiga>` |
| 4 | Ande pelo mapa, sem combate | Música calma do próprio jogo | `Music start path=... level=EXPLORE` |
| 5 | Entre num tiroteio | A música sobe para tensão e depois para combate, sem corte | `Music level=EXPLORE->TENSION`; `Music level=TENSION->COMBAT` |
| 6 | Saia do combate e espere | A música desce depois de uns 20 s, nunca duas vezes em 15 s | `Music level=COMBAT->... below=<s>` |
| 7 | Desligue "Música dinâmica" no F11 | Volta a música normal do jogo | `Music stopped reason=off`; `Vanilla music restored` |
| 8 | Mande o esquadrão avançar (roda T) | O líder confirma pelo rádio: voz ou bipe, e "Nome: texto" no canto | `Radio say cls=COMMAND key=cmd.ack_move ... voice=<0\|1>` |
| 9 | Deixe um inimigo aparecer a menos de 100 m | "Contato, nordeste!" de um soldado do esquadrão | `Radio say cls=THREAT key=atm.contact` |
| 10 | Deixe um aliado do seu esquadrão cair perto (com ferimentos ligados) | "Fulano está caído!" | `Radio say cls=AMBIENT key=atm.man_down` |
| 11 | Dê várias ordens seguidas, depressa | Uma fala por vez; a de ameaça passa na frente; nada se perde | `Radio say ... queued=<n>`; `Radio dropped ... textOut=1` |
| 12 | Capture um setor | O QG avisa pelo rádio | `Radio say cls=SECTOR key=frt.radio_*` |
| 13 | Jogue uma partida até o fim (ou use `F6-perfil`) | Só no fim: XP ganho, nível e barra, medalhas novas, desbloqueios | `Session merged reason=DECIDED xp=+<n> level=<a>-><b>` |
| 14 | Abra "Perfil" na F10 | Nível, título, estatísticas das partidas encerradas, medalhas, desbloqueios | `Profile load ... source=MAIN` |
| 15 | Passe do nível 3 e abra o arsenal na partida seguinte | O kit de fuzileiro ganhou outra arma da mesma função | `Unlocks level=3 items=kit.RIFLEMAN.variant`; `Kit variant added role=RIFLEMAN` |
| 16 | Escolha "Conquista" (ou o preset `F6-conquista`) | Você começa com um setor só; as ondas apertam à medida que avança; no fim, só "Recomeçar" | `Conquest initial owner ... player=1`; `Wave interval factor=` caindo |
| 17 | Feche o jogo no meio de uma partida e abra de novo | Nada perdido do que você já tinha; a partida interrompida entra no perfil | `Pending session recovered xp=+<n>` |
| 18 | Em qualquer momento da partida | **Nenhum número de abates, XP ou medalha aparece**; o rádio nunca comenta um abate | nenhum `Notify:` com XP ou abate |
| 19 | Fora da escaramuça (ou num cenário do jogo base) | Música e rádio do jogo como sempre; perfil intocado | nenhuma linha `[ARC][ATM]` nem `[ARC][PRG]` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-63` | "Normal" deve ser como você joga hoje ou a tabela da especificação? A IA aliada muda com a dificuldade? | Como hoje; aliados sempre com a IA do jogo |
| `QT-64` | O "Aleatório" sorteia modo e dificuldade? | Não; "Personalizado" usa os valores do `config.json` |
| `QT-65` | Música: do jogo, arquivos seus ou nenhuma? Nas telas? Volume? | Do jogo; calma com painel aberto; silêncio na tela de troca; 60% |
| `QT-66` | Voz do rádio e quem fala | Falas do jogo onde houver, senão texto com bipe; nenhuma voz gerada; soldado do esquadrão no contato e no comando, "QG" no resto |
| `QT-67` | Quanto o rádio fala; o que as legendas desligadas escondem | Tudo; "aliado caído" só do seu esquadrão a até 300 m; legenda desligada esconde só o texto das falas com voz |
| `QT-68` | De onde vem o XP e a curva de níveis | Tabela por tipo de alvo, setor, resgate e vitória, mostrada só no fim; 30 níveis |
| `QT-69` | Medalhas, desbloqueios, estatísticas, zerar | 8 medalhas; armas da mesma função nos kits, títulos e cores; abates por tipo só na página de perfil; zerar com duas confirmações |
| `QT-70` | Conquista | 1 setor no começo; vence com 100%; ondas até 2× mais frequentes no fim; sem "Contraofensiva" |
| `QT-74` | Controle (gamepad) | Fora do mod |
