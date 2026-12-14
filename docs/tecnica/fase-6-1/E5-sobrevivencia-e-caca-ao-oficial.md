# E5 — Sobrevivência em ondas e caça ao oficial

> **Objetivo:** dois modos novos na F10. **Sobrevivência:** um setor só (o do surgimento aliado), ondas inimigas cada vez maiores até o teto de IA e depois mais frequentes; perde quando o setor cai; a tela final mostra "Ondas: 7 (recorde 9)". **Caça ao oficial:** um oficial inimigo com escolta se esconde num setor; um círculo no mapa encolhe com o tempo e com cada documento achado; eliminado o oficial, 40 s depois, "Inteligência confirma: alvo fora de combate" e a vitória.
> **Requisitos:** PRG-02 (sobrevivência em ondas, caça ao oficial). Tarefas PRG-02-T5 a PRG-02-T8.
> **Decisões:** `D-152` (sem "capturar" nem "interrogar"), `D-108`, `D-144`, `D-154`, `D-162`, `D-34`. **Riscos:** `R-119`, `R-123`.
> **Depende de:** E1 (as regras por modo, a porta do diretor, o mapa, a confirmação). **Mole:** `FRT` (sem ele, a sobrevivência não aparece na F10); E2 (contra-ataque e bombardeio dentro da sobrevivência); E0 (documento achado pela S32a).
> **Ramo:** `fase-6-1`.
> **Saída:**
> ```
> [ARC][CORE] Match rules mode=SURVIVAL|OFFICER ... events=<lista> insertion=<0|1> frontDecides=0
> [ARC][EVT] Survival start sector=<nome> firstWave=<s>
> [ARC][EVT] Survival wave n=<k> squads=<pedidos>/<criados> capped=<0|1> gap=<s>
> [ARC][EVT] Survival lost waves=<k> best=<k>
> [ARC][EVT] Officer start sector=<nome> escort=<n> radius=<m> clues=<n>
> [ARC][EVT] Officer area r=<m> reason=time|clue center=<x,z>
> [ARC][EVT] Officer confirming dead=<s> noThreat=<s>
> [ARC][EVT] Officer spawn retry why=no_budget|no_sector
> [ARC][EVT] Decided winner=<f> reason=survival_lost|officer_dead|officer_escaped
> [ARC][CORE] Mode unavailable mode=SURVIVAL|OFFICER why=frt_off|evt_off
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-72` | Sobrevivência: primeira onda aos 60 s, 90 s entre ondas; cada onda tem um esquadrão a mais até o teto recusar; depois, cada intervalo é 10% menor, até 30 s; perde se o setor cair; recorde no perfil. Caça: círculo de 600 m que encolhe 5% por minuto até 150 m e 25% por documento (3 documentos); vitória 40 s depois da eliminação; sem limite de tempo | `modes.survival.*`, `modes.officer.*`, `events.confirmDelaySec` |

## Regras que valem nesta etapa

- **Sem `if (mode == ...)` (`D-152`).** Os módulos leem os campos do `ARC_MatchRules`: `m_bWaveMode`, `m_sDefendedSectorId`, `m_bOfficerHunt`, `m_bFrontDecides`, `m_iEventMask`, `m_bInsertionAllowed`, `m_bCounterOffensiveAllowed`. Conferência: `grep -rn "SURVIVAL\|OFFICER" ArcadeSkirmish/scripts` só acha `Core/ARC_MatchRules.c`, `UI/ARC_SetupPage.c` e o `Validate` do `ARC_Settings`.
- **Um escritor de dono (`D-108`).** Na sobrevivência, o setor defendido muda de dono só pela presença do `FRT`.
- **Quem decide.** A `fase-4/E4` diz que só o `FRT` chama `core.SetDecided`. Com `!m_bFrontDecides`, o `FRT` não chama, e o `EVT` passa a ser o único que chama, pelo `ARC_SurvivalRules` ou pelo `ARC_OfficerHunt`, com o log próprio `[ARC][EVT] Decided winner=<f> reason=<r>`. Continua havendo um só que decide em cada partida; o comentário de `SetDecided` no `Core/ARC_Core.c` muda para "o `FRT` ou, com `!m_bFrontDecides`, o `EVT`" (relatório §7).
- **Teto (`D-34`).** As ondas e a escolta pela porta `SpawnOwnedSquad` com `DIRECTOR`; a onda que não cabe inteira sai com o que couber.
- **§1.4 (`D-144`).** A vitória da caça sai pela regra de confirmação da E1 (40 s e "sem ameaça"). O placar da sobrevivência são ondas, não abates.
- **Nada de "capturar" nem "interrogar" (`D-152`).** Desvio da PRG-02 registrado (relatório §8).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_MatchRules.c` | `SURVIVAL` e `OFFICER` em `AvailableModes` e no `Build` (PRG-02-T5) |
| `UI/ARC_SetupPage.c` | Os dois modos na lista, com dicas (PRG-02-T5) |
| `Events/ARC_SurvivalRules.c` | **Novo.** Ondas e derrota (PRG-02-T6) |
| `Events/ARC_OfficerHunt.c` | **Novo.** Oficial, área, documentos e vitória (PRG-02-T7) |
| `Events/ARC_RandomEventModule.c` | Cria e chama um dos dois no tick, pelos campos do `ARC_MatchRules` (PRG-02-T6, T7) |
| `Front/ARC_FrontModule.c` (Fase 4) | Posse inicial e captura só do setor defendido com `m_sDefendedSectorId`; sem `DECIDED` com `!m_bFrontDecides` (PRG-02-T6) |
| `Director/ARC_DirectorModule.c`, `Director/ARC_OrderPlanner.c` | Com `m_bWaveMode`: sem ondas inimigas próprias; ordens dos aliados só de defesa do setor defendido (PRG-02-T6) |
| `Progress/ARC_ProgressModule.c`, `Progress/ARC_SessionStats.c` | `survivalWaves`, `officerWin`, `eventsDone` no buffer (PRG-02-T8) |
| `UI/ARC_ResultPage.c` (Fase 4) | Linha "Ondas: n (recorde m)" (PRG-02-T8) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F61-sobrevivencia/`, `F61-oficial/` | **Novos** presets (PRG-02-T8) |

## 2. Tarefas

## PRG-02-T5 — Modos e regras

1. `AvailableModes`: `SURVIVAL` só com `FRT` **e** `EVT` ligados; `OFFICER` só com `EVT` ligado. Pedido indisponível no `Build` → `FREE` com `Warn "Mode unavailable mode=<m> why=frt_off|evt_off"`.
2. `Build` (completa a tabela da E1, CORE-T43):
   - `SURVIVAL`: `m_bWaveMode = true`; `m_sDefendedSectorId` = o setor do ponto de surgimento aliado (lido do `ARC_SectorGrid` depois do `FRT` construir a grade; o `FRT` preenche no `OnSkirmishStart`); `m_iEventMask = BOMBARDMENT | COUNTERATTACK`; `m_bInsertionAllowed = false`; `m_bFrontDecides = false`; `m_bCounterOffensiveAllowed = false`;
   - `OFFICER`: `m_bOfficerHunt = true`; `m_iEventMask` = todos menos `COUNTERATTACK`; `m_bInsertionAllowed = true`; `m_bFrontDecides = false`; `m_bCounterOffensiveAllowed = false`.
3. F10: os dois na lista de modos, com `setup.mode_survival`, `setup.mode_officer` e as dicas.

## PRG-02-T6 — Sobrevivência em ondas

1. **Frente** (`FRT.OnSkirmishStart`, com `m_sDefendedSectorId`): o setor defendido fica com a facção do jogador; todos os outros com a inimiga, por `SetOwner` com `flags = 0` (sem XP, sem fala). Depois, o `FRT` só avalia presença e captura no setor defendido (o mesmo código de presença, num setor só); os outros não mudam. Com `!m_bFrontDecides`, o `FRT` não chama `SetDecided`.
2. **Diretor** (`m_bWaveMode`): o passo de surgimento não cria ondas **inimigas** (as aliadas continuam, dentro do teto e do equilíbrio de hoje); o `ARC_OrderPlanner` dá aos aliados só ordem de defesa do setor defendido e aos inimigos do diretor (se houver) só de ataque a ele.
3. **Ondas** (`ARC_SurvivalRules.Step`, no tick de 1 s do `EVT`):
   - primeira em `Now ≥ início + firstWaveSec`;
   - onda `k` pede `k + 1` esquadrões inimigos de tamanho normal, cada um por `SpawnOwnedSquad("EVT", INFANTRY ou MOTORIZED, inimiga, ponto, tamanho, centro do setor, DIRECTOR)`, com pontos pela onda dirigida da ESC-05 (`FindRingSpawn`, fora da vista, a 400–700 m) e a ordem de ataque ao setor pelo mesmo caminho da E2;
   - se o teto recusar algum (`criados < pedidos`), a onda é `capped`; a partir da primeira `capped`, o tamanho pedido fica igual ao daquela onda e o intervalo encolhe: `gap = max(minGapSec, gapAnterior × gapShrink)`; antes disso, `gap = waveGapSec`;
   - nenhuma criada: a onda espera 10 s e tenta de novo (`Survival wave ... squads=<k+1>/0`), sem contar;
   - a onda `k` conta como resistida quando a onda `k + 1` começa com o setor ainda do jogador. Log `Survival wave n=<k> squads=<p>/<c> capped=<b> gap=<s>`.
4. **Derrota.** `m_OnSectorOwnerChanged` no setor defendido com `newOwner` = inimiga → `core.SetDecided(<facção inimiga>)` pelo `ARC_SurvivalRules`; log `Survival lost waves=<k> best=<recorde>`. Sem vitória: a partida segue até cair ou o jogador recomeçar.
5. **Eventos.** Só bombardeio e contra-ataque (máscara); o contra-ataque mira o setor defendido (E2, `CanStart`).

## PRG-02-T7 — Caça ao oficial

1. **Esconderijo** (`ARC_OfficerHunt.Start`, no primeiro tick depois do `OnSkirmishStart`): um setor a ≥ 800 m do surgimento aliado, de preferência da facção inimiga (com `FRT`); um ponto livre nele. `SpawnOwnedSquad("EVT", OFFICER_ESCORT, inimiga, ponto, squadSizeMax, ponto, DIRECTOR)`; sem vaga, tenta a cada 30 s (`Officer spawn retry`). Ordem de manter posição no ponto. Guarda a entidade do oficial (o primeiro membro).
2. **Área.** Centro = posição do oficial + deslocamento sorteado de até `0,5 × raio`; raio inicial `startRadiusM`; círculo no `ARC_EventMap` (id fixo da caça) e anúncio `evt.officer_start` (`SECTOR`).
   - **tempo:** a cada minuto, `raio = max(minRadiusM, raio × (1 − timeShrinkPerMin))`;
   - **documento:** `raio = max(minRadiusM, raio × (1 − clueShrink))`;
   - a cada mudança, centro novo a partir da posição do oficial **naquele momento** (com deslocamento sorteado de até `0,5 × raio`). Log `Officer area r=<m> reason=<r>`.
3. **Documentos.** Com o prefab da S32a: `clues` itens criados no chão a 30–80 m do oficial, espalhados. A cada tick, um item que deixou de existir no mundo ou passou a ter pai (entrou num inventário) e estava a ≤ 5 m do jogador no tick anterior conta como achado: encolhe a área e `Say(SECTOR, "evt.officer_clue", ...)`. Sem prefab: `Officer clues off: no document prefab`, só o tempo encolhe.
4. **Vitória.** O oficial morreu (`m_OnEntityDestroyed`, por qualquer causa) → `Officer confirming`; pela regra da E1, ≥ `confirmDelaySec` depois da morte e `NoThreatFor(centro, 20)` → `Say(SECTOR, "evt.officer_done", ...)` ("Inteligência confirma: alvo fora de combate") e `core.SetDecided(<facção do jogador>)`. O círculo não muda nem some até lá.
5. **Limite de tempo** (`timeLimitMin > 0`): ao chegar, `evt.officer_escaped` e `SetDecided(<inimiga>)`.
6. **Eventos.** Todos menos o contra-ataque; a inserção vale.

## PRG-02-T8 — Placar, perfil, presets e conferência

1. **Buffer do `PRG`** (só no fim, `D-144`): `survivalWaves` (ondas resistidas), `officerWin` (bool), `eventsDone` (o `PRG` assina `m_OnRandomEventChanged` e conta `DONE`). No merge: `stats.survivalBestWave = max(...)`, `officerWins += officerWin`, `eventsDone += ...` (campos do `ARC_ProfileStats` da `fase-6/E1`).
2. **Resultado.** Com `m_bWaveMode`: linha `prg.result_waves` ("Ondas: %1 (recorde %2)"). Com `m_bOfficerHunt`: a vitória mostra `evt.officer_done` como título. "Contraofensiva" nunca aparece nesses modos.
3. **Presets.** `F61-sobrevivencia`: `lastSetup.gameMode = "SURVIVAL"`, área pequena, `modes.survival.firstWaveSec = 20`, `waveGapSec = 45`, `profile.file = "profile-test.json"`. `F61-oficial`: `gameMode = "OFFICER"`, área pequena, `modes.officer.startRadiusM = 400`, `timeShrinkPerMin = 0.15`.

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `SpawnOwnedSquad`, `ARC_EventMap`, confirmação | E1 | Conhecida |
| Presença e `SetOwner` | `fase-4/E3` (`FRT`) | Conhecida |
| `SetDecided` | `fase-4/E4` | Conhecida |
| Item de documento: criar, saber se foi pego (pai, existência) | S32a; `IEntity.GetParent` (apêndice A) | Prefab [doc online, versão a confirmar] até a E0 |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `setup.mode_survival` | Sobrevivência | Survival |
| `setup.mode_officer` | Caça ao oficial | Officer hunt |
| `setup.mode_hint_SURVIVAL` | Defenda um setor contra ondas cada vez maiores. | Hold one sector against growing waves. |
| `setup.mode_hint_OFFICER` | Ache e elimine um oficial inimigo escondido. | Find and eliminate a hidden enemy officer. |
| `evt.survival_wave` | QG: onda %1 a caminho de %2! | HQ: wave %1 inbound to %2! |
| `evt.officer_start` | QG: um oficial inimigo está escondido na área marcada. Achem documentos para estreitar a busca. | HQ: an enemy officer is hiding in the marked area. Find documents to narrow the search. |
| `evt.officer_clue` | QG: documento achado. A área de busca diminuiu. | HQ: document found. The search area is smaller. |
| `evt.officer_done` | Inteligência confirma: alvo fora de combate. | Intelligence confirms: target out of action. |
| `evt.officer_escaped` | QG: o oficial escapou. | HQ: the officer got away. |
| `prg.result_waves` | Ondas: %1 (recorde %2) | Waves: %1 (best %2) |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Modos na F10 | `Match rules mode=SURVIVAL ... events=BOMBARDMENT,COUNTERATTACK insertion=0 frontDecides=0`; idem `OFFICER` |
| Sem `FRT`/`EVT` | `Mode unavailable mode=SURVIVAL why=frt_off` (ou `evt_off`) e a partida começa livre |
| Um setor | `Survival start sector=<nome>`; `Conquest initial owner` não aparece; `[ARC][FRT] Captured` só no setor defendido |
| Ondas | `Survival wave n=1 squads=2/2`, `n=2 squads=3/3`, … até `capped=1`; depois `gap` caindo até 30 |
| Teto | `Health ... total` nunca acima do teto |
| Derrota | `Captured ... new=<inimiga>` no setor defendido → `Survival lost` → `[ARC][EVT] Decided winner=<inimiga> reason=survival_lost`; nenhum `[ARC][FRT] Decided`; `Session merged` depois |
| Caça | `Officer start`; `Officer area r=` cai com `reason=time` a cada minuto e com `reason=clue` por documento |
| §1.4 na caça | `[ARC][EVT] Decided ... reason=officer_dead` ≥ 40 s depois da morte do oficial (`Officer confirming dead=`) e com `noThreat ≥ 20` |
| Regra sem `if` | `grep` da regra (registro) |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E5 (sobrevivência e caça ao oficial)
O que mudou: dois modos novos na F10. "Sobrevivência": defenda o setor do surgimento contra ondas cada vez
  maiores; no fim, as ondas que você aguentou e o seu recorde. "Caça ao oficial": um oficial inimigo se
  esconde numa área marcada no mapa, que encolhe com o tempo e com documentos achados perto da escolta.
Experimente à vontade: os presets F61-sobrevivencia e F61-oficial já começam no modo, numa área pequena.
Padrões em uso: QT-72. Troque em modes.survival.* e modes.officer.*.
O que o agente vai ler: Match rules mode=, Survival wave/lost, Officer start/area/confirming, Decided.
Pergunta: as ondas apertaram rápido demais? A área do oficial encolheu num ritmo bom?
```

## Registro de implementação

*(vazio — preencher ao concluir: prefab de documento usado; quantas ondas até o teto no preset; saída do `grep` da regra)*
