# Fase 4.1 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`, seção "== Resumo por módulo"). Cada item diz o que experimentar e o que o log deve mostrar. Nada aqui é obrigatório, nem tem ordem. As questões `QT-49` a `QT-52` são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Para ter os quatro apoios logo, peça ao agente o preset `F41-seq`. Para comprar apoios à vontade, o `F4-carteira`. As provas da E0 o agente roda sozinho; não fazem parte deste roteiro.

| # | Experimente | O que você deve ver | O que o log deve mostrar |
|---|---|---|---|
| 1 | Faça 3 abates sem morrer | "Apoio liberado: drone de reconhecimento" (5 s); nada aparece a cada abate | `Streak count=3`; `Unlocked type=DRONE at=3` |
| 2 | Morra e volte | A contagem zerou; o drone guardado continua | `Streak reset reason=death`; `Summary ... stock=D1...` |
| 3 | Troque de corpo com F1 no meio de uma sequência | A contagem continua | nenhum `Streak reset` na troca |
| 4 | Roda T → "Apoios" → drone, olhando para um vale com inimigos | "Drone no ar"; inimigos marcados por 45 s; "Drone: N contatos, ..." | `Call type=DRONE via=AIM`; `Mark ... source=SUPPORT`; `Drone end` |
| 5 | Mate um inimigo marcado pelo drone | A marca fica até o fim do drone | nenhum `Expired` antes de `Drone end` |
| 6 | Peça a caixa com Espaço ("no meu local") | A caixa cai (ou aparece com fumaça) em até 20 s | `Call ... via=SELF`; `Supply landed ... after=` |
| 7 | Encoste na caixa com pouca munição e o kit gasto | Carregadores entram; o kit recarrega | `Box resupply`; `Kit refilled` |
| 8 | Peça a barragem sobre um grupo inimigo | "Rádio: barragem a caminho, 10 segundos"; a área no mapa; 8 granadas | `Barrage start`; oito `Barrage shell`; `Kill credited: reason=SUPPORT` |
| 9 | Peça a barragem a menos de 100 m de você | "Alvo perto de você: peça de novo em 5 s"; na segunda, ela vem | `Call awaiting confirm`; `Barrage start ... confirmed=true` |
| 10 | Olhe para o céu e peça um apoio | "Sem alvo"; o apoio continua guardado | `Call refused ... reason=no_target` |
| 11 | Abra a roda e feche sem escolher | Nada gasto | nenhum `Call` |
| 12 | Escolha "Drone (mapa)" e clique num ponto longe (depois da prova do mapa) | O drone vai ao ponto do mapa | `Pick done owner=SEQ`; `Call ... via=MAP` |
| 13 | Compre um apoio no F6 e tente comprar o mesmo de novo | Primeiro "Comprado"; depois "Apoio já guardado" | `Purchase item=support.<T>`; `reason=stocked` |
| 14 | Faça 10 abates seguidos (depois do teste de voo) e peça o helicóptero | Ele chega, orbita 90 s, os artilheiros atiram, depois vai embora | `Gunship spawned`; `on station`; `ended reason=done` |
| 15 | Termine a escaramuça | A tela de resultado mostra "Melhor sequência" | `Result shown`; `SEQ Summary best=` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-49` | O aviso "Apoio liberado" de 5 s sem som está bom? 1,5 s entre as granadas da barragem? Pedir confirmação quando o alvo está a menos de 100 m de você? | Os três como estão |
| `QT-50` | A caixa de suprimentos cai do céu ou aparece no chão com fumaça colorida? | Cai, se a prova automática aprovar; senão, fumaça |
| `QT-51` | Pedir apoio também pilotando o helicóptero? O "no meu local" (Espaço) vale para quais apoios? | Não do piloto; drone e suprimentos |
| `QT-52` | Enquanto o helicóptero de apoio não existe, o 10º abate libera nada ou uma barragem extra? | Nada |
