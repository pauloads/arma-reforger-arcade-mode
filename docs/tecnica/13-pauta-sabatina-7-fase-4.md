# 13 — Pauta da sabatina 7: Fase 4, estrutura de batalha (14/12/2026)

Esta pauta **não é o relatório** da sabatina 7: reúne as dúvidas que a sabatina deve responder para detalhar a Fase 4 (FRT-01 a FRT-05, REQ-01, REQ-02, SEQ-01 a SEQ-03, TRC-02 e TRC-06). Depois da sabatina, as respostas viram decisões (`D-102` em diante), riscos (`R-65` em diante) e questões (`QT-41` em diante) em `02-decisoes-riscos-questoes.md`, um relatório no formato dos anteriores e a pasta `fase-4/`.

## Pedido do usuário (13 e 14/12/2026)

É a continuação do pedido registrado na pauta 6 ([`11-pauta-sabatina-6-fase-3.md`](11-pauta-sabatina-6-fase-3.md)): "seguir com o refinamento das funcionalidades que ainda não foram refinadas", refinar o máximo possível, atualizar o GitHub a cada parte e deixar tudo pronto para o agente implementador assíncrono, que roda no PC do usuário (o usuário liga o computador, pede que ele implemente e compile o que já está refinado e testa jogando, sem roteiro). Com a Fase 3 detalhada, a próxima fase sem detalhamento é a 4.

Consequência para o processo (igual à sabatina 6, `D-87`): **as questões de gosto continuam indo ao usuário**, mas cada uma ganha um **padrão proposto** escrito nas etapas. O implementador usa o padrão enquanto a resposta não chega; a resposta só troca valores ou teclas, sem mudar a arquitetura.

## Fatos levantados antes da sabatina

Código lido no ramo `fase-4` (hoje igual ao `fase-3`: só documentação nova desde o `fase-2-1`). Caminhos relativos a `ArcadeSkirmish/scripts/Game/ARC/`.

**Estado das fases e dos ganchos**

- **A Fase 3 não tem código.** Não existem `WND`, `AMO`, `MRK`, `BHV` nem `ARC_KillCredit`. O `ARC_Events` não tem `m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnCharacterRevived` nem `m_OnTargetMarked` (`Core/ARC_Events.c:37-49`). O `ARC_Runtime.NotifyEntityDestroyed` continua sem chamador (`Core/ARC_Runtime.c:51-55`; o `ARC_Core.HandleControllableDestroyed` só registra corpos e destroços, `Core/ARC_Core.c:586-603`). Todos os ganchos de que a REQ-01 e a SEQ-02 dependem (`D-89`, `D-99`) existem só nos documentos da `fase-3/`.
- **Portão de fases:** a Fase 2 tem código (E1–E6, `D-70`) sem aprovação; a Fase 3 está detalhada (`D-86`) e sem código. Detalhar a Fase 4 agora seria a terceira exceção ao portão (`03-roteiro-de-fases.md`).
- **Carteira:** `ARC_Wallet` é uma classe vazia (`Core/ARC_Wallet.c`); o runtime tem o getter (`Core/ARC_Runtime.c:176`), que devolve `null` (`01` §6). A configuração `ARC_CfgRewards` da EM (1.000 iniciais; 100/400/800/1.000 por abate de infantaria, veículo, blindado e aeronave) existe só no documento `fase-1/EM-migracao-cld-ris.md:146-153`, não no `ARC_Config`.

**Setores e diretor (FRT-01 a FRT-03)**

- **A grade já existe e já é a da FRT-01:** células quadradas de `area.sectorSize` (padrão 250 m, limitado a 150–300 m, `Config/ARC_Config.c:106` e `:115`), só as que ficam dentro do círculo e sobre terra, com vizinhança de 4 (`World/ARC_SectorGrid.c:8-19`, `:51-136`). Raio da área entre 300 e 3.000 m, padrão 800 (`Config/ARC_Config.c:103-105`): de ~32 setores (800 m) a ~450 (3.000 m).
- **Linha inicial aleatória já existe:** ângulo aleatório, passando a até 10% do raio do centro (`area.lineOffsetMaxFrac`), lado de cada facção sorteado; as células a até meia célula da linha começam disputadas (`m_sOwner == ""`), ou seja, uma faixa de ~1 célula (`World/ARC_SectorGrid.c:179-224`). Não há localidades nomeadas em lugar nenhum do código.
- **`SetOwner(index, key)` existe e não tem uso** (`World/ARC_SectorGrid.c:455-462`): troca o dono e marca a fronteira como suja, sem evento e sem log. `GetAttackTargets` já aplica a regra de adjacência da FRT-02 (alvo = setor não próprio com vizinho próprio, `:405-422`).
- **O avanço dos pontos de surgimento (FRT-03, primeiro item) já sai de graça:** `FindSquadSpawn` sorteia entre a metade dos setores próprios mais perto da frente (`World/ARC_PositionFinder.c:49-91`). Não há filtro de setor cercado: um bolsão perto da frente é justamente o mais sorteado. Uma facção sem setores não nasce mais (lista vazia), e o reforço do jogador cai no centro da área (`World/ARC_PositionFinder.c:239-266`, `:261`).
- **O planejador relê a grade a cada atribuição** (`Director/ARC_OrderPlanner.c:37-76`): atacar, reforçar, defender e patrulhar já acompanham uma captura sem mudança.
- **O time de morteiro (ART) é posto a 250–900 m da frente na criação** (`FindRearSpawn`, `World/ARC_PositionFinder.c:129`; `art.minFrontDistance`/`maxFrontDistance`) e não se move depois.
- **Teto de IA:** a única porta de entrada é `AllowedSquadSize` (`Director/ARC_DirectorModule.c:167-197`); vagas reservadas = reforço do jogador + reserva externa do ART (`:144-156`); a guarnição do ART nasce por `SpawnSupportCrew` (`:160`), fora dos esquadrões do diretor; `FreeBudgetFor` apaga esquadrões inteiros longe e fora da vista (`:521`).

**Visualização no mapa**

- **A tela de troca já desenha os setores coloridos** num plano tático próprio (azul, vermelho, amarelo para disputado), montado uma vez no `Build` (`UI/ARC_SwapPage.c:4-5`, `:105-126`). Não é o mapa do jogo, e não se atualiza durante uma captura.
- **Há desenho no mapa vanilla provado:** `ARC_FireSupportMap` cria um `CanvasWidget` próprio, na camada 9400, só com o mapa aberto, e põe uma entrada no menu radial do mapa (`Support/ARC_FireSupportMap.c:1-31`, `:79-130`).
- **A prova S6 (clique no mapa) continua pendente** (`fase-1/E11-fase-1-2.md:507`, `:516`). O clique no mapa vive dentro do `ARC_FireSupportMap`; não há um serviço comum. A Fase 2.1 (voo até ponto, AER-14) também usa o mapa.
- **O usuário joga com o mod A3MiniMap**, que deixa o `SCR_MapEntity` aberto em modo minimapa o tempo todo; o `ARC_EnemyIntel` precisou filtrar o modo (`UI/ARC_EnemyIntel.c:39-66`). Qualquer desenho novo no mapa herda esse cuidado.

**Loja e catálogo (REQ-02)**

- **A loja `SHP` é um painel de texto** na faixa esquerda do HUD herdado (camada 10000), navegado só pelo teclado (F6, F7, PgUp/PgDn, Home/End, `=`/`-`, Num1/3/7/9), sem mouse e sem `ARC_PanelMenu` (`Legacy/ARC_ShopModule.c:9-16`, `:273-336`). Funciona em qualquer cenário, de graça, só com veículos (`D-44`). O veículo nasce 9 a 18 m à frente do jogador, sem restrição (`:223-271`).
- **O catálogo fixo tem 42 veículos** em 5 categorias com preços na escala do `CLD_RIS` (UH-1H armado 1.800, Mi-8 armado 2.000, T-14 3.000), incluindo conteúdo de mods do Workshop (por exemplo, `Mi-8MTT-A (RHS)`); um item some se o prefab não carrega (`Legacy/ARC_LegacyCatalog.c:8-49`, `Legacy/ARC_ShopItem.c:36-49`).
- **O `ARC_ContentCatalog` só descobre personagens por função e transportes terrestres** (`Content/ARC_ContentCatalog.c:7-18`). `IsTransport` exclui aeronaves e veículos de serviço (`Content/ARC_ContentRules.c:105-124`). Não há classificação de leve, blindado ou helicóptero armado, nem leitura de arsenal. O atirador de precisão é **excluído** (`ROLE_SHARPSHOOTER`, `:71-72`) e o sapador cai em "outros" (`:83-86`): dois dos seis kits da REQ-02 não têm lista própria hoje.
- O ART lê o catálogo `WEAPONS_TRIPOD` da facção (`Support/ARC_FireSupportModule.c:199-209`): é o único uso de outro tipo de catálogo.

**Apoios (SEQ-02)**

- **A barragem da SEQ-02 é independente do time de morteiro** (especificação, nota depois da ART-04; decisão do usuário de 11/12/2026).
- **Granada criada pelo script não cai:** na prova S5, a granada simulada criada a 150 m do chão "ficou parada, sem cair nem explodir" (`fase-1/E11-fase-1-2.md:481`). O `art.fireMode = "SIMULATED"` só gera um aviso (`Support/ARC_FireSupportModule.c:76-77`). O prefab da granada vem do componente de artilharia do morteiro do time (`:375`), não de uma lista própria.
- **Caixa com munição:** o ART precisou desligar o custo de suprimentos da caixa (`SetResourceTypeEnabled(false, SUPPLIES)`) para a IA tirar granadas dela (`fase-1/E11-fase-1-2.md`, quarto teste da S5). A Fase 3 prevê a caixa de arsenal como fonte da INF-02 (uma recolha a cada 30 s, `D-94`) e o gancho `WND.RefillKit` (`D-99`).
- **A marcação da Fase 3 tem no máximo 3 marcas** (`mark.maxActive`, a mais antiga sai) e congela a marca depois de 3 s sem linha de visão **do jogador** (`D-95`). O drone da SEQ-02 marca "os inimigos num raio de 300 m".

**Helicóptero de IA (SEQ-02 e TRC-02)**

- **"Piloto de IA: proibido (`D-16`, `D-34`)"** está escrito para o piloto automático da Fase 2 (`fase-2/E5-orbita-e-troca-de-assento.md:63`, `fase-2/E0-prova-tecnica-de-voo.md:89`). A Q1 (`D-16`) só diz que o voo assistido não vale para a IA.
- **A especificação pede um piloto de IA em dois lugares desta fase:** critério da TRC-02 ("a aeronave passa para um piloto de IA, que pousa em segurança ou segue o último comando de órbita") e o "helicóptero armado de IA" da SEQ-02 (90 s orbitando). A AER-11 (Fase 6) também.
- **A sessão do `AER` acaba quando o jogador sai da aeronave ou troca de corpo** (`Flight/ARC_FlightModule.c:86-90`, `:185-192`). Ao soltar, uma aeronave vazia no ar só fica no pairar automático vanilla (`flight.emptyAutohover`, padrão `true`; `Flight/ARC_HeliSession.c:224-232`, `Config/ARC_CfgFlight.c:100-101`). Não há órbita nem pouso com o jogador fora da aeronave.

**Troca de corpo (TRC-02 e TRC-06)**

- **Não existe troca voluntária, nem tecla para ela.** O `ARC_BodySwapModule` só conhece o ciclo da morte (estados `ALIVE`, `DEAD_DELAY`, `CHOOSING`, `WAITING_REINFORCE`, `POSSESSING`, `Player/ARC_BodySwapModule.c:7-14`). A tela de troca não fecha com Backspace "porque o jogador está morto" (`UI/ARC_SwapPage.c:5`). No teste da Fase 1, o usuário já esperava trocar com o personagem vivo (`fase-1/E9-teste-integrado.md:165`).
- **Posse com o corpo antigo vivo não foi provada.** O método em uso é `REQUEST_SPAWN` (`Config/ARC_Config.c:85`, `Player/ARC_PossessionService.c:97-109`). Só o método `SET_CONTROLLED` reativa a IA do corpo antigo (`:124-136`). O reinício da escaramuça apaga o corpo antigo em vez de devolvê-lo à IA (`Core/ARC_Core.c:398-405`).
- **O corpo antigo volta ao próprio esquadrão**, não ao "mais próximo": com o plano B da `D-52`, ao sair do corpo vivo ele volta ao grupo de IA do esquadrão dele (`Command/ARC_SquadCommandModule.c:296-313`). O esquadrão que o jogador liderava volta ao diretor (`Player/ARC_BodySwapModule.c:389-404`).
- **A primeira metade da TRC-06 já vale:** a posse mantém o inventário do soldado assumido. Só a segunda metade (kit comprado vale para o corpo atual) é nova, e é da REQ-02.
- Elegível hoje = `ALIVE` e sem inimigo visível a menos de 30 m (`Player/ARC_BodySwapModule.c:240-252`; `swap.minEnemyDistance`). O caído da Fase 3 só pode desistir (`D-92`, `D-93`).

**Teclas e roda**

- Contexto `ARC_Context`: F10, F11 e T, só nos mundos do mod (`Input/ARC_Input.c:43-54`). Mapa de teclas por contexto: `01-arquitetura.md` §10 (`D-93`, `D-100`). A pé, a Fase 3 ocupa H e o botão do meio, com J, K, `,` e `.` como substitutas. No assento do piloto, quase todas as letras do lado esquerdo do teclado já são do voo. F5 e Insert são de depuração.
- **A roda T já tem um submenu de apoio:** entrada de fogo do morteiro e, sem esquadrão para comandar, uma roda só de fogo (`Input/ARC_Input.c:93-140`; `UI/ARC_CommandWheelPage.c:2-5`, com 11 entradas no menu principal mais submenus).
- **F6 fica com a REQ**, que é a evolução da loja (`D-41`, `01` §10).

**Fim e recomeço**

- Não há tela de resultado. O recomeço já existe: `RequestStart` valida a grade num objeto à parte, fecha a página e reinicia com o corpo atual destacado (`Core/ARC_Core.c:323-395`); `EndSkirmish` avisa os módulos e dispara `m_OnSkirmishEnded` (`:531-539`).

**Escala dos pontos (conflito de documentos)**

- A `D-41` fixa a escala do `CLD_RIS` em tudo: 1.000 iniciais e **100/400/800/1.000 por abate**. O roteiro da Fase 4 (`03`) diz "ganhos **de setor e de missão** da REQ-01 multiplicados por 10". A REQ-01 × 10 daria **100/250/750/1.000** por abate, 500 por setor, 250 por captura do esquadrão comandado, 750 por missão aérea e 150 por resgate. Os dois textos não dizem a mesma coisa para os abates de veículo.

**Interface prevista pela especificação**

- §5: o indicador de PR e de sequência aparece "apenas no menu tático ou em notificação ao mudar". O "menu tático" não existe no mod e não é definido na especificação (REQ-02 "abre pelo menu tático"; AER-11 também).
- §1.4 proíbe "som de confirmação de abate e lista de abates na tela". Uma notificação "+100 PR" a cada abate funciona como confirmação de abate.

## Legenda

- **[U]**: gosto do jogador. Vai ao usuário mesmo que os juízes concordem; ganha um padrão proposto.
- **[J]**: técnica ou de arquitetura. Os juízes decidem.
- **[API]**: precisa de verificação (`tools/vanilla.py` no PC do usuário, documentação local ou compilador) antes de virar código; a etapa escreve o procedimento e o plano B. O ambiente desta sabatina não tem o índice vanilla.

## A. Escopo e processo

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| A1 | A Fase 4 é grande demais para uma fase só? | J | São 13 requisitos, três módulos novos e duas provas de risco alto (helicóptero de IA, granada que cai). Opções: (a) uma fase só; (b) **Fase 4** (FRT, TRC-02, TRC-06, REQ-01, REQ-02 sem apoios) e **Fase 4.1** (SEQ-01 a SEQ-03 e os apoios na loja); (c) três partes: frente (FRT), economia e troca (REQ, TRC), apoios (SEQ). A SEQ-02 depende da Fase 3 (marcação, kit) e, no helicóptero, de uma prova própria |
| A2 | Terceira exceção ao portão de fases | J | Molde da `D-86`: detalhar agora, ramo `fase-4` (criado do `fase-3`), E0 antes de qualquer funcionalidade, teste integrado e merge só depois das Fases 2 **e** 3 aprovadas. Cada módulo novo desligável por `modules.*`. Registrar como decisão |
| A3 | Dependência de código da Fase 3 que ainda não existe | J | REQ-01 paga pelo `m_OnKillCredited` e pelo `m_OnCharacterRevived`; SEQ-02 usa `MRK.Mark(..., SUPPORT)` e `WND.RefillKit`. Nada disso existe no código. Opções: (a) a Fase 4 só começa depois da `fase-3/E1` (base: `ARC_KillCredit`, eventos); (b) a Fase 4 traz uma cópia mínima dos eventos e a Fase 3 a adota; (c) cada etapa da Fase 4 declara de qual etapa da Fase 3 depende e o que faz sem ela (RNF-05: `WND` ou `MRK` desligados) |
| A4 | Ordem das etapas | J | Sugestão: E0 (provas) → E1 base (módulos vazios, configs, eventos, carteira) → E2 captura e efeitos (FRT-01 a FRT-03) → E3 mapa, avisos e vitória (FRT-04, FRT-05) → E4 troca voluntária (TRC-02) → E5 ganhos (REQ-01) → E6 loja (REQ-02, TRC-06) → E7 sequência, roda e apoios simples (SEQ-01, SEQ-03, drone, suprimentos) → E8 barragem e helicóptero (SEQ-02) → E9 teste integrado. A TRC-02 pode vir antes da FRT, porque o usuário já a pediu (fato da E9 da Fase 1) |
| A5 | Módulos novos | J | Molde da `D-88`: `FRT` (`ARC_FrontModule`, tick 1 s, depende do `ESC`), `REQ` (`ARC_RequisitionModule`), `SEQ` (`ARC_StreakModule`, para não confundir com a pasta `Support/` do ART). Ordem de registro depois do `BHV`. Onde fica a carteira: no runtime (`D-41`) ou no `REQ`? Dependências duras: `REQ` sem `ESC` (o esquadrão de reforço some da loja)? `SEQ` sem `REQ` (só a sequência, sem compra)? |
| A6 | Onde ficam a TRC-02 e a TRC-06 | J | TRC-02 no `TRC` atual (`ARC_BodySwapModule`, estado novo para a troca com o jogador vivo). TRC-06 é aplicar o kit comprado ao corpo atual: fica no `REQ` (compra) com um serviço de equipamento? |
| A7 | Pontos de entrada | J | A fase precisa de algum `modded` novo? O desenho no mapa e o clique seguem o padrão do ART (leitores do mapa vanilla, sem `modded`). A destruição vem da Fase 3 (`D-89`). Confirmar "nenhum `modded` novo" ou declarar na `01` §4.1 |
| A8 | Eventos novos | J | `m_OnSectorOwnerChanged(index, oldOwner, newOwner)` (gancho da frase de rádio da ATM-02 e da PRG-01), `m_OnSkirmishDecided(winner)`, `m_OnPointsChanged(delta, reason, total)`, `m_OnStreakChanged(n)`, `m_OnSupportUnlocked(type)`. Quem dispara, quem assina, assinaturas |
| A9 | Relação com a loja herdada (RNF-07) | J | A REQ evolui o `SHP` (`D-41`). O `SHP` é global e a REQ é da escaramuça. Qual objeto decide preço, restrição e cobrança (o `SHP` pergunta ao `REQ` pelo `ARC_Core.Get()`)? Quais testes de ouro da EM se repetem a cada etapa que mexe na loja? |
| A10 | Configuração, log e evidência | J | Blocos `front.*`, `req.*`, `seq.*` e `swap.voluntary*` com `Validate()`; `logging.frt`, `req`, `seq`. `Summary` por minuto com `costMs` em cada módulo novo e a seção no `tools/log.sh` (`D-87`). Presets em `tools/testes/` para comportamentos raros numa sessão livre de 10 min: captura rápida (área pequena, 10 s), vitória (área de 500 m e captura rápida), carteira cheia, sequência com limiares baixos, presets `RNF05-sem-frt`/`-req`/`-seq`. Uma ação de depuração para forçar a captura? |
| A11 | Combinações desligadas (RNF-05) | J | `FRT` desligado: setores estáticos como hoje, sem vitória, sem ganho por setor, sem restrição "setor aliado" na loja? `REQ` desligado: a loja volta a ser a herdada (de graça) dentro da escaramuça? `SEQ` desligado: sem roda de apoios e sem apoios na loja. Escrever a tabela |

## B. Setores e captura (FRT-01, FRT-02)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| B1 | Forma dos setores | J/API | A especificação sugere localidades nomeadas completadas por grade. Opções: (a) manter a grade quadrada atual (`D-05`) e só **dar nome** a cada setor pela localidade mais próxima, se houver; (b) setores de forma livre em volta das localidades (polígonos de Voronoi, adjacência própria); (c) só grade. A (a) não muda diretor, posição nem adjacência. Como ler as localidades do mapa (descritores do mapa vanilla, tipo cidade ou vila)? [API] |
| B2 | Tamanho | J | `area.sectorSize` 250 m já cumpre os 150–300 m. Com raio de 3.000 m são ~450 setores: limitar o número (aumentar a célula até um teto) por custo de desenho e de vitória? |
| B3 | Linha inicial e faixa disputada | J | Já existe (fato). Manter a faixa de ~1 célula disputada? Com vizinhança de 4, a faixa pode ter buracos diagonais: a linha "contínua" precisa de vizinhança de 8 só para a faixa? |
| B4 | Adjacência para capturar | J | Hoje vizinhança de 4 (`GetAttackTargets`). Vizinhança de 8 deixa a frente mais fluida e cria menos bolsões. Qual usar na captura e qual no cerco (B9)? |
| B5 | Quem conta na presença | J | Soldados vivos e **ativos** (não caídos, `ARC_Util.IsActive`, `D-92`) dos esquadrões do diretor dentro da célula. Tripulação dentro de veículo conta? Guarnição do morteiro conta? Esquadrão de reforço comprado conta? Jogador = 3 (`front.playerWeight`), só a pé ou também em veículo e helicóptero? Aeronave em voo conta? |
| B6 | Regra de dominância e tempo | J/U | 2:1 por 45 s contínuos. O que zera o relógio: perder a razão por um tick, ou um tempo de tolerância (por exemplo 5 s)? A captura sai de "inimigo" direto para "meu", ou passa por "disputado" (neutraliza na metade do tempo, captura no resto)? Um setor sem ninguém continua com o dono? **[U]** a forma em dois passos (mais legível, mais lenta). Padrão proposto: direto, sem tolerância, `front.captureRatio = 2`, `front.captureTimeSec = 45` |
| B7 | Presença mínima | J | 2:1 com 2 contra 0 vale? E 1 contra 0? Mínimo de presença para capturar (por exemplo 2 soldados ou o jogador)? |
| B8 | Custo do cálculo | J | No tick de 1 s: posição de cada soldado → índice da célula (`GetSectorIndexAt`, um `map`), contagem por setor e facção. ~90 soldados, sem traçados. Confirmar e registrar o custo no `Summary` |
| B9 | Setor cercado (FRT-03) | J | "Sem ligação com a área principal da facção": área principal = maior componente conexo de setores da facção? Ou o componente que contém o setor mais recuado? Recalcular só quando um dono muda (busca em largura). O setor cercado não gera reforços: `FindSquadSpawn` ignora os setores fora da área principal. E o reforço do jogador (TRC-05) e o time de morteiro? |
| B10 | Setor cercado pode ser capturado sem adjacência? | J | Um bolsão inimigo cercado por setores meus é adjacente a mim, então já é capturável. Um setor meu cercado pode ser recapturado pelo inimigo? Confirmar que a regra de adjacência basta |
| B11 | Time de morteiro e frente móvel | J | O ART é posto a 250–900 m da frente na criação e não se move. Se a frente passar por ele, ele fica em setor inimigo. Opções: (a) nada (ele luta ou morre e é recriado atrás da nova linha); (b) recriar se o setor dele mudar de dono; (c) mover. A ART-01 diz "fica num setor aliado, atrás da linha" |
| B12 | Diretor e captura | J | Os pesos de ordem (`D-26`) e o foco no jogador (ESC-04) não mudam. Precisa de algo para a frente andar (por exemplo, atacar setor com prazo, ou reforçar um setor em captura)? Ou deixar a frente sair do que o diretor já faz e medir no log? |
| B13 | Faccão com 0 setores | J | Hoje ela para de nascer e o reforço do jogador cai no centro da área (`PositionFinder.c:261`). Com a FRT, 0 setores = derrota (FRT-05). E 1–2 setores? A correção de equilíbrio (`D-23`) não consegue nascer sem setor |

## C. Visualização e avisos (FRT-04)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| C1 | Como desenhar os setores no mapa | J/API | (a) `CanvasWidget` próprio sobre o mapa vanilla, como o `ARC_FireSupportMap` (camada 9400), com um polígono por setor; (b) marcadores do mapa vanilla (`SCR_MapMarkerManagerComponent`), que não pintam área; (c) camada de desenho do próprio mapa (componente de módulo do mapa) [API]. A (a) é a única provada no mod. Custo: até ~450 polígonos por quadro com o mapa aberto; cachear e só reprojetar ao mover o mapa? |
| C2 | Minimapa do A3MiniMap | J | Desenhar também no minimapa do HUD ou nunca (filtro de modo do `ARC_EnemyIntel`)? |
| C3 | Cores e disputado | U | Padrão proposto: as mesmas do plano da troca (azul aliado, vermelho inimigo, amarelo disputado, translúcidos); setor em captura piscando devagar; nome da localidade no centro do setor, se houver; contorno da área. Alternativa: só a linha de frente desenhada, sem preencher |
| C4 | Plano da tela de troca | J | O plano da `ARC_SwapPage` já pinta setores, mas não se atualiza. (a) atualizar o plano a cada 1 s; (b) a tela de troca passa a usar o mapa real (roteiro da Fase 4); (c) os dois. Ver J3 |
| C5 | Aviso de captura e perda | U | Pelo `ARC_Notify` (canto inferior direito). Padrão proposto: "Setor Morton capturado" / "Setor perdido: Morton", 4 s, só para setores a até `front.notifyRadiusM` (1.000 m) do jogador ou que o jogador ajudou a capturar, agrupando capturas no mesmo tick. Sem nome de localidade: "Setor C4" (coordenada da grade) |
| C6 | Frase no rádio | J | É da ATM-02 (Fase 6, `D-97`): só o evento `m_OnSectorOwnerChanged` agora. Confirmar |
| C7 | Indicador de captura em andamento | U | A especificação não pede. Ajuda a legibilidade (pilar 4), mas é tela a mais (§5: preferir o diegético). Padrão proposto: nada no HUD; só o setor piscando no mapa. Alternativa: barra fina no HUD de estado só com o jogador dentro de um setor em captura |

## D. Vitória e contraofensiva (FRT-05)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| D1 | Quando acaba | J | 100% dos setores de uma facção. Setores disputados contam como de ninguém, então "100%" = nenhum setor do outro lado e nenhum disputado? E se a facção do jogador perder tudo: tela de derrota com as mesmas opções? |
| D2 | Tela de resultado | U/J | Página nova no `ARC_PanelMenu`. O que mostra. Padrão proposto: vencedor, tempo de jogo, setores capturados com o jogador presente, PR ganhos, maior sequência de abates. Sem lista de abates (§1.4). A PRG-01 (perfil) é da Fase 6 |
| D3 | Recomeçar | J | Reaproveitar o `RequestStart` com a última configuração (`Core/ARC_Core.c:323-395`)? Ou abrir a página de configuração (F10)? |
| D4 | Contraofensiva: oferecer ou não | U | A especificação manda oferecer. Padrão proposto: oferecer (`front.offerCounterOffensive = true`). O usuário pode preferir só "recomeçar" e "continuar sem contraofensiva" |
| D5 | Quais 30% voltam ao perdedor | J | (a) o bloco contíguo mais longe do jogador; (b) o lado original do perdedor, a partir da borda da área; (c) uma nova linha aleatória que corta 30%. Precisa ser contíguo e ter vizinho do vencedor (senão não há frente). O diretor precisa de vagas para o perdedor: liberar esquadrões do vencedor longe (`FreeBudgetFor`)? |
| D6 | Durante a tela | J | O jogo pausa? A IA continua lutando atrás da página? "Continuar" sem contraofensiva com 100% de um lado: o inimigo não nasce mais (B13), o pilar 1 acaba. Então só há "recomeçar" e "contraofensiva"? |

## E. Pontos e carteira (REQ-01)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| E1 | Escala dos abates (conflito `D-41` × roteiro) | J/U | (a) escala do `CLD_RIS` para abates (100/400/800/1.000) e REQ-01 × 10 para o resto (setor 500, esquadrão 250, missão 750, resgate 150); (b) REQ-01 × 10 em tudo (100/250/750/1.000). Padrão proposto: (b), porque segue a tabela da especificação com um fator só; o usuário confirma |
| E2 | Onde vive a carteira | J | Runtime (`D-41`) ou `REQ`? Zera no `StartSkirmish` (`D-41`, Q4). Não se perde na morte (REQ-01). Fora da escaramuça continua sem pontos (`D-44`)? |
| E3 | Classificar a vítima | J/API | Infantaria, tripulante, veículo leve, blindado, aeronave. Por rótulo do catálogo (`EEditableEntityLabel`: `VEHICLE_HELICOPTER`, `VEHICLE_APC`, …) ou por componentes (`VehicleHelicopterSimulation`, blindagem)? [API]. "Tripulante" = personagem dentro de veículo no momento da morte? Um veículo destruído com 3 tripulantes paga veículo + 3 tripulantes? |
| E4 | Fatores de crédito | J | `DIRECT` 1,0; `DOWNED_LATER` 1,0; `FIRE_SUPPORT` 0,5 (`D-89`). Abates por apoio da SEQ (barragem, helicóptero de IA) pagam? Com qual fator? Abate pelo esquadrão comandado não paga (a especificação só fala do jogador) |
| E5 | "Participação na captura" | J | Estar no setor no momento da captura, ou em algum momento dos últimos `captureTimeSec`? E se o jogador estava num helicóptero sobre o setor? |
| E6 | "Esquadrão sob seu comando captura" | J | Esquadrão com `m_bPlayerLeads` com membros ativos no setor, e o jogador fora dele (senão paga duas vezes)? |
| E7 | Resgate de aliado caído | J | Pelo `m_OnCharacterRevived(revived, reviver)` com `reviver` = jogador (Fase 3). Sem `WND`, a linha some |
| E8 | Missão de apoio aéreo | J | É da Fase 5 (AER-09): só o método `AddPoints(750, MISSION)` fica pronto? Ganchos sim, funcionalidade não (`00` §10) |
| E9 | Aviso de ganho e a §1.4 | U/J | Um "+100 PR" a cada abate é uma confirmação de abate, que a §1.4 exclui. Opções: (a) sem aviso por abate; o saldo aparece só no menu tático; (b) aviso agrupado a cada `req.notifyGroupSec` (10 s), sem dizer a causa ("+300 PR"); (c) aviso só para setor, resgate e missão. Padrão proposto: (b) + (c), com abates nunca anunciados isoladamente |
| E10 | "Menu tático" | U | Não existe no mod. Opções: (a) é o painel F6 evoluído (loja + saldo + sequência + apoios guardados); (b) é o mapa (M) com um painel lateral; (c) uma página nova. Padrão proposto: (a) |
| E11 | Multiplicador de dificuldade | J | A PRG-03 (Fase 6) tem multiplicador de PR. Deixar `req.earnMultiplier` (1,0) agora, como gancho? |

## F. Loja de requisição (REQ-02, TRC-06)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| F1 | Interface da loja | U/J | (a) manter o painel de texto herdado com categorias novas e preço; (b) página nova no `ARC_PanelMenu` com mouse, só na escaramuça, e o painel herdado fora dela; (c) as duas na escaramuça. Teclas herdadas continuam (RNF-07). Padrão proposto: (a), menor mudança e testes de ouro já escritos |
| F2 | Fora da escaramuça | J | A loja continua a herdada, de graça, só veículos (roteiro da Fase 4). Confirmar. Na escaramuça com `REQ` desligado: herdada ou fechada? |
| F3 | Veículos do catálogo | J/API | Trocar o `ARC_LegacyCatalog` pelo `ARC_ContentCatalog` (RNF-06, `D-40`). O catálogo hoje só traz transportes terrestres. Classificar leve, transporte, blindado, helicóptero de transporte e helicóptero armado por rótulo (`VEHICLE_HELICOPTER`, `VEHICLE_APC`, `TRAIT_ARMED`?) [API]. Só da facção do jogador? |
| F4 | Destino da lista fixa | U | A lista fixa tem veículos de outras facções e de mods (T-14, Stryker, Mi-8MTT-A RHS) que o usuário usa hoje. Opções: (a) some na escaramuça (só o catálogo da facção); (b) vira uma categoria "Extras" com preço próprio; (c) continua só fora da escaramuça. Padrão proposto: (c) |
| F5 | Onde o veículo nasce | J | Terrestre: ponto livre a até 50 m (`PositionFinder.CheckPoint` com espaço de veículo). Aeronave: "heliponto ou base aliada mais próxima", que a escaramuça não tem. Opções: setor aliado de retaguarda com local plano e aberto (`FindRearSpawn` + `OpenFlatStep`, como o morteiro), ou o ponto aberto mais próximo do jogador com raio maior. Aviso com a direção e a distância |
| F6 | Kits de infantaria | J/API | Montados do arsenal das facções. Opções: (a) copiar o equipamento do prefab do personagem da função (catálogo de personagens) para o corpo atual; (b) os "loadouts" vanilla da facção (os do Conflict) [API]; (c) itens do arsenal da facção (`SCR_ArsenalComponent`) por função [API]. Atirador de precisão é excluído do catálogo e sapador cai em "outros" (fatos): de onde vêm esses dois kits? Faltando a função na facção, o kit some da loja |
| F7 | Aplicar o kit ao corpo atual (TRC-06) | J/API | Trocar o inventário inteiro (roupa e colete também) ou só armas, munição e equipamento? O que acontece com o que o corpo tinha (cai no chão, some)? O kit "só vale para o soldado em que o jogador está": ao trocar de corpo, o kit não vai junto (já é assim) |
| F8 | Esquadrão de reforço | J | IA nova → orçamento do diretor antes de cobrar; sem vaga, recusa sem débito (roteiro da Fase 4). De qual reserva sai: a do TRC-05 (`D-34`), a geral (com `FreeBudgetFor`) ou uma reserva nova? O equilíbrio (`maxImbalance`) recusaria muitas compras. "Segue o jogador": o jogador lidera dois esquadrões? A roda comanda só o do corpo atual. Opções: (a) o esquadrão comprado segue por `IssueDefaultFollow` e não aceita ordens; (b) junta-se ao esquadrão do jogador até o tamanho máximo |
| F9 | Restrições de compra | J | "Setor aliado e a mais de 100 m do inimigo mais próximo": inimigos ativos dos esquadrões do diretor, sem linha de visão (como a `D-09`)? Só com o `ARC_Core` em `RUNNING`. Mensagem de recusa com o motivo. Com o `FRT` desligado, "setor aliado" usa a grade estática |
| F10 | Preços padrão | U | Escala do `CLD_RIS` (1.000 iniciais). Regra da especificação: helicóptero armado ≥ 10 × kit. Proposta: kit 150–300 (fuzileiro 150, médico 150, metralhador 200, sapador 200, antitanque 300, atirador 300); veículo leve 300, transporte 400, blindado 1.200, helicóptero de transporte 1.500, helicóptero armado 3.000; apoios: drone 400, suprimentos 300, barragem 800, helicóptero de IA 2.500; esquadrão de reforço 600. A lista fixa tem UH-1H armado a 1.800, abaixo de 10 × 300 |
| F11 | Limites e limpeza | J | Veículos comprados e abandonados se acumulam (a limpeza só pega destroços). Limite de veículos vivos comprados (por exemplo 3) ou apagar abandonados longe e fora da vista? Helicóptero de transporte comprado conta no limite? |
| F12 | Testes de ouro da EM | J | Cada mudança no `SHP` repete os testes da loja (RNF-07). Quais, e em que etapa |

## G. Sequência de abates (SEQ-01)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| G1 | O que conta | J | Só crédito do jogador (`m_OnKillCredited`): `DIRECT` e `DOWNED_LATER`. `FIRE_SUPPORT` (morteiro do ART) conta? Abates pelos próprios apoios da SEQ contam (efeito bola de neve)? Veículo destruído conta 1 ou o número de tripulantes? Padrão proposto: conta `DIRECT` e `DOWNED_LATER`, 1 por vítima; apoios não contam |
| G2 | Quando zera | J | Na morte do corpo atual (`m_OnPlayerKilled`), também ao desistir no caído (é morte). Não zera na troca voluntária (REQ-01). No reinício da escaramuça zera (Q4) |
| G3 | Liberação acima de 10 | J | Os limiares são 3, 5, 7, 10. Depois de 10, recomeça a contar, para de liberar, ou libera de novo a cada 10? |
| G4 | Guardar 1 de cada | J | Liberar um apoio já guardado: perde-se, ou vira PR? Comprar um apoio já guardado: recusado? A compra vai para o estoque ou é usada na hora (abre a roda)? |
| G5 | Aviso | U | "Apoio liberado: drone de reconhecimento" está na lista da §5. Padrão proposto: notificação de 5 s, sem som próprio. Mostrar a sequência atual (sem abates) só no menu tático (§5) |

## H. Apoios (SEQ-02)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| H1 | Drone: entidade ou abstrato | J/API | O jogo base tem drone? [API]. Opções: (a) abstrato, sem entidade (só a revelação); (b) uma entidade visual parada no céu, sem física; (c) um drone real, se o conteúdo tiver. Padrão proposto: (a) |
| H2 | Drone e o limite de marcas | J | O drone revela todos os inimigos a 300 m por 45 s, mas a marcação guarda no máximo 3 marcas e congela sem linha de visão do jogador (`D-95`). Opções: (a) `Mark(…, SUPPORT)` com limite próprio (por exemplo 12) e sem teste de linha de visão (o drone vê de cima); (b) marca só os 3 mais próximos; (c) marcadores próprios do drone, separados da INF-04. Custo de traçados: nenhum no modo (a) |
| H3 | Drone: conhecimento e anúncio | J | Passa o conhecimento aos aliados como a marcação (plano A `AddOrUpdateGunshot`, `D-95`)? "Anunciados pelos aliados": texto pelo `ARC_Notify` até a Fase 6 (`D-97`), uma linha só ("Drone: 7 inimigos a noroeste") ou uma por alvo? |
| H4 | Barragem: como a granada chega | J/API | A granada criada pelo script fica parada no ar (fato). Opções: (a) criar a granada com velocidade inicial (componente de movimento do projétil) [API]; (b) criar só a explosão no chão (prefab de efeito ou de ogiva da granada), com o assobio antes [API]; (c) um morteiro "virtual" da IA fora da vista, fora do time do ART (custaria IA e teto). A especificação diz independente do ART: não gasta estoque do ART nem usa a guarnição. Prova na E0 |
| H5 | Barragem: prefab, dano e crédito | J/API | Qual granada (a do morteiro da facção, pelo `WEAPONS_TRIPOD`, sem precisar do time)? Quem é o instigador (o jogador, para o crédito e o fogo amigo)? Abates pagam (E4) e contam na sequência (G1)? |
| H6 | Barragem: aviso, área e confirmação | J/U | 8 granadas, 40 m, começo 10 s depois, aviso no rádio (texto até a Fase 6), área no mapa (desenho do ART). Ritmo entre granadas? Confirmação de alvo perto como o ART (`QT-16`, 100 m)? Padrão proposto: uma granada a cada 1,5 s; confirmação a menos de 100 m |
| H7 | Suprimentos: a caixa | J/API | Caixa de arsenal da facção, com o custo de suprimentos desligado (precedente do ART). "Munição para todas as armas da facção e kits de primeiros socorros": a recolha do `AMO` (uma vez a cada 30 s) e o `WND.RefillKit` cobrem. A caixa some depois de quanto tempo? Quantas recolhas? |
| H8 | Suprimentos: como cai | J/API | "Cai num ponto em até 20 s". Opções: (a) criar a caixa no ar com física dinâmica [API; a granada não caiu]; (b) criar no chão aos 20 s, com fumaça colorida para achar; (c) helicóptero ou paraquedas [API]. Padrão proposto: (b) se (a) reprovar na E0 |
| H9 | Helicóptero armado de IA × regra do piloto de IA | J/U | A especificação pede um helicóptero aliado que orbita 90 s e ataca. "Piloto de IA: proibido" (`D-16`, `D-34`) vale para o piloto automático da Fase 2. Opções: (a) IA vanilla pilotando por waypoint, se a IA voar helicóptero nesta versão [API], com tripulação no teto (`D-34`); (b) piloto = o piloto automático do `AER` (atuador de física) numa segunda sessão sem jogador, com IA só nas metralhadoras da porta; (c) adiar o apoio para a Fase 5 (aeronaves completas); (d) abstrato (rajadas simuladas, sem aeronave). Decidir a regra e registrar; o gosto (helicóptero real ou abstrato) vai ao usuário |
| H10 | Helicóptero de IA: teto, entrada e fim | J | A tripulação passa pelo orçamento antes de liberar (sem vaga, apoio volta ao estoque?). De onde vem (borda da área do lado aliado)? Fim: 90 s, abatido, ou sem combustível; depois vai embora e some fora da vista. Abates pagam? |
| H11 | Fogo amigo e §1.4 | J | Fogo amigo possível na barragem (especificação). Nenhum marcador de acerto dos apoios. O drone não mostra estado de ferimento (`01` §8.1) |

## I. Pedir o apoio (SEQ-03)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| I1 | Tecla da roda de apoios | U | (a) reaproveitar o T: um submenu "Apoios" ao lado do "Fogo" do morteiro, e a roda só de fogo vira "roda de apoio" quando o jogador não comanda ninguém; (b) tecla nova (conferir no mapa de teclas por contexto; a pé, J e K são substitutas da Fase 3); (c) T segurado. Padrão proposto: (a), sem tecla nova |
| I2 | Onde funciona | U/J | A pé, em veículo terrestre, nos assentos do helicóptero? O T não está no contexto do piloto, mas o contexto do piloto ocupa quase todas as letras. Padrão proposto: a pé e em qualquer assento menos o do piloto com sessão do `AER` |
| I3 | Alvo pela mira | J | `ARC_AimPoint.Compute(1500)`, um traçado. Sem acerto até 1.500 m: recusa ou o ponto no chão na direção? Linha de visão não é exigida (a especificação não pede) |
| I4 | Alvo pelo mapa e a prova S6 | J/API | Reaproveitar o clique do mapa do ART (entrada no radial ou clique armado pela roda). A S6 ainda não foi feita. Extrair um serviço comum de escolha no mapa (`ARC_MapPick`) usado por ART, SEQ e AER-14, para não haver três entradas no radial? |
| I5 | Cancelar e confirmar | J | Fechar a roda sem escolher não gasta. Depois de escolher, Backspace cancela a mira? Prazo para escolher o alvo? |
| I6 | Drone e suprimentos precisam de alvo? | U | O drone pode ser lançado sobre o próprio jogador sem mirar; os suprimentos também. Padrão proposto: todos pedem alvo, com "no meu local" como atalho (Espaço na roda) |

## J. Troca voluntária (TRC-02) e equipamento (TRC-06)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| J1 | Tecla | U | A especificação pede uma tecla que abre a tela de troca. Precisa funcionar a pé, em veículo e no helicóptero (critério de aceite). Candidatas a conferir no mapa por contexto e no vanilla [API]: uma tecla de função livre (F1–F4 são do vanilla?), `K`, `P`, `Tab`, ou uma entrada na roda T. Padrão proposto: a decidir pela conferência estática da E0 (molde da P7 da Fase 3) |
| J2 | Posse com o corpo antigo vivo | J/API | O método `REQUEST_SPAWN` (em uso) nunca foi provado com o corpo antigo vivo, e só o `SET_CONTROLLED` reativa a IA do corpo antigo (fato). Prova na E0: o corpo antigo volta a ser IA, com arma, sem ficar parado? Plano B: trocar o método só para a troca voluntária |
| J3 | A tela | J/U | (a) a mesma `ARC_SwapPage`, que passa a fechar com Backspace e mostra a recarga; (b) o mapa real do jogo com os aliados elegíveis (roteiro da Fase 4) [API: clicar num soldado no mapa]; (c) (a) agora e (b) depois. Padrão proposto: (a) com o plano atualizado a 1 s |
| J4 | Recarga e inimigo perto | J | `swap.voluntaryCooldownSec = 30`; `swap.voluntaryEnemyBlockM = 50` (inimigo ativo, sem linha de visão, a até 50 m do corpo de origem); `swap.voluntaryEnemyBlockEnabled = true`. A recarga conta da última troca voluntária, e a troca por morte não a zera? O motivo da recusa aparece na tela |
| J5 | Corpo deixado para trás | J | "Entra no esquadrão mais próximo". Hoje ele volta ao próprio esquadrão (fato). Regra proposta: o próprio esquadrão, se existir; senão, o esquadrão aliado mais próximo com vaga de tamanho; senão, fica sozinho com ordem de defender no lugar. Ele já estava no teto (`D-15`). Se o jogador liderava, o esquadrão volta ao diretor (já é assim) |
| J6 | Trocar estando em veículo terrestre | J | Motorista ou artilheiro com a direção herdada: o `VEH` solta na troca de corpo (EM, S-02). O veículo para? O corpo antigo fica no assento como IA? |
| J7 | Trocar estando no helicóptero (conflito) | J/U | Critério da TRC-02: "a aeronave passa para um piloto de IA, que pousa em segurança ou segue o último comando de órbita". Hoje a sessão do `AER` acaba e a aeronave vazia só paira (fato). Mesmas opções da H9: (a) o corpo antigo vira piloto de IA vanilla [API: a IA voa nesta versão?]; (b) o piloto automático do `AER` continua sem o jogador a bordo (órbita ou pouso automático), com uma sessão "solta"; (c) troca voluntária recusada com o jogador no piloto em voo, ou só com o pouso automático concluído; (d) a aeronave paira (como hoje) e é limpa depois. A (b) contraria a `D-47` (sessão por quadro só do jogador)? Escolha de gosto ao usuário depois da regra |
| J8 | Caído e troca voluntária | J | O caído só pode desistir (`D-93`). Confirmar que a troca voluntária fica bloqueada e que a sequência zera ao desistir (é morte) |
| J9 | Sequência e kit na troca | J | A sequência não zera na troca voluntária (REQ-01). O kit comprado fica no corpo antigo (TRC-06). Os apoios guardados continuam com o jogador |
| J10 | Troca automática (PRG-04) | J | A assistência `autoSwap` vale só para a morte? Na troca voluntária a tela sempre abre? |

## K. Questões de gosto previstas (padrões propostos)

Resumo das linhas **[U]** acima, para a sabatina conferir e numerar a partir da `QT-41`. Cada uma sai com padrão em uso; a resposta do usuário só troca valor ou tecla.

| Linha | Assunto | Padrão proposto |
|---|---|---|
| B6 | Captura direta ou em dois passos | Direta, 2:1, 45 s, sem tolerância |
| C3 | Cores do mapa | Azul, vermelho, amarelo translúcidos; setor em captura pisca; nomes de localidade |
| C5 | Aviso de captura | `ARC_Notify`, 4 s, até 1.000 m do jogador ou com a participação dele |
| C7 | Barra de captura no HUD | Não |
| D2 | Tela de resultado | Vencedor, tempo, setores com o jogador, PR ganhos, maior sequência |
| D4 | Oferecer contraofensiva | Sim |
| E1 | Escala dos abates | REQ-01 × 10 em tudo (100/250/750/1.000) |
| E9 | Aviso de PR | Agrupado a cada 10 s, sem causa; setor, resgate e missão avisados |
| E10 | Menu tático | O painel F6 evoluído |
| F1 | Interface da loja | Painel de texto herdado com categorias novas |
| F4 | Lista fixa de 42 veículos | Só fora da escaramuça |
| F10 | Preços | Tabela da F10 |
| G5 | Aviso de apoio liberado | Notificação de 5 s |
| H6 | Ritmo da barragem | 1,5 s entre granadas; confirmação a menos de 100 m |
| H8 | Suprimentos | Caixa no chão aos 20 s, com fumaça, se a queda não funcionar |
| H9, J7 | Helicóptero de IA real ou abstrato; o que acontece ao sair do helicóptero | Depois da regra técnica (J) |
| I1 | Tecla da roda de apoios | T, submenu "Apoios" |
| I2 | Onde se pede apoio | A pé e em qualquer assento menos o do piloto com sessão do `AER` |
| I6 | Atalho "no meu local" | Sim, Espaço na roda |
| J1 | Tecla da troca voluntária | Pela conferência da E0 |
| J3 | Tela da troca voluntária | A tela atual, que passa a fechar |
