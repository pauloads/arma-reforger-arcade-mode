# E6 — Loja de requisição (kits, veículos, esquadrão)

> **Objetivo:** na escaramuça, o F6 deixa de ser a lista fixa de 42 veículos grátis e vira a loja de requisição, com o mesmo painel e as mesmas teclas. Ela tem três categorias:
> - **Kits**: trocam a arma e os carregadores do corpo atual, na hora;
> - **Veículos**: os da facção do jogador, por classe;
> - **Esquadrão de reforço**: segue o jogador.
>
> Cada item tem preço em PR. A compra é recusada, com o motivo, fora de setor aliado, com inimigo perto ou sem pontos. Fora da escaramuça, a loja herdada continua igual.
> **Requisitos:**
> - REQ-02 (critérios: "comprar um kit troca a arma na hora"; "um veículo comprado aparece a até 50 m"; "a compra é recusada com inimigo a menos de 100 m e o motivo aparece");
> - TRC-06 (critério: "o kit muda arma e munição sem trocar a roupa").
>
> Tarefas REQ-02-T1 a REQ-02-T8, TRC-06-T1 a TRC-06-T3.
> **Decisões:** `D-107`, `D-112`, `D-116`, `D-105`; `D-41` (escala dos preços), `D-34`. **Riscos:** `R-70` (arsenal ou classes), `R-71` (troca de arma), `R-73` (veículos acumulam), `R-76` (loja herdada).
> **Depende de:**
> - E5 (carteira com ganhos, `ARC_VehicleClass`, fornecedor só de cabeçalho);
> - E3 (dono dos setores, cerco);
> - E1 (`PURCHASE`, `ARC_ShopProvider` completo);
> - E0, linhas S14(a, b, c, e) e S15 da tabela de decisão.
>
> **Ramo:** `fase-4`.
> **Saída:**
> ```
> [ARC][REQ] Catalog kits=6 vehicles=9 squad=1 hidden=0
> [ARC][REQ] Purchase item=kit.MG paid=200 total=1400
> [ARC][REQ] Kit applied role=MG removed=4 added=5 ms=180
> [ARC][REQ] Purchase refused item=veh.armor.0 reason=enemy_near dist=72
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `req.price.kitRifleman`, `kitMedic`, `kitMG`, `kitSapper`, `kitAT`, `kitSniper` | 150, 150, 200, 200, 300, 300 | `QT-46` |
| `req.price.light`, `transport`, `armor` | 300, 400, 1200 | `QT-46` |
| `req.price.transportHeli`, `armedHeli` | 1500, 3000 | `QT-46` |
| `req.price.squad` | 600 | `QT-46` |
| `req.legacyExtras` | `false` (os 42 veículos fixos ficam fora da escaramuça; `true` os põe numa categoria "Extras", com o preço de cada classe) | `QT-46` |

## Regras que valem nesta etapa

- **Uma loja, um desenho (RNF-07, `D-107`).** O `SHP` desenha e lê teclas; o `REQ` decide.
  - Nenhuma tela nova.
  - Fora da escaramuça, ou com `REQ` desligado, o `SHP` é o de sempre.
  - **Testes de ouro 2, 11 e 12 da EM, nos contextos (a) e (b), no fim desta etapa.**
- **Débito só depois do sucesso.** Se o veículo não nasce ou o kit não se aplica, nada é cobrado.
- **Teto (`D-34`, `D-112`):**
  - o esquadrão comprado passa por `AllowedSquadSize(f, n, PURCHASE)`;
  - kits não criam personagem: nenhum doador, nenhum corpo temporário (`D-116`);
  - veículos não têm tripulação.
- **Categoria "Apoios": fora até a 4.1** (`D-107`). Não aparece, nem cinza.
- **Kits só a pé**, com o corpo `ARC_Util.IsActive`. O kit fica no corpo e não segue a troca de corpo.
- **§1.4.** A loja mostra o saldo; ela não é aviso de abate.
- **Desligável:**
  - `modules.req = false`: a loja herdada de graça, também na escaramuça (tabela RNF-05 da E1);
  - sem `ESC`: a categoria "Esquadrão" some, e "inimigo perto" vale "sem inimigo";
  - sem `FRT`: "setor aliado" lê os donos iniciais.
- **Enforce:** sem ternário; `ref` nas listas de itens; nenhum `CallLater` sem remoção.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Economy/ARC_ReqShopProvider.c` | Fornecedor completo (`ProvidesItems = true`), catálogo, motivos (REQ-02-T1, T3, T7) |
| `Economy/ARC_ReqCatalog.c` | **Novo.** Monta a lista por facção no início da partida (REQ-02-T1, T2) |
| `Economy/ARC_ReqSpawner.c` | **Novo.** Posição e criação dos veículos (REQ-02-T4) |
| `Economy/ARC_BoughtVehicles.c` | **Novo.** Limite e limpeza dos abandonados (REQ-02-T5) |
| `Economy/ARC_KitCatalog.c` | **Novo.** Kits por função, pela fonte da S14 (TRC-06-T1) |
| `Economy/ARC_KitApplier.c` | **Novo** (sem estado). Troca de equipamento pelo método da S15 (TRC-06-T2) |
| `Economy/ARC_RequisitionModule.c` | Liga tudo; compra do esquadrão (REQ-02-T6) |
| `Director/ARC_DirectorModule.c`, `Director/ARC_Squad.c`, `Director/ARC_OrderPlanner.c` | `m_bPlayerFollower`; planejador pula; `CreateBoughtSquad` (REQ-02-T6) |
| `Legacy/ARC_ShopModule.c` | `GetLegacyItems()` público, para os "Extras" (REQ-02-T8) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## REQ-02-T1 — Catálogo e identificadores

`ARC_ReqCatalog.Build(string faction)` roda no `OnSkirmishStart` do `REQ`, uma vez. Ela preenche `ref array<ref ARC_ShopItem> m_aItems`, em ordem de categoria:

| Categoria (`m_sCategory`, chave de texto) | Itens | `m_sId` | `m_iKind` |
|---|---|---|---|
| `req.cat_kits` | um por função com kit (TRC-06-T1), na ordem fuzileiro, médico, metralhador, sapador, antitanque, atirador | `kit.RIFLEMAN` … `kit.SNIPER` | `KIND_KIT` |
| `req.cat_vehicles` | um por prefab classificado (`ARC_VehicleClass` ≠ `UNKNOWN`), na ordem leve, transporte, blindado, helicóptero de transporte, helicóptero armado; dentro da classe, pelo nome | `veh.<classe>.<n>` | `KIND_VEHICLE` |
| `req.cat_squad` | um item, só com `ESC` | `squad` | `KIND_SQUAD` |
| `req.cat_extras` | os 42 da lista fixa, só com `legacyExtras = true` | `legacy.<n>` | o original |

- **Preço.** O `m_iPrice` vem de `req.price.*`, pela classe ou pela função.
- **Nome.** O `m_sName` dos veículos é o nome do catálogo do jogo (o mesmo que a lista fixa mostra); o dos kits, a chave `req.kit_<função>`.
- **Prefabs.** Vêm do `ARC_ContentCatalog` da facção do jogador (`Content/ARC_ContentCatalog.c:174-224`), com a classificação nova. Nenhum GUID no código: o `ARC_Resources.c` não muda.
- **Gancho de variantes de kit (sabatina 9, PRG-01).** Para cada função, o `Build` pergunta `ARC_ProfileStore.IsUnlocked("kit.<ROLE>.variant")`, que é falso até a `fase-6/E3` (PRG-01-T6, que acrescenta o kit variante). O `ARC_ProfileStore` nasce na `fase-6/E1`; até lá, o gancho é um ponto só do `Build` que devolve falso.

Log: `[ARC][REQ] Catalog kits=<n> vehicles=<n> squad=<0|1> extras=<n> hidden=<n> faction=<f>`. Para cada item escondido, `[ARC][REQ] Kit hidden role=<r> reason=<r>` ou `Vehicle hidden class=<c> reason=no_prefab`.

## REQ-02-T2 — Classes de veículo na loja

A classificação é a da E5 (`ARC_VehicleClass.OfPrefab`). Só a facção do jogador. A loja mostra todos os prefabs de cada classe, para o jogador escolher o modelo; o preço é o da classe. Se uma classe ficar vazia, ela simplesmente não aparece.

## REQ-02-T3 — Restrições e motivos

`string ARC_ReqShopProvider.Reason(ARC_ShopItem item)` devolve a chave do motivo, ou `""`. É chamado em `FillItems`, para mostrar o motivo na linha, e de novo em `TryBuy`, porque o estado pode ter mudado. A ordem dos testes:

| Motivo (chave) | Teste |
|---|---|
| `req.refused_state` | corpo nulo, não `IsActive`, ou posse pendente |
| `req.refused_decided` | `core.IsDecided()` |
| `req.refused_sector` | o setor do corpo não é da facção do jogador. Disputado não conta; cercado conta (`D-109`). Sem `FRT`: dono inicial |
| `req.refused_enemy` | inimigo `IsActive` a menos de `buyEnemyMinM` (100 m), pela lista do diretor e pela guarnição do ART inimigo, sem traçado (o mesmo ajudante da E2) |
| `req.refused_points` | `wallet.Get() < item.m_iPrice` |
| `req.refused_vehicle_limit` | veículo, com `ARC_BoughtVehicles.CountAlive() >= maxBoughtVehicles` |
| `req.refused_on_foot` | kit, com o corpo em veículo |
| `req.refused_squad_active` | esquadrão, com um comprado ainda vivo (`maxBoughtSquads`) |
| `req.refused_no_budget` | esquadrão, com `AllowedSquadSize(f, squadSizeMin, PURCHASE) == 0` |
| `req.refused_no_place` | sem posição (só em `TryBuy`, depois da busca) |

**`ItemLabel(item)`**, o texto da linha no painel:
- disponível: `"<nome>  <preço> PR"`;
- indisponível: `"<nome>  <preço> PR  — <motivo curto>"`, com `m_sReason` preenchido.

A seleção continua livre, como hoje. Comprar um item indisponível mostra o motivo pelo `Msg` do `SHP` e escreve `Purchase refused item=<id> reason=<motivo>`, com `dist=` no caso de inimigo.

O motivo do setor e o do inimigo valem para tudo, kits inclusive (`D-107`).

## REQ-02-T4 — Onde o veículo aparece

`Economy/ARC_ReqSpawner.c`:

- **Terrestre.** Primeiro, o ponto que o `SHP` já usa hoje, 9, 13 ou 18 m à frente do jogador pelo tamanho (`Legacy/ARC_ShopModule.c`, `BuyVehicle`). Ele passa por `SCR_WorldTools.FindEmptyTerrainPosition(q, p, 25, 4.0, 3.0)`, o mesmo do `ARC_PositionFinder.CheckPoint` (`World/ARC_PositionFinder.c:271-285`), e precisa estar a no máximo `groundSpawnMaxM` (50 m) do jogador. Se falhar, tenta 8 direções em volta do jogador, a 15 m e a 30 m. Sem ponto: `req.refused_no_place`.
  - Orientação: a do jogador.
  - A criação usa o mesmo caminho de criação do `SHP` (`BuyVehicle`), extraído para um método estático `ARC_ShopModule.SpawnVehicleAt(ResourceName, vector pos, vector yawPitchRoll)` que as duas lojas chamam. **Os testes de ouro passam a cobrir esse método.**
- **Aeronave** (`D-107`):
  1. **Heliponto aliado.** Busca de esfera com `HelipadComponent` a até `helipadSearchM` (1.500 m) do jogador, em setor da facção do jogador, uma vez por compra (S14(e)). Escolhe o mais perto e confere o espaço com `FindEmptyTerrainPosition` (raio 25, folga do rotor).
  2. **Fundo aliado.** Sem heliponto: `ARC_PositionFinder.FindRearSpawn(faction, airSpawnMinFrontM, -1, pos)` (`:129`), com o filtro de cerco da E3, e espaço livre com folga de 15 m.
  3. **Sem ponto:** recusa `no_place`.

  Depois de criar, avisa `req.air_ready` ("Helicóptero pronto: %1 m, %2"), com a distância e a direção em 8 pontos (`ARC_Util.CompassText`, ajudante novo se não houver).
- **Log:** `[ARC][REQ] Vehicle spawned item=<id> where=FRONT|HELIPAD|REAR dist=<m>`.

## REQ-02-T5 — Limite e veículos abandonados

`Economy/ARC_BoughtVehicles.c`:

```
class ARC_BoughtVehicles
{
    protected ref array<IEntity> m_aVehicles = {};
    protected ref map<IEntity, float> m_mAbandonedSince = new map<IEntity, float>();
    void Add(IEntity v);
    bool Contains(IEntity v);          // a E5 não paga por um destes
    int CountAlive();                   // limpa nulos e destruídos
    void Tick(float dt);                // a cada 5 s (contador no tick do REQ)
    void Clear();                       // fim da partida: só esquece; o Cleanup do diretor apaga como hoje
}
```

**Abandonado** = sem ninguém dentro e com o jogador a mais de `abandonedCleanupM` (500 m), contínuos por `abandonedCleanupSec` (120 s). Fora da vista do jogador (`ARC_Visibility.IsHidden`), ele é apagado com `ARC_Util.DeleteEntity`. Na vista, espera.

Log: `[ARC][REQ] Bought vehicle cleaned item=<prefab> after=<s>s`. Destruído: só sai da lista.

## REQ-02-T6 — Esquadrão comprado

**Diretor.** `ARC_Squad` ganha `bool m_bPlayerFollower`. Mudanças:
- `ARC_OrderPlanner` pula esquadrões com `m_bPlayerFollower`, como os `m_bHold` da E2b: um teste no topo do laço;
- `ARC_DirectorModule.CreateBoughtSquad(string faction, int size)`:
  - `size = AllowedSquadSize(faction, squadSizeMax, ARC_EBudgetMode.PURCHASE)`; se der 0, falha;
  - posição por `FindRingSpawn(faction, playerPos, 80, 200, false, pos)` (`World/ARC_PositionFinder.c:95`), fora da vista;
  - `CreateSquad(fc, pos, size, false)` (`:436`);
  - marca `m_bPlayerFollower = true`;
  - log `[ARC][ESC] Bought squad id=<id> size=<n> dist=<m>`.

**Seguir.** O `REQ` guarda o `ARC_Squad` comprado (não dono). A cada `followRefreshSec` (10 s), se o jogador está a mais de 30 m do líder, cria ou move o waypoint de movimento do grupo para perto do jogador, pelo mesmo ajudante que o INF usa no "seguir" (`ARC_SquadCommandModule.IssueDefaultFollow`, ou o `ARC_WaypointUtil` que ele chama). Os detalhes vêm de lá; não escreva outro caminho.

**Troca de corpo.** O jogador pode assumir um membro do esquadrão comprado pela tela de troca, como qualquer aliado. Nesse caso o esquadrão vira o esquadrão do jogador, pelo `ApplyLeadership` (E2), e perde o `m_bPlayerFollower`. Log `[ARC][REQ] Bought squad taken over id=<id>`.

**Fim do esquadrão.** Sem membros vivos, a vaga volta: `maxBoughtSquads` conta só os vivos.

## REQ-02-T7 — Fluxo da compra

`string ARC_ReqShopProvider.TryBuy(ARC_ShopItem item)`:

1. `string r = Reason(item)`. Se não for vazio, devolve `r` (o `SHP` mostra a mensagem). Log `Purchase refused`.
2. Executa pelo tipo:

   | Tipo | Ação |
   |---|---|
   | `KIND_KIT` | `ARC_KitApplier.Apply(body, kit)` |
   | `KIND_VEHICLE` | `ARC_ReqSpawner.SpawnVehicle(item)` |
   | `KIND_SQUAD` | `director.CreateBoughtSquad(...)` |

   Falha devolve o motivo (`no_place`, `no_budget`, `kit_failed`), sem débito.
3. Só no sucesso: `wallet.TrySpend(item.m_iPrice)`. Se falhar, porque o saldo mudou no mesmo quadro, o que não deve acontecer: `ARC_Log.Warn("REQ", "Spend failed after success item=<id>")`, sem desfazer.
4. Log `[ARC][REQ] Purchase item=<id> paid=<p> total=<t>`, contadores e `RequestRefresh`. O aviso de compra é o `Msg` do `SHP` com `req.bought` ("Comprado: %1"), pelo caminho de hoje.

## REQ-02-T8 — Lista fixa, testes de ouro e preset

- **`legacyExtras = true`.** Cada item da lista fixa entra em `req.cat_extras` com o preço da classe do prefab (`ARC_VehicleClass.OfPrefab`) ou, `UNKNOWN`, com `req.price.light`. Os itens de munição e reparo da lista fixa (`KIND_AMMO`, `KIND_VEHAMMO`) ficam fora.
- **Testes de ouro 2, 11 e 12** nos contextos (a) fora da escaramuça e (b) com o `REQ` desligado na escaramuça: a loja herdada é idêntica. No registro, uma linha por teste e contexto.
- **Preset `F4-carteira`** (nasceu na E5): comprar um item de cada categoria numa sessão de 10 min.

## TRC-06-T1 — Kits por função

`Economy/ARC_KitCatalog.c`:

```
class ARC_Kit
{
    string m_sRole;                                   // RIFLEMAN, MEDIC, MG, SAPPER, AT, SNIPER
    ResourceName m_sPrimary;                          // arma principal (obrigatória)
    ResourceName m_sSecondary;                        // pistola ou lança-rojão (AT), opcional
    ref array<ResourceName> m_aMagazines = {};        // um prefab por arma; a quantidade vem de m_aMagCount
    ref array<int> m_aMagCount = {};
    ref array<ResourceName> m_aRoleItems = {};        // médico: curativos; sapador: carga; AT: rojões extras
}
class ARC_KitCatalog
{
    void Build(string faction, string source);        // source = "ARSENAL" | "PREFAB" (decisão da S14)
    ARC_Kit Get(string role);
}
```

**Fonte `ARSENAL`** (plano A, S14(b)). Itens do catálogo da facção por `SCR_EArsenalItemType`:

| Função | Principal | Secundária | Função |
|---|---|---|---|
| Fuzileiro | fuzil padrão | — | — |
| Médico | fuzil padrão | — | itens médicos |
| Metralhador | metralhadora | — | — |
| Sapador | fuzil padrão | — | explosivo |
| Antitanque | fuzil padrão | lança-rojão | rojões |
| Atirador | fuzil de precisão | — | — |

Os tipos exatos do enum vêm do índice e da S14(b). O carregador é o do poço da arma (`GetMagazineWell`), achado no mesmo catálogo. Quantidades fixas, em constantes da classe: fuzil 6, metralhadora 3, precisão 5, rojões 2.

**Fonte `PREFAB`** (plano B, S14(c)). Lê, pelo recurso e **sem criar entidade**, o inventário inicial do personagem da função no `ARC_ContentCatalog` (`m_aRiflemen`, `m_aMedics`, `m_aMachineGunners`, `m_aAntiTank`, e os de rótulo `ROLE_SHARPSHOOTER` e `ROLE_SAPPER`). Fica com armas e carregadores.

**Sem arma em nenhuma fonte** (plano C): o kit não entra no catálogo (`Kit hidden`).

## TRC-06-T2 — Aplicar o kit (`ARC_KitApplier`)

`static bool Apply(IEntity body, ARC_Kit kit, out string why)`, pelo método que a S15 aprovou:

1. **Guarda o que fica.** Roupa, colete, capacete, mochila e os itens que não são arma, carregador ou item de função **ficam**. O inventário de roupas não é tocado.
2. **Arma principal.** Cria a do kit no inventário (`TrySpawnPrefabToStorage`), equipa (`EquipWeapon` ou `TryReplaceItem`, S15) e apaga a anterior (`TryDeleteItem`). O que sai é apagado, não largado no chão (`D-116`).
3. **Secundária.** O mesmo, se o kit tem. Sem secundária no kit, a pistola atual fica.
4. **Carregadores.** Apaga os que não servem a nenhuma arma que fica (comparando poços) e cria os do kit até o espaço permitir. Conta os criados.
5. **Itens de função.** Cria os do kit. Se o `WND` existe e o kit é de médico, chama `ARC_WoundModule.Get().RefillKit(body)` (gancho da Fase 3, `D-99`), se o método existir.
6. **Confere.** Depois de 1 s (contador no tick do `REQ`, não `CallLater`), a arma atual é a do kit. Senão: `Kit check failed role=<r>` (WARN).

O débito já aconteceu no passo 3 da T7. A falha posterior só fica no registro; não devolve pontos, porque a arma pode ter mudado em parte.

Log `[ARC][REQ] Kit applied role=<r> removed=<n> added=<n> ms=<t>`.

**Plano B da S15** (sem troca de arma): o kit troca só carregadores e itens de função, e o item na loja mostra "(munição)". O desvio vai ao registro e à nota de entrega.

## TRC-06-T3 — Regras do kit

- **Só a pé** (`req.refused_on_foot`).
- **O kit fica no corpo** (`D-116`). Na troca de corpo, o novo corpo tem o equipamento dele. Nada guarda "o kit do jogador".
- **Sem doador e sem personagem temporário.** Um `grep -rn "SpawnEntityPrefab" Economy/` só pode achar o `ARC_ReqSpawner` (veículos).
- **Caído:** a compra é recusada pelo estado (`IsActive`).

## 3. API usada

| Chamada | Fonte |
|---|---|
| `SCR_WorldTools.FindEmptyTerrainPosition` | `World/ARC_PositionFinder.c:278-282` |
| `FindRingSpawn`, `FindRearSpawn` | `World/ARC_PositionFinder.c:95`, `:129` |
| `QueryEntitiesBySphere` + `HelipadComponent` | apêndice §1; **[doc online, versão a confirmar]** para `HelipadComponent` (S14(e)) |
| `SCR_EArsenalItemType`, `SCR_ArsenalItem.GetItemType` | **[doc online, versão a confirmar]**; S14(b) |
| `TrySpawnPrefabToStorage` | `Support/ARC_FireSupportModule.c:458` |
| `EquipWeapon`, `TryReplaceItem`, `TryDeleteItem` | **[doc online, versão a confirmar]**; S15 |
| `BaseMagazineComponent.GetMagazineWell` | `Legacy/ARC_VehicleModule.c:370` |
| `ARC_Visibility.IsHidden` | `Director/ARC_Cleanup.c` (molde) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `req.cat_kits` | Kits | Kits |
| `req.cat_vehicles` | Veículos | Vehicles |
| `req.cat_squad` | Esquadrão de reforço | Reinforcement squad |
| `req.cat_extras` | Extras | Extras |
| `req.kit_RIFLEMAN` | Kit de fuzileiro | Rifleman kit |
| `req.kit_MEDIC` | Kit de médico | Medic kit |
| `req.kit_MG` | Kit de metralhador | Machine gunner kit |
| `req.kit_SAPPER` | Kit de sapador | Sapper kit |
| `req.kit_AT` | Kit antitanque | Anti-tank kit |
| `req.kit_SNIPER` | Kit de atirador | Marksman kit |
| `req.kit_ammo_only` | (munição) | (ammo) |
| `req.squad_item` | Esquadrão de reforço (segue você) | Reinforcement squad (follows you) |
| `req.refused_state` | Não dá para comprar agora | Can't buy right now |
| `req.refused_decided` | A escaramuça terminou | The skirmish is over |
| `req.refused_sector` | Só em setor aliado | Only in a friendly sector |
| `req.refused_enemy` | Inimigo perto demais | Enemy too close |
| `req.refused_points` | Pontos insuficientes | Not enough points |
| `req.refused_vehicle_limit` | Limite de veículos comprados | Bought vehicle limit reached |
| `req.refused_on_foot` | Kits só a pé | Kits only on foot |
| `req.refused_squad_active` | Seu esquadrão comprado ainda está vivo | Your bought squad is still alive |
| `req.refused_no_budget` | Sem vaga para mais soldados | No room for more soldiers |
| `req.refused_no_place` | Sem lugar para fazer aparecer | No place to spawn it |
| `req.refused_kit_failed` | O kit não pôde ser aplicado | The kit could not be applied |
| `req.bought` | Comprado: %1 | Bought: %1 |
| `req.air_ready` | Helicóptero pronto: %1 m, %2 | Helicopter ready: %1 m, %2 |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Kit troca a arma na hora (REQ-02, TRC-06) | `Purchase item=kit.<r>` e `Kit applied ... ms=<< 1000>`; nenhum `Kit check failed` | preset `F4-carteira` |
| Sem trocar a roupa (TRC-06) | nota do usuário; `removed=` só conta armas e carregadores (DEBUG lista os prefabs) | sessão livre |
| Veículo a até 50 m (REQ-02) | `Vehicle spawned ... where=FRONT dist=<≤50>` | idem |
| Recusa com inimigo a < 100 m e motivo (REQ-02) | `Purchase refused ... reason=enemy_near dist=<<100>`; o motivo na linha do painel | sessão livre |
| Aeronave | `where=HELIPAD` ou `where=REAR dist=` | idem |
| Débito só no sucesso | nenhuma `Purchase` sem `Vehicle spawned`/`Kit applied`/`Bought squad` antes | `grep` por ordem |
| Teto | `Budget mode=PURCHASE wanted= allowed=` e `Bought squad size=` ≤ `allowed` | `logging.esc = DEBUG` |
| Limite de veículos | 4.º veículo: `reason=vehicle_limit` | `F4-carteira` |
| Limpeza | `Bought vehicle cleaned ... after=` | sessão longa |
| Loja herdada intacta (RNF-07) | testes de ouro 2, 11 e 12 em (a) e (b) | registro |
| RNF-05 | `RNF05-sem-req`: F6 com a lista fixa grátis na escaramuça; nenhuma exceção | `fumaca.sh RNF05-sem-req 120` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E6 (loja de requisição)
O que mudou: na escaramuça, o F6 é a loja de requisição: kits (trocam sua arma e munição na hora,
  a roupa fica), veículos da sua facção por classe (terrestres aparecem perto, helicópteros no heliponto
  ou atrás da linha) e um esquadrão que segue você. Preço em PR; o motivo aparece quando não dá
  (fora de setor aliado, inimigo a menos de 100 m, sem pontos). Fora da escaramuça, a loja é a de sempre.
Experimente à vontade: com o preset de 20.000 PR, compre um de cada; tente comprar perto do inimigo;
  compre um helicóptero; compre um esquadrão e ande.
Padrões em uso: preços em req.price.* (kits 150–300, leve 300, transporte 400, blindado 1.200,
  helicópteros 1.500/3.000, esquadrão 600); limite de 3 veículos (req.maxBoughtVehicles);
  lista antiga só fora da escaramuça (req.legacyExtras).
O que o agente vai ler: "Purchase item=", "Kit applied", "Vehicle spawned ... dist=",
  "Purchase refused ... reason=", "Bought squad", testes de ouro da loja.
```

## Registro de implementação

*(vazio — preencher ao concluir: fonte dos kits e kits escondidos por facção; método da troca de arma; helipontos achados em cada mapa; testes de ouro por contexto; quadro de evidências marcado)*
