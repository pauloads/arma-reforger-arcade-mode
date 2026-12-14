# Fase 5.1 — Missões de apoio aéreo (marco M5, segunda parte)

> **Requisitos:** AER-09 (missões de apoio aéreo dinâmicas). O resto das aeronaves (AER-05, AER-06, AER-08, AER-10) é da Fase 5 ([`../fase-5/00-visao-geral.md`](../fase-5/00-visao-geral.md)).
>
> **Resultado jogável:** o jogador decola num helicóptero armado. Um minuto depois: "Esquadrão Bravo pede apoio aéreo: infantaria a 850 m, nordeste. Fumaça vermelha." Um losango aparece no HUD e um ícone no mapa. Ele voa até lá, vê a fumaça vermelha subir perto do inimigo e ataca. O esquadrão para de ver inimigos; meio minuto depois: "+750 PR · Missão cumprida". Se ele não quiser ir, recusa pela roda T ou simplesmente ignora, e o pedido expira em 2 min.
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 8 ([`../16-sabatina-8-2026-12-14.md`](../16-sabatina-8-2026-12-14.md)), junto com a Fase 5. Decisão `D-137` (e as comuns `D-121` a `D-124`, `D-133` a `D-135`, `D-138`), riscos `R-99` e `R-100` e questões `QT-60` a `QT-62`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório.**
> **Pré-requisito (`D-121`, quarta exceção ao portão das fases):**
> - O trabalho fica no ramo `fase-5-1`, criado do `fase-5`.
> - A **E0 roda já**: não há prova nova; ela só lê o resultado da S11 (Fase 3) e da S17b (Fase 4.1) e registra a fumaça disponível.
> - A **E1 em diante só começa com três peças no código**: `fase-5/E1` (registro da aeronave e eventos), `fase-3/E1` (crédito de abate, `m_OnKillCredited`) e `fase-4/E5` (o `REQ`, que paga o motivo `MISSION`).
> - O **teste integrado (E3) só corre com as Fases 5 e 4.1 aprovadas**. O **merge no `master`** segue a cadeia de ramos: só depois do merge da Fase 5.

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

A mesma da Fase 5 (§0.1 de lá), com três diferenças:

1. **Ramo.** No começo da sessão: `git checkout fase-5-1` e `git merge fase-5`. O merge corre só nesse sentido.
2. **Portão.** Para a E1 em diante, confira as três peças: `grep -rn "class ARC_AircraftRegistry\|m_OnKillCredited\|class ARC_RequisitionModule" ArcadeSkirmish/scripts` (as três precisam aparecer; o arquivo e a classe do `REQ` são `Economy/ARC_RequisitionModule.c` e `ARC_RequisitionModule`, nomes da `fase-4/E1` e do `01` §3). Se faltar alguma, faça só a E0 e pare.
3. **Commit.** Com os IDs das tarefas (`AER-09-T4: ...`).

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| `[ARC][MSN] Summary` por minuto, com `costMs` | E1 | Contar pedidos, engajamentos, cumprimentos, falhas, expirações e recusas |
| `MSN` na seção "== Resumo por módulo" do `tools/log.sh` | E1 | Mostrar o último `Summary` |
| Preset `tools/testes/F51-missoes` (`mission.intervalSec = 60`, o mínimo da especificação; `firstDelaySec = 10`) | E1 | Pedidos mais frequentes numa sessão curta (`R-99`) |
| Preset `tools/testes/RNF05-sem-msn` | E1 | RNF-05 |

## 1. O que o jogador vê na Fase 5.1 (fluxo completo)

1. **Quando há pedido.** Só na escaramuça em andamento, com o jogador em qualquer assento de uma aeronave armada, a mais de 5 m do chão. Um pedido por vez. O primeiro sai 60 s depois de decolar armado; depois, no mínimo 90 s entre pedidos e 30 s de silêncio depois do fim de cada missão.
2. **Quem pede.** Um esquadrão aliado do diretor que está em combate (viu inimigo há menos de 20 s), a até 2 km do jogador. Nunca o esquadrão que o jogador comanda nem um esquadrão comprado. Sem combate, sem pedido.
3. **O texto.** "Esquadrão Bravo pede apoio aéreo: infantaria a 850 m, nordeste. Fumaça vermelha." Por 8 s; lembrete curto a cada 30 s enquanto o pedido não for atendido.
4. **O marcador.** Ícone no mapa e losango no HUD na última posição em que o esquadrão viu o inimigo, arredondada a 25 m e atualizada a cada 10 s. O marcador não reage a acerto nem a morte; some só no fim da missão.
5. **A fumaça.** O esquadrão que pediu joga fumaça vermelha no alvo (se a facção tiver fumaça e a peça da Fase 3 existir; senão, pelo plano B da S17b; senão, sem fumaça).
6. **Engajar.** Chegar a até 800 m da posição da missão.
7. **Cumprida.** Quando o esquadrão que pediu fica 30 s sem ver inimigo **e** o jogador contribuiu (abate creditado de alguém do esquadrão-alvo, ou 20 s no ar perto). "+750 PR · Missão cumprida" por 4 s.
8. **Recusar ou ignorar.** A roda T ganha "Recusar pedido de apoio" enquanto houver pedido. Ignorar basta: o pedido expira em 120 s sem engajar. Nenhuma penalidade.
9. **Falha.** O esquadrão que pediu morreu; o jogador saiu da aeronave ou ficou no chão por mais de 30 s; a aeronave foi destruída ou inutilizada; a escaramuça acabou; passaram 5 min depois de engajar; ou não houve contribuição. Aviso curto, sem penalidade.

**Fora da Fase 5.1** (não implementar):
- voz de rádio do pedido (ATM-02, Fase 6): o texto sai pelo `ARC_Notify` (molde da `D-120`);
- missão no F6, estatística de missões (PRG-01, Fase 6): só o evento existe;
- fumaça por morteiro, IA nova, onda ou desvio pedidos ao diretor por causa da missão;
- "aceitar" o pedido (`D-137`: não há; engajar é chegar perto).

## 2. Princípios técnicos da fase

1. **Um módulo novo no `ARC_Core`:** `MSN` (`ARC_AirMissionModule`, pasta `Air/`, tick 1,0 s, registrado depois do `AAA`, dependência dura do `ESC`). `modules.msn = false` não gera erro.
2. **O `AER` não conhece o `MSN`.** O `MSN` lê o `AER` pelo getter estático `ARC_FlightModule.GetPlayerAircraft(out vehicle, out armed, out airborne)` (direção core → global, `01` §5.4).
3. **"Aeronave armada" tem uma fonte só:** `ARC_AerWeapons.HasMountedWeapons` (`D-122`).
4. **Evento com escritor único (`D-133`):** `m_OnAirMissionChanged(id, state, targetType, pos)`, escrito pelo `MSN`. O `REQ` assina e paga `MISSION` em `DONE` (o `Earn` do `REQ` é `protected`, `D-108`).
5. **Teto (`D-34`):** o `MSN` nunca cria IA, nunca pede onda nem desvio, nunca muda o foco do diretor.
6. **§1.4 (`D-111`, `D-137`, `R-100`):** o fim da missão sai por uma regra só, "sem ameaça há 30 s", nunca no quadro de uma explosão; o marcador é arredondado e não reage a morte; nenhum texto de confirmação de abate.
7. **Posição do alvo:** a última vista pelo esquadrão, nunca a posição real lida por script (`D-73`, `D-95`).
8. **Mensagens pelo `ARC_Notify`, textos pelo `ARC_Loc`, logs pelo `ARC_Log`** (`[ARC][MSN]`, `[ARC][REQ]`).
9. **Enforce:** as regras da `00` §7.1.

## 3. Etapas

| Etapa | Arquivo | Conteúdo | Tarefas | Portão |
|---|---|---|---|---|
| E0 | [`E0-conferencia-de-fumaca.md`](E0-conferencia-de-fumaca.md) | Lê a S11 e a S17b; registra a fumaça vermelha disponível por facção | AER-09-T0 | Nenhum |
| E1 | [`E1-pedidos-e-marcacao.md`](E1-pedidos-e-marcacao.md) | `MSN`; configuração; evento; quando pedir; quem pede; alvo; texto; mapa; HUD; expiração; recusa na roda | CORE-T36, AER-09-T1 a AER-09-T5 | `fase-5/E1`, `fase-3/E1`, `fase-4/E5` no código |
| E2 | [`E2-fumaca-cumprimento-e-recompensa.md`](E2-fumaca-cumprimento-e-recompensa.md) | Fumaça; contribuição; cumprimento; falhas; pagamento pelo `REQ` | AER-09-T6 a AER-09-T10, REQ-01-T7 | E1 |
| E3 | [`E3-teste-integrado.md`](E3-teste-integrado.md) | Sessões longas, quadros, custo, RNF-05, §1.4 | F51-E3-T1 a F51-E3-T5 | Fases 5 e 4.1 aprovadas |

**Dependências moles.**

| Peça | Usada em | Sem ela |
|---|---|---|
| `MRK` (`fase-3/E3`) | E1: losango no HUD | Só o mapa; log `[ARC][MSN] Hud marker off: MRK absent` uma vez |
| Fumaça do `BHV` (`fase-3/E6`) | E2 | Plano B: granada colorida criada pelo script (S17b da 4.1); sem S17b aprovada, sem fumaça, log `Smoke off` |
| `AAA` (`fase-5/E5`) | E1: alvo do tipo antiaéreo | Tipo `ANTIAIR` nunca escolhido |
| `ARC_AirMap` (`fase-5/E4`) | E1: ícone no mapa | Criar o `ARC_AirMap` aqui, com o mesmo contrato (camada 9410) |
| `ARC_FlightModule.GetPlayerAircraft` (`fase-5/E5`) | E1 | Escrever aqui, com a mesma assinatura |
| Classificação de veículos da Fase 4 | E1: tipo `VEHICLE` | "Veículo" genérico (qualquer veículo visto) |
| Estado `DECIDED` da escaramuça (Fase 4) | E2: falha | Só o fim da escaramuça |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (conferência) S11, S17b | AER-09-T0 | E0 | registro da E0 |
| RNF-05 (`MSN`) | CORE-T36 | E1, E3 | `Module initialized: MSN`; preset `RNF05-sem-msn` |
| AER-09 (pedido, alvo, marcador, recusa) | AER-09-T1 a AER-09-T5 | E1 | `Mission requested`; `Marker`; `Mission expired`; `Mission refused` |
| AER-09 (fumaça, cumprimento, recompensa) | AER-09-T6 a AER-09-T10, REQ-01-T7 | E2 | `Smoke by=`; `Mission done`; `[ARC][REQ] Earn reason=MISSION` |
| §1.4 | AER-09-T8, F51-E3-T4 | E2, E3 | ≥ 30 s entre o último crédito de abate no alvo e o `Mission done` |

## 5. Padrões de gosto em uso (questões da fase)

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-60` | Tipos de alvo, frequência e texto do pedido | Infantaria, veículo e antiaéreo; 90 s entre pedidos, o primeiro 60 s depois de decolar armado; texto com esquadrão, tipo, distância, direção e cor da fumaça; lembrete a cada 30 s | `mission.targetTypes`, `intervalSec`, `firstDelaySec`, `notifyDurationSec`, `reminderSec` | E1 |
| `QT-61` | Fumaça e marcador | Fumaça vermelha no alvo; mapa e losango no HUD | `mission.smokeColor`, `smokeOn`, `hudMarker` | E1, E2 |
| `QT-62` | Aviso de missão cumprida | "+750 PR · Missão cumprida" por 4 s, só quando o esquadrão confirma "sem ameaça" | `mission.notifyDone`, `req.mission` | E2 |

## 6. Configuração da fase (relatório §5)

```
modules:  msn=true
logging:  msn=""
mission:  intervalSec=90, firstDelaySec=60, cooldownAfterEndSec=30, expireSec=120, maxDurationSec=300,
          maxRangeM=2000, contactAgeSec=20, clearSec=30, contributeRangeM=800, contributeSec=20,
          groundedFailSec=30, markerSnapM=25, targetTypes="INFANTRY,VEHICLE,ANTIAIR",
          smokeColor="RED", smokeOn="TARGET" ("SELF"), hudMarker=true, notifyDurationSec=8, reminderSec=30,
          notifyDone=true, summarySec=60
req:      mission=750
```

As faixas estão na E1 (CORE-T36).

## 7. Mapa de teclas da fase

Nenhuma tecla nova. A roda T ganha a entrada "Recusar pedido de apoio" só com pedido ativo (`D-137`), pelo mesmo caminho do submenu "Apoios" da 4.1 (`D-119`). No assento do piloto com sessão de voo a roda não abre: ali, ignorar basta.

## 8. Critério de saída da Fase 5.1

1. E0–E3 prontas pela definição de pronto revista.
2. Critério de aceite da AER-09 verificado pelo log e sem objeção do usuário.
3. Sessões livres de 30 min em Everon e em Arland sem erro de script do mod; `costMs` do `MSN` dentro do orçamento da E3.
4. Preset `RNF05-sem-msn` sem erro.
5. §1.4 conferido no registro da E2 e da E3.
6. Fases 5 e 4.1 aprovadas antes da E3; merge no `master` só depois do da Fase 5 (`D-121`).
7. `02-decisoes-riscos-questoes.md` atualizado: `R-99` e `R-100` fechados ou reabertos; respostas às `QT-60` a `QT-62`.
