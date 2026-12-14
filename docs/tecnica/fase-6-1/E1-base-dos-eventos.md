# E1 — Base dos eventos (módulo `EVT`, evento, porta do diretor, mapa e agenda)

> **Objetivo:** deixar no código tudo de que os cinco eventos e os dois modos precisam, com um evento de prova que só anuncia: a configuração da fase, o módulo `EVT` com a agenda, o evento `m_OnRandomEventChanged`, o motivo `EVENT` pago pelo `REQ`, a porta `SpawnOwnedSquad` do diretor, o catálogo com atirador, oficial e tripulante de helicóptero guardados fora dos esquadrões de linha, a camada de mapa `ARC_EventMap`, a regra comum de confirmação (§1.4) e a tabela modo × módulos no `ARC_MatchRules`.
> **Requisitos:** ATM-03 (agenda, anúncio no rádio e no mapa), RNF-05. Tarefas CORE-T41 a CORE-T43, ATM-03-T1.
> **Decisões:** `D-152`, `D-153`, `D-154`, `D-157`, `D-158`, `D-162`; `D-34`, `D-108`, `D-112` (molde do esquadrão fora do planejador), `D-133`, `D-143`, `D-144`. **Riscos:** `R-119`, `R-124`.
> **Depende de:** E0 (só a constante de cada prova; a E1 roda com qualquer resultado). **Portão:** `fase-6/E4` e `fase-6/E6` no código (`00-visao-geral.md` §0.1).
> **Ramo:** `fase-6-1`.
> **Saída:**
> ```
> [ARC][CORE] Module initialized: EVT
> [ARC][EVT] Agenda first=<s> interval=<s> mask=<lista> forced=<tipo|none>
> [ARC][EVT] Event start id=<n> type=<T> at=<setor|pos> squads=<n> ai=<n>
> [ARC][EVT] Event marker id=<n> pos=<x,z> snap=50 hidden=<0|1>
> [ARC][EVT] Event confirming id=<n> lastCredit=<s> noThreat=<s>
> [ARC][EVT] Event done|ended|failed id=<n> type=<T> reason=<r> after=<s>
> [ARC][EVT] Event skipped type=<T> reason=no_budget|no_candidate|<why>
> [ARC][REQ] Earn reason=EVENT pts=<n> id=<n> type=<T>
> [ARC][ESC] Owned squad owner=EVT kind=<K> faction=<f> size=<n> mode=DIRECTOR|CREW
> [ARC][EVT] Summary t=<s> started=<n> done=<n> failed=<n> skipped=<n> active=<id|none> costMs=<ms>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-71` | Os cinco eventos; o primeiro aos 300 s, depois um a cada 240 s no mínimo, um por vez, sem repetir o último tipo; recompensas 1.500 / 2.000 / 750 / 1.000 PR | `events.firstSec = 300`, `intervalSec = 240`, `weights = "1,1,1,1,1"`, `events.<tipo>`, `req.event*` |

## Regras que valem nesta etapa

- **Teto (`D-34`).** Toda IA de evento passa pela porta nova do diretor; nada chama `ARC_SquadFactory` direto. Conferência: `grep -rn "SpawnInfantry\|SpawnMotorized\|SpawnAt" ArcadeSkirmish/scripts/Game/ARC/Events` vazio.
- **Planejador intocado (`D-154`).** Esquadrão com dono fica fora do planejador e da limpeza por distância do diretor; quem o cria é quem o apaga.
- **Escritor único (`D-133`).** Só o `EVT` dispara `m_OnRandomEventChanged`. O `REQ` só assina.
- **§1.4 (`D-144`, `D-162`).** A regra de confirmação (CORE-T42, item 6) é a única saída de evento ligado a abate. Nenhum marcador some ou muda na morte do alvo.
- **Sem `if (mode == ...)` (`D-152`).** O `EVT` lê `rules.m_iEventMask`; nunca o nome do modo.
- **Um caminho do rádio (`D-143`).** Anúncios por `ARC_Radio.Say`, fonte `"EVT"`, quem fala `null` ("QG").

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_CfgEvents.c` | **Novo.** `ARC_CfgEvents`, `ARC_CfgInsertion` (só os campos; faixas da inserção na E6) (CORE-T41) |
| `Config/ARC_CfgMeta.c` | `ARC_CfgSurvival`, `ARC_CfgOfficer` dentro de `ARC_CfgModes` (CORE-T41) |
| `Config/ARC_Config.c` | Membros `events`, `insertion`; `modules.evt`, `modules.ins`; `logging.evt`, `logging.ins`; `debugging.forceEvent`; `req.event*` no bloco do `REQ` (CORE-T41) |
| `Core/ARC_Events.c` | `ARC_ERandomEvent`, `ARC_EEventState`, `ARC_RandomEventFn`, `m_OnRandomEventChanged` (CORE-T42) |
| `Economy/ARC_RequisitionModule.c` (Fase 4) | `EVENT` no fim do `ARC_EPointsReason`; assina o evento e paga (CORE-T42) |
| `Director/ARC_DirectorModule.c`, `Director/ARC_Squad.c`, `Director/ARC_OrderPlanner.c` | `SpawnOwnedSquad`; `ARC_Squad.m_sOwner`; planejador e limpeza pulam esquadrão com dono (CORE-T42) |
| `Content/ARC_ContentRules.c`, `Content/ARC_ContentCatalog.c` | Papéis `SHARPSHOOTER`, `OFFICER`, `HELI_CREW` fora das listas de linha (CORE-T42) |
| `Core/ARC_MatchRules.c` | Campos `m_iEventMask`, `m_bInsertionAllowed`, `m_bFrontDecides`, `m_sDefendedSectorId`, `m_bWaveMode`, `m_bOfficerHunt`; valores da livre e da conquista (CORE-T43) |
| `Events/ARC_RandomEventModule.c` | **Novo** (pasta nova). Módulo `EVT`: agenda, sorteio, confirmação, `Summary` (CORE-T43, ATM-03-T1) |
| `Events/ARC_RandomEvent.c` | **Novo.** Classe-base dos eventos, sem tick próprio (ATM-03-T1) |
| `Events/ARC_EventProbe.c` | **Novo.** Evento de prova `PROBE` (só com `debugging.forceEvent = "PROBE"`): anuncia, marca e termina em 60 s (ATM-03-T1) |
| `UI/ARC_EventMap.c` | **Novo.** Camada de mapa 9420 (ATM-03-T1) |
| `Core/ARC_Module.c` | Registro do `EVT` depois do `ATM` (CORE-T43) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/log.sh`, `tools/testes/F61-eventos/`, `tools/testes/RNF05-sem-evt/` | `EVT` no resumo; presets (CORE-T43) |

## 2. Tarefas

## CORE-T41 — Configuração e validação

Cada classe com `Validate()` que corrige o valor fora da faixa para o padrão com `ARC_Log.Warn("CORE", "Config <campo>=<v> out of range, using <padrão>")`. Padrões da `00` §6.

| Classe | Campo | Faixa |
|---|---|---|
| `ARC_CfgEvents` | `intervalSec` | 60–1.800 (o mínimo vale para o preset `F61-eventos`) |
| | `firstSec` | 10–1.800 |
| | `weights` | cinco inteiros 0–10 separados por vírgula, na ordem de `ARC_ERandomEvent`; formato errado → padrão |
| | `convoy`, `bombardment`, `heliDown`, `sniper`, `counterattack` | bool |
| | `confirmDelaySec` | 30–120 (o mínimo protege a §1.4) |
| | `sniperMarkerSec` | 30–600 |
| | `counterHoldSec` | 60–600 |
| | `bombardWarnSec` | 5–30; `bombardMinPlayerM` 100–1.000 |
| | `escortRangeM` | 10–200; `markerSnapM` 25–200 |
| | `eventMaxMin` | 3–20 |
| `ARC_CfgSurvival` | `firstWaveSec` | 10–600; `waveGapSec` 30–600; `gapShrink` 0,5–1; `minGapSec` 15–`waveGapSec` |
| `ARC_CfgOfficer` | `startRadiusM` | 200–2.000; `minRadiusM` 50–`startRadiusM`; `clueShrink` 0–0,8; `timeShrinkPerMin` 0–0,5; `clues` 0–6; `timeLimitMin` 0 ou 5–120 (0 = sem limite) |
| `ARC_CfgReq` (Fase 4) | `eventConvoy`, `eventHeliDown`, `eventSniper`, `eventCounterattack` | 0–100.000 |
| `ARC_CfgDebug` | `forceEvent` | `""`, `PROBE` ou um nome de `ARC_ERandomEvent`; outro valor → `""` com `Warn` |

`ARC_CfgModules.evt = true`, `ins = true`; `ARC_CfgLog.evt = ""`, `ins = ""`.

## CORE-T42 — Evento, pagamento, porta do diretor e catálogo

1. **Evento.** No `Core/ARC_Events.c`, no padrão do arquivo (`Core/ARC_Events.c:7-25`) e da `fase-5-1/E1`, com os enums no mesmo arquivo:

```
enum ARC_ERandomEvent { CONVOY, BOMBARDMENT, HELI_DOWN, SNIPER, COUNTERATTACK, PROBE }   // ordem = events.weights; PROBE só depuração
enum ARC_EEventState  { ANNOUNCED, ACTIVE, CONFIRMING, DONE, ENDED, FAILED, SKIPPED }
// DONE = cumprido com recompensa; ENDED = terminou sem recompensa (bombardeio; comboio parado sem contribuição)
void ARC_RandomEventFn(int id, int type, int state);      // int, como o ARC_AirMissionFn (ordem de arquivos)
typedef func ARC_RandomEventFn;
typedef ScriptInvokerBase<ARC_RandomEventFn> ARC_RandomEventInvoker;
// na classe ARC_Events:
ref ARC_RandomEventInvoker m_OnRandomEventChanged = new ARC_RandomEventInvoker();
```

   Comentário: escritor único `EVT`; ouvintes `REQ` (paga) e `PRG` (conta `eventsDone` no buffer da partida, E5). Disparado depois de o estado estar gravado.

2. **Pagamento.** `ARC_EPointsReason` ganha `EVENT` **no fim** (depois de `RESET` ou do último valor que existir). O `REQ`, onde assina os outros eventos, assina `m_OnRandomEventChanged` (com teste de `null`; solta no `Shutdown`). Só `DONE`: `Earn(EVENT, PtsFor(type), "id=<n> type=<T>", ARC_Loc.T("req.label_event_<type>"))`, com `PtsFor` lendo `req.event*` (bombardeio e prova: 0, sem `Earn`). O `Earn` já aplica os multiplicadores (dificuldade, `D-146`) e escreve `[ARC][REQ] Earn reason=EVENT ...`.
3. **Porta do diretor.** Em `ARC_DirectorModule`:

```
enum ARC_EOwnedKind { INFANTRY, MOTORIZED, SHARPSHOOTER, OFFICER_ESCORT, HELI_CREW }
ARC_Squad SpawnOwnedSquad(string owner, ARC_EOwnedKind kind, string faction, vector pos, int size, vector target,
                          ARC_EBudgetMode mode = ARC_EBudgetMode.DIRECTOR);
```

   - `n = AllowedSquadSize(faction, size, mode)`; `n == 0` → `null` e `Debug "Owned squad refused owner= kind= wanted= mode="`.
   - Com `mode == CREW`, o chamador já fez `SetExternalReserve(owner, size)` antes (molde da `fase-4-1/E5`); a porta não reserva.
   - `INFANTRY` e `MOTORIZED`: `CreateSquad(fc, pos, n, motorized)` de hoje (`Director/ARC_DirectorModule.c:426`), que já registra, dispara `m_OnSquadSpawned` e passa pela dificuldade (`fase-6/E2`).
   - `SHARPSHOOTER`: um soldado da lista `SHARPSHOOTER` da facção; vazia → `RIFLEMAN` com `Debug "Sharpshooter fallback faction="`.
   - `OFFICER_ESCORT`: o primeiro membro da lista `OFFICER` (vazia → `LEADER`), o resto pelo sorteio de linha.
   - `HELI_CREW`: membros da lista `HELI_CREW` (vazia → `RIFLEMAN`). Se a `fase-4-1/E5` já tiver lista de tripulantes, reaproveite.
   - Os três últimos usam um método novo do `ARC_SquadFactory`, `SpawnRoles(fc, pos, roles, facing)`, que cria um grupo com os papéis pedidos pelo mesmo caminho do `SpawnInfantry` (`Director/ARC_SquadFactory.c:16-48`), aplicando a dificuldade como ele.
   - Marca `squad.m_sOwner = owner` e `m_vTarget = target`. Log `Owned squad owner=<o> kind=<k> faction=<f> size=<n> mode=<m>`.
4. **Esquadrão com dono.** `ARC_Squad` ganha `string m_sOwner` (`""` = diretor). O `ARC_OrderPlanner` pula `m_sOwner != ""` (um teste no topo do laço, como o `m_bPlayerFollower`). A limpeza por distância e por "preso" do diretor (`Director/ARC_DirectorModule.c:242`) também pula; a limpeza de mortos continua (o esquadrão sem vivos sai da lista). `RemoveSquad(s, deleteMembers)` é como o dono apaga.
5. **Catálogo.** `ARC_ERole` ganha `SHARPSHOOTER`, `OFFICER`, `HELI_CREW` **depois** de `EXCLUDED`. `ARC_ContentRules.ClassifyCharacter`, antes do teste de `NAME_EXCLUDED` (`Content/ARC_ContentRules.c:22`): nome com `sniper` ou rótulo `ROLE_SHARPSHOOTER` → `SHARPSHOOTER`; `officer` → `OFFICER`; `helicrew` ou `helipilot` → `HELI_CREW`. O resto da regra não muda. `ARC_FactionContent` ganha as três listas e o `GetList` as devolve; **nenhum** sorteio de linha as pede (`ClassifyPrefab` e o sorteio de `:64-65` continuam com os seis papéis de linha). Log DEBUG na montagem: `Catalog faction=<f> sharpshooters=<n> officers=<n> heliCrew=<n>`.
6. **Confirmação (regra comum, §1.4).** Em `ARC_RandomEventModule`:
   - assina `m_OnKillCredited` (assinatura da `fase-3/E1`); se a vítima é de um esquadrão ou veículo do evento ativo: `m_fLastCreditAt = Now`, `m_bContributed = true`;
   - assina `m_OnEntityDestroyed` (runtime) só para saber, por dentro, que um alvo do evento morreu; nada sai na tela;
   - `bool NoThreatFor(vector center, float sec)`: nenhum membro vivo do esquadrão do jogador nem o jogador viu inimigo a até 150 m de `center` nos últimos `sec` (percepção pelo padrão `Support/ARC_FireSupportModule.c:1028-1032`, amostrada a cada tick de 1 s, guardando a hora da última visão);
   - um evento ligado a abate entra em `CONFIRMING` quando a condição interna dele se cumpre; sai para `DONE` (ou `ENDED` sem contribuição) só quando `Now ≥ m_fLastCreditAt + confirmDelaySec` **e** `NoThreatFor(marcador, 20)`. Log `Event confirming` na entrada.

## CORE-T43 — Módulo, regras por modo, RNF-05 e ferramentas

1. **Módulo.** `ARC_RandomEventModule : ARC_Module`, `GetId()` = `"EVT"`, tick 1 s, `GetDependencies` = `ESC`. Registro em `Core/ARC_Module.c` depois do `ATM`, com `cfg.modules.evt`. `Shutdown`: termina o evento ativo com `FAILED reason=shutdown` (apaga o que é dele fora da vista ou na hora), solta assinaturas e `CallLater`.
2. **Regras por modo.** `ARC_MatchRules` ganha os campos abaixo, preenchidos no `Build`. A E1 escreve só as duas primeiras linhas; a E5 escreve as outras duas.

| Modo | `m_iEventMask` | `m_bInsertionAllowed` | `m_bFrontDecides` | Outros |
|---|---|---|---|---|
| Livre | todos | sim | sim | — |
| Conquista | todos | sim | sim | os da `fase-6/E6` |
| Sobrevivência (E5) | `BOMBARDMENT`, `COUNTERATTACK` | não | não | `m_bWaveMode`, `m_sDefendedSectorId` |
| Caça ao oficial (E5) | todos menos `COUNTERATTACK` | sim | não | `m_bOfficerHunt` |

   `m_iEventMask` é um campo de bits por `ARC_ERandomEvent`. O contra-ataque sai também sem `FRT` (o `EVT` testa no `CanStart`).
3. **RNF-05.**

| Chave | Comportamento | Linha esperada |
|---|---|---|
| `modules.evt = false` | Nenhum evento; sobrevivência e caça fora da F10 (E5) | `Module disabled by config: EVT`; nenhuma `[ARC][EVT]` |
| `modules.esc = false` | `EVT` não sobe | `Module EVT disabled: missing dependency ESC` |
| `modules.req = false` | Eventos sem recompensa | `Event done ... paid=0 why=req_off` |
| `modules.atm = false` | Anúncios em texto pelo repasse do `ARC_Radio` | `Radio say ... sink=NONE` (DEBUG) |
| `events.<tipo> = false` | Tipo fora do sorteio | `Agenda ... mask=` sem o tipo |

4. **`Summary`** a cada `events.summarySec`: `started`, `done`, `failed`, `skipped`, `active`, `costMs` (média do tick). **`tools/log.sh`:** `EVT` no "== Resumo por módulo".
5. **Presets.** `F61-eventos` (`events.firstSec = 30`, `intervalSec = 60`, `profile.file = "profile-test.json"`; `LEIA.txt`: "um evento a cada minuto; para um tipo só, acrescente `debugging.forceEvent`"); `RNF05-sem-evt` (`modules.evt = false`).

## ATM-03-T1 — Agenda, classe-base, anúncio e mapa

1. **Classe-base** (`Events/ARC_RandomEvent.c`), sem tick próprio:

```
class ARC_RandomEvent
{
	int m_iId;
	ARC_ERandomEvent m_eType;
	ARC_EEventState m_eState;
	float m_fStartedAt;
	vector m_vMarker;               // já arredondado a markerSnapM
	string m_sPlace;                // nome do setor, ou "" (texto usa a direção)
	ref array<ARC_Squad> m_aSquads = {};   // não dono: o diretor é o dono dos ARC_Squad
	ref array<IEntity> m_aEntities = {};   // veículos, destroço, documentos (não dono)
	bool IsKillTied() { return false; }
	bool CanStart(ARC_RandomEventModule m, out string why) { return false; }
	bool Start(ARC_RandomEventModule m) { return false; }   // false = SKIPPED (why no log)
	void Step(ARC_RandomEventModule m) {}                    // a cada tick de 1 s
	void Cleanup(ARC_RandomEventModule m, string reason) {}  // apaga o que é seu, fora da vista quando puder
}
```

2. **Agenda** (no tick de 1 s, saída cedo se nada a fazer):
   - no `OnSkirmishStart`: `m_fNextAt = Now + firstSec`; log `Agenda first=<s> interval=<s> mask=<lista> forced=<t>`;
   - só tenta começar com o core `RUNNING`, `!IsDecided()`, a tela de troca da TRC fechada (o mesmo teste que a `fase-6/E5` usa para `onSwapScreen`) e nenhum evento ativo;
   - candidatos: chave `events.<tipo>` ligada, bit em `rules.m_iEventMask`, peso > 0, `CanStart` verdadeiro e tipo diferente do último (se houver outro candidato). Sorteio ponderado pelos pesos. Com `debugging.forceEvent`, só aquele tipo (ignora peso e último, não ignora `CanStart`);
   - sem candidato: `Event skipped type=none reason=no_candidate why=<tipo:motivo,...>` e nova tentativa em 60 s;
   - `Start` falso (sem vaga, `why=no_budget`, ou outro motivo): `Event skipped type=<T> reason=<why>`, evento `SKIPPED`, nova tentativa em 60 s sem esse tipo;
   - começou: `m_fNextAt = Now + intervalSec`; ao terminar, `m_fNextAt = max(m_fNextAt, Now + 30)`.
3. **Ciclo de vida.** `Start` → estado `ANNOUNCED` (evento disparado, anúncio, marcador) → `ACTIVE` no mesmo tick → `Step` a cada segundo → `CONFIRMING` (só ligados a abate, CORE-T42 item 6) → `DONE`/`ENDED`/`FAILED`. Tempo máximo `eventMaxMin`: `FAILED reason=timeout` (ou `ENDED` se o tipo não tem recompensa). O `DECIDED` da escaramuça termina o evento com `FAILED reason=decided` e congela a agenda. Toda troca: evento `m_OnRandomEventChanged`, log, `Cleanup` no fim.
4. **Anúncio.** `ARC_Radio.Say(cls, "evt.<tipo>_start", texto, null, "EVT", 8)`, classe `SECTOR` (o bombardeio usa `THREAT`, E2). Fim: `evt.<tipo>_done|_failed`, classe `SECTOR`, sem número de abates. O pagamento aparece pelo aviso do `REQ` ("+1.500 PR · Comboio interrompido").
5. **Mapa** (`UI/ARC_EventMap.c`, camada 9420, molde da `ARC_FrontMap` da `fase-4/E4` e da `ARC_AirMap` da `fase-5/E4`; desenha só com o mapa aberto):

```
static void SetMarker(int id, ARC_ERandomEvent type, vector pos, float radius = 0, vector toPos = vector.Zero);
static void ClearMarker(int id);
```

   Ícone e nome curto do evento; `radius > 0` desenha um círculo (atirador, caça); `toPos` desenha uma seta (comboio). A posição chega arredondada a `markerSnapM` pelo `EVT`. O marcador fica fixo até o `ClearMarker` no fim do evento. Log `Event marker id= pos= snap= hidden=`.
6. **Evento de prova `PROBE`** (`Events/ARC_EventProbe.c`), só com `forceEvent = "PROBE"`: nenhuma IA; anuncia `evt.probe_start` num setor aliado, marca e termina em 60 s com `ENDED`. Serve para conferir agenda, rádio, mapa e evento antes dos tipos reais.

## 3. API usada

Nenhuma nova. `AllowedSquadSize`, `SetExternalReserve` e `ARC_EBudgetMode` (Fase 4 e `D-153`), `CreateSquad` (`Director/ARC_DirectorModule.c:426`), percepção (`Support/ARC_FireSupportModule.c:1028-1032`), `m_OnKillCredited` (`fase-3/E1`), `m_OnEntityDestroyed` (`Core/ARC_Runtime.c:51-55`), desenho de mapa (molde da `ARC_FrontMap`).

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `evt.name_convoy` | Comboio | Convoy |
| `evt.name_bombardment` | Bombardeio | Bombardment |
| `evt.name_heli_down` | Helicóptero abatido | Helicopter down |
| `evt.name_sniper` | Atirador de elite | Sniper |
| `evt.name_counterattack` | Contra-ataque | Counterattack |
| `evt.probe_start` | QG: teste de evento em %1. | HQ: event test at %1. |
| `req.label_event_convoy` | Comboio interrompido | Convoy stopped |
| `req.label_event_heli_down` | Tripulação resgatada | Crew rescued |
| `req.label_event_sniper` | Atirador fora de combate | Sniper out of action |
| `req.label_event_counterattack` | Setor resistiu | Sector held |

(Os textos de início e fim de cada evento vêm com a etapa dele.)

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Módulo | `Module initialized: EVT`; `Agenda first=300 interval=240` (ou os do preset) |
| Agenda | Com `F61-eventos` e `forceEvent = "PROBE"`: `Event start id=1 type=PROBE` perto dos 30 s; `Event ended id=1` 60 s depois; o seguinte ≥ 60 s depois do começo do anterior |
| Nunca em `DECIDED` | Nenhum `Event start` depois de `[ARC][FRT] Decided` |
| Anúncio | `Radio say cls=SECTOR key=evt.probe_start src=EVT` no mesmo segundo do `Event start` |
| Mapa | `Event marker ... snap=50`; o ícone no mapa (nota de entrega) |
| Porta do diretor | `Owned squad owner=EVT ...` só com evento real (E2+); nenhum `Squad ... spawned` de evento sem a linha `Owned squad` antes |
| Catálogo | `Catalog faction=<f> sharpshooters=<n> officers=<n> heliCrew=<n>`; os esquadrões de linha sem `sniper`/`officer` no prefab (`grep "Squad .* spawned"` com o `Debug` de membros) |
| Pagamento | Com um evento real `DONE` (E2+): `[ARC][REQ] Earn reason=EVENT` |
| RNF-05 | Tabela do CORE-T43 com `RNF05-sem-evt` e patches |
| Custo | `[ARC][EVT] Summary ... costMs=<ms>` < 0,05 |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E1 (base dos eventos)
O que mudou: nada no jogo normal ainda (os eventos de verdade vêm nas próximas etapas). Com o preset
  F61-eventos e debugging.forceEvent = "PROBE", o QG anuncia pelo rádio um "teste de evento" num setor seu
  a cada minuto, com um ícone no mapa que some depois de 60 s.
Experimente à vontade: jogue 5 min com o preset e abra o mapa quando ouvir o anúncio.
Padrões em uso: QT-71 (frequência). Troque em events.* no config.json.
O que o agente vai ler: Module initialized: EVT, Agenda, Event start/marker/ended, Radio say key=evt.probe_start, Summary.
```

## Registro de implementação

*(vazio — preencher ao concluir: saída do `grep` do portão; valor real do fim do `ARC_EPointsReason`; contagens do catálogo por facção; listas de tripulantes reaproveitadas da `fase-4-1/E5` ou criadas aqui)*
