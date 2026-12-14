> **Anexo da sabatina 8** ([`16-sabatina-8-2026-12-14.md`](16-sabatina-8-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

# Sabatina 8 — Parecer do Juiz A (viabilidade na engine)

Data: 14/12/2026. Ramo lido: `fase-5` (código igual ao `fase-4-1`; o código de voo é o da Fase 2, E1–E6, `D-70`). Pauta: `docs/tecnica/15-pauta-sabatina-8-fase-5.md`.

## Fontes e convenções

- **[doc online, versão a confirmar]** = visto na documentação oficial online (`community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/...`), que não diz a versão do jogo (`R-47`). Antes de virar código, cada linha assim passa, nesta ordem, por `python tools/vanilla.py find|class|grep`, pela doc local (`D1`, sempre `grep | head`) e pelo compilador (`tools/compilar.ps1`). Divergência vai para o apêndice A §11.
- **[apêndice §n]** = já está em `apendice-a-api-verificada.md`.
- **[mod arquivo:linha]** = já compila no mod (caminho relativo a `ArcadeSkirmish/scripts/Game/ARC/`).
- **[não verificado]** = conhecimento geral do jogo, sem fonte neste ambiente. Vira passo de prova.
- O índice vanilla e o `resourceDatabase.rdb` não existem neste ambiente. Nenhum nome foi inventado; onde não achei, digo e proponho a prova.

Páginas usadas (membros): `SCR_VehicleDamageManagerComponent`, `SCR_DamageManagerComponent`, `BaseDamageContext`, `VehicleHelicopterSimulation`, `SCR_HelicopterControllerComponent` (com a cadeia `BaseVehicleControllerComponent`/`VehicleControllerComponent`), `SCR_RotorHitZone`, `SCR_EngineHitZone`, `FuelManagerComponent`, `BaseFuelNode`, `MissileMoveComponent`, `BaseMissileGuidanceComponent`, `RocketEjectorMuzzleComponent`, `SCR_SoundEvent` e a lista de classes (`annotated.html`, só a parte que a página entregou, até `SCR_Co...`).

## Achados que mudam o quadro (ler primeiro)

1. **O gancho certo para a AER-05 já está na classe que o mod modifica.** `SCR_VehicleDamageManagerComponent` herda `override bool HijackDamageHandling(notnull BaseDamageContext damageContext)` de `SCR_DamageManagerComponent` e não o sobrescreve [doc online, versão a confirmar]. É o mesmo gancho da Fase 3 (`D-90`), só que do lado do veículo: roda antes de o dano ser aplicado, o contexto pode ser alterado e `true` descarta ou redireciona o dano (`12a-sabatina-6-parecer-juiz-a.md:36`, `:69`). O `BaseDamageContext` traz `damageType`, `damageValue`, `struckHitZone`, `instigator`, `damageSource`, `hitPosition`, `impactVelocity`, `colliderID` [doc online]. **Basta um método a mais no `modded` que já existe** (`Core/ARC_Hooks.c:54-64`); nenhuma classe nova na lista fechada.
2. **Motor e rotor são zonas de dano com estado, não estados da simulação.** `VehicleHelicopterSimulation` não tem setter de estado de rotor (só `RotorGetState`, `RotorSetForceScaleState`, `RotorSetTorqueScaleState`, `RotorGetRPMTarget`) [doc online]. Quem destrói o rotor é `SCR_RotorHitZone` (`OnDamageStateChanged`, `UpdateRotorState`, `GetEfficiency`); quem tira potência do motor é `SCR_EngineHitZone` (`UpdateEngineState`, `m_fMinimumEnginePowerScale`, `m_fMinimumEngineStartupChance`) [doc online]. Consequência dupla: (a) com o dano interceptado (modelo B1-b), nada do vanilla volta a destruir motor, rotor ou tanque, nem a pegar fogo; (b) o **conserto** da AER-10 é curar zonas (`FullHeal`, `HealHitZones`, `HitZone.SetHealthScaled`), e o rotor volta pelo próprio `UpdateRotorState`.
3. **O alarme da AER-03 ficaria cego com a AER-05 ligada.** Ele lê a vida vanilla `GetHealthScaled()` (`Flight/ARC_FlightModule.c:720-722`). Com o dano interceptado, essa vida fica em 100% para sempre. A E1 tem de trocar a leitura pela barra do mod (com volta à vanilla quando a AER-05 está desligada).
4. **Há dois escritores da escala de força do rotor.** O atuador de física aplica `RotorSetForceScaleState(0, cfg.rotorForceScale)` no `Begin` e repõe `1` no `End` (`Flight/ARC_HeliActuator.c:315-318`, `:368-369`). Se a AER-05 usar a mesma escala para a perda de 20% e 50%, o `End` do atuador apagaria a perda. Precisa de um dono único que multiplique as fontes.
5. **A descida sem motor não precisa desligar o motor.** Os dois atuadores não agem sem motor (`Flight/ARC_HeliActuator.c:154-155`, `:325`) e o piloto automático religa o motor (`Flight/ARC_FlightModule.c:400-410`). O caminho mais barato e independente de prova é a **potência fingida**: na falha, o motor continua ligado por baixo, a escala de força do rotor cai para um valor que não sustenta a aeronave, e o guia num modo novo `AUTOROTATE` comanda descida e direção com o atuador que já funciona. O rotor continua girando (cumpre "mantém a rotação do rotor"); o motor só é desligado e travado depois do toque. A falha de verdade (motor desligado) fica como plano B, se a S20 mostrar que o modelo de voo vanilla sustenta a rotação com o coletivo embaixo.
6. **A descida controlada precisa abrir sessão mesmo com as assistências de voo desligadas.** O `DoTick` solta a sessão e retorna sem `flightCamera`, `flightLocks`, `orbitAutopilot` e `assistedLanding` (`Flight/ARC_FlightModule.c:124-126`, `:211-215`). Sem sessão não há guia nem atuador. Regra técnica: `AnyAssist` passa a ser verdadeiro também **enquanto** uma descida controlada está em curso.
7. **Míssil e guiagem existem na engine, despistador não.** A lista de classes tem `MissileMoveComponent` (com `SetVelocity`, `SetAngularVelocity`, `AddForce`, `AddTorque`, `GetCurrentFlightMode`, `GetCurrentEngineState`) e `BaseMissileGuidanceComponent` (sem nenhum membro de alvo ou travamento exposto ao script); o alvo entra só no `ProjectileMoveComponent.Launch(..., IEntity lockedTarget, ...)` [doc online]. **Não há nenhuma classe com "Countermeasure"**; `FlareMoveComponent` e as classes `...IllumFlare...` são do sinalizador de iluminação [doc online]. Logo: travamento não é legível pela API; o despistador e o "travamento" são do mod; enganar o míssil é agir sobre a entidade do projétil (apagar ou desviar), a provar.
8. **O despistador não precisa de 10 Hz.** O tempo até o impacto só importa no instante em que o jogador aperta a tecla: lê-se a posição do projétil seguido naquele quadro (um `GetOrigin`, sem traçado) e decide-se ali. O acompanhamento a 5 Hz basta para o aviso e para a janela curta em que um despistador já solto continua "no ar".
9. **Abastecer, recarregar foguetes e travar o motor têm caminho na API.** `FuelManagerComponent` só lê (`GetTotalFuel`, `GetTotalMaxFuel`, `GetFuelNodesList`), mas `BaseFuelNode.SetFuel(float)`/`GetMaxFuel()` escreve; `RocketEjectorMuzzleComponent` tem `CanReloadNextBarrel()`/`ReloadNextBarrel(IEntity)` e herda `GetDefaultMagazineOrProjectileName()`; `BaseVehicleControllerComponent` tem `ForceStopEngine()`, `SetEngineStartupChance(float)`/`GetEngineStartupChance()` e o controlador tem `GetOnEngineStop()` [doc online, versão a confirmar]. As metralhadoras de porta reusam o `SetAmmoCount` já provado (`Legacy/ARC_VehicleModule.c:256-298`).
10. **Os únicos sons disponíveis são de interface.** `SCR_SoundEvent` não tem nada chamado WARNING, ALARM, BEEP ou LOCK; os candidatos com ritmo de bipe são `SOUND_RESPAWN_COUNTDOWN` e `SOUND_RESPAWN_COUNTDOWN_END` [doc online, só a parte entregue da página]. O mod hoje só usa `ACTION_FAILED` (`Flight/ARC_FlightHud.c:266-274`). Plano B real: o mesmo som em ritmos diferentes (G3).

---

## A. Escopo, processo e estrutura

### A1 — Uma fase ou duas

**Veredito: aprovo (b): Fase 5 = AER-05, AER-06, AER-10 e AER-08; Fase 5.1 = AER-09.** Do lado da engine, a AER-09 é a única que precisa de peças de outras fases para ser verificável (pagamento do `REQ`, crédito de abate da Fase 3, fumaça do `BHV`/S17, mapa do ART). As quatro da Fase 5 só precisam do voo (Fase 2), do diretor (já existe) e da Q2. A AER-08 do lado da IA mexe no `ESC`, que existe desde a Fase 1.

### A2 — Quarta exceção ao portão

**Veredito: aprovo, com portões por etapa:**
- **E0 já**, no ramo `fase-5`, só sondas passivas com `debugging.enabled` (molde `D-86`/`D-102`). Todas as provas da E0 rodam sem a Fase 2 aprovada: usam o código de voo que já está no ramo e, quando precisam de aeronave no ar, o jogador voa no vanilla ou no voo assistido atual.
- **E1 em diante: Fase 2 aprovada** (a E1 mexe no `DoTick`, nos ganchos e no alarme do `AER`; sem a tabela da `fase-2/E0` decidida, mexer ali dobra o risco).
- **Nenhum portão do `PHYSICS`** para a AER-06 no método padrão (potência fingida, achado 5), que funciona com o atuador que a Fase 2 aprovar. Só o plano C da AER-06 (motor desligado com física) exige `flight.autopilotActuator = "PHYSICS"` aprovado (`D-102`).
- Teste integrado e merge: Fase 2 aprovada e, se a 2.1 já estiver no código, os testes de regressão dela.

### A3 — Dependência do código da Fase 2.1

**Veredito: aprovo (c) ajustada: nada da Fase 5 espera a 2.1.**
- **AER-06:** o `AUTOROTATE` entra **agora** no topo da cadeia de `if` do `ARC_FlightGuidance` e, na mesma decisão, na tabela da `D-76` como especial de prioridade máxima (`AUTOROTATE` > `AUTOLAND` > ...). A migração da 2.1 é mecânica (troca a cadeia por um `switch` "sem mudar ganhos nem cálculos", `fase-2-1/E1-arbitro-e-base.md:81`): o caso novo vira mais um `case`. Risco de reescrita baixo, desde que a ordem fique escrita nas duas fases.
- **AER-10:** a recarga percorre **todas** as bocas de arma da aeronave (gerenciador de armas do controlador, apêndice §16, e torres dos assentos), não o assento do jogador. Não precisa do `ARC_AerWeapons`, que lê o assento e o gatilho. Quando a 2.1 chegar, nada muda.
- **AER-09 (5.1):** "aeronave armada" = a aeronave tem pelo menos uma boca de arma (mesma varredura da AER-10, feita uma vez ao embarcar). Se o `ARC_AerWeapons` existir, usa a guarda dele.

### A4 — Dependência das Fases 3, 4 e 4.1

**Veredito: aprovo o molde da `D-103`, só para a 5.1.** A Fase 5 não depende das Fases 3 e 4 (o diretor e o catálogo já existem). Na 5.1: portão duro = Fase 5 E1 (estado da aeronave do jogador por getter estático) e `fase-3/E1` (`m_OnEntityDestroyed`, `ARC_KillCredit`). Moles: sem `REQ`, missão sem pagamento (log `paid=0 reason=NO_REQ`); sem `MRK`, só mapa e fumaça; sem fumaça provada (S11/S17b), só mapa; sem `ARC_MapPick`, nada muda (a missão não precisa de clique). A AER-10 usa os helipontos da S14(e) **se** a prova tiver rodado; senão, a própria E0 da Fase 5 acha helipontos com o mesmo método (S24).

### A5 — Ordem das etapas

**Veredito: aprovo a ordem da pauta**, com um ajuste: a parte de IA da AER-08 (vaga antiaérea no `ESC`) fica **na mesma etapa** que o alerta, porque sem atirador não há como testar o alerta numa sessão livre. Ordem no fim deste parecer.

### A6 — Onde ficam as funcionalidades

**Veredito: aprovo com ajuste.**
- **Lado da aeronave no `AER` global**, em classes sem tick próprio, chamadas pelo `DoTick`:
  - `Flight/ARC_Airframe.c`: registro por `EntityID` (não `IEntity` como chave: a entidade apagada deixa a chave pendurada) com barra, faixa, falha, despistadores e rearme de cada aeronave; limpeza a 0,5 Hz por `GetWorld().FindEntityByID`;
  - `Flight/ARC_HeliDamage.c` (AER-05), `Flight/ARC_Autorotation.c` (AER-06), `Flight/ARC_Countermeasures.c` (AER-08, lado da aeronave), `Flight/ARC_RearmZone.c` (AER-10), `Flight/ARC_AirframeHud.c` (G1);
  - `Flight/ARC_RotorScale.c`: **único** escritor de `RotorSetForceScaleState` (achado 4). Cada fonte (`PHYSICS`, `DAMAGE`, `AUTOROT`) registra um fator; aplica o produto; repõe 1 quando não sobra nenhuma. O atuador de física passa a chamá-lo em vez da simulação.
- **Lado da IA da AER-08 no `ESC`** (ele já monta a composição, `Content/ARC_ContentCatalog.c:83-98`, e é o único que cria soldados, `D-34`). Os antiaéreos ficam num registro do runtime, `ARC_AirThreatRegistry` (soldado, arma, facção), que o `ESC` preenche e o `AER` lê. Assim o `AER` não conhece o `ESC` e funciona sem ele (lista vazia).
- **AER-09: módulo novo `MSN` no `ARC_Core`**, tick 1 s, dependência dura do `ESC` (os pedidos vêm dos esquadrões dele), registrado depois do `SEQ`. Não pôr no `ESC`: o diretor já é o maior arquivo e o pedido tem estado de missão próprio.

### A7 — Alcance

**Veredito: aprovo o seguinte, por motivo técnico:**
- **AER-05, AER-06 e despistadores seguem o `flight.scope`** (são do voo e não leem o diretor). Com `ANYWHERE`, o registro aceita só a aeronave em que o jogador está ou esteve; na escaramuça, também as da facção do jogador.
- **Alerta de míssil e travamento só na escaramuça**: dependem dos antiaéreos registrados pelo `ESC`. Com `ANYWHERE`, o alerta só pega míssil achado pela varredura de esfera, se a S22 a aprovar.
- **AER-10 só na escaramuça** (as áreas dependem do lado aliado; fora dela, a loja herdada já dá aeronave nova).
- **AER-08 (IA) e AER-09 só na escaramuça** (fato).

### A8 — Pontos de entrada

**Veredito: aprovo um único acréscimo à lista fechada: o item 6 da `01` §4.1 ganha `HijackDamageHandling` no `modded SCR_VehicleDamageManagerComponent` que já existe.** Nenhum `modded` novo para AER-06, AER-08, AER-09 e AER-10.

```c
// Core/ARC_Hooks.c, dentro do modded SCR_VehicleDamageManagerComponent existente (Fase 5, AER-05)
override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
{
	if (super.HijackDamageHandling(damageContext))
		return true;                         // o vanilla ja redirecionou
	if (!ARC_HeliDamage.s_bActive)           // bandeira estatica: AER ligado, simplifiedHeliDamage, >= 1 aeronave registrada
		return false;
	return ARC_HeliDamage.StaticHijack(this, damageContext);
}
```

- Molde da `D-90`: sem lógica no `modded`, `super` primeiro, bandeira estática. Fora do caso, custo = um teste de `bool` por contexto de dano de qualquer veículo do mundo.
- A guarda da §1.4 (só aeronave) fica no `StaticHijack`: o dono precisa estar no registro, e só entra no registro entidade com `VehicleHelicopterSimulation`.
- O `ProcessCollision` continua como está (tolerância antes do `super`, `Core/ARC_Hooks.c:57-63`). A colisão que sobra chega ao `HijackDamageHandling` como contexto de colisão [a provar na S19], e aí vira barra.
- **Plano B** (o compilador recusa o `override`, ou o método é `final` na 1.9): `protected override void OnDamage(...)` no mesmo `modded`, que observa o dano **depois** de aplicado e devolve a vida das zonas atingidas (`HitZone.SetHealth` com o valor anterior). É pior: o fogo e a fumaça vanilla podem começar no meio. Registrar como desvio.
- **Plano C**: modelo B1-a (só ler a vida vanilla), sem gancho de dano; a destruição imediata por explosivo deixa de valer e vira desvio.
- **Alternativa recusada**: um `modded SCR_HelicopterDamageManagerComponent`. A classe não aparece na parte da lista de classes que li; não vale apostar uma entrada numa classe que talvez não exista.

### A9 — Eventos novos

**Veredito: aprovo, um escritor cada, assinaturas fixas:**

| Evento | Assinatura | Escritor | Quem assina |
|---|---|---|---|
| `m_OnAircraftDamageBand` | `(IEntity vehicle, int band, float health01)` | `ARC_HeliDamage` | HUD, ATM-02 (Fase 6) |
| `m_OnEngineFailure` | `(IEntity vehicle, int reason)` (`ARC_EEngineFailure`: `DAMAGE`, `VANILLA`, `FUEL`, `DEBUG`) | `ARC_HeliDamage` | `ARC_Autorotation`, ATM-02 |
| `m_OnAutorotationEnded` | `(IEntity vehicle, bool success, int crewAlive, int crewTotal)` | `ARC_Autorotation` | PRG-01 (medalha, Fase 6) |
| `m_OnMissileWarning` | `(IEntity vehicle, int stage, vector from)` (`ARC_EMissileStage`: `LOCK`, `LAUNCH`, `DEFEATED`, `HIT`, `LOST`) | `ARC_Countermeasures` | HUD, ATM-02 |
| `m_OnAircraftRearmed` | `(IEntity vehicle, int parts)` | `ARC_RearmZone` | Fase 6 (estatística) |
| `m_OnAirMissionStarted` / `m_OnAirMissionEnded` | `(int id, int targetType)` / `(int id, int result)` | `MSN` (5.1) | PRG-01, ATM-02 |

Ficam só como gancho (ninguém assina na Fase 5): `m_OnAutorotationEnded`, `m_OnAircraftRearmed` e os da 5.1 fora do HUD.

### A10 — Provas da E0

**Veredito: sonda nova `Flight/ARC_AirProbe.c`, não a `ARC_FlightProbe`.** A `ARC_FlightProbe` (842 linhas) é a sonda da `fase-2/E0`, ainda não decidida, e sai do código quando ela for decidida; misturar as duas prende a Fase 5 a essa decisão. A sonda nova segue o molde do `ARC_BattleProbe` da Fase 4: `debugging.airProbe = "S19,S20,..."` ou `"all"`, tick chamado pelo `AER` (para S19, S20, S23, S24) e pelo `ARC_Core` (S21, S22), e uma linha estática no `HijackDamageHandling` **só com `debugging.enabled`**, antes do teste da bandeira. Detalhe das provas na seção "Etapas".

### A11 — Combinações desligadas (RNF-05)

| Desligado | Efeito técnico |
|---|---|
| `modules.aer = false` | Nada da fase: sem registro, bandeira do gancho falsa, HUD da aeronave não existe; `ESC` não cria antiaéreo (o registro existe no runtime, mas ninguém o lê). A AER-09 não pede (o getter do `AER` devolve `null`) |
| `simplifiedHeliDamage = false` | Gancho devolve `false`: dano vanilla. A falha vanilla do motor (achado 2) **ainda** dispara a AER-06 se `autorotation` estiver ligada (C1-b). O alarme volta a ler `GetHealthScaled()` |
| `autorotation = false` | AER-05 a 0%: o motor é desligado de verdade (`ForceStopEngine`) e a queda é vanilla, sem destruir na hora. Falha vanilla: queda vanilla |
| as duas desligadas | Exatamente a Fase 2 |
| `modules.msn = false` | Sem missões |
| `modules.esc = false` | Sem antiaéreo nem missões; despistadores e rearme continuam (rearme só nas áreas de heliponto, que não dependem do diretor) |
| `flight.threat.enabled = false` | `ESC` não troca vaga por antiaéreo; despistadores continuam utilizáveis (sem nada para enganar) |

Presets `RNF05-sem-aer`, `RNF05-sem-dano`, `RNF05-sem-descida`, `RNF05-sem-msn` em `tools/testes/`.

---

## B. Dano simplificado (AER-05)

### B1 — Modelo

**Veredito: aprovo (b), interceptar.** Caminho:
1. `StaticHijack(dmg, ctx)`: acha o registro pelo `EntityID` do dono; se não houver, `false` (vanilla).
2. Soma `ctx.damageValue × fator(ctx.damageType)` num acumulador do quadro (o mesmo golpe explosivo chega como vários contextos, um por zona atingida, e a explosão também chama `DamageSurroundingHitzones`; o "golpe" é a soma por quadro e por instigador).
3. Se o golpe for explosivo pesado (B6) ou a colisão for de queda (B6), **deixa passar** com `struckHitZone` trocado pela zona padrão e o valor aumentado para destruir (preserva o instigador para o crédito da Fase 3). Plano B: `SetHealthScaled(0)` [apêndice §5], que perde o instigador.
4. Senão, desconta da barra e devolve `true` (o vanilla não vê o dano).
- **Ocupantes:** descartar o contexto provavelmente impede o `HandlePassengerDamage(EDamageType, float, Instigator)` vanilla [doc online, público]. Tiros que acertam o corpo do ocupante continuam (outro gerenciador). A S19 mede; se os ocupantes ficarem imunes ao estilhaço, o mod chama `HandlePassengerDamage` com o dano convertido (B13).

### B2 — Quais aeronaves

**Veredito: aprovo.** Registro preguiçoso: entra a aeronave em que o jogador embarca e, na escaramuça, qualquer helicóptero cujo `FactionAffiliationComponent` seja da facção do jogador no primeiro contexto de dano (inclui a comprada vazia e o apoio da 4.1, que é do jogador e tem tripulação de IA, `D-113`). Barra por `EntityID`; some quando a entidade some. Custo: um `map.Find` por contexto de dano de veículo, só com a bandeira ligada.

### B3 — Convivência com o gancho da Fase 2

**Veredito: aprovo, com ordem fixa e uma mudança de condição.**
- Ordem: `ProcessCollision` (tolerância zera `m_fDamageShare`, `Flight/ARC_FlightModule.c:897-915`) → `super` → contexto de colisão → `HijackDamageHandling` → barra. Nenhuma mudança no `ProcessCollision`.
- A tolerância hoje exige sessão e `assistedLanding` (`:899-903`). Ela continua igual no voo normal. **Durante a descida controlada**, vale com o limite `flight.autorot.touchToleranceMs` (8 m/s), mesmo sem `assistedLanding`, porque a descida abre sessão própria (achado 6).
- Testes da `fase-2/E4` repetidos na E2.

### B4 — Faixas e potência

**Veredito: aprovo `RotorSetForceScaleState` pelo dono único, com limite no guia para o atuador de física.**
- Manche virtual e voo vanilla: a escala tira sustentação; o PID do coletivo compensa até saturar; a sobra é a "perda de potência máxima". Funciona sem sessão (é a simulação).
- Atuador de física: ele escreve velocidade e ignora a sustentação, então o guia limita `maxClimbMs` e `maxSpeedKmh` pelo fator da faixa (0,8 / 0,5).
- `SetEngineEfficiency` existe mas é `protected` no gerenciador de dano [doc online]; não usar (o efeito no helicóptero é desconhecido).
- **[API, S20]:** medir a subida máxima com escala 1,0; 0,8; 0,5 no manche e no vanilla; critério: subida máxima cai de forma monótona e a 0,5 a aeronave ainda paira com o coletivo no máximo (senão, a faixa < 25% vira queda; ajustar o fator).

### B5 — Fumaça

**Veredito: aprovo, com plano B que já vem do vanilla.**
- Plano A: partícula de fumaça de motor do vanilla, presa à aeronave como filho [API: classe e chamada de criação de partícula a achar com `python tools/vanilla.py grep "ParticleEffectEntity" --limit 20`; prefab por `rdb_lookup.py --regex "(?i)particles/.*(smoke|engine).*\.ptc$"`]. Apagada ao curar e ao desligar a chave.
- Plano B: **espelhar a faixa na zona do motor** (`SCR_EngineHitZone` com `SetHealthScaled(0,45)` na faixa amarela, nunca abaixo do limiar de destruição) e deixar o vanilla tocar a própria fumaça (`PlayDestructionParticle`). Efeito colateral: o vanilla também mexe na potência e na chance de partida; a E2 mede e o `ARC_RotorScale` compensa.
- Guarda §1.4: o registro só aceita `VehicleHelicopterSimulation` (B2), então não há fumaça em veículo terrestre por construção.

### B6 — Destruição só com explosivo pesado

**Veredito: aprovo, com limite medido, não escolhido.**
- Tipo: `ctx.damageType` [API: valores de `EDamageType` com `python tools/vanilla.py enum EDamageType`; espera-se algo como `EXPLOSIVE`, `KINETIC`, `FRAGMENTATION`, `COLLISION`, `FIRE`]. Tamanho: soma do golpe por quadro (B1).
- A S19 registra a soma por golpe para fuzil, metralhadora, foguete de helicóptero, RPG e, se houver, míssil antiaéreo. O padrão de `flight.damage.instantKillDamage` fica **entre o RPG e o míssil** (risco técnico baixo; a escolha "RPG destrói?" é de gosto, QT abaixo).
- Queda: não usar o dano da colisão (varia com a massa e o ponto); usar a velocidade que o `OnBeforeCollision` já calcula (`:906-909`). Acima de `flight.damage.crashKillMs` (padrão 15 m/s), deixa passar ao vanilla; abaixo, vira barra.
- Rotor batendo em árvore: contexto com `struckHitZone` do tipo `SCR_RotorHitZone` conta com fator próprio (`rotorStrikeScale`), senão o rotor vira uma serra indestrutível.
- A 0%: golpe explosivo acima de `instantKillDamageAtZero` (padrão a metade) destrói; tiro de fuzil não.

### B7 — Escala [J/U]

**Nota técnica:** fator por tipo de dano (`scaleKinetic`, `scaleExplosive`, `scaleCollision`), não por arma: o contexto não diz qual arma atirou sem ler o `damageSource` [API]. Calibrar pela S19. Sem risco no padrão proposto.

### B8 — Voltar ao vanilla

**Veredito: aprovo.** Ligar: barra = `GetHealthScaled()` da zona padrão. Desligar: zona padrão recebe a barra (`SetHealthScaled(barra)`), as outras zonas ficam como estavam (intactas, porque o mod não deixou dano chegar), fumaça e escala de rotor do dano voltam a 1. Mesmo procedimento no fim da escaramuça (escopo `SKIRMISH`), no `Shutdown` e no `Release` do registro; log `[ARC][AER] Damage restored vanilla on N aircraft`.

### B9, B10, B11 — Barra, §1.4, alerta

**Notas técnicas:** a barra precisa do HUD da aeronave sem sessão (G1). O alarme da AER-03 passa a ler `ARC_Airframe.GetHealth01(vehicle)` (barra com AER-05 ligada, vanilla com ela desligada; achado 3). Som só na troca de faixa e no intervalo de 10 s, com o temporizador de 2 s que já existe (`Flight/ARC_FlightHud.c:266-274`). Sem risco técnico.

### B12 — Piloto automático religando o motor

**Veredito: aprovo.** `KeepEngineRunning` (`Flight/ARC_FlightModule.c:400-410`) ganha a guarda `if (m_Airframe.IsEngineLocked(vehicle)) return;`. Na potência fingida o motor **fica ligado de propósito** durante a descida; quem trava é a AER-06 no toque (`ForceStopEngine` + `SetEngineStartupChance(0)`, guardando o valor antigo para o conserto) [doc online, versão a confirmar]. Plano B, se `SetEngineStartupChance` não existir: a cada 0,5 s, motor ligado numa aeronave travada → `ForceStopEngine()`.

### B13, B14

**Veredito: aprovo os padrões.** B13: ver B1 (S19 decide se o mod repassa `HandlePassengerDamage`). B14: nada a pagar; a destruição da aeronave do jogador passa pelo caminho vanilla e chega ao `OnControllableDestroyed` da Fase 3 como qualquer outra.

---

## C. Descida controlada (AER-06)

### C1 — O que dispara

**Veredito: aprovo, com regra única por sinal físico:**
- AER-05 ligada: barra chega a 0 (`m_OnEngineFailure(DAMAGE)`).
- AER-05 desligada: motor desligado com a aeronave no ar (`agl > flight.autorot.minAglM`, 8 m) por mais de 0,5 s e rotor principal inteiro. Distinguir "falhou" de "o jogador desligou" não é confiável [a API só dá `GetOnEngineStop` e o estado da `SCR_EngineHitZone`]; desligar no ar é, na prática, pedir a descida. Motivo no log: zona do motor destruída → `VANILLA`; `GetTotalFuel() <= 0` → `FUEL`; senão `VANILLA`.
- Rotor principal destruído: sem descida (cai), só alarme. Rotor de cauda destruído (só possível com a AER-05 desligada): descida **só** com o método de física (o manche não segura o rumo sem rotor de cauda); com o manche, só alarme.
- Abaixo de `minAglM`: não entra; o pouso assistido normal cuida.

### C2 — Modo do guia

**Veredito: aprovo `AUTOROTATE` como especial de prioridade máxima**, na cadeia atual (A3) e na tabela da `D-76`. Cancela órbita, travas, `LEVEL`, ataque, pouso automático; nenhuma tecla cancela; termina no toque, com a aeronave destruída ou quando a falha some (rearme ou depuração).

### C3 — Quem move a aeronave sem motor

**Veredito: (b) reformulada como "potência fingida" é o plano A; (a) e (c) viram B e C.** Tabela de decisão da S20:

| Método (`flight.autorot.method`) | Como | Depende de | Quando é o padrão |
|---|---|---|---|
| `FAKE_POWER` (A) | Motor continua ligado; `ARC_RotorScale` fonte `AUTOROT` = `descentScale` (padrão 0,35) que não sustenta; guia comanda descida alvo (8–10 m/s), avanço e rumo; atuador em uso (manche ou física) | Só a escala de força funcionar no manche (S20-a) | Padrão já na E3 |
| `ENGINE_OFF_STICK` (B) | `ForceStopEngine`; a exceção "sem motor" no `Apply` do manche (`:154-155`) só no modo `AUTOROTATE`; coletivo embaixo e frenagem pelo coletivo | S20-b: com o motor desligado e o coletivo escrito embaixo, `RotorGetRPM(0)` fica ≥ 80% do valor de cruzeiro por 20 s (o modelo vanilla faz autorrotação) | Se a S20-b aprovar e o usuário preferir o som real do motor parado |
| `ENGINE_OFF_PHYSICS` (C) | `ForceStopEngine`; exceção "sem motor" no `Apply` da física (`:325`); planeio por `SetVelocity` | Portão do `PHYSICS` (`D-102`) | Se A e B reprovarem |

Com o jogador fora do assento do piloto e `autopilotActuator = "AUTOHOVER"`, nenhum método funciona: a descida usa a física (`m_AutoPhysics`) mesmo assim, ou, sem ela, só alarme (registrar).

### C4 — Rotação do rotor

**Veredito: resolvido pelo `FAKE_POWER`** (o motor gira o rotor). No método B, `RotorGetRPM`/`RotorGetRPMTarget` [doc online] medem; não há setter de rotação. No método C, o rotor desacelera: desvio registrado.

### C5, C6 — Controle e ponto [J/U]

**Notas técnicas:** a direção sai do `ARC_FlightIntent` atual (câmera ou A/D), que só lê com o contexto `ARC_FlightContext` ativo: a descida abre sessão (achado 6) e ativa o contexto mesmo com as assistências de voo desligadas. O ponto à frente reusa o `ARC_LandingZoneFinder` (5 Hz, `Flight/ARC_FlightModule.c:627-636`) com o raio limitado ao alcance do planeio (altura × razão de planeio, `glideRatio` padrão 3). Sem risco técnico nos padrões.

### C7 — Frenagem

**Veredito: aprovo.** A `flareAglM` (15 m): o `ARC_RotorScale` sobe a fonte `AUTOROT` para `flareScale` (1,0) por até `flareSec` (3 s) — a "energia do rotor" fingida —, o guia leva a descida a ≤ 3 m/s e o avanço a ≤ 5 m/s com os mesmos trechos do `LANDING`. Inclinação e água: avisos da Fase 2 (`:690-697`). Tolerância de toque maior (B3).

### C8 — Sucesso, inutilizada, tripulação

**Veredito: aprovo.**
- Sucesso = toque (`m_bTouchdownEvent`, `Flight/ARC_FlightGuidance.c:648-661`) com `vs ≥ -autorot.successMaxVs`, aeronave não destruída 2 s depois e ocupantes vivos (`ARC_Util.IsActive` se a Fase 3 existir; senão `IsDead`).
- Inutilizada: `ForceStopEngine` + `SetEngineStartupChance(0)` (B12); o registro marca `locked`; a sessão é solta.
- Tripulação de IA sai: `CompartmentAccessComponent.GetOutVehicle(EGetOutType.TELEPORT, ...)` [apêndice §15, uso em `SCR_DisembarkContextAction.c:79`] depois de 1 s parada.
- Depois: a aeronave **sai do registro** e volta ao dano vanilla com a zona padrão em `max(barra, 0,2)`, para que o inimigo possa destruí-la; `RegisterAbandoned` (`Director/ARC_Cleanup.c:33`) se o `ESC` existir.

### C9 — Jogador fora do piloto

**Veredito: aprovo.** O estado `AUTOPILOT` já segura a sessão (`Flight/ARC_FlightModule.c:239-241`); com `AUTOROTATE` ativo, `AutopilotHolds` devolve verdadeiro sempre. O alarme "Aperte Y" continua; a descida não espera.

### C10, C11

**Veredito: aprovo.** Log `[ARC][AER] Autorotation start agl= speed= method= reason=` e `Autorotation end result=OK|CRASH vs= hs= slope= crewAlive=n/m`; `Summary` conta sucessos com `slope < 10`. Ação de depuração "falha de motor agora" (dispara `m_OnEngineFailure(DEBUG)` com a barra em 0). C11: padrão da pauta.

---

## D. Ameaça antiaérea, alerta e despistadores (AER-08)

### D1 — Verificação da Q2 (S21)

**Veredito: aprovo o procedimento da pauta, com três fontes e uma previsão:**
1. `python tools/rdb_lookup.py --regex "(?i)prefabs/weapons/.*(igla|strela|stinger|fim.?92|9k3[28]|manpad|_aa_|sa.?7|sa.?18).*\.et$" --limit 100` (jogo base e mods carregados).
2. Catálogos e arsenal da facção: `python tools/vanilla.py enum EEditableEntityLabel ROLE_` (há rótulo antiaéreo?), `vanilla.py enum SCR_EArsenalItemType` (há tipo de lançador?) e a leitura de arsenal da S14 da Fase 4 (mesmo código).
3. Montadas: `WEAPONS_TRIPOD` (`EEntityCatalogType`, apêndice §16) e veículos com torre de metralhadora pesada.
- Saída: `[ARC][PRB] S21 manpads=<n> list=<...> mountedAA=<n> hmg=<n> factions=<...>`.
- **Previsão [não verificado]:** o vanilla não tem lançador antiaéreo portátil nem canhão antiaéreo; tem metralhadoras pesadas (tripé e veículos). A RHS, que o usuário carrega, tem. Se as facções da escaramuça forem vanilla, a Q2 cai no "0 portáteis" e o alerta de míssil **nunca dispara** sem a D3. O implementador não decide isso: é a QT de gosto D3, e o código fica pronto para os dois casos.

### D2 — O que conta como montada

**Nota técnica:** "antiaérea montada" = arma de tripé ou de torre com munição de calibre ≥ 12,7 mm [API: calibre não é legível; usar o nome do prefab e o rótulo do catálogo]. Sem nenhuma, a ameaça antiaérea some e o log diz `Warn`. Sem risco no padrão.

### D3 — Lançador de outra facção [U]

**Nota técnica:** dar o lançador a um soldado de outra facção é viável pelo mesmo caminho do D4 (arma no inventário). Risco técnico médio: o lançador da RHS pode depender de scripts e entradas da própria RHS para travar (a IA vanilla talvez não saiba usar). A S22 testa com o lançador que existir.

### D4 — Como a IA antiaérea aparece

**Veredito: aprovo, sem IA nova.**
- No `BuildSquadComposition` (`Content/ARC_ContentCatalog.c:83-98`), uma vaga de fuzileiro vira `ARC_ERole.ANTIAIR` se a cota permitir: `flight.threat.maxPerFaction` (2) contados entre os antiaéreos **vivos** do registro.
- Classificação nova em `ARC_ContentRules.ClassifyCharacter` (`Content/ARC_ContentRules.c:62-86`): rótulo antiaéreo, se a S21 achar um; senão nomes (`aa`, `manpads`, `igla`, `strela`, `stinger`).
- Sem prefab de função: fuzileiro + lançador e 1 míssil no inventário por `TrySpawnPrefabToStorage` (caminho da `fase-3/E0` S9, plano B), arma descoberta pela S21.
- Padrão técnico: só inimigo, e só cria a vaga quando o jogador já esteve numa aeronave nesta escaramuça (evita gastar a cota na infantaria).

### D5 — A IA usa o lançador contra helicóptero? (S22)

**Veredito: prova obrigatória.** Procedimento: helicóptero da facção do jogador pairando a 400 m e 150 m de altura com o piloto automático (`HOVER_LOCK`), um antiaéreo inimigo criado pela sonda (fora do orçamento, só depuração). Registrar por 90 s: arma atual do soldado (`GetCurrentWeapon`), alvo na percepção (`GetTargetsList`, padrão `Support/ARC_FireSupportModule.c:1008-1033`), disparo (`GetOnWeaponFired`, apêndice §16). Critério: disparo em ≤ 60 s em 3 de 3 tentativas.
- Plano B: forçar o alvo [API: `python tools/vanilla.py grep "SetTarget\|ForceTarget" --glob "*AICombat*" --limit 20`].
- Plano C: só metralhadoras pesadas (D2); o alerta de míssil fica sem atirador e a fase registra.

### D6 — Travamento

**Veredito: aprovo (a), simulado, a 5 Hz.** Um antiaéreo registrado, com o lançador como arma atual (a IA já o empunhou), e a aeronave na lista de alvos dele com `GetTimeSinceSeen() < 1` e a até `threat.lockRangeM` (padrão 3.500 m), por `threat.lockSec` (1,5 s) → `LOCK`. Custo: ≤ 2 soldados × uma leitura de lista a 5 Hz. Sem traçado. A RHS pode ter travamento próprio, mas não há API de leitura (achado 7).

### D7 — Disparo e acompanhamento

**Veredito: aprovo (c), em camadas:**
1. **Antiaéreo registrado:** assinar `SCR_MuzzleEffectComponent.GetOnWeaponFired()` da arma dele (apêndice §16, entrega o projétil). Desassinar quando ele morre ou troca de arma.
2. **Desconhecido (só se a S22 aprovar o custo):** `QueryEntitiesBySphere(aeronave, threat.scanRadiusM, ...)` a 2 Hz, filtrando entidades com `BaseMissileGuidanceComponent` e velocidade apontada para a aeronave. Risco: projéteis podem nem entrar na consulta de entidades; a S22 mede `found` e `avgMs`. Sem aprovação, desligado (`threat.scanUnknown = false`).
- Acompanhamento: no máximo `threat.maxTracked` (2) projéteis, posição a 5 Hz, perdido quando a entidade some (`LOST`) ou a distância cresce por 1 s.

### D8, D9 — Indicador e sons [U]

**Notas técnicas:** seta e texto no HUD da aeronave (G1), sem traçado (direção = posição do lançador ou do projétil menos a aeronave). Sons: só eventos de interface; padrão técnico `SOUND_RESPAWN_COUNTDOWN` a 1 Hz no travamento e `SOUND_RESPAWN_COUNTDOWN_END` a 4 Hz no disparo [doc online]; a P15 toca os candidatos para o usuário escolher. Plano B: `ACTION_FAILED` em dois ritmos.

### D10 — Despistadores nativos (S23)

**Veredito: o mod faz os seus; a S23 só confirma que não há nativo.** Nenhuma classe "Countermeasure" na API (achado 7). A S23: (1) `python tools/vanilla.py grep "(?i)countermeasure|chaff|decoy" --limit 20`; (2) na aeronave da RHS, listar os componentes cujo nome de classe contém `Counter`, `Flare` ou `Decoy` [API: listagem de componentes da entidade, nome a confirmar no índice]; (3) `rdb_lookup.py --regex "(?i)(flare|countermeasure|decoy).*\.(et|ptc)$"` para o visual. Se a RHS tiver os seus, a tecla do mod não os aciona (seriam dois sistemas); o mod só soma as cargas próprias e registra.
- Visual: partícula de faísca achada pela S23, criada atrás da aeronave e soltando-se com a velocidade dela; plano B: só som e texto "DESPISTADOR".

### D11 — Como engana

**Veredito: aprovo (a), com (b) e (c) como planos, decidido na S22:**
- No quadro da tecla: para cada projétil seguido, `tti = distância ÷ velocidade de aproximação` (posição lida na hora; velocidade de `MissileMoveComponent.GetVelocity` ou da diferença de duas leituras). Se `0 < tti ≤ flares.windowSec` (2 s) → sorteio de `flares.successChance` (0,85). A janela continua aberta por `flares.activeSec` (1 s) depois da tecla, reavaliada a 5 Hz (achado 8).
- Enganado, (a): apagar o projétil (`SCR_EntityHelper.DeleteEntityAndChildren`, apêndice §5) e criar no lugar a partícula de explosão do próprio míssil, se achada, longe da aeronave. Risco: o sistema de simulação de projéteis pode não gostar da entidade apagada em voo.
- (b): `MissileMoveComponent.SetVelocity(direção do despistador × |v|)` [doc online]. Risco: a guiagem nativa corrige no quadro seguinte.
- (c): marcar o projétil como "enganado" e, no `HijackDamageHandling`, descartar o dano cujo `damageSource` seja ele. Funciona só com a bandeira do gancho ligada; a explosão visual acontece na aeronave (feio). Último recurso.
- Critério da S22: em 5 de 5 apagamentos, nenhum erro de script e nenhuma explosão na aeronave.

### D12 — Tecla [U]

**Nota técnica:** a ação `ARC_AerFlare` precisa ficar ativa **sem sessão** (assistências de voo desligadas): contexto novo `ARC_AirframeContext`, ativado no bloco antecipado do `DoTick` (G1) em qualquer assento de aeronave registrada. Candidatas na P15: a ação vanilla de contramedida, se existir (`vanilla.py grep "(?i)countermeasure|flare" --glob "*chimeraInputCommon*"`), senão K → B → L. Atenção: K e `,` são substitutas da Fase 3 (`ARC_InfAct`, `ARC_Mark`), mas noutro contexto (a pé), então não conflitam.

### D13, D14 [U]

**Notas técnicas:** cargas num contador do registro, recarga no temporizador de 2 Hz; o rearme enche. Despistador automático: viável tecnicamente (mesmo código, chamado pela janela), sem risco; é gosto.

### D15 — Aeronave de apoio

**Veredito: aprovo o padrão.** O registro aceita a aeronave de apoio para o **dano** (B2), mas o alerta e os despistadores só seguem a aeronave em que o jogador está.

### D16 — Custo

**Veredito: cabe na `D-47` sem exceção.** Por quadro: uma leitura de `GetActionTriggered` e o desenho do HUD. A 5 Hz: ≤ 2 listas de percepção + ≤ 2 posições de projétil. A 2 Hz: barra, faixas, recarga dos despistadores, área de rearme. A varredura de desconhecidos (D7-2) só com a S22 aprovada, a 2 Hz. 10 Hz não é necessário (achado 8).

---

## E. Missões de apoio aéreo (AER-09, Fase 5.1)

Só os itens [J] com peso de engine:

- **E1:** "armada" = a varredura de bocas da AER-10 (A3) ou o `ARC_AerWeapons` da 2.1; "no ar" = `agl > 10` do `ARC_HeliTelemetry`. O `MSN` lê por getter estático `ARC_FlightModule.GetPlayerAircraftState()` (veículo, armada, no ar), sem o `AER` conhecer o `MSN` (E15).
- **E2/E4:** "em combate" e a posição do alvo pelo padrão provado do ART (`GetTargetsList`, `GetTimeSinceSeen`, `GetLastSeenPosition`, `Support/ARC_FireSupportModule.c:1008-1033`), nunca a posição real. O esquadrão-alvo é achado ligando a entidade do `BaseTarget` ao `ARC_Squad` do diretor (mapa entidade → esquadrão, que o diretor já tem ou ganha). Atualização a cada 10 s no tick de 1 s, com rodízio.
- **E5:** a fumaça colorida tem duas provas já marcadas (S11 da Fase 3 e S17b da 4.1). A 5.1 não cria prova nova: usa a que tiver passado; sem nenhuma, só mapa.
- **E6:** desenho no mapa com o `CanvasWidget` do ART (`Support/ARC_FireSupportMap.c`), camada própria abaixo da 9390, com o filtro do minimapa do A3MiniMap (`UI/ARC_EnemyIntel.c:39-66`). Um losango no HUD pela mesma projeção do HUD do voo.
- **E10:** cumprido por consulta a 1 s (`IsDestroyed`/vivos do esquadrão-alvo), sem depender só do `m_OnEntityDestroyed`; contribuição do jogador pelo `m_OnKillCredited` (Fase 3) ou, sem ela, aeronave do jogador no ar a até `mission.contributeRangeM` (800 m) nos últimos 30 s.
- **E13:** a missão nunca cria IA (`D-34`); o diretor não muda.

---

## F. Rearme e reparo (AER-10)

### F1 — Onde [U]

**Nota técnica:** as três fontes são baratas e só consultadas com a aeronave **parada no chão** (`IsStillOnGround`, `Flight/ARC_FlightGuidance.c:634-641`): (a) `HelipadComponent` [doc online] por `QueryEntitiesBySphere(25 m)` a 2 Hz; (b) o ponto de surgimento de aeronaves da `fase-4/E6`, se existir; (c) veículo de serviço aliado a até 25 m (rótulos `TRAIT_REARMING`/`TRAIT_REPAIRING`/`TRAIT_REFUELING`, já lidos em `Content/ARC_ContentRules.c:116-118`; o usuário pode comprar o "Ural munição" na loja, `Legacy/ARC_LegacyCatalog.c:23-24`). Os ícones do mapa vêm de uma lista feita uma vez por escaramuça (consulta grande, fora do tick).

### F2, F3

**Veredito: aprovo** (só na escaramuça). Condição: parada no chão, dentro de uma área, nenhum inimigo conhecido a até `rearm.enemyBlockM` (100 m, pela lista do diretor, sem traçado). Vazia também vale. Decolar interrompe e mantém o feito.

### F4 — O que é restaurado e como (S24)

| Parte | Caminho | Fonte |
|---|---|---|
| Combustível | `GetFuelManager()` → `GetFuelNodesList(nodes)` → `node.SetFuel(node.GetMaxFuel())`, em parcelas a 2 Hz | [doc online, versão a confirmar]; o conserto do `CLD_RIS` (`CLD_RIS.c:1299-1355`) é a referência que compila: o implementador lê primeiro |
| Metralhadoras de porta | `BaseMagazineComponent.SetAmmoCount(GetMaxAmmoCount())` direto (não move de reserva) | `Legacy/ARC_VehicleModule.c:256-298` |
| Foguetes | para cada `RocketEjectorMuzzleComponent`: `while (CanReloadNextBarrel())` cria `GetDefaultMagazineOrProjectileName()` e `ReloadNextBarrel(entidade)` | [doc online, versão a confirmar] |
| Despistadores | contador do registro | mod |
| Vida | barra do mod de 0 a 100% em 20 s; zonas vanilla por `HealHitZones(parcela)` a 2 Hz e `FullHeal()` no fim | [doc online]; o rotor volta por `SCR_RotorHitZone.UpdateRotorState` |
| Motor travado (C8) | `SetEngineStartupChance(valor guardado)` | ver B12 |

Planos B da S24: foguetes sem recarga por script → só metralhadoras (desvio registrado); `HealHitZones` não volta o rotor → `FullHeal` no fim; `SetFuel` ausente → o caminho do `CLD_RIS`. Aeronave inutilizada pode ser consertada por técnica; se deve, é gosto (QT abaixo).

### F5–F7, F9 [U]

**Notas técnicas:** progresso no HUD da aeronave (G1). F7: F9 está reservada (`01` §10) e não precisa ser usada; rearme automático não precisa de tecla. Sem risco nos padrões.

### F8, F10

**Veredito: aprovo** (guarda pelo registro, que só aceita helicóptero; ocupantes não são curados).

---

## G. Interface, teclas, desempenho, configuração e evidência

### G1 — HUD e caminho sem sessão

**Veredito: aprovo (a), molde da `D-77`, com ordem fixa no `DoTick`:**
1. Veículo com `VehicleHelicopterSimulation`; sonda; destruído (`:200-205`); `InScope`.
2. **`m_Airframe.Update(vehicle, player, dt)`** (novo): registro, faixas (2 Hz), falha → pede `AUTOROTATE`, contexto `ARC_AirframeContext`, tecla do despistador, ameaça (5 Hz), rearme (2 Hz), **HUD da aeronave** (`Flight/ARC_AirframeHud.c`, camada 9510, existe com o jogador em qualquer assento de aeronave registrada).
3. (2.1) armas, mira da porta, retícula, busca de alvos.
4. `AnyAssist(assists) || m_Autorot.IsActive()`; `IsSupported`.
5. Em diante, como hoje; o guia recebe o `AUTOROTATE` como especial de topo.
- O HUD do voo (9500) continua só com sessão. Os dois não se sobrepõem: a barra e o alerta ficam no da aeronave.
- Fora de aeronave, o bloco 2 não roda (o `DoTick` sai no passo 1); a varredura de rearme só com a aeronave parada.

### G2 — Teclas

**Veredito: aprovo.** Única nova: `ARC_AerFlare` (P15). Atualizar o mapa da `01` §10 com o contexto `ARC_AirframeContext` ("qualquer assento de aeronave").

### G3 — Sons

**Veredito:** P15 toca a lista candidata (`SOUND_RESPAWN_COUNTDOWN`, `SOUND_RESPAWN_COUNTDOWN_END`, `SOUND_ENGINE_START_FAILED`, `ERROR`, `HINT`, `ACTION_FAILED`) com 2 s de intervalo e registra quais tocaram no piloto; o usuário escolhe pelo ouvido (QT). Plano B: um som em dois ritmos.

### G4 — Desempenho

**Veredito: cabe.** Por quadro: bloco 2 sem consultas ao mundo (uma tecla, desenho). Por evento: gancho de dano (um `map.Find` e somas). `Perf` do `AER` passa a medir também sem sessão quando há aeronave registrada; teto 0,3 ms mantido. `costMs` no `Summary` por minuto (`[ARC][AER] Summary airframes= band= flares= tracked= rearms= costMs=`).

### G5 — Configuração

**Veredito: aprovo o padrão da pauta** (nenhuma chave nova no F11; `modules.msn` e `flight.threat.enabled`). Lista no fim.

### G6–G9

**Veredito: aprovo**, com as linhas de log das seções acima e duas ações de depuração sem tecla nova (pela mesma via das ações da Fase 4): "falha de motor agora" e "tirar 30% da barra". Preset `AER-ameaca` (antiaérea a 800 m do jogador, `lockSec = 0,5`) e `AER-missao30` (5.1).

---

## Etapas propostas

### Fase 5 (ramo `fase-5`)

| Etapa | Conteúdo | Portão | Entrega verificável |
|---|---|---|---|
| **E0** | Sonda `ARC_AirProbe` (`debugging.airProbe`), linha de sonda no `HijackDamageHandling` só com depuração, provas S19–S24, P15, P16 | **Já** (passiva, depuração) | Linhas `[ARC][PRB] S19..S24`, `P15`, `P16`; tabela de decisão preenchida |
| **E1** | Configuração, eventos (A9), `ARC_Airframe` (registro por `EntityID`), `ARC_RotorScale` (atuador de física migrado), bloco antecipado do `DoTick`, `ARC_AirframeHud`, `ARC_AirframeContext`, `HijackDamageHandling` **só registrando** (devolve `false`), alarme lendo `GetHealth01`, guarda do `KeepEngineRunning` | Fase 2 aprovada; E0 com S19 e P15 lidas | Voo igual à Fase 2 (regressão `fase-2/E4` e E5); `Damage ctx` no log; `Perf` ≤ 0,3 ms |
| **E2** | AER-05: barra, faixas, potência, fumaça, destruição por golpe pesado e queda, volta ao vanilla, alerta | E1 | Tabela critério → evidência: faixas, `Restored vanilla`, nenhuma destruição por fuzil |
| **E3** | AER-06: `AUTOROTATE` (método da S20), abertura de sessão, frenagem, inutilizada, desembarque, `RegisterAbandoned` | E2 | `Autorotation end` com ≥ 80% de `OK` em `slope < 10` (ação de depuração) |
| **E4** | AER-10: áreas, rearme em paralelo, progresso, conserto de zonas e motor | E2 (E3 para o conserto da inutilizada) | `Rearm done fuel= ammo= rockets= health=` |
| **E5** | AER-08: vaga antiaérea no `ESC`, registro, travamento simulado, disparo, seta e sons, despistadores e janela | E4 (rearme enche cargas); Q2 lida (S21) | `Missile lock/launch/defeated/hit`; com Q2 = 0, `Warn` e só metralhadoras |
| **E6** | Teste integrado (sessão livre, presets, RNF-05) | E1–E5; merge só com a Fase 2 aprovada | Quadros de todas as etapas |

### Fase 5.1 (ramo `fase-5-1`, criado do `fase-5`)

| Etapa | Conteúdo | Portão |
|---|---|---|
| E0 | Nenhuma prova nova: confere o resultado da S11 (Fase 3) e da S17b (4.1) e registra a fumaça disponível | Já |
| E1 | Módulo `MSN`: pedido, alvo, fumaça, mapa, HUD, cumprimento, pagamento, falhas | Fase 5 E1; `fase-3/E1` |
| E2 | Teste integrado | E1; merge com Fases 2, 3 e 4 aprovadas |

### Provas da E0

| Prova | Pergunta | Como (resumo) | Critério no log | Plano B |
|---|---|---|---|---|
| **S19** dano | O `HijackDamageHandling` do veículo recebe todo dano da aeronave (tiro, explosão, colisão, rotor)? Valores por arma? Ocupantes? | Sonda registra cada contexto da aeronave do jogador: `type`, `value`, classe da `struckHitZone`, `instigator`, `damageSource`; variante `S19b` (só numa aeronave vazia criada pela sonda) devolve `true` e confere `GetHealthScaled()` parado e ocupante (boneco da sonda) sem dano | `S19 ctx type= value= hz= src=` por golpe; `S19b discarded=n healthAfter=1.0` | `OnDamage` + devolver vida (A8 plano B) |
| **S20** sem motor | `RotorSetForceScaleState` tira sustentação no manche e no vanilla? Com o motor desligado e o coletivo embaixo, o rotor mantém rotação? `ForceStopEngine`/`SetEngineStartupChance` travam? | (a) escala 1,0/0,8/0,5/0,35 em pairar → subida máxima e queda; (b) motor desligado a 300 m, manche no coletivo mínimo, `RotorGetRPM(0)` por 20 s; (c) trava e tentativa de partida | `S20a scale= maxClimb= sink=`; `S20b rpm0= rpm20=`; `S20c locked=1 restartBlocked=1` | Método B/C da C3 |
| **S21** Q2 | Há lançador antiaéreo portátil e arma antiaérea montada no conteúdo carregado? Rótulo de função? | D1 | `S21 manpads= mountedAA= hmg= factions=` | Q2 = 0 → `Warn`, só metralhadoras |
| **S22** míssil | A IA usa o lançador contra helicóptero? O disparo entrega o projétil? Que componentes ele tem? Apagar/desviar funciona? A esfera acha projéteis e quanto custa? | D5, D7, D11 | `S22 fired=1 proj=<classe> guidance=1 delete=OK setVel=<desvio m>` `scan found= avgMs=` | D5 B/C; D11 B/C |
| **S23** despistador | Há contramedida nativa (vanilla ou RHS)? Há partícula para o visual? | D10 | `S23 nativeCM=0 particles=<lista>` | Só som e texto |
| **S24** rearme e conserto | `SetFuel`, `SetAmmoCount` nas portas, `ReloadNextBarrel` nos casulos, `HealHitZones` e `FullHeal` voltam rotor e motor? Helipontos perto? | Aeronave com combustível, munição e foguetes gastos e rotor de cauda danificado (dano vanilla) | `S24 fuel=a->b ammo= rockets= rotorState= engineOn= helipads=n` | F4 planos B |
| **P15** teclas e sons | K, B, L livres nos contextos de aeronave? Ação vanilla de contramedida? Quais sons tocam? | `vanilla.py grep` + tocar a lista G3 | `P15 key=K free=1` `sound=<nome> ok=1` | Próxima tecla da lista |
| **P16** custo | Custo do gancho com a bandeira ligada e do bloco antecipado | Contadores no `Perf` | `P16 hijackUs= blockMs=` | — |

---

## Decisões propostas

| Marcador | Decisão |
|---|---|
| D-NOVA-1 | **Fase 5 = AER-05, AER-06, AER-10, AER-08; Fase 5.1 = AER-09** (`fase-5-1`, criado do `fase-5`). Quarta exceção ao portão: E0 já (passiva); E1 só com a Fase 2 aprovada; nenhum portão do `PHYSICS` no método padrão da AER-06 |
| D-NOVA-2 | **A Fase 5 não espera a 2.1.** `AUTOROTATE` entra agora no topo da cadeia do guia e na tabela da `D-76` como especial de prioridade máxima; a recarga percorre todas as bocas da aeronave sem o `ARC_AerWeapons` |
| D-NOVA-3 | **Ponto de entrada da AER-05:** `HijackDamageHandling` acrescentado ao `modded SCR_VehicleDamageManagerComponent` existente (§4.1 item 6), sem lógica, `super` primeiro, bandeira estática `ARC_HeliDamage.s_bActive`. Nenhum outro `modded` na Fase 5 e na 5.1 |
| D-NOVA-4 | **Dano interceptado (B1-b)** com golpe = soma por quadro e instigador; destruição por golpe explosivo acima de `instantKillDamage` (medido na S19, entre o RPG e o míssil) ou queda acima de `crashKillMs`, deixando o contexto passar à zona padrão; rotor batendo conta com fator próprio |
| D-NOVA-5 | **Registro de aeronaves por `EntityID`** (`ARC_Airframe`): aeronave do jogador e, na escaramuça, helicópteros da facção do jogador; aeronave inutilizada sai do registro e volta ao dano vanilla |
| D-NOVA-6 | **`ARC_RotorScale` é o único escritor de `RotorSetForceScaleState`**; fontes `PHYSICS`, `DAMAGE`, `AUTOROT` multiplicadas; o atuador de física migra para ele |
| D-NOVA-7 | **O alarme da AER-03 lê `ARC_Airframe.GetHealth01`** (barra com AER-05, vanilla sem ela); `KeepEngineRunning` não religa motor travado |
| D-NOVA-8 | **AER-06 por potência fingida (`FAKE_POWER`) como padrão**; `ENGINE_OFF_STICK` e `ENGINE_OFF_PHYSICS` por `flight.autorot.method`, escolhidos pela S20. A descida abre sessão mesmo sem assistência de voo (`AnyAssist || autorotação ativa`) |
| D-NOVA-9 | **Disparo da AER-06:** barra a 0, ou motor desligado no ar acima de `minAglM` por 0,5 s com o rotor principal inteiro (falha vanilla, combustível ou o jogador). Rotor principal destruído: sem descida |
| D-NOVA-10 | **Bloco antecipado no `DoTick`** (molde `D-77`): registro, faixas, contexto `ARC_AirframeContext`, despistador, ameaça, rearme e HUD da aeronave (camada 9510) antes do `AnyAssist`, em qualquer assento |
| D-NOVA-11 | **AER-08: travamento simulado** pela arma empunhada e pela percepção do antiaéreo registrado (5 Hz); disparo pelo `GetOnWeaponFired`; varredura de desconhecidos só com a S22 aprovada |
| D-NOVA-12 | **Despistador do mod**, decidido no quadro da tecla pelo tempo até o impacto lido na hora; enganar = apagar o projétil (S22), planos `SetVelocity` e descarte do dano no gancho; nenhum tick acima de 5 Hz |
| D-NOVA-13 | **Antiaéreo pelo `ESC` sem IA nova**: vaga de fuzileiro vira `ANTIAIR` até `threat.maxPerFaction` vivos; sem prefab de função, lançador no inventário; registro `ARC_AirThreatRegistry` no runtime |
| D-NOVA-14 | **AER-10 por API de zona e de combustível**: `SetFuel` por nó, `SetAmmoCount`, `ReloadNextBarrel`, `HealHitZones`/`FullHeal`, `SetEngineStartupChance`; só na escaramuça, áreas por heliponto, surgimento e veículo de serviço |
| D-NOVA-15 | **Alcance:** dano, descida e despistadores seguem `flight.scope`; alerta, rearme, antiaérea e missões só na escaramuça |
| D-NOVA-16 | **Sonda própria `ARC_AirProbe`** (S19–S24, P15, P16), separada da `ARC_FlightProbe` |
| D-NOVA-17 | **Módulo `MSN` (5.1)** no `ARC_Core`, tick 1 s, depende do `ESC`, depois do `SEQ`; lê o `AER` por getter estático |

## Riscos propostos

| Marcador | Risco | Prob. / impacto | Mitigação |
|---|---|---|---|
| R-NOVO-1 | `HijackDamageHandling` não recebe a colisão, o dano de rotor ou o fogo (caminhos que chamam a zona direto) | Média / alto | S19 por tipo; partes que escapam: fator na barra lido do `OnDamage` (A8 plano B só para elas) |
| R-NOVO-2 | Descartar o contexto deixa os ocupantes imunes ao estilhaço | Média / médio | S19b; repassar `HandlePassengerDamage` com dano convertido |
| R-NOVO-3 | `RotorSetForceScaleState` não tira sustentação no manche (ou o PID oscila na saturação) | Média / alto | S20a; limite no guia; método C da AER-06 |
| R-NOVO-4 | Apagar um projétil em voo dá erro na simulação de projéteis, e a guiagem anula o `SetVelocity` | Média / médio | S22; plano (c) |
| R-NOVO-5 | Q2 = 0 nas facções vanilla: alerta de míssil sem atirador | Alta / médio | QT D3; só metralhadoras com `Warn` |
| R-NOVO-6 | A IA vanilla não usa lançador contra aeronave | Média / alto | S22; forçar alvo; só metralhadoras |
| R-NOVO-7 | `SetEngineStartupChance`, `SetFuel`, `ReloadNextBarrel` com outro nome ou ausentes na 1.9 (doc online sem versão, `R-47`) | Média / médio | `vanilla.py` antes; planos da F4 e da B12 |
| R-NOVO-8 | Potência fingida soa estranha (motor normal com "falha de motor") | Alta / baixo | Gosto (QT); método B se a S20b aprovar |
| R-NOVO-9 | O espelho da faixa na zona do motor (fumaça plano B) mexe na potência vanilla | Média / baixo | Medir na E2; o `ARC_RotorScale` compensa |
| R-NOVO-10 | Golpe somado por quadro conta duas explosões simultâneas como uma | Baixa / baixo | Somar por quadro **e** `damageSource` |

## Questões propostas (gosto com risco técnico, com padrão)

| Marcador | Questão | Padrão |
|---|---|---|
| QT-NOVA-1 | Um RPG acertando em cheio destrói a aeronave ou só tira barra? | Só tira barra; míssil antiaéreo destrói |
| QT-NOVA-2 | Na descida controlada, aceita ouvir o motor como se estivesse ligado (potência fingida) ou prefere o motor parado, se a prova permitir? | Potência fingida |
| QT-NOVA-3 | Com as facções da escaramuça sem lançador antiaéreo, dar ao inimigo o de outra facção carregada (por exemplo da RHS)? (é a D3) | Não (`flight.threat.crossFactionWeapons = false`) |
| QT-NOVA-4 | Uma aeronave inutilizada pela descida controlada pode ser consertada numa área de rearme? | Não |
| QT-NOVA-5 | Quais dois sons, da lista que a P15 tocar, para travamento e disparo? | `SOUND_RESPAWN_COUNTDOWN` lento e `SOUND_RESPAWN_COUNTDOWN_END` rápido |

## Chaves de configuração

```jsonc
"flight": {
  "damage": {
    "scaleKinetic": 1.0,            // calibrar na S19: ~150 tiros de fuzil -> 25%
    "scaleExplosive": 1.0,
    "scaleCollision": 1.0,
    "rotorStrikeScale": 3.0,
    "instantKillDamage": 0,         // 0 = valor medido na S19 (entre RPG e missil)
    "instantKillDamageAtZero": 0,   // 0 = metade do anterior
    "crashKillMs": 15,
    "bandYellow": 0.5, "bandRed": 0.25,
    "powerYellow": 0.8, "powerRed": 0.5,
    "smokePrefab": "",              // achado na E0; vazio = plano B (zona do motor)
    "alarmRepeatSec": 10
  },
  "autorot": {
    "method": "FAKE_POWER",         // FAKE_POWER | ENGINE_OFF_STICK | ENGINE_OFF_PHYSICS
    "minAglM": 8,
    "descentMs": 9,
    "forwardKmh": 70,
    "descentScale": 0.35,
    "flareAglM": 15, "flareScale": 1.0, "flareSec": 3,
    "glideRatio": 3,
    "touchToleranceMs": 8,
    "successMaxVs": 3,
    "crewExitDelaySec": 1
  },
  "flares": {
    "charges": 3, "rechargeSec": 20,
    "windowSec": 2, "activeSec": 1, "successChance": 0.85,
    "particlePrefab": ""
  },
  "threat": {
    "enabled": true,
    "maxPerFaction": 2,
    "crossFactionWeapons": false,
    "lockRangeM": 3500, "lockSec": 1.5,
    "maxTracked": 2,
    "scanUnknown": false, "scanRadiusM": 1500,
    "soundLock": "SOUND_RESPAWN_COUNTDOWN", "soundLaunch": "SOUND_RESPAWN_COUNTDOWN_END"
  },
  "rearm": {
    "radiusM": 25, "fastSec": 10, "healthSec": 20,
    "enemyBlockM": 100, "cost": 0,
    "useHelipads": true, "useSpawnPoint": true, "useServiceVehicles": true,
    "repairDisabled": false
  }
},
"mission": {                        // Fase 5.1
  "intervalSec": 90, "firstDelaySec": 60, "expireSec": 120,
  "maxRangeM": 2000, "contributeRangeM": 800, "calmSec": 30, "reward": 750
},
"modules": { "msn": true },
"logging": { "msn": "INFO" },
"debugging": { "airProbe": "" }   // "S19,S20,..." ou "all"
```

Faixas no `Validate()`: escalas 0–10, chances 0–1, tempos > 0, `descentScale < flareScale ≤ 1`, `bandRed < bandYellow`, `maxPerFaction` 0–4.
