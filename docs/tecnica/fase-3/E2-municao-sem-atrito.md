# E2 — Munição sem atrito

> **Objetivo:** passar perto de um corpo, de um carregador no chão ou de uma caixa de munição e receber, sem abrir o inventário e sem animação, os carregadores que servem nas armas que o jogador carrega, até o limite do inventário, com uma linha curta avisando o que entrou.
> **Requisitos:** INF-02 (critério de aceite: "andar até um corpo inimigo com munição compatível transfere carregadores ao inventário sem nenhuma tecla, até o limite"), PRG-04 (`autoAmmo` passa a ter efeito). Tarefas INF-02-T1 a INF-02-T5.
> **Decisões:** `D-88` (módulo `AMO`, tick 0,5 s), `D-94` (regras da recolha), `D-99` (gancho `WND.RefillKit`). **Riscos:** `R-57` (munição infinita na caixa), `R-58` (operação assíncrona), `R-47`.
> **Depende de:** E1 (módulo `AMO` vazio, `ammo.*` no `config.json`); E0, linha S9 da tabela de decisão.
> **Ramo:** `fase-3`.
> **Saída:** ao passar por um inimigo morto, `[ARC][AMO] Picked 3x <item> from body dist=1.6` e o aviso "+3 Carregador ...". `assists.autoAmmo = false` desliga a recolha.

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `ammo.notifyMode` | `"GROUPED"` (`"EACH"`, `"NONE"`) | `QT-32` |
| `ammo.notifyGroupSec` | 2 | `QT-32` |
| `ammo.notifyDurationSec` | 3 | `QT-32` |
| (sem chave) recolha fora da escaramuça | só na escaramuça | `QT-33` |
| `ammo.pickRockets` | `true` (rojões e granadas do lança-granadas acoplado) | `QT-40` |
| `ammo.pickHandGrenades` | `false` | `QT-40` |

## Regras que valem nesta etapa

- **Só a pé, só na escaramuça, só vivo e ativo** (`ARC_Util.IsActive`, E1), sem painel aberto, sem troca de corpo pendente, com `assists.autoAmmo` ligado.
- **Fontes:** corpos mortos (qualquer facção; a compatibilidade decide), carregadores soltos no chão e caixas de arsenal. **Nunca de caídos nem do inventário de um vivo.** Mochilas no chão, não (`ammo.fromGroundStorages = false`; a chave existe, mas `true` só escreve `[ARC][AMO] fromGroundStorages not implemented` uma vez).
- **Itens que não são munição continuam manuais** (INF-02). Exceção prevista: o kit de primeiros socorros do mod, que é um contador e não um item (`D-91`), é reabastecido na caixa pelo gancho `WND.RefillKit` (INF-02-T4).
- **§1.4:** o aviso fala do que entrou no inventário; nada aparece no corpo.
- **Teto de IA:** nada aqui cria IA.
- **Nada por quadro.** Uma consulta de esfera a cada `ammo.scanSec`, sem traçado.
- **Desligável:** `modules.amo = false` não gera erro; nenhum outro módulo chama o `AMO`.
- **Enforce:** sem ternário; `ref set<IEntity>` inicializado; `CallLater` (agrupamento do aviso) removido no `OnSkirmishEnd`/`Shutdown`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Infantry/ARC_AmmoPickupModule.c` | Lógica do módulo (casca da E1) |
| `Infantry/ARC_AmmoScavenger.c` | **Novo.** Varredura, filtro e transferência (sem estado de UI) |
| `Core/ARC_Resources.c` | Só se a S9 precisou de um GUID (nenhum, no plano A) |
| `Core/ARC_Version.c` | `CURRENT_PHASE = 3` (INF-02-T5) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## INF-02-T1 — Varredura e fontes

`ARC_AmmoPickupModule.Tick(dt)` (a cada `ammo.scanSec`):

1. Sai cedo (e conta o motivo só no `DEBUG`) se: `!assists.autoAmmo`; corpo do jogador nulo ou `!ARC_Util.IsActive(body)`; `ChimeraCharacter.IsInVehicle()` (apêndice A §5); `ARC_PanelMenu.IsPanelOpen()`; `core.GetPossession().IsPending()`.
   - Na primeira vez que sair por `autoAmmo`: `[ARC][AMO] Scan off: assist autoAmmo=false` (uma vez até a assistência voltar).
2. Monta o conjunto de encaixes do jogador (INF-02-T2). Se vazio (só faca, binóculo), sai.
3. `GetGame().GetWorld().QueryEntitiesBySphere(body.GetOrigin(), ammo.radiusM, m_Scavenger.OnFound, m_Scavenger.Filter, EQueryEntitiesFlags.ALL)` (apêndice A §1; molde de callback por método membro em `Director/ARC_Cleanup.c:145-163`).
4. `Filter(IEntity e)` aceita só:
   - personagem com `GetCharacterController().IsDead()` (apêndice A §5) — **nunca** `INCAPACITATED`;
   - entidade com `FindComponent(SCR_ArsenalInventoryStorageManagerComponent)` (já compila, `Support/ARC_FireSupportModule.c:261`), se `ammo.includeBoxes`;
   - entidade com `BaseMagazineComponent` e `GetParent() == null` (carregador solto).
5. Ignora fonte que está no `ref set<IEntity> m_Emptied` (fontes já sem nada útil). O conjunto é limpo de nulos a cada 10 s (contador no tick, sem `CallLater`) e esvaziado quando o conjunto de encaixes do jogador muda (pegou outra arma) ou o corpo do jogador muda (`m_OnPlayerBodyChanged`).
6. Processa no máximo `ammo.maxSourcesPerScan` fontes, da mais perto para a mais longe, e para ao mover `ammo.maxItemsPerScan` itens ou ao bater no limite do inventário.

**Custo:** a S9 mediu a varredura; meta `< 0,05 ms` por varredura (soma no `costMs` da `Summary`).

## INF-02-T2 — Compatibilidade

1. Gerenciador de armas: `CharacterControllerComponent.GetWeaponManagerComponent()` (apêndice A §15); `GetWeapons(out notnull array<BaseWeaponComponent>)` **[doc online, versão a confirmar]**.
2. Para cada arma, `GetMuzzlesList(out notnull array<BaseMuzzleComponent>)` **[doc online]**. Para cada boca:
   - `GetMuzzleType()` **[doc online]**: se for `EMuzzleType.MT_RPGMuzzle` ou `EMuzzleType.MT_UGLMuzzle` e `!ammo.pickRockets`, pula;
   - `GetMagazineWell()` **[doc online]** → guarda `well.Type()` num `ref set<typename> m_PlayerWells`.
3. Item compatível: tem `BaseMagazineComponent`, e o `Type()` do `GetMagazineWell()` dele está em `m_PlayerWells`. **É o mesmo teste do `SameMagazine`** (`Legacy/ARC_VehicleModule.c:369-379`, compila e roda).
4. Carregador quase vazio fica: `GetAmmoCount() < ammo.minFillFraction × GetMaxAmmoCount()` (getters de `Legacy/ARC_VehicleModule.c:239-240`).
5. Carregador inserido numa arma fica: `item.GetParent()` com `FindComponent(BaseWeaponComponent)` (molde de `Director/ARC_Cleanup.c:160`).
6. **Granadas de mão** (só com `ammo.pickHandGrenades`): item com `BaseWeaponComponent` cujo `GetWeaponType()` **[doc online]** é `EWeaponType.WT_FRAGGRENADE` ou `WT_SMOKEGRENADE`. Não precisam de encaixe. Mesmo caminho de transferência.
7. O conjunto de encaixes é recalculado só quando a lista de armas muda (comparar contagem e referências), não a cada varredura.

Itens de um corpo: `InventoryStorageManagerComponent.GetItems(out array<IEntity>)` (já compila, `Legacy/ARC_VehicleModule.c:350-365`). Se a S9 mostrou que `GetItems` não devolve os itens de dentro das mochilas e coletes do corpo, usar `FindItemsWithComponents` **[doc online]** com `{BaseMagazineComponent}` e registrar.

## INF-02-T3 — Transferência

**Plano A (se a S9 aprovou):**

```
BaseInventoryStorageComponent to = playerInv.FindStorageForItem(item, EStoragePurpose.PURPOSE_DEPOSIT);
if (!to || !playerInv.CanMoveItemToStorage(item, to))
    -> limite do inventário: m_bFull = true; para a varredura
bool ok = playerInv.TryMoveItemToStorage(item, to);
```

Todas **[doc online, versão a confirmar]**; a S9 dá as assinaturas certas. `playerInv` = `SCR_InventoryStorageManagerComponent` do corpo do jogador (`FindComponent`).

**Plano B (S9):** `playerInv.InsertItem(item)` **[doc online]**.

**Síncrono ou assíncrono (`R-58`).** Se a S9 mostrou que o item já está no inventário do jogador no mesmo tick: contar na hora. Se não: passar um callback (`InventoryOperationCallback` ou `SCR_InvCallBack`, o que a assinatura confirmada pedir) e contar só no retorno de sucesso. **A notificação conta só o que de fato entrou** (`D-94`).

**Fonte esvaziada:** se a fonte não tem mais nenhum item compatível, ela vai para `m_Emptied`. Um carregador solto que foi movido some da busca sozinho.

**Inventário cheio:** com `m_bFull`, a varredura seguinte ainda testa (o jogador pode ter gastado munição). O aviso de cheio (INF-02-T5) sai no máximo uma vez a cada 30 s (constante de apresentação `FULL_NOTIFY_SEC = 30`, parecer B §C4) e só se havia item compatível ficando para trás.

## INF-02-T4 — Caixas de munição

Fonte com `SCR_ArsenalInventoryStorageManagerComponent` (as caixas vanilla `AmmoBoxArsenal_*` geram itens, não os guardam; apêndice A §16):

1. Cooldown por caixa: `ref map<IEntity, float> m_BoxNext`; se `Now() < m_BoxNext[box]`, pula. Depois de uma recolha (com ou sem sucesso), `m_BoxNext[box] = Now() + ammo.boxCooldownSec`. Limpo de nulos junto com o `m_Emptied`.
2. **Plano A (S9):** `playerInv.IsResupplyMagazinesAvailable(...)` e `playerInv.ResupplyMagazines(4)` **[doc online]**. Contar a diferença de carregadores compatíveis antes e depois (pelo mesmo filtro da INF-02-T2) para o aviso.
3. **Plano B (S9):** para cada boca do jogador (INF-02-T2), `GetDefaultMagazineOrProjectileName()` **[doc online]** e `TrySpawnPrefabToStorage(prefab, ...)` **[doc online]**, até 2 por boca e respeitando `maxItemsPerScan`.
4. **Suprimentos:** se a S9 mostrou que o plano A gasta suprimentos da caixa, registrar e manter (é o comportamento vanilla da caixa). Se o morteiro do `ART` usa a mesma caixa (`Support/ARC_FireSupportModule.c:258-263`), a recolha do jogador não pode deixá-lo sem munição: nunca usar como fonte uma caixa que o `ART` registrou como a da equipe (getter novo no `ART`: `bool IsTeamBox(IEntity e)`).
5. **Kit (gancho `D-99`):** se o `WND` está ligado (`ARC_WoundModule.Get()` não nulo), `ARC_WoundModule.Get().RefillKit(body)` na mesma recolha. Nesta etapa o método existe na casca e só devolve `false` (a E4 implementa e escreve o aviso `wnd.kit_refilled`).
6. Log: `[ARC][AMO] Box resupply box=<prefab> added=<n> plan=A|B cooldown=30`.

## INF-02-T5 — Aviso agrupado e `autoAmmo`

**Aviso** (`ammo.notifyMode`):

- `"GROUPED"`: acumula por nome de item num `ref map<string, int>` por `ammo.notifyGroupSec`; ao fim, uma linha pelo `ARC_Notify.Show(texto, ammo.notifyDurationSec)` (`UI/ARC_Notify.c:38`). Um tipo: `amo.picked_one`; dois ou mais: `amo.picked_two` com os dois de maior quantidade (os demais entram só no log). O agrupamento usa um `CallLater` removido no `OnSkirmishEnd` e no `Shutdown`.
- `"EACH"`: uma linha por item, na hora.
- `"NONE"`: só log.

**Nome do item.** `InventoryItemComponent.GetUIInfo().GetName()` **[doc online, versão a confirmar]** traduzido por `WidgetManager.Translate` se vier como chave `#AR-...`; se a API não existir, o nome do arquivo do prefab sem caminho nem extensão (`GetPrefabData().GetPrefabName()`, já compila em `Flight/ARC_HeliSession.c:62-64`). O calibre só se a S9 tiver achado onde ler (registrar).

**`autoAmmo`.** `ARC_Version.CURRENT_PHASE` passa de 2 para 3 (`Core/ARC_Version.c`). A linha "Recolha automática de munição" do F11 deixa de ficar cinza (`UI/ARC_AssistsPage.c:23-29, 92`). **Efeito colateral aceito:** "Regeneração fora de combate" também deixa de ficar cinza, mas só tem efeito na E4. Registrar como desvio temporário no registro da E2 e apagar o desvio na E4.

**Resumo:** `[ARC][AMO] Summary t=<s> pickups=<varreduras com algo movido> items=<itens movidos> sources=<fontes distintas> full=<vezes que bateu no limite> costMs=<...>` (via `ARC_ModuleStats`, E1).

## 3. API usada

| Chamada | Fonte |
|---|---|
| `QueryEntitiesBySphere`, `EQueryEntitiesFlags` | apêndice A §1 |
| `IsDead`, `IsInVehicle`, `GetCharacterController` | apêndice A §5 |
| `GetWeaponManagerComponent` | apêndice A §15 |
| `SCR_ArsenalInventoryStorageManagerComponent` | já compila (`Support/ARC_FireSupportModule.c:261`), apêndice A §16 |
| `InventoryStorageManagerComponent.GetItems`, `BaseMagazineComponent.GetMagazineWell/GetAmmoCount/GetMaxAmmoCount` | já compilam (`Legacy/ARC_VehicleModule.c:150-155, 239-240, 350-379`) |
| `GetPrefabData().GetPrefabName()` | já compila (`Flight/ARC_HeliSession.c:64`) |
| `GetWeapons`, `GetMuzzlesList`, `GetMuzzleType`, `BaseMuzzleComponent.GetMagazineWell`, `GetDefaultMagazineOrProjectileName`, `GetWeaponType`, `EMuzzleType`, `EWeaponType` | **[doc online, versão a confirmar]** (S9) |
| `FindStorageForItem`, `EStoragePurpose.PURPOSE_DEPOSIT`, `CanMoveItemToStorage`, `TryMoveItemToStorage`, `InsertItem`, `FindItemsWithComponents` | **[doc online, versão a confirmar]** (S9) |
| `IsResupplyMagazinesAvailable`, `ResupplyMagazines`, `TrySpawnPrefabToStorage` | **[doc online, versão a confirmar]** (S9) |
| `InventoryItemComponent.GetUIInfo`, `UIInfo.GetName`, `WidgetManager.Translate` | **[doc online, versão a confirmar]**; sem prova; o plano B é o nome do prefab |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `amo.picked_one` | +%1 %2 | +%1 %2 |
| `amo.picked_two` | +%1 %2 · +%3 %4 | +%1 %2 · +%3 %4 |
| `amo.inventory_full` | Inventário cheio: munição deixada | Inventory full: ammo left behind |

## 5. Linhas de log

| Nível | Linha |
|---|---|
| INFO | `[ARC][AMO] Picked <n>x <item> from body|ground|box dist=<m>` |
| INFO | `[ARC][AMO] Inventory full: left <n> compatible items` (no máximo a cada 30 s) |
| INFO | `[ARC][AMO] Box resupply box=<prefab> added=<n> plan=A|B cooldown=<s>` |
| INFO | `[ARC][AMO] Scan off: assist autoAmmo=false` / `Scan on` |
| INFO | `[ARC][AMO] Wells changed n=<n> ugl=<b> rpg=<b>` |
| DEBUG | `[ARC][AMO] Scan sources=<n> items=<n> skipped=<motivo> ms=<f>` |
| INFO | `[ARC][AMO] Summary t=... pickups= items= sources= full= costMs=` |

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| INF-02: corpo com munição compatível transfere sem tecla | `Picked <n>x <item> from body dist=<≤ 2>` | ≥ 1 por sessão em que o usuário passou por corpos; nenhuma reclamação de item que não serve |
| Até o limite | `Inventory full` depois de várias recolhas; nenhuma exceção | aparece quando o usuário enche o inventário (pode não acontecer numa sessão curta) |
| Só o que entrou | número do aviso = número do `Picked` | conferido em 3 casos |
| Lança-granadas e rojões | `Wells changed ... ugl=true` com uma arma com lança-granadas; `Picked ... ` de granada do lança-granadas | se o usuário usar essa arma |
| Caixa sem munição infinita | `Box resupply` com intervalo ≥ 30 s na mesma caixa | — |
| Nunca de caído | nenhuma linha `Picked` com fonte caída (a fonte é testada por `IsDead`) | revisão do código + log |
| `autoAmmo` | com a assistência desligada no F11: `Scan off: assist autoAmmo=false` e nenhum `Picked` | sessão com a troca |
| Custo | `AMO Summary ... costMs ≤ 0.10` | último `Summary` |
| RNF-05 | `RNF05-sem-amo`: nenhuma exceção | `fumaca.sh` |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E2 (munição sem atrito)
O que mudou: passando a menos de 2 m de um corpo, de um carregador no chão ou de uma caixa de munição,
  você recebe os carregadores que servem nas suas armas, sem abrir o inventário.
Experimente à vontade: passe por corpos de inimigos e de aliados; troque de arma e passe de novo;
  encha o inventário; encoste numa caixa de munição; desligue "Recolha automática de munição" no F11.
Padrões em uso (diga se quiser outro):
  - aviso: uma linha juntando o que pegou em 2 s, 3 s na tela (ammo.notifyMode, notifyGroupSec, notifyDurationSec)
  - rojões e granadas do lança-granadas: pega (ammo.pickRockets)
  - granadas de mão: não pega (ammo.pickHandGrenades)
  - só na escaramuça
  Nota: "Regeneração fora de combate" aparece ativa no F11, mas só funciona numa próxima entrega.
O que o agente vai ler: cada "Picked", "Inventory full", "Box resupply" e o resumo do minuto (AMO Summary).
```

## Registro de implementação

*(vazio — preencher ao concluir: plano A ou B da transferência e da caixa; síncrono ou assíncrono; nome do item; desvio temporário do F11; quadro de evidências marcado)*
