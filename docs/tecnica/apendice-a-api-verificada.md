# Apêndice A — API verificada e padrões provados

> **Fontes:** D1 = `Workbench\docs\ArmaReforgerScriptAPIPublic\html` (classes do jogo, prefixo `SCR_` e `Chimera`); D2 = `Workbench\docs\EnfusionScriptAPI\html` (engine: `BaseWorld`, widgets, `FileIO`, `Math`). As duas documentações são da branch `stable_1_89_80_2`. O jogo é 1.9.0.42 (risco `R-02`).
> **Data da verificação:** 05/12/2026.
> **Regra:** uma chamada à engine que **não** está aqui precisa ser verificada antes de ser usada (`00-processo-e-regras.md`, seção 4), e depois acrescentada a este apêndice.

Todas as assinaturas abaixo foram copiadas da documentação local.

## 1. Mundo, traçado e câmera (`BaseWorld`, D2)

| Chamada | Assinatura | Observação |
|---|---|---|
| `GetSurfaceY` | `proto external float GetSurfaceY(float x, float z)` | |
| `IsOcean` | `proto external bool IsOcean()` | |
| `GetOceanBaseHeight` | `proto external float GetOceanBaseHeight()` | Usado no teste de terra (E2) |
| `GetOceanHeight` | `proto external float GetOceanHeight(float worldX, float worldZ)` | |
| `GetWorldTime` | `proto external float GetWorldTime()` | Milissegundos; `ARC_Util.Now()` divide por 1000 |
| `GetCurrentCamera` | `proto external void GetCurrentCamera(out vector mat[4])` | `mat[2]` = frente, `mat[3]` = posição |
| `GetBoundBox` | `proto external void GetBoundBox(out vector mins, out vector maxs)` | Retorna `void` (E5, centro aleatório) |
| `TraceMove` | `proto external float TraceMove(inout TraceParam param, TraceFilterCallback filterCallback = null)` | Fração 0–1 |
| `QueryEntitiesBySphere` | `proto external bool QueryEntitiesBySphere(vector center, float radius, QueryEntitiesCallback addEntity, QueryEntitiesCallback filterEntity = null, EQueryEntitiesFlags queryFlags = EQueryEntitiesFlags.ALL)` | Callback: `bool Func(IEntity e)`; retornar `true` para continuar |
| `TraceParam` | campos `vector Start`, `vector End`, `TraceFlags Flags`, `IEntity Exclude` **ou** `array<IEntity> ExcludeArray`, `int LayerMask = 0xffffffff`, `IEntity TraceEnt` | `Exclude` e `ExcludeArray` são mutuamente exclusivos |
| `TraceFlags` | `ENTS`, `WORLD`, `OCEAN`, `VISIBILITY`, `ANY_CONTACT`, `ALL_CONTACTS`, `DEFAULT` | |
| `ChimeraWorld.CastFrom` | `static proto ChimeraWorld CastFrom(BaseWorld world)` | D1 |
| `ChimeraWorld.GetTimeAndWeatherManager` | `proto external TimeAndWeatherManagerEntity GetTimeAndWeatherManager()` | D1 |
| `SCR_WorldTools.FindEmptyTerrainPosition` | `static bool FindEmptyTerrainPosition(out vector outPosition, vector areaCenter, float areaRadius, float cylinderRadius = 0.5, float cylinderHeight = 2, TraceFlags flags = TraceFlags.ENTS \| TraceFlags.OCEAN, BaseWorld world = null, SCR_DebugShapeManager debugDrawMgr = null)` | D1 |

## 2. Hora e clima

| Chamada | Assinatura | Declarada em |
|---|---|---|
| `SetTimeOfTheDay` | `proto external bool SetTimeOfTheDay(float hours24, bool immediateChange = false)` | `BaseWeatherManagerEntity` (D2) |
| `GetWeatherStatesList` | `proto external void GetWeatherStatesList(out notnull array<ref WeatherState> outStates)` | `BaseWeatherManagerEntity` (D2) |
| `GetCurrentWeatherState` | `proto external ref WeatherState GetCurrentWeatherState()` | `BaseWeatherManagerEntity` (D2) |
| `WeatherState.GetStateName` | `proto external string GetStateName()` | `WeatherState` (D2) |
| `WeatherState.GetLocalizedName` | `proto external string GetLocalizedName()` | `WeatherState` (D2) |
| `ForceWeatherTo` | `void ForceWeatherTo(bool setLooping, string weatherID = string.Empty, float transitionDuration = 0, float stateDuration = 0.001, int playerThatChangedWeather = 0)` | `TimeAndWeatherManagerEntity` (D1) |

> A herança `TimeAndWeatherManagerEntity` → `BaseWeatherManagerEntity` não aparece na lista de membros da D1. Se `GetWeatherStatesList` não compilar sobre `TimeAndWeatherManagerEntity`, registrar e usar só `CURRENT` (E5).

## 3. IA: mundo, limites e navmesh

| Chamada | Assinatura | Observação |
|---|---|---|
| `GetGame().GetAIWorld()` | `proto external AIWorld GetAIWorld()` | Em `ChimeraGame` e `ArmaReforgerScripted`. Fazer `SCR_AIWorld.Cast(...)` |
| `GetLimitOfActiveAIs` / `SetLimitOfActiveAIs` | `proto external int GetLimitOfActiveAIs()` / `proto external void SetLimitOfActiveAIs(int max)` | `AIWorld` |
| `CanLimitedAIBeAddedForFaction` | `proto external bool CanLimitedAIBeAddedForFaction(FactionKey factionKey)` | `ChimeraAIWorld`; recebe a **chave**, não a `Faction` |
| `GetAILimitForFaction` | `proto external int GetAILimitForFaction(FactionKey factionKey)` | `ChimeraAIWorld` |
| `GetNavmeshWorldComponent` | `proto external NavmeshWorldComponent GetNavmeshWorldComponent(string name)` | Nome usado: `"Soldiers"` (confirmar no teste; registrar o nome real) |
| `NavmeshWorldComponent.GetReachablePoint` | `proto external bool GetReachablePoint(vector originPoint, float distance, vector outPosition)` | **Usar só o retorno** (ver divergências) |
| `AIPathfindingComponent.GetClosestPositionOnNavmesh` | `proto external bool GetClosestPositionOnNavmesh(vector position, vector searchHalfExtents, out vector correctedPosition)` | Componente por agente; **não** usado na Fase 1 |

## 4. IA: agentes, grupos e waypoints

| Chamada | Assinatura | Observação |
|---|---|---|
| `AIControlComponent.ActivateAI` | `proto external bool ActivateAI(bool forced = true)` | |
| `AIControlComponent.IsAIActivated` | `proto external bool IsAIActivated()` | |
| `AIControlComponent.GetControlAIAgent` | `proto external AIAgent GetControlAIAgent()` | Plano B do INF-03-T6 |
| `AIGroup.AddAgent` / `RemoveAgent` | `proto external void AddAgent(AIAgent pAgent)` / `proto external void RemoveAgent(AIAgent pAgent)` | |
| `SCR_AIGroup.AddAIEntityToGroup` | `bool AddAIEntityToGroup(IEntity entity)` | |
| `SCR_AIGroup.SetFaction` | `bool SetFaction(Faction faction)` | |
| `SCR_AIGroup.SetDeleteWhenEmpty` | `void SetDeleteWhenEmpty(bool deleteWhenEmpty)` | |
| `AIGroup.ActivateAI` | `proto external bool ActivateAI(bool forced = true)` | Herdado de `AIAgent` |
| `AIGroup.GetLeaderEntity` | `proto external IEntity GetLeaderEntity()` | |
| `AIGroup.GetCurrentWaypoint` | `proto external AIWaypoint GetCurrentWaypoint()` | |
| `AIGroup.GetWaypoints` | `proto external int GetWaypoints(out array<AIWaypoint> outWaypoints)` | |
| `AIGroup.AddWaypoint` / `RemoveWaypoint` | `proto external void AddWaypoint(AIWaypoint w)` / `proto external void RemoveWaypoint(AIWaypoint w)` | |
| `AIWaypoint.SetCompletionRadius` | `proto external void SetCompletionRadius(float r)` | |
| `SCR_AIWaypoint.SetPriorityLevel` | `void SetPriorityLevel(float priority)` | |
| `SCR_AIActionBase.PRIORITY_LEVEL_PLAYER` | `const static float PRIORITY_LEVEL_PLAYER = 1000` | |
| `SCR_TimedWaypoint.SetHoldingTime` | `void SetHoldingTime(float holdingTime)` | `SCR_SuppressWaypoint` herda; o único setter próprio dele é `SetSuppressionHeight(float)` |
| `SCR_EntityWaypoint.SetEntity` / `SCR_BoardingEntityWaypoint.SetEntity` | `void SetEntity(IEntity entity)` | Embarque no veículo escolhido (E7) |

## 5. Personagens, dano e veículos

| Chamada | Assinatura | Observação |
|---|---|---|
| `ChimeraCharacter.GetCharacterController` | `proto external CharacterControllerComponent GetCharacterController()` | |
| `ChimeraCharacter.GetDamageManager` | `proto external SCR_DamageManagerComponent GetDamageManager()` | |
| `ChimeraCharacter.IsInVehicle` | `proto external bool IsInVehicle()` | |
| `ChimeraCharacter.GetCompartmentAccessComponent` | `proto external CompartmentAccessComponent GetCompartmentAccessComponent()` | Tipo da engine: fazer `SCR_CompartmentAccessComponent.Cast(...)` antes de `MoveInVehicle` ou `GetVehicle` |
| `CompartmentAccessComponent.GetVehicleIn` | estático, recebe o personagem e retorna o veículo (ou `null`) | Usado no `CLD_RIS.c:1080`. A assinatura exata não foi copiada da documentação; o uso compila no `CLD_RIS` |
| `SCR_CompartmentAccessComponent.GetVehicle` | `IEntity GetVehicle()` / `IEntity GetVehicle(out int compartmentID)` | |
| `SCR_CompartmentAccessComponent.MoveInVehicle` | `bool MoveInVehicle(IEntity vehicle, ECompartmentType compartmentType, bool performWhenPaused = false, BaseCompartmentSlot customSlot = null)` | |
| `CharacterControllerComponent.GetLifeState` | `proto external ECharacterLifeState GetLifeState()` | `ECharacterLifeState`: `ALIVE`, `DEAD`, `INCAPACITATED` |
| `CharacterControllerComponent.IsDead` | `proto external bool IsDead()` | |
| `SetInThirdPersonView` / `IsInThirdPersonView` | `proto external void SetInThirdPersonView(bool state)` / `proto external bool IsInThirdPersonView()` | `CharacterControllerComponent` |
| `SCR_DamageManagerComponent.GetDamageManager` | `static SCR_DamageManagerComponent GetDamageManager(notnull IEntity owner)` | Estático |
| `IsDestroyed` / `SetHealthScaled` | `proto external bool IsDestroyed()` / `proto external bool SetHealthScaled(float health)` | `DamageManagerComponent` |
| `SCR_EntityHelper.DeleteEntityAndChildren` | `static void DeleteEntityAndChildren(IEntity entity)` | |
| `BaseCompartmentManagerComponent.GetCompartments` | `proto external int GetCompartments(out notnull array<BaseCompartmentSlot> outCompartments)` | |
| `BaseCompartmentSlot.SpawnCharacterInCompartment` | `IEntity SpawnCharacterInCompartment(ResourceName characterPrefab, inout AIGroup group, ResourceName groupPrefab = "{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et")` | Passar o grupo já criado (E3) |
| `BaseCompartmentSlot.IsCompartmentAccessible` | `bool IsCompartmentAccessible()` | |
| `GetOccupant` / `GetType` | `proto external IEntity GetOccupant()` / `proto external ECompartmentType GetType()` | `ECompartmentType` confirmados: `PILOT`, `TURRET`, `CARGO` |
| `AIControlComponent.ActivateAI` / `DeactivateAI` / `IsAIActivated` | `proto external bool ActivateAI(bool forced = true)` / `proto external void DeactivateAI()` / `proto external bool IsAIActivated()` | D1 (conferido em 06/12/2026) |
| `SCR_PlayerFactionAffiliationComponent` | herda `SetAffiliatedFaction(Faction faction)` e `SetAffiliatedFactionByKey(FactionKey)` de `FactionAffiliationComponent` | D1. **Não existe** `PlayerFactionAffiliationComponent` sem `SCR_` |
| `SCR_DamageManagerComponent.GetInstigator` | `proto external notnull Instigator GetInstigator()` | D1. Usado no gancho de destruição (seção 13.8) |
| `SCR_SpawnLogic.OnPlayerEntityLost_S` | `protected void OnPlayerEntityLost_S(int playerId)` | D1: é **protegido**; o override precisa de `protected override`. `OnPlayerKilled_S` é público |

## 6. Percepção

| Chamada | Assinatura | Observação |
|---|---|---|
| `PerceptionComponent.GetTargetsList` | `proto external int GetTargetsList(out notnull array<BaseTarget> outTargets, ETargetCategory category)` | |
| `ETargetCategory` | `UNKNOWN`, `DETECTED`, `FRIENDLY`, `ENEMY`, `FACTIONLESS`, `STATIC` | |
| `BaseTarget.GetTimeSinceSeen` / `GetTargetEntity` | `proto external float GetTimeSinceSeen()` / `proto external IEntity GetTargetEntity()` | |

## 7. Jogador, posse e renascimento

| Chamada | Assinatura | Observação |
|---|---|---|
| `SCR_PlayerController.GetLocalControlledEntity` | `static IEntity GetLocalControlledEntity()` | |
| `SCR_PlayerController.GetLocalPlayerId` | `static int GetLocalPlayerId()` | |
| `SCR_PlayerController.SetPossessedEntity` | `void SetPossessedEntity(IEntity entity)` | Só no `SCR_PlayerController` (método `SET_POSSESSED`) |
| `PlayerController.SetControlledEntity` | `proto external bool SetControlledEntity(IEntity entity)` | Engine (método `SET_CONTROLLED`) |
| `SCR_RespawnComponent.RequestSpawn` | `bool RequestSpawn(SCR_SpawnData data)` | Método `REQUEST_SPAWN` |
| `SCR_PossessSpawnData.FromEntity` | `static SCR_PossessSpawnData FromEntity(notnull IEntity entity)` | |

## 8. Mapa

| Chamada | Assinatura | Observação |
|---|---|---|
| `SCR_MapMarkerManagerComponent.GetStaticMarkers` | `array<SCR_MapMarkerBase> GetStaticMarkers()` | |
| `SCR_MapMarkerBase.GetWorldPos` | `void GetWorldPos(out int pos[2])` | Par de inteiros x, z |
| `SCR_MapMarkerBase.GetType` / `GetMarkerOwnerID` | `SCR_EMapMarkerType GetType()` / `int GetMarkerOwnerID()` | Os valores do enum não estão na documentação; os usados vêm do `CLD_RIS` (seção 12) |

## 9. Interface

| Chamada | Assinatura | Observação |
|---|---|---|
| `WorkspaceWidget.ProjWorldToScreen` | `proto external vector ProjWorldToScreen(vector pos, BaseWorld world, int cam = -1)` | `[0]`, `[1]` em pixels sem DPI; `[2] > 0` = à frente da câmera |
| `DPIUnscale` / `GetWidth` / `GetHeight` | `proto external float DPIUnscale(float v)` / `proto external int GetWidth()` / `proto external int GetHeight()` | |
| `FrameSlot.SetPos` | `static proto void SetPos(notnull Widget widget, float x, float y)` | |
| `MenuManager.OpenMenu` | `proto external MenuBase OpenMenu(ScriptMenuPresetEnum preset, int userId = 0, bool unique = false, bool hideParentMenu = true)` | |
| `MenuManager.CloseMenu` / `CloseMenuByPreset` | `proto external bool CloseMenu(MenuBase menu)` | `CloseMenuByPreset` também existe |
| `ChimeraMenuBase` | `OnMenuOpen()`, `OnMenuClose()`, `OnMenuUpdate(float tDelta)` | `override` |
| `ScriptedWidgetEventHandler.OnClick` | `bool OnClick(Widget w, int x, int y, int button)` | |

## 10. Arquivos, JSON, eventos e matemática

| Chamada | Assinatura | Observação |
|---|---|---|
| `FileIO.MakeDirectory` / `FileExists` / `CopyFile` / `DeleteFile` | `static proto bool MakeDirectory(string name)` / `FileExists(string name)` / `CopyFile(string sourceName, string destName)` / `DeleteFile(string name)` | D2 |
| `SCR_JsonSaveContext` | `WriteValue(string name, void value)`, `SaveToFile(string fileName)`, `string ExportToString()` | |
| `SCR_JsonLoadContext` | `ReadValue(string name, out void value)`, `LoadFromFile(string fileName)`, `ImportFromString(string jsonData)` | |
| `ScriptInvokerBase<T>` | `Insert(T fn)`, `Remove(T fn)`, `Invoke(...)`, `Clear()` | `T` = `typedef` de função |
| `Math.RandomInt` | `static proto int RandomInt(int min, int max)` | **`max` exclusivo**. Para incluir o máximo: `Math.RandomIntInclusive` |
| `Math.Atan2` / `Math.Floor` / `Math.RAD2DEG` | `proto float Atan2(float y, float x)`; `proto float Floor(float f)`; constante estática `RAD2DEG` | D2, `interfaceMath` (conferido em 06/12/2026). Usados pela roda (E7, `ARC_Wheel.IndexFromAngle`) |
| `Math.RandomFloat` / `RandomFloat01` | `static proto float RandomFloat(float min, float max)` / `static proto float RandomFloat01()` | `RandomFloat01` em [0, 1] |
| `Math.PI2` | `static const float PI2` | |
| `GameProject.GetLoadedAddons` | `static proto void GetLoadedAddons(notnull out array<string> addonGUIDs)` | D2, `interfaceGameProject` (conferido em 06/12/2026). Retorna os **GUIDs** dos addons carregados. **Ainda não compilado** (EM, LEG-T1, `R-15`) |
| `string.ToType` | `proto external TypeName ToType()` | D2, `interfacestring`. Plano B da detecção do `CLD_RIS` (`"CLD_RIS".ToType() != null`) |
| `BaseWorld.FindEntityByName` | `proto external IEntity FindEntityByName(string name)` | D2. `ARC_Util.FindStagingPoint` |
| `GameProject.GetAddonID` / `GetAddonTitle` / `IsVanillaAddon` | `static proto string GetAddonID(string GUID)` / `static proto string GetAddonTitle(string GUID)` / `static proto bool IsVanillaAddon(string GUID)` | D2. Úteis para registrar no log o que foi detectado |

## 11. Divergências encontradas (documentação × uso esperado)

| Item | Esperado | Documentado | O que fazer |
|---|---|---|---|
| `NavmeshWorldComponent.GetReachablePoint` | terceiro parâmetro `out vector` | `vector outPosition`, **sem** `out` | Usar só o `bool` de retorno; não confiar que o vetor muda (E3 já ajustado) |
| `GetClosestPositionOnNavmesh` | em `NavmeshWorldComponent` | em `AIPathfindingComponent` | Não usar na Fase 1 |
| `SetPossessedEntity` | em `PlayerController` | só em `SCR_PlayerController`, retorna `void` | O E0 já faz o cast para `SCR_PlayerController` |
| `GetWeatherStates` | nome suposto | `GetWeatherStatesList(out ...)` | E5 já ajustado |
| Membro chamado `debug` ou `log` (compilador, 06/12/2026) | nome de campo comum | o compilador recusa ("Syntax error" na linha do `class`) | `ARC_Config.debugging` e `ARC_Config.logging`; as chaves do `config.json` mudam junto |
| `static bool IsOpen()` em subclasse de `ChimeraMenuBase` (compilador) | método estático novo | "Multiple declaration of function 'IsOpen'": a base já tem `IsOpen` | `ARC_PanelMenu.IsPanelOpen()` |
| `SCR_JsonLoadContext` / `SCR_JsonSaveContext` | API atual | compila com aviso de obsoleto ("use JsonLoadContext") | Mantido; trocar só se quebrar |
| `GameProject.GetLoadedAddons(out array<string>)` (compilador, 06/12/2026) | não verificado | **compila** | LEG-T1 usa; o formato das strings fica registrado no log `Loaded addons` |
| `string.Join(sep, array)` (compilador) | 2 parâmetros | "Not enough parameters" | Concatenar à mão |
| Variável local chamada `owned` (compilador, 06/12/2026) | nome comum | "Expected name, not a keyword 'owned'" | `owned` é palavra reservada do Enforce; usar outro nome (`ownSectors`) |
| Degraus de `SetSightsRange` (log de 10/12/2026, prova S1) | distância cresce com o índice | **não monótona**: na mira de ferro do AK-74 o índice 0 é o "П" (440 m), depois 100, 200… | `ARC_ZeroTable.RisingAt`: só parar de subir num trecho crescente; escolher o mais próximo entre os lidos |
| `BaseWeaponComponent.GetSights()` (prova S1) | talvez não devolva a mira em uso | acompanha a mira em uso (na PGO-7, o FOV da chave mudou de 312 para 106 com o zoom) | Mantido; `GetCurrentSights()` não é necessário |

## 12. Enumerações sem valores na documentação

Os valores abaixo **não** aparecem na documentação local. Use só os que estão provados no `CLD_RIS` ou descubra no jogo:

| Enumeração | Valores usados | Fonte |
|---|---|---|
| `SCR_EMapMarkerType` | `PLACED_CUSTOM`, `PLACED_MILITARY`, `PLACED_RECON` | `CLD_RIS.c:1220` (compila) |
| `EPhysicsLayerPresets` | não usado na Fase 1 (traçados com `LayerMask` padrão) | — |
| `EEntityCatalogType`, `EEditableEntityLabel` | descobertos em tempo de execução | E1, CAT-T0 |
| `ChimeraMenuPreset` | estendido com `modded enum` (`ARC_PanelMenu`) | E0, CORE-T9 |

## 13. Padrões provados no `CLD_RIS`

Os trechos abaixo já compilam e funcionam no jogo 1.9 (addon `CLD_RIS`, arquivo `scripts/Game/CLD_RIS/CLD_RIS.c`). Copie a forma, não os nomes.

### 13.1 Criar entidade com orientação (`CLD_RIS.c:673-683`)

```c
protected IEntity SpawnAt(Resource res, vector pos, vector fwd)
{
	EntitySpawnParams params = new EntitySpawnParams();
	params.TransformMode = ETransformMode.WORLD;
	vector right = Vector(fwd[2], 0, -fwd[0]);
	params.Transform[0] = right;
	params.Transform[1] = "0 1 0";
	params.Transform[2] = fwd;
	params.Transform[3] = pos;
	return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
}
```

### 13.2 Traçado pela mira, excluindo o jogador e o veículo dele (`CLD_RIS.c:1075-1099`)

```c
IEntity player = SCR_PlayerController.GetLocalControlledEntity();
array<IEntity> exclude = {};
if (player)
{
	exclude.Insert(player);
	IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(player);
	if (vehicle)
		exclude.Insert(vehicle);
}

TraceParam trace = new TraceParam();
trace.Start = mat[3];
trace.End = mat[3] + mat[2] * 2500;
trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
trace.ExcludeArray = exclude;

float fraction = GetGame().GetWorld().TraceMove(trace, null);
if (fraction >= 1)
	return false;
pos = trace.Start + (trace.End - trace.Start) * fraction;
```

### 13.3 Trocar a ordem de um grupo por um waypoint (`CLD_RIS.c:1102-1130`)

```c
array<AIWaypoint> waypoints = {};
group.GetWaypoints(waypoints);
foreach (AIWaypoint old : waypoints)
	group.RemoveWaypoint(old);

Resource res = Resource.Load(WAYPOINT_MOVE);
if (!res || !res.IsValid())
	return false;

EntitySpawnParams params = new EntitySpawnParams();
params.TransformMode = ETransformMode.WORLD;
params.Transform[3] = pos;

SCR_AIWaypoint wp = SCR_AIWaypoint.Cast(GetGame().SpawnEntityPrefabLocal(res, null, params));
if (!wp)
	return false;

wp.SetPriorityLevel(SCR_AIActionBase.PRIORITY_LEVEL_PLAYER);
wp.SetCompletionRadius(radius);
group.AddWaypoint(wp);
```

### 13.4 Ativar a IA do grupo (`CLD_RIS.c:949-950`) e tripulação num assento (`CLD_RIS.c:997`)

```c
if (!slave.IsAIActivated())
	slave.ActivateAI();

IEntity crew = slot.SpawnCharacterInCompartment(crewPrefab, group);
```

### 13.5 Texto na tela por código (`CLD_RIS.c:1731-1770`)

```c
WorkspaceWidget workspace = GetGame().GetWorkspace();
Widget root = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 10000);
FrameSlot.SetAnchorMin(root, 0, 0);
FrameSlot.SetAnchorMax(root, 1, 1);
FrameSlot.SetOffsets(root, 0, 0, 0, 0);

TextWidget t = TextWidget.Cast(workspace.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 10001, root));
t.SetFont(FONT);
t.SetExactFontSize(size);
t.SetShadow(2, 0xFF000000, 1, 1, 1);
FrameSlot.SetAnchor(t, anchorX, anchorY);
FrameSlot.SetAlignment(t, alignX, alignY);
FrameSlot.SetPos(t, posX, posY);
FrameSlot.SetSizeToContent(t, false);
FrameSlot.SetSize(t, width, height);
```

O mod usa as camadas 9500 e 9600 para a escaramuça. O HUD herdado (etapa EM) mantém 10000 e 10001, como no `CLD_RIS`.

### 13.6 Teclas por contexto (`CLD_RIS.c:256-283`)

```c
InputManager im = GetGame().GetInputManager();
if (!im)
	return;
im.ActivateContext("CLD_RISContext");          // a cada quadro, antes de ler
if (m_bShopOpen)
	im.ActivateContext("CLD_RISShopContext");  // contexto extra so quando necessario
...
if (im.GetActionTriggered("CLD_RIS_TurretReload"))
	TurretReload(gunner);
```

### 13.7 Marcador do mapa (`CLD_RIS.c:1201-1240`)

Ver a cópia descrita no E5 (ESC-01-T4): `GetStaticMarkers()`, filtro por `GetType()` com os três valores da seção 12, preferência por `GetMarkerOwnerID() == SCR_PlayerController.GetLocalPlayerId()`, e `GetWorldPos(xy)` → `Vector(xy[0], 0, xy[1])`.

### 13.8 Ganchos de destruição e de chat (`CLD_RIS_Hooks.c:43-62`)

Base da LEG-T7. Assinaturas exatas que compilam nesta versão:

```c
modded class SCR_DamageManagerComponent
{
	protected override void OnDamageStateChanged(EDamageState newState, EDamageState previousDamageState, bool isJIP)
	{
		super.OnDamageStateChanged(newState, previousDamageState, isJIP);
		if (newState == EDamageState.DESTROYED && previousDamageState != EDamageState.DESTROYED && !isJIP)
			ARC_Runtime.NotifyEntityDestroyed(GetOwner(), GetInstigator());   // no CLD_RIS: CLD_RIS.OnEntityDestroyed
	}
}

modded class SCR_ChatPanelManager
{
	override protected void InitDefaultChatCommands()
	{
		super.InitDefaultChatCommands();
		// registrar os comandos herdados (ver CLD_RIS_Hooks.c:55 em diante)
	}
}
```

## 14. Fase 2 — APIs de helicóptero levantadas (sabatina 3, 07/12/2026)

> **Ainda não passaram pelo compilador nem pela prova técnica** (`fase-2/E0`). Vêm do índice vanilla (`tools/vanilla.py`) e da documentação local. A E0 confirma ou corrige cada linha e move as confirmadas para as seções acima; as divergências vão para a seção 11.

| Classe | Assinatura | Fonte | Observação |
|---|---|---|---|
| `VehicleHelicopterSimulation` | `SetThrottle(float)`, `EngineStart()`, `EngineStop()`, `EngineIsOn()`, `RotorCount()`, `RotorSetForceScaleState(int, float)`, `RotorSetTorqueScaleState(int, float)`, `RotorGetRadius(int)`, `RotorGetRPM(int)`, `RotorGetState(int)`, `GetAltitudeAGL()` | `generated/Vehicle/VehicleHelicopterSimulation.c` | **Sem** cíclico, pedal ou coletivo por script |
| `HelicopterControllerComponent` | `GetSimulation()`, `Get/SetCollectiveMode(CollectiveMode)`, `Get/SetAutohoverEnabled(bool)`, `Get/SetPersistentWheelBrake(bool)`, `event OnPrepareControls()` | `generated/Vehicle/HelicopterControllerComponent.c:34-35` | O `SCR_` reaplica o modo do coletivo das configurações a cada chamada (`SCR_HelicopterControllerComponent.c:72-93`) |
| `BaseVehicleControllerComponent` | `LockPilotControls(bool)`, `ArePilotControlsLocked()`, `ForceStartEngine(ForceStartEngineParams = null)`, `GetPilotCompartmentSlot()`, `CanSwitchSeat()` | doxygen `interfaceHelicopterControllerComponent-members` | — |
| `CollectiveMode` | `LocalYOffsetAuto, LocalYOffsetManual, Sticky, Direct, LocalY, WorldY` | `generated/Vehicle/CollectiveMode.c` | Qual dá posição direta: E0, P2 |
| `ActionManager` | `SetActionValue(string, float)`, `GetActionValue(string)` | doxygen `interfaceInputManager-members` | Único uso vanilla: `SCR_CharacterControllerComponent_Test.c:11` (exemplo não usado) |
| `CharacterControllerComponent` | `static SetMouseControlAircraft(bool)`, `static GetMouseControlAircraft()`, `IsFreeLookEnabled()`, `event OnPrepareControls(IEntity, ActionManager, float, bool)` | `generated/Components/CharacterControllerComponent.c:58-59, 493` | O vanilla reaplica a opção do mouse em `SCR_PlayerController.c:266-282` |
| `Physics` | `SetVelocity(vector)`, `SetAngularVelocity(vector)`, `GetVelocity()`, `GetAngularVelocity()`, `ApplyForce(vector)`, `ApplyTorque(vector)` | doxygen `EnfusionScriptAPI` | O vanilla usa `SetVelocity` em helicóptero só como pulso a cada 2 s (`SCR_HelicopterCinematicFlyComponent.c:57-60`) |
| `CompartmentAccessComponent` | `GetInVehicle(IEntity, BaseCompartmentSlot, bool forceTeleport, int doorInfoIndex, ECloseDoorAfterActions, bool performWhenPaused)`, `GetOutVehicle_NoDoor(vector[4], bool, bool, bool = false)`, `IsSwitchingSeatsAnim()` | doxygen; uso em `SCR_CompartmentAccessComponent.c:306` | `MoveInVehicle` passa por RPC com novas tentativas de 1 s: preferir `GetInVehicle` direto |
| `BaseCompartmentSlot` | `GetCompartmentSection()` | `GameCode/Vehicle/BaseCompartmentSlot.c:65` | Troca vanilla recusa seções diferentes |
| `CharacterHeadAimingComponent` | `SetLimitAnglesOverride(float down, float up, float left, float right)`, `ResetLimitAnglesOverride()`, `GetLookAngles()` | `generated/Character/CharacterHeadAimingComponent.c:20-24` | Câmera presa: técnica de `ARC_TurretAim.c:218-224` |
| `SCR_VehicleDamageManagerComponent` | `ProcessCollision(notnull SCR_CollisionDamageContainer)`, `FilterContact(IEntity, IEntity, Contact)` | `SCR_VehicleDamageManagerComponent.c:1332, 1511` | `MIN_IMPULSE_THRESHOLD = 5` (linha 278) |
| `SCR_CollisionDamageContainer` | `float m_fDamageShare = 1` (público) | `SCR_CollisionDamageContainer.c:11` | Zerar antes do `super` anula o dano da colisão (E4) |
| `BaseWorld` | `GetSurfaceY(x, z)`, `GetOceanBaseHeight()`, `QueryEntitiesBySphere(...)` | usos em `SCR_TeleportPlayerManualCameraComponent.c:47`, `SCR_AIFindAvailableVehicle.c:69` | Busca de zona de pouso (E4) |
| `SCR_UISoundEntity` | `static SoundEvent(string)` com `SCR_SoundEvent.*` | `SCR_CampaignFeedbackComponent.c:193` | Avisos sonoros |

## 15. Fase 1.1 — APIs levantadas (sabatina 4, 08/12/2026)

> **Todas compilam (E10). A prova S1 confirmou as linhas de zeragem (`SetSightsRange`, `IsWeaponADS`, `GetSights`, `GetCurrentSightsRange`, 11/12/2026); as de formação, modo de combate, curar e desvirar aguardam a S2 no teste da Fase 1.2.** Antes: Vêm do índice vanilla (`tools/vanilla.py`). A E10 confirma ou corrige cada linha e move as confirmadas para as seções acima; as divergências vão para a seção 11.

| Classe | Assinatura | Fonte | Observação |
|---|---|---|---|
| `CharacterControllerComponent` | `SetSightsRange(int index)`, `IsWeaponADS()`, `GetWeaponManagerComponent()` | `generated/Components/CharacterControllerComponent.c:264, 243, 91` | `SetSightsRange` sem uso vanilla (`R-19`, prova S1) |
| `BaseWeaponManagerComponent` | `GetCurrentWeapon()`, `GetCurrentSights()` | `generated/Weapon/BaseWeaponManagerComponent.c:27, 31` | — |
| `BaseWeaponComponent` | `GetSights()`, `GetCurrentSightsZeroing()` | `generated/Weapon/BaseWeaponComponent.c:33, 28` | Qual devolve a mira em uso: S1 |
| `BaseSightsComponent` | `GetCurrentSightsRange()` (x = animação, y = distância), `GetFOV()` | `generated/Weapon/BaseSightsComponent.c:76` | Vetor zero = mira sem degraus |
| `AIFormationComponent` | `SetFormation(string)`, `GetFormation()` | `generated/AI/AIFormationComponent.c:16-17` | Nomes = `SCR_EAIGroupFormation` (Wedge, Line, Column, StaggeredColumn) |
| `AIGroupMovementComponent` | `GetMoveHandlerAgentCount(int)`, `SetFormationDefinition(int, string)` | uso em `SCR_AISetGroupFromation.c:47-61` | — |
| `SCR_AIGroupSettingsComponent` | `AddSetting(...)`, `RemoveSettingsOfTypeAndOrigin(typename, SCR_EAISettingOrigin)`, `GetCurrentSetting(typename)` | `SCR_AISettingsBaseComponent.c:185`; uso em `SCR_AISetGroupFromation.c:31` | Prioridade entre origens: S2 (`R-23`) |
| `SCR_AIGroupFormationSetting` | `static Create(SCR_EAISettingOrigin, SCR_EAIGroupFormation)` | `SCR_AIGroupFormationSetting.c:20` | — |
| `SCR_AIGroupUtilityComponent` | `SetCombatMode(EAIGroupCombatMode)`, `GetCombatModeExternal()` | `SCR_AIGroupUtilityComponent.c:140, 147` | FIRE_AT_WILL = 0, HOLD_FIRE = 1, RETURN_FIRE = 2 |
| `SCR_EntityWaypoint` | `SetEntity(IEntity)` | `SCR_EntityWaypoint.c:64` | Curar: `SCR_CharacterEntityWaypointGroupCommand.c:52-60` |
| `SCR_CharacterDamageManagerComponent` | `CanBeHealed(bool ignoreHealingDOT = true)` | `SCR_CharacterDamageManagerComponent.c:654` | "Ferido" do comando Curar |
| `SCR_AIVehicleUsability` | `static IsVehicleFlipped(IEntity)` | `AI/Utils/SCR_AIUtils.c:296` | — |
| `CompartmentAccessComponent` | `GetOutVehicle(EGetOutType, int, ECloseDoorAfterActions, bool, bool = false)` | `generated/Components/CompartmentAccessComponent.c:33`; uso em `SCR_DisembarkContextAction.c:79` | Desembarque imediato com `EGetOutType.TELEPORT` |
| `SCR_CharacterIdentityComponent` | `GetFormattedFullName(out string, out string, out string, out string)` | uso em `SCR_AIInfoComponent.c:455` | Nomes da lista (`R-24`) |
| `WidgetManager` | `Translate(string, ...)` | uso em `SCR_VonDisplay.c:346` | — |
| Recursos | `AIWaypoint_Heal.et` `{36ED7C150D5BB654}`, `AIWaypoint_UnflipVehicle.et` `{158B09C431AA2D91}` | `tools/rdb_lookup.py` | — |

## 16. Fases 1.2 e 2.1 — APIs levantadas (sabatina 5, 11/12/2026)

Vistas na fonte vanilla (`tools/vanilla.py`) pelo juiz A; **nenhuma compilada no mod ainda**. Caminhos relativos a `vanilla/scripts/Game/`.

| Classe | Membros | Fonte | Observação |
|---|---|---|---|
| `SCR_AIWaypointArtillerySupport` | `SetTargetShotCount(int, bool invokeEvent = true)`, `SetActive(bool, bool = true)`, `SetAmmoType(SCR_EAIArtilleryAmmoType, bool = true)`, `GetTargetShotCount()`, `IsActive()` | `AI/Group/SCR_AIWaypointArtillerySupport.c:17-56` | Alvo = origem do waypoint (`:118`); `-1` tiros = infinito. Prefab `AIWaypoint_ArtillerySupport.et` `{C524700A27CFECDD}` |
| `SCR_EAIArtilleryAmmoType` | HIGH_EXPLOSIVE, SMOKE, ILLUMINATION, PRACTICE | — | — |
| `SCR_AIGroupUtilityComponent` | `AddUsableVehicle(notnull SCR_AIVehicleUsageComponent)` | `SCR_AIGroupUtilityComponent.c:959` | A atividade de artilharia só usa veículos já registrados no grupo |
| `SCR_AIVehicleUsageComponent` | `static FindOnNearestParent(IEntity, out IEntity)` | `SCR_AIVehicleUsageComponent.c:140` | — |
| `SCR_AIStaticArtilleryBehavior` | `GetOnArtilleryFired()` `(SCR_AIStaticArtilleryBehavior, AIAgent)`, `GetShotCount()` | `AI/Behavior/SCR_AIStaticArtilleryBehavior.c:57-68` | Procura caixa de granadas por perto (`:4-7`, `R-29`) |
| `SCR_AIStaticArtilleryActivity` | — | `AI/Behavior/SCR_AIStaticArtilleryActivity.c:155-163, 240-244` | Falha de alcance/munição é silenciosa (`Fail()` completa o waypoint) |
| `EEntityCatalogType` | `WEAPONS_TRIPOD = 80` | `Configs/EntityCatalog/{US,USSR}/WeaponTripod_EntityCatalog_*.conf` | M252 (US), 2B14 (USSR); FIA sem morteiro |
| `SCR_MapEntity` | `GetMapInstance()`, `IsOpen()`, `GetOnSelection()` (coordenadas de tela), `GetOnMapClose()`, `ScreenToWorld(int, int, out float, out float)`, `GetMapCursorWorldPosition(out float, out float)` | `Map/SCR_MapEntity.c:104, 225, 950` | Abrir: `OpenMenu(ChimeraMenuPreset.MapMenu)` (`SCR_MapGadgetComponent.c:99`); exige `SCR_MapConfigComponent` no modo de jogo |
| `SCR_MapRadialUI` | `GetInstance()`, `AddRadialEntry(string, category = null)`, `GetOnEntryPerformedInvoker()` `(SCR_SelectionMenuEntry, float[] worldPos)`, `GetOnMenuInitInvoker()` | `Map/ComponentsUI/SCR_MapRadialUI.c:227-252` | Padrão em `SCR_CampaignFastTravelComponent.c:~160-187` |
| `HelicopterControllerComponent` | `SetAutohoverEnabled(bool)`, `GetAutohoverEnabled()` | uso em `SCR_BaseGameMode.c:954-956` | — |
| `BaseVehicleControllerComponent` | `GetWeaponManager()` | `BaseVehicleControllerComponent.c:27` | Armas do piloto |
| `BaseWeaponManagerComponent` | `GetCurrentMuzzleTransform(out vector[4])` | `generated/Weapon/BaseWeaponManagerComponent.c:64` | Já usado em `ARC_TurretAim.c:415-417` |
| `BaseWeaponComponent` | `GetInitialProjectileSpeed()` | `BaseWeaponComponent.c:46` | Previsão de impacto (`R-32`) |
| `SCR_TerrainHelper` | `GetTerrainY(vector, world = null, noUnderwater = false, TraceParam trace = null)` | `Helpers/SCR_TerrainHelper.c:12-44` | Só traça quando recebe `trace` |
| `CharacterCameraHandlerComponent` | câmera `CHARACTERCAMERA_3RD_TURRET`, `CheckIsInTurret` | `CharacterCameraHandlerComponent.c:~150-243` | Aceita torre anexada a assento comum (`GetAttachedTurret()`, `ExtBaseCompartmentSlot.c:75`) |
| `SCR_AIStaticArtilleryVehicleUsageComponent` | `GetAmmoResourceName(SCR_EAIArtilleryAmmoType)` | `AI/Components/SCR_AIStaticArtilleryVehicleUsageComponent.c:40` | Granada que a IA busca na caixa (E11) |
| `SCR_ArsenalInventoryStorageManagerComponent` | `IsPrefabInArsenalStorage(ResourceName)` | `SCR_ArsenalInventoryStorageManagerComponent.c:22` | Critério da IA para achar a caixa (`SCR_AIFindArsenalWithPrefab.c`) |
| `SCR_MuzzleEffectComponent` | `GetOnWeaponFired()` `(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)` | `SCR_MuzzleEffectComponent.c:13`; uso em `SCR_TutorialStageMortars_FireShell.c:26-43` | Contagem de tiros do morteiro (E11) |
| `SCR_MapEntity` | `GetOnMapOpen()`, `GetOnMapClose()`, `WorldToScreen(float, float, out int, out int, bool withPan = false)` | `Map/SCR_MapEntity.c:88, 92, 904` | `GetOnSelection` entrega coordenadas de tela escaladas (`:848`) |
| `CanvasWidget`, `PolygonDrawCommand`, `LineDrawCommand` | `SetDrawCommands(...)`; `m_Vertices`, `m_iColor`, `m_fWidth`, `m_bShouldEnclose` | doxygen `EnfusionScriptAPI`; uso em `SCR_MapDescriptorManualCameraComponent.c:95` | Criação por código: `GameLibWidgetType.CanvasWidgetTypeID` |
| `BaseTarget` | `GetLastSeenPosition()`, `GetTimeSinceSeen()` | `BaseTarget.c:22, 34` | ART-04 |
| Recursos | `AIWaypoint_ArtillerySupport.et` `{C524700A27CFECDD}`, `Mortar_2B14.et` `{D1FFE458E8AC4BDB}`, `Mortar_M252.et` `{8094D99689ABE241}`, `AmmoBoxArsenal_Mortar_US/USSR/FIA.et` `{E1FD1ACDA98123AE}`/`{2351FA1249150AE6}`/`{BE4DAABB924C83AF}` | `tools/rdb_lookup.py` (11/12/2026) | — |

**Divergência:** `SCR_HelicopterCollimatorSightComponent` não calcula balística; só desdobra a mira e muda a elevação da retícula.
