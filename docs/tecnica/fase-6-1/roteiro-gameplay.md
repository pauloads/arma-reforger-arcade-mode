# Fase 6.1 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seção "== Resumo por módulo"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-71` a `QT-73` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Os presets `F61-*` gravam num perfil de teste. Com os padrões, o primeiro evento só vem aos 5 min; para ver vários numa sessão curta, peça ao agente o preset `F61-eventos` (primeiro aos 30 s, depois a cada 60 s). Para os modos novos e a inserção: `F61-sobrevivencia`, `F61-oficial`, `F61-insercao`. As provas da E0 o agente roda sozinho; não fazem parte deste roteiro.

| # | Experimente | O que você deve ver (e ouvir) | O que o log deve mostrar |
|---|---|---|---|
| 1 | Jogue uma escaramuça livre por mais de 5 min | O QG anuncia um evento pelo rádio e um ícone fixo aparece no mapa | `Event start id=<n> type=<T>`; `Event marker ... snap=50` |
| 2 | Vá atrás de um comboio anunciado e destrua-o | Ele anda pela estrada; o QG só confirma bem depois do último tiro (uns 40 s, sem inimigo por perto) | `Event confirming`; `Event done ... type=CONVOY` ≥ 40 s depois do último `Kill credited` |
| 3 | Ouça o aviso de bombardeio | Dez segundos de aviso, depois explosões num setor aliado longe de você | `Event start type=BOMBARDMENT ... distPlayer=<m>` com `m ≥ 150` |
| 4 | Vá ao helicóptero abatido | Tripulantes caídos (ou em pé) perto da carcaça; ao chegar e socorrer, o QG agradece | `Event done ... type=HELI_DOWN reason=rescued` |
| 5 | Ande perto do setor do atirador de elite | Nada no mapa até o primeiro tiro; depois, um círculo fixo por 2 min | `Event marker ... hidden=1` e depois `Sniper revealed` |
| 6 | Deixe o inimigo contra-atacar um setor seu | O QG avisa; a frente mostra o setor disputado; se você segurar 3 min, recompensa | `Event start type=COUNTERATTACK`; `Event done ... reason=held` |
| 7 | Abra o F6 depois de cumprir um evento | O saldo subiu pela recompensa do evento, sem aviso de abate | `Earn reason=EVENT pts=<n>` |
| 8 | Escolha "Sobrevivência" na F10 (ou o preset) | Só o setor do surgimento é seu; ondas cada vez maiores; perde quando o setor cai; no fim, "Ondas: n (recorde m)" | `Survival wave n=<k> squads=<p>/<c>`; `Survival lost waves=<k> best=<m>` |
| 9 | Escolha "Caça ao oficial" | Um círculo grande no mapa, que encolhe com o tempo; achar documentos perto da escolta encolhe mais | `Officer start`; `Officer area r=<m> reason=time\|clue` |
| 10 | Elimine o oficial | Silêncio por uns 40 s; depois "Inteligência confirma: alvo fora de combate" e a vitória | `Officer confirming`; `[ARC][EVT] Decided ... reason=officer_dead` |
| 11 | Num setor seu, sem inimigo perto, compre "Inserção por helicóptero" no F6 ("Apoios") | Um helicóptero pousa perto; você e o esquadrão embarcam | `Insertion requested pilot=<AI\|AER>`; `Insertion boarded player=1` |
| 12 | Clique o destino no mapa (ou deixe o seu marcador) | Ele voa desviando de setores inimigos, pousa rápido perto do destino e espera você descer | `Insertion destination source=MAP\|MARKER route=`; `Insertion landed`; `ended reason=DONE` |
| 13 | Dentro do helicóptero, tente U/Y e as teclas de voo | Nada acontece: você é passageiro | `Seat cycle refused vehicle=support`; nenhum `[ARC][AER] Session start` |
| 14 | Peça a inserção num setor inimigo, ou de novo logo depois | O F6 diz por que não dá (e não cobra) | `Insertion refused why=not_allied_sector\|cooldown` |
| 15 | Em qualquer momento da partida | **Nenhum evento termina logo depois de um abate**; nenhuma fala comenta um abate | `Event done` sempre ≥ 40 s depois do último `Kill credited` do evento |
| 16 | Fora da escaramuça (ou num cenário do jogo base) | Nada de eventos, modos novos ou inserção | nenhuma linha `[ARC][EVT]` nem `[ARC][INS]` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-71` | Eventos aleatórios: quais, com que frequência, quanto pagam, onde cai o bombardeio? | Os cinco; o primeiro aos 5 min, depois um a cada 4 min, um por vez; comboio 1.500, helicóptero abatido 2.000, atirador 750, contra-ataque 1.000 PR, confirmados 40 s depois quando dependem de abate; bombardeio num setor seu a mais de 150 m de você, com 10 s de aviso |
| `QT-72` | Sobrevivência e caça ao oficial | Sobrevivência: ondas crescem até o teto de IA, depois só ficam mais frequentes; perde se o setor cair; recorde no perfil. Caça: área de 600 m que encolhe com o tempo e com 3 documentos; vitória confirmada 40 s depois da eliminação; sem limite de tempo |
| `QT-73` | Inserção por helicóptero: pedido, destino, desembarque | F6, grátis, recarga de 180 s, uma por vez; clique no mapa, senão o seu marcador; pouso rápido de até 5 s; espera você descer até 30 s |
