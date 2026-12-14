> **Anexo da sabatina 6** ([`12-sabatina-6-2026-12-14.md`](12-sabatina-6-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

# Sabatina 6 — Parecer do Juiz B (arquitetura, regras e escopo)

> Pauta: `docs/tecnica/11-pauta-sabatina-6-fase-3.md`. Itens deste juiz: A1, A2, A4, A5, B4, B6, B7, B8, B9, C4, C5, D1, D3, D5, D7, E1, E7, E8, mais a coerência com `00`–`03`, com as decisões e com a especificação.
> Base lida: ramo atual (conteúdo do `fase-2-e0`), `CLAUDE.md`, `00`–`03`, `10-sabatina-5`, `fase-2/00-visao-geral.md`, a especificação inteira e o código citado abaixo.
> Numeração: as decisões propostas viram `D-74` em diante. **Os riscos começam em `R-35`, não em `R-32`**: `R-32`, `R-33` e `R-34` já existem em `02` (pauta, linha "Depois da sabatina..."). As questões viram `QT-17` em diante.

---

## 0. Fatos novos que mudam a pauta (com arquivo e linha)

| # | Fato | Onde | Consequência |
|---|---|---|---|
| F1 | **O evento `m_OnEntityDestroyed` não tem produtor.** `ARC_Runtime.NotifyEntityDestroyed` não é chamado por ninguém: desde a `D-44` não existe o `modded SCR_DamageManagerComponent`. O ART assina o evento e dispara `m_OnFireSupportKill` dentro dele, então **o crédito da `D-69` nunca dispara** | `Core/ARC_Runtime.c:51-55`; `Core/ARC_Hooks.c` (só `ArmaReforgerScripted`, helicóptero, personagem e veículo); `Support/ARC_FireSupportModule.c:55, 967-990` | A5 precisa consertar a fonte antes de criar um evento novo. Vira risco "ocorrido" (`R-NOVO-1`) |
| F2 | **F5 e Insert não estão livres na prática.** São `ARC_Debug3` (resumo do catálogo) e `ARC_Debug5` (**reinicia a escaramuça**). O contexto de depuração liga com `debugging.enabled`, e o `tools/jogar.bat` passa `-arcDebug`, que força essa chave. O usuário joga sempre assim | `chimeraInputCommon.conf:152, 176, 671`; `Input/ARC_Input.c:56`; `Core/ARC_Debug.c:43`; `Core/ARC_Runtime.c:61-69`; `tools/jogar.bat:21` | F5 e Insert ficam fora das teclas da Fase 3. A tabela de "teclas livres" de `01` §10 está errada |
| F3 | **Vírgula e ponto já foram usados** (`D-73`): altura da órbita, nos contextos de voo; `ç` e `~` no raio | `chimeraInputCommon.conf:491-560, 720` | Continuam livres **a pé e em veículo terrestre**, mas não nos assentos do helicóptero |
| F4 | **"Caído" conta como vivo em todo o código.** `ARC_Util.IsAlive` e `IsDeadOrNull` usam `IsDead()`. A elegibilidade da troca já exige `ECharacterLifeState.ALIVE` (cumpre a TRC-03 se caído for `INCAPACITATED`). Teto, contato, roda (T), guarnição do ART e líder do esquadrão tratam o caído como combatente | `Core/ARC_Util.c:125-139`; `Player/ARC_PossessionService.c:153-160`; `Player/ARC_BodySwapModule.c:248`; `Director/ARC_DirectorModule.c:122-140`; `Director/ARC_ContactTracker.c:42-61`; `Input/ARC_Input.c:102`; `Support/ARC_FireSupportModule.c:603`; `Director/ARC_Squad.c:45-51` | B8 decide regra por regra; é preciso um só predicado `ARC_Util.IsDowned` |
| F5 | **`01` e `03` ainda falam de carteira e recompensa** (`ARC_Wallet`, "única fonte de recompensa", "creditar a carteira", "a loja herdada já vende munição", "o `CLD_RIS` modifica `OnDamageStateChanged`"), tudo revogado pela `D-44` | `01` §1, §4.1 item 3, §6, §11; `03`, seção Fase 3 | Corrigir junto com a Fase 3 (seção 5 deste parecer) |
| F6 | **O processo mudou e só está escrito no `CLAUDE.md`**: o usuário só testa jogando (06/12), o agente faz os `H-xx`. `00` §1 e §8 ainda descrevem o humano no Workbench e o pedido de teste com roteiro. O próprio `CLAUDE.md` tem os dois textos (o bullet "Division of labour" contradiz o anterior). Não há `D-xx` registrando a mudança | `00-processo-e-regras.md:10-14, 138-147`; `CLAUDE.md`, "Hard rules" | Com o implementador assíncrono, isso vira decisão (`D-NOVA-7`) |
| F7 | **Faltam em `ARC_Assists` as chaves AER-13, AER-15, AER-16 e AER-17**, embora o `03` diga que todas as chaves da PRG-04 existem desde a Fase 1. A página F11 tem 16 itens mais o idioma em painel de 840 px (`TOP 70 + 17 × 40`): não cabem mais 4 linhas sem duas colunas | `Config/ARC_Settings.c:43-62`; `UI/ARC_AssistsPage.c:9-14` | Não é da Fase 3: a Fase 3 **não acrescenta linhas** (`autoAmmo` e `regen` já existem, com `ItemPhase` 3). Registrar para a Fase 2.1 |
| F8 | **O `INF` atual depende do `ESC`** e tem tick de 0,1 s | `Command/ARC_SquadCommandModule.c:74-84` | Ferimentos não podem morar nele (o jogador precisa de ferimentos mesmo sem o diretor) |
| F9 | **O comando "Curar" (INF-03-T10) usa o waypoint vanilla de cura e `CanBeHealed`** | `Command/ARC_SquadCommandModule.c:428-450, 558-590` | Com ferimentos ligados, "Curar" tem que pedir ao módulo de ferimentos |
| F10 | **Desenho no mapa só existe em `ARC_FireSupportMap`** (camada 9400), que depende da prova S6, ainda pendente (`R-34`). `ARC_MapMarkers` só lê o marcador do jogador | `Support/ARC_FireSupportMap.c:26, 252`; `World/ARC_MapMarkers.c:7-11` | O marcador da INF-04 no mapa herda o `R-34` |
| F11 | **Camadas de UI em uso:** 9400 (mapa do ART), 9490 (inimigos avistados), 9500 (lista do esquadrão, marcador do comando, zeragem, HUD de voo), 9600 (notificações), 10000/10001 (herdado) | `UI/*`, `Zero/ARC_ZeroModule.c:22`, `Flight/ARC_FlightHud.c:25` | Camadas novas na seção B7 e D3 |
| F12 | **Nenhum `ARC_Input` filtra corpo caído**, e os contextos `ARC_*` são ativados pelo mod a cada quadro, mesmo com os controles vanilla bloqueados | `Input/ARC_Input.c:10-70` | Caído no assento de artilheiro ainda dirigiria pelo WASD herdado (`R-NOVO-8`) |

---

## 1. Itens

Legenda do veredito: ✅ como proposto; 🔧 com ajuste; ❓ depende de prova; ❌ contra.

### A1 — Exceção ao portão de fases — 🔧 detalhar agora; implementar já, num ramo próprio, com três condições

**Veredito.** A pauta tem razão: o portão (`03`) bloqueia e a Fase 2 não passou no teste integrado. Mas a Fase 3 não depende do voo, e o pedido do usuário é exatamente que o implementador assíncrono tenha trabalho refinado na fila. Registrar como a `D-50`, com condições que protejam o que o portão quer proteger: aprendizado da plataforma antes de construir em cima, e uma medida limpa de desempenho.

**Proposta (`D-NOVA-1`):**
1. **Detalhamento agora** (pasta `fase-3/`), segunda exceção registrada ao portão, a pedido do usuário (14/12/2026).
2. **Implementação liberada em paralelo**, no ramo `fase-3`, criado a partir do `fase-2-e0` atual. Os ajustes de voo continuam no `fase-2-e0`. No início de cada sessão, o implementador faz merge `fase-2-e0 → fase-3` (só nesse sentido). Nada da Fase 3 volta ao `fase-2-e0`.
3. **Condições:**
   - (a) a E0 da Fase 3 (provas) roda antes de qualquer código de funcionalidade, e as linhas "decidir na E0" são reescritas com o resultado;
   - (b) **o teste integrado da Fase 3 e o merge no `master` só acontecem depois de a Fase 2 aprovada** (o mesmo papel do P3 na `D-50`): a medida de custo da Fase 3 não pode se misturar com a do voo;
   - (c) cada módulo novo tem chave em `modules.*`, de modo que o usuário (ou o implementador, lendo o log) desligue o que atrapalhar o teste do voo, sem tocar no código.
4. A Fase 2.1 continua depois da Fase 2 aprovada. A Fase 3 não espera por ela nem a bloqueia.

### A2 — Ordem das etapas — 🔧 base comum primeiro; ganhos rápidos antes do grosso da INF-01; INF-01 em duas etapas

**Veredito.** A ordem sugerida está quase certa. Dois ajustes:
- uma **E1 de base** (módulos vazios desligáveis, eventos, conserto do evento de destruição, teclas, configuração, predicado de caído): tudo o que as outras etapas compartilham entra uma vez só, compila e pode ser testado com `modules.* = false`;
- a **INF-01 dividida em duas** (estados e curativo; depois caído, reanimação e as regras com o diretor e a troca de corpo). É o maior risco (um `modded` de dano) e toca TRC, ESC, INF-03, VEH e AER.

A INF-02 e a INF-04 vêm antes da INF-01 de propósito: o usuário testa sem roteiro, então coisas pequenas e visíveis entregues cedo geram retorno enquanto a INF-01 amadurece. A INF-05 fica por último porque o socorro a feridos depende da INF-01 (`INF-05` "Socorro a feridos (INF-01)").

Ordem final na seção 3 deste parecer (E0 a E7).

### A4 — Módulos — 🔧 quatro módulos novos no `ARC_Core`, sem mexer no `INF` atual

**Veredito.** Não colocar ferimentos, munição, marcação e IA legível dentro do `INF` (`ARC_SquadCommandModule`):
- o `INF` depende do `ESC` (F8); ferimentos e munição têm que funcionar sem o diretor;
- os intervalos de tick são diferentes (0,1 s, 0,25 s, 0,5 s, 1 s);
- cada um precisa ser desligável sozinho (RNF-05). No processo novo isso pesa mais: é a válvula do usuário quando algo atrapalha o teste;
- há precedente: a INF-07 ganhou módulo próprio (`ZER`, `D-57`), e o morteiro também (`ART`, `D-60`).

Serviços (sem tick) não servem: ferimentos, varredura de munição, linha de visão do marcador e comportamento precisam de tick.

**Proposta (`D-NOVA-2`).**

| ID | Classe | Pasta | Requisito | Tick | Dependência dura | Dependência opcional (getter que pode ser `null`) |
|---|---|---|---|---|---|---|
| `WND` | `ARC_WoundModule` (+ `ARC_WoundState`, `ARC_WoundHud`) | `Infantry/` | INF-01 | 0,25 s | nenhuma | `ESC` (regras do diretor), `TRC` |
| `AMO` | `ARC_AmmoPickupModule` (+ `ARC_AmmoScavenger`) | `Infantry/` | INF-02 | 0,5 s | nenhuma | `WND` (recarga do kit nas caixas) |
| `MRK` | `ARC_MarkModule` (+ `ARC_MarkHud`, `ARC_MarkMap`) | `Infantry/` | INF-04 | 0,2 s (5 Hz, linha de visão) | nenhuma | `ESC` (esquadrões aliados para dar o conhecimento) |
| `BHV` | `ARC_AiBehaviorModule` (+ `ARC_FlankPlan`) | `Behavior/` | INF-05 | 1,0 s, com rodízio de `performance.squadsPerTick` | `ESC` | `WND` (socorro), `INF` (não mexer no esquadrão do jogador) |

- **Ordem no registro** (`ARC_ModuleRegistry.Build`): `ESC`, `TRC`, `INF`, `PRG`, `ART`, **`WND`, `AMO`, `MRK`, `BHV`**. Acrescentar no fim segue o precedente do `ART` e não muda o tick dos módulos aprovados. A ordem não importa para a correção: as consultas entre módulos são por getter, e uma morte decidida pelo `WND` é vista pelo `TRC` no tick seguinte (no máximo 0,25 s).
- **Getters no `ARC_Core`**: `GetWounds()`, `GetAmmoPickup()`, `GetMarks()`, `GetBehavior()`, no molde de `GetFireSupport()` (`Core/ARC_Core.c:668-671`).
- **Chaves**: `modules.wnd`, `modules.amo`, `modules.mrk`, `modules.bhv` (padrão `true`); `logging.wnd`, `logging.amo`, `logging.mrk`, `logging.bhv` (vazio = usa `level`). Linhas de log `[ARC][WND]`, `[ARC][AMO]`, `[ARC][MRK]`, `[ARC][BHV]`.
- **Estado por soldado** no `WND`: `ref map<IEntity, ref ARC_WoundState>`, criado sob demanda no primeiro dano, apagado na morte e no `OnSkirmishEnd`. O tick percorre só a lista de **estados ativos** (sangrando, regenerando, caído, em tratamento), nunca os ~90 soldados.
- **A lógica do `AMO` (`ARC_AmmoScavenger`) não depende do `ARC_Core`**: se o usuário quiser a recolha fora da escaramuça (`QT-NOVA-5`), basta embrulhá-la num `ARC_GlobalModule` com `ammo.scope`, no molde da `D-57`, sem reescrever.
- **Desligar qualquer um não pode gerar erro** (00 §9, item 4). Presets novos em `tools/testes/`: `RNF05-sem-wnd`, `RNF05-sem-amo`, `RNF05-sem-mrk`, `RNF05-sem-bhv` (padrão do `RNF05-sem-inf`).

### A5 — Recompensa pelo derrubado que morre depois — 🔧 consertar a fonte do evento de destruição e criar um evento único de crédito

**Veredito.** O molde da `D-69` está certo: evento agora, pagamento na Fase 4. Mas o evento da `D-69` nunca disparou (F1). Criar outro evento solto repetiria o defeito. A Fase 4 deve escutar **um** evento só, com o motivo.

**Proposta (`D-NOVA-3`):**
1. **Fonte única de destruição na escaramuça.** `ARC_SkirmishGameModeComponent.OnControllableDestroyed`, que já é ponto de entrada (`01` §4.1 item 1), passa a chamar `ARC_Runtime.NotifyEntityDestroyed(victim, instigator)` com o `Instigator` tirado do `SCR_InstigatorContextData` (**[API]**: confirmar o getter; plano B: mudar a assinatura do evento para `(IEntity victim, IEntity killer)` com `GetKillerEntity()`, que já é usado em `ARC_Core.c:559`). Não precisa de `modded` novo. Isso conserta a `D-69` sem tocar no código do ART.
2. **Árbitro de crédito**: serviço `ARC_KillCredit` (pasta `Core/`, sem tick, criado pelo `ARC_Core`) que assina `m_OnEntityDestroyed` e `m_OnFireSupportKill` e dispara **uma vez por vítima**:

```c
void ARC_KillCreditFn(IEntity victim, int reason, float factor);   // reason: ARC_EKillCredit
typedef func ARC_KillCreditFn;
typedef ScriptInvokerBase<ARC_KillCreditFn> ARC_KillCreditInvoker;
// ARC_Events: ref ARC_KillCreditInvoker m_OnKillCredited = new ARC_KillCreditInvoker(); // F3: a Fase 4 paga
enum ARC_EKillCredit { DIRECT, DOWNED_LATER, FIRE_SUPPORT }
```

   - `DIRECT` (fator 1,0): instigador = corpo atual do jogador (ou um veículo que ele opera).
   - `DOWNED_LATER` (fator 1,0): a vítima estava caída, foi derrubada pelo jogador (o `ARC_WoundState` guarda o último atacante relevante, `WND.GetDownedBy(victim)`) e morreu por sangramento ou fim do tempo de caído. Se outro soldado der o tiro final, o crédito é desse soldado: a Q3 fala só em "sangramento ou tempo caído".
   - `FIRE_SUPPORT` (fator `art.rewardFactor`): repassa o `m_OnFireSupportKill` (que continua existindo, para não mexer no código aprovado da Fase 1.2).
   - Uma vítima já creditada não é creditada de novo (conjunto de vítimas limpo a cada 60 s).
3. **Log verificável**: `[ARC][CORE] Kill credited: reason=DOWNED_LATER victim=<prefab> factor=1.0`. Com o `WND` desligado, `DOWNED_LATER` simplesmente não ocorre.
4. **Ganchos para fases futuras** (só eventos, nenhuma funcionalidade):
   - `m_OnCharacterDowned(IEntity victim, IEntity attacker)`: ATM-02 "aliado caído" (Fase 6) e estatísticas da PRG-01;
   - `m_OnCharacterRevived(IEntity revived, IEntity reviver)`: REQ-01 "Resgatar soldado aliado caído: 15 PR" (Fase 4) e "resgates" da PRG-01.

### B4 — Tecla de curativo (segurar 3 s) — [U] — 🔧 uma tecla de "ação de ferimento", que muda conforme a situação

**Veredito.** F5 e Insert estão fora (F2). Vírgula e ponto ficam na mão do mouse e não servem para segurar 3 s andando. A melhor solução é **uma só ação** `ARC_InfAct` (segurar), que faz a coisa óbvia na hora:
1. caído: segurar `wounds.giveUpHoldSec` (2 s) = desistir (B6);
2. mirando um aliado caído a até `wounds.reviveRange` (2,5 m): segurar 5 s = reanimar;
3. sangrando, ou com vida abaixo de 60%: segurar 3 s = curativo (um uso do kit);
4. com vida acima de 60% e kit médico: segurar 6 s = kit médico até 100% (se a B5 confirmar o kit médico).

Uma tecla a menos para decorar, e nada de conflito entre as quatro situações. A dica na tela diz o que ela vai fazer (B7).

**Teclas — mapa por contexto (estado do ramo atual):**

| Contexto | Teclas ocupadas pelo mod |
|---|---|
| Sempre (escaramuça) | F10, F11, T |
| Depuração (sempre ligada no `jogar.bat`) | F3, F4, F5, Delete, Insert, Num8, `\` |
| Herdado, global | F6, F7; com a loja aberta: `=`, `-`, PgUp, PgDn, Home, End, Num1/3/7/9 |
| Herdado, posto de artilheiro | W, A, S, D, Shift esq., Ctrl esq., Caps Lock, R |
| Zeragem (mirando a pé) | N |
| Piloto (voo) | W, A, S, D, Q, E, Shift, Ctrl, H, N, I, J, U, Y, `.`, `,`, `ç`, `~`, Num8/2/6/4, eixo do mouse, botões do mouse 3/4/5 (`button2..4`) |
| Outros assentos do helicóptero | N, I, J, U, Y, `.`, `,`, `ç`, `~`, Num8/2/6/4 |
| Menu do mod | setas, Enter, Backspace, Esc, Espaço |
| Vanilla conhecido (`R-08`, `QT-05`, `D-73`) | G (menu de rádio), X (sair do veículo), V (arma da torre), C (pairar automático), Alt (olhar livre), botão direito (zoom), Ctrl + roda (escotilha) |

**Candidatas a pé**, a conferir contra os contextos de personagem e de arma do vanilla na E0 (`python tools/vanilla.py grep "KC_H"` etc., verificação estática, sem jogo): **H, J, K, `,`, `.`, botão do meio do mouse**. H e J só são do mod no assento do piloto, e o `ARC_InfContext` não fica ativo ali.

**Proposta:** ação `ARC_InfAct`, tipo segurar, contexto novo `ARC_InfContext`, ativo com o jogador na escaramuça, sem painel aberto e **fora** da sessão de piloto do `AER`. Padrão **H**; se a E0 achar H num contexto vanilla de personagem, a primeira livre de J → K → `,` (o implementador registra a escolha e o motivo). Andar não cancela; atirar ou trocar de arma cancela (`wounds.cancelOnFire = true`).

**Pergunta ao usuário (`QT-NOVA-1`):**
> "Para fazer o curativo, você segura uma tecla por 3 segundos. A mesma tecla serve para reanimar um colega caído (mirando nele) e para desistir quando você estiver caído. Qual tecla prefere?"
> - (a) **H** (perto da mão esquerda; só é usada pelo mod no assento do piloto);
> - (b) J;
> - (c) vírgula.
>
> **Padrão: (a) H**, porque fica ao alcance sem tirar a mão do mouse e não conflita com nada a pé. Se o jogo usar H para outra coisa, o mod passa para J e avisa.
> E: "Dá para andar enquanto faz o curativo?" **Padrão: sim; atirar cancela.**

### B6 — Jogador caído — [U] — 🔧 tela de caído com tempo, quem vem socorrer e "segure para desistir"; troca de corpo só depois

**Regras fixas (spec e decisões, não são de gosto):**
- tempo `wounds.downedTimeSec = 45` (a PRG-03 da Fase 6 troca por dificuldade: 60/45/30 s; ler sempre por um getter `WND.GetDownedTime(isPlayer)`, gancho para a Fase 6);
- a IA aliada próxima tenta reanimar (E5); enquanto isso, **a troca de corpo não é oferecida** (INF-01). O `TRC` já se comporta assim, porque o caído não é morto para `IsDeadOrNull` (F4): o `TRC` só age quando o corpo morre;
- **desistir = o corpo morre** (crédito ao último atacante, se houver); a partir daí vale o fluxo normal de morte (`DEAD_DELAY`, tela de troca ou troca automática, `TRC-01`);
- o fim do tempo também mata o corpo;
- caído, nenhuma ação `ARC_*` funciona além de desistir e de F11 (`ARC_Input` filtra, F12); a roda (T) é recusada.

**O que o jogador vê (proposta de padrão):** tela escurecida nas bordas (forte, não preta), no centro-baixo um contador "Caído · 32 s", a linha "Ivanov vem te socorrer · 18 m" quando um aliado foi designado (ou "Nenhum aliado por perto"), e a dica "Segure H para desistir". Se o vanilla forçar a tela preta da inconsciência (prova da E0), o texto do mod fica por cima do efeito vanilla (plano B).

**Pergunta ao usuário (`QT-NOVA-2`):**
> "Quando você cai (vida zerada sem tiro na cabeça), tem 45 s para ser socorrido. Três coisas:
> 1. O que você vê? (a) a visão normal, com as bordas escurecidas, o tempo e quem está vindo te socorrer; (b) a tela quase preta do próprio jogo, só com o tempo; (c) a visão normal sem informação nenhuma.
> 2. Se nenhum aliado estiver por perto, a troca de corpo é oferecida logo ou você espera o tempo? (a) espera ou desiste segurando H; (b) oferece logo.
> 3. Ao desistir, seu corpo antigo: (a) morre na hora; (b) fica caído no chão, e um aliado ainda pode reanimá-lo (ele volta ao esquadrão como IA)."
>
> **Padrão: 1(a), 2(a), 3(a).** Motivos: (1a) cumpre a legibilidade sem deixar 45 s de tela preta (pilar 1); (2a) é o texto da INF-01 ("só ao fim do tempo ou se o jogador desistir"), e desistir resolve em 2 s; (3a) é o fluxo mais simples, e o corpo caído como IA ocuparia vaga do teto por até 45 s.
> A resposta troca só chaves: `wounds.downedView` (`"EDGES"`, `"VANILLA"` ou `"NONE"`), `wounds.offerSwapWhenAlone` (`false`), `wounds.giveUpKeepsBody` (`false`).

### B7 — Indicador na tela — [U] — 🔧 ícone pequeno com uma palavra acima da lista do esquadrão; bordas escurecidas por estado; nada ligado a acertos

**Regras fixas (§1.4 e `01` §8):**
- o indicador mostra **o estado do próprio jogador**. Muda só quando o **estado** muda (entrar em "Ferido" ao passar de 60%, "Sangrando", "Caído"). Nenhum piscar ou som a cada tiro recebido;
- **nunca** há indicação do estado de ferimento de outro soldado, sobretudo do inimigo: um inimigo "caído" não ganha ícone, cor nem som, porque seria confirmação de acerto ou de abate (§1.4). Essa regra vale também para o marcador da INF-04 (D3) e para os "V" da `D-73`;
- a lógica fica no `WND`; a UI (`ARC_WoundHud`, atualizada a cada quadro pelo `ARC_Input`, no padrão do `ARC_SquadRosterHud`) só lê `WND.GetPlayerView()` (estado, segundos de caído, progresso da ação, nome e distância de quem socorre, usos do kit) (`D-17`).

**Camadas:** escurecimento das bordas em **9300** (abaixo de tudo do mod); ícone, barra de progresso e textos de caído em **9500** (HUD da escaramuça). Notificações continuam no 9600.

**Lista do esquadrão (INF-06):** o caído é "vivo" (conta no `vivos/total`) e ganha o sufixo " · caído" (cor de aviso). Isso ajuda a legibilidade sem violar a §1.4, porque é o esquadrão do próprio jogador.

**Pergunta ao usuário (`QT-NOVA-3`):**
> "Como você quer ver o seu estado de ferimento?
> - (a) um ícone pequeno com uma palavra ('Ferido', 'Sangrando'), no canto inferior esquerdo, logo acima da lista do esquadrão, mais as bordas da tela escurecidas (leve quando ferido, pulsando devagar quando sangra);
> - (b) só as bordas escurecidas, sem ícone;
> - (c) o ícone com a porcentagem de vida."
>
> "Durante o curativo, aparece uma barra de 3 s perto do ícone?" e "Na lista do esquadrão, o soldado caído aparece com ' · caído'?"
> **Padrão: (a), com barra e com ' · caído'.** Motivo: é o texto da INF-01 ("um ícone e o escurecimento das bordas"); a porcentagem vira um número a vigiar, contra o pilar 5. Chaves: `wounds.hudMode` (`"ICON_EDGES"`, `"EDGES"`, `"ICON_HEALTH"`), `wounds.hudProgressBar` (`true`), `wounds.rosterShowDowned` (`true`).

**Textos (`ARC_Loc`):**

| Chave | pt_br | en |
|---|---|---|
| `wnd.state_wounded` | Ferido | Wounded |
| `wnd.state_bleeding` | Sangrando | Bleeding |
| `wnd.state_downed` | Caído · %1 s | Down · %1 s |
| `wnd.reviver_coming` | %1 vem te socorrer · %2 m | %1 is coming · %2 m |
| `wnd.no_reviver` | Nenhum aliado por perto | No ally nearby |
| `wnd.hint_give_up` | Segure %1 para desistir | Hold %1 to give up |
| `wnd.hint_bandage` | Segure %1: curativo (%2 usos) | Hold %1: bandage (%2 uses) |
| `wnd.hint_revive` | Segure %1: reanimar %2 | Hold %1: revive %2 |
| `wnd.no_kit` | Sem kit de primeiros socorros | No first aid kit |
| `wnd.kit_refilled` | Kit de primeiros socorros reabastecido | First aid kit refilled |
| `wnd.roster_downed` | · caído | · down |

### B8 — IA inimiga e as regras do mod (teto, contato, limpeza, troca de corpo) — 🔧 regra por regra

Um só predicado: **`ARC_Util.IsDowned(IEntity e)`** = `WND.IsDowned(e)` quando o `WND` existe; senão `GetLifeState() == ECharacterLifeState.INCAPACITATED` (cobre a inconsciência vanilla com o `WND` desligado ou com `wounds.applyToEnemyAI = false`). `IsAlive` continua como está (caído = vivo); cada regra abaixo escolhe o predicado explicitamente.

| Regra | Decisão | Onde muda | Por quê |
|---|---|---|---|
| **Teto (`D-34`)** | O caído **ocupa vaga** até morrer | nada (já é assim, `ARC_DirectorModule.c:122-140`) | Ele pode voltar com 30% de vida; liberar a vaga e depois reanimá-lo estouraria o teto, que é rígido sem exceção |
| **Liberar vaga (`D-22`)** | Esquadrões inteiros, longe e fora da vista, inclusive os caídos deles | nada | Mesma regra |
| **Contato (`D-09`, ESC-05)** | Inimigo caído **não** conta como contato | `ARC_ContactTracker.EnemyWithin` e o contato do `ARC_EnemyIntel` (`intelContactM`) | O jogador ao lado de um inimigo caído não está em combate; senão o ESC-05 nunca dispara |
| **Esquadrão** | Os caídos continuam membros (`m_aMembers`), mas o planejador conta "combatentes" = vivos e não caídos. Esquadrão só de caídos não recebe ordem nova nem é desviado | `ARC_OrderPlanner`, `ARC_ContactTracker` (desvio) | Ordens para quem não pode andar desperdiçam o tick |
| **Líder** | `ARC_Squad.GetLeader()` pula o caído (o vanilla pode manter o caído como líder do `AIGroup`) | `Director/ARC_Squad.c:45-60` | O "V" da `D-73` e as ordens usam a posição do líder |
| **Limpeza (ESC-03)** | Nunca registra caído. Registra quando ele **morre**; a morte pelo `WND` tem que passar pelo `OnControllableDestroyed` (prova na E0). Se não passar, o `WND` chama `director.GetCleanup().RegisterBody(e)` | `WND` | Corpo só é corpo morto |
| **Troca de corpo (TRC-03)** | Caído não é elegível | já é assim (`ARC_BodySwapModule.c:248` exige `ALIVE`), mais `!IsDowned` explícito, caso o B1 escolha um estado próprio que não use `INCAPACITATED` | TRC-03 |
| **Recolha de munição (INF-02)** | Só de **mortos**, nunca de caídos | `AMO` | INF-02 fala de corpos |
| **Guarnição do morteiro** | Time com a guarnição toda caída = "fora de ação": pedidos recusados com `art.team_down`, sem recriar | `ARC_FireSupportModule.c:603` (uma linha) | Senão o pedido espera em silêncio (`R-29`) |
| **Roda (T)** | Recusada com o jogador caído; "Curar" com o `WND` ligado pede ao `WND` (`RequestTreat(medic, patient)`); sem o `WND`, o waypoint vanilla de hoje | `ARC_Input.c:102`; `ARC_SquadCommandModule.c:428-450, 558` | F9 |
| **§1.4** | Nada visível muda no inimigo quando ele cai ou morre (sem ícone, cor, som; o marcador da INF-04 não some) | `MRK`, `ARC_EnemyIntel` | Confirmação de acerto é proibida |
| **`applyToEnemyAI = false`** | O inimigo segue o vanilla puro (inclusive a inconsciência vanilla, se o modo de jogo permitir); as regras acima continuam valendo pelo `IsDowned` | `WND` | `D-16`, Q3 |

Chaves: `wounds.applyToPlayer = true`, `wounds.applyToAllyAI = true`, `wounds.applyToEnemyAI = true`, `wounds.aiDownedTimeSec = 45` (separado do jogador, porque a PRG-03 muda só o do jogador).

### B9 — Fora da escaramuça — 🔧 `modded` com passagem direta, bandeira estática e restauração registrada

**Veredito.** O `WND` é um `ARC_Module`, então só existe com o `ARC_Core` (`D-37`). O risco está no `modded` de dano de personagem (A3, juiz A), que é global como todo `modded`.

**Regras (`D-NOVA-5`):**
1. **O `modded` não tem lógica**: chama `super` sempre e só repassa a `ARC_WoundModule.Static...` quando a bandeira estática `ARC_WoundModule.s_bActive` é verdadeira. A bandeira só liga no `OnSkirmishStart` do `WND` e desliga no `OnSkirmishEnd`, no `Shutdown` e no `ARC_Core.Destroy`. Custo fora da escaramuça: um teste de `bool` por evento de dano.
2. **Tudo o que o `WND` muda no vanilla fica registrado e volta.** Escalas de regeneração, sangramento, permissão de inconsciência e oscilação, por personagem: o `ARC_WoundState` guarda o valor original no primeiro toque. No `OnSkirmishEnd`, ao desligar `regen` no F11 (só a regeneração) e no `Shutdown`, restaura tudo. Log: `[ARC][WND] Restored vanilla on N characters`.
3. **Nada no prefab do modo de jogo que vaze**: se a E0 mostrar que a inconsciência depende de uma opção do modo de jogo, a mudança vai no `ARC_GameMode_Skirmish.et`, que só existe nos mundos do mod.
4. **`modules.wnd = false`**: o `modded` continua compilado e passa direto; o "Curar" volta ao waypoint vanilla; `IsDowned` cai no `INCAPACITATED` vanilla.
5. **Critérios pelo log:**
   - num cenário vanilla (Game Master ou Conflict) com o mod carregado, nenhuma linha `[ARC][WND]`;
   - com `modules.wnd = false`, a linha `Module initialized: WND` não aparece e nenhuma exceção tem `ARC_Wound` na pilha;
   - ao encerrar a escaramuça, aparece `Restored vanilla on N characters`.

### C4 — Notificação de munição — [U] — ✅ uma linha agrupada, curta

**Proposta:** recolhas dentro de `ammo.notifyGroupSec = 2` viram **uma linha** por tipo (máximo 2 tipos por linha), com duração `ammo.notifyDurationSec = 3` (menor que os 4 s padrão, para não empurrar mensagens importantes). Pelo `ARC_Notify` (`D-12`), nunca por dica vanilla. O nome vem do item (nome de exibição do carregador; o calibre só se a E0 achar a API, senão o nome).

| Chave | pt_br | en |
|---|---|---|
| `amo.picked_one` | +%1 %2 | +%1 %2 |
| `amo.picked_two` | +%1 %2 · +%3 %4 | +%1 %2 · +%3 %4 |
| `amo.inventory_full` | Inventário cheio: munição deixada | Inventory full: ammo left behind |

(`amo.inventory_full` aparece no máximo uma vez a cada 30 s.)

**Pergunta ao usuário (`QT-NOVA-4`):**
> "Quando você passa por um corpo e pega munição sozinho, como quer ser avisado?
> - (a) uma linha curta, juntando o que pegou em 2 segundos: '+3 carregadores 5,45 mm';
> - (b) uma linha por item pego;
> - (c) nenhum aviso."
>
> **Padrão: (a), 3 s na tela.** É o exemplo da própria INF-02, sem encher a tela quando você passa por três corpos seguidos. Chaves: `ammo.notifyMode` (`"GROUPED"`, `"EACH"`, `"NONE"`), `ammo.notifyDurationSec`.

### C5 — Onde a recolha vale — 🔧 a pé, na escaramuça, só de mortos e de caixas, com limite por caixa

**Proposta (`D-NOVA-6`, parte C):**
- **só a pé** (nenhum assento de veículo) e **só na escaramuça** (`D-37`, módulo no `ARC_Core`);
- **fontes:** corpos **mortos** (de qualquer facção; a compatibilidade decide) e caixas de munição. Nunca de caídos, nunca do inventário de um vivo;
- **raio** `ammo.radius = 2`, varredura a `ammo.intervalSec = 0,5`, no máximo `ammo.maxSourcesPerScan = 4` fontes e `ammo.maxItemsPerScan = 6` itens por varredura (C6, juiz A);
- **parada:** não recolhe com painel aberto nem com o jogador caído;
- **caixas** (`ammo.includeBoxes = true`): se a caixa for de arsenal infinito (vanilla), no máximo uma recolha por caixa a cada `ammo.boxCooldownSec = 30`. Sem isso, encostar na caixa vira munição infinita sem gesto (`R-NOVO-10`);
- **kit de primeiros socorros:** com o `WND` ligado, a mesma varredura recarrega os usos do kit numa caixa de suprimento (`WND.RefillKit(player)`). Atenção à coerência com a B5 (juiz A): a INF-02 diz que "itens que não são munição continuam exigindo interação manual". Se a B5 escolher "bandagens do inventário = usos", recolher bandagens automaticamente viola a INF-02; com o contador do mod (B5 opção a), não há conflito. Recomendo a opção (a) também por isso;
- **gancho da Fase 4** (SEQ-02, "lançamento de suprimentos: caixa com munição... e kits de primeiros socorros"): a caixa criada pela SEQ-02 é só mais uma fonte para o `AMO`. Nada a fazer agora.

**Pergunta ao usuário, opcional (`QT-NOVA-5`):**
> "A zeragem automática vale em qualquer cenário. Quer a recolha automática de munição também fora da escaramuça (Conflict, Game Master)?"
> - (a) só na escaramuça;
> - (b) em qualquer cenário.
>
> **Padrão: (a)**, pela regra `D-37`. A (b) é barata depois (módulo global com `ammo.scope`, no molde da `D-57`) e não muda a arquitetura.

### D1 — Tecla de marcação — [U] — 🔧 botão do meio do mouse se o vanilla não o usar a pé; senão uma tecla

**Fatos:** no helicóptero, o botão do meio é o modo ataque (`D-72`, `ARC_AerAttack`, `chimeraInputCommon.conf:615`). A `D-72` registra que o vanilla usa o botão do meio para alternar a mira colimadora com zoom ativo, então há chance de o vanilla usá-lo também a pé, na mira (onde a marcação acontece). O vanilla não tem um "ping" conhecido do projeto; a E0 confere.

**Proposta:** ação `ARC_Mark` (clique), no `ARC_InfContext` (fora do piloto). Padrão **botão do meio do mouse** se a E0 mostrar que a ação vanilla nele não existe nos contextos de personagem ou de arma a pé. Senão, a primeira livre de **K → `.`**. Com `.`, a marcação não funciona nos assentos do helicóptero (é a altura da órbita); o implementador registra.

**Pergunta ao usuário (`QT-NOVA-6`):**
> "Para marcar o inimigo que você está mirando (os aliados por perto passam a saber dele e um avisa no rádio), qual botão?
> - (a) botão do meio do mouse (o mesmo do modo ataque no helicóptero);
> - (b) K;
> - (c) ponto."
>
> **Padrão: (a)**, porque é o gesto comum de "ping" e não tira a mão do teclado de movimento. Se o jogo já usar o botão do meio a pé, o mod usa K e avisa.

### D3 — Marcador — [U/J] — 🔧 colchetes amarelos com distância; o marcador ignora a morte do alvo

**Regras fixas [J]:**
- **diferente do "V" vermelho da `D-73`**, que é informação passiva e imprecisa (erro de ~50 m). O marcado é preciso e ativo;
- **§1.4: o marcador não reage a acerto, queda nem morte.** Dura o tempo fixo (`mark.durationSoldierSec = 10`, `mark.durationVehicleSec = 20`, `mark.durationPointSec = 10`) e acompanha a entidade enquanto o jogador a vê (`D6`, juiz A). Se o alvo cair ou morrer, o marcador continua igual, no corpo ou na última posição, até o tempo acabar. Sumir ou mudar de cor na morte seria confirmação de abate;
- marcar um aliado marca o **ponto**, não o aliado;
- no máximo `mark.maxMarks = 4` ao mesmo tempo; o mais antigo sai. Marcar de novo o mesmo alvo renova o tempo;
- lógica no `MRK`; desenho no `ARC_MarkHud` (camada 9500, padrão do `ARC_WorldMarker`) e no `ARC_MarkMap` (padrão do `ARC_FireSupportMap`, copiado com citação de linhas). **Não refatorar o mapa do ART agora**: ele depende da S6, que está pendente (`R-34`). A extração de uma classe comum fica registrada como dívida;
- **API pública** `ARC_MarkModule.Mark(IEntity target, vector pos, ARC_EMarkSource source)` com `source` ∈ {`PLAYER`, `SUPPORT`}: o drone da SEQ-02 (Fase 4, "revela e marca (ver INF-04)") reutiliza sem mudar o `MRK`. Evento `m_OnTargetMarked(IEntity target, vector pos, int source)` para a ATM-02 (Fase 6).

**Pergunta ao usuário (`QT-NOVA-7`):**
> "Como é o marcador do inimigo que você marcou?
> - (a) colchetes amarelos '[ ]' em volta do alvo, com a distância embaixo, e um ponto amarelo no mapa;
> - (b) um losango amarelo acima do alvo, com a distância;
> - (c) só no mapa."
>
> **Padrão: (a).** Amarelo separa do "V" vermelho; colchetes são só texto ASCII (a fonte RobotoCondensed não garante o losango). Chaves: `mark.style` (`"BRACKETS"`, `"DIAMOND"`, `"MAP_ONLY"`), `mark.color` (ARGB).

### D5 — Anúncio no rádio — ✅ notificação de texto até a Fase 6

**Proposta:** como a `D-33`, pelo `ARC_Notify`: `"Ivanov: Contato, noroeste, 300 metros!"`. Direção em 8 pontos e distância **a partir do jogador** (é ele quem lê), arredondada a 50 m. O nome é o de um aliado que recebeu o conhecimento (identidade, como a `D-56`). Se nenhum aliado estava a até `mark.aiShareRadius = 300` m, não há fala; o marcador aparece mesmo assim. No máximo uma fala a cada `mark.announceCooldownSec = 3`. A voz é da ATM-02 (Fase 6), que vai escutar `m_OnTargetMarked`.

**Coerência:** a `D-73` diz que a fala de contato dos "V" "fica para a Fase 3, junto da INF-04 e da ATM-02". A ATM-02 é da Fase 6. Proponho corrigir a `D-73`: na Fase 3, só a marcação ativa anuncia (texto). Os "V" passivos não anunciam (encheriam as notificações a cada 3 s).

| Chave | pt_br | en |
|---|---|---|
| `mrk.announce` | %1: Contato, %2, %3 metros! | %1: Contact, %2, %3 meters! |
| `mrk.dir_n` … `mrk.dir_nw` | norte, nordeste, leste, sudeste, sul, sudoeste, oeste, noroeste | north, northeast, east, southeast, south, southwest, west, northwest |
| `mrk.no_target` | Nada para marcar | Nothing to mark |

### D7 — Relação com a `D-73` — [U/J] — 🔧 convivem; enquanto há marca, o "V" daquele esquadrão some

**Fato [J]:** a INF-04 injeta o alvo na percepção da IA aliada; o `ARC_EnemyIntel` lê justamente essa percepção. Então, marcar faz nascer o "V" do esquadrão marcado automaticamente, a até ~50 m do marcador amarelo. Dois ícones para a mesma coisa confundem.

**Proposta:** as duas convivem. O `ARC_EnemyIntel` consulta `MRK.IsSquadMarked(leader ou membro)` e **esconde o "V" desse esquadrão enquanto a marca durar**: o preciso vence o impreciso. Sem `MRK`, nada muda.

**Pergunta ao usuário (`QT-NOVA-8`):**
> "Já existe o 'V' vermelho dos inimigos que os aliados viram. Quando você marca um inimigo, o 'V' do grupo dele:
> - (a) some enquanto a sua marca durar (fica só a marca amarela);
> - (b) continua aparecendo junto;
> - (c) a sua marca substitui o 'V' para sempre naquele grupo."
>
> **Padrão: (a).** Motivo: um ícone por ameaça; a marca é mais precisa e dura pouco, então o 'V' volta sozinho. Chave: `mark.hideIntelOfMarkedSquad = true`.

### E1 — Falas contextuais — ✅ confirmar Fase 6; não suprimir as falas vanilla

**Proposta (`D-NOVA-8`):** a Fase 3 **não** implementa falas (ATM-02, Fase 6), como a `D-33` fez com a roda. Também não substitui por texto: as falas da INF-05 ("recarregando", "granada", "cobrindo") a cada poucos segundos inundariam o `ARC_Notify` e contrariam a §5 (preferir o diegético). Se a IA vanilla já fala sozinha nos grupos do mod, ótimo: o mod não desliga nada. A E0 só registra no log se o `SCR_AICommsHandler` (ou o que existir) está presente nos agentes do mod, para a Fase 6 saber de onde partir. O critério "falas contextuais" da INF-05 fica **parcial**, registrado no teste integrado como desvio aceito até a Fase 6, igual ao da roda.

### E7 — Amigo e inimigo — [U] — 🔧 os dois lados, com uma regra fixa: o esquadrão que o jogador lidera não age sozinho

**Regra fixa [J] (pilar 3, "controle total do jogador", e INF-03):** o `BHV` **não divide nem dá ordens** ao esquadrão que o jogador lidera (`m_bPlayerLeads`) nem a um esquadrão com ordem `PLAYER_COMMAND`. Nesse esquadrão, o `BHV` só faz duas coisas: socorrer o jogador caído (INF-01 manda) e sair de veículo muito danificado (sobrevivência). Flanqueio e fumaça no esquadrão do jogador só existirão se uma ordem dele pedir (uma evolução futura do "Atacar ali", fora da Fase 3).

**Pergunta ao usuário (`QT-NOVA-9`):**
> "A IA nova vai flanquear (parte segura o fogo, parte contorna), jogar fumaça para atravessar campo aberto, socorrer os caídos e abandonar veículos quase destruídos. Isso vale para:
> - (a) os dois lados (aliados e inimigos);
> - (b) só os inimigos (os aliados ficam como no jogo normal);
> - (c) os dois lados, mas os inimigos com mais frequência, para você ver o padrão."
>
> "O seu próprio esquadrão nunca flanqueia sozinho; só obedece às suas ordens e ao socorro." (informativo)
> **Padrão: (a)**, que é o texto da INF-05 ("IA amiga e inimiga"). Chaves: `behavior.applyToAllies = true`, `behavior.applyToEnemies = true`, `behavior.enemyFrequencyFactor = 1.0` (a opção c vira 1,5).

### E8 — Critério de aceite pelo log — 🔧 cada módulo escreve eventos e um resumo por minuto; o critério vira uma conta no log

**Veredito.** "Um observador identifica 3 flanqueios e 3 fumaças" não é verificável com o usuário jogando sem roteiro. O log precisa dizer o que aconteceu **perto do jogador e visível para ele**, e o usuário só confirma a impressão ("vi a IA flanqueando?").

**Proposta (`D-NOVA-7`, parte de critérios):**
1. **Linha por acontecimento** (INFO), com distância ao jogador e se estava na vista no início (orçamento de `ARC_Visibility`, nunca traçado extra além do orçamento):
   - `[ARC][BHV] Flank start squad=12 side=ENEMY fix=3 move=2 dist=180 seen=1`
   - `[ARC][BHV] Flank end squad=12 result=REJOINED|TIMEOUT|WIPED dur=74s`
   - `[ARC][BHV] Smoke squad=7 side=ALLY reason=CROSSING|RESCUE dist=220 seen=0`
   - `[ARC][BHV] Rescue start|done|abort medic=... patient=... dist=...`
   - `[ARC][BHV] Abandon vehicle=... crew=3 health=0.22`
2. **Resumo a cada `behavior.summarySec = 60`**, igual nos quatro módulos:
   - `[ARC][BHV] Summary t=600s flanks=5 flanksNear=3 smokes=4 smokesNear=3 rescues=2 abandons=1 suppressed=19 costMs=0.4`
   - `[ARC][WND] Summary t=600s downed=9 revived=4 bledOut=3 headKills=2 playerDowned=1 active=6 costMs=0.2`
   - `[ARC][AMO] Summary t=600s pickups=7 items=19 sources=5 full=1 costMs=0.1`
   - `[ARC][MRK] Summary t=600s marks=6 sharedTo=14 announced=5 losLost=2 costMs=0.1`
   ("Near" = até 300 m do jogador; `costMs` = média por tick, como o ART já mede.)
3. **O critério da INF-05 vira**: numa sessão de 10 min em intensidade média, o último `Summary` do `BHV` tem `flanksNear ≥ 3` e `smokesNear ≥ 3`, e o usuário não discorda. Se faltar fumaça por falta de granada (E3, juiz A), o log diz `smokeSkipped=noGrenade` e isso vira desvio registrado, não falha.
4. **`tools/log.sh` ganha uma seção** "== Resumo por módulo", com o último `Summary` de cada módulo. O implementador lê isso depois de cada sessão do usuário.
5. **Frequências raras sob controle:** presets em `tools/testes/F3-*` (por exemplo, `F3-bhv` com `behavior.flankCooldownSec` baixo e intensidade alta) para que, numa sessão curta e livre, o usuário veja o comportamento sem seguir passos.
6. **Mesma lógica nas outras requisições**, com um quadro "Critério → evidência no log" em cada etapa:

| Critério da especificação | Evidência no log |
|---|---|
| INF-01: sangrando perde 1%/s; curativo de 3 s para e devolve 10% | `[ARC][WND] Player state BLEEDING→WOUNDED health=0.47→0.57 kit=2` |
| INF-01: regenera até 60% a 5%/s depois de 10 s | `[ARC][WND] Regen start` / `Regen stop health=0.60` |
| INF-01: caído morre em 45 s sem socorro; IA aliada tenta reanimar | `Downed victim=player by=<prefab>`, `Rescue start medic=…`, `Revived` ou `Bled out after 45.0s` |
| INF-01: tiro na cabeça acima do limite mata direto | `Head kill (no downed) victim=…` |
| INF-02: recolhe compatível até o limite | `[ARC][AMO] Picked 3x <item> from body dist=1.6` / `Inventory full` |
| INF-04: marca, compartilha a 300 m, perde de vista por 3 s | `[ARC][MRK] Mark target=<prefab> dist=430 shared=3 announced=1` / `LOS lost 3.0s: frozen at …` |
| TRC-03: caído não é elegível | `[ARC][TRC] Candidates n=… excludedDowned=…` |
| ESC-05: caído não é contato | `[ARC][ESC] Contact … (downed ignored=2)` (DEBUG) |
| Crédito (A5) | `[ARC][CORE] Kill credited: reason=…` |

---

## 2. Coerência com `00`–`03`, decisões e especificação

| # | Ponto | Proposta |
|---|---|---|
| K1 | `00` §1, §3 e §8 descrevem o humano no Workbench e o pedido de teste com roteiro; o `CLAUDE.md` diz que o usuário só joga (06/12), e tem o bullet antigo "Division of labour" em contradição. Não há `D-xx` | `D-NOVA-7`: registrar. `00` §1: o humano só testa jogando; o agente faz os `H-xx` quando uma ferramenta permitir (`.et`, `.conf`, `.meta`, banco de recursos). `00` §8 vira **"Nota de entrega"**: o que mudou, o que experimentar à vontade (sem passos), os padrões [U] em uso e onde trocar, e o que o agente vai ler no log. Corrigir o bullet "Division of labour" do `CLAUDE.md` |
| K2 | `00` §9 exige "todos os testes da etapa passaram com o humano" | Trocar por: compila; o quadro "Critério → evidência no log" da etapa foi conferido pelo agente numa sessão do usuário de pelo menos 10 min; o usuário não apontou defeito; módulo desligável sem erro; registro preenchido |
| K3 | `00` §10 e `01` §10: "teclas livres F5, Insert, vírgula e ponto" | Corrigir com o mapa por contexto do B4. F5 e Insert ficam da depuração enquanto o `jogar.bat` passar `-arcDebug` |
| K4 | `01` §4.1 item 3 (gancho de dano como "única fonte de recompensa") e §11 "Recompensas por abate" contradizem a `D-44` e o código | Reescrever o item 3: o gancho de dano de personagem da Fase 3 (classe e método do A3), com passagem direta. Fonte de crédito: `OnControllableDestroyed` → `NotifyEntityDestroyed` → `ARC_KillCredit` (`D-NOVA-3`) |
| K5 | `01` §1, §6, diagrama: `ARC_Wallet` | Marcar "removida pela `D-44`; volta na Fase 4 (REQ)" |
| K6 | `03`, Fase 3: "creditar a carteira (`D-41`)", "a loja herdada já vende munição (F4)", "o `CLD_RIS` também modifica `OnDamageStateChanged`" | Reescrever (seção 5 deste parecer) |
| K7 | `03`: "`ARC_Settings.assists` com todas as chaves da PRG-04" e F7 | Registrar como pendência da Fase 2.1: faltam AER-13, AER-15, AER-16 e AER-17, e a página F11 precisa de duas colunas antes de recebê-las |
| K8 | `D-73`: a fala de contato "fica para a Fase 3, junto da INF-04 e da ATM-02" | Corrigir (D5): na Fase 3, só a marcação ativa anuncia, em texto; voz na Fase 6 |
| K9 | `D-69` sem fonte (F1) | `D-NOVA-3`, com teste de log `Kill credited: reason=FIRE_SUPPORT` na Fase 3 |
| K10 | Spec PRG-03: tempo de caído e dano recebido por dificuldade | Gancho só: `WND.GetDownedTime(isPlayer)` e um multiplicador `wounds.playerDamageScale = 1.0` lido no `modded` (sem efeito diferente do padrão até a Fase 6) |
| K11 | Spec REQ-01 "resgatar aliado caído" e PRG-01 "resgates" | Evento `m_OnCharacterRevived` (A5) |
| K12 | Spec SEQ-02 drone "marca (ver INF-04)" e caixa com kits | API `MRK.Mark(..., SUPPORT)` e `WND.RefillKit` (D3, C5) |
| K13 | `D-34` (toda IA criada passa pelo orçamento) | O flanqueio **não cria IA**: um `SCR_AIGroup` secundário, temporário, preso ao mesmo `ARC_Squad` (os membros continuam contados no `m_aMembers`), nunca registrado como esquadrão e nunca o grupo jogável (`D-19`). Ao fim, os membros voltam ao grupo principal e o secundário é apagado. O planejador do diretor não reatribui o esquadrão enquanto houver flanqueio (trava com prazo `behavior.flankTimeoutSec = 120`) |
| K14 | `D-37` | Todos os módulos novos são `ARC_Module` (só na escaramuça). A única coisa global é o `modded` de dano, que passa direto fora dela (B9) |
| K15 | `D-12` | Avisos de munição, marcação, kit e caído só pelo `ARC_Notify`. O HUD de ferimento não é mensagem: é o HUD da escaramuça (9500), como a lista do esquadrão |
| K16 | RNF-07 (herdado) e `D-35` | Caído no posto de artilheiro: o `VEH` não pode continuar dirigindo nem mirando pelo WASD (F12). Guarda de uma linha "jogador `ALIVE`" no ponto em que o `VEH` e o `AER` decidem assumir (`Legacy/ARC_VehicleModule.c:54`, `Flight/ARC_FlightModule.c:184`), mais os testes de ouro da EM 2, 6, 7 e 12 nos contextos (a) e (b). No `AER`, caído = soltar a sessão (`D-51`, "ninguém fica preso") |
| K17 | `01` §3 (árvore de pastas) | Acrescentar `Infantry/`, `Behavior/`, e as pastas que já existem e não estão lá: `Support/`, `Zero/`, `Vehicle/`, `UI/ARC_EnemyIntel.c`, `UI/ARC_SquadRosterHud.c`, `UI/ARC_WorldMarker.c`. `ARC_AimPoint.c` está em `Player/`, não em `World/` |
| K18 | Pauta: riscos "R-32 em diante" | `R-32`..`R-34` existem; começar em `R-35` |

---

## 3. (a) Quebra da Fase 3 em etapas

Pasta `fase-3/`, no formato da `fase-2/`: `00-visao-geral.md` (fluxo do jogador, princípios, etapas, matriz, critério de saída), uma etapa por arquivo, e no começo de cada etapa uma tabela **"Padrões de gosto em uso"** (chave, valor padrão, `QT-xx`) e no fim o quadro **"Critério → evidência no log"**. Cada etapa compila, é desligável e entra no ramo `fase-3`.

| Etapa | Conteúdo | Requisitos e tarefas |
|---|---|---|
| **E0 — Provas técnicas automáticas** | Código de prova só com `debugging.enabled`, que **roda sozinho** depois do início automático (`debug.autoStart`) e registra `[ARC][PRB] Pn PASS/FAIL detalhe`: o usuário só abre o jogo pelo `jogar.bat` com o preset `tools/testes/F3-E0` e espera 2 a 3 min. **P1** dano de personagem: qual método intercepta, cabeça × corpo, vida (B2), `ForceUnconsciousness`, se a morte pelo script passa por `OnControllableDestroyed` com instigador (soldados de teste a 200 m do jogador, fora da vista). **P2** sangramento, regeneração e escalas vanilla. **P3** a IA vanilla com um aliado inconsciente: trata, reanima ou ignora? **P4** inventário: mover um carregador de um corpo para o jogador sem animação, limite, compatibilidade. **P5** conhecimento: injetar um alvo na percepção de um grupo aliado e ver se ele reage (alvos conhecidos antes/depois). **P6** IA: o waypoint de fumaça existe? Há granadas de fumaça nos equipamentos das facções (catálogo)? O vanilla já tem supressão e abandono de veículo? **P7** teclas (estática, sem jogo): `vanilla.py grep` nas candidatas do B4 e do D1. **P8** produtor do evento de destruição (A5): compila e registra uma morte de teste. Saída: tabela de decisão da E0 preenchida e linhas "decidir na E0" reescritas | INF-01-T0, INF-02-T0, INF-04-T0, INF-05-T0, `CORE-T13` |
| **E1 — Base da Fase 3** | Módulos `WND`, `AMO`, `MRK` e `BHV` vazios, registrados e desligáveis; getters no `ARC_Core`; DTOs `ARC_CfgWounds`, `ARC_CfgAmmo`, `ARC_CfgMark`, `ARC_CfgBehavior` com `Validate()`; chaves de log; eventos `m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnCharacterRevived`, `m_OnTargetMarked`; `ARC_KillCredit` e o produtor em `OnControllableDestroyed` (conserta a `D-69`); `ARC_Util.IsDowned` e as regras da B8 que já valem com a inconsciência vanilla (contato, líder, roda, guarnição do ART); `ARC_InfContext` com `ARC_InfAct` e `ARC_Mark`; filtro de corpo caído no `ARC_Input`; `ItemPhase` de `autoAmmo` e `regen` mantido; seção de resumo no `tools/log.sh`; presets `RNF05-sem-*`; correção de `01`, `03` e `00` (K1–K6, K17) | `CORE-T13` a `CORE-T16`, RNF-05, A5, B8 (parte), K1–K6 |
| **E2 — Munição sem atrito** | `ARC_AmmoScavenger`, varredura de 0,5 s, compatibilidade, transferência, limite, caixas com recarga limitada, notificação agrupada, assistência `autoAmmo` com efeito | INF-02-T1..T5, PRG-04 (`autoAmmo`) |
| **E3 — Marcação de inimigos** | `ARC_Mark` pelo `ARC_AimPoint` até 1000 m; entidade ou ponto; duração por tipo; linha de visão a 5 Hz com orçamento e congelamento depois de 3 s; HUD (9500) e mapa (`ARC_MarkMap`, copiado do padrão do ART); conhecimento para a IA aliada a 300 m e prioridade se livre (plano B da P5: waypoint de ataque aos esquadrões livres); anúncio por texto; o "V" escondido (D7); API para a SEQ-02 | INF-04-T1..T6 |
| **E4 — Ferimentos I: estados e curativo** | `modded` de dano (A3) com passagem direta; `ARC_WoundState`; vida, "Ferido" (< 60% e oscilação), "Sangrando" (1%/s), curativo de 3 s (+10%, kit de 3 usos), regeneração fora de combate (assistência `regen`), kit médico de 6 s (se a B5 confirmar); chave por lado; HUD de estado (9500) e bordas (9300); restauração do vanilla | INF-01-T1..T6, PRG-04 (`regen`) |
| **E5 — Ferimentos II: caído, socorro e regras** | Caído (vida 0 sem tiro letal na cabeça), tiro na cabeça mata direto, 45 s, tela de caído, desistir, reanimar pelo jogador (5 s, 30%), IA aliada reanima o jogador; regras da B8 completas (teto, limpeza, troca, roster ` · caído`, "Curar" pelo `WND`); crédito `DOWNED_LATER`; guarda do `VEH`/`AER` com testes de ouro (RNF-07) | INF-01-T7..T12, TRC-03-T3, INF-03-T13, INF-06-T4, LEG-T10 |
| **E6 — IA legível** | `BHV`: flanqueio por grupo secundário temporário (sem IA nova, K13), fumaça (se a P6 aprovar; senão desvio registrado), reação à supressão (o que o vanilla não fizer, medido sem custo por quadro), socorro IA→IA "razoavelmente seguro" (com o `WND`), abandono de veículo danificado; exclusão do esquadrão do jogador (E7); linhas e resumo (E8); presets `F3-bhv`. Falas: Fase 6 (E1) | INF-05-T1..T6 |
| **E7 — Teste integrado** | Sessão livre do usuário de 30 min em intensidade média (Everon) e uma em Arland; o agente confere os quadros de evidência de E2–E6 no log; resumo de custo por módulo (`costMs`) dentro do orçamento; os quatro presets `RNF05-sem-*`; testes de ouro da EM (K16); só depois da Fase 2 aprovada (`D-NOVA-1`, condição b) | Todos; RNF-01, RNF-03, RNF-05, RNF-07 |

**Critério de saída da Fase 3:** E0–E7 prontas pela definição de pronto revista (K2); critérios de aceite de INF-01, INF-02 e INF-04 verificados pelo log e sem objeção do usuário; INF-05 com flanqueio e fumaça pelo log e as falas como desvio aceito até a Fase 6; `02` e o apêndice A atualizados com a E0.

---

## 4. (b) Decisões, riscos e questões propostas

### Decisões

| ID | Decisão | Motivo |
|---|---|---|
| D-NOVA-1 (D-74) | Exceção ao portão para a Fase 3: detalhar agora; implementar no ramo `fase-3` (a partir do `fase-2-e0`, merge só nesse sentido); E0 antes de qualquer funcionalidade; teste integrado e merge no `master` só com a Fase 2 aprovada | Pedido do usuário; a Fase 3 não depende do voo; a medida de custo não se mistura (A1) |
| D-NOVA-2 (D-75) | Quatro `ARC_Module` novos: `WND` (0,25 s), `AMO` (0,5 s), `MRK` (0,2 s), `BHV` (1 s, depende de `ESC`), registrados depois do `ART`; `INF` atual intacto; chaves `modules.*` e `logging.*` | RNF-05; o `INF` depende do `ESC`; precedente `ZER`/`ART` (A4) |
| D-NOVA-3 (D-76) | Fonte de destruição pelo `OnControllableDestroyed` (já ponto de entrada) e árbitro `ARC_KillCredit` com `m_OnKillCredited(victim, reason, factor)`; mais `m_OnCharacterDowned` e `m_OnCharacterRevived`. A Fase 4 paga | Conserta a `D-69` (F1); um evento só para a Fase 4 (A5) |
| D-NOVA-4 (D-77) | Regras do caído: ocupa vaga do teto; não é contato; não é líder; não é elegível; não é saqueado; só vira corpo ao morrer; guarnição caída = time fora de ação; nada visível muda no inimigo que cai ou morre. Predicado único `ARC_Util.IsDowned` | `D-34`, `D-09`, TRC-03, §1.4 (B8) |
| D-NOVA-5 (D-78) | `modded` de dano sem lógica, com passagem direta por bandeira estática; restauração registrada de tudo o que o `WND` muda no vanilla | `D-37`, RNF-05 (B9) |
| D-NOVA-6 (D-79) | Teclas da Fase 3 no `ARC_InfContext` (fora da sessão de piloto): `ARC_InfAct` (segurar; curativo, kit, reanimar, desistir) e `ARC_Mark` (clique). F5 e Insert proibidos enquanto a depuração for forçada. Padrões H e botão do meio, com ordem de substitutas conferida na E0. Caído: só desistir e F11 | F2, F3, F12 (B4, D1) |
| D-NOVA-7 (D-80) | **Processo assíncrono:** o usuário só joga, sem roteiro; o agente faz os `H-xx` possíveis; cada etapa traz "Padrões de gosto em uso" (a resposta do usuário só troca chave ou valor) e "Critério → evidência no log"; provas automáticas pelo log; `00` §1, §8 e §9 revistos; cada módulo escreve um `Summary` por minuto com `costMs` | Pedido do usuário (14/12/2026); `CLAUDE.md` (06/12) sem `D-xx` (F6) |
| D-NOVA-8 (D-81) | Falas (INF-05, INF-04) na Fase 6 (ATM-02); na Fase 3, só o anúncio da marcação por texto, como a `D-33`; corrigir a `D-73` | Escopo; §5 da especificação (E1, D5) |
| D-NOVA-9 (D-82) | `BHV` não divide nem comanda o esquadrão do jogador (só socorro e abandono de veículo); o flanqueio usa um grupo secundário temporário no mesmo `ARC_Squad`, sem IA nova, com trava do planejador | Pilar 3; `D-34`, `D-19` (E7, K13) |
| D-NOVA-10 (D-83) | Guarda "jogador `ALIVE`" no `VEH` e no `AER` com os testes de ouro da EM; caído no piloto solta a sessão | RNF-07; `D-51` (K16) |
| D-NOVA-11 (D-84) | APIs para a Fase 4: `MRK.Mark(target, pos, source)` (drone da SEQ-02) e `WND.RefillKit` (caixa da SEQ-02); ganchos da PRG-03 (`GetDownedTime`, `playerDamageScale`) | Ganchos sim, funcionalidades não (`00` §10) |

### Riscos

| ID | Risco | Prob./impacto | Mitigação | Situação |
|---|---|---|---|---|
| R-NOVO-1 (R-35) | O evento de destruição não tem produtor; o crédito da `D-69` nunca disparou | Ocorreu / médio | `D-NOVA-3`, P8 da E0 | **Ocorreu** (achado da sabatina 6) |
| R-NOVO-2 (R-36) | O `modded` de dano de personagem quebra o vanilla ou mods fora da escaramuça, ou briga com outro mod que também o modifica | Baixa / alto | Passagem direta, `super` sempre, bandeira estática; log de restauração (`D-NOVA-5`) | Aberto até a E4 |
| R-NOVO-3 (R-37) | A inconsciência vanilla não serve para "caído" (tela preta forçada, IA que a ignora ou mata o inconsciente, modo de jogo sem permissão) | Média / alto | P1 e P3 da E0; plano B: estado próprio com animação vanilla (B1, juiz A) | Aberto até a E0 |
| R-NOVO-4 (R-38) | Caídos ocupam o teto e esvaziam o combate (até 45 s cada) | Média / médio | `aiDownedTimeSec` separado; `Summary` do `WND` com `active`; revisar se a média passar de 15% do teto | Aberto até a E7 |
| R-NOVO-5 (R-39) | Não há API para dar conhecimento à IA | Média / médio para a INF-04 | P5; plano B: waypoint de ataque aos esquadrões aliados livres a 300 m | Aberto até a E0 |
| R-NOVO-6 (R-40) | O botão do meio ou o H têm função vanilla a pé (o botão do meio alterna a mira colimadora no helicóptero, `D-72`) | Média / baixo | P7 estática; ordem de substitutas (`D-NOVA-6`) | Aberto até a E0 |
| R-NOVO-7 (R-41) | O flanqueio briga com o planejador do diretor ou com os comandos (esquadrão dividido recebe ordem nova; grupo secundário órfão) | Média / médio | Trava com prazo; o grupo secundário sempre volta ou é apagado no `OnSquadRemoved` e no fim da escaramuça | Aberto até a E6 |
| R-NOVO-8 (R-42) | Jogador caído continua dirigindo ou mirando pelo herdado, ou o `AER` não solta | Média / médio | `D-NOVA-10` com testes de ouro | Aberto até a E5 |
| R-NOVO-9 (R-43) | Sem roteiro, comportamentos raros (fumaça, flanqueio, socorro, tiro na cabeça) não acontecem na sessão do usuário e ficam sem verificação | Alta / médio | `Summary` por minuto; presets `F3-*` que aumentam a frequência; provas automáticas na E0 | Aberto |
| R-NOVO-10 (R-44) | Caixa de arsenal vanilla é infinita: encostar vira munição infinita | Média / baixo | Intervalo por caixa (`ammo.boxCooldownSec`) | Aberto até a E2 |
| R-NOVO-11 (R-45) | Guarnição do morteiro caída deixa o time "vivo" e mudo; pedidos esperam em silêncio | Média / baixo | "Fora de ação" no `ART` (uma linha) | Aberto até a E1 |
| R-NOVO-12 (R-46) | O marcador da INF-04 no mapa herda o `R-34` (mapa no mundo do mod, escala de DPI) | Média / baixo | Mesmo padrão do ART; sem refatorar o ART antes da S6 | Aberto até a S6 |

### Questões para o usuário (com padrão)

| ID | Questão (em linguagem de jogador) | Padrão | Chave que a resposta troca |
|---|---|---|---|
| QT-NOVA-1 (QT-17) | Tecla de segurar para curativo, reanimar e desistir: H, J ou vírgula? Dá para andar durante o curativo? | H; anda, atirar cancela | `ARC_InfAct` no `.conf`; `wounds.cancelOnFire` |
| QT-NOVA-2 (QT-18) | Caído: o que vê; troca oferecida logo se ninguém vier; ao desistir, o corpo morre ou fica caído | visão normal com bordas, tempo e quem vem; espera ou desiste; morre | `wounds.downedView`, `wounds.offerSwapWhenAlone`, `wounds.giveUpKeepsBody` |
| QT-NOVA-3 (QT-19) | Indicador: ícone com palavra e bordas, só bordas, ou ícone com %; barra do curativo; " · caído" na lista | ícone e bordas; barra; sim | `wounds.hudMode`, `wounds.hudProgressBar`, `wounds.rosterShowDowned` |
| QT-NOVA-4 (QT-20) | Aviso de munição: uma linha agrupada, uma por item ou nenhum | agrupado, 3 s | `ammo.notifyMode`, `ammo.notifyDurationSec` |
| QT-NOVA-5 (QT-21) | Recolha de munição também fora da escaramuça? | só na escaramuça | `ammo.scope` (futuro módulo global) |
| QT-NOVA-6 (QT-22) | Botão de marcar: botão do meio, K ou ponto | botão do meio | `ARC_Mark` no `.conf` |
| QT-NOVA-7 (QT-23) | Marcador: colchetes amarelos com distância, losango ou só no mapa | colchetes amarelos | `mark.style`, `mark.color` |
| QT-NOVA-8 (QT-24) | Com a marca, o "V" do grupo some, continua ou some para sempre | some enquanto a marca durar | `mark.hideIntelOfMarkedSquad` |
| QT-NOVA-9 (QT-25) | IA nova nos dois lados, só nos inimigos ou mais nos inimigos | os dois lados | `behavior.applyToAllies`, `behavior.applyToEnemies`, `behavior.enemyFrequencyFactor` |

Todas têm padrão utilizável: o implementador trabalha com ele, e a resposta do usuário só troca valor ou tecla.

### Chaves novas de `config.json` (padrões)

```
modules:   wnd=true, amo=true, mrk=true, bhv=true
logging:   wnd="", amo="", mrk="", bhv=""
wounds:    applyToPlayer=true, applyToAllyAI=true, applyToEnemyAI=true,
           woundedThreshold=0.6, bleedPerSec=0.01, bandageHoldSec=3, bandageHeal=0.10, kitUses=3,
           regenDelaySec=10, regenPerSec=0.05, regenCap=0.6, medkitHoldSec=6, medkitCap=1.0,
           downedTimeSec=45, aiDownedTimeSec=45, reviveHoldSec=5, reviveHealth=0.3, reviveRange=2.5,
           giveUpHoldSec=2, cancelOnFire=true, aiReviveSearchRadius=50, aiReviveSafeEnemyDist=40,
           playerDamageScale=1.0, downedView="EDGES", offerSwapWhenAlone=false, giveUpKeepsBody=false,
           hudMode="ICON_EDGES", hudProgressBar=true, rosterShowDowned=true, summarySec=60
ammo:      radius=2, intervalSec=0.5, maxSourcesPerScan=4, maxItemsPerScan=6, includeBoxes=true,
           boxCooldownSec=30, notifyMode="GROUPED", notifyGroupSec=2, notifyDurationSec=3, summarySec=60
mark:      maxRange=1000, durationSoldierSec=10, durationVehicleSec=20, durationPointSec=10,
           aiShareRadius=300, losLostSec=3, maxMarks=4, maxTracesPerTick=4, announce=true,
           announceCooldownSec=3, hideIntelOfMarkedSquad=true, style="BRACKETS", color=0xFFFFD23C, summarySec=60
behavior:  applyToAllies=true, applyToEnemies=true, enemyFrequencyFactor=1.0, flankEnabled=true,
           flankMinSquad=4, flankCooldownSec=90, flankTimeoutSec=120, flankMaxConcurrent=2,
           smokeEnabled=true, smokeCooldownSec=60, rescueEnabled=true, suppressionEnabled=true,
           suppressionNearMissM=3, abandonEnabled=true, abandonHealth=0.25, summarySec=60
```

(Os números técnicos de flanqueio, supressão e socorro são do juiz A; os acima são só o esqueleto com valores plausíveis.)

`ARC_Assists`: **nenhuma chave nova.** `autoAmmo` (INF-02) e `regen` (INF-01) já existem e passam a ter efeito; ferimentos, marcação e IA legível não estão na lista da PRG-04 e se desligam pelo `modules.*` (RNF-05).

---

## 5. (c) O que muda em `01-arquitetura.md` e `03-roteiro-de-fases.md`

### `01-arquitetura.md`
1. **§1 e diagrama:** módulos da escaramuça `ESC, TRC, INF, PRG, ART, WND, AMO, MRK, BHV`; `ARC_Wallet` marcada como removida pela `D-44`; `ARC_KillCredit` entre os serviços do core.
2. **§3 (pastas):** `Infantry/` (`ARC_WoundModule.c`, `ARC_WoundState.c`, `ARC_WoundHud.c`, `ARC_AmmoPickupModule.c`, `ARC_AmmoScavenger.c`, `ARC_MarkModule.c`, `ARC_MarkHud.c`, `ARC_MarkMap.c`), `Behavior/` (`ARC_AiBehaviorModule.c`, `ARC_FlankPlan.c`), `Core/ARC_KillCredit.c`; e as que faltam (K17).
3. **§4.1:** item 3 reescrito: o `modded` de dano de personagem da Fase 3 (classe e método do A3), com passagem direta e bandeira estática (`D-NOVA-5`); a fonte de destruição é o item 1 (`OnControllableDestroyed` → `ARC_Runtime.NotifyEntityDestroyed`), que alimenta o `ARC_KillCredit` (`D-NOVA-3`). "Única fonte de recompensa" sai.
4. **§4.3 (ticks):** linhas `WND` 0,25 s, `AMO` 0,5 s, `MRK` 0,2 s, `BHV` 1,0 s (com rodízio). UI por quadro chamada pelo `ARC_Input`: `ARC_WoundHud`, `ARC_MarkHud`.
5. **§5.2 (registro):** ordem `ESC, TRC, INF, PRG, ART, WND, AMO, MRK, BHV`; dependências: `BHV → ESC`; as demais sem dependência dura.
6. **§6 (serviços):** `ARC_KillCredit` (core, Fase 3); `ARC_Util.IsDowned` como predicado único do caído.
7. **§7 (eventos):** `m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnCharacterRevived`, `m_OnTargetMarked`; nota de que `m_OnEntityDestroyed` só tem produtor na escaramuça.
8. **§8.1 (camadas):** 9300 bordas de ferimento; 9400 mapa (ART e marcação); 9490 inimigos avistados; 9500 HUD da escaramuça (lista, ferimento, marcadores, zeragem, voo); 9600 notificações. Regra nova: **nenhuma UI mostra o estado de ferimento de outro soldado, e nenhum marcador reage a acerto, queda ou morte** (§1.4).
9. **§10 (teclas):** mapa por contexto (B4); `ARC_InfContext` (`ARC_InfAct` segurar, `ARC_Mark` clique), ativo fora da sessão de piloto; F5 e Insert reservados à depuração; caído só permite desistir e F11.
10. **§11:** linha "Recompensas por abate" → "crédito por evento (`D-NOVA-3`); pagamento na Fase 4".
11. **§13 (desempenho):** `WND` processa só os estados ativos; `MRK` com no máximo `mark.maxTracesPerTick` traçados por tick e nada por quadro; `BHV` dentro do `performance.squadsPerTick`; cada módulo publica `costMs` no `Summary`.

### `03-roteiro-de-fases.md`
1. **Tabela:** Fase 3 → "Sabatina 6 feita; detalhada em `fase-3/`; exceção ao portão (`D-NOVA-1`); implementação no ramo `fase-3`; teste integrado depois da Fase 2 aprovada".
2. **Regra do portão:** acrescentar a segunda exceção registrada.
3. **Seção "Fase 3"**, reescrita:
   - INF-01 no módulo `WND`, com `modded` de dano com passagem direta; base "caído" decidida na E0; regras do caído (`D-NOVA-4`); crédito do derrubado por `m_OnKillCredited` (**sem carteira**, `D-44`);
   - INF-02 no `AMO`, a pé, só de mortos e de caixas (**a loja herdada não vende munição desde a `D-44`**);
   - INF-04 no `MRK`, com o `ARC_AimPoint`, conhecimento para a IA (plano B por waypoint) e texto no lugar da voz;
   - INF-05 no `BHV`, com flanqueio por grupo secundário sem IA nova e sem tocar no esquadrão do jogador; **falas na Fase 6**;
   - critérios de saída pelo log (`D-NOVA-7`);
   - apagar o aviso sobre o `CLD_RIS` e o `OnDamageStateChanged` (aposentado).
4. **Ganchos deixados para as próximas fases:** `m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnCharacterRevived`, `m_OnTargetMarked`, `MRK.Mark(..., SUPPORT)`, `WND.RefillKit`, `WND.GetDownedTime`, `wounds.playerDamageScale`.
5. **Fase 2.1:** pendência das chaves AER-13, AER-15, AER-16 e AER-17 em `ARC_Assists` e da página F11 em duas colunas (F7).
6. **Fase 6:** ATM-02 passa a escutar `m_OnTargetMarked` e `m_OnCharacterDowned`; PRG-03 usa os ganchos de ferimento.
