# Guia do agente implementador

> **Para quem:** o agente que roda no PC do usuário e transforma em código o que está refinado nesta pasta.
> **Escrito em:** 14/12/2026, a pedido do usuário (`D-87`).
> **Leia este guia primeiro**, depois a ordem de leitura do [`README.md`](README.md).

## 1. Como o trabalho acontece

Existem dois agentes, que **não conversam entre si**:

- **O agente de refinamento** roda na nuvem. Ele detalha as fases (sabatinas, decisões `D-xx`, etapas `E0`…`En`) e publica no GitHub, um ramo por fase.
- **Você, o agente implementador**, roda no PC do usuário. O usuário liga o computador em algum momento do dia e pede que você codifique e compile o que já está refinado. Enquanto isso, ou logo depois, ele joga.

O usuário **só joga**. Ele não segue roteiro: entra numa partida, vê se está divertido e sugere ajustes. Tudo o mais é seu: código, compilação, recursos (`.et`, `.ent`, `.layout`, `.conf`, `.meta`, banco de recursos), leitura de logs e registro.

Por isso os documentos foram escritos para que você **não precise tomar decisão de arquitetura nem perguntar gosto**:

- cada etapa diz arquivos, classes, métodos, chaves, ordem das chamadas e linhas de log;
- onde a engine pode surpreender, há um plano B escrito;
- cada pergunta de gosto (`QT-xx`) tem um **padrão**. Use o padrão. Se o usuário responder, troque só o valor ou a tecla.

## 2. Ramos

Um ramo por fase, cada um criado a partir do anterior. O último ramo tem todo o refinamento e todo o código.

```
master ← fase-2-e0 ← fase-2-1 ← fase-3 ← fase-4 ← fase-4-1 ← fase-5 ← fase-5-1 ← fase-6 ← fase-6-1
```

| Ramo | Conteúdo | Pode implementar agora? |
|---|---|---|
| `fase-2-e0` | Fases 1, 1.1, 1.2 (fechadas) e Fase 2 (código E1–E6 escrito, em teste de jogo, `D-70` a `D-73`) | Sim: ajustes de voo que o usuário pedir |
| `fase-2-1` | Fase 2.1 detalhada (helicóptero de combate) | Só a **E0** (sonda passiva). E1 em diante só com a Fase 2 aprovada (`D-74`) |
| `fase-3` | Fase 3 detalhada (infantaria arcade) | **E0 a E6**. A E7 (teste integrado) e o merge no `master` só com a Fase 2 aprovada (`D-86`) |
| `fase-4` (do `fase-3`) | Fase 4 detalhada (estrutura de batalha: frente, troca voluntária, pontos, loja de requisição) | Só a **E0** já. E1 a E6 com a `fase-3/E1` no código (`D-103`). A E2b só com o portão do `PHYSICS`. A E7 e o merge só com as Fases 2 e 3 aprovadas (`D-102`) |
| `fase-4-1` (do `fase-4`) | Fase 4.1 detalhada (sequência de abates e apoios) | Só a **E0** já (pode rodar no `fase-4`). E1 em diante com a `fase-4/E6` no código; a E4 com a S6 aprovada; a E5 com o portão do `PHYSICS`. A E6 e o merge só com a Fase 4 aprovada (`D-102`) |
| `fase-5` (do `fase-4-1`) | Fase 5 detalhada (aeronaves completas: dano simplificado, descida controlada, ameaça antiaérea e despistadores, rearme) | Só a **E0** já. E1 a E6 com a `fase-2-1/E1` no código e compilando; a E3 também com a S20 aprovando um método. A E7 só com a Fase 2.1 aprovada; o merge depois do da Fase 4.1 (`D-121`) |
| `fase-5-1` (do `fase-5`) | Fase 5.1 detalhada (missões de apoio aéreo) | Só a **E0** já. E1 e E2 com `fase-5/E1`, `fase-3/E1` e `fase-4/E5` no código. A E3 só com as Fases 5 e 4.1 aprovadas; o merge depois do da Fase 5 (`D-121`) |
| `fase-6` (do `fase-5-1`) | Fase 6 detalhada (atmosfera e meta: dificuldade, perfil, rádio, música, modo conquista) | Só a **E0** já. E1 a E6 com `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código; a E7 com `fase-5/E1` e `fase-5-1/E1` (senão fica pendente). A E8 só com as Fases 3, 4 e 4.1 aprovadas; o merge depois do da Fase 5.1 (`D-139`) |
| `fase-6-1` (do `fase-6`) | Fase 6.1 detalhada (eventos aleatórios, sobrevivência, caça ao oficial, inserção por helicóptero) | Só a **E0** já, depois da `fase-6/E0`. E1 a E5 com `fase-6/E4` e `fase-6/E6` no código; a E6 com `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1` no código e um piloto possível (S31 ou o portão do `PHYSICS`). A E7 só com a Fase 6 aprovada (a AER-11 só com as Fases 4.1 e 5); o merge depois do da Fase 6 (`D-139`) |

Regras de ramo:

1. **No começo de cada sessão, traga o que é novo para a frente:** `git fetch`, depois, em ordem, `git checkout fase-2-1 && git merge fase-2-e0`, `git checkout fase-3 && git merge fase-2-1`, `git checkout fase-4 && git merge fase-3`, `git checkout fase-4-1 && git merge fase-4`, `git checkout fase-5 && git merge fase-4-1`, `git checkout fase-5-1 && git merge fase-5`, `git checkout fase-6 && git merge fase-5-1` e `git checkout fase-6-1 && git merge fase-6`. Só nesse sentido, de cima para baixo na cadeia. Nada de uma fase posterior volta para um ramo anterior.
2. **Faça o commit no ramo da fase a que o trabalho pertence.** Ajuste de voo vai no `fase-2-e0`; sonda da Fase 2.1 no `fase-2-1`; Fase 3 no `fase-3`; Fase 4 no `fase-4`; Fase 4.1 no `fase-4-1` (a E0 da 4.1 pode ir no `fase-4`, junto com a da 4); Fase 5 no `fase-5`; Fase 5.1 no `fase-5-1`; Fase 6 no `fase-6`; Fase 6.1 no `fase-6-1`. Depois, leve para a frente com o merge da regra 1.
3. **O jogo do usuário roda o ramo mais novo** (hoje `fase-6-1`), que tem tudo. Se uma funcionalidade nova atrapalhar o teste de outra, desligue o módulo dela no `config.json` (`modules.<id> = false`) em vez de voltar de ramo.
4. Mensagem de commit com os IDs das tarefas (`INF-02-T3: ...`, `AER-T12: ...`). Ao fim da sessão, envie os ramos que mudaram (`git push origin <ramo>`). É assim que o agente de refinamento enxerga o que você fez.
5. Nunca reescreva histórico de ramo já enviado (sem `--force`, sem `rebase` de ramo publicado).
6. **Leia os documentos sempre no ramo mais novo** (hoje `fase-6-1`), mesmo quando o código vai para um ramo anterior. Sabatinas posteriores corrigem etapas de fases anteriores (por exemplo, o modo de orçamento `CREW` da `D-153` na `fase-4-1`, e o nome `ARC_RequisitionModule` na `fase-5-1`), e essas correções só existem nos ramos novos. O jeito simples é manter uma segunda cópia só para leitura: `git worktree add ../arcade-docs fase-6-1` (e, a cada sessão, `git -C ../arcade-docs pull`). Se a etapa no ramo em que você trabalha diferir da do ramo mais novo, vale a do ramo mais novo.

## 3. O que fazer quando o usuário liga o PC

Na ordem:

1. **Traga os ramos para a frente** (seção 2, regra 1) e leia [`PEDIDOS-DO-USUARIO.md`](PEDIDOS-DO-USUARIO.md), se existir.
2. **Se há um jogo da sessão anterior ainda não lido**, rode `bash tools/log.sh` e preencha os quadros "Critério → evidência no log" das etapas que estavam em teste (seção 6).
3. **Atenda o que o usuário pedir agora.** Os pedidos dele vêm antes da fila. Classifique cada um (seção 5).
4. **Siga a fila** (seção 4): a primeira etapa ainda não pronta e não bloqueada.
5. **Compile sempre** depois de mexer em código: `& tools\compilar.ps1` até `RESULTADO: OK`. Se mexeu no `.conf` de entrada, rode também `powershell -File tools/empacotar.ps1`.
6. **Escreva a nota de entrega** (seção 7) e entregue ao usuário para ele jogar.
7. Depois que ele jogar: `bash tools/log.sh`, quadro de evidências, registro da etapa, commit e envio.

## 4. A fila

Faça na ordem. Uma etapa bloqueada (prova reprovada sem plano B que sirva, ou dependência pendente) é registrada e pulada; siga para a próxima que não dependa dela.

| # | Ramo | Etapa | Depende de |
|---|---|---|---|
| 1 | `fase-2-e0` | Ajustes de voo pedidos pelo usuário; preencher a tabela de decisão da E0 da Fase 2 a partir dos logs (`D-70`) | — |
| 2 | `fase-3` | [`fase-3/E0`](fase-3/E0-provas-tecnicas.md): provas automáticas (rodam sozinhas pelo `tools/fumaca.sh`) | — |
| 3 | `fase-2-1` | [`fase-2-1/E0`](fase-2-1/E0-prova-s4-e-medicoes.md): sonda passiva (registra enquanto o usuário voa) | — |
| 4 | `fase-4` | [`fase-4/E0`](fase-4/E0-provas-tecnicas.md) (S12–S15, P13; a P14 na sessão livre) e [`fase-4-1/E0`](fase-4-1/E0-provas-tecnicas.md) (S16–S18), na mesma sonda `ARC_BattleProbe` | — (a qualquer momento) |
| 5 | `fase-5`, `fase-5-1` | [`fase-5/E0`](fase-5/E0-provas-tecnicas.md) (S21 e P15 estáticas; o resto na sessão livre com o preset `F5-E0-voo`) e [`fase-5-1/E0`](fase-5-1/E0-conferencia-de-fumaca.md) (conferência de fumaça, sem prova nova) | — (a `fase-5/E0` a qualquer momento); a `fase-5-1/E0` depois das E0 das Fases 3 e 4.1 |
| 6 | `fase-6`, `fase-6-1` | [`fase-6/E0`](fase-6/E0-provas-tecnicas.md) (S27, S28 e S33 sozinhas pelo `tools/fumaca.sh`; S25, S26 e P17 na sessão livre com o preset `F6-E0`) e [`fase-6-1/E0`](fase-6-1/E0-provas-tecnicas.md) (S29–S32, na mesma sonda `ARC_MetaProbe`) | — (a `fase-6/E0` a qualquer momento); a `fase-6-1/E0` depois da `fase-6/E0` (a S31 usa a S18 registrada, se houver) |
| 7 | `fase-3` | [`E1`](fase-3/E1-base.md) base → [`E2`](fase-3/E2-municao-sem-atrito.md) munição → [`E3`](fase-3/E3-marcacao-de-inimigos.md) marcação → [`E4`](fase-3/E4-ferimentos-estados-e-curativo.md) ferimentos I → [`E5`](fase-3/E5-ferimentos-caido-e-socorro.md) ferimentos II → [`E6`](fase-3/E6-ia-legivel.md) IA legível | E0 da Fase 3 |
| 8 | `fase-2-1` | E1 a E8 | **Fase 2 aprovada pelo usuário** |
| 9 | `fase-4` | [`E1`](fase-4/E1-base.md) base → [`E2`](fase-4/E2-troca-voluntaria.md) troca voluntária → [`E3`](fase-4/E3-captura-e-efeitos.md) captura → [`E4`](fase-4/E4-mapa-avisos-e-vitoria.md) mapa e vitória → [`E5`](fase-4/E5-pontos.md) pontos → [`E6`](fase-4/E6-loja-de-requisicao.md) loja | `fase-3/E1` no código (portão duro, `D-103`); por padrão, depois da `fase-3/E6`, para não misturar a medição de custo |
| 10 | `fase-4-1` | [`E1`](fase-4-1/E1-base-e-sequencia.md) base e sequência → [`E2`](fase-4-1/E2-drone-e-suprimentos.md) drone e suprimentos → [`E3`](fase-4-1/E3-barragem.md) barragem → [`E4`](fase-4-1/E4-alvo-pelo-mapa.md) alvo pelo mapa | `fase-4/E6` no código; a E4 também com a S6 aprovada |
| 11 | `fase-4`, `fase-4-1` | [`fase-4/E2b`](fase-4/E2b-passagem-do-helicoptero.md) passagem do helicóptero e [`fase-4-1/E5`](fase-4-1/E5-helicoptero-de-ia.md) helicóptero de IA | `fase-2/E0` decidida em `PHYSICS` (portão do `PHYSICS`); a E5 também com a S18 e, se o piloto for o `AER`, com a E2b |
| 12 | `fase-5` | [`E1`](fase-5/E1-base.md) base → [`E2`](fase-5/E2-dano-simplificado.md) dano simplificado → [`E3`](fase-5/E3-descida-controlada.md) descida controlada → [`E4`](fase-5/E4-rearme-e-reparo.md) rearme e reparo → [`E5`](fase-5/E5-ameaca-antiaerea.md) ameaça antiaérea → [`E6`](fase-5/E6-alerta-e-despistadores.md) alerta e despistadores | `fase-2-1/E1` no código e compilando (portão duro, `D-121`; implica a Fase 2 aprovada); a E3 também com a S20 aprovando um método (sem nenhum, a E3 fica registrada como bloqueada) |
| 13 | `fase-5-1` | [`E1`](fase-5-1/E1-pedidos-e-marcacao.md) pedidos e marcação → [`E2`](fase-5-1/E2-fumaca-cumprimento-e-recompensa.md) fumaça, cumprimento e recompensa | `fase-5/E1`, `fase-3/E1` e `fase-4/E5` no código (`D-121`) |
| 14 | `fase-6` | [`E1`](fase-6/E1-base.md) base → [`E2`](fase-6/E2-dificuldade.md) dificuldade → [`E3`](fase-6/E3-perfil-e-progressao.md) perfil e progressão → [`E4`](fase-6/E4-radio-e-legendas.md) rádio e legendas → [`E5`](fase-6/E5-musica-dinamica.md) música dinâmica → [`E6`](fase-6/E6-modo-conquista.md) modo conquista | `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código e compilando (portão duro, `D-140`); E1 com a S28, E2 com a S27, E4 com a S26, E5 com a S25 e a P17 |
| 15 | `fase-6` | [`E7`](fase-6/E7-ligacoes-com-a-fase-5.md) ligações com a Fase 5 | E3 e E4 prontas; `fase-5/E1` e `fase-5-1/E1` no código (sem elas, a E7 fica registrada como pendente) |
| 16 | `fase-6-1` | [`E1`](fase-6-1/E1-base-dos-eventos.md) base dos eventos → [`E2`](fase-6-1/E2-contra-ataque-e-bombardeio.md) contra-ataque e bombardeio → [`E3`](fase-6-1/E3-comboio-e-atirador.md) comboio e atirador → [`E4`](fase-6-1/E4-helicoptero-abatido.md) helicóptero abatido → [`E5`](fase-6-1/E5-sobrevivencia-e-caca-ao-oficial.md) sobrevivência e caça ao oficial | `fase-6/E4` e `fase-6/E6` no código; o bombardeio com a S16; a E3 com a S29; a E4 com a S32 |
| 17 | `fase-6-1` | [`E6`](fase-6-1/E6-insercao-por-helicoptero.md) inserção por helicóptero | `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1` no código; S31 aprovada ou portão do `PHYSICS` com a `fase-2-1/E6` no código (sem piloto, a E6 fica registrada como bloqueada) |
| 18 | `fase-3` | [`E7`](fase-3/E7-teste-integrado.md) teste integrado | Fase 2 aprovada; E1–E6 prontas |
| 19 | `fase-4` | [`E7`](fase-4/E7-teste-integrado.md) teste integrado | Fases 2 e 3 aprovadas; E1–E6 prontas (e a E2b, se o portão abriu) |
| 20 | `fase-4-1` | [`E6`](fase-4-1/E6-teste-integrado.md) teste integrado | Fase 4 aprovada; E1–E5 prontas (a E5 pode ficar registrada como bloqueada) |
| 21 | `fase-5` | [`E7`](fase-5/E7-teste-integrado.md) teste integrado | Fase 2.1 aprovada; E1–E6 prontas (a E3 pode ficar registrada como bloqueada) |
| 22 | `fase-5-1` | [`E3`](fase-5-1/E3-teste-integrado.md) teste integrado | Fases 5 e 4.1 aprovadas; E1–E2 prontas |
| 23 | `fase-6` | [`E8`](fase-6/E8-teste-integrado.md) teste integrado | Fases 3, 4 e 4.1 aprovadas; E1–E6 prontas (a E7 pode ficar pendente; a E5 pode ficar sem caminho de música) |
| 24 | `fase-6-1` | [`E7`](fase-6-1/E7-teste-integrado.md) teste integrado | Fase 6 aprovada; E1–E6 prontas (a E6 pode ficar bloqueada); a parte da AER-11 só com as Fases 4.1 e 5 aprovadas |
| 25 | — | Nenhuma fase nova | Todas as fases estão refinadas (até a 6.1). O que fica fora do mod está na seção 8 do [`18-sabatina-9-2026-12-14.md`](18-sabatina-9-2026-12-14.md) e no `03-roteiro-de-fases.md` ("Depois da Fase 6"): pedido nesse sentido vai para `PEDIDOS-DO-USUARIO.md` |

"Fase 2 aprovada" só quando o usuário disser, em palavras dele, que o voo está aprovado. Registre a data em `03-roteiro-de-fases.md`. "Portão do `PHYSICS`" = a tabela de decisão da `fase-2/E0` registrou `flight.autopilotActuator = "PHYSICS"` (`D-102`).

## 5. Quando o usuário sugere um ajuste

Classifique antes de mexer:

| Tipo | Exemplo | O que fazer |
|---|---|---|
| **Valor ou tecla** | "a fumaça está rara", "troca o H pelo J" | Mude a chave no `config.json` (padrão no código) ou a tecla no `.conf`. Se era uma `QT-xx`, marque-a "Respondida pelo usuário (data)" em `02-decisoes-riscos-questoes.md` com o valor novo |
| **Defeito** | "o curativo não para o sangramento" | Corrija, compile, registre no "Registro de implementação" da etapa |
| **Escolha entre opções já escritas** | "prefiro a tela quase preta quando caio" | É a resposta de uma `QT-xx`: troque a chave e registre como acima |
| **Pedido novo ou mudança de comportamento** | "queria que a IA usasse granada de mão" | **Não implemente.** Escreva em `PEDIDOS-DO-USUARIO.md` (seção 9) e diga ao usuário que fica para o refinamento. Exceção: ajuste pequeno dentro de uma funcionalidade já refinada, que não crie módulo, `modded`, tecla nem regra nova; aí faça e registre como desvio na etapa |

Uma regra a mais: **pedido que contraria uma regra dura** (seção 8) nunca é implementado, nem pequeno. Vai para `PEDIDOS-DO-USUARIO.md` com a regra que bloqueia.

## 6. Aceite pelo log

O usuário não segue roteiro, então o aceite é pelo log:

1. Depois de cada sessão de jogo: `bash tools/log.sh`. A seção "== Resumo por módulo" mostra o último `Summary` de cada módulo novo, com `costMs`.
2. Cada etapa tem o quadro **"Critério → evidência no log"**. Marque cada linha OK ou FALHOU, com a linha de log que prova.
3. Comportamento raro que não apareceu (fumaça, flanqueio, tiro na cabeça): use o preset da etapa que aumenta a frequência (por exemplo `tools/testes/F3-bhv` para fumaça e flanqueio) na próxima entrega e diga isso na nota. Presets das Fases 4 e 4.1: `F4-E0`, `F4-captura`, `F4-vitoria`, `F4-carteira`, `F41-E0`, `F41-seq`, `RNF05-sem-frt`, `RNF05-sem-req` e `RNF05-sem-seq`. Presets das Fases 5 e 5.1: `F5-E0`, `F5-E0-voo`, `F5-falha-motor`, `F5-dano`, `F5-antiaereo`, `F51-missoes`, `RNF05-sem-aer`, `RNF05-sem-dano`, `RNF05-sem-descida`, `RNF05-sem-aaa` e `RNF05-sem-msn`. Presets das Fases 6 e 6.1: `F6-E0-auto`, `F6-E0`, `F6-dificuldade`, `F6-perfil`, `F6-radio`, `F6-musica`, `F6-conquista`, `F61-E0`, `F61-eventos`, `F61-sobrevivencia`, `F61-oficial`, `F61-insercao`, `RNF05-sem-atm`, `RNF05-sem-prg`, `RNF05-sem-evt` e `RNF05-sem-ins`. **Todo preset usa perfil de teste** (`profile.file = "profile-test.json"`; a sonda, `profile-probe.json`): anote a data do `profile.json` real antes da sessão e confira depois que não mudou (`D-158`).
4. Prova automática (E0): `bash tools/fumaca.sh <preset> <segundos>`. O script se recusa a rodar com o jogo do usuário aberto.
5. **Pronto** (`00` §9, `D-87`): compila sem aviso novo em arquivo `ARC_`; quadro de evidências conferido numa sessão livre do usuário de pelo menos 10 min; o usuário não apontou defeito; `modules.<id> = false` não gera erro; registro preenchido.

## 7. Nota de entrega

Cada entrega ao usuário é curta e sem passos:

```
Pronto para jogar: <ramo>, <etapas>.
O que mudou: <2 a 4 linhas, em linguagem de jogador>.
Experimente à vontade: <o que vale a pena notar, sem ordem nem passos>.
Padrões em uso (troque quando quiser): <QT-xx: valor> … (chave no config.json ou F11).
O que vou ler no log depois: <linhas e Summary que importam>.
Preset (se houver): tools/jogar.bat <preset>.
```

## 8. Regras duras (resumo; o texto completo está em `CLAUDE.md`, `00` e `01`)

- **Nada de decisão de arquitetura.** Se a etapa e a `01-arquitetura.md` divergirem, vale a arquitetura; registre o conflito. Se a etapa for omissa, use o plano B escrito; se não houver, pare a etapa, registre e siga a fila.
- **API:** só use classe, método ou enum que você viu em `apendice-a-api-verificada.md`, em `python tools/vanilla.py`, na doc local ou no código do mod. Tudo marcado "[doc online, versão a confirmar]" é conferido no `vanilla.py` antes. O compilador tem a última palavra: divergência vai para o apêndice A §11.
- **Imite o vanilla:** antes de mexer com mapa, menu, itens, IA ou arsenal, ache o código vanilla que faz o mesmo e siga o mesmo caminho, citando arquivo e linha.
- **GUID nunca de memória:** `python tools/rdb_lookup.py`.
- **Teto de IA sem exceção (`D-34`):** toda IA criada passa pelo orçamento do diretor.
- **§1.4 da especificação:** nenhum marcador de acerto e nenhuma confirmação de abate. Nada visível muda num inimigo que cai ou morre.
- **Pontos de entrada fechados** (`01` §4.1). Todo método de `modded class` chama `super`.
- **Teclas reservadas** às funcionalidades herdadas não ganham função nova. F5 e Insert são da depuração.
- **Sem escopo de fase futura:** ganchos (eventos, interfaces) sim; funcionalidades não.
- **Regras da especificação só na escaramuça.** Fora dela rodam só as funcionalidades herdadas e, com `flight.scope = "ANYWHERE"`, o voo assistido e também o dano simplificado e a descida controlada (`D-124`).
- **Nunca edite o `CLD_RIS`.**
- Toda linha de log passa pelo `ARC_Log` e começa com `[ARC][<MÓDULO>]`. Todo texto visível passa pelo `ARC_Loc`, em pt_br e en.
- Desligar qualquer módulo no `config.json` não pode gerar erro.
- Mudou funcionalidade herdada do `CLD_RIS`? Repita os testes de ouro da EM (RNF-07).

## 9. `PEDIDOS-DO-USUARIO.md`

É a caixa de entrada do agente de refinamento. Crie o arquivo em `docs/tecnica/` se não existir e acrescente, no fim, um bloco por pedido:

```
## <data> — <título curto>
- Palavras do usuário: "<citação>"
- Onde apareceu: <fase/etapa, ramo>
- Por que não implementei: <pedido novo | regra dura X | depende de decisão>
- O que observei no log (se houver): <linha>
```

Faça o commit no ramo mais novo e envie. O agente de refinamento lê esse arquivo, leva as dúvidas ao usuário e devolve decisões e etapas novas.

## 10. Quadro de estado

Atualize ao fim de cada sessão (data, etapa, situação: pronta, em teste, bloqueada e por quê).

| Data | Ramo | Etapa | Situação | Observação |
|---|---|---|---|---|
| 14/12/2026 | — | — | Refinamento até a Fase 3 publicado | Nada implementado das Fases 2.1 e 3 ainda |
| 14/12/2026 | — | — | Refinamento até a Fase 4.1 publicado (sabatina 7) | Nada implementado das Fases 4 e 4.1 ainda; as E0 das duas podem rodar já |
| 14/12/2026 | — | — | Refinamento até a Fase 5.1 publicado (sabatina 8) | Nada implementado das Fases 5 e 5.1 ainda; as E0 das duas podem rodar já (a da 5.1 depois das E0 das Fases 3 e 4.1) |
| 14/12/2026 | — | — | Refinamento completo até a Fase 6.1 publicado (sabatina 9) | Nada implementado das Fases 6 e 6.1 ainda; as E0 das duas podem rodar já (a da 6.1 depois da `fase-6/E0`). Todas as fases estão refinadas |
