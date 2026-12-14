# 17 — Pauta da sabatina 9: Fase 6, atmosfera e meta (14/12/2026)

Esta pauta **não é o relatório** da sabatina 9: reúne as dúvidas que a sabatina deve responder para detalhar a Fase 6, a última do roteiro (ATM-01, ATM-02, ATM-03, PRG-01, PRG-02, PRG-03 e AER-11, mais a nota do controle da `D-14`). Depois da sabatina, as respostas viram decisões (`D-139` em diante), riscos (`R-108` em diante) e questões (`QT-63` em diante) em `02-decisoes-riscos-questoes.md`, um relatório no formato dos anteriores e a pasta `fase-6/` (e `fase-6-1/`, se a fase for dividida).

## Pedido do usuário (13 e 14/12/2026)

É a continuação do pedido registrado nas pautas 6, 7 e 8 ([`11-pauta-sabatina-6-fase-3.md`](11-pauta-sabatina-6-fase-3.md), [`13-pauta-sabatina-7-fase-4.md`](13-pauta-sabatina-7-fase-4.md), [`15-pauta-sabatina-8-fase-5.md`](15-pauta-sabatina-8-fase-5.md)): "seguir com o refinamento das funcionalidades que ainda não foram refinadas", refinar o máximo possível, atualizar o GitHub a cada parte e deixar tudo pronto para o agente implementador assíncrono, que roda no PC do usuário (o usuário liga o computador, pede que ele implemente e compile o que já está refinado e testa jogando, sem roteiro). Com as Fases 5 e 5.1 detalhadas, a única fase sem detalhamento é a 6.

Consequência para o processo (igual às sabatinas 6, 7 e 8, `D-87`): **as questões de gosto continuam indo ao usuário**, mas cada uma ganha um **padrão proposto** escrito nas etapas. O implementador usa o padrão enquanto a resposta não chega; a resposta só troca valores ou teclas, sem mudar a arquitetura.

## Fatos levantados antes da sabatina

Código lido no ramo `fase-6`, que hoje é igual ao `fase-5-1` e ao `fase-5` (mesmo commit `93e355b`; o código em `ArcadeSkirmish/` não muda desde o `fase-2-1`). Caminhos relativos a `ArcadeSkirmish/scripts/Game/ARC/`. O ambiente desta pauta **não tem** o índice vanilla (`tools/vanilla.py`), a documentação local nem o banco de recursos do jogo: toda API fora do apêndice A fica marcada [API].

**Estado das fases e o que existe só no papel**

- **Só as Fases 1, 1.1, 1.2 e 2 têm código.** Nada das Fases 2.1, 3, 4, 4.1, 5 e 5.1 existe: o `ARC_Events` tem só os eventos da Fase 1 e o `m_OnFireSupportKill` (`Core/ARC_Events.c:39-48`); o `ARC_Wallet` é uma classe vazia (`Core/ARC_Wallet.c:6-8`); o registro de módulos vai até o `ART` (`Core/ARC_Module.c:52-60`).
- **Todos os ganchos que a Fase 6 vai escutar existem só nos documentos:** `m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnCharacterRevived`, `m_OnTargetMarked`, `WND.GetDownedTime(isPlayer)`, `wounds.playerDamageScale` (Fase 3, `D-99`); `m_OnSectorOwnerChanged`, `m_OnSkirmishDecided`, `m_OnPointsChanged`, `req.earnMultiplier`, a categoria do F6 para a AER-11 (Fase 4, `D-108`, `D-120`); `m_OnStreakChanged`, `m_OnSupportUnlocked`, `m_OnSupportCalled` (Fase 4.1); `m_OnAircraftBandChanged`, `m_OnAutorotationEnded`, `m_OnMissileWarning`, `m_OnFlareFired`, `ARC_FlightModule.GetFlightSeconds()` (Fase 5) e `m_OnAirMissionChanged` (Fase 5.1) (`D-133`; lista em `01-arquitetura.md` §7 e `03-roteiro-de-fases.md`, Fase 6).
- **Portão de fases:** detalhar a Fase 6 agora seria a **quinta exceção** (depois da `D-50`, da `D-86`, da `D-102` e da `D-121`). O `GUIA-IMPLEMENTADOR.md` diz "Fase 6: ainda não refinada: não implemente nada dela" (fila, item 18) e a cadeia de ramos termina em `fase-5-1 ← (fase-6, quando existir)` (seção 2). O ramo `fase-6` já existe.
- **O `tools/log.sh` ainda não tem a seção "Resumo por módulo"** que a `D-87` descreve (só "Log", "Linhas [ARC]", "Exceções" e "Erros de compilação", `tools/log.sh:10-26`); ela nasce na `fase-3/E1`.

**Configuração, preferências e persistência**

- **Três arquivos em `$profile:ArcadeSkirmish/`:** `config.json` (parâmetros), `settings.json` (última escaramuça, assistências, idioma) e `profile.json`, este só previsto ("Fase 6", `01-arquitetura.md` §9.1). Não há código de perfil.
- **Algoritmo de carga provado** para os dois arquivos que existem: pasta garantida, leitura por `SCR_JsonLoadContext`, cópia `.corrupt.json` e recriação com aviso se a leitura falhar, `Validate()` e regravação (`Config/ARC_Settings.c:104-125`; `Config/ARC_Config.c:641-667`; `Config/ARC_JsonFile.c:11-36`). A gravação é direta no arquivo, sem arquivo temporário. O `config.json` é **regravado a cada carga** para incluir campos novos.
- **`ARC_SkirmishSetup` já guarda `difficulty = "NORMAL"` e `gameMode = "FREE"`**, com o comentário "sem efeito até a Fase 6" (`Config/ARC_Settings.c:15-16`), e os copia no `CopyFrom` (`:33-34`). O `version = 1` do `ARC_Settings` (`:67`) é o único número de versão de arquivo.
- **A especificação manda salvar as assistências "no perfil"** (PRG-04, especificação linha 631); a arquitetura as guarda no `settings.json` (`ARC_Settings.assists`, `Config/ARC_Settings.c:70`). Zerar o perfil (PRG-01) não pode zerar as assistências por acidente.
- **As chaves de assistência da Fase 6 já existem e não têm efeito:** `dynamicMusic` e `radioSubtitles`, ambas `true` (`Config/ARC_Settings.c:57-58`). No F11 elas aparecem com a fase 6 (`UI/ARC_AssistsPage.c:38-39`) e ficam como "em breve" enquanto `ARC_Version.CURRENT_PHASE = 2` (`Core/ARC_Version.c:8`; comparação em `UI/ARC_AssistsPage.c:92`, `:107`). Molde de liberação por etapa: `D-136`.

**Tela de configuração e início da escaramuça**

- **Dificuldade e modo já são linhas da tela F10**, mas só de leitura: as setas ficam desligadas (`UI/ARC_SetupPage.c:231-238`), o texto é "Normal (disponível na Fase 6)" e "Escaramuça livre" (`:336-339`; `Core/ARC_LocTable.c:50-52`), e o `MakeSetup` grava sempre `"NORMAL"` e `"FREE"` (`:504-505`). O botão "Aleatório" sorteia centro, raio, facções, intensidade, hora e clima (`:466-490`), não dificuldade nem modo; a ESC-01 diz "sorteia **todos** os campos" (especificação, ESC-01).
- **Fluxo de início:** `RequestStart` valida facções, centro e grade num objeto à parte, grava o `lastSetup`, fecha a página, aplica hora e clima, encerra a escaramuça atual e chama `StartSkirmish` (`Core/ARC_Core.c:323-395`); `StartSkirmish` chama `OnSkirmishStart(setup)` de cada módulo e dispara `m_OnSkirmishStarted` (`:165-195`). O `setup` com `difficulty` e `gameMode` já chega a todos os módulos: é o lugar natural para modo e dificuldade.
- **Fim:** `EndSkirmish` avisa os módulos e dispara `m_OnSkirmishEnded` (`Core/ARC_Core.c:531-540`); no fim do jogo, `OnGameEnd` destrói o core e o runtime (`Core/ARC_Hooks.c:17-22`). São os pontos candidatos para gravar o perfil. A Fase 4 acrescenta o subestado `DECIDED` e a `ARC_ResultPage` "sem número de abates" (`D-111`; `fase-4/E4-mapa-avisos-e-vitoria.md:203-205`).

**Módulo PRG e F11**

- **O módulo `PRG` é uma casca vazia**, tick de 2 s (`Assists/ARC_AssistsModule.c:6-13`); o F11 (`ARC_AssistsPage`) lê e grava as assistências direto nas configurações. Não há onde guardar XP, nível, medalhas nem desbloqueios.

**Som e música**

- **O único som que o mod toca é `SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.ACTION_FAILED)`**, nos avisos do voo (`Flight/ARC_FlightHud.c:273`; apêndice A §14). Não há `AudioSystem`, música, som 3D nem voz em lugar nenhum (`grep` sem resultado). A Fase 5 prevê o `ARC_AlertSound`, com canal de prioridade `LAUNCH` > `LOCK` > motor > faixa (`D-134`), ainda não codificado.
- **Os mundos do mod não põem gerenciador de música:** a camada padrão de Everon tem o modo de jogo, o `SCR_AIWorld`, o `PerceptionManager`, o gerenciador de facções, o **`RadioManager`** (`{B8E09FAB91C4ECCD}Prefabs/Systems/Radio/RadioManager.et`), o chat e o ponto de preparação (`worlds/ARC/ARC_Eden_Layers/default.layer:1-35`; igual em Arland). O modo de jogo herda o `GameMode_Plain.et` (`Prefabs/ARC/ARC_GameMode_Skirmish.et:1`). Se a música vanilla toca hoje na escaramuça, e por qual sistema, é [API].
- **Direitos autorais:** o mod não pode distribuir música nem voz de terceiros. Fontes possíveis: (1) recursos do próprio jogo, referenciados por GUID e nunca copiados (trilha do Reforger, falas da IA, mensagens de rádio do Conflict) [API: o que existe, como se toca, e a licença de modding da Bohemia para referenciar]; (2) arquivos que o usuário forneça e tenha direito de usar; (3) nada (só texto). Voz sintetizada ou gerada só se o usuário fornecer (a ATM-02 a chama de "desejável, P2").

**Mensagens e "rádio" em texto**

- **`ARC_Notify` é o único canal de mensagens** (`D-12`): até 4 linhas no canto inferior direito, camada 9600, a mais antiga sai quando chega a quinta, sem prioridade, sem fila, sem quem fala; cada `Show` também vai ao log como `[ARC][CORE] Notify:` (`UI/ARC_Notify.c:16`, `:38-60`).
- **As "falas de rádio" das fases anteriores são texto direto no `Notify`**, espalhado pelos módulos: confirmações de comando (`Command/ARC_SquadCommandModule.c:345`, `:358`, `:464`, `:509`; chaves `cmd.ack_*`, `Core/ARC_LocTable.c:97-103`, `:172-177`), morteiro (`art.request_ok`, `art.shot`, `art.splash`, `art.enemy_incoming`, `Core/ARC_LocTable.c:142-155`; `Support/ARC_FireSupportModule.c:871`). Nos documentos, mais texto com o prefixo "Rádio:" (FRT-04, `fase-4/E4-mapa-avisos-e-vitoria.md:51`, `:161`), o anúncio da marcação "Ivanov: Contato, noroeste, 300 metros!" (`D-97`), o drone e a barragem (`D-120`) e o pedido de apoio aéreo (`D-137`). A ATM-02 fecha esses desvios aceitos (`D-97`, `D-120`).
- **O `INF` chama o `Notify` direto** para as confirmações; não há evento de comando. Pela `01` §5.3 os módulos não se chamam: a ATM-02 precisa de um serviço ou de um evento para "confirmação de comando".
- **O mod não desliga falas vanilla** (`D-97`). A `fase-3/E0` (S11) registra se o `SCR_AIUtilityComponent.m_CommsHandler` existe nos agentes do mod (`fase-3/E0-provas-tecnicas.md:189`): é a pista de que a IA vanilla já fala sozinha.

**Diretor, intensidade e eventos**

- **Teto de IA:** a única porta é `AllowedSquadSize(faction, wanted, forPlayerSquad)` (`Director/ARC_DirectorModule.c:167-194`); a reserva externa é um número só (`:153-157`); a guarnição de apoio nasce por `SpawnSupportCrew` (`:160-163`). A Fase 4 troca por `ARC_EBudgetMode` e reserva por dono (`D-112`), ainda só no papel.
- **O tick do diretor não tem gancho de evento:** visibilidade, esquadrões, limpeza, surgimento, planejador e garantia de contato, nessa ordem (`Director/ARC_DirectorModule.c:98-109`). A garantia de contato (ESC-05) já cria uma onda dirigida num anel de 300–420 m pelo orçamento (`Director/ARC_ContactTracker.c:1-5`; `World/ARC_PositionFinder.c:95`, `FindRingSpawn`): é a base de um "contra-ataque".
- **Já há esquadrão motorizado** (`Director/ARC_SquadFactory.c:70`, `SpawnMotorized`), mas **nenhum código de estrada** (`grep "road"` sem resultado): um comboio "por uma estrada" precisa de API de rede viária [API].
- **Já há morteiro inimigo por iniciativa própria (ART-04)**, com aviso, desligado por padrão (`Support/ARC_FireSupportModule.c:92`, `:871`; `Config/ARC_Config.c:474`), e a barragem sem IA da SEQ-02 está no papel (`D-118`, S16). O evento "bombardeio de artilharia" da ATM-03 se sobrepõe aos dois.
- **Leitura de percepção provada** (alvos `ENEMY` com tempo desde a última visão e última posição vista): `Support/ARC_FireSupportModule.c:1028-1032` e `UI/ARC_EnemyIntel.c:1-20`. É a base natural de "inimigos detectados" para a intensidade da música.
- **Intensidade da escaramuça** (Baixa…Extrema) é só teto, tamanho de esquadrão, intervalo de ondas e chance motorizada (`Config/ARC_Config.c:121-165`); não há medida de "intensidade de combate" em lugar nenhum.

**IA: habilidade e conteúdo**

- **Nenhum código mexe na habilidade da IA** (`grep SetAISkill|Skill|accuracy` sem resultado). A `fase-3/E6` proíbe mexer em `SetAISkill` porque "é da dificuldade, Fase 6" (`fase-3/E6-ia-legivel.md:70`). A habilidade e o tempo de reação por agente são [API] (`SCR_AICombatComponent`, `EAISkill`, fator de percepção).
- **O atirador de precisão é excluído do catálogo** (`ROLE_SHARPSHOOTER` → `EXCLUDED`, `Content/ARC_ContentRules.c:71-72`), e helicópteros e veículos de serviço não são transportes (`:103-124`). O evento "atirador de elite" (ATM-03) e o "oficial" (PRG-02) precisam de funções que o catálogo hoje não guarda (o líder existe, `:73-74`).
- **Padrões da Fase 3 × tabela da PRG-03:** o padrão `wounds.playerDamageScale = 1.0` e o tempo de caído de 45 s (relatório da sabatina 6, linhas 157-163) são os valores do "Difícil" (dano) e do "Normal" (tempo) da PRG-03; o "Normal" pede dano de 80% e precisão da IA inimiga de 80%. Ligar a dificuldade com o padrão "Normal" muda a sensação das fases já testadas.

**Loja, pontos e §1.4**

- **Kits da REQ-02 já cobrem as seis funções** (fuzileiro, médico, metralhador, sapador, antitanque, atirador; `fase-4/E6-loja-de-requisicao.md:85`) e trocam só armas, carregadores e itens de função; roupa, colete e mochila ficam (`D-116`). A PRG-01 promete "kits extras" e "variações de camuflagem" como desbloqueio: não está escrito o que seria um kit extra, e camuflagem mexe justamente na roupa.
- **Escala dos pontos:** a `D-41`/`D-106` multiplica por 10 os ganhos que não são abate. As recompensas da ATM-03 (150, 200, 75 e 100 PR, especificação linhas 562-569) viram 1.500, 2.000, 750 e 1.000 nessa regra. O multiplicador `req.earnMultiplier` (padrão 1,0, `D-120`) é aplicado em `Earn` (`fase-4/E5-pontos.md:62-68`).
- **§1.4 nas Fases 4, 4.1, 5 e 5.1:** abate nunca gera aviso, som ou número de tela; a tela de resultado não mostra abates (`D-111`, `D-118`, `D-134`); a missão aérea só avisa depois de "sem ameaça" (`D-137`). A PRG-01 lista "abates por arma e por tipo de alvo" nas estatísticas e a medalha "10 abates numa única vida"; a ATM-03 paga por comboio destruído e por atirador eliminado. Cada um pode virar confirmação de abate se aparecer na hora.
- **O `m_OnKillCredited` não carrega a arma** (`victim, reason, factor`; `01-arquitetura.md` §7): "abates por arma" precisa de outro dado.

**Helicóptero (AER-11)**

- **`D-113`:** "Uma aeronave de apoio (SEQ-02; **AER-11 na Fase 6**) pode ter tripulação de IA pelo orçamento"; piloto da IA vanilla só se a S18 provar que ela voa; senão, a sessão destacada do `AER`. A S18 ainda não rodou (`fase-4-1/E0-provas-tecnicas.md:123-143`).
- **Conflito de definição:** a sessão destacada (`D-114`) é "sem o jogador a bordo" (`01-arquitetura.md` §5.4); na AER-11 o jogador viaja **dentro**. E o registro da Fase 5 registra "só as aeronaves que o jogador embarcou; nunca a de apoio" (`D-126`): a de inserção é de apoio e o jogador embarca nela, então ganharia barra de dano, faixas e o contexto do despistador (`ARC_AircraftContext`, `D-131`) sem que a regra diga.
- **Hoje, com o jogador num assento de passageiro e outro personagem no piloto, o `AER` não tem sessão:** solta com `pilot_taken` e fica em `IDLE` (`Flight/ARC_FlightModule.c:233-252`); as teclas do voo não agem. O ciclo de assentos (U/Y) pula assentos ocupados (`Flight/ARC_SeatSwitcher.c:88`, `:101`).
- **O esquadrão já embarca e desembarca por ordem** (waypoints `WP_GET_IN_SELECTED`, `WP_GET_IN_NEAREST`, `WP_GET_OUT`; `Command/ARC_SquadCommandModule.c:407-424`, `:484-487`) [API: em helicóptero, assentos de carga].
- **Escolher o destino no mapa** depende do clique no mapa, prova S6 ainda pendente (`fase-1/E11-fase-1-2.md:509`), e do `ARC_MapPick` da `fase-4-1/E4`. **A descida por corda** depende de animação no conteúdo [API]; a especificação dá o plano B (pouso rápido, no máximo 5 s no chão).
- **"Menu tático" = painel F6 da REQ** (`D-107`); o item fica numa categoria nova do fornecedor (`D-120`). Sem o `REQ`, o F6 é a loja herdada.

**Controle (gamepad)**

- **`D-14`:** controle "só na Fase 6"; o usuário não joga com controle. O roteiro põe o polimento "se o usuário passar a usar controle" (`03-roteiro-de-fases.md`, Fase 6). A §5 pede que "todas as rodas de seleção funcionem com mouse e com controle" (especificação linha 677).
- **O patch de entrada não tem nenhuma tecla de controle** (`Configs/System/chimeraInputCommon.conf`: 0 ocorrências de "gamepad"/"pad_"). A roda já escolhe por ângulo (`ARC_Wheel.IndexFromAngle`, `UI/ARC_CommandWheelPage.c:7-13`, uso em `:462`), então o analógico só precisaria entregar um vetor [API: nomes das entradas de controle].

**Especificação**

- ATM-01 a ATM-03: linhas 547-571; PRG-01 a PRG-03: linhas 577-607; AER-11: linhas 500-507. §5 (rodas com controle): linha 677. RNF-09 (perfil corrompido não impede o jogo): §6.
- **ATM-01:** intensidade por tiros e explosões próximos, inimigos detectados e dano recebido nos últimos 20 s; 3 níveis; troca suave (≥ 4 s) e no máximo uma troca a cada 15 s; "volume próprio no menu de áudio".
- **ATM-02:** prioridade ameaça ao jogador > confirmação de comando > eventos de setor > ambientação; fila em que as de baixa prioridade com mais de 5 s são descartadas; legendas opcionais; "pode usar as falas que já existem no jogo".
- **ATM-03:** intervalo mínimo `intervalo_eventos` 4 min; todo evento anunciado no rádio e marcado no mapa (o atirador só depois do primeiro disparo).
- **PRG-02:** livre (P0), conquista (P1), sobrevivência em ondas (P2), caça ao oficial (P2). **PRG-03:** tabela de seis parâmetros e modo "personalizado". **AER-11:** P2.
- **Q5** (`02` §3): não há salvamento no meio da escaramuça; só configurações e perfil.

## Legenda

- **[U]**: gosto do jogador. Vai ao usuário mesmo que os juízes concordem; ganha um padrão proposto.
- **[J]**: técnica ou de arquitetura. Os juízes decidem.
- **[API]**: precisa de verificação (`tools/vanilla.py` e `tools/rdb_lookup.py` no PC do usuário, documentação local ou compilador) antes de virar código; a etapa escreve o procedimento e o plano B. O ambiente desta sabatina não tem o índice vanilla nem o banco de recursos do jogo.

## A. Escopo, processo e estrutura

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| A1 | Uma fase ou duas | J | Sete requisitos de pesos diferentes (quatro P1, três P2). Opções: (a) uma fase só; (b) **Fase 6** = os P1 (ATM-01, ATM-02, PRG-01, PRG-03 e a conquista da PRG-02) e **Fase 6.1** = os P2 (ATM-03, sobrevivência e caça da PRG-02, AER-11 e as falas novas da ATM-02), molde da `D-102`/`D-121`; (c) três partes: atmosfera (ATM), meta (PRG), inserção (AER-11, que depende da S18, da S6 e talvez do portão do `PHYSICS`). A (b) separa o que depende de provas de risco alto |
| A2 | Quinta exceção ao portão | J | Molde da `D-86`/`D-102`/`D-121`: detalhar agora, ramo `fase-6` (já existe, criado do `fase-5-1`) e `fase-6-1` se houver divisão; E0 já (só provas passivas e estáticas, com depuração); teste integrado e merge só depois das fases de que depende aprovadas. Registrar como decisão e atualizar o guia (fila, item 18; cadeia de ramos, seção 2) |
| A3 | Portão de início da E1 | J | A Fase 6 assina eventos de cinco fases sem código. Opções: (a) portão duro "as E1 das Fases 3, 4, 4.1, 5 e 5.1 no código" (os eventos são declarados nas E1); (b) portão por requisito: ATM-01 e PRG-03 (parte da IA) só com a `fase-3/E1`; ATM-02 e PRG-01 com as E1 de que cada fala ou estatística depende, e as demais ligam quando a fase chegar (dependências moles, molde da `D-103`); (c) a Fase 6 declara ela mesma os eventos que faltarem (proibido pela `D-89`, "um evento só"). Escrever o comportamento sem cada peça (sem `REQ`: sem multiplicador de PR, sem custo de inserção; sem `FRT`: sem fala de setor, sem conquista) |
| A4 | Ordem das etapas | J | Sugestão para a (b) da A1: E0 provas → E1 base (configs, módulos vazios, eventos novos, tela F10 com modo e dificuldade, `profile.json` só leitura e gravação) → E2 dificuldade (PRG-03) → E3 perfil, XP, medalhas e desbloqueios (PRG-01) → E4 rádio e legendas (ATM-02) → E5 música (ATM-01) → E6 conquista (PRG-02) → E7 teste integrado. A dificuldade vem cedo porque mexe no equilíbrio de tudo o que for testado depois; o rádio antes da música porque fecha os desvios já aceitos |
| A5 | Módulos | J | `01` §5.2 já prevê `ATM`. Opções: (a) `ATM` (música e rádio) e o `PRG` atual crescendo com perfil, dificuldade e modos; (b) `ATM`, `EVT` (eventos aleatórios, depende do `ESC`, registrado depois do `MSN`), `PRG` (perfil e XP) e um serviço `ARC_ModeRules`/`ARC_Difficulty` no core (não módulo, porque todos leem); (c) a ATM-03 dentro do `ESC` ("o diretor pode disparar eventos", especificação). A AER-11: módulo próprio (`INS`?), dentro do `SEQ` (reaproveita o helicóptero de apoio da `fase-4-1/E5`) ou do `REQ` (é item do F6)? Ordem de registro e tick de cada um |
| A6 | Música fora da escaramuça | J | `D-37`: requisitos só na escaramuça. A música e o rádio são da escaramuça (precisam do diretor e dos eventos). O perfil só conta na escaramuça. Confirmar que nada da Fase 6 é global (nenhum `ARC_GlobalModule` novo) |
| A7 | Pontos de entrada | J/API | Meta: **nenhum `modded` novo** (molde da `D-104`). Riscos: tocar música pode pedir o gerenciador de música vanilla [API]; a habilidade da IA pode pedir gancho no nascimento [API; o `ARC_SquadFactory` já cria todos os soldados, então basta aplicar na criação]; voz da IA pode pedir o `SCR_AICommsHandler` [API]. Declarar "nenhum" ou listar com plano B; se uma prova pedir um, a etapa para e volta ao refinamento |
| A8 | Eventos e serviços novos | J | Candidatos, um escritor cada (`D-108`): `m_OnRandomEventChanged(id, type, state, pos)` (`EVT`, assinado pelo `ATM` e pelo `REQ`), `m_OnProfileLevelUp(level)` e `m_OnMedalAwarded(id)` (`PRG`), `m_OnInsertionChanged(state, pos)` (AER-11). Para "confirmação de comando": evento novo `m_OnCommandIssued(command, pos)` escrito pelo `INF`, ou um serviço `ARC_Radio.Say(prio, key, args, speaker)` no runtime, como o `ARC_Notify` (os módulos chamam o serviço, não o `ATM`). Qual dos dois? |
| A9 | Provas da E0 | J | Continuar a numeração: **S25 em diante** e **P17 em diante** (a Fase 5 parou em S24 e P16; a 5.1 não criou prova). Sonda nova (`ARC_MetaProbe`, só com depuração). Candidatas: tocar e trocar com fade uma faixa de música vanilla e qual sistema a toca (S25); falas e mensagens de rádio vanilla disponíveis e como tocá-las, no personagem ou "no rádio" (S26); efeito de `SetAISkill` e do fator de percepção na precisão e na reação, medido em duelo controlado (S27); gravar e reler um `profile.json` com campos novos, gravação por temporário e cópia [API: `FileIO`] (S28); estradas: achar um caminho de estrada entre dois pontos da área (S29, para a 6.1); animação de descida por corda no conteúdo (S30, para a 6.1); ação de despistador e teclas do controle no `.conf` vanilla (P17); custo do `ATM` e do medidor de intensidade (P18). Cada uma com critério lido do log e plano B |
| A10 | Combinações desligadas (RNF-05) | J | `modules.atm = false`: textos como hoje, sem música; `dynamicMusic` desligada: sem música, rádio igual; `radioSubtitles` desligada: o que acontece com uma mensagem sem voz? (C6); `PRG` desligado: dificuldade ainda vale? (G9); `EVT` desligado; sem `REQ`: XP e dificuldade sem pontos. Tabela e presets `RNF05-sem-*` |

## B. Música dinâmica (ATM-01)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| B1 | Fonte da música | U/API | (a) faixas da trilha do Reforger, referenciadas por GUID [API: quais existem, se há faixas de "combate" e de "exploração", se o gerenciador de música vanilla as toca por categoria]; (b) arquivos que o usuário fornece (o agente cria os recursos `.acp`/`.wav` se uma ferramenta permitir, senão vira `H-xx`); (c) sem música, só a chave. Direitos: só (a) e (b) com direito do usuário. **[U]** estilo. Padrão proposto: (a), com a lista que a S25 achar |
| B2 | Camadas ou faixas | J/API | A especificação fala em "níveis", e o roteiro em "camadas". A trilha vanilla não deve ter faixas separadas por instrumento. Opções: (a) uma faixa por nível, troca com fade cruzado; (b) camadas sobrepostas com volumes independentes (só com arquivos próprios); (c) o gerenciador de música vanilla, se tiver estados. Padrão proposto: (a) |
| B3 | Como tocar e fazer o fade | API | `AudioSystem.PlaySound`/`PlayEvent` e controle de volume por som [API], ou o componente/entidade de música vanilla [API]. Sem controle de volume, plano B: trocar só em momento calmo (corte), ou só entre faixas no fim natural. A especificação pede fade ≥ 4 s: se impossível, desvio registrado |
| B4 | Medida de intensidade | J/API | "Tiros e explosões próximos, inimigos detectados e dano recebido nos últimos 20 s". Opções: inimigos vistos pela percepção do jogador e do esquadrão (padrão provado, fato); dano do jogador por variação de vida a 2 Hz (sem gancho) ou pelo `WND` (Fase 3); tiros e explosões por evento de perigo da IA ou de disparo [API; seguir todas as armas por `GetOnWeaponFired` é caro]. Janela deslizante de 20 s, nota de 0 a 100, limiares dos 3 níveis, histerese. Padrão proposto: percepção + dano + explosões a menos de 150 m, se a S25 achar fonte barata; senão só as duas primeiras |
| B5 | Regras da troca | J/U | Mínimo de 15 s entre trocas (especificação); subir de nível na hora (com o mínimo), descer só depois de X s abaixo do limiar (por exemplo 20 s). Música ao morrer, na tela de troca, no voo, na tela de resultado? **[U]** música também no menu F10 e na tela de resultado. Padrão proposto: nível "exploração" com o painel aberto; silêncio na tela de troca |
| B6 | Volume e chave | U/API | "Volume próprio no menu de áudio": o menu de áudio vanilla não é do mod [API: se o canal de música do jogo controla o som do mod]. Opções: (a) tocar no canal de música do jogo, e o controle vanilla de música vale; (b) chave `atm.music.volume` (0–1) no `config.json` e uma linha de volume no F11; (c) as duas. `dynamicMusic` (F11) liga e desliga. Padrão proposto: (c), volume 0,6 |
| B7 | Convivência com a música vanilla | API/J | Se o jogo já toca música na escaramuça (por exemplo ao morrer), duas músicas se sobrepõem. Desligar a vanilla é mexer no vanilla (precisa de gancho?) |
| B8 | Desempenho e memória | J | Nota recalculada a 1 Hz; fade a 10 Hz só durante a troca; nenhum traçado; uma faixa tocando por vez; parar e soltar o som no fim da escaramuça e no `Shutdown` (RNF-03) |

## C. Rádio, falas e legendas (ATM-02)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| C1 | Fonte da voz | U/API | (a) falas vanilla da IA (chamadas de contato, granada, recarga, homem ferido), ditas por um soldado aliado perto do jogador, no mundo [API: lista e como disparar]; (b) mensagens de rádio do quartel-general do Conflict (base tomada, reforços) [API]; (c) só texto (legenda) com um bipe de rádio de interface; (d) falas gravadas ou sintetizadas: só se o usuário fornecer (P2). **Sem voz gerada pelo mod.** Padrão proposto: (a) e (b) onde houver fala que caiba, (c) no resto |
| C2 | Quais eventos falam | J/U | Candidatos (todos por evento, um escritor): contato (`m_OnTargetMarked`; primeiro contato do esquadrão pela percepção), pedido de apoio (`m_OnAirMissionChanged`), setor capturado ou perdido (`m_OnSectorOwnerChanged`), aliado caído (`m_OnCharacterDowned`), apoio a caminho (`m_OnSupportCalled`, morteiro do ART), confirmação de comando (A8), míssil (`m_OnMissileWarning`), morteiro inimigo (ART-04), eventos da ATM-03. **[U]** verbosidade. Padrão proposto: todos, com o "aliado caído" só do próprio esquadrão e a até 300 m |
| C3 | Fila e prioridade | J | Quatro classes da especificação: `THREAT` > `COMMAND` > `SECTOR` > `AMBIENT`. Uma fala por vez; a de classe maior interrompe ou espera? Baixa prioridade com mais de 5 s na fila é descartada (especificação); limite de tamanho da fila; mensagens iguais em menos de N s viram uma só. Tick do `ATM` a 0,25 s |
| C4 | Migração dos textos atuais | J | As confirmações do `INF`, os avisos do `ART` e os "Rádio:" das Fases 3 a 5.1 hoje chamam o `Notify` direto. Com o `ATM` ligado, passam a ir pela fila; com o `ATM` desligado, continuam como hoje. Um caminho só (`ARC_Radio`) para não haver dois textos da mesma coisa. Testes de ouro onde mexer em código herdado (o `ART` e o `INF` não são herdados do `CLD_RIS`, então não entram nos testes de ouro) |
| C5 | Legendas pelo `ARC_Notify` | J | `D-12`: o `Notify` é o único canal. Legenda = linha do `Notify` com quem fala ("Bravo-2: Contato, noroeste!"), na duração da fala. Opção: uma segunda área de texto só para legendas (camada nova perto da 9600) violaria a `D-12`? Padrão proposto: `Notify`, com prefixo de quem fala |
| C6 | Legendas desligadas | J/U | `radioSubtitles = false`: mensagens com voz saem sem texto; mensagens **sem** voz (as que hoje são só texto) somem? Isso tiraria informação de jogo (setor perdido, missão). Padrão proposto: a chave só esconde a legenda das falas que têm voz; o que não tem voz continua em texto |
| C7 | Quem fala | J/U | Nome do soldado (como o "Ivanov" da `D-97`), indicativo do esquadrão ("Bravo"), "QG"? A voz vanilla tem sotaque da facção [API: voz por facção]. Padrão proposto: soldado do esquadrão do jogador para contato e comando; "QG" para setor e eventos |
| C8 | §1.4 | J | Nenhuma fala pode confirmar abate ("inimigo abatido", "alvo neutralizado"). A ATM-02 não fala nada disparado por `m_OnKillCredited`. Confirmar e registrar no quadro de evidência (`grep` sem chave de abate) |
| C9 | Falas vanilla em dobro | API/J | A IA vanilla já fala sozinha (fato, `D-97`). Uma fala do mod em cima de uma vanilla soa duplicada. Pausar a vanilla é mexer no vanilla. Padrão proposto: não mexer; o mod só fala o que a vanilla não fala (setor, apoio, comando, eventos) |

## D. Eventos aleatórios (ATM-03)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| D1 | Quais eventos entram | J/U | Os cinco da especificação. Viabilidade: comboio (motorizado existe, estrada não: S29); bombardeio (ART-04 ou a barragem da `D-118`); helicóptero aliado abatido (destroço criado já no chão e tripulação pelo orçamento, sem voo); atirador de elite (função excluída do catálogo, ponto alto por amostragem de terreno com traçado no orçamento do diretor); contra-ataque (onda dirigida da ESC-05). **[U]** quais ligar. Padrão proposto: os cinco, cada um com chave |
| D2 | Frequência | U/J | Mínimo de 4 min entre eventos (especificação); primeiro evento depois de X min; só em `RUNNING`, nunca em `DECIDED`; nenhum com o jogador numa tela; sorteio ponderado sem repetir o último. Padrão proposto: `events.intervalSec = 240`, primeiro aos 300 s, pesos iguais |
| D3 | Teto de IA (`D-34`) | J | Comboio, tripulação abatida, atirador e contra-ataque criam IA. Pelo `AllowedSquadSize` com modo próprio (`EVENT`) ou pelo `DIRECTOR`? Reserva por dono `EVT` (`D-112`). Sem vaga, o evento não acontece e tenta outro depois (log). Nenhum evento fura o teto |
| D4 | Recompensas e escala | J/U | Especificação: 150, 200, 75 e 100 PR. Pela `D-41`/`D-106` (×10 para ganhos que não são abate): 1.500, 2.000, 750, 1.000. Os abates dentro do evento já pagam pela REQ-01 (veículo 400, infantaria 100): a recompensa do evento é bônus somado. Motivo novo `ARC_EPointsReason.EVENT` |
| D5 | §1.4 nas recompensas | J | "+1.500 PR · Comboio destruído" logo depois da explosão do último veículo e "+750 PR" logo depois de matar o atirador são confirmações de abate (`D-111`). Opções: (a) aviso só depois de um atraso e de "sem ameaça" (molde da `D-137`); (b) pagar sem aviso (saldo no F6); (c) comboio e atirador pagam só no fim do evento por tempo, sem dizer o porquê. Padrão proposto: (a) para comboio, (b) para atirador |
| D6 | Anúncio e mapa | J/U | "Todo evento é anunciado no rádio e marcado no mapa" (exceto o atirador até o primeiro disparo, detectado pelo `GetOnWeaponFired` da arma dele, apêndice A §16). Mapa: camada própria (9420?) ou a `ARC_AirMap` (9410), filtrando o minimapa do A3MiniMap. Marcador arredondado, que não segue o alvo exato nem reage a morte (§1.4) |
| D7 | Bombardeio | J/U | Sobre "setor aliado", com aviso de 10 s. Nunca em cima do jogador que o inimigo não viu (regra da ART-04)? Com ART-04 ligado, os dois somam? Padrão proposto: usa o mecanismo da barragem sem IA (`D-118`), alvo = setor aliado a mais de 150 m do jogador, aviso de 10 s; desligado se a S16 reprovar |
| D8 | Helicóptero abatido e resgate | J/API | Destroço [API: prefab destruído ou `SetHealth(0)` já no chão sem explosão], 2 tripulantes vivos (caídos, se a Fase 3 existir), escolta até um setor aliado. Como "escolta" se mede: tripulante a até 50 m de um setor aliado com o jogador perto? Tripulante entra no esquadrão do jogador? Recompensa 2.000 |
| D9 | Contra-ataque | J | Dispara quando um setor muda para o lado do jogador com o jogador presente (`m_OnSectorOwnerChanged` com a bandeira de presença, Fase 4); ondas extras concentradas nele; "resiste 3 min" = continua aliado depois de 180 s. Sem o `FRT`, o evento some |
| D10 | Eventos e garantia de contato (ESC-05) | J | Um evento conta como contato? O diretor desvia esquadrões para o evento? Padrão proposto: não muda o planejador; o evento só cria o que é dele |

## E. Perfil persistente (PRG-01)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| E1 | Arquivo e segurança | J/API | `$profile:ArcadeSkirmish/profile.json` (`01` §9.1). Mesmo algoritmo de carga (fato), com `version` e migração. Corrompido: a especificação manda recriar e avisar (RNF-09), mas perder XP em silêncio é ruim: manter a cópia `.corrupt.json` e mais uma cópia `profile.bak.json` da última gravação boa? Gravação por arquivo temporário e troca [API: `FileIO` copiar, apagar, renomear] |
| E2 | Quando gravar | J | Fim da escaramuça (`EndSkirmish`), `DECIDED`, fim do jogo (`OnGameEnd`), e a cada N min durante a partida (queda do jogo perde no máximo N min). Nunca a cada tick. Padrão proposto: fim e a cada 5 min |
| E3 | Estatísticas | J/U | Abates por arma e por tipo de alvo (`m_OnKillCredited` não traz a arma: ler do `Instigator` [API] ou acrescentar ao crédito, o que muda um evento da Fase 3), mortes, setores capturados, tempo de voo (`GetFlightSeconds`), missões aéreas, resgates, escaramuças vencidas (`m_OnSkirmishDecided`). Cada uma com sua fonte e o comportamento sem ela |
| E4 | §1.4 e onde mostrar | J/U | §1.4 proíbe "lista de abates na tela"; a `D-111` tira os abates da tela de resultado. Opções: (a) estatísticas de abate só numa página "Perfil" fora do combate (aberta pelo F10, com a escaramuça parada ou não); (b) sem número de abates em lugar nenhum (desvio da PRG-01); (c) mostrar também na tela de resultado. Padrão proposto: (a), e a tela de resultado mostra só XP ganho, nível e medalhas novas |
| E5 | Fontes de XP | J/U | (a) o XP segue os PR ganhos (todo `m_OnPointsChanged` positivo, inclusive abate, × fator da dificuldade): simples, mas sem `REQ` não há XP; (b) tabela própria por evento (abate, setor, resgate, missão, vitória, tempo vivo); (c) as duas. Nunca aviso de XP por abate (§1.4). Padrão proposto: (b), com valores iguais aos da REQ-01 sem o ×10, e XP só mostrado no fim ou no F6 |
| E6 | Níveis e curva | U | Quantos níveis e quanto XP por nível. Padrão proposto: 30 níveis, nível n pede `1.000 × n` XP (uma escaramuça média de 30 min dá ~1 nível no começo) |
| E7 | Desbloqueios | U/J/API | "Kits extras na loja", "variações de camuflagem" e "opções cosméticas", sem vantagem decisiva. As seis funções já têm kit (fato). Opções: (a) variantes de kit (outra arma da mesma função e da mesma facção, por exemplo carabina no lugar do fuzil); (b) camuflagem = trocar a roupa do corpo atual por outra da facção [API], o que conflita com a troca de corpo (cada corpo novo?) e com a `D-116` (o kit não mexe na roupa); (c) cosméticos de interface (cor da retícula do mod, título no perfil). **[U]** a tabela. Padrão proposto: (a) e (c); (b) só se a S28/E0 provar troca de roupa barata, aplicada a cada posse |
| E8 | Medalhas | U/J | Lista final "com aprovação da direção criativa" (especificação): vai ao usuário. Medalha "10 abates numa vida" anunciada na hora confirma o 10º abate (§1.4): medalhas só aparecem no fim da escaramuça ou na página de perfil. Padrão proposto: 8 medalhas (as 4 da especificação mais "Primeira vitória", "Resgatar 10 aliados", "1 hora de voo", "Vencer no Difícil"), avisadas só no fim |
| E9 | Zerar o perfil | U/J | Confirmação dupla (especificação). Onde: botão na página de perfil, duas confirmações com 3 s entre elas. Zera XP, nível, medalhas, estatísticas e desbloqueios; não zera assistências nem última configuração (fato: ficam no `settings.json`). Cópia de segurança antes de zerar? |
| E10 | Perfil e conteúdo de mods | J | Estatísticas por arma guardam o nome do prefab; um mod removido deixa nomes órfãos (só exibir o que existe). Desbloqueio de variante de kit que não existe na facção escolhida: some da loja com log |

## F. Modos de jogo (PRG-02)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| F1 | Quais modos e em que fase | U/J | Livre (P0, já é o atual), conquista (P1), sobrevivência (P2), caça ao oficial (P2). Padrão proposto: livre e conquista na Fase 6; sobrevivência na 6.1; caça ao oficial simplificada na 6.1 ou fora (F5) |
| F2 | Como o modo chega aos módulos | J | `setup.gameMode` já chega no `OnSkirmishStart` (fato). Opções: cada módulo lê o modo (`if` espalhado); ou um objeto de regras (`ARC_ModeRules`) montado no `StartSkirmish`, com campos (linha inicial, condição de vitória, ondas, frente ligada) que `ESC` e `FRT` leem. Padrão proposto: o objeto de regras, no core |
| F3 | Livre × fim da Fase 4 | J | A livre "não tem fim obrigatório", mas a FRT-05 decide quando um lado fica sem setores (`D-111`). Confirmar que a livre continua igual à Fase 4 (resultado com "Recomeçar" e "Contraofensiva") |
| F4 | Conquista | J/U | Começa com o jogador controlando 1 setor (a grade da FRT-01 hoje divide ao meio); vence ao capturar 100%; "ondas inimigas crescem conforme o progresso" = intervalo de onda menor ou esquadrão maior com a fração capturada, sempre dentro do teto. Sem contraofensiva no fim? **[U]** quanto crescem. Padrão proposto: setor inicial = o do ponto de surgimento aliado; intervalo de onda inimiga × (1 − 0,5 × fração capturada) |
| F5 | Sobrevivência | J/U | "Defender um setor contra ondas cada vez maiores; placar = ondas sobrevividas; sem linha de frente." O diretor hoje surge nos setores próprios (fato): com o `FRT` desligado, quem é dono do quê? Onda = conjunto de esquadrões inimigos; termina quando todos morrem ou depois de X min? "Cada vez maiores" esbarra no teto (`D-34`): cresce até o teto e depois só o intervalo diminui. Perde quando o setor cai? O placar vai para o perfil (recorde). Tela de resultado com ondas, sem abates |
| F6 | Caça ao oficial | J/U/API | Oficial = líder com escolta pelo orçamento, num setor aleatório. Pistas: "interrogatório de inimigos caídos" (ação nova sobre o inimigo caído da Fase 3: a `ARC_InfAct` hoje reanima aliado) e "documentos" (item no chão [API]). "Capturar" não tem mecânica vanilla [API]. §1.4: a área de busca que encolhe a cada pista não pode encolher por abate. Opções: (a) completo; (b) simplificado: a área encolhe com o tempo e com pistas de documento, vitória só por eliminar; (c) fora da Fase 6. Padrão proposto: (b) na 6.1 |
| F7 | "Aleatório" e o modo | U | A ESC-01 manda sortear todos os campos. Sortear modo e dificuldade surpreende quem só queria outro lugar. Padrão proposto: o "Aleatório" não mexe em modo nem em dificuldade (desvio registrado) |
| F8 | Modo e assistências / eventos | J | Eventos aleatórios em todos os modos? Na sobrevivência, só o contra-ataque e o bombardeio? A AER-11 na conquista? Tabela modo × módulo |

## G. Dificuldade (PRG-03)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| G1 | Precisão e reação da IA inimiga | API/J | A tabela pede porcentagens (60/80/100% e +50/+20/0%). A API deve ter níveis discretos (`EAISkill`) e talvez um fator de percepção [API]. Opções: (a) mapear para os níveis (Fácil = novato, Normal = regular, Difícil = padrão do jogo); (b) fator contínuo, se existir; (c) só a percepção (reação). A S27 mede o efeito. Aplicada no nascimento, só ao inimigo, por `ARC_SquadFactory` (todos os soldados nascem ali, fato), inclusive guarnição e tripulação de apoio inimigas |
| G2 | Dano no jogador e tempo de caído | J | `wounds.playerDamageScale` e `WND.GetDownedTime(isPlayer)` (Fase 3, `D-99`). O tempo de caído da tabela é do jogador, da IA ou dos dois? Padrão proposto: só do jogador |
| G3 | PR e XP | J | `req.earnMultiplier` (Fase 4) e o fator de XP da PRG-01. Sem `REQ`, a linha de PR fica sem efeito |
| G4 | Preset × config | J | Os valores da Fase 3 e da Fase 4 estão no `config.json`. Opções: (a) o preset **substitui** as chaves na partida (o que o usuário editou no `config.json` some na Fácil e na Difícil); (b) o preset **multiplica** a chave do config (Normal = 1,0 em tudo; o config continua valendo); (c) "Personalizado" = valores do config, e os três presets são fixos. Padrão proposto: (b) para dano, caído, PR e XP; os presets ficam em `difficulty.easy/normal/hard` no config |
| G5 | Normal × fases já testadas | J/U | Normal da especificação = dano de 80% e IA a 80%, mas as Fases 3 a 5 são calibradas com 1,0 (fato). Opções: (a) padrão "Normal" como na especificação; (b) padrão "Normal" com 100% de dano e IA vanilla, e Fácil/Difícil em volta dele (desvio da tabela). **[U]** |
| G6 | Personalizado | U/J | "Todas as opções também podem ser ajustadas individualmente." Opções: (a) linhas novas na tela F10 (seis parâmetros); (b) só no `config.json` (`difficulty.custom`); (c) uma página própria. Padrão proposto: (b), com a linha "Personalizado" na F10 lendo o config |
| G7 | Mudar no meio da partida | J | A dificuldade vale na partida inteira e só muda no recomeço (a IA já nascida guarda a habilidade). O F11 não mostra dificuldade |
| G8 | Aliados | J/U | A IA aliada fica com a habilidade vanilla em qualquer dificuldade? Padrão proposto: sim (a tabela fala só da inimiga) |
| G9 | Dono da dificuldade | J | No `PRG` (que pode ser desligado) ou um serviço do core que sempre existe (com `PRG` desligado, vale a Normal)? Ligado a A5 |

## H. Inserção por helicóptero (AER-11)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| H1 | Quem pilota | J/API | `D-113`: piloto da IA vanilla se a S18 passar; senão, a sessão destacada do `AER` (`D-114`), que hoje é "sem o jogador a bordo". Opções: (a) só com a S18 aprovada (sem ela, a AER-11 fica indisponível); (b) estender a sessão destacada a "jogador passageiro numa aeronave de apoio", com o portão do `PHYSICS`; (c) os dois, por chave `insertion.pilot = "AUTO"`. Pousar com precisão perto do jogador e de novo no destino é mais exigente que orbitar (o que a S18 mede); acrescentar pouso à prova |
| H2 | A aeronave é "do jogador"? | J | A de inserção é de apoio (`D-113`), mas o jogador embarca, e o registro da Fase 5 registra as que o jogador embarcou (`D-126`). Ela recebe dano simplificado, faixas, descida controlada e despistador (`ARC_AircraftContext`)? Y/U no assento de passageiro com piloto de IA (fato: hoje sem sessão)? Padrão proposto: não entra no registro (dano vanilla) e nenhuma tecla do voo age nela |
| H3 | Pedido | J/U | Pelo F6 (categoria nova do fornecedor da REQ, `D-120`), com jogador em setor aliado e nenhum inimigo a 200 m (especificação). Sem `REQ`: pela roda T, no submenu "Apoios"? Custo padrão 0 e recarga de 180 s (especificação). Um por vez |
| H4 | Destino | J/U/API | "O jogador escolhe o destino no mapa" depende da S6 e do `ARC_MapPick`. Escolher ao pedir ou já a bordo? Sem a S6: destino = marcador do mapa colocado pelo jogador (o `ARC_MapMarkers.GetPlayerMarker` já existe, `World/ARC_MapMarkers.c:10-20`), como o centro da ESC-01. Destino válido: em terra, dentro da área (ou até X m fora?) |
| H5 | Embarque | J/API | O helicóptero nasce atrás da linha fora da vista, voa até o ponto livre mais próximo do jogador e pousa; o esquadrão do jogador embarca pela ordem de embarque que já existe (fato) [API: assentos de carga de helicóptero para a IA]; decola quando todos a bordo ou depois de 45 s (quem ficou, ficou). Capacidade menor que o esquadrão? |
| H6 | Rota e aviso | J | "Evita sobrevoar setores inimigos quando houver rota alternativa": caminho pela grade de setores (busca em largura sobre setores aliados e disputados), em pontos de passagem [API: waypoints de helicóptero da S18]. "Avisa se a zona de pouso estiver sob fogo": inimigo visto a até 150 m do ponto pela percepção → fala no rádio (ATM-02) e o jogador pode trocar o destino? |
| H7 | Desembarque | J/API/U | Corda só com animação no conteúdo (S30); senão, pouso rápido com no máximo 5 s no chão: o jogador desce sozinho (o esquadrão segue a ordem de desembarque) e o helicóptero decola mesmo com gente a bordo? **[U]** o jogador desce por tecla ou sozinho. Depois: volta para trás da linha e some fora da vista; tripulação sai do orçamento |
| H8 | Teto e tripulação (`D-34`) | J | Piloto (se IA) e copiloto pelo `AllowedSquadSize` com reserva do dono (`INS`?), como o helicóptero de apoio da `fase-4-1/E5`; sem vaga, o pedido é recusado e não gasta recarga |
| H9 | Abatido | J | O helicóptero de inserção derrubado com o jogador dentro: dano vanilla (H2), o jogador sai ou morre como no vanilla; a recarga conta |
| H10 | Reaproveitamento | J | A `fase-4-1/E5` já cria um helicóptero de apoio com tripulação, voo, partida e limpeza. A AER-11 reusa a mesma classe (`ARC_Support`/helicóptero) com outro roteiro, ou tem a sua? Evitar dois códigos de "helicóptero de IA" |

## I. Controle (gamepad)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| I1 | Entra ou não | U | `D-14`: "só na Fase 6", "se o usuário passar a usar controle"; hoje ele não usa. Opções: (a) fora, desvio registrado da §5 (as rodas só com mouse), reaberto se o usuário pedir; (b) mínimo: roda T e painéis (setas, Enter, Backspace) com o controle, sem voo; (c) completo, inclusive o voo (ações `ARC_Aer*` no analógico). Padrão proposto: (a) |
| I2 | Se entrar | API/J | Nomes das entradas de controle no `.conf` vanilla (P17); analógico direito para a roda (`IndexFromAngle`, fato); conflitos com o vanilla; o voo nunca lê o cíclico vanilla (regra da Fase 2), então o voo no controle seria `ARC_Aer*` no analógico |

## J. Interface, teclas, desempenho, configuração e evidência

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| J1 | Página de perfil | J/U | Uma `ARC_Page` nova no `ARC_PanelMenu`, aberta por um botão na tela F10 (sem tecla nova). Mostra nível, barra de XP, medalhas, desbloqueios e estatísticas (E4) e o "Zerar" (E9) |
| J2 | Tela F10 | J | Modo e dificuldade passam a ter setas (fato: hoje desligadas); "Personalizado" (G6); textos `setup.difficulty_soon` saem. A tela continua na mesma página |
| J3 | Tela de resultado | J | `ARC_ResultPage` (Fase 4) ganha XP ganho, nível, medalhas novas e, na sobrevivência, ondas. Nada de abates (`D-111`) |
| J4 | F11 | J | `dynamicMusic` e `radioSubtitles` passam ao valor vigente de `ARC_Version.CURRENT_PHASE` quando a etapa entra (molde da `D-136`); volume da música (B6) é linha nova? |
| J5 | Teclas | J | Meta: nenhuma tecla nova (perfil por botão, inserção pelo F6 e pelo mapa, rádio sem tecla). Se a H7 pedir "descer agora", qual contexto? Atualizar o mapa da `01` §10 |
| J6 | Camadas de tela | J | Legendas no `Notify` (9600); eventos no mapa (9420 nova ou a 9410 da `ARC_AirMap`); nenhuma camada de HUD nova prevista |
| J7 | Desempenho | J | `ATM` a 0,25 s (fila) e 1 s (nota da música); `EVT` a 1 s; `PRG` a 2 s; perfil gravado fora do tick (E2); nenhum traçado por quadro (`01` §13); o atirador de elite gasta traçados do orçamento do diretor. `costMs` no `Summary` por minuto |
| J8 | Configuração | J | Blocos novos: `atm.music` (volume, limiares, janela, histerese), `atm.radio` (fila, descarte, classes ligadas, raio do "aliado caído"), `events` (intervalo, primeiro, pesos, recompensas), `profile` (curva, autosave), `difficulty` (`easy`, `normal`, `hard`, `custom`), `modes` (conquista, sobrevivência), `insertion` (custo, recarga, raios, piloto); `modules.atm/evt/...` e `logging.*`. Faixas no `Validate()`. Nenhuma chave nova em `ARC_Assists` além do volume? |
| J9 | Log | J | `[ARC][ATM] Music level=<n> score=<n> reason=`, `Radio say prio= key= voice=<b> dropped=`; `[ARC][EVT] Event start/end type= result=`; `[ARC][PRG] Profile load/save xp= level= medals=`, `Difficulty applied preset= aiSkill=`; `[ARC][INS] ...`; `Summary` por minuto com `costMs`; seções no `tools/log.sh` (`D-87`) |
| J10 | Presets e casos raros | J | Sessão livre de 10 min (`D-87`): `F6-E0`, `F6-musica` (limiares baixos), `F6-radio` (todas as classes), `F6-eventos` (intervalo de 60 s, primeiro aos 30 s), `F6-perfil` (perfil de teste em outro arquivo, para não sujar o do usuário), `F6-conquista`, `F6-insercao`; `RNF05-sem-atm`, `RNF05-sem-evt`, `RNF05-sem-prg` |
| J11 | Quadros "Critério → evidência no log" | J | Um por etapa, como nas Fases 3 a 5.1, incluindo: troca de música no máximo a cada 15 s e fade ≥ 4 s; descarte da fila com mais de 5 s; nenhuma fala, aviso, medalha ou XP disparado por abate (`grep`); perfil corrompido recriado com cópia (RNF-09) |
| J12 | Fim do roteiro | J | É a última fase: atualizar o `03` (Fase 6 detalhada), o `README` (mapa dos documentos), o guia (fila e ramos), o `CLAUDE.md` e a `01` (módulos, eventos, teclas, camadas). Registrar o que fica fora de todas as fases (por exemplo Q5, controle, falas gravadas) |

## K. Questões de gosto previstas (padrões propostos)

Resumo das linhas **[U]** acima, para a sabatina conferir e numerar a partir da `QT-63`. Cada uma sai com padrão em uso; a resposta do usuário só troca valor, tecla ou lista.

| Linha | Assunto | Padrão proposto |
|---|---|---|
| B1 | Fonte e estilo da música | Trilha do próprio Reforger, faixas que a S25 achar; arquivos seus só se você os fornecer |
| B5 | Música nas telas | "Exploração" com painel aberto; silêncio na tela de troca |
| B6 | Volume da música | 0,6, no F11 e no `config.json`; o volume de música do jogo também vale |
| C1 | Voz do rádio | Falas que o jogo já tem, onde couberem; texto com bipe no resto; nenhuma voz gerada |
| C2 | Quanto o rádio fala | Todos os eventos; "aliado caído" só do seu esquadrão e a até 300 m |
| C6 | Legendas desligadas | Escondem só o texto das falas com voz; avisos sem voz continuam |
| C7 | Quem fala | Soldado do seu esquadrão (contato, comando); "QG" (setor, eventos) |
| D1 | Eventos ligados | Os cinco, cada um com chave |
| D2 | Frequência dos eventos | Um a cada 4 min, o primeiro aos 5 min |
| D4 | Recompensa dos eventos | 1.500, 2.000, 750 e 1.000 PR (escala da `D-41`) |
| D6 | Marca dos eventos | Mapa, arredondada; atirador só depois do primeiro tiro |
| D7 | Bombardeio | Setor aliado a mais de 150 m de você, aviso de 10 s |
| E4 | Estatísticas de abate | Só na página de perfil, fora da tela de resultado |
| E5 | De onde vem o XP | Tabela própria (abate, setor, resgate, missão, vitória), sem aviso na hora |
| E6 | Curva de níveis | 30 níveis; nível n pede 1.000 × n XP |
| E7 | Desbloqueios | Variantes de arma nos kits e cosméticos de interface; camuflagem só se a prova permitir |
| E8 | Medalhas | 8 medalhas (as 4 da especificação + 4), avisadas só no fim |
| E9 | Zerar o perfil | Botão na página de perfil, duas confirmações; assistências ficam |
| F1 | Modos | Livre e conquista na Fase 6; sobrevivência e caça simplificada na 6.1 |
| F4 | Conquista | Começa no setor do surgimento aliado; ondas inimigas aceleram até 2× |
| F5 | Sobrevivência | Ondas crescem até o teto, depois só aceleram; perde se o setor cair |
| F6 | Caça ao oficial | Simplificada: área encolhe com o tempo e com documentos; vitória só por eliminar |
| F7 | Botão "Aleatório" | Não muda modo nem dificuldade |
| G5 | Dificuldade padrão | "Normal" da especificação (dano 80%, IA a 80%) |
| G6 | Dificuldade personalizada | Valores no `config.json`, linha "Personalizado" na F10 |
| G8 | Aliados e dificuldade | IA aliada sempre com a habilidade do jogo |
| H3 | Pedido da inserção | F6, grátis, recarga de 180 s, um por vez |
| H4 | Destino da inserção | Clique no mapa (com a S6); sem ela, o seu marcador do mapa |
| H7 | Desembarque | Pouso rápido de até 5 s; você desce sozinho por tecla vanilla; o helicóptero vai embora |
| I1 | Controle (gamepad) | Fora; reabre se você passar a usar controle |
| J1 | Página de perfil | Botão "Perfil" na tela F10, sem tecla nova |
