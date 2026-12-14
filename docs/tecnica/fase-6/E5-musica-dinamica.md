# E5 — Música dinâmica (ATM-01)

> **Objetivo:** uma música do próprio jogo acompanha a partida em três níveis (exploração, tensão, combate), calculados pela intensidade de combate dos últimos 20 s: sobe quando o combate começa, desce 20 s depois que ele acaba, nunca troca duas vezes em 15 s, com transição de pelo menos 4 s. Liga e desliga no F11.
> **Requisitos:** ATM-01. Tarefas ATM-01-T1 a ATM-01-T6.
> **Decisões:** `D-144`, `D-145`, `D-151`, `D-162`; `D-136` (molde do F11; exceção da linha de volume). **Riscos:** `R-108`, `R-109`, `R-110`, `R-119`, `R-122`, `R-132`.
> **Depende de:** E4 (o tick de 0,1 s do `ATM` e o passo de 1 Hz da percepção); E0, linhas S25 (caminho, faixas, fade, ganho, mudo) e P17 (`threatApi`, custo). Sem caminho aprovado na S25 (`path = NONE`), faça só a T1 (a nota aparece no log) e registre a E5 como "sem música" (plano C); `assists.dynamicMusic` continua "em breve".
> **Ramo:** `fase-6`.
> **Saída:**
> ```
> [ARC][ATM] Music start path=MANAGER|SOURCE|OWN_ACP track=<t> level=EXPLORE vanillaMuted=<0|1>
> [ARC][ATM] Music level=EXPLORE->TENSION score=<n> seen=<n> dmg=<n> threat=<n> shots=<n> fade=<s>
> [ARC][ATM] Music level=TENSION->EXPLORE score=<n> below=<s>
> [ARC][ATM] Music stopped reason=end|shutdown|off|silent
> [ARC][ATM] Vanilla music restored reason=<r>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão em uso | Onde trocar |
|---|---|---|
| `QT-65` | Música do jogo (faixas da S25); "exploração" com painel do mod aberto; silêncio na tela de troca; 60% (linha no F11 só se o caminho tiver volume próprio; senão vale o volume de música do jogo) | `atm.music.source = "VANILLA"`, `atm.music.inPanels = "EXPLORE"`, `atm.music.onSwapScreen = "SILENT"`, `settings.audio.musicVolume = 0.6` |

## Regras que valem nesta etapa

- **Nada de abate (`D-144`).** O `ATM` não assina `m_OnKillCredited`, `m_OnEntityDestroyed` nem a queda de inimigo. Um inimigo visto continua contando até `seenMaxAgeSec` depois da última visão, mesmo morto. A música só desce depois de `downHoldSec` abaixo do limiar.
- **Mudo só durante a música do mod (`D-151`, `R-132`).** `MuteCategory(..., true)` só quando a música do mod começa a tocar; `MuteCategory(..., false)` em toda saída: fim da escaramuça, `Shutdown`, `dynamicMusic` desligada, silêncio pedido pelo `ATM` (tela de troca). Conferência: cada `Music start ... vanillaMuted=1` tem uma `Vanilla music restored` depois.
- **Dono do som** (M2, M3): um `GenericEntity` do mod criado na câmera e movido a 2 Hz; nunca o corpo do jogador (a troca de corpo o apagaria).
- **Só recursos do jogo base** (`D-145`), por GUID do `rdb_lookup.py` sem `--all-addons`, gravados no `ARC_Resources.c` na E0. Arquivos do usuário só com `source = "USER"` (T5).
- **Desempenho:** nota a 1 Hz; fade a 10 Hz só durante a troca; nenhum traçado; uma faixa por vez (duas só durante o fade).

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Atmosphere/ARC_CombatIntensity.c` | **Novo.** Nota 0–100 em janela de 20 s (ATM-01-T1) |
| `Atmosphere/ARC_MusicDirector.c` | **Novo.** Níveis, regras de troca, telas (ATM-01-T2) |
| `Atmosphere/ARC_MusicPlayer.c` | **Novo.** Tocar, fade e mudo pelo caminho da S25 (ATM-01-T3) |
| `Atmosphere/ARC_AtmosphereModule.c` | Chama a nota a 1 Hz e o diretor no tick; saídas; `Summary` com `level=` (ATM-01-T2, T6) |
| `Config/ARC_Resources.c` | GUIDs das três faixas (da E0) |
| `UI/ARC_AssistsPage.c` | Item 11 (`dynamicMusic`) sai de "em breve"; linha "Volume da música" só com ganho (ATM-01-T4) |
| `Sounds/ARC/Music/ARC_Music.acp` | **Só no M3:** `.acp` próprio que referencia os `.wav` do jogo e expõe o sinal `ARC_MusicGain` (ATM-01-T3) |
| `Core/ARC_LocTable.c` | Chaves da §4 |
| `tools/testes/F6-musica/` | **Novo** preset (ATM-01-T6) |

## 2. Tarefas

## ATM-01-T1 — Nota de intensidade (`ARC_CombatIntensity`)

```c
// Atmosphere/ARC_CombatIntensity.c (ATM-01-T1) - esboco
class ARC_CombatIntensity
{
	protected float m_aBuckets[60];           // um balde por segundo; usa windowSec (<= 60)
	protected int m_iHead;
	protected ref map<int, float> m_mSeen = new map<int, float>();   // id do alvo -> ultima visao (s)
	protected float m_fLastHealth = 1;
	protected int m_iShotsThisSec;
	int m_iLastSeen, m_iLastDmg, m_iLastThreat, m_iLastShots;   // para o log

	void Sample(ARC_Core core, ARC_CfgMusic cfg);   // 1 Hz
	int Score();                                    // 0-100
	void OnPlayerFired();                           // da assinatura do GetOnWeaponFired
}
```

Por segundo (`Sample`), um balde:
1. **Vistos:** percepção do jogador e dos membros vivos do esquadrão dele (≤ 8 percepções; `GetTargetsList(..., ENEMY)`, padrão provado de `UI/ARC_EnemyIntel.c:1-20`); para cada alvo com visão há menos de 2 s, `m_mSeen[id] = agora`. `seen` = quantos ids têm `agora − última ≤ seenMaxAgeSec` (até 5). Um alvo morto continua até expirar. Se o HUD de intel (`ARC_EnemyIntel`) já coletou neste segundo, reaproveite a lista dele em vez de ler de novo.
2. **Dano:** `dmg` = queda da vida do corpo do jogador desde o segundo anterior, em pontos percentuais (`GetHealthScaled`, o getter de `Flight/ARC_FlightModule.c:722`); subida (cura) conta 0. Troca de corpo zera a referência sem contar.
3. **Ameaça:** se a P17 deu `threatApi=OK`, para cada membro vivo do esquadrão, o estado do sistema de ameaça da IA [doc online]: `THREATENED` = 1, `ALERTED` = 0,5; `threat` = soma. Sem a API: 0.
4. **Disparos:** `shots` = disparos do jogador no segundo, até 10 (assinatura `GetOnWeaponFired` da arma na mão, padrão de `Support/ARC_MortarTeam.c:119-126`; o `ATM` confere o corpo e a arma a cada `Sample` e reassina se mudaram).
5. Balde = `min(100, seen × wSeen + dmg × wDamage + threat × wThreat + shots × wShots)`.
6. `Score()` = `min(100, soma dos baldes da janela / 5)` (o divisor 5 é constante; o ajuste fino é pelos pesos).

## ATM-01-T2 — Níveis e regras (`ARC_MusicDirector`)

1. Estados: `EXPLORE`, `TENSION`, `COMBAT`, `SILENT`. Alvo pela nota: `≥ combatAt` → `COMBAT`; `≥ tensionAt` → `TENSION`; senão `EXPLORE`.
2. **Subir:** alvo acima do atual → troca na hora, desde que `agora − última troca ≥ minSwitchSec`; senão espera o mínimo.
3. **Descer:** alvo abaixo do atual por `downHoldSec` seguidos → desce **um** nível (e conta de novo para o próximo), respeitando o mínimo de 15 s.
4. **Telas:** painel do mod aberto (`ARC_PanelMenu` aberto): `inPanels = "EXPLORE"` → força `EXPLORE` (com as mesmas regras de troca); `KEEP` → nada; `SILENT` → `SILENT`. Tela de troca de corpo (`TRC`) ou jogador morto: `onSwapScreen = "SILENT"` → `SILENT` na hora (sem esperar o mínimo).
5. `SILENT` faz fade de saída, para a faixa e **restaura a música vanilla** (`Vanilla music restored reason=silent`). Voltar do `SILENT` começa no nível que a nota pedir.
6. Fora de `RUNNING` (`DECIDED` com a tela de resultado, fim): `EXPLORE` até a tela fechar; no `OnSkirmishEnd`, parada (T3).

## ATM-01-T3 — Tocar, fade e mudo (`ARC_MusicPlayer`)

Uma interface, três implementações escolhidas por `atm.music.path` (`AUTO` = a da tabela da E0):

| Caminho | Tocar | Trocar (fade ≥ `fadeSec`) | Parar |
|---|---|---|---|
| `MANAGER` (M1) | `world.GetMusicManager().Play(<faixa>)` | o que o gerenciador fizer; se a S25 mediu menos de `fadeSec`, `Stop` + `fadeSec` de silêncio + `Play` (desvio registrado) | `Stop(<faixa>)` |
| `SOURCE` (M2) | `SCR_SoundManagerModule.GetInstance(world).CreateAudioSource(dono, cfg)` + `PlayAudioSource` | `Terminate(true)` na atual; a nova entra quando a atual termina, ou depois de `fadeSec` | `Terminate(true)` |
| `OWN_ACP` (M3) | M2 com o `.acp` do mod | `SetSignalValue("ARC_MusicGain", g)` a 10 Hz: a atual de `volume` a 0 e a nova de 0 a `volume` em `fadeSec` | ganho a 0 em `fadeSec`, depois `Terminate` |

- **Mudo da vanilla:** com `muteVanilla` e o gerenciador existente, `MuteCategory(<categorias da S25>, true, false)` ao começar a tocar; `MuteCategory(..., false)` nas saídas (regra). Log `Vanilla music restored reason=end|shutdown|off|silent`.
- **Fim natural da faixa** (M1, M2): a mesma faixa recomeça (laço), sem log `INFO` (DEBUG `Music loop`).
- **Saídas:** `OnSkirmishEnd` → `Music stopped reason=end`; `Shutdown` → `reason=shutdown`; `dynamicMusic` desligada no F11 → `reason=off`; `SILENT` → `reason=silent`. Toda saída para a faixa, solta o dono do som e restaura a vanilla.

## ATM-01-T4 — F11 e volume

1. Item 11 ("Música dinâmica"): sai de "em breve" (`ItemPhase` ao `CURRENT_PHASE` vigente, molde da `D-136`). Desligar no meio da partida: fade de saída e restauração (`reason=off`). Ligar: começa no nível da nota.
2. **Linha "Volume da música"** (exceção à `D-136`, `D-151`): só se o caminho tem ganho (M3, ou M2 se a S25 achou ganho no `.acp` vanilla). Setas de 10% em 10%, grava `settings.audio.musicVolume`. Sem ganho, a linha não aparece e vale o volume de música do jogo (o `LEIA` e a nota dizem isso).
3. O volume do mod multiplica o ganho (M3); a mudança vale na hora, sem fade.

## ATM-01-T5 — Fonte da música

- `source = "VANILLA"` (padrão): faixas do `ARC_Resources.c` (E0) ou das chaves `trackExplore/Tension/Combat`, se preenchidas.
- `source = "USER"`: o usuário põe arquivos próprios em `ArcadeSkirmish/Sounds/ARC/User/` (fora do Git, `.gitignore`) e os nomes nas três chaves; só funciona no M3 (o `.acp` do mod aponta para eles). Sem os arquivos: `Warn "Music user files missing"` e volta a `VANILLA`. O agente nunca gera, baixa ou copia música (`D-145`).
- `source = "NONE"`: sem música; o rádio continua.

## ATM-01-T6 — `Summary`, preset e log

1. O `Summary` do `ATM` passa a trazer `level=<l> switches=<n> score=<média>/<máx>`.
2. Cada troca: `Music level=<de>-><para> score=<n> seen=<n> dmg=<n> threat=<n> shots=<n> fade=<s>`; descida com `below=<s>`.
3. `tools/testes/F6-musica/`: `atm.music.tensionAt = 10`, `combatAt = 30`, `profile.file = "profile-test.json"`. `LEIA.txt`: "Ande, entre num tiroteio, saia dele e espere meio minuto".

## 3. API usada

| Peça | Fonte | Situação |
|---|---|---|
| Percepção, `GetHealthScaled`, `GetOnWeaponFired` | apêndice A §6; `Flight/ARC_FlightModule.c:722`; `Support/ARC_MortarTeam.c:119-126` | Conhecidas |
| `ChimeraWorld.GetMusicManager`, `MusicManager.Play/Stop/MuteCategory`, `MusicCategory` | [doc online, versão a confirmar] | S25 (M1 e mudo) |
| `SCR_SoundManagerModule.GetInstance/CreateAudioSource/PlayAudioSource`, `SCR_AudioSource.SetSignalValue/Terminate` | [doc online, versão a confirmar] | S25 (M2, M3) |
| Estado do sistema de ameaça da IA (`SCR_AIThreatSystem`) | [doc online, versão a confirmar] | P17 `threatApi`; sem ela, peso 0 |
| `ARC_PanelMenu` aberto; tela de troca do `TRC` | código da Fase 1 | Conhecidas |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `assist.dynamicMusic` (já existe) | Música dinâmica | Dynamic music |
| `assist.musicVolume` | Volume da música | Music volume |

## 5. Critério → evidência no log

| Critério | Evidência no log |
|---|---|
| Três níveis | Numa sessão com tiroteio: `Music level=EXPLORE->TENSION`, `TENSION->COMBAT` e descidas |
| Mínimo de 15 s | Intervalo entre duas `Music level` ≥ 15 s (salvo entrada em `SILENT`) |
| Descida tardia | Toda descida com `below=` ≥ 20 |
| Fade | `fade=` ≥ 4 em toda troca; o usuário confirma de ouvido |
| §1.4 | `grep -n "m_OnKillCredited\|m_OnEntityDestroyed" ArcadeSkirmish/scripts/Game/ARC/Atmosphere` vazio (registro); nenhuma `Music level` de descida nos 20 s seguintes a um `Kill credited` |
| Mudo restaurado | Cada `Music start ... vanillaMuted=1` seguida, antes do fim do log, por `Vanilla music restored` |
| Telas | Na tela de troca: `Music stopped reason=silent`; com o F10 aberto, `level=EXPLORE` |
| Desligar | `dynamicMusic` desligada no F11: `Music stopped reason=off` |
| RNF-05 | `RNF05-sem-atm`: nenhuma `Music`; música vanilla como antes |
| Custo | `[ARC][ATM] Summary ... costMs=<ms>` < 0,1 com a nota; P17 como referência |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E5 (música dinâmica)
O que mudou: uma música do próprio jogo acompanha a partida em três níveis: calma andando, tensa quando há
  inimigos por perto, forte no tiroteio. Sobe na hora, desce uns 20 s depois que o combate acaba, nunca
  troca duas vezes em 15 s. Silêncio na tela de troca de corpo. Liga e desliga no F11 ("Música
  dinâmica"). <Se houver volume próprio: "Volume da música" logo abaixo; senão: o volume é o de música
  do jogo.>
Experimente à vontade: uma partida de 15 min com pelo menos dois tiroteios; abra o F10 no meio.
Padrões em uso: QT-65 (música do jogo; exploração com painel aberto; silêncio na troca; 60%).
O que o agente vai ler: Music start, Music level, Music stopped, Vanilla music restored, Summary.
Perguntas: as trocas foram suaves? A música combinou com o momento? A música do jogo tocou junto em
  algum momento?
```

## Registro de implementação

*(vazio — preencher ao concluir: caminho usado (S25); faixas e GUIDs; fade medido; linha de volume sim ou não; pesos finais; respostas do usuário)*
