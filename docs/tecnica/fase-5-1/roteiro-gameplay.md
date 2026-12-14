# Fase 5.1 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seção "== Resumo por módulo"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-60` a `QT-62` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Para ver pedidos mais vezes numa sessão curta, peça ao agente o preset `F51-missoes`.

| # | Experimente | O que você deve ver | O que o log deve mostrar |
|---|---|---|---|
| 1 | Decole num helicóptero armado e voe sobre a frente | Depois de 1 min, um texto: "Esquadrão X pede apoio aéreo: infantaria a 850 m, nordeste. Fumaça vermelha." | `[ARC][MSN] Mission requested id=... squad=... type=INFANTRY` |
| 2 | Abra o mapa | Um ícone no ponto do pedido; no HUD, um losango | `Marker id=... map=1 hud=1` |
| 3 | Voe até o ponto | Fumaça vermelha subindo perto do inimigo | `Mission engaged`; `Smoke ... color=RED at=TARGET` |
| 4 | Ataque o alvo | Nada aparece a cada abate | `Contribution kind=KILL` (uma vez) |
| 5 | Espere o combate acabar ali | Uns 30 s depois do último inimigo visto: "+750 PR · Missão cumprida" | `Mission done ... clearSec=30`; `[ARC][REQ] Earn reason=MISSION pts=750` |
| 6 | Com um pedido na tela, abra a roda T e escolha "Recusar pedido de apoio" | "Pedido de apoio recusado"; o ícone some | `Mission refused id=...` |
| 7 | Ignore um pedido | Lembretes a cada 30 s; em 2 min, "Pedido de apoio expirou" | `Mission expired id=...` |
| 8 | Engaje e depois pouse longe por mais de 30 s | "Missão de apoio encerrada", sem perder nada | `Mission failed reason=GROUNDED` |
| 9 | Voe desarmado, ou fique no chão | Nenhum pedido | nenhuma `Mission requested` |
| 10 | Use um apoio da roda (barragem, helicóptero) durante uma missão | O abate pelo apoio conta como sua ajuda | `Contribution kind=KILL reason=SUPPORT` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-60` | Que tipos de alvo, com que frequência e com que texto? | Infantaria, veículo e antiaéreo; 90 s entre pedidos, o primeiro 60 s depois de decolar armado; texto com esquadrão, tipo, distância, direção e cor da fumaça; lembrete a cada 30 s |
| `QT-61` | Fumaça e marcador: cor, onde, e o losango no HUD? | Fumaça vermelha no alvo; ícone no mapa e losango no HUD |
| `QT-62` | O aviso de missão cumprida está bom? | "+750 PR · Missão cumprida" por 4 s, quando o esquadrão confirma "sem ameaça" |
