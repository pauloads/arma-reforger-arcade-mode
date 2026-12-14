# E3 — Setores com nome, captura e efeitos da frente

> **Objetivo:** a linha deixa de ser fixa. Um setor onde um lado tem o dobro de soldados por 45 s muda de dono. Setores cercados não fazem nascer soldados. A artilharia que perde o setor é refeita atrás da frente. Cada setor tem nome de localidade, ou a coordenada.
> **Requisitos:**
> - FRT-01: setores nomeados; teto de setores; faixa disputada inicial.
> - FRT-02: captura por presença. Critério de aceite: "um setor com 2:1 de presença por 45 s muda de dono, e o log mostra a mudança".
> - FRT-03: efeitos da frente (cerco, surgimento, artilharia, última trincheira).
>
> Tarefas FRT-01-T1 a FRT-01-T3, FRT-02-T1 a FRT-02-T4, FRT-03-T1 a FRT-03-T4.
> **Decisões:** `D-05`, `D-108`, `D-109`, `D-112`; `D-92` (presença só de ativos). **Riscos:** `R-66` (frente parada), `R-84` (nomes), `R-82` (última trincheira).
> **Depende de:** E1 (`FRT` vazio, `front.*`, `m_OnSectorOwnerChanged`); E0, linha S13 da tabela de decisão.
> **Ramo:** `fase-4`.
> **Saída:**
> ```
> [ARC][FRT] Grid sectors=212 cell=250 named=61 band=18 adjacency=4
> [ARC][FRT] Capture start idx=87 name=Morton by=USSR ratio=2.4
> [ARC][FRT] Captured idx=87 name=Morton old=US new=USSR after=45.0s flags=PLAYER_PRESENT
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `front.captureTwoStep` | `false` (captura direta: o setor passa ao atacante; `true`: primeiro vira disputado, depois do atacante, cada passo com o tempo inteiro) | `QT-41` |
| `front.captureRatio` | 2 | `QT-41` |
| `front.captureTimeSec` | 45 | `QT-41` |
| `front.showNames` | `true` (nomes de localidade; sem nome, coordenada) | `QT-42` |

## Regras que valem nesta etapa

- **Um escritor (`D-108`):** só o `FRT` chama `ARC_SectorGrid.SetOwner`, e todo `SetOwner` dispara `m_OnSectorOwnerChanged` no mesmo tick. Confira com `grep -rn "SetOwner(" ArcadeSkirmish/scripts`: só o `FRT` (e a construção da grade, que não usa `SetOwner`).
- **Sem traçado e sem consulta de esfera para a presença.** Ela vem das listas do diretor e do ART, O(soldados), uma vez por tick de 1 s.
- **Vizinhança de 4 em tudo (`D-109`).** Diretor, captura e cerco usam `ARC_Sector.m_aNeighbors`, como já existe. Nenhuma chave `adjacency8`.
- **Planejador do diretor sem lógica nova.** `GetAttackTargets` e `GetOwnedSectors` já leem o dono atual: a frente que anda muda os alvos sozinha.
- **Teto (`D-34`):** nada aqui cria IA além do que o diretor e o ART já criam pelo orçamento. A recriação do ART usa a reserva do dono `ART`.
- **Fim da escaramuça:** a vitória é da E4. Nesta etapa, quando uma facção chega a 0 setores, o `FRT` só escreve `[ARC][FRT] Faction <f> has no sectors (victory in E4)` e para de capturar.
- **Desligável.** `modules.frt = false` mantém os donos iniciais, sem captura. Os nomes também somem (vêm do `FRT`): a tela de troca e a E4 mostram a coordenada.
- **Enforce:** sem ternário; mapas e arrays inicializados; nenhum `CallLater`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `World/ARC_SectorGrid.c` | Teto de setores, faixa "a linha cruza a célula", `SetOwner`, nomes, cache de componentes (FRT-01-T1, FRT-03-T1) |
| `World/ARC_SectorNames.c` | **Novo.** Nomes de localidade (fonte da S13) e coordenada (FRT-01-T2) |
| `Front/ARC_FrontModule.c` | Tick, presença, captura, eventos, `Summary` (FRT-02, FRT-03) |
| `Front/ARC_FrontPresence.c` | **Novo** (sem estado entre ticks). Contagem por setor e facção (FRT-02-T1) |
| `Front/ARC_CaptureState.c` | **Novo.** Estado de captura de um setor (FRT-02-T2) |
| `World/ARC_PositionFinder.c` | Filtro de setor cercado e `strict` da última trincheira (FRT-03-T2) |
| `Support/ARC_FireSupportModule.c` | Recriar o time que perdeu o setor (FRT-03-T3); getter da guarnição (FRT-02-T1) |
| `Core/ARC_Core.c` | `BuildGrid` (`:257`, `:357`): célula efetiva pelo teto (FRT-01-T1) |
| `Core/ARC_Version.c` | `CURRENT_PHASE = 4` |
| `Core/ARC_Debug.c` | `frtProbe = "capture"` (FRT-02-T4) |
| `tools/testes/F4-captura/` | **Novo** preset (FRT-02-T4) |

## 2. Tarefas

## FRT-01-T1 — Teto de setores, faixa disputada e `SetOwner`

**Célula efetiva** (`D-109`). Em `ARC_Core`, antes de `m_Grid.Build(...)` (`:257`, `:357`), escolha a célula com `ARC_SectorGrid.EffectiveCell(radius, cfg.area.sectorSize, cfg.front.maxSectors)`, método estático novo:

```
static float EffectiveCell(float radius, float cell, int maxSectors)
{
    float c = cell;
    while (c < 300 && Math.PI * radius * radius / (c * c) > maxSectors)
        c = Math.Min(300, c + 25);
    return c;
}
```

A estimativa usa a área do círculo, e as células de mar só reduzem. Se, mesmo a 300 m, a grade construída passar do teto:
- `ARC_Log.Warn("FRT", "Grid over cap sectors=<n> cap=<m> cell=300")`;
- segue assim (raio 3.000 m a 300 m dá cerca de 314).

O `area.sectorSize` continua a vontade do usuário; o log mostra a célula efetiva.

**Faixa "a linha cruza a célula"** (`D-109`, divergência resolvida com o juiz A). Em `AssignOwners()` (`World/ARC_SectorGrid.c:207-223`), troque o teste `Math.AbsFloat(d) <= half` por:

```
float reach = half * (Math.AbsFloat(m_vLineNormal[0]) + Math.AbsFloat(m_vLineNormal[2]));
if (Math.AbsFloat(d) <= reach)
    s.m_sOwner = "";
```

`reach` é a meia-largura do quadrado projetada na normal: a linha cruza a célula se e só se `|d| <= reach`. A garantia mínima de setores por facção (`MIN_OWNED`) continua.

**`SetOwner`** (`Count()`, `GetSector()`, `GetCellSize()` e `GetRadius()` já existem):

```
//! Só o FRT chama (D-108). Devolve o dono antigo. Marca a fronteira e os componentes como sujos.
string SetOwner(int index, string newOwner);
int CountOwned(string key);          // hoje protected (:228): passa a público
void GetCorners(int index, out vector a, out vector b);   // cantos mínimo e máximo da célula (E4)
```

**Log da grade**, no `FRT.OnSkirmishStart`, depois da construção e dos nomes: `[ARC][FRT] Grid sectors=<n> cell=<c> named=<k> band=<b> adjacency=4`. O `[ARC][ESC] Grid built ...` do diretor continua.

## FRT-01-T2 — Nomes (S13)

`World/ARC_SectorNames.c`:

```
class ARC_SectorNames
{
    static void Assign(ARC_SectorGrid grid, ARC_CfgFront cfg);   // preenche ARC_Sector.m_sName
    static string Coordinate(ARC_SectorGrid grid, int index);    // "C4": coluna em letra (A..Z, depois AA..), linha 1-based
    static string NameOf(int index);                              // m_sName ou a coordenada; "" sem FRT
}
```

`ARC_Sector` ganha `string m_sName` (vazio = sem localidade).

**Fonte** (a da tabela de decisão da E0, S13):
- **`CIRCLE`.** `SCR_MapEntity.GetMapInstance()` e a consulta de descritores dentro de um círculo do centro da célula, com raio = meia célula. Funciona com o mapa fechado (prova S13(b)). Assinatura confirmada na E0; marcador "[doc online, versão a confirmar]" até lá.
- **`DESCRIPTOR`** (plano B da S13). `QueryEntitiesBySphere` uma vez, no início, com o raio da área. Ficam as entidades com `MapDescriptorComponent` dos tipos aceitos na S13 (cidade, vila, localidade); cada uma dá nome à célula que contém o centro dela.
- **Nenhuma.** Só coordenadas; log `[ARC][FRT] Names off: no locality source (S13)`.

**Regras:**
- cada localidade nomeia uma célula só: a que contém o centro dela, ou, se essa já tem nome, a vizinha sem nome mais próxima;
- célula sem localidade usa a coordenada;
- `front.showNames = false` usa sempre a coordenada.

Custo: uma vez por `StartSkirmish`. Log `[ARC][FRT] Names source=<CIRCLE|DESCRIPTOR|NONE> named=<k> ms=<t>`.

## FRT-01-T3 — Faixa inicial e versão

- A faixa disputada inicial é a da T1. Nenhum outro passo.
- `ARC_Version.CURRENT_PHASE = 4`. O texto de versão aparece onde já aparece hoje.

## FRT-02-T1 — Presença

`Front/ARC_FrontPresence.c`:

```
class ARC_FrontPresence
{
    //! Soma por setor e por facção. Chave do mapa: index * 2 + (0 jogador / 1 inimigo).
    void Count(ARC_Core core, ARC_SectorGrid grid, ARC_CfgFront cfg, notnull map<int, int> outCount,
               notnull set<int> outPlayerSectors, notnull set<int> outLedSquadSectors);
}
```

**Quem conta** (`D-109`, `D-92`):
- os membros `ARC_Util.IsActive` de todos os `ARC_Squad` do diretor;
- a guarnição dos dois times do ART, por um getter novo `ARC_FireSupportModule.GetCrewMembers(string faction, notnull array<IEntity> out)`, porque o `m_Crew` nunca entra no `GetSquads()` (`Support/ARC_MortarTeam.c:68`).

**Peso:**
- o corpo do jogador vale `front.playerWeight` (3);
- personagem dentro de helicóptero a mais de `front.airborneAglM` (5 m) do chão vale 0 (`ARC_VehicleSeat.HeightAboveGround`, E2). Veículo terrestre conta normal.

**Setor:** `grid.GetSectorIndexAt(member.GetOrigin())`; fora da área, ignora.

**Conjuntos auxiliares:**
- `outPlayerSectors`: o setor do corpo do jogador;
- `outLedSquadSectors`: setores com pelo menos um membro do esquadrão que o jogador lidera (`m_bPlayerLeads`).

## FRT-02-T2 — Estado de captura

`Front/ARC_CaptureState.c`:

```
class ARC_CaptureState
{
    int m_iIndex;
    string m_sAttacker;          // facção que está tomando
    float m_fProgress;           // segundos acumulados
    float m_fGrace;              // segundos seguidos sem a condição
    bool m_bPlayerWasIn;         // o jogador esteve no setor em algum tick desta captura
    bool m_bLedSquadWasIn;
    float m_fBestRatio;
}
```

O `FRT` guarda `ref map<int, ref ARC_CaptureState> m_mCapture`. Getter para a E4 (mapa):

```
//! progress 0..1 e atacante; false se não está sendo tomado
bool GetCaptureState(int index, out float progress, out string attacker);
```

**Tick de 1 s, por setor com alguém dentro:**

1. `own` = presença do dono (num setor disputado, 0); `att` = presença da outra facção. Num setor disputado, as duas são candidatas a atacante: vale a de maior presença.
2. **Condição:** `att >= front.captureMinPresence`, e também `own == 0` ou `att >= front.captureRatio × own`.
3. Com a condição:
   - cria o estado, se não existe, e loga `Capture start idx= name= by= ratio=`;
   - se o atacante mudou, recomeça do zero;
   - soma `TICK_SEC` ao progresso, zera a tolerância e guarda as marcas `PlayerWasIn` e `LedSquadWasIn` (`D-109`: conta se esteve em qualquer tick).
4. Sem a condição:
   - soma à tolerância;
   - acima de `front.captureGraceSec` (3 s), apaga o estado com `Capture lost idx= after=`.
5. Ao chegar a `front.captureTimeSec`, captura (T3).

**Setores sem ninguém** não são visitados: o estado deles só some pela tolerância, num laço curto sobre `m_mCapture`.

**`captureTwoStep = true`:** a captura de um setor de outro dono termina em `""` (disputado). Do disputado ao atacante é outra captura, com o tempo inteiro.

## FRT-02-T3 — Mudança de dono e evento

`Capture(ARC_CaptureState st)`:

1. `string old = grid.SetOwner(st.m_iIndex, newOwner)`.
2. `flags`: `PLAYER_PRESENT` se `m_bPlayerWasIn`; `LED_SQUAD_PRESENT` se `m_bLedSquadWasIn`; `PROBE` se veio do `frtProbe`.
3. `events.m_OnSectorOwnerChanged.Invoke(index, old, newOwner, flags)`.
4. Log `[ARC][FRT] Captured idx=<i> name=<n> old=<o> new=<n> after=<s>s flags=<lista>`. A lista vem de um ajudante `ARC_FrontModule.FlagsText(int)`: `PLAYER_PRESENT,LED_SQUAD_PRESENT` ou `-`.
5. Contadores do `Summary`: `captures` (para o lado do jogador) e `lost` (contra). Guarda a hora da última captura, para o `stall`.
6. Recalcula componentes e cerco (FRT-03-T1), uma vez por tick em que houve captura.

O ganho por setor (E5) e o aviso (E4) ouvem o evento; esta etapa não avisa ninguém.

## FRT-02-T4 — Prova rápida e preset

**`debugging.frtProbe = "capture"`** (só com depuração ligada), no primeiro tick depois de 20 s de partida:
- escolhe o setor inimigo da fronteira mais perto do jogador;
- força a condição a favor do jogador, sem mover ninguém, por um tick de presença sintético;
- o caminho normal captura depois de `captureTimeSec`.

Log `[ARC][FRT] Probe capture idx=<i> forced`. Serve para ver evento, aviso e pagamento sem esperar uma ofensiva.

**`tools/testes/F4-captura/`:**
- `config.patch.json`:
  ```
  {"front": {"captureTimeSec": 10}, "debugging": {"enabled": true, "frtProbe": "capture"}}
  ```
- `LEIA.txt`: "Prova a captura e o evento sem esperar a frente. Rodar: `bash tools/fumaca.sh F4-captura 180`. Procure `Probe capture` e `Captured ... flags=PROBE`."

## FRT-03-T1 — Área principal e cerco

Em `ARC_SectorGrid`, com cache sujo a cada `SetOwner`:

```
//! Maior componente conexo (vizinhança de 4) dos setores de key; true = idx está nele.
bool IsInMainArea(int index, string key);
void GetEncircled(string key, notnull out array<int> outIdx);    // setores de key fora da área principal
float DistanceToFrontCached(int index);                          // por BFS a partir da fronteira, refeito só na troca de dono
```

- **Refazer os componentes.** Uma BFS por facção, O(setores), só quando um dono muda. Empate de tamanho: vale o componente com o setor de menor índice.
- **Log por setor que entra no cerco:** `[ARC][FRT] Encircled idx=<i> name=<n> owner=<f>`.
- **Log por setor que sai do cerco:** `[ARC][FRT] Encircle lifted idx=<i>`.
- **Sem efeito no dono.** Um setor cercado continua do dono até ser capturado (`D-109`: "setor aliado, cercado ou não").

## FRT-03-T2 — Surgimento e última trincheira

`World/ARC_PositionFinder.c`:

- **`FindSquadSpawn`** (`:50`). Depois de `GetOwnedSectors`, remove os setores cercados: `grid.IsInMainArea(idx, faction)` falso. Se a lista esvazia, não nasce (o diretor tenta de novo no próximo ciclo). Log DEBUG `[ARC][ESC] Spawn filtered: encircled=<n> left=<m>`.
- **`FindRearSpawn`** e **`FindFriendlyFrontSpawn`**: o mesmo filtro.
- **`FindRingSpawn`** (reforço do jogador, esquadrão comprado): sem filtro, porque o anel é em volta do jogador.
- **Última trincheira** (`D-109`). Se `grid.CountOwned(faction) <= front.lastStandSectors` (2), `CheckPoint` é chamado com `strict = false`: aceita ponto à vista e com inimigo perto, porque senão a facção nunca nasce e a partida para.
  - Log uma vez por entrada nesse estado: `[ARC][FRT] Last stand faction=<f> sectors=<n>`.
  - Log uma vez por saída: `Last stand over faction=<f>`.
  - O estado vem de um getter do `FRT` (`IsLastStand(faction)`), que o `PositionFinder` lê com teste de `null` (FRT desligado = nunca).

## FRT-03-T3 — Artilharia que perde o setor

`Support/ARC_FireSupportModule.c`. O `FRT` não chama o ART; o ART ouve `m_OnSectorOwnerChanged` no `Init` e se desinscreve no `Shutdown`. No evento:

1. Para cada time ativo cuja peça está no setor `index`, com `newOwner != t.m_sFaction`, chama `RelocateTeam(t)`.
2. `RelocateTeam(t)`:
   - termina a missão em curso (`EndMission(t, ...)` com o motivo `RELOCATED`, enum novo do ART);
   - guarda o estoque (`m_iAmmo`);
   - apaga peça, caixa e guarnição pelo caminho do `DeleteTeam` (`:701`), sem deixar sobra (`m_aLeftover` vazio);
   - devolve a reserva pelo `SetExternalReserve("ART", ...)` de sempre;
   - zera `m_fNextSpawnTry`;
   - chama `TrySpawnTeam(t)` **sem a espera de recriação** e com o estoque guardado. Hoje a recriação usa metade (`m_bRespawn`); aqui é o estoque inteiro.
3. Log `[ARC][ART] Team relocated faction=<f> from=<idx> ammo=<n>`.
4. Se a recriação falhar (sem ponto atrás da frente), cai no laço normal de tentativa (`SPAWN_RETRY_SEC`). Log `[ARC][ART] Relocation pending`.

**Por que apagar e recriar** (`D-109`): andar a peça e a guarnição pela IA vanilla exige ordem de embarque e transporte que o ART não tem. Recriar fora da vista, atrás da frente, é o que o `TrySpawnTeam` já faz (`FindRearSpawn`, `:351`).

## FRT-03-T4 — `Summary` e frente parada

- **`Summary`** (formato da E1): `sectors`, `ally`, `enemy`, `contested`, `captures`, `lost`, `stall` (maior intervalo, em minutos, sem captura de nenhum lado), `encircled` (atual), `costMs`.
- **Frente parada** (`R-66`). Se passarem 10 min sem captura nenhuma: `ARC_Log.Warn("FRT", "Front stalled for <m> min")`, uma vez por intervalo. Nesta fase, sem ação automática: o planejador é o mesmo. Se a sessão livre mostrar frente parada, registre e leve a uma `QT` de ritmo.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `SCR_MapEntity.GetMapInstance` | apêndice A (usado pelo `ARC_FireSupportMap`) |
| Consulta de descritores no círculo (`GetInsideCircle` ou equivalente) | **[doc online, versão a confirmar]**; confirmada ou trocada pela S13 |
| `MapDescriptorComponent`, tipo do descritor | **[doc online, versão a confirmar]**; S13 plano B |
| `BaseWorld.QueryEntitiesBySphere` | apêndice A §1 |
| `ScriptInvokerBase.Insert`/`Remove` | `Core/ARC_Events.c` (molde) |

## 4. Chaves de texto

Nenhuma nesta etapa. Os nomes de localidade vêm do mapa, já traduzidos pelo jogo. As coordenadas não se traduzem.

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Setor com 2:1 por 45 s muda de dono (FRT-02) | `Capture start ... ratio=<≥2>` e, 45 s depois, `Captured ... after=45.0s` | `grep "\[FRT\] Capture\|Captured"`; preset `F4-captura` |
| O log mostra a mudança (FRT-02) | a linha `Captured` com `old=` e `new=` | idem |
| Nomes (FRT-01) | `Grid sectors=... named=<k > 0>` em Everon e em Arland; `Names source=` | `grep "Grid sectors\|Names source"` |
| Teto de setores | `sectors <= 320` com raio 3.000 m | `fumaca.sh` com raio máximo |
| Faixa | `band=` maior que antes (a linha cruza a célula) | comparar com o `Grid built` do `ESC` |
| Um escritor | `grep -rn "SetOwner(" ArcadeSkirmish/scripts` só no `FRT` | estático |
| Cerco (FRT-03) | `Encircled idx=` e `Spawn filtered: encircled=` | sessão livre longa |
| ART (FRT-03) | `Team relocated ... ammo=` depois de um `Captured` no setor do time | sessão livre; ou `frtProbe` no setor do ART |
| Última trincheira | `Last stand faction=` quando uma facção cai a 2 setores | preset `F4-vitoria` (E4) |
| Custo | `[ARC][FRT] Summary ... costMs=` < 0,3 ms | `bash tools/log.sh` |
| RNF-05 | `RNF05-sem-frt`: nenhum `Captured`, nenhuma exceção | `fumaca.sh RNF05-sem-frt 120` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E3 (captura)
O que mudou: a frente anda. Um setor onde um lado tem o dobro de soldados por 45 s muda de dono.
  Os setores agora têm nome de localidade (ou coordenada "C4"). Setores cercados não fazem nascer
  inimigos; a artilharia que perde o setor reaparece atrás da linha. Ainda não há cores no mapa nem
  aviso de captura (próxima etapa).
Experimente à vontade: jogue 20–30 min com intensidade média e avance com seu esquadrão sobre um setor
  inimigo; veja se os aliados também empurram sem você.
Padrões em uso: captura direta, 2:1, 45 s (front.captureTwoStep, captureRatio, captureTimeSec).
O que o agente vai ler: "Capture start" / "Captured ... after=45s"; "Encircled"; "Team relocated";
  "Summary ... captures= lost= stall=".
```

## Registro de implementação

*(vazio — preencher ao concluir: fonte dos nomes e quantos setores nomeados em cada mapa; célula efetiva por raio; maior `stall` observado; quadro de evidências marcado)*
