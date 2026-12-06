# Fase 1 — Núcleo jogável (marco M1)

> **Requisitos:** ESC-01, ESC-02, ESC-03, ESC-04, ESC-05, TRC-01, TRC-03, TRC-04, TRC-05, INF-03, PRG-04 (parcial), mais a migração das funcionalidades do `CLD_RIS` (§1.3, RNF-07; etapa EM)
> **Resultado jogável:** o jogador abre o cenário "Arcade Skirmish — Everon", configura a escaramuça num painel, entra no corpo do líder de um esquadrão aliado e luta numa batalha contínua entre esquadrões de IA. Ao morrer, escolhe outro soldado aliado para assumir. Comanda o próprio esquadrão por uma roda de comandos.

---

## 1. O que o jogador vê na Fase 1 (fluxo completo)

1. No menu **Cenários** do jogo, escolhe "Arcade Skirmish — Everon" (ou "— Arland").
2. O mundo carrega e o jogador nasce num **corpo de preparação** (um fuzileiro da facção padrão) no ponto inicial do mundo. A **página de configuração** abre sozinha.
3. Ele pode fechar a página (Backspace), andar, abrir o mapa vanilla (M) e **pôr um marcador**, que servirá de centro da área. Reabre a página com **F10**.
4. Escolhe centro, raio, facções, intensidade e hora do dia (ou clica em **Aleatório**) e clica em **Iniciar**.
5. Em até 10 s: o mod monta a área e os setores, cria o esquadrão do jogador num setor aliado perto da frente e transfere o jogador para o **líder** desse esquadrão. O corpo de preparação é apagado. O diretor começa a povoar a área com esquadrões das duas facções, sempre fora da visão do jogador.
6. A batalha corre: esquadrões atacam, defendem e reforçam setores perto da linha divisória e perto do jogador. Se ele ficar 60 s sem inimigos a menos de 400 m, o diretor manda inimigos na direção dele.
7. **T** abre a roda de comandos: seguir, segurar posição, atacar ali, suprimir ali, entrar no veículo, sair do veículo, reagrupar.
8. Ao **morrer**, abre a tela de troca com os aliados elegíveis num plano tático. Ele escolhe um (ou aperta Espaço para "o mais próximo da frente") e assume o soldado em até 2 s. Com a **troca automática** ligada (F11, assistências), isso acontece sem tela.
9. Sem aliados elegíveis, aparece "Reforços em 10 s", e o jogador assume o líder de um esquadrão novo.

10. Em **qualquer cenário** (do mod ou não), as funcionalidades herdadas do `CLD_RIS` funcionam como antes: loja na F6, conserto na F9, modo livre na F8, direção pelo posto de artilheiro, mira da torre em terceira pessoa, retícula, navegação até o marcador e comandos de chat. O `CLD_RIS` não precisa mais ser carregado.

**Fora da Fase 1** (não implementar): captura de setores, mapa de setores, economia nova (a REQ; a loja herdada já existe), apoios, ferimentos novos, recolha de munição, marcação, voo assistido, música, rádio falado, perfil, dificuldade, modos de jogo, troca voluntária.

## 2. Etapas

Cada etapa termina compilando e testável. Execute **na ordem**.

| Etapa | Arquivo | Conteúdo | Requisitos |
|---|---|---|---|
| E0 | [`E0-fundacao.md`](E0-fundacao.md) | Addon, game mode, mundo, camada global (`ARC_Runtime`), núcleo (`ARC_Core`, módulos, eventos), configuração JSON, log, localização, notificações, entrada, menu genérico, **prova técnica de posse** | CORE, RNF-04, RNF-05, RNF-09, RNF-10 |
| EM | [`EM-migracao-cld-ris.md`](EM-migracao-cld-ris.md) | **Migração do `CLD_RIS`** (port fiel): direção, mira, recarga da torre, loja e pontos, modo livre, conserto, HUD, chat, recompensas; detecção do `CLD_RIS`; aposentadoria do `CLD_RIS` | §1.3, RNF-07 |
| E1 | [`E1-catalogo-de-conteudo.md`](E1-catalogo-de-conteudo.md) | Descoberta de facções, personagens e veículos a partir do conteúdo carregado | RNF-06, base de ESC-01/ESC-03 |
| E2 | [`E2-area-e-setores.md`](E2-area-e-setores.md) | Área circular, grade de setores, linha divisória, consultas espaciais | base de ESC-02/ESC-04 (prepara FRT-01) |
| E3 | [`E3-diretor-orcamento-e-surgimento.md`](E3-diretor-orcamento-e-surgimento.md) | Diretor, teto de soldados, ondas, equilíbrio, surgimento fora da visão, esquadrões motorizados, limpeza | ESC-02, ESC-03 |
| E4 | [`E4-ordens-e-acao-continua.md`](E4-ordens-e-acao-continua.md) | Ordens dos esquadrões, foco no jogador, garantia de ação contínua | ESC-04, ESC-05 |
| E5 | [`E5-configuracao-da-escaramuca.md`](E5-configuracao-da-escaramuca.md) | Corpo de preparação, página de configuração, aleatório, persistência, início da escaramuça | ESC-01 |
| E6 | [`E6-troca-de-corpo.md`](E6-troca-de-corpo.md) | Morte, tela de troca, elegibilidade, troca automática, reforço sem aliados | TRC-01, TRC-03, TRC-04, TRC-05 |
| E7 | [`E7-roda-de-comandos.md`](E7-roda-de-comandos.md) | Ponto de mira, roda de comandos, waypoints dos comandos, confirmação | INF-03 |
| E8 | [`E8-assistencias.md`](E8-assistencias.md) | Menu de assistências (parcial) e persistência | PRG-04 (parcial) |
| E9 | [`E9-teste-integrado.md`](E9-teste-integrado.md) | Mundo de Arland, teste de 30 min, desempenho, estabilidade, critérios de aceite | Todos |

## 3. Matriz de rastreabilidade

| Requisito | Tarefas técnicas | Etapa | Teste |
|---|---|---|---|
| ESC-01 | ESC-01-T1 a ESC-01-T8 | E5 | E5 testes 1–8; E9 P1 |
| ESC-02 | ESC-02-T1, ESC-02-T2 | E3 | E3 testes 2, 3; E9 P1 |
| ESC-03 | ESC-03-T1 a ESC-03-T8 | E3 | E3 testes 1, 4–8; E9 P4 |
| (geometria de FRT-01, antecipada) | FRT-01-T1 a FRT-01-T3 | E2 | E2 testes 1–4 |
| ESC-04 | ESC-04-T1 a ESC-04-T4 | E4 | E4 testes 1–3, 5, 6 |
| ESC-05 | ESC-05-T1 a ESC-05-T3 | E4 | E4 teste 4 |
| TRC-01 | TRC-01-T1 a TRC-01-T6 | E6 | E6 testes 1–3, 7 |
| TRC-03 | TRC-03-T1 a TRC-03-T3 | E6 | E6 teste 4 |
| TRC-04 | TRC-04-T1 | E6 | E6 teste 5 |
| TRC-05 | TRC-05-T1, TRC-05-T2 | E6 | E6 testes 6, 8 |
| INF-03 | INF-03-T1 a INF-03-T6 | E7 | E7 testes 1–8 |
| PRG-04 (parcial) | PRG-04-T1 a PRG-04-T3 | E8 | E8 testes 1–3 |
| RNF-04 | CORE-T4, CORE-T5 | E0 | E0 teste 3 |
| RNF-05 | CORE-T3 | E0 | E0 teste 4; cada etapa |
| RNF-06 | CAT-T0 a CAT-T3 | E1 | E1 testes 1–4 |
| RNF-09 | CORE-T5 | E0 | E0 teste 3 |
| RNF-10 | CORE-T6 | E0 | E0 teste 2 |
| RNF-01 | E9-T3 | E9 | E9 P3 |
| RNF-03 | ESC-03-T6, E9-T2 | E3, E9 | E9 P4 |
| RNF-08 | H-04, H-06 | E0, E9 | E9 P1, P2 |
| RNF-07 | LEG-T1 a LEG-T8, TRC-01-T4, E9-T4 (P5) | EM, E6, E9 | EM testes 1–12 (testes de ouro); E9 P5 |
| §1.3 (migração do `CLD_RIS`) | LEG-T1 a LEG-T8, CORE-T11 | E0, EM | EM testes 1–12 |

## 4. Critério de saída da Fase 1

1. Todas as etapas E0–E9 prontas (definição de pronto em `00-processo-e-regras.md`, seção 9).
2. Teste integrado de 30 minutos em Everon e de 15 minutos em Arland sem erros de script do mod (E9).
3. Os critérios de aceite da especificação funcional para ESC-01, ESC-02, ESC-05 e TRC-01 verificados e registrados em E9.
4. Lista de desvios e decisões novas atualizada em `02-decisoes-riscos-questoes.md`.
