# E4 — Setores no mapa, avisos de captura e fim da escaramuça

> **Objetivo:**
> - O mapa (M) pinta a frente: azul para os setores aliados, vermelho para os inimigos, amarelo para os disputados; o setor em captura pisca.
> - O jogador perto de uma captura, ou dentro dela, vê "Setor Morton capturado" e a frase de rádio em texto.
> - Quando um lado fica sem setores, abre a tela de resultado, que oferece **Recomeçar** e **Contraofensiva**.
>
> **Requisitos:**
> - FRT-04 (critério: "a mudança de dono aparece no mapa em até 2 s e o aviso aparece para o jogador perto");
> - FRT-05 (critério: "perder o último setor encerra a escaramuça com a tela de resultado; Recomeçar e Contraofensiva funcionam").
>
> Tarefas FRT-04-T1 a FRT-04-T4, FRT-05-T1 a FRT-05-T5.
> **Decisões:** `D-110`, `D-111`, `D-120`; `D-108`. **Riscos:** `R-67` (desenho do mapa), `R-68` (vitória rara), `R-77` (página de resultado × troca), `R-80` (vazamento da §1.4).
> **Depende de:** E3 (captura, `GetCaptureState`, `GetCorners`, componentes). A prova P14 (custo do desenho) é medida aqui, na primeira sessão livre.
> **Ramo:** `fase-4`.
> **Saída:**
> ```
> [ARC][FRT] Map draw sectors=212 polys=41 ms=0.6
> [ARC][FRT] Notify captured idx=87 name=Morton dist=420
> [ARC][FRT] Decided winner=US t=1843s sectorsWithPlayer=6
> [ARC][FRT] Result option=COUNTER returned=19
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `front.mapStyle` | `"FILL"`, com cores translúcidas (`"LINE"`: só o contorno de cada setor) | `QT-42` |
| `front.mapAlpha` | 0,25 | `QT-42` |
| `front.blinkCapturing` | `true`, período `front.blinkPeriodSec = 1.0` | `QT-42` |
| `front.drawOnMinimap` | `false` (a chave existe; `true` só escreve `Minimap drawing not implemented`, uma vez) | `QT-42` |
| `front.notifyRadiusM` | 1000 (o aviso aparece até 1 km, ou sempre que o jogador esteve no setor) | `QT-43` |
| `front.notifyDurationSec` | 4 | `QT-43` |
| `front.hudCaptureBar` | `false` | `QT-43` |
| `front.resultShowSectors` | `true` | `QT-44` |
| `front.resultShowPoints` | `true` | `QT-44` |

## Regras que valem nesta etapa

- **§1.4 (`D-111`):**
  - a tela de resultado não mostra contagem de abates, de nenhum lado;
  - nenhum aviso desta etapa fala de abate;
  - os pontos só aparecem como total ganho na partida.
- **Desenho só com o mapa grande aberto** e só refeito quando o mapa mexe (pan ou zoom), quando um dono muda ou a cada piscada. A lógica do `FRT` nunca toca em widget: o `ARC_FrontMap` lê os getters.
- **`DECIDED` não pausa o jogo.** A IA viva continua a lutar, mas o diretor não cria esquadrões nem dá ordens novas, e o `FRT` não captura.
- **Uma página por vez.** A tela de resultado tem prioridade sobre a de troca (`R-77`):
  - se o jogador morrer em `DECIDED`, o `TRC` fica em `DEAD_DELAY` até a escolha;
  - a troca voluntária é recusada (`reason=decided`, E2).
- **Frase de rádio em texto** (`D-120`): sai pelo `ARC_Notify`, com o prefixo "Rádio:", até a Fase 6.
- **Desligável.** `modules.frt = false`: sem mapa, sem aviso, sem vitória. A partida dura até o usuário encerrar pelo F10, como hoje.
- **Enforce:** sem ternário; `ref` nos `PolygonDrawCommand` guardados; `CallLater` do atraso da tela removido no `OnSkirmishEnd` e no `Shutdown`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Front/ARC_FrontMap.c` | **Novo.** Camada do mapa (FRT-04-T1, T2) |
| `Input/ARC_Input.c` | `ARC_FrontMap.StaticUpdate()` ao lado do `ARC_FireSupportMap.StaticUpdate()` (`:19`) |
| `UI/ARC_SwapPage.c` | Retângulos guardados e recoloridos a cada 1 s, com piscada (FRT-04-T3) |
| `Front/ARC_FrontModule.c` | Avisos (FRT-04-T4); detecção da vitória, contraofensiva, sonda `victory` (FRT-05) |
| `Core/ARC_Core.c` | `IsDecided()`, `GetWinner()`, `SetDecided`, `ClearDecided`, `RestartSameSetup()` (FRT-05-T1, T3) |
| `Director/ARC_DirectorModule.c` | `SpawnStep` e `m_Planner.Tick` pulados em `DECIDED` (FRT-05-T1) |
| `Player/ARC_BodySwapModule.c` | `ChooseOrReinforce` espera em `DECIDED` (FRT-05-T1) |
| `UI/ARC_ResultPage.c` | **Novo.** Tela de resultado (FRT-05-T2) |
| `UI/ARC_FrontHud.c` | **Novo**, só com `hudCaptureBar = true` (FRT-04-T4) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F4-vitoria/` | **Novo** preset (FRT-05-T5) |

## 2. Tarefas

## FRT-04-T1 — Camada do mapa (`ARC_FrontMap`) e P14

Molde: `Support/ARC_FireSupportMap.c` (abertura e fechamento por `SCR_MapEntity.GetOnMapOpen/Close`, `:43-44`; `CreateCanvas`, `:188-222`; `Update` por quadro, `:248`).

```
class ARC_FrontMap
{
    protected static const int ROOT_SORT = 9390;          // abaixo do ART (9400), D-110
    protected Widget m_wRoot;
    protected CanvasWidget m_wCanvas;
    protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
    protected ref array<ref PolygonDrawCommand> m_aPolys = {};   // reaproveitados entre redesenhos
    protected ref array<ref LineDrawCommand> m_aLines = {};      // estilo LINE
    protected bool m_bOpen;
    protected bool m_bDirty;                                // dono mudou
    protected float m_fLastZoom; protected float m_fLastPanX; protected float m_fLastPanY;
    protected bool m_bBlinkOn; protected float m_fBlinkAcc;
    protected bool m_bMinimapWarned;

    void Init();      // GetOnMapOpen/Close; inscreve-se em m_OnSectorOwnerChanged (marca m_bDirty)
    void Shutdown();
    static void StaticUpdate();
    void Update(float dt);
}
```

O `FRT` cria e é dono do `ARC_FrontMap` (`Init` no `Init` do módulo, `Shutdown` no dele). `StaticUpdate` lê `ARC_FrontModule.Get()`, testando `null`.

**`OnMapOpen(MapConfiguration config)`:**
- só age no mapa grande, que é o mesmo teste do ART (`SCR_MapEntity.GetMapInstance().IsOpen()` com a configuração de tela cheia, em vez do minimapa). Leia como o `ARC_FireSupportMap` distingue e copie;
- com `drawOnMinimap = true`, escreve `[ARC][FRT] Minimap drawing not implemented` uma vez;
- depois, `CreateCanvas()`, `m_bDirty = true`.

**Projeção afim de 3 pontos** (`D-110`):
- a cada redesenho, `mapEnt.WorldToScreen` só em três pontos: o canto mínimo da grade, +1 célula em X e +1 célula em Z;
- dali saem a origem e os dois vetores de tela por célula;
- cada canto de célula é `origem + gx × vx + gz × vz`.

Isso troca centenas de chamadas `WorldToScreen` por três.

**Polígonos fundidos:**
- para cada linha `gz` da grade, percorra `gx` e junte as células contíguas de mesmo dono num retângulo só (4 vértices);
- setores em captura ficam fora do retângulo e são desenhados à parte, para piscar;
- o número de polígonos é o `polys=` do log.

**Cores**, ARGB com alfa = `mapAlpha × 255`:
- aliado `0x4A90E2`;
- inimigo `0xE24A4A`;
- disputado `0xE2B84A`.

São as mesmas cores da `ARC_SwapPage` (`:115-119`).

**Estilo `LINE`:** em vez de polígonos, `LineDrawCommand` fechado por retângulo fundido, largura 2, alfa 0,8.

**Quando redesenhar** (`Update(dt)`, por quadro, só com o mapa aberto):
1. `m_bDirty`;
2. zoom ou pan mudaram: compare `WorldToScreen` do canto mínimo com o último valor;
3. a piscada virou (a cada `blinkPeriodSec / 2`, com `blinkCapturing`).

Sem nenhum dos três, não faz nada.

Na piscada, só os polígonos dos setores em captura trocam de cor: a cor do atacante com `m_bBlinkOn`, a do dono sem ele. O `GetCaptureState` (E3) dá o atacante.

**P14 (custo).** Cada redesenho mede `System.GetTickCount()` antes e depois. O primeiro redesenho de cada abertura escreve `[ARC][FRT] Map draw sectors=<n> polys=<p> ms=<t>`. Com `logging.frt = DEBUG`, todos escrevem.
- **Meta:** < 2 ms por redesenho com 320 setores.
- **Plano B:** acima disso, desenhe uma célula por polígono só para os setores dentro da tela (recorte pelo retângulo da tela) e registre.
- **Plano C** (`R-67`): o `CanvasWidget` não aparece sobre o mapa. Use o plano da `ARC_SwapPage` como "mapa da frente", aberto por um item novo no F10, e registre.

## FRT-04-T2 — Nomes no mapa

O mapa do jogo já escreve os nomes das localidades. A camada **não** escreve texto: nomes duplicados poluem o mapa. `front.showNames` vale para os avisos, a tela de troca e a de resultado, não para o desenho.

## FRT-04-T3 — Plano da tela de troca recolorido

`UI/ARC_SwapPage.c`, `BuildSectors` (`:105-125`):
- guarda os widgets criados num `ref array<Widget> m_aSectorRects` e o índice de cada um;
- **não** os recria no `Rebuild`;
- no `Update`, a cada `REFRESH_SEC`, recolore cada retângulo pela cor do dono atual (`SetColor`), com a piscada do setor em captura;
- refaz os retângulos só se a quantidade de setores mudar (recomeço com a página aberta, que não deve acontecer).

## FRT-04-T4 — Avisos de captura

O `FRT` ouve o próprio evento depois de dispará-lo, para manter a ordem: evento → aviso. Em `NotifyCapture(index, old, new, flags)`:

1. **Lado do jogador.** Se `new` é a facção do jogador, o texto é `frt.captured` ("Setor %1 capturado"). Se `old` era a do jogador, é `frt.lost` ("Setor perdido: %1"). Outros casos, como inimigo para disputado no `captureTwoStep`, usam `frt.contested` ("Setor %1 em disputa").
2. **Quem recebe.** O aviso só aparece se:
   - `flags & PLAYER_PRESENT`;
   - ou a distância XZ do corpo do jogador ao centro do setor é ≤ `notifyRadiusM`.
3. **Mensagem.** `ARC_Notify.Show(texto + "\n" + rádio, notifyDurationSec)`. A linha de rádio é `frt.radio_captured` ou `frt.radio_lost` ("Rádio: tomamos %1, consolidar"), uma frase por caso, sem sorteio.
4. **Log.** `[ARC][FRT] Notify captured|lost|contested idx=<i> name=<n> dist=<m>`. Sem aviso, `Notify skipped idx=<i> dist=<m>` (DEBUG).

O nome vem de `ARC_SectorNames.NameOf(index)` (E3).

**Barra de captura no HUD** (`hudCaptureBar = true`; desligada por padrão):
- `UI/ARC_FrontHud.c` cria uma linha de texto na camada do HUD herdado (10000), no topo ao centro: "Capturando Morton  ▮▮▮▯▯ 60%";
- aparece só com o corpo num setor com `GetCaptureState` verdadeiro;
- é atualizada a cada 0,25 s pelo `ARC_Input`, como os outros `StaticUpdate`.

Desligada, nada é criado.

## FRT-05-T1 — Subestado `DECIDED`

`ARC_Core`:

```
protected bool m_bDecided;
protected string m_sWinner;
bool IsDecided();
string GetWinner();
void SetDecided(string winner);     // o FRT ou, com ARC_MatchRules.m_bFrontDecides falso (sobrevivencia e caca ao oficial, fase-6-1/E5), o EVT; nunca os dois na mesma partida; m_bDecided = true
void ClearDecided();                // contraofensiva
```

`StartSkirmish` e `EndSkirmish` zeram `m_bDecided`. O `ARC_ECoreState` **não** ganha valor novo, porque `RUNNING` continua valendo para tudo o que já testa `IsRunning()` (`D-111`).

**Detecção** (`FRT.Tick`, depois das capturas). Se `grid.CountOwned(playerFaction) == 0` ou `CountOwned(enemyFaction) == 0`:
- vencedor = a outra facção (empate impossível: uma captura por vez);
- `core.SetDecided(winner)`;
- `events.m_OnSkirmishDecided.Invoke(winner)`;
- log `[ARC][FRT] Decided winner=<f> t=<s>s sectorsWithPlayer=<n>`;
- `GetGame().GetCallqueue().CallLater(OpenResult, resultDelaySec × 1000)`.

O setor disputado não é "próprio": um lado com só disputados perdeu.

**Efeitos de `DECIDED`:**
- `ARC_DirectorModule.Tick` (`:98-107`): pula `SpawnStep()` e `m_Planner.Tick()` com `m_Core.IsDecided()`. `RefreshSquads`, a limpeza e o contato continuam;
- o ART não dispara missão nova (`RequestFire` devolve um motivo novo `DECIDED`; a iniciativa inimiga para);
- o `FRT` não captura;
- `ARC_BodySwapModule.ChooseOrReinforce` (`:155`): com `IsDecided()`, fica em `DEAD_DELAY` sem abrir a tela de troca nem contar o reforço. Volta a valer no `ClearDecided` ou no recomeço.

## FRT-05-T2 — Tela de resultado (`ARC_ResultPage`)

`UI/ARC_ResultPage.c`, uma `ARC_Page` no `ARC_PanelMenu`, como a `ARC_SwapPage`. `OpenResult()` fecha qualquer página aberta (`ARC_PanelMenu.OpenWithPage` já fecha) e abre esta.

**Conteúdo**, de cima para baixo, com `ARC_UiKit`:

| Linha | Fonte | Chave de liga |
|---|---|---|
| "Vitória" ou "Derrota" e o nome da facção vencedora | `GetWinner()` | sempre |
| Tempo de partida (`mm:ss`) | `ARC_Util.Now() - m_fSkirmishStart` (`Core/ARC_Core.c:33`) | sempre |
| Setores que você ajudou a tomar: N | contador do `FRT`: capturas a favor com `PLAYER_PRESENT` | `resultShowSectors` |
| Pontos ganhos na partida: N | `REQ.GetEarnedThisSkirmish()` (E5); sem `REQ`, a linha some | `resultShowPoints` |
| Melhor sequência: N | só com o `SEQ` (4.1) | `resultShowStreak` |

**Nenhuma linha de abates** (`D-111`, `R-80`). Confira com `grep -n "kill" UI/ARC_ResultPage.c`, que deve vir vazio.

**Botões:**
- **"Recomeçar"** (id `restart`, primário);
- **"Contraofensiva"** (id `counter`), que só aparece se a contraofensiva for possível (FRT-05-T4, pré-teste);
- Backspace não fecha.

Teclas: Enter = Recomeçar; Espaço = Contraofensiva (`OnQuick`).

Log ao abrir: `[ARC][FRT] Result shown winner=<f> counterAvailable=<bool>`.

## FRT-05-T3 — Recomeçar

`ARC_Core.RestartSameSetup()`:
- copia o `m_ActiveSetup` num `ARC_SkirmishSetup` novo (`CopyFrom`, `Config/ARC_Settings.c:23`);
- chama `RequestStart(copy, false, err)`. Ele já faz `EndSkirmish`, `DetachForRestart` e `StartSkirmish` (`Core/ARC_Core.c:377-387`).

Se a área mudou de raio por centro do jogador, vale o centro **original** (`centerMode` e o centro gravado). Assim o recomeço usa a mesma área. A carteira zera (`D-105`).

Log `[ARC][FRT] Result option=RESTART`. Com erro, o aviso do `err` e a página continua aberta.

## FRT-05-T4 — Contraofensiva

**Dono inicial.** No `OnSkirmishStart`, o `FRT` guarda `ref array<string> m_aInitialOwner`, uma entrada por setor, depois da construção da grade.

`bool PlanCounter(string loser, notnull out array<int> outIdx)`:

1. **Candidatos:** setores com `m_aInitialOwner[i] == loser`.
2. **Quantos:** `n = Math.Max(1, Math.Round(candidatos × counterReturnFrac))` (0,3).
3. **Excluídos:** setores com o centro a menos de `counterKeepFromPlayerM` (300 m) do jogador.
4. **Ordem e contiguidade.** Começa pelo candidato mais longe do jogador que toque a borda da área (tenha menos de 4 vizinhos) e cresce por BFS na vizinhança de 4, dentro dos candidatos, do mais longe para o mais perto do jogador, até `n`.
   - Se a BFS travar antes de `n`, recomeça do próximo candidato de borda mais longe, até 3 sementes.
5. **Resultado.** Devolve falso se não chegar a 2 setores (o mínimo para o diretor criar esquadrões). Nesse caso o botão não aparece.

`StartCounter()`:
- `SetOwner` em cada setor, com `flags = COUNTER_OFFENSIVE`, disparando o evento um por um (o aviso da T4 não sai para `COUNTER_OFFENSIVE`; a E5 não paga);
- `core.ClearDecided()`;
- a reserva do diretor volta a valer sozinha;
- o ART do perdedor é refeito, se não existe, pelo laço normal;
- log `[ARC][FRT] Result option=COUNTER returned=<n> seeds=<k>`;
- aviso `frt.counter_started` ("Contraofensiva: o inimigo retomou %1 setores") por 6 s.

Os componentes e o cerco são recalculados como em qualquer troca de dono.

**A carteira não zera** (`D-105`). A sequência da 4.1 também não.

## FRT-05-T5 — Prova rápida da vitória

**`debugging.frtProbe = "victory"`:**
- aos 20 s de partida, o `FRT` captura de uma vez (`flags = PROBE`) todos os setores inimigos, menos um, com um `SetOwner` por setor;
- deixa o último à captura normal, com o tempo da configuração;
- log `[ARC][FRT] Probe victory left=<idx>`.

A última trincheira (E3) vale: o inimigo nasce com `strict = false` no último setor.

**`tools/testes/F4-vitoria/`:**
- `config.patch.json`:
  ```
  {"front": {"captureTimeSec": 15, "resultDelaySec": 1}, "debugging": {"enabled": true, "frtProbe": "victory"}}
  ```
- `LEIA.txt`: "Força o fim da escaramuça. Rodar `bash tools/fumaca.sh F4-vitoria 240`. Procure `Probe victory`, `Last stand`, `Decided winner=` e `Result shown`. A escolha da opção exige o usuário; o resto não."

O `ARC_Debug` ganha uma ação de depuração (`Action4` ou a primeira livre, `Core/ARC_Debug.c`) que escolhe "Contraofensiva" na página aberta. Assim, a fumaça pode passar pelo caminho inteiro com `-arcDebug`. Registre a ação usada.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `SCR_MapEntity.GetOnMapOpen/Close`, `GetMapInstance`, `IsOpen`, `WorldToScreen` | `Support/ARC_FireSupportMap.c:43-44`, `:252-269` |
| `CanvasWidget.SetDrawCommands`, `PolygonDrawCommand`, `LineDrawCommand` | `Support/ARC_FireSupportMap.c:197-222`, `:286` |
| `ARC_UiKit.MakeRootFrame`, `MakeRect`, `MakeText` | `UI/ARC_UiKit.c` |
| `Widget.SetColor` | apêndice A (widgets); se o compilador recusar, recrie o retângulo com a cor nova e registre |
| `ScriptCallQueue.CallLater`/`Remove` | `00` §7.1 |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `frt.captured` | Setor %1 capturado | Sector %1 captured |
| `frt.lost` | Setor perdido: %1 | Sector lost: %1 |
| `frt.contested` | Setor %1 em disputa | Sector %1 contested |
| `frt.radio_captured` | Rádio: tomamos %1, consolidar a posição | Radio: %1 is ours, consolidate |
| `frt.radio_lost` | Rádio: perdemos %1, recuar e reagrupar | Radio: we lost %1, fall back and regroup |
| `frt.capturing` | Capturando %1 | Capturing %1 |
| `frt.result_victory` | Vitória | Victory |
| `frt.result_defeat` | Derrota | Defeat |
| `frt.result_winner` | Vencedor: %1 | Winner: %1 |
| `frt.result_time` | Duração: %1 | Duration: %1 |
| `frt.result_sectors` | Setores que você ajudou a tomar: %1 | Sectors you helped take: %1 |
| `frt.result_points` | Pontos ganhos: %1 | Points earned: %1 |
| `frt.result_streak` | Melhor sequência: %1 | Best streak: %1 |
| `frt.result_restart` | Recomeçar | Restart |
| `frt.result_counter` | Contraofensiva | Counter-offensive |
| `frt.counter_started` | Contraofensiva: o inimigo retomou %1 setores | Counter-offensive: the enemy retook %1 sectors |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Mudança no mapa em até 2 s (FRT-04) | redesenho no quadro seguinte ao evento: `Map draw` (DEBUG) com t − t(`Captured`) < 2 s | `logging.frt = DEBUG`, sessão com o mapa aberto |
| Aviso para quem está perto (FRT-04) | `Notify captured` com `dist <= 1000` ou depois de uma `Captured ... flags=PLAYER_PRESENT`; `Notify skipped` com `dist > 1000` | `grep "Notify "` |
| Custo do desenho (P14) | `Map draw ... ms=` < 2 com o número de setores da partida | primeira abertura do mapa |
| Fim com a tela de resultado (FRT-05) | `Decided winner=` e, `resultDelaySec` depois, `Result shown` | preset `F4-vitoria` |
| Recomeçar (FRT-05) | `Result option=RESTART` seguido de `StartSkirmish` e `Wallet reset` | sessão livre ou ação de depuração |
| Contraofensiva (FRT-05) | `Result option=COUNTER returned=<≥2>` e depois novos `Spawned` do perdedor | idem |
| §1.4 | nenhuma linha de abate na página; `grep -n "kill" UI/ARC_ResultPage.c` vazio | estático e registro |
| Diretor parado em `DECIDED` | nenhum `Spawned`/ordem nova entre `Decided` e a escolha | `grep` por intervalo de tempo |
| Página × troca (`R-77`) | morte em `DECIDED`: nenhuma `ARC_SwapPage` antes da escolha | sessão livre |
| RNF-05 | `RNF05-sem-frt`: sem mapa, sem `Decided`, sem exceção | `fumaca.sh RNF05-sem-frt 120` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E4 (mapa, avisos e fim)
O que mudou: o mapa (M) mostra a frente em cores (azul nosso, vermelho deles, amarelo em disputa) e
  o setor em captura pisca. Perto de uma captura (1 km), ou dentro dela, aparece "Setor X capturado"
  com uma frase de rádio. Quando um lado fica sem setores, aparece a tela de resultado: Recomeçar
  ou Contraofensiva (o perdedor retoma 30% do lado dele, longe de você).
Experimente à vontade: abra o mapa durante uma captura; jogue até um lado perder (ou peça o
  preset de vitória rápida); escolha Contraofensiva e jogue mais um pouco.
Padrões em uso: cores translúcidas 25% (front.mapStyle/mapAlpha), piscando (front.blinkCapturing),
  aviso a 1 km por 4 s (front.notifyRadiusM/notifyDurationSec), sem barra no HUD (front.hudCaptureBar),
  resultado com setores e pontos (front.resultShow*).
O que o agente vai ler: "Map draw ... ms=" (custo do desenho), "Notify captured", "Decided winner=",
  "Result option=".
```

## Registro de implementação

*(vazio — preencher ao concluir: como o ART distingue mapa grande e minimapa e se o mesmo teste serviu; números da P14 por raio; ação de depuração usada para a opção; quadro de evidências marcado)*
