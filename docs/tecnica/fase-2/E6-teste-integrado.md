# E6 — Assistências e teste integrado da Fase 2

> **Objetivo:** ligar os quatro itens de voo na página de assistências, verificar os critérios de aceite de AER-01 a AER-04 com o usuário, provar um helicóptero de mod, medir desempenho e repetir a regressão das funcionalidades herdadas.
> **Requisitos:** todos da fase, PRG-04 (itens AER-01 a AER-04), RNF-01, RNF-07.
> **Depende de:** E0–E5.

## PRG-04-T4 — Assistências de voo na página F11

- `ARC_Version.CURRENT_PHASE = 2`: os itens `flightCamera`, `flightLocks`, `orbitAutopilot` e `assistedLanding` deixam de mostrar "Disponível na Fase 2" e passam a valer (a página já os tem, `UI/ARC_AssistsPage.c:30-33`).
- A mudança vale na hora, inclusive em voo (o módulo lê as assistências a cada quadro, AER-T2).
- A F11 já abre a página fora da escaramuça (`ARC_Input.OnOpenAssists`, `ARC_Input.c:80-87`). Com `flight.scope = "SKIRMISH"`, fora da escaramuça os quatro itens de voo continuam editáveis, mas mostram a nota `assist.flight_skirmish_only` ("Vale só na escaramuça"). Com `"ANYWHERE"`, sem nota.

| Chave | pt_br | en |
|---|---|---|
| `assist.flight_skirmish_only` | `Vale só na escaramuça` | `Skirmish only` |

## E6-T1 — Critérios de aceite com o usuário

| # | Critério (especificação funcional) | Como medir |
|---|---|---|
| 1 | AER-01: um jogador sem experiência decola, voa 2 km e pousa num ponto marcado, sem acidente, em até 3 tentativas | O usuário faz o percurso com marcador no mapa; se possível, com uma pessoa que não pilota no Reforger. O log conta tentativas (cada sessão nova ou aeronave destruída) |
| 2 | AER-01: a 150 km/h, câmera girada 90°, curva contínua perdendo ≤ 20 m | Log `Tune` (E2 teste 3) |
| 3 | AER-03: órbita estável por 3 voltas na metralhadora da porta, variação ≤ 15 m | Log (E5 teste 2) |
| 4 | AER-02 e AER-04 | Testes das etapas E3 e E4 repetidos numa escaramuça real, com inimigos atirando |

## E6-T2 — Desempenho (RNF-01)

Escaramuça em Everon, intensidade alta, 10 min de voo com assistência: FPS médio no voo comparado com 10 min a pé (`debugging.freezeAfterSec` não se aplica). Critério: queda ≤ 5% atribuível ao módulo. Com `log.aer = "DEBUG"`, o módulo registra o tempo médio do quadro do `AER` a cada 60 s (`System.GetTickCount` antes e depois); o limite é 0,3 ms.

## E6-T3 — Regressão

- Testes de ouro da EM (direção, mira, recarga, loja).
- Fase 1: roda de comandos (T) dentro do helicóptero com o esquadrão embarcado ("Entrar no veículo" **não** põe ninguém no assento do piloto da aeronave da sessão; a roda aberta congela a direção desejada, E2); troca de corpo ao morrer pilotando, ao morrer na porta durante a órbita e ao trocar para um aliado dentro da mesma aeronave (nos dois últimos, a sessão é solta e não há piloto automático).
- Diretor com o jogador no ar (`R-17`): esquadrões não surgem à vista de quem está a 150 m de altura; o desvio por falta de contato (ESC-05) continua coerente; sair da área voando não gera erro.
- `modules.aer = false` numa escaramuça de 10 min: sem erro (RNF-05).

## E6-T4 — Helicópteros do jogo base e de mod

Os dois do jogo base: **UH-1H e Mi-8** (o rotor do Mi-8 gira no sentido oposto: o sinal do pedal sai da telemetria, nunca de constante; conferir que as quatro assistências funcionam nos dois).

Com os mods instalados do usuário (só existem com os mods carregados; os helicópteros vêm do `ARC_LegacyCatalog`, exceção da `D-40`): UH-60 do AUS (está na loja) e, se carregado, Mi-24 do WCS. As quatro assistências funcionam, ou o modelo é recusado com `aer.unsupported` e `Warn` (`R-16`).

## Teste integrado (30 min)

Escaramuça em Everon, intensidade média. Roteiro: comprar o UH-1H armado, embarcar o esquadrão (roda de comandos), voar até a linha de frente, orbitar um setor inimigo atirando da porta, pousar com o pouso automático, desembarcar, morrer, trocar de corpo, voltar a um helicóptero. Sem erros de script do mod no log.

## Registro de implementação

**Parte de código feita em 11/12/2026:**
- `ARC_Version.CURRENT_PHASE = 2`;
- nota `assist.flight_skirmish_only` na F11 com `flight.scope = SKIRMISH` fora da escaramuça em andamento;
- medida de tempo do quadro do `AER` a cada 60 s com `logging.aer = "DEBUG"` (linha `Perf frames=… totalMs=… avg=…`).

O relógio de script só tem milissegundos. A média vem da soma em muitos quadros e só é confiável como ordem de grandeza.

Os critérios de aceite, o desempenho, a regressão e o teste de 30 min dependem do usuário (`fase-2/roteiro-gameplay.md`).
