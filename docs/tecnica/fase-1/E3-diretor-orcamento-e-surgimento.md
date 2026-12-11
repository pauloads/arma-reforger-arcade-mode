# E3 — Diretor: orçamento, ondas, surgimento fora da visão e limpeza

> **Objetivo:** o diretor povoa a área com esquadrões das duas facções, respeitando um teto rígido de soldados, mantendo o equilíbrio entre as facções, fazendo nascer todo mundo fora da visão do jogador e limpando corpos e destroços.
> **Requisitos:** ESC-02, ESC-03. RNF-01, RNF-02, RNF-03.
> **Depende de:** E0, E1, E2. Os esquadrões desta etapa ainda **não recebem ordens** (isso é E4). Para o teste, eles recebem uma ordem provisória (ESC-03-T8).

## Arquivos

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `Director/ARC_Squad.c` | `ARC_Squad`, `ARC_EOrder` | Registro de esquadrão |
| `Director/ARC_SquadFactory.c` | `ARC_SquadFactory` | Criação de esquadrões a pé e motorizados |
| `World/ARC_Visibility.c` | `ARC_Visibility` | "O jogador vê este ponto?" |
| `World/ARC_PositionFinder.c` | `ARC_PositionFinder` | Pontos de surgimento válidos |
| `Director/ARC_Cleanup.c` | `ARC_Cleanup` | Limpeza de corpos e destroços |
| `Director/ARC_DirectorModule.c` | `ARC_DirectorModule` | Orçamento, ondas, ciclo dos esquadrões |
| `Core/ARC_Util.c` | (acréscimos) | `Now()`, `DistXZ()`, `GetPlayerPos()`, `IsAlive()`, `DeleteEntity()` |

`ARC_Core` ganha `ref ARC_Visibility m_Visibility` e `ref ARC_PositionFinder m_PositionFinder` (criados em `Init`) e os getters correspondentes.

---

## Utilitários (`ARC_Util`)

| Função | Implementação |
|---|---|
| `static float Now()` | `GetGame().GetWorld().GetWorldTime() / 1000.0` (segundos de jogo) |
| `static float DistXZ(vector a, vector b)` | `Math.Sqrt((a[0]-b[0])*(a[0]-b[0]) + (a[2]-b[2])*(a[2]-b[2]))` |
| `static vector GetPlayerPos()` | Origem da entidade controlada (`SCR_PlayerController.GetLocalControlledEntity().GetOrigin()`); se não houver, posição da câmera (`GetCurrentCamera(mat)`, `mat[3]`) |
| `static bool IsAlive(IEntity e)` | `ChimeraCharacter` com `GetCharacterController()` não nulo e `!IsDead()`; para veículo, `!GetDamageManager().IsDestroyed()` via `SCR_DamageManagerComponent.GetDamageManager(e)` (padrão do `CLD_RIS`) |
| `static void DeleteEntity(IEntity e)` | `if (e) SCR_EntityHelper.DeleteEntityAndChildren(e);` |
| `static bool IsLand(vector p)` | Mesmo teste de terra da E2 (`GetSurfaceY > GetOceanBaseHeight() + 0.5`, ou `true` se `!IsOcean()`) |

---

## ESC-03-T1 — Registro de esquadrão (`ARC_Squad`)

```c
enum ARC_EOrder
{
	NONE,
	ATTACK,
	DEFEND,
	REINFORCE,
	PATROL,
	DIRECTED,          // ESC-05: mandado contra o jogador
	PLAYER_COMMAND     // esquadrao liderado pelo jogador (INF-03); o diretor nao da ordens
}

class ARC_Squad
{
	int m_iId;
	string m_sFaction;
	SCR_AIGroup m_Group;
	ref array<IEntity> m_aMembers = {};     // personagens vivos; inclui o corpo do jogador se o esquadrao for dele
	IEntity m_Vehicle;                      // transporte do esquadrao motorizado (ou null)
	bool m_bMotorized;
	bool m_bPlayerSquad;                    // o corpo atual do jogador pertence a este esquadrao
	bool m_bPlayerLeads;                    // o jogador lidera (INF-03)
	ARC_EOrder m_eOrder = ARC_EOrder.NONE;
	int m_iTargetSector = -1;
	vector m_vTarget;
	float m_fOrderTime;
	vector m_vStuckRefPos;
	float m_fStuckRefTime;
	float m_fDivertCooldownUntil;
	ref array<IEntity> m_aWaypoints = {};   // waypoints criados pelo mod para este grupo

	int AliveCount() { return m_aMembers.Count(); }  // a lista e mantida so com vivos (ver T5)
	IEntity GetLeader() { ... m_Group.GetLeaderEntity() se vivo; senao o primeiro membro vivo; senao null ... }
	vector GetPosition() { ... origem do lider; sem lider, m_vTarget ... }
	bool Contains(IEntity e) { return m_aMembers.Find(e) != -1; }
}
```

## ESC-02-T1 — Visibilidade (`ARC_Visibility`)

Responde se um ponto (com um raio em volta) **pode estar visível** para o jogador neste instante. A resposta é conservadora: na dúvida, "visível".

```c
class ARC_Visibility
{
	protected int m_iTracesThisTick;

	void ResetBudget() { m_iTracesThisTick = 0; }   // o diretor chama no inicio de cada tick

	//! true se nenhum ponto de teste esta visivel. 'radius' = raio do grupo; 'tall' = inclui ponto a 3 m (veiculos).
	bool IsHidden(vector ground, float radius, bool tall) { ... }
}
```

Algoritmo de `IsHidden`:

1. Câmera atual: `vector cam[4]; GetGame().GetWorld().GetCurrentCamera(cam);`. Posição `cam[3]`, frente `cam[2]`.
2. Pontos de teste: o centro e 4 pontos a `radius` (norte, sul, leste, oeste), cada um em duas alturas acima do chão (+0,3 m e +1,8 m) e, se `tall`, também +3,0 m. São 10 pontos (ou 15).
3. Para cada ponto `t`, ele está **no campo de visão** se:
   - o ângulo entre `cam[2]` e `(t - cam[3])` for ≤ 75° (cone largo, que cobre primeira e terceira pessoa sem depender do zoom); **ou**
   - a projeção `vector s = GetGame().GetWorkspace().ProjWorldToScreen(t, GetGame().GetWorld())` cair na tela com 10% de margem: `s[2] > 0` e `-0.1*W <= s[0] <= 1.1*W` e `-0.1*H <= s[1] <= 1.1*H`, com `W = ws.DPIUnscale(ws.GetWidth())` e `H = ws.DPIUnscale(ws.GetHeight())`.
4. Ponto no campo de visão → **traçado de linha** de `cam[3]` até `t`: `TraceParam` com `Flags = TraceFlags.WORLD | TraceFlags.ENTS`, `ExcludeArray` = corpo do jogador **e** o veículo em que ele está (`CompartmentAccessComponent.GetVehicleIn(corpo)`, como no `CLD_RIS.c:1078-1091`; sem isso, a cabine bloquearia todos os traçados e tudo pareceria escondido), `LayerMask` padrão. A lista de exclusão é montada uma vez por tick em `ResetBudget()`. `fraction >= 0.99` → caminho livre → **visível** → retornar `false` na hora.
5. Antes de cada traçado: se `m_iTracesThisTick >= cfg.performance.maxTracesPerTick`, retornar `false` (sem orçamento = tratar como visível). Senão, incrementar.
6. Nenhum ponto visível → `true`.

> **Mira telescópica e binóculo (critério de aceite de ESC-02):** a mira e o binóculo olham na direção da câmera principal, então o que eles mostram está no cone de 75° em volta de `cam[2]`. Só não há "aparecer do nada" se o traçado provar que há obstáculo. O teste 3 verifica isso.

## ESC-02-T2 — Pontos de surgimento (`ARC_PositionFinder`)

```c
class ARC_PositionFinder
{
	//! Ponto para um esquadrao NOVO da faccao, em setor proprio, fora da visao (ESC-02).
	bool FindSquadSpawn(string faction, bool vehicle, out vector outPos) { ... }

	//! Ponto num anel [minDist, maxDist] em volta de 'around', fora da visao (usado por ESC-05).
	bool FindRingSpawn(string faction, vector around, float minDist, float maxDist, bool vehicle, out vector outPos) { ... }

	//! Ponto para reforco do jogador (E5/E6): setor proprio mais proximo da frente; visibilidade nao exigida.
	bool FindFriendlyFrontSpawn(string faction, out vector outPos) { ... }
}
```

**`FindSquadSpawn`:**

1. Setores próprios da facção (`GetOwnedSectors`), sem os disputados.
2. Ordenar por `DistanceToFront(centro)` crescente e manter a **metade mais próxima da frente** (pelo menos 1). Embaralhar essa metade.
3. Para cada setor (no máximo 6 por chamada), até 3 tentativas de ponto:
   - `p = grid.RandomPointInSector(idx)`;
   - distância ao jogador (`DistXZ(p, ARC_Util.GetPlayerPos())`) entre `cfg.director.spawnMinDistance` e `raio + cfg.director.spawnExtraBeyondRadius`;
   - `ARC_Util.IsLand(p)`;
   - espaço livre: `SCR_WorldTools.FindEmptyTerrainPosition(q, p, 15, 1.0, 2.0)` para infantaria ou `(q, p, 25, 4.0, 3.0)` para veículo. Se falhar, próxima tentativa; se passar, `p = q`;
   - **navmesh** (se disponível): `NavmeshWorldComponent nav = SCR_AIWorld.Cast(GetGame().GetAIWorld()).GetNavmeshWorldComponent("Soldiers")`. Se `nav` não for nulo, `vector unused; nav.GetReachablePoint(p, 10, unused)` precisa retornar `true`. **Usar só o retorno `bool`:** a assinatura documentada é `proto external bool GetReachablePoint(vector originPoint, float distance, vector outPosition)`, com o terceiro parâmetro **sem** `out`, então `p` não é alterado (apêndice A, divergências). Se `nav` for nulo, registrar `Warn` **uma vez** e pular esta checagem (risco `R-03`);
   - nenhum soldado **inimigo** vivo (de qualquer `ARC_Squad` de outra facção) a menos de `cfg.director.spawnEnemyClearRadius`;
   - `visibility.IsHidden(p, 10, vehicle)`.
   - O primeiro ponto que passar em tudo é o resultado.
4. Nada encontrado → `false` e `Debug("ESC", "No spawn point for <faction>")`.

**`FindRingSpawn`:** mesmas checagens, mas os candidatos são `around + (cos a, 0, sin a) * dist`, com `a` aleatório e `dist` aleatório em `[minDist, maxDist]`, até 12 tentativas, **aceitando qualquer setor que não seja do inimigo da facção** (próprio ou disputado) e exigindo `grid.IsInArea(p)`.

**`FindFriendlyFrontSpawn`:** setores próprios ordenados por `DistanceToFront` crescente; o primeiro em que um ponto passar em terra, espaço livre e navmesh. Sem checagem de visibilidade nem de distância mínima ao jogador (o jogador vai assumir esse esquadrão). Se nenhum setor próprio servir, usar o centro da área com `FindEmptyTerrainPosition` e `Warn`.

## ESC-03-T2 — Fábrica de esquadrões (`ARC_SquadFactory`)

```c
class ARC_SquadFactory
{
	ARC_Squad SpawnInfantry(ARC_FactionContent fc, vector pos, int size, vector facingTarget) { ... }
	ARC_Squad SpawnMotorized(ARC_FactionContent fc, vector pos, int size, vector facingTarget) { ... }
	protected SCR_AIGroup SpawnGroup(ARC_FactionContent fc, vector pos) { ... }
}
```

**`SpawnGroup`:** `ARC_Util.SpawnAt(Resource.Load(ARC_Resources.GROUP_BASE), pos, fwd)` → `SCR_AIGroup.Cast` → `SetFaction(fc.m_Faction)` → `SetDeleteWhenEmpty(true)` → `if (!group.IsAIActivated()) group.ActivateAI();` (padrão do `CLD_RIS`, `CLD_RIS.c:949-950`).

**`SpawnInfantry`:**

1. `group = SpawnGroup(...)`; se nulo, `Error` e retornar `null`.
2. `fc.BuildSquadComposition(size, prefabs)` (E1).
3. Para cada `i`: posição em formação **4 colunas × N linhas, 2,5 m entre soldados**, a partir de `pos`, girada para olhar para `facingTarget`; `y` no chão. `ARC_Util.SpawnAt(Resource.Load(prefab), p, fwd)`; `AIControlComponent ai = AIControlComponent.Cast(ch.FindComponent(AIControlComponent)); if (ai && !ai.IsAIActivated()) ai.ActivateAI();`; `group.AddAIEntityToGroup(ch)`; inserir em `squad.m_aMembers`.
4. Se nenhum soldado nasceu: apagar o grupo e retornar `null`.
5. Preencher `ARC_Squad` (`m_iId` sequencial do diretor, `m_sFaction`, `m_Group`, `m_bMotorized = false`).

**`SpawnMotorized`:**

1. Sortear um prefab de `fc.m_aTransports`. Sem transportes → `SpawnInfantry`.
2. Criar o veículo em `pos`, orientado para `facingTarget`.
3. `SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));` → `mgr.GetCompartments(slots)`.
4. Ordenar os assentos: `PILOT` primeiro, depois `TURRET`, depois `CARGO`. Só os que `slot.IsCompartmentAccessible()` e sem ocupante. `seats = count`.
5. Se `seats < squadSizeMin` da intensidade: apagar o veículo e cair em `SpawnInfantry` com o mesmo `pos`. Senão, `size = Math.Min(size, seats)`.
6. `group = SpawnGroup(...)`; composição com `size`; para cada soldado, `IEntity ch = slot.SpawnCharacterInCompartment(prefab, group);` (padrão provado do `CLD_RIS`, `CLD_RIS.c:997`). Inserir os não nulos em `m_aMembers`.
7. `squad.m_Vehicle = vehicle; squad.m_bMotorized = true;`.
8. O motorista precisa existir: se o assento `PILOT` ficou vazio, apagar tudo e cair em `SpawnInfantry`.

## ESC-03-T3 — Limite de IA da engine (`R-05`)

Em `ARC_DirectorModule.OnSkirmishStart`:

```c
SCR_AIWorld aiWorld = SCR_AIWorld.Cast(GetGame().GetAIWorld());
if (aiWorld)
{
	int wanted = cap + cfg.director.aiLimitMargin;
	if (aiWorld.GetLimitOfActiveAIs() < wanted)
		aiWorld.SetLimitOfActiveAIs(wanted);
}
```

Depois de cada `AddAIEntityToGroup`, se `aiWorld.CanLimitedAIBeAddedForFaction(factionKey)` for falso, registrar `Warn` (uma vez por facção) com o valor de `GetAILimitForFaction`. Conferir na documentação local a existência de `GetGame().GetAIWorld()`; se não existir, procurar o getter do mundo de IA em `ChimeraGame`/`ArmaReforgerScripted` e registrar.

## ESC-03-T4 — Orçamento e equilíbrio

No `ARC_DirectorModule`:

```c
protected ref array<ref ARC_Squad> m_aSquads = {};
protected string m_sPlayerFaction;
protected string m_sEnemyFaction;
protected ARC_CfgIntensityLevel m_Intensity;   // do setup
```

| Método | Regra |
|---|---|
| `int CountAlive(string faction)` | Soma de `AliveCount()` dos esquadrões da facção. Se o corpo do jogador está vivo e **não** pertence a nenhum esquadrão (corpo de preparação), soma `cfg.director.playerBudgetWeight` à facção do jogador (`D-15`) |
| `int TotalAlive()` | `CountAlive(A) + CountAlive(B)` |
| `int ReservedSlots()` | `m_Intensity.squadSizeMin * cfg.director.reinforcementReserveSquads` (`D-34`): vagas do teto que só o esquadrão do jogador pode usar |
| `int AllowedSquadSize(string faction, int wanted, bool forPlayerSquad = false)` | Se `forPlayerSquad` é `false` (todo esquadrão da IA): `free = cap - ReservedSlots() - TotalAlive()`; `other = CountAlive(outra)`; `floor = m_Intensity.squadSizeMax`; `allowedForFaction = Math.Floor(Math.Max(other, floor) * (1 + maxImbalance)) - CountAlive(faction)`; `size = Math.Min(wanted, Math.Min(free, allowedForFaction))`. Se `forPlayerSquad` é `true` (só `CreatePlayerSquad`, E5/E6): `free = cap - TotalAlive()` (pode usar a reserva) e **sem** o limite de equilíbrio, porque o jogador nunca fica sem corpo por causa do equilíbrio; `size = Math.Min(wanted, free)`. Nos dois casos, retorna `size` se `size >= squadSizeMin`, senão `0` |
| `ARC_Squad FindSquadOf(IEntity e)` | Esquadrão cuja lista `m_aMembers` contém `e` (`Contains`); `null` se nenhum. Usado pela E6 e pela E7 |
| `ARC_Squad GetSquadById(int id)` | Busca linear por `m_iId`; `null` se não existir |

- `cap = m_Intensity.maxSoldiers`. **O teto é rígido e não tem exceção** (`D-34`, que substitui a antiga `D-30`): nenhum caminho de código cria soldado sem passar por `AllowedSquadSize`, e nenhum caminho cria soldado quando ela retorna `0`. Os esquadrões da IA ficam limitados a `cap - ReservedSlots()`. A reserva existe para que o reforço do jogador (TRC-05) quase sempre tenha vaga imediata.
- O tamanho desejado de um esquadrão novo é `Math.RandomInt(squadSizeMin, squadSizeMax + 1)`.

## ESC-03-T5 — Ciclo do diretor (`Tick`, a cada 1 s)

```
Tick(dt):
  visibility.ResetBudget()
  RefreshSquads()          // T5a
  cleanup.Tick(dt)         // T6
  SpawnStep()              // T5b (no maximo 1 esquadrao novo por tick)
  // E4 acrescenta: orderPlanner.Tick(), contactTracker.Tick()
```

**T5a `RefreshSquads()`**, para cada esquadrão:

1. Para cada membro: se nulo, remover; se morto (`!ARC_Util.IsAlive`), remover da lista, `cleanup.RegisterBody(member)` e disparar `m_OnCharacterKilled.Invoke(member, null, squad)` (o matador real fica para a Fase 4, via `HandleControllableDestroyed`).
2. Se `m_Vehicle` existe e está destruído: `cleanup.RegisterWreck(m_Vehicle)` e `m_Vehicle = null`.
3. Se `AliveCount() == 0`: `RemoveSquad(squad, false)`.

**`RemoveSquad(ARC_Squad s, bool deleteMembers)`:** apagar os waypoints de `m_aWaypoints` (`ARC_Util.DeleteEntity`); se `deleteMembers`, apagar os membros vivos e o veículo; apagar o grupo se ainda existir; remover da lista; disparar `m_OnSquadRemoved`; `Debug` com o ID.

**T5b `SpawnStep()`:**

1. **Povoamento inicial** (enquanto `m_bInitialFill`): alternar as facções a cada tick (A, B, A, B...). Para a facção da vez, se `CountAlive(f) < cap * initialFillFraction / 2`, tentar `SpawnWaveSquad(f)`. Quando as duas facções atingirem a meta (ou após 30 tentativas sem sucesso), `m_bInitialFill = false` e iniciar os relógios de onda: `m_fNextWave[f] = Now() + waveInterval`.
2. **Ondas:** ordenar as facções pela que tem **menos** soldados vivos. Para cada uma, se `Now() >= m_fNextWave[f]`:
   - `ok = SpawnWaveSquad(f)`;
   - intervalo = `waveIntervalSec`, multiplicado por `losingWaveFactor` se `f` tem menos soldados vivos que a outra (correção gradual, `D-23`);
   - `m_fNextWave[f] = Now() + (ok ? intervalo : 5)`. Sem operador ternário: escrever com `if`;
   - se `ok`, **parar** (1 esquadrão por tick).

**`bool SpawnWaveSquad(string f)`:**

1. `size = AllowedSquadSize(f, tamanhoDesejado)`; se 0, `return false`.
2. `motorized = Math.RandomFloat01() < m_Intensity.motorizedChance && fc.m_aTransports.Count() > 0`.
3. `positionFinder.FindSquadSpawn(f, motorized, pos)`; se falhar e `motorized`, tentar de novo a pé; se falhar, `return false`.
4. Criar pela fábrica (`facingTarget` = centro da área). Se `null`, `return false`.
5. Inserir em `m_aSquads`; disparar `m_OnSquadSpawned`; `Info("ESC", "Squad <id> spawned faction=<f> size=<n> motorized=<b> at <pos> dist=<m>")`.
6. Dar a ordem inicial (E4; na E3, a ordem provisória do T8).

## ESC-03-T6 — Limpeza (`ARC_Cleanup`)

```c
class ARC_CleanupEntry
{
	IEntity m_Entity;
	float m_fTime;
	bool m_bWreck;
}

class ARC_Cleanup
{
	protected ref array<ref ARC_CleanupEntry> m_aEntries = {};
	protected float m_fAccum;

	void RegisterBody(IEntity e) { Register(e, false); }
	void RegisterWreck(IEntity e) { Register(e, true); }
	protected void Register(IEntity e, bool wreck) { ... ignora nulo e duplicado ... }
	void Tick(float dt) { ... a cada cfg.cleanup.intervalSec ... }
	void Clear() { m_aEntries.Clear(); }
}
```

`Tick` (a cada `intervalSec`, padrão 5 s):

1. Remover entradas cuja entidade é nula (já apagada por outro sistema, como o lixo vanilla).
2. `bodies` = número de entradas que não são destroço.
3. Percorrer da **mais antiga** para a mais nova. Uma entrada **pode** ser apagada se `DistXZ(entidade, jogador) >= minDistanceFromPlayer` **e** `visibility.IsHidden(origem, 1.5, wreck)`. Apagar se puder e:
   - `idade >= bodyLifetimeSec` (corpo) ou `idade >= wreckLifetimeSec` (destroço); **ou**
   - é corpo e `bodies > bodyLimit` (aí apaga os mais antigos até voltar ao limite, mesmo antes do tempo).
4. Ao apagar um **corpo**: antes, guardar a posição; apagar com `ARC_Util.DeleteEntity`; depois, apagar as **armas soltas** num raio de 3 m: `QueryEntitiesBySphere(pos, 3, callback)`, em que o callback aceita entidades sem pai (`e.GetParent() == null`) que tenham `WeaponComponent` (`e.FindComponent(WeaponComponent)`). Isso evita acúmulo de armas no chão (RNF-03, risco `R-13`).
5. `Debug` com quantas entidades foram apagadas.

Também registrar no cleanup, via `ARC_Core.HandleControllableDestroyed(data)`: `data.GetVictimEntity()`; se for `ChimeraCharacter`, `RegisterBody`; se tiver `SCR_BaseCompartmentManagerComponent` (veículo), `RegisterWreck`. Isso cobre mortes fora dos esquadrões do mod, como os corpos anteriores do jogador.

## ESC-03-T7 — Liberar orçamento (`FreeBudgetFor`, `D-22`)

```c
//! Libera pelo menos 'needed' vagas apagando esquadroes inteiros longe e fora da visao.
//! Preferencia: faccao com mais soldados; dentro dela, o esquadrao mais distante do jogador.
//! Nunca apaga o esquadrao do jogador. Sem ignoreMinDistance, nunca apaga esquadroes a menos de 1000 m dele.
//! Retorna as vagas liberadas.
int FreeBudgetFor(int needed, bool ignoreMinDistance = false)
```

Um esquadrão só pode ser apagado se todos os membros (e o veículo) estiverem fora da visão (`IsHidden` no líder com raio 15). **Essa condição vale sempre**, inclusive com `ignoreMinDistance = true`, que só remove a exigência dos 1000 m: escolhe o esquadrão oculto mais distante do jogador, qualquer que seja a distância. Usado por ESC-05 (E4, sempre com `false`) e TRC-05 (E6, primeiro com `false` e depois com `true`; não há terceiro passo).

## ESC-03-T8 — Ordem provisória (só na E3)

Até a E4 existir: assim que nasce, cada esquadrão recebe um waypoint **SearchAndDestroy** no setor disputado mais próximo dele (`ARC_WaypointUtil.Assign`, abaixo). Isso basta para os testes de combate desta etapa. A E4 substitui pelo planejador.

### `Director/ARC_WaypointUtil.c`

```c
class ARC_WaypointUtil
{
	//! Apaga os waypoints atuais do esquadrao e atribui um novo. Retorna o waypoint ou null.
	static AIWaypoint Assign(ARC_Squad squad, ResourceName prefab, vector pos, float radius, bool playerPriority)
	{
		Clear(squad);
		AIWaypoint wp = Create(prefab, pos, radius, playerPriority);
		if (wp && squad.m_Group)
		{
			squad.m_Group.AddWaypoint(wp);
			squad.m_aWaypoints.Insert(wp);
		}
		return wp;
	}

	//! Acrescenta um waypoint ao fim da fila (para sequencias, por exemplo motorizado: mover -> desembarcar -> atacar).
	static AIWaypoint Append(ARC_Squad squad, ResourceName prefab, vector pos, float radius, bool playerPriority) { ... }

	static void Clear(ARC_Squad squad)
	{
		if (squad.m_Group)
		{
			array<AIWaypoint> current = {};
			squad.m_Group.GetWaypoints(current);
			foreach (AIWaypoint w : current)
				squad.m_Group.RemoveWaypoint(w);
		}
		foreach (IEntity e : squad.m_aWaypoints)
			ARC_Util.DeleteEntity(e);
		squad.m_aWaypoints.Clear();
	}

	protected static AIWaypoint Create(ResourceName prefab, vector pos, float radius, bool playerPriority)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = ARC_Util.SnapToGround(pos);
		AIWaypoint wp = AIWaypoint.Cast(GetGame().SpawnEntityPrefabLocal(res, null, params));   // world null, como no CLD_RIS
		if (!wp)
			return null;
		wp.SetCompletionRadius(radius);
		SCR_AIWaypoint swp = SCR_AIWaypoint.Cast(wp);
		if (swp && playerPriority)
			swp.SetPriorityLevel(SCR_AIActionBase.PRIORITY_LEVEL_PLAYER);
		return wp;
	}
}
```

(Padrão provado do `CLD_RIS`, `CLD_RIS.c:1102-1130`.)

## Ganchos de depuração (E3)

- Num6 também imprime: `TotalAlive`, `CountAlive` por facção, número de esquadrões, entradas no cleanup e traçados usados no último tick.
- Com `log.esc = "DEBUG"`, o diretor registra cada tentativa de surgimento recusada e o motivo (distância, água, espaço, navmesh, inimigo perto, visível, orçamento).

## Testes da etapa

Usar `debug.autoStart = true` (E2) e intensidade média, salvo indicação.

| # | Teste | Esperado |
|---|---|---|
| 1 | Povoamento inicial | Em até ~20 s, cerca de 30 soldados (60% de 50) divididos entre as facções; log com cada surgimento |
| 2 | Surgimento fora da visão | Ficar parado e girar a câmera devagar por 3 minutos. Nenhum soldado aparece na tela no momento do surgimento (conferir pelas posições no log: nenhuma estava visível) |
| 3 | Mira telescópica (critério de ESC-02) | Com um fuzil com luneta ou binóculo, olhar por 3 minutos para um setor do inimigo a 400–800 m. Nenhum soldado aparece do nada na imagem |
| 4 | Teto rígido | Intensidade extrema (90) por 10 minutos. Pelo log (Num6 a cada minuto), `TotalAlive` nunca passa de 90, e a soma dos esquadrões da IA (sem o do jogador) nunca passa de `90 - ReservedSlots()` (= 84 com os padrões) |
| 5 | Equilíbrio | Com log, a diferença entre as facções fica dentro de 30% (mais a folga de um esquadrão) depois do povoamento inicial |
| 6 | Motorizados | Intensidade extrema: em 10 minutos, aparecem esquadrões motorizados (log `motorized=true`) com motorista e tripulação embarcados |
| 7 | Limpeza | Com `bodyLifetimeSec = 30` e `bodyLimit = 10`: corpos fora da visão somem depois de 30 s; nunca há mais de 10 corpos registrados por muito tempo; nenhum some na frente do jogador; armas do chão somem junto |
| 8 | Módulo desligado | `modules.esc = false`: nenhum esquadrão, nenhum erro; TRC desligado por dependência (teste 4 da E0) |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 26–31).

- Arquivos como na tabela do topo, mais `Director/ARC_WaypointUtil.c`. `ARC_Core` cria `ARC_Visibility` e `ARC_PositionFinder` antes dos módulos e tem os getters. `HandleControllableDestroyed` registra no cleanup as mortes de fora dos esquadrões (T6).
- **Nome do navmesh e `GetReachablePoint`:** ainda não observados em jogo. O código usa `"Soldiers"` e, se o componente não existir, registra uma vez `Navmesh 'Soldiers' not found; navmesh check skipped (R-03)`. Conferir no log do primeiro teste e anotar aqui.

### Desvios

1. **Ganchos de depuração:** o "Num6" virou **F5** (não há teclado numérico, decisão do usuário). O F5 mostra e grava `StatusLine()`: total/teto, reserva, vivos por facção, esquadrões e motorizados, entradas do cleanup e traçados do último tick. As recusas de surgimento vão para o log em `DEBUG` com a contagem por motivo (`distance`, `water`, `space`, `navmesh`, `enemy`, `visible`, `sector`) e as recusas por orçamento com os números.
2. **`-arcIntensity N`** na linha de comando define a intensidade do `DebugAutoStart`; `tools/jogar-extremo.bat` passa `3`. O `jogar.bat` repassa argumentos extras. Motivo: os testes 4 e 6 pedem intensidade extrema, e o usuário não edita arquivos.
3. **`SpawnMotorized` recebe `minSeats`** (o `squadSizeMin` da intensidade) como parâmetro, porque a fábrica não conhece a intensidade.
4. **`OnSkirmishEnd` apaga todos os esquadrões** (membros, veículo, waypoints e grupo), menos o corpo atual do jogador. A especificação não dizia; sem isso, o Insert da E2 deixaria a IA antiga no mapa e fora do orçamento.
5. **Ordem provisória sem setor disputado:** o alvo vira o centro da área.
6. **`SquadHidden` (T7):** testa o líder com raio 15 e, em separado, os membros a mais de 15 m dele e o veículo. É mais rigoroso que "só o líder", conforme a regra "todos os membros (e o veículo) fora da visão".
7. **`FindFriendlyFrontSpawn`, sem setor próprio que sirva:** procura espaço livre num raio de 50 m do centro da área.

**Correção na E9 (07/12/2026), conflito na especificação:** a fórmula de `allowedForFaction` acima trava o povoamento quando as duas facções estão perto de `squadSizeMax`. Exemplo: `floor(8 × 1,3) − 8 = 2`, menor que `squadSizeMin`; num teste em Arland o povoamento parou em 8 contra 7. O código soma a folga de um esquadrão, que o teste 5 já previa: `+ squadSizeMax`.
