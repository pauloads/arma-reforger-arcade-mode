# E11 — Fase 1.2: apoio de morteiro (ART)

> **Objetivo:** um time de morteiro por lado. Só o jogador pede fogo do time aliado, pela roda (T) e pelo mapa (`D-59`, `D-66`).
>
> **Requisitos:** ART-01 a ART-04 (especificação funcional §4.10), INF-03 (submenu novo na roda).
> **Decisões:** `D-59` a `D-61` (fase, módulo), `D-64` (teclas), `D-66` a `D-69`. **Riscos:** `R-26`, `R-28` a `R-30`, `R-34`. **Questões:** `QT-16`.
> **Origem:** sabatina 5 (`10-sabatina-5-2026-12-11.md`).
> **Depende de:**
> - E3 (diretor: orçamento, `ARC_PositionFinder`, `ARC_Visibility`, `ARC_Cleanup`);
> - E7 e E10 (roda com submenus, `ARC_AimPoint`);
> - EM (gancho de destruição `m_OnEntityDestroyed`).
>
> **Fora da E11:**
> - pagamento em pontos (não há carteira nem recompensa por abate desde a `D-44`; ver `D-69`);
> - barragem da SEQ-02 (Fase 4, independente, `D-66`);
> - granadas de fumaça e iluminação;
> - frase falada no rádio (ATM-02, Fase 6);
> - o jogador operar o morteiro com as próprias mãos (é vanilla e continua como está).

## Ordem e portões

| Bloco | Conteúdo | Portão |
|---|---|---|
| A | ART-01 e ART-03 (time, munição, recriação), ART-02 pela roda, `CORE-T12` (reserva no diretor) | **Prova S5** (ART-02-T0). Se reprovar, vale o plano B, tiro simulado (`D-66`), numa segunda rodada (ver ART-02-T0) |
| B | ART-02 pelo mapa; desenho no mapa (posição, alcance, área) | **Prova S6** (ART-02-T5). Se o clique reprovar, o pedido pelo mapa sai e o desenho fica. Se o mapa não abrir no mundo do mod, o agente acrescenta o `SCR_MapConfigComponent` ao prefab do modo de jogo (H-40) e repete |
| C | ART-04 (morteiro inimigo, P2, desligado por padrão) | Nenhum. Só roda com a chave ligada |
| D | Testes pendentes da E10 (B1–B5, B7–B9, escotilha, C1 com luneta, C2 com o AK-74 a ~100 m) | Os portões da E10 continuam valendo |

**Como as provas são feitas** (igual à E10): o usuário só faz testes de gameplay. O código final já registra no log, em nível Debug, tudo o que S5 e S6 precisam. O pedido de teste começa pelos passos das provas. Se uma prova reprovar, o agente aplica o portão sem pedir outra rodada, exceto o plano B da S5, que é código novo e volta ao usuário.

O agente compila depois de cada bloco (`& tools\compilar.ps1`). A E11 não mexe no patch de input: nenhuma tecla nova (`D-64`).

## Arquivos

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `Support/ARC_FireSupportModule.c` | `ARC_FireSupportModule : ARC_Module` (ID `ART`, tick 0,5 s) | Times, pedidos, missões, recriação, morteiro inimigo |
| `Support/ARC_MortarTeam.c` | `ARC_MortarTeam`, `ARC_EMortarState` | Estado de um time (um por lado) |
| `Support/ARC_FireMission.c` | `ARC_FireMission` | Estado de uma missão em andamento |
| `Support/ARC_FireSupportMap.c` | `ARC_FireSupportMap` | Desenho no mapa e leitura do clique (UI, por quadro só com o mapa aberto) |
| `Core/ARC_Module.c` | (alteração) | Registro do `ART` depois do `PRG` |
| `Core/ARC_Core.c` | (alteração) | `GetFireSupport()` |
| `Director/ARC_DirectorModule.c` | (alteração) | `CORE-T12`: reserva externa no teto (`D-67`) |
| `Director/ARC_SquadFactory.c` | (alteração) | `SpawnCrew` (guarnição sem formação de esquadrão) |
| `Director/ARC_WaypointUtil.c` | (alteração) | `Create` passa a público (waypoint num grupo sem `ARC_Squad` registrado) |
| `World/ARC_PositionFinder.c` | (alteração) | `FindRearSpawn` |
| `UI/ARC_CommandWheelPage.c` | (alteração) | Submenu "Apoio de fogo" e a roda só de apoio (`QT-16`) |
| `Input/ARC_Input.c` | (alteração) | T abre a roda só de apoio quando o jogador não lidera (`QT-16`) |
| `Input/ARC_Input.c` ou `ARC_Runtime` | (alteração) | Chama `ARC_FireSupportMap.Update()` a cada quadro (só faz algo com o mapa aberto) |
| `Config/ARC_Config.c` | (alteração) | `modules.art` e `ARC_CfgArt` |
| `Core/ARC_Resources.c` | (alteração) | Waypoint, morteiros e caixas |
| `Core/ARC_LocTable.c` | (alteração) | Chaves `art.*` |
| `Core/ARC_Events.c` | (alteração) | `m_OnFireSupportKill` (`D-69`) |
| `Prefabs/ARC/ARC_GameMode_Skirmish.et` | (alteração condicional, H-40) | `SCR_MapConfigComponent`, só se a S6 mostrar que o mapa não abre |

---

## CORE-T12 — Reserva do apoio no teto de IA (`D-67`)

O diretor tem **uma** subtração de reserva: `ReservedSlots()`. Ela ganha uma parcela externa:

```c
protected int m_iExternalReserve;   // vagas reservadas por outros modulos (ART)

void SetExternalReserve(int n) { m_iExternalReserve = Math.Max(0, n); }

int ReservedSlots()
{
	if (!m_Intensity)
		return 0;
	return m_Intensity.squadSizeMin * Cfg().director.reinforcementReserveSquads + m_iExternalReserve;
}
```

- **O esquadrão do jogador também respeita a parcela externa.** Em `AllowedSquadSize`, o ramo `forPlayerSquad` passa a `freeAll = cap - TotalAlive() - m_iExternalReserve`.
- **O ART chama `SetExternalReserve(art.crewSize * 2)`** no `OnSkirmishStart`, e `SetExternalReserve(0)` no `OnSkirmishEnd` e no `Shutdown`.
  - A reserva vale enquanto o módulo estiver ligado, com ou sem time vivo. Assim, a recriação nunca espera vaga nem toma vaga de reforço (`D-67`).
  - A guarnição não entra em `CountAlive`, porque não é um esquadrão do diretor. Quem a conta no teto é a reserva.
- O log de recusa de surgimento já mostra `reserve N`. Com o ART ligado, o número sobe em 4.
- **Sem diretor** (`modules.esc = false`): o ART não cria time e registra uma vez `Info: no director, mortar teams disabled`. A roda mostra a entrada de apoio em cinza, com o motivo.

> **Nota (Fase 4, `D-112`):** na `fase-4/E1` (CORE-T23), a reserva externa passa a ser por dono: `SetExternalReserve(n)` vira `SetExternalReserve("ART", n)` (e `SetExternalReserve("ART", 0)` no fim), e o `m_iExternalReserve` vira um mapa somado por `ExternalReserveTotal()`. O ramo `forPlayerSquad` vira o modo `PLAYER_REINFORCEMENT` de `ARC_EBudgetMode`.

## ART-01 — Time de morteiro no mapa

### ART-01-T1 — Módulo e estado

- `ARC_FireSupportModule : ARC_Module`: `GetId() = "ART"`, `GetTickInterval() = 0.5`, sem dependências declaradas (a falta do ESC é tratada como acima).
- **Registro** em `ARC_ModuleRegistry.Build` depois do `PRG`: `if (cfg.modules.art) candidates.Insert(new ARC_FireSupportModule());`.
- **Getter:** `ARC_Core.GetFireSupport()` devolve `ARC_FireSupportModule.Cast(m_Registry.Find("ART"))`, que é `null` com o módulo desligado. O INF e a UI sempre testam `null` (`D-60`).
- **Estado de um time:**

```c
enum ARC_EMortarState { NONE, ALIVE, DEAD_WAIT }

class ARC_MortarTeam
{
	string m_sFaction;
	ResourceName m_sMortarPrefab;
	ResourceName m_sBoxPrefab;
	IEntity m_Mortar;
	IEntity m_Box;
	ref ARC_Squad m_Crew;            // ARC_Squad proprio do ART; NUNCA entra em director.GetSquads()
	int m_iAmmo;
	ARC_EMortarState m_eState;
	float m_fRespawnAt;              // ARC_Util.Now() + respawnSec, em DEAD_WAIT
	bool m_bPlayerSide;
	ref ARC_FireMission m_Mission;   // null = livre
}
```

**Por que a guarnição é um `ARC_Squad` fora do diretor:** assim ela reaproveita o `ARC_WaypointUtil` e fica fora de tudo o que percorre `director.GetSquads()`:
- **fora da troca de corpo**: `RefreshCandidates` e `IsEligible` só olham os esquadrões do diretor (`D-66`, ART-01);
- **fora do planejador de ordens**, que daria ordens de reforço a ela;
- **fora de `CountAlive`**, porque a reserva já a conta.

Nenhuma linha muda no TRC.

### ART-01-T2 — Morteiro e caixa por facção

- **Morteiro:** `fc.m_Faction.GetFactionEntityCatalogOfType(EEntityCatalogType.WEAPONS_TRIPOD, false)`, `GetEntityList`, primeiro `entry.GetPrefab()` cujo caminho contém `"Mortars/"` (RNF-06). Achou: log `Info: mortar for <faction> = <prefab> (catalog)`.
- **Sem morteiro no catálogo** (FIA): `ARC_Resources.MORTAR_2B14`, com log `(fallback)`. É a exceção documentada da `D-66`, comentada em `ARC_Resources.c`.
- **Caixa de granadas:** arsenal da facção (`ARC_Resources.MORTAR_BOX_US`, `_USSR`, `_FIA`). O módulo confere se a caixa tem a granada que a IA vai buscar:
  1. `SCR_AIStaticArtilleryVehicleUsageComponent.Cast(mortar.FindComponent(...)).GetAmmoResourceName(SCR_EAIArtilleryAmmoType.HIGH_EXPLOSIVE)` dá a granada;
  2. `SCR_ArsenalInventoryStorageManagerComponent.Cast(box.FindComponent(...)).IsPrefabInArsenalStorage(granada)` diz se ela está na caixa.
  - Falso na caixa da facção: tenta as outras duas, guarda a que serviu para a próxima recriação e loga `Warn: mortar box <x> lacks <granada>; using <y>`. Nenhuma serve: `Error`, e o time não é criado.
  - Sem o componente de artilharia no morteiro: `Error: <prefab> has no SCR_AIStaticArtilleryVehicleUsageComponent`, e o time não é criado. É reprovação da S5.

### ART-01-T3 — Posição: setor aliado, atrás da linha, fora da vista

`ARC_PositionFinder.FindRearSpawn(string faction, float minFront, float maxFront, out vector outPos)`:
1. Setores de `faction` cujo centro está a uma distância da frente (`grid.DistanceToFront`) entre `art.minFrontDistance` (250 m) e `art.maxFrontDistance` (900 m), ordenados do mais perto da frente para o mais longe.
2. Em cada setor, até 4 pontos de `grid.RandomPointInSector` passam por `CheckPoint(faction, true, true, p)`: espaço de veículo, porque o morteiro e a caixa precisam de chão livre; navmesh; sem inimigo perto; escondido do jogador.
3. Nenhum ponto válido: faz a mesma busca sem o limite de `maxFront` e, por fim, devolve `false`. O ART tenta de novo no tick seguinte, no máximo a cada 5 s, com `Debug` `No rear spawn for <faction> (RejectSummary)`.

### ART-01-T4 — Criação do time

Na ordem:
1. **Posição** (T3).
2. **Morteiro**: `ARC_Util.SpawnAt(morteiro, pos, fwd)`, com `fwd` apontando para a frente mais próxima.
3. **Caixa** a `art.boxOffset` (3 m) ao lado do morteiro, com `SnapToGround`. A IA procura a caixa num raio pequeno (`SCR_AIFindArsenalWithPrefab`, raio da árvore). A S5 confere se 3 m bastam.
4. **Guarnição:** `ARC_SquadFactory.SpawnCrew(fc, pos - fwd * 2, art.crewSize, fwd)`. É uma versão do `SpawnInfantry` sem `BuildSquadComposition`, só com fuzileiros (`fc.PickRole(ARC_ERole.RIFLEMAN)`), e devolve um `ARC_Squad`.
5. **Registro do morteiro no grupo:** `SCR_AIVehicleUsageComponent use = SCR_AIVehicleUsageComponent.FindOnNearestParent(mortar, owner)` e depois `crew.m_Group.GetGroupUtilityComponent().AddUsableVehicle(use)`. Sem isso, a atividade de artilharia não acha o morteiro (`SCR_AIStaticArtilleryActivity.c:37`).
6. **Escuta dos tiros:** `SCR_MortarMuzzleComponent muzzle = SCR_MortarMuzzleComponent.Cast(mortar.FindComponent(SCR_MortarMuzzleComponent))`, depois `SCR_MuzzleEffectComponent fx = SCR_MuzzleEffectComponent.Cast(muzzle.FindComponent(SCR_MuzzleEffectComponent))` e `fx.GetOnWeaponFired().Insert(OnMortarFired)`. É o padrão do tutorial vanilla (`SCR_TutorialStageMortars_FireShell.c:26-36`).
   - Faltou algum componente: `Warn` e plano B da contagem: a missão termina pelo tempo (`art.missionTimeoutSec`) e o estoque cai do pedido inteiro.
   - **Remover** no recriar, no fim da escaramuça e no `Shutdown`.
7. **Estoque:** `art.stock` (24) na primeira vez; `Math.Floor(art.stock * art.respawnStockFactor)` (12) nas recriações (ART-03).
8. **Log:** `Info: mortar team <faction> at <pos> front=<m> ammo=<n> crew=<k>`.

**Quando:** no `OnSkirmishStart`, os dois times, primeiro o do jogador. Se a posição falhar, tenta de novo no tick.

**Corpos e destroços** vão para `director.GetCleanup()`: `RegisterBody` para a guarnição morta e `RegisterWreck` para o morteiro destruído. É o mesmo destino dos esquadrões.

### ART-01-T5 — Vida do time (no tick)

- **Membros mortos:** saem de `m_Crew.m_aMembers`, como em `ARC_Squad` (mesmo teste de `ARC_Util.IsAlive`).
- **O time morreu quando:** a guarnição inteira morreu, ou o morteiro foi apagado ou destruído (`!m_Mortar` ou `SCR_AIVehicleUsageComponent.GetDamageState() == EDamageState.DESTROYED`).
- **Ao morrer:**
  - a missão em andamento acaba (ART-02-T4, como "interrompida");
  - a guarnição viva que sobrou é apagada quando sair da vista. Vai para o `ARC_Cleanup` como corpo, que só apaga fora da vista;
  - a caixa também vai para o `ARC_Cleanup`;
  - `m_eState = DEAD_WAIT` e `m_fRespawnAt = Now() + art.respawnSec`;
  - lado do jogador: aviso `art.team_lost`.
- **Recriação (ART-03):** em `DEAD_WAIT`, passado `m_fRespawnAt`, cria o time de novo (T4) com metade do estoque. Lado do jogador: aviso `art.team_back` com o número de granadas.

## ART-02 — Missão de fogo pedida pelo jogador

### ART-02-T0 — Prova S5 (IA de artilharia por script, `R-29`, `R-30`)

O código final registra, em nível Debug:

```
[ARC][ART] mission <id> request target=<pos> dist=<m> shots=<n> ammoLeft=<n>
[ARC][ART] mission <id> shot <k>/<n> t=<s desde o pedido>
[ARC][ART] mission <id> impact <k> at <pos> miss=<m do alvo>   (posicao da granada no ultimo tick antes de sumir)
[ARC][ART] mission <id> end reason=<DONE|TIMEOUT|TEAM_LOST|SKIRMISH_END> shots=<k>/<n> elapsed=<s>
[ARC][ART] tick cost=<us>   (a cada 10 s, so com debugging.enabled)
```

O tempo é medido com `System.GetTickCount()` em volta do tick.

**Passa se:**
1. Uma missão a ~400 m do morteiro dispara as 6 granadas. O tempo até o 1º tiro fica em até 60 s, contando a guarnição chegar ao morteiro, e as 6 caem a até ~50 m do alvo.
2. Fora do alcance (pedido a 1–2 km além do `art.maxRange`, só em DEBUG pelo comando de teste da S5, abaixo): a recusa vem do script, antes da IA. Isso confere a regra de alcance; o número final de `art.maxRange` sai do maior alcance em que o item 1 passou.
3. Com a guarnição sob fogo (o jogador atira perto dela), ela continua no morteiro ou volta a ele. Se largar, a missão termina por `TIMEOUT`, com aviso (`R-30`).
4. `tick cost` em média abaixo de 0,1 ms.

**Comando de teste da S5:** só com `debugging.enabled`, a roda só de apoio ganha uma entrada `DEBUG: fogo a 1,2 / 2,5 / 4 km` que manda missões nessas distâncias, na direção do ponto mirado, sem o limite de 800 m. O alcance do script é ignorado só nesse comando, para medir o alcance real da IA. A entrada não existe sem DEBUG.

**Reprova se** o item 1 falhar (nenhum tiro, ou menos de 6 sem guarnição morta). Nesse caso:
- **Plano B (`D-66`):** `art.fireMode = "SIMULATED"`. O time fica parado no morteiro, e o script cria as granadas sobre o alvo. Mecanismo candidato: criar o prefab de granada HE (o mesmo de `GetAmmoResourceName`) a 150 m acima do ponto, com dispersão de `art.simulatedSpread` e intervalo de `art.simulatedInterval`. A S5 já registra se a granada criada assim cai e explode (`Debug: simulated shell spawned/exploded`), num disparo de teste incluído no comando de teste da S5.
- Munição, avisos, mapa e recompensa continuam iguais.
- O plano B volta ao usuário numa segunda rodada (é código novo). Registrar em `R-29` e no "Registro de implementação".

### ART-02-T1 — Pedido (validação comum à roda e ao mapa)

`ARC_EFireRequest RequestFire(vector target, bool fromMap)`, no módulo. Respostas, nesta ordem:

| Ordem | Condição | Resposta | Aviso |
|---|---|---|---|
| 1 | Sem time do jogador, ou em `DEAD_WAIT` | `NO_TEAM` | `art.no_team` (com os segundos até a recriação, se houver) |
| 2 | `m_iAmmo == 0` | `NO_AMMO` | `art.no_ammo` |
| 3 | Missão em andamento | `BUSY` | `art.busy` (`QT-16`) |
| 4 | Distância do morteiro ao alvo fora de `[art.minRange, art.maxRange]` | `OUT_OF_RANGE` | `art.out_of_range` (com a distância e o alcance) |
| 5 | Pela roda, alvo a mais de `art.aimMaxRange` (800 m) do jogador | `OUT_OF_RANGE` | `art.too_far_aim` |
| 6 | Alvo a menos de `art.dangerClose` (100 m) do jogador, sem confirmação pendente para um ponto a até 25 m deste | `CONFIRM` | `art.confirm` ("Alvo perto de você! Peça de novo em 5 s para confirmar.") |
| 7 | Tudo certo | `OK` | `art.request_ok` ("Morteiro: pedido recebido, 6 granadas.") |

- **Confirmação (`QT-16`):** repetir o pedido em até `art.confirmWindowSec` (5 s), a até 25 m do primeiro ponto, confirma. É o mesmo gesto na roda e no mapa, e não precisa de tela nova.
- **Alvo no chão:** o ponto da roda vem do `ARC_AimPoint` (já no chão quando não acerta nada). O do mapa vem com `y = GetSurfaceY(x, z)`.

### ART-02-T2 — Envio da missão (tiro real)

1. `n = Math.Min(art.shotsPerMission, m_iAmmo)`.
2. `AIWaypoint wp = ARC_WaypointUtil.Create(ARC_Resources.WP_ARTILLERY, target, 10, false)`; `SCR_AIWaypointArtillerySupport aw = SCR_AIWaypointArtillerySupport.Cast(wp)`. `aw` nulo: `Error` e a resposta vira `NO_TEAM`.
3. `aw.SetAmmoType(SCR_EAIArtilleryAmmoType.HIGH_EXPLOSIVE, false)`, `aw.SetTargetShotCount(n, false)`, `aw.SetActive(true, false)`. O `false` evita reiniciar a atividade antes de o waypoint ser dado ao grupo.
4. `ARC_WaypointUtil.Clear(crew)` e `crew.m_Group.AddWaypoint(wp)`.
5. Cria `ARC_FireMission`: id, alvo, `n`, contador de tiros, hora do pedido, lista de granadas em voo e `m_bPlayerRequested = true`.
6. **Área no mapa** (T6) a partir deste momento.

### ART-02-T3 — Tiros, estoque e chegada

- **`OnMortarFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)`:**
  - com missão: `m_iShots++` e `m_iAmmo = Math.Max(0, m_iAmmo - 1)`; guarda `projectileEntity` na lista da missão;
  - no 1º tiro, lado do jogador: aviso `art.shot` ("Morteiro: disparando.");
  - sem missão (o jogador usando o morteiro, ou disparo fora de missão): só `Debug`, sem descontar estoque.
- **Aviso antes da chegada** (`art.splash`, "Granadas chegando!"): no tick (0,5 s), a primeira granada da missão tem a posição lida duas vezes. Com a velocidade vertical estimada pela diferença, quando ela estiver descendo e `(altura acima do alvo) / |vy| <= art.splashWarnSec` (5 s), o aviso sai uma vez por missão. Custo: uma entidade por tick. **A granada sumiu antes do aviso** (voo curto): o aviso sai nesse tick.
- **Impacto:** a granada que some da lista tem a última posição registrada no log como `impact` (prova S5, dispersão).
- **Fim da missão:**
  - `DONE`, quando `m_iShots >= n`; espera `art.impactGraceSec` (10 s) para as granadas chegarem e apaga a área do mapa;
  - `TIMEOUT`, quando passa `art.missionTimeoutSec` (120 s) desde o pedido sem completar. Se `shots < n`: `Warn` (a falha vanilla é silenciosa, `R-29`) e aviso `art.incomplete` ("Morteiro: missão incompleta (k/n).");
  - em ambos, `ARC_WaypointUtil.Clear(crew)`. Os tiros não feitos **não** saem do estoque.

### ART-02-T4 — Crédito de abate (`D-69`)

- O ART se inscreve em `ARC_Runtime.Get().GetEvents().m_OnEntityDestroyed` no `Init` e sai no `Shutdown`.
- **Conta como abate pelo morteiro pedido** se:
  - a vítima é um personagem de facção inimiga do jogador;
  - `instigator.GetInstigatorEntity()` é membro da guarnição aliada ou o próprio morteiro;
  - há missão pedida pelo jogador em andamento, ou terminada há menos de `art.creditWindowSec` (30 s).
- **Efeito:** dispara `ARC_Events.m_OnFireSupportKill(victim, art.rewardFactor)` e `Info: mortar kill credited (factor 0.5)`. **Ninguém paga ainda**: a carteira e a recompensa por abate voltam na Fase 4 (REQ, `D-41`). A Fase 4 escuta este evento e paga `factor × recompensa de um abate do jogador`.
- Abates de aliados (fogo amigo) também são registrados no log, sem crédito.

### ART-02-T5 — Prova S6 e pedido pelo mapa

**Abrir:** a entrada da roda "Fogo pelo mapa" fecha a roda e chama `GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.MapMenu)` (padrão de `SCR_MapGadgetComponent.c:99`). O mapa vanilla aberto pela tecla M também serve.

**Plano A, menu radial do mapa:** em `SCR_MapEntity.GetOnMapOpen()`:
- `SCR_MapRadialUI radial = SCR_MapRadialUI.GetInstance()`, depois `radial.GetOnMenuInitInvoker().Insert(OnRadialInit)` e `radial.GetOnEntryPerformedInvoker().Insert(OnRadialPerformed)`;
- `OnRadialInit` adiciona `m_Entry = radial.AddRadialEntry(ARC_Loc.T("art.map_entry"))`;
- `OnRadialPerformed(SCR_SelectionMenuEntry entry, float[] worldPos)`: se `entry == m_Entry`, chama `RequestFire(Vector(worldPos[0], surfaceY, worldPos[1]), true)`.

Tudo é removido em `GetOnMapClose()`. É o padrão de `SCR_CampaignFastTravelComponent.c:~160-187`.

**Plano B, clique simples:** se o radial não existir no mundo do mod (`GetInstance()` nulo, log `Warn`), usa `SCR_MapEntity.GetOnSelection()` (coordenadas de tela escaladas), depois `ScreenToWorld(x, y, wx, wz)` e `RequestFire`. Só vale com o pedido pelo mapa "armado" pela entrada da roda, para um clique qualquer no mapa não pedir fogo.

**Log da prova:**
```
[ARC][ART] map open radial=<0|1> config=<0|1>
[ARC][ART] map pick world=<x,z> player=<x,z> dist=<m> via=<RADIAL|SELECTION>
```

**Passa se:**
1. O mapa abre no mundo do mod, pela roda e pela tecla M.
2. O ponto pedido cai onde o jogador clicou. Medida: pedir no centro de um cruzamento ou prédio isolado e ver a área desenhada (T6) e as granadas no lugar, com erro de até ~20 m.
3. Fechar e reabrir o mapa não duplica a entrada nem o pedido.

**Se falhar:**
- **item 1:** H-40, o agente acrescenta o `SCR_MapConfigComponent` ao `ARC_GameMode_Skirmish.et`, copiado do modo de jogo vanilla que abre mapa, e repete;
- **itens 2 ou 3:** o pedido pelo mapa sai da roda (só a roda vale, `D-66`); o desenho no mapa fica.

### ART-02-T6 — Desenho no mapa (`ARC_FireSupportMap`)

Só com o mapa aberto (`SCR_MapEntity.GetMapInstance()` e `IsOpen()`). É UI, então pode rodar por quadro, mas só nessa condição.

- **Canvas próprio:** um `CanvasWidget` criado pelo `ARC_UiKit` (`GameLibWidgetType.CanvasWidgetTypeID`, tela inteira, `IGNORE_CURSOR`) numa camada acima do mapa. É criado ao abrir o mapa e destruído ao fechar.
- **Comandos** (`PolygonDrawCommand` e `LineDrawCommand`, `m_Vertices` em pixels):
  - **posição do time aliado:** losango de 8 px na posição do morteiro;
  - **alcance:** círculo de `art.maxRange` em 48 segmentos (`LineDrawCommand`, `m_bShouldEnclose = true`), e o de `art.minRange` tracejado (segmentos alternados);
  - **área da missão:** círculo cheio translúcido de `art.areaRadius` (50 m) no alvo, da hora do pedido até o fim da missão.
- **Conversão:** `map.WorldToScreen(x, z, sx, sy, true)`. Se a S6 mostrar o desenho fora do lugar, a correção é escalar por `GetGame().GetWorkspace().DPIUnscale`, registrada no apêndice.
- **O time inimigo nunca é desenhado.** Sem time aliado vivo: nada de posição nem alcance, só o texto `art.map_status` no canto ("Morteiro: volta em N s").
- **Custo:** 2 círculos de 48 pontos por quadro, só com o mapa aberto. Nada é recalculado com o mapa fechado.

## ART-03 — Munição e recriação

Já coberto em ART-01-T4 (estoque inicial e de recriação), ART-01-T5 (recriação depois de `art.respawnSec`) e ART-02-T3 (desconto por tiro).

- **O estoque não volta** a não ser na recriação (especificação).
- **A roda mostra o estoque** no rótulo da entrada: `Fogo no ponto mirado (18)`.

## ART-04 — Morteiro inimigo (P2, `D-68`)

Só com `art.enemyInitiative = true` (padrão `false`). Desligado, o time inimigo existe (pode ser destruído) e nunca atira.

Ligado, a cada `art.enemyCooldownSec` (240 s), com o time inimigo vivo e sem missão:
1. **Escolhe um alvo** entre os percebidos pela IA inimiga. Para cada esquadrão inimigo do diretor, no máximo 8 soldados por tick, lê `PerceptionComponent.GetTargetsList(targets, ETargetCategory.ENEMY)` (padrão de `ARC_BodySwapModule.c:262`) e guarda `t.GetLastSeenPosition()` de alvos com `GetTimeSinceSeen() < art.enemyTargetMaxAgeSec` (60 s). **Nunca** lê a posição do jogador por script: se o jogador está na lista, é porque um inimigo o viu.
2. Prefere o ponto com mais alvos a até 50 m, dentro do alcance, a mais de `art.dangerClose` de qualquer inimigo.
3. **Aviso** ao jogador (`art.enemy_incoming`, "Morteiro inimigo! Procure abrigo.") quando a primeira granada for disparada.
4. **Missão** de `art.enemyShotsPerMission` (4) granadas, pelo mesmo caminho do ART-02-T2. O estoque do time inimigo segue a mesma regra.

## INF-03-T12 — Submenu "Apoio de fogo" na roda

- **Entrada nova no principal:** `SubEntry("cmd.menu_fire", ARC_EWheelMenu.FIRE)`, a 12ª entrada. As 11 de antes ficam nos mesmos lugares.
- **Submenu `FIRE`:**
  - `Fogo no ponto mirado (N)`: chama `RequestFire(aim.m_vPos, false)`;
  - `Fogo pelo mapa`: arma o pedido pelo mapa e abre o mapa;
  - `◂ Voltar`;
  - em DEBUG, as entradas da S5.
- **Cinza, com o motivo no rótulo**, quando:
  - `GetFireSupport()` é nulo (módulo desligado: a entrada `cmd.menu_fire` some);
  - não há time (`art.no_team`);
  - não há munição;
  - há missão em andamento.
- **Roda só de apoio (`QT-16`):** hoje T recusa quando o jogador não lidera ou está sem soldados vivos. Com o ART ligado, nesses casos T abre a roda direto no submenu `FIRE`, sem o "Voltar". Com o ART desligado, continua como hoje.
- **Teclas (`D-64`):** nenhuma nova. Y e U deixam de ser alternativas da roda no quadro de teclas de `01-arquitetura.md` §10.

## Configuração (padrões no código)

```c
class ARC_CfgArt
{
	int crewSize = 2;                  // ART-01, D-67 (reserva = crewSize * 2)
	int stock = 24;                    // ART-03
	float respawnStockFactor = 0.5;    // ART-03 (12 granadas)
	float respawnSec = 180;            // ART-03
	int shotsPerMission = 6;           // ART-02
	float minRange = 150;              // ART-02; S5 confirma
	float maxRange = 2500;             // ART-02; S5 ajusta ao maior alcance aprovado
	float aimMaxRange = 800;           // ART-02, pela roda
	float dangerClose = 100;           // ART-02
	float confirmWindowSec = 5;        // QT-16
	float areaRadius = 50;             // ART-02-T6
	float missionTimeoutSec = 120;     // ART-02-T3
	float impactGraceSec = 10;         // ART-02-T3
	float splashWarnSec = 5;           // ART-02-T3
	float creditWindowSec = 30;        // D-69
	float rewardFactor = 0.5;          // D-66, D-69
	float minFrontDistance = 250;      // ART-01-T3
	float maxFrontDistance = 900;      // ART-01-T3
	float boxOffset = 3;               // ART-01-T4; S5 confirma
	string fireMode = "REAL";          // REAL | SIMULATED (plano B da S5)
	float simulatedSpread = 35;
	float simulatedInterval = 4;
	bool enemyInitiative = false;      // ART-04, D-68
	float enemyCooldownSec = 240;
	float enemyTargetMaxAgeSec = 60;
	int enemyShotsPerMission = 4;
}
```

`ARC_CfgModules` ganha `bool art = true;`. A validação segue o padrão `ARC_CfgCheck`:
- não negativos;
- `minRange < maxRange`;
- `fireMode` inválido vira `"REAL"`, com aviso.

## Recursos (`ARC_Resources.c`, conferidos com `tools/rdb_lookup.py` em 11/12/2026)

```c
static const ResourceName WP_ARTILLERY  = "{C524700A27CFECDD}Prefabs/AI/Waypoints/AIWaypoint_ArtillerySupport.et";        // E11 ART-02
static const ResourceName MORTAR_2B14   = "{D1FFE458E8AC4BDB}Prefabs/Weapons/Mortars/2B14/Mortar_2B14.et";               // E11 ART-01: so a FIA (D-66, excecao: sem morteiro no catalogo)
static const ResourceName MORTAR_BOX_US   = "{E1FD1ACDA98123AE}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Mortar_US.et";
static const ResourceName MORTAR_BOX_USSR = "{2351FA1249150AE6}Prefabs/Props/Military/Arsenal/AmmoBoxes/USSR/AmmoBoxArsenal_Mortar_USSR.et";
static const ResourceName MORTAR_BOX_FIA  = "{BE4DAABB924C83AF}Prefabs/Props/Military/Arsenal/AmmoBoxes/FIA/AmmoBoxArsenal_Mortar_FIA.et";
```

O M252 (`{8094D99689ABE241}`) e o 2B14 das facções US e USSR vêm do catálogo, não de constante.

## Chaves de localização (E11)

| Chave | pt_br | en |
|---|---|---|
| `cmd.menu_fire` | Apoio de fogo | Fire support |
| `art.fire_aim` | Fogo no ponto mirado (%1) | Fire at aim point (%1) |
| `art.fire_map` | Fogo pelo mapa | Fire via map |
| `art.map_entry` | Pedir morteiro aqui | Call mortar here |
| `art.request_ok` | Morteiro: pedido recebido, %1 granadas. | Mortar: request received, %1 rounds. |
| `art.shot` | Morteiro: disparando. | Mortar: shot out. |
| `art.splash` | Granadas chegando! | Splash! |
| `art.incomplete` | Morteiro: missão incompleta (%1/%2). | Mortar: mission incomplete (%1/%2). |
| `art.confirm` | Alvo perto de você! Peça de novo em %1 s para confirmar. | Target close to you! Request again within %1 s to confirm. |
| `art.busy` | Morteiro ocupado com outra missão. | Mortar busy with another mission. |
| `art.no_ammo` | Morteiro sem granadas. | Mortar out of rounds. |
| `art.no_team` | Sem time de morteiro. | No mortar team. |
| `art.no_team_wait` | Sem time de morteiro. Novo time em %1 s. | No mortar team. New team in %1 s. |
| `art.out_of_range` | Fora do alcance do morteiro (%1 m; alcance %2–%3 m). | Out of mortar range (%1 m; range %2–%3 m). |
| `art.too_far_aim` | Ponto mirado longe demais (máx. %1 m). Use o mapa. | Aim point too far (max %1 m). Use the map. |
| `art.team_lost` | Time de morteiro perdido! Novo time em %1 s. | Mortar team lost! New team in %1 s. |
| `art.team_back` | Novo time de morteiro pronto, %1 granadas. | New mortar team ready, %1 rounds. |
| `art.enemy_incoming` | Morteiro inimigo! Procure abrigo. | Enemy mortar! Take cover. |
| `art.map_status` | Morteiro: volta em %1 s | Mortar: back in %1 s |
| `art.no_director` | Apoio de fogo indisponível sem o diretor. | Fire support unavailable without the director. |

## APIs usadas (vistas no índice vanilla, ainda não compiladas)

Já acrescentadas ao apêndice A, §16:

| Classe | Assinatura | Fonte |
|---|---|---|
| `SCR_AIStaticArtilleryVehicleUsageComponent` | `GetAmmoResourceName(SCR_EAIArtilleryAmmoType)` | `AI/Components/SCR_AIStaticArtilleryVehicleUsageComponent.c:40` |
| `SCR_ArsenalInventoryStorageManagerComponent` | `IsPrefabInArsenalStorage(ResourceName)` | `...ArsenalInventoryStorageManagerComponent.c:22`; a IA acha a caixa por ela (`SCR_AIFindArsenalWithPrefab.c`) |
| `SCR_MortarMuzzleComponent` → `SCR_MuzzleEffectComponent` | `GetOnWeaponFired()` `(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)` | `SCR_MuzzleEffectComponent.c:13`; uso em `SCR_TutorialStageMortars_FireShell.c:26-43` |
| `SCR_AIVehicleUsageComponent` | `GetDamageState()`, `GetOnDeleted()` | `SCR_AIVehicleUsageComponent.c:44, 129` |
| `SCR_EntityCatalog` / `SCR_EntityCatalogEntry` | `GetEntityList(out array<SCR_EntityCatalogEntry>)`, `GetPrefab()` | `SCR_EntityCatalog.c:211`, `SCR_EntityCatalogEntry.c:51` |
| `SCR_MapEntity` | `GetOnMapOpen()`, `GetOnMapClose()` (estáticos), `WorldToScreen(float, float, out int, out int, bool withPan = false)` | `Map/SCR_MapEntity.c:88, 92, 904` |
| `SCR_MapEntity.GetOnSelection()` | `ScriptInvokerVector`: coordenadas de tela **escaladas** | `SCR_MapEntity.c:848-851` |
| `CanvasWidget` | `SetDrawCommands(array<ref CanvasWidgetCommand>)` | uso em `SCR_MapDescriptorManualCameraComponent.c:95` |
| `PolygonDrawCommand` / `LineDrawCommand` | `m_Vertices`, `m_iColor`; `m_fWidth`, `m_bShouldEnclose` | doxygen `EnfusionScriptAPI` |
| `GameLibWidgetType` | `CanvasWidgetTypeID` | doxygen `EnfusionScriptAPI` |
| `BaseTarget` | `GetLastSeenPosition()`, `GetTimeSinceSeen()` | `generated/.../BaseTarget.c:22, 34` |
| `Instigator` | `GetInstigatorEntity()` | `Instigator.c:29` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| A1 | Prova S5: missão pela roda | Mirar um ponto a ~400 m e pedir fogo: avisos "pedido recebido", "disparando" e "Granadas chegando!"; 6 granadas caem perto do ponto; a entrada mostra 18. Log com `shot 1..6/6` e `end reason=DONE` |
| A2 | Prova S5: comando de teste (DEBUG) | Fogo a 1,2, 2,5 e 4 km: o log mostra até que distância a IA atira. Acima do `art.maxRange` normal, a roda recusa com "Fora do alcance" |
| A3 | Guarnição sob fogo | Atirar perto da guarnição durante uma missão: ela volta ao morteiro, ou a missão termina com "missão incompleta" |
| A4 | Confirmação perto | Pedir fogo a ~60 m de si: "Alvo perto de você!"; pedir de novo em 5 s: a missão sai |
| A5 | Recusas | Pedir com missão em andamento: "Morteiro ocupado". Gastar as 24 granadas (4 missões): a 5ª dá "sem granadas" |
| A6 | Time perdido e recriação | Matar a guarnição aliada (ou destruir o morteiro): aviso "Time de morteiro perdido! Novo time em 180 s"; depois de 3 min, "Novo time de morteiro pronto, 12 granadas", num ponto fora da vista |
| A7 | Teto de IA | Com o ART ligado, o log de recusa mostra `reserve` 4 a mais que antes. A guarnição não aparece na lista da troca de corpo (F10) |
| A8 | Roda só de apoio | Sem liderar (ou com o esquadrão morto), T abre a roda só com o apoio de fogo |
| A9 | Crédito de abate | Uma missão que mata inimigos: o log tem `mortar kill credited (factor 0.5)` |
| A10 | Desligar o ART | `modules.art = false`: sem "Apoio de fogo" na roda, sem time no mapa, `reserve` igual ao de antes, sem erro de script |
| A11 | Desligar o ESC | `modules.esc = false`: entrada de apoio cinza "indisponível sem o diretor", sem erro |
| B1 | Prova S6: abrir o mapa | Pela roda ("Fogo pelo mapa") e pela tecla M: o mapa abre. Log `map open radial=… config=…` |
| B2 | Prova S6: pedido pelo mapa | Botão direito num cruzamento > "Pedir morteiro aqui": a área aparece no ponto e as granadas caem nele (erro de até ~20 m) |
| B3 | Desenho | No mapa: losango no morteiro aliado e círculos de alcance (mínimo tracejado). O morteiro inimigo não aparece. Com o time perdido: só "Morteiro: volta em N s" |
| B4 | Fechar e reabrir | Fechar e abrir o mapa 3 vezes: uma entrada só no radial e um pedido por clique |
| C1 | Morteiro inimigo (só com `art.enemyInitiative = true`) | Depois de ser visto pelo inimigo, em até ~4 min: "Morteiro inimigo! Procure abrigo." e granadas perto da posição em que foi visto. Escondido e sem ser visto: nada |
| D1 | Pendentes da E10 | B1–B5, B7–B9, escotilha (A1 com Ctrl + roda do mouse), C1 com luneta com degraus, C2 com o AK-74 a ~100 m (deve escolher 100 m) |

## Pedido de teste (modelo, preenchido ao fim da implementação)

```
PEDIDO DE TESTE — E11 (ART-01..04, INF-03-T12, CORE-T12) + pendentes da E10
Pré-requisitos: compilação OK.
1. Jogo pelo tools\jogar.bat (passa -arcDebug: liga os logs e o comando de teste da S5).
2. Escaramuça em ARC_Eden, intensidade baixa.
3. Seção A (S5 e regras): A1–A9. A10 e A11 pedem editar o config.json; o agente prepara.
4. Seção B (S6 e mapa): B1–B4.
5. Seção D (pendentes da E10): D1.
6. Opcional, seção C: o agente liga art.enemyInitiative; teste C1.
7. Devolver: OK/FALHOU por teste. Se a S5 (A1) reprovar, pode parar a seção A:
   o agente prepara o plano B (tiro simulado) para uma segunda rodada.
```

O roteiro `fase-1/roteiro-gameplay.md` ganha uma seção E11 com estes passos.

## Registro de implementação

**Implementado em 11/12/2026.** Compila ("RESULTADO: OK", sem avisos novos). Aguarda o teste de gameplay (roteiro, passos 91–110). As provas S5 e S6 saem desse teste.

**Arquivos novos:** `Support/ARC_FireSupportModule.c`, `Support/ARC_MortarTeam.c` (com `ARC_FireMission` e os enums), `Support/ARC_FireSupportMap.c`.

**Alterados:** `ARC_Config.c` (`modules.art`, `ARC_CfgArt`), `ARC_Events.c` (`m_OnFireSupportKill`), `ARC_Resources.c`, `ARC_LocTable.c`, `ARC_Module.c`, `ARC_Core.c`, `ARC_DirectorModule.c` (`SetExternalReserve`, `SpawnSupportCrew`), `ARC_SquadFactory.c` (`SpawnCrew`), `ARC_WaypointUtil.c` (`Create` público), `ARC_PositionFinder.c` (`FindRearSpawn`), `ARC_CommandWheelPage.c`, `ARC_Input.c`.

### Desvios

1. **`ARC_FireMission` mora em `ARC_MortarTeam.c`**, não num arquivo próprio. São só dados, e o arquivo é pequeno.
2. **A guarnição nasce pelo diretor** (`director.SpawnSupportCrew`, que chama `ARC_SquadFactory.SpawnCrew`). Assim o ART não cria uma fábrica própria, e o diretor continua sendo o único lugar que cria soldados.
3. **A guarnição viva de um time perdido não vai para o `ARC_Cleanup`.** O `ARC_Cleanup` só apagaria esses soldados depois do tempo de vida dos corpos, e um time novo nasceria antes, furando o teto (`D-34`). O ART guarda esses soldados em `m_aLeftover` e os apaga assim que saem da vista. A recriação espera a lista esvaziar.
4. **O círculo de alcance mínimo é um contorno fino e mais transparente, sem tracejado.** O `LineDrawCommand` desenha uma linha contínua, e tracejar exigiria um comando por traço.
5. **O custo do tick é medido em ms**, somado em janelas de 10 s, com a média por tick. `System.GetTickCount` só tem resolução de milissegundo; não há relógio de µs no script.
6. **O plano B (`fireMode = "SIMULATED"`) não está implementado.** A chave só gera um aviso e o tiro continua real. A S5 testa o mecanismo do plano B com a entrada DEBUG "granada simulada". O plano B só é escrito se a S5 reprovar.
7. **A roda só de apoio usa `art.aimMaxRange`** (800 m) para o ponto mirado, em vez de `command.maxRange`, que tem o mesmo valor.
8. **Com o ESC desligado**, T abre a roda só de apoio, com as entradas em cinza e o motivo "indisponível sem o diretor" (teste A11), em vez de não abrir nada.

### Correções após o primeiro teste (11/12/2026)

- **O morteiro não disparou:** 0/6 tiros, fim por TIMEOUT em 120 s, duas vezes. Pelo Zeus, o usuário viu o morteiro e a caixa dentro de uma pedra, numa encosta. A navmesh também não estava carregada no ponto (`loaded=0`).
  - `SCR_WorldTools.FindEmptyTerrainPosition` não vê uma pedra quando o seu trace começa dentro dela. Além disso, o `SnapToGround` põe o morteiro na altura do terreno, ou seja, debaixo da pedra.
  - **Correção:** `ARC_PositionFinder.OpenFlatStep`. Um trace de cima para baixo (40 m) no centro e a 4 m em cruz recusa o ponto se houver algo sólido por cima (pedra, árvore, telhado).
  - Pedido do usuário: o local deve ser de preferência plano. O ponto é aceito na hora com desnível de até 0,8 m em 8 m. Se nenhum servir, vale o mais plano até 1,5 m.
- **O atirador nasce já sentado no morteiro** (`MoveInVehicle(TURRET)`, padrão de `SCR_EditableCharacterComponent.c:448`). Assim a missão não depende de a guarnição achar caminho até a peça.
- **Diagnóstico da prova S5:** a cada 5 s de missão, um log `mission N diag` mostra o waypoint atual, a ação do grupo e de cada soldado, quem está no morteiro e se o grupo reconhece o morteiro como utilizável.
- **Segundo teste (11/12/2026): ainda 0 tiros.** O atirador nasceu sentado e a ação vanilla `SCR_AIStaticArtilleryBehavior` rodou. Na missão 1 ela durou ~30 s; na missão 2, depois de ~10 s o atirador saiu do morteiro e a ação acabou.
  - A árvore `StaticArtilleryBehavior.bt` (extraída do `.pak`) segue esta ordem: entra, mira, sai, procura a granada no próprio inventário e, se não acha, vai até uma caixa a até 20 m e pega a granada (`SCR_AITakeItemFromArsenal`).
  - Esse nó falha quando a caixa cobra suprimentos e não tem nenhum, que é a causa provável.
  - **Correção:** `StockCrew` completa o inventário de cada soldado vivo da guarnição até as N granadas da missão, antes do waypoint. O log da caixa passa a mostrar `usesSupplies`.
- **Granada simulada (DEBUG):** a granada criada no ar ficou parada, sem cair nem explodir. O mecanismo do plano B, do jeito que foi escrito, não funciona. Só é revisto se o tiro real continuar falhando.
- **Terceiro teste (11/12/2026): ainda 0 tiros.**
  - As duas caixas cobram suprimentos (`usesSupplies=1`).
  - Nas granadas dadas, o atirador já sentado mostrou `added=6 now=0` e o segundo soldado `added=1 now=1`: a mochila cabe uma granada só.
  - A ação vanilla durou ~16–21 s com o atirador sentado e falhou antes de ele sair.
  - **Sonda nova:** `WatchBehavior` registra cada estado da `SCR_AIStaticArtilleryBehavior` com `failReason` (TARGET_UNREACHABLE = não consegue entrar ou mirar; NO_AMMO = sem granada) e o número de tiros. O diagnóstico de 5 s mostra as granadas que cada soldado carrega.
- **Quarto teste (11/12/2026): causa confirmada pela sonda.** A ação falhou com `failReason=NO_AMMO` aos 21 s.
  - O atirador saiu do morteiro sem nenhuma granada. As 6 granadas dadas enquanto ele estava sentado não ficaram com ele (`shells=0`).
  - Ele tentou pegar granada na caixa, que cobra suprimentos e não tem nenhum.
  - **Correção:** ao criar a caixa, `SCR_ResourceComponent.SetResourceTypeEnabled(false, SUPPLIES)`, o mesmo ajuste do atributo do Zeus. O log mostra `usesSupplies=antes->depois` e avisa se a troca não for permitida.
  - O estoque de granadas continua sendo controlado pelo módulo.

### Prova S5 — APROVADA (11/12/2026)

- **Tiro real pela IA vanilla:** 6/6 tiros, missão encerrada com DONE e estoque de 24 para 18. O plano B (tiro simulado) não é necessário.
- **Tempos:** 14 s do pedido ao primeiro tiro e um tiro a cada ~4,8 s. A 700 m, cada granada voa ~17 s.
- **Precisão:** erro de 8 a 27 m nos 4 impactos medidos, dentro do raio de área (50 m).
- **O que foi preciso:**
  1. local aberto e plano;
  2. atirador nascido já sentado no morteiro;
  3. caixa sem custo de suprimentos.
  
  Dar granadas direto no inventário não resolve, porque a mochila só comporta uma. Fica como reforço.
- **Ajuste:** a missão agora termina quando a última granada cai. O `impactGraceSec` passou de 10 para 40 s e vale só como teto. Com 10 s, os 2 últimos impactos ficavam fora da missão: sem aviso de chegada e sem crédito de abate. O perfil do usuário foi atualizado.
- **Pendentes:**
  - a granada simulada (DEBUG) fica parada no ar; não é necessária enquanto o tiro real funcionar;
  - a prova S6 (mapa);
  - os passos 92–110.

## Fechamento (11/12/2026)

**Etapa fechada pelo usuário** com o teste do pedido pela roda: a prova S5 foi aprovada e o "Fogo pelo mapa" foi corrigido para abrir pelo item mapa. O usuário considerou esse teste suficiente.

**Pendentes (o usuário pediu para lembrar só quando ele perguntar):**
- passos 92–100 do roteiro: alcance DEBUG, guarnição sob fogo, alvo perto (confirmação em 5 s), recusas, time perdido e recriação, troca de corpo, roda sem liderar, roda principal com 12 entradas;
- prova S6 e passos 101–105: o M fecha o mapa aberto pela roda, desenho dos círculos, entrada "Pedir morteiro aqui" no menu do botão direito;
- passo 106 (morteiro inimigo, opcional);
- passos 107–110: pendentes da E10 (formação S2, modo de combate, curar, veículo, lista do esquadrão, escotilha com Ctrl, zeragem do AK-74 a 100 m);
- granada simulada (DEBUG): fica parada no ar; só importa se o tiro real voltar a falhar.
