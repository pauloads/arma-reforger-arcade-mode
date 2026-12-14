# E0 — Provas técnicas automáticas

> **Objetivo:** confirmar no PC do usuário, pelo log e sem pedir nada a ele, as APIs que os juízes viram só na documentação online e os comportamentos da engine que decidem o desenho da fase: o gancho de dano, o estado caído, o inventário, o conhecimento para a IA, o comportamento vanilla da IA, as teclas e a fonte do evento de destruição.
> **Requisitos:** INF-01-T0 (S7 e S8), INF-02-T0 (S9), INF-04-T0 (S10), INF-05-T0 (S11), CORE-T13 (sonda e P7), CORE-T14 (P8). Alimenta todas as etapas.
> **Decisões:** `D-86` (E0 antes de qualquer funcionalidade), `D-87` (provas automáticas pelo log), `D-89` (fonte de destruição), `D-90`, `D-91`, `D-93` a `D-96`. **Riscos:** `R-46` a `R-49`, `R-52`, `R-53`, `R-58`, `R-60`, `R-64`.
> **Depende de:** ramo `fase-3` criado a partir do `fase-2-1` e compilando.
> **Ramo:** `fase-3`.
> **Saída:** a **Tabela de decisão da E0** (§8) preenchida no "Registro de implementação"; as linhas "decidir na E0" das etapas E1–E6 reescritas com o resultado; as divergências de assinatura anotadas para o apêndice A §11. **Nenhuma funcionalidade nova para o jogador.**

---

## Padrões de gosto em uso

Nenhum. A E0 só mede. As teclas padrão (`QT-29`, `QT-34`) entram na P7 como candidatas.

## 1. Por que esta etapa existe

A sabatina 6 rodou sem o índice vanilla e sem a doc local (relatório, "Método", item 4). Toda API fora do apêndice A está marcada **[doc online, versão a confirmar]** (`R-47`). Antes de escrever funcionalidade, a E0 responde:

| Pergunta | Prova | Etapa que depende |
|---|---|---|
| O gancho de dano é chamado? A previsão do dano acerta? O caído segura? `Kill` leva o instigador? | S7 | E4, E5 |
| A IA vanilla socorre sozinha? O `WP_HEAL` aceita um caído? O líder caído continua líder? | S8 | E5, E6 |
| Dá para mover um carregador de um corpo para o jogador por script, sem animação? E reabastecer numa caixa de arsenal? | S9 | E2 |
| `AddOrUpdateGunshot` faz o grupo aliado reagir? A escolha com tolerância de 1,5° acerta? | S10 | E3 |
| O vanilla já flanqueia, joga fumaça, mede supressão? Quem tem fumaça? Quanto vive um veículo atingido? | S11 | E6 |
| H e o botão do meio estão livres a pé no vanilla? | P7 | E1 |
| `OnControllableDestroyed` traz o instigador certo e vê todas as mortes? | P8 | E1, E5 |

## 2. Como as provas rodam (sem o usuário)

1. O agente compila e roda `bash tools/fumaca.sh F3-E0 300 - -arcIntensity 1` (Everon, intensidade média, início automático, 5 min). O script aplica o preset, abre o jogo, espera, fecha, restaura o perfil e mostra o resumo.
2. Depois: `bash tools/fumaca.sh F3-S11 660 - -arcIntensity 1` (11 min, só a S11).
3. Se uma prova não juntar amostras suficientes (por exemplo, menos de 30 acertos na S7), repetir com 600 s ou com `-arcIntensity 2`, e registrar.
4. P7 é estática: o agente roda os comandos da §6 e copia a saída para o registro.
5. Lê o log com `grep -a "\[ARC\]\[PRB\]" "$L/script.log"` e preenche a §8.

O usuário não precisa fazer nada. Se ele jogar com `tools/jogar.bat` sem o preset, a sonda **não age** (`debugging.infProbe` vazio).

## 3. Arquivos

| Arquivo | Ação |
|---|---|
| `Infantry/ARC_InfProbe.c` | **Novo** (pasta nova `Infantry/`). Classe estática `ARC_InfProbe`, código de depuração. Só age com `debugging.enabled` **e** `debugging.infProbe` não vazio. Apagado na E7, exceto o que alguma etapa aproveitar (registrar o quê). |
| `Core/ARC_Hooks.c` | **`modded class SCR_CharacterDamageManagerComponent`** (item 7 da §4.1, `D-90`), já com a forma final: `HijackDamageHandling` e `OnLifeStateChanged`, `super` primeiro. Nesta etapa, os dois só repassam à sonda (veja INF-01-T0a). A E4 troca o destino para o `WND`. |
| `Config/ARC_Config.c` | `ARC_CfgDebug`: campo novo `string infProbe = "";` (lista separada por vírgula: `S7,S8,S9,S10,P8` ou `S11`). Sem validação além de `Trim`. |
| `Core/ARC_Core.c` | No `StaticTick`, depois do tick dos módulos e só com `debugging.enabled`: `ARC_InfProbe.Tick(dt)`. No `HandleControllableDestroyed` (`Core/ARC_Core.c:586`), antes do `return` de estado: `ARC_InfProbe.OnDestroyed(data)` (P8). No fim da escaramuça e no `Destroy`: `ARC_InfProbe.Reset()`. |
| `Core/ARC_Resources.c` | Só se a S9 ou a S11 precisarem: GUIDs achados com `tools/rdb_lookup.py` (caixa de arsenal de infantaria, waypoint de fumaça, granada de fumaça por facção). **Nunca digitar GUID de memória.** |
| `tools/testes/F3-E0/` | **Novo.** `LEIA.txt`, `config.patch.json` com `{"debugging": {"enabled": true, "autoStart": true, "infProbe": "S7,S8,S9,S10,P8"}, "logging": {"level": "INFO"}}` e `settings.patch.json` com `{"lastSetup": {"centerMode": "PLAYER", "radius": 800.0, "intensity": 1}}`. |
| `tools/testes/F3-S11/` | **Novo.** Igual, com `"infProbe": "S11"`. |
| `tools/fumaca.sh` | Na seção "== resumo", acrescentar `grep -a "\[ARC\]\[PRB\]" "$L/script.log" | cut -c1-200 | tail -60` |

Nenhuma ação de entrada nova. Nenhuma IA criada pela sonda: ela usa os soldados dos esquadrões que o diretor já criou (`D-34`). Os únicos objetos que a sonda cria são uma caixa de arsenal (S9) e um `SCR_AIGroup` vazio de teste (S11, divisão de grupo), ambos apagados ao fim da prova.

## 4. API usada

**Já no apêndice A ou já compilando no mod:** `QueryEntitiesBySphere` (§1), `TraceMove`/`TraceParam` (§1), `GetCurrentCamera` (§1), `AIGroup.GetLeaderEntity`, `RemoveAgent`, `SCR_AIGroup.AddAIEntityToGroup`, `SetDeleteWhenEmpty`, `SCR_EntityWaypoint.SetEntity` (§4), `ChimeraCharacter.IsInVehicle`, `GetLifeState`/`ECharacterLifeState`, `SCR_DamageManagerComponent.GetDamageManager`, `SetHealthScaled`, `GetInstigator` (§5), `CharacterControllerComponent.GetWeaponManagerComponent`, `BaseWeaponManagerComponent.GetCurrentWeapon`, `SCR_CharacterDamageManagerComponent.CanBeHealed` (§15), `SCR_ArsenalInventoryStorageManagerComponent` (`Support/ARC_FireSupportModule.c:261`), `InventoryStorageManagerComponent.GetItems` (`Legacy/ARC_VehicleModule.c:359`), `BaseMagazineComponent.GetMagazineWell`/`GetAmmoCount`/`GetMaxAmmoCount` (`Legacy/ARC_VehicleModule.c:370-381`, `:239-240`), `SCR_AIUtilityComponent` e `GetCurrentAction().ClassName()` (`Support/ARC_FireSupportModule.c:480`, `:550-551`), `SCR_AIGroupUtilityComponent` pelo grupo (`Command/ARC_SquadCommandModule.c:155-159`), `GetHealthScaled` de veículo (`Flight/ARC_FlightModule.c:722`), `ARC_WaypointUtil.Assign` (`Director/ARC_WaypointUtil.c:10`), `ARC_AimPoint.ComputeInto` (`Player/ARC_AimPoint.c:34`), `ARC_Resources.WP_HEAL`, `WP_MOVE` (`Core/ARC_Resources.c:10, 20`).

**[doc online, versão a confirmar]** (pareceres A §A3, §B1–§B3, §C1–§C3, §D4, §E2–§E6). Antes de escrever, `python tools/vanilla.py find <Nome>`:

| Classe | Membro | Prova |
|---|---|---|
| `DamageManagerComponent` | `bool HijackDamageHandling(notnull BaseDamageContext damageContext)`; `GetHealthScaled()`; `SetAimingDamage(float)`, `GetAimingDamage()` | S7 |
| `BaseDamageContext` | campos `damageType`, `damageValue`, `hitEntity`, `struckHitZone`, `ref Instigator instigator`, `colliderID`, `hitPosition` | S7 |
| `SCR_CharacterDamageManagerComponent` | `void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)`; `ForceUnconsciousness(float resilienceHealth = 0)`; `GetPermitUnconsciousness()`; `UpdateConsciousness()`; `GetHeadHitZone()`; `GetResilienceHitZone()`; `GetDefaultHitZone()`; `SetBleedingScale(float, bool)`, `GetBleedingScale()`; `SetRegenScale(float, bool)`, `GetRegenScale()`; `RemoveAllBleedings()`; `IsBleeding()`; `FullHeal(bool)` | S7 |
| `SCR_DamageManagerComponent` | `HealHitZones(float healthToDistribute, bool sequential = false, float maxHealThresholdScaled = 1, array<HitZone> alternativeHitZones = null)`; `Kill(notnull Instigator instigator)` | S7 |
| `HitZone` | `ComputeEffectiveDamage(BaseDamageContext, bool)`; `GetHealth()`; `GetMaxHealth()`; `SetHealthScaled(float)`; `GetDamageMultiplier(EDamageType)` | S7 |
| `Instigator` | `static Instigator CreateInstigator(IEntity)`; `GetInstigatorEntity()` (já usado em `Support/ARC_FireSupportModule.c:974`) | S7, P8 |
| `SCR_GameModeHealthSettings` | `IsUnconsciousnessPermitted()`; `GetIfKillIndefiniteUnconscious()` | S7 |
| `SCR_InstigatorContextData` | getter do `Instigator` (nome a achar com `python tools/vanilla.py class SCR_InstigatorContextData`); `GetVictimEntity()` e `GetKillerEntity()` já compilam (`Core/ARC_Core.c:559, 594`) | P8 |
| `SCR_InventoryStorageManagerComponent` / `InventoryStorageManagerComponent` | `FindStorageForItem(IEntity, EStoragePurpose)`; `CanMoveItemToStorage(IEntity, BaseInventoryStorageComponent)`; `TryMoveItemToStorage(IEntity item, BaseInventoryStorageComponent to, int slotID = -1, InventoryOperationCallback cb = null)`; `InsertItem(IEntity pItem, BaseInventoryStorageComponent pStorageTo = null, BaseInventoryStorageComponent pStorageFrom = null, SCR_InvCallBack cb = null)`; `ResupplyMagazines(int maxMagazineCount = 4, EMuzzleType muzzleType = -1, InventoryStorageManagerComponent mustBeInStorage = null)`; `IsResupplyMagazinesAvailable(...)`; `TrySpawnPrefabToStorage(ResourceName, ...)`; `FindItemsWithComponents(...)` | S9 |
| `BaseWeaponManagerComponent` / `BaseWeaponComponent` / `BaseMuzzleComponent` | `GetWeapons(out notnull array<BaseWeaponComponent>)`; `GetMuzzlesList(out notnull array<BaseMuzzleComponent>)`; `GetMagazineWell()`; `GetMuzzleType()` (`EMuzzleType.MT_UGLMuzzle`, `MT_RPGMuzzle`); `GetDefaultMagazineOrProjectileName()`; `GetWeaponType()` (`EWeaponType.WT_SMOKEGRENADE`, `WT_FRAGGRENADE`) | S9, S11 |
| `SCR_AIGroupUtilityComponent` | campo público `m_Perception` (`SCR_AIGroupPerception`); `m_FireteamMgr`; `GetCurrentAction()` | S10, S11 |
| `SCR_AIGroupPerception` | `void AddOrUpdateGunshot(notnull IEntity shooter, vector worldPos, Faction faction, float timestamp, bool endangering)`; lista de alvos (o juiz A cita `m_aTargets`) | S10 |
| `SCR_AIAttackClusterActivity` | equipes `ftAttack` e `ftCover`; `GetSpecificFireteams(...)` | S11 |
| `SCR_AIUtilityComponent` | campo `m_ThreatSystem` (`SCR_AIThreatSystem.GetSuppressionMeasure()`); campo `m_CommsHandler` | S11 |
| `SCR_AICombatComponent` | `HasWeaponOfType(EWeaponType)`; `SetFireRateCoef(float, bool)` | S11 |
| `SCR_AIActivitySmokeCoverFeature` | `Execute(notnull SCR_AIGroupUtilityComponent groupUtility, vector targetPosition, SCR_AIActivitySmokeCoverFeatureProperties smokeCoverProperties, notnull array<AIAgent> avoidAgents, notnull array<AIAgent> excludeAgents, int maxPositionCount = 1, SCR_AIActivityBase contextActivity = null)` | S11 |
| `SCR_DeploySmokeCoverWaypoint` | `SetMaxGrenadeCount(float)`; prefab por `python tools/rdb_lookup.py --regex "AIWaypoint_.*Smoke.*\.et$"` | S11 |
| `SCR_DamageManagerComponent` (veículo) | `IsOnFire()` | S11 |
| `AIWorld` | `GetLimitOfActiveAIs()` | S11 |

Se o compilador recusar um nome, ajustar pela assinatura do índice, registrar a divergência e seguir. Se a classe não existir, a prova correspondente reprova com o motivo `API_MISSING` e vale o plano B.

## 5. Tarefas

## CORE-T13 — Sonda `ARC_InfProbe` (estrutura comum)

```
class ARC_InfProbe
{
    static bool IsOn(string probe);                          // debugging.enabled && infProbe contém "probe"
    static void Tick(float dt);                              // chamado pelo ARC_Core.StaticTick
    static bool OnHijack(SCR_CharacterDamageManagerComponent dm, BaseDamageContext ctx);   // S7; true = descartar
    static void OnLifeState(SCR_CharacterDamageManagerComponent dm, ECharacterLifeState prev, ECharacterLifeState cur);
    static void OnDestroyed(SCR_InstigatorContextData data); // P8
    static void Reset();                                      // remove CallLater, limpa listas
}
```

- Começa 20 s depois do `Skirmish start` (para o diretor encher), roda as provas pedidas **em sequência** e escreve no fim de cada uma `[ARC][PRB] <Sn> PASS|FAIL <detalhe>`.
- Escolhe soldados só entre os membros dos esquadrões do diretor (`director.GetSquads()`), preferindo os que estão a mais de 150 m do jogador e fora da vista (`ARC_Visibility.IsHidden`, dentro do orçamento).
- Todo estado temporário fica em `ref array`/`ref map` estáticos, limpos no `Reset`. Todo `CallLater` é removido no `Reset`.
- Linha de abertura: `[ARC][PRB] InfProbe on: S7,S8,S9,S10,P8`.

## INF-01-T0a — S7: dano e caído

Com `S7` ligado, o `modded` repassa: `HijackDamageHandling` → `ARC_InfProbe.OnHijack` (retorna `false` se a sonda não quiser mexer); `OnLifeStateChanged` → `ARC_InfProbe.OnLifeState`.

| Item | O que a sonda faz | Linha |
|---|---|---|
| (a) chamadas | Conta chamadas dos dois métodos por 60 s | `S7a hijack=<n> lifeState=<n>` |
| (b) previsão | Escolhe 8 soldados "guardados". Em cada acerto num guardado (`ctx.hitEntity` é ele): `pred = ctx.struckHitZone.ComputeEffectiveDamage(ctx, false)`, `hp = GetDefaultHitZone().GetHealth()`, vida antes. Se a zona atingida **não** é a cabeça e `pred × passRatio ≥ hp − floorAbs` (com `passRatio = 1` na primeira passada), reduz `ctx.damageValue` na proporção para a vida parar em `floorHealth` (0,01). Registra a queda real no tick seguinte. Junta **30 acertos** variados (vida de 100% e de 15%) | `S7b hit zone=<nome> head=<b> pred=<f> hp=<f> before=<f> after=<f> guarded=<b> died=<b>` |
| (c) persistência | Num guardado vivo e longe: `SetHealthScaled(0.5)` na hitzone padrão; 10 s depois lê `GetHealthScaled()`. Depois `HealHitZones(max × 0.2, false, 0.6)` e lê de novo | `S7c set=0.5 after10s=<f> heal=<f> cap=0.6` |
| (d) caído | `ForceUnconsciousness(0)` em 3 IAs e **no corpo do jogador**; registra `GetPermitUnconsciousness()`, `IsUnconsciousnessPermitted()`, `GetIfKillIndefiniteUnconscious()`; segura `GetResilienceHitZone().SetHealthScaled(0)` a cada 0,25 s por 45 s; depois "reanima": resiliência 1, vida 0,3, `UpdateConsciousness()` | `S7d target=<ai|player> permit=<b> lifeState=<...> heldSec=<f> woke=<b> revived=<b> playerDied=<b>` |
| (e) `Kill` com instigador | Em 5 caídos de (d) ou guardados: guarda o `ctx.instigator` do último acerto; chama `Kill(instigador)` | (casado com a P8) `S7e kill victim=<id> expectedKiller=<prefab>` |
| (f) cabeça | Acerto na cabeça com `pred ≥ GetHeadHitZone().GetHealth()` passa intacto | `S7f head lethal died=<b>` |
| (g) oscilação | No jogador: `SetAimingDamage(0.3)`; lê `GetAimingDamage()` após 1 s e 10 s | `S7g aim=0.3 after1s=<f> after10s=<f>` |
| (h) custo | Simula o tick do `WND` sobre 60 estados (soma `GetHealthScaled` + `SetHealthScaled` em 60 personagens) e mede com `System.GetTickCount()` em 20 repetições | `S7h states=60 avgMs=<f>` |

**Aprovação:** (b) **0 mortes** de guardados fora da cabeça em 30 acertos e vida final ≤ `floor + 0,02`; (d) o jogador não morre ao cair e o caído não acorda sozinho com a resiliência segura; (e) 5 de 5 com o instigador certo (pela P8); (h) `avgMs ≤ 0,1`.

**Plano B:**

| Falhou | Plano B |
|---|---|
| (a) não compila ou não é chamado | Registrar a assinatura do índice; se `HijackDamageHandling` não existir, o plano B da `D-91` (vida própria) também fica sem ponto de entrada: **parar a INF-01** e levar ao usuário (registrar) |
| (b) alguma morte fora da cabeça | Medir `passRatio` real (queda da vida ÷ `pred`) e repetir. Se ainda morrer: **plano B da `D-91`**, vida própria do mod (`ARC_WoundState.m_fHp`); todo dano que não seja letal na cabeça é descartado (`return true`) depois de aplicado a `m_fHp`, com `damageValue × struckHitZone.GetDamageMultiplier(damageType)` dividido pelo `GetMaxHealth()` do personagem; espelho visual por `GetDefaultHitZone().SetHealthScaled(m_fHp)` |
| (c) valor não persiste | Plano B da `D-91` (vida própria) |
| (d) jogador morre ao cair | Editar o prefab do modo de jogo do mod (`ARC_GameMode_Skirmish.et`, só existe nos mundos do mod) para `SCR_GameModeHealthSettings` com inconsciência permitida e `KillIndefiniteUnconscious` falso (o agente edita, regra de 06/12). Se não houver como: caído do jogador simulado (controle travado e câmera presa, sem `INCAPACITATED`) e registrar |
| (d) acorda sozinho | Chamar `ForceUnconsciousness(0)` de novo a cada tick se o estado voltar a `ALIVE` sem reanimação |
| (e) instigador errado | Vale o plano B da P8 |
| (g) vanilla sobrescreve | Sem oscilação; registrar o desvio (INF-01 "leve oscilação" fica parcial) |

## INF-01-T0b — S8: IA e caído

Usa os caídos da S7(d) (IA) e derruba mais 3, entre eles **um líder** (`squad.m_Group.GetLeaderEntity()`).

| Item | O que a sonda faz | Linha |
|---|---|---|
| Socorro vanilla | Por 30 s, mede a distância do membro ativo mais próximo do mesmo esquadrão ao caído e a ação atual dele (`SCR_AIUtilityComponent.GetCurrentAction().ClassName()`) | `S8 vanillaRescue patient=<id> minDist=<f> action=<classe>` |
| `WP_HEAL` | Para 3 caídos: `ARC_WaypointUtil.Assign(squad, ARC_Resources.WP_HEAL, pos, 5, true)` e `SCR_EntityWaypoint.SetEntity(caído)` (padrão de `Command/ARC_SquadCommandModule.c:436-447`); mede se alguém chega a ≤ 2 m em 60 s | `S8 heal wp=<classe> reached=<b> sec=<f> nearest=<f>` |
| Líder | `GetLeaderEntity()` antes e 5 s depois de o líder cair | `S8 leader before=<id> after=<id> downedIsLeader=<b>` |
| Teto | `director.CountAlive(faction)` antes e depois (o caído continua contando) | `S8 cap aliveBefore=<n> aliveAfter=<n>` |

**Aprovação:** os quatro fatos registrados (prova informativa) e o `WP_HEAL` **ou** o `WP_MOVE` (raio 1,5 m) chegando a ≤ 2 m em 3 de 3.
**Plano B:** `WP_HEAL` recusado ou parado longe → `WP_MOVE` até o caído com raio de 1,5 m (E5, E6). Líder caído continua líder → `ARC_Squad.GetLeader()` pula o caído (já previsto na E1, CORE-T17).

## INF-02-T0 — S9: munição

| Item | O que a sonda faz | Linha |
|---|---|---|
| Itens do corpo | Num corpo morto de esquadrão: `GetItems`, separa os que têm `BaseMagazineComponent` e não estão numa arma (`GetParent()` sem `BaseWeaponComponent`) | `S9 body items=<n> mags=<n> inWeapon=<n>` |
| Encaixes do jogador | `GetWeapons` + `GetMuzzlesList` + `GetMagazineWell().Type()` de cada boca, com `GetMuzzleType()` | `S9 player muzzles=<n> wells=<lista> ugl=<b> rpg=<b>` |
| Transferência | 5 carregadores compatíveis: `FindStorageForItem(item, EStoragePurpose.PURPOSE_DEPOSIT)`, `CanMoveItemToStorage`, `TryMoveItemToStorage`; lê, **no mesmo tick**, se o item está no inventário do jogador (síncrono) e, 1 s depois, de novo | `S9 move ok=<b> sync=<b> after1s=<b> dup=<b> lost=<b>` |
| Limite | Repete até `FindStorageForItem == null` ou `CanMove == false` | `S9 full after=<n> items` |
| Plano B de transferência | Se `TryMove` falhar: `InsertItem` | `S9 insert ok=<b>` |
| Caixa | Cria uma caixa de arsenal de infantaria (prefab pelo `rdb_lookup.py --regex "AmmoBoxArsenal.*\.et$"`) a 3 m do jogador; `IsResupplyMagazinesAvailable` e `ResupplyMagazines(4)` no inventário do jogador; conta carregadores antes e depois; apaga a caixa | `S9 box avail=<b> added=<n> supplyCost=<n|?>` |
| Custo | 20 varreduras `QueryEntitiesBySphere(jogador, 2, ...)` com o filtro da E2 | `S9 scan avgMs=<f>` |

**Aprovação:** 5 de 5 recolhas corretas, sem item duplicado nem perdido; varredura `< 0,05 ms` em média.
**Plano B:** `TryMoveItemToStorage` falha → `InsertItem` (E2). Assíncrono → contar só no retorno/callback (`R-58`). `ResupplyMagazines` não serve → `TrySpawnPrefabToStorage` com `GetDefaultMagazineOrProjectileName()` de cada boca do jogador (E2).

## INF-04-T0 — S10: marcação

| Item | O que a sonda faz | Linha |
|---|---|---|
| Unidade do tempo | **Antes de escrever:** `python tools/vanilla.py grep "AddOrUpdateGunshot"` e ler o chamador vanilla (segundos ou ms, e qual relógio) | (registro) |
| Conhecimento | 3 vezes: escolhe um esquadrão aliado e um inimigo a 150–400 m dele; registra o tamanho da lista de alvos da percepção do grupo e a ação atual; chama `gu.m_Perception.AddOrUpdateGunshot(inimigo, posição, facçãoInimiga, agora, false)`; relê aos 1, 3 e 5 s | `S10 share group=<id> targetsBefore=<n> after5s=<n> actionBefore=<c> after=<c> reacted=<b>` |
| Escolha | Para inimigos a 100, 300 e 600 m da câmera: 10 raios da câmera ao alvo com erro angular sorteado de até 1°; conta acertos diretos (o traçado acerta o personagem) e acertos com a tolerância de 1,5° (membro de esquadrão inimigo mais próximo do raio, confirmado por um traçado) | `S10 pick dist=<m> direct=<n>/10 tolerant=<n>/10` |
| Custo | 15 traçados de linha de visão num tick | `S10 los15 ms=<n>` |

**Aprovação:** o grupo reage (alvo novo na lista **e** mudança de ação) em 3 de 3; escolha com tolerância ≥ 9 de 10 a 300 m.
**Plano B (`R-52`):** sem reação → a marcação passa o conhecimento só por ordem: `ARC_DirectorModule.RequestFocus(squad, pos, mark.focusSec)` com `WP_SEARCH_DESTROY` (E3, INF-04-T4). A ordem com prazo entra **sempre** (`D-95`); o plano B só tira a chamada de percepção.

## INF-05-T0 — S11: comportamento (só pelo `tools/fumaca.sh`, 10 min)

Uma leitura por segundo, só dos esquadrões que já existem.

| Item | O que a sonda faz | Linha |
|---|---|---|
| Equipes | Ação atual de cada grupo (`gu.GetCurrentAction().ClassName()`); se for `SCR_AIAttackClusterActivity`, tamanhos das equipes de ataque e cobertura (`GetSpecificFireteams`) | `S11 attack2ft squad=<id> attack=<n> cover=<n>` (só na entrada) |
| Fumaça por facção | No nascimento de cada soldado: `SCR_AICombatComponent.HasWeaponOfType(EWeaponType.WT_SMOKEGRENADE)` (confirmar se o componente fica no personagem ou no agente) | `S11 smokeCarriers faction=<k> withSmoke=<n>/<total>` (a cada 2 min) |
| Fumaça (plano A) | Uma vez, num esquadrão aliado com alvo conhecido: `new SCR_AIActivitySmokeCoverFeature()` + `Execute(gu, posAlvo, props, {}, {})` | `S11 smokeExecute ok=<b> reason=<...>` |
| Fumaça (plano B) | Se o A falhar: waypoint de fumaça (GUID pelo `rdb_lookup.py`) na frente da fila com `PRIORITY_LEVEL_PLAYER` (apêndice A §13.3) | `S11 smokeWaypoint prefab=<nome> ok=<b>` |
| Supressão | Média de `m_ThreatSystem.GetSuppressionMeasure()` por esquadrão em contato | `S11 suppression squad=<id> avg=<f> max=<f>` |
| Divisão de grupo (plano B do flanqueio) | Uma vez: cria `SCR_AIGroup` de `ARC_Resources.GROUP_BASE` com `ARC_Util.SpawnAt`; move 2 membros (`RemoveAgent` + `AddAIEntityToGroup`); lê `GetLimitOfActiveAIs()` e `CountAlive` antes e depois; 30 s depois devolve os 2 e apaga o grupo (`SetDeleteWhenEmpty(true)`) | `S11 split ok=<b> aliveBefore=<n> aliveAfter=<n> limitAI=<n> rejoined=<b>` |
| Veículos | `GetHealthScaled()` e `IsOnFire()` de 5 veículos de esquadrão atingidos, até a destruição | `S11 vehicle id=<id> health=<f> fire=<b> crewInside=<n>` |
| Falas | Se `SCR_AIUtilityComponent.m_CommsHandler` existe nos agentes do mod | `S11 comms present=<n>/<total>` |
| Teto | Maior `TotalAlive()` visto contra `maxSoldiers` | `S11 cap maxAlive=<n> cap=<n>` |

**Aprovação:** ≥ 3 ataques com duas equipes **e** ≥ 3 fumaças (vanilla ou pelo `Execute`) em 10 min; nenhuma IA acima do teto.
**Plano B (`R-54`, `R-64`):** flanqueio vanilla raro ou ausente → plano B da `D-96` (grupo secundário com os mesmos soldados, E6). `Execute` não serve → waypoint de fumaça. Facção com 0 soldados com fumaça → `behavior.smokeSupplyIfNone` (`QT-38`): o mod dá uma granada ao líder (E6). Divisão com IA a mais que o teto → o plano B do flanqueio fica proibido; registrar e manter só o plano A.

## CORE-T13 (parte 2) — P7: teclas (estática, sem jogo)

Comandos (o `vanilla.py` extrai também os `Configs/`):

```bash
python tools/vanilla.py grep "keyboard:KC_H\"" --glob "*chimeraInputCommon*" --limit 40
python tools/vanilla.py grep "keyboard:KC_J\"" --glob "*chimeraInputCommon*" --limit 40
python tools/vanilla.py grep "keyboard:KC_K\"" --glob "*chimeraInputCommon*" --limit 40
python tools/vanilla.py grep "KC_COMMA\|KC_PERIOD" --glob "*chimeraInputCommon*" --limit 40
python tools/vanilla.py grep "mouse:button2\"" --glob "*chimeraInputCommon*" --limit 40
```

Para cada linha achada, descobrir a ação e os contextos onde ela está (`ActionRefs`). Interessam os contextos **a pé** e **de arma** do personagem (os nomes começam por `Character` ou `Weapon`; conferir no arquivo).

**Decisão (`D-93`):** a tecla padrão vale se não estiver em nenhum contexto vanilla a pé. Senão, a primeira livre da ordem: `ARC_InfAct` H → J → K → `,`; `ARC_Mark` botão do meio → K → `.` (se K ficar com a `ARC_InfAct`, o `ARC_Mark` pula para `.`). Registrar a escolha e o motivo. Linha no registro: `P7 act=<tecla> mark=<tecla> conflitos=<lista>`.

## CORE-T14 — P8: fonte do evento de destruição

Com `P8` ligado, o `ARC_InfProbe.OnDestroyed(data)` (chamado pelo `HandleControllableDestroyed`):

1. Acha o getter do `Instigator` no `SCR_InstigatorContextData` (`python tools/vanilla.py class SCR_InstigatorContextData`). Registra o nome usado.
2. Para cada vítima: `[ARC][PRB] P8 destroyed victim=<prefab> char=<b> instigator=<prefab|null> killer=<prefab|null>`.
3. Conta as mortes de membros de esquadrão vistas pelo `RefreshSquads` (assina `m_OnCharacterKilled`, `Director/ARC_DirectorModule.c:257`) e quantas delas chegaram também pelo `OnControllableDestroyed` em até 2 s.
4. Casa com a S7(e): o instigador recebido é o `expectedKiller`.

No fim: `[ARC][PRB] P8 PASS|FAIL seen=<n>/<n> instigatorOk=<n>/5`.

**Aprovação:** ≥ 95% das mortes vistas também pelo `OnControllableDestroyed`, e 5 de 5 com o instigador certo.
**Plano B (`D-89`):** o `modded SCR_DamageManagerComponent.OnDamageStateChanged` da §4.1 (assinatura provada no apêndice A §13.8), que chama `ARC_Runtime.NotifyEntityDestroyed(GetOwner(), GetInstigator())`. Nesse caso o `OnControllableDestroyed` não chama o `NotifyEntityDestroyed`, para não contar duas vezes. Se faltar só o getter do `Instigator`: `Instigator.CreateInstigator(data.GetKillerEntity())` [doc online].

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| Sonda ligada só com o preset | `[ARC][PRB] InfProbe on: ...` só nas sessões do `fumaca.sh` | nenhuma linha `[PRB]` nas sessões do usuário |
| S7 | `S7a`…`S7h`; `S7 PASS|FAIL` | §5, INF-01-T0a |
| S8 | `S8 ...`; `S8 PASS|FAIL` | §5, INF-01-T0b |
| S9 | `S9 ...`; `S9 PASS|FAIL` | §5, INF-02-T0 |
| S10 | `S10 ...`; `S10 PASS|FAIL` | §5, INF-04-T0 |
| S11 | `S11 ...`; `S11 PASS|FAIL attack2ft=<n> smokes=<n>` | §5, INF-05-T0 |
| P7 | (registro, estática) | tecla escolhida e motivo |
| P8 | `P8 PASS|FAIL seen= instigatorOk=` | §5, CORE-T14 |
| Sem efeito colateral | nenhuma exceção com `ARC_InfProbe` na pilha; `CountAlive` nunca acima do teto | — |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E0 (provas técnicas)
O que mudou: nada para você. O agente rodou sozinho duas sessões automáticas (fumaca.sh) para medir
  o dano, o estado caído, o inventário, a marcação e a IA vanilla.
Experimente à vontade: jogue como sempre. A sonda só liga com o preset de prova; nas suas sessões
  ela não faz nada.
Padrões em uso: nenhum (esta etapa só mede).
O que o agente leu: as linhas [ARC][PRB] das sessões automáticas. Resultado na tabela de decisão da E0.
Pergunta, se houver: <só se uma prova reprovou sem plano B>.
```

## 8. Tabela de decisão da E0

*(preencher com o resultado; cada linha reescreve a etapa indicada)*

| Prova | Resultado (PASS/FAIL e números) | Escolha | Etapas reescritas |
|---|---|---|---|
| S7(a) gancho chamado | | `HijackDamageHandling` / outro | E4 |
| S7(b) previsão do dano (`passRatio`) | | plano A (guarda) / plano B (vida própria) | E4, E5 |
| S7(c) persistência da vida | | | E4 |
| S7(d) caído na IA e no jogador | | inconsciência vanilla / prefab do modo de jogo / caído simulado | E5 |
| S7(e) `Kill` com instigador | | | E5 |
| S7(f) cabeça letal | | | E5 |
| S7(g) oscilação | | com / sem oscilação | E4 |
| S7(h) custo | | | E4 |
| S8 socorro vanilla, `WP_HEAL`, líder, teto | | `WP_HEAL` / `WP_MOVE` 1,5 m | E5, E6 |
| S9 transferência e caixa | | `TryMove` / `InsertItem`; `ResupplyMagazines` / `TrySpawnPrefabToStorage` | E2 |
| S10 conhecimento e escolha | | percepção + ordem / só ordem | E3 |
| S10 unidade do `timestamp` | | s / ms | E3 |
| S11 flanqueio vanilla | | plano A / plano B | E6 |
| S11 fumaça | | `Execute` / waypoint; facções sem fumaça | E6 |
| S11 divisão de grupo e teto | | permitida / proibida | E6 |
| S11 vida dos veículos (calibrar `abandonHealth`) | | | E6 |
| S11 falas vanilla | | (só registro, Fase 6) | — |
| P7 teclas | | `ARC_InfAct` = ?, `ARC_Mark` = ? | E1 |
| P8 fonte de destruição | | `OnControllableDestroyed` / `modded OnDamageStateChanged`; getter do `Instigator` | E1 |

## Registro de implementação

*(vazio — preencher ao concluir a etapa: tabela da §8, divergências de assinatura para o apêndice A §11, GUIDs achados)*
