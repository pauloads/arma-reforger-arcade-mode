# Fase 3 — Infantaria arcade (marco M3)

> **Requisitos:** INF-01 (ferimentos simplificados), INF-02 (munição sem atrito), INF-04 (marcação de inimigos), INF-05 (IA legível) e os itens da PRG-04 que já existem para eles (`autoAmmo`, `regen`).
> **Resultado jogável:** a pé, o jogador toma um tiro, vê "Sangrando", segura H e faz o curativo; passa por um corpo e pega os carregadores sem abrir o inventário; marca com o botão do meio o inimigo que está vendo, e os aliados por perto passam a atacá-lo; vê a IA inimiga segurar o fogo enquanto parte do esquadrão contorna, jogar fumaça para atravessar o campo e arrastar-se para socorrer um caído; quando cai, espera 45 s por um colega que vem reanimá-lo.
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 6 ([`../12-sabatina-6-2026-12-14.md`](../12-sabatina-6-2026-12-14.md)) e dos pareceres dos juízes ([`../12a-sabatina-6-parecer-juiz-a.md`](../12a-sabatina-6-parecer-juiz-a.md), [`../12b-sabatina-6-parecer-juiz-b.md`](../12b-sabatina-6-parecer-juiz-b.md)). Decisões `D-86` a `D-100`, riscos `R-46` a `R-64` e questões `QT-29` a `QT-40`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório** (seção 5 para nomes e padrões de chaves).
> **Pré-requisito (`D-86`, segunda exceção ao portão):** implementação no ramo `fase-3`, criado a partir do `fase-2-1`. A **E0 roda antes de qualquer código de funcionalidade**. O **teste integrado (E7) e o merge no `master` só depois da Fase 2 aprovada**. A Fase 3 não espera a Fase 2.1 nem a bloqueia.

---

## 0. Como esta fase é implementada (processo assíncrono, `D-87`)

Um **agente implementador roda sozinho no PC do usuário**, sem conversar com quem escreveu estes documentos. O usuário liga o computador, pede que ele implemente e compile o que está refinado e joga **sem roteiro**, sugerindo ajustes. Por isso, cada etapa desta pasta segue seis regras:

1. **Nenhuma decisão de arquitetura na implementação.** Cada etapa diz os arquivos, as classes, os métodos, as chaves do `config.json`, a ordem das chamadas e o que cada log escreve. Onde a engine pode surpreender, há um plano B escrito. Se nem o plano B servir, o implementador para a etapa, registra o que viu e passa à próxima que não dependa dela.
2. **Gosto do jogador vai ao usuário, com padrão.** Cada etapa abre com a tabela **"Padrões de gosto em uso"** (chave, padrão, `QT-xx`). O implementador trabalha com o padrão. A resposta do usuário só troca um valor do `config.json` ou a tecla do `.conf`.
3. **Provas no começo.** A E0 confirma no PC do usuário cada API que os juízes viram só na documentação online. As provas rodam **sozinhas**, pelo `tools/fumaca.sh`, sem o usuário.
4. **Aceite pelo log.** Cada etapa fecha com o quadro **"Critério → evidência no log"**. Depois de cada sessão do usuário, o implementador roda `bash tools/log.sh` e marca cada critério como OK ou FALHOU no "Registro de implementação".
5. **Nota de entrega no lugar do pedido de teste.** O bloco do `00-processo-e-regras.md` §8 vira uma **nota de entrega**: o que mudou, o que experimentar à vontade (sem passos), os padrões em uso e onde trocá-los, e o que o agente vai ler no log.
6. **Definição de pronto revista (`D-87`).** Uma etapa está pronta quando: (a) compila (`tools/compilar.ps1` → `RESULTADO: OK`) sem aviso novo em arquivo `ARC_`; (b) o quadro de evidências foi conferido pelo agente numa sessão livre do usuário de **pelo menos 10 min**; (c) o usuário não apontou defeito; (d) `modules.<id> = false` não gera erro (RNF-05); (e) o "Registro de implementação" está preenchido.

### 0.1 A sessão de trabalho do implementador

1. No começo de cada sessão: `git checkout fase-3` e `git merge fase-2-1` (só nesse sentido; nada da Fase 3 volta ao `fase-2-1`).
2. Ler, nesta ordem: `docs/tecnica/README.md`, `00-processo-e-regras.md`, `01-arquitetura.md`, este arquivo, a etapa da vez e `apendice-a-api-verificada.md`. O guia do implementador (`GUIA-IMPLEMENTADOR.md`, `D-87`) resume a sessão de ponta a ponta.
3. Antes de escrever uma chamada marcada "[doc online, versão a confirmar]": `python tools/vanilla.py find <Nome>` ou `python tools/vanilla.py class <Classe> <filtro>`. Se a assinatura for diferente, usar a do índice e anotar a divergência no registro da etapa (vai para o apêndice A §11).
4. Escrever o código, compilar (`& tools\compilar.ps1`), corrigir até `RESULTADO: OK`. Se mexeu no `.conf` de entrada, rodar também `powershell -File tools/empacotar.ps1`.
5. Se a etapa pede prova automática, rodar `bash tools/fumaca.sh <preset> <segundos>` (o script se recusa a rodar com o jogo do usuário aberto).
6. Escrever a nota de entrega. O usuário joga. Ler `bash tools/log.sh`, preencher o quadro de evidências e o registro.
7. Commit com os IDs das tarefas na mensagem (`INF-02-T3: ...`).

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| Linha `Summary` por minuto em cada módulo novo, com `costMs` | E1 (`CORE-T19`) | Contar o que aconteceu e quanto custou sem roteiro |
| Seção "== Resumo por módulo" no `tools/log.sh` | E1 (`CORE-T19`) | Mostrar o último `Summary` de `WND`, `AMO`, `MRK`, `BHV` |
| Presets `tools/testes/RNF05-sem-wnd`, `-amo`, `-mrk`, `-bhv` | E1 | RNF-05 |
| Presets `tools/testes/F3-E0`, `F3-S11` | E0 | Provas automáticas |
| Preset `tools/testes/F3-bhv` | E6 | Aumentar a frequência de flanqueio e fumaça numa sessão curta (`R-56`) |

## 1. O que o jogador vê na Fase 3 (fluxo completo)

1. Começa a escaramuça a pé. Nada mudou na tela até tomar um tiro.
2. Toma um tiro no braço: no canto inferior esquerdo, acima da lista do esquadrão, aparece o ícone **"Sangrando"**, e as bordas da tela escurecem e pulsam devagar. A vida cai 1% por segundo.
3. Segura **H** por 3 s (pode andar; atirar cancela): uma barra enche, o sangramento para, a vida sobe 10% e o kit perde um uso (3 no começo). O ícone vira **"Ferido"** enquanto a vida estiver abaixo de 60%, e a mira balança de leve.
4. Fica 10 s sem tomar dano e sem atirar: a vida volta sozinha até 60%, a 5% por segundo (assistência "Regeneração", F11). Acima de 60%, só com o kit médico (1 no começo): segurar H por 6 s cura até 100%.
5. Passa a menos de 2 m de um inimigo morto: aparece "+3 Carregador 5,45 mm" no canto inferior direito. Só entra o que serve nas armas que ele carrega, até o limite do inventário. Encostar numa caixa de munição faz o mesmo, uma vez a cada 30 s, e reabastece o kit.
6. Vê um inimigo a 400 m e aperta o **botão do meio do mouse**: colchetes amarelos aparecem em volta do inimigo, com a distância. Um aliado diz pelo rádio (em texto): "Ivanov: Contato, noroeste, 400 metros!". Os esquadrões aliados a até 300 m passam a saber dele e, se estiverem livres, vão atacá-lo. Se o inimigo some atrás de um morro por mais de 3 s, a marca fica na última posição vista. Se o inimigo morre, **a marca não muda**: some só quando o tempo acaba (§1.4).
7. Vê um esquadrão inimigo atacar: parte dele atira e segura a posição enquanto outra parte contorna; um soldado joga fumaça antes de atravessar o campo; outro corre até um colega caído e o levanta.
8. Toma muitos tiros e a vida chega a zero sem tiro na cabeça: **cai**. A tela continua visível com as bordas escuras, um contador "Caído · 45 s", a linha "Petrov vem te socorrer · 18 m" e "Segure H para desistir". Petrov chega, fica 5 s ao lado e o jogador levanta com 30% de vida. Se ninguém vier, ao fim do tempo (ou ao desistir) o corpo morre e a troca de corpo de sempre começa.
9. Mira um colega caído a até 2,5 m e segura H por 5 s: o colega levanta.
10. Um blindado inimigo pega fogo: a tripulação sai antes de ele explodir e se defende a pé.
11. No F11, "Recolha automática de munição" e "Regeneração fora de combate" agora têm efeito. Ferimentos, marcação e IA legível se desligam no `config.json` (`modules.wnd`, `modules.mrk`, `modules.bhv`).

**Fora da Fase 3** (não implementar):

- falas com voz (INF-05, INF-04, ATM-02): só o anúncio da marcação, em texto (`D-97`);
- pagamento por abate ou por resgate (REQ, Fase 4): só os eventos (`D-89`, `D-99`);
- dificuldade (PRG-03): só os ganchos `WND.GetDownedTime(isPlayer)` e `wounds.playerDamageScale` (`D-99`);
- recolha de munição fora da escaramuça (`QT-33`, padrão: só na escaramuça);
- mochilas no chão como fonte de munição (`ammo.fromGroundStorages = false`);
- flanqueio ou fumaça por conta própria no esquadrão que o jogador lidera (`D-96`);
- qualquer marcador de acerto, de queda ou de abate (§1.4).

## 2. Princípios técnicos da fase

1. **Quatro módulos novos no `ARC_Core`, registrados depois do `ART` (`D-88`):** `WND` (`ARC_WoundModule`, INF-01, tick 0,25 s), `AMO` (`ARC_AmmoPickupModule`, INF-02, 0,5 s), `MRK` (`ARC_MarkModule`, INF-04, 0,2 s), `BHV` (`ARC_AiBehaviorModule`, INF-05, 1 s, depende do `ESC`). O `INF` atual (`ARC_SquadCommandModule`) fica intacto, salvo o "Curar" (INF-03-T13). Cada um desliga com `modules.<id> = false`, sem erro.
2. **Um `modded` novo, sem lógica (`D-90`):** `modded class SCR_CharacterDamageManagerComponent` em `ARC_Hooks.c`, com **só** `HijackDamageHandling` e `OnLifeStateChanged`. Chama `super` e repassa ao `WND` só com a bandeira estática `ARC_WoundModule.s_bActive` ligada (core em `RUNNING` e `WND` ligado). É o item 7 da lista fechada da `01-arquitetura.md` §4.1. Tudo o que o `WND` muda no vanilla é guardado por personagem e restaurado.
3. **Uma fonte de destruição e um crédito só (`D-89`):** `ARC_SkirmishGameModeComponent.OnControllableDestroyed` chama `ARC_Runtime.NotifyEntityDestroyed` (conserta a `D-69`, `R-46`). O serviço `ARC_KillCredit` dispara `m_OnKillCredited(victim, reason, factor)` uma vez por vítima. Toda morte decidida pelo mod usa `Kill(último Instigator)`.
4. **Predicado único do caído (`D-92`):** `ARC_Util.IsDowned(e)` e `ARC_Util.IsActive(e)`. `IsAlive` não muda. Cada regra escolhe o predicado de forma explícita (tabela na E1, CORE-T17).
5. **§1.4 da especificação, sem exceção:** nenhum marcador de acerto, nenhum som ou ícone de confirmação de abate. **Nada visível muda num inimigo que cai ou morre.** O marcador da INF-04 não reage a acerto, queda nem morte. O indicador da INF-01 mostra só o estado do próprio jogador e muda só quando o estado muda. A tolerância de 1,5° da marcação escolhe o alvo, não move a mira nem afeta o tiro.
6. **Teto de IA (`D-34`) sem exceção:** nada desta fase cria soldado. O caído ocupa vaga até morrer. O flanqueio do plano B divide um esquadrão com **os mesmos soldados** (nenhuma IA nova). Se a S11 reprovar a entrega de fumaça, nada de criar soldado para isso.
7. **Por quadro, só projeção de UI.** Lógica nos ticks dos módulos. Nenhum `TraceMove` por quadro. Traçados só na marcação (no toque e a 5 Hz, até 3 marcas = 15/s) e, dentro do orçamento do `ARC_Visibility`, na linha "visto" do `BHV`. A lógica nunca toca em widget; a UI só lê getters (`GetPlayerView`, `GetActiveMarks`).
8. **Teclas (`D-93`):** contexto novo `ARC_InfContext`, ativo com o jogador na escaramuça, sem painel aberto e fora da sessão de piloto do `AER`. `ARC_InfAct` (segurar, padrão H) e `ARC_Mark` (clique, padrão botão do meio). **F5 e Insert proibidos** (são `ARC_Debug3` e `ARC_Debug5`, e o `jogar.bat` sempre liga a depuração). Teclas herdadas reservadas (F6–F9, PgUp/PgDn, Home/End, `-`/`=`, Num1/3/7/9, W/A/S/D no posto de artilheiro, Shift, Caps Lock, R) não ganham função. Caído, só funcionam desistir e F11.
9. **Mensagens pelo `ARC_Notify`, textos pelo `ARC_Loc` (pt_br e en), logs pelo `ARC_Log` com `[ARC][WND]`, `[ARC][AMO]`, `[ARC][MRK]`, `[ARC][BHV]`, `[ARC][CORE]` e, na E0, `[ARC][PRB]`.**
10. **Só a até 300 m do jogador** (`behavior.nearPlayerM`) para o comportamento: é onde ele observa, e a IA distante tem a simulação reduzida (`R-61`).
11. **Enforce Script:** sem ternário; arrays inicializados; `ref` em membros donos; `override` em toda sobrescrita; todo método de `modded` chama `super`; `CallLater` removido no `Shutdown`; `int / int` é divisão inteira.

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando, desligável e jogável.

| Etapa | Arquivo | Conteúdo | Tarefas |
|---|---|---|---|
| E0 | [`E0-provas-tecnicas.md`](E0-provas-tecnicas.md) | Sonda `ARC_InfProbe` (só com depuração) e provas S7–S11, P7 (teclas, estática) e P8 (fonte de destruição). Saída: tabela de decisão da E0 | INF-01-T0, INF-02-T0, INF-04-T0, INF-05-T0, CORE-T13, CORE-T14 |
| E1 | [`E1-base.md`](E1-base.md) | Módulos vazios e desligáveis, configuração, eventos, `ARC_KillCredit` e o produtor de destruição, predicados do caído e regras que já valem, `ARC_InfContext`, resumo por módulo, presets | CORE-T15 a CORE-T19 |
| E2 | [`E2-municao-sem-atrito.md`](E2-municao-sem-atrito.md) | Recolha automática, compatibilidade, transferência, caixas, aviso agrupado; `autoAmmo` com efeito | INF-02-T1 a INF-02-T5 |
| E3 | [`E3-marcacao-de-inimigos.md`](E3-marcacao-de-inimigos.md) | Marcar, linha de visão, marcador no mundo e no mapa, conhecimento para a IA, anúncio, convivência com o "V" | INF-04-T1 a INF-04-T6 |
| E4 | [`E4-ferimentos-estados-e-curativo.md`](E4-ferimentos-estados-e-curativo.md) | `modded` de dano, Ferido, Sangrando, curativo, kit, kit médico, regeneração (`regen`), HUD e bordas, restauração do vanilla | INF-01-T1 a INF-01-T6 |
| E5 | [`E5-ferimentos-caido-e-socorro.md`](E5-ferimentos-caido-e-socorro.md) | Caído, tiro na cabeça, tela de caído, desistir, reanimar, IA socorre o jogador, regras completas do caído, crédito `DOWNED_LATER`, guarda do `VEH`/`AER` | INF-01-T7 a INF-01-T12, TRC-03-T3, INF-03-T13, INF-06-T4, LEG-T10 |
| E6 | [`E6-ia-legivel.md`](E6-ia-legivel.md) | Supressão, flanqueio, fumaça, socorro IA→IA, abandono de veículo, resumo, preset `F3-bhv` | INF-05-T1 a INF-05-T7 |
| E7 | [`E7-teste-integrado.md`](E7-teste-integrado.md) | Sessões livres longas, quadros de evidência, custo por módulo, RNF-05, testes de ouro. **Só com a Fase 2 aprovada** | E7-T1 a E7-T6 |

**Por que esta ordem (`D-86`, parecer B §A2).** A base comum (E1) entra uma vez e compila com tudo desligado. A munição (E2) e a marcação (E3) são pequenas, visíveis e independentes: dão retorno ao usuário enquanto os ferimentos amadurecem. Os ferimentos (o maior risco: um `modded` de dano) vêm em duas partes. A IA legível (E6) vem por último porque o socorro depende do caído (E5).

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (provas) S7–S11, P7, P8 | INF-01-T0, INF-02-T0, INF-04-T0, INF-05-T0, CORE-T13, CORE-T14 | E0 | `[ARC][PRB] Sn PASS/FAIL ...`, `P7 ...`, `P8 ...` |
| RNF-05 (módulos novos) | CORE-T15 | E1, E7 | `Module initialized: WND/AMO/MRK/BHV`; com `false`, nenhuma exceção |
| `D-89` (destruição e crédito; conserta a `D-69`) | CORE-T16, INF-01-T11 | E1, E5 | `[ARC][CORE] Kill credited: reason=DIRECT|DOWNED_LATER|FIRE_SUPPORT ...` |
| `D-92` (regras do caído) | CORE-T17, INF-01-T12, TRC-03-T3 | E1, E5 | `[ARC][CORE] Health ... down=<n> contactDownedIgnored=<n>`; `[ARC][TRC] Candidates n=... excludedDowned=` |
| `D-93` (teclas) | CORE-T18 | E1 | `[ARC][CORE] InfContext keys act=<tecla> mark=<tecla>` |
| `D-87` (resumo e ferramentas) | CORE-T19 | E1 | `[ARC][<MOD>] Summary t=... costMs=...` |
| INF-02 | INF-02-T1 a INF-02-T5 | E2 | `[ARC][AMO] Picked ...`, `Inventory full`, `Box resupply ...` |
| PRG-04 (`autoAmmo`) | INF-02-T5 | E2 | `[ARC][AMO] Scan off: assist autoAmmo=false` |
| INF-04 | INF-04-T1 a INF-04-T6 | E3 | `[ARC][MRK] Mark ... shared= focused= announced=`, `LOS lost ...: frozen`, `[ARC][ESC] Focus squad=...` |
| INF-01 (estados, curativo, regeneração) | INF-01-T1 a INF-01-T6 | E4 | `[ARC][WND] Player state ...`, `Bandage ...`, `Regen start/stop ...`, `Restored vanilla on N characters` |
| PRG-04 (`regen`) | INF-01-T3 | E4 | `[ARC][WND] Regen off: assist regen=false` |
| INF-01 (caído, cabeça, reanimar) | INF-01-T7 a INF-01-T10 | E5 | `Downed ...`, `Head kill ...`, `Revived ...`, `Bled out ...`, `Gave up ...` |
| TRC-03 (caído não é elegível) | TRC-03-T3 | E5 | `[ARC][TRC] Candidates ... excludedDowned=` |
| INF-03 ("Curar" pelo `WND`) | INF-03-T13 | E5 | `[ARC][INF] Heal via WND medic=... patient=...` |
| INF-06 (" · caído") | INF-06-T4 | E5 | (visual; sem linha própria) |
| RNF-07 (`D-98`) | LEG-T10 | E5, E7 | `[ARC][VEH] Guard: player not ALIVE, inherited input off`; `[ARC][AER] Session released: downed`; testes de ouro |
| INF-05 | INF-05-T1 a INF-05-T7 | E6 | `[ARC][BHV] Flank ...`, `Smoke ...`, `Rescue ...`, `Abandon ...`, `Suppressed ...`, `Summary ... flanksNear= smokesNear=` |
| RNF-01 | E7-T3 | E7 | `costMs` de cada `Summary` dentro do orçamento (E7) |
| RNF-03 | E7-T1 | E7 | `Health` sem crescimento contínuo; `WND Summary active=` estável |

## 5. Padrões de gosto em uso (todas as questões da fase)

O implementador usa o padrão. A resposta do usuário só troca o valor ou a tecla da última coluna.

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-29` | Tecla de segurar (curativo, kit médico, reanimar, desistir); andar durante o curativo | **H**; anda, e atirar ou trocar de arma cancela | `ARC_InfAct` no `chimeraInputCommon.conf` (substitutas H → J → K → `,`); `wounds.cancelOnFire = true` | E1, E4 |
| `QT-30` | Caído: o que vê; troca oferecida logo se ninguém vem; ao desistir, o corpo | Visão normal com bordas, tempo e quem vem; espera (ou desiste); o corpo morre | `wounds.downedView = "EDGES"` (`"VANILLA"`, `"NONE"`); `wounds.offerSwapWhenAlone = false`; `wounds.giveUpKeepsBody = false` | E5 |
| `QT-31` | Indicador de estado; barra do curativo; " · caído" na lista | Ícone com palavra e bordas; com barra; com " · caído" | `wounds.hudMode = "ICON_EDGES"` (`"EDGES"`, `"ICON_HEALTH"`); `wounds.hudProgressBar = true`; `wounds.rosterShowDowned = true` | E4, E5 |
| `QT-32` | Aviso de munição | Uma linha agrupada (2 s), 3 s na tela | `ammo.notifyMode = "GROUPED"` (`"EACH"`, `"NONE"`); `ammo.notifyGroupSec = 2`; `ammo.notifyDurationSec = 3` | E2 |
| `QT-33` | Recolha também fora da escaramuça | Só na escaramuça | Sem chave nesta fase (`ammo.scope` só se o usuário pedir, no molde da `D-57`) | E2 |
| `QT-34` | Botão de marcar | **Botão do meio do mouse** (`mouse:button2`) | `ARC_Mark` no `.conf` (substitutas botão do meio → K → `.`) | E1, E3 |
| `QT-35` | Estilo do marcador | Colchetes amarelos com distância; ponto no mapa | `mark.style = "BRACKETS"` (`"DIAMOND"`, `"MAP_ONLY"`); `mark.color = 0xFFFFD23C` | E3 |
| `QT-36` | O "V" do grupo marcado | Some enquanto a marca durar | `mark.hideIntelOfMarkedSquad = true` | E3 |
| `QT-37` | IA nova para quais lados | Os dois lados, mesma frequência | `behavior.applyToAllies = true`; `behavior.applyToEnemies = true`; `behavior.enemyFrequencyFactor = 1.0` (a opção "mais nos inimigos" = 1,5) | E6 |
| `QT-38` | Dar fumaça ao líder de facção sem fumaça | Sim | `behavior.smokeSupplyIfNone = true` | E6 |
| `QT-39` | Usos do kit e kits médicos ao nascer | 3 usos; 1 kit médico; caixas reabastecem | `wounds.kitUses = 3`; `wounds.medkitsStart = 1` | E4 |
| `QT-40` | Rojões, granadas do lança-granadas, granadas de mão | Rojões e lança-granadas sim; granadas de mão não | `ammo.pickRockets = true`; `ammo.pickHandGrenades = false` | E2 |

## 6. Configuração da fase (nomes e padrões que valem, relatório §5)

```
modules:  wnd=true, amo=true, mrk=true, bhv=true
logging:  wnd="", amo="", mrk="", bhv=""
wounds:   applyToPlayer=true, applyToAllyAI=true, applyToEnemyAI=true, tickSec=0.25,
          woundedThreshold=0.6, woundedAimDamage=0.3, bleedPerSec=0.01, floorHealth=0.01,
          bandageHoldSec=3, bandageHeal=0.10, kitUses=3, medkitsStart=1, medkitHoldSec=6, medkitCap=1.0,
          regenDelaySec=10, regenPerSec=0.05, regenCap=0.6, aiRegen=true,
          downedTimeSec=45, aiDownedTimeSec=45, reviveRangeM=2.5, reviveHoldSec=5, reviveHealth=0.3,
          giveUpHoldSec=2, cancelOnFire=true, aiReviveSearchM=40, headLethalMinFraction=0,
          playerDamageScale=1.0, downedView="EDGES", offerSwapWhenAlone=false, giveUpKeepsBody=false,
          hudMode="ICON_EDGES", hudProgressBar=true, rosterShowDowned=true, summarySec=60
ammo:     radiusM=2, scanSec=0.5, maxSourcesPerScan=4, maxItemsPerScan=6, minFillFraction=0.25,
          includeBoxes=true, boxCooldownSec=30, pickRockets=true, pickHandGrenades=false,
          fromGroundStorages=false, notifyMode="GROUPED", notifyGroupSec=2, notifyDurationSec=3, summarySec=60
mark:     rangeM=1000, soldierSec=10, vehicleSec=20, pointSec=10, pickToleranceDeg=1.5,
          allyRadiusM=300, losHz=5, lostAfterSec=3, maxActive=3, focusSec=60,
          announce=true, announceCooldownSec=3, hideIntelOfMarkedSquad=true,
          style="BRACKETS", color=0xFFFFD23C, summarySec=60
behavior: applyToAllies=true, applyToEnemies=true, enemyFrequencyFactor=1.0, nearPlayerM=300,
          suppressThreshold=0.33, suppressedFireRateCoef=0.6,
          flankEnabled=true, flankMinMembers=4, flankCooldownSec=120, flankMaxConcurrent=2,
          flankOffsetM=80, flankTimeoutSec=90,
          smokeEnabled=true, smokeCooldownSec=60, smokeMinMoveM=40, smokeSupplyIfNone=true,
          rescueEnabled=true, abandonEnabled=true, abandonHealth=0.3, abandonOnFire=true, summarySec=60
```

As faixas de validação estão na E1 (CORE-T15). **`ARC_Assists`: nenhuma chave nova.** `autoAmmo` (INF-02) e `regen` (INF-01) já existem e passam a ter efeito. Depuração: a E0 acrescenta só `debugging.infProbe` (texto, padrão vazio).

## 7. Mapa de teclas da fase

| Contexto | Ação | Tipo | Padrão | Substitutas (ordem, conferidas na P7) | Quando |
|---|---|---|---|---|---|
| `ARC_InfContext` | `ARC_InfAct` | segurar | H | J → K → `,` | A pé ou em veículo, na escaramuça, sem painel, fora da sessão de piloto do `AER` |
| `ARC_InfContext` | `ARC_Mark` | clique | botão do meio (`mouse:button2`) | K → `.` | Idem; caído, não |

Com `.` a marcação não funciona nos assentos do helicóptero (é a altura da órbita, `D-73`); o implementador registra se cair nela. H e o botão do meio são do mod também no `ARC_FlightContext`, mas o `ARC_InfContext` não fica ativo na sessão de piloto.

## 8. Critério de saída da Fase 3

1. E0–E7 prontas pela definição de pronto revista (§0, item 6), com cada quadro "Critério → evidência no log" marcado.
2. Critérios de aceite de INF-01, INF-02 e INF-04 verificados pelo log e sem objeção do usuário.
3. **INF-05:** o último `Summary` do `BHV` numa sessão de 10 min em intensidade média tem `flanksNear ≥ 3` e `smokesNear ≥ 3`, e o usuário não discorda. Falta de fumaça por falta de granada (`smokeSkipped=noGrenade`) é desvio registrado, não falha. **Falas:** desvio aceito até a Fase 6 (`D-97`).
4. Sessões livres de 30 min em Everon e em Arland, intensidade média, sem erro de script do mod; `costMs` de cada módulo dentro do orçamento da E7.
5. Presets `RNF05-sem-wnd`, `-amo`, `-mrk`, `-bhv` sem erro.
6. Testes de ouro da EM 2, 6, 7 e 12, contextos (a) e (b), aprovados (`D-98`).
7. Fase 2 aprovada antes da E7 e do merge (`D-86`).
8. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o resultado da E0 e as assinaturas confirmadas pelo compilador; respostas do usuário às `QT-29` a `QT-40` registradas (ou o padrão mantido com a aceitação dele).
