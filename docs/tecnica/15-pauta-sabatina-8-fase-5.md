# 15 — Pauta da sabatina 8: Fase 5, aeronaves completas (14/12/2026)

Esta pauta **não é o relatório** da sabatina 8: reúne as dúvidas que a sabatina deve responder para detalhar a Fase 5 (AER-05, AER-06, AER-08, AER-09 e AER-10). Depois da sabatina, as respostas viram decisões (`D-121` em diante), riscos (`R-85` em diante) e questões (`QT-53` em diante) em `02-decisoes-riscos-questoes.md`, um relatório no formato dos anteriores e a pasta `fase-5/`.

## Pedido do usuário (13 e 14/12/2026)

É a continuação do pedido registrado nas pautas 6 e 7 ([`11-pauta-sabatina-6-fase-3.md`](11-pauta-sabatina-6-fase-3.md), [`13-pauta-sabatina-7-fase-4.md`](13-pauta-sabatina-7-fase-4.md)): "seguir com o refinamento das funcionalidades que ainda não foram refinadas", refinar o máximo possível, atualizar o GitHub a cada parte e deixar tudo pronto para o agente implementador assíncrono, que roda no PC do usuário (o usuário liga o computador, pede que ele implemente e compile o que já está refinado e testa jogando, sem roteiro). Com as Fases 4 e 4.1 detalhadas, a próxima fase sem detalhamento é a 5.

Consequência para o processo (igual às sabatinas 6 e 7, `D-87`): **as questões de gosto continuam indo ao usuário**, mas cada uma ganha um **padrão proposto** escrito nas etapas. O implementador usa o padrão enquanto a resposta não chega; a resposta só troca valores ou teclas, sem mudar a arquitetura.

## Fatos levantados antes da sabatina

Código lido no ramo `fase-5`, que hoje é igual ao `fase-4-1` (mesmo commit `352aa18`: só documentação nova desde o `fase-2-1`). Caminhos relativos a `ArcadeSkirmish/scripts/Game/ARC/`. O ambiente desta pauta **não tem** o índice vanilla (`tools/vanilla.py`), a documentação local nem o `resourceDatabase.rdb` do jogo (`python tools/rdb_lookup.py` responde "no resourceDatabase.rdb found"): toda API fora do apêndice A fica marcada [API].

**Estado das fases e o que existe só no papel**

- **Só a Fase 2 tem código de voo** (E1–E6, `D-70`), sem aprovação e com a tabela de decisão da `fase-2/E0` ainda vazia. Os campos de escolha da E0 estão no `config.json` com os padrões preferidos: `flight.actuator = "STICK"`, `autopilotActuator = "PHYSICS"`, `touchHook = true` (`Config/ARC_CfgFlight.c:95-104`).
- **Nada das Fases 2.1, 3, 4 e 4.1 está no código.** Não existem `ARC_AerWeapons` nem o árbitro de intenções da `D-76` (2.1), `ARC_KillCredit`, `MRK`, `WND`, `BHV` (3), `REQ`, carteira, `ARC_EPointsReason`, `ARC_VehicleClass`, a busca de helipontos da S14(e) (4), `ARC_MapPick`, a fumaça da S17, o helicóptero de apoio (4.1) nem a sessão destacada da `D-114` (`grep` sem resultado no `scripts/`). O `ARC_Events` só tem os eventos da Fase 1 e o `m_OnFireSupportKill` (`Core/ARC_Events.c:37-49`).
- **Portão de fases:** detalhar a Fase 5 agora seria a **quarta exceção** (depois da `D-50`, da `D-86` e da `D-102`). O roteiro manda verificar a Q2 "no início da fase" (`03-roteiro-de-fases.md:133`; `02` Q2, linha 226).
- **O `GUIA-IMPLEMENTADOR.md` diz hoje "Fases 5 e 6: ainda não refinadas, não implemente nada delas"** (fila, item 13) e lista a cadeia de ramos `... ← fase-4-1 ← (fase-5, fase-6, quando existirem)` (seção 2).

**Gancho de dano de veículo (AER-05) e o da Fase 2**

- **Já existe um `modded class SCR_VehicleDamageManagerComponent`**, com um único método: `ProcessCollision` chama a sonda, depois `ARC_FlightModule.StaticBeforeCollision` e só então o `super` (`Core/ARC_Hooks.c:54-64`). A `01-arquitetura.md` §4.1 diz que "é a mesma classe que a AER-05 vai usar na Fase 5" e que ela não toca no caminho de destruição (`D-49`, `D-89`).
- **A tolerância a toques vale só para a aeronave da sessão**, só com `flight.touchHook`, `touchToleranceMs > 0` (padrão 5 m/s) e a assistência `assistedLanding`; ela zera `collision.m_fDamageShare` antes do `super` (`Flight/ARC_FlightModule.c:897-915`; `Config/ARC_CfgFlight.c:137`). Sem sessão (todas as assistências de voo desligadas), não há tolerância.
- **Também há um `modded SCR_CharacterControllerComponent`** da Fase 2, que só escreve se a E0 escolher o personagem (`Core/ARC_Hooks.c:42-51`). A Fase 3 acrescenta um terceiro, de dano de personagem (`D-90`), com o padrão "passagem direta com bandeira estática e restauração do vanilla no fim".
- **As chaves de assistência da Fase 5 já existem e não têm efeito:** `simplifiedHeliDamage` e `autorotation`, ambas `true` (`Config/ARC_Settings.c:53-54`), já aparecem e mudam no F11 (`UI/ARC_AssistsPage.c:34-35`, `:186-187`, `:217-219`). A PRG-04 não lista chave para AER-08, AER-09 nem AER-10 (especificação, lista da PRG-04).

**Dano, motor e rotor no voo da Fase 2**

- **A telemetria já lê motor e rotor:** `EngineIsOn()`, `RotorGetRPM(0)` e `RotorGetState(i) != RotorState.DESTROYED` para todos os rotores (`Flight/ARC_HeliTelemetry.c:98-116`).
- **Os dois atuadores não fazem nada sem motor ou com rotor destruído:** o manche zera os eixos (`Flight/ARC_HeliActuator.c:154-155`) e a física direta retorna (`:325`). O HUD troca o modo por "Sem potência" (`Flight/ARC_FlightModule.c:761-762`). Hoje, uma falha de motor deixa a aeronave cair no voo vanilla.
- **Conflito com a AER-05/AER-06:** no piloto automático (jogador fora do assento do piloto), `KeepEngineRunning` religa o motor com `ForceStartEngine()` sempre que ele está desligado e o rotor não está destruído, e põe `SetThrottle(1)` (`Flight/ARC_FlightModule.c:325-330`, `:400-410`). Um motor que a AER-05 desligar a 0% seria religado na hora.
- **A escala de força do rotor já é usada** (`RotorSetForceScaleState(0, cfg.rotorForceScale)` no atuador de física, desfeita ao soltar; `Flight/ARC_HeliActuator.c:315-318`, `:368-369`). É a candidata natural para a perda de 20% e 50% de potência da AER-05 [API: efeito real sobre a sustentação com o manche].
- **O alarme da AER-03 já usa a vida vanilla:** com o jogador fora do assento do piloto, rotor destruído, `GetHealthScaled() < flight.criticalHealth` (0,5) ou queda de 20 m em 3 s disparam "DANO CRÍTICO! Aperte Y para voltar aos controles", a 2 Hz (`Flight/ARC_FlightModule.c:709-735`; `Config/ARC_CfgFlight.c:131`; `Core/ARC_LocTable.c:214`). O limite de 0,5 é o mesmo da faixa amarela da AER-05.
- **Aeronave destruída solta a sessão** (`Release("destroyed")`, `Flight/ARC_FlightModule.c:200-205`); uma aeronave inutilizada depois de uma descida controlada não é "destruída".
- **O tick do `AER` sai cedo sem assistência de voo:** `AnyAssist` olha só `flightCamera`, `flightLocks`, `orbitAutopilot` e `assistedLanding` (`Flight/ARC_FlightModule.c:124-126`) e, sem nenhuma delas, solta a sessão e retorna (`:211-215`), antes de qualquer HUD. O precedente para código que precisa rodar mesmo assim é a `D-77` (armas da 2.1 "depois do teste de escopo e antes do teste `AnyAssist`").
- **Fora da escaramuça, o `AER` só age com `flight.scope = "ANYWHERE"`** (`Flight/ARC_FlightModule.c:130-136`; `D-48`).
- **Modos do guia hoje:** `NONE`, `MANUAL`, `ALT_LOCK`, `HOVER_LOCK`, `LANDING`, `AUTOLAND`, `ORBIT`, `LEVEL`, `ATTACK` (`Flight/ARC_FlightGuidance.c:8-19`); não há modo de descida sem motor. O pouso automático já tem busca de ponto livre e plano em até 100 m (`ARC_LandingZoneFinder`, 5 Hz, `Flight/ARC_FlightModule.c:627-636`, `:661-682`) e o evento de toque com a velocidade vertical (`Flight/ARC_FlightGuidance.c:648-661`).

**HUD e som**

- **O HUD do voo é por código, camada 9500**, criado ao entrar no piloto (ou no piloto automático) e apagado ao sair (`Flight/ARC_FlightHud.c:1-6`, `:25`). A fonte do jogo não tem "◯" (`:39`). A camada 10000 é a do HUD herdado (loja e retícula, `Legacy/ARC_HudModule.c:4`, `:80`).
- **O único som que o mod toca é `SCR_SoundEvent.ACTION_FAILED`**, no máximo a cada 2 s, usado em todos os avisos do voo (`Flight/ARC_FlightHud.c:266-274`). A AER-05 pede "alerta sonoro" e a AER-08 pede **dois sons diferentes** (travamento e disparo) [API: outros `SCR_SoundEvent` ou som próprio].

**Rearme e reparo (AER-10)**

- **O conserto do `CLD_RIS` não foi portado (`D-44`):** "F9 conserta e abastece o veículo atual ou o mais próximo", código em `CLD_RIS.c:1299-1355` (`QueryVehicle`, `RepairVehicle`), custo 150 (`fase-1/EM-migracao-cld-ris.md:56`, `:141`, `:306`). É o único código de conserto e abastecimento que se sabe compilar nesta versão. F9 (`ARC_LegRepair`) continua **reservada** à função herdada (`01-arquitetura.md` §10; `00` §10).
- **A recarga da torre do `VEH` já move munição entre carregadores** (`MagazineComponent.SetAmmoCount`, `GetMaxAmmoCount`, mesmo carregador por tipo; `Legacy/ARC_VehicleModule.c:256-298`): caminho provado para os carregadores das metralhadoras de porta. Casulos de foguetes e combustível não têm caminho provado [API].
- **A loja herdada vende helicópteros de graça** em qualquer lugar, a 18 m à frente do jogador, sem restrição (`Legacy/ARC_ShopModule.c:223-271`), incluindo UH-1H e Mi-8 armados e o "Mi-8MTT-A (RHS)" (`Legacy/ARC_LegacyCatalog.c:43-49`), além dos caminhões "Ural munição" e "Ural reparo" (`:23-24`). Por isso a Fase 2 disse que a AER-10 "a loja herdada já cobre em parte" (`fase-2/00-visao-geral.md:28`). Na escaramuça com a REQ, helicóptero passa a custar 1.500/3.000 (`D-107`).
- **A §1.4 proíbe "mudanças em veículos terrestres (física, reparo, fumaça, câmera, alertas de ameaça)"** (especificação, linha 50): o rearme, o dano simplificado e o alerta valem só para aeronaves.
- **"Helipontos e bases aliadas"**: a escaramuça não tem base. A Fase 4 prevê achar helipontos por `HelipadComponent` a até 1.500 m e, sem heliponto, pôr a aeronave comprada no "fundo aliado" a ≥ 300 m da frente (`fase-4/E6-loja-de-requisicao.md:133-134`; `fase-4/00-visao-geral.md:215`), ambos dependentes da S14(e), ainda não rodada.

**Conteúdo: antiaéreo, helicópteros e serviços (AER-08, Q2)**

- **O `ARC_ContentCatalog` lê só os catálogos `CHARACTER` e `VEHICLE` da facção** (`Content/ARC_ContentCatalog.c:130`, `:143`) e guarda funções de personagem e transportes terrestres (`:7-18`); o ART lê `WEAPONS_TRIPOD` (`Support/ARC_FireSupportModule.c:199`). **Não há função antiaérea:** a classificação conhece líder, metralhador, antitanque, médico, fuzileiro e "outros" (`Content/ARC_ContentRules.c:62-86`). A composição do esquadrão escolhe uma função por vaga (`Content/ARC_ContentCatalog.c:83-98`).
- **Helicópteros e veículos de serviço são excluídos dos transportes** (`VEHICLE_HELICOPTER`, `TRAIT_REFUELING`, `TRAIT_REPAIRING`, `TRAIT_REARMING`; `Content/ARC_ContentRules.c:105-124`; nomes `heli`, `fuel`, `repair`, `ammo` em `:30`). O diretor nunca cria aeronave inimiga: a única ameaça aérea à aeronave do jogador é a do chão.
- **Há um despejo de catálogos para depuração** (`DumpCatalog`, `Content/ARC_ContentCatalog.c:365-378`), base possível para a verificação da Q2.
- **A Q2 tem critério objetivo:** 0 lançadores portáteis na descoberta → a AER-08 usa só armas antiaéreas montadas e registra `Warn`; só então o usuário decide sobre um mod de conteúdo (`03-roteiro-de-fases.md:133`; `02` Q2). O usuário joga com conteúdo da RHS carregado (item "Mi-8MTT-A (RHS)", `Legacy/ARC_LegacyCatalog.c:49`), mas as facções da escaramuça podem ser vanilla.

**Diretor, teto e percepção (AER-08 e AER-09)**

- **Teto de IA:** a única porta é `AllowedSquadSize` (`Director/ARC_DirectorModule.c:167-194`); a reserva externa ainda é um número só (`SetExternalReserve(int)`, `:153-157`); a Fase 4 a troca por reserva por dono (`D-112`, não está no código). Um soldado antiaéreo dentro de um esquadrão normal não cria IA nova.
- **O `ARC_Squad` não tem estado "sob fogo"**: só ordem, setor-alvo, alvo e marcas de esquadrão parado (`Director/ARC_Squad.c:6-15`, `:19-38`). A ESC-05 desvia esquadrões ou cria uma onda a 300–420 m do jogador sem contato (`Director/ARC_ContactTracker.c:1-5`).
- **Padrão provado de leitura de percepção:** o ART varre `PerceptionComponent.GetTargetsList(..., ETargetCategory.ENEMY)` com `GetTimeSinceSeen` e `GetLastSeenPosition`, com limite de membros por varredura (`Support/ARC_FireSupportModule.c:1008-1033`); o `ARC_EnemyIntel` faz o mesmo para os "V" do HUD, até 12 marcadores (`UI/ARC_EnemyIntel.c:1-20`). É a base natural para "esquadrão aliado em combate" e "deixou de estar sob ameaça".

**Missões aéreas (AER-09): pontos, marca, fumaça, mapa**

- **O pagamento já tem lugar:** `ARC_EPointsReason.MISSION` (`fase-4/E1-base.md:149`), missão aérea = 750 na escala da `D-41` (`D-106`), `Earn` com aviso opcional "+N PR · rótulo" (`fase-4/E5-pontos.md:62-74`), multiplicador `req.earnMultiplier` (`D-120`). Nada disso está no código.
- **§1.4 nas Fases 4 e 4.1:** "abate nunca gera aviso de pontos"; setor e resgate avisam (`D-111`). Uma missão cumprida "quando o alvo é eliminado" pode funcionar como confirmação de abate.
- **Fumaça:** a Fase 3 faz a IA jogar fumaça pelo vanilla (plano A `SCR_AIActivitySmokeCoverFeature`, plano B waypoint de fumaça) e dá uma granada ao líder que não tem (`fase-3/E6-ia-legivel.md:103`, `:114-115`; S11); a Fase 4.1 testa uma granada de fumaça colorida criada pelo script (`fase-4-1/E0-provas-tecnicas.md:113`, S17b). O morteiro vanilla tem munição `SMOKE` (`SCR_EAIArtilleryAmmoType`, apêndice A §16), sem uso no código.
- **Marca e mapa:** `MRK.Mark(alvo, pos, SUPPORT)` existe só no papel (`fase-3/E1-base.md:152`; `D-99`); o desenho no mapa vanilla é provado só pelo `CanvasWidget` do ART (camada 9400, `Support/ARC_FireSupportMap.c:1-6`); a Fase 4 usa a camada 9390 (`D-110`). O usuário joga com o A3MiniMap (cuidado com o modo minimapa, `UI/ARC_EnemyIntel.c:39-66`). Há um marcador no mundo de 4 s, um por vez, camada 9500 (`UI/ARC_WorldMarker.c:3-5`).
- **Rádio:** falas e rádio são da ATM-02 (Fase 6); até lá, texto pelo `ARC_Notify` (`D-97`, `D-120`).

**Aeronaves de outros donos**

- **Regra do piloto de IA (`D-113`):** nenhum soldado de IA pilota a aeronave do jogador; uma aeronave de apoio (SEQ-02, AER-11) pode ter tripulação de IA pelo orçamento. A sessão destacada (`D-114`) só existe com `PHYSICS`. A AER-05 e a AER-08 precisam dizer se valem para essas aeronaves.
- **Destroços:** o `ARC_Cleanup` apaga destroços e veículos "abandonados" registrados (`Director/ARC_Cleanup.c:32-33`); hoje só a destruição registra destroço (`Core/ARC_Core.c:586-601`, `HandleControllableDestroyed`). Uma aeronave inutilizada depois de uma descida controlada não entra em lugar nenhum.

**Especificação**

- AER-05 a AER-10: especificação, linhas 456-498. §5 prevê na tela "barra de vida da aeronave" e "alertas de míssil" (linha 676). AER-03 pede alerta sonoro e tecla de volta com dano crítico (linha 443), já feito na Fase 2.
- PRG-01 tem medalhas "Descida controlada com toda a tripulação viva" e "Cumprir 10 missões de apoio aéreo" (linha 584): a Fase 6 vai precisar de eventos da Fase 5.
- A AER-08 diz "no máximo 2 [IA antiaérea] por facção ativas ao mesmo tempo, no padrão de intensidade média"; a AER-09, "no máximo um pedido ativo por vez, com intervalo mínimo de 60 s", expira em 120 s, recompensa pela REQ-01 (75 × 10 = 750).

## Legenda

- **[U]**: gosto do jogador. Vai ao usuário mesmo que os juízes concordem; ganha um padrão proposto.
- **[J]**: técnica ou de arquitetura. Os juízes decidem.
- **[API]**: precisa de verificação (`tools/vanilla.py` e `tools/rdb_lookup.py` no PC do usuário, documentação local ou compilador) antes de virar código; a etapa escreve o procedimento e o plano B. O ambiente desta sabatina não tem o índice vanilla nem o banco de recursos do jogo.

## A. Escopo, processo e estrutura

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| A1 | Uma fase ou duas | J | A AER-05, a AER-06 e a AER-10 dependem do voo (Fase 2, 2.1); a AER-09 depende da economia e da marca (Fases 3, 4); a AER-08 depende da Q2 e do diretor. Opções: (a) uma fase só; (b) **Fase 5** (AER-05, AER-06, AER-10 e AER-08) e **Fase 5.1** (AER-09), molde da `D-102`; (c) três partes: aeronave (05, 06, 10), ameaça (08), missões (09). A (b) deixa a Fase 5 dependente só do voo e da Q2 |
| A2 | Quarta exceção ao portão | J | Molde da `D-86`/`D-102`: detalhar agora, ramo `fase-5` (criado do `fase-4-1`, já existe), E0 já (só provas passivas, com depuração), teste integrado e merge só depois das fases de que depende aprovadas. Qual portão de início para a E1: Fase 2 aprovada? `fase-2-1/E1` no código (árbitro)? Portão do `PHYSICS` só para a AER-06? Registrar como decisão e atualizar o guia (fila, item 13) |
| A3 | Dependência do código da Fase 2.1 | J | A descida controlada é um modo especial de maior prioridade que o `AUTOLAND` no árbitro da `D-76`, que não existe no código; "aeronave armada" (AER-09) e "recarregar armas" (AER-10) precisam do `ARC_AerWeapons` (2.1 E1). Opções: (a) portão duro na `fase-2-1/E1`; (b) a Fase 5 entra na cadeia de `if` atual do guia e o árbitro a adota depois (risco de reescrever); (c) só a AER-06 e a AER-09 esperam a 2.1; a AER-05 e a AER-10 não |
| A4 | Dependência das Fases 3, 4 e 4.1 | J | AER-09 paga pelo `REQ` (`fase-4/E5`), marca pelo `MRK` (`fase-3/E3`), usa a fumaça do `BHV` (`fase-3/E6`) ou da S17, e talvez o `ARC_MapPick` (`fase-4-1/E4`). AER-10 pode cobrar do `REQ` e usa os helipontos da S14(e). Molde da `D-103`: portão duro + dependências moles por etapa, com o comportamento sem a peça (sem `REQ`: missão sem pagamento; sem `MRK`: só mapa e fumaça) |
| A5 | Ordem das etapas | J | Sugestão: E0 provas → E1 base (configs, eventos, caminho fora do `AnyAssist`, HUD próprio, gancho de dano só registrando) → E2 dano simplificado (AER-05) → E3 descida controlada (AER-06) → E4 rearme e reparo (AER-10) → E5 ameaça antiaérea, alerta e despistadores (AER-08) → E6 missões (AER-09) → E7 teste integrado. A E4 vem antes da E5 porque o rearme repõe os despistadores; a AER-05 antes da AER-06 porque o 0% dispara a descida |
| A6 | Onde ficam as funcionalidades | J | AER-05, 06, 08 (lado da aeronave) e 10 no `AER` global (`D-48`), em classes novas sem tick próprio (por exemplo `Flight/ARC_HeliDamage.c`, `ARC_Autorotation.c`, `ARC_Countermeasures.c`, `ARC_RearmZone.c`)? Ou um segundo módulo global? A IA antiaérea (lado do diretor) e a AER-09 precisam do `ARC_Core`: módulo novo (por exemplo `MSN`, `ARC_AirMissionModule`, tick 1 s, depende do `ESC`, registrado depois do `SEQ`)? A ameaça antiaérea vai no `ESC`, no `MSN` ou num módulo próprio (`AAA`)? |
| A7 | Alcance: escaramuça ou `flight.scope` | J | A `D-37` diz que os requisitos valem só na escaramuça; o `AER` age fora dela com `ANYWHERE`. Dano simplificado, descida controlada, despistadores e rearme seguem o `flight.scope` (são "do voo") ou valem só na escaramuça (como a atração, `D-80`)? Sem escaramuça não há diretor, então AER-08 (IA antiaérea) e AER-09 são sempre só da escaramuça |
| A8 | Pontos de entrada | J/API | AER-05 precisa interceptar o dano da aeronave. A classe `SCR_VehicleDamageManagerComponent` já é `modded` (fato): acrescentar métodos nela muda a lista fechada da `01` §4.1 (item 6). Qual método [API]: um equivalente do `HijackDamageHandling` (o da Fase 3 é do personagem), `OnDamage`, `OnDamageStateChanged`, ou o gerenciador próprio do helicóptero, se existir (`SCR_HelicopterDamageManagerComponent`?) [API]. Molde da `D-90`: só repasse com bandeira estática, nenhuma lógica no `modded`. AER-08 e AER-10 precisam de algum `modded`? Declarar "nenhum outro" ou listar |
| A9 | Eventos novos e ganchos para a Fase 6 | J | Por exemplo `m_OnAircraftDamageBand(vehicle, band)`, `m_OnAutorotationEnded(vehicle, bool success, int crewAlive)` (medalha da PRG-01), `m_OnMissileWarning(vehicle, stage)` (rádio da ATM-02), `m_OnAirMissionStarted/Ended(type, result)` (medalha e rádio). Um escritor cada (`D-108`). Quais ficam só como gancho |
| A10 | Provas da E0 | J | Continuar a numeração: **S19 em diante** e **P15 em diante** (a 4.1 parou em S18, a 4 em P14). Sonda: nova (`ARC_AirProbe`, molde do `ARC_BattleProbe`) ou a `ARC_FlightProbe` da Fase 2, que já tem os ganchos de colisão (`Core/ARC_Hooks.c:59-62`)? Candidatas: dano de aeronave interceptável e por tipo (S19); voo sem motor pelo atuador de física, rotação do rotor (S20); Q2: lançadores e armas antiaéreas no conteúdo carregado (S21); míssil guiado detectável, disparo do lançador e desvio do míssil (S22); despistadores nativos e efeito visual (S23); combustível, casulos de foguetes e reparo de zonas de dano e rotores (S24); teclas livres no assento do piloto (P15). Cada uma com critério lido do log e plano B |
| A11 | Combinações desligadas (RNF-05) | J | `modules.aer = false`: nada da fase. Chave `simplifiedHeliDamage` desligada: dano vanilla (com a AER-06 ainda disparando pela falha vanilla?). `autorotation` desligada: queda vanilla. Módulo da AER-09 desligado: sem missões. Escrever a tabela e os presets `RNF05-sem-*` |

## B. Dano simplificado (AER-05)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| B1 | Modelo | J/API | (a) **ler** a vida vanilla (`GetHealthScaled`) e só aplicar efeitos por faixa: simples, mas o vanilla continua destruindo motor, rotor de cauda e tanque por zona, e a "destruição só com explosivo pesado" não vale; (b) **interceptar** todo dano da aeronave: as zonas vanilla não chegam a destruir, o dano vira uma barra única do mod, e a destruição só acontece com um golpe explosivo acima do limite; (c) multiplicadores por zona de dano [API]. A (b) é a única que cumpre o texto; custo: o gancho da A8 |
| B2 | Quais aeronaves | J | Só a aeronave com o jogador a bordo? Toda aeronave da facção do jogador na escaramuça (inclusive vazia, comprada, e o helicóptero de apoio da 4.1)? Aeronaves inimigas não existem hoje (fato). A barra pertence à aeronave (persiste quando o jogador sai e volta) e é guardada por entidade num `map`, apagada quando ela some |
| B3 | Convivência com o gancho da Fase 2 | J | O `ProcessCollision` zera a colisão leve antes do `super` (fato). Com o dano interceptado, a colisão também passa pela barra? A tolerância a toques continua só com sessão e `assistedLanding`, ou passa a valer sempre que a AER-05 está ligada? Ordem dentro do `modded`: tolerância primeiro, barra depois. Testes da `fase-2/E4` repetidos |
| B4 | Faixas e potência | J/API | > 50% normal; 50–25% fumaça, alerta, potência 80%; < 25% potência 50%; 0% falha do motor (AER-06). Como limitar a potência: `RotorSetForceScaleState` (já usado pelo atuador de física, fato) [API: efeito com o manche e com o vanilla], teto no `SetThrottle`, ou no guia (limite de subida e velocidade)? Com o voo vanilla (assistências desligadas), a perda de potência precisa valer também |
| B5 | Fumaça | J/API | Efeito de partícula preso à aeronave [API: prefab de fumaça de motor do vanilla, achado por `rdb_lookup.py`]. A §1.4 proíbe fumaça em veículo terrestre: guarda "só com `VehicleHelicopterSimulation`" no código |
| B6 | "Destruição imediata só com dano explosivo pesado" | J/API | Como saber o tipo e o tamanho do golpe [API: tipo de dano `EDamageType.EXPLOSIVE`?, valor por golpe]. Limite padrão (`flight.damage.instantKillDamage`)? Um míssil antiaéreo acertando em cheio destrói; um foguete de RPG? Queda no chão a alta velocidade destrói (colisão grande) ou só tira barra? |
| B7 | Quanto cada arma tira | J/U | A barra precisa de uma escala: dano vanilla convertido por um fator (`flight.damage.scale`), ou valores por classe de arma (fuzil, metralhadora, canhão, foguete, míssil)? Padrão proposto: fator único calibrado para que ~150 tiros de fuzil ou 2 foguetes levem a aeronave a 25%. **[U]** a sensação ("aguenta muito" × "aguenta pouco") |
| B8 | Voltar ao vanilla | J | A chave `simplifiedHeliDamage` (F11, já existe). Desligar em voo: a barra some e o vanilla volta com que vida (a da barra aplicada às zonas, ou a vanilla guardada)? Ligar em voo: a barra começa na vida vanilla atual. Restauração no fim da escaramuça, no `Shutdown` e ao desligar (molde da `D-90`, log `Restored vanilla`) |
| B9 | Barra na tela | U/J | §5 permite a barra. Onde: no HUD do voo (camada 9500, só com sessão, fato) ou num elemento próprio que existe mesmo com as assistências de voo desligadas (A-G1)? Em quais assentos (piloto, portas, passageiro)? Formato com glifos ASCII (fonte sem "◯", fato). Padrão proposto: barra de 10 segmentos e a porcentagem, embaixo da linha de estado, em qualquer assento da aeronave, cor por faixa (branco, amarelo, vermelho) |
| B10 | §1.4 e a barra | J | A barra cair quando a aeronave é atingida não é marcador de acerto do jogador (é estado da própria aeronave, como a INF-01). Mas ela não pode piscar nem tocar som a cada golpe. Som só ao entrar numa faixa. Confirmar |
| B11 | Alerta sonoro e o alarme da AER-03 | J/U/API | O alarme da Fase 2 usa `GetHealthScaled() < 0,5` (fato). Com a AER-05 ligada, ele passa a ler a barra do mod? Um alarme só ou dois? Som: hoje só `ACTION_FAILED` (fato) [API: outros eventos de som]. **[U]** som contínuo enquanto abaixo de 50%, ou só ao entrar na faixa. Padrão proposto: ao entrar em cada faixa e a cada 10 s abaixo de 25% |
| B12 | O piloto automático religa o motor | J | `KeepEngineRunning` religa o motor desligado (fato). Com motor em falha (0%) ou com a AER-06 ativa, ele precisa parar de religar. Regra: só religa se a falha não for do mod e a barra > 0 |
| B13 | Tripulação | J | O dano na aeronave fere quem está dentro no vanilla [API]. A AER-05 muda isso? Padrão proposto: não mexer no dano dos ocupantes; a Fase 3 (`WND`) cuida deles |
| B14 | Pontos e crédito | J | A aeronave do jogador destruída não tira pontos (a REQ não tem penalidade). Aeronave inimiga não existe. Nada a pagar; confirmar que o `REQ` não paga a própria aeronave (`D-106`: só facção hostil) |

## C. Descida controlada automática (AER-06)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| C1 | O que dispara | J/API | (a) a barra da AER-05 chega a 0%; (b) com a AER-05 desligada, o motor vanilla falha em voo (`EngineIsOn()` falso sem o jogador ter desligado [API: distinguir desligar de falhar]); (c) combustível zerado [API]. Rotor principal destruído: não há descida controlada (cai), só aviso. Rotor de cauda destruído: descida controlada também? Altura mínima para entrar (abaixo de ~5 m, só pousa) |
| C2 | Modo do guia | J | Novo modo especial `AUTOROTATE`, acima de `AUTOLAND` na ordem da `D-76`; cancela órbita, travas, voo até ponto e ataque; não pode ser cancelado por tecla de movimento (só termina no chão ou com a aeronave destruída). Sem o árbitro no código, onde ele entra (A3) |
| C3 | Quem move a aeronave sem motor | J/API | Os dois atuadores não fazem nada sem motor (fato). Opções: (a) o atuador de física com uma exceção "sem motor" (`SetVelocity`/`SetAngularVelocity` levando a um planeio: descida de 8–12 m/s, avanço, curva pela câmera), que é o caminho já preparado para o assento vazio; (b) o manche virtual com o motor "fingido" (`RotorSetForceScaleState` reduzido e o motor ligado por baixo) [API]; (c) só a frenagem final (a queda livre vanilla até ~30 m). A (a) depende de a `fase-2/E0` aprovar a física por quadro (portão do `PHYSICS`)? |
| C4 | Rotação do rotor | J/API | "Mantém a rotação do rotor": é visual e sonoro. Com o motor desligado, o rotor vanilla desacelera [API: `RotorGetRPM`; dá para segurar a rotação?]. Se não der, aceitar o rotor desacelerando como desvio registrado? |
| C5 | O que o jogador controla | J/U | "Só escolhe a direção": pela câmera (voo pela câmera ligado) ou por A/D. W/S, Shift/Ctrl e travas não fazem nada. Com `flightCamera` desligado e `autorotation` ligada, a direção vem de quê? Padrão proposto: a mesma direção do modo de voo em uso (câmera ou A/D), velocidade e descida do mod |
| C6 | Onde pousar | J/U | (a) onde a direção do jogador levar; (b) a assistência procura o ponto livre e plano mais próximo na frente (busca do `ARC_LandingZoneFinder`, 5 Hz, fato) e mostra o ponto, e o jogador pode trocar; (c) (b) só se o jogador não mexer na direção. Padrão proposto: (c) |
| C7 | Frenagem final | J | Perto do solo (altura `flight.autorot.flareAglM`, por exemplo 15 m): levanta o nariz, troca avanço por sustentação, chega ao toque com descida ≤ 3 m/s e avanço ≤ 5 m/s. Inclinação e água como no pouso (avisos da Fase 2). Tolerância a toque maior durante a descida controlada (o gancho da Fase 2 com outro limite) |
| C8 | Sucesso, inutilizada e tripulação | J/API | Sucesso = toque abaixo do limite, aeronave não destruída, ocupantes vivos. "Inutilizada": motor travado desligado (o `KeepEngineRunning` não religa; o `ForceStartEngine` do jogador é desfeito?) [API: travar o motor, zona do motor destruída sem explodir]. "A tripulação sai": a IA a bordo desembarca sozinha (ordem de sair) e o jogador sai quando quiser. Depois: `RegisterAbandoned` para a limpeza (fato: hoje nada registra) |
| C9 | Jogador fora do assento do piloto | J | O motor falha com o jogador na porta e o piloto automático segurando a órbita: a descida controlada entra sozinha (o piloto automático passa a ser a descida) e o alarme "Aperte Y" continua. Confirmar que a descida não espera o jogador voltar |
| C10 | Medida da meta de 80% | J | Log `[ARC][AER] Autorotation start agl= speed= reason=` e `Autorotation end result=OK|CRASH vs= hs= slope= crewAlive=n/m`; o `Summary` conta sucessos em inclinação < 10°. Como a sessão livre de 10 min produz casos: preset ou ação de depuração "falha de motor agora" (G7) |
| C11 | Assistência desligada | J | `autorotation = false`: sem nada do mod (a aeronave cai como no vanilla), mesmo com a AER-05 ligada? Ou a AER-05 a 0% com a descida desligada destrói a aeronave? Padrão proposto: motor falha e a queda é vanilla |

## D. Ameaça antiaérea, alerta de míssil e despistadores (AER-08)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| D1 | Verificação da Q2 | J/API | Procedimento na E0 (S21): (1) `python tools/rdb_lookup.py --regex` por nomes de lançador antiaéreo (Igla, Strela, Stinger, 9K38, 9K32, FIM-92, "AA", "MANPADS") no jogo base e nos mods carregados; (2) catálogos de armas e personagens de cada facção carregada (há tipo de catálogo de armas? há rótulo `ROLE_` antiaéreo em `EEditableEntityLabel`?) [API]; (3) armas montadas antiaéreas (ZU-23, metralhadoras pesadas em tripé) [API]. Saída `[ARC][PRB] S21 manpads=<n> mountedAA=<n> factions=<...>` |
| D2 | Critério com 0 portáteis | J/U | Já decidido no roteiro: só armas montadas e `Warn`. O que conta como "montada antiaérea": só canhão antiaéreo ou também metralhadora pesada em tripé e em veículo? Sem nenhuma das duas, a AER-08 fica só com os despistadores (sem ameaça) e o log diz. O usuário decide se adiciona conteúdo (a RHS já está carregada, fato) |
| D3 | Lançador de outra facção ("equivalente do mod") | U/J | Se a facção inimiga da escaramuça não tem lançador e outra facção carregada tem (por exemplo da RHS), o mod pode dar esse lançador ao soldado inimigo? Pilar 5 e RNF-06. Padrão proposto: não; só armas da própria facção (`flight.threat.crossFactionWeapons = false`) |
| D4 | Como a IA antiaérea aparece (`D-34`) | J | Sem IA nova: uma vaga de um esquadrão inimigo normal vira "antiaéreo" (prefab da função, se existir; senão, fuzileiro com o lançador no inventário [API]). No máximo 2 ativos por facção (contagem do diretor). Só quando o jogador está numa aeronave no ar, ou sempre? Onde: esquadrões a até X m da frente. Os aliados também ganham antiaéreo ("por facção")? Padrão proposto: só o inimigo, sempre presentes até 2, nos esquadrões que nascem |
| D5 | A IA usa o lançador contra helicóptero? | API | O comportamento vanilla escolhe o lançador contra aeronave? [API: `.bt` da IA, prova S22 com um helicóptero vazio a 500 m]. Plano B: ordem de atacar a aeronave (waypoint ou alvo forçado) [API]. Plano C: nenhum disparo de lançador; só as armas montadas |
| D6 | Detectar o "travamento" | J/API | O vanilla não tem travamento conhecido; a RHS pode ter o seu [API]. Opções: (a) **simulado**: um antiaéreo conhecido (D4) com a aeronave como alvo na percepção (`BaseTarget`) e linha de visão a até o alcance, por mais de 1–2 s, conta como travando; (b) ler o estado do lançador [API]; (c) sem aviso de travamento, só de disparo. Padrão proposto: (a), a 5 Hz, sem traçado novo por quadro |
| D7 | Detectar o disparo e seguir o míssil | J/API | (a) assinar o evento de disparo das armas dos antiaéreos conhecidos (`SCR_MuzzleEffectComponent.GetOnWeaponFired`, que entrega a entidade do projétil; apêndice A §16, usado no morteiro) e acompanhar só esse projétil a 5 Hz; (b) varredura de projéteis guiados perto da aeronave (`QueryEntitiesBySphere` e componente de guiagem [API]), cara e sem dono; (c) as duas. A (a) não pega míssil de quem o mod não conhece (soldado de mod com lançador próprio) |
| D8 | Indicador de direção | U | §5 permite "alertas de míssil". Padrão proposto: uma seta na borda da tela apontando para o lançador (travamento) ou para o míssil (disparo), no HUD do voo, em qualquer assento; texto "MÍSSIL!" piscando; nada no mundo |
| D9 | Sons | U/API | Dois sons diferentes (especificação). Quais eventos de som existem [API]. Padrão proposto: bipe lento ao travar, bipe rápido contínuo ao disparar, até o míssil sumir |
| D10 | Despistadores nativos | API/J | Alguma aeronave carregada tem despistadores próprios (componente ou ação vanilla, ou da RHS) [API, S23]? Se tiver, a AER-08 usa os dela (tecla e efeito do jogo) e só acrescenta a recarga e a chance? Se não, o mod cria o efeito (prefab de partícula ou de sinalizador [API]) |
| D11 | Como o despistador engana | J/API | Regra: disparar até 2 s antes do impacto engana com 85% (`flight.flares.successChance`). Tempo até o impacto estimado a 5 Hz (distância ÷ velocidade de aproximação do projétil seguido em D7). Enganar = (a) apagar o míssil e criar uma explosão inofensiva longe [API]; (b) mudar a velocidade do projétil para longe [API: projétil aceita `SetVelocity`? a granada criada pelo script ficou parada, S5]; (c) o míssil acerta, mas o dano é anulado no gancho da AER-05 (só com a AER-05 ligada). Disparar cedo demais não engana |
| D12 | Tecla e assentos | U/J | Tecla nova `ARC_AerFlare` no `ARC_FlightContext` e no `ARC_FlightAutoContext`? O piloto já ocupa W, A, S, D, Q, E, Shift, Ctrl, H, N, I, J, U, Y, `.`, `,`, Num8/2/6/4, botões 3/4/5 do mouse (`01` §10); vanilla G, X, V, C, Alt. Candidatas a conferir na P15: tecla vanilla de despistador, se existir; senão K → B → L. Padrão proposto: a da P15, funcionando de qualquer assento da aeronave |
| D13 | Cargas e recarga | U | 3 cargas, 20 s por carga (especificação). Um toque solta um par ou uma carga? O rearme (AER-10) enche na hora? Padrão proposto: um toque = uma carga; recarga de 20 s por carga; o rearme enche |
| D14 | Despistador automático | U | Com o jogador fora do assento do piloto (na porta), o piloto automático solta despistador sozinho ao detectar disparo? Fere o pilar 3 (decisões do jogador) e o "depende do momento". Padrão proposto: não; só pela tecla, de qualquer assento |
| D15 | Aeronave de apoio e da IA | J | A ameaça e os despistadores valem para o helicóptero de apoio da 4.1 (`D-113`)? Padrão proposto: a IA antiaérea pode atirar nele (é vanilla), mas o mod só avisa e solta despistador na aeronave do jogador |
| D16 | Custo | J | Seguir 1–2 projéteis a 5 Hz e testar 2 antiaéreos a 5 Hz cabe na `D-47`? Precisa de 10 Hz no último segundo antes do impacto (um míssil a 600 m/s anda 120 m entre duas leituras de 5 Hz)? Se sim, é exceção registrada, com teto |

## E. Missões de apoio aéreo dinâmicas (AER-09)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| E1 | Quando o jogador está "numa aeronave armada" | J | Qualquer assento de uma aeronave com arma montada (piloto com foguetes ou canhão, ou metralhadora de porta) pela guarda `ARC_AerWeapons.IsAircraftWeaponSeat` da 2.1 (não está no código, A3); voando (não no chão)? O UH-1H "transporte" sem armas não recebe pedidos |
| E2 | Quem pede | J | Um `ARC_Squad` aliado do diretor (nunca o esquadrão do jogador, nem o comprado da Fase 4?) "em combate": algum membro com inimigo visto há menos de N s pela percepção (padrão do ART, fato), a até `mission.maxRangeM` (por exemplo 2.000 m) do jogador. Escolha do pedido: o mais perto, o mais pressionado (mais inimigos vistos), sorteio ponderado? |
| E3 | Tipos de alvo | J/U | A especificação diz "tipo de alvo". Opções: infantaria (esquadrão inimigo), veículo leve, blindado, antiaéreo (D4). Classe pelo `ARC_VehicleClass` da Fase 4 (S14). Padrão proposto: infantaria e veículo; antiaéreo só se existir |
| E4 | Posição e alvo da missão | J | Alvo = o esquadrão inimigo visto (última posição vista, nunca a posição real lida por script, como o ART) ou o veículo. A missão acompanha o esquadrão se ele se mover (atualiza a cada 10 s)? |
| E5 | Fumaça colorida "lançada pela IA" | J/API/U | (a) o esquadrão que pede joga a fumaça na direção do alvo pelo caminho da Fase 3 (`SCR_AIActivitySmokeCoverFeature` ou waypoint de fumaça, `BHV`; fato), com fumaça colorida [API: prefab colorido por facção]; (b) o script cria a granada de fumaça colorida no alvo (S17b, fato); (c) o morteiro do ART atira fumaça (`SMOKE`, apêndice §16) — usa o estoque e a guarnição. A IA joga para onde: no alvo (marca o inimigo) ou na própria posição (marca a tropa amiga, como no real)? **[U]** a cor e o lado marcado. Padrão proposto: (a) com plano B (b); fumaça vermelha no alvo |
| E6 | Marcador no mapa e no HUD | J/U | Mapa: polígono ou ícone no `CanvasWidget` próprio (camada 9400 do ART ou uma nova), filtrando o modo minimapa do A3MiniMap (fato). HUD: a especificação não pede; o `MRK.Mark(..., SUPPORT)` (Fase 3) ou o `ARC_WorldMarker` (um por vez, 4 s, fato). Padrão proposto: mapa + um losango no HUD sobre a posição da missão, sem seguir o alvo exato (não pode virar marcador de acerto) |
| E7 | O pedido pelo "rádio" | U | Texto pelo `ARC_Notify` até a Fase 6 (`D-97`, `D-120`). Padrão proposto: "Esquadrão Bravo pede apoio aéreo: infantaria, 600 m a noroeste, fumaça vermelha" (8 s), e lembrete a cada 30 s enquanto ativo |
| E8 | Aceitar, recusar, ignorar | U | A especificação diz "recusar ou ignorar sem penalidade; expira em 120 s". Precisa de "aceitar"? Recusar por tecla (o piloto quase não tem tecla livre, D12), pela roda T (não abre no assento do piloto com sessão, `D-119`), ou só ignorando? Padrão proposto: sem aceitar nem recusar; ignorar = expira; o pedido some ao cumprir |
| E9 | Frequência | U | No máximo um ativo, intervalo ≥ 60 s (especificação). Padrão proposto: `mission.intervalSec = 90`, primeiro pedido 60 s depois de entrar numa aeronave armada no ar; nenhum pedido nos primeiros 30 s depois de um ter acabado |
| E10 | Quando a missão é cumprida | J | "O alvo é eliminado ou o esquadrão para de estar sob ameaça." Eliminado = todos os membros do esquadrão-alvo mortos ou o veículo destruído (`m_OnEntityDestroyed`, Fase 3). "Sem ameaça" = nenhum inimigo visto pelo esquadrão que pede há N s (por exemplo 30 s). O jogador precisa ter contribuído (abate creditado do alvo, `m_OnKillCredited`, ou estar a até X m no ar)? Sem essa condição, a missão se cumpre sozinha pela infantaria |
| E11 | Recompensa e §1.4 | J/U | 750 pelo `REQ` (`MISSION`, `D-106`) com aviso "+750 PR · Missão cumprida". Com alvo de um veículo só, o aviso logo depois da explosão funciona como confirmação de abate (`D-111`). Opções: (a) avisar só quando o esquadrão confirma "sem ameaça" depois de um atraso (por exemplo 5–10 s); (b) avisar sempre; (c) pagar sem aviso, saldo só no F6. Padrão proposto: (a) |
| E12 | Falha e cancelamento | J | Esquadrão que pede destruído, jogador sai da aeronave ou pousa por mais de N s, aeronave destruída, escaramuça decidida (`DECIDED`, Fase 4): a missão acaba sem pagar e sem penalidade, com aviso curto? |
| E13 | Diretor e teto (`D-34`) | J | A missão nunca cria IA. Se o jogador fica X min sem pedido, o diretor pode provocar combate perto de um esquadrão aliado (a ESC-05 já desvia esquadrões e cria ondas pelo orçamento)? Ou a AER-09 só usa o combate que já existe? O foco no jogador (ESC-04) muda com a missão? |
| E14 | Relação com os apoios da 4.1 e o ART | J | O jogador em missão pode pedir apoios (SEQ) e fogo do morteiro normalmente? A barragem do jogador que mata o alvo cumpre a missão? A missão aparece no F6 ("menu tático")? |
| E15 | Pedido de onde | J | Só na escaramuça `RUNNING`; o módulo novo assina o estado do `AER` (aeronave do jogador armada e no ar) por um getter estático, sem o `AER` conhecer o módulo |

## F. Rearme e reparo rápidos (AER-10)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| F1 | Onde ficam as áreas | J/U | A escaramuça não tem bases. Opções: (a) helipontos (`HelipadComponent`, S14(e) da Fase 4) em setor aliado; (b) o ponto onde a REQ põe as aeronaves compradas no "fundo aliado" (Fase 4 E6); (c) perto de um veículo de serviço aliado (Ural munição ou reparo, rótulos `TRAIT_REARMING`/`TRAIT_REPAIRING`, fato); (d) em qualquer lugar pousado em setor aliado longe do inimigo (regra da REQ-02: > 100 m). Padrão proposto: (a) e (b), raio de 25 m, com um ícone no mapa |
| F2 | Fora da escaramuça | J | Com `flight.scope = "ANYWHERE"`, há rearme (helipontos do Conflict)? Padrão proposto: só na escaramuça (`D-37`); fora dela o jogador já tem a loja herdada grátis |
| F3 | Condição para começar | J | Aeronave no chão (`IsGrounded`), parada (< 1 m/s), dentro da área, motor ligado ou desligado (especificação), sem inimigo ativo a até X m? Aeronave vazia também (o jogador do lado de fora)? Decolar interrompe e mantém o que já foi feito |
| F4 | O que é restaurado e como | J/API | Combustível [API: componente de combustível do vanilla]; munição das metralhadoras de porta (`SetAmmoCount` nos carregadores, caminho provado no `VEH`, fato); casulos de foguetes [API]; despistadores (contador do mod); vida: a barra da AER-05 e as zonas de dano vanilla, inclusive rotor destruído [API: consertar zona e rotor; o conserto do `CLD_RIS`, `CLD_RIS.c:1299-1355`, é a referência que compila]. Uma aeronave inutilizada pela descida controlada (C8) pode ser consertada? |
| F5 | Tempo e progresso | U | 10 s para combustível, munição e despistadores; 20 s para a vida (especificação). Em paralelo (tudo pronto aos 20 s) ou em sequência (30 s)? Padrão proposto: em paralelo; barra de progresso no HUD do voo "REARME 60%" |
| F6 | Custo em pontos | U | A especificação não fala de custo. Opções: grátis; custo fixo (o conserto do `CLD_RIS` custava 150, fato); proporcional ao que falta. Padrão proposto: grátis (`flight.rearm.cost = 0`), pilar 2 |
| F7 | Tecla | U/J | (a) automático ao parar na área (sem tecla); (b) uma tecla; F9 está reservada à função herdada "consertar e abastecer", que não migrou (fato): a AER-10 pode ser a evolução dela, como a REQ é a do F6 (exceção registrada), ou F9 fica fora. Padrão proposto: (a) |
| F8 | Só aeronaves | J | §1.4: sem reparo de veículo terrestre (fato). Guarda `VehicleHelicopterSimulation` no código; o F9 herdado não volta para terrestres |
| F9 | Mostrar as áreas | U | Ícone no mapa (camada própria, filtro do minimapa) e, a até 1.000 m, um aviso "Área de rearme a 600 m, sudoeste" quando a barra está abaixo de 50% ou sem munição? Padrão proposto: ícone no mapa sempre; aviso só abaixo de 50% |
| F10 | Ocupantes | J | O rearme cura a tripulação? Padrão proposto: não (é a Fase 3, `WND`) |

## G. Interface, teclas, desempenho, configuração e evidência

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| G1 | HUD sem sessão de voo | J | A barra (AER-05), o alerta (AER-08), o rearme (AER-10) e a descida (AER-06) precisam aparecer mesmo com as quatro assistências de voo desligadas, quando o `AER` solta a sessão e retorna (fato). Opções: (a) um caminho no `DoTick` antes do teste `AnyAssist` (molde da `D-77`) e um HUD da aeronave separado do HUD do voo; (b) o HUD do voo passa a existir sem sessão. Ordem fixa no `DoTick` |
| G2 | Mapa de teclas | J | Única tecla nova prevista: o despistador (D12), pela P15. Sem tecla para rearme (F7) nem para missão (E8). Atualizar `01` §10 |
| G3 | Sons | API | Lista de `SCR_SoundEvent` usáveis para: faixa de dano, falha de motor, travamento, disparo, rearme concluído. Plano B: o mesmo som com ritmos diferentes |
| G4 | Desempenho | J | `AER` por quadro continua com 0,3 ms (`D-47`). Dano por evento (o gancho), faixas e rearme a 2 Hz, ameaça e mísseis a 5 Hz (D16), missão a 1 s no tick do módulo. Nenhum `TraceMove` novo por quadro (`01` §13). `costMs` no `Summary` |
| G5 | Configuração | J | Subobjetos novos em `flight`: `damage`, `autorot`, `flares`, `threat`, `rearm`; bloco `mission` para a AER-09 e `modules.<id>`, `logging.<id>` do módulo novo. Faixas no `Validate()`. Nenhuma chave nova em `ARC_Assists` (as duas da Fase 5 já existem), ou uma para os despistadores e outra para as missões? Padrão proposto: nenhuma nova; missões desligáveis só por `modules.*` |
| G6 | Log | J | `[ARC][AER] Damage band=`, `Engine failure reason=`, `Autorotation start/end`, `Missile lock/launch/defeated/hit`, `Flare n=`, `Rearm start/done`; `[ARC][<módulo>] Mission requested/ended`; `Summary` por minuto. Seções no `tools/log.sh` (`D-87`) |
| G7 | Presets e ações de depuração | J | Casos raros numa sessão livre de 10 min (`D-87`): preset que põe antiaéreos perto e mais agressivos; preset de missões a cada 30 s; ação de depuração "falha de motor agora" e "tirar 30% da barra" (teclas de depuração existentes, sem tecla nova); presets `RNF05-sem-*` |
| G8 | Quadros "Critério → evidência no log" | J | Um por etapa, como nas Fases 3 e 4, incluindo a ausência de aviso de acerto (§1.4) por `grep`, e a meta de 80% da AER-06 pelo `Summary` |
| G9 | Ganchos para a Fase 6 | J | Medalhas da PRG-01 (descida controlada com tripulação viva, 10 missões), estatística "tempo de voo" e "missões", rádio da ATM-02 (pedido e alerta): só eventos (A9) |

## H. Questões de gosto previstas (padrões propostos)

Resumo das linhas **[U]** acima, para a sabatina conferir e numerar a partir da `QT-53`. Cada uma sai com padrão em uso; a resposta do usuário só troca valor ou tecla.

| Linha | Assunto | Padrão proposto |
|---|---|---|
| B7 | Quanto a aeronave aguenta | Fator único: ~150 tiros de fuzil ou 2 foguetes levam a 25% |
| B9 | Barra de vida | 10 segmentos e porcentagem, sob a linha de estado, em qualquer assento, cor por faixa |
| B11 | Alerta sonoro de dano | Ao entrar em cada faixa e a cada 10 s abaixo de 25% |
| C5 | Controle na descida controlada | A direção do modo de voo em uso (câmera ou A/D) |
| C6 | Onde pousar sem motor | Ponto livre e plano à frente, a menos que o jogador mexa na direção |
| D3 | Lançador de outra facção | Não; só armas da própria facção |
| D8 | Indicador de míssil | Seta na borda da tela e "MÍSSIL!" piscando |
| D9 | Sons do alerta | Bipe lento ao travar, rápido ao disparar |
| D12 | Tecla do despistador | A primeira livre da P15 (vanilla, K, B, L), de qualquer assento |
| D13 | Cargas | Um toque = uma carga; 3 cargas; 20 s por carga |
| D14 | Despistador automático | Não |
| E3 | Tipos de alvo | Infantaria e veículo; antiaéreo se existir |
| E5 | Fumaça da missão | Vermelha, no alvo, jogada pela IA (plano B: criada pelo script) |
| E6 | Marcador da missão | Mapa + losango no HUD sobre a posição da missão |
| E7 | Texto do pedido | Esquadrão, tipo, distância e direção, cor da fumaça; lembrete a cada 30 s |
| E8 | Aceitar ou recusar | Nenhum dos dois; ignorar = expira em 120 s |
| E9 | Frequência | 90 s entre pedidos; primeiro 60 s depois de decolar armado |
| E11 | Aviso da missão cumprida | Só depois da confirmação "sem ameaça", com atraso |
| F1 | Onde rearmar | Helipontos aliados e o ponto de surgimento das aeronaves, raio 25 m |
| F5 | Tempo de rearme | 10 s e 20 s em paralelo, barra de progresso |
| F6 | Custo do rearme | Grátis |
| F7 | Tecla do rearme | Nenhuma: automático ao parar na área |
| F9 | Mostrar as áreas | Ícone no mapa sempre; aviso abaixo de 50% |
