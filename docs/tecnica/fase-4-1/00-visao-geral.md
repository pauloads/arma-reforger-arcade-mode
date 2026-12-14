# Fase 4.1 — Sequência de abates e apoios (marco M4, segunda parte)

> **Requisitos:**
> - SEQ-01 (liberação por sequência), SEQ-02 (comportamento dos quatro apoios), SEQ-03 (pedido pela roda, pela mira ou pelo mapa);
> - a categoria **"Apoios"** da REQ-02, que ficou fora da Fase 4 ([`../fase-4/00-visao-geral.md`](../fase-4/00-visao-geral.md)).
>
> **Resultado jogável:** três abates seguidos sem morrer: "Apoio liberado: drone de reconhecimento". O jogador abre a roda T, entra em "Apoios", escolhe o drone e olha para um vale a 600 m: por 45 s, os inimigos lá aparecem marcados, e os aliados os anunciam. Com cinco abates vem a barragem de morteiro: oito granadas caem 10 s depois, com a área no mapa. Com sete, a caixa de suprimentos, que cai do céu. Com dez, depois do teste de voo da Fase 2, um helicóptero armado aliado orbita o ponto por 90 s. Morrer zera a sequência. Os apoios guardados ficam, um de cada, e também se compram no F6.
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 7 ([`../14-sabatina-7-2026-12-14.md`](../14-sabatina-7-2026-12-14.md)), junto com a Fase 4. Decisões `D-117` a `D-119` (e as comuns `D-102` a `D-108`, `D-112`, `D-113`, `D-120`), riscos `R-78` e `R-79` (e os comuns) e questões `QT-49` a `QT-52`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório.**
> **Pré-requisito (`D-102`):**
> - O trabalho fica no ramo `fase-4-1`, criado do `fase-4`.
> - A **E0 roda já**. Pode rodar no ramo `fase-4`, junto com a E0 da Fase 4, porque só acrescenta provas à sonda `ARC_BattleProbe`.
> - A **E1 em diante só começa com a `fase-4/E6` no código** (loja de requisição com fornecedor, carteira, `PURCHASE`).
> - A **E4 (alvo pelo mapa) só começa com a S6 da Fase 1.2 aprovada** (clique no mapa); até lá, o alvo é só pela mira.
> - A **E5 (helicóptero) só começa depois de a `fase-2/E0` aprovar `flight.autopilotActuator = "PHYSICS"`** e de a S18 decidir o piloto.
> - O **teste integrado (E6) e o merge no `master` só correm com a Fase 4 aprovada**, que por sua vez pede as Fases 2 e 3.

---

## 0. Como esta fase é implementada (processo assíncrono, `D-87`)

Valem as seis regras da [`../fase-4/00-visao-geral.md`](../fase-4/00-visao-geral.md) §0, sem mudança:
- nenhuma decisão de arquitetura na implementação;
- gosto ao usuário, com padrão;
- provas no começo;
- aceite pelo log;
- nota de entrega;
- definição de pronto revista.

### 0.1 A sessão de trabalho do implementador

A mesma da Fase 4 (§0.1 de lá), com três diferenças:

1. **Ramo.** No começo da sessão: `git checkout fase-4-1` e `git merge fase-4`. O merge corre só nesse sentido.
2. **Portão.** Para a E1 em diante, confira que a loja de requisição existe: `grep -rn "class ARC_ReqShopProvider" ArcadeSkirmish/scripts`. Se não existir, faça só a E0 e pare.
3. **Commit.** Com os IDs das tarefas (`SEQ-02-T5: ...`).

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| `[ARC][SEQ] Summary` por minuto, com `costMs` | E1 | Contar sequências, liberações, pedidos e custo |
| `SEQ` na seção "== Resumo por módulo" do `tools/log.sh` | E1 | Mostrar o último `Summary` |
| Preset `tools/testes/F41-E0` (`debugging.battleProbe = "S16,S17,S18"`) | E0 | Provas automáticas |
| Preset `tools/testes/F41-seq` (`debugging.seqProbe = "streak"`) | E1 | Liberar os quatro apoios em 30 s, para ver cada um sem caçar abates |
| Preset `tools/testes/RNF05-sem-seq` | E1 | RNF-05 |

## 1. O que o jogador vê na Fase 4.1 (fluxo completo)

1. **Sequência.** Abates do jogador (`DIRECT` e `DOWNED_LATER`) contam. Morrer zera, inclusive ao desistir caído. A troca voluntária não zera.
2. **Liberação.**
   - Em 3, 5, 7 e 10 abates: "Apoio liberado: <nome>", por 5 s, sem som.
   - Depois de 10, o ciclo volta (13, 15, 17, 20…).
   - Um apoio já guardado não se acumula: fica um de cada.
3. **Pedido.** Roda T → "Apoios" (também na roda só de apoio, para quem não lidera). A roda lista os quatro, com "guardado" ou "—". Escolher um que está guardado:
   - o alvo é o ponto para onde o jogador olhava ao abrir a roda (até 1.500 m);
   - sem acerto, "Sem alvo";
   - Espaço = "no meu local" (drone e suprimentos);
   - fechar a roda não gasta nada.
4. **Drone.** Por 45 s, os inimigos a 300 m do ponto aparecem marcados (como a marcação da Fase 3). Os aliados os anunciam.
5. **Barragem.** "Rádio: barragem a caminho, 10 segundos." A área aparece no mapa. Oito granadas caem, uma a cada 1,5 s, espalhadas 40 m. Fogo amigo é possível. Alvo a menos de 100 m do jogador pede confirmação: escolher de novo em 5 s.
6. **Suprimentos.** Uma caixa de arsenal da facção cai no ponto em até 20 s (ou aparece com fumaça colorida). Fica 300 s e recarrega o kit de primeiros socorros a 5 m.
7. **Helicóptero armado** (só depois do teste de voo da Fase 2). Ele aparece atrás da linha, voa até o ponto, orbita por 90 s, e os artilheiros de porta atacam o que veem. Abatido, o apoio acaba. Antes disso, o 10º abate não libera nada (`QT-52`).
8. **Loja.** O F6 ganha a categoria "Apoios" (drone 400, suprimentos 300, barragem 800, helicóptero 2.500). A compra vai ao estoque; comprar um já guardado é recusado.
9. **Resultado.** A tela de resultado da Fase 4 ganha "Melhor sequência".

**Fora da Fase 4.1** (não implementar):

- missão de apoio aéreo (AER-09, Fase 5) e helicóptero aliado autônomo (AER-11, Fase 6);
- voz de rádio (ATM-02, Fase 6): o aviso sai em texto (`D-120`);
- qualquer aviso por abate, inclusive "sequência +1" (§1.4): só a liberação avisa;
- piloto de IA na aeronave **do jogador** (`D-113`);
- apoio "abstrato" no lugar do helicóptero (`D-113`, `D-118`).

## 2. Princípios técnicos da fase

1. **Um módulo novo no `ARC_Core`:** `SEQ` (`ARC_StreakModule`, tick 0,25 s, registrado depois do `REQ`, `D-104`). Os apoios são classes do `SEQ`, sem tick próprio (`Streak/ARC_SupportDrone.c`, `ARC_SupportBarrage.c`, `ARC_SupportSupply.c`, `ARC_SupportGunship.c`). `modules.seq = false` não gera erro; a loja perde "Apoios", a roda perde o submenu.
2. **Nenhum `modded` novo (`D-104`).**
3. **Eventos com um escritor só (`D-108`):** `m_OnStreakChanged(int count, int best)`, `m_OnSupportUnlocked(int type, vector pos)` e `m_OnSupportCalled(int type, vector pos)`, todos pelo `SEQ`. O `SEQ` ouve `m_OnKillCredited` e `m_OnPlayerKilled`, como estão.
4. **Crédito `SUPPORT` (`D-118`).** O `ARC_KillCredit` (Fase 3) ganha o motivo `SUPPORT`, testado **antes** do `DIRECT`, com fator `seq.killRewardFactor` (0,5). Ele pergunta ao `SEQ` se a vítima morreu numa área ou por um ator de apoio (`IsSupportKill`). `SUPPORT` paga, mas não conta na sequência.
5. **Teto (`D-34`, `D-112`):**
   - drone, barragem e suprimentos não criam IA;
   - o helicóptero cria tripulação pelo orçamento, com reserva do dono `SEQ` pelos 90 s (`SetExternalReserve("SEQ", n)`). Sem vaga, o apoio volta ao estoque.
6. **§1.4 (`D-111`, `D-118`):**
   - nenhum marcador reage a acerto ou morte, inclusive as marcas do drone, que só somem no fim dele;
   - a sequência não aparece na tela a cada abate.
7. **Por quadro, só UI.** A barragem e o drone correm no tick de 0,25 s do `SEQ`. O desenho da área no mapa reaproveita o `ARC_FrontMap` da Fase 4 (uma camada a mais de comandos).
8. **Teclas:** nenhuma nova. O pedido é pela roda T; o "no meu local" é o Espaço da roda (`OnQuick`).
9. **Mensagens pelo `ARC_Notify`, textos pelo `ARC_Loc`, logs pelo `ARC_Log`** (`[ARC][SEQ]`, `[ARC][MRK]`, `[ARC][CORE]`, `[ARC][ESC]`, `[ARC][AER]`; na E0, `[ARC][PRB]`).
10. **Enforce:** as mesmas regras da Fase 4.

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando, desligável e jogável.

| Etapa | Arquivo | Conteúdo | Tarefas | Portão |
|---|---|---|---|---|
| E0 | [`E0-provas-tecnicas.md`](E0-provas-tecnicas.md) | S16 (granada pelo script), S17 (caixa que cai, fumaça, arsenal sem suprimentos), S18 (a IA vanilla voa helicóptero) | SEQ-02-T0a, SEQ-02-T0b, SEQ-02-T0c | Nenhum |
| E1 | [`E1-base-e-sequencia.md`](E1-base-e-sequencia.md) | `SEQ`; configuração; eventos; `SUPPORT`; SEQ-01; submenu "Apoios" e alvo pela mira; categoria "Apoios" na loja; `F41-seq` | CORE-T27 a CORE-T30, SEQ-01-T1 a SEQ-01-T4, SEQ-03-T1 a SEQ-03-T3, REQ-02-T9, REQ-02-T10 | `fase-4/E6` no código |
| E2 | [`E2-drone-e-suprimentos.md`](E2-drone-e-suprimentos.md) | Drone pelo `MRK`; caixa de suprimentos | SEQ-02-T1 a SEQ-02-T6 | E1; S17; moles: `MRK`, `AMO`, `WND` |
| E3 | [`E3-barragem.md`](E3-barragem.md) | Barragem sem IA, área no mapa, confirmação | SEQ-02-T7 a SEQ-02-T9 | E1; S16 |
| E4 | [`E4-alvo-pelo-mapa.md`](E4-alvo-pelo-mapa.md) | `ARC_MapPick`, comum ao ART e ao `SEQ` | SEQ-03-T4 a SEQ-03-T6 | E1; S6 aprovada |
| E5 | [`E5-helicoptero-de-ia.md`](E5-helicoptero-de-ia.md) | Helicóptero armado com tripulação pelo orçamento | SEQ-02-T10 a SEQ-02-T13 | E1; S18; portão do `PHYSICS`; `fase-4/E2b` se o piloto for o `AER` |
| E6 | [`E6-teste-integrado.md`](E6-teste-integrado.md) | Sessões livres, quadros, custo, RNF-05 | F41-E6-T1 a F41-E6-T5 | Fase 4 aprovada |

**Por que esta ordem.**
- Os dois apoios sem risco de engine (drone e caixa) vêm primeiro.
- A barragem depende da S16, a prova de risco mais alto.
- O mapa espera a S6.
- O helicóptero espera dois portões e fica por último. Com a E5 bloqueada, a fase pode fechar com ela registrada como "esperando o portão do `PHYSICS`", e o 10º abate segue a `QT-52`.

**Dependências moles.**

| Peça | Usada em | Sem ela |
|---|---|---|
| `MRK` (Fase 3 E3) | E2 drone | O drone só passa conhecimento aos aliados (`KnowledgeFor`), sem marca na tela; log `Drone: no MRK, knowledge only` |
| `WND.RefillKit` (Fase 3 E4) | E2 caixa | A caixa não recarrega o kit |
| `AMO` (Fase 3 E2) | E2 caixa | A caixa é um arsenal normal: o jogador pega pelo inventário |
| S6 (Fase 1.2) | E4 | Só mira |
| `ARC_FrontMap` (Fase 4 E4) | E3 área no mapa | A área não aparece no mapa (registrar) |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (provas) S16, S17, S18 | SEQ-02-T0a, T0b, T0c | E0 | `[ARC][PRB] S16 PASS mode=...`, `S17 ...`, `S18 ...` |
| RNF-05 (`SEQ`) | CORE-T27 | E1, E6 | `Module initialized: SEQ`; preset `RNF05-sem-seq` |
| SEQ-01 | SEQ-01-T1 a SEQ-01-T4 | E1 | `[ARC][SEQ] Streak count=... best=...`; `Unlocked type=... at=...`; `Streak reset reason=...` |
| `D-118` (crédito) | CORE-T29 | E1 | `[ARC][CORE] Kill credited: reason=SUPPORT ... factor=0.5` |
| SEQ-03 | SEQ-03-T1 a SEQ-03-T6 | E1, E4 | `[ARC][SEQ] Call type=... via=AIM|MAP|SELF dist=...`; `Call refused reason=...` |
| REQ-02 (Apoios) | REQ-02-T9, REQ-02-T10 | E1 | `[ARC][REQ] Purchase item=support.DRONE ...` |
| SEQ-02 drone | SEQ-02-T1 a T3 | E2 | `[ARC][SEQ] Drone start ... marked=...`; `[ARC][MRK] Mark ... source=SUPPORT` |
| SEQ-02 suprimentos | SEQ-02-T4 a T6 | E2 | `[ARC][SEQ] Supply landed mode=... after=...s` |
| SEQ-02 barragem | SEQ-02-T7 a T9 | E3 | `[ARC][SEQ] Barrage start ...`; `Barrage shell n=... mode=...` |
| SEQ-02 helicóptero | SEQ-02-T10 a T13 | E5 | `[ARC][SEQ] Gunship spawned pilot=AI|AER ...`; `Gunship ended reason=...` |
| §1.4 | SEQ-01-T4, SEQ-02-T3 | E1, E2 | nenhuma linha `[ARC][NOTIFY]` de sequência por abate; marcas do drone sem `Expired` antes do fim |

## 5. Padrões de gosto em uso (questões da fase)

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-49` | Ritmo: aviso de liberação; intervalo da barragem; confirmação perto de você | 5 s sem som; 1,5 s; confirmar abaixo de 100 m | `seq.notifyUnlockSec = 5`; `seq.barrageIntervalSec = 1.5`; `seq.confirmWithinM = 100` | E1, E3 |
| `QT-50` | Caixa cai do céu ou aparece com fumaça | Cai, se a S17 aprovar; senão, fumaça | `seq.supplyMode = "DROP"` (`"GROUND_SMOKE"`) | E2 |
| `QT-51` | Pedir pilotando? "No meu local" para quais? | Não do piloto; drone e suprimentos | `seq.allowFromPilotSeat = false`; `seq.selfTargetTypes = "DRONE,SUPPLY"` | E1 |
| `QT-52` | 10º abate antes do helicóptero existir | Nada; o item não aparece | `seq.tier10Fallback = "NONE"` (`"BARRAGE"`) | E1 |

Os preços dos apoios (`req.price.drone`, `supply`, `barrage`, `gunship`) seguem a `QT-46` da Fase 4.

## 6. Configuração da fase (nomes e padrões que valem, relatório §5)

```
modules:   seq=true
logging:   seq=""
req.price: drone=400, supply=300, barrage=800, gunship=2500
seq:       thresholds=[3,5,7,10], repeatAfterMax=true, killRewardFactor=0.5, notifyUnlockSec=5,
           aimMaxRange=1500, allowFromPilotSeat=false, selfTargetTypes="DRONE,SUPPLY",
           droneDurationSec=45, droneRadiusM=300, droneScanSec=5,
           barrageMode="LAUNCH", barrageShells=8, barrageSpreadM=40, barrageDelaySec=10,
           barrageIntervalSec=1.5, barrageDropHeightM=250, confirmWithinM=100,
           supplyMode="DROP", supplyMaxSec=20, supplyLifetimeSec=300, supplyRefillRadiusM=5,
           gunshipDurationSec=90, gunshipOrbitRadiusM=300, gunshipAltitudeM=150, gunshipDoorGunners=2,
           gunshipPilot="AUTO", tier10Fallback="NONE", summarySec=60
mark:      supportMaxActive=12
debugging: seqProbe=""
```

As faixas estão na E1 (CORE-T27). `thresholds` segue a ordem de `ARC_ESupport` (drone, barragem, suprimentos, helicóptero), que é a da tabela SEQ-01 da especificação. **`ARC_Assists`: nenhuma chave nova.**

## 7. Mapa de teclas da fase

Nenhuma tecla nova. Na roda T:

| Onde | Entrada | Quando |
|---|---|---|
| Menu `MAIN` e roda só de apoio | "Apoios" (submenu novo `ARC_EWheelMenu.SUPPORT`) | `SEQ` ligado |
| Submenu "Apoios" | Drone, Barragem, Suprimentos, Helicóptero (só se existir) | Sempre; o não guardado aparece com "—" e recusa |
| Submenu "Apoios" | Espaço = "no meu local" | Para os tipos de `seq.selfTargetTypes` |

## 8. Critério de saída da Fase 4.1

1. E0–E6 prontas pela definição de pronto revista. A E4 e a E5 estão prontas ou registradas como "esperando a S6" e "esperando o portão do `PHYSICS`".
2. Critérios de aceite de SEQ-01, SEQ-02 (o helicóptero só com a E5) e SEQ-03 (o mapa só com a E4), e da categoria "Apoios" da REQ-02, verificados pelo log e sem objeção do usuário.
3. Sessões livres de 30 min em Everon e em Arland sem erro de script do mod; `costMs` do `SEQ` dentro do orçamento da E6.
4. Preset `RNF05-sem-seq` sem erro.
5. Fase 4 aprovada antes da E6 e do merge (`D-102`).
6. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o resultado da E0 da 4.1; respostas às `QT-49` a `QT-52` registradas.
