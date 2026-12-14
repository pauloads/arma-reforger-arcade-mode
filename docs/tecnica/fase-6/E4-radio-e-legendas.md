# E4 — Rádio e legendas (ATM-02)

> **Objetivo:** as frases de rádio de todos os módulos viram falas com prioridade: uma por vez, com a voz que o jogo já tem onde a S26 aprovou (senão, um bipe curto), legenda "Quem: texto" no canto de sempre, ameaças na frente, descarte das velhas. O `ATM` acrescenta as falas que ninguém diz hoje: contato próximo e aliado do esquadrão caído.
> **Requisitos:** ATM-02. Tarefas ATM-02-T1 a ATM-02-T6 (a T7, míssil e pedido de apoio aéreo, é da E7).
> **Decisões:** `D-143`, `D-144`, `D-145`, `D-150`, `D-162`; `D-12` (o `Notify` é o único canal), `D-97` (o mod não desliga falas vanilla), `D-136` (molde do F11). **Riscos:** `R-111`, `R-112`, `R-119`, `R-120`, `R-121`.
> **Depende de:** E1 (`ARC_Radio`, `ATM`); E0, linhas S26 (voz, lista branca, lista negra, legenda vanilla, bipe). Sem a S26 (`handler` diferente de `OK` ou `started=0`), `atm.radio.voice` fica `TEXT` e só a T2 muda (bipe em vez de voz).
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][CORE] Radio sink=ATM
> [ARC][ATM] Radio say cls=COMMAND key=<k> src=<s> speaker=<SQUAD|HQ> voice=<0|1> subtitle=<0|1> queued=<n>
> [ARC][ATM] Radio voice start key=<k> type=<t> ms=<atraso>
> [ARC][ATM] Radio dropped cls=<c> age=<s> key=<k> textOut=<0|1>
> [ARC][ATM] Radio dedup key=<k>
> [ARC][ATM] Summary t=<s> said=<n> voiced=<n> dropped=<n> dedup=<n> level=<l> costMs=<ms>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-66` | Falas do jogo onde houver (com a "cor" de rádio que elas tiverem); bipe com texto no resto; nenhuma voz gerada; soldado do seu esquadrão no contato e no comando, "QG" no setor e nos eventos | `atm.radio.voice = "AUTO"`, `atm.radio.squadSpeaker = true`, `atm.radio.beep = true` |
| `QT-67` | Todas as classes; "aliado caído" só do seu esquadrão e a até 300 m; legendas desligadas escondem só o texto das falas que tocaram voz | `atm.radio.classes = "THREAT,COMMAND,SECTOR,AMBIENT"`, `atm.radio.downedRangeM = 300`, `assists.radioSubtitles` (F11) |

## Regras que valem nesta etapa

- **Um caminho (`D-143`).** Todo texto de rádio chega por `ARC_Radio.Say`. Conferência: nenhum `Notify:` com chave `cmd.ack_*`, `art.*` de rádio, `frt.radio_*`, `mrk.*` de anúncio ou `seq.*` de rádio sem a linha `Radio say` correspondente.
- **§1.4 (`D-144`).** O `ATM` não assina `m_OnKillCredited` nem `m_OnEntityDestroyed`; do `m_OnCharacterDowned`, só usa vítima da facção do jogador e do esquadrão dele. Nenhuma chave de texto nova com "abatido", "neutralizado" ou "kill". Os tipos de fala vanilla que confirmam abate (lista negra da S26) nunca são pedidos.
- **Informação de jogo nunca some (`R-121`).** Só falas com voz entram na fila; fala de `THREAT`, `COMMAND` ou `SECTOR` descartada por idade sai em texto; só `AMBIENT` some inteira.
- **O mod não desliga falas vanilla** (`D-97`).
- **Avisos herdados da loja não migram** (`D-42`, RNF-07).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Atmosphere/ARC_RadioQueue.c` | **Novo.** Fila, prioridade, descarte, deduplicação (ATM-02-T1) |
| `Atmosphere/ARC_RadioVoice.c` | **Novo.** Voz vanilla por tipo, fim da fala, bipe (ATM-02-T2) |
| `Atmosphere/ARC_AtmosphereModule.c` | É o *sink* (`ARC_RadioSink`); tick da fila; falas próprias; `Summary` (ATM-02-T1, T3, T4, T6) |
| `Core/ARC_Radio.c` | `SpeakerLabel(IEntity)`; `IsSubtitleOn()` (ATM-02-T3) |
| `UI/ARC_AssistsPage.c` | `ItemPhase` do item 12 (`radioSubtitles`) passa ao `CURRENT_PHASE` vigente (ATM-02-T3) |
| `Core/ARC_Version.c` | `CURRENT_PHASE` passa a 6, se ainda não for (ATM-02-T3) |
| Módulos migrados na E1 | O prefixo "Rádio:" sai dos textos de setor (ATM-02-T5) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F6-radio/` | **Novo** preset (ATM-02-T6) |

## 2. Tarefas

## ATM-02-T1 — Fila (`ARC_RadioQueue`) e o `ATM` como *sink*

1. O `ARC_AtmosphereModule` estende `ARC_RadioSink` por composição (um membro `ref ARC_AtmRadioSink m_Sink` que chama o módulo) e, no `OnSkirmishStart`, faz `ARC_Radio.Get().SetSink(m_Sink)`; no `OnSkirmishEnd` e no `Shutdown`, `SetSink(null)`. Fora da escaramuça, o rádio volta ao repasse puro.
2. `Accept(line)`:
   - **Classe fora de `atm.radio.classes`:** `AMBIENT` e as falas próprias do `ATM` (T4) são descartadas; as outras saem só em texto, sem bipe (`voice=0`).
   - **Deduplicação:** mesma `key` e mesmo `text` há menos de `dedupSec` → descarta, `Radio dedup key=<k>`.
   - **Sem voz para a linha** (voz `TEXT`, ou tipo de voz ausente para a chave, T2): texto na hora pelo `Notify` com o rótulo (T3); bipe se `beep`; `Radio say ... voice=0`.
   - **Com voz:** se `THREAT`, o texto sai na hora (legenda imediata, mesmo com a voz ainda na fila) e a linha entra no **topo**; as outras entram por classe (dentro da classe, por ordem de chegada). Fila cheia (`maxQueue`): sai a mais velha da menor classe presente (`Radio dropped ... reason=full`).
3. Tick do `ATM` (0,1 s): sai na primeira linha se a fila está vazia e nenhuma voz toca. Senão:
   - descarte por idade: `AMBIENT` > `dropAmbientSec`, `SECTOR` > `dropSectorSec`, `COMMAND` > `dropCommandSec`, `THREAT` > `dropThreatSec`. Descartada de `THREAT`, `COMMAND` ou `SECTOR`: texto sai pelo `Notify` (se a legenda ainda não saiu) com `textOut=1`; `AMBIENT`: some, `textOut=0`. Log `Radio dropped cls=<c> age=<s> key=<k> textOut=<0|1>`;
   - se nenhuma voz toca, tira a primeira da fila, pede a voz (T2) e mostra a legenda (T3); a `THREAT`, cuja legenda já saiu na chegada, não mostra outra;
   - **a voz em curso nunca é cortada**, nem por `THREAT`: a `THREAT` espera o fim e toca em seguida.

## ATM-02-T2 — Voz (`ARC_RadioVoice`)

1. Tabela fixa chave → tipo de fala vanilla, escrita a partir da lista branca da S26 (só tipos que existem e não confirmam abate). Exemplo do formato:

   | Chave | Tipo vanilla (S26) |
   |---|---|
   | `cmd.ack_*` | afirmativo / entendido |
   | `atm.contact` | contato |
   | `atm.man_down` | homem ferido |
   | `art.enemy_incoming` | o tipo de "fogo de artilharia" se existir; senão sem voz |

   Chave sem tipo → sem voz (bipe e texto).
2. Quem fala com voz: o soldado vivo do esquadrão do jogador (o `speaker` da linha, ou o líder se o `speaker` for `null` e a classe for `COMMAND`/`THREAT`). "QG" (setor, eventos, morteiro) não tem voz vanilla própria: fica bipe + texto, a menos que a S26 tenha aprovado uma mensagem de QG.
3. `Speak(line)`: `SCR_AIUtilityComponent util = ...; util.m_CommsHandler.AddRequest(new SCR_AITalkRequest(<tipo>, <speaker>, ...))` [doc online]; assina `GetOnSoundEventStarted/Finished` do `SCR_CommunicationSoundComponent` do soldado para saber início e fim. Sem evento de fim em 4 s, considera a fala terminada. Log `Radio voice start key=<k> type=<t> ms=<atraso>`.
4. Speaker morto, longe (> 300 m) ou sem tratador: a linha cai para bipe + texto.
5. **Bipe:** `SCR_UISoundEntity.SoundEvent(<evento da S26>)` (apêndice A §14), só se `atm.radio.beep`; no máximo um bipe a cada 1 s.

## ATM-02-T3 — Quem fala e legendas

1. `ARC_Radio.SpeakerLabel(IEntity speaker)`: `null` → `ARC_Loc.T("atm.hq")` ("QG"); senão o nome por `SCR_CharacterIdentityComponent.GetFormattedFullName` (apêndice A §15); sem nome, o indicativo do grupo pelo `SCR_CallsignGroupComponent` [doc online]; sem nenhum, `ARC_Loc.T("atm.squad")` ("Esquadrão"). Com `atm.radio.squadSpeaker = false`, todo rótulo é "QG".
2. Legenda = `ARC_Notify.Show(label + ": " + text, duração)`, com a duração da fala (início ao fim, mínimo 2 s) ou a do `Notify` sem voz.
3. `assists.radioSubtitles = false`: só a linha que **tocou voz** sai sem texto (`subtitle=0`). Linha sem voz, descartada com `textOut=1` ou de classe sem voz sempre sai em texto.
4. Se a S26 mostrou `subtitleVanilla=1` (legenda do jogo junto): registrar no relatório da etapa; a voz vanilla continua e o dobro é aceito (`R-112`), a menos que o usuário reclame (então `atm.radio.voice = "TEXT"`).
5. F11: o item 12 ("Legendas do rádio") sai de "em breve" (`ItemPhase` passa ao `ARC_Version.CURRENT_PHASE` vigente, molde da `D-136`).

## ATM-02-T4 — Falas próprias do `ATM`

1. **Contato** (`THREAT`): a 1 Hz (no mesmo passo da nota da E5, ou sozinho se a E5 ainda não existe), percepção dos membros do esquadrão do jogador e do próprio jogador (`GetTargetsList(..., ENEMY)`, padrão de `Support/ARC_FireSupportModule.c:1028-1032`): inimigo visto há menos de 2 s a até `contactRangeM` do jogador, e nenhuma fala de contato há `contactRepeatSec` → `Say(THREAT, "atm.contact", "Contato, <direção>!", <soldado que viu>, "ATM")`. Direção em 8 setores pela chave `mrk.dir_*` da Fase 3. Se a fala vanilla espontânea de contato já soou nos últimos 3 s (S26 `spontaneous`), não fala.
2. **Aliado caído** (`AMBIENT`): assina `m_OnCharacterDowned(victim, attacker)`; só `victim` da facção do jogador, do esquadrão do jogador e a até `downedRangeM` → `Say(AMBIENT, "atm.man_down", "<nome> está caído!", <outro membro vivo>, "ATM")`. Sem `WND`, o evento não existe: nada.
3. Nenhuma fala por abate, por queda de inimigo ou por destruição (§1.4).

## ATM-02-T5 — Textos de setor, §1.4 e documentos não codificados

1. Nos textos migrados na E1 que começam com "Rádio:" (setor, `D-120`), o prefixo sai do texto: o rótulo "QG:" o substitui.
2. Conferência da §1.4 (registro): `grep -n "m_OnKillCredited\|m_OnEntityDestroyed" ArcadeSkirmish/scripts/Game/ARC/Atmosphere` vazio; `grep -rn "abatid\|neutraliz\|kill" ` nas chaves `atm.*` do `ARC_LocTable.c` vazio.
3. As etapas de outras fases que ainda não têm código (`fase-4/E2b`, `fase-4-1/E5`, Fases 5 e 5.1) seguem a nota da `D-140`: o texto de rádio delas nasce em `ARC_Radio.Say`. O implementador não edita aqueles documentos; a regra está na `D-140` e no relatório da sabatina 9, seção 7.

## ATM-02-T6 — `Summary` e preset `F6-radio`

1. `[ARC][ATM] Summary t=<s> said=<n> voiced=<n> dropped=<n> dedup=<n> level=<l> costMs=<ms>` a cada `atm.music.summarySec`.
2. `tools/testes/F6-radio/`: `atm.radio.contactRepeatSec = 15`, `logging.atm = "DEBUG"`, `profile.file = "profile-test.json"`. `LEIA.txt`: "Jogue com o esquadrão, dê ordens, peça o morteiro, entre num tiroteio".

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `ARC_Notify.Show`, `ARC_Radio` | E1 | Conhecida |
| `SCR_UISoundEntity.SoundEvent` | apêndice A §14 | Conhecida |
| `SCR_CharacterIdentityComponent.GetFormattedFullName` | apêndice A §15 | Conhecida |
| Percepção (`GetTargetsList`) | apêndice A §6; `Support/ARC_FireSupportModule.c:1028-1032` | Conhecida |
| `m_OnCharacterDowned` | `fase-3/E1` (no código pelo portão) | Conhecida |
| `SCR_AIUtilityComponent.m_CommsHandler`, `SCR_AICommsHandler.AddRequest`, `SCR_AITalkRequest`, `ECommunicationType` | [doc online, versão a confirmar] | S26; plano B bipe + texto |
| `SCR_CommunicationSoundComponent.GetOnSoundEventStarted/Finished` | [doc online, versão a confirmar] | S26; sem ele, 4 s fixos |
| `SCR_CallsignGroupComponent` (indicativo) | [doc online, versão a confirmar] | Sem ele, "Esquadrão" |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `atm.hq` | QG | HQ |
| `atm.squad` | Esquadrão | Squad |
| `atm.contact` | Contato, %1! | Contact, %1! |
| `atm.man_down` | %1 está caído! | %1 is down! |
| `assist.radioSubtitles` (já existe) | Legendas das falas | Radio subtitles |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| *Sink* | `[ARC][CORE] Radio sink=ATM` no começo da partida; `Radio sink=NONE` no fim |
| Fila | `Radio say cls=COMMAND key=cmd.ack_move ... queued=<n>`; nunca duas `Radio voice start` com menos que a duração da anterior |
| Ameaça primeiro | Com uma `COMMAND` na fila e uma `THREAT` chegando, a `THREAT` tem `Radio say` com `subtitle=1` na mesma linha de tempo e `Radio voice start` antes da `COMMAND` |
| Descarte | `Radio dropped cls=SECTOR age=<s, acima de 5> ... textOut=1`; `cls=AMBIENT ... textOut=0` |
| Dedup | `Radio dedup key=<k>` quando a mesma frase chega duas vezes em 6 s |
| Legendas desligadas | Com `radioSubtitles = false`: `voice=1 subtitle=0` e `voice=0 subtitle=1` na mesma sessão |
| Falas próprias | `Radio say cls=THREAT key=atm.contact`; com `WND`, `cls=AMBIENT key=atm.man_down` só para vítima do esquadrão do jogador |
| §1.4 | `grep "Radio say" | grep -i -E "kill|abat|neutral"` vazio; `grep` da T5 vazio (registro) |
| Migração | Nenhum `Notify:` de rádio sem a `Radio say` correspondente |
| RNF-05 | Com `RNF05-sem-atm`: os mesmos textos, só por `Notify:`, nenhuma `[ARC][ATM]` |
| Custo | `[ARC][ATM] Summary ... costMs=<ms>` < 0,1 |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E4 (rádio e legendas)
O que mudou: as frases de rádio (ordens confirmadas, morteiro, setores, marcação, apoios) saem uma de
  cada vez, com a voz dos próprios soldados do jogo onde ela existe ou com um bipe curto, e com a legenda
  "Quem: texto" no canto de sempre. Avisos de ameaça passam na frente. Novas falas: "Contato!" quando um
  inimigo aparece perto, e "<nome> está caído!" quando alguém do seu esquadrão cai. A linha "Legendas do
  rádio" do F11 passou a funcionar.
Experimente à vontade: uns 10 min com o esquadrão, ordens, um tiroteio; desligue as legendas no F11 por
  um tempo.
Padrões em uso: QT-66 (voz do jogo onde houver, bipe no resto; soldado do esquadrão / QG), QT-67 (todas
  as classes; caído a até 300 m; legendas desligadas escondem só o texto das falas com voz).
O que o agente vai ler: Radio say, Radio voice start, Radio dropped, Radio dedup, Summary.
Perguntas: você ouviu as vozes? O rádio fala demais ou de menos? A legenda do próprio jogo apareceu
  junto com a do mod?
```

## Registro de implementação

*(vazio — preencher ao concluir: tabela chave → tipo de voz usada (S26); bipe escolhido; lista negra aplicada; saída dos `grep`; respostas do usuário)*
