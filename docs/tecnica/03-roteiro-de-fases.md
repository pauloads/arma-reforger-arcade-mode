# 03 — Roteiro de fases

As fases seguem os marcos M1–M6 da especificação funcional (seção 7). Cada fase termina **jogável**: dá para iniciar uma escaramuça e jogar por 30 minutos com tudo o que já foi entregue. Estão detalhadas em nível de implementação todas as fases: 1 (com a 1.1 e a 1.2), 2, 2.1, 3, 4, 4.1, 5, 5.1, 6 e 6.1. O que da especificação fica fora do mod depois da Fase 6 está na seção "Depois da Fase 6", no fim deste documento (`D-161`).

| Fase | Marco | Requisitos | Resultado jogável | Detalhamento |
|---|---|---|---|---|
| **1** | M1 — Núcleo jogável | ESC-01 a ESC-05, TRC-01, TRC-03, TRC-04, TRC-05, INF-03, PRG-04 (parcial) | Escaramuça contínua em Everon e Arland, troca de corpo ao morrer, roda de comandos do esquadrão | **Aprovada pelo usuário (08/12/2026, `D-58`):** [`fase-1/`](fase-1/00-visao-geral.md) |
| **1.1** | Pedidos depois do teste da Fase 1 (`D-53`) | INF-03 (ampliado), INF-06, INF-07, LEG-T9 (mira fina na torre) | Formação, modo de combate, curar e comandos de veículo na roda; lista do esquadrão; zeragem automática; mira fina com Shift+Ctrl | Sabatina 4 feita ([`08`](08-sabatina-4-2026-12-08.md)); etapa detalhada em [`fase-1/E10-fase-1-1.md`](fase-1/E10-fase-1-1.md); **fechada em 11/12/2026** (S2 e testes da roda seguem no teste da Fase 1.2) |
| **1.2** | M1.2 — Apoio de morteiro (`D-59`) | ART-01 a ART-04 | Time de morteiro por lado; o jogador pede fogo pela roda e pelo mapa | Sabatina 5 feita ([`10`](10-sabatina-5-2026-12-11.md)); etapa detalhada em [`fase-1/E11-fase-1-2.md`](fase-1/E11-fase-1-2.md); **fechada em 11/12/2026** (S5 aprovada; S6 e os demais passos ficam pendentes, a pedido do usuário) |
| 2 | M2 — Voo assistido | AER-01 a AER-04 | Helicóptero pilotável por iniciante, travas, órbita com troca para a metralhadora da porta, pouso assistido | **Pronto (07/12/2026, sabatina 3):** [`fase-2/`](fase-2/00-visao-geral.md). Exceção ao portão (`D-50`). **Código E1–E6 em 11/12/2026** (`D-70`), aguardando a prova E0 e os testes de jogo ([`fase-2/roteiro-gameplay.md`](fase-2/roteiro-gameplay.md)) |
| 2.1 | M2.1 — Helicóptero de combate (`D-59`) | AER-07, AER-12 a AER-17 | Mira em terceira pessoa e atração nas armas da aeronave, voo até ponto, desvio de terreno, estabilização, voo manual estabilizado | Sabatina 5 feita; **detalhada em 14/12/2026:** [`fase-2-1/`](fase-2-1/00-visao-geral.md) (ramo `fase-2-1`). A E0 (sonda passiva) pode rodar já; E1 em diante só com a Fase 2 aprovada (`D-74`) |
| 3 | M3 — Infantaria arcade | INF-01, INF-02, INF-04, INF-05 | Ferimentos simplificados, recolha de munição, marcação de inimigos, IA legível | Sabatina 6 feita ([`12`](12-sabatina-6-2026-12-14.md)); **detalhada em 14/12/2026:** [`fase-3/`](fase-3/00-visao-geral.md) (ramo `fase-3`). Exceção ao portão (`D-86`): a E0 (provas) roda antes de qualquer funcionalidade; teste integrado e merge depois da Fase 2 aprovada |
| 4 | M4 — Estrutura de batalha | FRT-01 a FRT-05, TRC-02, TRC-06, REQ-01, REQ-02 (sem apoios) | Linha de frente com captura, pontos, loja de requisição, troca voluntária, vitória e contraofensiva | Sabatina 7 feita ([`14`](14-sabatina-7-2026-12-14.md)); **detalhada em 14/12/2026:** [`fase-4/`](fase-4/00-visao-geral.md) (ramo `fase-4`). Terceira exceção ao portão (`D-102`) |
| 4.1 | M4 — Estrutura de batalha (segunda parte, `D-102`) | SEQ-01 a SEQ-03, REQ-02 (categoria "Apoios") | Sequência de abates e os quatro apoios (drone, barragem, suprimentos, helicóptero armado), também na loja | SEQ-01..03 e apoios na loja; **detalhada em 14/12/2026:** [`fase-4-1/`](fase-4-1/00-visao-geral.md) (ramo `fase-4-1`). Helicóptero de apoio só com o portão do `PHYSICS` |
| 5 | M5 — Aeronaves completas | AER-05, AER-06, AER-08, AER-10 (a AER-07 foi para a Fase 2.1, `D-59`; a AER-09 para a 5.1, `D-121`) | Dano simplificado, descida controlada, ameaça antiaérea e despistadores, rearme | Sabatina 8 feita ([`16`](16-sabatina-8-2026-12-14.md)); **detalhada em 14/12/2026:** [`fase-5/`](fase-5/00-visao-geral.md) (ramo `fase-5`). Quarta exceção ao portão (`D-121`): E0 já, E1+ com a `fase-2-1/E1` no código |
| 5.1 | M5 — Aeronaves completas (segunda parte, `D-121`) | AER-09 | Missões de apoio aéreo pedidas por esquadrões aliados | **Detalhada em 14/12/2026:** [`fase-5-1/`](fase-5-1/00-visao-geral.md) (ramo `fase-5-1`); E1+ com `fase-5/E1`, `fase-3/E1` e `fase-4/E5` no código |
| 6 | M6 — Atmosfera e meta | ATM-01, ATM-02, PRG-01, PRG-03, PRG-02 (livre e conquista) (ATM-03, os outros modos e a AER-11 foram para a 6.1, `D-139`) | Música dinâmica, rádio com falas e legendas, perfil com XP e medalhas, dificuldade, modo conquista | Sabatina 9 feita ([`18`](18-sabatina-9-2026-12-14.md)); **detalhada em 14/12/2026:** [`fase-6/`](fase-6/00-visao-geral.md) (ramo `fase-6`). Quinta exceção ao portão (`D-139`): E0 já, E1+ com `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código |
| 6.1 | M6 — Atmosfera e meta (segunda parte, `D-139`) | ATM-03, PRG-02 (sobrevivência e caça ao oficial), AER-11 | Eventos aleatórios, sobrevivência em ondas, caça ao oficial, inserção por helicóptero | **Detalhada em 14/12/2026:** [`fase-6-1/`](fase-6-1/00-visao-geral.md) (ramo `fase-6-1`); E1+ com `fase-6/E4` e `fase-6/E6` no código; inserção com `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1` no código |

Regra para todas as fases: **o detalhamento de uma fase só começa quando a anterior passou no teste integrado.** Exceções registradas: (1) a Fase 2 foi detalhada com o teste integrado da Fase 1 incompleto, a pedido do usuário (`D-50`); a implementação dela segue as condições da `D-50`. (2) A Fase 3 foi detalhada antes da Fase 2 aprovada, a pedido do usuário, para o implementador assíncrono (`D-86`): implementação no ramo `fase-3` (criado do `fase-2-1`; um ramo por fase, cada um a partir do anterior), E0 antes de qualquer funcionalidade, teste integrado e merge só depois da Fase 2 aprovada, e cada módulo novo desligável por `modules.*` para não atrapalhar o teste do voo. A Fase 2.1 também foi detalhada antes da hora, com a E1 em diante presa à Fase 2 aprovada (`D-74`). (3) As Fases 4 e 4.1 foram detalhadas antes das Fases 2 e 3 aprovadas, a pedido do usuário (`D-102`, terceira exceção): ramos `fase-4` (do `fase-3`) e `fase-4-1` (do `fase-4`); as E0 das duas rodam já; a E1 em diante só com a `fase-3/E1` no código (portão de início, `D-103`); a `fase-4/E2b` e a `fase-4-1/E5` só depois de a `fase-2/E0` aprovar `flight.autopilotActuator = "PHYSICS"` (portão do `PHYSICS`); teste integrado e merge da Fase 4 só com as Fases 2 e 3 aprovadas, e os da 4.1 só com a Fase 4 aprovada. (4) As Fases 5 e 5.1 foram detalhadas antes das Fases 2, 2.1, 3, 4 e 4.1 aprovadas (`D-121`, quarta exceção): ramos `fase-5` (do `fase-4-1`) e `fase-5-1` (do `fase-5`); as E0 das duas rodam já; a Fase 5 E1–E6 só com a `fase-2-1/E1` no código e compilando (o que implica a Fase 2 aprovada), e a `fase-5/E3` também com a S20 aprovando um método; a Fase 5.1 E1–E2 só com `fase-5/E1`, `fase-3/E1` e `fase-4/E5` no código; o teste integrado da 5 só com a Fase 2.1 aprovada, o da 5.1 só com as Fases 5 e 4.1 aprovadas; o merge no `master` segue a cadeia de ramos. (5) As Fases 6 e 6.1 foram detalhadas antes das Fases 2 a 5.1 aprovadas (`D-139`, quinta exceção): ramos `fase-6` (do `fase-5-1`) e `fase-6-1` (do `fase-6`); as E0 das duas rodam já (a da 6.1 depois da `fase-6/E0`, que ela estende); portão duro de compilação (`D-140`): `fase-6/E1`–`E6` só com `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código; `fase-6/E7` só com `fase-5/E1` e `fase-5-1/E1`; `fase-6-1/E1`–`E5` só com `fase-6/E4` e `fase-6/E6`; `fase-6-1/E6` (inserção) só com `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1`, e com um piloto possível (S31 ou o portão do `PHYSICS`); o teste integrado da 6 só com as Fases 3, 4 e 4.1 aprovadas, o da 6.1 só com a Fase 6 aprovada (a parte da AER-11 só com as Fases 4.1 e 5 aprovadas); o merge no `master` segue a cadeia de ramos. O que se aprender na plataforma (APIs divergentes, limitações) entra no apêndice A e em `02-decisoes-riscos-questoes.md` antes do próximo detalhamento.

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

## Fase 4 — Estrutura de batalha (FRT-01 a FRT-05, TRC-02, TRC-06, REQ-01, REQ-02 sem apoios)

**Detalhada em 14/12/2026** em [`fase-4/`](fase-4/00-visao-geral.md) (sabatina 7, [`14-sabatina-7-2026-12-14.md`](14-sabatina-7-2026-12-14.md); decisões `D-102` a `D-120`, riscos `R-65` a `R-84`, questões `QT-41` a `QT-48`, todas com padrão em uso). Ramo `fase-4`, criado do `fase-3`; terceira exceção ao portão (`D-102`).

**Abordagem (`D-104` a `D-116`).** Dois módulos novos no `ARC_Core`, depois do `BHV`: `FRT` (1 s, depende do `ESC`) e `REQ` (0,5 s), cada um desligável; nenhum `modded` novo (`D-104`).

- **FRT:** só o `FRT` chama `ARC_SectorGrid.SetOwner` (`D-108`). Setores com nome de localidade, captura por presença sem traçado, cerco e última trincheira (`D-109`). No mapa, os setores são desenhados por um `CanvasWidget` próprio (`ARC_FrontMap`, camada 9390), não pelo `SCR_MapMarkerManagerComponent`, que não pinta áreas (`D-110`). Vitória quando um lado fica sem setores, com tela de resultado sem abates, recomeço e contraofensiva (`D-111`).
- **REQ:** a carteira volta dentro do `REQ`, com a escala da `D-41` literal (`D-105`, `D-106`). A REQ-01 paga escutando o `m_OnKillCredited` e o `m_OnCharacterRevived` da Fase 3; nenhum aviso por abate (`D-111`). A loja continua uma só: o `SHP` pede cabeçalho, itens e compra a um fornecedor (`ARC_ShopProvider`) que o `REQ` registra; fora da escaramuça, ou com o `REQ` desligado, a loja herdada fica como está (`D-107`). Kits trocam só armas, carregadores e itens de função (TRC-06, `D-116`). O esquadrão comprado passa pelo teto com o modo `PURCHASE` de `AllowedSquadSize`, e a reserva externa passa a ser por dono (`D-112`).
- **TRC-02:** ação `ARC_VoluntarySwap` (F1, ou a tecla da P13) e entrada "Trocar de corpo" na roda T; a tela de troca é a mesma `ARC_SwapPage` (`D-115`). No ar, a troca é recusada até a passagem do helicóptero pela sessão destacada do `AER` (`D-114`, `fase-4/E2b`).

**Etapas.** E0 provas (S12–S15, P13, P14) → E1 base → E2 troca voluntária → E3 captura e efeitos → E4 mapa, avisos e vitória → E5 pontos → E6 loja de requisição → E7 teste integrado. A E2b (passagem do helicóptero) fica fora da fila: espera o portão do `PHYSICS`.

**Critério de saída:** `fase-4/00-visao-geral.md` §8.

## Fase 4.1 — Sequência de abates e apoios (SEQ-01 a SEQ-03, `D-102`)

**Detalhada em 14/12/2026** em [`fase-4-1/`](fase-4-1/00-visao-geral.md), junto com a Fase 4 (decisões `D-117` a `D-119` e as comuns; questões `QT-49` a `QT-52`). Ramo `fase-4-1`, criado do `fase-4`.

**Escopo.** SEQ-01 (liberação por sequência), SEQ-02 (drone, barragem, suprimentos e helicóptero armado), SEQ-03 (pedido pela roda, pela mira ou pelo mapa) e a categoria "Apoios" da REQ-02. Módulo `SEQ` (0,25 s, depois do `REQ`); crédito `SUPPORT` no `ARC_KillCredit` (`D-118`). Nenhum soldado de IA pilota a aeronave do jogador; o helicóptero de apoio tem tripulação pelo orçamento (`D-113`).

**Portões.** E0 já (pode rodar no ramo `fase-4`); E1 em diante com a `fase-4/E6` no código; alvo pelo mapa (E4) só com a S6 aprovada; helicóptero (E5) só com a S18 e o portão do `PHYSICS`; teste integrado (E6) e merge só com a Fase 4 aprovada.

**Etapas.** E0 provas (S16 barragem, S17 caixa e fumaça, S18 IA vanilla voa helicóptero) → E1 base e sequência → E2 drone e suprimentos → E3 barragem → E4 alvo pelo mapa → E5 helicóptero de IA → E6 teste integrado.

**Critério de saída:** `fase-4-1/00-visao-geral.md` §8.

**Ganchos que as Fases 4 e 4.1 deixam para as próximas (`D-120`):** os seis eventos da `D-108` (`m_OnSectorOwnerChanged`, `m_OnSkirmishDecided`, `m_OnPointsChanged`, `m_OnStreakChanged`, `m_OnSupportUnlocked`, `m_OnSupportCalled`); o valor `ARC_EPointsReason.MISSION`, sem chave; `req.earnMultiplier`; a categoria do painel F6 que a AER-11 vai usar; a sessão destacada do `AER` (`D-114`).

## Fase 5 — Aeronaves completas (AER-05, AER-06, AER-08, AER-10)

**Detalhada em 14/12/2026** em [`fase-5/`](fase-5/00-visao-geral.md) (sabatina 8, [`16-sabatina-8-2026-12-14.md`](16-sabatina-8-2026-12-14.md); decisões `D-121` a `D-138`, riscos `R-85` a `R-107`, questões `QT-53` a `QT-62`, todas com padrão em uso). Ramo `fase-5`, criado do `fase-4-1`; quarta exceção ao portão (`D-121`).

**Abordagem (`D-122` a `D-136`).** O lado da aeronave fica no `AER` global, em classes sem tick próprio chamadas pelo `DoTick` (registro de aeronaves por `EntityID`); o lado inimigo da AER-08 é o módulo novo `AAA` no `ARC_Core` (0,2 s, depois do `SEQ`, depende do `ESC`) (`D-123`).

- **Dano simplificado (AER-05):** por interceptação no `HijackDamageHandling` do `modded SCR_VehicleDamageManagerComponent` que já existe, repasse puro atrás de bandeira estática, só para aeronave registrada (`D-125`, `D-126`). Barra única por aeronave; fonte única de vida `ARC_AircraftDamage.GetHealth01` (`D-128`).
- **Potência:** pelo `ARC_RotorScale`, o único escritor da escala do rotor (`D-127`).
- **Descida controlada (AER-06):** pela potência fingida (`flight.autorot.method = "FAKE_POWER"`), com a cadeia de métodos da S20 (`ENGINE_OFF_STICK`, `ENGINE_OFF_PHYSICS`, `NONE`) (`D-129`).
- **Alerta de míssil (AER-08):** pelo disparo dos antiaéreos conhecidos do `AAA`; a detecção de projéteis guiados próximos fica como plano B. Despistadores no contexto novo `ARC_AircraftContext` (`D-130`, `D-131`).
- **Q2:** respondida pela facção inimiga da partida, não pelo jogo inteiro (S21 e `[ARC][AAA] Content`); com 0 lançadores portáteis, `Warn` e só as armas montadas que o jogo já põe (`D-130`).
- **Rearme e reparo (AER-10):** automático, só aeronave, só na escaramuça; F9 continua reservada (`D-132`).

**Etapas.** E0 provas (S19–S24, P15, P16) → E1 base → E2 dano simplificado → E3 descida controlada → E4 rearme e reparo → E5 ameaça antiaérea → E6 alerta e despistadores → E7 teste integrado.

**Critério de saída:** `fase-5/00-visao-geral.md` §8.

## Fase 5.1 — Missões de apoio aéreo (AER-09, `D-121`)

**Detalhada em 14/12/2026** em [`fase-5-1/`](fase-5-1/00-visao-geral.md), junto com a Fase 5 (decisão `D-137` e as comuns; questões `QT-60` a `QT-62`). Ramo `fase-5-1`, criado do `fase-5`.

**Escopo.** AER-09: um esquadrão aliado do diretor em combate pede apoio aéreo; o jogador, em aeronave armada, atende ou ignora (recusa pela roda T). Módulo `MSN` (1 s, depois do `AAA`, depende do `ESC`). O pagamento é do `REQ`, que assina o `m_OnAirMissionChanged` e paga o motivo `ARC_EPointsReason.MISSION` em `DONE` (`D-120`, `D-137`).

**Portões.** E0 já (sem prova nova: lê a S11 e a S17b); E1 em diante com `fase-5/E1`, `fase-3/E1` e `fase-4/E5` no código; teste integrado (E3) e merge só com as Fases 5 e 4.1 aprovadas.

**Etapas.** E0 conferência de fumaça → E1 pedidos e marcação → E2 fumaça, cumprimento e recompensa → E3 teste integrado.

**Critério de saída:** `fase-5-1/00-visao-geral.md` §8.

**Ganchos que as Fases 5 e 5.1 deixam para a Fase 6 (`D-133`):** eventos `m_OnAircraftBandChanged`, `m_OnAutorotationEnded`, `m_OnMissileWarning` e `m_OnAirMissionChanged` e a leitura `ARC_FlightModule.GetFlightSeconds()` (PRG-01: medalhas e estatísticas; ATM-02: rádio).

## Fase 6 — Atmosfera e meta (ATM-01, ATM-02, PRG-01, PRG-03, PRG-02 livre e conquista)

**Detalhada em 14/12/2026** em [`fase-6/`](fase-6/00-visao-geral.md) (sabatina 9, [`18-sabatina-9-2026-12-14.md`](18-sabatina-9-2026-12-14.md); decisões `D-139` a `D-162`, riscos `R-108` a `R-132`, questões `QT-63` a `QT-74`, todas com padrão em uso). Ramo `fase-6`, criado do `fase-5-1`; quinta exceção ao portão (`D-139`).

**Abordagem (`D-141` a `D-153`, `D-157` a `D-160`).** Três serviços, para o que tem de valer sempre: `ARC_MatchRules` (core: modo e dificuldade, montado no `StartSkirmish`, vale com o `PRG` desligado), `ARC_Radio` e `ARC_ProfileStore` (runtime). Dois módulos: `ATM` (0,1 s, depois do `MSN`, sem dependência dura) e `PRG`, que vira `ARC_ProgressModule` (2 s, no mesmo lugar). Nenhum `modded` novo (`D-142`) e nenhuma tecla nova (`D-157`).

- **Música (ATM-01):** três **níveis** (exploração, tensão, combate), uma faixa cada, só do jogo base ou fornecida pelo usuário (`D-145`); nota de intensidade a 1 Hz, nada de abate; caminho da S25, com plano B (troca no fim da faixa) e plano C (sem música) (`D-151`).
- **Rádio (ATM-02):** todo texto de rádio passa pelo `ARC_Radio` (repasse ao `Notify` desde a E1); com o `ATM`, fila de prioridade `THREAT > COMMAND > SECTOR > AMBIENT` e voz vanilla onde a S26 aprovar, senão bipe; legenda = linha do `Notify` com quem fala (`D-143`, `D-150`). Fecha os desvios da FRT-04 e da SEQ-02, que até lá saem em texto (`D-120`).
- **Perfil (PRG-01):** XP, estatísticas e medalhas num buffer da partida, mostrados só na tela de resultado e na página de perfil (§1.4, `D-144`); arquivo `profile.json` com gravação segura e bloco `pending` (`D-148`); 30 níveis, desbloqueios da escaramuça seguinte, nenhuma estatística por arma (`D-149`).
- **Dificuldade (PRG-03):** presets multiplicadores pelo `ARC_MatchRules`; "Normal" = o jogo de hoje; precisão e reação só pelo `ARC_SquadFactory.ApplyDifficulty`, só na IA inimiga; dano e tempo de caído só do jogador, pelos ganchos da Fase 3; PR no `Earn` (`D-146`, `D-147`).
- **Modos (PRG-02):** livre (igual à Fase 4) e conquista; modo não implementado não aparece na F10 (`D-152`).
- **Orçamento `CREW`** para tripulações de dono, sem o piso `squadSizeMin`, se a `fase-4-1/E1` não o trouxe (`D-153`).
- **Controle (gamepad):** fora do mod (`D-159`).

**Etapas.** E0 provas (S25–S28, S33, P17) → E1 base → E2 dificuldade → E3 perfil e progressão → E4 rádio e legendas → E5 música dinâmica → E6 modo conquista → E7 ligações com a Fase 5 → E8 teste integrado.

**Portões.** E0 já; E1–E6 com `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código; E7 com `fase-5/E1` e `fase-5-1/E1` (senão fica pendente); teste integrado (E8) só com as Fases 3, 4 e 4.1 aprovadas; merge depois do da Fase 5.1.

**Critério de saída:** `fase-6/00-visao-geral.md` §8.

## Fase 6.1 — Eventos, modos com eventos e inserção (ATM-03, PRG-02 sobrevivência e caça ao oficial, AER-11, `D-139`)

**Detalhada em 14/12/2026** em [`fase-6-1/`](fase-6-1/00-visao-geral.md), junto com a Fase 6 (decisões `D-152` a `D-158` e as comuns; questões `QT-71` a `QT-73`). Ramo `fase-6-1`, criado do `fase-6`.

**Escopo.** ATM-03: cinco eventos aleatórios (comboio, bombardeio, helicóptero aliado abatido, atirador de elite, contra-ataque), módulo `EVT` (1 s, depois do `ATM`, depende do `ESC`), um evento novo `m_OnRandomEventChanged` e o motivo de pontos `EVENT` (`D-143`, `D-154`). PRG-02: sobrevivência em ondas e caça ao oficial, como campos do `ARC_MatchRules` (`D-152`). AER-11: inserção por helicóptero, módulo `INS` (0,5 s, depende do `ESC`), sobre o `ARC_SupportHeli` (`D-155`, `D-156`). Inimigos de tamanho normal pela porta `SpawnOwnedSquad`; atirador, tripulação abatida e tripulação da inserção pelo `CREW` (`D-153`). Nenhum soldado de IA pilota a aeronave do jogador (`D-113`); o jogador vai como passageiro da aeronave de apoio (`D-114` revista pela `D-155`).

**Portões.** E0 já, depois da `fase-6/E0`; E1–E5 com `fase-6/E4` e `fase-6/E6` no código; E6 (inserção) com `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1` no código e um piloto possível (S31 ou o portão do `PHYSICS` com a `fase-2-1/E6`); teste integrado (E7) só com a Fase 6 aprovada (a AER-11 só com as Fases 4.1 e 5 aprovadas); merge depois do da Fase 6.

**Etapas.** E0 provas (S29–S32) → E1 base dos eventos → E2 contra-ataque e bombardeio → E3 comboio e atirador → E4 helicóptero abatido → E5 sobrevivência e caça ao oficial → E6 inserção por helicóptero → E7 teste integrado.

**Critério de saída:** `fase-6-1/00-visao-geral.md` §8.

## Depois da Fase 6 (`D-161`)

A Fase 6.1 fecha o roteiro. O que da especificação fica fora do mod, e por quê (relatório da sabatina 9, seção 8):

| Item | Origem | Por quê | Reabre como |
|---|---|---|---|
| Controle (gamepad) em rodas, menus, páginas e voo | Especificação §5; `D-14` | O usuário não usa controle (`QT-74`) | Pedido do usuário → refinação nova |
| Volume da música no menu de áudio do jogo | ATM-01 | Exigiria `modded` do menu de opções; vira linha do F11 (se houver ganho) ou o volume de música do jogo | — |
| Falas novas gravadas ou sintetizadas | ATM-02 (P2) | Direitos; o agente não gera voz (`D-145`) | Arquivos fornecidos pelo usuário |
| Estatística de abates por arma | PRG-01 | Seria a lista de abates que a §1.4 proíbe e exigiria mudar o `m_OnKillCredited` (`D-149`) | Pedido do usuário |
| "Capturar" e "interrogar" na caça ao oficial | PRG-02 | Sem mecânica vanilla; nada visível muda no inimigo caído (`D-92`) | — |
| Descida por corda | AER-11 | Só se a S30 achar animação; senão pouso rápido | Refinação nova com a S30 aprovada |
| Camuflagem como desbloqueio | PRG-01 | Só se a S33 aprovar | — |
| Fade ≥ 4 s, música e voz vanilla | ATM-01, ATM-02 | Só onde a S25 e a S26 permitirem; senão desvio | — |
| Inserção com piloto de IA | AER-11 | Depende da S18, da S31 e, no plano `AER`, do portão do `PHYSICS` | — |
| "Aleatório" sorteando modo e dificuldade | ESC-01 | Padrão do usuário (`QT-64`) | Resposta "sim" |
| Evento de clima | Pauta (D1) | Não está na ATM-03 | — |
| Salvamento no meio da escaramuça | `Q5` | Fora desta versão | Pedido do usuário |
| Simulação simplificada a mais de 1,5 km | RNF-02 ("podem") | Nunca foi necessária; o teto cobre a RNF-01 | Medida de desempenho que a peça |
| Voo assistido para a IA aliada | `Q1` (`D-16`) | Decidido "não" | — |
| Multiplayer, marcador de acerto, confirmação de abate, assistência de mira fora das exceções, mudanças em veículos terrestres | §1.4 | Fora por decisão da direção criativa | — |
