# E1 — Catálogo de conteúdo

> **Objetivo:** descobrir, a partir do conteúdo carregado, quais facções podem lutar, quais prefabs de soldado cada uma tem (por função) e quais veículos servem de transporte para esquadrões motorizados. Nada de facção, soldado ou veículo fixado no código (RNF-06).
> **Requisitos:** RNF-06; prepara ESC-01 (listas de facção) e ESC-03 (composição de esquadrões).
> **Depende de:** E0.

## Arquivos

- `Content/ARC_ContentCatalog.c`: `ARC_ContentCatalog`, `ARC_FactionContent`, `ARC_ERole`.
- `Content/ARC_ContentRules.c`: regras de classificação (rótulos e palavras-chave).
- `ARC_Core`: novo membro `ref ARC_ContentCatalog m_Content`, criado em `Init()` **depois** do registro de módulos e **antes** de qualquer módulo precisar dele (os módulos só o usam a partir de `OnSkirmishStart`). Getter `GetContent()`.

---

## CAT-T0 — Descoberta dos enums de catálogo (obrigatória antes de CAT-T2)

A documentação local **não lista** os valores de `EEntityCatalogType` nem de `EEditableEntityLabel`. O código provado do `CLD_RIS` só garante `EEntityCatalogType.ITEM`. Esta tarefa descobre os valores em tempo de execução.

1. Criar `ARC_ContentCatalog.DumpEnums()` (chamado pela tecla de depuração Num6 quando `debug.enabled = true`):

```c
void DumpEnums()
{
	array<Faction> factions = {};
	GetGame().GetFactionManager().GetFactionsList(factions);
	foreach (Faction f : factions)
	{
		SCR_Faction sf = SCR_Faction.Cast(f);
		if (!sf)
			continue;
		ARC_Log.Info("CORE", string.Format("Faction %1 playable=%2", sf.GetFactionKey(), sf.IsPlayable()));
		for (int t = 0; t < 32; t++)
		{
			SCR_EntityCatalog cat = sf.GetFactionEntityCatalogOfType(t, false);
			if (!cat)
				continue;
			array<SCR_EntityCatalogEntry> entries = {};
			cat.GetEntityList(entries);
			ARC_Log.Info("CORE", string.Format("  catalog type %1 (%2): %3 entries", t, typename.EnumToString(EEntityCatalogType, t), entries.Count()));
			int shown = 0;
			foreach (SCR_EntityCatalogEntry e : entries)
			{
				if (shown >= 40)
					break;
				shown++;
				array<EEditableEntityLabel> labels = {};
				e.GetEditableEntityLabels(labels);
				string labelText = "";
				foreach (EEditableEntityLabel l : labels)
					labelText += typename.EnumToString(EEditableEntityLabel, l) + " ";
				ARC_Log.Info("CORE", "    " + e.GetPrefab() + " | " + labelText);
			}
		}
	}
}
```

2. O humano roda com `debug.enabled = true`, aperta Num6 e devolve o log.
3. O agente lê o log (`grep "\[ARC\]\[CORE\]" script.log`) e:
   - identifica os nomes dos tipos de catálogo de **personagem** e de **veículo** (esperado: algo como `CHARACTER` e `VEHICLE`) e os usa como `EEntityCatalogType.<NOME>` em CAT-T2;
   - identifica os rótulos de **função** de personagem (esperado: algo como `ROLE_RIFLEMAN`, `ROLE_LEADER`, `ROLE_MACHINEGUNNER`, `ROLE_ANTITANK`, `ROLE_MEDIC`, `ROLE_CREW`, `ROLE_PILOT`) e de **tipo de veículo** (esperado: algo como `VEHICLE_CAR`, `VEHICLE_TRUCK`, `VEHICLE_APC`, `VEHICLE_HELICOPTER`);
   - escreve a lista encontrada (nome → significado) na seção "Registro de implementação" desta etapa e preenche as tabelas de `ARC_ContentRules` (CAT-T1) com os nomes reais.
4. Se `typename.EnumToString` não compilar, imprimir só o número inteiro e deduzir pelo conteúdo das entradas (por exemplo, o tipo cujas entradas são `Prefabs/Characters/...` é o de personagem).

## CAT-T1 — Regras de classificação (`ARC_ContentRules.c`)

```c
enum ARC_ERole
{
	LEADER,
	RIFLEMAN,
	MACHINEGUNNER,
	ANTITANK,
	MEDIC,
	OTHER,      // combatente sem funcao especial (granadeiro, engenheiro, radio, municiador...)
	EXCLUDED    // nao usar em esquadroes de linha
}
```

Classificação de um prefab de personagem, **nesta ordem**:

1. **Por rótulo** (se a entrada tiver rótulos de função descobertos em CAT-T0): mapear rótulo → papel com a tabela preenchida em CAT-T0. Rótulos de tripulação, piloto, desarmado, civil, prisioneiro ou atirador de elite → `EXCLUDED`.
2. **Por nome do arquivo**, se nenhum rótulo de função decidiu. Pegar o nome do arquivo sem pasta e sem extensão, em minúsculas (por exemplo, `character_us_mg`), e aplicar as regras na ordem abaixo. A primeira que casar decide. "Token" significa a palavra entre sublinhados: o nome é igual ao token, termina com `_token` ou contém `_token_`.

| Ordem | Se contém o token | Papel |
|---|---|---|
| 1 | `unarmed`, `crew`, `helicrew`, `helipilot`, `pilot`, `base`, `baseloadout`, `civ`, `civilian`, `prisoner`, `diver`, `sniper`, `spotter`, `officer` | `EXCLUDED` |
| 2 | `sl`, `tl`, `pl`, `squadleader`, `teamleader`, `sergeant`, `leader` | `LEADER` |
| 3 | `mg`, `ar`, `machinegunner`, `autorifleman`, `lmg` | `MACHINEGUNNER` |
| 4 | `lat`, `at`, `antitank`, `rpg`, `hat` | `ANTITANK` |
| 5 | `medic`, `corpsman` | `MEDIC` |
| 6 | `rifleman`, `randomized`, `rifle` | `RIFLEMAN` |
| 7 | qualquer outro nome | `OTHER` |

Classificação de veículo para **transporte de esquadrão** (`IsTransport`):

1. **Por rótulo**: se a entrada tem rótulo de carro, caminhão ou blindado de transporte (nomes descobertos em CAT-T0) e **não** tem rótulo de helicóptero, avião, barco ou tanque → transporte.
2. **Por nome**, se não houver rótulos de tipo: transporte se o nome tem algum destes tokens: `transport`, `covered`, `uaz469`, `ural4320`, `m923a1`, `m151a2`, `m998`, `btr70`, `brdm2`, `lav25`, `m1025`, `s1203`. **Não** é transporte se tem algum destes: `heli`, `uh1h`, `mi8`, `boat`, `tank`, `fuel`, `repair`, `ammo`, `command`, `trailer`, `static`, `mortar`, `bicycle`.

> A lista de tokens de veículo é só o plano B. Com rótulos funcionando (o esperado), ela quase não é usada. Os assentos são conferidos na hora do surgimento (E3).

## CAT-T2 — `ARC_FactionContent` e `ARC_ContentCatalog`

```c
class ARC_FactionContent
{
	string m_sKey;
	string m_sDisplayName;
	Faction m_Faction;
	ref array<ResourceName> m_aLeaders = {};
	ref array<ResourceName> m_aRiflemen = {};
	ref array<ResourceName> m_aMachineGunners = {};
	ref array<ResourceName> m_aAntiTank = {};
	ref array<ResourceName> m_aMedics = {};
	ref array<ResourceName> m_aOthers = {};
	ref array<ResourceName> m_aTransports = {};

	//! Uma faccao pode lutar se tem pelo menos 1 fuzileiro ou 1 "outro".
	bool IsEligible() { return m_aRiflemen.Count() + m_aOthers.Count() > 0; }

	//! Escolhe um prefab da funcao pedida. Cadeia de reserva: funcao -> RIFLEMAN -> OTHER.
	ResourceName PickRole(ARC_ERole role) { ... sorteio uniforme com Math.RandomInt(0, count) ... }

	//! Composicao de um esquadrao de 'size' soldados (D-06):
	//! posicao 0 = LEADER; 1 = MACHINEGUNNER (se size >= 4); 2 = ANTITANK (se size >= 5);
	//! 3 = MEDIC (se size >= 6); restante = sorteio 70% RIFLEMAN / 30% OTHER.
	void BuildSquadComposition(int size, notnull out array<ResourceName> outPrefabs) { ... }
}

class ARC_ContentCatalog
{
	protected ref array<ref ARC_FactionContent> m_aFactions = {};

	void Build() { ... }
	array<ref ARC_FactionContent> GetEligibleFactions() { return m_aFactions; }   // so as elegiveis
	ARC_FactionContent Find(string key) { ... }
	//! Faccoes elegiveis inimigas de 'playerKey' (Faction.IsFactionEnemy).
	void GetEnemiesOf(string playerKey, notnull out array<ARC_FactionContent> outList) { ... }
	string GetDefaultPlayerFaction() { ... primeira elegivel que tenha pelo menos 1 inimiga elegivel ... }
	string GetDefaultEnemyFaction(string playerKey) { ... primeira inimiga elegivel ... }
	void DumpEnums() { ... CAT-T0 ... }
	void DumpSummary() { ... CAT-T3 ... }
}
```

`Build()`:

1. `GetGame().GetFactionManager().GetFactionsList(factions)`.
2. Para cada facção: `SCR_Faction.Cast`; descartar se nulo ou `!IsPlayable()` (`Debug`: "skipped, not playable").
3. Catálogo de personagens: `sf.GetFactionEntityCatalogOfType(EEntityCatalogType.<PERSONAGEM>, false)`. Se nulo, descartar a facção (`Info`: "skipped, no character catalog").
4. Para cada entrada: classificar (CAT-T1) e inserir no array do papel. `EXCLUDED` não entra. **Conferir que o prefab carrega**: `Resource r = Resource.Load(prefab); if (!r || !r.IsValid()) continue;` (mesmo cuidado do `CLD_RIS`, `CLD_RIS_Item`).
5. Catálogo de veículos (`EEntityCatalogType.<VEICULO>`): inserir em `m_aTransports` os que `IsTransport` aceitar e que carregam.
6. `m_sDisplayName = sf.GetFactionName()`.
7. Manter só as facções em que `IsEligible()` é verdadeiro.
8. Se sobrar menos de 2 facções elegíveis, ou nenhuma par de facções inimigas: `ARC_Log.Error` e notificação `cat.no_factions`. A página de configuração (E5) desabilita **Iniciar** nesse caso.

> Facções de mods aparecem se o mod as acrescenta ao `FactionManager_Editor` (o caso comum). Se um mod usar um gerenciador de facções próprio, é preciso uma variante do mundo com aquele gerenciador. Isso é documentação para o usuário, não código.

## CAT-T3 — Resumo para depuração

`DumpSummary()`: uma linha por facção elegível, no formato `[ARC][CORE] Faction US: L=3 R=4 MG=2 AT=2 MED=1 O=6 TR=7 enemies=USSR,FIA`. Chamado automaticamente no fim de `Build()` em nível `Info`. A tecla Num6 passa a chamar também `DumpEnums()`.

## Chaves de localização (E1)

| Chave | pt_br | en |
|---|---|---|
| `cat.no_factions` | `Nenhum par de facções inimigas jogáveis foi encontrado.` | `No pair of hostile playable factions found.` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Vanilla (só o mod): carregar Everon | Log com resumo de US, USSR e FIA (as facções jogáveis do `FactionManager_Editor`), todas com `R>0`, cada uma com pelo menos 1 inimiga; nenhuma entrada `EXCLUDED` (crew, piloto, desarmado) nas listas |
| 2 | Com os mods do Workshop (`jogar.bat`) | Facções de mods (por exemplo, RHS) aparecem no resumo se estendem o gerenciador do editor; as que não carregam são descartadas sem erro |
| 3 | Num6 com `debug.enabled` | Despejo de enums e entradas (CAT-T0); o agente registra os nomes reais dos tipos e rótulos |
| 4 | `BuildSquadComposition(8)` via teste de depuração (log) | 8 prefabs: 1 líder, 1 MG, 1 AT, 1 médico e 4 entre fuzileiro e outro, todos da facção certa |

## Registro de implementação

### 06/12/2026 (agente): compilando, aguardando o teste de gameplay

**CAT-T0 resolvida sem teste no jogo.** Os valores vieram do fonte vanilla extraído dos `.pak` e indexado por `tools/vanilla.py` (`python tools/vanilla.py enum EEntityCatalogType`):
- `EEntityCatalogType`: `CHARACTER = 20` e `VEHICLE = 30` (também `GROUP = 40`, `ITEM = 60` e outros).
- `EEditableEntityLabel`, papéis: `ROLE_ANTITANK`, `ROLE_GRENADIER`, `ROLE_LEADER`, `ROLE_MACHINEGUNNER`, `ROLE_MEDIC`, `ROLE_RADIOOPERATOR`, `ROLE_RIFLEMAN`, `ROLE_SHARPSHOOTER`, `ROLE_AMMOBEARER`, `ROLE_SCOUT`, `ROLE_SAPPER` e `ROLE_GUARD`. Não existem rótulos de tripulante nem de piloto: esses casos ficam com `TRAIT_UNARMED` e com os tokens do nome.
- `EEditableEntityLabel`, veículos: `VEHICLE_CAR`, `VEHICLE_TRUCK`, `VEHICLE_APC`, `VEHICLE_HELICOPTER`, `VEHICLE_AIRPLANE` e `VEHICLE_TURRET`. Serviço: `TRAIT_REFUELING`, `TRAIT_REPAIRING` e `TRAIT_REARMING`.

**Tabela rótulo → papel (`ARC_ContentRules.ClassifyCharacter`):**

| Rótulo | Papel |
|---|---|
| `TRAIT_UNARMED`, `ROLE_SHARPSHOOTER` | `EXCLUDED` |
| `ROLE_LEADER` | `LEADER` |
| `ROLE_MACHINEGUNNER` | `MACHINEGUNNER` |
| `ROLE_ANTITANK` | `ANTITANK` |
| `ROLE_MEDIC` | `MEDIC` |
| `ROLE_RIFLEMAN` | `RIFLEMAN` |
| `ROLE_GRENADIER`, `ROLE_RADIOOPERATOR`, `ROLE_AMMOBEARER`, `ROLE_SCOUT`, `ROLE_SAPPER`, `ROLE_GUARD` | `OTHER` |

Transporte: `VEHICLE_CAR`, `VEHICLE_TRUCK` ou `VEHICLE_APC`, desde que não tenha rótulo aéreo nem de serviço.

**Feito:**
- `Content/ARC_ContentRules.c` e `Content/ARC_ContentCatalog.c`. Inclui o `DumpFaction` (lista completa de uma facção) e o `SummaryLine` (linha curta para a tela).
- `ARC_Core.m_Content`, montado no `Init` logo depois do registro de módulos, com o getter `GetContent()`.
- A chave `cat.no_factions`.

**Desvios:**
1. A regra 1 do nome (crew, pilot, civ etc.) é aplicada antes dos rótulos, para que um mod que rotule mal um tripulante não o faça entrar num esquadrão.
2. No transporte, os tokens negativos do nome (fuel, repair, ammo...) valem sempre, porque os caminhões de serviço também têm o rótulo `VEHICLE_TRUCK`. Os rótulos `TRAIT_REFUELING/REPAIRING/REARMING` também excluem.
3. A tecla Num6 virou F5 (o usuário não tem teclado numérico). O F5 mostra na tela uma linha por facção e grava no log o `DumpEnums`, a lista da facção do jogador e uma composição de 8 (teste 4).
4. Para o teste ser feito jogando, o F3 cria os soldados de teste a partir do catálogo, na ordem de um esquadrão de 8 (D-06), e anuncia o papel. Se a facção não tiver catálogo, volta para os prefabs fixos da E0, com aviso. A função `ARC_FactionContent.RoleForSlot` foi separada para isso.
5. `BuildSquadComposition` ganhou o parâmetro opcional `outRoles`, usado só para depuração.

**Ferramenta nova:** `tools/vanilla.py` extrai os scripts e as `Configs` vanilla para `vanilla/` (no `.gitignore`) e indexa 8.188 classes, 41.736 métodos e 628 enums em SQLite. Os comandos `enum`, `class`, `find` e `grep` estão documentados no CLAUDE.md.

**Correção na E9 (07/12/2026):** o filtro `!IsPlayable()` do passo 2 foi removido, porque o `FactionManager_Editor` traz todas as facções com `m_bIsPlayable 0` e o catálogo ficava vazio. Ver o registro da E9.
