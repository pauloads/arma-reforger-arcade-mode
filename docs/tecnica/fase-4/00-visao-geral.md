# Fase 4 — Estrutura de batalha (marco M4, primeira parte)

> **Requisitos:** FRT-01 a FRT-05 (linha de frente dinâmica), TRC-02 (troca voluntária), TRC-06 (equipamento), REQ-01 (ganho de pontos) e REQ-02 (loja de requisição) **sem a categoria "Apoios"**. SEQ-01 a SEQ-03, os apoios e a categoria "Apoios" ficam na Fase 4.1 ([`../fase-4-1/00-visao-geral.md`](../fase-4-1/00-visao-geral.md)).
> **Resultado jogável:** a área vira um mosaico de setores com nome. O jogador vê no mapa o azul, o vermelho e o amarelo andarem conforme os esquadrões tomam setores, recebe "Setor Morton capturado" quando está perto, ganha pontos por abate (em silêncio) e por setor (com aviso), abre o F6 e compra um kit de metralhador, um jipe ou um esquadrão que o segue. Aperta F1 e troca de corpo com um aliado a 400 m sem morrer. Quando um lado perde o último setor, a escaramuça mostra o resultado e oferece recomeçar ou uma contraofensiva.
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 7 ([`../14-sabatina-7-2026-12-14.md`](../14-sabatina-7-2026-12-14.md)) e dos pareceres dos juízes ([`../14a-sabatina-7-parecer-juiz-a.md`](../14a-sabatina-7-parecer-juiz-a.md), [`../14b-sabatina-7-parecer-juiz-b.md`](../14b-sabatina-7-parecer-juiz-b.md)). Decisões `D-102` a `D-120`, riscos `R-65` a `R-84` e questões `QT-41` a `QT-52`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório** (seção 3 para as divergências, seção 5 para as chaves).
> **Pré-requisito (`D-102`, terceira exceção ao portão; `D-103`):**
> - O trabalho fica no ramo `fase-4`, criado do `fase-3`.
> - A **E0 roda já**, antes de qualquer código de funcionalidade.
> - A **E1 em diante só começa com a `fase-3/E1` no código**: `m_OnKillCredited`, `m_OnCharacterRevived`, `ARC_Util.IsActive`, `ARC_ModuleStats` e a seção "Resumo por módulo" do `tools/log.sh`.
> - A **E2b só começa depois de a `fase-2/E0` aprovar `flight.autopilotActuator = "PHYSICS"`**.
> - O **teste integrado (E7) e o merge no `master` só correm com as Fases 2 e 3 aprovadas**.

---

## 0. Como esta fase é implementada (processo assíncrono, `D-87`)

Um **agente implementador roda sozinho no PC do usuário**, sem conversar com quem escreveu estes documentos. O usuário liga o computador, pede que ele implemente e compile o que está refinado e joga **sem roteiro**, sugerindo ajustes. Por isso, cada etapa desta pasta segue seis regras:

1. **Nenhuma decisão de arquitetura na implementação.** Cada etapa diz os arquivos, as classes, os métodos, as chaves do `config.json`, a ordem das chamadas e o que cada log escreve. Onde a engine pode surpreender, há um plano B escrito. Se nem o plano B servir, o implementador para a etapa, registra o que viu e passa à próxima que não dependa dela.
2. **Gosto do jogador vai ao usuário, com padrão.** Cada etapa abre com a tabela **"Padrões de gosto em uso"** (chave, padrão, `QT-xx`). O implementador trabalha com o padrão. A resposta do usuário só troca um valor do `config.json` ou a tecla do `.conf`.
3. **Provas no começo.** A E0 confirma no PC do usuário cada API que os juízes viram só na documentação online. As provas rodam **sozinhas**, pelo `tools/fumaca.sh`, sem o usuário, salvo a P14, que mede o desenho do mapa na primeira sessão livre.
4. **Aceite pelo log.** Cada etapa fecha com o quadro **"Critério → evidência no log"**. Depois de cada sessão do usuário, o implementador roda `bash tools/log.sh` e marca cada critério como OK ou FALHOU no "Registro de implementação".
5. **Nota de entrega no lugar do pedido de teste.** O bloco do `00-processo-e-regras.md` §8 vira uma **nota de entrega**: o que mudou, o que experimentar à vontade (sem passos), os padrões em uso e onde trocá-los, e o que o agente vai ler no log.
6. **Definição de pronto revista (`D-87`).** Uma etapa está pronta quando:
   - (a) compila (`tools/compilar.ps1` → `RESULTADO: OK`) sem aviso novo em arquivo `ARC_`;
   - (b) o agente conferiu o quadro de evidências numa sessão livre do usuário de **pelo menos 10 min**;
   - (c) o usuário não apontou defeito;
   - (d) `modules.<id> = false` não gera erro (RNF-05);
   - (e) o "Registro de implementação" está preenchido.

### 0.1 A sessão de trabalho do implementador

1. **Atualizar o ramo.** No começo de cada sessão: `git checkout fase-4` e `git merge fase-3`. O merge corre só nesse sentido: nada da Fase 4 volta ao `fase-3`.
2. **Ler**, nesta ordem:
   - `docs/tecnica/README.md`;
   - `00-processo-e-regras.md`;
   - `01-arquitetura.md`;
   - este arquivo;
   - a etapa da vez;
   - `apendice-a-api-verificada.md`.

   O `GUIA-IMPLEMENTADOR.md` resume a sessão de ponta a ponta.
3. **Conferir o portão da etapa (§3).** Para a E1 em diante, confira que `ARC_KillCredit`, `m_OnKillCredited` e `ARC_Util.IsActive` existem: `grep -rn "m_OnKillCredited" ArcadeSkirmish/scripts`. Se não existirem, faça só a E0 e pare.
4. **Conferir as APIs marcadas.** Antes de escrever uma chamada marcada "[doc online, versão a confirmar]", rode `python tools/vanilla.py find <Nome>` ou `python tools/vanilla.py class <Classe> <filtro>`. Se a assinatura for diferente, use a do índice e anote a divergência no registro da etapa; ela vai para o apêndice A §11.
5. **Compilar.** Escreva o código e compile (`& tools\compilar.ps1`) até `RESULTADO: OK`. Se mexeu no `.conf` de entrada, rode também `powershell -File tools/empacotar.ps1`.
6. **Provas automáticas.** Se a etapa pede uma, rode `bash tools/fumaca.sh <preset> <segundos>`. O script se recusa a rodar com o jogo do usuário aberto.
7. **Entregar e conferir.** Escreva a nota de entrega. O usuário joga. Leia `bash tools/log.sh`, preencha o quadro de evidências e o registro.
8. **Commit.** Ponha os IDs das tarefas na mensagem (`FRT-02-T2: ...`). Não empurre nada para o `master`.

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| Linha `Summary` por minuto em `FRT` e `REQ`, com `costMs` | E1 (`CORE-T26`) | Contar o que aconteceu e quanto custou sem roteiro |
| `FRT` e `REQ` na seção "== Resumo por módulo" do `tools/log.sh` | E1 | Mostrar o último `Summary` de cada um |
| Presets `tools/testes/RNF05-sem-frt`, `RNF05-sem-req` | E1 | RNF-05 |
| Preset `tools/testes/F4-E0` (`debugging.battleProbe = "all"`) | E0 | Provas automáticas |
| Preset `tools/testes/F4-captura` (`debugging.frtProbe = "capture"`) | E3 | Capturar sozinho o setor onde o jogador está, para ver aviso, mapa e pontos sem esperar o diretor |
| Preset `tools/testes/F4-vitoria` (`debugging.frtProbe = "victory"`) | E4 | Levar a escaramuça ao `DECIDED` em 60 s (`R-68`) |
| Preset `tools/testes/F4-carteira` (`req.startPoints = 20000`) | E6 | Comprar de tudo numa sessão curta |

## 1. O que o jogador vê na Fase 4 (fluxo completo)

1. Começa a escaramuça. No mapa (M), a área aparece pintada:
   - azul translúcido para os setores aliados;
   - vermelho para os inimigos;
   - amarelo para a faixa disputada que a linha atravessa.

   Os setores têm nomes de localidade ("Morton", "Lamentin") ou, sem localidade, a coordenada ("C4").
2. Os esquadrões avançam. Um setor onde um lado tem o dobro de soldados por 45 s muda de cor; enquanto isso, ele pisca. Se o jogador está a até 1 km, ou estava dentro durante a captura, vê no canto inferior direito "Setor Morton capturado" ou "Setor perdido: Morton", e o texto "Rádio: ..." da frase de rádio (texto até a Fase 6).
3. O jogador mata inimigos: nada aparece na tela (§1.4). O saldo só se vê no F6. Toma um setor junto com os aliados: "+500 PR · Setor Morton".
4. Abre o F6. O painel herdado mostra no topo "Pontos: 1.600", e as categorias:
   - **Kits**: fuzileiro, médico, metralhador, sapador, antitanque, atirador;
   - **Veículos**: leve, transporte, blindado, helicóptero de transporte e helicóptero armado, os que a facção tem;
   - **Esquadrão de reforço**.

   As teclas são as de sempre (PgUp/PgDn, Home/End, F7 compra). Compra o kit de metralhador: a arma e os carregadores do soldado mudam na hora; roupa, colete e mochila ficam. Compra um jipe: ele aparece a até 50 m. Compra um esquadrão: ele surge fora da vista, a 80–200 m, e vem segui-lo.
5. A compra é recusada, com o motivo no painel, em três casos: fora de setor aliado; com inimigo a menos de 100 m; sem pontos.
6. Aperta **F1** (ou "Trocar de corpo" na roda T): abre a mesma tela de troca, com o plano dos setores atualizado e a recarga. Escolhe um soldado a 400 m e assume em até 2 s. O corpo antigo volta a ser IA e segue no esquadrão. Por 30 s, F1 mostra "Troca disponível em 24 s". Com inimigo a menos de 50 m: "Inimigo perto demais para trocar". Backspace fecha a tela.
7. Pilotando um helicóptero no ar, F1 diz "Pouse antes de trocar". Depois do portão do `PHYSICS` (E2b), a troca vale: o corpo antigo vai ao banco de passageiro, a aeronave segue a órbita por 2 min e pousa sozinha.
8. Um lado perde o último setor: em 3 s, abre a tela de resultado com o vencedor, o tempo, os setores que o jogador ajudou a tomar e os pontos ganhos, sem contagem de abates. Há duas opções:
   - **Recomeçar**: nova escaramuça com a mesma configuração;
   - **Contraofensiva**: o perdedor recebe 30% dos setores do lado dele, longe do jogador, e a luta continua.

**Fora da Fase 4** (não implementar):

- sequência de abates, apoios (drone, barragem, suprimentos, helicóptero de IA) e a categoria "Apoios" da loja (Fase 4.1, `D-102`);
- aviso de pontos por abate, em qualquer forma (§1.4, `D-111`);
- frase de rádio com voz (ATM-02, Fase 6): só o texto pelo `ARC_Notify` (`D-120`);
- missão de apoio aéreo (AER-09, Fase 5): só o valor `ARC_EPointsReason.MISSION`;
- dificuldade (PRG-03): só `req.earnMultiplier`;
- os 42 veículos fixos dentro da escaramuça (`req.legacyExtras = false`, `QT-46`);
- qualquer soldado de IA no piloto da aeronave do jogador (`D-113`).

## 2. Princípios técnicos da fase

1. **Dois módulos novos no `ARC_Core`, registrados depois do `BHV` (`D-104`):**
   - `FRT` (`ARC_FrontModule`, FRT-01..05, tick 1 s, depende do `ESC`);
   - `REQ` (`ARC_RequisitionModule`, REQ-01 e REQ-02, tick 0,5 s).

   A TRC-02 fica no `TRC` atual (`ARC_BodySwapModule`). A TRC-06 é um ajudante sem estado do `REQ` (`ARC_KitApplier`). Cada módulo desliga com `modules.<id> = false`, sem erro, e o comportamento volta ao de antes (tabela na E1).
2. **Nenhum `modded` novo (`D-104`).** Os pontos de entrada são os da `01-arquitetura.md` §4.1. Se uma prova pedir um `modded`, a etapa para e volta ao refinamento.
3. **Eventos com um escritor só (`D-108`):**
   - `m_OnSectorOwnerChanged` e `m_OnSkirmishDecided`, só pelo `FRT`. **Só o `FRT` chama `ARC_SectorGrid.SetOwner`.**
   - `m_OnPointsChanged`, só pela `ARC_Wallet`.
   - Nenhum evento da Fase 3 é copiado (`D-103`).
4. **Teto de IA (`D-34`, `D-112`) sem exceção:**
   - `AllowedSquadSize(faction, wanted, ARC_EBudgetMode)` é a única porta. O esquadrão comprado usa `PURCHASE`; o reforço do TRC-05, `PLAYER_REINFORCEMENT`.
   - A reserva externa passa a ser por dono (`SetExternalReserve("ART", n)`).
   - O corpo antigo da troca nunca fica fora de um `ARC_Squad`.
   - Nenhum personagem é criado para montar um kit.
5. **§1.4 da especificação, sem exceção (`D-111`):**
   - nenhum aviso, som ou número de tela disparado por abate;
   - a tela de resultado não mostra abates;
   - o saldo só aparece no F6 e nos avisos de setor e resgate.
6. **Por quadro, só UI.** A presença e a captura correm no tick de 1 s do `FRT`, sem traçado (O(soldados)). O `ARC_FrontMap` desenha só com o mapa em tela cheia aberto e só refaz os polígonos quando o mapa mexe ou um dono muda. A lógica nunca toca em widget; a UI só lê getters (`GetGrid`, `GetCaptureState`).
7. **A loja continua uma só (RNF-07, `D-107`).** O `SHP` desenha e lê teclas; o `REQ` decide preço, restrição, posição e cobrança por um `ARC_ShopProvider`. Fora da escaramuça, ou com `REQ` desligado, nada muda na loja herdada. Toda etapa que mexe no `SHP` repete os testes de ouro 2, 11 e 12 da EM nos contextos (a) e (b).
8. **Teclas (`D-115`):**
   - **Ação nova.** `ARC_VoluntarySwap` no `ARC_Context`, que já fica ativo em todo lugar na escaramuça, inclusive no piloto. A tecla é a primeira livre de F1 → F2 → Num5 (P13).
   - **Teclas proibidas.** F5 e Insert (depuração), as teclas herdadas (F6–F9, PgUp/PgDn, Home/End, `-`/`=`, Num1/3/7/9, WASD no artilheiro, Shift, Caps Lock, R), `,` e `.` (órbita), H e o botão do meio (Fase 3), T, F10 e F11.
9. **Mensagens e textos.** Mensagens saem pelo `ARC_Notify`; textos pelo `ARC_Loc` (pt_br e en). Logs saem pelo `ARC_Log` com `[ARC][FRT]`, `[ARC][REQ]`, `[ARC][TRC]`, `[ARC][ESC]`, `[ARC][ART]`, `[ARC][SHP]`, `[ARC][CORE]` e, na E0, `[ARC][PRB]`.
10. **Enforce Script:**
    - sem ternário;
    - arrays inicializados;
    - `ref` em membros donos;
    - `override` em toda sobrescrita;
    - todo método de `modded` chama `super`;
    - `CallLater` removido no `Shutdown`;
    - `int / int` é divisão inteira;
    - `Math.RandomInt` exclui o máximo.

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando, desligável e jogável.

| Etapa | Arquivo | Conteúdo | Tarefas | Portão |
|---|---|---|---|---|
| E0 | [`E0-provas-tecnicas.md`](E0-provas-tecnicas.md) | Sonda `ARC_BattleProbe` (só com depuração); provas S12–S15, P13 (teclas, estática), P14 (desenho, na sessão livre). Saída: tabela de decisão da E0 | TRC-02-T0, FRT-01-T0, REQ-02-T0, TRC-06-T0, CORE-T20, FRT-04-T0 | Nenhum |
| E1 | [`E1-base.md`](E1-base.md) | `FRT` e `REQ` vazios e desligáveis; configuração; eventos e enums; carteira no `REQ`; `ARC_ShopProvider`; reserva por dono e `ARC_EBudgetMode`; ação `ARC_VoluntarySwap`; `Summary`; presets | CORE-T21 a CORE-T26 | `fase-3/E1` no código |
| E2 | [`E2-troca-voluntaria.md`](E2-troca-voluntaria.md) | TRC-02 no chão e em veículo terrestre; recusa no ar | TRC-02-T1 a TRC-02-T7 | E1; S12; P13 |
| E2b | [`E2b-passagem-do-helicoptero.md`](E2b-passagem-do-helicoptero.md) | Sessão destacada do `AER`; `swap.airbornePilot` | TRC-02-T8 a TRC-02-T11 | `fase-2/E0` com `PHYSICS` aprovado |
| E3 | [`E3-captura-e-efeitos.md`](E3-captura-e-efeitos.md) | Nomes, faixa, teto, presença, captura, cerco, surgimento, ART, última trincheira | FRT-01-T1 a FRT-01-T3, FRT-02-T1 a FRT-02-T4, FRT-03-T1 a FRT-03-T4 | E1; S13 |
| E4 | [`E4-mapa-avisos-e-vitoria.md`](E4-mapa-avisos-e-vitoria.md) | `ARC_FrontMap`, plano da troca, avisos, `DECIDED`, `ARC_ResultPage`, recomeço, contraofensiva | FRT-04-T1 a FRT-04-T4, FRT-05-T1 a FRT-05-T5 | E3 |
| E5 | [`E5-pontos.md`](E5-pontos.md) | Ganhos, classe da vítima, filtros, aviso, saldo no F6 | REQ-01-T1 a REQ-01-T6 | E1, E3; S14 |
| E6 | [`E6-loja-de-requisicao.md`](E6-loja-de-requisicao.md) | Fornecedor, catálogo, kits, veículos, esquadrão, restrições, limites, testes de ouro | REQ-02-T1 a REQ-02-T8, TRC-06-T1 a TRC-06-T3 | E5; S14, S15 |
| E7 | [`E7-teste-integrado.md`](E7-teste-integrado.md) | Sessões livres longas, quadros, custo, RNF-05, testes de ouro | F4-E7-T1 a F4-E7-T6 | Fases 2 e 3 aprovadas |

**Por que esta ordem (`D-102`, parecer B §A4).**
- A troca voluntária (E2) vem logo depois da base porque o usuário a pediu e não depende da frente nem da economia.
- A frente (E3, E4) vem antes dos pontos (E5), porque o ganho por setor ouve o evento da captura.
- A loja (E6) vem por último porque usa os pontos, a classificação da S14 e a troca de equipamento da S15.
- A E2b fica fora da fila normal: espera o portão do `PHYSICS`. Até lá, a E2 recusa a troca no ar.

**Dependências moles da Fase 3 (`D-103`).** Sem elas, a etapa compila e funciona com o comportamento da última coluna.

| Peça da Fase 3 | Usada em | Sem ela |
|---|---|---|
| `ARC_Util.IsActive` (E1 da Fase 3) | E2, E3, E5, E6 | Portão duro: a E1 da Fase 4 não começa |
| `m_OnKillCredited` (E1 da Fase 3) | E5 | Portão duro |
| `DOWNED_LATER` (E5 da Fase 3) | E5 | Só `DIRECT` e `FIRE_SUPPORT` pagam |
| `m_OnCharacterRevived` (E5 da Fase 3) | E5 | Sem ganho por resgate; log `Revive earn off: no WND` uma vez |
| `ARC_ModuleStats` (E1 da Fase 3) | E1 | Portão duro |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (provas) S12–S15, P13, P14 | TRC-02-T0, FRT-01-T0, REQ-02-T0, TRC-06-T0, CORE-T20, FRT-04-T0 | E0 | `[ARC][PRB] S12 PASS ...`, `S13 ...`, `S14 ...`, `S15 ...`, `P13 ...`; `[ARC][FRT] Map draw ...` |
| RNF-05 (módulos novos) | CORE-T21 | E1, E7 | `Module initialized: FRT/REQ`; com `false`, nenhuma exceção |
| `D-112` (teto) | CORE-T23, TRC-02-T5, REQ-02-T6 | E1, E2, E6 | `[ARC][ESC] External reserve owner=... n=... total=...`; `Budget mode=PURCHASE ...` |
| `D-105` (carteira) | CORE-T22 | E1 | `[ARC][REQ] Wallet reset start=1000` |
| TRC-02 | TRC-02-T1 a TRC-02-T7 | E2 | `[ARC][TRC] Voluntary swap ...`, `Voluntary refused reason=...`, `Old body -> squad=...` |
| TRC-02 (helicóptero) | TRC-02-T8 a TRC-02-T11 | E2b | `[ARC][AER] Session detached ...`, `Detached landed ...` |
| FRT-01 | FRT-01-T1 a FRT-01-T3 | E3 | `[ARC][FRT] Grid sectors=... cell=... named=... band=...` |
| FRT-02 | FRT-02-T1 a FRT-02-T4 | E3 | `[ARC][FRT] Capture start ...`, `Captured idx=... name=... after=...` |
| FRT-03 | FRT-03-T1 a FRT-03-T4 | E3 | `[ARC][FRT] Encircled ...`; `[ARC][ESC] Spawn filtered: encircled=...`; `[ARC][ART] Team relocated ...` |
| FRT-04 | FRT-04-T1 a FRT-04-T4 | E4 | `[ARC][FRT] Map draw sectors=... polys=... ms=...`; `Notify captured ...` |
| FRT-05 | FRT-05-T1 a FRT-05-T5 | E4 | `[ARC][FRT] Decided winner=...`; `Result option=...`; `Counter-offensive returned=...` |
| REQ-01 | REQ-01-T1 a REQ-01-T6 | E5 | `[ARC][REQ] Earn reason=... pts=... total=...`; `No pay: ...` |
| REQ-02 | REQ-02-T1 a REQ-02-T8 | E6 | `[ARC][REQ] Purchase item=... paid=...`; `Purchase refused ...`; `[ARC][SHP] provider=REQ|none` |
| TRC-06 | TRC-06-T1 a TRC-06-T3 | E6 | `[ARC][REQ] Kit applied role=... removed=... added=...` |
| RNF-07 | REQ-02-T8, F4-E7-T5 | E6, E7 | Registro: testes de ouro 2, 11, 12 em (a) e (b) |
| RNF-01 | F4-E7-T3 | E7 | `costMs` de cada `Summary` dentro do orçamento |
| §1.4 | REQ-01-T5, FRT-05-T2 | E4, E5 | Nenhuma linha `[ARC][NOTIFY]` com chave `req.*kill*` |

## 5. Padrões de gosto em uso (questões da fase)

O implementador usa o padrão. A resposta do usuário só troca o valor ou a tecla da última coluna.

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-41` | Captura direta ou com passo "disputado" | Direta, 2:1, 45 s | `front.captureTwoStep = false`; `front.captureRatio = 2`; `front.captureTimeSec = 45` | E3 |
| `QT-42` | Estilo do mapa; nomes; minimapa | Cores translúcidas, captura piscando, nomes, fora do minimapa | `front.mapStyle = "FILL"` (`"LINE"`); `front.mapAlpha = 0.25`; `front.blinkCapturing = true`; `front.showNames = true`; `front.drawOnMinimap = false` | E4 |
| `QT-43` | Aviso de captura; barra no HUD | 4 s, até 1.000 m ou com você; sem barra | `front.notifyRadiusM = 1000`; `front.notifyDurationSec = 4`; `front.hudCaptureBar = false` | E4 |
| `QT-44` | Tela de resultado | Vencedor, tempo, setores com você, pontos (sem abates) | `front.resultShowSectors`, `resultShowPoints` = `true` (`resultShowStreak` só na 4.1) | E4 |
| `QT-45` | Escala dos abates | 100/400/800/1.000; tripulante 100 | `req.killInfantry`, `killCrew`, `killLightVehicle`, `killArmor`, `killAir` | E5 |
| `QT-46` | Preços; lista antiga na escaramuça | Tabela da `D-107`; lista só fora | `req.price.*`; `req.legacyExtras = false` | E6 |
| `QT-47` | Tecla da troca; o que a tela mostra | F1 (ou a da P13) e a roda T; recarga e distância visíveis | `ARC_VoluntarySwap` no `.conf`; `swap.voluntaryShowCooldown = true`; `swap.showDistance = true` | E1, E2 |
| `QT-48` | Troca pilotando no ar | Órbita por 2 min e pouso (depois do portão); antes, recusa | `swap.airbornePilot = "ORBIT_THEN_LAND"` (`"LAND"`, `"REFUSE"`); `swap.detachedOrbitSec = 120` | E2b |

## 6. Configuração da fase (nomes e padrões que valem, relatório §5)

```
modules:   frt=true, req=true
logging:   frt="", req=""
front:     maxSectors=320, captureRatio=2, captureTimeSec=45, captureGraceSec=3, captureMinPresence=2,
           captureTwoStep=false, playerWeight=3, airborneAglM=5, lastStandSectors=2,
           showNames=true, mapStyle="FILL", mapAlpha=0.25, blinkCapturing=true, blinkPeriodSec=1.0,
           drawOnMinimap=false, notifyRadiusM=1000, notifyDurationSec=4, hudCaptureBar=false,
           counterReturnFrac=0.3, counterKeepFromPlayerM=300, resultDelaySec=3,
           resultShowSectors=true, resultShowPoints=true, resultShowStreak=true, summarySec=60
req:       startPoints=1000, earnMultiplier=1.0,
           killInfantry=100, killCrew=100, killLightVehicle=400, killArmor=800, killAir=1000,
           sectorCapture=500, squadCapture=250, revive=150, notifyDurationSec=4,
           buyEnemyMinM=100, groundSpawnMaxM=50, helipadSearchM=1500, airSpawnMinFrontM=300,
           maxBoughtVehicles=3, maxBoughtSquads=1, abandonedCleanupM=500, abandonedCleanupSec=120,
           followRefreshSec=10, legacyExtras=false, summarySec=60
req.price: kitRifleman=150, kitMedic=150, kitMG=200, kitSapper=200, kitAT=300, kitSniper=300,
           light=300, transport=400, armor=1200, transportHeli=1500, armedHeli=3000, squad=600
swap:      voluntaryEnabled=true, voluntaryCooldownSec=30, voluntaryEnemyBlockM=50,
           voluntaryShowCooldown=true, showDistance=true, airbornePilot="ORBIT_THEN_LAND", detachedOrbitSec=120
possession: voluntaryMethod=""
debugging: battleProbe="", frtProbe=""
```

As faixas de validação estão na E1 (CORE-T21). **`ARC_Assists`: nenhuma chave nova.** `resultShowStreak` existe desde a E1 e só tem efeito com o `SEQ` da 4.1. Os preços dos apoios (`req.price.drone` etc.) entram na 4.1.

## 7. Mapa de teclas da fase

| Contexto | Ação | Tipo | Padrão | Substitutas (ordem, conferidas na P13) | Quando |
|---|---|---|---|---|---|
| `ARC_Context` | `ARC_VoluntarySwap` | clique | F1 | F2 → Num5 | Escaramuça `RUNNING`, jogador vivo e não caído, sem painel aberto, em qualquer assento |
| (roda T) | entrada "Trocar de corpo" | — | — | — | Mesmo filtro; aparece também na roda só de apoio |

F1 não é usado pelo jogo base na escaramuça a pé (P13 confere em todos os contextos, inclusive `ARC_FlightContext`). Num5 é a "alternativa 2" do F11 (`ARC_OpenAssists`). Se cair nela, o implementador registra e confere que o F11 continua abrindo pela tecla principal.

## 8. Critério de saída da Fase 4

1. E0–E7 prontas pela definição de pronto revista (§0, item 6), com cada quadro "Critério → evidência no log" marcado. A E2b está pronta ou registrada como "esperando o portão do `PHYSICS`".
2. Critérios de aceite de FRT-01 a FRT-05, TRC-02 (o do helicóptero só com a E2b), TRC-06, REQ-01 e REQ-02 (sem apoios) verificados pelo log e sem objeção do usuário.
3. Sessões livres de 30 min em Everon e em Arland, intensidade média, sem erro de script do mod; `costMs` de cada módulo dentro do orçamento da E7.
4. Pelo menos uma vitória e uma contraofensiva registradas no log, numa sessão livre ou pelo preset `F4-vitoria`.
5. Presets `RNF05-sem-frt` e `RNF05-sem-req` sem erro.
6. Testes de ouro da EM 2, 6, 7, 11 e 12, contextos (a) e (b), aprovados (RNF-07).
7. Fases 2 e 3 aprovadas antes da E7 e do merge (`D-102`).
8. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o resultado da E0 e as assinaturas confirmadas; respostas do usuário às `QT-41` a `QT-48` registradas (ou o padrão mantido com a aceitação dele).
