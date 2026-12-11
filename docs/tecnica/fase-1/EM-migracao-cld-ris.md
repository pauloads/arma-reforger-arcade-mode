# EM — Migração do CLD_RIS (port fiel)

> **Objetivo:** trazer para o ArcadeSkirmish as funcionalidades do addon `CLD_RIS`, com o mesmo comportamento, e aposentar o `CLD_RIS`. A partir desta etapa, essas funcionalidades evoluem só aqui.
> **Requisitos:** §1.3 da especificação funcional ("funcionalidades já existentes"), RNF-07 (com a nova redação: não quebrar as funcionalidades herdadas), RNF-04, RNF-05.
> **Decisões:** `D-01` (revista), `D-37` a `D-43` (`02-decisoes-riscos-questoes.md`).
> **Depende de:** E0 inteira, incluindo `ARC_Runtime` (CORE-T11). **Não** depende da prova de posse.
> **Ordem:** executar **depois da E0 e antes da E1**. O nome "EM" não muda a numeração das outras etapas.
> **Pré-leitura:** `01-arquitetura.md` (§4, §5.4, §10, §11) e o código do `CLD_RIS` em `C:\Users\Paulo\Documents\My Games\ArmaReforgerWorkbench\addons\CLD_RIS\scripts\Game\CLD_RIS\`.

## Ordem de execução

| Passo | Quem | O quê |
|---|---|---|
| 1 | Agente | LEG-T1 a LEG-T7 (scripts, configuração e patch de entrada) |
| 2 | Humano | Compilar no Workbench (não há arquivo novo de Workbench nesta etapa: nenhuma tarefa H-xx) |
| 3 | Humano | Testes 1 a 12 da seção 7, primeiro com o `CLD_RIS` ainda no `.bat` só para o teste 10, depois sem ele |
| 4 | Agente | LEG-T8 (tirar o `CLD_RIS` do `.bat`) e o registro de implementação |

O pedido de teste segue o modelo de `00-processo-e-regras.md` §8.

---

## 1. Regras do port (valem para todas as tarefas)

1. **Port fiel.** O comportamento final tem que ser **igual** ao do `CLD_RIS`. Os algoritmos, a ordem das chamadas, os valores, as teclas, os tempos e os comentários são copiados **método a método**.
2. **Só estas trocas mecânicas são permitidas.** Qualquer outra diferença é desvio e precisa ser registrada no "Registro de implementação".

| No `CLD_RIS` | No ArcadeSkirmish |
|---|---|
| Prefixo `CLD_RIS` em classes, ações, contextos | `ARC_` (tabelas abaixo) |
| A classe-deus `CLD_RIS` | Módulos globais `VEH`, `SHP` e `HUD` (seção 3), mais o serviço `ARC_Wallet` |
| `Print("[CLD_RIS] ...")` | `ARC_Log.Info("<VEH/SHP/HUD>", "...")` (ou `Warn` onde o texto indica falha) |
| `ShowMsg(texto, ms)` | `ARC_Runtime.Get().GetNotify().Show(texto, ms / 1000.0)` (`D-42`) |
| Texto visível ao jogador escrito no código | `ARC_Loc.T("legacy.<chave>")`. O pt_br é **idêntico** ao texto atual; o en é tradução nova |
| `static const` de balanceamento (lista na seção 4) | Campos do `ARC_Config`, com os **mesmos valores** |
| GUIDs de veículo de `CLD_RIS_Catalog.c` | `Legacy/ARC_LegacyCatalog.c` (exceção registrada, `D-40`) |
| Constantes de recurso (`FONT`) | `ARC_Resources` (`FONT_REGULAR` já existe) |
| `m_iPoints` / `m_iKills` | `ARC_Wallet` (`D-41`) |
| `SCR_HintManagerComponent.ShowCustomHint` | Não usar (`D-12`). A dica de 600 s da loja aberta (`CLD_RIS.c:2010`) vira um texto de instruções no próprio painel da loja |

3. **Correções obrigatórias,** as únicas mudanças de comportamento aceitas:
   - O `CallLater(ResupplyPlayer, ...)` (`CLD_RIS.c:775`) é removido da fila em `Shutdown()` (`GetGame().GetCallqueue().Remove(ResupplyPlayer)`).
   - A palavra "RIS" sai dos textos: "Loja RIS" passa a ser "Loja".
4. **Não portar** o que o usuário removeu (`D-38`): tripulação de IA e ordens ao grupo. A lista completa está na seção 2.
5. **Não refatorar nem melhorar** a direção (`CLD_RIS_Drive.c`) nem a mira (`CLD_RIS_TurretAim.c`) nesta etapa. A extração de uma base comum para o voo é tarefa da Fase 2 (`D-35`).

## 2. Escopo

| # | Funcionalidade | Migra? | Origem |
|---|---|---|---|
| F1 | Dirigir pelo posto de artilheiro com o banco do motorista vazio (W/A/S/D, câmbio automático) | **Sim** → VEH | `CLD_RIS_Drive.c` inteiro |
| F2 | Mira da torre com o mouse em terceira pessoa (Shift: câmera travada; Caps Lock: câmera lenta) e retícula "+" | **Sim** → VEH | `CLD_RIS_TurretAim.c` inteiro; `CLD_RIS.c:1843-1931` (`RefreshCrosshair`, `CrosshairPos`) |
| F3 | Recarregar a torre com a reserva do veículo (R) | **Sim** → VEH | `CLD_RIS.c:1356-1487` (`GetGunnerTurret`, `TurretReload`, `CollectItems`, `SameMagazine`, `DeleteSpare`) |
| F4 | Loja com pontos: veículos **vazios**, armas, caixas de arsenal, munição do jogador, munição do veículo; recompensas por abate | **Sim** → SHP | `CLD_RIS.c:359-411`, `412-429` (`NiceName`), `481-856`, `858-919` (só o caminho sem tripulação), `1488-1647`, `1648-1730`, `1932-2016`; `CLD_RIS_Catalog.c` |
| F5 | Modo livre (tudo de graça, F8) | **Sim** → SHP (`shop.freeModeAtStart = false`) | `ToggleFreeMode` (`:920`) |
| F6 | Consertar e abastecer (F9) | **Sim** → SHP (`D-39`) | `CLD_RIS.c:1299-1355` (`QueryVehicle`, `RepairVehicle`) |
| F7 | Chamar tripulação de IA (Insert) | **Não** (`D-38`) | `CallCrew`, `FillCrew`, `SpawnCrewDelayed` (`:959-1063`) |
| — | Comprar veículo **com** artilheiros (F5) | **Não** (`D-38`) | `BuySelected(true)`, `BuyVehicle(..., withCrew = true)` |
| F8 | Ordens ao grupo: "vá para a mira" e "pare" (`,` e `.`) | **Não** (`D-38`) | `GetPlayerAIGroup`, `GetAimPoint`, `OrderGroupMove`, `OrderGoToAim`, `OrderStop` (`:935-958`, `:1064-1180`) |
| — | Recrutar soldados (já desativado no `CLD_RIS`: "soldados removidos a pedido", `:375`) | **Não** | `AddSoldiers`, `SoldierPrice`, `BuySoldier`, `MAX_SQUAD` |
| F9 | HUD: pontos (canto superior direito), indicador de navegação até o marcador do mapa (topo central), mensagens | **Sim** → HUD (as mensagens vão para o `ARC_Notify`) | `RefreshHud` (`:1825`), `PointsText` (`:1816`), `RefreshNav` (`:1242-1298`), `Cardinal`/`Bearing` (`:1182-1200`), `GetMarkerPos` (`:1201-1241`) |
| F10 | Comandos de chat `/ris /loja /comprar N /pontos /livre /consertar` | **Sim** → SHP, com a chave `legacy.chatCommands = true` (`D-38`) | `Chat`/`ChatHelp`/`ChatList`/`ChatPoints` (`:2017-2050`), `CLD_RIS_ChatCommands` (`:2051-2082`), `modded SCR_ChatPanelManager` (`CLD_RIS_Hooks.c:55-71`) |
| F11 | Recompensa por abate através do gancho de dano | **Sim** → `Core/ARC_Hooks.c` + SHP | `CLD_RIS_Hooks.c:43-53` |

> Sem tripulação e sem ordens ao grupo, o mod **não usa mais o grupo escravo do vanilla em nenhum lugar** (`D-19`).

## 3. Arquivos e classes

Todos em `ArcadeSkirmish/scripts/Game/ARC/Legacy/`, exceto onde indicado.

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `ARC_Drive.c` | `ARC_Drive` | Cópia de `CLD_RIS_Drive` (o `INVERT_STEERING` vira `cfg.drive.invertSteering`) |
| `ARC_TurretAim.c` | `ARC_TurretAim` | Cópia de `CLD_RIS_TurretAim` (as constantes da linha 13 à 22 vão para `cfg.turret.*`) |
| `ARC_VehicleModule.c` | `ARC_VehicleModule : ARC_GlobalModule` | Id `"VEH"`, `GetTickInterval() = 0` (**por quadro**). Contém o trecho de direção e mira do `Update` (`CLD_RIS.c:220-238`), a retícula e a recarga da torre (F3) |
| `ARC_ShopItem.c` | `ARC_ShopItem` | Cópia de `CLD_RIS_Item` (`CLD_RIS.c:24-78`) |
| `ARC_LegacyCatalog.c` | `ARC_LegacyCatalog` | Cópia de `CLD_RIS_Catalog` (42 veículos) |
| `ARC_ShopModule.c` | `ARC_ShopModule : ARC_GlobalModule` | Id `"SHP"`, intervalo 0 (por quadro, porque lê teclas). Loja, compras, serviços, modo livre, conserto, recompensas e comandos de chat |
| `ARC_HudModule.c` | `ARC_HudModule : ARC_GlobalModule` | Id `"HUD"`, intervalo 0. Widgets da camada 10000 (`CreateUI`/`DestroyUI`/`SetUIVisible`, `CLD_RIS.c:1731-1800`): pontos, navegação e retícula. Os outros módulos pedem ao HUD os widgets de que precisam (`GetShopText()`, `GetCrossText()`) |
| `ARC_ChatCommands.c` | `ARC_ChatCommands` | Cópia de `CLD_RIS_ChatCommands`, chamando o `ARC_ShopModule` |
| `ARC_LegacyDetect.c` | `ARC_LegacyDetect` (estático) | Detecção do `CLD_RIS` (LEG-T1) |
| `Core/ARC_Wallet.c` | `ARC_Wallet` | Serviço do runtime (LEG-T3) |
| `Core/ARC_Hooks.c` | (já existe) | Mais dois `modded`: `SCR_DamageManagerComponent` (F11) e `SCR_ChatPanelManager` (F10) |

> `GetMarkerPos` (F9) vira o utilitário `World/ARC_MapMarkers.GetPlayerMarker(out vector pos, out string label)`, que a E5 também usa para o centro `MARKER`. Crie o arquivo nesta etapa; a E5 só o reutiliza.

### 3.1 Ordem dos módulos e estado compartilhado

No `CLD_RIS`, uma única classe faz tudo no `Tick` e no `Update` (`CLD_RIS.c:189-245`), nesta ordem: cria a UI, mostra as boas-vindas, lê as teclas e a loja (`HandleKeys`), dirige e mira, atualiza o HUD, a retícula e a navegação. Depois da divisão:

1. **Ordem de criação e de tick:** `SHP`, `VEH`, `HUD` (o runtime dá o tick na ordem de criação). Assim, as teclas e os contextos da loja são lidos antes da direção e da mira, como no original (`:219` antes de `:220-238`).
2. **Cada módulo testa o jogador sozinho:** `player = SCR_PlayerController.GetLocalControlledEntity()`; sem jogador, o módulo não faz nada naquele quadro (`:189-202`).
3. **Estado que um módulo lê do outro** (sempre por `ARC_Runtime.Get().FindGlobal("<id>")`, com teste de `null`, porque qualquer módulo pode estar desligado, teste 12):

| Estado no `CLD_RIS` | Dono no ARC | Getter | Quem lê |
|---|---|---|---|
| `m_bShopOpen` | `SHP` | `bool IsShopOpen()` | `HUD` (`RefreshHud`, `:1831`) |
| `m_bDriving` | `VEH` | `bool IsDriving()` | `HUD` (`:1833`) |
| `m_bTurretLock`, `m_TurretAim.GetModeName()` | `VEH` | `bool IsTurretLocked()`, `string GetTurretModeName()` | `HUD` (`:1835-1836`) |
| `m_iPoints`, `m_iKills`, modo livre | `ARC_Wallet` / `SHP` | `GetWallet()` no runtime; `bool IsFreeMode()` no `SHP` | `HUD` (`PointsText`) |
| `m_wShop`, `m_wCross` (`:127`, `:130`) | `HUD` | `TextWidget GetShopText()`, `TextWidget GetCrossText()` | `SHP` (`RefreshShop`), `VEH` (`RefreshCrosshair`) |
| `m_bWelcomeShown` | `HUD` | (interno) | — |
| `m_iNextNavUpdate` | `HUD` | (interno) | — |

4. **Widgets:** o `HUD` é criado por último e cria a UI na primeira vez que tem jogador. Por isso `SHP` e `VEH` pedem o widget **a cada uso** (não guardam a referência no `Init`) e não fazem nada se o `HUD` não existir ou se o widget ainda for `null`. A loja continua funcionando sem o `HUD` (abre, compra e cobra), só sem o painel.
5. **Diferença aceita:** no original, sem UI nada rodava (`if (!m_wRoot) return;`, `:208-209`). No ARC, `SHP` e `VEH` rodam mesmo com o `HUD` desligado. É a única mudança de comportamento além do `CallLater`, exigida pela RNF-05.

## 4. Configuração (acrescentar ao `ARC_Config`, CORE-T4)

```c
class ARC_CfgLegacy
{
	bool chatCommands = true;            // F10 (D-38)
}

class ARC_CfgDrive
{
	bool invertSteering = false;         // CLD_RIS_Drive.c:8
}

class ARC_CfgTurret
{
	float sensitivity = 1.0;             // CLD_RIS_TurretAim.c:13
	float traverseTracked = 25;          // :16
	float traverseWheeled = 40;          // :17
	float elevationSpeed = 15;           // :18
	float maxLead = 45;                  // :19
	float lookPitchLimit = 60;           // :20
	float camSlowFactor = 0.3;           // :21
	float camMaxYaw = 170;               // :22
	bool showCrosshair = true;           // CLD_RIS.c:94
	string crossText = "+";              // :95
	int crossSize = 30;                  // :96
	int crossColor = 0xFFFFFFFF;         // :97
}

class ARC_CfgShop
{
	bool freeModeAtStart = false;        // F5: estado inicial do modo livre
	int listRows = 14;                   // CLD_RIS.c:99
	int repairCost = 150;                // :87
	int ammoCost = 50;                   // :89
	int vehicleAmmoCost = 200;           // :90
}

class ARC_CfgRewards                     // D-41: mesma escala do CLD_RIS em todo lugar
{
	int startPoints = 1000;              // CLD_RIS.c:82
	int infantry = 100;                  // :83
	int vehicle = 400;                   // :84
	int armor = 800;                     // :85
	int air = 1000;                      // :86
}
```

No `ARC_Config`: `ref ARC_CfgLegacy legacy = new ARC_CfgLegacy();` e o mesmo para `drive`, `turret`, `shop` e `rewards`. Em `ARC_CfgModules`, acrescentar `bool veh = true;`, `bool shp = true;` e `bool hud = true;` (mesma forma de `esc`, `trc`, `inf` e `prg`). Em `ARC_CfgLog`, acrescentar `string veh = "";`, `string shp = "";`, `string hud = "";` e `string leg = "";`, e as linhas correspondentes em `ARC_Log.Configure` (`SetModule("VEH", cfg.veh)` etc.). O campo `crossColor` é um `int` ARGB: `0xFFFFFFFF` aparece no JSON como `-1`, e isso é normal. Faixas de validação: custos e recompensas ≥ 0; `camSlowFactor` 0–1; demais ≥ 0.

## 5. Tarefas

### LEG-T1 — Detecção do `CLD_RIS` (`D-43`)

`ARC_LegacyDetect.IsCldRisLoaded()` retorna `true` se o `CLD_RIS` estiver carregado:

1. `array<string> addons = {}; GameProject.GetLoadedAddons(addons);`. Para cada item, normalizar (tirar `{` e `}`, deixar maiúsculo) e comparar com `"03C0A75FF053944B"` (GUID do `addon.gproj` do `CLD_RIS`).
2. Se a chamada não compilar, usar o plano B: `typename t = "CLD_RIS".ToType(); return t != null;`.
3. Na primeira chamada, registrar `Info("LEG", "Loaded addons: <lista>")`, para conferir o formato real das strings, e anotar o resultado no registro da etapa.

> `GameProject.GetLoadedAddons(notnull out array<string> addonGUIDs)` e `string.ToType()` estão documentados na `EnfusionScriptAPI` (conferido em 06/12/2026), mas ainda não passaram pelo compilador. Assim que passarem, registrar no apêndice A.

No `ARC_Runtime.Init()` (CORE-T11): se `IsCldRisLoaded()`, o runtime **cede**:
- não cria os módulos globais `VEH`, `SHP` e `HUD`, nem ativa os contextos de entrada deles;
- registra `Warn("LEG", "CLD_RIS loaded: inherited features disabled in ArcadeSkirmish")`;
- mostra uma vez `GetNotify().Show(ARC_Loc.T("legacy.cld_ris_loaded"), 10)`.

A escaramuça continua funcionando normalmente.

### LEG-T2 — Patch de entrada

No `ArcadeSkirmish/Configs/System/chimeraInputCommon.conf` (CORE-T2), acrescentar as ações abaixo. Os blocos são copiados do patch do `CLD_RIS` (`CLD_RIS\Configs\System\chimeraInputCommon.conf`), com **as mesmas teclas e filtros**. Só mudam o nome e os IDs de 16 dígitos hexadecimais. **Regra dos IDs** (não colide com a E0 nem com o `CLD_RIS`): `{A7C000000001NNkk}`, em que `NN` é a posição da ação na tabela abaixo, contando cada nome separadamente (`ARC_LegShop` = 01, `ARC_LegBuy` = 02, `ARC_LegFree` = 03, `ARC_LegRepair` = 04, `ARC_LegNext` = 05, `ARC_LegPrev` = 06, `ARC_LegCatNext` = 07, `ARC_LegCatPrev` = 08, `ARC_LegDrvFwd` = 09, `ARC_LegDrvBack` = 10, `ARC_LegDrvLeft` = 11, `ARC_LegDrvRight` = 12, `ARC_LegTurretLock` = 13, `ARC_LegTurretReload` = 14, `ARC_LegCamSlow` = 15), e `kk` numera, de 01 em diante, cada `{...}` dentro da ação na ordem em que aparece no bloco original. Exemplo: o primeiro ID de `ARC_LegShop` é `{A7C0000000010101}`.

| Ação no CLD_RIS (linha do `.conf`) | Ação no ARC | Contexto ARC |
|---|---|---|
| `CLD_RIS_Shop` (3) | `ARC_LegShop` | `ARC_LegacyContext` |
| `CLD_RIS_Buy` (15) | `ARC_LegBuy` | `ARC_LegacyContext` (como no original, `.conf:249`) |
| `CLD_RIS_Free` (27) | `ARC_LegFree` | `ARC_LegacyContext` |
| `CLD_RIS_Repair` (39) | `ARC_LegRepair` | `ARC_LegacyContext` |
| `CLD_RIS_Next` / `Prev` (51, 73) | `ARC_LegNext` / `ARC_LegPrev` | `ARC_LegShopContext` |
| `CLD_RIS_CatNext` / `CatPrev` (95, 112) | `ARC_LegCatNext` / `ARC_LegCatPrev` | `ARC_LegShopContext` |
| `CLD_RIS_DrvFwd` / `Back` / `Left` / `Right` (177–212) | `ARC_LegDrvFwd` / `ARC_LegDrvBack` / `ARC_LegDrvLeft` / `ARC_LegDrvRight` | `ARC_LegDriveContext` |
| `CLD_RIS_TurretLock` (213) | `ARC_LegTurretLock` | `ARC_LegTurretContext` |
| `CLD_RIS_TurretReload` (222) | `ARC_LegTurretReload` | `ARC_LegGunnerContext` |
| `CLD_RIS_CamSlow` (234) | `ARC_LegCamSlow` | `ARC_LegTurretContext` |

- Contextos (`.conf`, linhas 244–281): `CLD_RISContext` → `ARC_LegacyContext`, `CLD_RISShopContext` → `ARC_LegShopContext`, `CLD_RISGunnerContext` → `ARC_LegGunnerContext`, `CLD_RISDriveContext` → `ARC_LegDriveContext`, `CLD_RISTurretContext` → `ARC_LegTurretContext`. Copie a lista de ações e a prioridade de cada um. Confira onde cada ação estava originalmente: se a tabela acima divergir do `.conf`, **o `.conf` vence**.
- **Não copiar** `CLD_RIS_BuyCrew` (129), `CLD_RIS_Crew` (141), `CLD_RIS_DriverGo` (153) nem `CLD_RIS_DriverStop` (165).
- A ativação dos contextos segue o código original: `HandleKeys` (`CLD_RIS.c:263-358`) e as chamadas a `ActivateContext` dentro de `CLD_RIS_Drive` e de `CLD_RIS_TurretAim`.

### LEG-T3 — `ARC_Wallet` (`D-41`)

```c
class ARC_Wallet
{
	protected int m_iPoints;
	protected int m_iKills;

	void ResetTo(int points) { m_iPoints = points; m_iKills = 0; }
	int GetPoints() { return m_iPoints; }
	int GetKills() { return m_iKills; }
	bool CanAfford(int cost) { return m_iPoints >= cost; }
	void Spend(int cost) { m_iPoints -= cost; }
	void Earn(int points) { m_iPoints += points; m_iKills++; }
}
```

- O runtime cria a carteira e chama `ResetTo(cfg.rewards.startPoints)` no `Init()`, ou seja, a cada partida, como o `Reset` do `CLD_RIS`.
- O `ARC_ShopModule` assina `ARC_Events.m_OnSkirmishStarted` e chama `ResetTo(cfg.rewards.startPoints)`. Assim a escaramuça sempre começa do valor inicial, e um saldo de fora dela não entra nela (`D-41`, S-07).
- O modo livre (F5) continua sendo um `bool` do `ARC_ShopModule`, como no original. Com ele ligado, a carteira não é debitada.

### LEG-T4 — Módulo `VEH`

- Cópia de `CLD_RIS_Drive` e `CLD_RIS_TurretAim` (seção 1).
- `Tick(dt)` repete o trecho de `CLD_RIS.c:220-238` (o `HandleKeys` da linha 219 fica no `SHP`, que roda antes, seção 3.1): `m_Drive.Update(player, im)`, as mensagens de início de direção e de mira (por `ARC_Notify`, com as durações originais de 6 s e 4 s) e `m_TurretAim.Update(player, im)`. Depois chama `RefreshCrosshair(player)` (o widget vem do HUD, seção 3.1). Expõe `IsDriving()`, `IsTurretLocked()` e `GetTurretModeName()`.
- Recarga da torre (F3): ativação do `ARC_LegGunnerContext` e leitura de `ARC_LegTurretReload`, como em `CLD_RIS.c:271-277`.
- `player` = `SCR_PlayerController.GetLocalControlledEntity()`, como no original (`CLD_RIS.c:189-202`).
- **Troca de corpo (S-02):** o `VEH` assina `ARC_Events.m_OnPlayerBodyChanged` e, ao receber o evento, chama `m_Drive.Release()` e encerra a mira (o mesmo que o `TurretAim` faz ao sair do posto, `Stop`). Assim o veículo não fica acelerado sem dono.
- `Shutdown()`: `m_Drive.Release()` e remoção das assinaturas.

### LEG-T5 — Módulo `SHP`

- Cópia, na ordem do arquivo, dos métodos listados para F4, F5, F6 e F10 na seção 2, sem o caminho de tripulação. Em `BuySelected` e em `BuyVehicle`, o parâmetro `withCrew` deixa de existir e o código passa a seguir sempre o ramo `false`.
- `HandleKeys` (`CLD_RIS.c:263-358`) sem os blocos de `Crew`, `DriverGo`, `DriverStop` e `BuyCrew`.
- Recompensa (F11): `HandleDestroyed` (`:1657-1730`) é chamado pelo evento `ARC_Events.m_OnEntityDestroyed`, que o gancho de dano dispara. **Esta é a única fonte de recompensa:** não pagar também pelo `HandleControllableDestroyed` do componente do game mode. A lista de veículos comprados (`m_aBought`), que não dão pontos quando destruídos, é mantida.
- Painel da loja (`RefreshShop`, `:1932-2016`): o texto que ia para a dica de 600 s (`:2010`) passa a ser escrito no fim do próprio painel da loja, abaixo da lista.
- Comandos de chat: só com `cfg.legacy.chatCommands`.
- Expõe `IsShopOpen()` e `IsFreeMode()` (seção 3.1).

### LEG-T6 — Módulo `HUD`

- `CreateUI` e `DestroyUI` com os widgets de pontos, loja, navegação e retícula, nas mesmas posições e na camada 10000. O widget de mensagens `m_wMsg` não existe mais: as mensagens vão para o `ARC_Notify`.
- `RefreshHud` e `RefreshNav` (de 200 em 200 ms, como em `CLD_RIS.c:240-244`), mais a visibilidade da raiz quando não há jogador (`SetUIVisible`). `RefreshHud` lê os estados de `SHP` e `VEH` pelos getters da seção 3.1; se um deles estiver desligado, a parte correspondente do texto é omitida.
- Expõe `GetShopText()` e `GetCrossText()`.
- A mensagem de boas-vindas (`:212-216`) vira `GetNotify().Show(ARC_Loc.T("legacy.welcome"), 8)`, com o texto "Loja ativa! Aperte F6 para abrir a loja.".

### LEG-T7 — Ganchos (`Core/ARC_Hooks.c`)

```c
modded class SCR_DamageManagerComponent
{
	protected override void OnDamageStateChanged(EDamageState newState, EDamageState previousDamageState, bool isJIP)
	{
		super.OnDamageStateChanged(newState, previousDamageState, isJIP);
		if (newState == EDamageState.DESTROYED && previousDamageState != EDamageState.DESTROYED && !isJIP)
			ARC_Runtime.NotifyEntityDestroyed(GetOwner(), GetInstigator());
	}
}

modded class SCR_ChatPanelManager
{
	protected ref ARC_ChatCommands m_ARCCommands;

	override protected void InitDefaultChatCommands()
	{
		super.InitDefaultChatCommands();
		m_ARCCommands = new ARC_ChatCommands();
		GetCommandInvoker("ris").Insert(m_ARCCommands.OnHelp);
		GetCommandInvoker("loja").Insert(m_ARCCommands.OnShop);
		GetCommandInvoker("comprar").Insert(m_ARCCommands.OnBuy);
		GetCommandInvoker("pontos").Insert(m_ARCCommands.OnPoints);
		GetCommandInvoker("livre").Insert(m_ARCCommands.OnFree);
		GetCommandInvoker("consertar").Insert(m_ARCCommands.OnRepair);
	}
}
```

- Os dois são cópias do padrão provado em `CLD_RIS_Hooks.c:43-71`.
- `ARC_Runtime.NotifyEntityDestroyed` é estático. Se o runtime existir, ele dispara `GetEvents().m_OnEntityDestroyed.Invoke(victim, instigator)`; senão, não faz nada.
- Cada método de `ARC_ChatCommands` primeiro testa `cfg.legacy.chatCommands` e se o `SHP` existe. Se não, responde `ARC_Loc.T("legacy.chat_disabled")`.
- Com o `CLD_RIS` carregado, os dois mods registram os mesmos comandos. Nesse caso, o `ARC_ChatCommands` não faz nada, porque o `SHP` não existe (LEG-T1).

### LEG-T8 — `tools/jogar.bat`

Depois que os testes 1 a 9 passarem sem o `CLD_RIS`, retirar `03C0A75FF053944B` da variável `LIST` do `jogar.bat` (CORE-T1). A partir daí, o `CLD_RIS` não é mais carregado. A detecção do LEG-T1 continua como proteção.

## 6. Chaves de localização

Todas as frases de `ShowMsg`, `ChatHelp`, `ChatList`, do painel da loja e do HUD viram chaves `legacy.*`. O agente cria uma chave por frase: o pt_br é igual ao texto original (sem acentos, como está no código), e o en é uma tradução nova. Exemplos obrigatórios:

| Chave | pt_br | en |
|---|---|---|
| `legacy.welcome` | `Loja ativa! Aperte F6 para abrir a loja.` | `Shop active! Press F6 to open the shop.` |
| `legacy.drive_start` | `Banco do motorista vazio: dirija daqui com W/A/S/D (S freia e da re).` | `Driver seat empty: drive from here with W/A/S/D (S brakes and reverses).` |
| `legacy.turret_lock` | `Segurando SHIFT: a torre segue a camera.` | `Holding SHIFT: the turret follows the camera.` |
| `legacy.cld_ris_loaded` | `CLD_RIS carregado: loja, direcao e mira do ArcadeSkirmish desligadas. Remova o CLD_RIS.` | `CLD_RIS loaded: ArcadeSkirmish shop, driving and turret aim disabled. Remove CLD_RIS.` |
| `legacy.chat_disabled` | `Comandos de chat desligados no config.json.` | `Chat commands disabled in config.json.` |

## 7. Testes da etapa ("testes de ouro")

Estes testes viram a **suíte de regressão permanente** das funcionalidades herdadas (RNF-07). Rodar todos sem o `CLD_RIS` carregado, exceto o teste 10. Rodar em dois contextos: (a) o mundo `ARC_Eden`, sem iniciar escaramuça; (b) um cenário vanilla, por exemplo um cenário de Everon do menu do jogo, para confirmar que tudo funciona em qualquer cenário (`D-37`). Comparar sempre com a lembrança de uso do `CLD_RIS` (o humano é o juiz da paridade).

| # | Teste | Esperado |
|---|---|---|
| 1 | Boas-vindas e HUD | Ao entrar: a notificação de boas-vindas e os pontos (1.000) no canto superior direito |
| 2 | Loja | F6 abre; PgUp/PgDn e Home/End navegam; F7 compra um veículo vazio, que aparece à frente; os pontos descem; a lista mostra as instruções no fim do painel; nenhuma dica do vanilla aparece |
| 3 | Serviços | Comprar munição do jogador, munição do veículo e uma caixa de arsenal: funcionam como antes |
| 4 | Recompensas | Matar um inimigo (+100) e destruir um veículo inimigo (+400); destruir um veículo comprado não dá pontos |
| 5 | Modo livre e conserto | F8 liga o modo livre (as compras não cobram); F9 conserta e abastece o veículo atual ou o mais próximo |
| 6 | Direção (F1) | No posto de artilheiro, com o motorista vazio: W/A/S/D dirigem, as marchas trocam sozinhas, a mensagem aparece uma vez |
| 7 | Mira e recarga (F2, F3) | Em terceira pessoa, no posto de artilheiro: Shift trava a câmera e o mouse move a torre; Caps Lock move a câmera devagar; a retícula "+" mostra o cano; R recarrega com a reserva do veículo |
| 8 | Navegação | Com um marcador no mapa: o topo central mostra o rumo e a distância, atualizados enquanto o jogador anda |
| 9 | Chat | `/ris`, `/loja`, `/comprar 1`, `/pontos`, `/livre`, `/consertar` respondem; com `legacy.chatCommands = false`, respondem com a mensagem de desligado |
| 10 | Com o CLD_RIS carregado | Com o `CLD_RIS` incluído no `.bat`: o aviso `legacy.cld_ris_loaded` aparece uma vez; F6 abre só uma loja (a do `CLD_RIS`); a direção não briga; o log tem a linha `Loaded addons` |
| 11 | Removidos | Insert, `,`, `.` e F5 não fazem nada no ArcadeSkirmish |
| 12 | Desligar módulos (RNF-05) | Com `modules.veh = false` (e depois `shp`, depois `hud`): o resto funciona e não há erro de script |

Os testes de troca de corpo no posto de artilheiro (S-02) ficam na E9, protocolo P5, porque dependem da E6.

## 8. Registro de implementação

*(preencher: formato real das strings de `GetLoadedAddons`, se o plano B do `ToType` foi usado, as chaves `legacy.*` criadas e qualquer desvio do port fiel, com o motivo)*

## Decisão do usuário sobre o escopo (06/12/2026, D-44)

Migram só: F1 (direção), F2 (mira e retícula), F3 (recarga da torre) e F4 **apenas com veículos e sem pontos**: toda compra é de graça, sem carteira, sem recompensas e sem modo livre. F5, F6, F9, F10 e F11 ficam de fora. O módulo `HUD` fica reduzido à raiz na camada 10000, ao painel da loja e à retícula.

### Registro de implementação (06/12/2026, agente)

**Feito (escopo D-44), compilando sem erros:**
- `Legacy/ARC_Drive.c` e `ARC_TurretAim.c`: port mecânico por script. As constantes de ajuste viraram campos lidos do `ARC_Config` no construtor.
- `ARC_VehicleModule.c`: direção, mira, retícula e recarga com R.
- `ARC_ShopModule.c`: só veículos, sem pontos.
- `ARC_HudModule.c`: raiz na camada 10000, painel da loja, retícula e boas-vindas.
- `ARC_ShopItem.c`, `ARC_LegacyCatalog.c` (42 veículos) e `ARC_LegacyDetect.c`.
- Config: `drive`, `turret` e `shop`; `modules.veh/shp/hud`; `logging.veh/shp/hud/leg`.
- 13 ações e 5 contextos no patch de entrada, com IDs pela regra do LEG-T2.
- 17 chaves `legacy.*`.

**Desvios:**
1. `ARC_TurretAim.Stop` passou a ser público, para a troca de corpo (S-02).
2. As mensagens de recarga perderam a frase "Compre 'Remuniciar veiculo' na loja", porque a loja não vende munição (D-44).
3. O painel da loja não mostra saldo, preço nem as linhas de F5, Insert, F8 e F9 (D-44); as instruções ficam no fim.
4. A recarga com R foi para o `VEH`, porque o original a fazia dentro do `HandleKeys`.
5. A carteira (`ARC_Wallet`) não é criada (D-44).
6. `GetLoadedAddons` compila; o plano B com `ToType` não foi necessário.
7. Os textos `legacy.*` em pt_br ganharam acentos, e a ajuda da loja não cita mais Num7/Num1 (o usuário não tem teclado numérico).
8. `tools/jogar.bat` passa `-arcDebug`, que liga `debugging.enabled` sem gravar no `config.json`. O `ARC_Runtime` registra uma linha `Config: ...` com o debug e os módulos carregados.

**Ferramentas de depuração:**
- `tools/log.sh` resume o último log: as linhas `[ARC]` e só as exceções com quadro do ARC na pilha, sem contar o `ARC_Hooks.OnUpdate`, que aparece em toda pilha.
- O roteiro de testes jogando está em `roteiro-gameplay.md`.

**Aceite (06/12/2026, teste de gameplay do usuário, log `logs_2026-12-06_22-24-*`):**
- Todo o `roteiro-gameplay.md` passou: "Tudo funcionou. Está legal. Controle da viatura blindada funciona, dispara, recarrega."
- F10 abre, Esc fecha e o personagem para com o menu aberto.
- No log: a loja montou 31 de 42 veículos com os mods desta instalação; compras do BTR-70 e do BMP-1; recarga de +50 duas vezes; nenhuma exceção do ARC.
- Observação, sem bloquear: uma vez, no BMP-1, apareceu "Arma sem carregador". A arma atual estava sem carregador encaixado, o mesmo comportamento do original (`CLD_RIS.c` `TurretReload`).
- Testes de ouro cobertos: 1 e 2 (sem pontos), 6, 7 e 11. Fora do escopo pela D-44: 3, 4, 5, 8 e 9. Não rodados: 10 (com o CLD_RIS) e 12 (desligar módulos).

**A EM está aceita no escopo D-44.** Próxima etapa: E1.

### Desvio pós-EM (09/12/2026): direção sem motorista nos blindados RHS_Tank

- **Relato do usuário:** no Kurganets-25 (RHS Status Quo), a direção pelo posto de artilheiro não funcionava. O log mostrava o modo ativado ("Banco do motorista vazio…").
- **Causa:** a classe `RHS_Tank` do RHS simula a esteira sobre um `VehicleWheeledSimulation` com `SCR_CarControllerComponent`. O esterçamento é feito pelo próprio RHS (`RHS_Tank.EOnSimulate`), que aplica torque de guinada e reduz o atrito lateral das rodas. Só que ele exige alguém no banco do motorista (`m_bSkidSteerRequirePilot = 1`), então o `SetSteering` do `ARC_Drive` não fazia o casco girar.
- **Correção (`ARC_Drive.ApplySkidSteer`):** só quando o veículo herda de `"RHS_Tank".ToType()`, que é nulo sem o RHS. Reproduz a lógica do RHS: taxa de guinada alvo entre `skidNeutralTurnRate` (parado) e `skidMovingTurnRate` (a partir de `skidFullSpeedKmh`), aplicada pela velocidade angular para não depender da inércia de cada prefab, e atrito lateral escalado até `skidLateralFriction`. O atrito volta ao normal no `Release`. Os campos novos ficam em `drive.*` no `ARC_Config`. O log ganhou `Drive start: vehicle=… controller=… skidSteer=…`.
- **Veículos vanilla:** o caminho não muda. Mesmo assim, como é mudança numa função herdada, os testes de ouro da direção (RNF-07) devem ser repetidos num veículo vanilla com esteira e num com rodas.
- **APIs novas, aceitas pelo compilador:** `Physics.SetAngularVelocity`, `VehicleWheeledSimulation.WheelTyreGetLateralFriction`/`WheelTyreSetLateralFrictionState`/`WheelCount`, `VehicleBaseSimulation.GetSpeedKmh`/`HasAnyGroundContact`, e `IEntity.IsInherited(typename)` com o tipo obtido por `ToType()`.

### Desvio pós-EM (09/12/2026): recarga da torre pelo R só quando o jogo não consegue

- **Pedido do usuário:** o R do mod conflitava com a recarga dos veículos do jogo. Desligado num primeiro momento, o Kurganets-25 do RHS ficou sem como recarregar o canhão de 57 mm. O usuário escolheu a opção "R só quando o jogo não consegue".
- **Causa no RHS:** a torre `Turret_Epoch57mm.et` tem o `SCR_TurretInventoryStorageManagerComponent` e o compartimento de munição desligados (`Enabled 0`), e as ações de reabastecimento dela apontam para caixas de 30 mm do 2A42. As 3 caixas de 57 mm ficam no porta-malas do casco (`Kurganets25_Base.et`), onde a recarga do jogo não procura.
- **Mudança:** o campo `turret.reloadMode` substitui o `reloadKey`, que existiu por algumas horas.
  - `"FALLBACK"` (padrão): ao apertar R, o módulo espera 0,4 s. Se a torre começou a recarga do jogo (`GetReloadingState() != NONE`) ou tem reserva compatível no próprio compartimento, não faz nada. Senão, faz a recarga do mod, sem a mensagem "Carregador já está cheio".
  - `"ALWAYS"`: o comportamento do port.
  - `"OFF"`: desliga.
- **Recarga do mod:** com o carregador vazio ou o cano sem cartucho na câmara, troca o carregador pela recarga nativa da torre, `TurretControllerComponent.DoReloadWeaponWith` (com a caixa compatível mais cheia). No teste de 21:57 só a contagem tinha sido completada (`+80 tiros (80/80)`), e o usuário relatou que o canhão continuava sem funcionar. Hipótese: faltava o cartucho na câmara. Com o carregador parcial e a câmara cheia, continua completando a contagem como no port.
- **Diagnóstico:** a linha `Turret reload: ammo=… chambered=… spares=… quiet=…` e o resultado `DoReloadWeaponWith ok=…`.
- **Correção do mesmo dia (teste das 22:35):** a recarga do mod nunca rodou, porque a torre do Kurganets ficou presa em `AFTER_RELOADING` (estado 3) depois da tentativa de recarga do jogo, e o `FALLBACK` tratava qualquer estado diferente de `NONE` como recarga do jogo em andamento. Agora só `BEFORE_RELOADING` e `RELOADING` fazem o mod esperar. A linha de diagnóstico ganhou `state=` e `overridden=` (`GetIsOverridden`). Suspeita a confirmar: o `SetAimingAngles` da mira com Shift (usada às 22:33) impede a torre de voltar da posição de recarga, o que também explicaria o canhão "fixo" relatado pelo usuário.
- **Torre "travada" (teste das 22:55):** a suspeita do `SetAimingAngles` não se confirmou: `GetIsOverridden()` ficou em `0` o tempo todo, antes e depois do Shift. Já antes do Shift a torre não girava com a câmera (`aYaw=0` com o olhar entre −120° e +26°). Essa torre do RHS só mira pela ótica em terceira pessoa (`GetCanAimOnlyInADS`, `pitchFree=1` no diagnóstico), que é justamente o caso de uso do Shift. Os travamentos relatados antes coincidem com a torre presa em `AFTER_RELOADING` depois de uma recarga do jogo sem munição. O diagnóstico `turret idle …` (só em DEBUG, `ARC_TurretAim.IdleTrace`) fica no código até isso se confirmar.
- **Torre "travada", causa encontrada pelo usuário (09/12/2026, 23:00):** era a estabilização da torre (função do veículo do RHS, não do mod), ligada para a torre parar de tremer nos disparos. Ela mantém o canhão apontado para o mesmo ponto do mundo enquanto o casco gira. O log bate: entre 22:59:30 e 23:00:00 o `aYaw` relativo ao casco variou de −80° a +94° com `dx=0`. Desligada a estabilização, a torre destravou. Não há defeito do mod. A suspeita do `AFTER_RELOADING` como causa geral fica descartada; o estado preso das 22:35 continua real e já é tratado pelo `FALLBACK`.
- **Câmara vazia (teste das 23:01):** com o carregador zerado, a contagem foi completada (`ammo=80/80`), mas `chambered=0`, e o canhão não atira. A `DoReloadWeaponWith` deu `ok=false`: ela só aceita caixa que esteja no inventário da própria torre (é o que `SCR_AISwitchMagazine` confere antes), e no Kurganets esse inventário está desligado. Nenhuma API do jogo alimenta a câmara. Correções:
  - `turret.autoFeed` (padrão `true`, só com `reloadMode = "FALLBACK"`): na torre sem munição própria, completa o carregador assim que ele zera, enquanto ainda há cartucho na câmara (checagem a cada 0,1 s; sem reserva, a cada 1 s). Assim a câmara não esvazia.
  - Com a câmara já vazia, a troca tenta a `DoReloadWeaponWith` só se a caixa estiver no inventário da torre. Senão, tenta `TrySwapItemStorages` (caixa da arma ↔ caixa do casco) no inventário do veículo. O log registra `swap via … ok=…`.
  - O carregador zerado com cartucho na câmara agora só é completado (antes tentava a troca).
