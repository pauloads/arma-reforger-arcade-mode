# E7 — Ligações com as Fases 5 e 5.1 (tempo de voo, missões aéreas, três medalhas, falas do míssil e do pedido)

> **Objetivo:** ligar o perfil e o rádio às peças das Fases 5 e 5.1 que ficaram de fora da E3 e da E4: o tempo de voo e as missões aéreas entram nas estatísticas e no XP; as três medalhas de aeronave passam a valer; o lançamento de míssil vira fala de ameaça; o pedido de apoio aéreo e os fins da missão passam pelo `ARC_Radio`.
> **Requisitos:** PRG-01 (tempo de voo, missões aéreas, medalhas de aeronave), ATM-02 (fala do míssil e do pedido de apoio). Tarefas PRG-01-T9, PRG-01-T10, ATM-02-T7.
> **Decisões:** `D-133` (eventos com escritor único), `D-137`, `D-143`, `D-144`, `D-148`, `D-150`. **Riscos:** `R-119` (duas falas iguais na mesma hora).
> **Depende de:** E3, E4. **Portão:** `fase-5/E1` e `fase-5-1/E1` no código. Conferência: `grep -rn "class ARC_AircraftRegistry\|m_OnAirMissionChanged" ArcadeSkirmish/scripts` acha as duas. Só a `fase-5/E1` presente: faça PRG-01-T9 (só o tempo de voo), PRG-01-T10 (só `autorot_crew` e `one_hour_flight`) e a parte do míssil da ATM-02-T7, e registre o resto como pendente. Nenhuma das duas: a etapa inteira fica "pendente: Fase 5 sem código" (`00-visao-geral.md` §8).
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][PRG] Flight seconds session=<s> career=<s>
> [ARC][PRG] Air mission counted id=<n> session=<k>
> [ARC][PRG] Session merged ... medals=+autorot_crew|ten_air_missions|one_hour_flight
> [ARC][ATM] Radio say cls=THREAT key=atm.missile src=ATM speaker=HQ voice=<0|1> subtitle=<0|1>
> [ARC][ATM] Radio say cls=SECTOR key=msn.request src=MSN ...
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-68` | Missão aérea cumprida: 75 XP (× fator da dificuldade), mostrado só no fim | `profile.xp.airMission = 75` |
| `QT-69` | `autorot_crew`, `ten_air_missions` (carreira), `one_hour_flight` (carreira), só no fim | `profile.medals` |
| `QT-66`, `QT-67` | Míssil: voz ou bipe; o texto fica com o "MÍSSIL!" do painel de voo quando ele está ligado | `atm.radio.classes`, `flight.flares.warnText` (Fase 5) |

## Regras que valem nesta etapa

- **§1.4 (`D-144`, `D-111`).** Nada desta etapa aparece durante a partida, salvo as falas. Missão cumprida não gera fala de rádio (a missão termina por contribuição em abates; o aviso de pontos do `REQ` da `fase-5-1/E2` continua como está). Medalha nova só no resultado.
- **Escritor único (`D-133`).** O `PRG` e o `ATM` só **assinam** `m_OnAutorotationEnded`, `m_OnMissileWarning` e `m_OnAirMissionChanged`; nada aqui os dispara. Soltar as assinaturas no `Shutdown`.
- **Direção core → global (`01` §5.4).** O `PRG` lê `ARC_FlightModule.GetFlightSeconds()` (estático, só leitura); o `AER` não conhece o `PRG` nem o `ATM`.
- **Sem texto dobrado (`R-119`).** Com o "MÍSSIL!" do painel ligado, a fala do míssil vai com texto vazio: só voz ou bipe.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Progress/ARC_ProgressModule.c` | Tempo de voo; assinaturas de `m_OnAirMissionChanged` e `m_OnAutorotationEnded` (PRG-01-T9, T10) |
| `Progress/ARC_SessionStats.c` | `flightSec`, `airMissions`, `autorotCrew` (PRG-01-T9) |
| `Progress/ARC_MedalBook.c` | Condições das três medalhas (PRG-01-T10) |
| `Progress/ARC_XpTable.c` | Fonte `AIR_MISSION` (PRG-01-T9) |
| `UI/ARC_ProfilePage.c` | Linhas "Tempo de voo" e "Missões aéreas" (PRG-01-T9) |
| `Atmosphere/ARC_AtmosphereModule.c` | Assina `m_OnMissileWarning`; fala `atm.missile` (ATM-02-T7) |
| `Core/ARC_Radio.c` | Texto vazio = só voz ou bipe (ATM-02-T7) |
| Módulo `MSN` da `fase-5-1` (pasta onde estiver) | Avisos `msn.request`, `msn.reminder`, `msn.expired`, `msn.refused`, `msn.failed` por `ARC_Radio.Say` se a E1 ainda não os migrou (ATM-02-T7) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## PRG-01-T9 — Tempo de voo e missões aéreas

1. `ARC_ProgressModule.OnSkirmishStart`: `m_fFlightAtStart = ARC_FlightModule.GetFlightSeconds()` (o valor é a soma desde o início do runtime, `fase-5/E1` AER-T16). No fechamento da sessão (DECIDED, `OnSkirmishEnd` ou `Shutdown`, o mesmo ponto único da E3): `stats.flightSec = (int)(GetFlightSeconds() − m_fFlightAtStart)`; log `Flight seconds session=<s> career=<s>`. Sem `AER` ligado: 0, sem erro.
2. Assinar `m_OnAirMissionChanged(id, state, targetType, pos)` com teste de `null` do invocador. Só `state == DONE` conta: `stats.airMissions++`, `ARC_XpTable.Add(AIR_MISSION, 1)`; log `Air mission counted id=<n> session=<k>`. Nenhum `Notify`, nenhuma fala.
3. O resultado mostra o XP da fonte "Missões aéreas" junto das outras (E3). A página de perfil mostra "Tempo de voo" em horas e minutos e "Missões aéreas", na carreira.
4. O buffer pendente (salvo a cada 300 s, E3) leva os dois campos.

## PRG-01-T10 — Três medalhas de aeronave

1. `autorot_crew`: assinar `m_OnAutorotationEnded(vehicle, success, crewAlive, crewTotal)`. Conta só se a aeronave é a do jogador na partida (o jogador estava em algum assento dela; `ARC_AircraftRegistry` diz que é registrada), `success` é `OK` ou `HARD` e `crewAlive == crewTotal` com `crewTotal ≥ 1`. Marca `stats.autorotCrew = true`.
2. `ten_air_missions`: carreira `airMissions` (perfil + sessão) ≥ 10.
3. `one_hour_flight`: carreira `flightSec` ≥ 3600.
4. As três entram no `ARC_MedalBook` no lugar das condições "sempre falsa" da E3. Avaliadas só no fechamento da sessão; medalha nova vai para `pendingMedals` e aparece no resultado (E3). Elas aparecem no `medals=+<lista>` do `Session merged` (E3).

## ATM-02-T7 — Falas do míssil e do pedido de apoio aéreo

1. **Texto vazio.** `ARC_Radio.Say` com `text == ""`: nenhum `Notify` (nem na chegada, nem no descarte); voz se houver, senão bipe; `Radio say ... subtitle=0`.
2. **Míssil.** O `ATM` assina `m_OnMissileWarning(vehicle, stage, pos)` no `Init` (solta no `Shutdown`). Só `stage == LAUNCH` e só se o jogador está a bordo de `vehicle`:
   - `Say(THREAT, "atm.missile", texto, null, "ATM", 3)`, com `texto = ""` se `flight.flares.warnText` estiver ligado (o painel já escreve "MÍSSIL!"), senão `string.Format(ARC_Loc.T("atm.missile"), dir)` com a direção em 8 setores pelo `mrk.dir_*`;
   - dedup pela chave (6 s, E4): vários lançamentos juntos dão uma fala.
   - `LOCK` não fala (o bipe de travamento da Fase 5 já existe). `DEFEATED`, `HIT` e `LOST` não falam.
3. **Pedido de apoio aéreo.** Se a `fase-5-1/E1` foi codificada depois da E1 desta fase, migrar agora, com o mesmo texto e a mesma duração: `msn.request*` e `msn.reminder` → `SECTOR`, `null` (QG); `msn.expired`, `msn.refused`, `msn.failed` → `SECTOR`, `null`. **Não migram:** `msn.wheel_refuse` (aviso de interface) e `msn.done` (fim ligado a abate; fica como a `fase-5-1/E2` deixou).
4. Conferência: `grep -rn "Notify().Show" <pasta do MSN>` só acha `msn.wheel_refuse` e `msn.done`.

## 3. API usada

Nenhuma nova. Eventos e leituras das Fases 5 e 5.1: `m_OnAutorotationEnded`, `m_OnMissileWarning`, `ARC_EMissileStage`, `m_OnAirMissionChanged`, `ARC_EAirMissionState`, `ARC_FlightModule.GetFlightSeconds()`, `ARC_AircraftRegistry`. A voz é a da E4 (S26).

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `atm.missile` | Míssil, %1! | Missile, %1! |
| `prg.stat_flight` | Tempo de voo | Flight time |
| `prg.stat_air_missions` | Missões aéreas | Air missions |
| `prg.xp_src_air_mission` | Missões aéreas | Air missions |
| `prg.medal_autorot_crew` | Descida controlada com toda a tripulação viva | Controlled descent, whole crew alive |
| `prg.medal_ten_air_missions` | 10 missões de apoio aéreo | 10 air support missions |
| `prg.medal_one_hour_flight` | 1 hora de voo | 1 hour of flight |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Tempo de voo | `Flight seconds session=<s>` coerente com o tempo no ar da sessão (± 10%); 0 sem voo |
| Missão aérea | Para cada `[ARC][MSN] Mission done`, um `Air mission counted`; nenhum para `EXPIRED`, `REFUSED`, `FAILED` |
| XP só no fim | Nenhum `Notify:` com XP durante a partida; o resultado lista "Missões aéreas" |
| `autorot_crew` | Depois de `[ARC][AER] Autorotation end result=OK|HARD ... crew=<n>/<n>` na aeronave do jogador, `Session merged ... medals=+autorot_crew` no fechamento; nenhum com tripulante morto |
| Medalhas de carreira | Com um perfil de teste ajustado (`flightSec = 3590`), `medals=+one_hour_flight` aparece depois de 10 s de voo |
| Fala do míssil | `[ARC][AAA] Launch` seguido de `Radio say cls=THREAT key=atm.missile`; com `warnText` ligado, `subtitle=0` e nenhum `Notify:` novo |
| Pedido pelo rádio | `Radio say cls=SECTOR key=msn.request src=MSN` para cada `Mission requested` |
| §1.4 | `grep "Radio say" \| grep -E "msn.done\|kill"` vazio |
| Portão | Registro com a saída do `grep` do portão |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E7 (ligações com a Fase 5)
O que mudou: o perfil conta o tempo de voo e as missões de apoio aéreo cumpridas (com XP, mostrado só no fim).
  Três medalhas novas: descida controlada com a tripulação viva, 10 missões aéreas, 1 hora de voo.
  Míssil lançado contra você: o rádio avisa (voz ou bipe; o "MÍSSIL!" do painel continua). Os pedidos de
  apoio aéreo chegam pelo rádio, com o mesmo texto.
Experimente à vontade: voe, cumpra uma missão aérea, deixe um míssil vir.
Padrões em uso: QT-68 (75 XP por missão), QT-69 (medalhas). Troque em profile.xp.airMission e profile.medals.
O que o agente vai ler: Flight seconds, Air mission counted, Session merged (medals), Radio say key=atm.missile / msn.request.
```

## Registro de implementação

*(vazio — preencher ao concluir: saída do `grep` do portão; o que ficou pendente se só a `fase-5/E1` existia; avisos do `MSN` migrados aqui)*
