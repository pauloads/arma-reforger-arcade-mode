# Fase 2.1 — Helicóptero de combate (marco M2.1)

> **Requisitos:** AER-07 (retícula de ponto de impacto), AER-12 (mira em terceira pessoa nas armas da aeronave), AER-13 (atração da mira nas armas da aeronave), AER-14 (voo até um ponto do mapa), AER-15 (desvio de terreno), AER-16 (estabilização em combate), AER-17 (voo manual estabilizado) e os itens da PRG-04 que ligam e desligam cada um.
> **Resultado jogável:** o jogador pega o "Mi-8 armado" ou o "UH-1H armado", voa no voo pela câmera ou no novo voo manual estabilizado, vê onde os foguetes vão cair, atira com a mira levemente atraída para o inimigo, manda a aeronave voar sozinha até o marcador do mapa desviando dos morros, pula para a metralhadora da porta e acerta em terceira pessoa o ponto para onde olha, com a aeronave firme enquanto atira.
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 5 ([`../10-sabatina-5-2026-12-11.md`](../10-sabatina-5-2026-12-11.md)), das decisões `D-59` a `D-65` e dos ajustes que o usuário fez no voo depois dos testes de 12 e 13/12 (`D-71` a `D-73`). As decisões novas são `D-74` a `D-85`, os riscos `R-35` a `R-45` e as questões `QT-17` a `QT-28`, todos registrados em `02-decisoes-riscos-questoes.md`.
> **Pré-requisito:** a **E0 desta fase pode rodar já**, porque só registra medidas no log com `debugging.enabled` (o `tools/jogar.bat` passa `-arcDebug`). **A E1 em diante só começa com a Fase 2 aprovada pelo usuário** (`D-59`, `D-74`).

---

## 0. Como esta fase é implementada (processo de 14/12/2026)

O usuário mudou o processo em 14/12/2026. Um **agente implementador roda sozinho no PC do usuário**, sem conversar com quem escreveu estes documentos. O usuário liga o computador, manda implementar e compilar o que está refinado e testa jogando, **sem roteiro**, sugerindo ajustes. Por isso, cada etapa desta pasta segue quatro regras:

1. **Nada de decisão de arquitetura na implementação.** Cada etapa diz os arquivos, as classes, os campos do `config.json`, a ordem das chamadas e o que cada log escreve. Onde a plataforma pode surpreender, há um plano B escrito.
2. **Gosto do jogador vai ao usuário, com padrão.** Cada questão de gosto tem um número `QT-xx` (`QT-17` a `QT-28`) e um **padrão proposto**. O implementador usa o padrão enquanto o usuário não responde. Mudar de padrão depois é trocar um valor do `config.json` ou uma chave do F11.
3. **Provas técnicas no começo.** A E0 junta a prova S4 e as medições P10, P11 e P12 que faltam da Fase 2 (`D-62`). Cada uma tem critério de aprovação **lido do log** e plano B.
4. **Aceite verificável pelo log.** Cada etapa lista as linhas `[ARC][AER] ...` que provam que a funcionalidade rodou e os números que precisam aparecer. O implementador lê o log depois de cada sessão de jogo do usuário (`bash tools/log.sh`) e marca o critério como OK ou FALHOU no "Registro de implementação" da etapa.

O bloco "Pedido de teste" de cada etapa continua no formato de `00-processo-e-regras.md` §8, mas os passos são **o que o usuário naturalmente faz jogando**. Ele não precisa seguir a ordem. O `roteiro-gameplay.md` desta pasta é curto e só sugere o que experimentar.

## 1. O que o jogador vê na Fase 2.1 (fluxo completo)

1. Na escaramuça, compra o "Mi-8 armado" na loja (F6). Entra no assento do piloto. O voo pela câmera liga como na Fase 2.
2. Com as armas do piloto, aparece um **"+" amarelo no ponto previsto de impacto** dos foguetes (AER-07). Ele se move com a velocidade, a inclinação e a gravidade. O círculo azul do voo pela câmera e a cruz do nariz continuam como estão (`D-72`).
3. Liga o modo ataque (botão do meio do mouse, `D-72`): o nariz segue o círculo vermelho. Ao apertar o gatilho perto de um inimigo, a aeronave corrige o rumo em no máximo 3° na direção dele (AER-13). Nunca mexe no nariz para cima ou para baixo.
4. Enquanto atira, a aeronave fica firme: não desce porque a câmera olha para baixo, não balança com o recuo e segura a velocidade e a altura (AER-16).
5. Coloca um marcador no mapa vanilla (M) e **segura N** (padrão proposto, `QT-19`): a aeronave vira para o marcador e voa sozinha a 150 km/h, a 100 m sobre o terreno, subindo antes dos morros (AER-14, AER-15). `.` e `,` mudam a altura de cruzeiro. Qualquer tecla de movimento cancela o voo automático. Ao chegar, a aeronave paira (padrão, `QT-15`).
6. Aperta **U**: vai para a metralhadora da porta. Em terceira pessoa, a câmera fica parada no mundo, mesmo com a aeronave girando na órbita, e **a arma aponta para o centro da tela** (AER-12). Um "+" mostra para onde o cano aponta. Perto de um inimigo, a mira é puxada de leve para ele (AER-13).
7. No F11, liga "Voo manual estabilizado" (AER-17). No assento do piloto, o mouse inclina e rola a aeronave como um manche, A/D giram (pedal), W/S sobem e descem. Ao parar o mouse, a aeronave nivela e freia até pairar (padrão, `QT-21`). Não há torque para corrigir.
8. Cada assistência nova tem a sua chave no F11 e pode ser desligada na hora, sem a aeronave ficar presa (`D-51`).

**Fora da Fase 2.1** (não implementar): dano simplificado (AER-05), descida controlada (AER-06), despistadores (AER-08), missões aéreas (AER-09), rearme (AER-10), inserção (AER-11), voo assistido para a IA (`D-16`), asa fixa, antecipação de alvo em movimento na atração (fica para quando o usuário pedir), fala de rádio dos contatos (Fase 3, `D-73`), atração em qualquer arma fora da aeronave (`D-61`, §1.4).

## 2. Princípios técnicos da fase

1. **Tudo no módulo `AER`** (`ARC_FlightModule`, global, `D-48`) e seguindo o `flight.scope` (`D-63`). Sem `modded` novo: a lista fechada da `01-arquitetura.md` §4.1 não muda (`D-77`).
2. **Um atuador só, com árbitro de intenções (`D-65`).** As intenções novas (voo até ponto, voo manual estabilizado) entram no mesmo guia e no mesmo atuador da Fase 2. O árbitro (E1) diz, em uma tabela, qual intenção escreve em cada eixo e o que cancela o quê. Os filtros (desvio de terreno, estabilização em combate, atração nas armas fixas) agem **depois** da escolha do modo, em ordem fixa.
3. **Nada pesado por quadro (`D-47`).** Por quadro só rodam a malha intenção → guia → atuador e a parte de entrada e de tela das armas (ângulos da torre, projeção das retículas), sem nenhum `TraceMove`. Traçados, previsão de impacto, busca de alvos e leitura do terreno rodam em temporizadores próprios (no máximo 5 Hz, com orçamento por passo, como manda a `D-47`). O tempo médio do quadro do `AER` continua com teto de 0,3 ms (linha `Perf` com `logging.aer = "DEBUG"`).
4. **Exceção estreita da §1.4 (`D-61`).** A atração só vale para armas montadas na aeronave e operadas de um assento dela. A guarda está no código, num lugar só (`ARC_AerWeapons.IsAircraftWeaponSeat`, E1). A mira herdada da torre (`ARC_TurretAim`) não ganha atração.
5. **Mira herdada intocada, salvo uma guarda (`D-63`, `D-75`).** A mira nova da porta mora no `AER`. Se a P12 mostrar que a porta é uma torre (o que a leitura do código indica), o `ARC_TurretAim.GetTurret` ganha **uma linha** que devolve `null` quando o `AER` está mirando aquela torre. Os testes de ouro da EM são repetidos (RNF-07).
6. **Mensagens pelo `ARC_Notify`, textos pelo `ARC_Loc`, teclas fora das reservadas.** Shift, Caps Lock, W/A/S/D no posto de artilheiro, F6–F9 e as demais teclas herdadas não ganham função nova (`01-arquitetura.md` §10). A única mudança de tecla é o N segurado (`QT-19`).
7. **Sem IA nova.** Nada desta fase cria soldados; o teto do diretor (`D-34`) não muda.

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando e jogável.

| Etapa | Arquivo | Conteúdo | Requisitos |
|---|---|---|---|
| E0 | [`E0-prova-s4-e-medicoes.md`](E0-prova-s4-e-medicoes.md) | Provas no começo: P10, P11 e P12 da Fase 2 (`D-62`) e a S4 (assentos de porta, mira herdada na porta, câmera da porta, previsão de impacto a 200, 400 e 800 m). Tudo passivo, só com depuração | AER-T7 |
| E1 | [`E1-arbitro-e-base.md`](E1-arbitro-e-base.md) | Árbitro de intenções, leitor de armas e gatilho (`ARC_AerWeapons`), configuração, chaves do F11, campos de atitude no alvo do atuador | AER-T8 a AER-T10, PRG-04-T5 |
| E2 | [`E2-mira-terceira-pessoa-e-reticula.md`](E2-mira-terceira-pessoa-e-reticula.md) | Mira em terceira pessoa na porta, retícula de impacto do piloto e (opcional) da porta, guarda no `ARC_TurretAim` | AER-12, AER-07 |
| E3 | [`E3-atracao-da-mira.md`](E3-atracao-da-mira.md) | Atração na porta (ponto deslocado) e nas armas fixas (viés de rumo), alvos a 5 Hz | AER-13 |
| E4 | [`E4-voo-manual-estabilizado.md`](E4-voo-manual-estabilizado.md) | Terceiro modo de voo: manche virtual pelo mouse, nivela e paira sozinho | AER-17 |
| E5 | [`E5-desvio-de-terreno.md`](E5-desvio-de-terreno.md) | Leitura do terreno à frente a 5 Hz, piso de velocidade vertical interpolado por quadro | AER-15 |
| E6 | [`E6-voo-ate-ponto.md`](E6-voo-ate-ponto.md) | Voo até o marcador do mapa, chegada configurável, cancelamento por comando | AER-14 |
| E7 | [`E7-estabilizacao-em-combate.md`](E7-estabilizacao-em-combate.md) | Plataforma estável enquanto atira, no piloto e no piloto automático | AER-16 |
| E8 | [`E8-teste-integrado.md`](E8-teste-integrado.md) | Assistências no F11, critérios de aceite pelo log, desempenho, regressão da Fase 2 e da mira herdada | Todos, PRG-04 |

**Por que esta ordem.** As armas (E2, E3) não dependem do laço de voo e dão retorno rápido ao usuário. O voo manual (E4) vem antes do desvio de terreno (E5), porque o desvio também vale nele. O voo até ponto (E6) usa o desvio de terreno. A estabilização (E7) usa o gatilho (E1) e todos os modos.

## 4. Matriz de rastreabilidade

| Requisito | Tarefas técnicas | Etapa | Verificação pelo log |
|---|---|---|---|
| (provas) P10–P12, S4 | AER-T7 | E0 | Linhas `Probe21 ...` (E0, tabela de critérios) |
| `D-65` (árbitro) | AER-T8 | E1 | `Arbiter mode ...` a cada troca de modo |
| (armas e gatilho) | AER-T9 | E1 | `Weapons seat=...` ao trocar de assento |
| (configuração, F11) | AER-T10, PRG-04-T5 | E1 | `Config flight.* ok`; F11 com os 4 itens novos |
| AER-12 | AER-12-T1 a AER-12-T5 | E2 | `GunAim on ...`, `GunAim miss ...` (erro ≤ 10 m a 300 m) |
| AER-07 | AER-07-T1 a AER-07-T3 | E2 | `Impact model=...`; S4 `err` dentro do critério |
| AER-13 | AER-13-T1 a AER-13-T4 | E3 | `Assist target ...`, `Assist bias ...` (≤ 3°) |
| AER-17 | AER-17-T1 a AER-17-T4 | E4 | `Tune mode=STABILIZED ...`; `Manual level ...` |
| AER-15 | AER-15-T1 a AER-15-T3 | E5 | `Terrain floorVs=...`; `Perf` ≤ 0,3 ms |
| AER-14 | AER-14-T1 a AER-14-T4 | E6 | `FlyTo start/arrive/cancel ...` |
| AER-16 | AER-16-T1 a AER-16-T3 | E7 | `Combat stab on/off ...`; variação de altura ao atirar |
| PRG-04 (itens AER-07, AER-13, AER-15, AER-16, AER-17) | PRG-04-T5 | E1, E8 | Chaves salvas em `settings.json`; desligar não gera erro |
| RNF-01 | E8-T2 | E8 | `Perf ... avg=` ≤ 0,3 ms |
| RNF-05 | AER-T10 | E1, E8 | `modules.aer = false` sem erro |
| RNF-07 | AER-12-T4, E8-T3 | E2, E8 | Testes de ouro da EM (6, 7 e 12, contextos a e b) |

## 5. Critério de saída da Fase 2.1

1. Etapas E0–E8 prontas (definição de pronto em `00-processo-e-regras.md` §9), com os critérios de aceite de cada etapa marcados pelo log.
2. Os critérios de aceite de AER-07 e AER-12 a AER-17 da especificação funcional verificados e registrados na E8. O de AER-17 ("jogador sem experiência voa 1 km e paira em até 3 tentativas") é avaliado pelo usuário.
3. Uma sessão de jogo do usuário de 30 minutos ou mais numa escaramuça, usando o helicóptero armado, sem erro de script do mod no log.
4. `Perf` do `AER` com média ≤ 0,3 ms nas sessões com as assistências novas ligadas.
5. Testes de ouro da mira herdada (EM 6, 7 e 12, contextos a e b) aprovados, se a guarda do `ARC_TurretAim` entrou.
6. As questões `QT-15` e `QT-17` a `QT-28` respondidas pelo usuário ou mantidas no padrão com a aceitação dele, e as decisões novas copiadas para `02-decisoes-riscos-questoes.md`.
