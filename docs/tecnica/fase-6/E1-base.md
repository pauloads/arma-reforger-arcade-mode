# E1 — Base da Fase 6

> **Objetivo:** deixar no código, sem mudar o que o jogador vê, tudo de que a E2 a E7 precisam: configuração, o volume no `settings.json`, as regras da partida (`ARC_MatchRules`), o caminho único do rádio (`ARC_Radio`, ainda repasse puro ao `Notify`) com os textos atuais migrados, o arquivo de perfil (`ARC_ProfileStore`, carga e gravação seguras, perfil vazio), o `PRG` renomeado, o `ATM` vazio, o modo de orçamento `CREW` (se faltar), o `Summary`, o `log.sh` e os presets.
> **Requisitos:** RNF-05 (módulos desligáveis), RNF-09 (arquivo corrompido), RNF-01 (custo), base de PRG-01, PRG-02, PRG-03, ATM-01 e ATM-02. Tarefas CORE-T37 a CORE-T40.
> **Decisões:** `D-140`, `D-141`, `D-142`, `D-143`, `D-148`, `D-153`, `D-157`, `D-158`, `D-160`. **Riscos:** `R-115`, `R-116`, `R-117`, `R-120`, `R-129`, `R-131`.
> **Depende de:**
> - **`fase-3/E6`, `fase-4/E6` e `fase-4-1/E4` no código e compilando** (`D-140`; conferência na `00` §0.1). Sem elas, pare aqui;
> - E0, linha S28 da tabela de decisão (listas, `CopyFile`, `onGameEnd`). Sem a S28, use o plano B (`DeleteFile` antes do `CopyFile`) e registre.
>
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][CORE] Module initialized: ATM
> [ARC][CORE] Match rules mode=FREE difficulty=NORMAL ai=1.00 react=0.00 dmg=1.00 downed=1.00 pts=1.00 xp=1.00 live=0
> [ARC][CORE] Radio sink=NONE
> [ARC][PRG] Profile load file=profile.json version=1 seq=<n> level=<n> xp=<n> pending=0 source=MAIN|BAK|TMP|NEW
> [ARC][ATM] Summary t=<s> said=<n> dropped=0 level=OFF costMs=<ms>
> [ARC][PRG] Summary t=<s> sessionXp=0 saves=<n> costMs=<ms>
> ```

---

## Padrões de gosto em uso

Nenhum novo nesta etapa. As linhas "Modo" e "Dificuldade" da F10 continuam mostrando "Escaramuça livre" e "Normal": a dificuldade só ganha setas na E2, a conquista só entra na lista na E6.

## Regras que valem nesta etapa

- **Nada muda para o jogador.** Os textos de rádio saem iguais, no mesmo canto, com a mesma duração. Conferência: as linhas `[ARC][CORE] Notify:` de uma sessão antes e depois da etapa têm os mesmos textos.
- **Um caminho só.** Ao fim da etapa, `grep -rn "GetNotify().Show\|notify.Show" ArcadeSkirmish/scripts/Game/ARC/Command ArcadeSkirmish/scripts/Game/ARC/Support` só acha avisos de interface (pedido recusado, fora de alcance, confirmação de tela), nunca texto de rádio. Registrar a saída.
- **O `ARC_ProfileStore` é o único que toca o arquivo de perfil.** `grep -rn "profile.json\|profile-test\|profile.bak" ArcadeSkirmish/scripts` só acha `Config/ARC_ProfileStore.c` e a sonda.
- **Desligável (RNF-05).** Tabela no CORE-T40.
- **Sem `modded` novo** (`D-142`).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Config/ARC_CfgMeta.c` | **Novo.** `ARC_CfgAtm` (com `ARC_CfgMusic`, `ARC_CfgRadio`), `ARC_CfgProfile` (com `ARC_CfgXp`), `ARC_CfgDifficulty` (com `ARC_CfgDifficultyPreset` ×4), `ARC_CfgModes` (com `ARC_CfgConquest`) (CORE-T37) |
| `Config/ARC_Config.c` | Membros de topo `atm`, `profile`, `difficulty`, `modes`; `ARC_CfgModules.atm`; `ARC_CfgLog.atm` e `prg` (se faltar); `ARC_CfgUi.randomizeModeAndDifficulty` (CORE-T37) |
| `Config/ARC_Settings.c` | Classe `ARC_SettingsAudio` e membro `audio`; `Validate()` corrige `difficulty` e `gameMode` desconhecidos (CORE-T37, CORE-T38); carga pelo `ARC_JsonFile.TryLoad` (CORE-T39) |
| `Config/ARC_JsonFile.c` | `static bool TryLoad(string path, Managed obj, string tag)`: o algoritmo de carga que hoje se repete em `ARC_Settings.c:104-125` e `ARC_Config.c:641-667`, extraído sem mudar comportamento (CORE-T39) |
| `Config/ARC_Profile.c` | **Novo.** DTO `ARC_Profile` e `ARC_ProfileStats` (CORE-T39) |
| `Config/ARC_ProfileStore.c` | **Novo.** Carga em cascata, gravação segura, `pending`, `IsUnlocked` (CORE-T39) |
| `Core/ARC_MatchRules.c` | **Novo.** Regras da partida (CORE-T38) |
| `Core/ARC_Radio.c` | **Novo.** `ARC_ERadioClass`, `ARC_RadioLine`, `ARC_RadioSink`, `ARC_Radio` (CORE-T39) |
| `Core/ARC_Runtime.c` | Cria `ARC_Radio` e `ARC_ProfileStore` depois do `ARC_Notify`; `GetRadio()`, `GetProfileStore()`; `Destroy` grava o perfil (CORE-T39) |
| `Core/ARC_Core.c` | `ARC_MatchRules m_Rules` montado no `StartSkirmish` antes do `OnSkirmishStart`; `GetRules()`; registro do `ATM` (CORE-T38, CORE-T40) |
| `Core/ARC_Module.c` | Ordem do registro com `ATM` no fim (CORE-T40) |
| `Assists/ARC_AssistsModule.c` → `Progress/ARC_ProgressModule.c` | Renomeado; classe `ARC_ProgressModule`, id `PRG`, tick 2 s, `Summary` (CORE-T40) |
| `Atmosphere/ARC_AtmosphereModule.c` | **Novo** (pasta nova). Módulo `ATM` vazio: tick 0,1 s que sai cedo, `Summary` (CORE-T40) |
| `UI/ARC_SetupPage.c` | Linha "Modo" com setas sobre a lista de modos disponíveis (só `FREE` nesta etapa); `MakeSetup` grava o modo escolhido; "Aleatório" respeita `ui.randomizeModeAndDifficulty` (CORE-T38) |
| `Command/ARC_SquadCommandModule.c` | Linhas `:345`, `:358`, `:464`, `:509` → `ARC_Radio.Say(COMMAND, ...)` (CORE-T39) |
| `Support/ARC_FireSupportModule.c` | Linhas `:435`, `:655`, `:869`, `:871`, `:938`, `:955` → `ARC_Radio.Say(...)` (CORE-T39) |
| Arquivos das Fases 3 a 5.1 com texto de rádio (os que existirem) | → `ARC_Radio.Say(...)` (CORE-T39, tabela) |
| `Director/ARC_DirectorModule.c` | `ARC_EBudgetMode.CREW`, só se a `fase-4-1/E1` não o trouxe (CORE-T40) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/log.sh` | `ATM` e `PRG` na seção "== Resumo por módulo"; seção nova "== Perfil" (CORE-T40) |
| `tools/testes/RNF05-sem-atm/`, `RNF05-sem-prg/` | **Novos** presets (CORE-T40) |
| `tools/testes/*/config.patch.json` (todos os presets existentes) | `"profile": { "file": "profile-test.json" }` (CORE-T40) |

## 2. Tarefas

## CORE-T37 — Configuração e validação

Em `Config/ARC_CfgMeta.c`, as classes abaixo, cada uma com `Validate()` que corrige o valor fora da faixa para o padrão com `ARC_Log.Warn("CORE", "Config <campo>=<v> out of range, using <padrão>")`. Padrões da `00` §6. Em `ARC_Config`, os membros `ref ARC_CfgAtm atm`, `ref ARC_CfgProfile profile`, `ref ARC_CfgDifficulty difficulty`, `ref ARC_CfgModes modes`, criados no construtor e validados no `Validate()` existente.

| Classe | Campo | Faixa |
|---|---|---|
| `ARC_CfgMusic` | `source` | `OneOf("VANILLA", "USER", "NONE")` |
| | `path` | `AUTO`, `MANAGER`, `SOURCE`, `OWN_ACP`, `NONE` |
| | `trackExplore`, `trackTension`, `trackCombat` | texto livre (vazio = o que a E0 gravou no `ARC_Resources.c`) |
| | `windowSec` | 5–60 |
| | `tensionAt`, `combatAt` | 1–100, com `tensionAt < combatAt` (senão padrões, com `Warn`) |
| | `minSwitchSec` | 15–120 (o mínimo é da especificação) |
| | `downHoldSec` | 5–120 |
| | `fadeSec` | 4–15 (o mínimo é da especificação) |
| | `wSeen`, `wDamage`, `wThreat`, `wShots` | 0–50 |
| | `seenMaxAgeSec` | 5–60 |
| | `inPanels` | `OneOf("EXPLORE", "KEEP", "SILENT")` |
| | `onSwapScreen` | `OneOf("SILENT", "KEEP")` |
| `ARC_CfgRadio` | `voice` | `OneOf("AUTO", "TEXT")` (`AUTO` = voz do jogo onde a S26 aprovou) |
| | `classes` | lista separada por vírgula de `THREAT`, `COMMAND`, `SECTOR`, `AMBIENT`; valor desconhecido é ignorado com `Warn` |
| | `maxQueue` | 1–20 |
| | `dropAmbientSec`, `dropSectorSec`, `dropCommandSec`, `dropThreatSec` | 1–30 |
| | `dedupSec` | 0–30 |
| | `contactRangeM` | 20–300; `contactRepeatSec` 10–300 |
| | `downedRangeM` | 0–1.000 (0 = nunca) |
| `ARC_CfgProfile` | `file` | nome simples terminado em `.json`, sem `/` nem `..` (senão `profile.json`) |
| | `autosaveSec` | 0 ou 30–1.800 (0 = só no fim) |
| | `maxLevel` | 1–100; `xpPerLevel` 10–100.000 |
| | `unlockKitLevels`, `unlockTitleLevels`, `unlockColorLevels` | listas de inteiros 1–`maxLevel`, crescentes |
| | `unlockUniformLevel` | 0–`maxLevel` (0 = nunca) |
| `ARC_CfgXp` | todos | 0–10.000 |
| `ARC_CfgDifficultyPreset` | `aiAccuracy` | 0,2–1,5 |
| | `aiReactionAdd` | 0–2 |
| | `aiSkillStepUp` | 0–2 |
| | `playerDamage` | 0,1–3 |
| | `downed` | 0,2–5 |
| | `points`, `xp` | 0–5 |
| `ARC_CfgDifficulty` | `applyToAllies` | bool |
| | `reactionMode` | `OneOf("SKILL", "PERCEPTION", "NONE")` |
| | `reactionRangeM` | 50–1.500 |
| `ARC_CfgConquest` | `initialSectors` | 1–5; `waveSpeedupMax` 1–4 |
| `ARC_CfgUi` | `randomizeModeAndDifficulty` | bool |
| `ARC_SettingsAudio` | `musicVolume` | 0–1 |

`ARC_CfgModules.atm = true`. `ARC_CfgLog.atm = ""` e, se ainda não existir, `prg = ""`. `ARC_CfgDebug.metaProbe` já veio na E0.

## CORE-T38 — `ARC_MatchRules` e a linha "Modo" da F10

```c
// Core/ARC_MatchRules.c (CORE-T38) - esboço
class ARC_MatchRules
{
	string m_sMode = "FREE";                // FREE, CONQUEST (E6); SURVIVAL, OFFICER (Fase 6.1)
	string m_sDifficulty = "NORMAL";        // EASY, NORMAL, HARD, CUSTOM
	bool m_bDifficultyLive;                 // false ate a E2: todos os fatores ficam 1,0
	float m_fAiAccuracy = 1, m_fAiReactionAdd = 0;
	int m_iAiSkillStepUp = 0;
	float m_fPlayerDamage = 1, m_fDowned = 1, m_fPoints = 1, m_fXp = 1;
	int m_iInitialPlayerSectors = 0;        // 0 = divisao da Fase 4
	bool m_bCounterOffensiveAllowed = true;
	float m_fWaveSpeedupMax = 1;

	static ARC_MatchRules Build(ARC_SkirmishSetup setup, ARC_Config cfg);
	float PlayerDamageMult();               // 1,0 se !m_bDifficultyLive
	float DownedMult();
	float PointsMult();
	float XpMult();
	float WaveIntervalFactor(float progress01);   // 1,0 ate a E6
	bool IsAvailableMode(string mode, ARC_Core core);   // FREE sempre; os outros nas etapas deles
	string Describe();                      // "mode=FREE difficulty=NORMAL ai=1.00 react=0.00 dmg=1.00 ..."
}
```

1. `ARC_Core.StartSkirmish(setup)`: antes do laço `OnSkirmishStart` (`Core/ARC_Core.c:165`), `m_Rules = ARC_MatchRules.Build(setup, GetConfig());` e `ARC_Log.Info("CORE", "Match rules " + m_Rules.Describe() + " live=" + live)`. Getter `ARC_MatchRules GetRules()`. No `EndSkirmish`, o objeto fica até o próximo `StartSkirmish` (a tela de resultado o lê).
2. `Build` copia o preset da dificuldade (`cfg.difficulty.easy/normal/hard/custom`) e o modo; nesta etapa, `m_bDifficultyLive = false` (a E2 liga). Modo desconhecido ou indisponível → `FREE` com `Warn "Mode unavailable mode=<m> why=<w>"`.
3. `ARC_Settings.Validate()`: `lastSetup.difficulty` fora de `EASY|NORMAL|HARD|CUSTOM` → `NORMAL`; `gameMode` fora de `FREE|CONQUEST|SURVIVAL|OFFICER` → `FREE`, cada um com `Warn`.
4. `UI/ARC_SetupPage.c`: a linha "Modo" (`:231-238`, `:336-339`) passa a ter setas sobre `ARC_MatchRules.AvailableModes(core)` (nesta etapa, só `FREE`: as setas ficam visíveis e sem efeito, como hoje). A linha "Dificuldade" continua desligada, com o texto atual, até a E2. `MakeSetup` (`:504-505`) grava o modo da linha e a dificuldade guardada (em vez das constantes).
5. "Aleatório" (`:466-490`): se `cfg.ui.randomizeModeAndDifficulty` for `true`, sorteia também modo (entre os disponíveis) e dificuldade (entre `EASY`, `NORMAL`, `HARD`); se `false` (padrão, `QT-64`), não mexe nos dois.

## CORE-T39 — `ARC_Radio` (repasse), migração dos textos e `ARC_ProfileStore`

**Rádio.**

```c
// Core/ARC_Radio.c (CORE-T39) - esboço
enum ARC_ERadioClass { THREAT, COMMAND, SECTOR, AMBIENT }

class ARC_RadioLine
{
	ARC_ERadioClass m_eClass;
	string m_sKey;                 // chave de texto (dedup, voz, log)
	string m_sText;                // texto ja formatado pelo ARC_Loc
	IEntity m_Speaker;             // pode ser null ("QG")
	string m_sSource;              // modulo que chamou: INF, ART, FRT, MRK, SEQ, MSN, ATM, EVT, INS
	float m_fDurationSec;          // 0 = ui.notifyDurationSec
	float m_fCreatedAt;
}

class ARC_RadioSink              // o ATM implementa (E4); sem sink, repasse ao Notify
{
	bool Accept(ARC_RadioLine line) { return false; }
}

class ARC_Radio
{
	protected ARC_RadioSink m_Sink;         // referencia fraca: o ATM e o dono
	static void Say(ARC_ERadioClass cls, string key, string text, IEntity speaker = null, string source = "", float durationSec = 0);
	void SetSink(ARC_RadioSink sink);       // log "Radio sink=ATM" / "Radio sink=NONE"
	protected void Deliver(ARC_RadioLine line);   // sink.Accept ou ARC_Notify.Show(text, durationSec)
}
```

- `Say` monta a linha e chama `Deliver`. Sem *sink* (nesta etapa, sempre): `ARC_Runtime.Get().GetNotify().Show(text, durationSec)` (com `durationSec = 0`, a duração padrão do `Notify`). O `ARC_Notify` continua logando `[ARC][CORE] Notify:` como hoje.
- Log DEBUG `[ARC][CORE] Radio say cls=<c> key=<k> src=<s> sink=NONE` (só com `logging.core = "DEBUG"`, para não dobrar o log).
- Membro do `ARC_Runtime`, criado depois do `ARC_Notify`; `ARC_Runtime.Destroy` solta o *sink*.

**Migração (um caminho, `D-143`).** Cada linha abaixo troca `m_Core.GetNotify().Show(text, d)` por `ARC_Radio.Say(<classe>, "<chave>", text, <quem>, "<módulo>", d)`, com o **mesmo texto e a mesma duração**:

| Arquivo e linha | Chave | Classe | Quem fala |
|---|---|---|---|
| `Command/ARC_SquadCommandModule.c:345` | `cmd.ack_formation` | `COMMAND` | líder do esquadrão do jogador (`m_Squad.m_Group.GetLeaderEntity()`) |
| `:358` | `cmd.ack_combat` | `COMMAND` | idem |
| `:464` | `cmd.ack_dismount_now` | `COMMAND` | idem |
| `:509` | `cmd.ack_<comando>` | `COMMAND` | idem |
| `Support/ARC_FireSupportModule.c:435` | `art.team_back` | `COMMAND` | `null` (QG) |
| `:655` | `art.team_lost` | `SECTOR` | `null` |
| `:869` | `art.shot` | `COMMAND` | `null` |
| `:871` | `art.enemy_incoming` | `THREAT` | `null` |
| `:938` | `art.splash` | `COMMAND` | `null` |
| `:955` | `art.incomplete` | `COMMAND` | `null` |
| Fase 3, marcação (`D-97`, "Ivanov: Contato, ...") | `mrk.*` do anúncio | `COMMAND` | o soldado que anuncia |
| Fase 4, "Rádio:" de setor (`D-120`, `fase-4/E4`) | `frt.radio_*` | `SECTOR` | `null` |
| Fase 4.1, apoio a caminho e chegada (`fase-4-1/E2`–`E5`) | `seq.*` de rádio | `COMMAND` | `null` |
| Fase 5.1, pedido de apoio aéreo (`D-137`, se existir) | `msn.request*` | `SECTOR` | `null` |

Para as fases anteriores: `grep -rn "Notify().Show\|notify.Show" ArcadeSkirmish/scripts/Game/ARC/{Infantry,Front,Economy,Streak,Air}` (as pastas que existirem) e migre **só** o que o documento da etapa chama de rádio ou prefixa com "Rádio:"; o prefixo "Rádio:" sai do texto (o quem-fala da E4 o substitui) só na E4. Lista final no registro. **Não migram:** avisos de interface (pedido recusado, fora de alcance, saldo), avisos da loja herdada (`D-42`, RNF-07), avisos de voo (`AER`).

**Perfil.**

```c
// Config/ARC_Profile.c (CORE-T39) - esboco; so campos primitivos e array<string> (R-115)
class ARC_ProfileStats
{
	int matches, wins, hardWins, deaths, sectors, revives;
	int killsInfantry, killsLight, killsArmor, killsAir;   // so por tipo (D-149)
	int flightSec, airMissions;                            // E7
	int survivalBestWave, officerWins, eventsDone;         // Fase 6.1
	void Add(ARC_ProfileStats o);                          // soma campo a campo; survivalBestWave = max
}

class ARC_Profile
{
	int version = 1;
	int saveSeq;
	int xp, level = 1;
	string title, accent;
	ref array<string> medals = {};
	ref array<string> unlocks = {};
	ref ARC_ProfileStats stats = new ARC_ProfileStats();
	bool hasPending;
	int pendingXp;
	ref ARC_ProfileStats pending = new ARC_ProfileStats();
	ref array<string> pendingMedalProgress = {};           // contadores de medalha da partida, "id=n"
	void Validate();                                       // version > 1 desconhecida: Warn e le o que der
}
```

`Config/ARC_ProfileStore.c`, membro do `ARC_Runtime`, criado depois do `ARC_Settings`:

1. `void Load()`: caminho `$profile:ArcadeSkirmish/` + `cfg.profile.file` (os outros nomes derivam dele: `<base>.tmp.json`, `<base>.bak.json`, `<base>.corrupt.json`). Cascata: principal → `.bak` (`Warn "Profile restored from bak"` + `Notify prg.profile_restored`) → `.tmp` (`Warn "Profile restored from tmp"`) → copia o principal para `.corrupt.json`, perfil novo, grava (`Error "Profile corrupt: copied to <base>.corrupt.json, recreated"` + `Notify prg.profile_corrupt`). Sem nenhum arquivo: perfil novo, `source=NEW`, sem aviso. Linha `[ARC][PRG] Profile load file=<f> version=<v> seq=<n> level=<n> xp=<n> pending=<0|1> source=<MAIN|BAK|TMP|NEW>`. Um `pending` encontrado na carga fica para a E3 somar (nesta etapa só é registrado).
2. `bool SaveSafe()` (esboço do Juiz A, `18a` E1): `saveSeq++`; `ARC_JsonFile.Save(tmp, p)`; relê `tmp` num DTO novo pelo `TryLoad` e compara `saveSeq` (falhou: `Error "Profile save failed step=verify"`, nada mais muda); se o principal existe, `CopyFile(principal, bak)` (com `DeleteFile(bak)` antes, se a S28 pediu); `CopyFile(tmp, principal)` (idem); `DeleteFile(tmp)`. Mede o tempo: `[ARC][PRG] Profile saved seq=<n> ms=<ms> reason=<r>`.
3. `bool IsUnlocked(string id)`: `unlocks.Contains(id)`. Lido pelo `REQ` (E3) mesmo com `PRG` desligado.
4. `ARC_Profile GetProfile()`: leitura para as páginas (E3). Ninguém fora do store e do `PRG` muda o DTO.
5. `ARC_Runtime.Destroy` chama `store.Flush("shutdown")`, que nesta etapa só grava se houver mudança pendente (a E3 usa).

**`ARC_JsonFile.TryLoad`.** Extraia de `Config/ARC_Settings.c:104-125` e `Config/ARC_Config.c:641-667` o trecho comum (pasta garantida, leitura pelo `SCR_JsonLoadContext`, cópia `.corrupt.json` e recriação com aviso). `ARC_Settings` e `ARC_Config` passam a chamá-lo; o comportamento e as linhas de log ficam iguais (conferir o log da carga antes e depois). O `ARC_ProfileStore` usa a parte de leitura sem a recriação (ele tem a própria cascata).

## CORE-T40 — Módulos, `CREW`, RNF-05, `Summary`, `log.sh` e presets

1. **`PRG` renomeado.** `git mv Assists/ARC_AssistsModule.c Progress/ARC_ProgressModule.c`; classe `ARC_ProgressModule`, `GetId()` = `"PRG"`, tick 2 s. Atualize as referências (`grep -rn "ARC_AssistsModule"`). O F11 continua lendo e gravando o `settings.json` direto (nada muda nele). Nesta etapa o tick só escreve o `Summary` a cada `cfg.profile.summarySec`: `[ARC][PRG] Summary t=<s> sessionXp=0 saves=<n> costMs=<ms>`.
2. **`ATM` vazio.** `Atmosphere/ARC_AtmosphereModule.c`, `GetId()` = `"ATM"`, tick 0,1 s, sem dependência dura. O tick sai na primeira linha se não houver fila nem troca (nesta etapa, sempre), e escreve o `Summary` a cada `cfg.atm.music.summarySec`: `[ARC][ATM] Summary t=<s> said=0 dropped=0 level=OFF costMs=<ms>`. Registro depois do último módulo da lista fixa (`MSN`, ou o último que existir no código).
3. **`CREW`.** `grep -n "CREW" ArcadeSkirmish/scripts/Game/ARC/Director/ARC_DirectorModule.c`. Se não existir, acrescente `CREW` ao fim do `enum ARC_EBudgetMode` e, no `AllowedSquadSize(faction, wanted, mode)`, antes do piso e do equilíbrio:

   ```c
   if (mode == ARC_EBudgetMode.CREW)      // D-153: tudo ou nada, sem piso nem equilibrio
   {
   	int free = cap - TotalAlive() - TotalReserves();
   	int granted = 0;
   	if (free >= wanted)
   		granted = wanted;
   	ARC_Log.Info("ESC", string.Format("Budget CREW wanted=%1 free=%2 granted=%3", wanted, free, granted));
   	return granted;
   }
   ```

   Quem pede `CREW` reserva com `SetExternalReserve(owner, n)` até a tripulação morrer ou ser apagada. Registre se a `fase-4-1/E1` já o trazia.
4. **RNF-05.**

   | Desligado | O que acontece |
   |---|---|
   | `modules.atm = false` | Sem música; o `ARC_Radio` fica sem *sink*: todo texto de rádio sai pelo `Notify` na hora, como hoje; nenhuma linha `[ARC][ATM]` |
   | `assists.dynamicMusic = false` (F11, a partir da E5) | Sem música; a atual sai com fade; rádio igual |
   | `assists.radioSubtitles = false` (F11, a partir da E4) | Falas com voz sem texto; falas sem voz continuam em texto |
   | `modules.prg = false` | Sem XP, estatística, medalha, gravação e página de perfil (botão some, E3); dificuldade e modo continuam (`ARC_MatchRules`); desbloqueios já ganhos continuam valendo (`IsUnlocked` lê o arquivo) |
   | `modules.esc = false` | Música só com o jogador (E5); "QG" fala tudo (E4); conquista fora da F10 (E6) |
   | `modules.frt = false` | Conquista fora da F10; sem falas de setor |
   | `modules.req = false` | Sem fator de PR; sem variantes de kit |
   | `modules.wnd = false` | Dificuldade sem dano nem caído (`n/a` no log); sem fala de aliado caído; resgates = 0 |

5. **`tools/log.sh`.** `ATM` e `PRG` na seção "== Resumo por módulo" (último `Summary` de cada). Seção nova "== Perfil": a última linha `Profile load` e as linhas `Profile saved`, `Profile restored`, `Profile corrupt` da sessão, mais `ls -l --time-style=full-iso` do `profile.json` real.
6. **Presets.** `RNF05-sem-atm` (`modules.atm = false`), `RNF05-sem-prg` (`modules.prg = false`), cada um com `LEIA.txt`. **Todos** os presets de `tools/testes/` (os antigos também) ganham `"profile": { "file": "profile-test.json" }` no `config.patch.json` (`R-117`). O `fumaca.sh` acrescenta o mesmo quando o preset não o tem.

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `ARC_Notify.Show(text, durationSec)` | `UI/ARC_Notify.c:38-60` | Conhecida |
| `SCR_JsonLoadContext`, `SCR_JsonSaveContext` (pelo `ARC_JsonFile`) | `Config/ARC_JsonFile.c`; apêndice A §10 | Conhecida |
| `FileIO.FileExists`, `CopyFile`, `DeleteFile`, `MakeDirectory` | apêndice A §10 | Conhecida; `CopyFile` sobre destino existente pela S28 |
| `System.GetTickCount` | apêndice A | Conhecida |
| `AIGroup.GetLeaderEntity` | apêndice A §4 | Conhecida |

Nenhuma chamada "[doc online]" nesta etapa.

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `prg.profile_corrupt` | Perfil danificado: uma cópia foi guardada e um perfil novo foi criado. | Profile damaged: a copy was kept and a new profile was created. |
| `prg.profile_restored` | Perfil recuperado da última cópia boa. | Profile restored from the last good copy. |
| `setup.mode_free` | Escaramuça livre | Free skirmish |
| `setup.mode_conquest` | Conquista | Conquest |

(As chaves de dificuldade entram na E2; as de modo da 6.1, na 6.1.)

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Módulos | `[ARC][CORE] Module initialized: ATM`; `Module initialized: PRG` (mesmo id de antes) |
| RNF-05 | Com `RNF05-sem-atm`: `Module disabled by config: ATM`, os mesmos `Notify:` de comando e de morteiro, nenhuma `[ARC][ATM]`, nenhuma exceção com `ARC`. Com `RNF05-sem-prg`: `Module disabled by config: PRG`, `Match rules` presente |
| Regras | `[ARC][CORE] Match rules mode=FREE difficulty=NORMAL ... live=0` a cada `Skirmish started` |
| Rádio sem mudança | `[ARC][CORE] Radio sink=NONE`; os textos dos `Notify:` de comando e de morteiro iguais aos de uma sessão anterior à etapa |
| Perfil | `[ARC][PRG] Profile load file=profile-test.json ... source=NEW` na primeira sessão de preset; `Profile saved seq=<n> ms=<ms>` no fim do jogo |
| Cascata | Arquivo truncado à mão (o agente, sem jogo): `WARN ... Profile restored from bak` ou `ERROR ... Profile corrupt: copied to ...` + `Notify: <texto de prg.profile_corrupt>` |
| `TryLoad` sem mudança | Linhas de carga do `config.json` e do `settings.json` iguais às de antes |
| `CREW` | `[ARC][ESC] Budget CREW wanted=<n> free=<k> granted=<n|0>` (a sonda S27 da E0 o usa, se rodada de novo) |
| Perfil real intacto | Seção "== Perfil" do `log.sh`: a data do `profile.json` real igual à anotada antes da sessão |
| Custo | `[ARC][ATM] Summary ... costMs=<ms>` < 0,02; `[ARC][PRG] Summary ... costMs=<ms>` < 0,05 |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E1 (base)
O que mudou: nada que você veja. Por baixo: as frases de rádio (confirmações do esquadrão, morteiro,
  setores) passam por um canal único que, nas próximas etapas, vai dar voz e fila a elas; o mod passou
  a ter um arquivo de perfil (vazio por enquanto) gravado de forma segura.
Experimente à vontade: uma escaramuça normal de uns 10 min; dê ordens ao esquadrão e, se puder, peça
  o morteiro. Os textos devem ser exatamente os de antes.
Padrões em uso: nenhum novo.
O que o agente vai ler: Module initialized: ATM, Match rules, Radio sink=NONE, Profile load, os Notify:
  de sempre, e a data do seu profile.json (não pode mudar com os presets).
```

## Registro de implementação

*(vazio — preencher ao concluir: lista final das linhas migradas para `ARC_Radio`; saída dos `grep` das regras; se o `CREW` já existia; tempo de gravação do perfil; divergências)*
