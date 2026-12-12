# E10 — Fase 1.1: mira fina, comandos novos, lista do esquadrão e zeragem automática

> **Objetivo:** atender os quatro pedidos do usuário depois do teste da Fase 1 (`D-53`):
> 1. a mira fina na torre (Shift + Ctrl);
> 2. os comandos novos da roda, em submenus;
> 3. a lista do esquadrão na tela;
> 4. a zeragem automática da mira das armas a pé.
>
> **Requisitos:** LEG-T9 (mira fina, herdada, sem requisito novo), INF-03 (ampliado), INF-06, INF-07, PRG-04 (duas chaves novas).
> **Decisões:** `D-53` a `D-57`. **Riscos:** `R-19` a `R-25`. **Origem:** sabatina 4 (`08-sabatina-4-2026-12-08.md`).
> **Depende de:** E7 (roda, `ARC_SquadCommandModule`, `ARC_AimPoint`), E8 (`ARC_AssistsPage`), EM (`ARC_TurretAim`, módulos globais).
> **Fora da E10:**
> - zeragem nas torres (sem API de script; só a prova opcional S3 reabre o caso);
> - frase de confirmação no rádio (ATM-02, Fase 6);
> - controle (gamepad, Fase 6);
> - qualquer comando além dos escolhidos na `D-55`.

## Ordem e portões

| Bloco | Conteúdo | Portão |
|---|---|---|
| A | LEG-T9, mira fina | Testes de ouro 6, 7 (ampliado) e 12 da EM §7, nos contextos (a) e (b) |
| B | INF-03-T7 a T11 (comandos e submenus), INF-06 (lista), PRG-04-T4 (chave da lista) | Prova S2 (INF-03-T7): se a formação não se mantiver, a formação sai da roda e o resto do bloco segue |
| C | INF-07 (módulo `ZER`), PRG-04-T4 (chave da zeragem) | Prova S1 (INF-07-T0): se reprovar, `modules.zer` passa a `false` por padrão e a INF-07 vai para a Fase 3 (`D-53`) |

**Como as provas são feitas:** o usuário só faz testes de gameplay. Por isso S1 e S2 não são rodadas de teste separadas: o código final de cada bloco já registra no log, em nível Debug, tudo o que a prova precisa (degraus lidos, formação a cada 2 s). O pedido de teste começa pelos passos da prova. Se ela reprovar, o agente aplica o portão da tabela acima sem pedir outra rodada.

O agente compila depois de cada bloco (`& tools\compilar.ps1`). Mexeu no patch de input (bloco A): regenera o `.rdb` com `powershell -File tools/empacotar.ps1`. Os três blocos vão para o usuário num pedido de teste só, dividido nas seções A, B e C.

## Arquivos

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `Legacy/ARC_TurretAim.c` | (alteração) | LEG-T9: escala do mouse com Ctrl |
| `Configs/System/chimeraInputCommon.conf` | (alteração) | Ação `ARC_LegTurretFine` |
| `Command/ARC_SquadCommandModule.c` | (alteração) | Comandos novos, instantâneo de formação e de modo de combate, estado da lista |
| `Command/ARC_SquadRoster.c` | `ARC_SquadRoster`, `ARC_RosterLine` | Dados da lista (sem widget) |
| `UI/ARC_CommandWheelPage.c` | (alteração) | Roda com submenus (`ARC_WheelEntry`) |
| `UI/ARC_SquadRosterHud.c` | `ARC_SquadRosterHud` | Lista na tela (camada 9500) |
| `Zero/ARC_ZeroModule.c` | `ARC_ZeroModule : ARC_GlobalModule` (ID `ZER`, todo quadro) | Zeragem automática |
| `Zero/ARC_ZeroTable.c` | `ARC_ZeroTable` | Degraus aprendidos de uma mira |
| `Player/ARC_AimPoint.c` | (alteração) | `ComputeInto`: traçado sem alocação, com `LayerMask` opcional |
| `Director/ARC_Squad.c`, `Director/ARC_SquadFactory.c` | (alteração) | `m_iInitialSize` |
| `Config/ARC_Config.c`, `Config/ARC_Settings.c` | (alteração) | Chaves novas (seção "Configuração") |
| `UI/ARC_AssistsPage.c` | (alteração) | Duas linhas novas |
| `Core/ARC_Runtime.c` | (alteração) | Cria o `ZER` |
| `Core/ARC_Resources.c` | (alteração) | `WP_HEAL`, `WP_UNFLIP` |
| `Core/ARC_LocTable.c` | (alteração) | Chaves da E10 |
| `Legacy/ARC_ShopModule.c` | (alteração) | Getter `IsShopOpen()` (só leitura, sem mudar comportamento) |
| `Input/ARC_Input.c` | (alteração) | Chama `ARC_SquadRosterHud.Update()` a cada quadro |

---

## Bloco A — Mira fina

### LEG-T9 — Mira fina na torre (`D-54`)

**Comportamento:** no posto de artilheiro, em terceira pessoa, segurando o Shift, segurar também o Ctrl esquerdo deixa a mira com 30% da sensibilidade. Soltar o Ctrl volta ao normal sem salto. O Ctrl sozinho, o Caps Lock + Ctrl e a mira pela ótica (ADS) não mudam nada.

1. **Input** (`chimeraInputCommon.conf`): ação `ARC_LegTurretFine` no molde de `ARC_LegTurretLock` (l. ~326-334), com a tecla `keyboard:KC_LCONTROL`. Acrescentar `"ARC_LegTurretFine"` ao `ActionRefs` do `ARC_LegTurretContext` (l. ~407-412). Nenhuma outra mudança no contexto (prioridade e flags iguais).
2. **Config:** `turret.fineAimFactor = 0.3`, validado com `ARC_CfgCheck.ClampF(fineAimFactor, 0.05, 1, "turret.fineAimFactor")`. O valor 1,0 reproduz o port. O construtor de `ARC_TurretAim` copia o valor para `protected float FINE_FACTOR`, no padrão das outras constantes.
3. **Código** (`ARC_TurretAim.Update`): logo **depois** do bloco `if (mode == MODE_NONE) { Stop(player); Learn(head, dx, dy); return false; }`, inserir:

```c
	// LEG-T9 (D-54): mira fina so no modo Shift. O modo pedido continua MODE_CAMLOCK mesmo quando a
	// camera e grudada no cano (MODE_FOLLOW forcado), entao vale nos dois casos. Depois do Learn: a escala
	// aprendida com a camera livre nao e contaminada.
	if (mode == MODE_CAMLOCK && im.GetActionValue("ARC_LegTurretFine") > 0.5)
	{
		dx = dx * FINE_FACTOR;
		dy = dy * FINE_FACTOR;
	}
```

4. **Não mexer** em `SetLimitAnglesOverride`, em `Learn` nem no modo Caps Lock. O texto de modo do HUD herdado não muda.
5. Cabeçalho do arquivo: acrescentar `LEG-T9 (D-54)` à linha de requisitos. Esta é a primeira mudança numa funcionalidade herdada depois do port, por isso os testes de ouro 6, 7 e 12 da EM §7 são obrigatórios (RNF-07, `R-21`).

**Risco `R-25`:** com Ctrl seguro, girar a roda do mouse abre ou fecha a escotilha (`VehicleTurnOut`/`VehicleTurnIn`). Fica avisado no pedido de teste. Se incomodar, a tecla muda; não há outra mitigação.

---

## Bloco B — Comandos novos e lista do esquadrão

### INF-03-T7 — Prova S2 (formação, curar, desvirar)

A prova usa o código final dos T8–T11, com estes registros em nível Debug:

- a cada 2 s, enquanto o jogador lidera: `Formation check: squad <id> component=<nome> setting=<valor COMMANDING ou none>`. O nome vem de `AIFormationComponent.GetFormation()` (`AIFormationDefinition`; registrar `ToString()` se não houver getter de nome);
- ao criar os waypoints de curar e de desvirar: a classe real (`wp.ClassName()`), como já é feito com o de supressão.

**Passa se:**
1. Com a formação "Linha", o esquadrão continua em linha depois de Seguir, de Atacar ali (até voltar a seguir) e depois de um combate, nos planos A (`command.playerOutsideAIGroup = false`) e B (padrão).
2. "Curar" faz um soldado ir até o ferido e tratá-lo.
3. "Desvirar veículo" faz o esquadrão desvirar um carro capotado.

**Se falhar:**
- item 1: a formação sai da roda (o submenu some), registrar em `R-23` e seguir;
- itens 2 ou 3: o comando correspondente sai da roda e o caso vai ao usuário, porque a alternativa (desvirar ou curar direto por script, sem animação) é questão de gosto.

### INF-03-T8 — Roda com submenus (`ARC_CommandWheelPage`)

A página passa a montar a roda a partir de uma lista de entradas. Ela recebe o menu a mostrar, e a mesma página troca de menu sem fechar (o alvo `m_Aim` continua o mesmo).

```c
enum ARC_EWheelMenu
{
	MAIN,
	FORMATION,
	COMBAT,
	VEHICLE
}

class ARC_WheelEntry
{
	string m_sLabelKey;          // chave ARC_Loc
	ARC_ECommand m_eCommand;     // NONE para abrir submenu ou voltar
	int m_iParam = -1;           // formacao ou modo de combate
	ARC_EWheelMenu m_eSubmenu;   // usado quando m_eCommand == NONE e m_bOpensSubmenu
	bool m_bOpensSubmenu;
	bool m_bBack;
	bool m_bAvailable = true;
	bool m_bCurrent;             // formacao ou modo de combate em vigor (marcado com "● ")
}
```

**Menus** (ordem = sentido horário, começando no topo):

| Menu | Entradas |
|---|---|
| Principal (11) | Seguir, Segurar posição, Atacar ali, Suprimir ali, Entrar no veículo, Sair do veículo, Reagrupar, Formação ▸, Modo de combate ▸, Curar, Veículo ▸ |
| Formação (5) | Cunha, Linha, Coluna, Coluna escalonada, ◂ Voltar |
| Modo de combate (4) | Atirar à vontade, Segurar fogo, Só revidar, ◂ Voltar |
| Veículo (4) | Entrar no veículo mirado, Desembarque imediato, Desvirar veículo, ◂ Voltar |

Os 7 comandos originais ficam nas mesmas posições relativas (os 7 primeiros setores), como pede o INF-03.

**Geometria:** o `ARC_Wheel.IndexFromAngle(dx, dy, count, deadZone)` atual já aceita qualquer `count`.

- Menu principal: raio 300 px, botões de 180 × 44 px, fonte 18. Com 11 botões, a circunferência de 1885 px comporta 11 × 180 = 1980 px só com sobreposição mínima nas pontas; se o primeiro teste mostrar botões encostados, o raio sobe para 320 px (constante).
- Submenus: raio 170 px, botões de 190 × 48 px, fonte 20, como a roda de hoje.
- Centro: no principal, o resumo do alvo (como hoje). Nos submenus, o título do submenu (fonte 20) e, abaixo, o resumo do alvo.
- Dica abaixo do círculo: `cmd.keys_hint` no principal e `cmd.keys_hint_sub` nos submenus.

**Controles:**

| Ação | Principal | Submenu |
|---|---|---|
| Clique ou Enter numa entrada de comando | Executa e fecha | Executa e fecha |
| Clique ou Enter em "▸" | Abre o submenu | — |
| Clique ou Enter em "◂ Voltar" | — | Volta ao principal |
| Backspace | Fecha | Volta ao principal |

- A seleção inicial de cada menu é a última usada nele na sessão: `static ref array<int> s_aLastIndex`, com 4 posições.
- Ao abrir um submenu, a seleção inicial é a entrada `m_bCurrent`, se houver.
- **Teste de mesa** (log Debug, na primeira abertura, ao lado do teste atual): `IndexFromAngle(0,-100,11,40)` → 0; `(100,0,11,40)` → 3; `(-100,0,11,40)` → 8; `(0,-100,5,40)` → 0.

**Indisponível** (cinza, não executa):
- Entrar no veículo e Sair do veículo: regras da E7;
- Curar: sem ferido (T10);
- Entrar no veículo mirado: sem veículo mirado no alcance (T11);
- Desembarque imediato: nenhum membro embarcado;
- Desvirar veículo: o veículo mirado não está virado (T11).

As entradas "▸" e "◂ Voltar" estão sempre disponíveis.

**Troca de menu:** `ShowMenu(ARC_EWheelMenu m)` faz `Destroy()` dos widgets da roda e `Build` de novo com o menu novo, guardando o `menuRoot` em `m_wMenuRoot`, como a `ARC_AssistsPage.Rebuild()` da E8.

### INF-03-T9 — Formação e modo de combate (`D-55`)

**Novos valores em `ARC_ECommand`:** `FORMATION`, `COMBAT_MODE`, `HEAL`, `GET_IN_TARGET`, `DISMOUNT_NOW`, `UNFLIP` (os quatro últimos, nos T10 e T11).

A assinatura passa a ser `bool Execute(ARC_ECommand c, ARC_AimResult aim, bool ack = true, int param = -1)`.

**Configurações, não ordens.** `FORMATION` e `COMBAT_MODE` **não** substituem `m_eCommand`, `m_fCommandTime` nem os waypoints: Seguir continua seguindo e Segurar continua segurando. Elas só aplicam a configuração e confirmam.

**Formação** (`param` = valor de `SCR_EAIGroupFormation`: Wedge, Line, Column, StaggeredColumn):

```c
protected void ApplyFormation(SCR_AIGroup group, SCR_EAIGroupFormation f)
{
	SCR_AIGroupSettingsComponent settings = SCR_AIGroupSettingsComponent.Cast(group.FindComponent(SCR_AIGroupSettingsComponent));
	if (settings)
		settings.AddSetting(SCR_AIGroupFormationSetting.Create(SCR_EAISettingOrigin.COMMANDING, f), false, true);
	string name = typename.EnumToString(SCR_EAIGroupFormation, f);
	AIFormationComponent form = group.GetFormationComponent();
	if (form)
		form.SetFormation(name);
	// Efeito imediato nos move handlers: copia do no SCR_AISetGroupFormation (SCR_AISetGroupFromation.c:47-61)
	AIGroupMovementComponent move = AIGroupMovementComponent.Cast(group.FindComponent(AIGroupMovementComponent));
	if (move)
	{
		int handlerId = 0;
		while (move.GetMoveHandlerAgentCount(handlerId) != -1)
		{
			move.SetFormationDefinition(handlerId, name);
			handlerId++;
		}
	}
}

protected void ClearFormation(SCR_AIGroup group)
{
	SCR_AIGroupSettingsComponent settings = SCR_AIGroupSettingsComponent.Cast(group.FindComponent(SCR_AIGroupSettingsComponent));
	if (settings)
		settings.RemoveSettingsOfTypeAndOrigin(SCR_AIGroupFormationSetting, SCR_EAISettingOrigin.COMMANDING);
}
```

- A assinatura exata de `AddSetting` e o getter `GetFormationComponent()` vêm do índice (seção "APIs" abaixo). Se o compilador recusar, ajustar e registrar no apêndice §11.
- Com o esquadrão embarcado, a formação não tem efeito (é do motor). A confirmação sai igual.

**Modo de combate** (`param` = valor de `EAIGroupCombatMode`: FIRE_AT_WILL = 0, HOLD_FIRE = 1, RETURN_FIRE = 2):

```c
SCR_AIGroupUtilityComponent util = SCR_AIGroupUtilityComponent.Cast(group.FindComponent(SCR_AIGroupUtilityComponent));
if (util)
	util.SetCombatMode(mode);
```

- Em `HOLD_FIRE`: apagar do grupo os waypoints `SCR_SuppressWaypoint`, como o vanilla faz (`SCR_SetCombatModeGroupCommand.c:27-34`). Se `m_eCommand == SUPPRESS`, aplicar Segurar posição sem confirmação (`Execute(HOLD, null, false)`).
- Vale também para os artilheiros de IA embarcados, porque são membros do mesmo grupo.

**A escolha vai com o jogador; o esquadrão deixado volta ao que era** (`D-55`, `R-22`). Campos novos do módulo:

```c
protected int m_iPlayerFormation = -1;     // -1 = o jogador ainda nao escolheu (nao mexe)
protected int m_iPlayerCombatMode = -1;
protected int m_iSnapCombatMode = -1;      // modo do esquadrao ao ser assumido
protected bool m_bSnapTaken;
```

- **Ao assumir a liderança** (`IssueDefaultFollow`, antes do `Execute(FOLLOW)`):
  1. `m_iSnapCombatMode = util.GetCombatModeExternal()` e `m_bSnapTaken = true`;
  2. se `m_iPlayerFormation >= 0`, `ApplyFormation`; se `m_iPlayerCombatMode >= 0`, `SetCombatMode`.
- **Ao executar** `FORMATION` ou `COMBAT_MODE`: grava `m_iPlayerFormation` ou `m_iPlayerCombatMode` e aplica.
- **Ao largar** (`Release()` e o ramo de `OnPlayerBodyChanged` que zera `m_Squad`), antes de zerar `m_Squad`, se `m_bSnapTaken` e o grupo existe:
  - `ClearFormation(group)`: a árvore volta à formação padrão, porque o diretor nunca grava configuração COMMANDING;
  - `SetCombatMode(m_iSnapCombatMode)`;
  - `m_bSnapTaken = false`.
- Log Debug nas duas pontas: `Snapshot taken/restored: squad <id> combat=<modo>`. É assim que se confere o `R-22`.
- O fim da escaramuça (`OnSkirmishEnd`) restaura do mesmo jeito. `m_iPlayerFormation` e `m_iPlayerCombatMode` voltam a -1 a cada escaramuça nova, como a carteira.

### INF-03-T10 — Curar

- **Alvo:**
  1. o personagem mirado (`ChimeraCharacter.Cast(aim.m_HitEntity)`), se estiver vivo, for do esquadrão do jogador (`m_Squad.Contains`) e estiver ferido;
  2. senão, o ferido do esquadrão mais próximo do jogador, contando o próprio jogador.

  **Ferido** = `SCR_CharacterDamageManagerComponent.CanBeHealed(true)`, com o componente obtido por `FindComponent`. Sem ferido, a entrada fica indisponível.
- **Execução:**
  1. `ARC_WaypointUtil.Assign(m_Squad, ARC_Resources.WP_HEAL, alvo.GetOrigin(), 5, true)`;
  2. `SCR_EntityWaypoint ew = SCR_EntityWaypoint.Cast(wp); if (ew) ew.SetEntity(alvo);` (padrão de `SCR_CharacterEntityWaypointGroupCommand.c:52-60`). Se o cast falhar, `Warn` uma vez e o comando fica indisponível dali em diante;
  3. `m_eCommand = HEAL`.
- **Manutenção:** como o Atacar ali: depois de 3 s, quando o grupo não tem waypoint atual, ou depois de `command.healTimeoutSec` (60 s), volta para Seguir.
- O grupo escolhe quem vai socorrer; o mod não escolhe o médico.
- **Plano B (`D-52`):** o jogador fora do grupo também pode ser o ferido, porque o waypoint aponta para a entidade.
- `ARC_Resources.WP_HEAL = "{36ED7C150D5BB654}Prefabs/AI/Waypoints/AIWaypoint_Heal.et"` (conferido com `tools/rdb_lookup.py`).

### INF-03-T11 — Submenu Veículo

| Comando | Disponível quando | Execução | Manutenção |
|---|---|---|---|
| **Entrar no veículo mirado** (`GET_IN_TARGET`) | `aim.m_Vehicle` não nulo, vivo, a até `command.vehicleTargetRange` (300 m) do jogador | O mesmo caminho do `GET_IN` da E7, com o veículo mirado, **sem** cair no veículo do jogador | A do `GET_IN` (embarque direto depois de 45 s para quem estiver a menos de 60 m) |
| **Desembarque imediato** (`DISMOUNT_NOW`) | Algum membro (exceto o jogador) embarcado | Cada membro embarcado: `ch.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false)` (padrão de `SCR_DisembarkContextAction.c:79`). Depois, `Assign(WP_DEFEND, Centróide(), holdRadius)` | Nenhuma; `m_eCommand = HOLD` |
| **Desvirar veículo** (`UNFLIP`) | `aim.m_Vehicle` a até 150 m e `SCR_AIVehicleUsability.IsVehicleFlipped(veículo)` | `Assign(WP_UNFLIP, veículo.GetOrigin(), 10, true)`. Se `SCR_EntityWaypoint.Cast(wp)` não for nulo, `SetEntity(veículo)` | A cada 1 s: se o veículo não está mais virado, ou depois de `command.unflipTimeoutSec` (60 s), volta para Seguir |

- O "Entrar no veículo" do menu principal continua igual à E7 (veículo mirado a até 150 m, senão o do jogador).
- `ARC_Resources.WP_UNFLIP = "{158B09C431AA2D91}Prefabs/AI/Waypoints/AIWaypoint_UnflipVehicle.et"` (conferido com `tools/rdb_lookup.py`). O vanilla usa a versão do editor (`Commands.conf:195`); a prova S2 confere que a versão comum funciona.

### INF-06-T1 — Estado da lista (`ARC_SquadRoster`, no módulo INF)

```c
class ARC_RosterLine
{
	IEntity m_Entity;
	string m_sName;      // ja traduzido, lido uma vez
	ARC_ERole m_eRole;
	bool m_bPlayer;
}

class ARC_SquadRoster
{
	int m_iSquadId = -1;
	int m_iAlive;
	int m_iTotal;                              // ARC_Squad.m_iInitialSize
	ref array<ref ARC_RosterLine> m_aLines = {};
	int m_iVersion;                            // sobe a cada mudanca; a UI so redesenha quando muda
}
```

- **`ARC_Squad.m_iInitialSize`:** gravado pela `ARC_SquadFactory` logo depois de criar os membros (`= m_aMembers.Count()`), nos dois caminhos: a pé (l. ~55) e motorizado (l. ~119). O jogador assume um desses membros, então o total já o conta.
- **Esquadrão mostrado:** `director.FindSquadOf(corpo do jogador)`, liderando ou não. Sem esquadrão (corpo fora de esquadrão ARC), a lista fica vazia e a UI some.
- **Atualização por evento** com reconciliação (`D-56`). O INF assina `m_OnCharacterKilled`, `m_OnPlayerBodyChanged`, `m_OnSquadSpawned` e `m_OnSquadRemoved`; cada um marca a lista como suja. No `Tick` do INF, a cada 1 s ou quando a lista está suja, `RebuildRoster()`:
  1. acha o esquadrão;
  2. remonta as linhas a partir de `m_aMembers` (só vivos, `ARC_Util.IsAlive`);
  3. o jogador vem primeiro e os demais seguem na ordem de `m_aMembers`;
  4. compara com a lista anterior (ids, contagem e jogador) e só sobe `m_iVersion` se algo mudou.
- **Nomes** (`R-24`), lidos uma vez por entidade e guardados em `ref map<IEntity, string> m_mNames`:

```c
SCR_CharacterIdentityComponent id = SCR_CharacterIdentityComponent.Cast(ch.FindComponent(SCR_CharacterIdentityComponent));
string format, name, alias, surname;
if (id && id.GetFormattedFullName(format, name, alias, surname))
	text = WidgetManager.Translate(format, name, alias, surname);   // padrao de SCR_VonDisplay.c:346
```

  Se o resultado vier vazio ou começar com `#` (chave não traduzida), o nome vira o plano B, "função + número": `string.Format(ARC_Loc.T("roster.unnamed"), ARC_Loc.T(ARC_ContentCatalog.RoleLocKey(role)), índice + 1)`. O mapa é limpo quando o esquadrão mostrado muda.
- **Função:** `core.GetContent().ClassifyPrefab(prefab)` e `ARC_ContentCatalog.RoleLocKey(role)`, como a tela de troca (`ARC_SwapPage.c:200-204`).
- Getter para a UI: `ARC_SquadRoster GetRoster()`. Só leitura; a UI nunca altera o objeto.
- Com `modules.inf = false` não há lista (RNF-05). Isso é aceito, porque a lista mora no INF (`D-56`).

### INF-06-T2 — Lista na tela (`ARC_SquadRosterHud`)

- **Raiz própria:** `ARC_UiKit.MakeRootFrame(9500)`, criada no primeiro uso, como o `ARC_WorldMarker`. `static void Update()` é chamado a cada quadro pelo `ARC_Input.Update`, logo depois do `ARC_WorldMarker.Update()`.
- **Visível quando**, ao mesmo tempo:
  - o `ARC_Core` existe e a escaramuça está em andamento;
  - `settings.assists.squadRoster` está ligado;
  - o INF existe e `GetRoster().m_aLines` não está vazio;
  - a loja herdada **não** está aberta (`ARC_ShopModule.IsShopOpen()`, via `runtime.FindGlobal("SHP")`), porque a lista da loja ocupa a esquerda da tela.

  Caso contrário, `SetVisible(false)`, sem destruir.
- **Redesenho** só quando `m_iVersion` mudou ou a visibilidade voltou. Nada de texto refeito a cada quadro.
- **Layout:** âncora no canto inferior esquerdo, margem de 24 px à esquerda e 160 px embaixo, crescendo para cima.
  - Cabeçalho `roster.header` (`Esquadrão %1/%2`, fonte 18, `COLOR_FRIENDLY`).
  - Uma linha por vivo (fonte 16, altura 22 px): `<nome> — <função>`. A linha do jogador leva o sufixo `roster.you` e a cor `COLOR_BUTTON_HL`; as demais, branco.
  - Sombra no texto, como o HUD herdado (`SetShadow(2, 0xFF000000, 1, 1, 1)`). Sem painel de fundo.
  - No máximo 12 linhas; acima disso, as últimas são cortadas.
- **Fora do `ARC_Notify`** (`D-56`): a lista é estado, não mensagem.
- `Shutdown`: o INF chama `ARC_SquadRosterHud.Destroy()`, como faz com o marcador.

---

## Bloco C — Zeragem automática

### INF-07-T0 — Prova S1 (`R-19`)

O próprio `ARC_ZeroModule`, com `debugging.enabled`, registra cada passo do controlador:

```
[ARC][ZER] step sights=<chave> index=<i> range=<y> anim=<x>
[ARC][ZER] done sights=<chave> target=<D> chosen=<i> range=<y> steps=<n>
```

**Passa se**, em três miras (mira de ferro de um fuzil, luneta 2D ou PiP e o lança-granadas acoplado, se houver um no arsenal da facção):
1. `SetSightsRange(i)` muda a distância lida no quadro seguinte (ou em até `zero.settleFrames` quadros);
2. índice além do teto não trava, só repete a última distância;
3. a zeragem vale de verdade: a bala cai no ponto mirado a 300 m;
4. trocar de arma e voltar não quebra nada.

Se o lança-granadas reprovar e as outras miras passarem, ele fica de fora (o ZER ignora a mira dele) e a INF-07 segue.

**Reprova** se o item 1 ou o item 3 falhar na mira de ferro. Nesse caso:
- `modules.zer` passa a `false` por padrão;
- a INF-07 vai para a Fase 3 (`D-53`);
- registro em `R-19` e no "Registro de implementação".

### INF-07-T1 — Módulo `ZER` (`D-57`)

- **Classe:** `ARC_ZeroModule : ARC_GlobalModule`, ID `ZER`, `GetTickInterval() = 0` (todo quadro).
- **Criação:** pelo `ARC_Runtime`, depois do `HUD`, se `modules.zer`. Ordem de tick: SHP, VEH, HUD, ZER; o `AER` da Fase 2 continua o último.
- **CLD_RIS:** o ZER é criado **mesmo** com o CLD_RIS carregado, porque não é funcionalidade herdada (no molde da `D-48`).
- **Alcance:**
  - `zero.scope = "ANYWHERE"` (padrão): age em qualquer cenário;
  - `"SKIRMISH"`: age só com o `ARC_Core` em andamento.

  Valor inválido vira `"ANYWHERE"`, com aviso da validação.
- **Desligado** (`settings.assists.autoZero = false`): não faz nada e esconde o indicador. Lê a chave no momento do uso, como manda a E8.
- **Fora dos mundos do mod**, o F11 não abre (E8, desvio 2), então a chave só muda pelo `settings.json`. Isso é aceito: a escolha feita dentro do mod vale em todo lugar.
- **Custo** (`01-arquitetura.md`): fora da mira, uma leitura de `IsWeaponADS()` por quadro e mais nada. Na mira, um traçado só, ao entrar, e leituras de vetor. Nenhum `TraceMove` por quadro.

**Máquina de estados:**

| Estado | Entrada | A cada quadro | Saída |
|---|---|---|---|
| `IDLE` | Início; ou soltou a mira | `ctrl.IsWeaponADS()` | Mirando, a pé (não está numa torre), com arma e mira válidas → `MEASURE` |
| `MEASURE` | Entrou na mira | Um traçado (T3). Acerto a ≥ `zero.minRange` (5 m): `m_fTarget = distância` e `m_bHasTarget = true`. Sem acerto ou a menos de 5 m: mantém o `m_fTarget` anterior | Tem alvo → `STEP`; não tem → `HOLD` sem ajuste |
| `STEP` | — | Um passo do controlador (T2) | Convergiu → `HOLD` |
| `HOLD` | — | A cada 0,25 s, confere se a distância da mira ainda é a escolhida. Se mudou (o jogador apertou PgUp ou PgDn), volta a `STEP`: a automática sempre vence | Soltou a mira → `IDLE`. Trocou de mira ou de arma (referência do `BaseSightsComponent` diferente) → `STEP`, com o mesmo `m_fTarget` |

**Acesso à mira:**

```c
ChimeraCharacter ch = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
CharacterControllerComponent ctrl = ch.GetCharacterController();
BaseWeaponManagerComponent wm = ctrl.GetWeaponManagerComponent();
BaseWeaponComponent weapon = wm.GetCurrentWeapon();
BaseSightsComponent sights = weapon.GetSights();
```

Se `GetSights()` não devolver a mira em uso (luneta trocada ou mira secundária), testar `wm.GetCurrentSights()` na S1 e registrar no apêndice qual vale.

**Torre:** se `ch.IsInVehicle()` e o personagem está num assento de torre (o `TurretControllerComponent` do veículo em uso tem `IsWeaponADS()`), o ZER fica em `IDLE`. Torres estão fora (`D-57`). A S1 confere que o `ctrl.IsWeaponADS()` do personagem já é falso numa torre. Se for, basta essa leitura.

### INF-07-T2 — Controlador por degraus (`ARC_ZeroTable`)

Não há API para contar os degraus nem ler a tabela. O controlador aprende a tabela de cada mira e guarda em cache.

```c
class ARC_ZeroTable
{
	ref array<float> m_aRange = {};   // distancia lida por indice; -1 = ainda nao lido
	int m_iCeiling = -1;              // primeiro indice que repetiu a distancia do anterior (teto)
}
```

- **Chave do cache** (`ref map<string, ref ARC_ZeroTable>`): prefab da arma + `"|"` + `sights.ClassName()` + `"|"` + `Math.Round(sights.GetFOV() * 10)`. A chave separa mira de ferro, luneta e lança-granadas da mesma arma. O cache dura a sessão do jogo.
- **Passo** (um por quadro; espera `zero.settleFrames` quadros, padrão 1, depois de cada `SetSightsRange`):
  1. Lê `y = sights.GetCurrentSightsRange()[1]` e grava `m_aRange[i] = y` para o índice pedido no passo anterior.
  2. Se `i > 0` e `y == m_aRange[i - 1]`: `m_iCeiling = i`. O escolhido é o mais próximo de `m_fTarget` entre os lidos.
  3. Senão, se `y >= m_fTarget`: o escolhido é `i` ou `i - 1`, o que tiver a distância mais perto de `m_fTarget`.
  4. Senão, pede `i + 1` e volta a esperar.
  5. Ao escolher: `ctrl.SetSightsRange(escolhido)` (se diferente do último pedido) e vai para `HOLD`.
- **Início:**
  - se a tabela já cobre `m_fTarget` (há um índice lido com distância ≥ alvo, ou o teto é conhecido), escolhe direto, sem passos;
  - senão, começa em 0 ou no maior índice já lido.
- **Limite de segurança:** no máximo 40 passos por entrada na mira. Passou disso, `Warn` uma vez por chave e fica no último índice.
- **Sem leitura** (`GetCurrentSightsRange()` devolve o vetor zero): a mira não tem degraus. O ZER marca a chave como "sem zeragem" e não tenta de novo.

### INF-07-T3 — Medida (`ARC_AimPoint.ComputeInto`)

- **Método novo**, sem alocação por chamada: `static bool ComputeInto(ARC_AimResult out, float maxRange, int layerMask = -1)`. Usa um `TraceParam` e um `array<IEntity>` estáticos, reaproveitados, e o mesmo algoritmo do `Compute` da E7.
- `layerMask >= 0` grava `tp.LayerMask = layerMask`; o padrão (`-1`) mantém o comportamento atual.
- O `Compute` atual passa a chamar o `ComputeInto` com um resultado novo. A roda não muda.
- **O ZER chama** `ComputeInto(m_Result, cfg.zero.maxRange, EPhysicsLayerPresets.Projectile)`, com `zero.maxRange = 1500` e `m_Result` criado uma vez.
- Com a mira apontada, a câmera atual é a da mira, então o traçado sai do centro da retícula.

### INF-07-T4 — Indicador de distância

- **Raiz própria** do ZER: `ARC_UiKit.MakeRootFrame(9500)`, criada no primeiro uso.
- **Texto:** um `TextWidget` ancorado no centro da tela, deslocado 70 px à direita e 40 px abaixo, fonte 16, branco a 80% de opacidade, com sombra.
- **Conteúdo:** `zero.distance` (`%1 m`, com a distância medida arredondada a 5 m). Sem alvo: `zero.no_range` (`— m`).
- **Visível** só nos estados `STEP` e `HOLD` com a assistência ligada. Escondido em `IDLE`.
- O texto só é refeito quando a distância muda.
- `Shutdown`: remove a raiz.

### INF-07-T5 — Nova medida com N (pedido do usuário, 08/12/2026)

- **Por quê:** congelar a medida até soltar a mira obriga a sair e entrar de novo a cada alvo. O usuário pediu uma tecla para medir outra vez sem sair da mira. A tecla é **N**, livre a pé no jogo base. Ele não quer a zeragem mudando sozinha.
- **Input:** a ação `ARC_ZeroRemeasure` (`keyboard:KC_N`, digital, com filtro de clique, GUIDs `{A7C0000000011601..603}`) fica num contexto próprio, `ARC_ZeroContext`. O ZER ativa esse contexto em todo quadro em que está em `STEP` ou `HOLD`. Fora da mira, a tecla N não faz nada.
- **Efeito:** um novo `Measure()` e depois `BeginStep()`. Se a tabela da mira já cobre a nova distância, a escolha é direta, sem passos. Se o traço não acerta nada (céu ou mais de 1500 m), o alvo anterior continua, como na entrada. Log: `remeasure target=… hasTarget=…`.

---

## PRG-04-T4 — Duas assistências novas

- `ARC_Assists`: `bool squadRoster = true;  // INF-06` e `bool autoZero = true;  // INF-07`. Os campos novos ficam no fim da classe; um JSON antigo sem eles carrega com os padrões (CORE-T5).
- `ARC_AssistsPage`:
  - duas linhas novas, logo antes do idioma: "Lista do esquadrão" e "Zeragem automática da mira", na ordem do PRG-04 da especificação;
  - `ITEM_COUNT` passa a 16; `ItemPhase` devolve 1 nas duas (já têm efeito);
  - `PANEL_H` passa a 800 px, para caber 16 linhas de 40 px;
  - as funções de rótulo, leitura e escrita ganham os dois casos.
- `ARC_Version.CURRENT_PHASE` continua 1: a Fase 1.1 não é uma fase nova para a tabela de assistências.

## Configuração (padrões no código)

| Chave | Padrão | Validação | Uso |
|---|---|---|---|
| `modules.zer` | `true` | — | Cria o ZER (RNF-05) |
| `turret.fineAimFactor` | `0.3` | `ClampF(0.05, 1)` | LEG-T9 |
| `command.vehicleTargetRange` | `300` | `NonNeg` | Entrar no veículo mirado |
| `command.healTimeoutSec` | `60` | `NonNeg` | Curar |
| `command.unflipTimeoutSec` | `60` | `NonNeg` | Desvirar |
| `zero.scope` | `"ANYWHERE"` | `"ANYWHERE"` ou `"SKIRMISH"` | INF-07 |
| `zero.maxRange` | `1500` | `NonNeg` | Traçado da medida |
| `zero.minRange` | `5` | `NonNeg` | Acerto ignorado abaixo disso |
| `zero.settleFrames` | `1` | `ClampI(1, 10)` | Espera depois de cada `SetSightsRange` |

A seção nova é `ARC_CfgZero zero`, com `Validate()` e criada no `ARC_Config.Validate()` se faltar, como as outras.

O perfil do usuário (`config.json`) recebe as chaves novas sozinho, porque o JSON é regravado com os padrões que faltam.

## Chaves de localização (E10)

| Chave | pt_br | en |
|---|---|---|
| `cmd.menu_formation` | `Formação ▸` | `Formation ▸` |
| `cmd.menu_combat` | `Modo de combate ▸` | `Combat mode ▸` |
| `cmd.menu_vehicle` | `Veículo ▸` | `Vehicle ▸` |
| `cmd.back` | `◂ Voltar` | `◂ Back` |
| `cmd.heal` | `Curar` | `Heal` |
| `cmd.title_formation` | `Formação` | `Formation` |
| `cmd.title_combat` | `Modo de combate` | `Combat mode` |
| `cmd.title_vehicle` | `Veículo` | `Vehicle` |
| `cmd.formation_wedge` | `Cunha` | `Wedge` |
| `cmd.formation_line` | `Linha` | `Line` |
| `cmd.formation_column` | `Coluna` | `Column` |
| `cmd.formation_staggered` | `Coluna escalonada` | `Staggered column` |
| `cmd.combat_fire_at_will` | `Atirar à vontade` | `Fire at will` |
| `cmd.combat_hold_fire` | `Segurar fogo` | `Hold fire` |
| `cmd.combat_return_fire` | `Só revidar` | `Return fire only` |
| `cmd.get_in_target` | `Entrar no veículo mirado` | `Get in targeted vehicle` |
| `cmd.dismount_now` | `Desembarque imediato` | `Dismount now` |
| `cmd.unflip` | `Desvirar veículo` | `Unflip vehicle` |
| `cmd.keys_hint_sub` | `Clique ou setas + Enter · Backspace: voltar` | `Click or arrows + Enter · Backspace: back` |
| `cmd.ack_formation` | `Esquadrão: formação em %1.` | `Squad: %1 formation.` |
| `cmd.ack_combat` | `Esquadrão: %1.` | `Squad: %1.` |
| `cmd.ack_heal` | `Esquadrão: socorrendo o ferido (%1 m).` | `Squad: treating the wounded (%1 m).` |
| `cmd.ack_get_in_target` | `Esquadrão: embarcando no veículo mirado (%1 m).` | `Squad: getting in the targeted vehicle (%1 m).` |
| `cmd.ack_dismount_now` | `Esquadrão: desembarque imediato.` | `Squad: dismounting now.` |
| `cmd.ack_unflip` | `Esquadrão: desvirando o veículo (%1 m).` | `Squad: unflipping the vehicle (%1 m).` |
| `roster.header` | `Esquadrão %1/%2` | `Squad %1/%2` |
| `roster.you` | ` (você)` | ` (you)` |
| `roster.unnamed` | `%1 %2` | `%1 %2` |
| `zero.distance` | `%1 m` | `%1 m` |
| `zero.no_range` | `— m` | `— m` |
| `assist.squad_roster` | `Lista do esquadrão` | `Squad roster` |
| `assist.auto_zero` | `Zeragem automática da mira` | `Automatic sight zeroing` |

`cmd.ack_formation` e `cmd.ack_combat` recebem o nome da escolha já traduzido (em minúsculas no pt_br: `string.Format(ARC_Loc.T("cmd.ack_formation"), ARC_Loc.T(chave).ToLower())`). As outras confirmações seguem a regra da E7 (`%1` = distância).

## APIs usadas (vistas no índice vanilla, ainda não compiladas)

Vão para uma seção nova do apêndice A, "15. Fase 1.1 — APIs levantadas (sabatina 4)". A E10 move cada linha confirmada pelo compilador e pelas provas para as seções de cima.

| Classe | Assinatura | Fonte |
|---|---|---|
| `CharacterControllerComponent` | `SetSightsRange(int index)`, `IsWeaponADS()`, `GetWeaponManagerComponent()` | `generated/Components/CharacterControllerComponent.c:264, 243, 91` |
| `BaseWeaponManagerComponent` | `GetCurrentWeapon()`, `GetCurrentSights()` | `generated/Weapon/BaseWeaponManagerComponent.c:27, 31` |
| `BaseWeaponComponent` | `GetSights()`, `GetCurrentSightsZeroing()` | `generated/Weapon/BaseWeaponComponent.c:33, 28` |
| `BaseSightsComponent` | `GetCurrentSightsRange()` (x = animação, y = distância), `GetFOV()` | `generated/Weapon/BaseSightsComponent.c:76, ~67` |
| `AIFormationComponent` | `SetFormation(string)`, `GetFormation()` | `generated/AI/AIFormationComponent.c:16-17` |
| `AIGroupMovementComponent` | `GetMoveHandlerAgentCount(int)`, `SetFormationDefinition(int, string)` | uso em `SCR_AISetGroupFromation.c:47-61` |
| `SCR_AIGroupSettingsComponent` | `AddSetting(...)`, `RemoveSettingsOfTypeAndOrigin(typename, SCR_EAISettingOrigin)`, `GetCurrentSetting(typename)` | `SCR_AISettingsBaseComponent.c:185`; uso em `SCR_AISetGroupFromation.c:31` |
| `SCR_AIGroupFormationSetting` | `static Create(SCR_EAISettingOrigin, SCR_EAIGroupFormation)` | `SCR_AIGroupFormationSetting.c:20` |
| `SCR_AIGroupUtilityComponent` | `SetCombatMode(EAIGroupCombatMode)`, `GetCombatModeExternal()` | `SCR_AIGroupUtilityComponent.c:140, 147` |
| `SCR_EntityWaypoint` | `SetEntity(IEntity)` | `SCR_EntityWaypoint.c:64` |
| `SCR_CharacterDamageManagerComponent` | `CanBeHealed(bool ignoreHealingDOT = true)` | `SCR_CharacterDamageManagerComponent.c:654` |
| `SCR_AIVehicleUsability` | `static IsVehicleFlipped(IEntity)` | `AI/Utils/SCR_AIUtils.c:296` |
| `CompartmentAccessComponent` | `GetOutVehicle(EGetOutType, int, ECloseDoorAfterActions, bool, bool = false)` | `generated/Components/CompartmentAccessComponent.c:33`; uso em `SCR_DisembarkContextAction.c:79` |
| `SCR_CharacterIdentityComponent` | `GetFormattedFullName(out string, out string, out string, out string)` | sabatina 4; uso em `SCR_AIInfoComponent.c:455` |
| `WidgetManager` | `Translate(string, ...)` | uso em `SCR_VonDisplay.c:346` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| A1 | Mira fina | No posto de artilheiro, em terceira pessoa, segurar Shift e depois Ctrl: a torre e a retícula andam bem mais devagar com o mesmo movimento do mouse. Soltar o Ctrl: volta ao normal sem pulo |
| A2 | Ctrl sem efeito fora do Shift | Ctrl sozinho, Caps Lock + Ctrl e mira pela ótica com Ctrl: nada muda em relação a hoje |
| A3 | Testes de ouro da EM §7 | 6 (direção), 7 (mira e recarga, mais A1 e A2) e 12 (desligar módulos), em `ARC_Eden` sem escaramuça e num cenário vanilla |
| B1 | Prova S2: formação | Escolher Linha: confirmação `Esquadrão: formação em linha.`; o esquadrão anda em linha atrás do jogador. Continua em linha depois de Atacar ali e de um combate |
| B2 | Modo de combate | "Segurar fogo" com inimigos à vista: o esquadrão não atira. "Só revidar": só atiram depois de levar tiro. "Atirar à vontade": volta ao normal. Com Suprimir em andamento, "Segurar fogo" interrompe a supressão |
| B3 | A escolha vai com o jogador | Escolher Coluna e Segurar fogo; morrer e assumir um soldado de outro esquadrão aliado: o novo esquadrão fica em coluna e segurando fogo. O esquadrão deixado volta a atirar (log `Snapshot restored`) |
| B4 | Curar | Ferido (sem morrer), abrir a roda sem mirar ninguém e escolher Curar: um soldado vem e trata o jogador. Mirar um soldado ferido do esquadrão: o tratamento vai para ele. Ninguém ferido: Curar fica cinza |
| B5 | Submenu Veículo | "Entrar no veículo mirado" num caminhão a 250 m: o esquadrão vai até ele e embarca. "Desembarque imediato" com todos embarcados: saem na hora e se espalham. "Desvirar veículo" mirando um carro capotado: o esquadrão o desvira; com um carro em pé, a entrada fica cinza |
| B6 | Navegação da roda | No principal, os 7 comandos de antes nos mesmos lugares e as 4 entradas novas. Abrir um submenu e voltar por "◂ Voltar" e pelo Backspace. Backspace no principal fecha |
| B7 | Lista do esquadrão | Na escaramuça, canto inferior esquerdo: `Esquadrão N/N` (N = tamanho do esquadrão), com o jogador primeiro, marcado `(você)`, e uma linha por soldado com nome e função. Um soldado morre: `N-1/N` e a linha some. Assumir um soldado de outro esquadrão sem liderar: a lista passa a esse esquadrão |
| B8 | Nomes traduzidos (`R-24`) | Os nomes aparecem legíveis, sem `#AR-...`. Se não aparecerem, o plano B mostra `Fuzileiro 3` e afins |
| B9 | Lista: assistência e loja | Desligar a lista no F11: some na hora; ligar: volta. Abrir a loja herdada: a lista some enquanto ela está aberta |
| B10 | Desligar o INF | `modules.inf = false`: sem roda e sem lista, sem erro de script |
| C1 | Prova S1 | Mira de ferro e luneta: o log mostra os passos (`step`, `done`) e a distância escolhida perto da medida. A 300 m, a bala cai no ponto mirado |
| C2 | Zeragem ao mirar | Mirar um alvo a 200 m: a zeragem vai a 200 m e aparece `200 m` perto da retícula. Sem soltar a mira, olhar outro alvo a 400 m: continua 200 m (congelado). Soltar e mirar de novo: 400 m |
| C3 | Céu e alvo perto | Mirar o céu: mantém a última distância (ou `— m` se ainda não houver). Mirar uma parede a 3 m: ignora e mantém |
| C4 | Automática vence | Na mira, apertar PgUp: a zeragem volta sozinha ao degrau escolhido em até 0,25 s |
| C5 | Qualquer cenário | Num cenário vanilla de Everon, sem escaramuça: a zeragem funciona igual |
| C6 | Assistência e torre | Desligar a zeragem (dentro do mod, F11): mirar não mexe na zeragem e o texto não aparece. Na torre de um veículo: nada acontece |
| C7 | Desligar o ZER | `modules.zer = false`: sem zeragem, sem erro de script. A zeragem manual (PgUp/PgDn) funciona como no jogo base |
| C8 | Nova medida (N) | Na mira de um alvo a ~200 m, olhar outro a ~400 m e apertar N: a zeragem e o texto vão para 400 m sem soltar a mira. N mirando o céu mantém 400 m. N fora da mira não faz nada |

## Pedido de teste (modelo, preenchido ao fim da implementação)

```
PEDIDO DE TESTE — E10 (LEG-T9, INF-03-T7..T11, INF-06, INF-07, PRG-04-T4)
Pré-requisitos: compilação OK; .rdb regenerado (ação ARC_LegTurretFine).
1. Jogo pelo tools\jogar.bat (passa -arcDebug, que liga os logs das provas).
2. Seção A: testes A1–A3. Aviso (R-25): com Ctrl seguro, a roda do mouse abre/fecha a escotilha.
3. Seção B: escaramuça em ARC_Eden, intensidade baixa. Testes B1–B10.
4. Seção C: testes C1–C8 (C5 num cenário vanilla de Everon).
5. Devolver: OK/FALHOU por teste. Se a prova S1 (C1) ou S2 (B1) falhar, pode parar a seção:
   o agente aplica o portão da etapa e segue sem nova rodada.
```

O roteiro `fase-1/roteiro-gameplay.md` ganha uma seção E10 com estes passos, numerados depois do 71.

## Registro de implementação

**Implementado em 08/12/2026; fechado em 11/12/2026** (ver "Fechamento" no fim). Compila ("RESULTADO: OK", sem avisos novos).

Feito em paralelo por cinco agentes, com donos de arquivo separados. Antes, o coordenador fez as partes compartilhadas: config, preferências, textos, recursos, `m_iInitialSize` e `ARC_SquadRoster.c`.

- **Bloco A:** `ARC_TurretAim.c` (`FINE_FACTOR`, escala depois do bloco `MODE_NONE`), ação `ARC_LegTurretFine` no patch de input, `.rdb` regenerado.
- **Bloco B:** `ARC_SquadCommandModule.c` (T7, T9–T11, INF-06-T1), `ARC_CommandWheelPage.c` (T8), `UI/ARC_SquadRosterHud.c`, `ARC_Input.c`, `ARC_AssistsPage.c` (16 linhas, `LANGUAGE_ROW` 15, `PANEL_H` 800).
- **Bloco C:** `Zero/ARC_ZeroModule.c`, `Zero/ARC_ZeroTable.c`, `ARC_AimPoint.ComputeInto`, criação do ZER no `ARC_Runtime` (fora do bloco que cede ao CLD_RIS).

### Desvios

1. **`IsShopOpen()` já existia** na loja herdada; nada foi acrescentado a ela.
2. **`GetFormattedFullName` é `void`** no vanilla (`SCR_CharacterIdentityComponent.c:20`): o plano B dos nomes vale quando o formato vem vazio ou o texto começa com `#`.
3. **Backspace e Esc** usam o gancho existente `ARC_Page.OnBack()`: no submenu voltam à roda principal, na principal fecham.
4. **Construtor da roda** ganhou o parâmetro `menu = MAIN`; a chamada do `ARC_Input` não mudou.
5. **ZER parado em qualquer veículo** (`IsInVehicle()`), não só em torres. Isso também exclui o passageiro atirando com a arma pessoal. Fica assim até a S1 mostrar se o `IsWeaponADS()` do personagem já é falso nas torres.
6. **Troca de mira durante o `STEP`** também recomeça com o mesmo alvo (o documento previa só no `HOLD`).
7. **Tolerância de 0,5 m** no `HOLD` para detectar a zeragem manual.
8. **GUIDs** do `InputSourceSum`/`InputSourceValue` da ação nova: `{A7C0000000011303}` e `{A7C0000000011304}`, para não repetir os da `ARC_LegTurretLock`.
9. **INF-07-T5 acrescentada depois da implementação** (pedido do usuário): tecla N para medir de novo dentro da mira (ação `ARC_ZeroRemeasure`, contexto `ARC_ZeroContext`). Compilação OK, `.rdb` regenerado.
10. **Mira fina também reduz a velocidade máxima da torre** (giro e elevação × `fineAimFactor`). No teste do usuário no BRDM-2 (08/12/2026), Ctrl não mudou nada. Escalar só o mouse não basta: o alvo fica à frente da torre e ela anda sempre na velocidade máxima. Junto veio um diagnóstico só em DEBUG (`turret mode=… fine=… yaw/cmdYaw/aYaw …`, 10 por segundo) para o tremor relatado com Shift. Na BRDM-2 a câmera fica presa ao cano (`MODE_FOLLOW`), um modo ainda não testado nos testes de referência.
11. **`-arcDebug` passa a subir o nível de log para DEBUG** (`ARC_Log.RaiseDefault`). Antes ele só ligava `debugging.enabled`, e as linhas DEBUG das provas S1/S2 não saíam no log.

### Teste parcial do usuário (08/12/2026)

- **LEG-T9 aprovado no K-17:** Ctrl reduz a velocidade e não há tremor.
- **BRDM-2:** com Shift, a câmera tenta acompanhar a mira por um instante e parece tremer. O diagnóstico mostra `mode=2` (Shift, câmera travada) e a torre seguindo o comando sem oscilar, então o problema está no travamento da câmera (`SetLimitAnglesOverride`) dessa torre, não no giro. É comportamento da mira herdada do CLD_RIS e não foi mexido.
- **Zeragem:** o usuário a achou boa em fuzis. O log com debug só registrou uma colimadora 1P63, que não tem degraus (`no zeroing`), e uma nova medida com N. A S1 ainda precisa de uma linha `done` com mira de ferro ou luneta.

### Fechamento (11/12/2026)

**A E10 está fechada.** Base: os logs das duas partidas de 10/12/2026 (`logs_2026-12-10_21-08-40` e `logs_2026-12-10_23-02-19`, ambas com `-arcDebug`) e o teste parcial de 08/12.

**Prova S1 (`R-19`): aprovada, com uma correção.**
- **Item 1:** cada `SetSightsRange(i)` aparece na leitura do quadro seguinte (passos com 16 ms de intervalo).
- **Item 2:** passar do teto não trava. Na AKS-74U o índice 2 repetiu os 500 m do índice 1, e o teto foi marcado.
- **Item 3:** o usuário achou a zeragem boa nos fuzis (08/12).
- **Item 4:** a troca de arma não quebrou nada (AK-74 → RPK-74N → AKS-74U → RPG-7 → AKS-74U).
- **Correção do controlador:** a tabela de degraus nem sempre cresce. Na mira de ferro do AK-74, o índice 0 é o "П" (440 m) e depois vêm 100, 200… 500 m.
  - O controlador parava no primeiro índice com distância maior ou igual ao alvo. Por isso, um alvo a 31 m ou a 119 m recebia 440 m em vez de 100 m (log das 23:11 e das 23:12).
  - Agora ele só para num trecho crescente (`ARC_ZeroTable.RisingAt`: índice > 0 e distância maior que a do anterior), e `Covers` usa o mesmo critério. A escolha continua sendo a distância mais próxima entre todos os índices lidos.
  - Custo: mais um passo (um quadro) quando o alvo fica abaixo do índice 0. Compila ("RESULTADO: OK").
- **Mira em uso:** `weapon.GetSights()` acompanha a mira em uso. Na PGO-7 do RPG-7, a chave mudou com o zoom (FOV 312 → 106). Não foi preciso trocar por `wm.GetCurrentSights()`.
- **Não exercitados:** luneta com degraus (a PGO-7 e a 1P63 não têm degraus e foram ignoradas, como previsto) e lança-granadas acoplado. Ficam para o próximo teste, sem bloquear.

**Vazamento de configuração (`R-22`): mecanismo provado.** Foram 7 `Snapshot taken` e 5 `Snapshot restored` em trocas de corpo e mortes. O modo de combate era sempre `FIRE_AT_WILL`, porque o teste não mudou o modo antes de trocar. O B3 propriamente dito (Coluna + Segurar fogo levados ao novo esquadrão) fica para o próximo teste.

**Prova S2 (`R-23`), comandos novos e lista: sem evidência no log.** O `Formation check` mostra só `Wedge setting=none` nos esquadrões 1, 2, 8 e 22. Também não houve waypoint de curar nem de desvirar, nem comando de modo de combate. Ou seja, os comandos novos da roda não foram usados nessas partidas. O portão da S2 não foi acionado, porque nada reprovou. B1–B5, B7–B9 (nomes, `R-24`) e a escotilha (`R-25`) entram no pedido de teste da Fase 1.2, que já usa a roda (T). Se a S2 reprovar lá, o portão da tabela "Ordem e portões" vale como escrito.

**Erros de script:** nenhum do ARC. As exceções nos logs são do mod JWK do Workshop:
- `JWK_ShouldForceFirstPerson`, cerca de 40 mil por partida;
- `JWK_GameModeSystem.NotifyPlayerControlledEntityChanged`, que só passa pelo nosso `super` em `ARC_Hooks.c:12`.

**Levado ao próximo pedido de teste:** B1–B5, B7–B9, a escotilha (A1 com Ctrl e a roda do mouse), C1 com luneta com degraus e lança-granadas, e C2 com o AK-74 num alvo a cerca de 100 m (confere a correção: deve escolher 100 m, não 440 m).

