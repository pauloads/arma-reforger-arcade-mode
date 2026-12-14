# E6 — Alerta de míssil e despistadores (AER-08, lado da aeronave)

> **Objetivo:** o jogador ouve e vê quando um antiaéreo trava e quando dispara: seta na borda da tela apontando de onde vem, "MÍSSIL!" e bipes em dois ritmos. Uma tecla solta despistadores (3 cargas, 20 s por carga), que enganam o míssil se forem soltos na hora certa.
> **Requisitos:** AER-08 (critérios do lado da aeronave). Tarefas AER-08-T7 a AER-08-T11.
> **Decisões:** `D-124`, `D-131`, `D-133`, `D-134`. **Riscos:** `R-94`, `R-95`, `R-96`. **Questões:** `QT-57`, `QT-58`.
> **Depende de:** E5; E0 linhas S22 (`defeatMode` que funciona), S23 (despistador nativo e prefabs de faíscas e explosão sem dano), P15 (tecla e sons).
> **Ramo:** `fase-5`.
> **Saída:**
> ```
> [ARC][AER] Missile warning stage=LOCK|LOCK_LOST|LAUNCH|HIT|DEFEATED|LOST dist=<m> bearing=<deg>
> [ARC][AER] Flare n=<cargas restantes>/<max> id=<id> seat=<PILOT|GUNNER|PASSENGER>
> [ARC][AER] Flare recharge n=<n>/<max>
> [ARC][AAA] Flare roll projectile=<id> tti=<s> chance=<p> result=DEFEATED|MISSED mode=DELETE|DEFLECT|ABSORB
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-57` | Seta na borda apontando o atirador e "MÍSSIL!" piscando no disparo; bipe lento (1 s) ao travar, rápido (0,25 s) com míssil no ar; sons da lista da P15 | `flight.flares.warnArrow`, `warnText`, `lockBeepSec`, `launchBeepSec`, `soundLock`, `soundLaunch` |
| `QT-58` | Tecla da P15 (padrão K), de qualquer assento; 1 toque = 1 carga; 3 cargas; 20 s por carga; nunca automático | `ARC_AerFlare` no `.conf`; `flight.flares.charges`, `perPress`, `rechargeSec`, `autoFromAutopilot` |

## Regras que valem nesta etapa

- **§1.4 (`D-134`).** Nenhum texto, som ou efeito de "míssil despistado" ou de acerto. O alerta avisa a ameaça (travamento, disparo), nunca o resultado. Ao fim do míssil (qualquer resultado), o alerta só para.
- **Rádio (`D-140`, sabatina 9).** Se a classe `ARC_Radio` (`fase-6/E1`) já existir no código, os textos de rádio desta etapa (o texto do alerta de míssil) nascem como `ARC_Radio.Say(...)`; senão, no `Notify`, e a `fase-6/E4` os migra.
- **O `AER` não conhece o `AAA`**: o `AER` assina `m_OnMissileWarning` e escreve `m_OnFlareFired`; o `AAA` assina `m_OnFlareFired` e decide o engano.
- **Só a aeronave do jogador, só na escaramuça** (`D-124`). Com `modules.aaa = false`: o despistador solta (visual e cargas) e nunca engana; não há alerta.
- **Sem exceção de 10 Hz**: alerta e decisão a 5 Hz; só a leitura da tecla e o desenho por quadro.
- **Tecla** só a da P15 (`R-95`): nunca L, F5, Insert, F6–F9 nem as herdadas.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Flight/ARC_FlightModule.c` | Assina `m_OnMissileWarning`; lê `ARC_AerFlare`; repassa ao `ARC_Countermeasures` (AER-08-T7, T9) |
| `Flight/ARC_Countermeasures.c` | Cargas, recarga, disparo, visual, evento (AER-08-T9) |
| `UI/ARC_AircraftHud.c` | Seta, "MÍSSIL!", cargas (AER-08-T7, T11) |
| `UI/ARC_AlertSound.c` | Pedidos `LOCK` e `LAUNCH` (AER-08-T8) |
| `Air/ARC_AirThreatModule.c` | Assina `m_OnFlareFired`; janela de engano; efeito (AER-08-T10) |
| `Air/ARC_MissileTracker.c` | `MarkDefeated`, tempo até o impacto por míssil (já da E5) |
| `Flight/ARC_AircraftDamage.c` | `static void MarkAbsorb(EntityID projectile)` e o teste no `StaticHijack` (só com `defeatMode = "ABSORB"`) |
| `Core/ARC_Resources.c` | Prefabs da S23 (faíscas, explosão sem dano), se achados |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## AER-08-T7 — Seta e texto

O `AER` assina `m_OnMissileWarning` no `Init` (e solta no `Shutdown`). Guarda, por aeronave do jogador, a lista de ameaças: estágio, posição do atirador, hora.

- **`LOCK`**: seta na borda (com `warnArrow`) apontando o atirador mais perto, cor amarela; sem texto.
- **`LAUNCH`**: seta vermelha apontando o atirador do míssil mais perto do impacto; com `warnText`, "MÍSSIL!" (`aer.missile_warning`) no alto, ao centro, piscando a 2 Hz enquanto houver míssil seguido.
- **`LOCK_LOST`**, **`HIT`**, **`DEFEATED`**, **`LOST`**: tira a ameaça da lista; sem ameaça, a seta e o texto somem. Nenhum texto de resultado.
- Seta: rumo do atirador relativo à câmera do jogador (`bearing`), recalculado a 5 Hz; posição na borda de uma elipse em volta do centro da tela; glifo ASCII (`^`, `>`, `v`, `<` e diagonais) como o resto do HUD.
- Log `Missile warning stage dist bearing` (INFO para `LOCK` e `LAUNCH`, DEBUG para o resto).

## AER-08-T8 — Sons

Pelo `ARC_AlertSound` (E1), um canal só com prioridade:

| Situação | Pedido | Ritmo |
|---|---|---|
| Algum `LOCK` ativo e nenhum míssil | `LOCK`, som `soundLock` (vazio = o da P15) | `lockBeepSec` (1,0 s) |
| Algum míssil seguido | `LAUNCH`, som `soundLaunch` | `launchBeepSec` (0,25 s) |
| Nenhuma ameaça | `Stop(LOCK)`, `Stop(LAUNCH)` | — |

`LAUNCH` cala o `LOCK`, o alarme de motor e o de faixa enquanto durar (`D-134`). Os sons da P15 são de interface (`SCR_SoundEvent`); dois nomes diferentes para travamento e disparo, se a P15 achou (`R-96`); senão o mesmo som nos dois ritmos.

## AER-08-T9 — Tecla e cargas

- `ARC_AerFlare` (clique) no `ARC_AircraftContext` (E1): o contexto fica ativo com o jogador em qualquer assento de aeronave registrada, na escaramuça, sem painel aberto, com `flight.flares.enabled`.
- Ao apertar: se `m_iFlares ≥ perPress`, consome `perPress`, solta o visual, dispara `m_OnFlareFired(vehicle, m_iFlares)` (depois de gravar), log `Flare n seat`. Sem carga: som curto `GENERIC` e nada mais (a HUD mostra 0).
- **Visual**: com despistador nativo (S23), o caminho nativo; senão, `perPress × 4` faíscas (prefab da S23) atrás da aeronave, espalhadas até `decoyDistM` (60 m), apagadas em 5 s. Sem prefab: só som e log `Flare visual none`.
- **Cargas**: começam em `charges` (3) no registro da aeronave; recarga de 1 carga a cada `rechargeSec` (20 s) a 2 Hz até o máximo; o rearme (E4) enche na hora. Log `Flare recharge`.
- `autoFromAutopilot = false`: nada automático. (Com `true`, só se o usuário mudar a `QT-58`: o piloto automático solta uma carga no `LAUNCH`; registrar.)

## AER-08-T10 — Engano (decidido pelo `AAA`)

O `AAA` assina `m_OnFlareFired`. A cada evento abre uma janela de `activeSec` (1 s); durante ela, a 5 Hz:

1. para cada míssil seguido com destino na aeronave do evento e tempo até o impacto ≤ `windowSec` (2 s), **uma jogada por míssil** (nunca duas): sucesso com `successChance` (0,85);
2. sucesso → efeito por `flight.flares.defeatMode` (o que a S22 aprovou):
   - `DELETE`: apagar o projétil e criar a explosão sem dano da S23 na posição dele deslocada `decoyDistM` para longe da aeronave;
   - `DEFLECT`: `SetVelocity` do projétil apontando para o ponto das faíscas, mantendo o módulo da velocidade;
   - `ABSORB`: `ARC_AircraftDamage.MarkAbsorb(projétil)`; o `StaticHijack` anula todo contexto com esse `damageSource` (e a passagem ao vanilla do T1 da E2 não vale para ele);
3. `MarkDefeated` no rastreador → `m_OnMissileWarning(vehicle, DEFEATED, pos)` → a E6 tira a ameaça.
4. Míssil que não estava na janela nesta soltura **pode** ganhar a jogada numa soltura seguinte.

Log `Flare roll projectile tti chance result mode`. **Nenhum texto ou som de sucesso** (§1.4).

## AER-08-T11 — Cargas no HUD, desligamento e conferência

- `ARC_AircraftHud`: ao lado da barra, `DESP 3` (rótulo `aer.hud_flares` e o número); com recarga em curso, um `+` depois do número. Some com `flight.flares.enabled = false`.
- `modules.aaa = false`: alerta nenhum; a tecla funciona (visual, cargas); nada engana. Log `Flare with AAA absent` uma vez.
- Fora da escaramuça (`flight.scope = "ANYWHERE"`): contexto desligado; nada desta etapa.
- **Conferência §1.4 no registro**: `grep -rn "flare_ok\|missile_defeated\|despistado" ArcadeSkirmish/scripts` vazio.

## 3. API usada

| Chamada | Fonte |
|---|---|
| `ProjectileMoveComponent`/`MissileMoveComponent.SetVelocity`, `GetVelocity` | **[doc online]**; S22 |
| `SCR_EntityHelper.DeleteEntityAndChildren` | apêndice A |
| Criar efeito (`GetGame().SpawnEntityPrefab`) | apêndice A |
| `SCR_UISoundEntity.SoundEvent` | `Flight/ARC_FlightHud.c:273` |
| Contexto e ação de entrada | `chimeraInputCommon.conf` do mod (molde do `ARC_FlightContext`) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `aer.missile_warning` | MÍSSIL! | MISSILE! |
| `aer.hud_flares` | DESP | FLARES |

## 5. Critério → evidência no log

| Critério (AER-08, aeronave) | Evidência | Como conferir |
|---|---|---|
| Aviso de travamento | `[ARC][AER] Missile warning stage=LOCK` logo depois de `[ARC][AAA] Lock` | preset `F5-antiaereo` |
| Aviso de disparo | `Missile warning stage=LAUNCH` no mesmo segundo do `[ARC][AAA] Launch` | idem |
| Despistador | `Flare n=2/3`, `Flare recharge n=3/3` 20 s depois | sessão livre |
| Engano na hora certa | `Flare roll ... tti<=2 ... result=DEFEATED` e `Missile end result=DEFEATED` | idem; contar a taxa |
| Soltura cedo não engana | `Flare` sem `Flare roll` quando o míssil estava a mais de 2 s | idem |
| §1.4 | nenhum texto de resultado; o alerta só para | registro (grep) e nota do usuário |
| Desligável | `RNF05-sem-aaa`: `Flare with AAA absent`, sem `Missile warning` | `bash tools/fumaca.sh RNF05-sem-aaa 120` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E6 (alerta de míssil e despistadores)
O que mudou: quando um antiaéreo inimigo trava em você, uma seta amarela na borda mostra de onde, com um bipe
  lento. Se ele dispara, a seta fica vermelha, aparece "MÍSSIL!" e o bipe acelera. A tecla <tecla da P15> solta
  despistadores, de qualquer assento: se soltar quando o míssil estiver perto (cerca de 2 s), ele quase sempre
  erra. Você tem 3 cargas, que voltam uma a cada 20 s (ou todas no rearme).
Experimente à vontade: voe na frente (preset F5-antiaereo) e teste soltar cedo e na hora.
Padrões em uso: seta e "MÍSSIL!", bipe lento e rápido (QT-57, flight.flares.warnArrow / warnText /
  lockBeepSec / launchBeepSec); tecla <tecla>, 3 cargas, 20 s, nunca automático (QT-58, flight.flares.*).
O que o agente vai ler: "Missile warning", "Flare", "Flare roll", "Missile end".
```

## Registro de implementação

*(vazio — preencher ao concluir: tecla e sons da P15; `defeatMode` usado e por quê; visual (nativo, faíscas ou nenhum); taxa de engano observada; conferência §1.4; quadro de evidências marcado)*
