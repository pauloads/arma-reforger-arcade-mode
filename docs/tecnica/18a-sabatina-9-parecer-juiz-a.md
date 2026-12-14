> **Anexo da sabatina 9** ([`18-sabatina-9-2026-12-14.md`](18-sabatina-9-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

# Sabatina 9 — Parecer do Juiz A (viabilidade na engine)

Data: 14/12/2026. Ramo lido: `fase-6` (código igual ao `fase-5-1`, `fase-5` e `fase-2-1`: só as Fases 1, 1.1, 1.2 e 2 têm código). Pauta: `docs/tecnica/17-pauta-sabatina-9-fase-6.md`.

## Fontes e convenções

- **[doc online, versão a confirmar]** = visto na documentação oficial online (`community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/...`), que não diz a versão do jogo (`R-47`). Antes de virar código, cada linha assim passa, nesta ordem, por `python tools/vanilla.py find|class|grep|enum`, pela documentação local (`D1`/`D2`, sempre `grep | head`) e pelo compilador (`tools/compilar.ps1`). Divergência vai para o apêndice A §11.
- **[apêndice §n]** = já está em `apendice-a-api-verificada.md`.
- **[mod arquivo:linha]** = já compila no mod (caminho relativo a `ArcadeSkirmish/scripts/Game/ARC/`).
- **[não verificado]** = conhecimento geral do jogo, sem fonte neste ambiente. Vira passo de prova.
- O índice vanilla, a documentação local e o `resourceDatabase.rdb` do jogo não existem neste ambiente. Nenhum nome de classe abaixo foi inventado; onde a página não deu tipo de retorno ou valor de enum, digo isso.

Páginas usadas: `MusicManager` (membros e descrições), grupo `Music` (`MusicCategory`), `ScriptedMusic`, `ChimeraWorld` (membros), `SCR_SoundManagerModule`, `SCR_AudioSource`, `SCR_AudioSourceConfiguration`, `SoundComponent`, `SimpleSoundComponent`, `SCR_CommunicationSoundComponent`, `SCR_AICommsHandler`, `SCR_AITalkRequest`, `SCR_AICombatComponent`, `SCR_AiSkillEditorAttribute`, `RoadNetworkManager`, `AIHelicopterMovementComponent`, `SCR_AmbientRadioChatterComponent` e a lista de classes (`annotated.html`, as duas partes). As páginas de `AudioSystem` e `BaseSoundComponent` falharam no site (não há o que citar delas).

## Achados que mudam o quadro (ler primeiro)

1. **A música do jogo é um sistema de "músicas com script" dentro de um gerenciador por mundo, e o mod pode usá-lo sem `modded`.** `ChimeraWorld.GetMusicManager()` existe [doc online]. O `MusicManager` tem `Play(string musicName)` ("força uma música a tocar, sem a avaliação automática"), `Stop(string musicName)` (vazio = para a atual), `MuteCategory(MusicCategory, bool mute, bool stopNow)` (local), `ServerIsCategoryMuted`, `SetSignalValueStr(string, float)`, `GetSignalIndex`/`SetSignalValue` [doc online]. `MusicCategory` = `Ambient`, `Menu`, `Misc`, `USER1`, `USER2`, `USER3`, `NOCATEGORY` [doc online]. Cada música é um `ScriptedMusic` (`ShouldPlay()`, `Init()`, `Update(dt)`, `OnPlay()`, `OnStop()`, `SetName(soundEventName)`); o vanilla tem `SCR_DeathMusic`, `SCR_RespawnMusic`, `SCR_SpawnMusic`, `SCR_GameEndMusic`, `SCR_LocationMusic`, `SCR_BaseCaptureMusic`, `SCR_EnterEnemyMilitaryBaseMusic` [doc online]. Consequências: (a) a convivência com a música vanilla (B7) se resolve com `MuteCategory(..., true, true)` durante a escaramuça e `false` no fim e no `Shutdown`, sem gancho; (b) **os mundos do mod não põem `MusicManager`** (`worlds/ARC/ARC_Eden_Layers/default.layer:1-35`; os mundos são sub-cenas de `Eden.ent`/`Arland.ent`, `worlds/ARC/ARC_Eden.ent`), então se a música vanilla toca hoje depende de o mundo-pai trazer o gerenciador: é a primeira pergunta da S25. Se não houver, o agente acrescenta o prefab vanilla do gerenciador à camada (recurso, não `modded`), achado por `tools/rdb_lookup.py`.
2. **Há um caminho de som com fade por código, fora do gerenciador.** `SCR_SoundManagerModule.GetInstance(World)`, `CreateAudioSource(owner, SCR_AudioSourceConfiguration)`, `PlayAudioSource(SCR_AudioSource)`, `TerminateAudioSource(...)`; `SCR_AudioSource` tem `Play()`, `SetSignalValue(string name, float value)` e `Terminate(bool fadeOut = true)`; a configuração tem `m_sSoundProject`, `m_sSoundEventName`, `m_eFlags` [doc online]. O fade de saída existe pronto (`Terminate(true)`); o fade de entrada e o volume próprio só existem se o projeto de som (`.acp`) tiver um sinal de ganho. A trilha vanilla dificilmente tem um sinal "volume" livre; um `.acp` próprio que **referencia** os `.wav` vanilla por GUID (sem copiá-los) teria. Isso decide B3 e B6.
3. **A IA vanilla fala por uma fila própria, acessível ao script.** `SCR_AICommsHandler` tem `AddRequest(SCR_AITalkRequest)`, `SetMuted(bool)`, `SetSuspended(bool)`, `Reset()`, `CanBypass`, membros `m_VoNComponent` e `m_SignalsManagerComponent` [doc online]. `SCR_AITalkRequest(ECommunicationType type, IEntity entity, vector pos, int enumSignal, bool transmitIfNoReceivers, bool transmitIfPassenger, SCR_EAITalkRequestPreset preset)` [doc online; valores dos enums não estão na página]. Ou seja: o mod pode **pedir a um soldado aliado que diga uma fala vanilla** (contato, homem ferido etc.), com a voz e o sotaque da facção, pela rádio do esquadrão (`m_VoNComponent`), sem `modded` — desde que o `m_CommsHandler` do `SCR_AIUtilityComponent` seja público (pista já registrada pela `fase-3/E0`, S11, `fase-3/E0-provas-tecnicas.md:189`). O mesmo `SetMuted`/`SetSuspended` é o botão para a C9 (falas em dobro), se um dia for preciso.
4. **Dá para saber quando uma fala vanilla começa e acaba.** `SCR_CommunicationSoundComponent.GetOnSoundEventStarted()`/`GetOnSoundEventFinished()` (assinaturas `(eventName, AudioHandle, priority)` e `(..., bool terminated)`), `SoundEventPriority(eventName, int priority, bool ignoreQueue = false)` e o estático `SetSubtitiles()`/`ShowSubtitles(array<string> metadata)` [doc online]. A fila do rádio (C3) pode esperar o fim real da fala, e a S26 precisa ver se a legenda vanilla aparece junto (texto em dobro com o `Notify`).
5. **A habilidade da IA tem setter direto; o "fator de percepção" não serve como multiplicador fixo.** `SCR_AICombatComponent`: `SetAISkill(EAISkill)`, `GetAISkill()`, `GetAISkillDefault()`, `ResetAISkill()`, `SetPerceptionFactor(float)`, `GetPerceptionFactor()`, **`UpdatePerceptionFactor(PerceptionComponent, SCR_AIThreatSystem)`** (recalculado pelo estado de ameaça, com constantes `PERCEPTION_FACTOR_SAFE/VIGILANT/ALERTED/THREATENED`), `SetFireRateCoef(float, bool persistent)` [doc online]. O vanilla reescreve o fator de percepção sozinho; um `SetPerceptionFactor` na criação seria apagado na primeira mudança de ameaça. A tabela da PRG-03 (porcentagens) só se mapeia em níveis discretos de `EAISkill`, e o "tempo de reação" provavelmente vem junto do nível. É a S27.
6. **O piso do orçamento recusa toda tripulação pequena.** `AllowedSquadSize` devolve 0 quando o tamanho fica abaixo de `squadSizeMin` (`Director/ARC_DirectorModule.c:190-193`), e a `fase-4/E1` mantém o piso "nos três modos" (`fase-4/E1-base.md:203`). Os pisos são 4 ou 6 (`Config/ARC_Config.c:162-165`). Logo: o atirador de elite (1), a tripulação do helicóptero abatido (2) e o piloto da inserção (1 ou 2) **nunca passam** pela porta como está — e o helicóptero armado da `fase-4-1/E5` (piloto + até 2 artilheiros = 3, `fase-4-1/E5-helicoptero-de-ia.md:78-80`) também não. Defeito latente da 4.1 que a Fase 6 herda. Proposta: modo `CREW` (abaixo).
7. **Estrada tem API de consulta, não de rota.** `RoadNetworkManager.GetClosestRoad(vector, out BaseRoad, out float, bool skipNavlinks = false)`, `GetRoadsInAABB(min, max, out array<BaseRoad>)`, `GetReachableWaypointInRoad(agentPos, goalPos, range, out vector)` [doc online]. Não há `FindPath`. Para o comboio basta achar dois pontos de estrada nas bordas da área e mandar o esquadrão motorizado com waypoint de movimento: o motorista vanilla anda pela malha de veículos, que os mundos já carregam (`GM_Eden_vehicles.nmn`, `worlds/ARC/ARC_Eden_Layers/default.layer:13-18`).
8. **Existe um sistema de persistência vanilla, mas o perfil não deve usá-lo.** A lista de classes tem `PersistenceSystem`, `SaveGameManager`, `ReforgerSaveGameManager` etc. [doc online]. São do salvamento de mundo (Game Master/Conflict), não de um JSON de perfil. O caminho provado (`ARC_JsonFile`, `Config/ARC_JsonFile.c:18-41`) com `FileIO.CopyFile`/`DeleteFile` [apêndice §10] basta para uma gravação segura. `FileIO` não tem renomear no apêndice: a "troca atômica" vira **gravar temporário → reler e validar → copiar**.
9. **Controle (gamepad) é só configuração de entrada.** O patch `Configs/System/chimeraInputCommon.conf` não tem nenhuma fonte de controle (fato da pauta). A roda já escolhe por ângulo (`UI/ARC_CommandWheelPage.c:7-13`). Do lado da engine não há bloqueio; o custo é testar contexto por contexto. Sem o usuário jogando com controle, ninguém valida.

---

## A. Escopo, processo e estrutura

### A1 — Uma fase ou duas

**Veredito: aprovo (b).** Fase 6 = ATM-01, ATM-02 (com voz vanilla onde a S26 aprovar), PRG-01, PRG-03 e PRG-02 livre + conquista. Fase 6.1 = ATM-03, sobrevivência, caça ao oficial e AER-11. Motivo de engine: os itens da 6.1 dependem das provas de maior risco ainda não jogadas — S18 (IA voa), S16 (barragem), S6 (clique no mapa), portão do `PHYSICS` e as novas S29–S32. Os da Fase 6 dependem só de provas baratas e independentes (S25–S28), que rodam hoje.

### A2 — Quinta exceção ao portão

**Veredito: aprovo, molde da `D-121`.** E0 da Fase 6 e da 6.1 já, só sondas passivas ou com IA pelo orçamento, com `debugging.enabled`, no ramo `fase-6`. Nenhuma prova precisa de código das Fases 3–5.1: S25–S28 usam só o runtime, o diretor da Fase 1 e o mundo; S29–S32 usam o diretor e o catálogo atuais. O teste integrado da 6 só com as Fases 3 e 4 aprovadas; o da 6.1 só com a 6, a 4.1 aprovada e o portão do `PHYSICS` (se a S31 reprovar o piloto de IA).

### A3 — Portão de início da E1

**Veredito: aprovo (b), com um portão duro único: `fase-3/E1` no código.** Ela declara o `ARC_KillCredit` e o `m_OnKillCredited` (estatísticas, XP), o `WND` com `wounds.playerDamageScale` e `GetDownedTime(isPlayer)` (dois dos seis parâmetros da PRG-03) e o `m_OnCharacterDowned` (rádio). Todo o resto é mole: cada assinatura de evento das Fases 4, 4.1, 5 e 5.1 é feita **dentro de `if (events.m_OnX)`** só quando o campo existe no `ARC_Events`. Como o Enforce Script não tem reflexão barata, isso quer dizer, na prática: o assinante de cada evento futuro fica num arquivo `ATM`/`PRG` à parte e só é ligado (por uma linha no `Init`) na etapa da fase que declarar o evento; enquanto não existir, o log diz `[ARC][PRG] Source missing src=<evento> phase=<n>` uma vez por partida. A (c) (a Fase 6 declarar os eventos) continua proibida pela `D-89`/`D-108`.

### A4 — Ordem das etapas

**Veredito: aprovo a ordem da pauta, com dois ajustes.** A dificuldade fica em E2, porque mexe no equilíbrio de tudo o que vier depois e é barata (setter direto, achado 5). O `ARC_Radio` (repasse puro) vai para a E1, para a migração dos textos acontecer antes de qualquer fala nova. Ordem final no fim deste parecer.

### A5 — Módulos

**Veredito: (b) com ajustes técnicos.**
- **`ATM`** (Fase 6): música e rádio no `ARC_Core`, tick 0,25 s, sem dependência dura (sem `ESC` ainda há jogador, percepção do próprio esquadrão — que some sem `ESC` — e dano).
- **`ARC_Difficulty`**: **serviço do core, não módulo** (G9). Ele precisa valer mesmo com `PRG` desligado, porque a IA nasce no `ESC` e o dano é do `WND`. É um objeto montado no `StartSkirmish` a partir de `setup.difficulty` e do `config.json`, lido por `ARC_SquadFactory`, `WND` e `REQ`. Sem tick.
- **`ARC_ModeRules`**: idem, serviço do core montado no `StartSkirmish` (F2).
- **`PRG`** (o atual, `Assists/ARC_AssistsModule.c:6-13`) cresce com perfil, XP, medalhas e desbloqueios. Tick 2 s continua bom: tudo chega por evento.
- **`EVT`** (6.1): módulo próprio, dependência dura do `ESC` (só ele cria IA), registrado depois do `MSN`. Não pôr no `ESC`: o diretor já tem 666 linhas (`Director/ARC_DirectorModule.c`) e cada evento tem estado próprio.
- **`INS`** (6.1, AER-11): módulo próprio, dependência dura do `ESC` (orçamento), mole do `REQ` (custo e item do F6) e do `AER` (piloto de plano B). Registrado depois do `EVT`. A aeronave e a tripulação ficam numa classe sem tick comum com o `SEQ` (H10).
- Ordem de registro: `... AAA, MSN, ATM, EVT, INS`.

### A6 — Nada global

**Veredito: confirmo.** Nenhum `ARC_GlobalModule` novo. A música e o rádio leem o diretor, os setores e a percepção, que só existem com o core. O `MuteCategory` da música vanilla (achado 1) só é chamado com o core em `RUNNING` e é desfeito no `EndSkirmish`, no `Shutdown` e no `OnSkirmishDetached`: fora da escaramuça o jogo fica intocado (`D-37`).

### A7 — Pontos de entrada

**Veredito: "nenhum `modded` novo" é viável.**

| Necessidade | Caminho sem `modded` | Fonte |
|---|---|---|
| Tocar e trocar música | `ChimeraWorld.GetMusicManager()` + `Play`/`Stop`/`MuteCategory`, ou `SCR_SoundManagerModule` + `SCR_AudioSource` | achados 1 e 2 |
| Calar a música vanilla | `MusicManager.MuteCategory(cat, true, true)` | achado 1 |
| Habilidade da IA | `SCR_AICombatComponent.SetAISkill` no nascimento, no `ARC_SquadFactory` | achado 5; `Director/ARC_SquadFactory.c:48-56`, `:115`, `:183-189` |
| Voz da IA | `SCR_AICommsHandler.AddRequest` pelo componente de utilidade do agente | achado 3 |
| Dano no jogador | `HijackDamageHandling` do `WND` (Fase 3, item 7 da `01` §4.1, já na lista) | `D-90` |
| Perfil | `ARC_JsonFile` + `FileIO` | achado 8 |

Se o `m_CommsHandler` for protegido, o plano B é texto + bipe de interface (`SCR_UISoundEntity.SoundEvent`, `Flight/ARC_FlightHud.c:273`), **nunca** um `modded SCR_AIUtilityComponent`. Se o `MusicManager.Play` não aceitar nomes vanilla fora da avaliação, o plano B é o `SCR_AudioSource` (achado 2), também sem gancho.

Uma ressalva: novas classes `ARC_*Music : ScriptedMusic` (se a S25 mostrar que o caminho "do jogo" é dar ao gerenciador uma música que decide `ShouldPlay()` lendo o `ATM`) **não são `modded`**: são subclasses novas, ligadas por um prefab próprio do gerenciador que herda o vanilla. Entram como recurso, não como ponto de entrada.

### A8 — Eventos e serviços novos

**Veredito: serviço `ARC_Radio` no runtime para as falas, eventos para os fatos.**
- **`ARC_Radio.Say(ARC_ERadioPrio prio, string locKey, array<string> args, IEntity speaker = null, string speakerLabel = "", int voiceHint = -1)`**, no runtime, como o `ARC_Notify`. Sem `ATM` ligado (ou sem `ARC_Core`), é um repasse puro para `Notify.Show(ARC_Loc.T(...))` — o texto sai exatamente como hoje. Com `ATM` ligado, o `ATM` se registra como "transmissor" do serviço e a fala entra na fila. Assim os módulos (`INF`, `ART`, `FRT`, `SEQ`, `MSN`, `EVT`, `INS`) têm **um caminho só em todas as combinações** (C4) e não conhecem o `ATM` (`01` §5.3).
- Por que não `m_OnCommandIssued`: um evento por tipo de fala multiplica eventos sem ganho; o que o `ATM` precisa é a frase, a prioridade e quem fala, que só o módulo de origem sabe. Os eventos de fato que já existem (setor, caído, míssil, apoio) continuam sendo assinados pelo `ATM` para falas que nenhum módulo diz hoje.
- Eventos novos (um escritor cada, `D-108`): `m_OnProfileChanged(int level, int xpTotal)` e `m_OnMedalAwarded(string id)` (`PRG`, disparados só no fim da escaramuça, §1.4), `m_OnRandomEventChanged(int id, int type, int state, vector pos)` (`EVT`, 6.1), `m_OnInsertionChanged(int state, vector pos)` (`INS`, 6.1). O `REQ` assina o do `EVT` para pagar o motivo novo `EVENT`.

### A9 — Provas da E0

**Veredito: sonda nova `Meta/ARC_MetaProbe.c`**, molde do `ARC_BattleProbe` (`debugging.metaProbe = "S25,S26,..."` ou `"all"`), tick chamado pelo `ARC_Core`. Lista e critérios na seção "Etapas". Numeração: S25–S32 e P17–P18.

### A10 — Combinações desligadas

| Desligado | Efeito técnico |
|---|---|
| `modules.atm` | `ARC_Radio` repassa ao `Notify` (texto de hoje); nenhuma música do mod; **nenhum `MuteCategory`** (a música vanilla, se houver, volta a tocar) |
| `assists.dynamicMusic` | sem música do mod e sem `MuteCategory` (decisão técnica: calar o vanilla só se o mod puser outra no lugar); rádio igual |
| `assists.radioSubtitles` | C6: só some o texto das falas que tiveram voz confirmada pelo `GetOnSoundEventStarted`; sem voz, o texto sai |
| `modules.prg` | sem perfil, XP e medalhas; **dificuldade continua** (serviço do core) |
| `modules.evt` | sem eventos; nada mais muda |
| `REQ` ausente | dificuldade sem a linha de PR; XP pela tabela própria (E5) continua |
| `WND` ausente | dificuldade sem dano e sem tempo de caído (log uma vez `Difficulty partial missing=WND`) |
| `ESC` ausente | dificuldade sem efeito na IA; música sem a parte de percepção; `EVT` e `INS` não registram |

---

## B. Música dinâmica (ATM-01)

### B1 — Fonte

**Veredito técnico: (a) é viável e é o único caminho sem `H-xx`.** As músicas vanilla são eventos de som dentro de projetos `.acp` referenciados pelo `ScriptedMusic.SetName` [doc online]; tocá-las por nome ou por projeto + evento não copia nenhum arquivo. Procedimento estático da S25: `python tools/vanilla.py grep "ScriptedMusic\|SCR_.*Music" --glob "*.c" --limit 40`, `python tools/vanilla.py grep "Music" --glob "*.conf" --limit 60`, `python tools/rdb_lookup.py --regex "(?i)music.*\.(acp|et|conf)$" --limit 100`. Registrar quantos eventos existem e se algum nome sugere combate ("combat", "action", "tension"). **Risco:** a trilha do Reforger é curta e quase toda ambiente/menu; pode não haver três peças com caráter de "exploração/tensão/combate" — aí os três níveis são a mesma família de faixas com volume diferente (B2).

### B2 — Camadas ou faixas

**Veredito: (a) uma faixa por nível, troca cruzada.** Camadas sincronizadas exigiriam arquivos próprios cortados no mesmo andamento; não há API de sincronia de dois `AudioHandle` que eu tenha visto. Se só houver 1–2 faixas de caráter, o nível "tensão" pode ser a faixa de combate com o sinal de ganho a 0,5 (só no caminho M3 abaixo).

### B3 — Como tocar e fazer o fade

Três caminhos, nesta ordem de preferência técnica:

| Caminho | Peças | Fade | Volume do jogo | Volume próprio | Risco |
|---|---|---|---|---|---|
| **M1** `MusicManager` | `GetMusicManager()`, `Play(nome)`, `Stop(nome)`, `MuteCategory` | o que o gerenciador fizer na troca [a provar] | sim (categoria de música) | não | o gerenciador pode não existir no mundo; `Play` pode ignorar a categoria mudada; a avaliação automática pode trocar a faixa por cima |
| **M2** `SCR_AudioSource` com `.acp` vanilla | `SCR_SoundManagerModule.GetInstance(world)`, `CreateAudioSource(owner, cfg)`, `PlayAudioSource`, `Terminate(true)` | saída sim (`Terminate(fadeOut)`); entrada a provar | depende da categoria do `.acp` [a provar] | não, salvo sinal de ganho no `.acp` | dono do som: a câmera/jogador; trocar de corpo pode cortar o som se o dono for o corpo |
| **M3** `.acp` próprio que referencia os `.wav` vanilla, com sinal `ARC_MusicGain` | M2 + `SCR_AudioSource.SetSignalValue("ARC_MusicGain", g)` a 10 Hz só durante a troca | entrada e saída, ≥ 4 s, exato | sim, se o `.acp` usar a categoria de música | **sim** | criar `.acp` por texto pode não ser possível (formato [não verificado]); senão vira `H-xx` no editor de áudio |

**Recomendação:** a S25 testa M1 e M2 e lê se o formato `.acp` é texto. Padrão da E5: o primeiro que passar no critério "troca audível com fade ≥ 4 s" (o agente mede por `GetOnSound…`/tempo do log e o usuário confirma de ouvido na sessão livre). Se nenhum fizer fade de entrada, **a troca acontece com o fade de saída do vanilla e a nova faixa entra depois de 4 s de silêncio** — é "suave" e cumpre os 4 s sem API de volume; desvio menor registrado. O dono do som (M2/M3) é a entidade da câmera do jogador ou um `GenericEntity` do mod criado na origem do jogador e movido a 2 Hz — **nunca o corpo** (a troca de corpo o apagaria).

### B4 — Medida de intensidade

**Veredito: três fontes baratas, nenhuma por quadro, nenhuma por arma do mundo.**
1. **Inimigos detectados:** reusar a coleta do `ARC_EnemyIntel` (`UI/ARC_EnemyIntel.c:1-20`, `:132`): ela já lê a percepção dos aliados a cada `flight.intelUpdateSec`. O `ATM` só pergunta "quantos marcadores e o mais próximo" por um getter estático novo, sem segunda varredura. Sem o HUD de intel ligado, o `ATM` faz a mesma leitura só para o esquadrão do jogador (≤ 8 percepções, `perc.GetTargetsList(..., ENEMY)` [apêndice §6]).
2. **Dano recebido:** variação de `GetHealthScaled()` do corpo do jogador a 1 Hz (o mesmo getter já compila no mod, `Flight/ARC_FlightModule.c:722`). Com `WND` (Fase 3), assinar o evento de golpe dele, se houver.
3. **Tiros e explosões próximos:** o `SCR_AIThreatSystem` do esquadrão do jogador já agrega supressão, tiros e explosões ao redor (o vanilla mede, `D-96`), e o `UpdatePerceptionFactor` recebe esse sistema (achado 5). Ler o **estado de ameaça** dos membros do esquadrão a 1 Hz (≥ `ALERTED` = tiros por perto; `THREATENED` = sob fogo) [API: getter do estado; `vanilla.py class SCR_AIThreatSystem`]. Mais: os tiros do próprio jogador por `GetOnWeaponFired` da arma atual (padrão provado, `Support/ARC_MortarTeam.c:119-126`), reassinado na troca de corpo. Sem nenhum gancho global de explosão: **não seguir todas as armas do mundo** (B4 da pauta, correto).

Nota 0–100 em janela deslizante de 20 s, guardada como 20 baldes de 1 s (array fixo, sem alocação). Histerese e regras na E5.

### B5 — Regras da troca

Técnico: subir na hora (respeitando 15 s), descer só depois de `atm.music.downDelaySec` abaixo do limiar. Com `ARC_PanelMenu.IsPanelOpen()` (já existe), congela o nível. Tela de troca por morte: `Stop` com fade (o vanilla pode querer tocar `SCR_DeathMusic` na categoria que o mod calou — a S25 registra a categoria dela). [U] o resto.

### B6 — Volume

**Veredito técnico:** o volume da categoria de música do jogo vale em M1 e, se o `.acp` for de música, em M2/M3 — é o "volume próprio no menu de áudio" que a especificação pede, sem o mod mexer em configuração do jogo. Uma chave `atm.music.volume` só tem efeito em M3 (sinal de ganho). **Nunca** escrever o volume global do jogo (configuração do usuário; [não verificado] se há API, e não deve ser usada). Se a escolha final for M1/M2, a linha de volume no F11 não aparece (registrar desvio parcial de B6-c).

### B7 — Convivência

`MuteCategory(Ambient, true, true)` e, se a S25 mostrar a morte/renascimento tocando em `Misc`, também `Misc`, só com a música do mod ativa. Desfazer em quatro saídas (fim, `Shutdown`, `OnSkirmishDetached`, `dynamicMusic` desligada no F11). Log `[ARC][ATM] Vanilla music muted=<cats>`/`restored`.

### B8 — Desempenho

Nota a 1 Hz, sinal a 10 Hz só durante a troca, uma fonte tocando (duas só na troca cruzada, ≤ 8 s), parar e soltar no fim. Sem traçado.

---

## C. Rádio, falas e legendas (ATM-02)

### C1 — Fonte da voz

**Veredito técnico:**
- **(a) falas da IA vanilla: viável sem gancho**, pelo `SCR_AICommsHandler.AddRequest(new SCR_AITalkRequest(type, entity, pos, enumSignal, transmitIfNoReceivers, transmitIfPassenger, preset))` num soldado aliado (achado 3). Cobre só o vocabulário que a IA vanilla já tem (os valores de `ECommunicationType`: `python tools/vanilla.py enum ECommunicationType` e `enum SCR_EAITalkRequestPreset`). A S26 lista, toca três tipos e mede se a fala sai, quem ouve (a fala vai pelo VoN do soldado: o jogador precisa estar no mesmo canal de rádio do esquadrão [não verificado]) e se vem legenda vanilla junto.
- **(b) mensagens do QG do Conflict: viável com risco alto.** As classes existem (`SCR_CampaignRadioMsg`, `SCR_CampaignSoundComponent`, `SCR_ChatMessageRadioProtocol` [doc online]), mas a voz do QG costuma depender de sinais de indicativo (companhia, pelotão) e de base; tocar o evento solto por `SCR_SoundManagerModule.CreateAndPlayAudioSource(owner, cfg)` pode sair mudo ou dizer o nome de base errado. A S26 tenta 2 eventos ("base capturada", "reforços"); se falhar, (c).
- **(c) texto + bipe de interface**: sempre viável (`SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.*)`, apêndice §14). Os sons com cara de rádio da `SCR_SoundEvent` são poucos (a sabatina 8 só achou ritmos de bipe, `16a-...:23`); a S26 lista os candidatos.
- (d) fora de escopo técnico até o usuário fornecer arquivos.

### C2 — Quais eventos falam

[U]. Técnico: cada fala tem **uma** fonte (evento ou `ARC_Radio.Say` do módulo dono); nenhuma fala sai de `m_OnKillCredited` (C8). O "contato" do esquadrão usa a transição "esquadrão do jogador passou de 0 para ≥ 1 inimigo visto há < 5 s" lida na mesma coleta do B4, com recarga de 30 s.

### C3 — Fila e prioridade

**Veredito:** uma fala por vez. Classe maior **não interrompe** uma voz em curso (cortar uma `AudioHandle` vanilla no meio soa pior e o `Terminate` é do caminho M2); ela passa à frente da fila e sai quando a atual acaba (fim real pelo `GetOnSoundEventFinished`, ou duração fixa do texto). Exceção: `THREAT` sem voz sai **na hora** como linha do `Notify` (o `Notify` aceita 4 linhas simultâneas). Descarte de `AMBIENT`/`SECTOR` com mais de 5 s na fila; teto de 6 itens; mesma chave + mesmos argumentos em menos de `atm.radio.dedupSec` vira uma. Tick 0,25 s.

### C4 — Migração

Um caminho: todo texto de "rádio" de hoje (`Command/ARC_SquadCommandModule.c:345`, `:358`, `:464`, `:509`; `Support/ARC_FireSupportModule.c:871`) troca `GetNotify().Show(ARC_Loc.T(k))` por `ARC_Radio.Say(prio, k, ...)`. Com o `ATM` desligado, o repasse dá exatamente o texto de hoje. Não são código herdado do `CLD_RIS`: sem testes de ouro (fato da pauta).

### C5 — Legenda

**Veredito: `Notify`, com prefixo de quem fala.** Uma camada nova de legenda violaria a `D-12` sem ganho técnico. Pede uma alteração pequena no `ARC_Notify`: `Show(text, durationSec)` já aceita duração (`UI/ARC_Notify.c:38`); a legenda usa a duração da fala (fim real, com teto de 6 s).

### C6 — Legendas desligadas

**Veredito: a chave só esconde o texto de fala com voz confirmada.** "Confirmada" = o `GetOnSoundEventStarted` do soldado disparou para aquele pedido dentro de 1 s; senão o texto sai mesmo com a chave desligada. Tecnicamente é o único jeito de não perder informação quando a voz falha em silêncio.

### C7 — Quem fala

Técnico: a voz vanilla sai do soldado escolhido (sotaque da facção automático). Para o QG não há corpo: (b) por `CreateAndPlayAudioSource` com dono = jogador, ou texto. Rótulo do texto: nome do soldado não é garantido pela API vista; `SCR_CallsignCharacterComponent`/`SCR_CallsignGroupComponent` existem [doc online] — a S26 lê o indicativo do esquadrão do jogador para o prefixo ("Alfa-1-2"); plano B: "Esquadrão"/"QG".

### C8 — §1.4

Confirmo: nenhuma assinatura do `m_OnKillCredited` no `ATM`; verificação por `grep -n "OnKillCredited" scripts/Game/ARC/Atmosphere/` vazio no quadro da E4. **E um risco técnico novo:** pedir ao soldado aliado uma fala vanilla de tipo "inimigo abatido" (se existir em `ECommunicationType`) seria confirmação de abate; a lista branca de tipos do `ATM` exclui todo tipo com "kill/killed/down/neutralized" no nome, conferido na S26.

### C9 — Falas em dobro

**Veredito: não mexer no vanilla (padrão da pauta) e não pedir ao vanilla o que ele já diz sozinho.** A S26 conta, por 5 min de combate, quantas falas vanilla espontâneas o esquadrão do jogador solta (`GetOnSoundEventStarted` nos membros) e de que tipos. O `ATM` só usa a voz vanilla para tipos que o vanilla **não** soltou no período. `SetMuted` fica só como plano B registrado, se o usuário reclamar.

---

## D. Eventos aleatórios (ATM-03, 6.1) — só viabilidade

| Evento | Peças da engine | Risco | Prova |
|---|---|---|---|
| Comboio | `RoadNetworkManager.GetRoadsInAABB`/`GetClosestRoad` (como obter o gerenciador: `vanilla.py find GetRoadNetworkManager` [API]), `BaseRoad` (pontos da estrada [API]); `SpawnMotorized` (`Director/ARC_SquadFactory.c:70`) com waypoint de movimento | médio: a IA dirige em fila? a malha de veículo cobre a área? | S29 |
| Bombardeio | barragem sem IA da `D-118` (S16) | herdado da S16 | — |
| Helicóptero abatido | criar o prefab e `SetHealthScaled(0)` [apêndice §5] fora da vista; ou um prefab de destroço (`rdb_lookup.py --regex "(?i)wreck"`) | médio: a destruição pode explodir, pegar fogo, matar a tripulação ao lado ou deixar nada | S32 |
| Atirador | o catálogo exclui o atirador (`Content/ARC_ContentRules.c:22`, `:71-72`): precisa de lista própria `m_aSharpshooters` por facção; ponto alto por amostragem de altura (sem traçado) e linha de visão por traçado do orçamento do diretor (`01` §13); revelação por `GetOnWeaponFired` (padrão do morteiro) | baixo | — |
| Contra-ataque | onda dirigida da ESC-05 (`Director/ARC_ContactTracker.c:1-5`, `World/ARC_PositionFinder.c:95`) + `m_OnSectorOwnerChanged` (Fase 4) | baixo | — |

**D3 (teto):** os inimigos do evento são esquadrões do diretor criados por uma porta nova `DirectorModule.SpawnOwnedSquad(owner, kind, pos, size, target)`, que chama `AllowedSquadSize(..., DIRECTOR)` e registra o `ARC_Squad` com `m_sOwner = "EVT"` fora do planejador (molde do `m_bPlayerFollower`, `D-112`). Assim valem a limpeza, o `m_OnSquadSpawned`, o teto e a dificuldade (que se aplica no nascimento, G1). Atirador (1) e tripulação abatida (2): modo `CREW` (achado 6). **Clima:** a pauta cita mudança de tempo como evento; não está na tabela da ATM-03 (especificação, linhas 559-569). `ForceWeatherTo(..., transitionDuration)` [apêndice §2] permitiria, mas seria funcionalidade fora da especificação: fora.

---

## E. Perfil persistente (PRG-01)

### E1 — Arquivo e segurança

**Veredito: gravação em quatro passos, só com chamadas do apêndice §10.**

```c
// Meta/ARC_ProfileStore.c (PRG-01-T?), esboço — so FileIO e ARC_JsonFile provados
static bool SaveSafe(ARC_Profile p)
{
	string tmp = DIR + "/profile.tmp.json";
	if (!ARC_JsonFile.Save(tmp, p))                 // 1. grava o temporario
		return false;
	ARC_Profile check = new ARC_Profile();
	if (!ARC_JsonFile.TryLoad(tmp, check) || check.saveSeq != p.saveSeq)   // 2. rele e confere
		return false;                               //    (o arquivo bom continua intocado)
	if (FileIO.FileExists(PATH))
		FileIO.CopyFile(PATH, DIR + "/profile.bak.json");   // 3. guarda a ultima boa
	bool ok = FileIO.CopyFile(tmp, PATH);           // 4. troca
	FileIO.DeleteFile(tmp);
	return ok;
}
```

Carga: `profile.json` → se falhar, `profile.bak.json` (aviso `prg.profile_restored`) → se falhar, `profile.tmp.json` → se falhar, `.corrupt.json` + perfil novo + aviso (RNF-09). `version` e `saveSeq` no DTO; migração por `version` no `Validate()`. O `TryLoad` é a função que falta em `ARC_JsonFile` (hoje a carga está repetida em `Config/ARC_Settings.c:104-125` e `Config/ARC_Config.c:641-667`): extrair sem mudar comportamento.

**Riscos de API para a S28:** (1) serializar `ref array<ref T>` e `map<string,int>` pelo `SCR_JsonSaveContext` — nenhum DTO do mod tem lista de objetos hoje (`grep "ref array" Config/` vazio); plano B: listas paralelas de primitivos (`array<string> weaponKeys; array<int> weaponKills;`); (2) `CopyFile` sobrescreve o destino? (o `BackupCorrupt` já assume que sim, `Config/ARC_JsonFile.c:36-41`, mas nunca foi exercitado com destino existente); plano B: `DeleteFile(destino)` antes; (3) custo de gravação de um perfil de 30 KB (`System.GetTickCount` antes/depois).

### E2 — Quando gravar

**Veredito:** no `EndSkirmish` (`Core/ARC_Core.c:531`), no `DECIDED` (Fase 4), a cada `profile.autosaveSec` (padrão 300) **num tick do `PRG` sem outra gravação** e no `ARC_Core.Destroy` (chamado pelo `OnGameEnd`, `Core/ARC_Hooks.c:17-22`) — antes de soltar os módulos. Risco: gravar arquivo durante o encerramento do jogo [não verificado]; a S28 grava e confere no `OnGameEnd` de uma sessão real. Nunca no `OnUpdate` por quadro; nunca com um painel do `PanelMenu` sendo desenhado no mesmo quadro (custo).

### E3 — Estatísticas: fontes técnicas

| Estatística | Fonte | Sem a fonte |
|---|---|---|
| abates por tipo de alvo | `m_OnKillCredited(victim, reason, factor)` (Fase 3) + classe da vítima (personagem / `ARC_VehicleClass`, Fase 4) | sem contagem, `Source missing` |
| abates por arma | o evento não traz arma. **Proposta:** `ARC_KillCredit` guarda, no momento do crédito, a chave da arma do instigador (prefab do `damageSource` visto no `HijackDamageHandling` do `WND`, ou `GetCurrentWeapon()` do gerenciador de armas do jogador como plano B [API]) e expõe `ARC_KillCredit.GetLastWeaponKey()`, válido só durante o `Invoke`. Não muda a assinatura do evento da `D-89` | só por tipo |
| mortes | `m_OnPlayerKilled` (existe, `Core/ARC_Events.c:44`) | — |
| setores, vitórias | `m_OnSectorOwnerChanged`, `m_OnSkirmishDecided` (Fase 4) | zero |
| tempo de voo | `ARC_FlightModule.GetFlightSeconds()` (Fase 5) lido no fim | zero |
| missões, resgates | `m_OnAirMissionChanged(DONE)` (5.1), `m_OnCharacterRevived` (Fase 3) | zero |

### E4–E9

[U] e regras de §1.4; nada de engine além de: medalhas e XP calculados por evento durante a partida, **mostrados** só no fim (`ARC_ResultPage`) e na página de perfil. A E7 (camuflagem) tem risco técnico alto: trocar a roupa de um corpo vivo é mexer no inventário de vestimenta [API, `SCR_CharacterInventoryStorageComponent`/`EquipedLoadoutStorageComponent` — não verificado], refeito a cada troca de corpo, e conflita com a `D-116`. Viável só como "a variante de facção do corpo" já escolhida no nascimento do **reforço do jogador** (outro prefab de personagem da mesma função), sem trocar roupa: aí é só escolha de prefab no `ARC_SquadFactory`. Recomendo isso como única forma técnica de "camuflagem" (a confirmar com o usuário).

### E10 — Conteúdo de mods

Chave de arma = caminho do prefab (`ResourceName`), não GUID solto; exibir só se `Resource.Load(k).IsValid()` (padrão usado no `ARC_SquadFactory.c:43-46`).

---

## F. Modos (PRG-02) — só viabilidade

- **F2:** `ARC_ModeRules` como serviço do core, montado em `StartSkirmish` (`Core/ARC_Core.c:165`), que já entrega o `setup` a todos os módulos. Nenhuma API.
- **F4 (conquista):** a posse inicial é do `FRT` (único escritor do `SetOwner`, `D-108`): o `FRT` lê `rules.initialPlayerSectors` no `OnSkirmishStart`. O "ondas crescem" é só o intervalo e o tamanho que o `ESC` já tem (`Config/ARC_Config.c:121-165`), multiplicados por um fator das regras: sem API nova.
- **F5 (sobrevivência, 6.1):** sem `FRT`, ninguém pode escrever donos (`D-108`); o setor defendido é lido do `ARC_SectorGrid` como "célula da onda", não como posse. Ondas crescem até o teto (`D-34`).
- **F6 (caça, 6.1):** "capturar" não tem mecânica vanilla que eu tenha achado; "interrogar caído" é ação nova sobre `ARC_Util.IsDowned` (Fase 3); "documentos" = item no chão [API: prefab de item de inteligência no conteúdo, `rdb_lookup.py --regex "(?i)(intel|document)"`]. Técnico: a (b) simplificada da pauta.

---

## G. Dificuldade (PRG-03)

### G1 — Precisão e reação

**Veredito: (a) níveis discretos de `EAISkill`, aplicados no nascimento, só ao inimigo.**
- Caminho: `SCR_AICombatComponent comb = SCR_AICombatComponent.Cast(ch.FindComponent(SCR_AICombatComponent)); if (comb) comb.SetAISkill(level);` [doc online; `vanilla.py class SCR_AICombatComponent` confirma se o componente fica no personagem ou no agente]. Valores do enum: `python tools/vanilla.py enum EAISkill`. Mapeamento: "Difícil" = `GetAISkillDefault()` (não força nada), "Normal" e "Fácil" = um e dois níveis abaixo do padrão, conforme a S27.
- **Ponto único:** `ARC_Difficulty.ApplyToAi(IEntity ch, string faction)`, chamado nos três caminhos de criação do `ARC_SquadFactory` (`:48-56`, `:115-121`, `:183-189`). Todo soldado do diretor, do `ART` (`SpawnCrew`, `Director/ARC_DirectorModule.c:160-163`) e dos eventos passa ali. **A tripulação criada direto nos assentos pela `fase-4-1/E5` (`SpawnCharacterInCompartment`) não passa** — a E2 acrescenta `ApplyToAi` no `SEQ` e no `INS`, e o quadro da E2 confere por `grep -n "SpawnCharacterInCompartment\|SpawnAt" scripts/Game/ARC` que cada criação de personagem chama `ApplyToAi` (lista fechada no registro).
- **Reação:** não usar `SetPerceptionFactor` fixo (achado 5: o vanilla recalcula). A S27 mede se o nível de habilidade muda o tempo até o primeiro tiro. Se mudar, a linha "reação" da tabela vira o mesmo botão (desvio registrado: um parâmetro físico para duas linhas). Se não mudar, plano B: `SetPerceptionFactor(GetPerceptionFactor() × k)` reaplicado no rodízio do `ESC` a 1 Hz só para esquadrões a até 300 m do jogador (custo O(soldados próximos)); plano C: nada, desvio.
- `SetFireRateCoef` **não** entra: cadência não é precisão, e o `BHV` (Fase 3) já mexe na cadência para a supressão (`D-96`); dois escritores do mesmo coeficiente.
- **Persistência do nível:** o vanilla pode reaplicar o padrão (`ResetAISkill`) em algum evento (troca de grupo, Game Master). A S27 relê 60 s e 180 s depois.

### G2–G4

- **G2:** `WND.GetDownedTime(isPlayer)` e `wounds.playerDamageScale` (Fase 3) recebem o fator do `ARC_Difficulty` (só jogador, padrão da pauta). Sem `WND`, sem efeito (A10).
- **G3:** `req.earnMultiplier` (Fase 4, aplicado em `Earn`) × fator de PR da dificuldade; XP × fator de XP no `PRG`.
- **G4: (b) multiplicar** é o único que não apaga a edição do usuário no `config.json` e não muda as fases já calibradas quando o preset é "Normal = 1,0". Tecnicamente aprovo (b): os presets guardam **fatores** (`difficulty.easy.playerDamage = 0.6` etc.) aplicados sobre as chaves das Fases 3 e 4.

### G7, G8, G9

- **G7:** a habilidade fica no soldado já nascido; mudar no meio exigiria varrer todos (barato, mas a especificação não pede): só no recomeço. Confirmo.
- **G8:** aliados com o padrão: tecnicamente é não chamar `ApplyToAi` para a facção do jogador.
- **G9:** serviço do core (A5).

---

## H. Inserção por helicóptero (AER-11, 6.1)

### H1 — Quem pilota

**Veredito: (c) `insertion.pilot = "AUTO"`, com uma prova nova (S31) que a S18 não cobre.** A S18 só mede decolar, voar 500 m e manter altura (`fase-4-1/E0-provas-tecnicas.md:123-143`). A inserção precisa de **pousar num ponto escolhido, esperar com o motor ligado, decolar com passageiros, pousar de novo**. Isso é outra capacidade da IA vanilla [não verificado; há `AIHelicopterMovementComponent` e `AIFlyingMovementComponent` na lista de classes, sem métodos próprios expostos (`GetCurrentPath`, `RequestFollowPathOfEntity`, `HasCompletedRequest` são herdados), e nenhum waypoint de pouso com nome visível; existem `HelipadComponent` e `SCR_BoardingWaypoint`/`SCR_BoardingTimedWaypoint`]. Plano A: piloto IA com waypoint de movimento até o ponto e um waypoint de desembarque/espera que faça a IA pousar (a S31 descobre qual). Plano B: a sessão destacada do `AER` (`D-114`) com `FLY_TO` (Fase 2.1 E6) até o ponto e `AUTOLAND` (Fase 2) — **todas as peças já existem no papel**, mas pedem o portão do `PHYSICS` e a `fase-2-1/E6` no código. Sem os dois: AER-11 indisponível (`why = "no_pilot"`).

### H2 — A aeronave é do jogador?

**Veredito: não é, e isso pede três guardas técnicas** (com o plano B, piloto `AER`, o assento do piloto fica **vazio** com o jogador a bordo):
1. **`D-114` precisa de redação nova:** "sem o jogador no assento do piloto" em vez de "sem o jogador a bordo"; a destacada continua a única sessão daquela aeronave.
2. **A sessão do jogador não pode abrir nessa aeronave.** Hoje, com o jogador num assento de passageiro e o piloto vazio, o `DoTick` cai em `IDLE` (`Flight/ARC_FlightModule.c:233-252`), mas o N do passageiro liga a órbita (`D-73`) e o ciclo U/Y **pula só assentos ocupados** (`Flight/ARC_SeatSwitcher.c:88`, `:101`): o jogador poderia entrar no piloto vazio. Guarda: `ARC_FlightModule.IsDetachedVehicle(vehicle)` → sem sessão, sem teclas do voo, ciclo de assentos desligado nessa aeronave. Se o jogador entrar no piloto pelo vanilla mesmo assim, a inserção termina com `pilot_taken` (molde da `fase-4-1/E5`, T13) e o voo passa a ser do jogador.
3. **Registro da Fase 5:** a `D-126` registra "as que o jogador embarcou; nunca a de apoio". A de inserção é de apoio: a regra deve dizer "**a de apoio nunca entra, mesmo com o jogador a bordo**", senão ganha barra, faixas e `ARC_AircraftContext` (despistador). Guarda por marca (`ARC_AircraftRegistry.ExcludeSupport(vehicleId)`), escrita pelo `INS`/`SEQ` ao criar.

Com o plano A (piloto IA), o assento do piloto está ocupado, o `DoTick` solta com `pilot_taken`/`IDLE` como hoje, e só a guarda 3 importa.

### H3–H4

[U]. Técnico: sem a S6, o destino é o marcador do jogador no mapa (`World/ARC_MapMarkers.c:10-20`, provado). Destino válido: `ARC_LandingZoneFinder` (Fase 2, `Flight/ARC_LandingZoneFinder.c`) em passos, a até 150 m do ponto; serve aos dois pilotos (no A, o ponto achado vira o waypoint).

### H5 — Embarque

O esquadrão já embarca por waypoint (`Command/ARC_SquadCommandModule.c:407-424`, `SCR_BoardingEntityWaypoint.SetEntity` [apêndice §4]). **[API]** se a IA usa os assentos `CARGO` de helicóptero de outro grupo (S31). Capacidade: contar `CARGO` livres pelo `BaseCompartmentManagerComponent.GetCompartments` [apêndice §5] antes de pedir; quem não cabe fica, com fala.

### H6 — Rota

BFS sobre a grade de setores (`ARC_SectorGrid`, adjacência existe desde a Fase 1) evitando células inimigas; 2–5 pontos de passagem. Piloto IA: waypoints de movimento em sequência [altura do waypoint: API da S18]. Piloto `AER`: `FLY_TO` encadeado ponto a ponto pelo `INS`. "Zona sob fogo": inimigo visto a até 150 m do ponto pela coleta do B4 → `ARC_Radio.Say(THREAT, ...)`.

### H7 — Desembarque

Corda: a S30 (estática) quase certamente reprova [não verificado: não conheço animação de corda no conteúdo 1.9]. Pouso rápido ≤ 5 s: no `AER` é o `AUTOLAND` + temporizador; na IA é o tempo de espera do waypoint (`SCR_TimedWaypoint.SetHoldingTime` [apêndice §4], se a S31 mostrar que a IA espera no chão). O jogador desce pela tecla vanilla; o esquadrão pela ordem `WP_GET_OUT` (existe).

### H8 — Teto

Modo `CREW` (achado 6) + reserva do dono `"INS"`. Com piloto `AER`, tripulação 0: nenhuma IA nova (só a aeronave).

### H9 — Abatido

Dano vanilla (H2-3). O jogador sai ou morre como no vanilla; a troca de corpo da Fase 1 cobre a morte.

### H10 — Reaproveitamento

**Veredito: extrair da `fase-4-1/E5` uma classe sem tick `Support/ARC_AiHeli.c`** (criação no `FindAirSpawn`, tripulação no `CREW`, reserva por dono, piloto `AI|AER`, saída fora da vista, limpeza, `pilot_taken`, `shot_down`, `scope`), com dois "roteiros": `ORBIT` (SEQ) e `INSERT` (INS). A 4.1 ainda não tem código: fazer a extração **na 4.1** é mais barato que refatorar depois — registrar como pedido de ajuste na `fase-4-1/E5`.

---

## I. Controle (gamepad)

**Veredito técnico:** viável sem API nova (achado 9). A P17 extrai do `.conf` vanilla (`python tools/vanilla.py grep "gamepad" --glob "chimeraInputCommon.conf" --limit 80`) os nomes das fontes do controle e o que o vanilla já usa em cada contexto, para medir conflitos. Custo baixo para a roda (um vetor do analógico direito para `IndexFromAngle`) e os painéis; custo alto para o voo (`ARC_Aer*` no analógico, conflito com o personagem). Sem usuário de controle, nada é validável: (a) fora, com a P17 rodando só para deixar a tabela pronta.

---

## J. Interface, desempenho e evidência — notas técnicas

- **J5:** nenhuma tecla nova é necessária (perfil por botão, inserção pelo F6/marcador, rádio sem tecla).
- **J6:** marcadores de eventos (6.1) reusam o desenho provado do `ARC_FireSupportMap` (`Support/ARC_FireSupportMap.c`, 329 linhas, já filtra o mapa do A3MiniMap segundo o comentário de `UI/ARC_EnemyIntel.c:36-40`), em camada 9420.
- **J7:** `ATM` 0,25 s com saída cedo sem fila; nota da música 1 Hz; `PRG` 2 s; `EVT` 1 s; `INS` 0,5 s só com inserção ativa. Gravação do perfil medida (`Profile save ms=`).
- **J9:** além das linhas da pauta: `[ARC][ATM] Music path=M1|M2|M3 level=<n> score=<n> fadeMs=<n>`, `[ARC][ATM] Vanilla music muted=<cats>`, `[ARC][ATM] Radio say prio= key= voice=<VANILLA_AI|HQ|NONE> started=<b> dropped=<b>`, `[ARC][CORE] Difficulty applied preset= skill=<enum> ai=<n> missing=<lista>`, `[ARC][PRG] Profile save ok=<b> ms=<n> seq=<n> via=tmp`.

---

## Etapas (proposta)

### Fase 6 (ramo `fase-6`)

| Etapa | Entrega | Portão |
|---|---|---|
| **E0** | `Meta/ARC_MetaProbe.c` (só com `debugging.metaProbe`) e o registro de S25–S28, P17, P18 | **roda já** |
| **E1** | `ARC_Radio` (repasse puro ao `Notify`) e migração dos textos de "rádio" para ele; `ARC_Difficulty` e `ARC_ModeRules` vazios; módulo `ATM` vazio; `ARC_JsonFile.TryLoad` extraído e `ARC_ProfileStore` (carga e gravação segura, perfil vazio); F10 com setas de modo e dificuldade; `ARC_EBudgetMode.CREW` | `fase-3/E1` no código |
| **E2** | PRG-03: `ApplyToAi` em todos os nascimentos; fatores sobre `WND`/`REQ`; "Personalizado" | E1; S27 decidida |
| **E3** | PRG-01: perfil, XP, nível, medalhas, desbloqueios (variantes de kit só com `fase-4/E6` no código), página de perfil, zerar | E1; S28 decidida |
| **E4** | ATM-02: fila, prioridades, legendas, voz vanilla da IA e do QG onde a S26 aprovou | E1; S26 decidida |
| **E5** | ATM-01: medidor, níveis, troca, mudo do vanilla, caminho M1/M2/M3 da S25 | E4 (o `ATM` já existe); S25 decidida |
| **E6** | PRG-02 conquista (`ARC_ModeRules` + `FRT` + `ESC`) | `fase-4/E3` no código (posse e captura) |
| **E7** | Teste integrado | Fases 3 e 4 aprovadas |

### Fase 6.1 (ramo `fase-6-1`)

| Etapa | Entrega | Portão |
|---|---|---|
| **E0** | S29, S30, S31, S32 na mesma sonda | **roda já** (S31 usa a S18 já registrada, se houver) |
| **E1** | `EVT` (bombardeio, contra-ataque, atirador; `SpawnOwnedSquad`) | Fase 6 E1; `fase-4/E3`; S16 para o bombardeio |
| **E2** | comboio e helicóptero abatido | E1; S29 e S32 |
| **E3** | sobrevivência e caça simplificada | Fase 6 E6 |
| **E4** | AER-11 (`INS` + `ARC_AiHeli` extraído da 4.1) | `fase-4-1/E5` no código; S31 aprovada (piloto `AI`) **ou** portão do `PHYSICS` + `fase-2-1/E6` (piloto `AER`) |
| **E5** | Teste integrado | Fase 6, 4.1 e (se `AER`) 2.1 aprovadas |

### Provas (critério lido do log, plano B)

| Prova | O que roda | Aprova se | Plano B |
|---|---|---|---|
| **S25** música | estático (lista de `ScriptedMusic`, eventos e `.acp`, formato texto do `.acp`); dinâmico: `GetMusicManager()` nulo?, categoria de cada música vanilla que tocar em 10 min (morte, renascimento, local), `MuteCategory(Ambient)` cala?, `Play(nome)` toca com o mudo?, `SCR_AudioSource` com `.acp` vanilla toca e `Terminate(true)` faz fade (duração lida do relógio até o `GetOnSound…`/fim) | um caminho toca uma faixa escolhida e troca para outra com ≥ 4 s de transição | M3 (`.acp` próprio, `H-xx` se não for texto); senão silêncio de 4 s entre faixas (desvio); sem nenhum: `dynamicMusic` fica "em breve" |
| **S26** voz | `vanilla.py enum ECommunicationType` e `SCR_EAITalkRequestPreset`; `m_CommsHandler` acessível?; 3 `AddRequest` num aliado a 20 m; `GetOnSoundEventStarted` disparou?; legenda vanilla apareceu?; 2 eventos do QG por `CreateAndPlayAudioSource`; contagem de falas vanilla espontâneas em 5 min | (a) e/ou (b) dizem a fala pedida e o início é detectável | texto + bipe (c) |
| **S27** habilidade | `vanilla.py enum EAISkill`; duelo controlado: 2 grupos de 4 a 150 m em campo aberto (IA pelo orçamento, reserva `PRB`), 3 rodadas por nível; mede tempo até o 1º tiro e acertos/disparos (`GetOnWeaponFired` + `m_OnEntityDestroyed`/vida); relê o nível depois de 60 e 180 s | diferença monotônica de acertos entre níveis; nível persiste | só os níveis, sem a linha de reação; se nada muda: dificuldade sem IA (desvio) |
| **S28** perfil | grava DTO com lista de objetos e `map<string,int>`; relê; `CopyFile` sobre destino existente; arquivo truncado à mão → carga cai na `.bak`; tempo de gravação de 30 KB; gravação no `OnGameEnd` | tudo lido igual; `.bak` recupera; < 5 ms | listas paralelas de primitivos; `DeleteFile` antes do `CopyFile` |
| **S29** estradas (6.1) | `vanilla.py find GetRoadNetworkManager`; `GetRoadsInAABB` na área; 2 pontos nas bordas; 1 esquadrão motorizado inimigo do inicio ao fim fora da vista | ≥ 2 pontos achados; o veículo chega em < 6 min andando ≥ 70% sobre estrada | pontos na malha de veículos; comboio de 1 veículo |
| **S30** corda (6.1) | `rdb_lookup.py --regex "(?i)(fastrope|rope)"` e `vanilla.py grep "(?i)rope"` | animação e ação existem | pouso rápido (padrão) |
| **S31** inserção IA (6.1) | helicóptero de transporte aliado + piloto IA (`CREW`); waypoint até a 300 m do jogador; pousa?; espera 45 s no chão (`SCR_TimedWaypoint`)?; o esquadrão do jogador embarca em `CARGO`?; decola e pousa num 2º ponto a 1 km? | os quatro marcos | piloto `AER` (portão do `PHYSICS`) |
| **S32** destroço (6.1) | helicóptero criado fora da vista e `SetHealthScaled(0)`; ou prefab de destroço; explode? queima? fica? 2 soldados a 15 m sobrevivem? | destroço fica, sem matar a 15 m | prefab de destroço; senão o evento vira "tripulação isolada" sem destroço |
| **P17** entrada | ações e fontes `gamepad` do `.conf` vanilla por contexto | tabela gravada | — |
| **P18** custo | medidor de intensidade (B4) e fila sintética de 20 falas, por 10 min | `ATM` < 0,2 ms médios por tick | reduzir a coleta para 0,5 Hz |

---

## Decisões, riscos e questões propostos

**Decisões**
- **D-NOVA-1** — Quinta exceção ao portão (molde da `D-121`): Fase 6 (ATM-01, ATM-02, PRG-01, PRG-03, PRG-02 livre/conquista) e 6.1 (ATM-03, sobrevivência, caça, AER-11); E0 das duas já; Fase 6 E1 com `fase-3/E1` no código; dependências moles por evento (`Source missing`).
- **D-NOVA-2** — Nenhum `modded` novo na Fase 6 e 6.1: música por `MusicManager`/`SCR_AudioSource`, mudo do vanilla por `MuteCategory`, habilidade por `SetAISkill` no nascimento, voz por `SCR_AICommsHandler.AddRequest`. Subclasses `ScriptedMusic` com prefab próprio, se a S25 pedir, são recurso, não ponto de entrada.
- **D-NOVA-3** — `ARC_Radio.Say(prio, key, args, speaker)` no runtime, repasse puro ao `Notify` sem `ATM`; único caminho das falas de todos os módulos; fecha os desvios da `D-97` e da `D-120`.
- **D-NOVA-4** — `ARC_Difficulty` e `ARC_ModeRules` são serviços do core (não módulos); a dificuldade vale com `PRG` desligado; presets são fatores sobre as chaves das Fases 3 e 4 (G4-b).
- **D-NOVA-5** — `ARC_EBudgetMode.CREW`: tudo ou nada, sem o piso `squadSizeMin` e sem equilíbrio, respeitando teto e reservas, só para tripulações de dono (`SEQ`, `EVT`, `INS`); corrige a `fase-4-1/E5` (3 < 4).
- **D-NOVA-6** — Perfil: gravação temporário → releitura → `.bak` → cópia; carga em cascata `profile` → `bak` → `tmp` → novo com `.corrupt`; gravação no fim, no `DECIDED`, no `Destroy` e a cada 300 s.
- **D-NOVA-7** — Abates por arma por leitura `ARC_KillCredit.GetLastWeaponKey()` durante o `Invoke`, sem mudar a assinatura da `D-89`.
- **D-NOVA-8** — Ajuste da `D-114` (destacada "sem o jogador no assento do piloto") e da `D-126` (aeronave de apoio nunca entra no registro, mesmo com o jogador a bordo); guarda `IsDetachedVehicle` no `DoTick` e no ciclo de assentos.
- **D-NOVA-9** — `ARC_AiHeli` comum ao `SEQ` e ao `INS`, extraído já na `fase-4-1/E5`.
- **D-NOVA-10** — Evento de clima fora (não está na ATM-03).

**Riscos**
- **R-NOVO-1** — Os mundos do mod não têm `MusicManager` e o pai não traz: o M1 some (S25; plano M2/M3).
- **R-NOVO-2** — A trilha vanilla não tem três peças de caráter distinto (S25; níveis por ganho em M3).
- **R-NOVO-3** — `.acp` não é texto: o M3 vira `H-xx` para o usuário (contra a `D-87`).
- **R-NOVO-4** — `m_CommsHandler` protegido ou fala vanilla que só sai pelo VoN de um canal que o jogador não ouve (S26; texto).
- **R-NOVO-5** — Legenda vanilla em dobro com o `Notify` (S26; desligar só para as falas pedidas pelo mod não é possível sem gancho — aceitar ou não usar voz vanilla).
- **R-NOVO-6** — `UpdatePerceptionFactor` apaga qualquer fator de reação; `ResetAISkill` vanilla apaga o nível (S27).
- **R-NOVO-7** — Criação de personagem fora do `ARC_SquadFactory` escapa da dificuldade (grep no quadro da E2).
- **R-NOVO-8** — Serialização de listas de objetos/mapas no JSON e `CopyFile` sobre destino existente (S28).
- **R-NOVO-9** — A IA vanilla não pousa nem espera no ponto pedido (S31); a AER-11 fica presa ao portão do `PHYSICS` e à `fase-2-1/E6`.
- **R-NOVO-10** — Jogador entra no assento de piloto vazio da aeronave de inserção (plano `AER`) e duas sessões disputam a aeronave (guarda da D-NOVA-8).
- **R-NOVO-11** — Tripulação pequena recusada pelo piso do orçamento (já existe na 4.1; D-NOVA-5).
- **R-NOVO-12** — Fala vanilla com tipo "inimigo abatido" vaza confirmação de abate (§1.4; lista branca da S26).

**Questões (técnicas, para o usuário só onde muda o que ele ouve)**
- **QT-NOVA-1** — Se só o M1/M2 funcionar, aceitar que o volume da música do mod seja o volume de música do jogo, sem linha própria no F11? Padrão: sim.
- **QT-NOVA-2** — Se a voz vanilla sair só no rádio do esquadrão (som de VoN), aceitar essa "cor" de rádio também nas confirmações de comando? Padrão: sim.
- **QT-NOVA-3** — "Camuflagem" como variante de prefab da mesma função escolhida no reforço (sem trocar roupa do corpo atual)? Padrão: sim, ou fora.

---

## Chaves de configuração (técnicas; valores de gosto vêm da pauta §K)

```
modules.atm = true; modules.evt = true (6.1); modules.ins = true (6.1)
atm.music.path = "AUTO"            // AUTO | MANAGER (M1) | SOURCE (M2) | OWN_ACP (M3); AUTO = o que a S25 aprovou
atm.music.tracks.explore / tension / combat = ""   // nomes de evento ou "projeto|evento", preenchidos pela S25
atm.music.volume = 0.6             // só com M3
atm.music.minSwitchSec = 15; atm.music.fadeSec = 4; atm.music.downDelaySec = 20
atm.music.windowSec = 20; atm.music.levelUp = [35, 70]; atm.music.hysteresis = 10
atm.music.scoreHz = 1; atm.music.muteVanilla = ["Ambient"]   // categorias caladas com a música do mod
atm.music.weights.enemies / damage / threat / ownShots
atm.radio.maxQueue = 6; atm.radio.dropAfterSec = 5; atm.radio.dedupSec = 8
atm.radio.voice = "AUTO"           // AUTO | VANILLA_AI | TEXT
atm.radio.allyDownRadiusM = 300; atm.radio.contactCooldownSec = 30
atm.radio.subtitleMaxSec = 6; atm.radio.voiceConfirmSec = 1
profile.autosaveSec = 300; profile.path = "profile.json"   // presets de teste usam outro arquivo (J10)
difficulty.preset factors: easy/normal/hard/custom { aiSkill, aiReactionFactor, playerDamage, downedTimeFactor, pointsFactor, xpFactor }
modes.conquest.waveIntervalMinFactor = 0.5
events.* (6.1): intervalSec, firstSec, weights, rewards, convoy.roadSearchM, sniper.maxTracesPerTick
insertion.* (6.1): pilot = "AUTO", cost = 0, cooldownSec = 180, enemyClearM = 200, lzSearchM = 150, groundHoldSec = 5, boardTimeoutSec = 45, maxCargo
debugging.metaProbe = ""
logging.atm / logging.prg / logging.evt / logging.ins
```
