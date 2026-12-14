# Fase 2 — Voo assistido (marco M2)

> **Requisitos:** AER-01, AER-02, AER-03, AER-04 e os itens de PRG-04 que ligam e desligam cada um.
> **Resultado jogável:** um jogador que nunca pilotou no Reforger pega um helicóptero na loja (F6), decola, voa para onde a câmera aponta, trava a altitude ou paira, põe a aeronave em órbita sobre um ponto, pula para a metralhadora da porta e atira enquanto o piloto automático mantém a órbita, volta ao assento do piloto e pousa com assistência.
> **Estado:** detalhada em 07/12/2026 e revisada pela sabatina 3 ([`../06-sabatina-3-2026-12-07.md`](../06-sabatina-3-2026-12-07.md)). As decisões que dependem da prova técnica estão marcadas como "decidir na E0" ou remetem à tabela de decisão da E0.
> **Pré-requisito do roteiro (`D-50`):** o detalhamento foi feito com o teste integrado da Fase 1 incompleto (P1, P2, P3 e P5 pendentes), a pedido do usuário (07/12/2026). A E0 pode ser feita já, no ramo `fase-2-e0`, sem merge antes de o P3 da Fase 1 passar. A E1 em diante só começa depois de a Fase 1 passar no teste integrado, e as linhas "decidir na E0" são reescritas nesse momento.

---

## 1. O que o jogador vê na Fase 2 (fluxo completo)

1. Na escaramuça (o voo assistido vale só nela, resposta do usuário à `QT-04`), abre a loja (F6), categoria "Aéreos", e compra um UH-1H. O helicóptero aparece perto dele.
2. Entra no assento do piloto. O voo assistido liga sozinho (assistência `flightCamera` ligada no F11). Aparece a retícula com dois marcadores: a direção desejada (para onde a câmera aponta) e a direção real (vetor de voo).
3. Liga o motor como no vanilla. Segura **Shift** e o helicóptero sobe na vertical, sem girar e sem derivar. A potência fica por conta da assistência.
4. Aperta **W**: a velocidade desejada aumenta enquanto a tecla está apertada. Solta: a velocidade fica. **S** reduz até pairar. **A/D** deslizam para os lados.
5. Gira o mouse: a aeronave faz a curva até apontar para onde a câmera aponta, inclinando no máximo 35°, sem perder altitude. Inclinar a câmera para baixo ou para cima faz a aeronave descer ou subir, nunca abaixo de 15 m sobre o terreno em cruzeiro (aviso sonoro).
6. Usa o olhar livre do jogo (**Alt**): a câmera se solta e ele olha em volta sem mudar o rumo.
7. Toque curto em **H**: trava a altitude. Toque longo: trava altitude e posição (paira). O indicador na tela mostra qual trava está ativa. Qualquer comando de movimento solta a trava correspondente.
8. Mira um ponto no chão e aperta **G**: a aeronave entra em órbita de 300 m de raio a 150 m sobre o terreno, com a porta da metralhadora voltada para o centro. **Num8/Num2** mudam a altura da órbita e **Num6/Num4** o raio, de qualquer assento. **I** inverte o sentido.
9. Aperta **U**: pula na hora para a metralhadora da porta. O piloto automático mantém a órbita. **U** de novo vai para a outra porta, depois para o assento de passageiro. **Y** volta direto ao assento do piloto.
10. Se a aeronave tomar dano crítico com ele fora do assento do piloto, toca um alarme e aparece "Aperte Y para voltar aos controles".
11. Desce abaixo de 30 m: aparece o indicador de proximidade do solo (altura e velocidade de descida). O pouso assistido limita a descida a 2 m/s nos últimos 10 m, nivela e freia antes do toque, e avisa se o terreno tiver mais de 12° de inclinação.
12. Aperta **J**: a aeronave procura o ponto livre e plano mais próximo, num raio de 100 m, e pousa sozinha. (Na ordem das etapas, o pouso, E4, vem antes da órbita, E5.)
13. Desligar `flightCamera` no F11 devolve o voo padrão do jogo na hora, sem a aeronave ficar presa em nenhum estado da assistência.

As teclas acima foram **aprovadas pelo usuário** (`QT-05`, 07/12/2026), depois de conferidas contra o vanilla na sabatina 3. W/S/A/D e Shift/Ctrl são lidos por ações próprias do mod nas mesmas teclas, só no assento do piloto.

**Fora da Fase 2** (não implementar): dano simplificado (AER-05), descida controlada automática (AER-06), retícula de ponto de impacto (AER-07), despistadores (AER-08), missões aéreas (AER-09), rearme rápido (AER-10, que a loja herdada já cobre em parte), inserção por helicóptero (AER-11), voo assistido para a IA (Q1, `D-16`), asa fixa, a passagem da aeronave na troca voluntária (TRC-02, Fase 4: sessão destacada do `AER`, `D-114`; nunca piloto de IA, `D-113`).

## 2. Princípios técnicos da fase

1. **Duas peças trocáveis.** A cadeia é sempre a mesma: **intenção** (o que o jogador quer) → **guia** (velocidade, rumo e altura desejados) → **atuador** (o que mexe no helicóptero). Só o atuador depende da prova técnica. Existem dois:
   - **Manche virtual** (`ARC_StickActuator`, preferido): escreve os valores das ações vanilla do helicóptero (`HelicopterCyclicForward`, `HelicopterAntiTorqueLeft`, `HelicopterCollectiveIncrease`, ...) com `SetActionValue` no `OnPrepareControls()` do controlador do helicóptero, que roda antes de as entradas serem coletadas (`D-49`). O modelo de voo continua sendo o nativo. **Não provado:** o único uso vanilla de `SetActionValue` é um componente de exemplo não usado (`SCR_CharacterControllerComponent_Test.c:9-13`).
   - **Física direta** (`ARC_PhysicsActuator`): aproxima a velocidade linear e angular da aeronave das desejadas com `Physics.SetVelocity` e `Physics.SetAngularVelocity`. Funciona com o assento do piloto vazio. **Não provado a cada quadro:** o vanilla usa `SetVelocity` em helicóptero só como pulso a cada 2 s (`SCR_HelicopterCinematicFlyComponent.c:24-32, 57-60`).
2. **Ninguém fica preso (`D-51`).** A sessão acompanha a aeronave, mas só mexe no estado vanilla (mouse no cíclico, modo do coletivo, autohover, limites da cabeça, travamento dos controles) quando um modo assume eixos, e devolve tudo ao desengatar ou soltar: assistência desligada, troca de assento sem piloto automático, saída do veículo, morte, troca de corpo, aeronave destruída, fim do jogo. Nenhum modo fica ativo se a assistência dele estiver desligada.
3. **Intenção por ações próprias.** As ações vanilla do cíclico somam o mouse e são as mesmas que o manche escreve. Por isso frente, trás, lados, subir e descer são ações `ARC_Aer*`, só de teclado, nas teclas que o jogador já usa no helicóptero (W/S/A/D, Shift/Ctrl), ativas só no assento do piloto. O precedente é a direção herdada (`ARC_LegDrv*`). O olhar livre é o do jogo (`IsFreeLookEnabled`). Os ajustes feitos de outros assentos não usam Shift nem WASD, que na porta são da torre herdada.
4. **Nada de IA nova.** A Fase 2 não cria soldados. O teto do diretor (`D-34`) não é afetado.
5. **Por quadro, com orçamento (`D-47`).** Só a malha intenção → guia → atuador roda a cada quadro, e só com sessão ativa, no máximo 0,3 ms, sem `TraceMove` por quadro (`GetAltitudeAGL` é nativo). Alarme, busca de pouso e inclinação têm temporizadores próprios (máximo 5 Hz). Suavizações dependem de `dt`.
6. **Módulo global com alcance (`D-48`).** O `AER` é um `ARC_GlobalModule` (só o runtime tem tick por quadro), com `flight.scope = "SKIRMISH"` (padrão, cumpre a `D-37`) ou `"ANYWHERE"` (só por escolha do usuário, `QT-04`).

## 3. Etapas

Cada etapa termina compilando e testável. Execute **na ordem**.

| Etapa | Arquivo | Conteúdo | Requisitos |
|---|---|---|---|
| E0 | [`E0-prova-tecnica-de-voo.md`](E0-prova-tecnica-de-voo.md) | **Prova técnica bloqueante**: manche virtual, física direta, assento do piloto vazio, troca de assento, câmera e mouse, helicóptero de mod, toque no solo. Escolha do atuador | AER-T0 |
| E1 | [`E1-base-de-controle-e-modulo-aer.md`](E1-base-de-controle-e-modulo-aer.md) | `ARC_VehicleControlBase` extraída do `VEH` (testes de ouro da EM de novo), módulo `AER`, telemetria, PID, configuração, teclas, sessão com `Release()` seguro | AER-T1 a AER-T6, `D-35` |
| E2 | [`E2-voo-pela-camera.md`](E2-voo-pela-camera.md) | Intenção, guia do voo manual, atuador escolhido, limites, altitude mínima, retícula, olhar livre | AER-01 |
| E3 | [`E3-travas.md`](E3-travas.md) | Trava de altitude e trava de posição, indicador | AER-02 |
| E4 | [`E4-pouso-assistido.md`](E4-pouso-assistido.md) | Indicador de proximidade, descida limitada, frenagem, inclinação, pouso automático, tolerância a toques | AER-04 |
| E5 | [`E5-orbita-e-troca-de-assento.md`](E5-orbita-e-troca-de-assento.md) | Órbita, piloto automático com o assento vazio, troca instantânea de assento, alarme de dano crítico | AER-03 |
| E6 | [`E6-teste-integrado.md`](E6-teste-integrado.md) | Assistências na página F11, critérios de aceite com o usuário, helicóptero de mod, desempenho, regressão | Todos |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas técnicas | Etapa | Teste |
|---|---|---|---|
| (prova técnica) | AER-T0 | E0 | E0 perguntas P1–P9 |
| `D-35` (base comum) | AER-T1 | E1 | EM testes de ouro (direção) + E1 teste 1 |
| (infraestrutura do voo) | AER-T2 a AER-T6 | E1 | E1 testes 2–6 |
| AER-01 | AER-01-T1 a AER-01-T7 | E2 | E2 testes 1–11; E6 critérios 1 e 2 |
| AER-02 | AER-02-T1 a AER-02-T4 | E3 | E3 testes 1–8 |
| AER-04 | AER-04-T1 a AER-04-T6 | E4 | E4 testes 1–8 |
| AER-03 | AER-03-T1 a AER-03-T7 | E5 | E5 testes 1–11; E6 critério 3 |
| PRG-04 (itens AER-01 a AER-04) | PRG-04-T4 | E6 | E6 teste 1 |
| RNF-01 (desempenho) | E6-T2 | E6 | E6 teste 4 |
| RNF-05 (módulo desligável) | AER-T2 | E1 | E1 teste 6 |
| RNF-07 (regressão herdada) | AER-T1, E6-T3 | E1, E6 | Testes de ouro da EM |

## 5. Critério de saída da Fase 2

1. Etapas E0–E6 prontas (definição de pronto em `00-processo-e-regras.md`, seção 9).
2. Os critérios de aceite de AER-01 a AER-04 da especificação funcional verificados pelo usuário e registrados na E6.
3. Teste integrado de 30 minutos numa escaramuça em Everon usando o helicóptero, sem erros de script do mod.
4. Pelo menos um helicóptero de mod carregado (UH-60 do AUS ou Mi-24 do WCS) voando com as quatro assistências.
5. Testes de ouro da direção herdada (EM) aprovados depois da extração da `ARC_VehicleControlBase`.
6. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o que a E0 revelou.
