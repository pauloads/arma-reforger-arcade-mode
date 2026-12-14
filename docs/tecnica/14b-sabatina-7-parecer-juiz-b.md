> **Anexo da sabatina 7** ([`14-sabatina-7-2026-12-14.md`](14-sabatina-7-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

> **Parecer para a sabatina 7** (pauta [`13-pauta-sabatina-7-fase-4.md`](13-pauta-sabatina-7-fase-4.md)). Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` são provisórios: o relatório renumera a partir de `D-102`, `R-65` e `QT-41`. **Onde este parecer e o relatório divergirem, vale o relatório.**

# Sabatina 7 — Parecer do Juiz B (arquitetura, regras e escopo)

> Pauta: `docs/tecnica/13-pauta-sabatina-7-fase-4.md`, todos os itens. Ângulo deste juiz: coerência com a arquitetura (duas camadas, lista fechada de pontos de entrada, módulos desligáveis, teto de IA sem exceção, `ARC_Notify`/`ARC_Loc`/`ARC_Log`, teclas reservadas, carteira da `D-41`/`D-44`, nada de fase futura), com as decisões e com a especificação; controle de escopo; aceite pelo log.
> Base lida: ramo `fase-4` (igual ao `fase-3` em código), `CLAUDE.md`, `00`–`03`, `GUIA-IMPLEMENTADOR.md`, especificação (§1.2, §1.4, §4.2–4.5, §4.10, §5, §6, §7), `12-sabatina-6`, `12b` (formato), `fase-3/00-visao-geral.md`, `fase-3/E1-base.md` (crédito), `fase-3/E3` (API `Mark`), `fase-2/E0` e `E5` (regra do piloto de IA), `fase-1/EM` (recompensas e testes de ouro) e o código citado abaixo (caminhos relativos a `ArcadeSkirmish/scripts/Game/ARC/`).
> Legenda: ✅ como proposto; 🔧 com ajuste; ❓ depende de prova; ❌ contra.

---

## 0. Fatos novos que mudam a pauta (com arquivo e linha)

| # | Fato | Onde | Consequência |
|---|---|---|---|
| F1 | **A `D-41` e o `03` não se contradizem.** A `D-41` fixa os abates na escala do `CLD_RIS` (100/400/800/1.000) e manda multiplicar por 10 "os ganhos da REQ-01"; o `03` restringe: "ganhos **de setor e de missão** × 10". Lidos juntos, dizem a opção (a) da E1. O conflito é só com a leitura "REQ-01 × 10 em tudo" | `02:49` (`D-41`); `03`, seção Fase 4; `fase-1/EM:146-153` (`ARC_CfgRewards`) | O padrão proposto pela pauta (b) **muda uma decisão vigente escolhida pelo usuário**. O padrão tem de ser (a); (b) vai ao usuário como alternativa (E1) |
| F2 | **A reserva externa do diretor tem um dono só.** `SetExternalReserve(int n)` sobrescreve o valor; o ART a usa para a guarnição | `Director/ARC_DirectorModule.c:151-156`, `:148` | Se o helicóptero de IA (SEQ) ou outro módulo reservar vagas, apaga a reserva do ART. Precisa virar reserva por dono antes de qualquer IA nova da Fase 4 |
| F3 | **O caminho `forPlayerSquad` de `AllowedSquadSize` consome a reserva do TRC-05 e ignora o equilíbrio** | `Director/ARC_DirectorModule.c:166-191` | O esquadrão comprado não pode usar esse caminho (tiraria a vaga que a `D-34` guarda só para o reforço do jogador). Precisa de um modo próprio na **mesma** porta de entrada |
| F4 | **A mira da roda é calculada quando o T abre a roda**, não depois da escolha | `Input/ARC_Input.c:129-131`, `:136` | A SEQ-03 "olhando para o ponto" cabe no molde do ART, sem modo de mira novo, sem tecla nova e sem Backspace (I5) |
| F5 | **O `AER` já tem um estado `AUTOPILOT`** (jogador a bordo, assento do piloto vazio, voo pela física); a sessão solta ao trocar de corpo e ao sair; solta no ar = pairar automático vanilla | `Flight/ARC_FlightModule.c:5-14`, `:86-90`, `:186-192`, `:241`; `Flight/ARC_HeliSession.c:224-232` | A "passagem para um piloto de IA" da TRC-02 pode ser o **mesmo** piloto automático continuando sem o jogador a bordo, sem soldado novo (J7, H9) |
| F6 | **"Piloto de IA: proibido" não tem `D-xx`.** Está só nos planos C da Fase 2 (`fase-2/E0:89`, `fase-2/E5:63`). A `D-16` só responde à Q1 (voo assistido não vale para a IA) | `02:24`, `02:186`; `fase-2/E0-prova-tecnica-de-voo.md:89`; `fase-2/E5-orbita-e-troca-de-assento.md:63` | A regra precisa ser registrada **com o alcance certo** antes de a Fase 4 a invocar (`D-NOVA-12`) |
| F7 | **O crédito `DIRECT` da Fase 3 vale para personagem e veículo e não filtra facção** | `fase-3/E1-base.md:170-174` | Quem paga (REQ) filtra: só vítima hostil, nunca veículo comprado (teste de ouro 4 da EM, `fase-1/EM:304`) |
| F8 | **A loja é um módulo global por quadro dono do fluxo de compra** (`BuySelected` → `Buy` → `BuyVehicle`, veículo a 9–18 m) | `Legacy/ARC_ShopModule.c:9-16`, `:194-271` | A REQ (core) precisa de uma costura que o `SHP` consulte; a REQ não pode duplicar a loja (`D-41`) |
| F9 | **A carteira existe como classe vazia com membro e getter no runtime** | `Core/ARC_Wallet.c:6-8`; `Core/ARC_Runtime.c:15`, `:176` | A `D-44` tirou os pontos de fora da escaramuça: o motivo de a carteira morar no runtime acabou (E2) |
| F10 | **A §5 permite o indicador de PR "apenas no menu tático ou em notificação ao mudar"; a §1.4 proíbe confirmação de abate** | especificação §5 (l. 676) e §1.4 (l. 48) | A regra mais restrita vence: nenhum aviso pode ser disparado por abate, nem agrupado de forma que um abate isolado gere um aviso (E9) |
| F11 | **Pela `D-87`, a resposta do usuário só troca valor ou tecla, sem mudar a arquitetura** | `02:95`; `GUIA-IMPLEMENTADOR.md` §1 | Três [U] da pauta não cabem nisso como estão escritas: F1 (b) "página nova com mouse", H9 "helicóptero abstrato" e E10 (c) "página nova". Viram [J] ou ganham opções que são só valores |
| F12 | **As marcas da Fase 3 duram um tempo fixo e não reagem a morte** (`D-95`), com no máximo 3 | `02:103`; `fase-3/E3` §INF-04-T6 | Um drone que "renova" marcas a cada varredura faria a marca de um inimigo morto sumir sozinha (vazamento da §1.4). A marca do drone precisa durar do primeiro avistamento até o fim do drone (H2) |
| F13 | **O `CLAUDE.md` diz que os 42 veículos fixos ficam "até a Fase 4"** | `CLAUDE.md:122` | Com o padrão da F4 (lista só fora da escaramuça), a exceção continua para a loja global; o texto precisa mudar |
| F14 | **A `01` já prevê `FRT`, `REQ`, `SEQ` depois do `BHV` e a REQ na F6** | `01:278`, `01:307`, `01:456` | A5 e a tecla da loja não pedem decisão nova, só confirmação |

---

## 1. Itens

### A. Escopo e processo

#### A1 — Fase grande demais? — 🔧 dividir em **Fase 4** e **Fase 4.1**, com o helicóptero de IA preso a portões próprios

**Veredito.** Uma fase só junta três coisas de natureza diferente: a frente (lógica de grade, sem API nova arriscada), a economia e a troca (costuras com o código herdado e com a Fase 3) e os apoios (duas provas de risco alto, uma delas dependente do voo da Fase 2, que não está aprovado). Com o implementador assíncrono, uma fase com 13 requisitos e três portões externos (Fase 2, Fase 3, S6) ficaria meses "quase pronta", e o usuário não teria um marco jogável fechado. O precedente existe (1.1, 1.2, 2.1).

**Proposta (`D-NOVA-1`, parte de escopo):**
- **Fase 4 — Frente e economia:** FRT-01 a FRT-05, TRC-02, TRC-06, REQ-01, REQ-02 **sem a categoria "Apoios"**. Resultado jogável: frente que anda, vitória, pontos, loja com kits, veículos e esquadrão, troca voluntária.
- **Fase 4.1 — Sequências e apoios:** SEQ-01 a SEQ-03 e a categoria "Apoios" da REQ-02. O helicóptero armado de IA é a **última etapa** da 4.1 e só começa com a Fase 2 aprovada e a prova S18 feita (H9).
- Uma sabatina só (esta), duas pastas: `fase-4/` e `fase-4-1/`, ramos `fase-4` e `fase-4-1` (este criado do `fase-4`), como a Fase 2.1. A E0 da Fase 4 já roda as provas da 4.1 (uma passada só de sonda).
- A divisão em três (c) não traz ganho: frente e economia se testam juntas (o ganho por setor é da REQ-01) e a troca voluntária é pequena.

#### A2 — Terceira exceção ao portão — 🔧 registrar no molde da `D-86`, com um portão a mais

**Proposta (`D-NOVA-1`, parte de portão):**
1. Fase 4 e 4.1 detalhadas agora, a pedido do usuário (13 e 14/12/2026); terceira exceção registrada ao portão do `03`.
2. Ramo `fase-4` criado do `fase-3`; `fase-4-1` criado do `fase-4`. Merge só nesse sentido (`GUIA` §2).
3. **A E0 roda antes de qualquer código de funcionalidade**, e as linhas "decidir na E0" são reescritas com o resultado.
4. **Portão de início (novo, por causa da A3):** a E1 em diante só começa com a `fase-3/E1` (base: `ARC_KillCredit`, eventos, `ARC_Util.IsActive`) **no código e compilando**. A E0 não depende dela.
5. **Teste integrado e merge no `master` só depois das Fases 2 e 3 aprovadas** (a 3 já exige a 2). A medida de custo da Fase 4 não pode se misturar com as dos módulos ainda em teste.
6. **Portões por funcionalidade que dependem do voo:** a passagem do helicóptero na troca voluntária (J7) e o helicóptero de IA (H9) só depois da Fase 2 aprovada; antes, valem os planos escritos (recusa da troca com o jogador pilotando no ar; apoio ausente).
7. Cada módulo novo desligável por `modules.*` (RNF-05), para o implementador desligar o que atrapalhar o teste das Fases 2 e 3.

#### A3 — Dependência de código da Fase 3 — 🔧 (a) como portão de início + (c) por etapa; ❌ para (b)

**Veredito.** A (b) (cópia mínima dos eventos na Fase 4) cria duas fontes de verdade para o crédito, que é exatamente o defeito que a `D-89` consertou ("a Fase 4 deve escutar um evento só"). Proibida.

**Proposta (`D-NOVA-2`):**
- **Dependência dura de toda a Fase 4 a partir da E1:** `fase-3/E1` no código (`m_OnKillCredited`, `m_OnCharacterRevived`, `m_OnTargetMarked`, `ARC_KillCredit`, `ARC_Util.IsActive`, `ARC_EMarkSource`, `ARC_ModuleStats`). Os arquivos compartilhados (`ARC_Events.c`, `ARC_Config.c`, `ARC_Module.c`, `tools/log.sh`) também ficam sem conflito de merge.
- **Dependências moles, declaradas no cabeçalho de cada etapa, com o comportamento sem elas** (RNF-05):

| Gancho da Fase 3 | Quem usa | Sem ele (etapa da Fase 3 não feita ou módulo desligado) |
|---|---|---|
| `DOWNED_LATER` (`fase-3/E5`) | REQ-01, SEQ-01 | Só `DIRECT` paga e conta; nenhuma linha de erro |
| `m_OnCharacterRevived` disparado (`fase-3/E5`) | REQ-01 "resgatar" | A linha de ganho some; log `[ARC][REQ] Revive pay off: WND absent` uma vez |
| `MRK.Mark(..., SUPPORT)` (`fase-3/E3`) | drone (4.1) | Drone fora da roda e da loja |
| `WND.RefillKit` (`fase-3/E4`) | caixa de suprimentos (4.1) | Caixa só com munição (a caixa de arsenal vanilla continua utilizável à mão) |
| `AMO` (`fase-3/E2`) | caixa de suprimentos (4.1) | Recolha manual pelo arsenal vanilla |
| `ARC_Util.IsActive` (`fase-3/E1`) | presença na captura, restrições da loja, bloqueio da troca | — (dependência dura, já coberta pelo portão) |

- **Ordem na fila do implementador:** Fase 4 depois da `fase-3/E6`. Exceção: a etapa da troca voluntária pode ser puxada logo depois da `fase-3/E1` se o usuário a pedir (`GUIA` §3: o pedido do usuário vem antes da fila; ele já a esperava no teste da Fase 1, `fase-1/E9-teste-integrado.md:165`).

#### A4 — Ordem das etapas — 🔧 troca voluntária primeiro; frente antes da economia; apoios na 4.1

Ver §3. Mudanças sobre a sugestão da pauta: a TRC-02 vem logo depois da base (pedido antigo do usuário, independente da frente); a passagem do helicóptero fica numa sub-etapa com portão próprio; o desenho do mapa e a vitória ficam juntos (a vitória precisa da leitura da grade); os apoios vão para a 4.1.

#### A5 — Módulos novos — ✅ `FRT`, `REQ`, `SEQ` depois do `BHV`; 🔧 carteira no `REQ`

**Proposta (`D-NOVA-3`):**

| ID | Classe | Pasta | Tick | Dependência dura | Dependências moles (getter que pode ser `null`) |
|---|---|---|---|---|---|
| `FRT` | `ARC_FrontModule` (+ `ARC_SectorPresence`, `ARC_FrontMap`) | `Front/` | 1,0 s | `ESC` (a especificação diz "Depende de: ESC") | `INF` (esquadrão liderado), `ART` (realocação) |
| `REQ` | `ARC_RequisitionModule` (+ `ARC_Wallet`, `ARC_ArsenalKits`) | `Economy/` | 0,5 s | nenhuma | `ESC` (esquadrão comprado, inimigo a 100 m), `FRT` (setor aliado), `SEQ` (apoios) |
| `SEQ` (Fase 4.1) | `ARC_StreakModule` (+ `ARC_SupportDrone`, `ARC_SupportBarrage`, `ARC_SupportSupply`, `ARC_SupportGunship`) | `Streak/` | 0,25 s com apoio ativo; senão retorna cedo | nenhuma | `REQ` (compra), `MRK` (drone), `ESC` (varredura do drone), `AMO`/`WND` (caixa), `AER` (helicóptero) |

- Ordem no registro: `ESC, TRC, INF, PRG, ART, WND, AMO, MRK, BHV, FRT, REQ, SEQ` (`01:278`). Getters `GetFront()`, `GetRequisition()`, `GetStreak()` no molde de `GetFireSupport()`.
- **`SEQ` sem `REQ`:** a sequência libera e guarda; não há compra. **`REQ` sem `ESC`:** a loja funciona sem o esquadrão de reforço e sem a regra dos 100 m (não há inimigos do diretor). **`FRT` sem `ESC`:** módulo descartado com a mensagem da `01` §5.2.
- Chaves `modules.frt`, `modules.req`, `modules.seq` (padrão `true`), `logging.frt`, `logging.req`, `logging.seq`; linhas `[ARC][FRT]`, `[ARC][REQ]`, `[ARC][SEQ]`.
- **Carteira:** ver E2.

#### A6 — Onde ficam a TRC-02 e a TRC-06 — ✅ TRC-02 no `TRC`; 🔧 TRC-06 no `REQ` com um ajudante sem estado

- TRC-02: estado novo do `ARC_BodySwapModule` para a troca com o jogador vivo (`VOLUNTARY_CHOOSING`), que reusa `CHOOSING` e `POSSESSING` (`Player/ARC_BodySwapModule.c:7-14`).
- TRC-06, primeira metade: já vale (a posse mantém o inventário). Segunda metade: `ARC_ArsenalKits` (`Content/`, classe estática sem estado) monta a lista de itens por função a partir do arsenal da facção (F6) e aplica ao corpo atual; quem chama é o `REQ` na compra. Não é serviço do core (não guarda nada).

#### A7 — Pontos de entrada — ✅ nenhum `modded` novo

Conferido contra a `01` §4.1: desenho e clique no mapa seguem o leitor do ART (sem `modded`); a destruição vem do item 1 (`D-89`); a vitória é uma página do `ARC_PanelMenu` (item 5 já existente); a loja continua no `SHP`; a passagem do helicóptero usa o `AER` e os ganchos da Fase 2 (item 6). **Registrar (`D-NOVA-4`)**: "a Fase 4 e a 4.1 não acrescentam `modded`; se uma prova da E0 pedir um, a etapa para e volta ao refinamento" (molde da `D-77`). O implementador não acrescenta `modded` por conta própria.

#### A8 — Eventos novos — 🔧 cinco eventos, um escritor por evento

**Proposta (`D-NOVA-8`):**

```c
// Fase 4 (D-NOVA-8). Disparados depois de o estado interno estar consistente (01 §7).
void ARC_SectorChangeFn(int index, string oldOwner, string newOwner, int flags);   // flags: ARC_ESectorFlag
void ARC_DecidedFn(string winnerFactionKey);
void ARC_PointsFn(int delta, int reason, int total);                               // reason: ARC_EPointsReason
void ARC_StreakFn(int count, int best);                                            // Fase 4.1
void ARC_SupportFn(int type, vector pos);                                          // Fase 4.1; type: ARC_ESupport

enum ARC_ESectorFlag  { PLAYER_PRESENT = 1, LED_SQUAD_PRESENT = 2, COUNTER_OFFENSIVE = 4 }
enum ARC_EPointsReason { KILL, SECTOR, SQUAD_SECTOR, REVIVE, MISSION, PURCHASE, REFUND, RESET }   // MISSION: gancho da AER-09 (Fase 5)
enum ARC_ESupport     { DRONE, BARRAGE, SUPPLY, GUNSHIP }
```

| Evento | Único escritor | Quem assina agora | Gancho para |
|---|---|---|---|
| `m_OnSectorOwnerChanged` | `FRT` (só ele chama `ARC_SectorGrid.SetOwner`, `World/ARC_SectorGrid.c:455-462`) | `REQ` (paga pelos `flags`), `FRT` (aviso), `ART` (realocação) | ATM-02 (frase no rádio), PRG-01 |
| `m_OnSkirmishDecided` | `FRT` | `FRT` (página), `TRC` (adia a troca por morte) | PRG-01 |
| `m_OnPointsChanged` | `ARC_Wallet` (dentro do `REQ`) | `SHP` (redesenha o cabeçalho) | PRG-01 |
| `m_OnStreakChanged` (4.1) | `SEQ` | `SHP` (cabeçalho) | PRG-01 (maior sequência) |
| `m_OnSupportUnlocked` e `m_OnSupportCalled` (4.1) | `SEQ` | `SEQ` (aviso) | ATM-02 ("barragem a caminho") |

- O `FRT` calcula a participação (`flags`) e **não sabe de pontos**; o `REQ` paga a partir dos `flags`. Assim o `FRT` desligado não deixa o `REQ` com erro, e o `REQ` desligado não muda a frente.
- Nada de evento "troca voluntária": o `m_OnPlayerBodyChanged` já existe e o `m_OnPlayerKilled` diz o que é morte.

#### A9 — Relação com a loja herdada (RNF-07) — 🔧 costura de fornecedor; o `SHP` continua a única loja

**Proposta (`D-NOVA-7`):**
- Classe-base `ARC_ShopProvider` (`Legacy/ARC_ShopItem.c`, no mesmo arquivo do item): `GetHeader()` (texto do topo: saldo, sequência, apoios guardados), `FillItems(array<ARC_ShopItem>)`, `string TryBuy(ARC_ShopItem item)` (devolve `""` ou a chave `ARC_Loc` do motivo da recusa).
- O `SHP` (global, por quadro) pergunta a cada abertura e a cada `m_OnPointsChanged`: se `ARC_Core.Get()` não é `null`, está em `RUNNING` e `GetRequisition()` não é `null`, usa o fornecedor; senão, a lista herdada de graça. É a única consulta global → core, permitida pela `01` §5.4.
- **Quem decide preço, restrição e cobrança: o `REQ`.** Quem desenha e lê as teclas: o `SHP`, sem mudança de teclas. `BuyVehicle` ganha um parâmetro de posição (o `REQ` escolhe o ponto, F5); sem fornecedor, a posição continua a de hoje (9–18 m à frente, `Legacy/ARC_ShopModule.c:223-271`).
- **Débito depois do sucesso:** a criação falhou, nada é cobrado. Log `[ARC][REQ] Purchase ... paid=<n> total=<n>` ou `Purchase refused item=... reason=<chave>`.
- **Testes de ouro da EM** (F12): 2, 11 e 12 (`shp`), nos contextos (a) mundo do mod sem escaramuça e (b) cenário vanilla, em toda etapa que mexer no `SHP` (E1 e E6 da Fase 4; E1 da 4.1).

#### A10 — Configuração, log e evidência — ✅ com presets automáticos; ❌ tecla de depuração nova

- Blocos `front.*`, `req.*`, `seq.*` e as chaves `swap.voluntary*`, cada DTO com `Validate()`. Um invariante validado: `req.price.armedHeli >= 10 × max(req.price.kit*)` (regra da REQ-02); se violar, sobe o preço do helicóptero e escreve `Warn`.
- `Summary` por minuto com `costMs` em `FRT`, `REQ` e `SEQ`, e a seção do `tools/log.sh` (`D-87`). Linhas na §3.
- **Sem tecla de depuração nova** (o mapa por contexto está cheio). Comportamentos raros ganham **presets** e uma **sonda automática**: `debugging.frtProbe = "victory"` (só com depuração) entrega todos os setores a uma facção 30 s depois do início, para a vitória, a página e a contraofensiva rodarem sozinhas pelo `tools/fumaca.sh`.
- Presets: `F4-E0`, `F4-captura` (área 500 m, `captureTimeSec = 10`), `F4-vitoria` (área 300 m, captura 10 s, intensidade baixa), `F4-carteira` (`req.startPoints = 50000`), `F41-seq` (limiares 1/2/3/4), `RNF05-sem-frt`, `-req`, `-seq`.

#### A11 — Combinações desligadas — 🔧 tabela fechada; desligar = voltar ao comportamento anterior

| Desligado | Comportamento |
|---|---|
| `FRT` | Setores estáticos como hoje; sem captura, sem vitória, sem ganho por setor; a regra "setor aliado" da loja usa a grade estática; o `ART` não realoca |
| `REQ` | Na escaramuça, a loja volta a ser a herdada de graça (o estado de hoje); sem pontos; a sequência (4.1) ainda libera, sem compra |
| `SEQ` | Sem submenu "Apoios" e sem a categoria na loja; a roda T fica como hoje |
| `ESC` | `FRT` descartado com aviso; `REQ` sem esquadrão e sem regra dos 100 m; drone indisponível |
| `MRK` | Drone fora da roda e da loja |
| `AER` | Helicóptero de IA indisponível; a troca voluntária com o jogador pilotando no ar é recusada |
| `WND` / `AMO` | Ver A3 |

Presets `RNF05-sem-frt`, `-req`, `-seq` provam a tabela pelo log (nenhuma exceção com `ARC`).

### B. Setores e captura

#### B1 — Forma dos setores — ✅ (a) grade atual com nome de localidade; ❓ leitura dos nomes na E0

A grade é a da `D-05` e já cumpre a FRT-01 (`World/ARC_SectorGrid.c:8-19`, `:51-136`). Polígonos de Voronoi (b) refariam diretor, posição e adjacência, contra a `D-05` ("sem refazer o diretor"). Nome: a localidade nomeada mais próxima cujo ponto cai dentro da célula (S13, [API]); sem localidade, coordenada da grade ("C4"). Os nomes são só texto (aviso e mapa).

#### B2 — Tamanho — 🔧 dentro dos 150–300 m da especificação, sem teto que a viole

Um teto de setores abaixo de ~314 com raio de 3.000 m obrigaria células acima de 300 m, contra a FRT-01. Regra: `area.sectorSize` efetivo = `max(configurado, sqrt(área / front.maxSectors))`, limitado a 300 m; `front.maxSectors = 320`. O custo do desenho é medido (`drawMs` no `Summary`).

#### B3 — Linha inicial e faixa — ✅ manter a faixa de ~1 célula; vizinhança de 4 basta

Com a faixa "a até meia célula da linha" (`World/ARC_SectorGrid.c:179-224`), duas células de lados opostos que dividem uma aresta só ficam ambas fora da faixa no empate exato; não há buraco que importe com vizinhança de 4 (ver B4).

#### B4 — Adjacência — 🔧 uma definição só, a de 4, para diretor, captura e cerco

O planejador já ataca pela vizinhança de 4 (`World/ARC_SectorGrid.c:405-422`). Usar 8 só na captura faria o diretor ignorar setores capturáveis (ou atacar o que não pode capturar). Mudar o diretor para 8 mexe em código aprovado (`D-05`). Decisão: vizinhança de 4 em tudo; `front.adjacency8 = false` existe e, se ligada, vale para os três de uma vez (uma função `ARC_SectorGrid.GetNeighbors`).

#### B5 — Quem conta na presença — 🔧 regra fechada

- Conta: membros **ativos** (`ARC_Util.IsActive`, `D-92`) de qualquer `ARC_Squad` do diretor (inclui o esquadrão comprado e o reforço do TRC-05), a pé ou em veículo terrestre; a guarnição do ART (está lá de fato).
- Não conta: caídos; ocupantes de aeronave a mais de `front.airborneAglM = 5` m do chão.
- Jogador = `front.playerWeight = 3`, a pé ou em veículo terrestre; no ar, 0.
- Custo: posição → `GetSectorIndexAt` (um `map`) para ~90 soldados por tick, sem traçado.

#### B6 — Regra e tempo [J/U] — 🔧 confirmar o padrão; acrescentar uma tolerância técnica pequena

- **Padrão do [U] confirmado:** captura direta (sem passar por "disputado"), 2:1, 45 s.
- **[J] tolerância:** com tick de 1 s, um soldado que cruza a borda zera o relógio e a captura nunca fecha (soldados na borda são o caso comum). `front.captureGraceSec = 3`: perder a razão **pausa** o relógio por até 3 s; passou disso, zera. `0` dá a leitura literal da especificação. Desvio assumido registrado (especificação §8, item 6).
- Setor vazio continua com o dono.

#### B7 — Presença mínima — ✅ `front.captureMinPresence = 2`

2 contra 0 captura; 1 contra 0 não. O jogador sozinho (peso 3) captura um setor vazio: é a sensação arcade que a especificação quer.

#### B8 — Custo — ✅ como na pauta

No tick de 1 s, uma passada pelos membros dos esquadrões e uma tabela por setor. Linha `costMs` no `Summary`. Nada por quadro.

#### B9 — Setor cercado — 🔧 área principal = maior componente conexo; recalcular só na troca de dono

- Área principal: o maior componente conexo (vizinhança da B4) de setores da facção; empate: o que tem o setor mais longe da linha inicial do lado da facção. Recalculada por busca em largura só quando um dono muda.
- Cercado = setor da facção fora da área principal. Não gera reforço: `FindSquadSpawn` (`World/ARC_PositionFinder.c:49-91`) filtra pela área principal; o reforço do jogador (TRC-05) e a recriação do ART também. A loja **não** filtra (o setor continua aliado; F9).

#### B10 — Cercado recapturável — ✅ a adjacência basta

Um bolsão é adjacente a quem o cerca. Nada a acrescentar.

#### B11 — Time de morteiro — 🔧 realocar fora da vista, sem perder estoque

A ART-01 diz "fica num setor aliado, atrás da linha". (a) deixa o time em setor inimigo, contra o requisito. Regra: quando o setor do time muda de dono ou fica cercado, o `ART` (assinando `m_OnSectorOwnerChanged`) apaga a guarnição e o morteiro **fora da vista do jogador** e recria no novo fundo (`FindRearSpawn`), **com o mesmo estoque e sem os 3 min** (não é destruição, ART-03). Se estiver à vista, espera. A reserva da guarnição não muda. Log `[ARC][ART] Team relocated reason=sector_lost|encircled stock=<n>`. É uma mudança em módulo fechado (Fase 1.2): a etapa repete o quadro de critérios da E11 que tocar no time.

#### B12 — Diretor e captura — ✅ nada novo; medir

Os pesos (`D-26`) e o planejador que relê a grade (`Director/ARC_OrderPlanner.c:37-76`) já levam a frente. A Fase 4 só mede: `captures`, `lost` e `stall` (minutos sem captura) no `Summary`. Se a frente não andar em 10 min de sessão média, vira risco medido (`R-NOVO-2`) e ajuste de pesos, nunca lógica nova escondida na etapa.

#### B13 — Facção com 0 setores — ✅ 0 setores = decidido; 1–2 setores continuam nascendo

Com a B9, a área principal existe enquanto houver 1 setor. A correção de equilíbrio (`D-23`) continua valendo.

### C. Visualização e avisos

#### C1 — Desenho no mapa — ✅ (a) `CanvasWidget` próprio, no padrão do ART; ❓ custo e posição na sessão livre

- Única forma provada no mod (`Support/ARC_FireSupportMap.c:79-130`). Marcadores vanilla (b) não pintam área; o componente de módulo do mapa (c) é API não vista.
- **Camada 9390**, abaixo do ART e das marcas (9400) e dos "V" (9490): os setores são fundo.
- Polígonos em coordenadas do mundo cacheados; reprojeção só quando o mapa move ou muda o zoom; só com o mapa aberto em tela cheia. Herda o `R-34`/`R-63` (escala de DPI): mesmo conserto do ART.

#### C2 — Minimapa do A3MiniMap — 🔧 nunca por padrão, com o filtro do `ARC_EnemyIntel`

Com o mapa aberto o tempo todo em modo minimapa (`UI/ARC_EnemyIntel.c:39-66`), desenhar sempre pagaria o custo em todo quadro. `front.drawOnMinimap = false`; entra como subitem da questão de cores (C3).

#### C3 — Cores [U] — ✅ padrão confirmado, com o minimapa e o estilo como valores

Azul, vermelho, amarelo translúcidos (`front.mapAlpha = 0.25`); setor em captura piscando devagar; nome no centro; contorno da área. Alternativa só por valor: `front.mapStyle = "FILL" | "LINE"`.

#### C4 — Plano da tela de troca — ✅ (a) atualizar a cada 1 s

Só recolorir os widgets já criados (`UI/ARC_SwapPage.c:105-126`), sem recriar. O mapa real (b) depende de clicar num soldado no mapa vanilla, que nem a S6 provou. O `03` muda (§5).

#### C5 — Aviso de captura [U] — ✅ padrão confirmado

Pelo `ARC_Notify`, 4 s, a até 1.000 m ou com o jogador participando, capturas do mesmo tick agrupadas. Sem nome: "Setor C4".

#### C6 — Frase no rádio — ✅ Fase 6; desvio aceito

Só o evento agora. A parte "frase no rádio" da FRT-04 fica como desvio aceito até a ATM-02, no molde da `D-97`.

#### C7 — Barra de captura [U] — ✅ padrão "não" confirmado

Coerente com a §5 (diegético primeiro). Chave `front.hudCaptureBar = false`; ligada, uma barra fina no HUD da escaramuça (9500).

### D. Vitória e contraofensiva

#### D1 — Quando acaba — 🔧 decidido quando uma facção fica com 0 setores

Setores disputados são de ninguém. "100%" = o outro lado não tem setor nenhum. Isso faz a FRT-05 coincidir com a B13 (sem setor, a facção não nasce mais) e evita um estado em que o perdedor não nasce e a partida não acaba. Derrota do jogador: a mesma página, com "Derrota". Desvio de leitura registrado (especificação §8, item 6).

#### D2 — Tela de resultado [U/J] — ✅ conteúdo do padrão; 🔧 sem lista de abates e sem contagem de abates

Página nova `ARC_ResultPage` no `ARC_PanelMenu`. Mostra vencedor, tempo, setores capturados com o jogador presente, PR ganhos e maior sequência (só a partir da 4.1). **Não mostra número de abates** (§1.4: nada que funcione como lista de abates). Questão de gosto só para o conteúdo.

#### D3 — Recomeçar — ✅ `RequestStart` com a última configuração

Reaproveita `Core/ARC_Core.c:323-395`. "Nova configuração" é o F10 de sempre, depois de recomeçar.

#### D4 — Oferecer contraofensiva [U] — 🔧 não é questão: a especificação manda oferecer

A FRT-05 diz "opção de recomeçar ou continuar com uma contraofensiva". A chave `front.offerCounterOffensive = true` existe, mas não vira `QT`. "Continuar sem contraofensiva" não está na especificação e quebraria o pilar 1 (o perdedor não nasce).

#### D5 — Quais 30% voltam — 🔧 (b) a retaguarda original do perdedor, contígua, longe do jogador

- Ordenar os setores pela distância assinada à linha inicial do lado original do perdedor e devolver os 30% mais distantes: faixa contígua encostada na borda, com vizinho do vencedor na frente dela.
- Setores a até 300 m do jogador ficam com o vencedor (o jogador não "acorda" em setor inimigo).
- Vagas: o diretor libera esquadrões do vencedor longe e fora da vista (`FreeBudgetFor`, `D-34`), e a `D-23` acelera as ondas do perdedor. Nada de IA fora do teto.

#### D6 — Durante a tela — 🔧 sem pausa; estado `DECIDED`; só duas opções

- O mod não pausa (single player; a pausa é o Esc vanilla). Ao decidir, o `FRT` entra no subestado `DECIDED` (o core continua `RUNNING`): o `ESC` não cria esquadrão novo; a página abre 3 s depois.
- Se o corpo do jogador morrer com a página aberta, o `TRC` espera a página fechar (assina `m_OnSkirmishDecided`; `IsDecided()` no core). Sem isso, a tela de troca e a de resultado disputariam o menu.
- Opções: "Recomeçar" e "Contraofensiva". Backspace não fecha (como a tela de troca por morte, `UI/ARC_SwapPage.c:5`).

### E. Pontos e carteira

#### E1 — Escala [J/U] — 🔧 padrão (a), que é a `D-41` vigente; (b) vai ao usuário como alternativa

Ver F1. A `D-41` é decisão do usuário e está vigente; o padrão em uso não pode trocá-la. Mapeamento da REQ-01 na escala do `CLD_RIS` (`fase-1/EM:146-153`):

| REQ-01 | (a) padrão (`D-41` + `03`) | (b) alternativa (× 10 em tudo) |
|---|---|---|
| Infantaria | 100 | 100 |
| Tripulante (personagem dentro de veículo ao morrer) | 100 (personagem é infantaria no `CLD_RIS`) | 250 |
| Veículo leve | 400 | 250 |
| Blindado | 800 | 750 |
| Aeronave | 1.000 | 1.000 |
| Setor (participação) / esquadrão comandado / missão aérea / resgate | 500 / 250 / 750 / 150 | iguais |
| Inicial | 1.000 | 1.000 |

A resposta só troca os valores de `req.kill*`. Veículo destruído com tripulantes paga o veículo e cada tripulante (são vítimas diferentes no `ARC_KillCredit`).

#### E2 — Onde vive a carteira — 🔧 no `REQ`, não no runtime (ajusta o lugar da `D-41`, mantém o resto)

- A `D-41` pôs a carteira no runtime porque a loja global cobrava em todo cenário. A `D-44` tirou os pontos de fora da escaramuça e o `03` mantém a loja de fora como a herdada, de graça. Uma carteira no runtime fora da escaramuça seria estado sem dono.
- **Proposta (`D-NOVA-5`):** `ARC_Wallet` (classe pequena com `Get`, `Add(delta, reason)`, `TrySpend(n, reason)`, dispara `m_OnPointsChanged`) é criada pelo `REQ` no `OnSkirmishStart` e destruída no `OnSkirmishEnd`. O membro e o getter do runtime (`Core/ARC_Runtime.c:15`, `:176`) saem; `ARC_Core.GetWallet()` delega ao `REQ` (pode ser `null`). Continua "única" e na escala do `CLD_RIS` (`D-41`). Zera a cada `StartSkirmish` (Q4, `D-41`), incluindo o recomeço; **não** zera na contraofensiva (é a mesma partida). Não se perde na morte (REQ-01). Fora da escaramuça: sem pontos (`D-44`).
- Arquivo: `Economy/ARC_Wallet.c` (sai de `Core/`).

#### E3 — Classificar a vítima [J/API] — 🔧 por componentes e rótulos; ❓ S14

- Aeronave: tem `VehicleHelicopterSimulation` (já usado em `Flight/ARC_FlightModule.c:189`) ou outra simulação de aeronave a confirmar. Blindado: rótulo de catálogo de blindado/tanque (`EEditableEntityLabel`, valores a confirmar na S14); plano B: veículo com torre e esteira. Leve: o resto.
- Tripulante: personagem dentro de veículo no momento da morte (`CompartmentAccessComponent.GetVehicleIn`).
- **Filtro de quem paga** (F7): só vítima de facção hostil à do jogador; veículo só se tinha ocupante hostil ou pertencia a um esquadrão inimigo do diretor; **veículo comprado nunca paga** (registro de compras do `REQ`; teste de ouro 4).

#### E4 — Fatores — 🔧 `SUPPORT` como motivo novo de crédito, com fator 0,5; abate do esquadrão não paga

- `DIRECT` 1,0; `DOWNED_LATER` 1,0; `FIRE_SUPPORT` `art.rewardFactor` (0,5, `D-69`).
- **Apoios da SEQ (4.1):** valor novo `SUPPORT` no `ARC_EKillCredit` (enum da Fase 3; acrescentar valor é gancho, não mudança de regra), fator `seq.killRewardFactor = 0.5`, coerente com a "metade" do morteiro. O `ARC_KillCredit` pergunta à `SEQ` (`IsSupportInstigator(entity)`) **antes** do teste `DIRECT`, porque a granada da barragem usa o jogador como instigador (fogo amigo atribuído, H5).
- Abates do esquadrão comandado não pagam (a REQ-01 só fala do jogador).

#### E5 — Participação na captura — 🔧 contou na presença durante a captura

O `FRT` marca `PLAYER_PRESENT` se o jogador foi contado na presença (B5) em algum tick do relógio da captura que fechou. No ar não conta (peso 0).

#### E6 — Esquadrão comandado — ✅ como na pauta

`LED_SQUAD_PRESENT` se o esquadrão com `m_bPlayerLeads` tinha membro ativo contado no setor; paga só se `PLAYER_PRESENT` não estiver ligado (não paga duas vezes).

#### E7 — Resgate — ✅ como na pauta

`m_OnCharacterRevived(revived, reviver)` com `reviver` = corpo atual do jogador e `revived` aliado. Sem `WND`, a linha some (A3).

#### E8 — Missão aérea — ✅ só o valor de enum

`ARC_EPointsReason.MISSION` existe; **nenhuma chave de configuração nem chamada** até a AER-09 (Fase 5). Ganchos sim, funcionalidade não (`00` §10).

#### E9 — Aviso de ganho e §1.4 [U/J] — 🔧 o padrão da pauta vaza confirmação de abate; padrão novo: abate nunca gera aviso

- (b) "aviso agrupado a cada 10 s sem causa" ainda confirma o abate: matar um inimigo isolado e ver "+100 PR" 10 s depois é a confirmação que a §1.4 exclui (F10).
- **Padrão proposto:** (a) + (c). Ganhos por abate entram em silêncio no saldo; setor, resgate (e missão, na Fase 5) avisam com a causa e o saldo ("Setor Morton capturado · +500 PR (2.350)"). O saldo aparece sempre no cabeçalho da F6 (E10).
- Alternativa por valor: `req.notifyKills = "NEVER" | "GROUPED"` (`req.notifyGroupSec = 10`), se o usuário preferir e aceitar o risco à §1.4.

#### E10 — Menu tático [U] — 🔧 vira [J]: o painel F6 evoluído

(a) é a única opção que não pede uma tela nova e cabe na `D-87` (F11). A F6 já é da REQ (`01:456`). O cabeçalho do painel mostra saldo, sequência (4.1) e apoios guardados (4.1). A AER-11 (Fase 6) entra como categoria desse painel. Não vai ao usuário.

#### E11 — Multiplicador — ✅ `req.earnMultiplier = 1.0`

É um fator no `Add`, sem tela; gancho barato da PRG-03.

### F. Loja de requisição

#### F1 — Interface [U/J] — 🔧 vira [J]: (a) painel de texto herdado

A (b) e a (c) são outra tela, não um valor (F11). Decisão: (a), com as teclas herdadas (RNF-07) e as categorias novas. Se o usuário quiser mouse, é pedido novo (`PEDIDOS-DO-USUARIO.md`).

#### F2 — Fora da escaramuça — ✅ herdada, de graça, só veículos; com `REQ` desligado na escaramuça, também a herdada

É o estado de hoje e o que o `03` diz. No `IDLE` (corpo de preparação), também a herdada.

#### F3 — Veículos do catálogo — 🔧 `ARC_ContentCatalog` ganha classificação de veículos e aeronaves; só a facção do jogador; ❓ S14

- Classes: leve, transporte, blindado, helicóptero de transporte, helicóptero armado (armado = tem componente de arma/torre num assento, a confirmar). Item some se a facção não tem a classe (especificação: "se existir").
- O `IsTransport` atual (`Content/ARC_ContentRules.c:105-124`) não muda: o diretor continua só com transportes terrestres.

#### F4 — Lista fixa [U] — ✅ padrão (c) confirmado; alternativa por valor

Só fora da escaramuça (RNF-06, `D-40`, `03`). Alternativa: `req.legacyExtras = true` (categoria "Extras" na escaramuça com os preços da lista fixa, sujeita às mesmas restrições). Muda o `CLAUDE.md` (F13).

#### F5 — Onde o veículo nasce — ✅ terrestre a até 50 m; 🔧 aeronave no fundo aliado mais próximo do jogador

- Terrestre: ponto livre a até `req.groundSpawnMaxM = 50` (`ARC_PositionFinder.CheckPoint` com o espaço do veículo).
- Aeronave: setor da área principal a pelo menos `req.airSpawnMinFrontM = 300` da frente, local plano e aberto (`FindRearSpawn` + `OpenFlatStep`, como o morteiro), o mais perto do jogador. Aviso com direção e distância. Sem lugar: recusa sem débito.

#### F6 — Kits [J/API] — 🔧 (c) arsenal da facção por tipo de item; ❌ copiar de personagem criado

- A especificação diz "montados a partir do arsenal das facções". Plano A: catálogo de itens/arsenal da facção, por tipo de arma (fuzil, metralhadora, lança-rojão, fuzil de precisão) e itens de função (explosivo/detector para o sapador; itens médicos para o médico) [API, S14]. Resolve o atirador e o sapador, que o catálogo de personagens não tem.
- **Proibido criar personagem temporário** para copiar o equipamento: um personagem com IA, mesmo por um quadro, fura a `D-34` ("toda IA criada"). Ler o equipamento do prefab sem criar (dados do recurso) só como plano B, se a S14 mostrar que dá.
- Kit sem o tipo na facção some da loja (log `[ARC][REQ] Kit hidden role=SNIPER faction=<f> reason=no_item`).

#### F7 — Aplicar o kit — 🔧 só armas, munição e itens de função; o que sai é apagado

- Roupa, colete e mochila ficam (identidade do corpo e capacidade). Saem a arma principal, a secundária e os carregadores que não servem mais; entram os do kit.
- O que sai é **apagado**, não jogado no chão (RNF-03: nada de acumular entidades).
- O kit só vale para o corpo atual; a troca de corpo não o leva (TRC-06).

#### F8 — Esquadrão de reforço — 🔧 modo `PURCHASE` na mesma porta de entrada; segue por ordem padrão; um por vez

- **Teto (`D-34`):** `AllowedSquadSize` continua a única porta. O `bool forPlayerSquad` vira um enum `ARC_EBudgetMode { DIRECTOR, PLAYER_REINFORCEMENT, PURCHASE }`. `PURCHASE`: respeita todas as reservas (TRC-05 e externas), **não** aplica o `maxImbalance` (o jogador pagou; a `D-23` responde acelerando o outro lado). Sem vaga: `FreeBudgetFor` (fora da vista), depois recusa **sem débito**.
- **Segue o jogador:** (a). O esquadrão é do diretor, com `ARC_Squad.m_bPlayerFollower = true`; o planejador o pula; ordem padrão de seguir o corpo atual, refeita em `m_OnPlayerBodyChanged`. Não recebe ordens da roda (a roda comanda só o esquadrão do corpo atual, INF-03). (b) mudaria as invariantes do esquadrão do jogador.
- `req.maxBoughtSquads = 1` vivo. Nasce por `FindSquadSpawn` (fora da vista, área principal) e vem até o jogador.

#### F9 — Restrições — ✅ como na pauta, com o predicado certo

Setor aliado (dono = facção do jogador; disputado não serve; cercado serve) e nenhum inimigo **ativo** de esquadrão do diretor a menos de 100 m (distância, sem linha de visão, como a `D-09`). Só com o core em `RUNNING`. Recusa com o motivo pelo `ARC_Notify`.

#### F10 — Preços [U] — ✅ tabela confirmada, com o invariante validado

Tabela da pauta. Com o kit mais caro a 300, o helicóptero armado a 3.000 cumpre "≥ 10 ×" no limite; o `Validate()` garante isso se o usuário mexer (A10).

#### F11 — Limites e limpeza — 🔧 limite de veículos comprados vivos e limpeza dos abandonados

`req.maxBoughtVehicles = 3` (aeronaves contam). Comprar o quarto: apaga o comprado mais antigo que esteja vazio, fora da vista e a mais de 300 m; se nenhum servir, recusa. A limpeza (`Director/ARC_Cleanup.c`) passa a apagar comprado vazio, fora da vista, a mais de 500 m por mais de 120 s.

#### F12 — Testes de ouro — ✅ 2, 11 e 12 (`shp`), contextos (a) e (b), em toda etapa que mexer no `SHP`

Mais o teste 1 adaptado (sem pontos fora da escaramuça, `D-44`).

### G. Sequência de abates (Fase 4.1)

#### G1 — O que conta — 🔧 só personagens

`DIRECT` e `DOWNED_LATER`, 1 por **personagem** inimigo. Veículo não conta (os tripulantes contam). `FIRE_SUPPORT` e `SUPPORT` não contam (sem bola de neve).

#### G2 — Quando zera — ✅ morte do corpo atual (desistir incluído) e `StartSkirmish`; não zera na troca voluntária nem na contraofensiva

#### G3 — Depois de 10 — 🔧 o ciclo recomeça: 13, 15, 17, 20…

Lacuna da especificação; a opção mais arcade dentro do "até 1 de cada": `seq.repeatAfterMax = true` (liberação a cada cruzamento de `n mod 10` nos limiares).

#### G4 — Guardar 1 de cada — 🔧 duplicado não libera e não avisa; compra vai ao estoque

Liberar um apoio já guardado: nada acontece (log `dup`), **sem aviso** (um aviso mentiria). Comprar um guardado: recusado ("já guardado"). A compra vai ao estoque; o uso é sempre pela roda (um caminho só).

#### G5 — Aviso [U] — ✅ 5 s, sem som próprio

Está na lista da §5; a sequência atual só no cabeçalho da F6.

### H. Apoios (Fase 4.1)

#### H1 — Drone — ✅ (a) abstrato

Sem entidade, sem física; a legibilidade vem das marcas e da linha de texto.

#### H2 — Drone e marcas — 🔧 (a) `Mark(..., SUPPORT)` com limite próprio e **duração fixa até o fim do drone**

- Limite `mark.supportMaxActive = 12`, separado das 3 do jogador; sem teste de linha de visão (o drone vê de cima).
- **Regra da §1.4 (F12):** cada marca do drone dura do primeiro avistamento até o fim dos 45 s; a varredura a cada 5 s só **acrescenta** inimigos novos, nunca renova nem tira. Assim, um inimigo morto não perde a marca antes das outras. A varredura inclui caídos.
- Varredura pela lista de esquadrões do diretor, sem traçado.

#### H3 — Conhecimento e anúncio — 🔧 compartilha como a marcação; uma linha de texto; sem foco do diretor

Marcas `SUPPORT` passam o conhecimento como a INF-04 (plano A da `D-95`), mas **não** pedem `RequestFocus` (12 focos sequestrariam o diretor) e **não** anunciam uma a uma: uma linha "Drone: 7 inimigos a noroeste" pelo `ARC_Notify` (`D-97`). É uma mudança no `MRK` por fonte, prevista na `D-99`.

#### H4 — Como a granada chega [J/API] — ❓ (a) velocidade inicial, depois (b) explosão no chão; ❌ (c)

(c) é um segundo time de morteiro escondido: custa IA, contraria a independência pedida pelo usuário e cria IA que o jogador não vê. Prova S16 na E0.

#### H5 — Prefab, dano, crédito — ✅ granada do morteiro da facção pelo `WEAPONS_TRIPOD`; instigador = jogador; fator `SUPPORT` 0,5; não conta na sequência

Não precisa do time do ART (lê o catálogo como `Support/ARC_FireSupportModule.c:199-209`).

#### H6 — Aviso, área e confirmação [J/U] — ✅ padrão confirmado

1,5 s entre granadas; confirmação a menos de 100 m (mesma regra da `QT-16`); área no mapa pelo desenho do ART; aviso em texto até a Fase 6.

#### H7 — A caixa — ✅ caixa de arsenal da facção sem custo de suprimentos; some depois de `seq.supplyLifetimeSec = 300` fora da vista

A recolha do `AMO` (`D-94`) e o `WND.RefillKit` fazem o resto. RNF-03: a caixa é sempre apagada.

#### H8 — Como cai [J/U] — ✅ (b) se (a) reprovar na S17

`seq.supplyMode = "DROP" | "GROUND_SMOKE"`; o padrão sai da S17.

#### H9 — Helicóptero armado de IA × regra do piloto — 🔧 registrar a regra com alcance; helicóptero real na última etapa da 4.1, com portão

**Regra (`D-NOVA-12`, [J], decidida pelos juízes):**
1. "Piloto de IA proibido" (F6) vale para **a aeronave do jogador**: o voo assistido, o piloto automático da AER-03 e a passagem da TRC-02 nunca põem um soldado de IA para pilotar. Isso protege a `D-16` (o voo assistido é só do jogador) e a `D-34` (nenhum soldado a mais para pilotar o que o mod já pilota pela física).
2. Uma **aeronave de apoio** (SEQ-02; AER-11 na Fase 6) pode ter tripulação de IA **pelo orçamento** (`D-34`): artilheiros da porta sempre; piloto de IA vanilla **só** se a S18 provar que a IA voa helicóptero nesta versão. Se não voar, o piloto é o piloto automático do `AER` numa sessão sem jogador (J7), com IA só nas portas.
3. (d) abstrato está **fora**: rajadas simuladas sem aeronave contrariam o pilar 5 e não são um valor de configuração (F11).

**Escopo:** última etapa da 4.1, só com a Fase 2 aprovada e a S18 feita (e, se o trânsito até o ponto precisar do voo até ponto, com a AER-14 da Fase 2.1 pronta). **Até lá o apoio não existe**: nem na roda nem na loja. O que o 10º abate libera nesse intervalo vai ao usuário (`QT-NOVA-19`, padrão: nada).

#### H10 — Teto, entrada e fim — ✅ com a reserva por dono

A tripulação reserva vagas por dono (`SetExternalReserve("SEQ", n)`, F2) só durante os 90 s; sem vaga, o apoio **volta ao estoque** com aviso. Entra pela borda da área principal; sai aos 90 s, abatido ou sem combustível, e é apagado fora da vista. Abates: `SUPPORT`, 0,5, não contam na sequência. Só uma sessão do `AER` por vez (J7): se o jogador estiver pilotando, o helicóptero de IA usa piloto vanilla (se a S18 aprovar) ou fica indisponível com o motivo.

#### H11 — Fogo amigo e §1.4 — ✅

Fogo amigo possível na barragem e no helicóptero; nenhum marcador de acerto dos apoios; o drone não mostra ferimento (`01` §8.1).

### I. Pedir o apoio (Fase 4.1)

#### I1 — Tecla [U] — ✅ T, submenu "Apoios"

Sem tecla nova; sem esquadrão, a roda só de fogo vira roda de apoio (fogo do ART + apoios), no molde da `QT-16`.

#### I2 — Onde [U/J] — ✅ padrão confirmado

A pé, em veículo terrestre e em assentos do helicóptero que não sejam o do piloto com sessão do `AER` (a roda abre um menu modal; no piloto, tiraria a câmera do voo). `seq.allowFromPilotSeat = false`.

#### I3 — Alvo pela mira — ✅ calculado ao abrir a roda; sem acerto, recusa

Uma consulta `ARC_AimPoint` no T com o maior alcance pedido (o maior entre comando, ART e `seq.aimMaxRange = 1500`), e cada uso testa o seu (F4). Sem acerto até 1.500 m: recusa com aviso (sem "ponto no chão na direção", que seria ilegível).

#### I4 — Alvo pelo mapa e S6 — 🔧 serviço comum `ARC_MapPick` só depois de a S6 passar

- Não refatorar o ART antes da S6 (`R-63`).
- Depois da S6 aprovada (linha do ART no log de uma sessão livre), a 4.1 extrai `World/ARC_MapPick.c`: uma só entrada no radial do mapa, "armada" por quem pediu (ART, SEQ e, na Fase 2.1, AER-14). O ART migra e repete o quadro de critérios da E11.
- Até lá, a SEQ-03 só pela mira (a especificação diz "ou").

#### I5 — Cancelar e confirmar — ✅ fechar a roda não gasta; sem modo de mira

Como o alvo é o da abertura da roda (F4), não há Backspace nem prazo depois da escolha.

#### I6 — "No meu local" [U] — 🔧 só para drone e suprimentos

Espaço na roda = no local do jogador, **só** para drone e caixa. Barragem e helicóptero no próprio jogador seriam fogo amigo garantido. `seq.selfTargetTypes = "DRONE,SUPPLY"`.

### J. Troca voluntária e equipamento

#### J1 — Tecla [U] — 🔧 ação nova `ARC_VoluntarySwap` no `ARC_Context`, válida em todo contexto; candidatas conferidas na E0

- Precisa funcionar a pé, em veículo e no helicóptero (critério de aceite). No contexto do piloto, quase todas as letras são do voo; T, F10 e F11 estão tomadas; F3–F5, Delete, Insert, Num8 e `\` são da depuração.
- **Candidatas, nesta ordem, pela P13 (estática, `vanilla.py grep`):** F1 → F2 → Num5. Num5 é a "alternativa 2" do F11, que está em uso, então não há conflito prático; registrar.
- Também uma entrada "Trocar de corpo" na roda T (sem tecla nova), para quem não decorar a tecla.

#### J2 — Posse com o corpo antigo vivo — ❓ S12 na E0; plano B `SET_CONTROLLED` só na troca voluntária

S12 automática: a sonda assume um aliado a 200 m fora da vista com o corpo antigo vivo e registra se o antigo volta a ser IA (IA ativa, se move em 10 s, arma na mão, de volta ao grupo pelo caminho da `D-52`). Reprovou com `REQUEST_SPAWN`: a troca voluntária usa `SET_CONTROLLED` (`Player/ARC_PossessionService.c:124-136`), a troca por morte continua como está.

#### J3 — A tela [J/U] — ✅ (a), mesma `ARC_SwapPage`, que fecha com Backspace quando o jogador está vivo e mostra a recarga

Questão de gosto só para detalhes de valor (mostrar a recarga, filtro de distância).

#### J4 — Recarga e inimigo perto — ✅ como na pauta

Recarga a partir da última troca **voluntária**; a troca por morte não a zera. Bloqueio: inimigo ativo de esquadrão do diretor a até 50 m do corpo de origem, sem linha de visão. Recusa com motivo na tela e no `ARC_Notify`.

#### J5 — Corpo deixado para trás — 🔧 nunca fica fora de um `ARC_Squad`

- Ordem: próprio esquadrão; senão, o esquadrão aliado mais próximo com vaga de tamanho; **senão, um `ARC_Squad` novo de 1 membro** (registrado no diretor, planejador normal).
- Motivo (`D-34`, `D-15`): o teto conta membros de esquadrão. Um corpo órfão com IA sairia da conta e furaria o teto rígido.
- Se o jogador liderava, o esquadrão volta ao diretor (já é assim, `Player/ARC_BodySwapModule.c:389-404`).

#### J6 — Em veículo terrestre — ✅ o corpo antigo fica no assento como IA; o `VEH` solta

O veículo sem motorista para; um artilheiro de IA continua atirando. Testes de ouro da EM 6 e 7 (direção e mira) na etapa.

#### J7 — No helicóptero [J/U] — 🔧 (b) com regra: piloto automático do `AER` sem o jogador a bordo; antes da Fase 2 aprovada, (c)

**Regra técnica ([J], `D-NOVA-12` item 1 e `D-NOVA-13`):**
1. Jogador **no assento do piloto, no ar**, com sessão do `AER`: antes da posse, o corpo antigo vai para um assento livre de passageiro pelo `ARC_SeatSwitcher` (troca de assento instantânea da Fase 2); o assento do piloto fica vazio, exatamente o estado `AUTOPILOT` da AER-03 (F5). A sessão **continua sem o jogador** ("sessão destacada"): se havia órbita, mantém a órbita por `swap.detachedOrbitSec = 120` e depois pousa pelo pouso assistido (AER-04); se não, pousa direto. No chão: motor desligado, sessão encerrada, o corpo antigo desembarca e segue a J5. Sem assento livre: recusa.
2. Jogador em outro assento com `AUTOPILOT`: o mesmo, sem a troca de assento.
3. **Nenhum soldado novo, nenhum piloto de IA.** Uma sessão por vez: se o jogador assumir o piloto de outra aeronave, a destacada passa ao pairar automático vanilla e acaba.
4. **Antes da Fase 2 aprovada** (o piloto automático e o pouso não estão provados): troca voluntária **recusada** com o jogador a bordo de aeronave no ar cujo assento do piloto é dele ou está vazio ("Pouse antes de trocar"). No chão, liberada.

Isso **muda a `D-47`/`D-48`**: uma sessão pode existir sem o jogador a bordo, só com o core em `RUNNING`, no máximo uma, com o mesmo teto de 0,3 ms por quadro. Se a E1 da Fase 2.1 estiver no código, a sessão destacada entra no árbitro da `D-76` como a intenção de menor prioridade.

**Gosto ([U], `QT-NOVA-18`):** o que a aeronave faz depois da troca, só por valor: `swap.airbornePilot = "ORBIT_THEN_LAND" | "LAND" | "REFUSE"` (padrão `ORBIT_THEN_LAND` depois da Fase 2 aprovada; forçado a `REFUSE` antes).

#### J8 — Caído — ✅ troca voluntária bloqueada; desistir é morte e zera a sequência (`D-92`, `D-93`)

#### J9 — Sequência e kit — ✅ como na pauta

#### J10 — Troca automática — ✅ `autoSwap` só na morte; a voluntária sempre abre a tela

---

## 2. Coerência com `00`–`03`, decisões e especificação

| # | Ponto | Proposta |
|---|---|---|
| K1 | `D-41` (escala) × padrão (b) da pauta (F1) | Padrão (a); (b) como alternativa ao usuário (`QT-NOVA-6`) |
| K2 | `D-41` (carteira no runtime) × `D-44` | `D-NOVA-5`: carteira no `REQ`; corrigir `01` §1, §6, diagrama, e `Core/ARC_Runtime.c:15, 176` |
| K3 | "Piloto de IA proibido" sem `D-xx` (F6) | `D-NOVA-12` com o alcance; citar nos planos C da Fase 2 |
| K4 | `D-47`/`D-48` só preveem sessão com o jogador | `D-NOVA-13`: sessão destacada, uma por vez, só na escaramuça |
| K5 | `D-34` × reserva externa de um dono (F2) e `forPlayerSquad` (F3) | `D-NOVA-11`: `SetExternalReserve(owner, n)` com `map`; `ARC_EBudgetMode`; a porta continua uma só |
| K6 | `D-34` × corpo órfão da troca voluntária | J5: sempre num `ARC_Squad` |
| K7 | `D-34` × kit copiado de personagem criado | F6: proibido |
| K8 | §1.4 × aviso de PR, drone e tela de resultado | E9 (abate nunca avisa), H2 (duração fixa), D2 (sem número de abates) — `D-NOVA-10` |
| K9 | `D-87` × [U] que mudam a arquitetura (F11) | F1, E10 viram [J]; H9 sem "abstrato"; J7 e H8 só por valor |
| K10 | `D-37` | `FRT`, `REQ`, `SEQ` são `ARC_Module`; a costura com o `SHP` é a consulta global → core da `01` §5.4; a sessão destacada só existe em `RUNNING` |
| K11 | `D-12`, `D-97` | Avisos de captura, compra, apoio e drone só pelo `ARC_Notify`; frases de rádio na Fase 6 (desvio aceito da FRT-04 e da SEQ-02) |
| K12 | Teclas reservadas (`00` §10) | Nenhuma reutilizada: F6 continua a loja (exceção já escrita, `01:456`); `ARC_VoluntarySwap` só em tecla livre conferida na P13; apoios no T |
| K13 | `03` Fase 4: "visualização por `SCR_MapMarkerManagerComponent`" e "tela de troca passa a usar o mapa real" | Reescrever (C1, C4) |
| K14 | `CLAUDE.md:122` (42 veículos "até a Fase 4") | "mantidos na loja global, fora da escaramuça (`D-NOVA-7`)" |
| K15 | ART-01 "fica num setor aliado" com a frente móvel | B11: realocação, sem perder estoque |
| K16 | FRT-05 "100%" × B13 | D1: 0 setores do outro lado; desvio de leitura registrado |
| K17 | Especificação §5: "menu tático" não definido | E10: o painel F6 |
| K18 | Fases futuras (`00` §10) | Só ganchos: `MISSION` sem chave (AER-09), `req.earnMultiplier` (PRG-03), eventos para ATM-02/PRG-01, categoria futura da AER-11 no painel F6 |

---

## 3. Quebra em etapas, com dependências e evidência no log

Formato das pastas igual ao da `fase-3/`: `00-visao-geral.md`, uma etapa por arquivo, cada uma abrindo com **"Padrões de gosto em uso"** e fechando com **"Critério → evidência no log"**. Provas novas continuam a numeração: **S12–S18** e **P13–P14**.

### Fase 4 (pasta `fase-4/`, ramo `fase-4`)

| Etapa | Conteúdo | Depende de | Roda antes das Fases 2/3 aprovadas? |
|---|---|---|---|
| **E0 — Provas** | Sonda `ARC_BattleProbe` (só com depuração, `debugging.battleProbe`), automática pelo `tools/fumaca.sh` com o preset `F4-E0`: **S12** posse com corpo antigo vivo; **S13** localidades nomeadas; **S14** classificação de veículos/aeronaves e itens do arsenal por tipo, por facção; **S15** trocar a arma de um corpo de teste fora da vista; **S16** granada com velocidade cai e explode (plano B explosão); **S17** caixa com física cai; fumaça colorida existe; **S18** IA vanilla voa helicóptero (estática: árvores e waypoints de helicóptero; dinâmica só com orçamento livre e intensidade baixa); **P13** teclas da troca (estática); **P14** custo do desenho dos setores (medido na primeira sessão livre com o mapa aberto). S6 do ART: conferida no log da sessão livre | — | **Sim** |
| **E1 — Base** | `FRT` e `REQ` vazios e desligáveis; DTOs `front.*`, `req.*`, `swap.voluntary*`; eventos `m_OnSectorOwnerChanged`, `m_OnSkirmishDecided`, `m_OnPointsChanged`; enums; `ARC_Wallet` no `REQ` (sai do runtime); `ARC_ShopProvider` (sem itens novos); `SetExternalReserve(owner, n)` e `ARC_EBudgetMode`; ação `ARC_VoluntarySwap`; `Summary` e seção do `log.sh`; presets `RNF05-sem-frt`, `-req`; testes de ouro 2, 11, 12 | `fase-3/E1` no código | Sim |
| **E2 — Troca voluntária** | TRC-02 (estado novo, tecla, roda, recarga, bloqueio de 50 m, tela que fecha com Backspace, plano atualizado a 1 s, corpo antigo na J5, veículo terrestre); recusa no ar (J7 item 4) | E1; S12 | Sim |
| **E2b — Passagem do helicóptero** | Sessão destacada do `AER` (J7 itens 1–3), `swap.airbornePilot` | E2; **Fase 2 aprovada** | **Não** |
| **E3 — Captura e efeitos** | FRT-01 a FRT-03: nomes, presença, captura com tolerância, adjacência única, área principal e cerco, filtro de surgimento, realocação do ART, eventos | E1; S13 | Sim |
| **E4 — Mapa, avisos e vitória** | FRT-04 e FRT-05: `ARC_FrontMap` (9390), avisos, `DECIDED`, `ARC_ResultPage`, recomeço, contraofensiva; sonda `frtProbe = "victory"`; preset `F4-vitoria` | E3; P14 | Sim |
| **E5 — Pontos** | REQ-01: assinaturas de `m_OnKillCredited`, `m_OnSectorOwnerChanged`, `m_OnCharacterRevived`; classificação da vítima; filtro hostil e comprados; política de aviso; cabeçalho da F6 | E1, E3; S14; moles: `fase-3/E5` | Sim |
| **E6 — Loja de requisição** | REQ-02 sem apoios e TRC-06: catálogo de veículos, kits pelo arsenal, esquadrão `PURCHASE`, restrições, local de surgimento, limites e limpeza; testes de ouro | E5; S14, S15 | Sim |
| **E7 — Teste integrado** | Sessões livres de 30 min em Everon e Arland; quadros de E1–E6; `costMs`; presets `RNF05-*`; testes de ouro | E1–E6 (E2b se a Fase 2 já estiver aprovada); **Fases 2 e 3 aprovadas** | **Não** |

### Fase 4.1 (pasta `fase-4-1/`, ramo `fase-4-1`)

| Etapa | Conteúdo | Depende de | Antes das Fases 2/3 aprovadas? |
|---|---|---|---|
| **E1 — Base e sequência** | `SEQ` vazio e desligável; `seq.*`; SEQ-01 (contagem, zera, ciclo, estoque); motivo `SUPPORT` no crédito; submenu "Apoios" e categoria na loja (fornecedor); `m_OnStreakChanged`, `m_OnSupportUnlocked`, `m_OnSupportCalled`; preset `F41-seq`, `RNF05-sem-seq` | Fase 4 E6 | Sim |
| **E2 — Drone e suprimentos** | H1–H3, H7–H8 | E1; S17; moles: `fase-3/E3` (`MRK`), `E2` (`AMO`), `E4` (`RefillKit`) | Sim |
| **E3 — Barragem** | H4–H6 | E1; S16 | Sim |
| **E4 — Alvo pelo mapa** | `ARC_MapPick` e migração do ART | E1; **S6 aprovada** | Sim |
| **E5 — Helicóptero de IA** | H9–H10 | E1; **Fase 2 aprovada**; S18; E2b da Fase 4 (se o piloto for o `AER`) | **Não** |
| **E6 — Teste integrado** | Idem à E7 da Fase 4 | E1–E5 (ou E5 registrada como bloqueada); Fase 4 aprovada | **Não** |

### "Critério → evidência no log" (linhas concretas que cada etapa escreve)

| Etapa | Critério | Evidência no log |
|---|---|---|
| E0 | Cada prova | `[ARC][PRB] S12 PASS method=REQUEST_SPAWN oldAi=1 moved=14m grouped=1`; `S13 PASS names=9 inArea=4`; `S14 PASS faction=US heliArmed=1 armor=3 kits=RIFLE,MG,AT,SNIPER,MEDIC,SAPPER`; `S15 PASS weaponSwap=1 mags=6`; `S16 FAIL fell=0 -> PLAN_B explode=1`; `S17 PASS crateFell=1 smoke=1`; `S18 FAIL aiHeliFlight=0`; `P13 key=F1 free=1`; `P14 sectors=32 drawMs=0.08` |
| E1 | Módulos e RNF-05 | `[ARC][CORE] Module initialized: FRT`/`REQ`; com `false`: `Module disabled by config: FRT` e nenhuma exceção com `ARC` |
| E1 | Reserva por dono | `[ARC][ESC] External reserve owner=ART n=2 total=2` |
| E1 | Carteira | `[ARC][REQ] Wallet reset start=1000` no `StartSkirmish` |
| E2 | Troca voluntária | `[ARC][TRC] Voluntary swap from=<prefab> to=<prefab> dist=<m> method=<m> ms=<n>` (≤ 2000) |
| E2 | Recarga e bloqueio | `[ARC][TRC] Voluntary refused reason=cooldown left=<s>` / `reason=enemy_near dist=<m>` / `reason=airborne_pilot` / `reason=downed` |
| E2 | Corpo antigo | `[ARC][TRC] Old body -> squad=<id> mode=OWN|NEAREST|NEW_SINGLE aiActive=1` |
| E2b | Passagem | `[ARC][AER] Session detached mode=ORBIT_THEN_LAND`; `Detached landed agl=0.4 after=<s>`; `Session ended: detached_landed` |
| E3 | Captura 2:1 por 45 s | `[ARC][FRT] Capture start idx=<i> by=<fac> ratio=<a>:<b>`; `Captured idx=<i> name=<n> <old>-><new> after=45.0s flags=PLAYER_PRESENT` |
| E3 | Só adjacente | `[ARC][FRT] Capture blocked idx=<i> reason=not_adjacent` (DEBUG) |
| E3 | Cerco | `[ARC][FRT] Encircled fac=<f> n=<k>`; `[ARC][ESC] Spawn filtered: encircled=<k>` |
| E3 | ART realocado | `[ARC][ART] Team relocated reason=sector_lost stock=<n>` |
| E4 | Mapa | `[ARC][FRT] Map draw sectors=<n> ms=<x>` (a cada abertura, DEBUG) |
| E4 | Aviso | `[ARC][FRT] Notify captured idx=<i> dist=<m>` |
| E4 | Vitória e opções | `[ARC][FRT] Decided winner=<fac> after=<min>`; `Result option=RESTART|COUNTER`; `Counter-offensive returned=<n> (30%)` |
| E5 | Ganhos | `[ARC][REQ] Earn reason=KILL kind=INFANTRY|CREW|LIGHT|ARMOR|AIR pts=<n> total=<n>`; `reason=SECTOR pts=500`; `reason=SQUAD_SECTOR pts=250`; `reason=REVIVE pts=150` |
| E5 | Filtro | `[ARC][REQ] No pay: friendly|bought|empty victim=<prefab>` (DEBUG) |
| E5 | §1.4 | nenhuma linha `[ARC][NOTIFY]` com chave `req.*kill*` (conferência por `grep`) |
| E6 | Compra e restrições | `[ARC][REQ] Purchase item=<id> paid=<n> total=<n> pos=<dist>m`; `Purchase refused item=<id> reason=not_allied|enemy_near|no_budget|no_space|limit` |
| E6 | Kit (TRC-06) | `[ARC][REQ] Kit applied role=<r> removed=<n> added=<n> body=<prefab>` |
| E6 | Esquadrão pelo teto | `[ARC][ESC] Budget mode=PURCHASE wanted=<n> allowed=<n>` |
| E6 | Testes de ouro | registro da etapa: 2, 11, 12 em (a) e (b) |
| 4.1/E1 | Sequência | `[ARC][SEQ] Streak n=<k> best=<b>`; `Unlocked type=DRONE at=3`; `Reset reason=death|start` |
| 4.1/E2 | Drone | `[ARC][SEQ] Drone start pos=<p> r=300`; `Drone marks added=<n> total=<n>` (nenhuma remoção antes do fim); `Drone end marks=<n>` |
| 4.1/E2 | Caixa | `[ARC][SEQ] Supply landed after=<s>s mode=DROP|GROUND_SMOKE` |
| 4.1/E3 | Barragem | `[ARC][SEQ] Barrage start pos=<p> delay=10 shells=8`; `Shell <i>/8 impact dist=<m>`; `[ARC][CORE] Kill credited: reason=SUPPORT factor=0.5` |
| 4.1/E5 | Helicóptero | `[ARC][SEQ] Gunship start crew=<n> pilot=AI|AER`; `Gunship end reason=time|shot_down|no_budget` |
| Todas | Custo | `[ARC][FRT] Summary t=<s> sectors=<n> ally=<a> enemy=<e> contested=<c> captures=<k> lost=<l> stall=<min> encircled=<x> costMs=<ms>`; `[ARC][REQ] Summary t=<s> total=<n> earned=<n> spent=<n> purchases=<n> refused=<n> costMs=<ms>`; `[ARC][SEQ] Summary t=<s> streak=<n> best=<n> unlocked=<n> used=<n> costMs=<ms>` |

---

## 4. Decisões, riscos e questões propostas

### Decisões

| ID | Decisão | Motivo |
|---|---|---|
| D-NOVA-1 | **Terceira exceção ao portão e divisão.** Fase 4 (FRT-01..05, TRC-02, TRC-06, REQ-01, REQ-02 sem apoios) e Fase 4.1 (SEQ-01..03 e apoios na loja), detalhadas agora; ramos `fase-4` (do `fase-3`) e `fase-4-1` (do `fase-4`); E0 antes de qualquer funcionalidade; teste integrado e merge só com as Fases 2 e 3 aprovadas; passagem do helicóptero e helicóptero de IA só com a Fase 2 aprovada | Pedido do usuário; tamanho e riscos distintos; molde da `D-86` (A1, A2) |
| D-NOVA-2 | **Dependência da Fase 3:** E1 em diante só com a `fase-3/E1` no código; cada etapa declara as dependências moles e o comportamento sem elas; nenhuma cópia de eventos | `D-89` ("um evento só") (A3) |
| D-NOVA-3 | **Módulos `FRT` (1 s, depende de `ESC`), `REQ` (0,5 s), `SEQ` (0,25 s, Fase 4.1)**, registrados depois do `BHV`; chaves `modules.*`, `logging.*`; tabela RNF-05 da A11 | RNF-05; `01:278` (A5, A11) |
| D-NOVA-4 | **Nenhum `modded` novo** nas Fases 4 e 4.1; se uma prova pedir um, a etapa para e volta ao refinamento | `01` §4.1; molde da `D-77` (A7) |
| D-NOVA-5 | **Carteira no `REQ`** (`Economy/ARC_Wallet.c`), criada no `OnSkirmishStart`; sai do runtime; `ARC_Core.GetWallet()` delega; escala e zeragem da `D-41` mantidas; não zera na contraofensiva; sem pontos fora da escaramuça | `D-41` × `D-44` (E2) |
| D-NOVA-6 | **Escala dos abates = `D-41` vigente** (100/400/800/1.000; tripulante = infantaria); setor 500, esquadrão 250, missão 750, resgate 150; alternativa "× 10 em tudo" só por resposta do usuário | `D-41`, `03` (E1) |
| D-NOVA-7 | **A REQ evolui o `SHP` por um fornecedor** (`ARC_ShopProvider`): o `SHP` desenha e lê teclas; o `REQ` decide preço, restrição, posição e cobrança; débito só depois do sucesso; menu tático = painel F6 com saldo, sequência e apoios; lista fixa de 42 veículos só fora da escaramuça (ou com `REQ` desligado); testes de ouro 2, 11, 12 | `D-41`, RNF-07, `D-87` (A9, E10, F1, F4) |
| D-NOVA-8 | **Eventos da Fase 4** (assinaturas da A8), um escritor por evento; só o `FRT` chama `SetOwner` | `01` §7 (A8) |
| D-NOVA-9 | **Regras da frente:** grade da `D-05` com nomes de localidade; tamanho 150–300 m com `front.maxSectors`; vizinhança de 4 única para diretor, captura e cerco; presença por `IsActive` (jogador = 3, no ar = 0); mínimo 2; tolerância de 3 s; área principal = maior componente; cercado não gera reforço; ART realocado sem perder estoque; diretor sem lógica nova | FRT-01..03, `D-05`, `D-92`, ART-01 (B) |
| D-NOVA-10 | **Vitória e §1.4:** decidido com 0 setores do outro lado; subestado `DECIDED` sem pausa; página de resultado sem número de abates; recomeço pelo `RequestStart`; contraofensiva devolve a retaguarda original (30%) longe do jogador; abate nunca gera aviso; marcas do drone com duração fixa | FRT-05, §1.4 (D, E9, H2) |
| D-NOVA-11 | **Teto (`D-34`):** `AllowedSquadSize` continua a única porta, com `ARC_EBudgetMode { DIRECTOR, PLAYER_REINFORCEMENT, PURCHASE }`; reserva externa por dono (`map`); o corpo antigo nunca fica fora de um `ARC_Squad`; esquadrão comprado segue por ordem padrão, fora do planejador, um por vez; nenhum personagem temporário para kits | F2, F3 (F6, F8, J5, H10) |
| D-NOVA-12 | **Regra do piloto de IA com alcance:** nunca um soldado de IA pilota a aeronave do jogador (voo assistido, AER-03, passagem da TRC-02); aeronave de apoio pode ter tripulação de IA pelo orçamento, com piloto vanilla só se a S18 provar; "abstrato" fora | F6; `D-16`, `D-34`, pilar 5 (H9, J7) |
| D-NOVA-13 | **Sessão destacada do `AER`** (ajusta a `D-47`/`D-48`): uma sessão pode continuar sem o jogador a bordo, só em `RUNNING`, no máximo uma, mesmo teto por quadro; usada pela passagem da TRC-02 e, se preciso, pelo helicóptero de IA; com a Fase 2.1 E1 no código, entra no árbitro da `D-76` com a menor prioridade | F5 (J7) |
| D-NOVA-14 | **Troca voluntária:** `ARC_VoluntarySwap` no `ARC_Context` em todo contexto (candidatas F1 → F2 → Num5, P13) e entrada na roda T; mesma `ARC_SwapPage`, que fecha com Backspace; recarga 30 s só da voluntária; bloqueio de 50 m; plano B de posse `SET_CONTROLLED`; antes da Fase 2 aprovada, recusada no ar com o jogador no piloto ou com o assento do piloto vazio | TRC-02 (J) |
| D-NOVA-15 | **Kits e TRC-06:** kits do arsenal da facção por tipo de item; trocar só armas, munição e itens de função; o que sai é apagado; kit sem item na facção some | REQ-02, RNF-03, `D-34` (F6, F7) |
| D-NOVA-16 | **Sequência e apoios (4.1):** conta personagens (`DIRECT`, `DOWNED_LATER`); zera na morte e no início; ciclo depois de 10; duplicado não libera nem avisa; compra vai ao estoque; motivo de crédito `SUPPORT` 0,5, fora da sequência; barragem sem time de IA; alvo = mira na abertura do T (até 1.500 m) ou mapa pelo `ARC_MapPick` depois da S6 | SEQ-01..03 (G, H, I) |
| D-NOVA-17 | **Ganchos para fases futuras:** `ARC_EPointsReason.MISSION` sem chave (AER-09); `req.earnMultiplier` (PRG-03); eventos para ATM-02 e PRG-01; frase de rádio da FRT-04 e aviso de rádio da SEQ-02 em texto até a Fase 6 (desvio aceito, molde da `D-97`) | `00` §10 (C6, E8, E11) |

### Riscos

| ID | Risco | Prob./impacto | Mitigação | Situação |
|---|---|---|---|---|
| R-NOVO-1 | A posse com o corpo antigo vivo deixa o antigo parado, sem arma, fora do grupo, ou o `REQUEST_SPAWN` o apaga | Média / alto | S12; plano B `SET_CONTROLLED` só na voluntária | Aberto até a E0 |
| R-NOVO-2 | A frente não anda (diretor não fecha capturas) ou oscila (borda) | Média / alto | Tolerância de 3 s; `Summary` com `captures`, `stall`; ajuste de pesos (`D-26`) | Aberto até a E3 |
| R-NOVO-3 | Desenho de ~320 setores com o mapa aberto (e o A3MiniMap sempre aberto) pesa ou sai deslocado (`R-34`) | Média / médio | Cache, reprojeção só ao mover, nunca no minimapa, `drawMs`, conserto de DPI do ART | Aberto até a E4 |
| R-NOVO-4 | Vitória e contraofensiva quase nunca acontecem numa sessão livre de 10 min | Alta / médio | Sonda `frtProbe = "victory"` automática; preset `F4-vitoria` | Aberto até a E4 |
| R-NOVO-5 | Economia desequilibra o pilar 1 (helicóptero armado cedo; pontos sobrando ou faltando) | Média / médio | `Summary` do `REQ` com ganho e gasto por minuto; preços no `config.json` | Aberto até a E7 |
| R-NOVO-6 | O arsenal da facção (vanilla ou mod) não tem o tipo do kit, ou a classificação de veículos falha em mods | Média / médio | S14 por facção; kit/categoria somem com log | Aberto até a E0 |
| R-NOVO-7 | Trocar a arma do corpo atual quebra o personagem (mão vazia, animação, inventário cheio) | Média / médio | S15; aplicar fora de combate (restrição dos 100 m já ajuda) | Aberto até a E0 |
| R-NOVO-8 | A Fase 3 ainda não tem código: a Fase 4 fica sem crédito e sem eventos | Alta / alto | Portão da `fase-3/E1`; dependências moles declaradas | Aberto até a `fase-3/E1` |
| R-NOVO-9 | Veículos comprados abandonados acumulam (RNF-03) | Alta / médio | Limite de 3 e limpeza dos abandonados | Aberto até a E6 |
| R-NOVO-10 | O corpo antigo da troca voluntária fica fora do teto | Média / alto | Sempre num `ARC_Squad` (J5) | Aberto até a E2 |
| R-NOVO-11 | Dois módulos sobrescrevem a reserva externa do diretor | Ocorreria na primeira IA nova / alto | Reserva por dono (E1) | Aberto até a E1 |
| R-NOVO-12 | A loja herdada muda fora da escaramuça sem querer (RNF-07) | Média / alto | Fornecedor só com core em `RUNNING`; testes de ouro 2, 11, 12 em (a) e (b) | Aberto até a E6 |
| R-NOVO-13 | A página de resultado e a tela de troca por morte disputam o menu | Média / médio | `DECIDED`; o `TRC` espera a página | Aberto até a E4 |
| R-NOVO-14 | (4.1) Granada ou caixa criada pelo script não cai (fato da S5) | Alta / médio | S16, S17; plano B explosão no chão e caixa no chão com fumaça | Aberto até a E0 |
| R-NOVO-15 | (4.1) A IA vanilla não voa helicóptero nesta versão, e a sessão destacada depende da Fase 2 aprovada (e talvez da AER-14) | Alta / médio | S18; portão; apoio ausente até lá (`QT-NOVA-19`) | Aberto até a 4.1/E5 |
| R-NOVO-16 | Avisos de PR, marcas do drone ou a tela de resultado vazam confirmação de abate (§1.4) | Média / médio | E9, H2, D2; conferência por `grep` no quadro da E5 | Aberto até a E5 e 4.1/E2 |
| R-NOVO-17 | A sessão destacada briga com o árbitro da Fase 2.1 (`D-76`) ou com uma sessão nova do jogador | Média / médio | Uma sessão por vez; menor prioridade no árbitro | Aberto até a E2b |

### Questões para o usuário (com padrão e chave)

| ID | Questão (linguagem de jogador) | Padrão em uso | Chave que a resposta troca |
|---|---|---|---|
| QT-NOVA-1 | Captura: troca de dono direto depois de 45 s com o dobro de soldados, ou passa antes por "disputado"? | Direto, 2:1, 45 s | `front.captureTwoStep = false`, `front.captureRatio = 2`, `front.captureTimeSec = 45` |
| QT-NOVA-2 | Setores no mapa: cores cheias translúcidas ou só a linha de frente? Também no minimapa? | Azul/vermelho/amarelo translúcidos, setor em captura piscando, nomes; minimapa não | `front.mapStyle = "FILL"`, `front.mapAlpha = 0.25`, `front.blinkCapturing = true`, `front.showNames = true`, `front.drawOnMinimap = false` |
| QT-NOVA-3 | Aviso de setor capturado/perdido: só perto de você (1 km) ou quando você participou? | `ARC_Notify`, 4 s, até 1.000 m ou com você | `front.notifyRadiusM = 1000`, `front.notifyDurationSec = 4` |
| QT-NOVA-4 | Barra de captura no HUD quando você está num setor em disputa? | Não | `front.hudCaptureBar = false` |
| QT-NOVA-5 | Tela de resultado: o que mostrar? | Vencedor, tempo, setores com você, PR ganhos, maior sequência (sem abates) | `front.resultShowSectors`, `resultShowPoints`, `resultShowStreak` (`true`) |
| QT-NOVA-6 | Pontos por abate: escala da sua loja antiga (100/400/800/1.000) ou a tabela da especificação × 10 (100/250/750/1.000)? | Escala da loja antiga (`D-41`) | `req.killInfantry`, `killCrew`, `killLightVehicle`, `killArmor`, `killAir` |
| QT-NOVA-7 | Aviso de pontos: abates em silêncio (só o saldo na F6) e aviso só de setor e resgate, ou também um aviso agrupado de abates? | Abates em silêncio | `req.notifyKills = "NEVER"` (`"GROUPED"`, `req.notifyGroupSec = 10`) |
| QT-NOVA-8 | Os 42 veículos da lista antiga: só fora da escaramuça, ou também dentro, numa categoria "Extras"? | Só fora | `req.legacyExtras = false` |
| QT-NOVA-9 | Preços (kits 150–300, veículos 300–3.000, apoios 300–2.500, esquadrão 600) | Tabela da F10 | `req.price.*` |
| QT-NOVA-10 | Aviso "Apoio liberado" | 5 s, sem som | `seq.notifyUnlockSec = 5` |
| QT-NOVA-11 | Barragem: intervalo entre granadas e confirmação perto de você | 1,5 s; confirmar a menos de 100 m | `seq.barrageIntervalSec = 1.5`, `seq.confirmWithinM = 100` |
| QT-NOVA-12 | Suprimentos: caixa caindo do céu ou aparecendo no chão com fumaça colorida? | O que a S17 aprovar (cair, se cair) | `seq.supplyMode = "DROP"` (`"GROUND_SMOKE"`) |
| QT-NOVA-13 | Apoios na roda T (submenu "Apoios"), sem tecla nova? | Sim | entrada da roda (sem chave) |
| QT-NOVA-14 | Pedir apoio também de dentro do helicóptero pilotando? | Não (a pé, veículo e outros assentos sim) | `seq.allowFromPilotSeat = false` |
| QT-NOVA-15 | Atalho "no meu local" (Espaço na roda) para quais apoios? | Drone e suprimentos | `seq.selfTargetTypes = "DRONE,SUPPLY"` |
| QT-NOVA-16 | Tecla da troca voluntária | A primeira livre de F1 → F2 → Num5 (conferida na E0), mais a entrada na roda T | `ARC_VoluntarySwap` no `.conf` |
| QT-NOVA-17 | Tela da troca voluntária: mostrar o tempo de recarga e a distância de cada soldado? | Sim | `swap.voluntaryShowCooldown = true`, `swap.showDistance = true` |
| QT-NOVA-18 | Ao trocar de corpo pilotando no ar: a aeronave segue a órbita e depois pousa sozinha, pousa direto, ou a troca é recusada até pousar? | Órbita e depois pouso (depois da Fase 2 aprovada; antes, recusada) | `swap.airbornePilot = "ORBIT_THEN_LAND"` (`"LAND"`, `"REFUSE"`), `swap.detachedOrbitSec = 120` |
| QT-NOVA-19 | Enquanto o helicóptero de IA não existe (depende do voo aprovado), a sequência de 10 libera: nada, ou uma barragem extra se a sua não estiver guardada? | Nada (o item não aparece) | `seq.tier10Fallback = "NONE"` (`"BARRAGE"`) |

Não vão ao usuário (decididas pelos juízes): D4 (a especificação manda oferecer a contraofensiva), E10 e F1 (o painel F6: outra tela mudaria a arquitetura, `D-87`), H9 "abstrato" (fora pela `D-NOVA-12`), C2 (entra como valor na `QT-NOVA-2`).

### Chaves novas de `config.json` (padrões)

```
modules:   frt=true, req=true, seq=true
logging:   frt="", req="", seq=""
front:     maxSectors=320, adjacency8=false, captureRatio=2, captureTimeSec=45, captureGraceSec=3,
           captureMinPresence=2, captureTwoStep=false, playerWeight=3, airborneAglM=5,
           mapStyle="FILL", mapAlpha=0.25, blinkCapturing=true, showNames=true, drawOnMinimap=false,
           notifyRadiusM=1000, notifyDurationSec=4, hudCaptureBar=false,
           offerCounterOffensive=true, counterReturnFrac=0.3, counterKeepNearPlayerM=300, resultDelaySec=3,
           resultShowSectors=true, resultShowPoints=true, resultShowStreak=true, summarySec=60
req:       startPoints=1000, earnMultiplier=1.0,
           killInfantry=100, killCrew=100, killLightVehicle=400, killArmor=800, killAir=1000,
           sectorCapture=500, squadCapture=250, revive=150,
           notifyKills="NEVER", notifyGroupSec=10, notifyDurationSec=4,
           buyEnemyMinM=100, groundSpawnMaxM=50, airSpawnMinFrontM=300,
           maxBoughtVehicles=3, maxBoughtSquads=1, abandonedCleanupM=500, abandonedCleanupSec=120,
           legacyExtras=false, summarySec=60,
           price: kitRifleman=150, kitMedic=150, kitMG=200, kitSapper=200, kitAT=300, kitSniper=300,
                  light=300, transport=400, armor=1200, transportHeli=1500, armedHeli=3000,
                  squad=600, drone=400, supply=300, barrage=800, gunship=2500
swap:      voluntaryEnabled=true, voluntaryCooldownSec=30, voluntaryEnemyBlockEnabled=true,
           voluntaryEnemyBlockM=50, voluntaryShowCooldown=true, showDistance=true,
           airbornePilot="ORBIT_THEN_LAND", detachedOrbitSec=120
seq (4.1): thresholds=[3,5,7,10], repeatAfterMax=true, killRewardFactor=0.5, notifyUnlockSec=5,
           aimMaxRange=1500, allowFromPilotSeat=false, selfTargetTypes="DRONE,SUPPLY",
           droneDurationSec=45, droneRadiusM=300, droneScanSec=5,
           barrageShells=8, barrageSpreadM=40, barrageDelaySec=10, barrageIntervalSec=1.5, confirmWithinM=100,
           supplyMode="DROP", supplyMaxSec=20, supplyLifetimeSec=300,
           gunshipDurationSec=90, tier10Fallback="NONE", summarySec=60
mark (4.1): supportMaxActive=12
debugging: battleProbe="", frtProbe=""
```

---

## 5. O que muda em `01-arquitetura.md` e `03-roteiro-de-fases.md`

### `01-arquitetura.md`

1. **§1 e diagrama:** módulos `..., BHV, FRT, REQ, SEQ`; carteira dentro do `REQ` (`D-NOVA-5`), não mais no runtime.
2. **§3 (pastas):** `Front/` (`ARC_FrontModule.c`, `ARC_SectorPresence.c`, `ARC_FrontMap.c`), `Economy/` (`ARC_RequisitionModule.c`, `ARC_Wallet.c`, saindo de `Core/`), `Streak/` (4.1: `ARC_StreakModule.c`, `ARC_SupportDrone.c`, `ARC_SupportBarrage.c`, `ARC_SupportSupply.c`, `ARC_SupportGunship.c`), `Content/ARC_ArsenalKits.c`, `UI/ARC_ResultPage.c`, `World/ARC_MapPick.c` (4.1), `Core/ARC_BattleProbe.c` (E0, só depuração).
3. **§4.1:** nota "Fases 4 e 4.1 conferidas: nenhum `modded` novo (`D-NOVA-4`)".
4. **§4.3 (ticks):** `FRT` 1,0 s (presença sem traçado); `REQ` 0,5 s; `SEQ` 0,25 s só com apoio ativo; UI por quadro: `ARC_FrontMap` só com o mapa aberto em tela cheia.
5. **§5.2:** ordem com `FRT`, `REQ`, `SEQ`; dependência dura `FRT → ESC`; demais moles; tabela de RNF-05 da A11.
6. **§5.4 (`AER`):** sessão destacada (`D-NOVA-13`): sem o jogador a bordo, só em `RUNNING`, no máximo uma.
7. **§6 (serviços):** `ARC_Wallet` (do `REQ`); `ARC_ShopProvider`; `ARC_MapPick` (4.1); `ARC_KillCredit` ganha o motivo `SUPPORT` e a pergunta `IsSupportInstigator`; `AllowedSquadSize` com `ARC_EBudgetMode` e reserva externa por dono.
8. **§7 (eventos):** os cinco da A8, com o escritor único.
9. **§8.1 (camadas):** 9390 setores no mapa; página de resultado no `ARC_PanelMenu`; regra: nenhum aviso disparado por abate; marcas do drone com duração fixa; tela de resultado sem número de abates.
10. **§10 (teclas):** `ARC_VoluntarySwap` no `ARC_Context` (tecla da P13), na linha "Sempre (escaramuça)" do mapa por contexto; submenu "Apoios" no T; F6 = REQ (já escrito).
11. **§11:** lista fixa de 42 veículos só na loja global, fora da escaramuça (ou com `REQ` desligado); o `CLAUDE.md:122` acompanha.
12. **§13:** presença e cerco sem traçado; varredura do drone pela lista de esquadrões; desenho cacheado; `costMs` no `Summary` de `FRT`, `REQ`, `SEQ`.

### `03-roteiro-de-fases.md`

1. **Tabela:** linha 4 → "Sabatina 7 feita; detalhada em `fase-4/` (ramo `fase-4`); exceção ao portão (`D-NOVA-1`)"; linha nova **4.1** (SEQ-01..03, apoios na loja; `fase-4-1/`, ramo `fase-4-1`; helicóptero de IA com a Fase 2 aprovada).
2. **Regra do portão:** terceira exceção registrada, com o portão de início na `fase-3/E1`.
3. **Seção "Fase 4", reescrita:** visualização por `CanvasWidget` (não `SCR_MapMarkerManagerComponent`); tela de troca = `ARC_SwapPage` atualizada (não o mapa real); carteira no `REQ`; escala `D-41` literal; fornecedor da loja; esquadrão pelo modo `PURCHASE`; passagem do helicóptero pela sessão destacada; etapas E0–E7 e E2b.
4. **Seção nova "Fase 4.1":** escopo, portões (S6, S16–S18, Fase 2), etapas E1–E6.
5. **Ganchos para as próximas:** `m_OnSectorOwnerChanged`, `m_OnSkirmishDecided`, `m_OnPointsChanged`, `m_OnStreakChanged`, `m_OnSupportUnlocked`, `m_OnSupportCalled`, `ARC_EPointsReason.MISSION`, `req.earnMultiplier`, categoria do menu tático para a AER-11, sessão destacada.
6. **Fase 5:** AER-09 paga pelo `MISSION` do `REQ`.
7. **Fase 6:** ATM-02 escuta `m_OnSectorOwnerChanged` e `m_OnSupportCalled` (fecha os desvios da FRT-04 e da SEQ-02); PRG-01 usa `m_OnSkirmishDecided` e `m_OnStreakChanged`; PRG-03 usa `req.earnMultiplier`; AER-11 é uma categoria do painel F6 e uma aeronave de apoio sob a `D-NOVA-12`.

Também mudam, fora de `01` e `03`: `GUIA-IMPLEMENTADOR.md` §2 (ramos `fase-4`, `fase-4-1`) e §4 (fila: Fase 4 E0 a qualquer momento; E1+ depois da `fase-3/E1` e, por padrão, depois da `fase-3/E6`; E2b e 4.1/E5 com a Fase 2 aprovada; E7 com as Fases 2 e 3 aprovadas); `CLAUDE.md` (fases 4 e 4.1, exceção dos 42 veículos); `02` (as decisões, riscos e questões acima); planos C da Fase 2 citando a `D-NOVA-12`.
