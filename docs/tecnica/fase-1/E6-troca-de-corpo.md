# E6 — Troca de corpo ao morrer

> **Objetivo:** ao morrer, o jogador escolhe um aliado elegível num plano tático (ou a troca é automática) e assume esse soldado em até 2 s. Sem aliados elegíveis, chega um esquadrão de reforço em 10 s.
> **Requisitos:** TRC-01, TRC-03, TRC-04, TRC-05.
> **Depende de:** E0 (serviço de posse, método decidido no teste 8), E3–E5.

## Arquivos

- `Player/ARC_BodySwapModule.c`: estado da troca, elegibilidade, reforço.
- `UI/ARC_SwapPage.c`: tela de troca (plano tático).
- `Core/ARC_Core.c`: `HandlePlayerKilled` repassa ao módulo TRC; se o TRC estiver desligado, aplica o renascimento mínimo (TRC-01-T5).
- `Content/ARC_ContentCatalog.c`: `ARC_ERole ClassifyPrefab(ResourceName prefab)` público (reaproveita CAT-T1) e `string RoleLocKey(ARC_ERole r)`.

---

## TRC-01-T1 — Estado do módulo

```c
enum ARC_ESwapState
{
	ALIVE,            // jogador num corpo vivo
	DEAD_DELAY,       // morreu; esperando openDelaySec
	CHOOSING,         // tela de troca aberta
	WAITING_REINFORCE,// sem elegiveis; contagem regressiva (TRC-05)
	POSSESSING        // posse pedida, aguardando conclusao
}
```

Campos: `m_eState`, `m_fStateTime` (instante de entrada no estado), `m_vDeathPos`, `m_bLastThirdPerson`, `m_fSelectTime` (instante da escolha, para medir os 2 s), `ref array<IEntity> m_aCandidates`.

**Tick (0,25 s):**

| Estado | Ação |
|---|---|
| `ALIVE` | Atualizar `m_bLastThirdPerson = ARC_PossessionService.IsThirdPerson(corpo atual)` |
| `DEAD_DELAY` | Quando `Now() - m_fStateTime >= cfg.swap.openDelaySec`: `RefreshCandidates()`. Se houver candidatos: com `settings.assists.autoSwap`, `SwapTo(NearestTo(m_vDeathPos))`; senão, abrir `ARC_SwapPage` e ir para `CHOOSING`. Sem candidatos: `StartReinforce()` |
| `CHOOSING` | `RefreshCandidates()` a cada 1 s (a página relê a lista). Se a lista esvaziar, `StartReinforce()` (a página mostra a contagem) |
| `WAITING_REINFORCE` | `RefreshCandidates()` a cada 1 s: se surgir um candidato, voltar ao fluxo de `DEAD_DELAY` (troca automática ou `CHOOSING`). Quando `Now() - m_fStateTime >= noAlliesWaitSec`: `SpawnReinforcementAndPossess()` (TRC-05-T2) |
| `POSSESSING` | Nada: espera `m_OnPlayerBodyChanged`. Se o serviço de posse terminar por tempo limite (sem evento depois de `possession.timeoutSec + 1`), voltar para `DEAD_DELAY` (nova tentativa, com outro candidato) |

## TRC-01-T2 — Morte do jogador

`ARC_Core.HandlePlayerKilled(data)` → `ARC_BodySwapModule.OnPlayerKilled(data.GetVictimEntity())`:

1. Ignorar se a vítima não for o corpo atual do jogador.
2. `m_vDeathPos = vítima.GetOrigin()`; disparar `m_OnPlayerKilled.Invoke(vítima, data.GetKillerEntity(), esquadrãoDaVítima)`.
3. No esquadrão da vítima: se `m_eOrder == PLAYER_COMMAND`, passar para `NONE` (o diretor replaneja e o esquadrão segue lutando); `m_bPlayerLeads = false`.
4. Estado `DEAD_DELAY`.
5. O corpo deixado é tratado no TRC-04-T1.

## TRC-03-T1 — Elegibilidade (`RefreshCandidates`)

Um soldado é elegível se **todas** as condições valem:

1. pertence a um `ARC_Squad` da facção do jogador (`setup.playerFaction`);
2. está vivo e **não caído**: `GetCharacterController().GetLifeState() == ECharacterLifeState.ALIVE`;
3. não é o corpo morto atual;
4. **nenhum inimigo visível para ele** a menos de `cfg.swap.minEnemyDistance` (30 m):
   - **caminho principal:** `PerceptionComponent perc = PerceptionComponent.Cast(ch.FindComponent(PerceptionComponent));` → `perc.GetTargetsList(targets, ETargetCategory.ENEMY)` → inelegível se algum alvo tem `GetTimeSinceSeen() < 3` e a entidade do alvo está a menos de 30 m;
   - **plano B** (sem `PerceptionComponent`): inelegível se algum soldado vivo de esquadrão inimigo está a menos de 30 m **e** um traçado de linha olho a olho (+1,6 m) está livre. No máximo 20 traçados por atualização; acima disso, considerar inelegível.

## TRC-03-T2 — Tripulação de veículos

A **tripulação de veículos** é elegível (TRC-03): o jogador assume o assento que o soldado ocupa. A posse de um personagem sentado o mantém no assento (conferir no teste 4; se não mantiver, registrar).

## TRC-03-T3 — Ordem da lista

Ordenar `m_aCandidates` pela distância a `m_vDeathPos`.

## TRC-04-T1 — Corpo deixado

O corpo anterior fica no mundo e segue as regras normais de limpeza (ESC-03-T6). Não é preciso código novo: o `RefreshSquads` do diretor registra no cleanup os membros mortos, e o `HandleControllableDestroyed` registra corpos fora dos esquadrões. Esta tarefa é só verificar (teste 5) que o corpo do jogador não é apagado na hora nem na frente dele. A IA do corpo anterior vivo (troca voluntária, Fase 4) não se aplica na Fase 1.

## TRC-01-T3 — Tela de troca (`ARC_SwapPage`, `D-10`)

Página em tela cheia dentro do `ARC_PanelMenu`.

**Plano tático (à esquerda, quadrado de 640 × 640 px, centrado verticalmente, a 60 px da borda esquerda):**

- Fundo `MakeRect` escuro.
- Cada setor da grade como um quadrado (`MakeRect`) na posição mapeada, com lado = `cellSize × escala - 2 px`. Cor: facção do jogador `COLOR_FRIENDLY` com alfa 0x50, inimiga `COLOR_ENEMY` com alfa 0x50, disputado `COLOR_WARN` com alfa 0x50. **Nenhum inimigo é mostrado** (só setores).
- Mapeamento mundo → plano, com norte para cima: `px = (x - (cx - R)) / (2R) × 640`; `py = ((cz + R) - z) / (2R) × 640`.
- Local da morte: texto `X` vermelho (fonte 24) centrado em `m_vDeathPos`.
- Cada candidato: botão pequeno (`MakeButton`, 18 × 18 px) com o número dele (1, 2, 3...). O selecionado fica com 26 × 26 px e cor `COLOR_BUTTON_HL`.
- Posição do jogador vivo não existe (está morto).

**Lista (à direita, 480 px de largura):**

- Título `swap.title`; subtítulo `swap.subtitle`.
- Até 12 linhas, uma por candidato: `"<n>. <função> — <distância> m — <swap.squad> <id><swap.in_vehicle se embarcado>"`. Função por `ClassifyPrefab(ch.GetPrefabData().GetPrefabName())` (padrão do `CLD_RIS` para obter o prefab). Distância até o local da morte.
- Botões `swap.take` (assumir o selecionado) e `swap.nearest_front` (atalho).
- Dica de teclas: `swap.keys_hint`.
- Na espera de reforço, a lista dá lugar ao texto `swap.reinforce_countdown` com os segundos restantes, atualizado a cada quadro.

**Controles:**

- cima/baixo ou clique numa linha ou num ponto do plano: seleciona;
- Enter ou `swap.take`: `module.SwapTo(selecionado)`;
- Espaço ou `swap.nearest_front` (TRC-01): `module.SwapTo(NearestToFront())`, o candidato com menor `grid.DistanceToFront(posição)`;
- Backspace: **não fecha** (o jogador está morto); mostra `swap.cannot_close` por 2 s.

A página relê `module.GetCandidates()` a cada 1 s e reconstrói só a parte dinâmica (pontos e linhas), mantendo a seleção pelo mesmo personagem se ele continuar na lista.

## TRC-01-T4 — Executar a troca (`SwapTo(IEntity target)`)

1. Revalidar a elegibilidade do alvo. Se não for mais elegível: `core.GetNotify().Show(ARC_Loc.T("swap.no_longer_eligible"))`, `RefreshCandidates()` e voltar.
2. `m_fSelectTime = Now()`; fechar a página; estado `POSSESSING`.
3. `possession.Possess(target)`. Se retornar `false`: notificar `core.possess_failed` e voltar para `DEAD_DELAY`.
4. Em `m_OnPlayerBodyChanged(old, new)` (ver T6): `ARC_PossessionService.SetThirdPerson(new, m_bLastThirdPerson)` (a câmera volta ao modo de antes da morte, critério de TRC-01); registrar `Info("TRC", "Swap took <s> s")` com `Now() - m_fSelectTime` (meta: ≤ `cfg.swap.transitionTargetSec`, 2 s); estado `ALIVE`.

## TRC-01-T5 — TRC desligado

Se o módulo TRC estiver desligado, `ARC_Core.HandlePlayerKilled` aplica um renascimento mínimo: 5 s depois, `director.CreatePlayerSquad()` (se o ESC estiver ligado) e posse do líder. Sem ESC, um fuzileiro da facção do jogador no `ARC_StagingPoint`. Sem tela.

## TRC-01-T6 — Esquadrão do jogador e liderança (vale para qualquer posse)

O módulo TRC assina `m_OnPlayerBodyChanged(old, new)`:

1. Achar o esquadrão de `new` (`director.FindSquadOf(new)`). No esquadrão anterior (se diferente), `m_bPlayerSquad = false`, `m_bPlayerLeads = false` e, se a ordem era `PLAYER_COMMAND`, `NONE`.
2. No novo esquadrão: `m_bPlayerSquad = true`. O jogador **lidera** se `cfg.swap.alwaysLeadOnTakeover` **ou** se `new` era o líder do grupo (`m_Group.GetLeaderEntity() == new` antes da posse; guardar essa informação em `SwapTo`). Se lidera e o módulo INF está ligado: `m_bPlayerLeads = true`, `m_eOrder = PLAYER_COMMAND` e `ARC_SquadCommandModule.IssueDefaultFollow(squad)` (E7: comando Seguir). Se o INF estiver desligado: o jogador não lidera (`m_bPlayerLeads = false`) e o diretor continua dando ordens.
3. Se `new` não pertence a nenhum esquadrão (corpo de preparação), nada.

## TRC-05-T1 — Sem aliados elegíveis (`StartReinforce`)

- Estado `WAITING_REINFORCE`. Se a tela de troca não estiver aberta (troca automática), mostrar `core.GetNotify().Show(string.Format(ARC_Loc.T("swap.reinforce_countdown"), segundos))` uma vez ao entrar no estado.

## TRC-05-T2 — `SpawnReinforcementAndPossess()`

O teto é rígido e não tem exceção (`D-34`, que substitui a antiga `D-30`). Campo novo no módulo: `protected int m_iReinforceAttempts;`, zerado em `StartReinforce()`.

1. **Liberar vaga, numa ordem única.** `need = squadSizeMin`.
   - (a) Se `director.AllowedSquadSize(playerFaction, need, true) == 0`: `director.FreeBudgetFor(need)` (regra da `D-22`: esquadrão inteiro, a 1000 m ou mais e fora da visão).
   - (b) Se ainda for `0`: `director.FreeBudgetFor(need, true)`. Esse passo só relaxa a distância, nunca a condição "fora da visão".
   - Não há terceiro passo.
2. Se depois disso `AllowedSquadSize(playerFaction, need, true)` ainda for `0`: **não criar ninguém.** `m_iReinforceAttempts++`. Permanecer em `WAITING_REINFORCE` e tentar de novo em `cfg.swap.reinforceRetrySec` (2 s): ajustar `m_fStateTime = Now() - noAlliesWaitSec + reinforceRetrySec`.
   - Na primeira tentativa sem vaga (`m_iReinforceAttempts == 1`): `core.GetNotify().Show(ARC_Loc.T("swap.reinforce_delayed"))`. Se a `ARC_SwapPage` estiver aberta, o texto da contagem dá lugar ao mesmo `swap.reinforce_delayed`.
   - Nesse intervalo, o jogador continua vendo exatamente o que via durante a contagem: a `ARC_SwapPage`, ou, na troca automática, a mesma vista de morte do estado `DEAD_DELAY`. Nada muda além do texto.
   - Log: `Warn("TRC", "Reinforcement waiting for budget: attempt <n>, alive <total>/<cap>")` na tentativa 1 e depois a cada 5 tentativas.
   - Se um aliado se tornar elegível durante a espera (a lista é relida a cada 1 s, como no `CHOOSING`), a espera acaba e vale a troca normal.
3. Com vaga: `ARC_Squad sq = director.CreatePlayerSquad()` (E5; usa `forPlayerSquad = true`). Se retornar `null`, tratar como o passo 2. Se não, `possession.Possess(sq.GetLeader())` e ir para `POSSESSING`. Log: `Info("TRC", "Reinforcement after <s> s, <n> attempts")`.
4. Falha ao criar (a fábrica falha com vaga disponível): `Warn` e nova tentativa em 5 s (permanece em `WAITING_REINFORCE`, com `m_fStateTime` ajustado).

> O pior caso de espera é uma segunda morte logo depois de um reforço, com a reserva consumida e nenhum esquadrão oculto para apagar. Registre no "Registro de implementação" o maior tempo de espera visto nos testes (linha `Reinforcement after`). Se passar de 10 s com frequência no P1 da E9, suba `director.reinforcementReserveSquads` para 2. Não volte a permitir excesso sobre o teto.

## Chaves de localização (E6)

| Chave | pt_br | en |
|---|---|---|
| `swap.title` | `Você caiu` | `You are down` |
| `swap.subtitle` | `Escolha um soldado aliado para assumir` | `Choose a friendly soldier to take over` |
| `swap.squad` | `Esq.` | `Sqd.` |
| `swap.in_vehicle` | ` — em veículo` | ` — in vehicle` |
| `swap.take` | `Assumir` | `Take over` |
| `swap.nearest_front` | `Mais próximo da frente` | `Nearest to the front` |
| `swap.keys_hint` | `Setas: escolher · Enter: assumir · Espaço: mais próximo da frente` | `Arrows: select · Enter: take over · Space: nearest to the front` |
| `swap.reinforce_countdown` | `Nenhum aliado disponível. Reforços em %1 s.` | `No allies available. Reinforcements in %1 s.` |
| `swap.reinforce_delayed` | `Reforços a caminho. Aguardando uma posição segura.` | `Reinforcements inbound. Waiting for a safe position.` |
| `swap.cannot_close` | `Escolha um soldado para continuar.` | `Choose a soldier to continue.` |
| `swap.no_longer_eligible` | `Esse soldado não está mais disponível.` | `That soldier is no longer available.` |
| `role.leader` / `role.rifleman` / `role.mg` / `role.at` / `role.medic` / `role.other` | `Líder` / `Fuzileiro` / `Metralhador` / `Antitanque` / `Médico` / `Soldado` | `Leader` / `Rifleman` / `Machine gunner` / `Anti-tank` / `Medic` / `Soldier` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Troca manual (critério de TRC-01) | Morrer com 5 ou mais aliados elegíveis: a tela abre em ~1,5 s com setores coloridos e os aliados numerados; escolher um: controle em **até 2 s** (log `Swap took`), com a câmera no mesmo modo (primeira ou terceira pessoa) de antes da morte |
| 2 | Atalho da frente | Na tela, Espaço: o jogador assume o candidato mais perto da linha de frente |
| 3 | Troca automática | Ligar `autoSwap` (em `settings.json` até a E8 existir): ao morrer, sem tela, o jogador assume o aliado elegível mais perto do local da morte |
| 4 | Elegibilidade e veículo | Aliados em combate com inimigos visíveis a menos de 30 m não aparecem na lista; um tripulante de veículo aparece e, ao ser assumido, o jogador fica no assento dele |
| 5 | Corpo deixado (TRC-04) | O corpo anterior fica no chão e some pelas regras da limpeza (fora da visão, depois do tempo) |
| 6 | Sem aliados (TRC-05) | Com `intensity` baixa, matar aliados até não restar nenhum elegível e morrer: contagem de 10 s na tela; depois, o jogador assume o líder de um esquadrão novo no setor aliado mais perto da frente |
| 7 | Liderança | Ao assumir um não líder com `alwaysLeadOnTakeover = true`: o esquadrão passa a seguir o jogador (E7); com `false`: o esquadrão segue as ordens do diretor |
| 8 | Teto rígido no reforço (`D-34`) | Intensidade baixa (teto 30). Matar aliados até não restar nenhum elegível e morrer; logo depois do reforço, morrer de novo com o esquadrão novo inteiro morto. Pelo log (Num6 e linhas `Reinforcement`), `TotalAlive` nunca passa de 30; se não houver vaga, aparece `swap.reinforce_delayed` e o reforço chega quando houver |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 44–50).

- `Player/ARC_BodySwapModule.c` (estados, elegibilidade com percepção e plano B, troca, liderança, reforço) e `UI/ARC_SwapPage.c`.
- `ARC_Core.HandlePlayerKilled` repassa ao TRC; sem TRC, `MinimalRespawn` em 5 s (T5). Getters `GetBodySwap()` e `GetCommand()`.
- `ARC_ContentCatalog.ClassifyPrefab` (procura nas listas do catálogo; se não achar, regras por nome) e `RoleLocKey`.
- `ARC_SquadCommandModule.IssueDefaultFollow`: na E6 só limpa os waypoints do diretor; a E7 completa o comando Seguir.
- Posse de tripulante mantém o assento? Percepção disponível? Pendentes do teste de gameplay (passo 48).

### Desvios

1. **Rede de segurança da morte:** no estado `ALIVE`, se o corpo controlado estiver morto e não houver posse pendente, o módulo trata como morte do jogador, caso o `OnPlayerKilled` do game mode não dispare para corpos assumidos.
2. **Delete de debug** com a escaramuça rodando e o TRC ligado só mata o corpo; a troca é feita pelo módulo.
3. **Na morte, o esquadrão da vítima também perde `m_bPlayerSquad`**, além de `m_bPlayerLeads`, para o diretor voltar a contá-lo como esquadrão da IA (foco, desvio de ESC-05).
4. **Segundo clique no mesmo aliado assume** (linha ou ponto do plano), além do botão Assumir.
5. **Liderança herdada:** se o esquadrão já estava em `PLAYER_COMMAND` (o jogador o liderava antes de morrer), o novo corpo também lidera, mesmo com `alwaysLeadOnTakeover = false`.
6. **Teste 3 (troca automática)** depende da página de assistências da E8 para ligar `autoSwap` jogando; fica coberto no roteiro da E8.

