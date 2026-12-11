# E8 — Menu de assistências (parcial)

> **Objetivo:** um menu único (F11) com uma chave liga/desliga para cada assistência da PRG-04, que abre a qualquer momento, inclusive durante a partida, e salva no perfil. Na Fase 1 só a **troca automática de corpo** tem efeito. As outras chaves já existem e ficam salvas, para as fases seguintes só lerem o valor.
> **Requisitos:** PRG-04 (parcial).
> **Depende de:** E0 (`ARC_Settings`, `ARC_PanelMenu`), E6 (uso de `autoSwap`).

## Arquivos

- `UI/ARC_AssistsPage.c`: `ARC_AssistsPage : ARC_Page`.
- `Input/ARC_Input.c`: `OnOpenAssists()` abre a página.
- `Core/ARC_Core.c`: `ApplySettings()` (dispara `m_OnSettingsChanged`).

---

## PRG-04-T1 — Página (`ARC_AssistsPage`)

### Abertura

F11 (`ARC_OpenAssists`) abre a página se nenhuma outra estiver aberta e se não houver posse pendente. Funciona com ou sem escaramuça em andamento. Com a tela de troca (E6) ou outra página aberta, F11 não faz nada: só existe uma página por vez (regra da E0).

### Layout (por código)

- Painel central de 640 × 720 px com `COLOR_PANEL` (o jogo continua visível em volta).
- Título `assist.title` (fonte 28).
- Uma linha por item, 40 px de altura, nesta ordem (a mesma da PRG-04), mais a linha de idioma no fim:

| # | Chave em `ARC_Assists` | Rótulo | Fase em que passa a ter efeito |
|---|---|---|---|
| 0 | `autoSwap` | `assist.auto_swap` | 1 |
| 1 | `autoAmmo` | `assist.auto_ammo` | 3 |
| 2 | `regen` | `assist.regen` | 3 |
| 3 | `flightCamera` | `assist.flight_camera` | 2 |
| 4 | `flightLocks` | `assist.flight_locks` | 2 |
| 5 | `orbitAutopilot` | `assist.orbit_autopilot` | 2 |
| 6 | `assistedLanding` | `assist.assisted_landing` | 2 |
| 7 | `simplifiedHeliDamage` | `assist.simplified_heli_damage` | 5 |
| 8 | `autorotation` | `assist.autorotation` | 5 |
| 9 | `impactReticlePilot` | `assist.impact_reticle_pilot` | 5 |
| 10 | `impactReticleDoorGuns` | `assist.impact_reticle_door_guns` | 5 |
| 11 | `dynamicMusic` | `assist.dynamic_music` | 6 |
| 12 | `radioSubtitles` | `assist.radio_subtitles` | 6 |
| 13 | `language` (em `ARC_Settings`) | `assist.language` | 1 |

- Cada linha: rótulo à esquerda (fonte 20) e, à direita, um botão de 140 × 32 px com o estado `assist.on` (cor `COLOR_BUTTON_HL`) ou `assist.off` (cor `COLOR_BUTTON`). Na linha 13, o botão mostra `Português` ou `English`.
- Itens cuja fase ainda não chegou mostram, abaixo do rótulo, o texto `assist.coming_phase` (`Disponível na Fase %1`, fonte 14, `COLOR_TEXT_DIM`). **Continuam clicáveis**: o valor é salvo e vale quando a fase chegar.
- **Regra para as fases seguintes:** cada fase, ao implementar uma assistência, muda o número da coluna "Fase" da tabela acima para a fase atual e passa a ler a chave. A tabela de fases fica no código como um `static const int` por item (array `ARC_AssistsPage.ITEM_PHASE`), comparado a `ARC_Version.CURRENT_PHASE` (constante nova, valor `1` na Fase 1, em `Core/ARC_Version.c`).
- Rodapé: botão `ui.close` e a dica `assist.keys_hint`.

### Controles

- Mouse: clicar no botão da linha inverte o valor (ou alterna o idioma).
- Teclado: cima/baixo escolhem a linha; esquerda/direita/Enter invertem o valor; Backspace fecha. F11 **não** fecha a página: com um menu aberto, só o `ARC_MenuContext` é lido (E0, CORE-T9), e F11 não deve ser acrescentado a ele.

## PRG-04-T2 — Aplicar e salvar

- Cada mudança altera `settings.assists.<chave>` (ou `settings.language`) **na hora** e chama `core.ApplySettings()`:
  1. `settings.Save()` (salva no perfil a cada mudança: são poucos cliques e o arquivo é pequeno);
  2. se o idioma mudou: `ARC_Loc.Init(settings.language)` e a página se reconstrói, para os textos mudarem na hora: `Rebuild()` = `Destroy()` seguido de `Build(m_wMenuRoot)`, com a seleção atual preservada. `ARC_AssistsPage` guarda o `menuRoot` recebido em `Build` no campo `m_wMenuRoot`;
  3. `events.m_OnSettingsChanged.Invoke()`.
- Os módulos leem `settings.assists` **no momento do uso**, sem cópia local. A E6 lê `autoSwap` quando o jogador morre (TRC-01-T1, estado `DEAD_DELAY`), então mudar com a escaramuça em andamento vale para a próxima morte.

## PRG-04-T3 — Persistência e arquivo corrompido

- Nada novo: `ARC_Settings.LoadOrCreate()` (CORE-T5) já faz cópia de segurança `.corrupt.json` e recria com os padrões. Esta etapa só verifica (teste 3).

## Chaves de localização (E8)

| Chave | pt_br | en |
|---|---|---|
| `assist.title` | `Assistências` | `Assists` |
| `assist.on` / `assist.off` | `Ligado` / `Desligado` | `On` / `Off` |
| `assist.coming_phase` | `Disponível na Fase %1` | `Available in Phase %1` |
| `assist.auto_swap` | `Troca automática de corpo` | `Automatic body swap` |
| `assist.auto_ammo` | `Recolha automática de munição` | `Automatic ammo pickup` |
| `assist.regen` | `Regeneração fora de combate` | `Out-of-combat regeneration` |
| `assist.flight_camera` | `Voo pela câmera` | `Camera-directed flight` |
| `assist.flight_locks` | `Trava de altitude e posição` | `Altitude and position lock` |
| `assist.orbit_autopilot` | `Piloto automático em órbita` | `Orbit autopilot` |
| `assist.assisted_landing` | `Pouso assistido` | `Assisted landing` |
| `assist.simplified_heli_damage` | `Dano simplificado de aeronaves` | `Simplified aircraft damage` |
| `assist.autorotation` | `Descida controlada automática` | `Automatic controlled descent` |
| `assist.impact_reticle_pilot` | `Retícula de impacto: armas do piloto` | `Impact reticle: pilot weapons` |
| `assist.impact_reticle_door_guns` | `Retícula de impacto: metralhadoras de porta` | `Impact reticle: door guns` |
| `assist.dynamic_music` | `Música dinâmica` | `Dynamic music` |
| `assist.radio_subtitles` | `Legendas do rádio` | `Radio subtitles` |
| `assist.language` | `Idioma` | `Language` |
| `assist.keys_hint` | `Setas: escolher · Enter ou ←/→: mudar · Backspace: fechar` | `Arrows: select · Enter or ←/→: toggle · Backspace: close` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Abrir no meio da partida | F11 durante o combate abre o menu; todos os 13 itens e o idioma aparecem; os itens de fases futuras mostram `Disponível na Fase N` |
| 2 | Efeito e persistência | Ligar a troca automática, fechar, morrer: troca sem tela (E6 teste 3). Sair do jogo e voltar: o item continua ligado (`settings.json` com `"autoSwap": true`). Mudar o idioma para English: a página e as notificações seguintes ficam em inglês |
| 3 | Arquivo corrompido (RNF-09) | Com o jogo fechado, escrever lixo em `settings.json`. Ao abrir: o jogo inicia, há `settings.corrupt.json` e um `settings.json` novo com os padrões, e uma notificação avisa |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 60–64).

- `UI/ARC_AssistsPage.c`, `Core/ARC_Version.c` (`CURRENT_PHASE = 1`), `ARC_Input.OnOpenAssists`, chaves `assist.*`.
- PRG-04-T3 já estava coberto pelo `ARC_Settings.LoadOrCreate` (cópia `.corrupt.json` e aviso `core.config_corrupt`).

### Desvios

1. **`ApplySettings` fica no `ARC_Runtime`**, dono das preferências; o `ARC_Core.ApplySettings` só delega. Assim o F11 também funcionaria sem o core, se um dia for liberado fora dos mundos do mod.
2. **F11 continua só nos mundos do mod** (o `ARC_Context` só é lido com o `ARC_Core`, regra da E0). "Com ou sem escaramuça" vale dentro desses mundos.
3. **Tabela de fases por função** (`ItemPhase(i)`, um `switch`) em vez de um array `static const`, para não depender de inicializador de array estático no Enforce.
4. **Linha escolhida pelo teclado:** marcada pelo texto amarelo do botão, porque a cor de fundo do botão já mostra Ligado/Desligado.

