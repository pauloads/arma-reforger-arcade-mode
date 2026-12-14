> **Anexo da sabatina 9** ([`18-sabatina-9-2026-12-14.md`](18-sabatina-9-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

> **Parecer para a sabatina 9** (pauta [`17-pauta-sabatina-9-fase-6.md`](17-pauta-sabatina-9-fase-6.md)). Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` são provisórios: o relatório renumera a partir de `D-139`, `R-108` e `QT-63`. **Onde este parecer e o relatório divergirem, vale o relatório.**

# Sabatina 9 — Parecer do Juiz B (arquitetura, regras e escopo)

> Pauta: `docs/tecnica/17-pauta-sabatina-9-fase-6.md`, todos os itens. Ângulo deste juiz: coerência com a arquitetura (duas camadas; lista fechada de pontos de entrada, `01` §4.1; módulos desligáveis, RNF-05; teto de IA sem exceção, `D-34`; regra do piloto de IA, `D-113`, × a aeronave de apoio da AER-11; `ARC_Notify` como canal único, `D-12`; `ARC_Loc` em pt_br e en; teclas reservadas; nada de fase futura), com as decisões anteriores e com a especificação; controle de escopo (divisão da fase, dependências de fases sem código, molde de exceção ao portão `D-86`/`D-102`/`D-121`); aceite pelo log (`D-87`). Como esta é a **última fase**, o parecer também fecha a lista do que fica fora do mod.
> Base lida: ramo `fase-6` (código igual ao `fase-5-1`, commit `93e355b`), `CLAUDE.md`, `00`, `01` (§4–§13), `02` (`D-12`, `D-14`, `D-16`, `D-34`, `D-37`, `D-41`, `D-44`, `D-47`, `D-48`, `D-86`–`D-138`, Q1–Q5), `03` (tabela, regra do portão, ganchos das Fases 3–5.1 e seção da Fase 6), `GUIA-IMPLEMENTADOR.md` (§2 ramos, §4 fila, §6 aceite), especificação (§1.2, §1.4, ESC-01, REQ-01/02, AER-11, ATM-01..03, PRG-01..04, §5, §6, §7, §8, §9), `14-sabatina-7`, `16-sabatina-8`, `16b` (formato), `fase-3/E4`, `E5`, `E6`, `fase-4/E1`, `E4`, `E5`, `E6`, `fase-4-1/E1`, `E5`, e o código citado (caminhos relativos a `ArcadeSkirmish/scripts/Game/ARC/`).
> Legenda: ✅ como proposto; 🔧 com ajuste; ❓ depende de prova; ❌ contra.

---

## 0. Fatos novos que mudam a pauta (com arquivo e linha)

| # | Fato | Onde | Consequência |
|---|---|---|---|
| F1 | **Nenhum código mexe na habilidade, na precisão nem no dano da IA ou do jogador.** O jogador joga hoje com a IA vanilla e o dano vanilla; a Fase 3 escolheu `playerDamageScale = 1,0` "que não muda nada" e caído de 45 s | `grep SetAISkill` vazio; `fase-3/E4-ferimentos-estados-e-curativo.md:118`; `12-sabatina-6-2026-12-14.md:157-163` | A dificuldade que "não muda o que ele joga hoje" é a que **não chama** `SetAISkill` e multiplica tudo por 1,0. A tabela "Normal" da PRG-03 (80%/80%) deixaria o jogo mais fácil que hoje: precisa da palavra do usuário (G5) |
| F2 | **A tela de resultado da Fase 4 já mostra "Melhor sequência" e "Pontos ganhos na partida"** e proíbe linha de abates conferida por `grep -n "kill" UI/ARC_ResultPage.c` vazio | `fase-4/E4-mapa-avisos-e-vitoria.md:210-217`, `:322` | A `D-111` já aceita **número agregado no fim** derivado de abate (a sequência), e proíbe o número de abates. A PRG-01 cabe nessa leitura (E4). E as chaves de medalha **não podem conter "kill"**, senão o `grep` de evidência quebra |
| F3 | **`Earn` é o único caminho de ganho e já aplica `req.earnMultiplier`**; o motivo vai no evento como `int` | `fase-4/E5-pontos.md:62-68`; `fase-4/E1-base.md:149`, `:160` | O multiplicador de PR da dificuldade entra **no mesmo produto**, num lugar só; o motivo novo `EVENT` (6.1) vai **no fim** do enum para não deslocar valores já gravados em log |
| F4 | **O `REQ` já lê a presença de outro módulo pelo core para montar a loja** ("com o `SEQ` presente") | `fase-4-1/E1-base-e-sequencia.md:307-312` | Precedente para o item da AER-11 no F6 (e para as variantes de kit da PRG-01) sem chamada direta entre módulos |
| F5 | **O helicóptero de apoio da 4.1 já tem classe, reserva por dono e fim por `pilot_taken`** | `fase-4-1/E5-helicoptero-de-ia.md:3-50` (`Streak/ARC_SupportGunship.c`, `PURCHASE`, `SetExternalReserve("SEQ", n)`) | A AER-11 não pode escrever um segundo "helicóptero de IA" (H10): extrai uma base comum, e a 6.2 refaz o quadro de evidência da `fase-4-1/E5` |
| F6 | **A sessão destacada é "sem o jogador a bordo"; com o jogador num assento de passageiro e outro personagem no piloto, o `AER` solta com `pilot_taken`** | `01` §5.4 (`D-114`); `Flight/ARC_FlightModule.c:242-247` | Com piloto de IA, a AER-11 já funciona sem sessão. Com piloto `AER` (S18 reprovada), o jogador a bordo exige **estender** a `D-114`, senão o `AER` trataria a aeronave como do jogador em piloto automático (H1, H2) |
| F7 | **O catálogo exclui por nome "sniper" e "officer"** e por rótulo `ROLE_SHARPSHOOTER` | `Content/ARC_ContentRules.c:22`, `:71-72` | O atirador de elite (ATM-03) e o oficial (PRG-02) precisam de uma classificação **guardada mas fora dos esquadrões de linha**, como a `ANTIAIR` da `D-130` |
| F8 | **Setas de dificuldade e modo desligadas; `MakeSetup` grava sempre `"NORMAL"`/`"FREE"`; o "Aleatório" não sorteia os dois** | `UI/ARC_SetupPage.c:231-238`, `:504-505`, `:466-490` | A E1 liga as setas; o "Aleatório" continua sem mexer neles por padrão, desvio da ESC-01 registrado (F7, `QT`) |
| F9 | **`ARC_Notify.Show` não tem prioridade, fila nem quem fala; toda linha vai ao log** como `[ARC][CORE] Notify:` | `UI/ARC_Notify.c:38-60`, `:40` | O rádio precisa de uma fila **antes** do `Notify`, não de um segundo canal na tela (C5); a evidência do rádio pode ler o `Notify:` |
| F10 | **Os avisos de "rádio" são `Notify` direto em pelo menos dois módulos** | `Command/ARC_SquadCommandModule.c:345`, `:358`, `:464`, `:509`; `Support/ARC_FireSupportModule.c:435`, `:655`, `:869`, `:871`, `:938`, `:955` | Um caminho só (`ARC_Radio.Say`), com a troca mecânica nessas linhas; as etapas ainda não codificadas (`fase-4/E2b`, `fase-4-1/E5`, Fase 5, 5.1) precisam de uma regra no documento agora (A3) |
| F11 | **O único som do mod é um evento de UI vanilla** | `Flight/ARC_FlightHud.c:273` | Música e voz são território novo e todo [API]; a prova (S25, S26) decide, com plano C "sem som" que não bloqueia o resto |
| F12 | **Os presets de `tools/testes/` rodam sozinhos pelo `tools/fumaca.sh`** (`GUIA` §6.4) | `tools/testes/` (P1–P5, `RNF05-*`); `GUIA-IMPLEMENTADOR.md` §6 | Sem cuidado, cada prova automática **soma XP e medalhas no perfil real do usuário**. Precisa de arquivo de perfil de teste por chave (E1, J10) |
| F13 | **O `GUIA` manda não implementar nada da Fase 6 e a cadeia de ramos termina em "(fase-6, quando existir)"** | `GUIA-IMPLEMENTADOR.md:27`, `:83` | A quinta exceção reescreve o §2 e o item 18 da fila |
| F14 | **O jogo encerra destruindo o core antes do runtime** | `Core/ARC_Hooks.c:17-22` | A gravação final do perfil pode ficar no `Shutdown` do `PRG` sem ponto de entrada novo; se a S28 mostrar que gravar no `OnGameEnd` falha, a gravação periódica limita a perda (E2) |
| F15 | **O comentário do cabeçalho do `ARC_Hooks.c` continua errado** (fala de `SCR_DamageManagerComponent` e `SCR_ChatPanelManager`) | `Core/ARC_Hooks.c:5` | Já está na `fase-5/E1`; se a Fase 6 entrar antes no código (não deve, pelos portões), a `fase-6/E1` corrige |
| F16 | **A PRG-04 diz que as assistências "ficam salvas no perfil"**, e a arquitetura as guarda no `settings.json` | especificação, linha 631; `Config/ARC_Settings.c:70`; `01` §9.1 | Ler "perfil" como "pasta de perfil local do jogador" (`$profile:ArcadeSkirmish/`): zerar o `profile.json` não pode tocar em assistências, idioma nem última escaramuça (E9) |

---

## 1. Itens

### A. Escopo, processo e estrutura

#### A1 — Uma fase ou duas — 🔧 **três pastas**: Fase 6 (P1), Fase 6.1 (P2 sem voo), Fase 6.2 (AER-11)

**Veredito.** A opção (b) da pauta mistura na 6.1 dois tipos de risco: os eventos e modos P2, que só dependem do diretor e da frente, e a AER-11, que depende do portão do `PHYSICS`, da S18, da S6 e da `fase-4-1/E5` (que está, ela mesma, atrás do portão). Com a AER-11 dentro da 6.1, a 6.1 inteira ficaria presa ao voo, exatamente o que a `D-121` evitou ao separar a AER-09. A divisão em "atmosfera × meta" (opção c) não ajuda: o perfil (meta) e o rádio (atmosfera) dependem das mesmas fases e são testados juntos.

**Proposta (`D-NOVA-1`, escopo):**
- **Fase 6 — Atmosfera e meta (P1):** PRG-03 (dificuldade), PRG-01 (perfil, XP, medalhas, desbloqueios), ATM-02 (rádio e legendas), ATM-01 (música), PRG-02 só livre e **conquista**, e uma etapa tardia de **ligações com a Fase 5** (estatísticas de voo, medalha da descida, fala do míssil). Resultado jogável: escolher dificuldade e modo, ganhar XP, ouvir e ler o rádio, ouvir a música mudar.
- **Fase 6.1 — Eventos e modos P2:** ATM-03 (cinco eventos), PRG-02 **sobrevivência** e **caça ao oficial** (simplificada).
- **Fase 6.2 — Inserção por helicóptero:** AER-11.
- **Controle (gamepad): fora**, por questão ao usuário com padrão "fora" (I1). Se ele passar a usar controle, vira pedido novo e uma refinação própria (não uma etapa desta sabatina).
- Uma sabatina (esta), três pastas (`fase-6/`, `fase-6-1/`, `fase-6-2/`), três ramos (`fase-6`, já criado do `fase-5-1`; `fase-6-1` do `fase-6`; `fase-6-2` do `fase-6-1`). As provas estáticas e passivas de todas numa E0 só (`fase-6/E0`), menos a que exige o portão do `PHYSICS` (S31, `fase-6-2/E0`).

#### A2 — Quinta exceção ao portão — ✅ molde da `D-102`/`D-121`, com o portão certo para cada pasta

**Veredito.** O usuário pediu (13 e 14/12) que tudo fique refinado para o implementador assíncrono. O molde vale: E0 já (sonda passiva e provas estáticas, só com depuração); funcionalidade só com o código de que depende; teste integrado e merge só com as fases de que depende aprovadas. Registrar como decisão e reescrever o `GUIA` (§2 e item 18).

**Proposta (`D-NOVA-1`, portões):**
1. **E0 da Fase 6 já** (`ARC_MetaProbe`, `debugging.metaProbe`; nada muda para o jogador), a qualquer momento, no ramo `fase-6`.
2. **Portão de início da Fase 6 (E1 a E6): `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código e compilando.** Nenhuma delas depende do voo aprovado (fila do `GUIA`, itens 6, 8 e 9), então a Fase 6 anda em paralelo ao teste do voo. Motivo do portão duro: toda etapa da Fase 6 assina eventos, chama ganchos (`WND.GetDownedTime`, `Earn`) ou migra textos que só existem nesse código; um evento que não existe não compila, e a Fase 6 não pode declará-lo (`D-89`, "um evento só").
3. **`fase-6/E7` (ligações com a Fase 5): `fase-5/E1` e `fase-5-1/E1` no código.** Até lá fica registrada como pendente, sem bloquear as outras etapas nem o teste integrado.
4. **Fase 6.1: `fase-6/E4` (rádio) e `fase-6/E6` (modos no core) no código.** O bombardeio usa a barragem da `fase-4-1/E3` (mole: sem a S16 aprovada, o bombardeio sai da lista).
5. **Fase 6.2: `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1` no código** (a `fase-4-1/E5` já implica o portão do `PHYSICS`; a `fase-5/E1` traz o registro de aeronaves de que a 6.2 precisa se excluir, H2).
6. **Teste integrado:** da Fase 6 (`E8`) com as Fases 3, 4 e 4.1 aprovadas (as linhas da `E7` ficam "n/d" até a Fase 5 chegar); da 6.1 com a Fase 6 aprovada; da 6.2 com as Fases 4.1, 5 e 6 aprovadas. **Merge no `master`** pela cadeia: `fase-6` depois do `fase-5-1`, e assim por diante.
7. Cada módulo novo desligável (`modules.atm`, `modules.evt`, `modules.ins`) e cada parte com chave própria, para o implementador desligar o que atrapalhar outra medida.

#### A3 — Portão de início da E1 — 🔧 (a) duro, **mas só sobre código que não depende do voo**; (c) ❌

**Veredito.** A opção (b) da pauta ("liga quando a fase chegar") confunde dependência de **compilação** com dependência de **execução**. A `D-103` falava de módulo desligado em tempo de jogo; aqui faltaria o próprio símbolo. Para o implementador assíncrono, "escreva agora e acrescente a linha quando a `fase-4/E5` existir" é retrabalho e risco de esquecimento. O portão (A2, item 2) resolve sem custo: as etapas de que a Fase 6 depende já estão antes dela na fila. A (c) viola a `D-89`.

**Proposta (`D-NOVA-2`):**

| Peça | Quem usa | Tipo | Sem ela (módulo desligado) |
|---|---|---|---|
| `fase-3/E1..E6` (`m_OnKillCredited`, `m_OnCharacterDowned`, `m_OnTargetMarked`, `WND`, seção "Resumo por módulo" do `log.sh`) | toda a Fase 6 | **duro** | — |
| `fase-4/E1..E6` (`m_OnSectorOwnerChanged`, `m_OnSkirmishDecided`, `m_OnPointsChanged`, `Earn`, `ARC_ReqCatalog`, `ARC_ResultPage`) | E2, E3, E4, E6 | **duro** | — |
| `fase-4-1/E1..E4` (`m_OnStreakChanged`, `m_OnSupportCalled`, textos dos apoios) | E3, E4 | **duro** | — |
| `WND` ligado | dano e caído da dificuldade; fala do aliado caído; estatística de resgates | mole | linhas `dmg=n/a`, `downed=n/a` no log; sem fala; resgates = 0 |
| `REQ` ligado | PR da dificuldade; variantes de kit; pagamento dos eventos (6.1); AER-11 (6.2) | mole | sem multiplicador; sem variantes; evento sem pagamento; inserção indisponível |
| `FRT` ligado | conquista; fala de setor; contra-ataque (6.1); sobrevivência (6.1); rota da inserção (6.2) | mole | modo não aparece na F10; sem fala; evento fora da lista; rota em linha reta |
| `SEQ` ligado | medalha e estatística de sequência; fala do apoio | mole | sem a medalha; sem a fala |
| `fase-5/E1`, `fase-5-1/E1` | `fase-6/E7` | **duro só da E7** | E7 pendente; `GetFlightSeconds` e missões ficam fora das estatísticas |

**Regra para o que for codificado depois** (`fase-4/E2b`, `fase-4-1/E5`, Fases 5 e 5.1): o documento de cada uma ganha agora a nota "se a `fase-6/E4` já estiver no código, este texto de rádio sai por `ARC_Radio.Say(<classe>, ...)`; senão, por `ARC_Notify`, e a `fase-6/E4` o migra". Um caminho só, em qualquer ordem de chegada.

#### A4 — Ordem das etapas — 🔧 a da pauta, com a conquista antes do rádio e uma etapa de ligações aéreas

E0 provas → E1 base → **E2 dificuldade** (mexe no equilíbrio de tudo o que vem depois) → **E3 perfil** (precisa das regras da partida para o fator de XP e da E2 para a medalha "Vencer no Difícil") → **E4 rádio** (fecha os desvios aceitos `D-97`, `D-120`) → **E5 música** (usa a fila do rádio para não tocar a transição em cima de uma fala de ameaça) → **E6 conquista** → **E7 ligações com a Fase 5** (portão próprio) → **E8 teste integrado**. A conquista fica depois do rádio porque as falas de setor são o principal retorno do modo, e a sessão livre que a aceita fica legível.

#### A5 — Módulos — 🔧 (b) com ajustes: `ATM` (6), `PRG` crescendo (6), `EVT` (6.1), `INS` (6.2); regras e rádio como **serviços**

**Veredito.** Três critérios da arquitetura decidem: (1) **quem todos leem é serviço, não módulo** (`01` §6): a dificuldade e o modo são lidos pelo `ESC`, `WND`, `REQ`, `FRT`, `EVT`; se fossem do `PRG`, desligar o `PRG` mudaria a dificuldade, o que é estranho para o jogador e viola a RNF-05 ("desativar sem erro" inclui sem efeito colateral em outro sistema); (2) **quem fala com todos sem ser chamado por todos precisa de um ponto de entrada estável**: o rádio é chamado por `INF`, `ART`, `MRK`, `FRT`, `REQ`, `SEQ`, `MSN`, `EVT`, `INS` — se cada um chamasse o `ATM`, seria chamada entre módulos (`01` §5.3); (3) **o perfil é estado do jogador entre sessões**, como o `settings.json`: o arquivo é serviço do runtime; a contagem e o XP da partida são do `PRG`.

**Proposta (`D-NOVA-3`):**

| Peça | Classe | Pasta | Camada | Ritmo |
|---|---|---|---|---|
| Regras da partida (modo + dificuldade resolvidos no `StartSkirmish`) | `ARC_MatchRules` (+ `ARC_DifficultyPreset`) | `Core/` | **serviço do core**, `core.GetRules()`; nunca `null` em `RUNNING` | — |
| Rádio (entrada única) | `ARC_Radio` (estático/serviço) com `ARC_RadioSink` | `Core/` | **serviço do runtime**, como o `ARC_Notify` | — |
| Perfil (arquivo) | `ARC_Profile` (DTO) + `ARC_ProfileStore` | `Progress/` | **serviço do runtime**, como o `ARC_Settings` | carga na criação do runtime |
| Música e fila do rádio | `ARC_AtmosphereModule`, id **`ATM`** (+ `ARC_RadioQueue`, `ARC_MusicDirector`, `ARC_CombatIntensity`) | `Atmosphere/` | módulo do core, **sem dependência dura** | 0,1 s com saída cedo (fade e fila); nota da música a 1 Hz |
| Progressão (XP, estatísticas, medalhas, desbloqueios) | o `PRG` atual, renomeado `ARC_ProgressModule` (id continua `"PRG"`) (+ `ARC_SessionStats`, `ARC_MedalBook`, `ARC_Unlocks`) | `Progress/` (o `Assists/` sai) | módulo do core | 2 s (o atual) |
| Eventos aleatórios (6.1) | `ARC_RandomEventModule`, id **`EVT`** | `Events/` | módulo do core, **depende de `ESC`** | 1 s |
| Inserção (6.2) | `ARC_InsertionModule`, id **`INS`**, sobre `ARC_SupportHeli` (extraído do `ARC_SupportGunship`) | `Insertion/`, `Support/` | módulo do core, **depende de `ESC`** | 0,5 s |

- **Ordem de registro:** `ESC, TRC, INF, PRG, ART, WND, AMO, MRK, BHV, FRT, REQ, SEQ, AAA, MSN, ATM, EVT, INS`. O `PRG` fica onde está.
- **AER-11 em módulo próprio**, não no `SEQ` (desligar a sequência de abates não pode tirar a inserção, e vice-versa) nem no `REQ` (o `REQ` é a loja; o item da loja chama a disponibilidade do `INS` pelo core, molde do F4). O código de "helicóptero de IA" fica **um só** (`ARC_SupportHeli`), usado pelo `SEQ` e pelo `INS` (H10).
- **A ATM-03 fora do `ESC`** (opção c ❌): o diretor já é o maior arquivo do core, e a especificação diz "o diretor pode disparar eventos" como descrição de efeito, não de lugar; o `EVT` pede vagas ao diretor pela porta única (D3).

#### A6 — Nada global — ✅ confirmado

Nenhum `ARC_GlobalModule` novo. Música, rádio, eventos, XP, modos, dificuldade e inserção só na escaramuça (`D-37`). Os dois serviços do runtime (`ARC_Radio`, `ARC_ProfileStore`) não têm tick e, fora da escaramuça, o `ARC_Radio` só repassa ao `Notify` (ninguém fora da escaramuça o chama hoje; se uma funcionalidade herdada o chamar no futuro, o comportamento é o de hoje). Com `flight.scope = "ANYWHERE"`, nada da Fase 6 vale fora da escaramuça (sem música, sem XP, sem estatística de voo fora dela).

#### A7 — Pontos de entrada — ✅ **nenhum `modded` novo** nas Fases 6, 6.1 e 6.2 (molde da `D-104`)

- Música: tocada por entidade ou sistema que o mod cria (ou acrescentado aos mundos `ARC_Eden.ent`/`ARC_Arland.ent` como recurso, que o agente cria), nunca por `modded` do gerenciador vanilla.
- Habilidade da IA: aplicada no nascimento, no `ARC_SquadFactory` (todos os soldados do mod nascem ali, inclusive guarnição e tripulação de apoio, `Director/ARC_SquadFactory.c:115`, `:201`; `Director/ARC_DirectorModule.c:160-163`).
- Voz: pelo componente do personagem que a S26 achar, chamado de fora.
- Perfil na saída: no `Shutdown` do `PRG`, que o `OnGameEnd` já alcança (F14).
- **Se uma prova pedir um `modded`, a etapa para e volta ao refinamento.** A `01` §4.1 ganha a frase "Fases 6, 6.1 e 6.2 conferidas: nenhum `modded` novo".

#### A8 — Eventos e serviços novos — 🔧 **serviço `ARC_Radio`** para as falas; **um evento só** (6.1)

**Veredito.** O evento `m_OnCommandIssued` criaria um segundo caminho para o mesmo texto (o `INF` continuaria mostrando a confirmação, e o `ATM` a falaria de novo) ou exigiria tirar o texto do `INF`, e com o `ATM` desligado a confirmação sumiria. O serviço com repasse resolve as duas coisas e segue o molde do `ARC_ShopProvider` (`D-107`): o chamador fala sempre com o `ARC_Radio`; quem consome é um *sink* que o `ATM` registra no `OnSkirmishStart` e retira no `OnSkirmishEnd`/`Shutdown`; sem *sink*, o `ARC_Radio` mostra o texto no `Notify` na hora, exatamente como hoje.

**Proposta (`D-NOVA-5`):**
```c
enum ARC_ERadioPrio { THREAT, COMMAND, SECTOR, AMBIENT }      // ordem da ATM-02
enum ARC_ERadioSpeaker { SQUAD, HQ, NONE }
class ARC_Radio
{
	//! Unica entrada de fala/aviso de radio do mod. Sem sink (ATM desligado ou fora da escaramuca): Notify na hora.
	static void Say(ARC_ERadioPrio prio, string locKey, string args = "", ARC_ERadioSpeaker speaker = ARC_ERadioSpeaker.NONE, IEntity source = null, string voiceTag = "");
	static void SetSink(ARC_RadioSink sink);   // so o ATM chama
}
```
- **Eventos novos:** só `m_OnRandomEventChanged(int id, int type, int state, vector pos)` (6.1, escritor `EVT`; assinantes `REQ`, que paga, e `PRG`, que conta resgates). Nenhum evento de nível, medalha ou inserção: ninguém além da UI precisa deles, e a UI lê o `PRG` e o `INS` por getter (`01` §5.3: evento só para fato que interessa a mais de um módulo).
- **Enum:** `ARC_EPointsReason` ganha `EVENT` **no fim** (F3).
- Leituras novas: `ARC_MatchRules` (getters da §G), `ARC_ProfileStore.IsUnlocked(id)`, `ARC_ProgressModule.GetLastSkirmishResult()` (para a tela de resultado), `ARC_InsertionModule.IsAvailable(out why)`.

#### A9 — Provas da E0 — 🔧 sonda nova `ARC_MetaProbe`; S25–S30, S32 e P17 na `fase-6/E0`; S31 na `fase-6-2/E0`

| Prova | O que mede | Plano B / C | Alimenta |
|---|---|---|---|
| **S25** música | Se os mundos do mod tocam música vanilla hoje; que faixas de música do **jogo base** existem (por `rdb_lookup.py`, nunca `--all-addons`); como tocar uma por script; se há controle de volume por som e em que barramento (música, efeitos, interface) ela sai; custo de tocar e parar | B: trocar só no fim natural da faixa (suave por construção); C: sem música (ATM-01 registrada como bloqueada, o rádio segue) | E5 |
| **S26** voz | Falas vanilla de IA disponíveis (contato, granada, recarga, homem ferido) e mensagens de rádio do QG; como dispará-las num personagem aliado; voz por facção | B: bipe de rádio de UI (`SCR_UISoundEntity`, apêndice A §14) + texto; C: só texto | E4 |
| **S27** habilidade | `SetAISkill`/`EAISkill` e fator de percepção (existência, níveis, padrão do jogo); efeito medido em duelo controlado da sonda (taxa de acerto e tempo até o primeiro tiro por nível) | B: só os níveis discretos; C: só a reação (percepção); D: nada, `Warn`, dificuldade só com dano/caído/PR/XP | E2 |
| **S28** arquivo | Gravar e reler um `profile.json` com campo novo; `FileIO` copiar/renomear/apagar; gravação por temporário e troca; tempo de gravação; gravação dentro do `Shutdown` chamado pelo `OnGameEnd` | B: cópia `profile.bak.json` antes de gravar direto; C (sem `OnGameEnd`): só gravação periódica e no fim da escaramuça | E1, E3 |
| **S29** estradas (6.1) | API de rede viária: caminho por estrada entre dois pontos da área | B: veículos com waypoint de movimento entre dois setores (a IA vanilla dirige por estrada sozinha) | 6.1 |
| **S30** corda (6.2) | Animação de descida por corda no conteúdo base | B: pouso rápido (especificação) | 6.2 |
| **S32** roupa | Trocar jaqueta e calça do corpo atual por outra variante da facção; tempo; itens órfãos | B: sem desbloqueio de camuflagem (desvio registrado) | E3 |
| **P17** custo | Custo do medidor de intensidade e da fila (sessão livre) | — | E5 |
| **S31** pouso (6.2/E0) | Extensão da S18: a IA vanilla pousa num ponto dado com erro ≤ 30 m e decola de novo | B: piloto `AER` destacado com passageiro (H1) | 6.2 |

Toda prova escreve `[ARC][PRB] S<n> ...` (quadro da §3). **Nenhuma prova toca o perfil real**: a sonda usa `profile.file = "profile-probe.json"` (J10).

#### A10 — Combinações desligadas (RNF-05) — 🔧 tabela fechada

| Desligado | O que acontece |
|---|---|
| `modules.atm = false` | Sem música; `ARC_Radio` sem *sink*: todo aviso sai em texto pelo `Notify` na hora, como hoje (inclusive os textos migrados); nenhuma `[ARC][ATM]` |
| `assists.dynamicMusic = false` (F11) | Sem música, música atual sai com fade; rádio igual |
| `assists.radioSubtitles = false` (F11) | Falas **com voz** saem sem texto; avisos **sem voz** continuam em texto (C6) |
| `modules.prg = false` | Sem XP, estatística, medalha, gravação de perfil e página de perfil (botão some); **dificuldade e modo continuam** (serviço do core); assistências continuam (F11 lê o `settings.json`); desbloqueios já ganhos continuam valendo (lidos do arquivo) |
| `modules.evt = false` (6.1) | Nenhum evento; nenhuma `[ARC][EVT]` |
| `modules.ins = false` (6.2) | Item some do F6 |
| `modules.esc = false` | `EVT` e `INS` descartados pela dependência (log e aviso já existentes); música só com a percepção do jogador; sem conquista nem sobrevivência na F10 |
| `modules.frt = false` | Conquista e sobrevivência fora da lista da F10; sem fala de setor; sem contra-ataque; inserção sem desvio de setor |
| `modules.req = false` | Sem multiplicador de PR, sem variantes de kit, eventos sem pagamento, sem inserção |
| `modules.wnd = false` | Dificuldade sem dano nem caído (`n/a`); sem fala de aliado caído; sem medalha de resgate |

Presets: `RNF05-sem-atm`, `RNF05-sem-prg`, `RNF05-sem-evt` (6.1), `RNF05-sem-ins` (6.2).

---

### B. Música dinâmica (ATM-01)

#### B1 — Fonte — ✅ (a) trilha do **jogo base** por referência, ❓ S25; (b) só com arquivo do usuário; ❌ música gerada

Ver `D-NOVA-7` (direitos). A referência é por GUID resolvido pelo `rdb_lookup.py` **sem** `--all-addons` (só o jogo base): som de mod do Workshop criaria dependência e dúvida de direito. Arquivos do usuário (b) entram só se ele os fornecer e disser que pode usá-los, numa pasta fora do Git (`ArcadeSkirmish/Sounds/ARC/User/`, no `.gitignore`), com o mod funcionando sem ela. O agente nunca gera nem baixa música.

#### B2 — Camadas ou faixas — ✅ (a) uma faixa por nível, troca com fade cruzado

As "camadas" do `03` viram "níveis" (corrigir o texto da `03`). (b) só com arquivos próprios em camadas, que não existem.

#### B3 — Tocar e fade — ❓ S25, com plano B escrito

Fade cruzado de `atm.music.fadeSec` (4 s) a 10 Hz pelo tick de 0,1 s do `ATM`, só durante a troca. Sem controle de volume por som: plano B (troca no fim natural da faixa; o fade da especificação vira desvio registrado). Sem tocar: plano C.

#### B4 — Medida de intensidade — 🔧 três entradas, **nenhuma vinda de abate**

- Inimigos vistos pela percepção do jogador e do esquadrão dele (padrão provado, `Support/ARC_FireSupportModule.c:1028-1032`, `UI/ARC_EnemyIntel.c:1-20`), com **idade da última visão** até 20 s (não some quando o alvo morre);
- dano recebido pelo jogador: variação da vida lida a 1 Hz (não precisa do `WND`); com o `WND`, `m_OnCharacterDowned` do jogador leva ao máximo;
- tiros e explosões próximos: só se a S25/P17 achar fonte barata (evento de perigo da IA ou de disparo das armas **dos esquadrões a até 150 m**, nunca todas as armas do mundo); senão, fora (desvio registrado).
- **Regra §1.4 (`D-NOVA-6`):** o `ATM` **não assina** `m_OnKillCredited`, `m_OnEntityDestroyed` nem `m_OnCharacterDowned` de inimigo. A queda de nível só acontece depois de `atm.music.downHoldSec` (20 s) abaixo do limiar **e** do mínimo de 15 s entre trocas: a música nunca "acalma" logo depois de um abate. Conferência por `grep` no código, no registro da etapa.
- Nota 0–100 a 1 Hz, janela de 20 s, limiares `tensionAt = 25`, `combatAt = 60`.

#### B5 — Regras da troca — ✅ subir na hora (respeitado o mínimo de 15 s), descer depois de 20 s abaixo; [U] música nas telas

Padrão: "exploração" com painel aberto (F10, F11, F6, perfil, resultado); silêncio na tela de troca por morte (a tela de troca é o momento de "por que morri", pilar 4).

#### B6 — Volume — 🔧 `settings.json` (`audio.musicVolume`, 0,6) e uma linha no F11; **nunca** o menu de áudio vanilla

- O volume é escolha do jogador, não parâmetro de balanceamento: vai no `settings.json`, num bloco novo `ARC_Settings.audio` (não em `ARC_Assists`, que é a lista da PRG-04, e não no `profile.json`, que o "Zerar" apaga).
- O menu de áudio vanilla exigiria `modded` do menu de opções: ❌. Desvio registrado da ATM-01 ("volume próprio no menu de áudio" → "no menu de assistências do mod").
- F11 ganha **uma** linha "Volume da música" logo abaixo de "Música dinâmica", com setas de 10% em 10% — exceção explícita à `D-136` ("nenhuma linha nova"), porque a própria especificação pede um controle num menu. Se a S25 mostrar que o som sai pelo barramento de música do jogo, o volume de música do jogo também vale (multiplica).

#### B7 — Música vanilla em dobro — ✅ não mexer; registrar o que a S25 achar

Os mundos do mod não põem gerenciador de música (`worlds/ARC/ARC_Eden_Layers/default.layer:1-35`). Se a S25 achar música vanilla tocando na escaramuça (por exemplo, na morte), o mod **não** a desliga por `modded`; a `ATM` evita tocar a sua nesses momentos (silêncio na tela de troca já cobre a morte).

#### B8 — Desempenho e memória — ✅

Nota a 1 Hz; fade a 10 Hz só durante a troca; nenhum traçado; uma faixa por vez (duas só durante o fade); parar e soltar no `OnSkirmishEnd` e no `Shutdown` (RNF-03), log `[ARC][ATM] Music stopped reason=end|shutdown|off`.

---

### C. Rádio, falas e legendas (ATM-02)

#### C1 — Fonte da voz — ✅ (a)+(b) onde a S26 achar, (c) no resto; (d) só com arquivo do usuário; **nenhuma voz gerada pelo mod**

#### C2 — Quais eventos falam — 🔧 todos os da especificação, **um caminho cada**, e nenhum disparado por abate ou por queda de inimigo

| Fala | Fonte (um escritor) | Classe |
|---|---|---|
| Morteiro inimigo chegando (ART-04); bombardeio (6.1); míssil (E7) | `ART` / `EVT` / `ATM` ao assinar `m_OnMissileWarning` | `THREAT` |
| Contato a até 100 m do jogador, primeira vez em 60 s | `ATM` pela percepção do esquadrão | `THREAT` |
| Confirmação de comando | `INF` (`ARC_Radio.Say` nas linhas de F10) | `COMMAND` |
| Pedido de fogo aceito, tiro, chegada, apoio a caminho | `ART`, `SEQ` | `COMMAND` |
| Marcação ("Contato, noroeste, 300 metros") | `MRK` (o texto da `D-97` migra) | `COMMAND` |
| Setor capturado/perdido | `FRT` (o "Rádio:" da `D-120` migra) | `SECTOR` |
| Pedido de apoio aéreo | `MSN` (o texto da `D-137` migra) | `SECTOR` |
| Evento aleatório anunciado (6.1) | `EVT` | `SECTOR` |
| Aliado do **próprio esquadrão** caído a até 300 m | `ATM` assina `m_OnCharacterDowned` **filtrando** facção do jogador e esquadrão dele | `AMBIENT` |

**Regra:** quem hoje escreve o texto passa a chamar `ARC_Radio.Say`; o `ATM` só fala sozinho o que ninguém fala hoje (contato próximo, aliado caído, míssil). [U] a verbosidade (padrão "todos").

#### C3 — Fila e prioridade — 🔧 regras fixas

- Uma fala por vez. `THREAT` **interrompe** a fala atual (que é descartada se for `SECTOR`/`AMBIENT`, ou volta ao topo se for `COMMAND`); as outras esperam.
- Descarte por idade: `SECTOR` e `AMBIENT` com mais de 5 s na fila (especificação); `COMMAND` com mais de 8 s; `THREAT` com mais de 10 s (uma ameaça velha engana).
- Fila de no máximo 6; ao estourar, sai a mais velha de menor classe.
- Mesma chave e mesmos argumentos em menos de `atm.radio.dedupSec` (6 s) viram uma só.
- Tick de 0,1 s do `ATM` (o mesmo da música), com saída cedo com a fila vazia.

#### C4 — Migração — ✅ um caminho só (`ARC_Radio`)

A troca é mecânica nas linhas da F10 e nas das Fases 3–5.1 que já estiverem no código; as que vierem depois seguem a nota da A3. **O `ART` e o `INF` não são herdados do `CLD_RIS`**: sem testes de ouro. Os avisos herdados (loja F6) **não** migram (`D-42`, RNF-07).

#### C5 — Legendas pelo `ARC_Notify` — ✅ e ❌ segunda área de texto

Legenda = linha do `Notify` com prefixo de quem fala ("Bravo-2: Contato, noroeste!"), na duração da fala (ou `ui.notifyDurationSec` sem voz). Uma segunda área violaria a `D-12` e a regra de regiões da `01` §8.1.

#### C6 — Legendas desligadas — ✅ só escondem o texto das falas com voz

Desligar não pode tirar informação de jogo (pilar 4). O texto do F11 diz "Legendas das falas".

#### C7 — Quem fala — ✅ padrão da pauta

Soldado do esquadrão do jogador (nome do personagem, como o "Ivanov" da `D-97`) para contato e comando; "QG" para setor, missão e eventos. Sem esquadrão vivo: "QG".

#### C8 — §1.4 — ✅ confirmado e escrito (`D-NOVA-6`)

Nenhuma fala disparada por `m_OnKillCredited`, `m_OnEntityDestroyed` ou queda de inimigo; nenhuma chave de texto com "abatido", "neutralizado", "kill". Evidência: `grep "Radio say" | grep -i -E "kill|abat|neutral"` vazio e conferência no código.

#### C9 — Falas vanilla em dobro — ✅ não mexer

O mod só fala o que a IA vanilla não fala (setor, comando, apoio, evento, contato próximo em `THREAT` só se a S26 mostrar que a vanilla não faz o mesmo; se fizer, a fala de contato do mod sai em texto, sem voz).

---

### D. Eventos aleatórios (ATM-03, Fase 6.1)

#### D1 — Quais eventos — ✅ os cinco, cada um com chave; viabilidade por prova

Comboio (S29, plano B sem API de estrada); bombardeio (mecanismo da barragem sem IA da `D-118`, S16; sem ela, fora); helicóptero abatido (destroço já no chão, sem voo); atirador (classificação `SHARPSHOOTER` guardada fora dos esquadrões de linha, F7; ponto alto por amostragem com traçados **do orçamento do diretor**); contra-ataque (onda dirigida da ESC-05, `Director/ARC_ContactTracker.c:1-5`).

#### D2 — Frequência — ✅ 240 s, o primeiro aos 300 s; só em `RUNNING`, nunca em `DECIDED`, nunca com o jogador numa tela de troca; sorteio ponderado sem repetir o último

#### D3 — Teto (`D-34`) — 🔧 **nenhum modo novo** na porta única

IA inimiga dos eventos (comboio, atirador, contra-ataque) pelo `AllowedSquadSize(f, n, DIRECTOR)` — são forças inimigas e contam no equilíbrio. Tripulação aliada do helicóptero abatido por `PURCHASE` com reserva `SetExternalReserve("EVT", 2)` enquanto viva (molde da `fase-4-1/E5`). Sem vaga: o evento não acontece, `[ARC][EVT] Event skipped type= reason=no_budget`, tenta outro no próximo intervalo.

#### D4 — Recompensas e escala — ✅ ×10 (`D-41`/`D-106`): 1.500, 2.000, 750, 1.000

Pagas pelo `REQ` ao assinar `m_OnRandomEventChanged(DONE)`, motivo `EVENT`, chaves `req.event*` (molde da `D-137`: `Earn` é protegido e tem escritor único).

#### D5 — §1.4 nas recompensas — 🔧 (a) para comboio, (b) para atirador, e **marcador que não reage a morte**

- Comboio: `DONE` só quando nenhum veículo do comboio se mexe há 30 s **e** passaram ≥ 30 s do último `Kill credited` de um veículo dele; aviso "+1.500 PR · Comboio interrompido".
- Atirador: pagamento sem aviso (`label` vazio, saldo só no F6, como os abates da `D-111`); o marcador fica pela duração fixa (`events.sniperMarkerSec`, 120 s) e só some nela.
- Contra-ataque e resgate não dependem de abate: aviso na hora.

#### D6 — Anúncio e mapa — 🔧 camada própria **9420** (`ARC_EventMap`), não a 9410

A `ARC_AirMap` (9410) é da Fase 5. Uma camada por dono evita acoplamento. Marcador arredondado a 50 m, fixo, que não segue o alvo nem reage a morte.

#### D7 — Bombardeio — ✅ padrão da pauta; soma com o ART-04

#### D8 — Helicóptero abatido — 🔧 sem `WND`, tripulação em pé

Destroço [API]; 2 tripulantes caídos com o `WND`, em pé sem ele; "escoltado" = tripulante vivo a até 50 m de um setor aliado (sem `FRT`: do ponto de surgimento aliado); os tripulantes **não** entram no esquadrão do jogador (seguem o jogador por ordem de mover, sem mudar o grupo; um grupo próprio do `EVT`).

#### D9 — Contra-ataque — ✅ depende do `FRT`; sem ele, fora da lista

#### D10 — Eventos × garantia de contato — ✅ o planejador não muda; o evento cria só o que é dele

---

### E. Perfil persistente (PRG-01)

#### E1 — Arquivo e segurança — 🔧 temporário + cópia + versão + bloco pendente

`$profile:ArcadeSkirmish/<profile.file>` (padrão `profile.json`). Gravação: escreve `profile.tmp.json`, relê, copia o atual para `profile.bak.json`, troca (S28; plano B: cópia e gravação direta). Carga: principal → `.bak` → `.corrupt.json` + padrões + aviso `prg.profile_corrupt` (RNF-09). Campo `version = 1` e migração por versão. Nunca perde XP em silêncio: perda sempre com `Warn` e aviso.

#### E2 — Quando gravar — 🔧 fim, `DECIDED`, `Shutdown` e a cada 5 min **como bloco pendente**

A contagem da partida fica num buffer (`ARC_SessionStats`). A gravação periódica grava o buffer como bloco `pending` do arquivo, **sem** somar ao perfil. No fim da escaramuça (`OnSkirmishEnd`), no `DECIDED` e no `Shutdown`, o buffer é somado (merge) e o `pending` some. Na carga, um `pending` deixado por queda do jogo é somado com `Info "Pending session recovered"`.

#### E3 — Estatísticas — 🔧 cada uma com fonte e comportamento sem ela; **sem mudar o `m_OnKillCredited`**

| Estatística | Fonte | Sem ela |
|---|---|---|
| Abates por tipo de alvo | `m_OnKillCredited` + classe da vítima (mapa da REQ-01, S14) | — |
| Abates por arma | arma na mão do corpo do jogador no `DIRECT` [API, ex.: gerenciador de armas]; `DOWNED_LATER` → "ferimento"; `FIRE_SUPPORT`/`SUPPORT` → "apoio" | aproximação registrada como desvio (troca de arma entre o tiro e o crédito) |
| Mortes | `m_OnPlayerKilled` | — |
| Setores capturados | `m_OnSectorOwnerChanged` com `PLAYER_PRESENT` | `FRT` off: 0 |
| Resgates | `m_OnCharacterRevived` com o jogador como quem reanima | `WND` off: 0 |
| Escaramuças vencidas | `m_OnSkirmishDecided` com a facção do jogador | — |
| Tempo de voo, missões aéreas | `GetFlightSeconds()`, `m_OnAirMissionChanged(DONE)` | só na `fase-6/E7` |

**Veredito sobre a assinatura:** mudar o `m_OnKillCredited` (Fase 3) para levar a arma mexeria num evento que a Fase 4 e a 4.1 já assinam e que pode já estar no código; a "arma na mão" serve para estatística de carreira. ❌ mudar a assinatura.

#### E4 — §1.4 e onde mostrar — 🔧 (a), com a regra do buffer (`D-NOVA-6`)

- **Nada que dependa de abate aparece durante a escaramuça** (`RUNNING`, inclusive `DECIDED` antes da página de resultado). A página de perfil pode ser aberta pela F10 no meio da partida, mas mostra **só o perfil somado das partidas encerradas** (o buffer não aparece): assim não serve para conferir um abate por diferença.
- **Tela de resultado** (`ARC_ResultPage`): XP ganho na partida (total, sem detalhar fonte), nível, barra e medalhas novas. Nunca número de abates. Mesma leitura da `D-111`, que já mostra "Melhor sequência" (F2). As chaves de texto das medalhas não contêm "kill" (o `grep -n "kill" UI/ARC_ResultPage.c` continua vazio).
- Página de perfil: estatísticas completas, inclusive abates por arma e por tipo — é estatística de carreira fora do combate, não "lista de abates na tela" no sentido da §1.4 (que é o retorno em tempo real). Se o usuário discordar, a chave `profile.showKillStats` (padrão `true`) as tira.

#### E5 — Fontes de XP — ✅ (b) tabela própria, valores da REQ-01 **sem** o ×10, × fator da dificuldade

Infantaria 10, tripulante/veículo leve 25, blindado 75, aeronave 100, setor com o jogador 50, setor do esquadrão 25, resgate 15, missão aérea 75 (E7), vitória 200, escaramuça com 10 min ou mais 50. Funciona sem `REQ`. XP **nunca** aparece durante a partida (nem no F6): só no resultado e no perfil.

#### E6 — Níveis — ✅ [U] 30 níveis, nível n pede 1.000 × n XP

#### E7 — Desbloqueios — 🔧 (a) variantes de kit pelo `REQ` + (c) cosméticos **só nas telas do mod**; (b) camuflagem só com a S32

- Variante de kit = outra arma **da mesma função e da mesma facção**, que o `ARC_ReqCatalog` acrescenta se `IsUnlocked`; nunca uma arma de classe superior (nada de fuzil de precisão no kit de fuzileiro). Lista calculada no `StartSkirmish` com o perfil somado: o que se desbloqueia no meio da partida vale na próxima (nenhum aviso em combate).
- Cosméticos: título no perfil e cor de destaque das páginas do mod. **Nunca** na retícula ou no HUD herdados (mudaria funcionalidade herdada, testes de ouro, RNF-07).
- Camuflagem: item "Uniforme <variante>" na categoria de kits, que troca só jaqueta e calça do corpo atual, a pé, num setor aliado; não segue a troca de corpo (molde da `D-116`). Só se a S32 aprovar; senão, desvio registrado.

#### E8 — Medalhas — ✅ 8, avaliadas e mostradas **só no merge** (fim)

As 4 da especificação mais "Primeira vitória", "Resgatar 10 aliados", "1 hora de voo" (E7), "Vencer no Difícil". A "10 abates numa única vida" é contada no buffer, por vida (entre `m_OnPlayerKilled`), e só aparece no fim. Lista ao usuário (`QT`), "com aprovação da direção criativa" (especificação).

#### E9 — Zerar — ✅ botão na página de perfil, duas confirmações com 3 s; cópia `profile.reset.json` antes; não toca no `settings.json` (F16)

#### E10 — Conteúdo de mods — ✅ só exibe o que existe; variante ausente na facção some da loja com log DEBUG

---

### F. Modos de jogo (PRG-02)

#### F1 — Quais modos e em que fase — ✅ livre e conquista na 6; sobrevivência e caça simplificada na 6.1

Modo não implementado **não aparece** na F10 (nem cinza), molde da `D-107`.

#### F2 — Como o modo chega — ✅ objeto de regras no core (`ARC_MatchRules`), montado no `StartSkirmish` antes do `OnSkirmishStart`

Campos: `mode`, `initialPlayerSectors` (0 = metade, padrão da Fase 4), `victoryFraction`, `enemyWaveIntervalFactor(progress)`, `frontEnabled`, `counterOffensiveAllowed`, mais os da dificuldade (§G). Nenhum `if (gameMode == ...)` espalhado: os módulos leem campos.

#### F3 — Livre — ✅ igual à Fase 4 (resultado com "Recomeçar" e "Contraofensiva")

#### F4 — Conquista — 🔧 depende do `FRT`; sem contraofensiva no resultado

Começa com 1 setor (o do surgimento aliado); vence com 100% (`victoryFraction = 1`), pelo caminho `DECIDED` existente; intervalo de onda inimiga × (1 − 0,5 × fração capturada), dentro do teto. A "Contraofensiva" não aparece na conquista (não faz sentido depois de 100%); "Recomeçar" sim. Sem `FRT`: o modo não aparece na F10, log `Mode unavailable mode=CONQUEST why=frt_off`.

#### F5 — Sobrevivência (6.1) — 🔧 reaproveita a presença do `FRT` num setor só

"Sem linha de frente" = o `FRT` não captura nada exceto o setor defendido (regra `frontEnabled = false`, `defendedSector`); a presença é a mesma função do `FRT` (nenhum segundo código de presença). Ondas crescem até o teto, depois só o intervalo diminui. Perde quando o setor cai. Placar (ondas) vai ao perfil como recorde. Sem `FRT`: modo fora da lista.

#### F6 — Caça ao oficial (6.1) — 🔧 (b) simplificada, sem "capturar" nem "interrogar"

Oficial = classificação `OFFICER` (fora dos esquadrões de linha; sem ela, o líder) com escolta pelo orçamento. Pistas só por documento (item no chão perto da escolta [API]) e pelo tempo. "Capturar" não tem mecânica vanilla e "interrogar" criaria uma ação nova sobre inimigo caído (choca com a §1.4 lida pela `D-92`: nada visível muda no inimigo caído): ficam fora, desvio registrado. **Vitória por eliminação com atraso** (§1.4): `DECIDED` só ≥ 45 s depois do crédito do abate do oficial, com o texto "Inteligência confirma: alvo fora de combate" (sem "abatido").

#### F7 — "Aleatório" — ✅ não mexe em modo nem dificuldade (desvio da ESC-01 registrado) [U]

#### F8 — Modo × módulos — ✅ tabela na `fase-6-1/E1`

Livre: tudo. Conquista: tudo, contraofensiva fora. Sobrevivência: eventos só bombardeio e contra-ataque (no setor defendido); sem inserção. Caça: eventos todos menos contra-ataque; inserção sim.

---

### G. Dificuldade (PRG-03)

#### G1 — Precisão e reação — 🔧 (a) níveis discretos pela S27, **escritor único** no nascimento, só inimigo

`ARC_MatchRules.ApplyToSpawnedAI(IEntity agent, string faction)`, chamado pelo `ARC_SquadFactory` para todo soldado criado (inclusive guarnição do ART e tripulações de apoio **inimigas**). Mapeamento das porcentagens para o nível medido pela S27 mais próximo. **Na dificuldade com fator 1,0, nada é chamado** (F1). Nenhum outro código chama `SetAISkill` (o `BHV` já está proibido, `fase-3/E6-ia-legivel.md:70`).

#### G2 — Dano e caído — ✅ só do jogador

`WND`: `ctx.damageValue *= wounds.playerDamageScale × rules.PlayerDamageMult()`; `GetDownedTime(true) = wounds.downedTimeSec × rules.DownedMult()`. A IA usa o seu (`aiDownedTimeSec`).

#### G3 — PR e XP — ✅ `Earn`: `basePts × req.earnMultiplier × rules.PointsMult()`; XP × `rules.XpMult()`

#### G4 — Preset × config — ✅ (b) multiplica

Os presets são **multiplicadores** em `difficulty.easy/normal/hard`; o `config.json` continua sendo a base (o que o usuário editou em `wounds.*` e `req.*` continua valendo em todas). "Personalizado" = `difficulty.custom`, nos mesmos campos.

#### G5 — Normal × fases já testadas — 🔧 **padrão: "Normal" = o jogo de hoje** (todos os fatores 1,0, IA vanilla); a tabela da especificação vai ao usuário

**Veredito.** O usuário calibrou o gosto com a IA e o dano vanilla (F1). Ligar a tabela da especificação como padrão mudaria o que ele joga hoje sem ele pedir, e misturaria a medida de equilíbrio das Fases 3–5. A resposta dele só troca números (`difficulty.normal.*`), sem mudar a arquitetura (`D-87`).

| Fator | Fácil | **Normal (padrão = hoje)** | Difícil |
|---|---|---|---|
| Precisão da IA inimiga (`aiAccuracy`) | 0,6 | 1,0 (sem chamar nada) | 1,0 + um nível acima do padrão do jogo, se a S27 achar um (`aiSkillStepUp = 1`) |
| Reação da IA inimiga (`aiReactionAdd`) | +0,5 | 0 | 0 |
| Dano no jogador (`playerDamage`) | 0,6 | 1,0 | 1,25 |
| Caído do jogador (`downed`, × 45 s) | 1,33 (60 s) | 1,0 (45 s) | 0,67 (30 s) |
| PR (`points`) | 1,5 | 1,0 | 0,8 |
| XP (`xp`) | 0,8 | 1,0 | 1,3 |

A alternativa "tabela da especificação" (Normal 0,8/+0,2/0,8) fica escrita na questão, pronta para trocar.

#### G6 — Personalizado — ✅ (b) no `config.json`, linha "Personalizado" na F10

#### G7 — No meio da partida — ✅ só muda no recomeço; o F11 não mostra

#### G8 — Aliados — ✅ habilidade vanilla sempre [U]

#### G9 — Dono — ✅ serviço do core (`ARC_MatchRules`); com `PRG` desligado, vale a escolhida

---

### H. Inserção por helicóptero (AER-11, Fase 6.2)

#### H1 — Quem pilota — 🔧 (c) `insertion.pilot = "AUTO"`: IA se S18 **e** S31; senão `AER` destacado, com a `D-114` estendida

**Proposta (`D-NOVA-16`, extensão da `D-114`):** a sessão destacada pode ter o **jogador como passageiro** quando a aeronave é de apoio (dono `SEQ` ou `INS`). Nesse caso: nenhuma tecla do voo age; o estado do `AER` é `DETACHED`, nunca `AUTOPILOT` do jogador; se o jogador ocupar o assento do piloto (só possível com piloto `AER`, assento vazio), o apoio termina (`pilot_taken`), a sessão passa a ser a dele, e daí em diante a aeronave é **do jogador** (registrada pela Fase 5). Sem S18/S31 e sem portão do `PHYSICS`: inserção indisponível (`why = "gate"`).

#### H2 — "Do jogador"? — ✅ não; fora do registro da Fase 5, dano vanilla, sem despistador

A `D-126` diz "nunca a de apoio": o registro ignora aeronave marcada como de apoio enquanto o apoio durar. Sem barra, sem `ARC_AircraftContext`. Coerente com a `D-113` (2).

#### H3 — Pedido — 🔧 só pelo F6 (item do `REQ`); sem `REQ`, indisponível

"Menu tático" = F6 (`D-107`). Pôr na roda T seria acoplar o `INS` à roda do `INF` e ao submenu do `SEQ`. Custo 0, recarga 180 s, um por vez, setor aliado e nenhum inimigo a 200 m.

#### H4 — Destino — ✅ `ARC_MapPick` com a S6; sem ela, o marcador do jogador (`World/ARC_MapMarkers.c:10-20`); só dentro da área

#### H5 — Embarque — ✅ padrão da pauta; quem não couber fica com a ordem anterior

#### H6 — Rota e aviso — 🔧 rota pela grade (BFS sobre setores não inimigos; sem `FRT`, linha reta); zona quente → `ARC_Radio.Say(THREAT, "ins.lz_hot")` e o piloto escolhe sozinho o ponto livre mais próximo a ≥ 150 m dos inimigos vistos (nenhuma tela nova a bordo)

#### H7 — Desembarque — 🔧 pouso rápido; o jogador sai pela tecla vanilla (X); o helicóptero espera o jogador sair **até** 30 s, os outros até 5 s

A especificação limita a exposição; decolar com o jogador dentro contra a vontade dele quebra o pilar 3. [U] o tempo.

#### H8 — Teto — ✅ `PURCHASE` + `SetExternalReserve("INS", n)`; sem vaga, recusa sem gastar recarga

#### H9 — Abatido — ✅ vanilla; a recarga conta

#### H10 — Reaproveitamento — ✅ `ARC_SupportHeli` extraído do `ARC_SupportGunship` na `fase-6-2/E1`, com o quadro de evidência da `fase-4-1/E5` refeito (regressão)

---

### I. Controle (gamepad)

#### I1 — Entra ou não — ✅ (a) fora, por questão ao usuário com padrão "fora"; reabre só por pedido dele, numa refinação nova

`D-14` (ele não usa controle). A §5 ("rodas com mouse e com controle") fica como desvio registrado. A roda já seleciona por ângulo (`ARC_Wheel.IndexFromAngle`), então o custo de reabrir é baixo; mas sem usuário de controle, não há quem aceite pelo log.

#### I2 — Se entrar — n/a nesta sabatina (vira pauta própria)

---

### J. Interface, teclas, desempenho, configuração e evidência

#### J1 — Página de perfil — ✅ `ARC_ProfilePage` no `ARC_PanelMenu`, botão "Perfil" na F10, sem tecla nova

#### J2 — F10 — ✅ setas de modo e dificuldade ligadas; lista de modos = só os disponíveis; "Personalizado"; `setup.difficulty_soon` sai; `ARC_Settings.Validate()` corrige valor desconhecido para `NORMAL`/`FREE` com `Warn`

#### J3 — Resultado — ✅ XP, nível, medalhas novas; na sobrevivência, ondas; nada de abates (`grep` vazio)

#### J4 — F11 — 🔧 `ItemPhase` 11 e 12 passam ao `CURRENT_PHASE` vigente quando a E5 e a E4 entram (molde da `D-136`); **uma** linha nova (volume, B6)

#### J5 — Teclas — ✅ nenhuma tecla nova nas Fases 6, 6.1 e 6.2 (perfil por botão, inserção pelo F6 e pelo mapa, descida pela tecla vanilla)

#### J6 — Camadas — 🔧 legendas no `Notify` (9600); eventos 9420 (`ARC_EventMap`, 6.1); rota e destino da inserção 9430 (`ARC_InsertionMap`, 6.2)

#### J7 — Desempenho — ✅ `ATM` 0,1 s com saída cedo (nota a 1 Hz); `PRG` 2 s; `EVT` 1 s; `INS` 0,5 s; gravação de perfil fora do tick (no fim e a cada 5 min); nenhum traçado novo por quadro; o atirador gasta traçados do orçamento do diretor; `costMs` no `Summary` de `ATM`, `PRG`, `EVT`, `INS`

#### J8 — Configuração — ✅ blocos novos (§4); faixas no `Validate()`; **nada novo em `ARC_Assists`**; `ARC_Settings.audio` novo

#### J9 — Log — ✅ linhas da §3

#### J10 — Presets — 🔧 todos os presets da Fase 6 (e o `fumaca.sh`) usam `profile.file = "profile-test.json"`

`F6-E0`, `F6-dificuldade`, `F6-perfil`, `F6-radio`, `F6-musica`, `F6-conquista`, `F61-eventos`, `F61-sobrevivencia`, `F61-oficial`, `F62-insercao`, `RNF05-sem-atm`, `RNF05-sem-prg`, `RNF05-sem-evt`, `RNF05-sem-ins`. O `jogar.bat` sem preset usa o perfil real.

#### J11 — Quadros — ✅ §3

#### J12 — Fim do roteiro — ✅ §5 (inclui a lista do que fica fora)

### K. Questões de gosto

Todas confirmadas com o padrão da pauta, salvo: **G5** muda o padrão para "Normal = hoje" (`QT-NOVA-1`, a mais importante); **B6** muda de lugar (`settings.json` e F11, não `config.json`); **H7** ganha a espera pelo jogador; **E4** ganha a chave de esconder estatísticas de abate; **F6** perde "interrogar"/"capturar" (vira [J], com desvio). Tabela final na §4.

---

## 2. Coerência com `00`–`03`, decisões e especificação

| # | Ponto | Proposta |
|---|---|---|
| K1 | `01` §4.1 lista fechada | Nenhum `modded` (`D-NOVA-4`); prova que pedir um para a etapa |
| K2 | `D-37` | Nada global; dois serviços sem tick no runtime (`ARC_Radio`, `ARC_ProfileStore`) |
| K3 | `D-34`/`D-112` | Eventos e inserção pela porta única, sem modo novo; reservas por dono `EVT`, `INS` |
| K4 | `D-113`/`D-114`/`D-126` × AER-11 | Piloto IA só com S18+S31; senão `AER` destacado **com passageiro** (extensão explícita); fora do registro; `pilot_taken` vira aeronave do jogador |
| K5 | `D-12` | Legendas são linhas do `Notify`; `ARC_Radio` é fila **antes** dele, não canal novo |
| K6 | `D-89` "um evento só" | A Fase 6 não declara eventos de outras fases (portão duro); `m_OnKillCredited` não muda |
| K7 | `D-108` escritor único | `m_OnRandomEventChanged` só do `EVT`; `REQ` paga `EVENT` |
| K8 | `D-111`/`D-118`/`D-134`/`D-137` × §1.4 | Regra da Fase 6 (`D-NOVA-6`): nada dependente de abate durante a partida; buffer só no fim; atrasos de 30–45 s nos eventos e no oficial; música sem entrada de abate |
| K9 | `D-97`/`D-120` | Desvios fechados na `fase-6/E4` (texto migra para `ARC_Radio`) |
| K10 | `D-99` | Dano e caído pelos ganchos do `WND`, multiplicados; nenhum código novo no caminho de dano |
| K11 | `D-106`/`D-41` | Eventos ×10; XP sem ×10 (escala própria) |
| K12 | `D-107`/`D-116` | Variantes de kit e uniforme pela loja, só a pé, sem seguir a troca de corpo |
| K13 | `D-136` | Molde do `ItemPhase`; exceção: linha de volume |
| K14 | `D-14` | Controle fora, por questão com padrão |
| K15 | `D-86`/`D-102`/`D-121` | Quinta exceção (`D-NOVA-1`) |
| K16 | `D-87` | Presets com perfil de teste; `Summary` dos módulos novos; questões com padrão |
| K17 | Q5 (`02:270`) | Continua "não"; o bloco `pending` não é salvamento de partida (só contagem) |
| K18 | Especificação §8.3 ("não remova requisitos") | Nada é removido por conta própria: o que não couber vira desvio registrado com a alternativa mais próxima ou questão com padrão |
| K19 | PRG-04 "salvas no perfil" | Leitura registrada (F16); assistências no `settings.json` |
| K20 | RNF-07 | Cosméticos nunca no HUD/retícula herdados; textos da loja herdada não migram para o rádio |

---

## 3. Quebra em etapas, com dependências e evidência no log

Formato das pastas igual ao da `fase-5/`: `00-visao-geral.md`, uma etapa por arquivo, cada uma abrindo com **"Padrões de gosto em uso"** e fechando com **"Critério → evidência no log"**. Provas: **S25–S32** e **P17**.

### Fase 6 (pasta `fase-6/`, ramo `fase-6`, do `fase-5-1`)

| Etapa | Conteúdo | Depende de |
|---|---|---|
| **E0 — Provas** | `ARC_MetaProbe` (`debugging.metaProbe`); S25, S26, S27 (duelo automático), S28, S29, S30, S32 estáticas/automáticas; P17 na sessão livre; preset `F6-E0` | — (já) |
| **E1 — Base** | DTOs `atm`, `profile`, `difficulty`, `modes`, `modules.atm`, `logging.atm/prg`; `ARC_Settings.audio`; `ARC_MatchRules` no core; `ARC_Radio` + `ARC_RadioSink` (sem *sink*: `Notify`); `ARC_ProfileStore` (carga, gravação, `.bak`, `.corrupt`, `pending`, `profile.file`); `PRG` → `ARC_ProgressModule` em `Progress/`; `ATM` vazio desligável; F10 com setas (só FREE; presets de dificuldade sem efeito ainda); seção do `log.sh`; presets `RNF05-sem-atm`, `RNF05-sem-prg` | E0 (S28); **`fase-3/E6`, `fase-4/E6`, `fase-4-1/E4` no código** |
| **E2 — Dificuldade** | PRG-03: `ApplyToSpawnedAI` (S27), dano e caído no `WND`, PR no `Earn`, fator de XP guardado, "Personalizado"; preset `F6-dificuldade` | E1; S27 |
| **E3 — Perfil** | PRG-01: buffer, estatísticas, XP, níveis, medalhas no merge, desbloqueios (variantes, título, uniforme pela S32), `ARC_ProfilePage`, linhas da `ARC_ResultPage`, zerar; preset `F6-perfil` | E2; S32 |
| **E4 — Rádio** | ATM-02: `ARC_RadioQueue`, *sink* do `ATM`, classes, descarte, deduplicação, voz (S26), legendas (F11 item 12), migração das linhas de F10 e das Fases 3–4.1; notas nos documentos ainda não codificados; preset `F6-radio` | E1; S26 |
| **E5 — Música** | ATM-01: `ARC_CombatIntensity`, `ARC_MusicDirector`, níveis, histerese, fade (S25), volume (F11 linha nova), F11 item 11; preset `F6-musica` | E4; S25, P17 |
| **E6 — Conquista** | PRG-02: `ARC_MatchRules` de modo, setor inicial, vitória a 100%, ondas por progresso, F10 com CONQUEST (só com `FRT`); preset `F6-conquista` | E1 |
| **E7 — Ligações com a Fase 5** | Tempo de voo, missões aéreas, medalhas "1 hora de voo" e "Descida com tripulação viva", fala do míssil (`THREAT`), fala do pedido de apoio | **`fase-5/E1`, `fase-5-1/E1` no código**; pode ficar pendente |
| **E8 — Teste integrado** | Sessões livres de 30 min em Everon e Arland; quadros E1–E6 (E7 se houver); `costMs`; `RNF05-*`; perfil real intacto depois dos presets | E1–E6; **Fases 3, 4 e 4.1 aprovadas** |

### Fase 6.1 (pasta `fase-6-1/`, ramo `fase-6-1`, do `fase-6`)

| Etapa | Conteúdo | Depende de |
|---|---|---|
| **E1 — Base dos eventos** | `EVT` desligável, depende de `ESC`; `m_OnRandomEventChanged`; `ARC_EPointsReason.EVENT` (no fim); `req.event*` e assinatura no `REQ`; `ARC_EventMap` (9420); catálogo com `SHARPSHOOTER` e `OFFICER` guardados fora da linha; agenda (240 s/300 s, pesos, sem repetir); preset `F61-eventos`, `RNF05-sem-evt` | **`fase-6/E4`, `fase-6/E6` no código** |
| **E2 — Contra-ataque e bombardeio** | onda dirigida no setor recém-capturado (com `FRT`); barragem da `D-118` (S16) | E1; mole `fase-4-1/E3` |
| **E3 — Comboio e atirador** | comboio (S29, plano B); atirador (ponto alto, revelado no primeiro tiro, marcador de duração fixa, pagamento silencioso) | E1; S29 |
| **E4 — Helicóptero abatido** | destroço, tripulação pelo orçamento, escolta, pagamento | E1; mole `WND` |
| **E5 — Sobrevivência** | regras, setor defendido, ondas, placar no perfil; preset `F61-sobrevivencia` | E1 |
| **E6 — Caça ao oficial** | simplificada; vitória com atraso; preset `F61-oficial` | E1 |
| **E7 — Teste integrado** | idem à `fase-6/E8` | E1–E6; **Fase 6 aprovada** |

### Fase 6.2 (pasta `fase-6-2/`, ramo `fase-6-2`, do `fase-6-1`)

| Etapa | Conteúdo | Depende de |
|---|---|---|
| **E0 — Prova S31** | pouso da IA vanilla num ponto dado | portão do `PHYSICS`; S18 |
| **E1 — Base** | `ARC_SupportHeli` extraído (regressão da `fase-4-1/E5`); `INS` desligável; item no F6; `D-114` com passageiro; exclusão do registro da Fase 5; `ARC_InsertionMap` (9430); preset `RNF05-sem-ins` | **`fase-4-1/E5`, `fase-5/E1`, `fase-6/E1` no código** |
| **E2 — Voo, embarque e desembarque** | chegada, embarque, rota, zona quente, pouso rápido, partida, limpeza; preset `F62-insercao` | E1; S31 ou piloto `AER`; mole S6 |
| **E3 — Teste integrado** | idem | E1–E2; **Fases 4.1, 5 e 6 aprovadas** |

### "Critério → evidência no log"

| Etapa | Critério | Evidência no log |
|---|---|---|
| 6/E0 | Provas | `[ARC][PRB] S25 musicInWorld=0 tracks=<n> play=OK fade=VOLUME|NONE bus=MUSIC|SFX|UI`; `S26 voiceEvents=<n> contact=1|0 manDown=1|0 hqRadio=1|0 playOnChar=OK|FAIL`; `S27 skill=OK levels=<lista> default=<nivel> hitRate <nivel>=<f> ... reactMs <nivel>=<ms>`; `S28 write=OK read=OK newField=default rename=OK|NA copy=OK|NA writeMs=<ms> onGameEnd=OK|FAIL`; `S29 roadApi=<classe>|NONE`; `S30 fastrope=NONE|<anim>`; `S32 outfitSwap=OK|FAIL ms=<ms> leaked=<n>`; `P17 atmCostMs=<ms> intensityMs=<ms>` |
| 6/E1 | Módulos e RNF-05 | `[ARC][CORE] Module initialized: ATM`; com `false`: `Module disabled by config: ATM` e nenhuma exceção com `ARC` |
| 6/E1 | Regras | `[ARC][CORE] Match rules mode=FREE difficulty=NORMAL ai=1.00 dmg=1.00 downed=1.00 pts=1.00 xp=1.00` a cada `Skirmish started` |
| 6/E1 | Perfil | `[ARC][PRG] Profile load file=profile.json version=1 xp=<n> level=<n> pending=0`; corrompido: `ERROR ... Profile corrupt: copied to profile.corrupt.json, recreated` + `Notify: <prg.profile_corrupt>`; `.bak`: `WARN ... Profile restored from bak` |
| 6/E1 | Rádio sem *sink* | com `RNF05-sem-atm`: `Notify:` das confirmações de comando iguais às de antes, e nenhuma `[ARC][ATM]` |
| 6/E2 | Dificuldade | `[ARC][PRG] Difficulty applied preset=EASY ai=0.60->level=<nivel> react=+0.50 dmg=0.60 downed=1.33 pts=1.50 xp=0.80`; no NORMAL: `ai=1.00 skill=untouched`; `[ARC][ESC] AI skill set n=<k> faction=<inimiga>` só fora do NORMAL e nunca para a facção do jogador |
| 6/E2 | Dano/caído/PR | `[ARC][WND] Player hit scale=<wounds×dmg>`; `Downed limit=<s> player=1`; `[ARC][REQ] Earn reason=<r> pts=<base×earn×pts>` |
| 6/E3 | Buffer e merge | `[ARC][PRG] Session merged xp=+<n> level=<a>-><b> medals=+<lista> stats=<k>`; a cada 5 min `Profile autosave pending=1`; depois de queda: `Pending session recovered xp=+<n>` |
| 6/E3 | §1.4 | nenhuma linha `[ARC][PRG]` com `xp=` ou `medal` entre `Skirmish started` e `Session merged` além do `autosave pending=1`; nenhum `Notify:` com chave `prg.*` em `RUNNING`; `grep -n "kill" UI/ARC_ResultPage.c` vazio |
| 6/E3 | Desbloqueios | `[ARC][PRG] Unlocks level=<n> items=<lista>`; `[ARC][REQ] Kit variant added role=<r> weapon=<p>` só no `StartSkirmish` |
| 6/E3 | Zerar | `[ARC][PRG] Profile reset backup=profile.reset.json` e `settings.json` com a mesma data de antes |
| 6/E4 | Fila | `[ARC][ATM] Radio say prio=COMMAND key=<k> speaker=SQUAD voice=1|0 queued=<n>`; `Radio dropped prio=SECTOR age=5.2 key=<k>`; `Radio interrupted by=THREAT key=<k>`; `Radio dedup key=<k>` |
| 6/E4 | Legendas | com `radioSubtitles=false`: `Radio say ... voice=1 subtitle=0` e `voice=0 subtitle=1` |
| 6/E4 | §1.4 | `grep "Radio say" | grep -i -E "kill|abat|neutral"` vazio; nenhuma `Radio say` nos 30 s seguintes a um `Kill credited` que não tenha outra causa registrada (conferência no registro) |
| 6/E4 | Migração | nenhum `Notify:` de `cmd.ack_*`, `art.*`, `frt.radio_*`, `mrk.*` sem a `Radio say` correspondente com `ATM` ligado |
| 6/E5 | Música | `[ARC][ATM] Music level=EXPLORE->TENSION score=<n> reason=seen=<n> dmg=<v> fx=<n> fade=4.0`; intervalo entre `Music level` ≥ 15 s; descida só depois de `below=20s`; `Music stopped reason=end` no fim |
| 6/E6 | Conquista | `[ARC][CORE] Match rules mode=CONQUEST initialSectors=1`; `[ARC][ESC] Wave interval factor=<f> progress=<p>`; `[ARC][FRT] Decided winner=<f> fraction=1.00`; resultado sem botão "Contraofensiva"; sem `FRT`: `Mode unavailable mode=CONQUEST why=frt_off` |
| 6/E7 | Ligações aéreas | `[ARC][PRG] Session merged ... flightSec=+<s> airMissions=+<n>`; `[ARC][ATM] Radio say prio=THREAT key=atm.missile` depois de `[ARC][AAA] Launch` |
| 6.1/E1 | Agenda e teto | `[ARC][EVT] Event start id=<n> type=CONVOY pos=<snap>`; intervalo entre `Event start` ≥ 240 s; `Event skipped type=<t> reason=no_budget`; `TotalAlive` nunca acima do teto |
| 6.1/E2–E4 | Fim e pagamento | `[ARC][EVT] Event end id=<n> result=DONE|FAILED|EXPIRED after=<s>`; `[ARC][REQ] Earn reason=EVENT pts=1500 total=<n>` |
| 6.1/E3 | §1.4 | `Event end type=CONVOY` ≥ 30 s depois do último `Kill credited` de veículo do comboio; atirador: `Earn reason=EVENT ... label=0` e `Marker removed reason=timer` |
| 6.1/E5 | Sobrevivência | `[ARC][EVT] Wave start n=<k> size=<s>`; `Survival lost wave=<k>`; `[ARC][PRG] Record survivalWaves=<k>` |
| 6.1/E6 | Oficial | `[ARC][EVT] Officer spawned role=OFFICER|LEADER`; `Clue found n=<k> radius=<m>`; `[ARC][FRT] Decided` ≥ 45 s depois do crédito do oficial |
| 6.2/E0 | Prova | `[ARC][PRB] S31 aiLand err=<m> time=<s> ok=1|0` |
| 6.2/E1 | Base e regressão | `[ARC][INS] Available=1|0 why=<w>`; quadro da `fase-4-1/E5` com as mesmas linhas `[ARC][SEQ] Gunship ...`; nenhuma `[ARC][AER] Aircraft registered` para a aeronave da inserção |
| 6.2/E2 | Inserção | `[ARC][INS] Requested dest=<snap> pilot=AI|AER`; `Pickup landed dist=<m>`; `Boarded n=<k>/<m> after=<s>`; `Route sectors=<n> avoided=<k>`; `LZ hot moved=<m>`; `Dropoff ground=<s> playerOut=1`; `Ended reason=done|shot_down|pilot_taken` |
| Todas | Custo | `[ARC][ATM] Summary t=<s> level=<l> said=<n> dropped=<n> costMs=<ms>`; `[ARC][PRG] Summary t=<s> sessionXp=<n> saves=<n> costMs=<ms>`; `[ARC][EVT] Summary ...`; `[ARC][INS] Summary ...` |
| Todas | Perfil de teste | depois de um preset, `Profile load file=profile-test.json` e o `profile.json` real com a mesma data de antes |

---

## 4. Decisões, riscos e questões propostas

### Decisões

| ID | Decisão | Motivo |
|---|---|---|
| D-NOVA-1 | **Quinta exceção e divisão em três.** Fase 6 (PRG-03, PRG-01, ATM-02, ATM-01, PRG-02 livre e conquista, ligações com a Fase 5), Fase 6.1 (ATM-03, sobrevivência, caça ao oficial), Fase 6.2 (AER-11). Ramos `fase-6` (do `fase-5-1`), `fase-6-1`, `fase-6-2`. E0 já. Fase 6 E1–E6 com `fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código; E7 com `fase-5/E1` e `fase-5-1/E1`; 6.1 com `fase-6/E4` e `E6`; 6.2 com `fase-4-1/E5`, `fase-5/E1`, `fase-6/E1`. Testes integrados: 6 com 3, 4, 4.1 aprovadas; 6.1 com 6; 6.2 com 4.1, 5 e 6. Merge pela cadeia | Pedido do usuário; molde `D-102`/`D-121`; a AER-11 tem portões que as outras não têm |
| D-NOVA-2 | **Portão duro de compilação**; dependências moles só de execução (tabela da A3); textos de rádio de etapas codificadas depois nascem em `ARC_Radio` se a `fase-6/E4` existir | `D-89`; `D-103` |
| D-NOVA-3 | **Lugar e nomes.** Serviços: `ARC_MatchRules` (core), `ARC_Radio` e `ARC_ProfileStore` (runtime). Módulos: `ATM` (0,1 s, sem dependência dura), `PRG` renomeado `ARC_ProgressModule` (2 s), `EVT` (6.1, 1 s, depende de `ESC`), `INS` (6.2, 0,5 s, depende de `ESC`). Ordem `..., MSN, ATM, EVT, INS`. Nada global | `01` §5.3, §6; RNF-05; `D-37` |
| D-NOVA-4 | **Nenhum `modded` novo** nas Fases 6, 6.1 e 6.2; prova que pedir um para a etapa | `01` §4.1; molde `D-104` |
| D-NOVA-5 | **Rádio por serviço, não por evento.** `ARC_Radio.Say(prio, key, args, speaker, source, voiceTag)` com *sink* do `ATM`; sem *sink*, `Notify` na hora. Evento novo só `m_OnRandomEventChanged` (6.1, `EVT`); `ARC_EPointsReason.EVENT` no fim | `D-12`, `D-107`, `D-108` |
| D-NOVA-6 | **§1.4 na Fase 6.** Nada dependente de abate aparece durante a partida: XP, estatística e medalha num buffer, somado e mostrado só no fim; página de perfil com dados de partidas encerradas; resultado sem número de abates e com chaves sem "kill"; nenhuma fala por abate ou por queda de inimigo; música sem entrada de abate e com descida só depois de 20 s; fim de comboio ≥ 30 s depois do último crédito; atirador pago sem aviso e marcador de duração fixa; vitória da caça ≥ 45 s depois | §1.4; `D-111`, `D-118`, `D-134`, `D-137` |
| D-NOVA-7 | **Áudio e direitos.** Só recursos do **jogo base**, por referência (GUID pelo `rdb_lookup.py` sem `--all-addons`), nunca copiados; arquivos do usuário só se ele os fornecer e disser que pode usá-los, em `Sounds/ARC/User/` fora do Git, com o mod funcionando sem eles; o agente nunca gera nem baixa música ou voz | Especificação ATM-02; direitos de terceiros |
| D-NOVA-8 | **Dificuldade.** Multiplicadores por preset sobre a base do `config.json`; escritor único da habilidade da IA no nascimento (`ARC_SquadFactory` → `ARC_MatchRules.ApplyToSpawnedAI`), só inimigo, nada chamado com fator 1,0; dano e caído só do jogador pelos ganchos do `WND`; PR no `Earn`; XP no `PRG`; vale a partida inteira; "Personalizado" no config | PRG-03; `D-99`; F1 |
| D-NOVA-9 | **Normal = o jogo de hoje** (todos os fatores 1,0, IA vanilla) até o usuário responder; a tabela da especificação fica escrita na `QT-NOVA-1` | F1; `D-87` |
| D-NOVA-10 | **Perfil.** `profile.json` (chave `profile.file`), versão, temporário + `.bak` + `.corrupt`, bloco `pending` gravado a cada 5 min e somado no fim/`DECIDED`/`Shutdown`, recuperado na carga; zerar com cópia, sem tocar no `settings.json`; presets e sonda com perfil de teste | RNF-09; F12, F14, F16 |
| D-NOVA-11 | **Progressão.** XP por tabela própria (REQ-01 sem ×10, mais vitória e duração) × dificuldade; 30 níveis; 8 medalhas avaliadas no merge; desbloqueios valem a partir da escaramuça seguinte: variantes de kit da mesma função e facção pelo `REQ`, título e cor das páginas do mod, uniforme só com a S32; nada no HUD herdado | PRG-01; RNF-07; `D-116` |
| D-NOVA-12 | **Estatística de abate sem mudar o `m_OnKillCredited`**: tipo pela classe da vítima; arma pela arma na mão no `DIRECT`; demais motivos em categorias próprias | `D-89`; E3 |
| D-NOVA-13 | **Rádio.** Classes `THREAT > COMMAND > SECTOR > AMBIENT`; uma fala por vez; `THREAT` interrompe; descarte por idade (5/5/8/10 s); fila de 6; deduplicação 6 s; legenda = linha do `Notify` com quem fala; `radioSubtitles` só esconde texto de fala com voz; quem já escreve o texto chama `ARC_Radio`; o `ATM` fala sozinho só contato próximo, aliado do esquadrão caído e míssil; nenhuma fala vanilla desligada | ATM-02; `D-12`, `D-97`, `D-120` |
| D-NOVA-14 | **Música.** Uma faixa por nível (exploração, tensão, combate), fonte da S25; nota a 1 Hz por percepção, dano e (se barato) disparos de esquadrões a 150 m; mínimo de 15 s entre trocas; subida na hora; descida depois de 20 s; fade de 4 s (plano B fim de faixa); volume em `settings.json` (`audio.musicVolume`) com uma linha no F11, exceção à `D-136`; menu de áudio vanilla fora | ATM-01; `D-136` |
| D-NOVA-15 | **Modos.** `ARC_MatchRules` com campos lidos pelos módulos; modo não implementado não aparece; livre = Fase 4; conquista com `FRT` (1 setor inicial, 100%, ondas aceleram até 2×, sem contraofensiva); sobrevivência (6.1) com a presença do `FRT` num setor; caça (6.1) só com documentos e tempo, sem capturar nem interrogar, vitória com atraso; "Aleatório" não mexe em modo nem dificuldade | PRG-02; ESC-01 (desvio) |
| D-NOVA-16 | **Inserção (6.2).** Módulo `INS` sobre `ARC_SupportHeli` comum ao `SEQ`; piloto `AUTO` (IA com S18 e S31; senão `AER` destacado); a `D-114` passa a admitir **o jogador como passageiro de aeronave de apoio** (estado `DETACHED`, nenhuma tecla do voo); ocupar o piloto encerra o apoio e a aeronave vira do jogador; fora do registro da Fase 5 enquanto for de apoio; só pelo F6; destino por `ARC_MapPick` ou marcador; teto por `PURCHASE` + reserva `INS` | AER-11; `D-113`, `D-114`, `D-126`; F5, F6 |
| D-NOVA-17 | **Eventos (6.1).** `EVT` com agenda 240/300 s; IA inimiga por `DIRECTOR`, aliada por `PURCHASE` + reserva `EVT`; sem vaga, evento pulado; recompensas ×10 pagas pelo `REQ` (`EVENT`); mapa 9420 arredondado e fixo; `SHARPSHOOTER` e `OFFICER` guardados fora dos esquadrões de linha | ATM-03; `D-34`, `D-106`, `D-130` |
| D-NOVA-18 | **Interface e teclas.** Nenhuma tecla nova; página de perfil por botão na F10; F10 com setas; resultado com XP, nível e medalhas; `ItemPhase` 11 e 12 pelo molde da `D-136`; camadas 9420 (`ARC_EventMap`) e 9430 (`ARC_InsertionMap`) | `00` §10; `D-136` |
| D-NOVA-19 | **Evidência.** `ARC_MetaProbe` (`debugging.metaProbe`), S25–S32, P17; `Summary` de `ATM`, `PRG`, `EVT`, `INS` com `costMs`; presets `F6-*`, `F61-*`, `F62-*`, `RNF05-sem-atm/prg/evt/ins`, todos com `profile.file = "profile-test.json"` | `D-87`; F12 |
| D-NOVA-20 | **Controle (gamepad) fora** até o usuário dizer que usa; desvio da §5 registrado; reabrir é refinação nova | `D-14` |
| D-NOVA-21 | **Leitura da PRG-04:** "perfil" = pasta de perfil local; assistências, idioma, última escaramuça e volume no `settings.json`; o `profile.json` só tem progressão | F16 |
| D-NOVA-22 | **Fechamento do roteiro:** lista do que fica fora do mod depois da Fase 6 (§5.3), registrada no `03` e no `02` | Última fase; especificação §8.3 |

### Riscos

| ID | Risco | Prob./impacto | Mitigação | Situação |
|---|---|---|---|---|
| R-NOVO-1 | Sem música do jogo base tocável por script, ou sem controle de volume | Média / médio | S25; plano B fim de faixa; plano C sem música | Aberto até a E0 |
| R-NOVO-2 | Falas vanilla não disparáveis de fora, ou só com `modded` | Alta / baixo | S26; bipe + texto | Aberto até a E0 |
| R-NOVO-3 | `SetAISkill` com efeito pequeno ou nulo na precisão | Média / médio | S27 mede; fatores de dano/caído/PR/XP continuam | Aberto até a E0 |
| R-NOVO-4 | Perfil perdido ou corrompido por queda durante a gravação | Baixa / alto | temporário + `.bak` + `pending` + aviso | Aberto até a E1 |
| R-NOVO-5 | Presets e provas automáticas sujam o perfil real com XP e medalhas | Alta se não tratado / médio | `profile.file` de teste em todo preset; evidência pela data do arquivo | Aberto até a E1 |
| R-NOVO-6 | A dificuldade muda o equilíbrio já aceito nas Fases 3–5 | Média / alto | Normal = hoje (`D-NOVA-9`); nada chamado com fator 1,0 | Aberto até a resposta da `QT-NOVA-1` |
| R-NOVO-7 | XP, medalha, estatística, música ou rádio vazam confirmação de abate (§1.4) | Média / médio | Buffer; atrasos; sem entrada de abate; `grep` | Aberto até a E3/E5 |
| R-NOVO-8 | Duas mensagens da mesma coisa (texto antigo + fala nova) | Média / baixo | Um caminho (`ARC_Radio`); nota nos documentos ainda não codificados | Aberto até a E4 |
| R-NOVO-9 | Fila do rádio cala avisos de jogo importantes (setor perdido descartado aos 5 s) | Média / médio | O descarte por idade vale só para a voz; o texto de um aviso nunca é descartado (ver nota abaixo); conferir `dropped=` no `Summary` | Aberto até a E4 |
| R-NOVO-10 | Música e voz vanilla sobrepostas à do mod | Média / baixo | S25/S26; silêncio na tela de troca; contato do mod sem voz se a vanilla já fala | Aberto até a E5 |
| R-NOVO-11 | A conquista fica longa ou impossível com o teto baixo | Média / médio | Fator de onda limitado a 2×; preset `F6-conquista` | Aberto até a E6 |
| R-NOVO-12 | Eventos raros numa sessão de 10 min | Alta / médio | `F61-eventos` (60 s/30 s) | Aberto até a 6.1/E1 |
| R-NOVO-13 | Sem API de estrada: comboio fora da estrada | Média / baixo | Plano B por waypoint (a IA vanilla prefere estrada) | Aberto até a E0 |
| R-NOVO-14 | Jogador passageiro com piloto `AER` confunde a máquina de estados do `AER` (vira "piloto automático do jogador") | Média / alto | Estado `DETACHED` explícito; dono da aeronave; `pilot_taken` | Aberto até a 6.2/E1 |
| R-NOVO-15 | A extração do `ARC_SupportHeli` quebra o helicóptero de apoio da 4.1 | Média / médio | Quadro da `fase-4-1/E5` refeito na 6.2/E1 | Aberto até a 6.2/E1 |
| R-NOVO-16 | Variante de kit vira vantagem decisiva | Baixa / médio | Mesma função e facção; lista ao usuário (`QT`) | Aberto até a E3 |
| R-NOVO-17 | A Fase 6 fica parada esperando as Fases 3, 4 e 4.1 no código | Média / baixo | Essas etapas não dependem do voo e já estão antes na fila | Aberto até a E1 |

> Nota sobre `R-NOVO-9`: o descarte por idade vale para a **voz**; o **texto** de um aviso sem voz nunca é descartado (vai ao `Notify` na hora em que a fila o tiraria). Assim a fila nunca apaga informação de jogo (pilar 4). Esta frase entra na `D-NOVA-13`.

### Questões para o usuário (com padrão e chave)

| ID | Questão (linguagem de jogador) | Padrão em uso | Chave |
|---|---|---|---|
| QT-NOVA-1 | **Dificuldade "Normal": como você joga hoje, ou a tabela da especificação (IA a 80%, dano 80%, mais fácil que hoje)?** | Como hoje (tudo 1,0, IA do jogo); Fácil e Difícil em volta (tabela da G5) | `difficulty.normal.*`, `difficulty.easy.*`, `difficulty.hard.*` |
| QT-NOVA-2 | Música: do próprio jogo, arquivos seus ou nenhuma? | Do próprio jogo (faixas da S25) | `atm.music.source = "VANILLA"` (`"USER"`, `"NONE"`) |
| QT-NOVA-3 | Música nas telas | "Exploração" com painel aberto; silêncio na tela de troca | `atm.music.inPanels = "EXPLORE"`, `atm.music.onSwapScreen = "SILENT"` |
| QT-NOVA-4 | Volume da música | 60%, no F11 | `settings.audio.musicVolume = 0.6` |
| QT-NOVA-5 | Voz do rádio | Falas do jogo onde houver; texto com bipe no resto; nenhuma voz gerada | `atm.radio.voice = "VANILLA"` (`"BEEP"`, `"NONE"`) |
| QT-NOVA-6 | Quanto o rádio fala | Tudo; "aliado caído" só do seu esquadrão a até 300 m | `atm.radio.classes = "THREAT,COMMAND,SECTOR,AMBIENT"`, `atm.radio.downedRangeM = 300` |
| QT-NOVA-7 | Quem fala | Soldado do seu esquadrão (contato, comando); "QG" (setor, eventos) | `atm.radio.squadSpeaker = true` |
| QT-NOVA-8 | Legendas desligadas | Escondem só o texto das falas com voz | `assists.radioSubtitles` (F11) |
| QT-NOVA-9 | Curva de níveis | 30 níveis; nível n pede 1.000 × n XP | `profile.maxLevel = 30`, `profile.xpPerLevel = 1000` |
| QT-NOVA-10 | De onde vem o XP | Tabela própria (abates, setor, resgate, missão, vitória), mostrada só no fim | `profile.xp.*` |
| QT-NOVA-11 | Desbloqueios | Outra arma da mesma função nos kits; título e cor das telas; uniforme se a prova deixar | `profile.unlocks` (tabela) |
| QT-NOVA-12 | Medalhas | 8 (as 4 da especificação + "Primeira vitória", "Resgatar 10 aliados", "1 hora de voo", "Vencer no Difícil"), só no fim | `profile.medals` (tabela) |
| QT-NOVA-13 | Estatísticas de abate na página de perfil | Sim, só com partidas encerradas | `profile.showKillStats = true` |
| QT-NOVA-14 | Zerar o perfil | Botão na página de perfil, duas confirmações | — |
| QT-NOVA-15 | Conquista: quanto as ondas aceleram | Até 2× no fim | `modes.conquest.waveSpeedupMax = 2.0` |
| QT-NOVA-16 | Botão "Aleatório" | Não muda modo nem dificuldade | `ui.randomizeModeAndDifficulty = false` |
| QT-NOVA-17 | Dificuldade personalizada | Valores no `config.json`, linha "Personalizado" na F10 | `difficulty.custom.*` |
| QT-NOVA-18 | IA aliada e dificuldade | Aliados sempre com a habilidade do jogo | `difficulty.applyToAllies = false` |
| QT-NOVA-19 | Eventos ligados (6.1) | Os cinco | `events.convoy/bombardment/heliDown/sniper/counterattack = true` |
| QT-NOVA-20 | Frequência dos eventos (6.1) | Um a cada 4 min, o primeiro aos 5 min | `events.intervalSec = 240`, `events.firstSec = 300` |
| QT-NOVA-21 | Recompensa dos eventos (6.1) | 1.500, 2.000, 750, 1.000 PR | `req.eventConvoy`, `eventHeliDown`, `eventSniper`, `eventCounterattack` |
| QT-NOVA-22 | Sobrevivência (6.1) | Ondas crescem até o teto, depois aceleram; perde se o setor cair | `modes.survival.*` |
| QT-NOVA-23 | Caça ao oficial (6.1) | Área encolhe com o tempo e com documentos; vitória por eliminação, confirmada pela inteligência depois de 45 s | `modes.officer.*` |
| QT-NOVA-24 | Pedido da inserção (6.2) | F6, grátis, recarga de 180 s, um por vez | `insertion.cost = 0`, `insertion.cooldownSec = 180` |
| QT-NOVA-25 | Destino da inserção (6.2) | Clique no mapa (com a S6); senão o seu marcador | `insertion.destination = "AUTO"` |
| QT-NOVA-26 | Desembarque (6.2) | Pouso rápido; o helicóptero espera você sair até 30 s | `insertion.groundMaxSec = 5`, `insertion.waitPlayerMaxSec = 30` |
| QT-NOVA-27 | Controle (gamepad) | Fora; reabre se você passar a usar controle | — (resposta "sim" = pedido novo) |

Não vão ao usuário: B2 (faixa por nível), B4 (entradas da nota), C3 (fila), C5 (canal), D3 (teto), E1/E2 (arquivo), F2 (regras), G1 (mapeamento), G4 (multiplicar), H1 (piloto), H10 (reuso).

### Chaves novas (padrões)

```
modules:   atm=true, evt=true (6.1), ins=true (6.2)          // prg ja existe
logging:   atm="", prg="", evt="", ins=""
settings.json (ARC_Settings): audio { musicVolume=0.6 }    // escolha do jogador; fora do profile.json
atm.music:  source="VANILLA", windowSec=20, tensionAt=25, combatAt=60, minSwitchSec=15, downHoldSec=20,
            fadeSec=4, fxRangeM=150, inPanels="EXPLORE", onSwapScreen="SILENT", tracks="" (S25 preenche)
atm.radio:  voice="VANILLA", classes="THREAT,COMMAND,SECTOR,AMBIENT", maxQueue=6, dropLowSec=5,
            dropCommandSec=8, dropThreatSec=10, dedupSec=6, contactRangeM=100, contactRepeatSec=60,
            downedRangeM=300, squadSpeaker=true, summarySec=60
profile:    file="profile.json", autosaveSec=300, maxLevel=30, xpPerLevel=1000, showKillStats=true,
            xp { infantry=10, light=25, armor=75, air=100, sector=50, squadSector=25, revive=15,
                 airMission=75, victory=200, played10min=50 }, summarySec=60
difficulty: easy   { aiAccuracy=0.6, aiReactionAdd=0.5, aiSkillStepUp=0, playerDamage=0.6, downed=1.33, points=1.5, xp=0.8 },
            normal { aiAccuracy=1.0, aiReactionAdd=0.0, aiSkillStepUp=0, playerDamage=1.0, downed=1.0,  points=1.0, xp=1.0 },
            hard   { aiAccuracy=1.0, aiReactionAdd=0.0, aiSkillStepUp=1, playerDamage=1.25, downed=0.67, points=0.8, xp=1.3 },
            custom { = normal }, applyToAllies=false
modes:      conquest { initialSectors=1, waveSpeedupMax=2.0 },
            survival { ... } (6.1), officer { clueShrink=0.25, timeShrinkPerMin=0.05, confirmDelaySec=45 } (6.1)
ui:         randomizeModeAndDifficulty=false
events (6.1): intervalSec=240, firstSec=300, weights="1,1,1,1,1", convoy/bombardment/heliDown/sniper/counterattack=true,
            convoyDoneQuietSec=30, sniperMarkerSec=120, counterHoldSec=180, markerSnapM=50, summarySec=60
req (6.1):  eventConvoy=1500, eventHeliDown=2000, eventSniper=750, eventCounterattack=1000
insertion (6.2): pilot="AUTO", cost=0, cooldownSec=180, enemyBlockM=200, boardMaxSec=45, groundMaxSec=5,
            waitPlayerMaxSec=30, lzHotM=150, destination="AUTO", summarySec=60
debugging:  metaProbe=""   // "" | "s25..s32" | "p17"
```

---

## 5. O que muda em `01-arquitetura.md` e `03-roteiro-de-fases.md`, e o que fica fora do mod

### 5.1 `01-arquitetura.md`

1. **§1 e diagrama:** módulos `..., MSN, ATM, EVT, INS`; serviços `ARC_MatchRules` (core), `ARC_Radio` e `ARC_ProfileStore` (runtime).
2. **§3 (pastas):** `Atmosphere/` (`ARC_AtmosphereModule`, `ARC_RadioQueue`, `ARC_MusicDirector`, `ARC_CombatIntensity`); `Progress/` (`ARC_ProgressModule` no lugar de `Assists/ARC_AssistsModule.c`, `ARC_Profile`, `ARC_ProfileStore`, `ARC_SessionStats`, `ARC_MedalBook`, `ARC_Unlocks`, `ARC_MetaProbe`); `Core/ARC_MatchRules.c`, `Core/ARC_Radio.c`; `UI/ARC_ProfilePage.c`, `ARC_EventMap.c` (6.1), `ARC_InsertionMap.c` (6.2); `Events/ARC_RandomEventModule.c` (6.1); `Insertion/ARC_InsertionModule.c` e `Support/ARC_SupportHeli.c` (6.2).
3. **§4.1:** "Fases 6, 6.1 e 6.2 conferidas: nenhum `modded` novo (`D-NOVA-4`)".
4. **§4.3:** linhas `ATM` (0,1 s, saída cedo; nota a 1 Hz), `PRG` (2 s: buffer, gravação periódica), `EVT` (1 s), `INS` (0,5 s), UI `ARC_EventMap`/`ARC_InsertionMap` (por quadro, só com o mapa aberto).
5. **§5.2:** ordem com `ATM`, `EVT`, `INS`; dependências duras `EVT → ESC`, `INS → ESC`; tabela RNF-05 da A10.
6. **§5.4:** sessão destacada com passageiro em aeronave de apoio (`D-NOVA-16`); o registro da Fase 5 ignora aeronave de apoio.
7. **§6 (serviços):** `ARC_MatchRules`, `ARC_Radio`, `ARC_ProfileStore`; `ARC_SquadFactory` chama `ApplyToSpawnedAI` (escritor único da habilidade); `ARC_ContentCatalog` com `SHARPSHOOTER` e `OFFICER` fora da linha (6.1); `ARC_SupportHeli` (6.2).
8. **§7 (eventos):** `m_OnRandomEventChanged` (6.1, escritor `EVT`); `ARC_EPointsReason.EVENT` no fim; nota "as falas usam o serviço `ARC_Radio`, não eventos".
9. **§8.1:** camadas 9420 e 9430; regra §1.4 da Fase 6 (`D-NOVA-6`); legendas = linhas do `Notify` com quem fala; §8.3: o `ARC_Radio` fica antes do `Notify`.
10. **§9.1:** `profile.json` descrito (versão, `.bak`, `.corrupt`, `pending`, `profile.file`); `settings.json` ganha `audio`; leitura da PRG-04 (`D-NOVA-21`).
11. **§10:** "Fases 6, 6.1 e 6.2: nenhuma tecla nova"; a linha "Controle (gamepad): só na Fase 6" vira "fora do mod até pedido do usuário (`D-NOVA-20`)".
12. **§13:** custo do `ATM`, `PRG` (gravação fora do tick), `EVT` (traçados do atirador no orçamento do diretor), `INS`.

### 5.2 `03-roteiro-de-fases.md`

1. **Tabela:** linha 6 → "Sabatina 9 feita; detalhada em `fase-6/`, quinta exceção (`D-NOVA-1`)"; linhas novas **6.1** (ATM-03, sobrevivência, caça; `fase-6-1/`) e **6.2** (AER-11; `fase-6-2/`).
2. **Texto de abertura:** "Estão detalhadas todas as fases" (corrige também "A Fase 6 têm").
3. **Regra do portão:** exceção (5) com os portões da A2.
4. **Seção "Fase 6", reescrita:** "camadas" → "níveis"; dificuldade por `ARC_MatchRules`, não "configurações de grupo"; rádio por `ARC_Radio`; perfil com buffer; controle fora. Seções novas "Fase 6.1" e "Fase 6.2".
5. **Seção nova "Depois da Fase 6"** com a lista da §5.3.

### 5.3 O que fica fora do mod depois da Fase 6 (`D-NOVA-22`)

| Item | Origem | Por quê | Reabre como |
|---|---|---|---|
| Controle (gamepad) em rodas, menus, páginas e voo | §5 da especificação; `D-14` | O usuário não usa controle (`QT-NOVA-27`) | Pedido do usuário → refinação nova |
| Volume da música "no menu de áudio" vanilla | ATM-01 | Exigiria `modded` do menu de opções; substituído pela linha do F11 | — |
| Falas novas gravadas ou sintetizadas | ATM-02 (P2) | Direitos; o agente não gera voz | Arquivos fornecidos pelo usuário |
| "Capturar" e "interrogar" na caça ao oficial | PRG-02 | Sem mecânica vanilla; §1.4 no inimigo caído | — |
| Descida por corda | AER-11 | Só se a S30 achar animação; senão pouso rápido | — |
| Camuflagem como desbloqueio | PRG-01 | Só se a S32 aprovar | — |
| Fade de música ≥ 4 s, música, voz vanilla | ATM-01/02 | Só onde a S25/S26 permitirem; senão desvio | — |
| Inserção com piloto de IA | AER-11 | Depende da S18/S31 e do portão do `PHYSICS`; sem eles, indisponível | — |
| "Aleatório" sorteando modo e dificuldade | ESC-01 | Padrão do usuário (`QT-NOVA-16`) | Resposta "sim" |
| Salvamento no meio da escaramuça | Q5 | Fora desta versão | Pedido do usuário |
| Simulação simplificada a mais de 1,5 km | RNF-02 ("podem") | Nunca foi necessária; o teto cobre a RNF-01 | Medida de desempenho que a peça |
| Voo assistido para a IA aliada | Q1 (`D-16`) | Decidido "não" | — |
| Multiplayer, marcador de acerto, confirmação de abate, assistência de mira fora das exceções, mudanças em veículos terrestres | §1.4 | Fora por decisão da direção criativa | — |

### 5.4 Fora de `01` e `03`

- `GUIA-IMPLEMENTADOR.md`: §2 (cadeia `... ← fase-5-1 ← fase-6 ← fase-6-1 ← fase-6-2` e regra 1 com os merges novos), §4 (item 18 vira: `fase-6/E0` a qualquer momento; `fase-6/E1–E6` depois de `fase-3/E6`, `fase-4/E6`, `fase-4-1/E4`; `fase-6/E7` depois de `fase-5/E1` e `fase-5-1/E1`; 6.1 e 6.2 com os portões da A2; testes integrados no fim), §6.3 (presets `F6-*`, `F61-*`, `F62-*`, `RNF05-sem-atm/prg/evt/ins`, e "todo preset usa perfil de teste").
- `fase-4/E2b`, `fase-4-1/E5`, `fase-5/*`, `fase-5-1/*`: nota de rádio da A3.
- `fase-4/E6` (catálogo): gancho para variantes de kit (só leitura do `ARC_ProfileStore`). `fase-4-1/E5`: nota de que a 6.2 extrai `ARC_SupportHeli`.
- `fase-5/E1` (registro): "aeronave marcada como de apoio não é registrada".
- `fase-3/E4` e `E5`: os dois ganchos passam a multiplicar pelo fator de `ARC_MatchRules` (1,0 até a `fase-6/E2`).
- `00` §10: Fase 6.1 e 6.2 são futuras para quem trabalha na 6; nenhuma tecla nova.
- `CLAUDE.md`: Fases 6, 6.1 e 6.2, módulos `ATM`, `EVT`, `INS`, serviços novos, "nenhum `modded` novo", controle fora.
- `README.md`: mapa dos documentos com `fase-6*/` e os anexos da sabatina 9.
- `02`: decisões, riscos e questões acima; Q5 continua; nota em `D-14` ("fora, `D-NOVA-20`"); `D-114` com a extensão da `D-NOVA-16`.
