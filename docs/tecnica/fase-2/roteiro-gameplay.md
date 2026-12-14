# Roteiro de teste de jogo — Fase 2 (voo assistido)

Pré-requisitos:
- ramo `fase-2-e0` compilado pelo agente ("RESULTADO: OK");
- jogo aberto pelo `tools\jogar.bat` (passa `-arcDebug`);
- no `config.json` do perfil, `"logging": { "aer": "DEBUG" }` (liga o log `Tune` e a medida de tempo). O agente lê o log sozinho.

Teclas do voo (só no assento do piloto, com a escaramuça em andamento, porque `flight.scope = "SKIRMISH"`):

| Tecla | O que faz |
|---|---|
| W / S | Acelera / reduz (soltar mantém a velocidade) |
| A / D | Curva para a esquerda / direita (giram a mira, como o mouse) |
| Q / E | Desliza de lado |
| Shift / Ctrl | Sobe / desce |
| Mouse | Para onde a aeronave vai (a câmera fica presa no mundo) |
| Alt (olhar livre) | Olha em volta sem mudar o rumo |
| Botão do meio do mouse (clique), ou botões laterais 4/5 | Liga/desliga o modo ataque: o nariz aponta para o círculo (vermelho, "MIRA"); a altitude fica. Desliga sozinho no pouso, na órbita e ao sair do piloto |
| H (toque) | Trava a altitude |
| H (segurar) | Trava o pairar |
| N | No piloto: liga a órbita no ponto mirado (ou no marcador do mapa); outro N desliga e deixa a altitude travada. Na porta: órbita no ponto mirado; com a órbita ativa, muda só o centro |
| I | Inverte o sentido da órbita |
| `.` / `,` (ou Num8 / Num2) | Sobe / desce a altura da órbita |
| `ç` / `~` (ou Num6 / Num4) | Aumenta / diminui o raio da órbita (no teclado ABNT2: Ç ao lado do L, `~` logo à direita dele) |
| U | Próximo assento (piloto → porta → outra porta → passageiro) |
| Y | Volta ao piloto |
| J | Pouso automático |

Em qualquer lugar da escaramuça (a pé também), um "V" vermelho com a distância marca cada esquadrão inimigo que a IA aliada viu no último minuto (erro de ~50 m; some a menos de 100 m). Chave: F11 › "Inimigos avistados pelos aliados" (`D-73`).

## Parte A — prova técnica E0 (decide os padrões)

Siga o pedido de teste da `E0-prova-tecnica-de-voo.md`, passos 1 a 12, **fora da escaramuça** (abrir o mundo sem iniciar). Fora da escaramuça o voo assistido não age, e a sonda (Num8, ou a tecla `]` ao lado do Enter para quem não tem teclado numérico) fica sozinha.

## Parte B — voo assistido (dentro da escaramuça)

Inicie uma escaramuça em Everon. F6 → Aéreos → "UH-1H armado".

| # | Passo | Esperado | Etapa |
|---|---|---|---|
| 1 | Entrar no piloto, ligar o motor | Aviso "Voo assistido ligado"; linha de estado embaixo; círculo azul e cruz na tela | E1, E2 |
| 2 | Segurar Shift no chão até ~30 m | Sobe reto, sem girar, deriva ≤ 3 m | E2-1 |
| 3 | W por 3 s e soltar; depois S até parar | A velocidade desejada sobe e fica; S reduz até pairar | E2-2 |
| 4 | Em ~150 km/h, virar a câmera 90° | Curva contínua, perde ≤ 20 m, inclina ≤ 35° | E2-3 |
| 5 | Voar 2 min | Nota de suavidade (1 a 5) | E2-4 |
| 6 | Em cruzeiro, descer até < 15 m | "ALTITUDE BAIXA" piscando, com som; a aeronave não desce mais | E2-5 |
| 7 | Segurar Alt e olhar para o lado; soltar | O rumo não muda; ao soltar, volta à direção anterior | E2-6 |
| 8 | F11 → desligar "Voo pela câmera" em voo; religar | Volta ao voo vanilla na hora (o mouse mexe o cíclico normalmente; autohover); religar sem tranco | E2-7 |
| 9 | Repetir 4 e 7 em terceira pessoa (V) | Igual | E2-8 |
| 10 | Abrir a roda (T) em voo e mexer o mouse | A aeronave não vira | E2-10 |
| 11 | A 80 m, toque em H; olhar para baixo 10 s | "ALTITUDE TRAVADA"; a altitude varia ≤ 5 m | E3-1 |
| 12 | Segurar H; esperar 60 s; girar 180° com o mouse | "PAIRAR TRAVADO"; fica no lugar (≤ 5 m); gira no eixo | E3-2, E3-3 |
| 13 | Com o pairar travado, apertar W; depois Shift | W solta a posição (fica "ALTITUDE TRAVADA"); Shift solta a altitude | E3-5 |
| 14 | Abaixo de 30 m, descer com Ctrl até o chão | Indicador "m · m/s" embaixo; nos últimos 10 m, ≤ 2 m/s; "Pousado" | E4-1, E4-2 |
| 15 | A 15 m e 20 km/h, descer | Para na horizontal antes do toque e nivela | E4-3 |
| 16 | Descer sobre uma encosta | "TERRENO INCLINADO" | E4-4 |
| 17 | A 50 m sobre uma vila, J | Marcador no ponto; pousa sozinha em lugar plano e livre a ≤ 100 m | E4-5 |
| 18 | Mirar um ponto a ~600 m e G | Órbita de 300 m a 150 m, com a porta voltada ao centro | E5-1 |
| 19 | U (vai à metralhadora); esperar 3 voltas | Troca instantânea; a órbita continua; altura varia ≤ 15 m | E5-2, E5-4 |
| 20 | Na porta: Num8/2, Num6/4, I; Shift e A/D | Altura, raio e sentido mudam; Shift e A/D continuam da torre (depois da Fase 2.1, Shift só vale aqui com `flight.gun.doorAim = false`, `D-75`) | E5-3 |
| 21 | U até o passageiro; depois Y | Cada troca ≤ 0,5 s; Y volta ao piloto sem tranco | E5-4 |
| 22 | Pairar travado → U para a porta; depois voo manual → U | Fica no lugar; no segundo caso voa reto e nivelado ("PILOTO AUTOMÁTICO") | E5-5 |
| 23 | Repetir 2–4 e 18–19 com o "Mi-8 armado" e o "UH-60 Black Hawk" | Sem giro descontrolado; ou "não é compatível" | E2-9, E6-T4 |
| 24 | `config.json`: `"modules": { "aer": false }` | Voo vanilla, nenhum erro | RNF-05 |

Devolver: OK/FALHOU por passo, com as notas.
