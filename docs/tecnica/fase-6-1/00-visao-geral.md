# Fase 6.1 — Eventos, modos com eventos e inserção (marco M6, segunda parte)

> **Requisitos:** ATM-03 (eventos aleatórios), PRG-02 nos modos sobrevivência em ondas e caça ao oficial, e AER-11 (inserção por helicóptero). O resto do marco M6 (música, rádio, perfil, dificuldade, livre e conquista) é da Fase 6 ([`../fase-6/00-visao-geral.md`](../fase-6/00-visao-geral.md)).
>
> **Resultado jogável:** cinco minutos depois do começo, o QG fala no rádio: "Comboio inimigo saindo de Montignac rumo a Lamentin." Uma seta aparece no mapa sobre a estrada. O jogador monta uma emboscada; o comboio para de andar. Quarenta segundos depois de tudo quieto: "+1.500 PR · Comboio interrompido". Quatro minutos depois: "Artilharia inimiga chegando em Morton, 10 segundos!", e granadas caem num setor aliado longe dele. Mais tarde, um atirador de elite começa a atirar de um morro; só depois do primeiro tiro a área aparece no mapa. Para cruzar o mapa, o jogador abre o F6, pede "Inserção por helicóptero", embarca com o esquadrão, marca o destino no mapa e desce em menos de 5 s num ponto livre perto dele. Em outra partida ele escolhe "Sobrevivência" na F10: defende um setor só contra ondas cada vez maiores, e a tela final mostra "Ondas: 7 (recorde 9)".
> **Estado:** detalhada em 14/12/2026 a partir da sabatina 9 ([`../18-sabatina-9-2026-12-14.md`](../18-sabatina-9-2026-12-14.md)), junto com a Fase 6. Decisões `D-152` a `D-158` (e as comuns `D-139` a `D-145`, `D-162`), riscos `R-119`, `R-124` a `R-129` e questões `QT-71` a `QT-73`, todos em `02-decisoes-riscos-questoes.md`. **Onde um parecer e o relatório divergirem, vale o relatório.**
> **Pré-requisito (`D-139`, quinta exceção ao portão das fases, segunda parte):**
> - O trabalho fica no ramo `fase-6-1`, criado do `fase-6`.
> - A **E0 roda já**, depois da `fase-6/E0` (estende a mesma sonda `ARC_MetaProbe`). S29, S31 e S32 rodam sozinhas pelo `tools/fumaca.sh`; a S30 é só leitura estática. A S31 usa o resultado da S18 (`fase-4-1/E0`) se ele já estiver registrado.
> - A **E1 a E5 só começam com `fase-6/E4` e `fase-6/E6` no código e compilando**: os eventos falam pela fila do rádio (`ARC_RadioQueue`) e os modos novos entram na lista de modos do `ARC_MatchRules` (`WaveIntervalFactor`, `AvailableModes`).
> - A **E6 (inserção) só com `fase-4-1/E5`, `fase-5/E1` e `fase-6/E1` no código**, e com um piloto possível: S31 aprovada (piloto de IA) **ou** o portão do `PHYSICS` aprovado pela `fase-2/E0` e a `fase-2-1/E6` no código (piloto `AER`). Sem nenhum dos dois, a E6 fica registrada como "bloqueada: sem piloto" e o resto da fase vale.
> - O **teste integrado (E7) só corre com a Fase 6 aprovada**; a parte da AER-11 só com as Fases 4.1 e 5 aprovadas. O **merge no `master`** segue a cadeia de ramos: só depois do merge da Fase 6.

---

## 0. Como esta fase é implementada (processo assíncrono, `D-87`)

Valem as seis regras da [`../fase-4/00-visao-geral.md`](../fase-4/00-visao-geral.md) §0, com uma diferença:
- nenhuma decisão de arquitetura na implementação;
- gosto ao usuário, com padrão;
- provas no começo;
- aceite pelo log. **Diferença:** eventos são raros numa sessão livre de 10 min (`R-124`). O agente pede, na nota de entrega, uma sessão com o preset `F61-eventos` (primeiro evento aos 30 s, depois a cada 60 s) e, para um evento que não saiu, com `debugging.forceEvent = "<TIPO>"`;
- nota de entrega;
- definição de pronto revista.

### 0.1 A sessão de trabalho do implementador

A mesma da Fase 6 (§0.1 de lá), com três diferenças:

1. **Ramo.** No começo da sessão: `git checkout fase-6-1` e `git merge fase-6`. O merge corre só nesse sentido.
2. **Portão.** Para a E1 a E5: `grep -rn "class ARC_RadioQueue\|WaveIntervalFactor" ArcadeSkirmish/scripts` (as duas precisam aparecer). Para a E6: `grep -rn "class ARC_SupportGunship\|class ARC_AircraftRegistry\|class ARC_MatchRules" ArcadeSkirmish/scripts` (as três), mais o piloto: `S31_PASSED = true` no `Core/ARC_Resources.c` (registro da E0) ou `flight.autopilotActuator = "PHYSICS"` aprovado e `grep -rn "StartFlyTo" ArcadeSkirmish/scripts`. Se faltar alguma peça, faça só o que o portão permite e registre.
3. **Commit.** Com os IDs das tarefas (`ATM-03-T3: ...`, `AER-11-T4: ...`).

**Perfil de teste.** Como na Fase 6: todo preset grava `profile.file = "profile-test.json"`; confira a data do `profile.json` real antes e depois (`R-117`).

### 0.2 Ferramentas que a fase acrescenta

| Ferramenta | Onde nasce | Para quê |
|---|---|---|
| `[ARC][EVT] Summary` e `[ARC][INS] Summary` por minuto, com `costMs` | E1, E6 | Contar eventos (começados, cumpridos, falhados, pulados), inserções e custo |
| `EVT` e `INS` na seção "== Resumo por módulo" do `tools/log.sh` | E1, E6 | Mostrar o último `Summary` |
| Chave de depuração `debugging.forceEvent` (`""`, ou um tipo) | E1 | Forçar o tipo do próximo evento numa sessão curta |
| Preset `tools/testes/F61-E0` (`debugging.metaProbe = "S29,S30,S31,S32"`) | E0 | Provas sem o usuário, pelo `fumaca.sh` |
| Preset `tools/testes/F61-eventos` (`events.firstSec = 30`, `intervalSec = 60`) | E1 | Ver vários eventos numa sessão curta (`R-124`) |
| Presets `tools/testes/F61-sobrevivencia` e `F61-oficial` | E5 | Começar direto no modo, com área pequena |
| Preset `tools/testes/F61-insercao` (`insertion.cooldownSec = 30`) | E6 | Pedir várias inserções numa sessão |
| Presets `tools/testes/RNF05-sem-evt`, `RNF05-sem-ins` | E1, E6 | RNF-05 |

## 1. O que o jogador vê na Fase 6.1 (fluxo completo)

1. **Eventos.** Só na escaramuça em andamento, nunca depois de decidida nem com o jogador na tela de troca. O primeiro aos 5 min; depois, no mínimo 4 min entre o começo de um e o do seguinte, um por vez, sem repetir o último tipo. Todo evento é anunciado pelo rádio (voz do "QG" ou bipe, e a linha no canto) e marcado no mapa com um ícone fixo, arredondado a 50 m, que não segue o alvo. O atirador de elite é a exceção: a área só aparece depois do primeiro tiro (`QT-71`).
2. **Comboio inimigo.** 2 a 4 veículos inimigos atravessam a área por estrada. Se todos ficarem parados ou destruídos e o jogador tiver contribuído: "+1.500 PR · Comboio interrompido", pelo menos 40 s depois do último abate creditado e com tudo quieto. Se o comboio sair da área: "Comboio escapou".
3. **Bombardeio.** "Artilharia inimiga chegando em <setor>, 10 segundos!" e granadas caem num setor aliado a mais de 150 m do jogador. Sem recompensa.
4. **Helicóptero aliado abatido.** Um destroço e dois tripulantes (caídos, com ferimentos ligados). O jogador os socorre e os leva até um setor aliado; quando ele está a até 50 m, eles o seguem. Um tripulante vivo no setor: "+2.000 PR · Tripulação resgatada".
5. **Atirador de elite.** "Atirador de elite na área." Nada no mapa até o primeiro tiro; depois, a área por 2 min. Eliminado: "+750 PR · Atirador fora de combate", pelo menos 40 s depois e com tudo quieto.
6. **Contra-ataque.** Pouco depois de o jogador capturar um setor, ondas extras vão contra ele. Se o setor resistir 3 min: "+1.000 PR · Setor resistiu".
7. **Sobrevivência** (F10, com `FRT`). Um setor só, o do surgimento aliado. Ondas inimigas cada vez maiores até o teto de IA, depois só mais frequentes. Perde quando o setor cai. A tela final mostra as ondas resistidas e o recorde (`QT-72`).
8. **Caça ao oficial** (F10). Um oficial inimigo com escolta se esconde num setor. Um círculo no mapa marca a área de busca; ele encolhe com o tempo e com cada documento achado perto da escolta. Eliminado o oficial, 40 s depois: "Inteligência confirma: alvo fora de combate" e a vitória (`QT-72`).
9. **Inserção** (F6, "Apoios"). Com o jogador num setor aliado e sem inimigo a 200 m: um helicóptero de transporte aliado pousa perto dele. Ele e o esquadrão embarcam; ele marca o destino no mapa (clique, com a S6; senão o marcador dele). O helicóptero evita setores inimigos, avisa se a zona de pouso estiver sob fogo, pousa no ponto livre mais perto do destino e espera o jogador sair (até 30 s). Grátis, recarga de 180 s, uma por vez (`QT-73`).

**Fora da Fase 6.1** (não implementar):
- mudança de clima como evento (não está na ATM-03, `D-154`);
- descida por corda (só se a S30 achar animação e ação no conteúdo; mesmo assim vira refinação nova, relatório §8);
- "capturar" e "interrogar" o oficial (`D-152`): só eliminação e documentos;
- qualquer aviso imediato ligado a abate (`D-144`): o fim dos eventos ligados a abate espera 40 s e "sem ameaça";
- piloto de IA na aeronave do jogador (`D-113`); a inserção é aeronave de apoio, nunca do jogador enquanto o apoio dura;
- `modded` novo (`D-142`), tecla nova (`D-157`).

## 2. Princípios técnicos da fase

1. **Dois módulos novos no `ARC_Core`** (`D-141`): `EVT` (`ARC_RandomEventModule`, pasta `Events/`, tick 1 s, dependência dura do `ESC`) e `INS` (`ARC_InsertionModule`, pasta `Insertion/`, tick 0,5 s, dependência dura do `ESC`). Ordem: `..., MSN, ATM, EVT, INS`. Desligar qualquer um não gera erro.
2. **Um evento novo (`D-143`, `D-133`):** `m_OnRandomEventChanged(id, type, state)`, escritor único `EVT`, com os enums no `Core/ARC_Events.c` (molde da `fase-5-1/E1`). O `REQ` assina e paga `EVENT` (o `Earn` é `protected`, `D-108`).
3. **Teto (`D-34`, `D-153`):** esquadrões inimigos dos eventos pela porta nova `ARC_DirectorModule.SpawnOwnedSquad(...)`, modo `DIRECTOR` (contam no equilíbrio); atirador e tripulação abatida (1 e 2 soldados) pelo modo `CREW` com reserva `EVT`; a tripulação da inserção pelo `CREW` com reserva `INS`. Sem vaga: evento pulado, inserção recusada sem gastar a recarga.
4. **Planejador intocado (`D-154`):** os esquadrões dos eventos ficam fora do planejador (`m_sOwner = "EVT"`, molde do `m_bPlayerFollower` da `D-112`); a garantia de contato do diretor não muda.
5. **Um escritor de dono de setor (`D-108`):** a sobrevivência usa a presença do `FRT` num setor só; nada fora do `FRT` escreve dono.
6. **Sem `if (mode == ...)` espalhado (`D-152`):** os modos novos acrescentam campos ao `ARC_MatchRules` (`m_iEventMask`, `m_bInsertionAllowed`, `m_bFrontDecides`, `m_sDefendedSectorId`, `m_bWaveMode`, `m_bOfficerHunt`); os módulos leem os campos.
7. **§1.4 (`D-144`, `D-162`):** comboio, atirador e oficial terminam ≥ `events.confirmDelaySec` (40 s) depois do último crédito ligado a eles **e** depois de "sem ameaça" (nenhum aliado viu inimigo a até 150 m do ponto do evento por 20 s, molde da `D-137`). Marcadores arredondados e fixos; nenhum some na morte do alvo.
8. **Aeronave de apoio (`D-155`):** a da inserção usa `ARC_SupportHeli` (roteiro `INSERT`, `D-156`); nunca entra no registro da Fase 5 (`ExcludeSupport`); com piloto `AER`, a sessão destacada da `fase-4/E2b` voa, o jogador é passageiro e nenhuma tecla de voo age nela (`ARC_FlightModule.IsDetachedOn`).
9. **Mensagens de rádio pelo `ARC_Radio`, textos pelo `ARC_Loc`, logs pelo `ARC_Log`** (`[ARC][EVT]`, `[ARC][INS]`, `[ARC][REQ]`, `[ARC][ESC]`; na E0, `[ARC][PRB]`).
10. **Desempenho:** `EVT` ≤ 0,05 ms por tick; traçados só pelo orçamento do diretor (`01` §13) e só ao escolher o ponto do atirador; `INS` ≤ 0,05 ms por tick, mais a destacada do `AER` dentro dos 0,3 ms da `D-47`.
11. **Enforce:** as regras da `00` §7.1.

## 3. Etapas

Execute **na ordem**. Cada etapa termina compilando, desligável e jogável.

| Etapa | Arquivo | Conteúdo | Tarefas | Portão |
|---|---|---|---|---|
| E0 | [`E0-provas-tecnicas.md`](E0-provas-tecnicas.md) | S29 (estradas), S30 (corda), S31 (pouso da IA), S32 (destroço) na `ARC_MetaProbe` | ATM-03-T0a, AER-11-T0a, AER-11-T0b, ATM-03-T0b | `fase-6/E0` (já) |
| E1 | [`E1-base-dos-eventos.md`](E1-base-dos-eventos.md) | `EVT`; configuração; evento; `EVENT` no `REQ`; `SpawnOwnedSquad`; catálogo com atirador e oficial; `ARC_EventMap`; agenda; modo × módulos | CORE-T41 a CORE-T43, ATM-03-T1 | `fase-6/E4`, `fase-6/E6` no código |
| E2 | [`E2-contra-ataque-e-bombardeio.md`](E2-contra-ataque-e-bombardeio.md) | Contra-ataque e bombardeio | ATM-03-T2, ATM-03-T3 | E1; bombardeio só com a S16 (`fase-4-1/E0`) |
| E3 | [`E3-comboio-e-atirador.md`](E3-comboio-e-atirador.md) | Comboio e atirador de elite | ATM-03-T4, ATM-03-T5 | E1; S29 |
| E4 | [`E4-helicoptero-abatido.md`](E4-helicoptero-abatido.md) | Helicóptero aliado abatido e resgate | ATM-03-T6 | E1; S32 |
| E5 | [`E5-sobrevivencia-e-caca-ao-oficial.md`](E5-sobrevivencia-e-caca-ao-oficial.md) | PRG-02 sobrevivência e caça ao oficial | PRG-02-T5 a PRG-02-T8 | E1 |
| E6 | [`E6-insercao-por-helicoptero.md`](E6-insercao-por-helicoptero.md) | AER-11 | CORE-T44, AER-11-T1 a AER-11-T6 | `fase-4-1/E5`, `fase-5/E1`, `fase-6/E1` no código; S31 ou portão do `PHYSICS` + `fase-2-1/E6` |
| E7 | [`E7-teste-integrado.md`](E7-teste-integrado.md) | Sessões longas, quadros, custo, RNF-05, §1.4 | F61-E7-T1 a F61-E7-T5 | Fase 6 aprovada; AER-11 só com Fases 4.1 e 5 aprovadas |

**Por que esta ordem.**
- A base vem antes porque cria o módulo, o evento, a porta do diretor e o mapa: cada evento é uma classe pequena sobre ela.
- Contra-ataque e bombardeio primeiro: usam peças já provadas (onda dirigida da ESC-05; barragem da `fase-4-1/E3`).
- Comboio e atirador esperam a S29 e o traçado do orçamento; o helicóptero abatido espera a S32.
- Os modos vêm depois dos eventos porque a tabela modo × módulos filtra os eventos.
- A inserção é a última antes do teste: tem o portão mais pesado e pode ficar bloqueada sem travar o resto.

**Dependências moles.**

| Peça | Usada em | Sem ela |
|---|---|---|
| `FRT` ligado | E2 (contra-ataque, setor do bombardeio), E4 (setor de chegada), E5 (sobrevivência), E6 (setor aliado, rota) | Contra-ataque fora da lista; bombardeio no ponto de surgimento aliado a mais de 150 m do jogador; chegada no ponto de surgimento; sobrevivência fora da F10; inserção pedida em qualquer lugar a até 300 m do surgimento aliado; rota em linha reta |
| `REQ` ligado | E1 (pagamento), E6 (pedido pelo F6) | Eventos sem recompensa (`Event done ... paid=0 why=req_off`); inserção indisponível (`why=no_req`) |
| `WND` ligado | E4 (tripulação caída) | Tripulação em pé, ferida pelo vanilla |
| `ATM` ligado | todos (voz e fila) | Rádio em texto pelo repasse do `ARC_Radio` |
| `ART` (prefab de granada do morteiro) e S16 | E2 (bombardeio) | Bombardeio fora da lista (`why=no_shell`) |
| `ARC_MapPick` (S6) | E6 (destino por clique) | Destino = marcador do jogador |
| `AER` ligado | E6 com piloto `AER` | Piloto `AER` indisponível (`why=no_pilot` se a IA também não serve) |

## 4. Matriz de rastreabilidade

| Requisito | Tarefas | Etapa | Evidência principal no log |
|---|---|---|---|
| (provas) S29–S32 | ATM-03-T0a, AER-11-T0a, AER-11-T0b, ATM-03-T0b | E0 | `[ARC][PRB] S29 ...` … `S32 ...` |
| RNF-05 (`EVT`, `INS`) | CORE-T43, CORE-T44 | E1, E6, E7 | `Module initialized: EVT`; presets `RNF05-sem-*` |
| ATM-03 (agenda, anúncio, mapa) | CORE-T41, CORE-T42, ATM-03-T1 | E1 | `Event start id= type=`; `Event marker` |
| ATM-03 (cinco eventos) | ATM-03-T2 a ATM-03-T6 | E2–E4 | `Event done/ended/failed type=`; `[ARC][REQ] Earn reason=EVENT` |
| PRG-02 (sobrevivência, caça) | PRG-02-T5 a PRG-02-T8 | E5 | `Survival wave n=`; `Officer area r=`; `Decided` |
| AER-11 | AER-11-T1 a AER-11-T6 | E6 | `Insertion requested`; `Insertion landed`; `Insertion ended reason=` |
| §1.4 | ATM-03-T4, ATM-03-T5, PRG-02-T8 | E3, E5, E7 | ≥ 40 s entre o último `Kill credited` ligado ao evento e o `Event done` |

## 5. Padrões de gosto em uso (questões da fase)

| Questão | Pergunta (resumo) | Padrão em uso | Onde trocar | Etapa |
|---|---|---|---|---|
| `QT-71` | Eventos: quais, frequência, recompensas, bombardeio | Os cinco; primeiro aos 5 min, depois a cada 4 min; 1.500, 2.000, 750, 1.000 PR, pagos 40 s depois quando dependem de abate; bombardeio num setor aliado a mais de 150 m de você, aviso de 10 s | `events.*`, `req.event*` | E1–E4 |
| `QT-72` | Sobrevivência e caça ao oficial | Sobrevivência: ondas crescem até o teto, depois só aceleram; perde se o setor cair; recorde no perfil. Caça: área encolhe com o tempo e com 3 documentos; vitória por eliminação confirmada 40 s depois | `modes.survival.*`, `modes.officer.*` | E5 |
| `QT-73` | Inserção: pedido, destino, desembarque | F6, grátis, recarga de 180 s, uma por vez; clique no mapa (S6), senão o marcador; pouso rápido de até 5 s; espera você sair até 30 s | `insertion.*` | E6 |

## 6. Configuração da fase (nomes e padrões que valem, relatório §5)

```
modules:    evt=true, ins=true
logging:    evt="", ins=""
modes:      survival { firstWaveSec=60, waveGapSec=90, gapShrink=0.9, minGapSec=30 },
            officer  { startRadiusM=600, minRadiusM=150, clueShrink=0.25, timeShrinkPerMin=0.05,
                       clues=3, timeLimitMin=0 }
events:     intervalSec=240, firstSec=300, weights="1,1,1,1,1", convoy=true, bombardment=true,
            heliDown=true, sniper=true, counterattack=true, confirmDelaySec=40, sniperMarkerSec=120,
            counterHoldSec=180, bombardWarnSec=10, bombardMinPlayerM=150, escortRangeM=50,
            markerSnapM=50, eventMaxMin=8, summarySec=60
req:        eventConvoy=1500, eventHeliDown=2000, eventSniper=750, eventCounterattack=1000
insertion:  pilot="AUTO", cost=0, cooldownSec=180, enemyBlockM=200, boardMaxSec=45,
            groundMaxSec=5, waitPlayerMaxSec=30, lzHotM=150, lzSearchM=150, destination="AUTO",
            summarySec=60
debugging:  forceEvent=""
```

`weights` segue a ordem de `ARC_ERandomEvent` (comboio, bombardeio, helicóptero abatido, atirador, contra-ataque), que é a da tabela da ATM-03. As faixas estão na E1 (CORE-T41) e na E6 (CORE-T44).

## 7. Mapa de teclas da fase

Nenhuma tecla nova (`D-157`). A inserção é uma linha da categoria "Apoios" do F6. O destino é um clique no mapa (`ARC_InsertionMap`, camada 9430, molde do `ARC_MapPick`) ou o marcador do jogador. O jogador desce pela tecla vanilla de sair do veículo. No helicóptero de apoio, nenhuma tecla de voo age e o ciclo de assentos (U/Y) fica desligado.

## 8. Critério de saída da Fase 6.1

1. E0–E7 prontas pela definição de pronto revista. A E6 pronta ou registrada como "bloqueada: sem piloto". Cada evento pronto ou registrado como fora (com a prova que reprovou).
2. Critérios de aceite de ATM-03, PRG-02 (sobrevivência e caça) e AER-11 verificados pelo log e sem objeção do usuário.
3. Sessões livres de 30 min em Everon e em Arland sem erro de script do mod; `costMs` de `EVT` e `INS` dentro do orçamento da E7.
4. Presets `RNF05-sem-evt` e `RNF05-sem-ins` sem erro; o `profile.json` real com a mesma data de antes dos presets.
5. §1.4 conferido no registro da E3, da E5 e da E7.
6. Fase 6 aprovada antes da E7 (e Fases 4.1 e 5 para a parte da AER-11); merge no `master` só depois do da Fase 6 (`D-139`).
7. `02-decisoes-riscos-questoes.md` e o apêndice A atualizados com o resultado da E0; respostas às `QT-71` a `QT-73` registradas.
