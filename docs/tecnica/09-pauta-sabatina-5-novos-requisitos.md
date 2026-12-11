# 09 — Pauta da sabatina 5: helicóptero (mira e voo) e time de morteiro (11/12/2026)

**Sabatina feita em 11/12/2026:** resultado e respostas do usuário em [`10-sabatina-5-2026-12-11.md`](10-sabatina-5-2026-12-11.md).

Esta pauta **não é o relatório** da sabatina 5: reúne as dúvidas que a sabatina deve responder. Depois da sabatina, as respostas viram requisitos na especificação funcional, decisões (`D-59` em diante) e questões (`QT-14` em diante) em `02-decisoes-riscos-questoes.md`, e um relatório no formato dos anteriores.

## Pedidos do usuário (11/12/2026)

1. **Mira em terceira pessoa no helicóptero.**
2. **Assistência de mira no helicóptero.**
3. **Assistência de voo no helicóptero**, além do que a Fase 2 já prevê.
4. **Artilharia de morteiros leves pedida pela infantaria na escaramuça:** um time de morteiro por lado, posto no mapa, que recebe as missões de fogo.

### Respostas que o usuário já deu (11/12/2026)

| Pedido | Pergunta | Resposta |
|---|---|---|
| 1 | Em quais posições mirar em terceira pessoa? | **Metralhadora de porta** e **armas do piloto** (foguetes e canhão fixos). O passageiro com a própria arma fica de fora. |
| 2 | Que tipo de assistência? | **Abrir uma exceção à seção 1.4 só nas armas da aeronave:** atração leve da mira para alvos perto da retícula, com chave para desligar. Fora da aeronave, a proibição continua. |
| 3 | O que entra além da Fase 2? | **Voo até um ponto do mapa**, **desvio de terreno**, **estabilização em combate** e **estabilizar melhor o voo manual, no estilo da série Battlefield.** |
| 4 | Quem pede a missão de fogo? | **Só o jogador.** |
| 4 | Como pede? | **Pela roda (ponto mirado) e pelo mapa**, as duas formas. |
| 4 | Qual o limite? | **A munição do time:** um estoque de granadas que acaba e só volta quando o time é recriado. |
| 4 | O morteiro inimigo atira no lado do jogador? | **Configurável, desligado por padrão:** com a chave ligada, atira por iniciativa própria. |

### Fatos levantados antes da sabatina

- **Fase 2** (`fase-2/`): detalhada; a E0 (prova de voo) ainda não foi feita. O voo assistido vale só na escaramuça (`QT-04`). As teclas foram aprovadas (`QT-05`). A AER-07 (retícula de ponto de impacto, Fase 5) prevê **só a previsão, sem corrigir a mira**.
- **Seção 1.4 da especificação** proíbe a assistência de mira "em qualquer dispositivo de entrada". A única exceção registrada até agora é a zeragem automática (INF-07, 08/12/2026). O pedido 2 é a segunda exceção e precisa virar decisão do usuário registrada.
- **Mira herdada do CLD_RIS** (`Legacy/ARC_TurretAim.c`, LEG-T4/LEG-T9): mira de torre de veículo terrestre em terceira pessoa (Shift, Caps Lock, Ctrl). Mexer nela obriga a repetir os testes de ouro da EM (RNF-07). No helicóptero, Shift e Ctrl são o coletivo do voo assistido (`QT-05`).
- **Conteúdo vanilla** (conferido com `rdb_lookup.py`): `Mi8MT_armed_gunship_HE.et` e `Mi8MT_armed_gunship_HEDP.et` (foguetes do piloto); morteiros `Prefabs/Weapons/Mortars/2B14/Mortar_2B14.et` e `Prefabs/Weapons/Mortars/M252/Mortar_M252.et`; personagens `Campaign_US_Player_MortarCrew.et` e `Campaign_USSR_Player_MortarCrew.et`; composições `MortarPlacement_S_{US,USSR,FIA}_01.et`.
- **IA de artilharia vanilla** (conferido com `tools/vanilla.py find`): `SCR_AIWaypointArtillerySupport`, `SCR_AIStaticArtilleryBehavior`, `SCR_AIStaticArtilleryVehicleUsageComponent`, `SCR_AIShootStaticArtillery`, `SCR_AIGetArtilleryAimDistanceCompensation` e o atributo de editor `SCR_AIWaypointArtillerySupportShotCountAttribute`. Ou seja, a IA vanilla sabe operar um morteiro e atirar num waypoint com número de tiros. Assinaturas ainda não verificadas.
- **SEQ-02** (Fase 4) já prevê uma "barragem de morteiro" liberada por sequência de abates: 8 projéteis, 40 m de dispersão, 10 s de atraso, aviso no rádio, área no mapa, fogo amigo possível. É abstrata (não há time no mapa).

## Legenda

- **[U]**: gosto do jogador. Vai para o usuário, mesmo que os juízes concordem (regra do projeto).
- **[J]**: técnica ou de arquitetura. Os juízes Opus decidem e delegam a leitura pesada a Haiku ou Sonnet.
- **[API]**: precisa de verificação no `tools/vanilla.py`, na documentação local ou no compilador antes de entrar no desenho.

## A. Escopo e processo

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| A1 | Em que fase entram os pedidos de helicóptero (1 a 3)? | U | (a) Dentro da Fase 2, em etapas novas antes da E6 (teste integrado). (b) Fase 2.1, logo depois da Fase 2 aprovada. (c) Espalhar: o que depende da E0 entra na Fase 2, o resto na Fase 5 (aeronaves completas) |
| A2 | Em que fase entra o time de morteiro (pedido 4)? | U | (a) Fase 1.2, depois da E10 e antes da E1 da Fase 2. (b) Fase 3 (infantaria arcade). (c) Fase 4, junto com SEQ e REQ |
| A3 | Como numerar? | J | Sugestão: AER-12 (mira em terceira pessoa), AER-13 (assistência de mira), AER-14 (voo até ponto do mapa), AER-15 (desvio de terreno), AER-16 (estabilização em combate), AER-17 (voo manual estabilizado). Morteiro: SEQ-04, ou um prefixo novo (`SUP-01`) com módulo próprio |
| A4 | Texto da exceção à seção 1.4 | J | Redigir como a da INF-07: "não entra nesta proibição a assistência das armas da aeronave (AER-13), decisão do usuário de 11/12/2026". Os juízes conferem se a exceção vaza para a infantaria (passageiro, armas a pé) |
| A5 | Ordem com a `D-50` e a E10 | J | A E10 aguarda teste; a E0 da Fase 2 ainda não rodou. Os pedidos novos mudam o que a E0 precisa provar (A6)? |
| A6 | A prova de voo (E0) precisa cobrir os pedidos novos? | J/API | Voo manual estilo Battlefield (D1) e voo até ponto (D2) usam o mesmo atuador da E0? Desvio de terreno conflita com a regra da `D-47` (sem `TraceMove` por quadro)? |
| A7 | Relação entre o time de morteiro e a barragem da SEQ-02 | U | (a) A barragem da SEQ-02 passa a ser atirada pelo time, se ele estiver vivo. (b) As duas coisas são independentes. (c) A barragem abstrata sai da especificação |

## B. Mira em terceira pessoa (pedido 1)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| B1 | Metralhadora de porta: reaproveitar a mira herdada (`ARC_TurretAim`) ou escrever uma mira nova no módulo `AER`? | J | Reaproveitar obriga os testes de ouro da EM (RNF-07). As metralhadoras de porta são compartimentos de torre? (B5) |
| B2 | Armas do piloto em terceira pessoa: o que o jogador vê? | U | (a) Retícula fixa à frente do nariz, projetada no mundo. (b) Ponto de impacto previsto (antecipa a AER-07). (c) As duas |
| B3 | A câmera em terceira pessoa do piloto segue o nariz ou continua livre (voo pela câmera, AER-01)? | U/J | No voo pela câmera, o mouse define o rumo. Mirar foguetes fixos é apontar o nariz; a retícula precisa conviver com o marcador de rumo |
| B4 | Teclas | J | Shift/Ctrl/W/S/A/D já são do voo no assento do piloto (`QT-05`). Shift e Caps Lock são reservados à mira de torre herdada. Na metralhadora de porta, que teclas valem? |
| B5 | O vanilla deixa atirar em terceira pessoa nesses assentos? Como saber a direção do cano e o ponto de impacto? | API | Verificar `TurretControllerComponent` nas portas do UH-1H e do Mi-8 e as armas do piloto do `Mi8MT_armed_gunship_*` |
| B6 | Vale fora da escaramuça? | J | O voo assistido segue `flight.scope` (`SKIRMISH`). A mira herdada vale em qualquer cenário |

## C. Assistência de mira nas armas da aeronave (pedido 2)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| C1 | Em quais armas? | U | Metralhadora de porta; foguetes e canhão do piloto; as duas |
| C2 | Contra quais alvos? | U | Infantaria, veículos terrestres, aeronaves. Só inimigos (nunca aliados nem civis) |
| C3 | Força, cone e alcance | U/J | Proposta para o usuário: atração começa num cone de alguns graus em volta da retícula, até um alcance máximo, e nunca trava. Números no `ARC_Config` |
| C4 | Padrão ligado ou desligado? Chave no F11 (PRG-04)? | U | A exceção foi pedida "com chave para desligar" |
| C5 | Como atrair as armas fixas do piloto? | J | Atrair a mira de uma arma fixa é virar a aeronave. Isso briga com o voo pela câmera? Alternativa: só a retícula guia, sem mexer na aeronave |
| C6 | A atração mira o alvo ou o ponto de interceptação (antecipação de alvo em movimento)? | U/J | Mirar a interceptação junta C com a AER-07 |
| C7 | Como mover a mira por script | API | Torre: comando de mira do `TurretControllerComponent` (a herdada já faz). Câmera: rotação da câmera do personagem |

## D. Assistência de voo nova (pedido 3)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| D1 | O que é o "voo manual estilo Battlefield"? | U | Hoje há dois modos: voo pela câmera (assistido) e o vanilla. Proposta: um terceiro modo com o mouse no cíclico (inclina e rola), A/D no pedal, W/S no coletivo, sem torque a corrigir, que nivela sozinho ao soltar e paira com coletivo neutro. Ele substitui o vanilla como alternativa, ou entra como terceira opção? |
| D2 | Voo até ponto do mapa | U | Como marcar (clique no mapa; o mesmo marcador do morteiro?); altitude de cruzeiro; o que faz ao chegar (paira, entra em órbita, pousa); qualquer comando de movimento cancela? Funciona com o jogador fora do assento do piloto (como o piloto automático da AER-03)? |
| D3 | Desvio de terreno | U/J | A AER-01 já tem altura mínima de 15 m sobre o terreno em cruzeiro. O pedido é olhar à frente e subir antes de morros e árvores. Em quais modos vale (câmera, manual, ponto do mapa)? Regra da `D-47`: no máximo 0,3 ms por quadro, sem `TraceMove` por quadro (amostrar o terreno à frente em intervalos?) |
| D4 | Estabilização em combate | U | A trava de posição (AER-02) já compensa vento e recuo. O que falta? (a) Ao atirar, a aeronave segura posição e atitude sozinha. (b) Menos balanço da câmera ao atirar. (c) Outra coisa |
| D5 | Atuador | J/API | Tudo isso escreve no mesmo atuador decidido na E0 (manche virtual ou física direta) |

## E. Time de morteiro (pedido 4)

| # | Dúvida | Tipo | Opções e observações |
|---|---|---|---|
| E1 | Composição do time | U/J | Um morteiro da facção (2B14 para USSR e FIA, M252 para US, descobertos pelo `ARC_ContentCatalog`) com 2 ou 3 soldados. Um time por lado, sempre |
| E2 | Onde fica o time? | U/J | Atrás da linha, num setor aliado escolhido pelo diretor, longe do jogador? O jogador vê a posição no mapa? |
| E3 | Teto de IA (`D-34`) | J | A guarnição conta no teto, sem exceção. Ela tem vaga reservada no orçamento do diretor ou concorre com os esquadrões? |
| E4 | Estoque de munição | U | Quantas granadas por time (proposta: 24)? Granadas por missão (proposta: 6)? A loja (F6) vende reabastecimento? |
| E5 | Time destruído | U | O time volta depois de quanto tempo? Volta com o estoque cheio? O jogador é avisado? |
| E6 | Missão de fogo | U | Dispersão, atraso, aviso no rádio, área no mapa e fogo amigo como na SEQ-02? Distância mínima do jogador ou de aliados (pedir confirmação para "fogo perigoso")? |
| E7 | Tiro real ou simulado? | J/API | (a) A IA atira de verdade com o morteiro (`SCR_AIWaypointArtillerySupport`): balística real, alcance da arma (alvo fora do alcance é recusado com aviso). (b) O script cria as granadas sobre o alvo e o time só faz a animação. (a) é mais crível; (b) é mais previsível |
| E8 | Na roda: em qual submenu, e com qual alcance? | U | Os comandos de ponto usam até 800 m; no mapa, o alcance é o da arma |
| E9 | Como abrir o mapa e ler o clique | API | API do mapa vanilla (`SCR_MapEntity` ou similar) a verificar |
| E10 | Morteiro inimigo com a chave ligada: em quem atira? | J | Posições aliadas conhecidas pela IA inimiga, nunca o jogador "por mágica" (coerente com a regra de visibilidade). Frequência e aviso de chegada |
| E11 | O jogador pode operar o morteiro ou possuir um soldado do time (troca de corpo)? | U | A troca de corpo (TRC) hoje escolhe soldados dos esquadrões. Incluir ou excluir a guarnição |
| E12 | Módulo | J | Um `ARC_Module` novo no `ARC_Core` (só na escaramuça), desligável no `config.json` sem erros |

## F. Riscos iniciais

- **R-novo (API):** a IA vanilla de artilharia pode não aceitar ordens de script fora do fluxo do editor ou do comando de grupo jogável (proibido no projeto). Plano B: tiro simulado (E7 b).
- **R-novo (voo):** quatro assistências novas sobre um atuador ainda não provado aumentam o risco da Fase 2. Mitigação: só detalhar depois da E0.
- **R-novo (mira):** a mira em terceira pessoa na porta pode exigir mexer na mira herdada, o que obriga os testes de ouro da EM.
