> **Anexo da sabatina 6** ([`12-sabatina-6-2026-12-14.md`](12-sabatina-6-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

# Sabatina 6 — Parecer do Juiz A (viabilidade na engine)

Data: 14/12/2026. Ramo lido: `fase-2-e0`. Pauta: `docs/tecnica/11-pauta-sabatina-6-fase-3.md`.

## Fontes e convenções

- **[doc online]** = visto na documentação oficial online (`community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/...`, doxygen 1.13.2, **versão do jogo não informada na página**). Toda linha marcada assim está com **versão a confirmar**. O implementador confirma no PC do usuário, nesta ordem:
  1. `python tools/vanilla.py find <Nome>` ou `python tools/vanilla.py class <Classe> <filtro>`;
  2. doc local (`D1`, sempre com `grep | head`);
  3. compilador (`tools/compilar.ps1`). Se o compilador recusar, a linha vai para a seção 11 do apêndice A.
- **[apêndice §n]** = já está em `apendice-a-api-verificada.md`.
- **[mod arquivo:linha]** = já compila no mod (caminho relativo a `ArcadeSkirmish/scripts/Game/ARC/`).
- Nenhum nome abaixo foi inventado. Onde não achei, digo que não achei e proponho a prova.

URLs principais usadas:
- `SCR_CharacterDamageManagerComponent`: [membros](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__CharacterDamageManagerComponent-members.html), [classe](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__CharacterDamageManagerComponent.html)
- `DamageManagerComponent`: [classe](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceDamageManagerComponent.html); `BaseDamageContext`: [classe](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseDamageContext.html)
- Hitzones: [`SCR_CharacterResilienceHitZone`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__CharacterResilienceHitZone.html), [`SCR_CharacterHitZone`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__CharacterHitZone.html), [`HitZone` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceHitZone-members.html)
- [`SCR_GameModeHealthSettings`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__GameModeHealthSettings.html); wiki [Damage System](https://community.bistudio.com/wiki/Arma_Reforger:Damage_System); [`Instigator` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceInstigator-members.html)
- Inventário e armas: [`SCR_InventoryStorageManagerComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__InventoryStorageManagerComponent-members.html), [`BaseMuzzleComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseMuzzleComponent-members.html), [`BaseWeaponComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseWeaponComponent-members.html), [`BaseWeaponManagerComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseWeaponManagerComponent-members.html), [grupo Weapon (enums)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/group__Weapon.html)
- IA: [`PerceptionComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfacePerceptionComponent-members.html), [`SCR_AIGroupPerception` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIGroupPerception-members.html) e [classe](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIGroupPerception.html), [`SCR_AIGroupUtilityComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIGroupUtilityComponent-members.html) e [classe](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIGroupUtilityComponent.html), [`SCR_AIUtilityComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIUtilityComponent-members.html), [`SCR_AIThreatSystem`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIThreatSystem.html), [`SCR_AICombatComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AICombatComponent-members.html), [`SCR_AIAttackClusterActivity`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIAttackClusterActivity.html), [`SCR_AIFireteamsClusterActivity`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIFireteamsClusterActivity.html), [`SCR_AIGroupFireteamManager`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIGroupFireteamManager-members.html), [`SCR_DeploySmokeCoverWaypoint`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__DeploySmokeCoverWaypoint-members.html), [`SCR_AIActivitySmokeCoverFeature`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIActivitySmokeCoverFeature-members.html) e [classe](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIActivitySmokeCoverFeature.html), [`SCR_AIVehicleUsageComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__AIVehicleUsageComponent-members.html)

## Achados que mudam o quadro (ler primeiro)

1. **O gancho de destruição não existe, e o crédito da `D-69` está morto.** `ARC_Runtime.NotifyEntityDestroyed` (`Core/ARC_Runtime.c:51`) não tem chamador. `ARC_Hooks.c` só tem `ArmaReforgerScripted`, `SCR_HelicopterControllerComponent`, `SCR_CharacterControllerComponent` e `SCR_VehicleDamageManagerComponent`. Por isso `m_OnEntityDestroyed` nunca dispara, e o crédito do morteiro (`Support/ARC_FireSupportModule.c:55` e `:967-990`) nunca roda. O `modded SCR_DamageManagerComponent.OnDamageStateChanged` já está declarado na §4.1 (item 3) e já tem assinatura provada (apêndice §13.8). **Proposta: criá-lo na E0 da Fase 3.** Não é ponto de entrada novo. É a base técnica da recompensa A5.
2. **O vanilla já tem quase todo o comportamento da INF-05**, pela doc online (versão a confirmar):
   - **Ataque com equipes:** `SCR_AIAttackClusterActivity` recebe `ftAttack` e `ftCover`, ou seja, uma equipe ataca e a outra cobre (fogo e movimento).
   - **Supressão:** `SCR_AIThreatSystem` mede a supressão (`ThreatProjectileFlyby`, `GetSuppressionMeasure`).
   - **Fumaça:** existe `SCR_DeploySmokeCoverWaypoint`, e a fumaça pode ser chamada direto por `SCR_AIActivitySmokeCoverFeature.Execute`. A atividade de cura já tem fumaça própria (`SCR_AIHealActivitySmokeCoverFeature`).
   - **Reação a um soldado caído:** o grupo recebe `SCR_AIGroupUtilityComponent.OnAgentLifeStateChanged(AIAgent incapacitatedAgent, …)`.

   A INF-05 vira principalmente **"provocar e tornar visível o que o vanilla já faz"**, com o código próprio só onde a prova mostrar que falta.
3. **Existe um jeito público de passar conhecimento de alvo para um grupo de IA:** `SCR_AIGroupPerception.AddOrUpdateGunshot(notnull IEntity shooter, vector worldPos, Faction faction, float timestamp, bool endangering)`. O grupo o alcança pelo campo público `SCR_AIGroupUtilityComponent.m_Perception`. Isso responde à D4 (marcação) com plano A concreto.
4. **O pipeline de dano tem um gancho público feito para isto.** `DamageManagerComponent.HijackDamageHandling(notnull BaseDamageContext)`: "as mudanças no contexto persistem; retorna `true` se o dano foi redirecionado ou descartado". O `SCR_CharacterDamageManagerComponent` já o sobrescreve (dano de queda). Com ele, a INF-01 dispensa a substituição completa do sistema vanilla.
5. **A TRC-03 ("vivo e não caído") já é cumprida** se "caído" for `INCAPACITATED`. `ARC_BodySwapModule.IsEligibleInternal` exige `GetLifeState() == ALIVE` (`Player/ARC_BodySwapModule.c:248`).
6. **O soldado caído continua "vivo" para o diretor.** `ARC_Util.IsAlive` usa `!IsDead()` (`Core/ARC_Util.c:125-139`). Então ele ocupa vaga do teto (correto pela `D-34`) e conta como contato no `ARC_ContactTracker.EnemyWithin` (`Director/ARC_ContactTracker.c:62-74`). O segundo ponto precisa de ajuste (B8).

---

## A3 — Pontos de entrada da INF-01

**Veredito: 🔧 viável com ajuste.**

**Desenho:**

```c
// ARC_Hooks.c (Fase 3, INF-01). Lista fechada: entra na 01-arquitetura §4.1 como item 7.
modded class SCR_CharacterDamageManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (super.HijackDamageHandling(damageContext))
			return true;                                   // o vanilla ja redirecionou (queda)
		return ARC_WoundsModule.StaticHijack(this, damageContext);   // false = continua, contexto talvez alterado
	}

	//------------------------------------------------------------------------------------------------
	override void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)
	{
		super.OnLifeStateChanged(previousLifeState, newLifeState, isJIP);
		ARC_WoundsModule.StaticLifeState(this, previousLifeState, newLifeState);
	}
}
```

- **Por que `HijackDamageHandling`.** É público, roda **antes** de o dano ser aplicado, e o contexto pode ser alterado (`damageValue`) ou o dano descartado (retorno `true`). É o único ponto em que dá para impedir que um tiro que não seja na cabeça mate. `OnDamage(notnull BaseDamageContext)` é `protected` e roda **depois** do dano: só serve para observar, porque a morte já aconteceu.
- **Por que `OnLifeStateChanged`.** É público no `SCR_CharacterDamageManagerComponent` (`void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)`). Entrega por evento a transição `ALIVE ↔ INCAPACITATED → DEAD`, sem sondagem.
- **Custo fora da escaramuça:** um `bool` estático. `StaticHijack` começa com `if (!s_bActive) return false;`, e `s_bActive` só é verdadeiro com o `ARC_Core` em RUNNING e o módulo ligado.
- **Convivência com o caminho de destruição (`D-41`).**
  - O `modded SCR_CharacterDamageManagerComponent` **não** sobrescreve `OnDamageStateChanged`.
  - A destruição continua só no `modded SCR_DamageManagerComponent.OnDamageStateChanged` (achado 1, apêndice §13.8). Como o `SCR_CharacterDamageManagerComponent` herda de `SCR_DamageManagerComponent` (via `SCR_ExtendedDamageManagerComponent`, pela lista de membros herdados), a morte de personagem passa pelo gancho único. Condição: o override vanilla de `OnDamageStateChanged` no `SCR_CharacterDamageManagerComponent` chama `super`. **Prova de leitura:** `python tools/vanilla.py grep "super.OnDamageStateChanged" --glob "*CharacterDamageManager*"`.
  - Plano B, se o vanilla não chamar `super`: o mesmo `modded SCR_CharacterDamageManagerComponent` ganha `OnDamageStateChanged` só para repassar a `ARC_Runtime.NotifyEntityDestroyed`, e o de `SCR_DamageManagerComponent` ignora personagens, para não contar duas vezes.
- **Convivência com o de veículo** (`SCR_VehicleDamageManagerComponent.ProcessCollision`, Fase 2): são classes irmãs, sem método em comum. Nada a fazer.
- **Convivência com o `modded SCR_CharacterControllerComponent` da Fase 2:** é outra classe. Nada a fazer.
- **Morte pelo mod com crédito:** quando o tempo de caído acaba, o soldado "desiste" ou o sangramento zera a vida, o mod mata com `SCR_DamageManagerComponent.Kill(notnull Instigator instigator)` [doc online, "neutraliza a entidade e registra o matador"]. O `Instigator` é o do último dano relevante, guardado no `ARC_WoundState`. Sem atacante: `Instigator.CreateInstigator(null)` [doc online]. A destruição então passa pelo gancho único com o matador original, e a recompensa da A5 funciona sem código especial.

**APIs:**
- `DamageManagerComponent.HijackDamageHandling(notnull BaseDamageContext)` → `bool`; `ShouldCountAsHit(...)` (roda depois do `HijackDamageHandling`); `OnDamage` (protegido). Fonte: [doc online, DamageManagerComponent].
- No `SCR_CharacterDamageManagerComponent`: `override bool HijackDamageHandling(...)`, `void OnLifeStateChanged(...)`, `OnDamageStateChanged` (protegido). Fonte: [doc online].
- Campos de `BaseDamageContext`: `damageType`, `damageValue`, `hitEntity`, `colliderID`, `struckHitZone`, `damageSource`, `ref Instigator instigator`, `hitPosition`, `hitDirection`, `damageEffect`. Fonte: [doc online].
- `SCR_DamageManagerComponent.Kill(notnull Instigator)` e `Instigator.CreateInstigator(IEntity)` (estático). Fonte: [doc online].
- `SCR_DamageManagerComponent.OnDamageStateChanged(EDamageState, EDamageState, bool)`: **provado** (apêndice §13.8, `CLD_RIS_Hooks.c:43-62`).

**Riscos:**
- O 1.9 pode ter outra assinatura de `HijackDamageHandling` (R-NOVO-1). A E0 compila só os dois métodos com log, como a Fase 2 fez com o `ARC_FlightProbe`.
- O dano por tempo (sangramento vanilla) provavelmente **não** passa pelo `HijackDamageHandling`. Ele é aplicado por hitzone. O desenho da B1 desliga o sangramento vanilla nos personagens da escaramuça por isso.

**Prova:** S7, itens a e b.

---

## B1 — Substituir o sistema vanilla ou ajustá-lo?

**Veredito: 🔧 (c) híbrido.** Vida e efeitos visuais, de animação e de IA continuam vanilla. As regras do mod (sangramento, regeneração, caído, morte) mandam. Com uma guarda contra o tiro letal que não seja na cabeça. A parte da guarda é **❓ (prova S7)**.

**Desenho (plano A):**

| Regra da INF-01 | Como |
|---|---|
| Dano normal | Passa pelo vanilla (efeitos de acerto, sangue na roupa, reação da IA a dano e o `SCR_AIThreatSystem` continuam). No `StaticHijack`: guarda `m_LastInstigator = ctx.instigator` e o tempo do dano, e marca `m_bBleeding = true` |
| **Tiro não letal na cabeça e qualquer tiro no corpo nunca matam** | No `StaticHijack`: `pred = ctx.struckHitZone.ComputeEffectiveDamage(ctx, false)` [doc online, `HitZone`] e `hp = GetDefaultHitZone().GetHealth()` [apêndice §5 + doc online]. Se `pred × passRatio >= hp − floorAbs`: reduzir `ctx.damageValue` na proporção, para a vida cair até `wounds.floorHealth`, e marcar `m_bDownPending`. `passRatio` (dano na hitzone atingida → dano na vida) é **medido na S7**. Se for 1, a fórmula é direta |
| **Tiro letal na cabeça** | `ctx.struckHitZone == GetHeadHitZone()` e `pred >= GetHeadHitZone().GetHealth()`: retorna `false` sem alterar nada, e o vanilla mata ("morte imediata") |
| Sangramento de 1%/s | Desligar o sangramento vanilla **por personagem** na escaramuça: `SetBleedingScale(0, true)` e `RemoveAllBleedings()` depois de cada acerto. O tick do módulo (0,5 s) tira `wounds.bleedPerSec × dt` da vida com `GetDefaultHitZone().SetHealthScaled(...)` [apêndice §5: `SetHealthScaled` existe no `DamageManagerComponent`; na `HitZone`, doc online]. Ao chegar a `floorHealth`, vira caído |
| Regeneração a 5%/s até 60% | Regeneração vanilla desligada por personagem (`SetRegenScale(0, true)`). No tick: sem dano há `regenDelaySec` (10 s) e sem atirar → `HealHitZones(maxHealth × regenPerSec × dt, false, wounds.regenCap)`. `maxHealThresholdScaled = 0,6` é exatamente o "até 60%" [doc online, `SCR_DamageManagerComponent.HealHitZones(float healthToDistribute, bool sequential=false, float maxHealThresholdScaled=1, array<HitZone> alternativeHitZones=null)`] |
| Bandagem (+10% e para o sangramento) | `RemoveAllBleedings()`, `m_bBleeding = false` e `HealHitZones(max × 0.10, false, 1)` |
| Kit médico (até 100% em 6 s) | `HealHitZones` em fatias por tick até 1,0, ou `FullHeal(true)` no fim [doc online] |
| Caído | `ForceUnconsciousness(0)` [doc online] → o vanilla põe o personagem em `INCAPACITATED` (animação, IA parada). O mod **segura** o estado, porque o vanilla acorda quando a resiliência regenera: a cada tick, `GetResilienceHitZone().SetHealthScaled(0)` enquanto caído |
| Reanimar (30% de vida) | `GetResilienceHitZone().SetHealthScaled(1)`, vida em `wounds.reviveHealth` e `UpdateConsciousness()` [doc online, público] |
| Morte ao fim do tempo, ao desistir ou de sangramento | `Kill(m_LastInstigator)` (A3) |
| Fora da escaramuça | `s_bActive = false`. No `OnSkirmishEnd`, cada personagem ainda vivo do `map` recebe de volta `SetBleedingScale(orig, false)` e `SetRegenScale(orig, false)`, com os valores originais guardados no `ARC_WoundState` pelos getters `GetBleedingScale()` e `GetRegenScale()` |

**Plano B (se a previsão da S7 falhar: algum tiro fora da cabeça mata).**
- Vida própria do mod (`ARC_WoundState.m_fHp`, de 0 a 1) como verdade.
- No `StaticHijack`, todo dano que não seja letal na cabeça é **descartado** (`return true`) depois de aplicado a `m_fHp`, com `ctx.damageValue × struckHitZone.GetDamageMultiplier(ctx.damageType) × GetBaseDamageMultiplier()` [doc online] dividido pelo `GetMaxHealth()` do personagem.
- O espelho visual é `GetDefaultHitZone().SetHealthScaled(m_fHp)`.
- **Custo do plano B:** perde a reação vanilla ao dano (animação de acerto, sangue, o "ferido" do `SCR_AIThreatSystem`). A supressão por projétil passando continua.
- **Não recomendado como plano A** pelo risco de deixar a IA "surda" ao dano.

**Por que não (a), substituir tudo:** é o mesmo que o plano B, mais todo o resto. Por que não (b), só escalas: o vanilla não tem "vida 0 → caído". A morte vanilla vem da hitzone de vida destruída, e a escala não muda isso.

**Riscos:**
- R-NOVO-2: a previsão erra.
- R-NOVO-3: o vanilla acorda ou mata o inconsciente.
- R-NOVO-9: o efeito de tela do sangramento vanilla some com o sangramento desligado. O indicador do mod (B7) cobre.
- Compatibilidade com mods de medicina (ACE-like): o `HijackDamageHandling` em cadeia com `super` convive, mas as escalas por personagem podem brigar. Registrar no log ao detectar escala diferente do padrão.

---

## B2 — "Vida"

**Veredito: ✅ (plano A) ou 🔧 (plano B).**

- **Plano A:** vida = `DamageManagerComponent.GetHealthScaled()`, que é a hitzone padrão de 0 a 1 [apêndice §5, `IsDestroyed`/`SetHealthScaled`; doc online: "returns the default hitzone's health as a value from 0 to 1"]. "Ferido" = `GetHealthScaled() < wounds.woundedThreshold` (0,6). Um único número, já coerente com o `CanBeHealed` (`Command/ARC_SquadCommandModule.c:558-564`) e com a IA vanilla.
- A doc online não diz se a hitzone padrão do personagem é a soma das físicas ou uma hitzone própria que recebe dano por regras de repasse (`SCR_HitZone.ApplyDamagePassRules`). A **S7 mede** `GetHealthScaled()` antes e depois de cada acerto e após `SetHealthScaled`/`HealHitZones`, para saber se o valor escrito **persiste** e não é recalculado pelas filhas.
- **Plano B:** `ARC_WoundState.m_fHp`.
- **Sangue:** a hitzone de sangue (`GetBloodHitZone()`) fica fora da conta. Com o sangramento vanilla desligado, ela não cai.

## B3 — Caído

**Veredito: ❓ depende da S7/S8; o caminho é claro.**

- **Inconsciência vanilla serve.** `ForceUnconsciousness(float resilienceHealth=0)` ("força a inconsciência independentemente da vida") e `ECharacterLifeState.INCAPACITATED` [apêndice §5]. Três cuidados:
  1. **Permissão:** `GetPermitUnconsciousness()`. A precedência é "prefab do personagem > Game Master > configuração do modo de jogo". O modo de jogo do mod precisa de `SCR_GameModeHealthSettings` com `IsUnconsciousnessPermitted() == true`. **O agente edita o prefab do modo de jogo** (regra de 06/12) se a S7 mostrar que o `ForceUnconsciousness` respeita a permissão.
  2. **Jogador morto na hora:** `SCR_GameModeHealthSettings.GetIfKillIndefiniteUnconscious()` mata "jogadores inconscientes sem acordar garantido" ao desmaiarem. Precisa ser falso no prefab (R-NOVO-3). A S7 testa no jogador.
  3. **Acordar sozinho:** o mod segura a resiliência em 0 (B1). Plano B: chamar `ForceUnconsciousness` de novo a cada tick se o estado voltar a `ALIVE` sem reanimação.
- **A IA vanilla reanima ou só trata?** Não achei na doc online uma "reanimação" vanilla com nome próprio. O que existe:
  - o grupo é avisado (`SCR_AIGroupUtilityComponent.OnAgentLifeStateChanged(AIAgent incapacitatedAgent, SCR_AIInfoComponent infoIncap, IEntity vehicle, ECharacterLifeState lifeState)`, protegido);
  - a atividade de cura tem fumaça própria (`SCR_AIHealActivitySmokeCoverFeature`).

  A cura vanilla trata sangramento e sangue. Com o mod segurando a resiliência, o tratamento vanilla **não acorda**. Por isso **a reanimação é do mod** (E5): um aliado a ≤ `wounds.reviveRadiusM` (2 m) por `wounds.reviveTimeSec` (5 s) acumulados reanima. A S8 mede se o vanilla já manda alguém até o caído.
- **Dano na cabeça "acima do limite":** `ctx.struckHitZone == dm.GetHeadHitZone()` (`SCR_CharacterHeadHitZone GetHeadHitZone()`) e o dano efetivo previsto ≥ vida atual da hitzone da cabeça (`HitZone.GetHealth()`). Ou seja, "o tiro destruiria a cabeça", e o vanilla mata. Chave para endurecer: `wounds.headLethalMinFraction` (padrão 0, só a regra da destruição). A S7 confirma que a cabeça destruída mata no vanilla (`SCR_CharacterHeadHitZone` sobrescreve `OnDamageStateChanged`, segundo a doc).

## B5 — Kit de 3 usos (parte técnica)

**Veredito: ✅ com a opção (a), contador do mod.**

- **(a) Contador no `ARC_WoundState`:**
  - `m_iKitUses` (padrão `wounds.kitUses = 3`) e `m_iMedkits` (padrão `wounds.medkitsStart = 0`; a quantidade inicial é gosto do usuário).
  - **Recarga:** na mesma varredura de 2 m da INF-02 (C1), uma entidade com `SCR_ArsenalInventoryStorageManagerComponent` (já compila: `Support/ARC_FireSupportModule.c:261`) zera para o cheio. Para a IA, o contador não é usado: a IA não usa a tecla.
  - **Vantagens:** não depende da mochila de cada facção (a FIA ou um mod podem não ter bandagem) e não mexe no inventário vanilla.
- **(b) Bandagens vanilla como usos:** viável, mas pior.
  - Exige identificar o item. Não achei na doc online uma classe "bandagem" segura para filtrar; o vanilla usa consumíveis de vários tipos.
  - Exige apagá-lo com `InventoryStorageManagerComponent.TryDeleteItem` (já compila: `Legacy/ARC_VehicleModule.c:395`).
  - E muda conforme o conteúdo.
- **Kit médico como item vanilla:** não achei um "kit médico" no vanilla pela doc. Há bandagem, torniquete, morfina e soro. Fica contador do mod.

## B8 — IA inimiga caída: teto, contato e limpeza (parte técnica)

**Veredito: 🔧.**

- **Teto (`D-34`):** o caído é um agente vivo. Ocupa vaga no `CountAlive` (`Director/ARC_DirectorModule.c:122-140`) e no limite do `AIWorld`. **Correto e obrigatório:** o teto não tem exceção, e soltar a vaga deixaria a engine com mais agentes do que o orçamento.
  - Consequência: com `applyToEnemyAI`, até `tempo_caido` × taxa de baixas fica "preso".
  - Medida técnica: `wounds.aiDownTimeSec` (padrão = `downTimeSec`, 45 s, para respeitar a `D-16`), com o número de caídos na linha `Health` do log (`Core/ARC_Core.c:198-227`), para o usuário ver se trava o ritmo.
  - **Não** mudar o `FreeBudgetFor`.
- **Contato:** hoje o caído conta como inimigo por perto (`ARC_ContactTracker.EnemyWithin`).
  - Proposta: `ARC_Util.IsActive(IEntity e)` = vivo e `GetLifeState() == ALIVE` [apêndice §5].
  - Usar em `EnemyWithin`, no `ARC_EnemyIntel.Scan` (contato por proximidade, `UI/ARC_EnemyIntel.c:162-187`) e no "inimigo a menos de 50 m" da TRC-02.
  - Inimigo caído não é ameaça nem contato.
- **Limpeza:** nada muda. O caído não é registrado. Quando morre (pelo `Kill` do mod ou por outro tiro), o `RefreshSquads` (`Director/ARC_DirectorModule.c:248-258`) o registra como corpo, como hoje.
- **Esquadrão:** o caído continua em `m_aMembers`. O líder caído é um risco (R-NOVO-10). O vanilla pode trocar o líder do grupo, e `ARC_Squad.GetLeader()` pode devolver o caído.
  - Proposta: `GetLeader()` passa a pular os não ativos para posição e ordens.
  - **A S8 registra** `AIGroup.GetLeaderEntity()` [apêndice §4] antes e depois de o líder cair.
- **Matar caídos:** um caído pode levar tiro e morrer. O vanilla mata, porque o dano que chega com `INCAPACITATED` passa pelo `StaticHijack`, e a guarda **não** vale para caídos. A guarda só age em `ALIVE`, como manda a INF-01: "não pode agir; morre em `tempo_caido` se não for socorrido". Um tiro num caído mata.

## B10 — Desempenho

**Veredito: ✅.**

- **`ARC_WoundState` sob demanda**, criado no primeiro dano em `map<IEntity, ref ARC_WoundState>` (chave fraca: entrada nula é removida no tick, regra "sem crescimento de memória" da §13).
- **Tick de 0,5 s** (`wounds.tickSec`). Processa só os estados com trabalho: sangrando, caído, em regeneração, em reanimação ou em kit médico. No pior caso, cerca de 80 entradas e de 1 a 4 chamadas de API cada, **sem traçado**. Custo estimado abaixo de 0,1 ms por tick. A S7 mede.
- **`StaticHijack` é por acerto, não por quadro.** Uma busca no `map`, uma previsão (`ComputeEffectiveDamage`) e uma comparação. Sem alocação, a não ser no primeiro dano do soldado.
- **"Sem atirar" (regeneração):**
  - Jogador: no tick, a queda do `GetCurrentMagazine().GetAmmoCount()` da arma atual (padrão de `Legacy/ARC_VehicleModule.c:154`; arma pelo `CharacterControllerComponent.GetWeaponManagerComponent()`, apêndice §15).
  - IA: só o critério "sem dano" (barato).
  - Leitura de gosto: a chave `assists.regen` vale para o jogador; para a IA, `wounds.aiRegen` (padrão `true`).
- **Log:** a linha `Health` ganha `wounded=N bleeding=N down=N`.

---

## C1 — Fontes de munição

**Veredito: 🔧.**

- **Corpos:** `ChimeraCharacter` com `GetCharacterController().IsDead()` [apêndice §5]. O inventário é lido pelo `InventoryStorageManagerComponent` do corpo, com `GetItems(out array<IEntity>)` (já compila: `Legacy/ARC_VehicleModule.c:355-359`) ou `FindItemsWithComponents(out array<IEntity>, array<TypeName>{BaseMagazineComponent})` [doc online]. Ignorar o carregador **inserido em arma**: filtrar item cujo `GetParent()` tem `BaseWeaponComponent`. O padrão do `R-13` já usa `FindComponent(WeaponComponent)` (`Director/ARC_Cleanup.c:160`).
- **Caixas:**
  - As caixas de arsenal vanilla (`AmmoBoxArsenal_*`, apêndice §16) **não têm itens dentro**: elas geram itens.
  - Detecção: `FindComponent(SCR_ArsenalInventoryStorageManagerComponent)` (já compila).
  - Plano A: `SCR_InventoryStorageManagerComponent.ResupplyMagazines(int maxMagazineCount=4, EMuzzleType muzzleType=-1, InventoryStorageManagerComponent mustBeInStorage=null)` sobre o inventário **do jogador**, antes conferido com `IsResupplyMagazinesAvailable(...)` [doc online]. É a ação vanilla de "reabastecer carregadores" num arsenal.
  - Plano B: `TrySpawnPrefabToStorage(ResourceName prefab, ...)` [doc online, `InventoryStorageManagerComponent`] com `BaseMuzzleComponent.GetDefaultMagazineOrProjectileName()` [doc online].
  - A S9 diz qual funciona e se o plano A gasta suprimentos.
- **Carregadores soltos no chão:** entidade com `BaseMagazineComponent` e sem `GetParent()`. Mesmo filtro, barato.
- **Mochilas no chão:** opcionais. Exigem abrir o armazenamento de um item. **Ficam fora da Fase 3** até a S9 mostrar como (`ammo.fromGroundStorages=false`).
- **Corpos fora de alcance pela limpeza:** a limpeza só apaga a mais de 50 m do jogador (`cleanup.minDistanceFromPlayer`, `Config/ARC_Config.c:279`). Não há conflito.

## C2 — Compatibilidade

**Veredito: ✅ pelo encaixe (`BaseMagazineWell`), com padrão já provado.**

- **Armas que o jogador carrega:** `BaseWeaponManagerComponent.GetWeapons(out notnull array<BaseWeaponComponent>)` [doc online]. O gerenciador vem de `CharacterControllerComponent.GetWeaponManagerComponent()` (apêndice §15).
- **Bocas de cada arma:** `BaseWeaponComponent.GetMuzzlesList(out notnull array<BaseMuzzleComponent>)` [doc online]. A arma com lança-granadas acoplado tem **uma boca a mais**, `EMuzzleType.MT_UGLMuzzle` [doc online, grupo Weapon], com encaixe próprio. **As granadas do lança-granadas contam sozinhas**, sem caso especial. O lança-rojão (`MT_RPGMuzzle`) idem: chave `ammo.pickRockets` (padrão `true`; é gosto).
- **Encaixe:** `BaseMuzzleComponent.GetMagazineWell()` [doc online] comparado com `BaseMagazineComponent.GetMagazineWell()` pelo `Type()`. É **o mesmo teste do `SameMagazine`** (`Legacy/ARC_VehicleModule.c:370-381`, que compila e roda). Montar no começo da varredura um `set` com os `typename` de encaixe das bocas do jogador (no máximo cerca de 6).
- **Carregador vazio ou quase:** ignorar se `GetAmmoCount() < ammo.minFillFraction × GetMaxAmmoCount()` (padrão 0,25), com os getters de `Legacy/ARC_VehicleModule.c:239-240`.
- **Granadas de mão:** **não** são carregadores. São armas com `EWeaponType.WT_FRAGGRENADE`/`WT_SMOKEGRENADE` [doc online]. A spec fala só de "carregadores". Chave `ammo.pickHandGrenades` (padrão `false`; é gosto). Se ligada: `BaseWeaponComponent.GetWeaponType()` [doc online] e o mesmo `TryMoveItemToStorage`.

## C3 — Transferência

**Veredito: ❓ (S9); API clara.**

- **Plano A:**
  1. `InventoryStorageManagerComponent` do jogador: `BaseInventoryStorageComponent to = playerInv.FindStorageForItem(item, EStoragePurpose.PURPOSE_DEPOSIT)` [doc online];
  2. `playerInv.CanMoveItemToStorage(item, to)`;
  3. `playerInv.TryMoveItemToStorage(item, to)` [doc online: `TryMoveItemToStorage(IEntity item, BaseInventoryStorageComponent to, int slotID=-1, InventoryOperationCallback cb=null)`].
  - Sem animação: é operação de inventário, não ação de personagem. A S9 confirma.
  - **Limite do inventário:** `FindStorageForItem == null` ou `CanMoveItemToStorage == false` encerra a varredura (é "até o limite").
- **Plano B:** `SCR_InventoryStorageManagerComponent.InsertItem(IEntity pItem, BaseInventoryStorageComponent pStorageTo=null, BaseInventoryStorageComponent pStorageFrom=null, SCR_InvCallBack cb=null)` [doc online].
- **Ponto a medir:** se a operação é **síncrona**. Se o resultado vier por callback, contar só no `OnComplete` para não anunciar o que falhou (R-NOVO-7). A notificação agrupa por tick (C4 é do usuário; tecnicamente, uma linha `ARC_Notify` por varredura com algo recolhido).
- **Fonte esvaziada:** `set<IEntity>` de fontes já vazias, limpo de nulos a cada 10 s, para não reabrir o mesmo corpo a cada 0,5 s.

## C6 — Desempenho

**Veredito: ✅.**

- Um `QueryEntitiesBySphere(pos, 2, Add, Filter)` [apêndice §1] a cada `ammo.scanSec` (0,5 s), só a pé:
  - sem `IsInVehicle()` [apêndice §5];
  - só vivo e não caído;
  - só na escaramuça;
  - só com `assists.autoAmmo` ligado.
- O filtro descarta logo o que não é personagem morto, arsenal nem carregador solto. No máximo `ammo.maxItemsPerScan` (6) itens movidos por varredura. **Sem traçado e sem nada por quadro.** O padrão de callback por método membro já compila em `Director/ARC_Cleanup.c:149-163`.

---

## D2 — O que é marcado

**Veredito: ✅ com uma tolerância.**

- **No toque da tecla:** `ARC_AimPoint.ComputeInto(res, mark.rangeM)` (1000 m, `Player/ARC_AimPoint.c:34`). Um traçado só no toque, nunca por quadro.
- **Classificação:**
  1. `res.m_HitEntity` é `ChimeraCharacter` vivo de esquadrão inimigo (`director.FindSquadOf`, já usado em `UI/ARC_EnemyIntel.c:137`) → **soldado** (10 s).
  2. `res.m_Vehicle` (`Player/ARC_AimPoint.c:86-87`) com algum ocupante inimigo (`BaseCompartmentManagerComponent.GetCompartments` + `GetOccupant`, apêndice §5) ou igual ao `m_Vehicle` de um esquadrão inimigo → **veículo** (20 s).
  3. Senão → **ponto** (`res.m_vPos`, 10 s).
- **Tolerância (pé no chão do arcade):** a 300 m, um soldado ocupa poucos pixels, e o traçado erra. Se o traçado não acertar personagem, procurar o membro de esquadrão inimigo mais próximo do raio da mira, com ângulo ≤ `mark.pickToleranceDeg` (padrão 1,5°) e a ≤ 1000 m. Confirmar com **um** traçado de linha de visão (o mesmo do D6). Isso **não** é assistência de mira (§1.4): não move a mira nem afeta tiro; só escolhe o que a marcação aponta.
- **Uso da posição:** a posição usada é a da entidade, porque o jogador **está vendo** o alvo. Diferente da `D-73`, que é passiva e usa posição percebida.

## D4 — Conhecimento para a IA

**Veredito: ❓ plano A promissor (S10); plano B garantido.**

- **Plano A:**
  - Para cada esquadrão aliado com líder a ≤ `mark.allyRadiusM` (300 m), sem o do jogador se ele lidera: `SCR_AIGroupUtilityComponent gu = SCR_AIGroupUtilityComponent.Cast(group.FindComponent(SCR_AIGroupUtilityComponent))` (padrão de `Command/ARC_SquadCommandModule.c:155-159`).
  - Depois: `gu.m_Perception.AddOrUpdateGunshot(target, targetPos, targetFaction, timestamp, false)`.
  - **Fontes:** `m_Perception` é `ref SCR_AIGroupPerception`, público [doc online]. A assinatura é `void AddOrUpdateGunshot(notnull IEntity shooter, vector worldPos, Faction faction, float timestamp, bool endangering)` [doc online, `Game/AI/Group/SCR_AIGroupPerception.c`].
  - **Unidade do `timestamp` (s ou ms) e base do relógio:** ler o chamador vanilla com `python tools/vanilla.py grep "AddOrUpdateGunshot"` antes de escrever.
  - **Ponto:** com marcação de ponto, `shooter` não pode ser nulo (`notnull`). Ponto não injeta conhecimento; só ordem (plano B).
- **Plano B (sem API de percepção):** "priorizar se estiverem livres" vira ordem.
  - Livre = esquadrão aliado não liderado pelo jogador, sem comando do jogador ativo e sem alvo `ENEMY` visto há menos de 10 s (o mesmo padrão de percepção de `Player/ARC_BodySwapModule.c:259-270`).
  - Recebe `ARC_WaypointUtil.Assign(squad, ARC_Resources.WP_SEARCH_DESTROY, pos, 30, false)` (`Core/ARC_Resources.c:12`).
  - Para o `ARC_OrderPlanner` não reescrever, o diretor ganha `ARC_DirectorModule.RequestFocus(ARC_Squad s, vector pos, float durationSec)` (padrão `mark.focusSec` = 60 s). O planejador pula esse esquadrão até o prazo.
- **Plano A e B juntos:** o plano A dá o conhecimento, e o B a prioridade. Não achei API pública de "prioridade de alvo" que dispense cluster. `SCR_AICombatComponent.SetAssignedTargets(array<IEntity>, SCR_AITargetClusterState)` [doc online] exige o estado de cluster do grupo e fica fora.
- **Riscos:**
  - R-NOVO-8: o "tiro ouvido" pode virar investigação, não ataque.
  - O teto não é afetado: nenhuma IA nova.

## D6 — Some da vista por 3 s

**Veredito: ✅.**

- **Módulo de marcação** com tick de 0,2 s (5 Hz), só quando há marca ativa. No máximo `mark.maxActive` (3), então no máximo 15 traçados/s. Cabe na §13: não é por quadro e tem orçamento próprio.
- **Linha de visão:**
  - origem: câmera (`GetCurrentCamera`, apêndice §1);
  - destino: `alvo.GetOrigin() + 1,5 m` (veículo: + 1,5 m também);
  - `TraceFlags.WORLD | TraceFlags.ENTS`, excluindo o jogador e o veículo dele (padrão de `World/ARC_Visibility.c:22-34`);
  - visível se a fração ≥ 0,99 **ou** se `TraceEnt`, subido à raiz, é o alvo.
- **Perda:** depois de `mark.lostAfterSec` (3 s) sem visão, a marca congela na última posição vista até expirar.
- **Desenho:** por quadro, só projeção (`ProjWorldToScreen`, apêndice §9), no padrão de `UI/ARC_WorldMarker.c` e `UI/ARC_EnemyIntel.c:210-248`.
- **Mapa:** não achei na doc local do projeto uma API de marcador dinâmico provada. `SCR_MapMarkerManagerComponent` só foi usado para **ler** (apêndice §8). Proposta técnica: desenhar no mapa com o `CanvasWidget` da Fase 1.2 (`Support/ARC_FireSupportMap.c`, apêndice §16), só com o mapa aberto. Os detalhes ficam para a etapa.

---

## E2 — Flanqueio visível

**Veredito: ❓ (S11). Plano A vanilla; plano B com grupo dividido.**

- **Fato:** o vanilla já divide o grupo em equipes (`SCR_AIGroupUtilityComponent.m_FireteamMgr`, `ref SCR_AIGroupFireteamManager`). O ataque a um cluster de alvos usa uma equipe que ataca e outra que cobre (`SCR_AIAttackClusterActivity(…, TFireteamLockRefArray ftAttack, TFireteamLockRefArray ftCover)`, `GetSpecificFireteams(…)`) [doc online]. Isso é "fixação + avanço". Não sei se o avanço é **lateral**, porque a doc não diz "flank".
- **Plano A (S11 decide):**
  - Medir no log, a cada tick de 1 s do diretor e só para os esquadrões perto do jogador: a ação atual do grupo (`gu.GetCurrentAction().ClassName()`, padrão já usado com o utilitário de agente em `Support/ARC_FireSupportModule.c:550-551`) e, se for `SCR_AIAttackClusterActivity`, os tamanhos de `GetSpecificFireteams`.
  - **Critério:** a fumaça automática (`tools/fumaca.sh`, sem jogador) em intensidade média mostra ≥ 3 ataques com duas equipes em 10 min, **e** o usuário, ao jogar, reconhece o padrão.
  - Aí o mod só **provoca** (o conhecimento da D4 e as ordens de ataque do diretor) e registra `[ARC][BHV] Flank (vanilla) squad=%1 attack=%2 cover=%3`.
- **Plano B (o mod divide):**
  - **Quem decide:** um ajudante do diretor, `ARC_FlankPlanner`, no tick de 1 s, dentro do rodízio `squadsPerTick`.
  - **Para quem:** esquadrão inimigo ou aliado não liderado pelo jogador, com ≥ `bhv.flankMinMembers` (4) **ativos**, alvo visto há menos de 10 s entre 80 e 300 m, sem flanqueio nos últimos `bhv.flankCooldownSec` (120 s), e no máximo `bhv.flankMaxConcurrent` (2) ao mesmo tempo.
  - **Grupo novo:** `SCR_AIGroup` do `ARC_Resources.GROUP_BASE` com `ARC_Util.SpawnAt` (já compila em `Core/ARC_Util.c:15-21`). Metade dos membros sai do grupo e entra no novo: `AIGroup.RemoveAgent` + `SCR_AIGroup.AddAIEntityToGroup` [apêndice §4]. **Nenhuma IA é criada**: os personagens são os mesmos, e o `CountAlive` não muda (`D-34`).
  - **Ordens:** o grupo de fixação recebe `WP_SUPPRESS` no alvo (`Core/ARC_Resources.c:16`). O de contorno recebe `WP_MOVE` para um ponto lateral (alvo + perpendicular × `bhv.flankOffsetM`, 80 m, validado pelo `ARC_PositionFinder`/navmesh) e depois `WP_SEARCH_DESTROY` no alvo.
  - **Reunião:** quando o contorno chega, depois de `bhv.flankTimeoutSec` (90 s), se o grupo de contorno ficar com ≤ 1 ativo, ou em qualquer evento de ciclo (troca de corpo, remoção do esquadrão, fim da escaramuça). Todos voltam ao grupo original, e o grupo novo é apagado (`SetDeleteWhenEmpty(true)`, apêndice §4).
  - `ARC_Squad` ganha `SCR_AIGroup m_FlankGroup`, e todo lugar que usa `m_Group` para ordens checa antes se há flanqueio.
- **Riscos (R-NOVO-6):**
  - Invariantes do `ARC_Squad`: um grupo só, `GetLeader`, `FindSquadOf`, a INF e a TRC "entra no esquadrão mais próximo".
  - O grupo novo pode contar no limite de agentes da engine. Não achei na doc se `SetLimitOfActiveAIs` conta grupos. A S11 registra `GetLimitOfActiveAIs()` e o número de grupos.
  - **Por isso o plano B nunca vale para o esquadrão do jogador.**

## E3 — Fumaça

**Veredito: ❓ (S11). As APIs existem na doc online.**

- **Fato:**
  - `SCR_DeploySmokeCoverWaypoint` existe [doc online: `SetMaxGrenadeCount(float)`, `SetSmokeCoverProperties(SCR_AIActivitySmokeCoverFeatureProperties)`, `GetMaxGrenadeCount()`]. O nome do prefab **não** está na doc. Obter com `python tools/rdb_lookup.py --regex "AIWaypoint_.*Smoke.*\.et$"`. **Nunca digitar o GUID.**
  - Existe também a chamada direta: `SCR_AIActivitySmokeCoverFeature.Execute(notnull SCR_AIGroupUtilityComponent groupUtility, vector targetPosition, SCR_AIActivitySmokeCoverFeatureProperties smokeCoverProperties, notnull array<AIAgent> avoidAgents, notnull array<AIAgent> excludeAgents, int maxPositionCount=1, SCR_AIActivityBase contextActivity=null)` [doc online], com `MAX_DISTANCE_TO_TARGET_POS_SQ = 40*40`.
- **Plano A (não troca o waypoint do grupo):** instância própria de `SCR_AIActivitySmokeCoverFeature` e propriedades. Se a classe não puder ser criada com `new` ou exigir configuração de prefab, a S11 mostra.
- **Plano B:** waypoint de fumaça na frente da fila (`group.AddWaypoint` com prioridade `PRIORITY_LEVEL_PLAYER`, padrão do apêndice §13.3), seguido da ordem que havia.
- **Quem tem fumaça:** `SCR_AICombatComponent.HasWeaponOfType(EWeaponType.WT_SMOKEGRENADE)` [doc online], buscado no personagem com `FindComponent(SCR_AICombatComponent)`. A confirmar se fica no personagem ou no agente. A S11 registra **por facção** quantos soldados têm fumaça ao nascer.
  - Se uma facção tiver 0, a aceitação ("3 fumaças em 10 min") é impossível.
  - D-NOVA-11 propõe dar 1 granada de fumaça ao líder do esquadrão sem fumaça (`TrySpawnPrefabToStorage`, prefab descoberto por `rdb_lookup.py`/catálogo, nunca fixo de memória).
  - É gosto (a spec diz "se tiver"), então vai ao usuário como questão, com padrão proposto `true`.
- **Gatilhos** (ajudante do diretor, tick de 1 s, cooldown `bhv.smokeCooldownSec` 60 s por esquadrão):
  1. o diretor ou o flanqueio manda mover mais de `bhv.smokeMinMoveM` (40 m) um esquadrão em contato, com supressão média ≥ `bhv.suppressThreshold` (E4) → fumaça entre o esquadrão e o cluster conhecido;
  2. reanimação ordenada sob fogo (E5) → fumaça no caído. A atividade de cura vanilla pode já fazê-lo (`SCR_AIHealActivitySmokeCoverFeature`).

## E4 — Reação à supressão

**Veredito: ✅ (o vanilla já tem); 🔧 só ajuste fino.**

- **Fato** [doc online, `SCR_AIThreatSystem`, `Game/AI/Components/SCR_AIThreatSystem.c`]:
  - mede supressão, tiros, ferimento e perigo;
  - recebe `ThreatProjectileFlyby(int count)` e `ThreatBulletImpact(int count)`;
  - tem `GetSuppressionMeasure()` e limiares `ALERTED 0,33` e `THREATENED 0,66`.
  - `SCR_AICombatComponent.UpdatePerceptionFactor(PerceptionComponent, SCR_AIThreatSystem)` sugere que o vanilla já reduz a percepção sob ameaça.
- **"Projétil a menos de 3 m" sem custo por quadro:** **não** rastrear projéteis por script. A detecção do projétil passando é da engine e chega ao `ThreatProjectileFlyby`.
- **O que o mod acrescenta**, no tick de 1 s, só para os esquadrões a ≤ 300 m do jogador (lembrando o LOD da IA distante, `UI/ARC_EnemyIntel.c:158-161`):
  - Leitura: `SCR_AIUtilityComponent u = SCR_AIUtilityComponent.Cast(aic.GetControlAIAgent().FindComponent(SCR_AIUtilityComponent))` (**já compila**, `Support/ARC_FireSupportModule.c:477-480`), depois `u.m_ThreatSystem.GetSuppressionMeasure()` [doc online: `m_ThreatSystem` é campo público do `SCR_AIUtilityComponent`].
  - Supressão ≥ `bhv.suppressThreshold` (0,33): `SCR_AICombatComponent.SetFireRateCoef(bhv.suppressedFireRateCoef = 0.6, false)` [doc online]; abaixo, volta a 1. Precisão: o vanilla já mexe na percepção. Não mexer em `SetAISkill`, que é da dificuldade (Fase 6, PRG-03).
  - Log: `[ARC][BHV] Suppressed squad=%1 avg=%2` para o critério de aceite.
- **Não vale para o jogador:** o corpo do jogador tem a IA desativada (`ARC_PossessionService`).

## E5 — Socorro a feridos

**Veredito: 🔧 (depende da B3 e da S8).**

- **Desenho**, no módulo de ferimentos, tick de 0,5 s, uma decisão por caído a cada 2 s:
  - **Quem socorre:** para cada caído aliado ao jogador ou inimigo (a regra vale para todos), o membro **ativo** mais próximo do **mesmo esquadrão** a ≤ `wounds.aiReviveSearchM` (40 m).
  - **Seguro o bastante:** supressão do socorrista < `bhv.suppressThreshold` (E4) **ou** nenhum inimigo visto a menos de 30 m (percepção, como em `Player/ARC_BodySwapModule.c:259-270`).
  - **Ordem:** waypoint `WP_HEAL` com `SCR_EntityWaypoint.SetEntity(caído)`, o padrão provado do comando Curar (`Command/ARC_SquadCommandModule.c:428-449`, recurso `{36ED7C150D5BB654}`). Ele faz **um** soldado ir até o ferido.
  - **Esquadrão liderado pelo jogador:** só se não houver comando do jogador ativo além de Seguir. Ao terminar, volta ao Seguir, como o Curar já faz em `:802-808`.
  - **Conclusão pelo mod:** soldado ativo do mesmo lado a ≤ 2 m por 5 s acumulados → `Revive()` (B1). Não depende de o vanilla aplicar bandagem.
  - **Jogador caído:** o mesmo, com os do esquadrão dele. A troca de corpo só é oferecida no fim do tempo ou ao desistir (TRC-01 fica com o `ARC_BodySwapModule`; o "desistir" chama `Kill(m_LastInstigator)`).
- **Dependências:** a S8 mede:
  - se o vanilla já manda alguém sozinho (`OnAgentLifeStateChanged`);
  - se o `WP_HEAL` aceita um alvo `INCAPACITATED`;
  - se a fumaça da cura vanilla aparece.

  Se o `WP_HEAL` recusar o caído, o plano B é `WP_MOVE` até o caído com raio de 1,5 m.

## E6 — Abandono de veículo danificado

**Veredito: 🔧.**

- **Fato:** o vanilla avisa o grupo da mudança de estado de dano do veículo (`SCR_AIGroupUtilityComponent.OnVehicleDamageStateChanged(SCR_AIVehicleUsageComponent, EDamageState)`, protegido; `SCR_AIVehicleUsageComponent.GetOnDamageStateChanged()`) [doc online]. Pelo nome, reage a estados (provavelmente `DESTROYED`), ou seja, **depois**. "Antes da destruição" é do mod.
- **Desenho**, no tick de 1 s do diretor, junto do `RefreshSquads` (`Director/ARC_DirectorModule.c:248-276`), que já trata o desembarque:
  - para cada esquadrão com `m_Vehicle` e tripulação dentro;
  - `SCR_DamageManagerComponent dm = SCR_DamageManagerComponent.GetDamageManager(veh)` [apêndice §5];
  - se `dm.GetHealthScaled() < bhv.abandonHealth` (0,3; o mesmo getter já usado em `Flight/ARC_FlightModule.c:722`) **ou** `dm.IsOnFire()` [doc online, versão a confirmar] → `ARC_WaypointUtil.Assign(s, ARC_Resources.WP_GET_OUT, …)` (recurso provado, `Core/ARC_Resources.c:19`) e depois `WP_DEFEND`;
  - o `RefreshSquads` já marca `m_bDismounted` e registra o veículo como abandonado (`:266-272`).
  - **Fora do abandono:** o veículo com o jogador dentro, a sessão do `AER` (helicóptero) e o esquadrão liderado pelo jogador.
  - **Desembarque imediato** (`GetOutVehicle(EGetOutType.TELEPORT…)`, `Command/ARC_SquadCommandModule.c:607`) só como plano B, porque não é "legível".
- **Riscos:** a vida da hitzone padrão do veículo pode não refletir motor ou casco. A S11 registra `GetHealthScaled` de 5 veículos atingidos até a destruição, para calibrar 0,3.

---

## Opiniões em outros itens (fatos de engine)

- **A4 (módulos):**
  - **Tecnicamente:** quatro ritmos diferentes: ferimentos 0,5 s, munição 0,5 s, marcação 0,2 s, comportamento 1 s (lido no tick do diretor). Um módulo por ritmo deixa cada chave `modules.<id>` cumprir a RNF-05 sem `if` espalhado.
  - **O gancho de dano precisa de um ponto estático estável** (`ARC_WoundsModule.StaticHijack`), que vira no-op com o módulo desligado.
  - **Dependências:** o comportamento depende do `ESC` (esquadrões); a marcação depende só do `ESC`.
  - Decisão do Juiz B.
- **A5:** resolvido tecnicamente pelo `Kill(m_LastInstigator)` (A3) **mais** o gancho de destruição que falta (achado 1). O evento `m_OnPlayerCreditedKill` no molde da `D-69` pode ser disparado no `m_OnEntityDestroyed` quando a raiz do instigador é o corpo do jogador.
- **B9:** escalas restauradas no fim e `s_bActive` falso fora da escaramuça (B1). Teste de regressão: o mundo `ARC_` com `modules.wnd=false` e um cenário vanilla (Conflict) com o mod carregado, 20 tiros, sem `[ARC][WND]` no log.
- **INF-01 "leve oscilação da mira":** `DamageManagerComponent.SetAimingDamage(float damage)`/`GetAimingDamage()` [doc online] é a oscilação vanilla por dano nos braços. Ferido → `SetAimingDamage(wounds.woundedAimDamage)` (0,3). A S7 mede se o vanilla sobrescreve.
- **E1:** existe `SCR_AIUtilityComponent.m_CommsHandler` [doc online]. A S11 pode registrar se a IA vanilla já fala ("contato", "recarregando"), para a Fase 6 saber de onde parte.
- **PRG-03 (gancho para a Fase 6):** "dano recebido pelo jogador 60/80/100%" cabe no mesmo `StaticHijack` (`ctx.damageValue *= escala` se `hitEntity` é o corpo do jogador). Só o gancho; a dificuldade é da Fase 6.

---

## Provas técnicas propostas para a E0 da Fase 3

Todas com sonda própria (`ARC_InfProbe.c`, só com `debugging.enabled`, no molde do `ARC_FlightProbe` da Fase 2) e comandos de chat de depuração no `ARC_Debug`. As provas S8 e S11 rodam **sem o usuário**, por `tools/fumaca.sh` (a regra de 06/12: o usuário só joga).

| Prova | Mede | Aprovação | Se reprovar |
|---|---|---|---|
| **S7 — Dano e caído** | (a) `HijackDamageHandling` e `OnLifeStateChanged` compilam e são chamados (contagem no log). (b) Previsão: 30 acertos variados (peito, membros, cabeça; fuzil e metralhadora; vida de 100% e de 15%); registrar `pred`, `passRatio` medido e a queda real da vida. (c) `SetHealthScaled`/`HealHitZones(…, 0.6)` na hitzone padrão persistem por 10 s. (d) `ForceUnconsciousness` em IA e no **jogador** (com e sem `IsUnconsciousnessPermitted`), segurar 45 s, `Revive` volta a `ALIVE`. (e) `Kill(instigator)`: o `GetInstigator()` no gancho de destruição é o atacante. (f) Cabeça letal mata. (g) `SetAimingDamage` persiste. (h) Custo do tick com 60 estados | (b) **0 mortes** fora da cabeça em 30 acertos, e vida final ≤ `floor + 2%`; (d) o jogador não morre ao cair; (e) o instigador é o certo em 5 de 5 | (b) → plano B da B1 (vida própria); (d) jogador morto → prefab do modo de jogo com `KillIndefiniteUnconscious` falso; se não houver como, caído do jogador simulado (controle travado + câmera), registrar; (c) → vida própria; (g) → sem oscilação, registrar |
| **S8 — IA e caído** | O vanilla manda socorro sozinho? O `WP_HEAL` aceita alvo `INCAPACITATED`? Líder caído: `GetLeaderEntity` antes e depois; contagem no teto; fumaça da cura vanilla | Registro dos quatro fatos (prova informativa) e `WP_HEAL` ou `WP_MOVE` chegando a ≤ 2 m em 3 de 3 | `WP_MOVE` com raio de 1,5 m; `GetLeader()` pula caídos |
| **S9 — Munição** | `GetItems` no corpo morto; `TryMoveItemToStorage` síncrono e sem animação; limite do inventário; encaixe do lança-granadas acoplado; `ResupplyMagazines` num `AmmoBoxArsenal_*`; custo da varredura | 5 de 5 recolhas corretas, sem item duplicado ou perdido; < 0,05 ms por varredura | `InsertItem` (SCR); caixa por `TrySpawnPrefabToStorage` |
| **S10 — Marcação** | `AddOrUpdateGunshot` (unidade do `timestamp`): o grupo aliado passa a ter o alvo em `m_aTargets` e muda de atividade em até 5 s?; acerto do traçado em soldado a 100, 300 e 600 m com e sem a tolerância de 1,5°; custo de 15 traçados/s | Grupo reage em 3 de 3; marcação acerta o soldado mirado em ≥ 9 de 10 a 300 m | Plano B (ordem com `RequestFocus`) |
| **S11 — Comportamento (fumaça automática)** | 10 min em intensidade média: ações de grupo com equipes de ataque e cobertura, soldados com fumaça por facção, `Execute` da fumaça ou waypoint de fumaça (GUID pelo `rdb_lookup`), supressão média, divisão de grupo (plano B) com `GetLimitOfActiveAIs`, vida de veículos até a destruição, falas vanilla | ≥ 3 ataques com duas equipes e ≥ 3 fumaças registradas; nenhuma IA a mais que o teto | Flanqueio → plano B (divisão); fumaça → waypoint ou entrega de granada (D-NOVA-11) |

## Riscos novos

| Id | Risco | Prob./impacto | Mitigação |
|---|---|---|---|
| R-NOVO-1 | A doc online não é a 1.9: `BaseDamageContext`, `HijackDamageHandling`, `AddOrUpdateGunshot`, `SCR_AIThreatSystem` e a fumaça podem ter outro nome ou assinatura | Média / alto | `tools/vanilla.py` antes de escrever; E0 só compila as sondas; divergências na seção 11 do apêndice |
| R-NOVO-2 | A previsão do dano efetivo erra, e um tiro fora da cabeça mata | Média / alto | S7(b); plano B (vida própria) |
| R-NOVO-3 | O vanilla acorda o caído sozinho ou mata o jogador inconsciente (`GetIfKillIndefiniteUnconscious`) | Média / alto | Resiliência segura em 0; prefab do modo de jogo; S7(d) |
| R-NOVO-4 | Caídos ocupam o teto por 45 s e reduzem o ritmo | Média / médio | Contagem na linha `Health`; `wounds.aiDownTimeSec`; contato ignora caídos |
| R-NOVO-5 | O gancho de destruição falta (`NotifyEntityDestroyed` sem chamador): o crédito da `D-69` e a recompensa da A5 não funcionam | **Certa** / médio | Criar o `modded SCR_DamageManagerComponent` (apêndice §13.8) na E0 da Fase 3 |
| R-NOVO-6 | Dividir o grupo quebra invariantes do `ARC_Squad`, da TRC e da INF | Média / alto | Plano B só se a S11 reprovar o vanilla; nunca no esquadrão do jogador; reunião em todo evento de ciclo |
| R-NOVO-7 | A operação de inventário é assíncrona ou falha sem aviso; a notificação mente | Média / baixo | Contar no callback; S9 |
| R-NOVO-8 | A marcação injetada vira só "investigar tiro" e tira o esquadrão do plano do diretor | Média / médio | `RequestFocus` com prazo; S10 |
| R-NOVO-9 | Sem o sangramento vanilla, somem os efeitos de tela e o "sangrando" vanilla da IA | Alta / baixo | Indicador do mod (B7); a IA ainda recebe dano normal |
| R-NOVO-10 | Líder caído: o vanilla troca o líder, ou o mod usa o caído como líder (posição, troca de corpo, ordens) | Média / médio | `GetLeader()` só com ativos; S8 |
| R-NOVO-11 | O LOD da IA distante (`SCR_AIGroup.c:118`, nota em `UI/ARC_EnemyIntel.c:158-161`) deixa supressão e percepção paradas longe do jogador | Alta / baixo | Comportamentos e leituras só a ≤ 300 m do jogador (é onde o observador está) |

## Decisões propostas

- **D-NOVA-1** — Entrada da INF-01: `modded SCR_CharacterDamageManagerComponent` com **só** `HijackDamageHandling` e `OnLifeStateChanged` (§4.1, item 7). Nenhum override de `OnDamageStateChanged` nessa classe. A destruição fica no `modded SCR_DamageManagerComponent` (item 3), que **é criado na E0 da Fase 3** porque não existe.
- **D-NOVA-2** — Vida = `GetHealthScaled()` da hitzone padrão (plano A). Sangramento e regeneração do mod, com o vanilla zerado por personagem só na escaramuça e restaurado no fim. Guarda contra a morte por tiro fora da cabeça no `HijackDamageHandling`. Plano B: vida própria.
- **D-NOVA-3** — Caído = `INCAPACITATED` por `ForceUnconsciousness`, segurado pelo mod. Reanimação do mod (≤ 2 m por 5 s), não pelos itens médicos vanilla.
- **D-NOVA-4** — Toda morte decidida pelo mod usa `Kill(último Instigator)`. A recompensa da A5 sai do gancho de destruição único (`D-41`).
- **D-NOVA-5** — Kit e kit médico são contadores do mod no `ARC_WoundState`, reabastecidos em entidades com `SCR_ArsenalInventoryStorageManagerComponent`.
- **D-NOVA-6** — Munição compatível por `typename` de `BaseMagazineWell` de todas as bocas das armas do jogador (inclui o lança-granadas acoplado e o lança-rojão). Granada de mão desligada por padrão. Varredura de 2 m a 0,5 s, no máximo 6 itens.
- **D-NOVA-7** — Marcação: conhecimento por `SCR_AIGroupPerception.AddOrUpdateGunshot` (plano A) e prioridade por ordem com `RequestFocus` no diretor (sempre). Tolerância de escolha de 1,5° com um traçado de confirmação. Linha de visão a 5 Hz, no máximo 3 marcas.
- **D-NOVA-8** — Supressão: nenhum rastreio de projétil por script. Usar o `SCR_AIThreatSystem` vanilla e só ajustar a cadência no tick.
- **D-NOVA-9** — Flanqueio: plano A vanilla (equipes de ataque e cobertura), provocado e registrado. Plano B (divisão do grupo por ajudante do diretor) só se a S11 reprovar.
- **D-NOVA-10** — `ARC_Util.IsActive` (vivo e `ALIVE`) para contato, inteligência e TRC-02. O caído conta no teto, mas não como contato.
- **D-NOVA-11** — Fumaça: `SCR_AIActivitySmokeCoverFeature.Execute` (A) ou waypoint de fumaça com GUID do `rdb_lookup` (B). **Questão ao usuário** (com padrão `true`): dar uma fumaça ao líder de esquadrão de facção sem fumaça, para o critério de aceite ser possível.

## Chaves de configuração propostas (padrões)

`wounds.*` (`ARC_CfgWounds`):

| Chave | Padrão | Observação |
|---|---|---|
| `applyToEnemyAI` | `true` | `D-16` |
| `tickSec` | 0.5 | |
| `woundedThreshold` | 0.6 | |
| `bleedPerSec` | 0.01 | |
| `floorHealth` | 0.01 | |
| `downTimeSec` | 45 | |
| `aiDownTimeSec` | 45 | |
| `reviveRadiusM` | 2 | |
| `reviveTimeSec` | 5 | |
| `reviveHealth` | 0.3 | |
| `aiReviveSearchM` | 40 | |
| `bandageHoldSec` | 3 | |
| `bandageHeal` | 0.10 | |
| `kitUses` | 3 | |
| `medkitsStart` | 0 | |
| `medkitTimeSec` | 6 | |
| `regenDelaySec` | 10 | |
| `regenPerSec` | 0.05 | |
| `regenCap` | 0.6 | |
| `aiRegen` | `true` | |
| `woundedAimDamage` | 0.3 | |
| `headLethalMinFraction` | 0 | |

`ammo.*`:

| Chave | Padrão |
|---|---|
| `radiusM` | 2 |
| `scanSec` | 0.5 |
| `maxItemsPerScan` | 6 |
| `minFillFraction` | 0.25 |
| `pickRockets` | `true` |
| `pickHandGrenades` | `false` |
| `fromGroundStorages` | `false` |

`mark.*`:

| Chave | Padrão |
|---|---|
| `rangeM` | 1000 |
| `soldierSec` | 10 |
| `vehicleSec` | 20 |
| `allyRadiusM` | 300 |
| `losHz` | 5 |
| `lostAfterSec` | 3 |
| `maxActive` | 3 |
| `pickToleranceDeg` | 1.5 |
| `focusSec` | 60 |

`bhv.*`:

| Chave | Padrão |
|---|---|
| `flankMinMembers` | 4 |
| `flankCooldownSec` | 120 |
| `flankMaxConcurrent` | 2 |
| `flankOffsetM` | 80 |
| `flankTimeoutSec` | 90 |
| `smokeCooldownSec` | 60 |
| `smokeMinMoveM` | 40 |
| `smokeSupplyIfNone` | `true` |
| `suppressThreshold` | 0.33 |
| `suppressedFireRateCoef` | 0.6 |
| `abandonHealth` | 0.3 |
| `abandonOnFire` | `true` |
| `nearPlayerM` | 300 |

Os padrões de gosto (kit, kit médico, rojões, granadas, fumaça dada) vão ao usuário como questões com padrão proposto.
