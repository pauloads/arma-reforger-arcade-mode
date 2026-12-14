# 03 — Roteiro de fases

As fases seguem os marcos M1–M6 da especificação funcional (seção 7). Cada fase termina **jogável**: dá para iniciar uma escaramuça e jogar por 30 minutos com tudo o que já foi entregue. Estão detalhadas em nível de implementação as Fases 1 (com a 1.1 e a 1.2), 2, 2.1 e 3. As outras têm aqui o escopo, a abordagem técnica prevista e os pontos de verificação, para que o detalhamento futuro não contradiga a arquitetura.

| Fase | Marco | Requisitos | Resultado jogável | Detalhamento |
|---|---|---|---|---|
| **1** | M1 — Núcleo jogável | ESC-01 a ESC-05, TRC-01, TRC-03, TRC-04, TRC-05, INF-03, PRG-04 (parcial) | Escaramuça contínua em Everon e Arland, troca de corpo ao morrer, roda de comandos do esquadrão | **Aprovada pelo usuário (08/12/2026, `D-58`):** [`fase-1/`](fase-1/00-visao-geral.md) |
| **1.1** | Pedidos depois do teste da Fase 1 (`D-53`) | INF-03 (ampliado), INF-06, INF-07, LEG-T9 (mira fina na torre) | Formação, modo de combate, curar e comandos de veículo na roda; lista do esquadrão; zeragem automática; mira fina com Shift+Ctrl | Sabatina 4 feita ([`08`](08-sabatina-4-2026-12-08.md)); etapa detalhada em [`fase-1/E10-fase-1-1.md`](fase-1/E10-fase-1-1.md); **fechada em 11/12/2026** (S2 e testes da roda seguem no teste da Fase 1.2) |
| **1.2** | M1.2 — Apoio de morteiro (`D-59`) | ART-01 a ART-04 | Time de morteiro por lado; o jogador pede fogo pela roda e pelo mapa | Sabatina 5 feita ([`10`](10-sabatina-5-2026-12-11.md)); etapa detalhada em [`fase-1/E11-fase-1-2.md`](fase-1/E11-fase-1-2.md); **fechada em 11/12/2026** (S5 aprovada; S6 e os demais passos ficam pendentes, a pedido do usuário) |
| 2 | M2 — Voo assistido | AER-01 a AER-04 | Helicóptero pilotável por iniciante, travas, órbita com troca para a metralhadora da porta, pouso assistido | **Pronto (07/12/2026, sabatina 3):** [`fase-2/`](fase-2/00-visao-geral.md). Exceção ao portão (`D-50`). **Código E1–E6 em 11/12/2026** (`D-70`), aguardando a prova E0 e os testes de jogo ([`fase-2/roteiro-gameplay.md`](fase-2/roteiro-gameplay.md)) |
| 2.1 | M2.1 — Helicóptero de combate (`D-59`) | AER-07, AER-12 a AER-17 | Mira em terceira pessoa e atração nas armas da aeronave, voo até ponto, desvio de terreno, estabilização, voo manual estabilizado | Sabatina 5 feita; **detalhada em 14/12/2026:** [`fase-2-1/`](fase-2-1/00-visao-geral.md) (ramo `fase-2-1`). A E0 (sonda passiva) pode rodar já; E1 em diante só com a Fase 2 aprovada (`D-74`) |
| 3 | M3 — Infantaria arcade | INF-01, INF-02, INF-04, INF-05 | Ferimentos simplificados, recolha de munição, marcação de inimigos, IA legível | Sabatina 6 feita ([`12`](12-sabatina-6-2026-12-14.md)); **detalhada em 14/12/2026:** [`fase-3/`](fase-3/00-visao-geral.md) (ramo `fase-3`). Exceção ao portão (`D-86`): a E0 (provas) roda antes de qualquer funcionalidade; teste integrado e merge depois da Fase 2 aprovada |
| 4 | M4 — Estrutura de batalha | FRT-01 a FRT-05, REQ-01, REQ-02, SEQ-01 a SEQ-03, TRC-02, TRC-06 | Linha de frente com captura, economia, loja, apoios, troca voluntária | A detalhar |
| 5 | M5 — Aeronaves completas | AER-05, AER-06, AER-08 a AER-10 (a AER-07 foi para a Fase 2.1, `D-59`) | Dano simplificado, autorrotação, despistadores, missões de apoio aéreo, rearme | A detalhar |
| 6 | M6 — Atmosfera e meta | ATM-01 a ATM-03, PRG-01 a PRG-03, AER-11 | Música, rádio, eventos, perfil, modos, dificuldade, inserção por helicóptero | A detalhar |

Regra para todas as fases: **o detalhamento de uma fase só começa quando a anterior passou no teste integrado.** Exceções registradas: (1) a Fase 2 foi detalhada com o teste integrado da Fase 1 incompleto, a pedido do usuário (`D-50`); a implementação dela segue as condições da `D-50`. (2) A Fase 3 foi detalhada antes da Fase 2 aprovada, a pedido do usuário, para o implementador assíncrono (`D-86`): implementação no ramo `fase-3` (criado do `fase-2-1`; um ramo por fase, cada um a partir do anterior), E0 antes de qualquer funcionalidade, teste integrado e merge só depois da Fase 2 aprovada, e cada módulo novo desligável por `modules.*` para não atrapalhar o teste do voo. A Fase 2.1 também foi detalhada antes da hora, com a E1 em diante presa à Fase 2 aprovada (`D-74`). O que se aprender na plataforma (APIs divergentes, limitações) entra no apêndice A e em `02-decisoes-riscos-questoes.md` antes do próximo detalhamento.

---

## Fase 1 — Núcleo jogável (detalhada)

Ver [`fase-1/00-visao-geral.md`](fase-1/00-visao-geral.md). Inclui a etapa **EM** (migração do `CLD_RIS`, depois da E0): ao fim da Fase 1, o `CLD_RIS` está aposentado e as funcionalidades herdadas rodam no ArcadeSkirmish em qualquer cenário (`D-37`, `D-38`).

**Ganchos que a Fase 1 deixa prontos para as próximas** (implementar só a interface ou o evento, sem a funcionalidade):

- `ARC_SectorGrid` com posse por célula e adjacência; a Fase 4 só acrescenta captura, visualização e regras de cerco.
- `ARC_Events` com os eventos `OnCharacterKilled`, `OnPlayerBodyChanged`, `OnSquadSpawned`, `OnSquadRemoved` e `OnSkirmishStarted`. REQ, SEQ, ATM e PRG vão consumi-los.
- `ARC_PossessionService.Possess()` reutilizável pela troca voluntária (TRC-02) e pelo voo (troca de assento, AER-03).
- `ARC_AimPoint` (ponto no centro da mira), que a marcação (INF-04) e os apoios (SEQ-03) vão reutilizar.
- `ARC_Settings.assists` com todas as chaves de PRG-04, inclusive as das fases futuras: ficam salvas, mas sem efeito até a fase correspondente.

---

## Fase 1.1 — Pedidos depois do teste da Fase 1 (`D-53`)

Etapa `fase-1/E10`, depois do reteste da roda (`D-52`) e do P3 da Fase 1, e antes da E1 da Fase 2. Decisões `D-53` a `D-57`, provas técnicas S1 (zeragem, bloqueante para a INF-07) e S2 (formação). Relatório: [`08-sabatina-4-2026-12-08.md`](08-sabatina-4-2026-12-08.md). Etapa: [`fase-1/E10-fase-1-1.md`](fase-1/E10-fase-1-1.md).

## Fase 1.2 — Apoio de morteiro (ART-01 a ART-04, `D-59`)

Depois do teste da E10 e antes da E1 da Fase 2. A E0 da Fase 2 não depende dela. Relatório: [`10-sabatina-5-2026-12-11.md`](10-sabatina-5-2026-12-11.md).

**Abordagem prevista (`D-60`, `D-66` a `D-68`).** Módulo `ART` (`ARC_FireSupportModule`) no `ARC_Core`, tick de 0,5 s, desligável. O diretor reserva as vagas da guarnição no teto de IA. O time é um grupo de IA com o morteiro registrado (`AddUsableVehicle`) e uma caixa de granadas criada pelo script; a missão de fogo é um `AIWaypoint_ArtillerySupport` com o número de tiros, e o estoque é do módulo. Pedido pela roda (INF, ponto do `ARC_AimPoint`) e pelo mapa vanilla. Y e U saem das alternativas da roda (`D-64`).

**Provas no início:** S5 (IA de artilharia por script: tempo até o 1º tiro, tiros contados, dispersão, sem caixa, fora do alcance, sob fogo, CPU; plano B tiro simulado) e S6 (clique no mapa no mundo do mod). A S5 pode rodar antes, num ramo próprio.

**Critério de saída:** critérios de aceite de ART-01 a ART-04 da especificação funcional.

## Fase 2 — Voo assistido (AER-01 a AER-04)

> **Detalhada** em [`fase-2/`](fase-2/00-visao-geral.md) (sabatina 3, [`06-sabatina-3-2026-12-07.md`](06-sabatina-3-2026-12-07.md)). O texto abaixo é a abordagem original, mantida como histórico; onde divergir, vale a pasta `fase-2/`.

**Abordagem prevista.** Módulo `AER` com um controlador `ARC_FlightAssistController` que, a cada quadro de física, lê a intenção do jogador (direção da câmera, W/S, A/D, subir/descer) e escreve os comandos de coletivo, cíclico e pedal na simulação do helicóptero. O controle usa PIDs separados para rumo, inclinação, rolagem, altitude e velocidade.

- **Reaproveitamento do módulo `VEH` (`D-35`):** a direção herdada do `CLD_RIS` (agora `ARC_Drive`, etapa EM) escreve direto na simulação de veículos terrestres com o assento do motorista vazio. O piloto automático de órbita (AER-03) usa a mesma ideia na simulação do helicóptero. Primeira tarefa da fase: extrair do `VEH` a base comum `ARC_VehicleControlBase` (leitura de entrada e ciclo "assumir, aplicar e soltar") e repetir os testes de ouro da EM. O núcleo de voo (PIDs, coletivo, cíclico, pedal) é novo, porque `SetThrottle`/`SetSteering` são de veículo terrestre (`CLD_RIS_Drive.c:156-157, 183`). Ao soltar o controle (assistência desligada no PRG-04, troca de assento ou saída), o helicóptero não pode ficar preso em estado de assistência. A direção herdada exclui helicópteros, então não há conflito entre as duas.
- **Troca de assento instantânea:** via `CompartmentAccessComponent` (verificar se há movimento entre assentos sem animação; senão, teleporte de assento por sair e entrar no mesmo quadro).
- **Prova técnica obrigatória no início da fase:** (1) quais APIs da simulação de helicóptero aceitam entradas por script (`VehicleHelicopterSimulation`, `HelicopterControllerComponent` ou similares, a verificar na documentação local); (2) se o motor e o rotor funcionam com o assento do piloto vazio; (3) se a física aceita entradas a cada quadro sem trepidação.
- **Q1 (voo assistido para a IA):** decidido que não (ver `D-16`). A IA aliada usa o voo vanilla.

**Critério de saída:** critérios de aceite de AER-01 a AER-04 da especificação funcional.

## Fase 2.1 — Helicóptero de combate (AER-07, AER-12 a AER-17, `D-59`)

**Detalhada em 14/12/2026** em [`fase-2-1/`](fase-2-1/00-visao-geral.md), a pedido do usuário, sem esperar a E0 da Fase 2 (`D-74`): a E0 da Fase 2.1 é uma sonda passiva que mede a P10, a P11, a P12 ampliada e a S4 e pode rodar já; a E1 em diante só começa com a Fase 2 aprovada.

**Etapas.** E0 prova S4 e medições (sonda `ARC_AerProbe21`, só com depuração) → E1 árbitro de intenções e base (`D-76`, config e F11 da `D-83`) → E2 mira em terceira pessoa na porta e retícula de impacto (AER-12, AER-07) → E3 atração da mira (AER-13, só na escaramuça, `D-80`) → E4 voo manual estabilizado (AER-17, escolhido no F11, `D-78`, `D-79`) → E5 desvio de terreno (AER-15) → E6 voo até ponto (AER-14, N segurado, `D-82`, chegada pairando, `D-85`) → E7 estabilização em combate (AER-16, "plataforma estável", `D-84`) → E8 teste integrado.

**Abordagem (`D-61`, `D-63`, `D-65`, `D-74` a `D-85`).** Tudo no módulo `AER`, seguindo o `flight.scope`, sem `modded` novo (`D-77`). Mira em terceira pessoa na porta e nas armas do piloto (`ARC_AerGunAim`) com, no máximo, uma guarda condicional de uma linha na mira herdada (`D-75`, ajusta a `D-63`; testes de ouro EM 6, 7 e 12). Retícula de impacto por script, temporizadores das armas a 5 Hz (`D-81`). Atração da mira estreita, só no rumo nas armas fixas. Voo manual estabilizado, voo até ponto e desvio de terreno sobre o mesmo atuador, com árbitro de ordem fixa (`D-76`); terreno a 5 Hz, nada por quadro (`D-47`).

**Pendência herdada:** a `QT-15` continua aberta; o implementador usa os padrões da `D-84` e da `D-85`. As questões de gosto da fase são a `QT-17` a `QT-28`, todas com padrão.

**Critério de saída:** critérios de aceite de AER-07 e AER-12 a AER-17 da especificação funcional, verificados pelo log e sem objeção do usuário (`fase-2-1/E8`).

## Fase 3 — Infantaria arcade (INF-01, INF-02, INF-04, INF-05)

**Detalhada em 14/12/2026** em [`fase-3/`](fase-3/00-visao-geral.md) (sabatina 6, [`12-sabatina-6-2026-12-14.md`](12-sabatina-6-2026-12-14.md); decisões `D-86` a `D-100`, riscos `R-46` a `R-64`, questões `QT-29` a `QT-40`, todas com padrão em uso). Ramo `fase-3`; exceção ao portão (`D-86`).

**Abordagem (`D-88` a `D-96`).** Quatro módulos novos no `ARC_Core`, depois do `ART`, cada um desligável por `modules.*` (RNF-05); o `INF` atual fica intacto. Não há carteira nem recompensa paga nesta fase (`D-44`): o abate vira crédito por evento.

- **INF-01 no `WND`** (0,25 s, só estados ativos). Entrada: `modded class SCR_CharacterDamageManagerComponent` com só `HijackDamageHandling` e `OnLifeStateChanged`, passagem direta com bandeira estática, e restauração do vanilla no fim (`D-90`). Modelo híbrido: vida vanilla, sangramento e regeneração do mod, caído = `INCAPACITATED` segurado pelo mod, kit e kit médico como contadores (`D-91`). Regras do caído com predicado único `ARC_Util.IsDowned`/`IsActive` (`D-92`). Guarda "jogador `ALIVE`" no `VEH` e no `AER` (`D-98`).
- **INF-02 no `AMO`** (0,5 s): a pé, na escaramuça, só de corpos mortos, carregadores no chão e caixas; compatível pelo encaixe do carregador; caixa de arsenal uma vez a cada 30 s (`D-94`). A loja herdada não vende munição desde a `D-44`.
- **INF-04 no `MRK`** (0,2 s): marca o centro da mira (`ARC_AimPoint`), linha de visão a 5 Hz, no máximo 3 marcas, marcador que não reage a acerto, queda ou morte; conhecimento aos aliados por `AddOrUpdateGunshot` (plano A) e prioridade por ordem do diretor (plano B inteiro); anúncio em texto (`D-95`, `D-97`).
- **INF-05 no `BHV`** (1 s, depende do `ESC`): provoca e registra o que o vanilla já faz (supressão, flanqueio, fumaça, socorro, abandono de veículo); flanqueio por grupo secundário só no plano B, sem IA nova (`D-34`), e nunca no esquadrão do jogador; só a até 300 m do jogador (`D-96`). Falas na Fase 6 (`D-97`).
- **Crédito de abate (`D-89`):** o `OnControllableDestroyed` passa a produzir o `m_OnEntityDestroyed` (conserta a `D-69`, que nunca disparou) e o `ARC_KillCredit` dispara `m_OnKillCredited` uma vez por vítima. Plano B: `modded SCR_DamageManagerComponent.OnDamageStateChanged`.
- **Teclas (`D-93`):** contexto `ARC_InfContext`; `ARC_InfAct` segurar (padrão H) e `ARC_Mark` clique (padrão botão do meio do mouse), com substitutas conferidas na E0.

**Etapas.**

- **E0 — Provas técnicas automáticas:** sonda `ARC_InfProbe` (só com depuração) registra `[ARC][PRB] Sn PASS/FAIL` para S7 a S11, P7 (teclas) e P8 (fonte de destruição); preenche a tabela de decisão.
- **E1 — Base:** módulos vazios e desligáveis, configs, eventos, `ARC_KillCredit` e produtor da destruição, predicados do caído, `ARC_InfContext`, resumo no `tools/log.sh`.
- **E2 — Munição sem atrito:** INF-02 completa; a assistência `autoAmmo` passa a ter efeito.
- **E3 — Marcação de inimigos:** INF-04 completa.
- **E4 — Ferimentos I:** `modded` de dano, Ferido, Sangrando, curativo, kit, regeneração (assistência `regen`), kit médico, HUD e bordas, restauração do vanilla.
- **E5 — Ferimentos II:** caído, tiro na cabeça, tela de caído, desistir, reanimar, IA aliada socorre o jogador, regras completas do caído, crédito `DOWNED_LATER`, guarda do `VEH`/`AER` com testes de ouro.
- **E6 — IA legível:** `BHV` com supressão, flanqueio, fumaça, socorro IA→IA, abandono de veículo e presets `F3-bhv`.
- **E7 — Teste integrado:** sessões livres do usuário (30 min em Everon e em Arland), quadros de evidência, custo por módulo, presets `RNF05-sem-*` e testes de ouro da EM. Só depois da Fase 2 aprovada.

**Critério de saída (`D-87`):** critérios de aceite de INF-01, INF-02, INF-04 e INF-05 da especificação funcional, conferidos pelo agente no log (quadro "Critério → evidência no log" de cada etapa e `Summary` por minuto de cada módulo) em sessões livres do usuário, sem objeção dele. As falas contextuais da INF-05 ficam como desvio aceito até a Fase 6 (`D-97`).

**Ganchos que a Fase 3 deixa para as próximas (`D-99`):** eventos `m_OnKillCredited` (REQ-01 e PRG-01), `m_OnCharacterDowned`, `m_OnCharacterRevived` (REQ-01 "resgatar aliado caído", PRG-01 "resgates") e `m_OnTargetMarked` (ATM-02); `MRK.Mark(..., SUPPORT)` para o drone da SEQ-02; `WND.RefillKit` para a caixa da SEQ-02; `WND.GetDownedTime(isPlayer)` e `wounds.playerDamageScale` para a PRG-03.

## Fase 4 — Estrutura de batalha

**Abordagem prevista.**

- **FRT:** o módulo `FRT` assina o tick do diretor e altera `ARC_SectorGrid.SetOwner()`. A visualização usa marcadores do mapa vanilla (`SCR_MapMarkerManagerComponent`) ou uma camada de desenho própria no mapa (verificar a API).
- **REQ e SEQ (`D-41`):** a REQ **evolui a loja herdada** (módulo `SHP`, tecla F6; desde a `D-44` uma loja só de veículos, sem pontos), em vez de criar outra. A carteira `ARC_Wallet`, removida pela `D-44`, volta aqui. A REQ-01 paga escutando o `m_OnKillCredited` da Fase 3 (`D-89`), e o resgate de aliado caído pelo `m_OnCharacterRevived`. Na escaramuça: ganhos de setor e de missão da REQ-01 multiplicados por 10 (escala do `CLD_RIS`, escolha do usuário); categorias da REQ-02 (kits, apoios, esquadrão de reforço); restrições de compra (setor aliado, inimigo a mais de 100 m) só com o `ARC_Core` em RUNNING; lista de veículos vinda do `ARC_ContentCatalog` (RNF-06) no lugar do `ARC_LegacyCatalog`. Toda compra que cria IA passa pelo orçamento do diretor antes de cobrar e, sem vaga, é recusada sem débito (`D-34`). Fora da escaramuça, a loja continua como a herdada.
- **TRC-02 e TRC-06:** reaproveitam `ARC_PossessionService`. A tela de troca passa a usar o mapa real do jogo.

## Fase 5 — Aeronaves completas (AER-05 a AER-10)

**Abordagem prevista.** AER-10 (rearme e reparo rápidos) é código novo: o conserto e a munição do `SHP` herdado não foram portados (`D-44`). A abordagem é decidida na sabatina da Fase 5. Dano simplificado por `modded class` do gerenciador de dano do veículo (só para helicópteros, com opção de voltar ao vanilla). Alerta de míssil pela detecção de projéteis guiados próximos. **Q2:** verificar no início da fase se o conteúdo carregado tem mísseis antiaéreos portáteis (RHS tem; o vanilla, a verificar com `rdb_lookup.py`). Critério objetivo: se a descoberta por catálogo achar 0 lançadores portáteis, a AER-08 usa só as armas antiaéreas montadas e registra `Warn` no log; só nesse caso o usuário decide se acrescenta um mod de conteúdo.

## Fase 6 — Atmosfera e meta

**Abordagem prevista.** Música por `AudioSystem` com camadas, rádio com fila de prioridade, eventos do diretor, perfil persistente em `$profile:ArcadeSkirmish/profile.json`, modos de jogo como variações de regras do diretor, dificuldade aplicada na habilidade da IA (`SCR_AICombatComponent` ou configurações de grupo). A **ATM-02** (falas e rádio) escuta `m_OnTargetMarked` e `m_OnCharacterDowned` da Fase 3; a **PRG-03** (dificuldade) usa os ganchos de ferimento `WND.GetDownedTime(isPlayer)` e `wounds.playerDamageScale` (`D-99`). Polimento de interface: controle (gamepad) nas rodas, nos menus e nas páginas, se o usuário passar a usar controle (`D-14`; hoje ele não usa). A roda já seleciona por direção (`ARC_Wheel.IndexFromAngle`), então basta ligar o analógico.
