# E5 — Configuração da escaramuça e fluxo de início

> **Objetivo:** substituir o início automático de depuração pelo fluxo real: corpo de preparação → página de configuração → validação → início em até 10 s, com o jogador assumindo o líder do próprio esquadrão. Última configuração salva e botão "Aleatório".
> **Requisitos:** ESC-01.
> **Depende de:** E0–E4.

## Arquivos

- `UI/ARC_SetupPage.c`: `ARC_SetupPage : ARC_Page`.
- `Core/ARC_Core.c`: fluxo do corpo de preparação, `RequestStart(setup)`, reinício.
- `Director/ARC_DirectorModule.c`: `CreatePlayerSquad()`, `DetachPlayerBodyForRestart()`.
- `World/ARC_MapMarkers.c`: já criado na etapa EM (LEG-T6), com `ARC_MapMarkers.GetPlayerMarker(out vector pos, out string label)`. A E5 só o reutiliza.
- `World/ARC_TimeWeather.c`: aplicação da hora e do clima.
- `Input/ARC_Input.c`: F10 abre `ARC_SetupPage` (em vez da página de teste).

---

## ESC-01-T1 — Corpo de preparação (substitui o provisório da E0)

`ARC_Core.HandlePlayerRegistered(playerId)`:

1. `CallLater(SpawnStagingBody, 1000)`.
2. `SpawnStagingBody()`:
   - facção = `settings.lastSetup.playerFaction`, se ainda elegível no catálogo; senão `content.GetDefaultPlayerFaction()`;
   - prefab = `fc.PickRole(ARC_ERole.RIFLEMAN)`;
   - posição = `ARC_StagingPoint` (ou origem do mundo com `Warn`), com `FindEmptyTerrainPosition` num raio de 10 m;
   - `ARC_Util.SpawnCharacterWithGroup(...)`; guardar em `m_StagingBody`;
   - `possession.Possess(m_StagingBody)`.
3. Ao receber `m_OnPlayerBodyChanged` com `newBody == m_StagingBody` **pela primeira vez na sessão**: se `debug.autoStart`, chamar `DebugAutoStart()` depois de 3 s (comportamento da E2); senão, abrir `ARC_PanelMenu.OpenWithPage(new ARC_SetupPage())`.

## ESC-01-T2 — Página de configuração (`ARC_SetupPage`)

### Layout (por código, tela cheia)

- Fundo `MakeRect` em tela cheia com `COLOR_PANEL`.
- Título no topo, ao centro: `setup.title` (fonte 32).
- Bloco central de **linhas de campo**, 560 px de largura, 44 px de altura por linha, começando a 140 px do topo. Cada linha tem: rótulo à esquerda (fonte 22), botão `<` , valor (fonte 22, centralizado) e botão `>`.
- Rodapé: botões `setup.random`, `setup.start` e `ui.close`, centralizados, 200 × 48 px cada.
- Linha de mensagem de erro acima do rodapé (cor `COLOR_WARN`), vazia por padrão.
- Dica de teclas no rodapé (fonte 16, `COLOR_TEXT_DIM`): `setup.keys_hint`.

### Campos (na ordem)

| # | Campo | Valores (`<` / `>` percorrem) | Padrão | Grava em `ARC_SkirmishSetup` |
|---|---|---|---|---|
| 0 | Centro da área | `PLAYER` (posição atual), `MARKER` (marcador do mapa), `RANDOM` | `PLAYER` | `centerMode` |
| 1 | Raio | `radiusMin` a `radiusMax`, passo 100 m | `radiusDefault` (800) | `radius` |
| 2 | Facção do jogador | facções elegíveis que têm pelo menos uma inimiga | `GetDefaultPlayerFaction()` | `playerFaction` |
| 3 | Facção inimiga | `GetEnemiesOf(playerFaction)` | `GetDefaultEnemyFaction(...)` | `enemyFaction` |
| 4 | Intensidade | Baixa, Média, Alta, Extrema | Média | `intensity` |
| 5 | Dificuldade | só leitura: "Normal (disponível na Fase 6)" | — | `difficulty = "NORMAL"` |
| 6 | Modo de jogo | só leitura: "Escaramuça livre" | — | `gameMode = "FREE"` |
| 7 | Hora do dia | `CURRENT`, `RANDOM`, 00:00, 03:00, 06:00, 09:00, 12:00, 15:00, 18:00, 21:00 | `CURRENT` | `timeMode`, `timeHour` |
| 8 | Clima | `CURRENT`, `RANDOM` e, se ESC-01-T6 achar a API, cada estado de clima disponível | `CURRENT` | `weatherMode`, `weatherId` |

- Ao abrir, os campos vêm de `settings.lastSetup` (ESC-01: "a configuração mais recente vem preenchida"). Valores que não existem mais (facção de um mod removido) caem no padrão.
- Ao trocar a facção do jogador, a facção inimiga é recalculada se a atual não for mais inimiga.
- Teclado: cima/baixo escolhem a linha (linha destacada com `COLOR_BUTTON_HL`); esquerda/direita mudam o valor; Enter = Iniciar; Espaço = Aleatório; Backspace = Fechar.
- Mouse: botões `<` e `>` de cada linha, e os três botões do rodapé.
- Valor `MARKER` mostra também se há marcador: "Marcador do mapa (encontrado)" ou "(nenhum — ponha um marcador no mapa)".

## ESC-01-T3 — Aleatório

`OnRandom()` sorteia **todos** os campos editáveis com valores válidos:

- centro = `RANDOM`; raio = múltiplo de 100 entre `max(radiusMin, 500)` e `min(radiusMax, 1500)` (faixa jogável, `D-28`); facção do jogador entre as elegíveis com inimiga; facção inimiga entre as inimigas dela; intensidade 0–3; hora = `RANDOM`; clima = `RANDOM` (ou `CURRENT` se não houver API de clima).
- Não inicia sozinho: o jogador revisa e clica em Iniciar.

## ESC-01-T4 — Resolução do centro e validação

`bool ResolveCenter(ARC_SkirmishSetup s, out vector center, out string errorKey)`:

| Modo | Centro |
|---|---|
| `PLAYER` | `ARC_Util.GetPlayerPos()` |
| `MARKER` | `ARC_MapMarkers.GetPlayerMarker(pos, label)` (criado na EM a partir de `CLD_RIS.GetMarkerPos`, `CLD_RIS.c:1201-1240`: marcadores `PLACED_CUSTOM`, `PLACED_MILITARY`, `PLACED_RECON`, preferindo os do jogador local; `GetWorldPos(int xy[2])`). Sem marcador → erro `setup.err_no_marker` |
| `RANDOM` | até 60 sorteios de ponto: dentro dos limites do mundo (`GetGame().GetWorld().GetBoundBox(mins, maxs)`, se existir na documentação local; senão, num raio de 4000 m do `ARC_StagingPoint`), aceito se `IsLand` e se pelo menos 6 de 9 pontos de amostra (centro e 8 pontos a 0,6 × raio) forem terra. Falha nos 60 → erro `setup.err_random_failed` |

Depois, em todos os modos:

- `center[1] = GetSurfaceY(center[0], center[2])`;
- **ponto na água ou fora do mapa** (critério de ESC-01): `!ARC_Util.IsLand(center)` → erro `setup.err_water` e **não inicia**;
- se `ResolveCenter` passou, grava `s.centerX`, `s.centerZ` (centro efetivo da sessão).

## ESC-01-T5 — Início (`ARC_Core.RequestStart(ARC_SkirmishSetup s)`)

Chamado pelo botão Iniciar. Meta do critério de aceite: **escaramuça começando em até 10 s**.

1. `ResolveCenter`; com erro, mostrar `ARC_Loc.T(errorKey)` na linha de erro da página e sair (a página continua aberta).
2. Pré-validação da grade: `m_Grid.Build(...)` com os parâmetros. Se retornar `false`, mostrar `area.too_small` e sair. (O `StartSkirmish` não reconstrói se a grade já foi construída por este pedido: usar uma flag `m_bGridPrebuilt`.)
3. Salvar: copiar `s` para `settings.lastSetup` e `settings.Save()`.
4. Fechar a página. `ARC_TimeWeather.Apply(s)` (T6).
5. Se já estiver `RUNNING` (reinício): `director.DetachPlayerBodyForRestart()` (T7) e `EndSkirmish()`.
6. `StartSkirmish(s)`. Os módulos recebem `OnSkirmishStart`; o diretor ajusta o limite de IA e arma o povoamento inicial.
7. `SpawnPlayerIntoSkirmish()`:
   - `ARC_Squad sq = director.CreatePlayerSquad()`: `FindFriendlyFrontSpawn(playerFaction, p)`; tamanho = `AllowedSquadSize(playerFaction, Math.RandomInt(min, max + 1), true)` (`forPlayerSquad = true`: pode usar a reserva do teto, `D-34`); se retornar `0`, `CreatePlayerSquad` registra `Warn("ESC", "No budget for player squad")` e retorna `null`, sem criar ninguém (no início da escaramuça isso não acontece, porque o teto validado comporta o esquadrão; o caso existe para o reforço da E6); `SpawnInfantry`; `m_bPlayerSquad = true`; `m_bPlayerLeads = cfg.swap.alwaysLeadOnTakeover`; `m_eOrder = PLAYER_COMMAND` se o jogador lidera; senão `AssignOrder`.
   - `possession.Possess(sq.GetLeader())`.
   - Ao receber `m_OnPlayerBodyChanged(old, new)` com `old == m_StagingBody`: apagar o corpo de preparação (`ARC_Util.DeleteEntity`) e `m_StagingBody = null`.
   - Se o ESC estiver desligado: não há esquadrão; o jogador continua no corpo de preparação (`Warn`).
8. Registrar `Info("CORE", "Skirmish start took <ms> ms")` medindo do clique até a posse concluída.

## ESC-01-T6 — Hora e clima (`ARC_TimeWeather`)

- Gerenciador: `ChimeraWorld cw = ChimeraWorld.CastFrom(GetGame().GetWorld()); TimeAndWeatherManagerEntity tw = cw.GetTimeAndWeatherManager();` (conferir `CastFrom` na documentação local; se não existir, `ChimeraWorld.Cast(GetGame().GetWorld())`). Sem gerenciador → `Warn` e sair.
- Hora: `FIXED` → `tw.SetTimeOfTheDay(timeHour, true)`; `RANDOM` → hora inteira aleatória de 5 a 20 (`Math.RandomIntInclusive(5, 20)`; `Math.RandomInt` exclui o máximo) (evita noite escura demais para um modo arcade, `D-29`) e grava em `timeHour`; `CURRENT` → nada.
- Clima (API verificada na documentação da engine, `EnfusionScriptAPI`, classe `BaseWeatherManagerEntity`, da qual `TimeAndWeatherManagerEntity` herda):
  - lista: `array<ref WeatherState> states = {}; tw.GetWeatherStatesList(states);`. Para cada estado: `GetStateName()` (identificador, gravado em `weatherId`) e `GetLocalizedName()` (texto mostrado no campo 8; se vier vazio, mostrar o identificador). A lista é lida uma vez, ao abrir a página;
  - `FIXED` → `tw.ForceWeatherTo(true, weatherId, 0)`. **`setLooping = true`** faz o clima escolhido permanecer. Com `false`, o estado duraria o padrão `stateDuration = 0.001` e mudaria logo em seguida;
  - `RANDOM` → sortear um estado da lista e aplicar como `FIXED`;
  - `CURRENT` → nada;
  - se a lista vier vazia, o campo 8 mostra só `CURRENT` e o caso é registrado em `Warn`.
  - Teste no jogo (teste 8 abaixo): se `ForceWeatherTo` com o nome do estado não mudar o clima, registrar o desvio e esconder os valores além de `CURRENT`.

## ESC-01-T7 — Reinício com a escaramuça em andamento

- F10 com o core em `RUNNING` abre a mesma página. Iniciar mostra uma confirmação dentro da página (botões `setup.confirm_restart` e `ui.back`).
- `DetachPlayerBodyForRestart()`: retira o corpo atual do jogador da lista de membros do esquadrão dele (o corpo **não** é apagado) e passa a referência para `core.m_StagingBody`. O `EndSkirmish` do diretor apaga **todos** os esquadrões (`RemoveSquad(s, true)`), limpa o cleanup (`Clear` e apaga as entidades registradas que estiverem fora da visão) e zera os relógios.
- Depois, o fluxo do T5 cria o novo esquadrão do jogador, faz a posse e apaga o corpo antigo.

## ESC-01-T8 — `ARC_Input`

- F10 (`ARC_OpenSetup`): abre `ARC_SetupPage` se nenhuma página estiver aberta e se não houver posse pendente.
- Remover a abertura da `ARC_TestPage` (a classe pode ficar até a E9).

## Chaves de localização (E5)

| Chave | pt_br | en |
|---|---|---|
| `setup.title` | `Configurar escaramuça` | `Skirmish setup` |
| `setup.center` | `Centro da área` | `Area center` |
| `setup.center_player` | `Posição atual` | `Current position` |
| `setup.center_marker` | `Marcador do mapa` | `Map marker` |
| `setup.center_marker_found` | `(encontrado)` | `(found)` |
| `setup.center_marker_missing` | `(nenhum — ponha um marcador no mapa)` | `(none — place a marker on the map)` |
| `setup.center_random` | `Aleatório` | `Random` |
| `setup.radius` | `Raio` | `Radius` |
| `setup.player_faction` | `Sua facção` | `Your faction` |
| `setup.enemy_faction` | `Facção inimiga` | `Enemy faction` |
| `setup.intensity` | `Intensidade` | `Intensity` |
| `setup.int_low` / `_medium` / `_high` / `_extreme` | `Baixa` / `Média` / `Alta` / `Extrema` | `Low` / `Medium` / `High` / `Extreme` |
| `setup.difficulty` | `Dificuldade` | `Difficulty` |
| `setup.difficulty_soon` | `Normal (disponível na Fase 6)` | `Normal (available in Phase 6)` |
| `setup.mode` | `Modo de jogo` | `Game mode` |
| `setup.mode_free` | `Escaramuça livre` | `Free skirmish` |
| `setup.time` | `Hora do dia` | `Time of day` |
| `setup.weather` | `Clima` | `Weather` |
| `setup.current` | `Atual do mapa` | `Map default` |
| `setup.random_value` | `Aleatório` | `Random` |
| `setup.random` | `Aleatório` | `Randomize` |
| `setup.start` | `Iniciar` | `Start` |
| `setup.confirm_restart` | `Reiniciar a escaramuça` | `Restart skirmish` |
| `setup.keys_hint` | `Setas: escolher e mudar · Enter: iniciar · Espaço: aleatório · Backspace: fechar · F10: reabrir` | `Arrows: select and change · Enter: start · Space: randomize · Backspace: close · F10: reopen` |
| `setup.err_water` | `O centro está na água ou fora do mapa. Escolha outro ponto.` | `The center is on water or off the map. Pick another point.` |
| `setup.err_no_marker` | `Nenhum marcador no mapa. Abra o mapa (M) e ponha um marcador.` | `No map marker. Open the map (M) and place one.` |
| `setup.err_random_failed` | `Não foi possível sortear um centro em terra. Tente de novo.` | `Could not find a random land center. Try again.` |
| `setup.no_factions` | `Iniciar indisponível: faltam facções inimigas jogáveis.` | `Start unavailable: no hostile playable factions.` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Primeira abertura | Ao carregar, o jogador nasce no corpo de preparação e a página abre sozinha com os padrões |
| 2 | Iniciar (critério de ESC-01) | Iniciar com os padrões: em até **10 s** o jogador está no líder do esquadrão aliado, o corpo de preparação sumiu, e o log mostra `Skirmish start took ... ms` < 10000 |
| 3 | Água (critério de ESC-01) | Pôr um marcador no mar, centro = Marcador, Iniciar: mensagem `setup.err_water`, nada começa; mudar para Posição atual e iniciar funciona |
| 4 | Persistência | Mudar raio, facções e intensidade, iniciar, sair do jogo, voltar: a página vem com os valores escolhidos |
| 5 | Aleatório | 5 vezes: todos os campos mudam para valores válidos; iniciar com cada um funciona |
| 6 | Reinício | Com a escaramuça rodando, F10, Iniciar, confirmar: todos os esquadrões antigos somem, a nova escaramuça começa, o jogador está no novo líder, nenhum erro |
| 7 | Hora | Hora 06:00 → amanhecer; Aleatória → hora entre 5 e 20 |
| 8 | Clima | O campo lista os estados do mapa com nomes legíveis; escolher um estado de chuva (se houver): o clima muda e continua assim por 10 minutos |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 36–43).

- `UI/ARC_SetupPage.c`, `World/ARC_TimeWeather.c` e `World/ARC_MapMarkers.c` (este não existia: a navegação ficou fora da EM pela D-44; copiado de `CLD_RIS.c:1201-1240`).
- `ARC_Core`: `SpawnStagingBody` (T1), `OpenSetupPage`, `RequestStart`, `ResolveCenter`, `SpawnPlayerIntoSkirmish`, `DetachForRestart`, e a medição `Skirmish start took <ms> ms`.
- `ARC_DirectorModule`: `CreatePlayerSquad()` e `DetachPlayerBodyForRestart()`. `ARC_Cleanup.Flush()` no fim da escaramuça.
- `ARC_SkirmishSetup.CopyFrom`. F10 abre a página (`ARC_TestPage` continua no código até a E9).
- `GetBoundBox`, `GetWeatherStatesList` sobre `TimeAndWeatherManagerEntity`, `ChimeraWorld.CastFrom` e `System.GetTickCount` compilaram. O resultado do clima (teste 8) fica para o teste de gameplay.

### Desvios

1. **Grade candidata separada** em vez da flag `m_bGridPrebuilt`: o `RequestStart` constrói a grade num `ARC_SectorGrid` novo e o `StartSkirmish` a adota. Se a validação falhar com a escaramuça rodando, a grade atual não é estragada.
2. **Facções inválidas** (de um mod removido, ou não inimigas) recusam o início com `setup.no_factions`.
3. **O `DebugAutoStart` (autoStart e Insert) passa pelo `RequestStart`**, sem gravar o `lastSetup`: o jogador também ganha o esquadrão e assume o líder.
4. **Bloco central com 760 px** em vez de 560: o valor *"Marcador do mapa (nenhum — ponha um marcador no mapa)"* não cabia.
5. **Raio e intensidade não dão a volta** ao chegar no fim da escala; os outros campos dão.
6. **Fora do mapa:** além de `IsLand`, o centro precisa estar dentro do `GetBoundBox` do mundo (se os limites vierem vazios, a checagem é ignorada).
7. **`tools/jogar.bat`** deixou de passar `-arcAutoStart` (a página é o fluxo normal). O `tools/jogar-extremo.bat` passa `-arcAutoStart -arcIntensity 3`.

