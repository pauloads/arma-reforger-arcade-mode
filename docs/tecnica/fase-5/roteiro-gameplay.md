# Fase 5 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seção "== Resumo por módulo"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-53` a `QT-59` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Para ver uma falha de motor, um míssil ou a barra baixa numa sessão curta, peça ao agente os presets `F5-falha-motor`, `F5-antiaereo` ou `F5-dano`. As provas da E0 o agente roda sozinho, salvo o pedido de uma linha da nota de entrega da E0 (`F5-E0-voo`); não fazem parte deste roteiro.

| # | Experimente | O que você deve ver | O que o log deve mostrar |
|---|---|---|---|
| 1 | Embarque num helicóptero (piloto ou artilheiro) | "AERONAVE ########## 100%" no canto inferior esquerdo e "DESP 3" ao lado | `Aircraft registered id=... health=1.00` |
| 2 | Deixe o inimigo atirar com fuzil | A barra desce aos poucos; **nada pisca nem soa a cada tiro** | `Damage hit ... bar=` (DEBUG) |
| 3 | Continue até a barra passar de 50% | Um som de aviso; barra amarela; fumaça leve; a aeronave sobe mais devagar | `Damage band NORMAL->DAMAGED power=0.80`; `RotorScale apply ... DAMAGE:0.80` |
| 4 | Passe de 25% | Som de novo e a cada 10 s; barra vermelha; fumaça densa; aeronave bem mais fraca | `Damage band DAMAGED->CRITICAL power=0.50` |
| 5 | Deixe a barra chegar a 0 no alto (ou use o preset `F5-falha-motor`) | "Falha de motor: descida controlada"; a aeronave desce sozinha procurando um lugar livre, freia e pousa duro | `Engine failed reason=BAR_ZERO`; `Autorotation start/target/flare/end result=OK` |
| 6 | Durante a descida, vire pela câmera ou por A/D | A aeronave segue você em vez do ponto escolhido | `Autorotation target ... source=PLAYER` |
| 7 | Depois do pouso, tente ligar o motor | Não liga; a tripulação de IA desce | `Aircraft unusable`; nenhum `Engine` religando |
| 8 | Pouse e pare num heliponto seu ou no seu ponto de surgimento | "REARME" e "REPARO" enchendo; em 10 s munição e combustível, em 20 s a barra a 100% | `Rearm start zone=...`; `Rearm supply done`; `Rearm health done` |
| 9 | Tente rearmar com inimigo perto, ou andando | O progresso para | `Rearm paused reason=ENEMY_NEAR` ou `MOVING` |
| 10 | Abra o mapa com a barra abaixo de 50% | Ícones "Rearme" no mapa; um aviso com a distância e o rumo da área mais perto | `Rearm zones n=...` |
| 11 | Voe na frente a 100–300 m (preset `F5-antiaereo`) | Seta amarela na borda e bipe lento quando um antiaéreo trava | `[ARC][AAA] Lock`; `Missile warning stage=LOCK` |
| 12 | Continue até ele disparar | Seta vermelha, "MÍSSIL!" piscando, bipe rápido | `[ARC][AAA] Launch`; `Missile warning stage=LAUNCH` |
| 13 | Aperte a tecla do despistador (padrão K) quando o míssil estiver perto | Faíscas atrás da aeronave; o míssil quase sempre erra; **nenhum texto de "despistado"** | `Flare n=2/3`; `Flare roll ... result=DEFEATED` |
| 14 | Solte o despistador cedo demais | O míssil continua vindo | `Flare` sem `Flare roll` |
| 15 | Leve um míssil em cheio | A aeronave é destruída na hora | `Instant kill type=EXPLOSIVE` |
| 16 | Desligue "Dano simplificado" no F11 em voo, com a barra baixa | Nada explode; volta o dano normal do jogo | `Restored vanilla reason=SETTING bar=... zone>=0.20` |
| 17 | Fora da escaramuça (ou num cenário do jogo base) | Nenhum antiaéreo, nenhuma área de rearme, nenhuma tecla de despistador | nenhuma linha `[ARC][AAA]`; nenhuma `Rearm zones` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-53` | Quanto o helicóptero aguenta? Um RPG em cheio destrói ou só tira barra? | ~150 tiros de fuzil ou 2 foguetes levam a 25%; RPG só tira barra; míssil antiaéreo destrói |
| `QT-54` | A barra e o alarme estão bons (formato, lugar, quando toca)? | 10 segmentos e %, em qualquer assento; som ao entrar em cada faixa e a cada 10 s abaixo de 25% |
| `QT-55` | Sem motor: você quer dirigir pelo modo em uso ou sempre por A/D? A aeronave deve procurar onde pousar? Incomoda ouvir o motor como se estivesse ligado? | Modo em uso; procura até você mexer; motor soando ligado |
| `QT-56` | Se o inimigo não tiver míssil portátil, dar a ele o lançador de outra facção carregada? Criar posições antiaéreas montadas? | Não e não |
| `QT-57` | O aviso de míssil (seta, "MÍSSIL!", bipes) está claro? | Seta e "MÍSSIL!" piscando; bipe lento ao travar, rápido no disparo |
| `QT-58` | Despistadores: a tecla, quantas cargas, quanto demora, automático? | Tecla K, 3 cargas, 20 s por carga, nunca automático |
| `QT-59` | Rearme: onde, quanto tempo, custo e como mostrar as áreas? | Helipontos, surgimento aliado e ponto da loja, 25 m; 10 s e 20 s juntos; grátis; ícone e aviso abaixo de 50% |
