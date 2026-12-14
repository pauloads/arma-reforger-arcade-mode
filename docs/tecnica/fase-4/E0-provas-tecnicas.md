# E0 — Provas técnicas automáticas

> **Objetivo:** confirmar no PC do usuário, pelo log e sem pedir nada a ele, as APIs e os comportamentos que decidem o desenho da fase:
> - a posse com o corpo antigo vivo (S12);
> - os nomes de localidade (S13);
> - a classificação de veículos, o arsenal por tipo, os helipontos e o tripulante (S14);
> - a troca de equipamento no corpo atual (S15);
> - a tecla da troca voluntária (P13).
> **Requisitos:** TRC-02-T0 (S12), FRT-01-T0 (S13), REQ-02-T0 (S14), TRC-06-T0 (S15), CORE-T20 (sonda e P13). A P14 (custo do desenho) é medida na E4 (FRT-04-T1). Alimenta todas as etapas.
> **Decisões:** `D-102` (E0 antes de qualquer funcionalidade), `D-87`, `D-109`, `D-112`, `D-115`, `D-116`. **Riscos:** `R-65`, `R-70`, `R-71`, `R-83`, `R-84`.
> **Depende de:** ramo `fase-4` criado a partir do `fase-3` e compilando. **Não depende** do código da Fase 3: a sonda usa só o que já existe no ramo.
> **Ramo:** `fase-4`.
> **Saída:**
> - a **Tabela de decisão da E0** (§8) preenchida no "Registro de implementação";
> - as linhas "decidir na E0" das etapas E1–E6 reescritas com o resultado;
> - as divergências de assinatura anotadas para o apêndice A §11.
>
> **Nenhuma funcionalidade nova para o jogador.** As provas da Fase 4.1 (S16–S18) estão em [`../fase-4-1/E0-provas-tecnicas.md`](../fase-4-1/E0-provas-tecnicas.md). Recomenda-se fazê-las na mesma sessão, na mesma classe: não dependem de nada.

---

## Padrões de gosto em uso

Nenhum. A E0 só mede. A tecla padrão da troca voluntária (`QT-47`) entra na P13 como candidata.

## 1. Por que esta etapa existe

A sabatina 7 rodou sem o índice vanilla e sem a doc local (relatório, "Método", item 4). Toda API fora do apêndice A está marcada **[doc online, versão a confirmar]**. Antes de escrever funcionalidade, a E0 responde:

| Pergunta | Prova | Etapa que depende |
|---|---|---|
| Possuir um aliado com o corpo antigo vivo deixa o antigo como IA ativa, armada, no grupo? Com qual método? | S12 | E2 |
| Dá para ler as localidades nomeadas da área, com nome legível, sem o usuário abrir o mapa? | S13 | E3 |
| O catálogo da facção separa leve, transporte, blindado e helicópteros? O arsenal tem os itens de cada kit? Há helipontos? O tripulante morto dentro do veículo é reconhecível? | S14 | E5, E6 |
| Dá para trocar arma e carregadores do corpo atual por script, sem quebrar a mão? | S15 | E6 |
| F1, F2 ou Num5 estão livres em todos os contextos, inclusive no piloto? | P13 | E1 |

## 2. Como as provas rodam (sem o usuário)

1. O agente compila e roda `bash tools/fumaca.sh F4-E0 360 - -arcIntensity 1` (Everon, intensidade média, início automático, 6 min). O script aplica o preset, abre o jogo, espera, fecha, restaura o perfil e mostra o resumo.
2. Depois roda `bash tools/fumaca.sh F4-E0 360 arland -arcIntensity 1`, para a S13 e a S14 em Arland.
3. Se uma prova não juntar amostra suficiente, repete com 600 s e registra. A S12 precisa de 2 aliados elegíveis a 150–400 m; a S14(d) precisa de um veículo inimigo com tripulação.
4. A P13 é estática: o agente roda os comandos da §5 e copia a saída para o registro.
5. Lê o log com `grep -a "\[ARC\]\[PRB\]" "$L/script.log"` e preenche a §8.

O usuário não precisa fazer nada. Com `tools/jogar.bat` sem o preset, a sonda **não age** (`debugging.battleProbe` vazio).

## 3. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_BattleProbe.c` | **Novo.** Classe estática `ARC_BattleProbe`, código de depuração. Só age com `debugging.enabled` **e** `debugging.battleProbe` não vazio. Fica até a E7 da Fase 4 e a E6 da 4.1, que a apagam (exceto o que uma etapa aproveitar; registrar o quê). |
| `Config/ARC_Config.c` | `ARC_CfgDebug`: campo novo `string battleProbe = "";`. É uma lista separada por vírgula (`S12,S13,S14,S15` ou `all`). Sem validação além de `Trim`. |
| `Core/ARC_Core.c` | No `StaticTick`, depois do tick dos módulos e só com `debugging.enabled`: `ARC_BattleProbe.Tick(dt)`. No `EndSkirmish` e no `Destroy`: `ARC_BattleProbe.Reset()`. Se a Fase 3 já estiver no código, `ARC_BattleProbe.Init()` assina `m_OnEntityDestroyed` (S14d); senão, a S14(d) reprova com `NO_EVENT` e é refeita na E5. |
| `tools/testes/F4-E0/` | **Novo.** `LEIA.txt`; `config.patch.json` com `{"debugging": {"enabled": true, "autoStart": true, "battleProbe": "all"}, "logging": {"level": "INFO"}}`; `settings.patch.json` com `{"lastSetup": {"centerMode": "PLAYER", "radius": 1500.0, "intensity": 1}}` (raio maior, para haver localidades e veículos). |
| `tools/fumaca.sh` | Nada a mudar se a Fase 3 já acrescentou o `grep "\[ARC\]\[PRB\]"` ao resumo. Senão, acrescentar `grep -a "\[ARC\]\[PRB\]" "$L/script.log" \| cut -c1-220 \| tail -60`. |

Nenhuma ação de entrada nova. **Nenhuma IA criada pela sonda** (`D-34`):
- a S12 possui aliados que o diretor já criou;
- a S15 troca o equipamento do próprio corpo do jogador.

Os únicos objetos que a sonda cria são uma arma e carregadores (S15), que ficam com o corpo do jogador.

## 4. API usada

**Já no apêndice A ou já compilando no mod:**
- `ARC_PossessionService.Possess`, `PossessBySetControlled`, `LogPreviousBody` (`Player/ARC_PossessionService.c`);
- `AIControlComponent.ActivateAI` (usado no `PossessBySetControlled`);
- `SCR_AIGroup.AddAIEntityToGroup` (`Core/ARC_Util.c:10`);
- `ARC_Visibility.IsHidden`;
- `director.GetSquads()`, `FindSquadOf`;
- `QueryEntitiesBySphere` (apêndice §1);
- `CompartmentAccessComponent.GetVehicleIn`;
- `VehicleHelicopterSimulation` (`Flight/ARC_FlightModule.c:189`);
- `SCR_Faction.GetFactionEntityCatalogOfType` e `EEntityCatalogType` (`Content/ARC_ContentCatalog.c:174-224`);
- `SCR_EntityCatalogEntry` e os rótulos `EEditableEntityLabel` (`Content/ARC_ContentRules.c:62-124`);
- `CharacterControllerComponent.GetWeaponManagerComponent` e `BaseWeaponManagerComponent.GetCurrentWeapon` (apêndice §15);
- `InventoryStorageManagerComponent.GetItems` (`Legacy/ARC_VehicleModule.c:359`);
- `TrySpawnPrefabToStorage` (`Support/ARC_FireSupportModule.c:458`);
- `ARC_Util.DeleteEntity`.

**[doc online, versão a confirmar]** (parecer A §B1, §E3, §F3, §F5–§F7, §J2; parecer B §F6, §J2). Antes de escrever, `python tools/vanilla.py find <Nome>`:

| Classe | Membro | Prova |
|---|---|---|
| `MapEntity` / `SCR_MapEntity` | `GetMapInstance()`; `GetInsideCircle(vector center, float radius, out array<MapItem> outItems)` (nome e ordem a confirmar) | S13 |
| `MapItem` | `GetDisplayName()`; `GetPos()`; `GetBaseType()` → `EMapDescriptorType` (`python tools/vanilla.py enum EMapDescriptorType`) | S13 |
| `MapDescriptorComponent` | `Item()` → `MapItem` (plano B da S13: achar as entidades com o componente por `QueryEntitiesBySphere`) | S13 |
| `WidgetManager` | `Translate(string)` | S13 |
| `SCR_ArsenalItem` (dado da entrada de catálogo) | `GetItemType()` → `SCR_EArsenalItemType` (`python tools/vanilla.py enum SCR_EArsenalItemType`); `GetItemMode()` | S14 |
| `SCR_EntityCatalogEntry` | `GetEntityDataOfType(typename)` (ou o nome que o índice mostrar); `GetPrefab()` | S14 |
| `HelipadComponent` | a classe (só achar as entidades que a têm) | S14 |
| `TurretControllerComponent` / `WeaponSlotComponent` | presença num prefab de veículo (helicóptero armado = tem arma em algum assento) | S14 |
| `Resource` / `BaseContainer` | `Resource.Load(prefab).GetResource().ToBaseContainer()`; percorrer a lista de componentes (plano B dos kits) | S14 |
| `SCR_InventoryStorageManagerComponent` | `TryReplaceItem(...)`; `EquipWeapon(...)`; `TryDeleteItem(IEntity)`; `TryRemoveItemFromStorage(...)` | S15 |
| `BaseWeaponComponent` | `GetWeaponSlot()`; `GetWeaponType()` (`EWeaponType`) | S15 |
| `BaseMagazineComponent` | `GetMagazineWell()` (já usado em `Legacy/ARC_VehicleModule.c:370`) | S15 |

Se o compilador recusar um nome, ajustar pela assinatura do índice, registrar a divergência e seguir. Se a classe não existir, a prova reprova com o motivo `API_MISSING` e vale o plano B.

## 5. Tarefas

## CORE-T20 — Sonda `ARC_BattleProbe` (estrutura comum) e P13

```
class ARC_BattleProbe
{
    static bool IsOn(string probe);          // debugging.enabled && (battleProbe == "all" || contém probe)
    static void Init();                      // assina m_OnEntityDestroyed, se existir (Fase 3)
    static void Tick(float dt);              // chamado pelo ARC_Core.StaticTick
    static void Reset();                     // remove CallLater, limpa listas, desassina
}
```

- Começa 25 s depois do `Skirmish start`, para o diretor encher. Roda as provas pedidas **em sequência**: S13, S14, S15 e S12 por último, porque a S12 troca o corpo do jogador. No fim de cada uma escreve `[ARC][PRB] <Sn> PASS|FAIL <detalhe>`.
- Escolhe soldados só entre os membros dos esquadrões do diretor da facção do jogador, fora do esquadrão do jogador. Prefere os que estão a 150–400 m e fora da vista (`ARC_Visibility.IsHidden`, dentro do orçamento).
- Todo estado temporário fica em `ref array`/`ref map` estáticos, limpos no `Reset`. Todo `CallLater` é removido no `Reset`.
- Linha de abertura: `[ARC][PRB] BattleProbe on: S12,S13,S14,S15`.

**P13 — teclas (estática, sem jogo).** Comandos:

```bash
python tools/vanilla.py grep "keyboard:KC_F1\"" --glob "*chimeraInputCommon*" --limit 40
python tools/vanilla.py grep "keyboard:KC_F2\"" --glob "*chimeraInputCommon*" --limit 40
python tools/vanilla.py grep "keyboard:KC_NUMPAD5\"" --glob "*chimeraInputCommon*" --limit 40
grep -n "KC_F1\"\|KC_F2\"\|KC_NUMPAD5\"" ArcadeSkirmish/Configs/System/chimeraInputCommon.conf
```

Para cada linha achada, descobrir a ação e os contextos onde ela está (`ActionRefs`). Interessam:
- os contextos a pé e de arma do personagem (nomes começam por `Character` ou `Weapon`);
- os de veículo e de helicóptero (`Car`, `Helicopter`, `Vehicle`);
- os do mod (`ARC_FlightContext`, `ARC_LegGunnerContext`, `ARC_LegDriveContext`, `ARC_LegTurretContext`, `ARC_InfContext`).

**Decisão (`D-115`):** vale a primeira tecla da ordem F1 → F2 → Num5 que não esteja em nenhum desses contextos. Num5 é a "alternativa 2" do F11 (`ARC_OpenAssists`): se a escolha cair nela, tirar a alternativa do F11 e registrar. Linha no registro: `P13 key=<tecla> conflitos=<lista>`.

## TRC-02-T0 — S12: posse com o corpo antigo vivo

Com o jogador vivo e no próprio esquadrão, a sonda faz duas rodadas, uma por método, cada uma num aliado diferente:
- **rodada A:** o método de `possession.method` (hoje `REQUEST_SPAWN`);
- **rodada B:** `SET_CONTROLLED`.

| Item | O que a sonda faz | Linha |
|---|---|---|
| (a) posse | Guarda o corpo atual (`old`) e o esquadrão dele. Chama `ARC_PossessionService.Possess(alvo)` com o método da rodada. Mede o tempo até o `m_OnPlayerBodyChanged` | `S12a method=<m> ms=<n> ok=<b>` |
| (b) corpo antigo, cru | 10 s depois, sem mexer: `old` existe e vivo; `AIControlComponent` ativo (mesma leitura do `LogPreviousBody`); deslocamento desde a posse; arma na mão (`GetCurrentWeapon() != null`); está no `SCR_AIGroup` do esquadrão de origem | `S12b method=<m> alive=<b> ai=<b> moved=<m> weapon=<b> grouped=<b>` |
| (c) corpo antigo, corrigido | Se (b) falhou em `ai` ou `grouped`: chama `ActivateAI()` e `AddAIEntityToGroup(old)` no grupo de origem (desenho do Juiz A, `D-115`); 10 s depois, repete as leituras | `S12c method=<m> alive=<b> ai=<b> moved=<m> weapon=<b> grouped=<b>` |
| (d) teto | `director.TotalAlive()` antes e depois; nenhum membro some do `ARC_Squad` | `S12d before=<n> after=<n>` |

**Aprovação de uma rodada:** em (b) ou (c), `alive`, `ai` e `grouped` verdadeiros, `moved ≥ 2` e `before == after`.

- **Resultado:** `S12 PASS|FAIL raw=<A|B|none> fixed=<A|B|none>`.
- **Escolha:**
  - Se a rodada A passa (crua ou corrigida), `possession.voluntaryMethod = ""`.
  - Se só a B passa, `possession.voluntaryMethod = "SET_CONTROLLED"`.
  - Se só passa corrigida, a E2 chama a correção de (c) sempre depois da posse voluntária.
- **Plano C (as duas reprovam):** a E2 para e volta ao refinamento (`R-65`). A troca por morte não muda.

## FRT-01-T0 — S13: localidades nomeadas

| Item | O que a sonda faz | Linha |
|---|---|---|
| (a) mapa fechado | `SCR_MapEntity.GetMapInstance()`; se existe, `GetInsideCircle(centro da área, raio)` | `S13a closed instance=<b> items=<n>` |
| (b) tipos | Para cada `MapItem`: `GetBaseType()` (nome do enum), `GetDisplayName()`, `WidgetManager.Translate(nome)`, `GetPos()`. Dez primeiros por linha DEBUG; contagem por tipo em INFO | `S13b type=<EMapDescriptorType> n=<n>` |
| (c) plano B | `QueryEntitiesBySphere(centro, raio)` aceitando entidades com `MapDescriptorComponent`; para cada uma, `Item()` e as mesmas leituras | `S13c descriptors=<n> named=<n>` |
| (d) por célula | Com a grade já construída, quantas células recebem um nome (localidade cujo ponto cai na célula); quantos nomes vêm como chave (`#AR-...`) depois do `Translate` | `S13d cells=<n> named=<n> keys=<n>` |

**Aprovação:** (a) ou (c) trazem nomes legíveis (não começam por `#`) de cidades ou vilas em Everon e Arland.
- **Resultado:** `S13 PASS|FAIL source=CIRCLE|DESCRIPTOR|none types=<lista aceita>`.
- **Escolha:** fonte e lista de tipos que contam como localidade (por exemplo cidade, vila, localidade nomeada; sem morros nem florestas).
- **Plano B (nenhum nome):** o setor usa só a coordenada da grade ("C4"). A FRT-01 continua cumprida (`D-109`).

## REQ-02-T0 — S14: classes de veículo, arsenal por tipo, helipontos, tripulante

Para a facção do jogador e a inimiga:

| Item | O que a sonda faz | Linha |
|---|---|---|
| (a) veículos | Percorre o catálogo `EEntityCatalogType.VEHICLE`. Para cada prefab, registra (DEBUG): rótulos (`EEditableEntityLabel`), `VehicleHelicopterSimulation` (sim/não), arma em algum assento (`TurretControllerComponent` ou `WeaponSlotComponent` no prefab), lugares, `IsTransport` atual. Propõe a classe pela regra da E5 (REQ-01-T2, `ARC_VehicleClass`) | `S14a faction=<f> light=<n> transport=<n> armor=<n> heliT=<n> heliA=<n> unknown=<n>` |
| (b) arsenal | Percorre o catálogo de itens da facção (`EEntityCatalogType.ITEM`; se não existir, o do arsenal). Conta por `SCR_EArsenalItemType` e registra (DEBUG) os prefabs de fuzil, metralhadora, lança-rojão, fuzil de precisão, itens médicos e explosivos. Para cada kit da E6, diz se há arma principal e carregador | `S14b faction=<f> RIFLE=<n> MG=<n> AT=<n> SNIPER=<n> MEDIC=<n> SAPPER=<n>` |
| (c) plano B dos kits | Para os personagens de função do `ARC_ContentCatalog` (e os de rótulo `ROLE_SHARPSHOOTER` e `ROLE_SAPPER`, que hoje caem fora das listas), lê pelo recurso, **sem criar entidade**, as armas e carregadores do prefab | `S14c faction=<f> fromPrefab=<lista de papéis com arma lida>` |
| (d) tripulante | Com o evento `m_OnEntityDestroyed` da Fase 3: em cada personagem morto, `GetVehicleIn(vítima)` no momento do evento; conta os que estavam em veículo | `S14d deaths=<n> inVehicle=<n>` (ou `NO_EVENT`) |
| (e) helipontos | `QueryEntitiesBySphere(centro, raio)` com `HelipadComponent`; para cada um, o dono do setor | `S14e helipads=<n> allied=<n>` |

**Aprovação:** (a) classifica todos os veículos (`unknown = 0`) ou deixa os desconhecidos de fora com log, e (b) ou (c) trazem arma para pelo menos fuzileiro, metralhador e antitanque.
- **Resultado:** `S14 PASS|FAIL kitsSource=ARSENAL|PREFAB|none`.
- **Escolha:** a fonte dos kits (E6) e a regra de classe (E5 e E6).
- **Plano B:** um kit sem arma em nenhuma fonte some da loja (`[ARC][REQ] Kit hidden role=<r> faction=<f> reason=no_item`); uma classe de veículo sem prefab some. Sem helipontos, a aeronave nasce sempre no fundo aliado (E6). Sem (d), o tripulante paga como infantaria, o que na escala da `D-106` dá o mesmo valor.

## TRC-06-T0 — S15: trocar o equipamento do corpo atual

No corpo do próprio jogador (escaramuça de prova, a pé, parado), com o kit "metralhador" da facção vindo da S14:

| Item | O que a sonda faz | Linha |
|---|---|---|
| (a) arma principal | Cria a arma do kit no inventário (`TrySpawnPrefabToStorage`), equipa (`EquipWeapon` ou `TryReplaceItem` no slot da principal) e apaga a anterior (`TryDeleteItem` ou `ARC_Util.DeleteEntity`) | `S15a equip=<b> oldDeleted=<b> ms=<n>` |
| (b) carregadores | Apaga os carregadores que não servem mais (poço diferente) e cria `n` do kit até o espaço permitir | `S15b removed=<n> added=<n> space=<b>` |
| (c) mão | 2 s depois: `GetCurrentWeapon()` é a arma do kit; o personagem pode atirar (`CanFire` ou o que o índice mostrar); nenhum erro de animação no log | `S15c current=<prefab> handsOk=<b>` |
| (d) secundária | O mesmo para a secundária (pistola), se o kit tiver | `S15d equip=<b>` |

**Aprovação:** (a), (b) e (c) passam em menos de 1.000 ms.
- **Resultado:** `S15 PASS|FAIL weaponSwap=<b> mags=<n> ms=<n>`.
- **Plano B:** sem `EquipWeapon` ou `TryReplaceItem`, colocar a arma no slot por `TryMoveItemToStorage` para o armazenamento de armas do personagem e pedir a troca de arma pelo controlador. Se nem assim, os kits trocam só munição e itens de função (a arma fica), e o desvio vai ao registro e ao usuário.

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| Sonda ligada só com o preset | `[ARC][PRB] BattleProbe on: ...` só nas sessões do `fumaca.sh` | nenhuma linha `[PRB]` de `BattleProbe` nas sessões do usuário |
| S12 | `S12a`…`S12d`; `S12 PASS|FAIL raw= fixed=` | §5, TRC-02-T0 |
| S13 | `S13a`…`S13d`; `S13 PASS|FAIL source=` (Everon e Arland) | §5, FRT-01-T0 |
| S14 | `S14a`…`S14e`; `S14 PASS|FAIL kitsSource=` | §5, REQ-02-T0 |
| S15 | `S15a`…`S15d`; `S15 PASS|FAIL` | §5, TRC-06-T0 |
| P13 | (registro, estática) | tecla escolhida e motivo |
| Sem efeito colateral | nenhuma exceção com `ARC_BattleProbe` na pilha; `TotalAlive` nunca acima do teto | — |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E0 (provas técnicas)
O que mudou: nada para você. O agente rodou sozinho sessões automáticas (fumaca.sh) em Everon e Arland
  para medir a troca de corpo com o corpo antigo vivo, os nomes das localidades, os veículos e o arsenal
  da sua facção e a troca de arma por script.
Experimente à vontade: jogue como sempre. A sonda só liga com o preset de prova.
Padrões em uso: nenhum (esta etapa só mede).
O que o agente leu: as linhas [ARC][PRB] das sessões automáticas. Resultado na tabela de decisão da E0.
Pergunta, se houver: <só se uma prova reprovou sem plano B>.
```

## 8. Tabela de decisão da E0

*(preencher com o resultado; cada linha reescreve a etapa indicada)*

| Prova | Resultado (PASS/FAIL e números) | Escolha | Etapas reescritas |
|---|---|---|---|
| S12 posse com corpo vivo | | `possession.voluntaryMethod` = "" / `SET_CONTROLLED`; correção de (c) sempre / nunca | E2 |
| S13 localidades | | fonte `CIRCLE` / `DESCRIPTOR` / nenhuma; tipos aceitos | E3 |
| S14(a) classes de veículo | | regra de classe | E5, E6 |
| S14(b, c) kits | | `ARSENAL` / `PREFAB`; kits que somem | E6 |
| S14(d) tripulante | | `GetVehicleIn` no evento / tripulante = infantaria | E5 |
| S14(e) helipontos | | heliponto / só fundo aliado | E6 |
| S15 troca de equipamento | | `EquipWeapon` / `TryReplaceItem` / plano B | E6 |
| P13 tecla | | `ARC_VoluntarySwap` = ? | E1 |
| P14 custo do desenho | (medido na E4) | polígonos fundidos / células | E4 |

## Registro de implementação

*(vazio — preencher ao concluir a etapa: tabela da §8, divergências de assinatura para o apêndice A §11, GUIDs achados)*
