# Fase 3 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seção "== Resumo por módulo"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-29` a `QT-40` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Para ver mais flanqueios e fumaças numa sessão curta, peça ao agente o preset `F3-bhv`. As provas da E0 o agente roda sozinho; não fazem parte deste roteiro.

| # | Experimente | O que você deve ver | O que o log deve mostrar |
|---|---|---|---|
| 1 | Passe por cima de um inimigo morto | "+3 Carregador ..." no canto | `[ARC][AMO] Picked 3x <item> from body dist=<≤2>` |
| 2 | Encha o inventário e passe por mais corpos | "Inventário cheio: munição deixada" (no máximo a cada 30 s) | `Inventory full: left <n> compatible items` |
| 3 | Encoste numa caixa de munição duas vezes seguidas | Carregadores na primeira; nada na segunda (30 s) | `Box resupply ... cooldown=30`; uma só linha em 30 s |
| 4 | Desligue "Recolha automática de munição" no F11 e passe por corpos | Nada é recolhido | `Scan off: assist autoAmmo=false` e nenhum `Picked` |
| 5 | Aperte o botão do meio olhando um inimigo longe | Colchetes amarelos e a distância; ponto amarelo no mapa; "Fulano: Contato, noroeste, 400 metros!" | `[ARC][MRK] Mark ... kind=SOLDIER ... shared=<n> announced=1`; `[ARC][ESC] Focus squad=...` |
| 6 | Marque e deixe o alvo sumir atrás de um morro | A marca para no último lugar visto | `LOS lost 3.0s: frozen at ...` |
| 7 | Marque um inimigo e mate-o | **A marca não muda**; some só no fim do tempo | nenhuma linha do `MRK` na morte; `Expired` depois do tempo |
| 8 | Leve um tiro e segure H andando | "Sangrando", depois a barra, depois "Ferido" | `Player state NONE→BLEEDING`; `Bandage done health=<f>→<f+0.10> kit=<n>` |
| 9 | Atire no meio do curativo | A barra zera | `Action cancelled reason=FIRE` |
| 10 | Fique 10 s quieto, ferido | A vida volta até 60% | `Regen start`, `Regen stop health=0.60` |
| 11 | Gaste o kit e encoste numa caixa | "Kit de primeiros socorros reabastecido" | `Kit refilled uses=3 medkits=1` |
| 12 | Caia perto do seu esquadrão | Tela de caído, "Fulano vem te socorrer · 18 m", depois levanta com 30% | `Downed victim=player`; `Rescue start ... patient=player`; `Revived victim=player by=<prefab>` |
| 13 | Caia longe de todos e espere, ou segure H | "Nenhum aliado por perto"; ao fim (ou ao desistir), a troca de corpo de sempre | `Bled out after 45.0s` ou `Gave up after <s>s`; depois `[ARC][TRC] Player killed at` |
| 14 | Mire num colega caído a até 2,5 m e segure H | Ele levanta | `Revived victim=<prefab> by=player after=<s>` |
| 15 | Derrube um inimigo e deixe-o no chão | Nada muda no inimigo (sem ícone, cor ou som) | depois de 45 s: `Bled out ...` e `[ARC][CORE] Kill credited: reason=DOWNED_LATER` |
| 16 | Caia no posto de artilheiro de um blindado ou pilotando | Para de dirigir/mirar; o voo assistido solta | `[ARC][VEH] Guard: player not ALIVE ...`; `[ARC][AER] Session released: downed` |
| 17 | Use "Curar" (T) num colega caído do seu esquadrão | Um colega vai até ele e o levanta | `[ARC][INF] Heal via WND patient=... downed=true`; `Revived ...` |
| 18 | Observe um combate a 100–300 m por alguns minutos | Parte segura o fogo enquanto outra contorna; fumaça antes de atravessar; alguém socorre um caído | `[ARC][BHV] Flank start ... seen=1`; `Smoke ... reason=CROSSING`; `Rescue start ...` |
| 19 | Atinja um blindado inimigo até ele pegar fogo | A tripulação sai antes de explodir | `Abandon vehicle=... health=<0.3 ...` |
| 20 | Jogue 10 min em intensidade média, sem nada especial | — | último `[ARC][BHV] Summary ... flanksNear≥3 ... smokesNear≥3` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-29` | A tecla de segurar (curativo, kit médico, reanimar, desistir) é boa? Andar durante o curativo está bem? | H; anda, atirar ou trocar de arma cancela |
| `QT-30` | Caído: o que você vê; a troca de corpo vem logo se ninguém pode vir; ao desistir, o corpo morre ou fica caído? | Visão normal com bordas, tempo e quem vem; espera ou desiste; o corpo morre |
| `QT-31` | Indicador de estado: ícone com palavra e bordas, só bordas, ou ícone com a porcentagem? Barra do curativo? " · caído" na lista? | Ícone com palavra e bordas; com barra; com " · caído" |
| `QT-32` | Aviso de munição: uma linha juntando o que pegou, uma por item, ou nenhum? | Uma linha agrupada, 3 s na tela |
| `QT-33` | Recolha de munição também fora da escaramuça? | Só na escaramuça |
| `QT-34` | O botão do meio do mouse para marcar está bom? | Botão do meio |
| `QT-35` | Marcador: colchetes amarelos, losango, ou só no mapa? | Colchetes amarelos com distância e ponto no mapa |
| `QT-36` | O "V" do grupo marcado some enquanto a marca durar, continua junto, ou some para sempre? | Some enquanto durar |
| `QT-37` | A IA nova vale para os dois lados, só para os inimigos, ou os dois com os inimigos mais frequentes? | Os dois lados, mesma frequência |
| `QT-38` | Dar uma granada de fumaça ao líder de um esquadrão que não tem nenhuma? | Sim |
| `QT-39` | Quantos usos tem o kit e quantos kits médicos você começa? | 3 usos; 1 kit médico |
| `QT-40` | Recolher rojões e granadas do lança-granadas? E granadas de mão? | Rojões e lança-granadas sim; granadas de mão não |
