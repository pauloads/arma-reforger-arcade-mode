# E0 — Provas técnicas da Fase 6

> **Objetivo:** confirmar no PC do usuário, pelo log, os comportamentos da engine que decidem o desenho da atmosfera e da meta:
> - **S25:** que música do jogo base existe e como tocá-la por script nos mundos do mod; se há fade e controle de volume; se `MuteCategory` cala a música vanilla e volta;
> - **S26:** que falas a IA vanilla tem (contato, homem ferido, recarga), se o mod consegue pedi-las num soldado aliado, se o jogador ouve, se vem legenda vanilla junto, e se alguma fala espontânea confirma abate;
> - **S27:** que níveis de habilidade a IA tem, qual é o padrão, se `SetAISkill` muda a precisão e o tempo de reação num duelo controlado, e se o vanilla repõe o nível;
> - **S28:** se o JSON grava e relê o DTO do perfil (listas de objetos e mapa), se `CopyFile` sobrescreve, quanto custa gravar 30 KB e se a gravação no `OnGameEnd` chega ao disco;
> - **S33:** se dá para trocar jaqueta e calça do corpo atual por outra variante da facção, quanto custa e se sobram itens;
> - **P17:** quanto custam a nota de intensidade e uma fila sintética de falas.
>
> **Requisitos:** ATM-01-T0 (sonda, S25, P17), ATM-02-T0 (S26), PRG-03-T0 (S27), PRG-01-T0 (S28, S33). Alimenta a E1 a E5.
> **Decisões:** `D-139`, `D-142` (nenhum `modded`), `D-145` (só recursos do jogo base), `D-158`; `D-34` (a S27 cria IA só pelo orçamento). **Riscos:** `R-108` a `R-113`, `R-115`, `R-119`.
> **Depende de:** nada da Fase 6. Roda no código de hoje (Fases 1 a 2). **Não depende** das Fases 3 a 5: a S27 usa a porta de orçamento que existir (`AllowedSquadSize` de hoje, com reserva externa; ou o `CREW`/`PURCHASE` da Fase 4, se já estiver no código).
> **Ramo:** `fase-6`.
> **Saída:**
> - a **Tabela de decisão da E0** (§8) preenchida no "Registro de implementação";
> - os padrões de `atm.music.path`, `atm.music.trackExplore/Tension/Combat`, `atm.radio.voice`, `difficulty.reactionMode` e `aiSkillStepUp` decididos;
> - os GUIDs de música e de som anotados para o `ARC_Resources.c` da E1, sempre achados pelo `python tools/rdb_lookup.py` **sem** `--all-addons`;
> - as divergências de assinatura anotadas para o apêndice A §11.
>
> **Nenhuma funcionalidade nova para o jogador.**

---

## Padrões de gosto em uso

Nenhum. A S25 e a S26 só produzem as listas de faixas e de falas que a `QT-65` e a `QT-66` usam como padrão.

## 1. Por que esta etapa existe

Nenhum dos juízes tinha o índice vanilla nem a documentação local. Os caminhos de música, voz e habilidade da IA foram vistos só na documentação online, e três deles têm alternativas que mudam o desenho:
- se a música toca por `MusicManager` (M1), por fonte de som com `.acp` vanilla (M2) ou por `.acp` próprio com sinal de ganho (M3), a E5 muda de classe e o F11 ganha ou não a linha de volume (`D-151`);
- se a voz vanilla não sai, ou sai num canal que o jogador não ouve, a E4 fica em texto + bipe (`R-111`);
- se `SetAISkill` não muda nada, a dificuldade fica só com dano, caído, PR e XP (`R-113`);
- se o JSON não grava listas de objetos, o DTO do perfil vira listas paralelas (`R-115`).

## 2. Como as provas rodam

| Prova | Como | Quem |
|---|---|---|
| S27, S28, S33 | Automáticas, pelo `tools/fumaca.sh F6-E0-auto 420`. A S27 cria dois grupos pelo orçamento longe do jogador e mede um duelo; a S28 grava e relê arquivos de prova; a S33 troca a roupa de um soldado aliado criado para isso | Agente |
| Parte estática da S25 e da S26 | Listas por `python tools/vanilla.py enum ...` e `python tools/rdb_lookup.py --regex ...`, sem jogo | Agente |
| Parte dinâmica da S25, S26 e P17 | Sessão livre do usuário com o preset `F6-E0` (`debugging.metaProbe = "S25,S26,P17"`) | Usuário joga; agente lê |

**Salvaguardas da sessão livre.**

| Teste | Salvaguarda |
|---|---|
| S25 toca uma faixa vanilla por 30 s, troca para outra, para | Aviso "Prova técnica: música" no `Notify` antes; só aos 120 s de partida e uma vez; `MuteCategory(..., false)` em `Shutdown` e no fim do teste, sempre |
| S26 pede três falas a um aliado do esquadrão do jogador | Só com o aliado a até 30 m e sem inimigo visto há 20 s; uma vez por sessão |
| P17 enche uma fila sintética com 20 falas de texto | Texto com prefixo "Prova:" e só se `debugging.metaProbe` tiver `P17`; 10 min |

Nenhuma prova grava o perfil real: a sonda força `profile.file = "profile-probe.json"` e apaga os arquivos de prova no fim.

## 3. Arquivos

| Arquivo | O que muda |
|---|---|
| `Progress/ARC_MetaProbe.c` | **Novo** (pasta nova). Sonda com os seis testes (ATM-01-T0, ATM-02-T0, PRG-03-T0, PRG-01-T0) |
| `Config/ARC_Config.c` | `ARC_CfgDebug.metaProbe` (string, padrão `""`) |
| `Core/ARC_Core.c` | No `StartSkirmish`, depois dos módulos: `if (cfg.debugging.metaProbe != "") ARC_MetaProbe.Start(this);`; no `Shutdown`: `ARC_MetaProbe.Stop();` |
| `Core/ARC_Runtime.c` | No tick global: `ARC_MetaProbe.StaticTick(timeslice)` só se `ARC_MetaProbe.s_bOn` (custo de um `bool` fora da prova) |
| `tools/testes/F6-E0-auto/`, `tools/testes/F6-E0/` | **Novos** presets (`LEIA.txt`, `config.patch.json`, `settings.patch.json`) |

## 4. API usada

| Peça | Fonte | Situação |
|---|---|---|
| `ARC_JsonFile.Load/Save`, `FileIO.FileExists/CopyFile/DeleteFile`, `System.GetTickCount` | apêndice A §10 | Conhecida |
| `SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.*)` | apêndice A §14; `Flight/ARC_FlightHud.c:273` | Conhecida |
| Percepção (`GetTargetsList(..., ENEMY)`, idade da última visão) | `Support/ARC_FireSupportModule.c:1028-1032`, `UI/ARC_EnemyIntel.c:1-20` | Conhecida |
| `ChimeraWorld.GetMusicManager()`, `MusicManager.Play/Stop/MuteCategory(MusicCategory, bool mute, bool stopNow)`, `MusicCategory` | [doc online, versão a confirmar] | S25 |
| `SCR_SoundManagerModule.GetInstance(world)`, `CreateAudioSource(owner, cfg)`, `PlayAudioSource`, `SCR_AudioSource.Play/SetSignalValue/Terminate(bool fadeOut)` | [doc online, versão a confirmar] | S25 |
| `SCR_AIUtilityComponent.m_CommsHandler`, `SCR_AICommsHandler.AddRequest(SCR_AITalkRequest(...))`, `ECommunicationType`, `SCR_EAITalkRequestPreset` | [doc online, versão a confirmar] | S26 |
| `SCR_CommunicationSoundComponent.GetOnSoundEventStarted/Finished` | [doc online, versão a confirmar] | S26 |
| `SCR_AICombatComponent.SetAISkill(EAISkill)`, `GetAISkillDefault`, `ResetAISkill`, `SetPerceptionFactor`, `GetPerceptionFactor` | [doc online, versão a confirmar] | S27 |
| Troca de roupa: `InventoryStorageManagerComponent` (tirar e pôr item no slot de jaqueta e calça) | [doc online, versão a confirmar] | S33 |

**Antes de escrever cada chamada:** `python tools/vanilla.py class <classe>` e `python tools/vanilla.py grep "<método>" --limit 20` para ver a assinatura e um uso real. Sem uso real, a prova registra `api=MISSING` e segue para o plano B.

## 5. Tarefas

## ATM-01-T0 — Sonda `ARC_MetaProbe`, S25 (música) e P17 (custo)

**Sonda.**

```c
// Progress/ARC_MetaProbe.c (ATM-01-T0, ATM-02-T0, PRG-03-T0, PRG-01-T0) - esboço
class ARC_MetaProbe
{
	static bool s_bOn;
	protected static ref ARC_MetaProbe s_Instance;
	protected ARC_Core m_Core;
	protected ref array<string> m_aTests = {};          // da string debugging.metaProbe
	protected float m_fT;                               // segundos desde o Start

	static void Start(ARC_Core core);                   // parse; força profile.file = "profile-probe.json"
	static void Stop();                                 // desfaz tudo: MuteCategory(false), apaga IA da S27, arquivos da S28
	static void StaticTick(float dt);                   // agenda: S28 aos 5 s, S33 aos 20 s, S27 aos 30 s, S25 aos 120 s, S26 quando a condição vale
	protected void Log(string id, string text);         // ARC_Log.Info("PRB", id + " " + text)
}
```

**S25, parte estática** (sem jogo; o agente roda e cola no registro):
1. `python tools/vanilla.py class MusicManager --all` e `python tools/vanilla.py enum MusicCategory`.
2. `python tools/vanilla.py grep "ScriptedMusic" --limit 30`: classes de música vanilla e os nomes de evento que elas tocam.
3. `python tools/rdb_lookup.py --regex "(?i)^Sounds/Music/.*\.(acp|wav)$" --limit 100` (sem `--all-addons`). Se nada, `--regex "(?i)music"`.
4. Abrir **um** `.acp` vanilla extraído pelo `vanilla.py extract` (se a extração trouxer `.acp`) com `head -c 400`: texto ou binário (decide o M3, `R-110`).

**S25, parte dinâmica** (sessão livre, aos 120 s de partida, uma vez):
1. `ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld()); MusicManager mm = world.GetMusicManager();` → `[ARC][PRB] S25 manager=<0|1>`.
2. Durante 10 min, a cada 5 s, registrar se a música vanilla toca e em que categoria (se o gerenciador expõe a faixa atual): `S25 vanillaPlaying=<nome|none> cat=<c> t=<s>`.
3. **M1:** com gerenciador, `mm.MuteCategory(MusicCategory.Ambient, true, false)`; `mm.Play(<faixa da lista>)`; 30 s; `mm.Play(<outra>)`; medir de ouvido não dá: registrar `t` entre o `Play` e o primeiro `GetOnSound...`/fim, se houver; `mm.Stop(...)`; `MuteCategory(..., false)`.
4. **M2:** `SCR_AudioSource src = SCR_SoundManagerModule.GetInstance(world).CreateAudioSource(<dono>, <cfg com o .acp vanilla>)`; o dono é um `GenericEntity` do mod criado na posição da câmera e movido a 2 Hz, nunca o corpo do jogador; `PlayAudioSource(src)`; 30 s; `src.Terminate(true)`; registrar o tempo até o fim do som.
5. **M3:** só se o `.acp` for texto: um `.acp` de prova em `Sounds/ARC/Probe/` que referencia o `.wav` vanilla e expõe o sinal `ARC_MusicGain`; `SetSignalValue("ARC_MusicGain", g)` de 1 a 0 em 4 s a 10 Hz.
6. Linha final: `[ARC][PRB] S25 manager=<0|1> tracks=<n> m1=<OK|FAIL|NA> m2=<OK|FAIL|NA> m3=<OK|FAIL|NA> fadeOut=<s> fadeIn=<s|none> gain=<0|1> mute=<OK|FAIL|NA> restore=<OK|FAIL>`.
7. Na nota de entrega, a pergunta ao usuário: "Aos 2 min de partida tocou música por uns 30 s e trocou de faixa. A troca foi suave? A música do jogo voltou depois?". A resposta entra na tabela.

**P17** (sessão livre, 10 min, junto da S25 e da S26): uma cópia da nota de intensidade da E5 (inimigos vistos pelo jogador e pelo esquadrão, vida do jogador, estado de ameaça dos membros do esquadrão) a 1 Hz, e 20 textos `"Prova: <n>"` por `ARC_Notify` espaçados em 30 s, medindo cada parte por `System.GetTickCount`. Linha a cada minuto e uma final: `[ARC][PRB] P17 intensityMs=<média>/<máx> queueMs=<média> threatApi=<OK|MISSING> samples=<n>`.

## ATM-02-T0 — S26: voz

**Estática:** `python tools/vanilla.py enum ECommunicationType`, `enum SCR_EAITalkRequestPreset`, `class SCR_AICommsHandler`, `class SCR_AITalkRequest`, `grep "AddRequest\(" --limit 20`. Colar no registro a lista de tipos; marcar os que servem a "contato", "homem ferido", "recarga", "afirmativo/entendido", "em posição", e os que **confirmam abate** (lista negra da `D-144`, `R-119`).

**Dinâmica** (sessão livre, uma vez, aliado do esquadrão do jogador a até 30 m, sem inimigo visto há 20 s):
1. `SCR_AIUtilityComponent util = ...; SCR_AICommsHandler h = util.m_CommsHandler;` → `S26 handler=<OK|PROTECTED|NULL>`.
2. Assinar `SCR_CommunicationSoundComponent.GetOnSoundEventStarted()` do aliado.
3. Três `AddRequest(new SCR_AITalkRequest(<tipo>, ...))` com 4 s entre eles: um de contato, um de afirmativo, um de homem ferido.
4. Para cada um: `S26 talk type=<t> started=<0|1> ms=<atraso>`.
5. Contar por 5 min as falas espontâneas da IA (eventos de som iniciados sem pedido) e os tipos delas: `S26 spontaneous n=<k> types=<lista>`.
6. Linha final: `[ARC][PRB] S26 handler=<...> requested=3 started=<k> audible=? subtitleVanilla=<0|1|?> killTypes=<lista|none>`.
7. Pergunta na nota: "Uns 2 min depois do começo, um soldado seu falou três frases. Você ouviu? Apareceu legenda do jogo?". A resposta preenche `audible` e `subtitleVanilla`.

Plano B: texto + bipe pelo `SCR_UISoundEntity.SoundEvent` (a S26 lista os eventos de `SCR_SoundEvent` com cara de rádio: `python tools/vanilla.py enum SCR_SoundEvent`).

## PRG-03-T0 — S27: habilidade da IA

1. **Estática:** `python tools/vanilla.py enum EAISkill`; `class SCR_AICombatComponent` (se fica no personagem ou no agente).
2. **Duelo automático** (aos 30 s, a 1,5 km do jogador, fora da vista): dois grupos de 4 fuzileiros da facção inimiga contra 4 da aliada, a 150 m em campo aberto, pelo orçamento (reserva externa `PRB` = 8 enquanto vivos). Grupo A no nível padrão; grupo B no nível de teste. Três rodadas por nível de teste (cada nível do enum, do mais baixo ao mais alto). Cada rodada dura até 60 s ou até um lado cair.
3. Medir por rodada: tempo até o primeiro disparo (`GetOnWeaponFired` das armas, padrão de `Support/ARC_MortarTeam.c:119-126`) e acertos por disparo (queda de vida dos alvos por golpe, lida a 2 Hz).
4. Reler `GetAISkill` aos 60 s e aos 180 s depois de aplicar: `S27 persist level=<n> t60=<n> t180=<n>`.
5. Reação: no último nível, também `SetPerceptionFactor(GetPerceptionFactor() × 0,5)` e reler a cada 1 s por 10 s: `S27 perception set=<f> after1s=<f> after10s=<f>` (mostra se o `UpdatePerceptionFactor` apaga).
6. Linha final: `[ARC][PRB] S27 skill=<OK|MISSING> levels=<lista> default=<nível> hitRate <nível>=<f> ... reactMs <nível>=<ms> ... persist=<OK|RESET> perception=<KEPT|OVERWRITTEN>`.
7. Apagar os soldados e soltar a reserva no fim (`Stop`).

## PRG-01-T0 — S28 (arquivo) e S33 (uniforme)

**S28** (aos 5 s):
1. DTO de prova com `int version`, `int saveSeq`, `ref array<ref ARC_ProbeMedal> medals` (2 objetos), `ref map<string, int> counts` (3 chaves), e as listas paralelas do plano B (`ref array<string> keys; ref array<int> values;`).
2. Gravar em `profile-probe.json` pelo `ARC_JsonFile.Save`, reler num DTO novo, comparar campo a campo: `S28 objList=<OK|FAIL> map=<OK|FAIL> parallel=<OK|FAIL>`.
3. Campo novo: reler um arquivo sem um campo → valor padrão: `S28 newField=default`.
4. `CopyFile` sobre destino existente: copiar A sobre B e reler B: `S28 copyOver=<OK|FAIL>`; se falhar, `DeleteFile(B)` antes e repetir: `copyAfterDelete=<OK|FAIL>`.
5. Gravação segura completa (esboço da `fase-6/E1`, CORE-T39) e um arquivo truncado à mão (gravar só os primeiros 50 bytes) → a carga cai na `.bak`: `S28 cascade=<OK|FAIL>`.
6. Tempo de gravação de um DTO de ~30 KB (200 itens): `S28 writeMs=<ms>`.
7. `OnGameEnd`: a sonda grava `profile-probe-end.json` no `Stop` chamado pelo `Shutdown`; na sessão seguinte, a primeira linha da sonda diz se o arquivo existe: `S28 onGameEnd=<OK|FAIL>`.
8. Apagar os arquivos de prova (exceto o do passo 7, apagado na leitura).

**S33** (aos 20 s): criar um fuzileiro aliado a 1,5 km do jogador (orçamento, reserva `PRB` = 1), achar no catálogo de conteúdo da facção outra jaqueta e outra calça (`python tools/rdb_lookup.py --regex "(?i)^Prefabs/Characters/Uniforms/.*(Jacket|Pants).*\.et$" --limit 50`), tirar as atuais e pôr as novas pelo gerenciador de inventário; contar itens antes e depois (bolsos) e medir o tempo. `[ARC][PRB] S33 outfitSwap=<OK|FAIL> ms=<ms> itemsBefore=<n> itemsAfter=<n> leaked=<n>`.

## 6. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Sonda liga só com a chave | Sem `debugging.metaProbe`: nenhuma linha `[ARC][PRB] S2`/`S33`/`P17`; com ela: `[ARC][PRB] MetaProbe start tests=<lista> profile=profile-probe.json` |
| S25 | `[ARC][PRB] S25 manager=... tracks=... m1=... m2=... m3=... fadeOut=... gain=... mute=... restore=OK` (o `restore` precisa ser `OK`) |
| S26 | `[ARC][PRB] S26 handler=... requested=3 started=<k> ... killTypes=...` |
| S27 | `[ARC][PRB] S27 skill=... levels=... hitRate ... persist=... perception=...`; `TotalAlive` nunca acima do teto durante o duelo |
| S28 | `[ARC][PRB] S28 objList=... map=... copyOver=... cascade=... writeMs=... onGameEnd=...` |
| S33 | `[ARC][PRB] S33 outfitSwap=... leaked=...` |
| P17 | `[ARC][PRB] P17 intensityMs=... queueMs=... threatApi=...` |
| Perfil real intacto | data do `profile.json` (se existir) igual antes e depois; nenhum `profile-probe*.json` sobrando |
| Nada sobra | `[ARC][PRB] MetaProbe stop cleaned ai=<n> files=<n> mute=restored` |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E0 (provas técnicas)
O que mudou: nada no jogo normal. Com o preset F6-E0 instalado, uma sonda toca música do jogo por uns
  30 s aos 2 min de partida (e troca de faixa uma vez), faz um soldado do seu esquadrão falar três
  frases quando não houver inimigo por perto, e mede o custo de uma nota de "intensidade de combate".
  Avisa na tela antes ("Prova técnica: ...").
Experimente à vontade: jogue uma escaramuça normal por uns 15 min, com pelo menos um tiroteio.
Padrões em uso: nenhum (esta etapa só mede).
O que o agente vai ler: as linhas [ARC][PRB] S25, S26 e P17 (S27, S28 e S33 o agente roda sozinho).
Perguntas: a troca de música foi suave? A música do jogo voltou depois? Você ouviu as três falas?
  Apareceu legenda do próprio jogo?
```

## 8. Tabela de decisão da E0

*(preencher com o resultado; cada linha reescreve a etapa indicada)*

| Prova | Resultado (PASS/FAIL e números) | Escolha | Etapas reescritas |
|---|---|---|---|
| S25 caminho | | `atm.music.path` = `MANAGER` (M1) / `SOURCE` (M2) / `OWN_ACP` (M3) / `NONE` (plano C) | E5 |
| S25 faixas | | `trackExplore`, `trackTension`, `trackCombat` (GUIDs ou nomes); com menos de três faixas distintas, níveis por ganho (M3) ou dois níveis (desvio, `R-109`) | E1, E5 |
| S25 fade e volume | | fade de entrada sim/não (sem: 4 s de silêncio entre faixas); ganho sim/não (decide a linha do F11) | E1, E5 |
| S25 mudo | | `atm.music.muteVanilla` (sem efeito: `false`, `R-122`) | E5 |
| S26 voz | | `atm.radio.voice` = `AUTO` com tipos por classe / `TEXT`; lista branca de tipos; lista negra (abate) | E4 |
| S26 legenda | | dobra com a vanilla? (aceitar ou tirar a voz da classe, `R-112`) | E4 |
| S26 bipe | | evento de `SCR_SoundEvent` do bipe de rádio | E4 |
| S27 níveis | | mapa fator → nível (`aiAccuracy` 0,6 → nível <n>); `aiSkillStepUp` possível? | E2 |
| S27 reação | | `difficulty.reactionMode` = `SKILL` / `PERCEPTION` / `NONE` | E2 |
| S27 persistência | | reaplicar a 1 Hz se `RESET` | E2 |
| S28 | | DTO com listas de objetos ou paralelas; `DeleteFile` antes do `CopyFile`; `onGameEnd` grava? (senão só fim e 300 s) | E1, E3 |
| S33 | | uniforme como desbloqueio sim/não | E3 |
| P17 | | `threatApi` (sem ela, a nota fica com vistos, dano e disparos); custo | E5 |

## Registro de implementação

*(vazio — preencher ao concluir: sessões usadas (data, mapa, duração); respostas do usuário às perguntas; tabela de decisão; GUIDs usados e de onde vieram; divergências de assinatura)*
