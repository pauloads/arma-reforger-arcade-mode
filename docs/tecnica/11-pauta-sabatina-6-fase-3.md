# 11 — Pauta da sabatina 6: Fase 3, infantaria arcade (14/12/2026)

Esta pauta **não é o relatório** da sabatina 6: reúne as dúvidas que a sabatina deve responder para detalhar a Fase 3 (INF-01, INF-02, INF-04 e INF-05). Depois da sabatina, as respostas viram decisões (`D-74` em diante), riscos (`R-32` em diante) e questões (`QT-17` em diante) em `02-decisoes-riscos-questoes.md`, um relatório no formato dos anteriores e a pasta `fase-3/`.

## Pedido do usuário (14/12/2026)

"Eu gostaria de seguir com o refinamento das funcionalidades que ainda não foram refinadas." Depois: refinar o máximo possível, atualizar o GitHub a cada parte e escrever um guia para o agente implementador, que roda no computador do usuário de forma assíncrona (o usuário liga o computador, pede que ele implemente e compile o que já está refinado e testa jogando, sem roteiro, sugerindo ajustes).

Consequência para o processo: **as questões de gosto continuam indo ao usuário**, mas cada uma ganha um **padrão proposto** escrito nas etapas. O agente implementador usa o padrão enquanto a resposta não chega; a resposta do usuário só troca valores ou chaves, sem mudar a arquitetura.

## Fatos levantados antes da sabatina

- **Estado do projeto** (ramo `fase-2-e0`, 13/12/2026): Fase 1, 1.1 e 1.2 fechadas; Fase 2 com o código E1–E6 escrito (`D-70`) e em teste de jogo (`D-71` a `D-73`), sem aprovação formal nem a tabela de decisão da E0 preenchida. Fase 2.1 detalhada só em nível de decisão (sabatina 5).
- **Portão de fases** (`03-roteiro-de-fases.md`): "o detalhamento de uma fase só começa quando a anterior passou no teste integrado". A Fase 2 não passou. A Fase 3 seria a segunda exceção (a primeira é a `D-50`), agora a pedido do usuário.
- **Desde a `D-44`, não há carteira nem recompensa por abate.** O gancho `modded SCR_DamageManagerComponent` da EM não existe no código (só o de veículo, da Fase 2). A recompensa "inimigo derrubado que morre depois conta como abate do jogador" (Q3, `D-16`) não tem para onde pagar: o precedente é a `D-69` (evento para a Fase 4 pagar).
- **`ARC_Assists`** já tem as chaves `autoAmmo` (INF-02) e `regen` (INF-01), salvas e sem efeito.
- **`ARC_EnemyIntel`** (`D-73`): um "V" vermelho por esquadrão inimigo que a IA aliada percebeu (`PerceptionComponent`, última posição vista, erro fixo de ~50 m). É parecido com a INF-04 (marcação), mas a INF-04 é ativa (o jogador marca) e passa conhecimento **para** a IA.
- **Troca de corpo** (`ARC_BodySwapModule.IsEligibleInternal`): elegível exige `ECharacterLifeState.ALIVE`. A TRC-03 pede "vivo e não caído".
- **Roteiro (abordagem prevista):** INF-01 por `modded SCR_CharacterDamageManagerComponent` + `ARC_WoundState` por personagem num `map` do módulo, inconsciência vanilla (`INCAPACITATED`) como "caído", só na escaramuça, chave `wounds.applyToEnemyAI`. INF-02 por varredura a 0,5 s com `QueryEntitiesBySphere` de 2 m, `MagazineComponent` e `SCR_InventoryStorageManagerComponent`. INF-04 reutiliza `ARC_AimPoint`. INF-05 por waypoints e configurações de grupo; **falas na Fase 6** (ATM-02).
- **Documentação online da API** (community.bistudio.com, `ArmaReforgerScriptAPIPublic`, versão mais nova que a 1.9 local, então só pista): `SCR_CharacterDamageManagerComponent` tem `AddParticularBleeding`, `RemoveAllBleedings`, `IsBleeding`, `ForceUnconsciousness`, `GetPermitUnconsciousness`, `GetRegenScale`, `RegenVirtualHitZone`, `FullHeal`, `HealHitZones`, `GetDamageOverTime`, `m_fDOTScale`, `OnLifeStateChanged`, `GetInstigator`. Ou seja, o vanilla já tem sangramento, inconsciência e regeneração ajustáveis por escala.
- **Seção 1.4:** nada de marcador de acerto (som ou visual), som de confirmação de abate, lista de abates, assistência de mira. A INF-01 pede indicar o **estado** do jogador "sem marcadores de acerto".

## Legenda

- **[U]**: gosto do jogador. Vai ao usuário mesmo que os juízes concordem; ganha um padrão proposto.
- **[J]**: técnica ou de arquitetura. Os juízes decidem.
- **[API]**: precisa de verificação (`tools/vanilla.py` no PC do usuário, documentação local ou compilador) antes de virar código; a etapa escreve o procedimento e o plano B.

## A. Escopo e processo

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| A1 | Exceção ao portão de fases para detalhar a Fase 3 com a Fase 2 em teste | J | Registrar como a `D-50`: detalhar agora; implementar só depois de quê? A Fase 3 não depende do voo. Opções: (a) implementar a Fase 3 depois da Fase 2 aprovada (ordem do roteiro); (b) liberar a implementação em paralelo com os ajustes de voo, num ramo próprio |
| A2 | Ordem das etapas dentro da Fase 3 | J | Sugestão: E0 (provas técnicas), INF-02 (menor e independente), INF-04, INF-01, INF-05 (depende de INF-01 para o socorro a feridos), teste integrado |
| A3 | Pontos de entrada novos (`01-arquitetura.md` §4.1) | J | INF-01 precisa de um `modded` de dano de personagem. Qual classe e qual método? Como convive com o `modded` de veículo da Fase 2 e com o caminho de destruição (`D-41`)? |
| A4 | Módulo(s) | J | Um módulo `INF` já existe (roda de comandos, tick 0,1 s). Ferimentos, munição, marcação e IA legível vão para ele, para módulos novos (`WND`, `AMO`, `MRK`, `BHV`?) ou para serviços? Cada um precisa ser desligável (RNF-05) |
| A5 | Recompensa pelo derrubado que morre depois | J | Sem carteira (`D-44`). Evento `ARC_Events.m_OnPlayerCreditedKill` (molde da `D-69`) para a Fase 4 pagar? |

## B. Ferimentos simplificados (INF-01)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| B1 | Substituir o sistema vanilla ou ajustá-lo? | J/API | (a) Máquina de estados própria (`ARC_WoundState`) que zera o dano vanilla e aplica o seu; (b) usar o vanilla (sangramento, inconsciência, regeneração) e só ajustar escalas, tempos e entradas; (c) híbrido: vida própria em três estados, efeitos (sangue na tela, animação de caído) do vanilla. Custo, risco de quebrar a IA vanilla, compatibilidade com mods |
| B2 | "Vida" | J/API | O que é a vida de 0 a 100% no Reforger (hitzone de saúde virtual? soma das hitzones?). Como medir 60% |
| B3 | Caído | J/API | Inconsciência vanilla (`ForceUnconsciousness`, `INCAPACITATED`) serve? A IA vanilla já reanima ou só trata? Dano na cabeça "acima do limite" mata direto: como detectar |
| B4 | Tecla de bandagem (segurar 3 s) | U | Livres: F5, Insert, vírgula, ponto. Ou reaproveitar a ação vanilla de curar a si mesmo? Padrão proposto a escolher na sabatina |
| B5 | Kit de 3 usos | U/J | (a) Contador do mod por personagem, recarregado nas caixas de suprimento; (b) as bandagens vanilla do inventário viram os usos (3 bandagens = 3 usos). Kit médico (até 100% em 6 s): item vanilla? |
| B6 | Jogador caído | U | Quanto tempo, o que vê, como "desiste" (tecla) e quando a troca de corpo é oferecida (TRC-01 e TRC-03). A IA aliada perto tenta reanimar |
| B7 | Indicador na tela | U | Ícone do estado e escurecimento das bordas. Onde fica o ícone, se há texto, se mostra o tempo de caído. Lembrar a §1.4 |
| B8 | IA inimiga | J | Q3 já respondida (`D-16`: vale para todos, chave `wounds.applyToEnemyAI`). Como isso afeta o diretor (soldado caído ocupa vaga do teto? conta como "contato"? limpeza de corpos?) |
| B9 | Fora da escaramuça | J | Só na escaramuça (`D-37`). Garantir que o vanilla volta intacto em outros cenários e com o módulo desligado |
| B10 | Desempenho | J | Estado por soldado processado no tick (nunca por quadro); quantos soldados (teto até ~80) |

## C. Munição sem atrito (INF-02)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| C1 | Fontes | J/API | Corpos (inventário do personagem morto), caixas de munição vanilla (arsenal com `SCR_ArsenalComponent`? caixas de suprimento?), mochilas no chão |
| C2 | Compatibilidade | J/API | Carregador compatível com as armas que o jogador carrega: `MagazineComponent` + "well" da arma? Granadas do lança-granadas acoplado contam? Granadas de mão? |
| C3 | Transferência | J/API | Mover item entre inventários por script sem animação (`SCR_InventoryStorageManagerComponent.TryMoveItemToStorage`?). Limite do inventário |
| C4 | Notificação | U | Texto e duração ("+3 carregadores 5,45 mm"). Agrupar várias recolhas num aviso só? |
| C5 | Na escaramuça só? Em veículo? | J | Só a pé; só na escaramuça (`D-37`); a pé dentro do raio de 2 m |
| C6 | Desempenho | J | `QueryEntitiesBySphere` a 0,5 s com 2 m custa pouco; limitar itens por varredura |

## D. Marcação de inimigos (INF-04)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| D1 | Tecla | U | Livres: F5, Insert, vírgula, ponto; botão do meio do mouse a pé (no helicóptero ele é o modo ataque, `D-72`). O vanilla tem algum "ping"? |
| D2 | O que é marcado | J/API | Traçado do `ARC_AimPoint` até 1000 m; acertou personagem ou veículo inimigo → marca a entidade; senão → marca o ponto |
| D3 | Marcador | U/J | Estilo diferente do "V" da `D-73` (que é informação passiva). No mundo (`ARC_WorldMarker`) e no mapa (`ARC_MapMarkers`). Duração 10 s soldado, 20 s veículo |
| D4 | Conhecimento para a IA | J/API | Injetar o alvo na percepção da IA aliada a até 300 m (`PerceptionComponent`, `SCR_AITargetInfo`, `SCR_AIGroup` "knowledge"?) e priorizar se estiverem livres |
| D5 | Anúncio no rádio | J | ATM-02 é Fase 6: notificação com direção e distância, como a `D-33` |
| D6 | Some da vista por 3 s | J | Linha de visão do jogador ao alvo marcado a ≤ 5 Hz, com orçamento de traçados |
| D7 | Relação com a `D-73` | U/J | O alvo marcado aparece também no "V"? Os dois convivem? |

## E. IA legível (INF-05)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| E1 | Falas contextuais | J | O roteiro manda para a Fase 6 (ATM-02). Confirmar ou usar já as falas vanilla da IA (`SCR_AICommsHandler`?) |
| E2 | Flanqueio visível | J/API | Dividir o esquadrão em dois grupos (fixação e contorno) com waypoints de supressão e de ataque. Limite do teto (o grupo novo não cria IA). Volta a juntar depois? Quem decide (diretor ou módulo novo)? |
| E3 | Fumaça | J/API | `AIWaypoint_DeploySmokeCover` existe? A IA tem granadas de fumaça no equipamento das facções? |
| E4 | Reação à supressão | J/API | O vanilla já tem supressão na IA? O que o mod acrescenta e como mede "projétil a menos de 3 m" sem custo por quadro |
| E5 | Socorro a feridos | J/API | Depende de INF-01; usar o comportamento vanilla de cura ou waypoint/atividade própria |
| E6 | Abandono de veículo danificado | J/API | Vanilla já faz? Senão, no tick: dano do veículo acima de X → ordem de sair |
| E7 | Amigo e inimigo | U | A spec diz amiga e inimiga. Algum comportamento só para o inimigo (para o jogador ler a batalha)? |
| E8 | Critério de aceite | J | "3 flanqueios e 3 fumaças em 10 min, intensidade média": como o log ajuda o usuário (que testa sem roteiro) a confirmar |
