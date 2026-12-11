# E7 — Roda de comandos do esquadrão

> **Objetivo:** quando o jogador lidera o esquadrão, a tecla T abre uma roda com 7 comandos. O alvo de cada comando é o ponto no centro da mira, a até 800 m. Funciona a pé e dentro de veículos.
> **Requisitos:** INF-03.
> **Depende de:** E3 (`ARC_Squad`, `ARC_WaypointUtil`), E6 (liderança no TRC-01-T6).
> **Fora da Fase 1:** a frase de confirmação no rádio (ATM-02, Fase 6) é trocada aqui por uma notificação curta, e o controle (gamepad) fica de fora (`D-14`). Em aeronaves, a roda já abre (é a mesma tecla), mas os testes com helicóptero ficam para a Fase 2.

## Arquivos

| Arquivo | Classe | Conteúdo |
|---|---|---|
| `Player/ARC_AimPoint.c` | `ARC_AimPoint`, `ARC_AimResult` | Ponto e entidade no centro da mira |
| `UI/ARC_CommandWheelPage.c` | `ARC_CommandWheelPage : ARC_Page` | A roda |
| `UI/ARC_WorldMarker.c` | `ARC_WorldMarker` | Marcador temporário no mundo, no ponto do comando |
| `Player/ARC_SquadCommandModule.c` | `ARC_SquadCommandModule : ARC_Module` (ID `INF`, tick 0,1 s) | Execução e manutenção dos comandos |
| `Input/ARC_Input.c` | (alteração) | `OnCommandWheel()` |

---

## INF-03-T1 — Ponto de mira (`ARC_AimPoint`)

```c
class ARC_AimResult
{
	bool m_bHit;            // o tracado acertou algo dentro do alcance
	vector m_vPos;          // ponto do alvo (no chao quando nao acertou)
	IEntity m_HitEntity;    // entidade raiz acertada (ou null)
	IEntity m_Vehicle;      // veiculo acertado (raiz com SCR_BaseCompartmentManagerComponent) ou null
	float m_fDistance;      // distancia da camera ao ponto
}

class ARC_AimPoint
{
	static ARC_AimResult Compute(float maxRange) { ... }
}
```

Algoritmo de `Compute`:

1. `vector cam[4]; world.GetCurrentCamera(cam);` início = `cam[3]`, fim = `cam[3] + cam[2] * maxRange`.
2. Cópia do padrão provado do `CLD_RIS` (`CLD_RIS.c:1075-1099`): `array<IEntity> exclude = {}` com o corpo do jogador e, se `CompartmentAccessComponent.GetVehicleIn(corpo)` não for nulo, o **veículo** dele (para mirar através da própria cabine). `TraceParam tp = new TraceParam(); tp.Start = início; tp.End = fim; tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN; tp.ExcludeArray = exclude;`. Sem `LayerMask` (padrão).
3. `float f = world.TraceMove(tp, null);`
   - `f < 1`: `m_bHit = true`, `m_vPos = início + (fim - início) * f`. Raiz = `tp.TraceEnt` subindo por `GetParent()` até o topo. Se a raiz tem `SCR_BaseCompartmentManagerComponent`, `m_Vehicle = raiz`.
   - `f >= 1` (céu ou longe demais): `m_bHit = false`, `m_vPos = fim` com `y = GetSurfaceY(x, z)`.
4. `m_fDistance = vector.Distance(cam[3], m_vPos)`.

O ponto é calculado **no momento em que T é apertado**, antes de abrir a roda, e guardado na página: a câmera não muda enquanto a roda está aberta.

## INF-03-T2 — A roda (`ARC_CommandWheelPage`)

### Abertura (`ARC_Input.OnCommandWheel`)

1. Nada acontece se alguma página estiver aberta, se houver posse pendente ou se o jogador não tem corpo vivo.
2. Esquadrão = `director.FindSquadOf(corpo)`. Se for nulo, ou se `!m_bPlayerLeads`: `core.GetNotify().Show(ARC_Loc.T("cmd.not_leader"))` e sair.
3. Se o esquadrão não tem nenhum membro vivo além do jogador: `core.GetNotify().Show(ARC_Loc.T("cmd.no_members"))` e sair.
4. `aim = ARC_AimPoint.Compute(cfg.command.maxRange)` e `ARC_PanelMenu.OpenWithPage(new ARC_CommandWheelPage(squad, aim))`.

### Layout (por código, centrado na tela, **sem fundo de tela cheia** para o jogo continuar visível)

- 7 botões (`MakeButton`, 190 × 48 px, fonte 20) dispostos num círculo de raio 170 px em volta do centro da tela. Ângulo do botão `i` = `-90° + i × (360° / 7)`, começando no topo e seguindo em sentido horário. Ordem: Seguir, Segurar posição, Atacar ali, Suprimir ali, Entrar no veículo, Sair do veículo, Reagrupar.
- No centro, um retângulo de 260 × 70 px com o **resumo do alvo** (fonte 18):
  - acertou veículo: `cmd.target_vehicle` (`Veículo — %1 m`);
  - acertou outra coisa: `cmd.target_point` (`Ponto — %1 m`);
  - não acertou: `cmd.target_far` (`Fora de alcance — usando %1 m`).
- Abaixo do círculo, a dica `cmd.keys_hint` (fonte 16).
- Botões **indisponíveis** ficam com a cor `COLOR_TEXT_DIM` e não executam:
  - "Entrar no veículo": indisponível se não há veículo-alvo (T4, comando 5);
  - "Sair do veículo": indisponível se nenhum membro está em veículo.

### Seleção por direção (`D-14`: prepara o controle para a Fase 3)

A roda seleciona pela **direção** em relação ao centro, e não pelo botão sob o cursor. Assim, acrescentar o controle na Fase 3 é só ligar o analógico direito à mesma função. Na Fase 1 não há nenhuma ligação de controle.

Função pura, no mesmo arquivo da página:

```c
class ARC_Wheel
{
	//! Indice do setor (0..count-1) para o vetor (dx, dy) em pixels de tela, com y para baixo.
	//! Setor i centrado no angulo -90 + i * 360/count graus (0 = topo, sentido horario), mesma geometria dos botoes.
	//! Retorna -1 se o vetor for menor que deadZone (nada muda a selecao).
	static int IndexFromAngle(float dx, float dy, int count, float deadZone)
	{
		if (dx * dx + dy * dy < deadZone * deadZone)
			return -1;
		float step = 360.0 / count;                       // float: 360 / count seria divisao inteira
		float deg = Math.Atan2(dy, dx) * Math.RAD2DEG;    // -180..180, 0 = direita, 90 = baixo
		float rel = deg + 90 + step * 0.5;                // 0 passa a ser o inicio do setor 0
		while (rel < 0)
			rel += 360;
		while (rel >= 360)
			rel -= 360;
		int idx = Math.Floor(rel / step);
		if (idx >= count)
			idx = count - 1;
		return idx;
	}
}
```

> `Math.Atan2(float y, float x)`, `Math.RAD2DEG` e `Math.Floor(float)` foram conferidos na documentação local (`EnfusionScriptAPI`, `interfaceMath`) em 06/12/2026. Teste de mesa obrigatório (log, com `debug.enabled`, ao abrir a roda pela primeira vez): `(0,-100)` → 0 (topo); `(100,0)` → 2; `(0,100)` → 3 ou 4 (fronteira); `(-100,0)` → 5; `(10,10)` → -1.

### Controles

- **Mouse:** a cada quadro, `dx, dy` = posição do cursor menos o centro da tela; `i = ARC_Wheel.IndexFromAngle(dx, dy, 7, 40)`. Se `i >= 0`, a seleção passa a `i` (destaque `COLOR_BUTTON_HL`). O clique esquerdo em qualquer lugar executa o comando selecionado e fecha a roda. Fora da zona morta de 40 px não é preciso estar sobre o botão.
- **Teclado:** esquerda/direita giram a seleção; Enter executa; Backspace fecha sem comando.
- Executar um botão indisponível não faz nada (a roda continua aberta).
- A seleção inicial é o último comando usado na sessão (guardado num `static int` da página).
- O código só lê ações de entrada nomeadas (nada de tecla fixa), como no resto do mod.

## INF-03-T3 — Módulo de comandos (`ARC_SquadCommandModule`)

- Dependência: ESC (sem esquadrões não há o que comandar). Se o ESC estiver desligado, o INF é desligado com a mensagem padrão de dependência (E0).
- Estado por esquadrão comandado (só um: o do jogador):

```c
enum ARC_ECommand
{
	NONE,
	FOLLOW,
	HOLD,
	ATTACK,
	SUPPRESS,
	GET_IN,
	GET_OUT,
	REGROUP
}

// campos do modulo
protected ARC_Squad m_Squad;            // esquadrao do jogador, se ele lidera
protected ARC_ECommand m_eCommand = ARC_ECommand.NONE;
protected float m_fCommandTime;
protected vector m_vCommandPos;
protected IEntity m_CommandVehicle;
protected vector m_vLastFollowPos;      // posicao do jogador na ultima ordem de seguir
protected float m_fPlayerStillSince;    // instante em que o jogador parou
protected bool m_bFollowHolding;        // seguir: o esquadrao esta abrigado (jogador parado)
```

- `IssueDefaultFollow(ARC_Squad s)` (chamado pela E6): `m_Squad = s` e `Execute(ARC_ECommand.FOLLOW, aim nulo)`.
- Assina `m_OnPlayerBodyChanged` e `m_OnPlayerKilled`: se o jogador deixou de liderar `m_Squad`, `m_Squad = null` e `m_eCommand = NONE` (o diretor reassume o esquadrão, porque a ordem dele volta para `NONE` na E6).
- `void Execute(ARC_ECommand c, ARC_AimResult aim)`: aplica o comando (T4), grava `m_eCommand`, `m_fCommandTime = Now()`, `m_vCommandPos`; chama a confirmação (T5).

## INF-03-T4 — Comandos

Todos os waypoints são criados com `ARC_WaypointUtil` (E3), com `playerPriority = true` (prioridade de ordem do jogador, como no `CLD_RIS`). `Assign` sempre apaga os waypoints anteriores do esquadrão.

| # | Comando | Implementação | Manutenção no tick |
|---|---|---|---|
| 1 | **Seguir** | `ARC_WaypointUtil.Assign(WP_MOVE, PontoAtrás(), followCompletionRadius)`, com `PontoAtrás()` = posição do jogador − (direção do olhar no plano XZ) × 8 m, no chão. `m_vLastFollowPos = posição do jogador`, `m_bFollowHolding = false` | A cada 1 s: se o jogador se afastou mais de 10 m de `m_vLastFollowPos`, repetir a ordem de mover (e `m_bFollowHolding = false`, `m_fPlayerStillSince = Now()`). Se o jogador andou menos de 1 m em 4 s e `!m_bFollowHolding`: `Assign(WP_DEFEND, posição do jogador, holdRadius)` e `m_bFollowHolding = true` (abrigam-se quando ele para). **Jogador em veículo:** mesma lógica, com a posição do veículo |
| 2 | **Segurar posição** | `Assign(WP_DEFEND, Centróide(), holdRadius)`, com `Centróide()` = média das posições dos membros vivos, exceto o jogador | Nenhuma |
| 3 | **Atacar ali** | `Assign(WP_SEARCH_DESTROY, aim.m_vPos, attackRadius)` | Quando o grupo não tem mais waypoint atual (chegou e limpou): voltar para **Seguir** |
| 4 | **Suprimir ali** | `Assign(WP_SUPPRESS, aim.m_vPos, attackRadius)`. Se `SCR_TimedWaypoint.Cast(wp)` não for nulo, `SetHoldingTime(suppressDurationSec)`. Se o waypoint não puder ser criado (prefab ou classe ausente), registrar `Warn` uma vez e cair em **Atacar ali** | Passados `suppressDurationSec` (15 s): `Assign(WP_DEFEND, Centróide(), holdRadius)` (ficam na posição de onde suprimiram) e `m_eCommand = HOLD` |
| 5 | **Entrar no veículo** | Veículo-alvo = `aim.m_Vehicle` se não nulo **e** a menos de 150 m do jogador; senão, o veículo em que o jogador está; senão, indisponível. Waypoint `WP_GET_IN_SELECTED` na posição do veículo, raio 10: `SCR_BoardingEntityWaypoint bw = SCR_BoardingEntityWaypoint.Cast(wp); if (bw) bw.SetEntity(veículo);`. Se o cast falhar, usar `WP_GET_IN_NEAREST` na posição do veículo, raio 10. `m_CommandVehicle = veículo` | Depois de 45 s: cada membro que não está em veículo e está a menos de 60 m de `m_CommandVehicle` entra direto com `SCR_CompartmentAccessComponent.MoveInVehicle(veículo, ECompartmentType.CARGO)`; se retornar `false`, tentar `ECompartmentType.TURRET`. Isso cobre a IA que não acha caminho até a porta. Depois disso, `m_eCommand = HOLD`, sem novo waypoint |
| 6 | **Sair do veículo** | `Assign(WP_GET_OUT, Centróide(), 15)` e `Append(WP_DEFEND, Centróide(), holdRadius)` (assumem posição defensiva) | Nenhuma |
| 7 | **Reagrupar** | `Assign(WP_FORCED_MOVE, posição do jogador, regroupRadius)`. O ForcedMove faz a IA ignorar alvos secundários | A cada 2 s, se o jogador se moveu mais de 15 m, repetir com a nova posição. Quando o centróide estiver a menos de `regroupRadius + 10` m do jogador, ou depois de 60 s: **Seguir** |

**Regra de veículo do jogador (INF-03: "funciona dentro de veículos"):** a roda abre e os comandos 1–7 funcionam igual com o jogador embarcado. O ponto de mira exclui o veículo do jogador (T1). "Entrar no veículo" sem mirar num veículo usa o veículo do jogador.

**Seguir pelo waypoint de seguir (opcional):** `AIWaypoint_Follow` pode ser um `SCR_EntityWaypoint` (`SetEntity`). **Não usar** na Fase 1: o laço de mover/defender acima é previsível e usa APIs já provadas no `CLD_RIS`. Uma troca futura só acontece com teste comparativo.

## INF-03-T5 — Confirmação e marcador

- Confirmação (substitui ATM-02 na Fase 1): `core.GetNotify().Show(string.Format(ARC_Loc.T("cmd.ack_<comando>"), Math.Round(distância)))` (as chaves sem `%1` ignoram o argumento). Exemplo: `Esquadrão: atacando ali (230 m)`.
- Marcador no mundo (`ARC_WorldMarker`): nos comandos 3, 4 e 7 (e 5 com o veículo), mostrar por 4 s um texto `◆` (fonte 28, `COLOR_FRIENDLY`) e a distância (fonte 16) no ponto do comando. A cada quadro (chamado por `ARC_Input.Update`), projetar com `GetGame().GetWorkspace().ProjWorldToScreen(pos, world)` e posicionar com `FrameSlot.SetPos`; esconder se `s[2] <= 0` (atrás da câmera). Raiz própria `ARC_UiKit.MakeRootFrame(9500)` (camada do HUD do mod, `01-arquitetura.md`), criada no primeiro uso. Só existe um marcador por vez: um novo substitui o anterior.

## INF-03-T6 — Corpo do jogador no grupo de IA (risco `R-11`, verificação obrigatória)

O corpo assumido pelo jogador continua membro do `SCR_AIGroup` do esquadrão. Isso precisa ser verificado no jogo, porque o grupo pode se comportar mal com um membro não controlado por IA, principalmente se ele for o **líder** do grupo (por exemplo, esperar o líder ou ignorar waypoints).

Teste do agente (teste 8 abaixo):

1. Jogador assume o líder. Dar "Atacar ali" a 150 m. Os outros membros devem ir até lá **sem o jogador sair do lugar**.
2. Se não forem (ficam parados perto do jogador): aplicar o **plano B**. Na posse (`m_OnPlayerBodyChanged`), remover o corpo do grupo de IA: `AIControlComponent ai = ...; AIAgent agent = ai.GetControlAIAgent(); if (agent) squad.m_Group.RemoveAgent(agent);` (conferir `GetControlAIAgent` na documentação local). O corpo continua em `squad.m_aMembers` (o diretor ainda o conta). Ao sair do corpo (troca de corpo ou morte), se ele estiver vivo, devolvê-lo ao grupo com `AddAIEntityToGroup`.
3. Registrar o resultado em "Registro de implementação" e em `02-decisoes-riscos-questoes.md` (`R-11`).

## Chaves de localização (E7)

| Chave | pt_br | en |
|---|---|---|
| `cmd.follow` | `Seguir` | `Follow` |
| `cmd.hold` | `Segurar posição` | `Hold position` |
| `cmd.attack` | `Atacar ali` | `Attack there` |
| `cmd.suppress` | `Suprimir ali` | `Suppress there` |
| `cmd.get_in` | `Entrar no veículo` | `Get in vehicle` |
| `cmd.get_out` | `Sair do veículo` | `Get out` |
| `cmd.regroup` | `Reagrupar` | `Regroup` |
| `cmd.target_vehicle` | `Veículo — %1 m` | `Vehicle — %1 m` |
| `cmd.target_point` | `Ponto — %1 m` | `Point — %1 m` |
| `cmd.target_far` | `Fora de alcance — usando %1 m` | `Out of range — using %1 m` |
| `cmd.keys_hint` | `Clique ou setas + Enter · Backspace: cancelar` | `Click or arrows + Enter · Backspace: cancel` |
| `cmd.not_leader` | `Você não lidera este esquadrão.` | `You are not leading this squad.` |
| `cmd.no_members` | `Seu esquadrão não tem mais soldados.` | `Your squad has no soldiers left.` |
| `cmd.ack_follow` | `Esquadrão: seguindo você.` | `Squad: following you.` |
| `cmd.ack_hold` | `Esquadrão: segurando posição.` | `Squad: holding position.` |
| `cmd.ack_attack` | `Esquadrão: atacando ali (%1 m).` | `Squad: attacking there (%1 m).` |
| `cmd.ack_suppress` | `Esquadrão: suprimindo ali (%1 m).` | `Squad: suppressing there (%1 m).` |
| `cmd.ack_get_in` | `Esquadrão: embarcando.` | `Squad: getting in.` |
| `cmd.ack_get_out` | `Esquadrão: desembarcando.` | `Squad: getting out.` |
| `cmd.ack_regroup` | `Esquadrão: reagrupando em você.` | `Squad: regrouping on you.` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Seguir | Andar 200 m: o esquadrão acompanha em formação solta; ao parar 4 s, eles se espalham e abrigam perto do jogador |
| 2 | Segurar | Os soldados ficam onde estão e atiram nos inimigos que aparecem; não seguem o jogador |
| 3 | Atacar ali | Mirar um ponto a 300 m: o esquadrão avança até lá lutando; ao terminar, volta a seguir |
| 4 | Suprimir ali | Mirar uma linha de árvores a 200 m: fogo contínuo por ~15 s; depois ficam na posição |
| 5 | Entrar e sair | Mirar um caminhão vazio a 50 m e mandar entrar: embarcam (no máximo 45 s, depois disso entram direto); "Sair do veículo" com todos embarcados: desembarcam e se espalham em defesa |
| 6 | Reagrupar | Com o esquadrão a 150 m em combate: voltam correndo até perto do jogador e depois passam a seguir |
| 7 | Em veículo | O jogador dirige um veículo com o esquadrão a pé: a roda abre, "Atacar ali" mira através do para-brisa e funciona; "Entrar no veículo" sem mirar num veículo os embarca no veículo do jogador |
| 8 | Jogador no grupo (INF-03-T6) | Conforme INF-03-T6; resultado registrado. Também: alcance de 800 m (mirar a 1000 m mostra `Fora de alcance — usando 800 m`), e "não lidera" (`alwaysLeadOnTakeover = false`, assumir um não líder: a tecla T mostra `cmd.not_leader`) |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 51–59).

- `Player/ARC_AimPoint.c`, `UI/ARC_CommandWheelPage.c` (com `ARC_Wheel` e o teste de mesa no log, nível Debug, na primeira abertura), `UI/ARC_WorldMarker.c` e `Command/ARC_SquadCommandModule.c` (o arquivo já estava em `Command/`, não em `Player/` como diz a tabela).
- `ARC_Input.OnCommandWheel` abre a roda; o marcador é atualizado a cada quadro pelo `ARC_Input.Update`.
- Plano B do INF-03-T6: **implementado; ligado por padrão desde 07/12/2026** (`D-52`), porque no teste do usuário "Atacar" não foi obedecido com o jogador no grupo (`R-11`). Antes estava desligado. Reteste do usuário em 08/12/2026: "Atacar" funcionou. Liga com `command.playerOutsideAIGroup = true` no `config.json` ou com `-arcGroupPlanB` na linha de comando. O resultado do teste do passo 54 decide se vira o padrão (R-11).
- Classes reais dos waypoints de supressão e de embarque: o log registra a de supressão (`Suppress waypoint class`, nível Debug). Pendente do teste.

### Desvios

1. **Clique em qualquer lugar:** feito com um botão transparente de tela cheia atrás dos 7 botões da roda, porque o kit de UI só recebe cliques por botão.
2. **Seleção pelo cursor** em pixels reais (`WidgetManager.GetMousePos`), com a zona morta de 40 px escalada pelo DPI.
3. **Marcador** com o tempo do mundo (`ARC_Util.Now`) em vez do `dt` do quadro.
4. **Planejador do diretor (E4):** pulava qualquer esquadrão com o jogador; agora pula só o liderado por ele (`PLAYER_COMMAND` ou `m_bPlayerLeads`). Sem isso, com `alwaysLeadOnTakeover = false`, o esquadrão do jogador ficaria sem ordens, ao contrário do TRC-01-T6.
5. **Atacar ali** volta para Seguir só depois de 3 s, para o grupo ter tempo de receber o waypoint antes do teste "sem waypoint atual".
6. Novo campo de config `command.playerOutsideAIGroup` (padrão `false`; `true` desde 07/12/2026, `D-52`).

