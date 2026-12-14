# 01 — Arquitetura técnica

Este documento define a estrutura que **todas as fases** seguem. As etapas de cada fase dizem o que preencher dentro desta estrutura. Se uma etapa parecer contradizer este documento, este documento vence e o conflito deve ser registrado.

---

## 1. Visão geral

- **Um addon novo**, `ArcadeSkirmish`, que **absorve parte das funcionalidades do `CLD_RIS`** (`D-01` revista; escopo reduzido pela `D-44`): direção sem motorista pelo posto de artilheiro, mira e recarga da torre e uma loja só de veículos, sem pontos, migram na etapa EM da Fase 1 e passam a evoluir só aqui. Carteira, pontos, recompensa por abate, conserto, HUD de pontos e comandos de chat **não** migraram (`D-44`). Depois da EM, o `CLD_RIS` é aposentado. O mod **não depende** dele e, se ele estiver carregado, desliga as próprias cópias das funcionalidades herdadas (`D-43`).
- **Um game mode próprio** (`ARC_GameMode_Skirmish.et`, prefab herdado do vanilla) colocado em **mundos próprios**, um por mapa, criados como sub-cena do mapa original (`D-02`). Na Fase 1: Everon (`worlds/Eden/Eden.ent`) e Arland (`worlds/Arland/Arland.ent`).
- **Toda a lógica em script**, organizada em **módulos** que podem ser ligados e desligados (RNF-05), em **duas camadas** (`D-37`):
  - **`ARC_Runtime`** (global): existe em qualquer cenário e guarda os serviços comuns (na Fase 6, também `ARC_Radio` e `ARC_ProfileStore`, `D-141`) e os **módulos globais** `VEH`, `SHP` e `HUD` (funcionalidades herdadas do `CLD_RIS`) e `AER` (voo assistido, Fase 2; dano simplificado, descida controlada, despistadores e rearme na Fase 5);
  - **`ARC_Core`** (escaramuça): criado pelo componente do game mode, só nos mundos do mod; guarda os módulos da especificação funcional: `ESC`, `TRC`, `INF`, `PRG` (Fase 1), `ART` (Fase 1.2), `WND`, `AMO`, `MRK`, `BHV` (Fase 3, `D-88`), `FRT`, `REQ` (Fase 4), `SEQ` (Fase 4.1, `D-104`), `AAA` (Fase 5), `MSN` (Fase 5.1, `D-123`), `ATM` (Fase 6) e `EVT`, `INS` (Fase 6.1, `D-141`); na Fase 6 o `PRG` passa a ser o `ARC_ProgressModule`, e o core ganha o serviço `ARC_MatchRules`. A carteira (`ARC_Wallet`) volta na Fase 4 como peça do `REQ` e sai do runtime (`D-105`).
- **Regra de alcance** (`D-37`): os requisitos da especificação funcional valem **só na escaramuça**, salvo indicação contrária. Só as funcionalidades herdadas são globais.
- **Configuração em JSON** em `$profile:ArcadeSkirmish/`, com valores padrão definidos no código (RNF-04, RNF-09, `D-04`).
- **Interface construída por código**, como no `CLD_RIS` (padrão provado nesta versão do jogo). Telas interativas usam **um único menu genérico** (`ARC_PanelMenu`) com layout mínimo (um só quadro raiz). O conteúdo das telas é montado por código (`D-10`).
- **Single player**: o código roda na máquina local, que é ao mesmo tempo servidor e cliente. Não há RPC. Mesmo assim, a lógica de jogo não toca em widgets e a UI não altera o estado do jogo diretamente, mas pede ao módulo (`D-17`). Isso mantém aberta uma adaptação futura para multiplayer sem custo agora.

```
            ┌─────────────────────────── ArcadeSkirmish (addon) ───────────────────────────┐
 Workbench  │  ARC_GameMode_Skirmish.et ── ARC_SkirmishGameModeComponent ──┐               │
 (agente)   │  ARC_Eden.ent / ARC_Arland.ent (sub-cenas)                   │ cria          │
            │                                                              ▼               │
 Script     │  modded ArmaReforgerScripted.OnUpdate ──tick──► ARC_Runtime (qualquer cenário)│
 (agente)   │                                                 ├─ Config, Settings, Events, │
            │                                                 │  Log, Loc, Notify, Input,  │
            │                                                 │  (Wallet sai: REQ, D-105)  │
            │                                                 │  Radio, ProfileStore (F6)  │
            │                                                 ├─ Globais: VEH, SHP, HUD,   │
            │                                                 │  AER (Fases 2 e 5)         │
            │                                                 └─► ARC_Core (só mundos ARC) │
            │                                                     ├─ Serviços: Visibility, │
            │                                                     │  Possession, AimPoint, │
            │                                                     │  Content, SectorGrid,  │
            │                                                     │  KillCredit (Fase 3),  │
            │                                                     │  MatchRules (Fase 6)   │
            │                                                     └─ Módulos: ESC, TRC,    │
            │                                                        INF, PRG, ART, WND,   │
            │                                                        AMO, MRK, BHV, FRT,   │
            │                                                        REQ, SEQ, AAA, MSN,   │
            │                                                        ATM, EVT, INS         │
            └──────────────────────────────────────────────────────────────────────────────┘
```

## 2. Identidade do addon

| Campo | Valor |
|---|---|
| Pasta | `ArcadeSkirmish/` na raiz do repositório |
| `ID` no `addon.gproj` | `ArcadeSkirmish` |
| `GUID` | `C37777D48D50050B` (fixo, gerado para este projeto; não alterar) |
| `TITLE` | `Arcade Skirmish` |
| Dependência | `58D0FB3206B6F859` (ArmaReforger, a mesma do `CLD_RIS`) |
| Prefixo de classes, ações de entrada, arquivos e recursos | `ARC_` |

## 3. Estrutura de pastas

As pastas e arquivos marcados com **(H)** nasceram como passos `H-xx` do humano no Workbench; desde 06/12/2026 o agente os cria sempre que uma ferramenta permitir (`D-87`). Os demais são criados pelo agente. A coluna "Fase" indica quando o arquivo nasce. Os arquivos da Fase 3 têm os nomes previstos na sabatina 6; os nomes finais estão nas etapas de [`fase-3/`](fase-3/00-visao-geral.md). O mesmo vale para os das Fases 4 e 4.1 (sabatina 7), cujos nomes finais estão em [`fase-4/`](fase-4/00-visao-geral.md) e [`fase-4-1/`](fase-4-1/00-visao-geral.md), para os das Fases 5 e 5.1 (sabatina 8), em [`fase-5/`](fase-5/00-visao-geral.md) e [`fase-5-1/`](fase-5-1/00-visao-geral.md), e para os das Fases 6 e 6.1 (sabatina 9), em [`fase-6/`](fase-6/00-visao-geral.md) e [`fase-6-1/`](fase-6-1/00-visao-geral.md).

```
ArcadeSkirmish/
  addon.gproj                                   F1/E0
  Configs/System/chimeraInputCommon.conf        F1/E0  patch das ações de entrada (padrão CLD_RIS)
  Configs/System/chimeraInputCommon.conf.meta   F1/E0
  Configs/System/chimeraMenus.conf        (H)   F1/E0  override que registra o ARC_PanelMenu
  UI/layouts/ARC/ARC_PanelMenu.layout     (H)   F1/E0  layout mínimo (só um FrameWidget raiz)
  Prefabs/ARC/ARC_GameMode_Skirmish.et    (H)   F1/E0
  worlds/ARC/ARC_Eden.ent                 (H)   F1/E0
  worlds/ARC/ARC_Arland.ent               (H)   F1/E9
  Missions/ARC_Eden.conf                  (H)   F1/E0
  Missions/ARC_Arland.conf                (H)   F1/E9
  scripts/Game/ARC/
    Core/
      ARC_Runtime.c              camada global: servicos comuns e modulos globais (D-37)
      ARC_GlobalModule.c         classe-base dos modulos globais
      ARC_Wallet.c               classe vazia: a carteira saiu com a D-44; na Fase 4 muda para Economy/ (D-105)
      ARC_KillCredit.c           Fase 3 (D-89): arbitro do credito de abate, dispara m_OnKillCredited
      ARC_Version.c              fase atual do mod (PRG-04)
      ARC_Core.c                 escaramuca: ciclo de vida e modulos da especificacao
      ARC_Module.c               classe-base ARC_Module + ARC_ModuleRegistry
      ARC_Events.c               barramento de eventos tipados
      ARC_Hooks.c                todos os modded (lista fechada, secao 4.1)
      ARC_SkirmishGameModeComponent.c
      ARC_SpawnLogic.c           lógica de spawn que suprime o menu de deploy vanilla
      ARC_Log.c
      ARC_Loc.c / ARC_LocTable.c localização pt_br / en
      ARC_Resources.c            TODAS as constantes {GUID}caminho usadas
      ARC_Util.c                 utilitários matemáticos e de entidade
      ARC_Debug.c                teclas de depuração (só com debug.enabled)
    Config/
      ARC_Config.c               parâmetros de balanceamento (config.json)
      ARC_Settings.c             escolhas do jogador (settings.json)
      ARC_JsonFile.c             leitura/gravação robusta de JSON
      ARC_CfgFlight.c            bloco flight do config.json (Fase 2)
    Content/
      ARC_ContentCatalog.c       descoberta de facções, personagens e veículos
      ARC_ContentRules.c         classificacao de prefabs de personagem e de veiculo
    World/
      ARC_MapMarkers.c           marcador do jogador no mapa (EM; reusado na E5)
      ARC_SectorGrid.c           grade de setores (posse estática na Fase 1)
      ARC_Visibility.c           "o jogador vê este ponto?"
      ARC_PositionFinder.c       pontos de surgimento válidos
      ARC_TimeWeather.c          hora do dia e clima (ESC-01)
    Director/                    módulo ESC
      ARC_DirectorModule.c
      ARC_Squad.c                registro de esquadrão
      ARC_SquadFactory.c         criação de esquadrões a pé e motorizados
      ARC_OrderPlanner.c         ordens (atacar, defender, reforçar, patrulhar)
      ARC_WaypointUtil.c
      ARC_ContactTracker.c       ESC-05
      ARC_Cleanup.c              limpeza de corpos e destroços
    Player/                      módulo TRC + serviço de posse
      ARC_PossessionService.c
      ARC_BodySwapModule.c
      ARC_AimPoint.c             ponto e entidade no centro da mira (servico do core)
    Command/                     módulo INF (INF-03; Fase 1.1: INF-06)
      ARC_SquadCommandModule.c
      ARC_SquadRoster.c          dados da lista do esquadrao (INF-06)
    Assists/                     módulo PRG (Fase 1: só PRG-04 parcial)
      ARC_AssistsModule.c        na Fase 6 vira Progress/ARC_ProgressModule.c (D-141)
    UI/
      ARC_UiKit.c                fábrica de widgets por código
      ARC_Notify.c               notificações curtas no canto da tela
      ARC_PanelMenu.c            menu genérico (MenuBase) que hospeda páginas
      ARC_Page.c                 classe-base de página
      ARC_SetupPage.c            ESC-01
      ARC_SwapPage.c             TRC-01
      ARC_CommandWheelPage.c     INF-03
      ARC_AssistsPage.c          PRG-04
      ARC_SquadRosterHud.c       lista do esquadrao (INF-06, camada 9500)
      ARC_WorldMarker.c          marcador do comando no mundo (INF-03)
      ARC_EnemyIntel.c           inimigos avistados pelos aliados (D-73, camada 9490)
      ARC_TestPage.c             página de teste da E0 (removida na E9)
      ARC_OverlayHost.c          só se o plano B do menu da E0 for usado (camada 9700)
    Input/
      ARC_Input.c                leitura das ações ARC_*
    Legacy/                      funcionalidades herdadas do CLD_RIS (etapa EM), modulos globais
      ARC_Drive.c                direcao pelo posto de artilheiro
      ARC_TurretAim.c            mira da torre em terceira pessoa
      ARC_VehicleModule.c        modulo global VEH
      ARC_ShopItem.c / ARC_LegacyCatalog.c / ARC_ShopModule.c   modulo global SHP
      ARC_HudModule.c            modulo global HUD
      ARC_ChatCommands.c         nao criado: comandos de chat nao migraram (D-44)
      ARC_LegacyDetect.c         deteccao do CLD_RIS
    Vehicle/                     base comum de controle de veiculo (F2/E1, D-35)
      ARC_VehicleControlBase.c   ciclo assumir/soltar, usado por ARC_Drive e ARC_HeliSession
    Flight/                      modulo global AER (Fase 2, D-47)
      ARC_FlightModule.c         estado, alcance (flight.scope), teclas, sessao
      ARC_HeliSession.c          guarda e restaura o estado vanilla da aeronave
      ARC_HeliTelemetry.c / ARC_Pid.c / ARC_HeliActuator.c
      ARC_FlightIntent.c / ARC_FlightGuidance.c / ARC_FlightHud.c
      ARC_SeatSwitcher.c / ARC_LandingZoneFinder.c
      ARC_FlightProbe.c          Fase 2 E0, so com depuracao (prova de voo)
      ARC_FlightArbiter.c        Fase 2.1 (D-76): arbitro de intencoes de ordem fixa
      ARC_AerWeapons.c / ARC_AerGunAim.c / ARC_ImpactPredictor.c / ARC_GunHud.c   Fase 2.1: armas, mira da porta, reticula de impacto
      ARC_AerAimAssist.c / ARC_ManualStick.c / ARC_TerrainScan.c / ARC_CombatStab.c   Fase 2.1: atracao, voo manual, terreno, combate
      ARC_AerProbe21.c           Fase 2.1 E0, temporario (so com depuracao; apagado na E8)
    Support/                     modulo ART (Fase 1.2, D-60)
      ARC_FireSupportModule.c    times de morteiro e missoes pedidas pelo jogador
      ARC_MortarTeam.c           estado de um time e de uma missao
      ARC_FireSupportMap.c       pedido e desenho no mapa (camada 9400; prova S6)
    Zero/                        modulo global ZER (Fase 1.1, D-57)
      ARC_ZeroModule.c / ARC_ZeroTable.c   zeragem automatica (INF-07)
    Infantry/                    modulos WND, AMO e MRK (Fase 3, D-88)
      ARC_WoundModule.c          WND: ferimentos, caido, reanimacao (INF-01)
      ARC_WoundState.c           estado por personagem (vida, kit, kit medico, valores vanilla guardados)
      ARC_WoundHud.c             icone e bordas de ferimento do jogador (camadas 9300 e 9500)
      ARC_AmmoPickupModule.c     AMO: recolha de municao (INF-02)
      ARC_AmmoScavenger.c        varredura e transferencia de carregadores
      ARC_MarkModule.c           MRK: marcacao de inimigos (INF-04)
      ARC_MarkHud.c / ARC_MarkMap.c   marcador na tela (9500) e no mapa (9400)
      ARC_InfProbe.c             Fase 3 E0, so com depuracao (provas S7-S11, P7, P8)
    Behavior/                    modulo BHV (Fase 3, D-88, D-96)
      ARC_AiBehaviorModule.c     BHV: IA legivel (INF-05)
      ARC_FlankPlan.c            plano B do flanqueio (grupo secundario sem IA nova)
      ARC_AiRead.c               leituras da IA vanilla (supressao, acao do grupo, equipes)
    Core/ (Fase 3)               ARC_KillCredit.c (D-89) e ARC_ModuleStats.c (Summary por minuto com costMs, D-87)
    Core/ (Fase 4)               ARC_BattleProbe.c (Fase 4 E0, so com depuracao; provas S12-S15, P13, P14 e, na 4.1, S16-S18)
    Front/                       modulo FRT (Fase 4, D-104)
      ARC_FrontModule.c          FRT: frente, captura, cerco e vitoria (FRT-01..05)
      ARC_FrontPresence.c        presenca por setor, sem tracado
      ARC_CaptureState.c         estado de captura de um setor
      ARC_FrontMap.c             setores no mapa por CanvasWidget (camada 9390, D-110)
    Economy/                     modulo REQ (Fase 4, D-104, D-105)
      ARC_RequisitionModule.c    REQ: ganho de pontos e loja de requisicao (REQ-01, REQ-02)
      ARC_Wallet.c               carteira (sai de Core/, D-105)
      ARC_ReqCatalog.c           itens, precos e restricoes da loja
      ARC_ReqShopProvider.c      fornecedor do SHP na escaramuca (D-107)
      ARC_KitApplier.c           troca de equipamento sem estado (TRC-06, D-116)
      ARC_KitCatalog.c           kits montados do arsenal da faccao (S14)
      ARC_ReqSpawner.c / ARC_BoughtVehicles.c   surgimento e registro do que foi comprado
    Legacy/ (Fase 4)             ARC_ShopProvider.c (classe-base do fornecedor da loja, D-107)
    Content/ (Fase 4)            ARC_VehicleClass.c (classe de veiculo por prefab, cache estatico)
    World/ (Fase 4)              ARC_SectorNames.c (nomes dos setores pelas localidades)
    Config/ (Fase 4)             ARC_CfgBattle.c (chaves front.*, req.*, swap.*, seq.*)
    Flight/ (Fase 4)             ARC_DetachedFlight.c (sessao destacada do AER, D-114, portao do PHYSICS)
    UI/ (Fase 4)                 ARC_ResultPage.c (tela de resultado no ARC_PanelMenu, FRT-05), ARC_SwapPage.c (troca voluntaria, TRC-02), ARC_FrontHud.c (linha de captura no HUD)
    Streak/                      modulo SEQ (Fase 4.1, D-117, D-118)
      ARC_StreakModule.c         SEQ: sequencia de abates e pedido de apoio (SEQ-01, SEQ-03)
      ARC_Support.c              base dos apoios
      ARC_SupportDrone.c / ARC_SupportBarrage.c / ARC_SupportSupply.c / ARC_SupportGunship.c   apoios, sem tick proprio
      ARC_ShellSpawner.c         granadas da barragem pelo caminho que a S16 aprovar
      ARC_SupportHeli.c          parte comum dos helicopteros de apoio, sem tick: roteiros ORBIT (SEQ) e INSERT (INS, Fase 6.1), D-156
    World/ (Fase 4.1)            ARC_MapPick.c (alvo pelo mapa, comum ao ART e ao SEQ, D-119)
    Flight/ (Fase 5)             lado da aeronave no AER global, sem tick proprio (D-123)
      ARC_AircraftRegistry.c / ARC_AircraftState.c   registro de aeronaves por EntityID e estado por aeronave
      ARC_AircraftDamage.c       dano simplificado por interceptacao (AER-05, D-126); GetHealth01 (D-128)
      ARC_RotorScale.c           escritor unico da escala do rotor (D-127)
      ARC_Autorotation.c         descida controlada (AER-06, D-129)
      ARC_Countermeasures.c      despistadores (AER-08, D-131)
      ARC_RearmService.c         rearme e reparo automaticos (AER-10, D-132)
      ARC_AirProbe.c             Fase 5 E0, so com depuracao (provas S19-S24, P15, P16; D-135)
    UI/ (Fase 5)                 ARC_AircraftHud.c (barra e alerta, camada 9510), ARC_AirMap.c (areas de rearme e missao no mapa, camada 9410), ARC_AlertSound.c (canal de alarmes com prioridade)
    Air/                         modulos AAA (Fase 5) e MSN (Fase 5.1), D-123
      ARC_AirThreatModule.c      AAA: ameaca antiaerea, travamento e disparo (AER-08, D-130)
      ARC_MissileTracker.c       projeteis seguidos e tempo ate o impacto
      ARC_AirMissionModule.c     MSN: missoes de apoio aereo (AER-09, D-137), Fase 5.1
      ARC_AirMission.c           estado de uma missao, Fase 5.1
    Core/ (Fase 6)               ARC_MatchRules.c (regras da partida: modo e dificuldade, servico do core), ARC_Radio.c (caminho unico do radio, servico do runtime), D-141, D-143
    Config/ (Fase 6)             ARC_CfgMeta.c (chaves atm.*, profile.*, difficulty.*, modes.*), ARC_Profile.c / ARC_ProfileStore.c (perfil persistente, servico do runtime, D-148); Fase 6.1: ARC_CfgEvents.c (chaves events.*, insertion.*)
    Atmosphere/                  modulo ATM (Fase 6, D-141)
      ARC_AtmosphereModule.c     ATM: fila do radio e musica dinamica (ATM-01, ATM-02)
      ARC_RadioQueue.c           fila de prioridade das falas (D-150)
      ARC_RadioVoice.c           voz vanilla por tipo, fim da fala, bipe
      ARC_MusicDirector.c        nivel da musica e trocas (D-151)
      ARC_MusicPlayer.c          tocar, fade e mudo pelo caminho da S25
      ARC_CombatIntensity.c      nota 0-100 da janela de 20 s
    Progress/                    modulo PRG (Fase 6, D-141; substitui Assists/ARC_AssistsModule.c)
      ARC_ProgressModule.c       PRG: XP, medalhas, desbloqueios e gravacao do perfil (PRG-01)
      ARC_SessionStats.c         buffer da partida, mostrado so no fim (D-144)
      ARC_XpTable.c / ARC_MedalBook.c / ARC_Unlocks.c   tabela de XP, medalhas, desbloqueios (D-149)
      ARC_MetaProbe.c            Fases 6 e 6.1 E0, so com depuracao (provas S25-S33, P17)
    UI/ (Fase 6)                 ARC_ProfilePage.c (pagina de perfil, botao na F10); Fase 6.1: ARC_EventMap.c (eventos no mapa, camada 9420), ARC_InsertionMap.c (destino da insercao, camada 9430)
    Events/                      modulo EVT (Fase 6.1, D-141, D-154)
      ARC_RandomEventModule.c    EVT: agenda, sorteio e confirmacao (ATM-03)
      ARC_RandomEvent.c          base dos eventos
      ARC_EventConvoy.c / ARC_EventBombardment.c / ARC_EventHeliDown.c / ARC_EventSniper.c / ARC_EventCounterattack.c   os cinco eventos
      ARC_EventProbe.c           evento de prova PROBE (so com debugging.forceEvent)
      ARC_RoadRoute.c            rota por estrada do comboio (S29)
      ARC_SurvivalRules.c / ARC_OfficerHunt.c   modos sobrevivencia e caca ao oficial (PRG-02, D-152)
    Insertion/                   modulo INS (Fase 6.1, D-141)
      ARC_InsertionModule.c      INS: insercao por helicoptero (AER-11, D-155)
```

A Fase 3 também acrescenta, em arquivos que já existem: a classe `ARC_InfInput` em `ARC_Input.c` (contexto `ARC_InfContext`), `ARC_DirectorModule.RequestFocus` e a trava única do planejador `ARC_Squad.m_fPlannerHoldUntil` (usada por marcação, socorro, flanqueio e abandono), `ARC_Squad.m_FlankGroup`, `ARC_FlightModule.IsPilotSessionActive()`, `ARC_PositionFinder.IsOnNavmesh()`, `ARC_FireSupportModule.IsTeamSquad()`/`IsTeamBox()`, `ARC_SquadCommandModule.ExecuteHealOn()`, os enums `ARC_EKillCredit` e `ARC_EMarkSource` e a chave `debugging.infProbe`. Os detalhes estão nas etapas de [`fase-3/`](fase-3/00-visao-geral.md).

**Regra:** um arquivo por classe principal. Classes auxiliares pequenas (por exemplo, um DTO de configuração) podem ficar no mesmo arquivo da classe que as usa.

## 4. Inicialização e ciclo de vida

### 4.1 Pontos de entrada (únicos permitidos)

Lista fechada. Cada camada tem um único ponto de criação e há um único tick.

1. **`ARC_SkirmishGameModeComponent : SCR_BaseGameModeComponent`**, adicionado ao prefab do game mode pelo humano.
   - `override void OnWorldPostProcess(World world)`: chama `super` e depois `ARC_Core.Create(this)`.
   - `override void OnPlayerKilled(notnull SCR_InstigatorContextData instigatorContextData)`: chama `super` e repassa para `ARC_Core.Get().HandlePlayerKilled(instigatorContextData)`.
   - `override void OnControllableDestroyed(notnull SCR_InstigatorContextData instigatorContextData)`: chama `super` e repassa para `ARC_Core.Get().HandleControllableDestroyed(instigatorContextData)`. **Fase 3 (`D-89`, plano A):** também chama `ARC_Runtime.NotifyEntityDestroyed(victim, instigator)`, que dispara `m_OnEntityDestroyed`. É a fonte de destruição da escaramuça e alimenta o `ARC_KillCredit` (seção 6).
2. **`modded class ArmaReforgerScripted`** (`ARC_Hooks.c`), mesmo padrão provado do `CLD_RIS` (`CLD_RIS_Hooks.c:4-41`):
   - `override void OnUpdate(BaseWorld world, float timeslice)`: `super.OnUpdate(world, timeslice);` e depois `ARC_Runtime.StaticTick(timeslice);`. O runtime cria a si mesmo na primeira vez, dá o tick nos serviços e módulos globais e depois chama `ARC_Core.StaticTick(dt)`.
   - `override void OnGameEnd()`: `ARC_Core.Destroy();`, `ARC_Runtime.Destroy();` e depois `super.OnGameEnd();`.
3. **`modded class SCR_DamageManagerComponent`**: **não existe** desde a `D-44` (a recompensa por abate não migrou), e por isso o `m_OnEntityDestroyed` ficou sem produtor até a Fase 3 (`R-46`). Fica reservado como **plano B da fonte de destruição** (`D-89`): `OnDamageStateChanged` repassa a `ARC_Runtime.NotifyEntityDestroyed` (assinatura no apêndice A §13.8), só se a prova P8 da `fase-3/E0` mostrar que o item 1 entrega o instigador errado ou perde mortes.
4. **`modded class SCR_ChatPanelManager`**: não existe; os comandos de chat não migraram (`D-44`).
5. **`modded enum ChimeraMenuPreset`** (seção 8).

6. **Fase 2** (`D-49`):
   - **`modded class SCR_HelicopterControllerComponent`** (`ARC_Hooks.c`): `OnPrepareControls()` chama `super` e repassa ao `ARC_FlightModule.StaticPrepareControls(this)`, que fixa o modo do coletivo e escreve o manche virtual (`D-45`), se a E0 o aprovou. Alternativa, só se a E0 aprovar o personagem e não o helicóptero: `modded class SCR_CharacterControllerComponent.OnPrepareControls`, escrita depois do `super`. Na E0, as duas classes existem só para registrar no log, com `debugging.enabled`, no ramo `fase-2-e0`.
   - **`modded class SCR_VehicleDamageManagerComponent`** (`ARC_Hooks.c`): `ProcessCollision` para a tolerância a toques do pouso assistido (AER-04), se a E0 o aprovar. É a mesma classe em que a AER-05 usa o `HijackDamageHandling` na Fase 5 (abaixo). Não toca no caminho de destruição (`D-89`).
   - **Fase 5 (`D-125`)**: no mesmo `modded class SCR_VehicleDamageManagerComponent`, `override bool HijackDamageHandling(notnull BaseDamageContext damageContext)`, repasse puro: `super` primeiro, bandeira estática `ARC_AircraftDamage.s_bActive`, repasse a `ARC_AircraftDamage.StaticHijack` só para aeronave registrada, nenhuma lógica no `modded`. Na E0 só registra. Código-modelo da [`fase-5/E0`](fase-5/E0-provas-tecnicas.md) (AER-05-T0); a [`fase-5/E1`](fase-5/E1-base.md) acrescenta o repasse ao `ARC_AircraftDamage`:

     ```c
     override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
     {
     	if (super.HijackDamageHandling(damageContext))
     		return true;                                  // o vanilla ja redirecionou ou descartou
     	if (ARC_AirProbe.s_bHookOn)                       // E0: so com debugging.airProbe
     		return ARC_AirProbe.OnVehicleDamage(this, damageContext);
     	return false;
     }
     ```

     Plano B pré-autorizado: o mesmo repasse na subclasse do gerenciador de dano do helicóptero, e só nela, se a S19 mostrar que ela sobrescreve sem `super`.

7. **Fase 3** (`D-90`): **`modded class SCR_CharacterDamageManagerComponent`** (`ARC_Hooks.c`), com **só** dois métodos, sem lógica:
   - `HijackDamageHandling(BaseDamageContext)`: roda antes de o dano ser aplicado e pode alterá-lo ou descartá-lo;
   - `OnLifeStateChanged`: entrega `ALIVE ↔ INCAPACITATED → DEAD`.

   Cada um chama `super` e só repassa a `ARC_WoundModule.Static...` quando a bandeira estática `s_bActive` está ligada (core em `RUNNING` e `WND` ligado). Fora da escaramuça o custo é um teste de `bool`. Nenhum override de `OnDamageStateChanged` nessa classe. Tudo o que o `WND` muda no vanilla (escalas de sangramento e regeneração, oscilação) é guardado por personagem e restaurado no fim da escaramuça, no `Shutdown` e ao desligar `regen` no F11 (log `[ARC][WND] Restored vanilla on N characters`).

Nenhum outro `modded` é permitido. Fases futuras declaram os seus aqui. A Fase 2.1 foi conferida contra esta lista e não acrescenta nenhum (`D-77`). A Fase 3 acrescenta só o item 7 (e o plano B do item 3, se a E0 pedir). **Fases 4 e 4.1 conferidas: nenhum `modded` novo (`D-104`)**; se uma prova pedir um, a etapa para e volta ao refinamento. **Fases 5 e 5.1 conferidas: só este método (`D-125`); AER-06, AER-08, AER-09 e AER-10 sem `modded`.** **Fases 6 e 6.1 conferidas: nenhum `modded` novo (`D-142`)**: música, mudo da música vanilla, habilidade da IA e voz são chamadas públicas.

> O `ARC_Core` **só existe nos mundos do mod** (porque só é criado pelo componente do game mode). Em outros cenários (Conflict, Game Master, Procedural Combat), só o runtime e os módulos globais rodam, como o `CLD_RIS` fazia.

### 4.2 Estados do `ARC_Core`

```
NONE ──Create()──► IDLE ──StartSkirmish(setup)──► RUNNING ──EndSkirmish()──► IDLE
  ▲                                                                            │
  └───────────────────────────── Destroy() (fim do jogo) ◄─────────────────────┘
```

- **IDLE**: configuração carregada, módulos inicializados, jogador no corpo de preparação (ver Fase 1, E5). A página de configuração pode ser aberta.
- **RUNNING**: escaramuça ativa. Os módulos recebem tick.

### 4.3 Agenda de ticks

`ARC_Runtime.StaticTick(float dt)` roda **a cada quadro** e:

1. chama `ARC_Input.Update()` (leitura de teclas);
2. chama `ARC_Notify.Update(dt)`;
3. dá o tick nos módulos globais, na ordem `SHP`, `VEH`, `HUD`, `AER` (todos a cada quadro, porque leem teclas e controlam o veículo; o `AER` é da Fase 2);
4. chama `ARC_Core.StaticTick(dt)`, que, com o core em RUNNING, acumula `dt` por módulo e chama `module.Tick(acumulado)` quando o acumulado passa de `module.GetTickInterval()`.

| Módulo | Intervalo de tick | Motivo |
|---|---|---|
| ESC (diretor) | 1,0 s | Decisões de orçamento e ordens não precisam ser mais rápidas |
| TRC (troca) | 0,25 s | Detectar morte e atualizar a lista de elegíveis |
| INF (comandos) | 0,1 s | Responde a teclas, que já chegam por `ARC_Input` |
| PRG (assistências; na Fase 6, `ARC_ProgressModule`) | 2,0 s | Só verifica se há algo a salvar. Fase 6: acumula o buffer da partida; a gravação do perfil fica fora do tick (fim da escaramuça e a cada 300 s, `D-148`) |
| ART (morteiro, Fase 1.2) | 0,5 s | Missões, aviso de chegada e recriação. O desenho no mapa é UI (por quadro, só com o mapa aberto) |
| WND (ferimentos, Fase 3) | 0,25 s | Sangramento, regeneração, tempo de caído e ações de segurar. Processa só os estados ativos (feridos, sangrando, caídos), coerente com o tick do `TRC` (`D-88`) |
| AMO (munição, Fase 3) | 0,5 s | Varredura de 2 m em volta do jogador a pé (`D-94`) |
| MRK (marcação, Fase 3) | 0,2 s | Linha de visão das marcas a 5 Hz, só com marca ativa (`D-95`) |
| BHV (IA legível, Fase 3) | 1,0 s, com rodízio de esquadrões | Supressão, flanqueio, fumaça, socorro e abandono de veículo, só a até 300 m do jogador (`D-96`) |
| FRT (frente, Fase 4) | 1,0 s | Presença, captura, cerco e vitória, sem traçado (`D-104`, `D-109`) |
| REQ (requisição, Fase 4) | 0,5 s | Os ganhos chegam por evento; o tick cuida da limpeza dos veículos comprados abandonados e do `Summary` |
| SEQ (sequência e apoios, Fase 4.1) | 0,25 s, com saída cedo sem apoio ativo | Drone e barragem correm neste tick; os apoios não têm tick próprio |
| AAA (ameaça antiaérea, Fase 5) | 0,2 s, com saída cedo sem jogador no ar e sem míssil seguido | Travamento simulado, disparo e projéteis seguidos a 5 Hz (`D-130`) |
| MSN (missões de apoio aéreo, Fase 5.1) | 1,0 s | Pedido, alvo, expiração e cumprimento (`D-137`) |
| ATM (atmosfera, Fase 6) | 0,1 s, com saída cedo sem fila nem troca | Fila do rádio; nota da música a 1 Hz; fade a 10 Hz só durante a troca (`D-150`, `D-151`, `D-162`) |
| EVT (eventos aleatórios, Fase 6.1) | 1,0 s | Agenda, sorteio, passo de cada evento e confirmação (`D-154`) |
| INS (inserção por helicóptero, Fase 6.1) | 0,5 s | Pedido, embarque, rota, pouso e fim da inserção; o voo da sessão destacada, se houver, roda no `AER` (`D-155`) |
| UI da Fase 3 (`ARC_WoundHud`, `ARC_MarkHud`) | todo quadro, chamada pelo `ARC_Input` | Só desenho; lê o estado dos módulos, sem traçado (padrão do `ARC_SquadRosterHud`) |
| UI da Fase 4 (`ARC_FrontMap`) | todo quadro, só com o mapa em tela cheia aberto | Só desenho; refaz os polígonos só quando o mapa mexe ou um dono muda (`D-110`) |
| UI da Fase 6.1 (`ARC_EventMap`, `ARC_InsertionMap`) | todo quadro, só com o mapa aberto | Só desenho dos marcadores de evento e do destino da inserção (`D-157`) |
| VEH, SHP, HUD (globais) | todo quadro | Port fiel do `CLD_RIS`, que roda por quadro (`D-40`) |
| AER (global, Fase 2) | todo quadro, só a malha intenção → guia → atuador | Controle de física (`D-47`). Alarme, busca de pouso e inclinação têm temporizadores próprios (0,2–0,5 s). Fase 2.1: por quadro, só a entrada e a tela das armas (ângulos da torre da porta, projeção da retícula), sem traçado; a 5 Hz, o ponto mirado da porta, a previsão de impacto, a busca de alvos da atração e a leitura do terreno (`D-81`; ordem do `DoTick` em `fase-2-1/E1` §3). Sem sessão, o tick retorna sem custo. Fase 5: limpeza do registro a cada 5 s; caminho da aeronave entre as armas da 2.1 e o `AnyAssist`, a 2 Hz e 5 Hz; por quadro só a malha da descida, a tecla do despistador e o desenho (`D-134`) |

## 5. Módulos

### 5.1 Classe-base (`ARC_Module.c`)

```c
class ARC_Module
{
	// Identificador curto do modulo, igual ao codigo da especificacao: "ESC", "TRC", "INF", "PRG", ...
	string GetId() { return ""; }

	// Identificadores dos modulos dos quais este depende (RNF-05).
	void GetDependencies(notnull array<string> outIds) { }

	// Intervalo de tick em segundos.
	float GetTickInterval() { return 1.0; }

	// Chamado uma vez, depois que a configuracao foi carregada e as dependencias verificadas.
	void Init(ARC_Core core) { }

	// Chamado ao iniciar a escaramuca.
	void OnSkirmishStart(ARC_SkirmishSetup setup) { }

	// Chamado no tick (somente com o core em RUNNING).
	void Tick(float dt) { }

	// Chamado ao encerrar a escaramuca ou destruir o core. Deve remover CallLater e widgets.
	void OnSkirmishEnd() { }
	void Shutdown() { }
}
```

### 5.2 Registro e dependências

- `ARC_ModuleRegistry.Build(ARC_Config cfg, ARC_Core core)` instancia **na ordem fixa** `ESC`, `TRC`, `INF`, `PRG`, `ART`, `WND`, `AMO`, `MRK`, `BHV`, `FRT`, `REQ`, `SEQ`, `AAA`, `MSN`, `ATM`, `EVT`, `INS` (o `ART` é da Fase 1.2, `D-60`; `WND`, `AMO`, `MRK` e `BHV` da Fase 3, `D-88`; `FRT` e `REQ` da Fase 4 e `SEQ` da Fase 4.1, `D-104`; `AAA` da Fase 5 e `MSN` da Fase 5.1, `D-123`; `ATM` da Fase 6 e `EVT` e `INS` da Fase 6.1, `D-141`; o `PRG` mantém o lugar como `ARC_ProgressModule`; o `AER` da Fase 2 é global, seção 5.4) e descarta os desligados (`cfg.modules.<id> == false`; cada campo de `ARC_CfgModules` é um `bool`).
- Para cada módulo ligado, verifica as dependências. Se faltar uma: `ARC_Log.Error("CORE", "Module X disabled: missing dependency Y")`, `core.GetNotify().Show(ARC_Loc.T("core.module_missing_dep"))` e o módulo é descartado (RNF-05: mensagem clara, sem erro).
- Dependências: `TRC` depende de `ESC` (precisa de esquadrões aliados e do ponto de surgimento aliado); `INF` depende de `ESC` (o código o declara, `Command/ARC_SquadCommandModule.c:81-84`); `BHV` depende de `ESC` (age sobre os esquadrões do diretor, Fase 3); `FRT` depende de `ESC` (Fase 4, `D-104`); `AAA` e `MSN` dependem de `ESC` (Fases 5 e 5.1, `D-123`); `EVT` e `INS` dependem de `ESC` (Fase 6.1, `D-141`). `PRG`, `ART`, `WND`, `AMO`, `MRK` e `ATM` não têm dependência dura: o jogador tem ferimentos, munição e marcação mesmo sem o diretor; sem o `ESC`, o `MRK` só não pede prioridade ao diretor. `REQ` e `SEQ` só têm dependências moles; o que vale com cada módulo desligado está na tabela RNF-05 da [`fase-4/E1`](fase-4/E1-base.md) (CORE-T26). Para a Fase 5 (`AAA` e as chaves do `AER`), a tabela RNF-05 está na [`fase-5/E1`](fase-5/E1-base.md) (CORE-T35). Para a Fase 6 (`ATM`, `PRG` e os serviços que valem sem eles), na [`fase-6/E1`](fase-6/E1-base.md) (CORE-T40); para a Fase 6.1 (`EVT`), na [`fase-6-1/E1`](fase-6-1/E1-base-dos-eventos.md) (CORE-T43).

### 5.3 Comunicação entre módulos

- Módulos **não se chamam diretamente**, exceto pelos serviços do `ARC_Core` (seção 6) e pela consulta ao diretor via `ARC_Core.Get().GetDirector()` (que pode retornar `null` se o ESC estiver desligado: sempre teste).
- Fatos que interessam a mais de um módulo viram **eventos** em `ARC_Events`.

### 5.4 Módulos globais (`ARC_GlobalModule`, `D-37`)

- Criados pelo `ARC_Runtime` na ordem **`SHP`, `VEH`, `HUD`, `AER`**, cada um só se `cfg.modules.<id>` (`bool`). A ordem dos três primeiros repete a do `Update` do `CLD_RIS` (`CLD_RIS.c:219-241`: teclas e loja, depois direção e mira, depois HUD, retícula e navegação), e o tick segue a ordem de criação. Os três herdados **não** são criados se o `CLD_RIS` estiver carregado (`D-43`); o `AER` não é herdado e é criado mesmo assim.
- **`AER` (voo assistido, Fase 2, `D-47`, `D-48`)** é um requisito da especificação, mas precisa de tick por quadro, que só o runtime tem. Por isso é global, com a chave `flight.scope`: `"SKIRMISH"` (padrão; só age com o `ARC_Core` em `RUNNING`, cumprindo a `D-37`) ou `"ANYWHERE"` (exceção explícita à `D-37`, só por escolha do usuário, `QT-04`).
- **Sessão destacada do `AER` (Fase 4, `D-114`)**: uma sessão pode continuar sem o jogador a bordo, só com o core em `RUNNING`, no máximo uma, com o mesmo teto de 0,3 ms por quadro e só com `flight.autopilotActuator = "PHYSICS"`. Serve à passagem do helicóptero na troca voluntária (`fase-4/E2b`) e, se a S18 reprovar, ao helicóptero de apoio da 4.1. **Fase 6.1 (`D-155`):** a regra passa a ser "sem o jogador **no assento do piloto**": a destacada também voa a aeronave de apoio da inserção (AER-11) com o jogador como passageiro. `ARC_FlightModule.IsDetachedOn(vehicle)` impede, nessa aeronave, sessão do jogador, teclas de voo e ciclo de assentos; se o jogador ocupar o piloto, o apoio termina (`pilot_taken`) e o voo passa a ser dele.
- **`AER` na Fase 5** (dano simplificado, descida controlada, despistadores e rearme):
  - alcance (`D-124`): AER-05 e AER-06 seguem o `flight.scope`; AER-08 (inclusive o despistador), AER-09 e AER-10 só na escaramuça;
  - registro de aeronaves por `EntityID` (`ARC_AircraftRegistry`, `D-123`), em classes sem tick próprio chamadas pelo `DoTick`; aeronave de apoio nunca entra no registro, mesmo com o jogador a bordo (`ARC_AircraftRegistry.ExcludeSupport`, `D-155`);
  - escritor único da escala do rotor: só o `ARC_RotorScale` chama `RotorSetForceScaleState` (`D-127`);
  - o `AnyAssist` vale também com a descida controlada ativa;
  - o `AER` não conhece `AAA` nem `MSN`: fala com eles por eventos (seção 7), e eles o leem por métodos estáticos (direção core → global);
  - getter estático `ARC_FlightModule.GetPlayerAircraft(out vehicle, out armed, out airborne)`, lido pelo `MSN` (Fase 5.1).
- Recebem tick sempre, com ou sem escaramuça. São avisados quando o core nasce (`OnSkirmishAttached`) e quando vai ser destruído (`OnSkirmishDetached`).
- Podem consultar `ARC_Core.Get()`, que é `null` fora dos mundos do mod. Os módulos da escaramuça podem consultar `ARC_Runtime.Get().FindGlobal("SHP")`, que é `null` se o módulo estiver desligado ou se tiver cedido ao `CLD_RIS`.

## 6. Serviços

Serviços são objetos sem tick próprio, acessíveis por getters. Os comuns pertencem ao **runtime** (`ARC_Runtime.Get().GetConfig()` etc.). O `ARC_Core` repete os mesmos getters, delegando ao runtime, para que o código das etapas continue usando `core.GetConfig()`. Os da escaramuça pertencem ao **core**: `GetContent()`, `GetGrid()`, `GetPossession()`, `GetVisibility()`.

| Serviço | Responsabilidade | Criado em |
|---|---|---|
| `ARC_Config` | Parâmetros (somente leitura em jogo). **Runtime** | F1/E0 |
| `ARC_Settings` | Escolhas do jogador (setup, assistências, idioma), com `Save()` | F1/E0 |
| `ARC_Events` | Barramento de eventos | F1/E0 |
| `ARC_Log` (estático) | Log com níveis por módulo | F1/E0 |
| `ARC_Loc` (estático) | Textos pt_br/en | F1/E0 |
| `ARC_Notify` | Notificações curtas | F1/E0 |
| `ARC_Input` | Ações de entrada `ARC_*`. **Runtime** (Settings, Events, Log, Loc e Notify também) | F1/E0 |
| `ARC_Wallet` | ~~Carteira de pontos única (`D-41`)~~. **Removida pela `D-44`**: a classe ficou vazia e nunca é criada (`GetWallet()` devolve `null`). **Volta na Fase 4 como peça do `REQ`** (`Economy/ARC_Wallet.c`, `D-105`): criada no `OnSkirmishStart`, escala da `D-41`, único escritor do `m_OnPointsChanged`. Sai do runtime; `ARC_Core.GetWallet()` delega ao `REQ` e pode ser `null`. **Core** | F1/EM; F4/E1 |
| `ARC_ShopProvider` | Fornecedor da loja herdada (`D-107`): na escaramuça com o `REQ` ligado, o `SHP` pede cabeçalho, itens e compra ao `ARC_ReqShopProvider`; sem fornecedor, a loja herdada fica como está | F4/E1 |
| `ARC_ContentCatalog` | Facções, personagens e veículos descobertos. Fase 4: classes de veículo (leve, transporte, blindado, helicóptero de transporte e armado) e kits por função (S14, `D-107`, `D-116`). Fase 5: a função `ARC_ERole.ANTIAIR` na classificação (`D-130`). Fase 6.1: as funções `SHARPSHOOTER`, `OFFICER` e `HELI_CREW`, guardadas fora das listas de linha (`D-154`) | F1/E1 |
| `ARC_SectorGrid` | Setores da área | F1/E2 |
| `ARC_Visibility` | Teste de visibilidade para o jogador | F1/E3 |
| `ARC_PositionFinder` | Pontos de surgimento válidos | F1/E3 |
| `ARC_PossessionService` | Assumir o controle de um personagem | F1/E0 (prova) e E6 |
| `ARC_AimPoint` | Ponto e entidade no centro da mira | F1/E7 |
| `ARC_KillCredit` | Árbitro do crédito de abate (`D-89`). Assina o `m_OnEntityDestroyed` e o `m_OnFireSupportKill` e dispara `m_OnKillCredited(victim, reason, factor)` **uma vez por vítima** (`DIRECT`, `DOWNED_LATER`, `FIRE_SUPPORT`). Não paga nada: a Fase 4 escuta o evento. **Fase 4.1 (`D-118`):** ganha o motivo `SUPPORT` (fator `seq.killRewardFactor`), testado antes do `DIRECT` por `SEQ.IsSupportKill`. **Core** | F3/E1 |
| `ARC_DirectorModule.AllowedSquadSize(faction, wanted, ARC_EBudgetMode)` e `SetExternalReserve(owner, n)` | Única porta do teto de IA (`D-34`, `D-112`), com os modos `DIRECTOR`, `PLAYER_REINFORCEMENT` e `PURCHASE`; reserva externa por dono (`"ART"`, `"SEQ"`). **`ARC_EBudgetMode.CREW`** (`D-153`): tudo ou nada (devolve `wanted` ou 0), sem o piso `squadSizeMin`, sem o equilíbrio entre facções, com teto e reservas; só para tripulações de dono (`SEQ`, `EVT`, `INS`, `PRB`) | F4/E1; `CREW` na F4.1/E1 (ou na F6/E1, se faltar) |
| `ARC_DirectorModule.SpawnOwnedSquad(owner, kind, faction, pos, size, target, ...)` | Porta do diretor para esquadrões inimigos de tamanho normal com dono (eventos da Fase 6.1), pelo modo `DIRECTOR`, fora do planejador (`D-154`) | F6.1/E1 |
| `ARC_SquadFactory.ApplyDifficulty(agent, faction)` (estático) | **Escritor único da habilidade da IA** (`D-146`): só ele chama `SetAISkill` e `SetPerceptionFactor`, só em soldado inimigo que ele cria, nunca com fator 1,0 | F6/E2 |
| `ARC_MatchRules` | Regras da partida: modo e dificuldade (fatores de precisão, reação, dano e tempo de caído do jogador, PR, XP) e campos lidos pelos módulos (`D-141`, `D-152`). Montado no `StartSkirmish` antes do `OnSkirmishStart`; vale com o `PRG` desligado; `ARC_Core.GetRules()`. **Core** | F6/E1 |
| `ARC_Radio` | Caminho único das falas de rádio (`D-143`): `Say(cls, key, text, speaker, source, durationSec)`; repasse puro ao `Notify` sem *sink*; o *sink* é o `ATM` (fila e voz, `D-150`). `ARC_Runtime.GetRadio()`. **Runtime** | F6/E1 |
| `ARC_ProfileStore` | Fonte única do `profile.json` (`D-148`): carga em cascata, gravação segura, bloco `pending`, `IsUnlocked(id)`. `ARC_Runtime.GetProfileStore()`. **Runtime** | F6/E1 |
| `ARC_SupportHeli` | Parte comum dos helicópteros de apoio, sem tick (`D-156`): criação, tripulação por `CREW` e reserva por dono, piloto, saída fora da vista, limpeza; roteiros `ORBIT` (`SEQ`) e `INSERT` (`INS`) | F4.1/E5 |
| `ARC_DirectorModule.SetRoleQuota(owner, role, faction, maxActive)` | Cota de uma função (`ARC_ERole.ANTIAIR`) numa vaga normal de esquadrão, por dono (`"AAA"`), ao lado da porta do teto: não muda o tamanho do esquadrão nem a `AllowedSquadSize` (`D-34`, `D-130`) | F5/E1 |
| `ARC_AerWeapons.HasMountedWeapons(vehicle)` / `CollectMountedWeapons(vehicle, out muzzles)` (estáticos) | Fonte única de "aeronave armada" e das armas a recarregar, só leitura (`D-122`); usados pelo rearme (AER-10) e pelo `MSN` | F5/E1 |
| `ARC_MapPick` | Escolha de alvo no mapa, comum ao `ART` e ao `SEQ` (`D-119`); só depois da S6 | F4.1/E4 |
| `ARC_Util.IsDowned(e)` / `ARC_Util.IsActive(e)` (estáticos) | Predicado único do caído (`D-92`): `IsDowned` consulta o `WND` e, sem ele, `GetLifeState() == INCAPACITATED`; `IsActive` = vivo e não caído. `IsAlive` continua como está. Teto, contato, líder, troca, recolha e guarnição usam o predicado certo | F3/E1 |

## 7. Eventos (`ARC_Events.c`)

Padrão de invocador tipado usado pelo vanilla (o mesmo de `ScriptInvokerAIGroup`):

```c
void ARC_SquadEventFn(ARC_Squad squad);
typedef func ARC_SquadEventFn;
typedef ScriptInvokerBase<ARC_SquadEventFn> ARC_SquadInvoker;

void ARC_KillEventFn(IEntity victim, IEntity killer, ARC_Squad victimSquad);
typedef func ARC_KillEventFn;
typedef ScriptInvokerBase<ARC_KillEventFn> ARC_KillInvoker;

void ARC_BodyEventFn(IEntity oldBody, IEntity newBody);
typedef func ARC_BodyEventFn;
typedef ScriptInvokerBase<ARC_BodyEventFn> ARC_BodyInvoker;

void ARC_SetupEventFn(ARC_SkirmishSetup setup);
typedef func ARC_SetupEventFn;
typedef ScriptInvokerBase<ARC_SetupEventFn> ARC_SetupInvoker;

void ARC_DestroyedEventFn(IEntity victim, Instigator instigator);
typedef func ARC_DestroyedEventFn;
typedef ScriptInvokerBase<ARC_DestroyedEventFn> ARC_DestroyedInvoker;

void ARC_VoidEventFn();
typedef func ARC_VoidEventFn;
typedef ScriptInvokerBase<ARC_VoidEventFn> ARC_VoidInvoker;

class ARC_Events
{
	ref ARC_SetupInvoker m_OnSkirmishStarted = new ARC_SetupInvoker();
	ref ARC_VoidInvoker  m_OnSkirmishEnded   = new ARC_VoidInvoker();
	ref ARC_SquadInvoker m_OnSquadSpawned    = new ARC_SquadInvoker();
	ref ARC_SquadInvoker m_OnSquadRemoved    = new ARC_SquadInvoker();
	ref ARC_KillInvoker  m_OnCharacterKilled = new ARC_KillInvoker();   // qualquer soldado de esquadrao ARC
	ref ARC_KillInvoker  m_OnPlayerKilled    = new ARC_KillInvoker();   // corpo atual do jogador
	ref ARC_BodyInvoker  m_OnPlayerBodyChanged = new ARC_BodyInvoker(); // posse concluida
	ref ARC_VoidInvoker  m_OnSettingsChanged = new ARC_VoidInvoker();
	ref ARC_DestroyedInvoker m_OnEntityDestroyed = new ARC_DestroyedInvoker(); // produtor: OnControllableDestroyed (Fase 3, D-89); so na escaramuca
	ref ARC_FireSupportKillInvoker m_OnFireSupportKill = new ARC_FireSupportKillInvoker(); // E11 (D-69): abate por missao de morteiro pedida pelo jogador

	// Fase 3 (D-89, D-95, D-99): ganchos; quem paga ou fala sao as Fases 4 e 6
	ref ARC_KillCreditInvoker   m_OnKillCredited      = new ARC_KillCreditInvoker();   // (victim, reason ARC_EKillCredit, factor); uma vez por vitima
	ref ARC_DownedInvoker       m_OnCharacterDowned   = new ARC_DownedInvoker();       // (victim, attacker)
	ref ARC_RevivedInvoker      m_OnCharacterRevived  = new ARC_RevivedInvoker();      // (revived, reviver)
	ref ARC_TargetMarkedInvoker m_OnTargetMarked      = new ARC_TargetMarkedInvoker(); // (target, pos, source ARC_EMarkSource)

	// Fase 4 (D-108): um escritor cada
	ref ARC_SectorChangeInvoker m_OnSectorOwnerChanged = new ARC_SectorChangeInvoker(); // (index, oldOwner, newOwner, flags); escritor: FRT
	ref ARC_DecidedInvoker      m_OnSkirmishDecided    = new ARC_DecidedInvoker();      // (winner); escritor: FRT
	ref ARC_PointsInvoker       m_OnPointsChanged      = new ARC_PointsInvoker();       // (delta, reason ARC_EPointsReason, total); escritor: ARC_Wallet

	// Fase 4.1 (D-108): escritor: SEQ
	ref ARC_StreakInvoker  m_OnStreakChanged   = new ARC_StreakInvoker();  // (count, best)
	ref ARC_SupportInvoker m_OnSupportUnlocked = new ARC_SupportInvoker(); // (type ARC_ESupport, pos)
	ref ARC_SupportInvoker m_OnSupportCalled   = new ARC_SupportInvoker(); // (type ARC_ESupport, pos)

	// Fase 5 (D-133): um escritor cada; assinaturas finais na fase-5/E1 (CORE-T33)
	ref ARC_AirBandInvoker   m_OnAircraftBandChanged = new ARC_AirBandInvoker();   // (vehicle, band ARC_EAirBand); escritor: AER (ARC_AircraftDamage)
	ref ARC_AutorotEndInvoker m_OnAutorotationEnded  = new ARC_AutorotEndInvoker(); // (vehicle, success, crewAlive, crewTotal); escritor: AER (ARC_Autorotation)
	ref ARC_MissileInvoker   m_OnMissileWarning      = new ARC_MissileInvoker();   // (vehicle, stage ARC_EMissileStage, sourcePos); escritor: AAA
	ref ARC_FlareInvoker     m_OnFlareFired          = new ARC_FlareInvoker();     // (vehicle, chargesLeft); escritor: AER (ARC_Countermeasures)

	// Fase 5.1 (D-133): escritor: MSN; assinatura final na fase-5-1/E1 (CORE-T36)
	ref ARC_AirMissionInvoker m_OnAirMissionChanged = new ARC_AirMissionInvoker(); // (missionId, state ARC_EAirMissionState, targetType ARC_EAirTargetType, pos)

	// Fase 6.1 (D-143): escritor: EVT; assinatura final na fase-6-1/E1 (CORE-T42)
	ref ARC_RandomEventInvoker m_OnRandomEventChanged = new ARC_RandomEventInvoker(); // (int id, ARC_ERandomEvent type, ARC_EEventState state)
}

enum ARC_EKillCredit { DIRECT, DOWNED_LATER, FIRE_SUPPORT }   // Fase 3 (D-89); a Fase 4.1 acrescenta SUPPORT no fim (D-118)
```

- **`m_OnEntityDestroyed`** ficou sem produtor da `D-44` até a Fase 3 (o crédito da `D-69` nunca disparou, `R-46`). A partir da `fase-3/E1`, o produtor é o `OnControllableDestroyed` do componente do game mode (§4.1, item 1), e por isso o evento **só dispara na escaramuça**. Plano B: §4.1, item 3.
- **`m_OnKillCredited`** é o único evento que a Fase 4 (REQ-01) e a PRG-01 escutam para pagar ou contar abates. O `ARC_KillCredit` o dispara uma vez por vítima: `DIRECT` (fator 1,0), `DOWNED_LATER` (derrubado pelo jogador, morto depois por sangramento ou tempo de caído; fator 1,0) e `FIRE_SUPPORT` (repete o `m_OnFireSupportKill`, fator 0,5). Toda morte decidida pelo mod usa `Kill(último Instigator)`, para o crédito chegar com o atacante certo.
- **`m_OnCharacterDowned`** e **`m_OnCharacterRevived`** servem a ATM-02 (Fase 6), a REQ-01 "resgatar aliado caído" (Fase 4) e as estatísticas da PRG-01. **`m_OnTargetMarked`** serve a voz da ATM-02 (Fase 6). Os tipos (`ARC_KillCreditFn` etc.) seguem o padrão acima; a assinatura final está na `fase-3/E1`.
- **Eventos das Fases 4 e 4.1** (`D-108`): cada um tem **um escritor só**. `m_OnSectorOwnerChanged` e `m_OnSkirmishDecided` saem só do `FRT`, que é o único a chamar `ARC_SectorGrid.SetOwner`; `m_OnPointsChanged` sai só da `ARC_Wallet`; `m_OnStreakChanged`, `m_OnSupportUnlocked` e `m_OnSupportCalled` saem só do `SEQ`. São também os ganchos da ATM-02 e da PRG-01 (Fase 6, `D-120`). Assinaturas finais na `fase-4/E1` (CORE-T22) e na `fase-4-1/E1`.
- **Eventos das Fases 5 e 5.1** (`D-133`): também **um escritor só** cada. `m_OnAircraftBandChanged`, `m_OnAutorotationEnded` e `m_OnFlareFired` saem só do `AER`; `m_OnMissileWarning` só do `AAA`; `m_OnAirMissionChanged` só do `MSN` (o `REQ` assina e paga o motivo `MISSION` em `DONE`). É por eles que o `AER` fala com o `AAA` e o `MSN`, sem conhecê-los. Mais a leitura `ARC_FlightModule.GetFlightSeconds()`. São ganchos da PRG-01 e da ATM-02 (Fase 6).
- **Fases 6 e 6.1** (`D-143`): um evento novo, **`m_OnRandomEventChanged`**, com **um escritor só**, o `EVT`; o `REQ` o assina e paga o motivo novo **`ARC_EPointsReason.EVENT`**, acrescentado **no fim** do enum (em `DONE`), e o `PRG` o conta no buffer da partida. As falas de rádio usam o serviço `ARC_Radio` (seção 6), não eventos; o rádio e a música não assinam evento de abate (`D-144`).

Regras: quem faz `Insert` faz `Remove` no `Shutdown()`. Eventos são disparados **depois** de o estado interno estar consistente.

## 8. Interface (UI)

### 8.1 Princípios

- **Widgets por código**, com `WorkspaceWidget.CreateWidget(WidgetType..., WidgetFlags..., Color, sort, parent)`. Este é o padrão provado do `CLD_RIS` (`CLD_RIS.c:1728-1765`). **Não criar arquivos `.layout`**, exceto o layout mínimo do `ARC_PanelMenu` (feito pelo humano).
- Fonte: `{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt` (constante `ARC_Resources.FONT_REGULAR`).
- **Camadas (`sort`)**, todas do ArcadeSkirmish:
  - bordas escurecidas de ferimento do jogador (`ARC_WoundHud`, Fase 3): 9300, abaixo de todo o resto;
  - mapa: setores da frente (`ARC_FrontMap`, Fase 4, `D-110`): 9390, abaixo do morteiro;
  - mapa: desenho do morteiro (`ARC_FireSupportMap`, Fase 1.2) e marcas da INF-04 (`ARC_MarkMap`, Fase 3): 9400;
  - mapa: áreas de rearme e missões de apoio aéreo (`ARC_AirMap`, Fase 5, `D-138`): 9410;
  - mapa: marcadores dos eventos aleatórios (`ARC_EventMap`, Fase 6.1, `D-157`): 9420;
  - mapa: destino da inserção por helicóptero (`ARC_InsertionMap`, Fase 6.1, `D-157`): 9430;
  - inimigos avistados pelos aliados (`ARC_EnemyIntel`, `D-73`): 9490;
  - HUD da escaramuça: estado, travas, lista do esquadrão, marcador do comando, zeragem, HUD de voo e, na Fase 3, o ícone de ferimento e os marcadores da INF-04: 9500;
  - barra e alerta da aeronave (`ARC_AircraftHud`, Fase 5, `D-138`): 9510;
  - notificações `ARC_Notify`: 9600;
  - plano B do menu (`ARC_OverlayHost`, só se o teste 6 da E0 falhar): 9700;
  - HUD herdado do `CLD_RIS` (módulo `HUD`: loja e retícula; pontos e navegação não migraram, `D-44`): 10000 e 10001, as mesmas camadas do original;
  - páginas dentro do `ARC_PanelMenu`: filhas da raiz do menu (o menu já fica acima do HUD). A tela de resultado da Fase 4 (`ARC_ResultPage`) é uma delas.
- **Regiões da tela:** HUD herdado no canto superior direito (pontos), no topo central (navegação), nos 22% à esquerda (loja) e no centro (retícula); **notificações no canto inferior direito** (incluindo as mensagens herdadas, `D-42`); HUD de estado da escaramuça no **canto inferior esquerdo**; páginas em tela cheia dentro do menu.
- Nada de marcadores de acerto ou de abate (seção 1.4 da especificação funcional).
- **Nenhuma UI mostra o estado de ferimento de outro soldado, e nenhum marcador reage a acerto, queda ou morte** (seção 1.4; Fase 3, `D-92`, `D-95`). O HUD de ferimento é só do jogador e muda só quando o estado dele muda, nunca a cada tiro recebido; a marca da INF-04 e os "V" da `D-73` não somem nem mudam quando o alvo cai ou morre; nada visível muda no inimigo caído. Única exceção: a lista do **próprio** esquadrão (INF-06) mostra " · caído" (`wounds.rosterShowDowned`, `QT-31`).
- **Fases 4 e 4.1** (`D-111`, `D-118`): nenhum aviso, som ou número de tela é disparado por abate (o saldo só aparece no F6 e nos avisos de setor e resgate); a tela de resultado não mostra número de abates; as marcas do drone têm duração fixa e só somem no fim dele, sem reagir a acerto ou morte.
- **Fases 5 e 5.1** (`D-134`): a barra da aeronave muda de valor sem efeito por golpe (nada pisca nem soa a cada acerto); nenhum texto de engano de míssil; o fim da missão de apoio sai só por "sem ameaça"; o marcador da missão é arredondado e não reage a morte.
- **Fases 6 e 6.1** (`D-144`): XP, estatísticas e medalhas acumulam num buffer da partida e só aparecem na tela de resultado e na página de perfil (partidas encerradas); nenhuma estatística por arma; o rádio e a música nunca reagem a abate; o fim de evento ligado a abate (comboio, atirador, oficial) sai pelo menos 40 s depois do último crédito ligado a ele e depois de "sem ameaça"; os marcadores de evento são arredondados e fixos. A legenda de uma fala de rádio é a linha do `Notify` com quem fala ("Quem: texto", `D-150`).

### 8.2 Menu genérico `ARC_PanelMenu`

Telas que precisam de cursor do mouse e que bloqueiam o controle do personagem (configuração, troca de corpo, roda de comandos, assistências) usam **um único preset de menu**:

- `modded enum ChimeraMenuPreset { ARC_PanelMenu }` em `ARC_PanelMenu.c`;
- preset registrado pelo humano no override de `Configs/System/chimeraMenus.conf` (classe `ARC_PanelMenu`, layout `UI/layouts/ARC/ARC_PanelMenu.layout`);
- `class ARC_PanelMenu : ChimeraMenuBase` com `OnMenuOpen`, `OnMenuUpdate(float tDelta)` e `OnMenuClose`;
- uma **página** (`ARC_Page`) é passada antes de abrir (`ARC_PanelMenu.OpenWithPage(ARC_Page page)`), e o menu chama `page.Build(Widget root)`, `page.Update(float dt)` e `page.Destroy()`.

O detalhe da API (botões, cliques, cursor) e o **plano B** (sobreposição sem menu, navegação só por teclado) estão em `fase-1/E0-fundacao.md`, tarefa `CORE-T9`.

### 8.3 Notificações (`ARC_Notify`)

Lista de até 4 linhas no canto inferior direito, cada uma visível por `cfg.ui.notifyDurationSec` (padrão 4 s) ou pela duração passada em `Show(text, durationSec)`, com a mais nova embaixo. É o **único canal de mensagens** do mod: não usar `SCR_HintManagerComponent`, que é compartilhado com o vanilla e com outros mods (`D-12`, motivo revisto). **Fase 6 (`D-143`):** as falas de rádio passam antes pelo `ARC_Radio` (seção 6), que as repassa ao `Notify` (na hora ou pela fila do `ATM`); os avisos herdados da loja continuam direto no `Notify` (`D-42`).

## 9. Configuração e persistência

### 9.1 Arquivos

| Arquivo | Conteúdo | Quem grava | Requisitos |
|---|---|---|---|
| `$profile:ArcadeSkirmish/config.json` | Parâmetros de balanceamento e de sistema (todos os números da especificação) | Criado pelo mod com os padrões se não existir. Depois, só o usuário edita. | RNF-04, RNF-10 |
| `$profile:ArcadeSkirmish/settings.json` | Última configuração de escaramuça (ESC-01), assistências (PRG-04), idioma; na Fase 6, o bloco `audio` (volume da música) | O mod, sempre que o jogador muda algo | ESC-01, PRG-04 |
| `$profile:ArcadeSkirmish/<profile.file>` (padrão `profile.json`) | Perfil persistente (Fase 6, `D-148`): só progressão (XP, nível, medalhas, desbloqueios, estatísticas de partidas encerradas), com `version` e `saveSeq`. Gravação segura por `profile.tmp.json` e `profile.bak.json`; carga em cascata (principal → `.bak` → `.tmp` → `.corrupt.json` + perfil novo + aviso); buffer da partida gravado como bloco `pending` a cada 300 s e recuperado na carga; "Zerar perfil" guarda cópia em `profile.reset.json`. Presets usam `profile-test.json`, a sonda `profile-probe.json` | Só o `ARC_ProfileStore` (runtime) | PRG-01 |

`$profile:` corresponde a `C:\Users\Paulo\Documents\My Games\ArmaReforger\profile` (no Workbench, à pasta de perfil do Workbench).

**Leitura da PRG-04 (`D-160`):** "perfil" é a pasta de perfil local. Assistências, idioma, última escaramuça e volume ficam no `settings.json`; o `profile.json` só tem progressão, e zerá-lo não toca nas assistências.

### 9.2 Classes de configuração

- As classes de configuração são **DTOs** com membros públicos de nomes amigáveis para JSON, **sem** o prefixo `m_` (exceção explícita à convenção da seção 12), porque o nome do membro vira a chave do JSON. Exemplo: `int maxSoldiers = 50;`.
- **Os valores padrão ficam nos inicializadores dos membros**: são a fonte única dos padrões documentados (RNF-04).
- Cada DTO tem `void Validate()`, que limita (clamp) cada valor à faixa válida e registra `ARC_Log.Warn` ao corrigir.

### 9.3 Leitura e gravação (`ARC_JsonFile`)

Algoritmo de carga (vale para `config.json` e `settings.json`):

1. Garantir a pasta: `FileIO.MakeDirectory("$profile:ArcadeSkirmish")`.
2. Se o arquivo não existe: criar o objeto com os padrões, gravar e retornar.
3. Se existe: `SCR_JsonLoadContext ctx = new SCR_JsonLoadContext(); ctx.LoadFromFile(path)` e `ctx.ReadValue("", obj)`.
4. Se a leitura falhar (arquivo corrompido): copiar o arquivo para `<nome>.corrupt.json` (sobrescrevendo), recriar com os padrões, gravar e avisar o jogador com `ARC_Notify` (`core.config_corrupt`) e `ARC_Log.Error` (RNF-09).
5. Chamar `obj.Validate()`.
6. **Regravar** o arquivo, para que campos novos de versões futuras apareçam com o padrão.

Gravação: `SCR_JsonSaveContext ctx = new SCR_JsonSaveContext(); ctx.WriteValue("", obj); ctx.SaveToFile(path);`.

> O comportamento de `ReadValue` quando falta um campo no JSON precisa ser confirmado na Fase 1 (E0, teste `CORE-T5`). Se a leitura inteira falhar por causa de um campo ausente, aplica-se o plano B descrito lá.

## 10. Entrada (teclas)

- Ações declaradas no **patch** `ArcadeSkirmish/Configs/System/chimeraInputCommon.conf`, no mesmo formato do `CLD_RIS` (bloco `ActionManager { Actions { ... } Contexts { ... } }` só com as ações novas), com o `.meta` apontando para o recurso vanilla `{795184CF9AD764DB}Configs/System/chimeraInputCommon.conf`.
- Leitura por **sondagem** em `ARC_Input.Update()` a cada quadro: `ActivateContext("ARC_Context")` e `GetActionTriggered("ARC_...")`. É o padrão do `CLD_RIS` (`CLD_RIS.c:265-300`).
- Teclas padrão da Fase 1 e alternativas, se houver conflito com o vanilla (o humano confere em E0):

| Ação | Tipo | Padrão | Alternativa 1 | Alternativa 2 | Uso |
|---|---|---|---|---|---|
| `ARC_OpenSetup` | Clique | F10 | F11 | Num0 | Abre a configuração da escaramuça (ESC-01) |
| `ARC_OpenAssists` | Clique | F11 | F12 | Num5 | Abre o menu de assistências (PRG-04) |
| `ARC_CommandWheel` | Clique | T | — | — | Abre a roda de comandos (INF-03). Y e U ficam para a Fase 2 (`D-64`, `QT-05`) |

Dentro do `ARC_PanelMenu`, a navegação usa o cursor (cliques em botões) e as teclas do contexto `ARC_MenuContext`: setas, Enter (confirmar), Backspace (voltar ou fechar) e Espaço (ação rápida da página). Esc é do menu de pausa vanilla e não deve ser usado.

**Teclas herdadas do `CLD_RIS`** (etapa EM, `D-38`). São as mesmas que o usuário já usa e ficam **reservadas** às funcionalidades herdadas: nenhuma funcionalidade nova pode usá-las, exceto a REQ da Fase 4, que é a evolução da loja e continua na F6.

| Tecla | Ação | Contexto |
|---|---|---|
| F6 | `ARC_LegShop`: abrir e fechar a loja | sempre |
| F7 | `ARC_LegBuy`: comprar o item escolhido | loja aberta |
| PgUp / PgDn, `=` / `-`, Num3 / Num9 | item seguinte / anterior | loja aberta |
| End / Home, Num1 / Num7 | categoria seguinte / anterior | loja aberta |
| F8 | ~~`ARC_LegFree`: modo livre~~ (não migrou, `D-44`; tecla continua reservada) | — |
| F9 | ~~`ARC_LegRepair`: consertar e abastecer~~ (não migrou, `D-44`; tecla continua reservada) | — |
| W/A/S/D | direção pelo posto de artilheiro | posto de artilheiro com o motorista vazio |
| Shift (segurar), Caps Lock (segurar) | mira da torre | posto de artilheiro em terceira pessoa |
| R | recarregar a torre | posto de artilheiro |

As teclas exatas e os filtros vêm do patch do `CLD_RIS`, copiado na LEG-T2.

**Teclas do voo assistido (Fase 2, `QT-05`).** Contexto `ARC_FlightContext`, ativo só com o jogador num helicóptero com sessão do `AER`. O movimento é lido das ações `ARC_Aer*` do mod (W/S/A/D, Q/E, Shift/Ctrl; desvio 5 da `fase-2/E1`), nunca das ações vanilla do cíclico, que incluem o mouse. As funções novas e as teclas, aprovadas pelo usuário (`QT-05`), estão em `fase-2/E1-base-de-controle-e-modulo-aer.md` (AER-T6), com os ajustes da `D-72` e da `D-73`. **Fase 2.1:** N curto liga a órbita ao soltar e N segurado (0,6 s) liga o voo até o ponto do mapa (`D-82`); `.`/`,` também mudam a altura de cruzeiro do voo até ponto. Com `flight.gun.doorAim`, a porta do helicóptero usa a mira nova sem tecla; Shift e Caps continuam reservados à mira herdada e não ganham função nova.

**Teclas da infantaria (Fase 3, `D-93`).** Contexto novo `ARC_InfContext`, ativo com o jogador na escaramuça, sem painel aberto e **fora** da sessão de piloto do `AER`:

| Ação | Tipo | Padrão | Substitutas (nesta ordem) | Uso |
|---|---|---|---|---|
| `ARC_InfAct` | Segurar | H | J → K → `,` | Muda conforme a situação: caído, 2 s = desistir; mirando um aliado caído a até 2,5 m, 5 s = reanimar; sangrando ou abaixo de 60%, 3 s = curativo; acima de 60% com kit médico, 6 s = kit médico. Anda durante a ação; atirar ou trocar de arma cancela (`QT-29`) |
| `ARC_Mark` | Clique | botão do meio do mouse | K → `.` | Marca o que está no centro da mira (INF-04, `QT-34`) |

A E0 da Fase 3 (P7) confere, sem jogo, se H ou o botão do meio já são de um contexto vanilla a pé (`python tools/vanilla.py grep ...`); se forem, o implementador usa a próxima substituta e registra. Com o jogador caído, nenhuma ação `ARC_*` funciona além de desistir e F11 (filtro de corpo caído no `ARC_Input`).

**Troca voluntária (Fase 4, `D-115`).** Ação `ARC_VoluntarySwap` (clique) no `ARC_Context`, que já fica ativo em todo lugar na escaramuça, inclusive no piloto. A tecla é a primeira livre de F1 → F2 → Num5, conferida pela P13 da `fase-4/E0` (padrão F1). A roda T ganha a entrada "Trocar de corpo" e, na Fase 4.1, o submenu "Apoios" (`D-119`), sem tecla nova.

**Teclas da aeronave (Fase 5, `D-131`, `D-132`).** Contexto novo `ARC_AircraftContext`, ativo com o jogador em qualquer assento de aeronave registrada, na escaramuça, sem painel aberto, com ou sem sessão de voo. Uma ação: `ARC_AerFlare` (clique, despistador), com a tecla escolhida pela P15 da [`fase-5/E0`](fase-5/E0-provas-tecnicas.md) (ação vanilla de despistador, se houver; senão a primeira livre de K → B → Z; L, F5, Insert, F6–F9 e as herdadas nunca). **F9 continua reservada; a AER-10 (rearme e reparo) é automática**, sem tecla. Na Fase 5.1, a roda T ganha "Recusar pedido de apoio" só com pedido ativo, sem tecla (`D-137`).

**Fases 6 e 6.1: nenhuma tecla nova (`D-157`).** A página de perfil abre por um botão "Perfil" na F10, que ganha setas de modo e dificuldade; o volume da música, se houver, é uma linha do F11; a inserção por helicóptero é uma linha da categoria "Apoios" do F6 (evolução da loja, como a REQ), com o destino por clique no mapa. No helicóptero de apoio da inserção, nenhuma tecla de voo age e o ciclo de assentos fica desligado.

**Mapa de teclas por contexto** (substitui a antiga lista de "teclas livres", que estava errada, `D-100`). Antes de dar uma tecla a uma função nova, confira esta tabela e os contextos vanilla:

| Contexto | Teclas ocupadas pelo mod |
|---|---|
| Sempre (escaramuça) | F10, F11, T; `ARC_VoluntarySwap` (Fase 4: a tecla da P13, padrão F1) |
| Infantaria a pé (`ARC_InfContext`, Fase 3) | H (segurar), botão do meio do mouse |
| Depuração (o `tools/jogar.bat` sempre liga, `-arcDebug`) | F3, F4, F5, Delete, Insert, Num8, `\` |
| Herdado, global | F6, F7; com a loja aberta: `=`, `-`, PgUp, PgDn, Home, End, Num1/3/7/9 |
| Herdado, posto de artilheiro | W, A, S, D, Shift esq., Ctrl esq., Caps Lock, R |
| Zeragem (mirando a pé) | N |
| Piloto (voo) | W, A, S, D, Q, E, Shift, Ctrl, H, N, I, J, U, Y, `.`, `,`, `ç`, `~`, Num8/2/6/4, eixo do mouse, botões do mouse 3/4/5 |
| Outros assentos do helicóptero | N, I, J, U, Y, `.`, `,`, `ç`, `~`, Num8/2/6/4 |
| Qualquer assento de aeronave registrada, escaramuça (`ARC_AircraftContext`, Fase 5) | tecla do despistador (`ARC_AerFlare`, a da P15) |
| Menu do mod (`ARC_MenuContext`) | setas, Enter, Backspace, Espaço (Esc é do vanilla) |
| Vanilla conhecido (`R-08`, `QT-05`, `D-73`) | G (menu de rádio), X (sair do veículo), V (arma da torre), C (pairar automático), Alt (olhar livre), botão direito (zoom), Ctrl + roda (escotilha) |

- **F5 e Insert** não estão livres: são `ARC_Debug3` e `ARC_Debug5` (reinicia a escaramuça), e a depuração está sempre ligada no `jogar.bat`. Ficam proibidas para funções novas enquanto for assim (`D-93`). **Vírgula e ponto** são da órbita nos assentos do helicóptero (`D-73`) e continuam livres só a pé e em veículo terrestre. `-`, `=`, Num1, Num3, Num7 e Num9 só agem com a loja aberta, mas também ficam reservadas.
- **F1, F2 e Num5** deixam de ser livres conforme a P13 da `fase-4/E0`: a escolhida é da troca voluntária, e as que a P13 encontrar num contexto vanilla ficam com o vanilla. Num5 já é a alternativa 2 do F11 (`ARC_OpenAssists`).
- **Controle (gamepad):** fora do mod até pedido do usuário (`D-159`; `D-14`; o usuário não joga com controle).

## 11. Migração e transição do `CLD_RIS`

| Ponto | Regra |
|---|---|
| Funcionalidades herdadas | Migram na etapa EM por **port fiel** (`D-40`) e passam a evoluir só no ArcadeSkirmish. O código do `CLD_RIS` é a fonte do port, com citação de arquivo e linha |
| Removidas por decisão do usuário | Tripulação de IA (Insert e compra com artilheiros, F5) e ordens ao grupo (`,` e `.`) (`D-38`) |
| Os dois addons carregados juntos | O runtime detecta o `CLD_RIS` (`GameProject.GetLoadedAddons`, GUID `03C0A75FF053944B`) e **não cria** `VEH`, `SHP` nem `HUD`; avisa uma vez (`D-43`). A escaramuça continua funcionando |
| `tools/jogar.bat` | Carrega o `CLD_RIS` até a EM ser aceita; depois, não carrega mais (LEG-T8) |
| Grupo escravo do vanilla | Não é usado em lugar nenhum (`D-19`) |
| Dicas (`SCR_HintManagerComponent`) | Não usadas; mensagens pelo `ARC_Notify` (`D-12`, `D-42`) |
| Recompensas por abate | Não migraram (`D-44`). Desde a Fase 3, o abate vira **crédito por evento** (`m_OnKillCredited`, `ARC_KillCredit`, `D-89`; seção 7); o pagamento é da Fase 4 (REQ) |
| Lista fixa de 42 veículos (`Legacy/ARC_LegacyCatalog.c`) | A partir da Fase 4, vale só na loja global fora da escaramuça, ou com o `REQ` desligado; na escaramuça, a loja pede os itens ao fornecedor do `REQ` (`D-107`, `req.legacyExtras = false`) |

## 12. Convenções de código

Herdadas do `CLD_RIS`, para consistência no projeto do usuário:

- Identificadores em inglês; **comentários em português sem acentos** (como no `CLD_RIS`); textos de interface só via `ARC_Loc`.
- Tabulação para indentar, chaves em linha própria (Allman), separador `//------------------------------------------------------------------------------------------------` antes de cada método.
- Membros com prefixo de tipo: `m_i` (int), `m_f` (float), `m_b` (bool), `m_s` (string), `m_v` (vector), `m_a` (array), `m_m` (map), `m_w` (widget), `m_e` (enum), `m_` + nome para objetos (`m_Director`). Estáticos: `s_`. Constantes: `UPPER_SNAKE`.
- Comentário de documentação `//!` antes de métodos públicos.
- Cabeçalho de arquivo:

```c
//------------------------------------------------------------------------------------------------
// ArcadeSkirmish - <nome do arquivo>
// Requisitos: ESC-02-T1, ESC-02-T2
// <uma linha sobre a responsabilidade>
//------------------------------------------------------------------------------------------------
```

## 13. Desempenho (RNF-01, RNF-02, RNF-03)

- **Por quadro**, só entrada, UI, notificações, os módulos globais herdados (`VEH`, `SHP` e `HUD`, port fiel) e a malha de voo do `AER` (`D-47`: só com sessão ativa; no máximo 0,3 ms por quadro; suavizações dependentes de `dt`). O único `TraceMove` por quadro é o da retícula herdada (`CrosshairPos`); nenhum código novo pode acrescentar outro. Os traçados do pouso assistido rodam a no máximo 5 Hz, com orçamento. Fase 2.1 (`D-81`): 1 traçado do ponto mirado da porta e 1 da previsão de impacto a 5 Hz, até 4 da atração a 5 Hz e 1 opcional do terreno a 5 Hz; nenhum traçado novo por quadro.
- **Orçamento de traçados** (`TraceMove`) do diretor: no máximo `cfg.performance.maxTracesPerTick` (padrão 40) por tick de 1 s. Testes de visibilidade que excederem o orçamento ficam para o próximo tick.
- **Rodízio de esquadrões**: o planejador de ordens processa no máximo `cfg.performance.squadsPerTick` (padrão 4) esquadrões por tick.
- **Surgimento escalonado**: no máximo 1 esquadrão novo por tick do diretor; os soldados de um esquadrão nascem no mesmo tick.
- **Limpeza** a cada 5 s (seção correspondente da Fase 1).
- **Fase 3** (`D-88`, `D-95`, `D-96`): o `WND` processa só os estados ativos (feridos, sangrando, caídos), a 0,25 s; o `AMO` faz uma consulta de esfera de 2 m a cada 0,5 s, com no máximo 4 fontes e 6 itens por varredura; o `MRK` não traça nada por quadro: linha de visão a 5 Hz, só com marca ativa e no máximo 3 marcas (até 15 traçados/s); o `BHV` roda a 1 s dentro do rodízio `cfg.performance.squadsPerTick` e só para esquadrões a até 300 m do jogador. Cada módulo novo escreve um `Summary` por minuto com `costMs`, e o `tools/log.sh` mostra o último de cada um (`D-87`).
- **Fases 4 e 4.1** (`D-109`, `D-110`, `D-118`): presença e cerco do `FRT` sem traçado (O(soldados), no tick de 1 s); a varredura do drone percorre a lista de esquadrões, sem consulta ao mundo; o `ARC_FrontMap` guarda o desenho e só refaz os polígonos quando o mapa mexe ou um dono muda. `FRT`, `REQ` e `SEQ` escrevem `costMs` no `Summary` por minuto.
- **Fases 5 e 5.1** (`D-47`, `D-130`, `D-131`, `D-134`): o caminho da aeronave no `AER` não traça nada; o `AAA` cuida de no máximo 3 antiaéreos e 2 projéteis seguidos, a 5 Hz; o engano do despistador é decidido por evento (`m_OnFlareFired`) e no tick de 5 Hz do `AAA`, sem exceção de 10 Hz; o `Perf` do `AER` passa a contar também o caminho da aeronave sem sessão; `AER`, `AAA` e `MSN` escrevem `costMs` no `Summary` por minuto.
- **Fases 6 e 6.1** (`D-151`, `D-154`, `D-162`): o `ATM` fica em até 0,1 ms médio por tick de 0,1 s (sai cedo sem fila nem troca; nota da música a 1 Hz; fade a 10 Hz só durante a troca; nenhum traçado); o `PRG` grava o perfil fora do tick (fim da escaramuça e a cada 300 s), com o tempo medido no log; o `EVT` fica em até 0,05 ms por tick, e os traçados do ponto do atirador de elite saem do orçamento do diretor (`maxTracesPerTick`), só ao escolher o ponto; o `INS` fica em até 0,05 ms por tick, e a sessão destacada do `AER`, se for o piloto, cabe nos 0,3 ms da `D-47`. `ATM`, `PRG`, `EVT` e `INS` escrevem `costMs` no `Summary` por minuto.
- **Sem crescimento de memória**: todo registro (esquadrões, corpos, waypoints) tem caminho de remoção; arrays são compactados ao remover; nada de `CallLater` repetitivo sem `Remove`.
