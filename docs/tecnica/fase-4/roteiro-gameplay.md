# Fase 4 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seção "== Resumo por módulo"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-41` a `QT-48` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Para ver uma captura, o fim da escaramuça ou a loja cheia numa sessão curta, peça ao agente os presets `F4-captura`, `F4-vitoria` ou `F4-carteira`. As provas da E0 o agente roda sozinho; não fazem parte deste roteiro.

| # | Experimente | O que você deve ver | O que o log deve mostrar |
|---|---|---|---|
| 1 | Abra o mapa (M) no começo da escaramuça | Setores azuis (seus), vermelhos (deles), amarelos onde a linha passa | `[ARC][FRT] Map draw sectors=<n> polys=<p> ms=<< 2>` |
| 2 | Avance com seu esquadrão sobre um setor inimigo e fique lá | O setor pisca; depois de uns 45 s, "Setor X capturado" e "Rádio: ..."; "+500 PR · Setor X" | `Capture start ... by=<sua facção>`; `Captured ... flags=PLAYER_PRESENT`; `Earn reason=SECTOR pts=500` |
| 3 | Fique longe (mais de 1 km) enquanto os aliados tomam um setor | Nenhum aviso; no mapa, a cor muda | `Captured ...`; `Notify skipped ... dist=<> 1000>` |
| 4 | Mate alguns inimigos e destrua um veículo | **Nada aparece na tela** | `Earn reason=KILL class=... pts=...`; nenhum aviso |
| 5 | Abra o F6 | "Pontos: N" no topo; Kits, Veículos, Esquadrão; o preço em cada linha | `[ARC][SHP] provider=REQ` |
| 6 | Compre o kit de metralhador | A arma e os carregadores mudam na hora; a roupa fica | `Purchase item=kit.MG paid=200`; `Kit applied role=MG ... ms=<< 1000>` |
| 7 | Compre um jipe | Ele aparece perto (até 50 m) | `Vehicle spawned ... where=FRONT dist=<≤ 50>` |
| 8 | Compre um helicóptero | "Helicóptero pronto: 820 m, nordeste" | `Vehicle spawned ... where=HELIPAD` ou `REAR` |
| 9 | Tente comprar com um inimigo a menos de 100 m, ou fora de setor seu | A linha mostra o motivo e a compra não sai | `Purchase refused ... reason=enemy_near dist=` ou `reason=sector` |
| 10 | Compre um esquadrão e ande | Ele aparece fora da vista e vem atrás de você | `Bought squad id=... size=...`; `Budget mode=PURCHASE` |
| 11 | Aperte F1 (ou "Trocar de corpo" na roda T) e escolha alguém a 400 m | A tela de troca com a distância; você assume em até 2 s; o antigo segue lutando | `Voluntary swap ... dist=<≥ 300> took=<< 2>s`; `Old body -> squad=... aiActive=true` |
| 12 | Aperte F1 de novo logo em seguida | "Troca disponível em N s" | `Voluntary refused reason=cooldown` |
| 13 | Aperte F1 com um inimigo bem perto | "Inimigo perto demais para trocar" | `reason=enemy_near` |
| 14 | Aperte F1 pilotando um helicóptero no ar | Antes do teste de voo: "Pouse antes de trocar". Depois: você troca e o helicóptero orbita e pousa sozinho | `reason=airborne_pilot`; ou `Session detached`, `Detached landed` |
| 15 | Jogue até um lado perder (ou peça o preset de vitória) | A tela de resultado: vencedor, tempo, setores com você, pontos; **sem abates** | `Decided winner=`; `Result shown` |
| 16 | Escolha Contraofensiva | "Contraofensiva: o inimigo retomou N setores"; a luta continua | `Result option=COUNTER returned=<n>` |
| 17 | Escolha Recomeçar | Nova escaramuça, mesma área; os pontos voltam a 1.000 | `Result option=RESTART`; `Wallet reset start=1000` |
| 18 | Fora da escaramuça, abra o F6 | A loja de sempre, 42 veículos, de graça | nenhuma `[ARC][SHP] provider=REQ` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-41` | Captura direta (o setor passa ao atacante) ou em dois passos (primeiro disputado)? Proporção e tempo? | Direta, o dobro de soldados por 45 s |
| `QT-42` | No mapa: cores translúcidas ou só contornos? Quão forte? Piscar o setor em captura? Também no minimapa? | Cores a 25%, piscando, fora do minimapa |
| `QT-43` | Aviso de captura: até que distância, quanto tempo? Quer uma barra de captura no HUD? | Até 1 km (ou se você esteve lá), 4 s, sem barra |
| `QT-44` | O que a tela de resultado mostra? | Vencedor, tempo, setores com você, pontos (nunca abates) |
| `QT-45` | Escala dos abates: 100/400/800/1.000, ou dez vezes mais? | 100/400/800/1.000; setor 500 |
| `QT-46` | Os preços estão bons? Quer os 42 veículos antigos também na escaramuça, como "Extras"? | Tabela da loja; lista antiga só fora |
| `QT-47` | F1 está boa para a troca? A tela deve mostrar a recarga e a distância? | F1 e a roda T; recarga e distância visíveis; 30 s de recarga |
| `QT-48` | Pilotando no ar: ao trocar, o helicóptero orbita e pousa, pousa já, ou a troca é recusada? | Orbita 2 min e pousa (depois do teste de voo) |
