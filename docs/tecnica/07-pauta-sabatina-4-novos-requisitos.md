# 07 — Pauta da sabatina 4: novos requisitos pedidos pelo usuário (07/12/2026)

**Sabatina feita em 08/12/2026:** resultado e respostas do usuário em [`08-sabatina-4-2026-12-08.md`](08-sabatina-4-2026-12-08.md).

Esta pauta **não é o relatório** da sabatina 4: reúne as dúvidas que a sabatina deve responder. Depois da sabatina, as respostas viram requisitos na especificação funcional, decisões (`D-xx`) e questões (`QT-xx`) em `02-decisoes-riscos-questoes.md`, e um relatório no formato dos anteriores.

## Pedidos do usuário

Pedidos feitos depois do teste de gameplay da Fase 1 (07 e 08/12/2026):

1. **Mais comandos na roda**, "tal como a vanilla". Exemplos dados: formação do esquadrão e postura (modo) de combate, "dentre outras coisas interessantes que a roda vanilla disponibiliza".
2. **Lista do esquadrão:** saber quem pertence ao meu esquadrão. Exemplo dado: num esquadrão de 5 com 2 vivos, mostrar `2/5` e só os nomes dos 2 vivos.
3. **Não precisar zerar a mira:** "isso é muito chato de ficar fazendo no modo arcade".
4. **Mira fina na torre (08/12/2026):** "a sensibilidade na torre do veículo para mirar está muito alta na hora de fazer ajustes finos". Segurando Shift (a torre segue a câmera, câmera travada na torre), segurar também Ctrl deve **reduzir na hora a sensibilidade do mouse**: o mesmo movimento do mouse gira menos a retícula, a câmera e a torre. Esclarecimento do usuário: **não** é a câmera lenta do Caps Lock, que já existe; é só menos sensibilidade, com a câmera continuando travada.

Nenhum dos quatro está na especificação hoje. A INF-03 lista só os 7 comandos atuais.

**Fato levantado sobre o pedido 4:** o modo Caps Lock herdado (`ARC_LegCamSlow`, `turret.camSlowFactor = 0.3`) é outra coisa: a câmera fica livre e a torre a segue devagar. Ele também não combina com o Shift, porque os modos são exclusivos e o Shift tem prioridade (`Legacy/ARC_TurretAim.c:104-110`). O pedido é um **multiplicador de sensibilidade do mouse dentro do modo Shift** (`MODE_CAMLOCK`), que hoje não existe. Os dois modos ficam desligados com a mira da arma (`IsWeaponADS`).

## Legenda

- **[U]**: gosto do jogador. Vai para o usuário, mesmo que os juízes concordem (regra do projeto).
- **[J]**: técnica ou de arquitetura. Os juízes Opus decidem e delegam a leitura pesada a Haiku ou Sonnet.
- **[API]**: precisa de verificação no `tools/vanilla.py`, na documentação local ou no compilador antes de entrar no desenho.

## A. Escopo e processo

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| A1 | Em que fase entram os três pedidos? | U | (a) Extensão curta da Fase 1, antes da Fase 2. O tema está fresco, e o reteste da roda (plano B, `D-52`) ainda está aberto. (b) Fase 3 (Infantaria arcade), que já prevê comportamento de esquadrão (INF-05). (c) Separar: cada pedido numa fase diferente |
| A2 | Como numerar os requisitos? | J | Estender a INF-03 (comandos e lista) e criar um requisito novo para a zeragem, ou criar requisitos novos para os três (por exemplo INF-06, INF-07 e INF-08) |
| A3 | Se entrar antes da Fase 2, como fica a ordem com a `D-50`? | J | A E0 da Fase 2 roda num ramo próprio; a E1 da Fase 2 só começa com a Fase 1 aprovada. Uma extensão da Fase 1 adia a E1 da Fase 2? |
| A4 | A zeragem automática conflita com o princípio 5 da especificação ("balística crível")? | J | Proposta: não conflita, se a bala continuar com queda real e só a mira se ajustar. A opção sem queda da bala (C, em D1) fere o princípio |

## B. Mais comandos na roda

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| B1 | Quais comandos novos entram? | U | Da roda vanilla (`Configs/Commanding/Commands.conf`): formação; modo de combate (atirar à vontade, segurar fogo, só revidar); curar (`AIWaypoint_Heal`); entrar num veículo específico (`AIWaypoint_GetIn`); desembarque instantâneo (`AIWaypoint_GetOutInstant`); desvirar veículo. Outros a sugerir |
| B2 | Quais formações? | U | Depende do que o vanilla oferece (B7). Mostrar as opções ao usuário depois da verificação |
| B3 | Como organizar a roda com mais comandos? | U | (a) Uma roda só, com mais fatias. (b) Submenus, como o vanilla: Movimento, Combate, Formação, Veículo. (c) Uma segunda tecla para uma segunda roda |
| B4 | A formação e o modo de combate continuam valendo depois de uma troca de corpo, ou num esquadrão novo? | U | (a) Valem por esquadrão: cada esquadrão guarda o seu. (b) Valem pelo jogador: o novo esquadrão herda a escolha. (c) Voltam ao padrão |
| B5 | Quando o diretor reassume um esquadrão (o jogador morreu ou deixou de liderar), formação e modo de combate voltam ao padrão? | J | Evitar esquadrões do diretor presos em "segurar fogo" |
| B6 | Reaproveitar as classes de comando vanilla (`SCR_WaypointGroupCommand`, `SCR_SetCombatModeGroupCommand`) ou chamar a API direto pela nossa máquina de estados? | J | As vanilla esperam o grupo jogável e escravo, que é proibido no projeto. Chamada direta: `SCR_AIGroupUtilityComponent.SetCombatMode` (vista em `SCR_WaypointGroupCommand.c:192-200`) |
| B7 | Como mudar a formação por script? | API | Não verificado. Procurar o comando de formação da roda vanilla e a API de formação do `SCR_AIGroup` |
| B8 | O modo de combate e a formação funcionam com o plano B (`D-52`, o corpo do jogador fora do grupo de IA)? | J/API | Com o jogador fora do grupo, quem lidera a formação é um soldado de IA. "Seguir" continua coerente? |
| B9 | Os comandos novos funcionam dentro de veículos, como os 7 atuais? | U/J | Formação não faz sentido embarcado; modo de combate faz |
| B10 | Que retorno cada comando dá? | U | Notificação (`ARC_Notify`), como os atuais; marcador no mundo só nos comandos com ponto |

## C. Lista do esquadrão

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| C1 | Quando a lista aparece? | U | (a) Sempre na tela. (b) Só com a roda (T) aberta. (c) Numa tecla própria, como alternância. (d) Sempre, mas recolhida (só `2/5`) e expandida por tecla. Princípio da especificação: interface "discreta e diegética quando possível" |
| C2 | O que mostrar? | U | Pedido do usuário: `vivos/total` e só os nomes dos vivos. Também mostrar a função (líder, metralhador, AT, médico), a distância até o jogador ou o estado (ferido, embarcado)? Os mortos riscados, ou omitidos como pedido? |
| C3 | O que é o "total"? | U/J | (a) O tamanho inicial do esquadrão. (b) O total incluindo reforços que entraram depois. O jogador conta no total? |
| C4 | De onde vêm os nomes? | API | Verificar se os soldados de IA têm identidade com nome (componente de identidade do personagem). Plano B: função mais número ("Fuzileiro 3") |
| C5 | Onde fica na tela? | U/J | Não pode colidir com o HUD herdado do CLD_RIS (camada 10000, posições fixas) nem com as notificações |
| C6 | A lista aparece quando o jogador está num esquadrão mas não o lidera (`alwaysLeadOnTakeover = false`)? | U | Mostrar sempre o esquadrão do corpo atual, ou só quando lidera |
| C7 | Atualização | J | Por evento (morte, troca de corpo, reforço) em vez de por quadro; texto por `ARC_Loc`; interface só lê o estado do módulo (regra do projeto) |
| C8 | Entra no menu de assistências (PRG-04), para poder desligar? | U | Padrão proposto: ligada, desligável |

## D. Zeragem automática

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| D1 | Como funciona? | U | (a) Contínua: a zeragem segue a distância do que está no centro da mira. (b) Só ao segurar a mira (botão direito): atualiza ao mirar e congela enquanto mira. (c) Sem queda da bala: não recomendada (A4) |
| D2 | Vale para quê? | U | Armas a pé (miras de ferro, ópticas, lunetas); lançador de granadas acoplado; torres de veículos. As torres vêm do CLD_RIS e já têm compensação de avanço (`turret.maxLead`); mexer nelas exige repetir os testes de ouro da EM (RNF-07) |
| D3 | A zeragem manual (PgUp/PgDn no vanilla) continua funcionando? | U/J | (a) Desliga a automática até trocar de arma. (b) A automática sempre vence. (c) Desligar a automática no menu de assistências |
| D4 | Entra no menu de assistências (PRG-04)? | U | Padrão proposto: ligada, desligável |
| D5 | Mostrar a distância medida na tela? | U | Por exemplo, um número discreto perto da retícula, só ao mirar |
| D6 | Como trocar a zeragem por script? | API | Não verificado. O jogo tem `SightsComponent`, geradores de zeragem e degraus de distância por mira (`ZeroingGeneratedData`, `SCR_2DPiPScopeZeroingGenerator`). Falta achar o método que muda o degrau atual |
| D7 | Como medir a distância e com que custo? | J | Um traçado a partir da câmera, só ao mirar (D1 b) ou com limite de frequência (D1 a: no máximo 5 Hz). Tem de caber no orçamento de desempenho (RNF-01) e na regra "nada por quadro na lógica" |
| D8 | E quando a distância passa do maior degrau da mira, ou o traçado não acerta nada (céu)? | J | Proposta: usar o maior degrau, ou manter o último valor |
| D9 | Vale só dentro da escaramuça ou em qualquer cenário, como as funcionalidades herdadas? | U | Precedente: o voo assistido ficou só na escaramuça (`QT-04`) |

## E. Mira fina na torre

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| E1 | Qual tecla? | U | Proposta do usuário: Ctrl junto com o Shift. Alternativa: Caps Lock junto com o Shift (mas o Caps Lock sozinho continuaria com o sentido atual, de câmera lenta, o que pode confundir) |
| E2 | O Ctrl conflita com algo no posto de artilheiro? | J/API | Conferir no patch `chimeraInputCommon.conf` os contextos de veículo e de torre. Na Fase 2, Ctrl é o coletivo, mas só no assento do piloto |
| E3 | Quanto menos sensível? | U | Um fator próprio (por exemplo 0,25 a 0,35 da sensibilidade normal), configurável em `config.json`. Ajustável no menu de assistências? |
| E4 | Segurar ou alternar? | U | Proposta do usuário: segurar |
| E5 | Vale também com a mira da arma (ADS) ou com o Caps Lock? | U/J | Hoje o modo herdado não age em ADS; lá vale a sensibilidade vanilla |
| E6 | Muda uma funcionalidade herdada | J | Exige repetir os testes de ouro da EM (RNF-07) e registrar o desvio do port fiel. É pequeno: pode entrar antes, sem esperar a fase dos outros pedidos (A1)? |
| E7 | Como reduzir a sensibilidade sem soltar a câmera da torre? | J/API | No modo Shift a câmera é presa à torre e a torre segue o mouse. Reduzir pode ser escalar o `dx/dy` lido pelo `ARC_TurretAim` antes de mover a mira, mas falta conferir se a câmera vanilla (cabeça) também lê o mouse direto e precisaria do mesmo fator |

## Como rodar a sabatina 4

1. Antes dos juízes, o orquestrador verifica os itens [API] (B7, C4 e D6), porque a resposta deles muda as opções que vão para o usuário.
2. Dois juízes Opus, em paralelo:
   - Juiz A (viabilidade na engine): B6, B7, B8, C4, D6, D7, D8, E2 e E7;
   - Juiz B (arquitetura, regras e escopo): A2, A3, A4, B5, C7, E6 e a coerência com `00`–`03` e com a especificação.
3. Os itens [U] vão ao usuário de uma vez, já com as opções que a verificação e os juízes deixaram de pé.
4. Os resultados viram requisitos na especificação, registros em `02` e o relatório `0x-sabatina-4-*.md`.
