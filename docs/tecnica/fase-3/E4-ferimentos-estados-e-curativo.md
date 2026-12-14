# E4 — Ferimentos: estados, curativo e regeneração

> **Objetivo:** trocar, só dentro da escaramuça, o sangramento e a regeneração vanilla pelos estados da INF-01 ("Ferido", "Sangrando"), com curativo de uma tecla, kit de 3 usos, kit médico, regeneração fora de combate e um indicador discreto na tela. O estado **caído** vem na E5.
> **Requisitos:** INF-01 (estados Ferido e Sangrando, bandagem, regeneração, kit médico, indicador), PRG-04 (`regen` passa a ter efeito). Tarefas INF-01-T1 a INF-01-T6.
> **Decisões:** `D-88` (módulo `WND`, tick 0,25 s), `D-90` (o `modded` de dano e a restauração), `D-91` (modelo híbrido), `D-93` (tecla `ARC_InfAct`), `D-99` (`WND.RefillKit`, `wounds.playerDamageScale`). **Riscos:** `R-47`, `R-48` (previsão do dano), `R-51` (o `modded` quebrar o vanilla), `R-59` (somem os efeitos vanilla do sangramento).
> **Depende de:** E1 (casca do `WND`, `ARC_InfInput`, `ModuleStats`); E2 (gancho `RefillKit` na caixa); E0, linhas S7(a), (b), (c), (g), (h) da tabela de decisão.
> **Ramo:** `fase-3`.
> **Saída:** o jogador toma um tiro e vê "Sangrando"; segura a tecla 3 s e para de sangrar; com 10 s sem dano e sem atirar, a vida volta até 60%. Log: `[ARC][WND] Player state BLEEDING→WOUNDED health=0.47→0.57 kit=2`.

---

## Padrões de gosto em uso

| Chave ou tecla | Padrão | Questão |
|---|---|---|
| `ARC_InfAct` | H (ou a substituta da P7) | `QT-29` |
| `wounds.cancelOnFire` | `true` (andar não cancela; atirar ou trocar de arma cancela) | `QT-29` |
| `wounds.hudMode` | `"ICON_EDGES"` (`"EDGES"`, `"ICON_HEALTH"`) | `QT-31` |
| `wounds.hudProgressBar` | `true` | `QT-31` |
| `wounds.kitUses` | 3 | `QT-39` |
| `wounds.medkitsStart` | 1 | `QT-39` |

## Regras que valem nesta etapa

- **Só na escaramuça (`D-90`).** O `modded` não tem lógica: chama `super` e só repassa com `ARC_WoundModule.s_bActive` ligado. Fora da escaramuça, um teste de `bool` por evento de dano. Tudo o que o `WND` muda no vanilla é guardado por personagem e restaurado.
- **§1.4:** o indicador mostra **só o estado do próprio jogador** e muda **só quando o estado muda** (entrar em Ferido, em Sangrando, sair deles). Nenhum piscar, som ou ícone a cada tiro recebido. **Nada visível muda em outro soldado** ferido ou sangrando, aliado ou inimigo.
- **Teto de IA:** nada cria IA.
- **Tecla:** `ARC_InfAct` (lida pela `ARC_InfInput`, E1). Nenhuma tecla herdada reservada; F5/Insert proibidos.
- **Por quadro, só a UI** (`ARC_WoundHud`), lendo `GetPlayerView()`. A lógica fica no tick e nunca toca em widget.
- **Desligável:** `modules.wnd = false` → o `modded` passa direto, o `RefillKit` do `AMO` não é chamado, o "Curar" da roda continua como hoje, nenhuma exceção.
- **`modded`:** todo método chama `super` primeiro. Nenhum override de `OnDamageStateChanged` em `SCR_CharacterDamageManagerComponent` (`D-90`).
- **Enforce:** sem ternário; `ref map<IEntity, ref ARC_WoundState>`; `ref array` inicializados; `CallLater` nenhum (tudo no tick).

**Testes de ouro da EM (RNF-07, `D-98`).** Esta etapa acrescenta um `modded` global, então os testes de ouro **2, 6, 7 e 12 nos contextos (a) e (b)** (`fase-1/EM-migracao-cld-ris.md` §7) são refeitos. O 12 (desligar módulos) o agente roda sozinho pelos presets. Os 2 (loja), 6 (direção pelo artilheiro) e 7 (mira e recarga da torre) entram na nota de entrega como "experimente à vontade", no `ARC_Eden` sem escaramuça (a) e num cenário vanilla (b); o agente confere pelas linhas `[ARC][SHP]`, `[ARC][VEH]` e pela ausência de exceção. A E5 refaz os quatro por causa da guarda do `VEH`/`AER`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_Hooks.c` | `modded class SCR_CharacterDamageManagerComponent` (criado na E0 para a sonda) passa a repassar ao `ARC_WoundModule` (a sonda só recebe com `debugging.infProbe` contendo `S7`) |
| `Infantry/ARC_WoundModule.c` | Lógica (casca da E1) |
| `Infantry/ARC_WoundState.c` | **Novo.** Estado por personagem e valores originais |
| `Infantry/ARC_WoundHud.c` | **Novo.** Bordas (camada 9300) e ícone, barra e dicas (camada 9500) |
| `Input/ARC_Input.c` | `ARC_WoundHud.StaticUpdate()` junto dos outros HUDs (`:15-18`) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## INF-01-T1 — Ponto de entrada e restauração

**`modded` (forma do parecer A §A3; o nome do módulo é `ARC_WoundModule`):**

```c
modded class SCR_CharacterDamageManagerComponent
{
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (super.HijackDamageHandling(damageContext))
			return true;                                         // o vanilla já redirecionou (queda)
		return ARC_WoundModule.StaticHijack(this, damageContext); // false = continua, contexto talvez alterado
	}

	override void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)
	{
		super.OnLifeStateChanged(previousLifeState, newLifeState, isJIP);
		ARC_WoundModule.StaticLifeState(this, previousLifeState, newLifeState);
	}
}
```

Assinaturas **[doc online, versão a confirmar]**, confirmadas pela S7(a). Se o compilador pedir outra, usar a do índice e anotar.

**Bandeira:** `static bool s_bActive`, ligada no `OnSkirmishStart` do `WND` e desligada no `OnSkirmishEnd`, no `Shutdown` e no `ARC_Core.Destroy`. `StaticHijack` e `StaticLifeState` começam com `if (!s_bActive || !s_Instance) return false;` (ou `return;`).

**Restauração (`D-90`).** No primeiro toque de cada personagem, o `ARC_WoundState` guarda `GetBleedingScale()`, `GetRegenScale()` e `GetAimingDamage()` **[doc online]**. Restaura (`SetBleedingScale(orig, false)`, `SetRegenScale(orig, false)`, `SetAimingDamage(orig)`) de todos os personagens ainda existentes:

- no `OnSkirmishEnd`, no `Shutdown`;
- só a regeneração, do jogador, quando `assists.regen` é desligado no F11 (assina `m_OnSettingsChanged`; volta a zerar quando religado).

Log: `[ARC][WND] Restored vanilla on <n> characters` (e `Restored vanilla regen on player` no caso do F11).

## INF-01-T2 — Estado por personagem, lista ativa e resumo

```
class ARC_WoundState
{
    IEntity m_Owner;
    SCR_CharacterDamageManagerComponent m_Dm;
    bool m_bPlayer;                 // corpo do jogador no momento do toque (atualizado na troca de corpo)
    bool m_bBleeding;
    float m_fLastDamageAt;
    float m_fLastFireAt;            // só o jogador
    int m_iLastAmmo;                // só o jogador: munição da arma atual no tick anterior
    ref Instigator m_LastInstigator;
    bool m_bWounded;                // GetHealthScaled() < woundedThreshold
    float m_fHp;                    // só no plano B da D-91 (vida própria)
    // originais (restauração)
    float m_fOrigBleedScale, m_fOrigRegenScale, m_fOrigAimDamage;
    // ação do jogador em curso
    int m_eAction;                  // ARC_EWoundAction: NONE, BANDAGE, MEDKIT (E5: REVIVE, GIVE_UP)
    float m_fActionSec;
    // campos da E5 (caído) entram lá
}
```

- `ref map<IEntity, ref ARC_WoundState> m_States`: criado **no primeiro dano** (sob demanda).
- `ref array<ARC_WoundState> m_aActive`: só os estados com trabalho (sangrando, em regeneração, em ação). O tick percorre só essa lista; a cada 10 s remove do `map` as entradas com dono nulo ou morto (sem crescimento de memória, `01-arquitetura.md` §13).
- **A quem se aplica:** jogador (`wounds.applyToPlayer`), IA de esquadrão aliado (`applyToAllyAI`) e inimigo (`applyToEnemyAI`), pela facção do esquadrão (`director.FindSquadOf`) contra a do jogador. Personagem fora dos esquadrões do mod e que não é o jogador: não se aplica.
- **Resumo** (contadores da E4; a E5 acrescenta os do caído): `[ARC][WND] Summary t=<s> hits=<n> bandages=<n> medkits=<n> regenStarts=<n> active=<n> costMs=<...>`.

## INF-01-T3 — Vida, Ferido, oscilação e regeneração

**Vida.** Plano A (S7(b) e (c) aprovadas): `m_Dm.GetHealthScaled()` (já compila em veículo, `Flight/ARC_FlightModule.c:722`; no personagem, S7). Plano B (`D-91`): `m_fHp`, com espelho por `GetDefaultHitZone().SetHealthScaled(m_fHp)` a cada mudança.

**`StaticHijack(dm, ctx)`** (por acerto, sem alocação fora do primeiro dano):

1. Acha ou cria o estado; se o personagem não se aplica, `return false`.
2. Jogador: `ctx.damageValue *= wounds.playerDamageScale` (gancho da PRG-03, `D-99`; padrão 1,0 não muda nada). **Sabatina 9 (`D-146`):** multiplica também por `ARC_MatchRules.PlayerDamageMult()` (1,0 até a `fase-6/E2`; o `ARC_MatchRules` nasce na `fase-6/E1`, e até lá o fator é 1,0).
3. `m_LastInstigator = ctx.instigator`, `m_fLastDamageAt = agora`, `m_bBleeding = true` (o dano é de acerto; queda e fogo também sangram — registrar se a S7 mostrar outro `damageType` que não deveria).
4. **Guarda** (só com o personagem em `ALIVE`; plano A): `pred = ctx.struckHitZone.ComputeEffectiveDamage(ctx, false)` **[doc online]**, `hp = GetDefaultHitZone().GetHealth()`. Se a zona é a cabeça (`ctx.struckHitZone == GetHeadHitZone()`) e `pred ≥ GetHeadHitZone().GetHealth() × (1 − wounds.headLethalMinFraction)`: **passa intacto** (morte imediata; a E5 conta `headKills`). Senão, se `pred × passRatio ≥ hp − floorAbs` (`passRatio` da S7, `floorAbs = wounds.floorHealth × GetMaxHealth()`): reduz `ctx.damageValue` na proporção para a vida parar em `floorHealth` e marca `m_bDownPending`.
5. Plano B: aplica a `m_fHp` (`damageValue × struckHitZone.GetDamageMultiplier(damageType)` ÷ `GetMaxHealth()`), espelha e `return true` (descarta), salvo o tiro letal na cabeça, que passa.
6. Depois de cada acerto: `SetBleedingScale(0, true)` e `RemoveAllBleedings()` **[doc online]**; no primeiro toque também `SetRegenScale(0, true)`.
7. Põe o estado em `m_aActive`.

**Ferido e oscilação.** No tick, `m_bWounded = vida < wounds.woundedThreshold`. Na **mudança**: `SetAimingDamage(wounds.woundedAimDamage)` ao entrar, o original ao sair (S7(g); se reprovou, sem oscilação e desvio registrado).

**Regeneração** (`D-91`): no tick, se vida < `wounds.regenCap`, sem sangrar, sem dano há `wounds.regenDelaySec` e:

- jogador: `assists.regen` ligado e sem atirar há `regenDelaySec`. "Atirou" = a munição do carregador da arma atual caiu desde o tick anterior (arma por `GetWeaponManagerComponent().GetCurrentWeapon()`, apêndice A §15; carregador e contagem no padrão de `Legacy/ARC_VehicleModule.c:150-155`);
- IA: `wounds.aiRegen` ligado (só o critério "sem dano").

Então `m_Dm.HealHitZones(maxHealth × wounds.regenPerSec × dt, false, wounds.regenCap)` **[doc online]** (plano B: `m_fHp += regenPerSec × dt` até `regenCap`). Logs `Regen start` na entrada e `Regen stop health=<f>` na saída (só do jogador; da IA, só contadores).

Com `assists.regen` desligado: `[ARC][WND] Regen off: assist regen=false` (uma vez) e a regeneração vanilla do jogador volta (INF-01-T1).

**Fim do desvio temporário da E2:** a linha "Regeneração fora de combate" do F11 passa a ter efeito; apagar o desvio no registro da E2.

## INF-01-T4 — Sangramento

No tick, para cada estado sangrando: vida −= `wounds.bleedPerSec × dt` (plano A: `GetDefaultHitZone().SetHealthScaled(vida − ...)`, S7(c); plano B: `m_fHp`).

- **IA aliada e inimiga se tratam sozinhas** (a IA não usa a tecla nem o kit, parecer A §B5): depois de `wounds.regenDelaySec` sem tomar dano, o sangramento para e a vida sobe `wounds.bandageHeal`, como um curativo. Em combate contínuo ela continua sangrando. Log só no `DEBUG`; contador `aiBandages`.
- **Chegou ao piso** (`floorHealth`) ou havia `m_bDownPending`: **nesta etapa (provisório até a E5)** o personagem morre por `m_Dm.Kill(m_LastInstigator)` **[doc online]** (`Instigator.CreateInstigator(null)` se não houver). Log `Floor reached: killed (E4; downed in E5) victim=<prefab>`. A E5 troca isso pelo estado caído. Assim o crédito `DIRECT` da E1 já é exercitado pelo `Kill` com o instigador certo.

## INF-01-T5 — Curativo, kit e kit médico (`ARC_InfAct`)

A ação do jogador depende da situação (parecer B §B4; a E5 acrescenta reanimar e desistir no topo da lista):

| Situação (primeira que valer) | Segurar | Efeito ao completar | Gasta |
|---|---|---|---|
| Sangrando, ou vida < `woundedThreshold` | `wounds.bandageHoldSec` (3 s) | Para o sangramento; vida + `bandageHeal` (10%) (`HealHitZones(max × 0,10, false, 1)` ou `m_fHp`) | 1 uso do kit |
| Vida entre `woundedThreshold` e 1, sem sangrar, com kit médico | `wounds.medkitHoldSec` (6 s) | Vida até `wounds.medkitCap` (`HealHitZones(max × (cap − vida), false, cap)`) | 1 kit médico |
| Nenhuma | — | nada (sem aviso) | — |

- **Progresso:** `m_fActionSec += dt` enquanto `ARC_InfInput.IsActHeld()`; soltar zera. O efeito só entra ao completar (cancelar no meio não cura nem gasta).
- **Cancelar** (`wounds.cancelOnFire`): atirar (munição caiu) ou trocar de arma (`GetCurrentWeapon()` mudou) zera o progresso. Andar não cancela. Tomar dano não cancela.
- **Sem kit:** ao começar a segurar sem uso disponível, aviso `wnd.no_kit` (uma vez por pressionamento) e nada acontece.
- **Contadores** (`D-91`): `m_iKitUses` (cheio = `wounds.kitUses`) e `m_iMedkits` (cheio = `wounds.medkitsStart`) ficam no módulo, para o corpo atual do jogador. Voltam ao cheio no começo da escaramuça e **a cada corpo novo** (`m_OnPlayerBodyChanged`): a `QT-39` fala do que o soldado tem "ao nascer", e cada corpo assumido é um soldado com o seu kit.
- **`RefillKit(IEntity body)`** (`D-99`, chamado pelo `AMO` na caixa, E2): se o corpo é o do jogador e algum contador está abaixo do cheio, volta os dois ao cheio (`kitUses` e `medkitsStart`), aviso `wnd.kit_refilled`, devolve `true`. Log `[ARC][WND] Kit refilled uses=<n> medkits=<n>`.
- Logs: `[ARC][WND] Bandage done health=<f>→<f> kit=<n>`, `Medkit done health=<f>→<f> medkits=<n>`, `Action cancelled reason=FIRE|SWITCH|RELEASE`.

## INF-01-T6 — Indicador na tela

**`ARC_WoundModule.GetPlayerView(ARC_WoundView outView)`**, lido por quadro pela UI:

```
class ARC_WoundView
{
    int m_eState;          // ARC_EWoundHud: NONE, WOUNDED, BLEEDING (E5: DOWNED)
    float m_fHealth;       // só para "ICON_HEALTH"
    int m_eAction;         // ação em curso
    float m_fProgress;     // 0..1
    int m_iKitUses, m_iMedkits;
    // campos da E5: m_fDownedLeft, m_sReviverName, m_fReviverDist, m_eHint
}
```

O estado mostrado: Sangrando vence Ferido. Atualizado no tick; a UI só copia.

**`ARC_WoundHud`** (no molde do `UI/ARC_SquadRosterHud.c:80-140`, com `ARC_UiKit.MakeRootFrame`, `MakeText`, `MakeRect`):

| Elemento | Camada | Quando | Como |
|---|---|---|---|
| Bordas | 9300 (abaixo de tudo do mod) | Ferido: leve e fixa. Sangrando: média, pulsando devagar (período de 2 s) | Quatro faixas por lado com `ARC_UiKit.MakeRect` e alfa decrescente para dentro, cor preta; o pulso muda o alfa por `SetColor` a cada quadro. `"EDGES"` e `"ICON_EDGES"` |
| Ícone com palavra | 9500 | Ferido ou Sangrando | `wnd.state_wounded` / `wnd.state_bleeding`, canto inferior esquerdo, **logo acima da lista do esquadrão** (ler a altura atual do `ARC_SquadRosterHud`, sem sobrepor). `"ICON_EDGES"`; em `"ICON_HEALTH"` com ` · <n>%` |
| Barra de progresso | 9500 | Durante a ação, com `wounds.hudProgressBar` | `MakeRect` de fundo e de preenchimento ao lado do ícone |
| Dica | 9500 | Sangrando e com kit | `wnd.hint_bandage` com a tecla e os usos; sem kit, `wnd.no_kit` na cor de aviso |

Some com painel aberto, mapa de tela cheia aberto ou `WND` desligado. Nome da tecla na dica: texto fixo da escolha da P7 (o mesmo da linha `InfContext keys`).

## 3. API usada

| Chamada | Fonte |
|---|---|
| `HijackDamageHandling`, `OnLifeStateChanged`, campos do `BaseDamageContext` | **[doc online, versão a confirmar]** (S7(a)) |
| `GetHealthScaled` | já compila (`Flight/ARC_FlightModule.c:722`); no personagem, S7(c) |
| `GetDefaultHitZone`, `GetHeadHitZone`, `HitZone.GetHealth/GetMaxHealth/SetHealthScaled/ComputeEffectiveDamage/GetDamageMultiplier` | **[doc online, versão a confirmar]** (S7(b), (c)) |
| `SetBleedingScale/GetBleedingScale`, `SetRegenScale/GetRegenScale`, `RemoveAllBleedings`, `HealHitZones`, `SetAimingDamage/GetAimingDamage` | **[doc online, versão a confirmar]** (S7(c), (g)) |
| `SCR_DamageManagerComponent.Kill(notnull Instigator)`, `Instigator.CreateInstigator` | **[doc online, versão a confirmar]** (S7(e)) |
| `GetWeaponManagerComponent`, `GetCurrentWeapon` | apêndice A §15 |
| Carregador atual e `GetAmmoCount` | já compila (`Legacy/ARC_VehicleModule.c:150-155`) |
| `ARC_UiKit.MakeRootFrame/MakeText/MakeRect` | já compila (`UI/ARC_UiKit.c:20-80`) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `wnd.state_wounded` | Ferido | Wounded |
| `wnd.state_bleeding` | Sangrando | Bleeding |
| `wnd.hint_bandage` | Segure %1: curativo (%2 usos) | Hold %1: bandage (%2 uses) |
| `wnd.hint_medkit` | Segure %1: kit médico (%2) | Hold %1: medkit (%2) |
| `wnd.no_kit` | Sem kit de primeiros socorros | No first aid kit |
| `wnd.kit_refilled` | Kit de primeiros socorros reabastecido | First aid kit refilled |

(As chaves do caído — `wnd.state_downed`, `wnd.reviver_coming`, `wnd.no_reviver`, `wnd.hint_give_up`, `wnd.hint_revive`, `wnd.roster_downed` — entram na E5.)

## 5. Linhas de log

| Nível | Linha |
|---|---|
| INFO | `[ARC][WND] Active: hijack on, applyTo player=<b> ally=<b> enemy=<b> plan=A|B` (no início da escaramuça) |
| INFO | `[ARC][WND] Player state NONE|WOUNDED|BLEEDING→... health=<f>→<f> kit=<n>` (só na mudança) |
| INFO | `[ARC][WND] Bandage done ...`, `Medkit done ...`, `Action cancelled reason=...` |
| INFO | `[ARC][WND] Regen start health=<f>`, `Regen stop health=<f>` (jogador) |
| INFO | `[ARC][WND] Regen off: assist regen=false` / `Regen on` |
| INFO | `[ARC][WND] Kit refilled uses=<n> medkits=<n>` |
| INFO | `[ARC][WND] Floor reached: killed (E4; downed in E5) victim=<prefab>` (provisório) |
| INFO | `[ARC][WND] Restored vanilla on <n> characters` |
| DEBUG | `[ARC][WND] Hit victim=<prefab> zone=<nome> pred=<f> hp=<f> guarded=<b>` |
| INFO | `[ARC][WND] Summary t=... hits= bandages= medkits= regenStarts= aiBandages= active= costMs=` |

## 6. Critério → evidência no log

| Critério | Evidência | Aprovação |
|---|---|---|
| Sangrando ao ser acertado | `Player state NONE→BLEEDING` após um acerto | ≥ 1 por sessão |
| 1% por segundo | duas linhas `Hit`/estado com 10 s entre elas: queda ≈ 0,10 | conferir 1 caso |
| Curativo de 3 s | `Bandage done health=<f>→<f+0.10> kit=<n−1>` | ≥ 1 |
| Ferido abaixo de 60% | `Player state ...→WOUNDED health=<0.6` | — |
| Regeneração até 60% | `Regen start` e depois `Regen stop health=0.60` | ≥ 1 |
| Kit médico até 100% | `Medkit done health=<f>→1.00` | se o usuário usar |
| Sem kit | aviso `wnd.no_kit` (relato) | — |
| `regen` desligado | `Regen off: assist regen=false` e nenhum `Regen start` do jogador depois | sessão com a troca |
| Fora da escaramuça | no cenário vanilla, nenhuma linha `[ARC][WND]` | B9 |
| Restauração | `Restored vanilla on <n> characters` ao encerrar a escaramuça | sempre |
| §1.4 | nenhum elemento do `ARC_WoundHud` muda ao acertar outro soldado | relato + revisão do código |
| Custo | `WND Summary ... costMs ≤ 0.10` | último `Summary` |
| RNF-05 | `RNF05-sem-wnd`: nenhuma exceção com `ARC_Wound` na pilha | `fumaca.sh` |
| Testes de ouro 2, 6, 7, 12 (a) e (b) | registro com OK/FALHOU | todos OK |

## 7. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E4 (ferimentos: estados e curativo)
O que mudou: na escaramuça, levar um tiro deixa você "Sangrando" (ícone acima da lista do esquadrão
  e bordas escuras pulsando). Segure <H> 3 s para o curativo (3 usos). Abaixo de 60% você fica
  "Ferido" e a mira balança de leve. 10 s sem dano e sem atirar: a vida volta até 60%.
  Acima de 60%, o kit médico (1) cura até 100% em 6 s. Caixas de munição reabastecem o kit.
  Provisório: chegar a vida zero ainda mata (o estado "caído" vem na próxima entrega).
Experimente à vontade: leve tiros e faça curativo andando; tente atirar no meio do curativo;
  fique quieto e veja a vida voltar; gaste o kit e encoste numa caixa; desligue "Regeneração" no F11.
Padrões em uso (diga se quiser outro):
  - tecla de segurar: H; andar não cancela, atirar cancela (wounds.cancelOnFire)
  - indicador: ícone com palavra e bordas (wounds.hudMode); barra de progresso (wounds.hudProgressBar)
  - kit com 3 usos e 1 kit médico (wounds.kitUses, wounds.medkitsStart)
Também, à vontade (conferência do herdado): no ARC_Eden sem escaramuça e num cenário do jogo base,
  abra a loja (F6), dirija um blindado pelo assento do artilheiro e mire e recarregue a torre.
O que o agente vai ler: as mudanças de estado, cada curativo, "Regen start/stop", o resumo do minuto
  (WND Summary) e, no herdado, as linhas da loja e do veículo sem nenhum erro.
```

## Registro de implementação

*(vazio — preencher ao concluir: plano A ou B da vida; `passRatio`; oscilação; testes de ouro 2, 6, 7, 12 (a)/(b); quadro de evidências marcado)*
