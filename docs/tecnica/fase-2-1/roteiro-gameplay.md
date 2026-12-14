# Fase 2.1 — O que experimentar jogando

Este roteiro é curto de propósito. O usuário joga do jeito dele; o agente lê o log depois (`bash tools/log.sh`). Cada item diz o que experimentar e o que o log deve mostrar. As questões `QT-17` a `QT-28` (e a `QT-15`) são as perguntas de gosto que o usuário pode responder a qualquer momento.

Use `tools/jogar.bat` (liga a depuração). Para os números finos, o agente põe `logging.aer = "DEBUG"` no `config.json`.

| # | Experimente | O que você deve ver | O que o log deve mostrar |
|---|---|---|---|
| 1 | Pilote o "Mi-8 armado" e olhe o chão à frente | Um "+" amarelo onde os foguetes vão cair | `Weapons seat=PILOT_GUNS`; `Impact model=BALLISTIC` (ou `STRAIGHT` com "aprox.") |
| 2 | Atire foguetes perto, médio e longe | Caem perto do "+" | (E0) `S4 shot ... err=` dentro do critério |
| 3 | Ligue o ataque (botão do meio) e atire perto de um inimigo | O nariz corrige um pouco para o lado do inimigo; a aeronave não mergulha | `Assist bias deg=` ≤ 2,5; `Combat stab on/off dAlt=` ≤ 5 |
| 4 | Ligue a órbita (N) e vá para a porta (U), em terceira pessoa | A câmera fica parada mesmo com a aeronave girando; a arma aponta para o centro | `GunAim on`; `GunAim miss` ≤ 10 m a 300 m |
| 5 | Mire perto de um inimigo pela porta, depois mexa o mouse rápido | A arma "gruda" de leve e solta quando você mexe | `Assist target`; nenhum `Assist` com aliados |
| 6 | Ponha um marcador no mapa e segure N | A aeronave vai sozinha e paira lá | `FlyTo start`, `FlyTo arrive` |
| 7 | No meio da viagem, aperte W | O controle volta para você | `FlyTo cancel reason=CMD` |
| 8 | Voe baixo e rápido contra um morro, sem olhar para cima | Sobe sozinha; "TERRENO À FRENTE" | `Terrain avoid on` |
| 9 | No F11, ligue "Voo manual estabilizado" e voe | Mouse inclina, A/D giram, W/S sobem; soltando o mouse, nivela e para | `Arbiter ... -> STABILIZED`; `Manual brake done hoverDrift=` ≤ 1 |
| 10 | Dirija um BTR e use Shift e Caps | A torre funciona como sempre | Nenhuma mudança no `[ARC][LEG]`/`[ARC][VEH]` |

## Perguntas de gosto (responda quando quiser)

O agente usa o padrão até você responder.

| Marcador | Pergunta | Padrão |
|---|---|---|
| `QT-15a` | Ao chegar no marcador, a aeronave paira, orbita ou pousa? | Paira |
| `QT-15b` | Ao atirar, a aeronave fica firme (você continua voando), para no ar, ou não faz nada? | Fica firme |
| `QT-17` | Na porta, em terceira pessoa, a arma deve sempre apontar para o centro da tela (substituindo o Shift e o Caps da torre antiga nos helicópteros)? | Sim |
| `QT-18` | Mostrar também o "+" de queda da bala na porta? | Não |
| `QT-19` | Segurar N para o voo até ponto está bom, ou prefere outra tecla? | Segurar N |
| `QT-20` | O voo manual estabilizado deve vir ligado? | Desligado |
| `QT-21` | No voo manual, soltar o mouse deve frear até parar? | Sim |
| `QT-22` | No voo manual, mouse para a frente abaixa o nariz (como um manche) ou levanta? | Abaixa |
| `QT-23` | O desvio de terreno também vale na órbita e no piloto automático? | Sim |
| `QT-24` | O "+" de impacto junto da cruz e do círculo no ataque polui a tela? | Mostrar os três |
| `QT-25` | Altura e velocidade da viagem até o marcador? | 100 m e 150 km/h |
| `QT-26` | Força da atração da mira: fraca, boa ou forte? | Média (0,35) |
| `QT-27` | No voo manual, W/S sobem e descem (como na vanilla) ou aceleram (como no voo pela câmera)? | Sobem e descem |
| `QT-28` | A viagem até o marcador pode sair da área da escaramuça? | Pode |
