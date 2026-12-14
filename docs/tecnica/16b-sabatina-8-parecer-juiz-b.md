> **Anexo da sabatina 8** ([`16-sabatina-8-2026-12-14.md`](16-sabatina-8-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

> **Parecer para a sabatina 8** (pauta [`15-pauta-sabatina-8-fase-5.md`](15-pauta-sabatina-8-fase-5.md)). Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` são provisórios: o relatório renumera a partir de `D-121`, `R-85` e `QT-53`. **Onde este parecer e o relatório divergirem, vale o relatório.**

# Sabatina 8 — Parecer do Juiz B (arquitetura, regras e escopo)

> Pauta: `docs/tecnica/15-pauta-sabatina-8-fase-5.md`, todos os itens. Ângulo deste juiz: coerência com a arquitetura (duas camadas, `AER` global × módulos da escaramuça, lista fechada de pontos de entrada, módulos desligáveis, teto de IA sem exceção, regra do piloto de IA, `ARC_Notify`/`ARC_Loc`/`ARC_Log`, teclas reservadas, nada de fase futura, §1.4), com as decisões e com a especificação; controle de escopo; aceite pelo log (`D-87`).
> Base lida: ramo `fase-5` (código igual ao `fase-4-1`), `CLAUDE.md`, `00`–`03`, `GUIA-IMPLEMENTADOR.md`, especificação (§1.4, §4.7 AER-01..AER-17, PRG-01, PRG-04, §5, §6, §7), `fase-2/00`, `fase-2-1/00` e `fase-2-1/E1` (árbitro e ordem do `DoTick`), `14-sabatina-7`, `14b` (formato), `fase-4/E1`, `E5`, `E6`, `fase-4/E0` (S14e), `fase-4-1/00` e `E0` (S17b), apêndice A, e o código citado (caminhos relativos a `ArcadeSkirmish/scripts/Game/ARC/`).
> Legenda: ✅ como proposto; 🔧 com ajuste; ❓ depende de prova; ❌ contra.

---

## 0. Fatos novos que mudam a pauta (com arquivo e linha)

| # | Fato | Onde | Consequência |
|---|---|---|---|
| F1 | **A `ARC_FlightProbe` da Fase 2 não é passiva:** com ela ativa, o `DoTick` solta a sessão (`Release("probe")`) | `Flight/ARC_FlightModule.c:195-199` | A sonda da Fase 5 não pode ser ela: precisa de uma sonda nova, passiva (`ARC_AirProbe`), que convive com a sessão (A10) |
| F2 | **O atuador de física já escreve a escala de força do rotor e a devolve a 1 ao soltar** | `Flight/ARC_HeliActuator.c:315-318`, `:368-369` | Se a AER-05 usar a mesma escala para a perda de potência, há **dois escritores** do mesmo estado do motor: o `End()` do atuador apagaria a perda de 20%/50%. Precisa de um escritor só (B4) |
| F3 | **O atuador de física move a aeronave por `SetVelocity`**, não pela sustentação | `Flight/ARC_HeliActuator.c:331-335` | A escala do rotor **não limita** a aeronave no piloto automático. A perda de potência tem de existir também como teto no guia (subida e velocidade), senão some no piloto automático (B4) |
| F4 | **Os dois atuadores não fazem nada sem motor** | `Flight/ARC_HeliActuator.c:154-155` (manche), `:325` (física) | A AER-06 precisa de um caminho "sem motor" explícito, decidido por prova (C3) |
| F5 | **Ordem atual de soltura no `DoTick`:** fora de helicóptero → sonda → destruído → escopo → `AnyAssist` → suportado | `Flight/ARC_FlightModule.c:186-230`; ordem futura em `fase-2-1/E1` §3 (armas da 2.1 entre `InScope` e `AnyAssist`, `D-77`) | O "caminho da aeronave" da Fase 5 entra **depois das armas da 2.1 e antes do `AnyAssist`**, e o `AnyAssist` passa a valer também com a descida controlada ativa (G1, C2) |
| F6 | **O piloto automático religa o motor sempre que ele está desligado e o rotor inteiro** | `Flight/ARC_FlightModule.c:329`, `:400-410` | Conflito direto com a falha de motor da AER-05/06 (B12) |
| F7 | **O alarme da AER-03 lê a vida vanilla** (`GetHealthScaled() < 0,5`) | `Flight/ARC_FlightModule.c:710-735`; `Config/ARC_CfgFlight.c:131` | Com a AER-05 ligada, a vida vanilla quase não cai (o dano é interceptado): o alarme ficaria mudo. Uma fonte única de "vida da aeronave" (B11) |
| F8 | **O mod tem um som só, com intervalo de 2 s compartilhado** | `Flight/ARC_FlightHud.c:266-274` | Um aviso de faixa de dano pode calar o aviso de disparo de míssil por até 2 s. Precisa de canal de som com prioridade (G3) |
| F9 | **As linhas 7 e 8 do F11 aparecem como "chega na Fase 5"** porque `ItemPhase = 5 > CURRENT_PHASE = 2`; o aviso "só na escaramuça" cobre só os itens 3–6 | `UI/ARC_AssistsPage.c:34-35`, `:92-94`; `Core/ARC_Version.c:8` | Cada etapa que liga uma assistência baixa o `ItemPhase` dela para o valor vigente de `CURRENT_PHASE`, como a `D-83` fez com a AER-07; e o aviso de escopo passa a cobrir 7 e 8 (B8, C11) |
| F10 | **`HijackDamageHandling` é da classe-base `DamageManagerComponent`** (o personagem o sobrescreve; `D-90`) | `12a-sabatina-6-parecer-juiz-a.md:36`; `01` §4.1 item 7 | A AER-05 pode usar o mesmo gancho na classe de veículo que já é `modded`, sem classe nova. [API] se o helicóptero tem subclasse própria que o sobrescreve sem `super` (A8) |
| F11 | **`Earn` do `REQ` é `protected`** e o `m_OnPointsChanged` tem um escritor só (`ARC_Wallet`, `D-108`) | `fase-4/E5-pontos.md:63`; `01` §7 | O módulo de missões **não pode** pagar chamando o `REQ`. Ele dispara um evento e o `REQ` paga, como já faz com o `m_OnKillCredited` (E11) |
| F12 | **A composição do esquadrão escolhe uma função por vaga e não conhece função antiaérea** | `Content/ARC_ContentRules.c:62-86`; `Content/ARC_ContentCatalog.c:83-98` | O antiaéreo cabe como **função nova numa vaga existente**, por cota pedida ao diretor; nenhuma IA nova (D4) |
| F13 | **No código, a reserva externa do diretor ainda tem um dono só** (`SetExternalReserve(int)`); a reserva por dono (`D-112`) só existe no papel | `Director/ARC_DirectorModule.c:153-157` | A Fase 5 não pede reserva: o antiaéreo ocupa vaga de esquadrão normal. Nada de dono novo de reserva |
| F14 | **`RegisterAbandoned` já existe**, mas é do `Cleanup` do diretor (core) | `Director/ARC_Cleanup.c:33` | A aeronave inutilizada pode entrar na limpeza pelo getter do core, com teste de `null` (C8) |
| F15 | **A K é substituta das teclas da Fase 3** (`ARC_InfAct` H → J → K; `ARC_Mark` meio → K), e o `ARC_InfContext` fica ativo fora da sessão de piloto, inclusive num assento de passageiro do helicóptero | `01` §10 (`D-93`) | A K só serve ao despistador se a P7 da `fase-3/E0` não a tiver tomado. A P15 tem de ler o resultado da P7 e da P13 (D12) |
| F16 | **O `Perf` do `AER` só conta quadros com sessão** | `Flight/ARC_FlightModule.c:158` | O caminho da aeronave roda sem sessão (assistências desligadas): o custo dele precisa entrar na medida (G4) |
| F17 | **O cabeçalho do `ARC_Hooks.c` ainda diz que a EM acrescenta `SCR_DamageManagerComponent` e `SCR_ChatPanelManager`** | `Core/ARC_Hooks.c:5` | Comentário errado desde a `D-44`. A E1 da Fase 5, que mexe nesse arquivo, corrige o comentário |
| F18 | **A tabela de cancelamento do árbitro da 2.1 não tem linha para um modo que o jogador não pode cancelar** | `fase-2-1/E1-arbitro-e-base.md:47-68` | A descida controlada precisa de uma linha reservada no topo do árbitro, escrita já na `fase-2-1/E1` (A3, C2) |

---

## 1. Itens

### A. Escopo, processo e estrutura

#### A1 — Uma fase ou duas — 🔧 (b): **Fase 5** (AER-05, AER-06, AER-10, AER-08) e **Fase 5.1** (AER-09)

**Veredito.** A AER-09 é a única que depende de quatro fases que não têm código (2.1, 3, 4 e a fumaça da 4.1) e de um evento de pagamento que só o `REQ` escuta. As outras quatro dependem do voo e da Q2. Misturar as duas deixaria a fase toda refém da Fase 4. A divisão em três (c) não ajuda: o despistador depende do gancho de dano da AER-05 (plano B da D11) e do rearme (recarga das cargas), e a ameaça é testada junto com o alerta.

**Proposta (`D-NOVA-1`, escopo):**
- **Fase 5 — Aeronave:** AER-05, AER-06, AER-10 e AER-08 (lado inimigo e lado da aeronave). Resultado jogável: a aeronave aguenta e mostra a barra, perde potência, desce sem motor, rearma pousada e se defende de míssil.
- **Fase 5.1 — Missões de apoio aéreo:** AER-09.
- Uma sabatina (esta), duas pastas (`fase-5/`, `fase-5-1/`), dois ramos (`fase-5`, já criado do `fase-4-1`; `fase-5-1`, criado do `fase-5`). Todas as provas na E0 da Fase 5 (uma passada só de sonda, como a 4 e a 4.1).

#### A2 — Quarta exceção ao portão — 🔧 molde da `D-74` (não da `D-86`): E0 já; **E1 em diante só com a `fase-2-1/E1` no código**

**Veredito.** A `D-86` (Fase 3) liberou E1–E6 antes da Fase 2 aprovada porque a Fase 3 não toca no voo. A Fase 5 vive dentro do `ARC_FlightModule` (`DoTick`, `KeepEngineRunning`, alarme, HUD, atuadores) e do gancho de colisão que a `fase-2/E4` ainda está testando (B3). O molde certo é o da **`D-74`** (Fase 2.1): o que só observa pode rodar já; o que muda o voo espera o voo aprovado. Escrever código de dano e de descida sobre um laço de voo ainda em ajuste com o usuário mistura as medidas e garante conflito de merge no arquivo mais mexido do ramo `fase-2-e0`.

**Proposta (`D-NOVA-1`, portões):**
1. Fases 5 e 5.1 detalhadas agora, a pedido do usuário (13 e 14/12/2026): **quarta exceção** ao portão do `03`.
2. **E0 da Fase 5 já** (sonda passiva `ARC_AirProbe`, só com `debugging.airProbe`; nada muda para o jogador). Pode rodar no ramo `fase-5` a qualquer momento (fila, item novo ao lado do item 4 do guia).
3. **Portão de início da Fase 5 (E1 em diante): `fase-2-1/E1` no código e compilando** (árbitro da `D-76` e `ARC_AerWeapons`). Isso já implica a Fase 2 aprovada (`D-74`).
4. **Portão da descida controlada (`fase-5/E3`):** resultado da S20 registrado (A10, C3). Sem modo aprovado, a E3 fica registrada como bloqueada e a falha de motor cai no comportamento da C11.
5. **Portão de início da Fase 5.1:** `fase-5/E1` e `fase-3/E1` no código (crédito, `m_OnEntityDestroyed`, `IsActive`).
6. **Teste integrado da Fase 5** só com as Fases 2.1 e 3 aprovadas (a ameaça vive nos esquadrões que o `BHV` mexe; a descida usa o árbitro); **da 5.1** só com as Fases 5 e 4 aprovadas. **Merge no `master`** segue a cadeia de ramos: a Fase 5 só depois da 4.1.
7. Cada módulo novo desligável (`modules.aaa`, `modules.msn`) e as partes do `AER` desligáveis por chave (G5), para o implementador desligar o que atrapalhar outro teste.
8. Atualizar o `GUIA-IMPLEMENTADOR.md` (§2 ramos, §4 fila item 13).

#### A3 — Dependência do código da Fase 2.1 — 🔧 (a) portão duro, **com a linha `AUTOROTATE` reservada já** no árbitro; ❌ (b)

**Veredito.** A (b) ("entra na cadeia de `if` e o árbitro adota depois") é exatamente o retrabalho que a `D-76` quis evitar e cria um segundo lugar de prioridade. A (c) deixaria a AER-10 recarregar armas por um caminho próprio, duplicando o leitor de armas que a `D-61` manda ter "num lugar só". Com o portão (a), a ordem natural da fila já coloca a `fase-2-1/E1` antes: o custo é zero.

**Proposta (`D-NOVA-2`):**
- **Alterar agora a `fase-2-1/E1` (documento):** a tabela de prioridade ganha a linha 0 `AUTOROTATE` (especial, "descida controlada ativa", Fase 5, sem efeito até lá) e a tabela de cancelamento ganha a linha "`AUTOROTATE`: não cancela com nenhum comando; termina no toque ou com a aeronave destruída". Assim a 2.1 nasce sabendo do modo e a Fase 5 só preenche.
- AER-09 ("aeronave armada") e a parte de munição da AER-10 usam o `ARC_AerWeapons` (um lugar só). A 2.1 ganha **um método estático de leitura** `HasMountedWeapons(IEntity vehicle)` na própria classe, escrito na `fase-5/E1` (não é funcionalidade nova da 2.1: é consulta sobre o que ela já enumera).

#### A4 — Dependência das Fases 3, 4 e 4.1 — ✅ molde da `D-103`: portão duro + moles por etapa

| Peça | Quem usa | Tipo | Sem ela (fase não feita ou módulo desligado) |
|---|---|---|---|
| `fase-2-1/E1` (árbitro, `ARC_AerWeapons`) | toda a Fase 5 e 5.1 | **duro** | — |
| `fase-3/E1` (`m_OnKillCredited`, `m_OnEntityDestroyed`, `ARC_Util.IsActive`) | Fase 5.1 | **duro** | — |
| `ARC_Util.IsActive` | `AAA` (contar antiaéreos ativos) | mole | `IsAlive` (antiaéreo caído conta como ativo; log DEBUG uma vez) |
| `MRK.Mark(..., SUPPORT)` (`fase-3/E3`) | `MSN` (losango no HUD) | mole | só o mapa; log `[ARC][MSN] Hud marker off: MRK absent` uma vez |
| Fumaça do `BHV` (`fase-3/E6`) | `MSN` | mole | plano B: granada colorida criada pelo script (S17b da 4.1); sem S17b aprovada, sem fumaça, log `Smoke off` |
| `FRT` (`fase-4/E3`) | áreas de rearme | mole | dono do setor pela grade estática da `D-05` (que já existe) |
| `REQ` (`fase-4/E5`) | `MSN` (pagar), rearme (custo) | mole | missão sem pagamento (`[ARC][MSN] Pay off: REQ absent`); rearme grátis |
| Ponto de surgimento de aeronave do `REQ` e helipontos (S14e, `fase-4/E6`) | áreas de rearme | mole | helipontos achados pela própria S24 da Fase 5 e o ponto de surgimento aliado do `TRC` |
| Sessão destacada (`fase-4/E2b`, `D-114`) | descida controlada sem o jogador a bordo | mole | sem sessão destacada, nada a fazer |

#### A5 — Ordem das etapas — 🔧 a da pauta, com a AER-08 partida em dois

E0 provas → E1 base → E2 dano simplificado (AER-05) → E3 descida controlada (AER-06) → E4 rearme e reparo (AER-10) → **E5 ameaça antiaérea** (lado inimigo, módulo `AAA`) → **E6 alerta e despistadores** (lado da aeronave) → E7 teste integrado. Fase 5.1: E1 pedidos e marcação → E2 fumaça, cumprimento e recompensa → E3 teste integrado.

Motivo da partição: a E5 produz o evento (`m_OnMissileWarning`) e é verificável sozinha pelo log (`Lock`, `Launch`); a E6 consome. Uma falha de API na detecção (S22) não bloqueia o despistador nem o rearme. A E4 continua antes, porque o rearme repõe um contador que já existe desde a E1 (estado da aeronave).

#### A6 — Onde ficam as funcionalidades — 🔧 aeronave no `AER` (classes sem tick); ameaça e missões em **dois** módulos do core

**Veredito.** Um segundo módulo global (pauta, alternativa) só se justificaria com outro tick por quadro, que a Fase 5 não pede. A ameaça (que soldado é antiaéreo, quem trava, qual projétil seguir) é lado do diretor; as missões são lado dos esquadrões aliados. Ritmos, dependências e chaves de desligar diferentes: dois módulos (precedente `D-88`).

**Proposta (`D-NOVA-3`):**

| Peça | Classe | Pasta | Ritmo | Camada |
|---|---|---|---|---|
| Estado por aeronave (barra, faixa, motor em falha, inutilizada, cargas, rearme) | `ARC_AircraftState` + registro `map<IEntity, ref ARC_AircraftState>` dentro do `AER` | `Flight/` | — | runtime (`AER`) |
| Dano simplificado (AER-05) | `ARC_AircraftDamage` (estático de repasse + faixas) | `Flight/` | por evento (gancho) e 2 Hz (efeitos) | `AER` |
| Potência (escritor único) | `ARC_HeliPower` | `Flight/` | 2 Hz e na troca de faixa | `AER` |
| Descida controlada (AER-06) | `ARC_Autorotation` | `Flight/` | por quadro só a malha (como o guia); 5 Hz a busca do ponto | `AER` |
| Despistadores (AER-08, aeronave) | `ARC_Countermeasures` | `Flight/` | tecla por quadro; recarga a 2 Hz | `AER` |
| Rearme (AER-10) | `ARC_RearmService` | `Flight/` | 2 Hz | `AER` (age só com o core em `RUNNING`) |
| HUD da aeronave | `ARC_AircraftHud` | `UI/` | por quadro, só desenho | 9500 |
| Mapa aéreo (áreas de rearme; missão na 5.1) | `ARC_AirMap` | `UI/` | por quadro só com o mapa em tela cheia aberto | **9410** (acima do ART 9400, abaixo dos "V" 9490) |
| Som com prioridade | `ARC_AlertSound` (substitui o `PlayAlert` do `ARC_FlightHud`) | `UI/` | — | — |
| Ameaça antiaérea (AER-08, inimigo) | `ARC_AirThreatModule`, id **`AAA`** (+ `ARC_MissileTracker`) | `Air/` | 0,2 s, saída cedo sem jogador no ar e sem míssil seguido | core, **depende de `ESC`** |
| Missões (AER-09, 5.1) | `ARC_AirMissionModule`, id **`MSN`** | `Air/` | 1,0 s | core, **depende de `ESC`** |
| Sonda da E0 | `ARC_AirProbe` | `Flight/` | 2 Hz | só `debugging.airProbe` |

- Registro no core: `ESC, TRC, INF, PRG, ART, WND, AMO, MRK, BHV, FRT, REQ, SEQ, AAA, MSN` (a `ATM` da Fase 6 depois). Getters `GetAirThreat()`, `GetAirMission()`.
- **Direção das consultas** (`01` §5.3, §5.4): o core consulta o global (`ARC_Runtime.FindGlobal("AER")`, getters estáticos de leitura do `ARC_FlightModule`); o `AER` consulta o core só por `ARC_Core.Get()` com teste de `null` (diretor, grade, limpeza). O `AER` **nunca** conhece `AAA` nem `MSN`: fala com eles por eventos do barramento do runtime (A9).

#### A7 — Alcance — 🔧 AER-05 e AER-06 seguem o `flight.scope`; AER-08, AER-09 e AER-10 só na escaramuça

- AER-05 e AER-06 são "do voo", como as funcionalidades da 2.1 (`D-63`), e `ANYWHERE` é a exceção explícita do usuário (`D-48`, `QT-04`). Valem para a aeronave que o jogador embarcou (B2), sem noção de facção fora da escaramuça.
- AER-08 só na escaramuça, inteira (inclusive o despistador): sem diretor não há antiaéreo conhecido nem míssil seguido, e um despistador que nunca engana é tela sem função (mesmo motivo da `D-80`).
- AER-09 e AER-10 só na escaramuça (precisam de esquadrões, setores aliados e áreas; F2 confirmado). Fora dela o jogador já tem a loja herdada de graça.
- `GUIA` §8 e `00` §10 ("não aplicar regras fora da escaramuça"): acrescentar "e, com `ANYWHERE`, o dano simplificado e a descida controlada (`D-NOVA-4`)".

#### A8 — Pontos de entrada — 🔧 um método a mais **no item 6 existente**; plano B pré-autorizado; nenhum outro `modded`

**Veredito.** Acrescentar um método à classe já `modded` **é** mudar a lista fechada (o item 6 descreve métodos, não só classes); por isso precisa de decisão aqui, não do implementador. Molde da `D-90`, sem lógica no `modded`.

**Proposta (`D-NOVA-5`):** `01` §4.1, item 6 passa a ter:

```c
modded class SCR_VehicleDamageManagerComponent
{
	// Fase 2 (D-49): existente
	override void ProcessCollision(notnull SCR_CollisionDamageContainer collision) { ... }   // tolerancia primeiro, depois super

	// Fase 5 (D-NOVA-5): repasse puro, sem logica
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (super.HijackDamageHandling(damageContext))
			return true;                                        // o vanilla ja redirecionou ou descartou
		if (!ARC_AircraftDamage.s_bActive)                      // AER ligado, no escopo, simplifiedHeliDamage, >= 1 aeronave registrada
			return false;
		return ARC_AircraftDamage.StaticHijack(this, damageContext);   // so para aeronave registrada; senao false
	}
}
```

- Custo fora da Fase 5 e para todo veículo terrestre: um teste de `bool`. **Guarda da §1.4** dentro do `StaticHijack`: só entidade com `VehicleHelicopterSimulation` e registrada (B2); veículo terrestre nunca entra.
- **Plano B pré-autorizado (S19):** se a S19 mostrar que o dano do UH-1H ou do Mi-8 passa por uma subclasse que sobrescreve o método sem chamar `super` (por exemplo `SCR_HelicopterDamageManagerComponent` [API]), o mesmo repasse vai **nessa subclasse**, e só nela; o item 6 já fica escrito com as duas formas. Qualquer outro método (por exemplo `OnDamage`, `OnDamageStateChanged`) não é permitido: a etapa para e volta ao refinamento.
- Na E0, o método existe **só registrando** (com `debugging.airProbe`), como a `D-49` fez com os ganchos da Fase 2.
- **AER-08, AER-09 e AER-10 não acrescentam `modded`** (disparo pelo `GetOnWeaponFired` provado no ART; percepção pelo padrão do `ARC_EnemyIntel`; rearme por componentes). Registrar "nenhum outro".

#### A9 — Eventos e ganchos — 🔧 cinco eventos, um escritor cada

```c
// Fase 5 (D-NOVA-13). Barramento do runtime (ARC_Events). Disparados depois de o estado estar consistente.
void ARC_AirBandFn(IEntity vehicle, int band);                                   // band: ARC_EAirBand
void ARC_AutorotEndFn(IEntity vehicle, bool success, int crewAlive, int crewTotal);
void ARC_MissileFn(IEntity vehicle, int stage, vector sourcePos);                // stage: ARC_EMissileStage
void ARC_FlareFn(IEntity vehicle, int chargesLeft);
// Fase 5.1
void ARC_AirMissionFn(int missionId, int state, int targetType, vector pos);     // state: ARC_EAirMissionState

enum ARC_EAirBand { NORMAL, DAMAGED, CRITICAL, FAILED }
enum ARC_EMissileStage { LOCK, LOCK_LOST, LAUNCH, DEFEATED, HIT, LOST }
enum ARC_EAirMissionState { REQUESTED, ENGAGED, DONE, FAILED, EXPIRED, REFUSED }
enum ARC_EAirTargetType { INFANTRY, VEHICLE, ANTIAIR }
```

| Evento | Escritor único | Quem assina agora | Gancho para |
|---|---|---|---|
| `m_OnAircraftBandChanged` | `AER` (`ARC_AircraftDamage`) | ninguém (o HUD lê o estado direto) | ATM-02 ("estamos perdendo potência") |
| `m_OnAutorotationEnded` | `AER` (`ARC_Autorotation`) | ninguém | PRG-01 (medalha "descida com toda a tripulação viva") |
| `m_OnMissileWarning` | `AAA` | `AER` (HUD, som) | ATM-02 ("míssil!") |
| `m_OnFlareFired` | `AER` (`ARC_Countermeasures`) | `AAA` (decide o engano) | — |
| `m_OnAirMissionChanged` (5.1) | `MSN` | `REQ` (paga em `DONE`), `MSN` (avisos) | PRG-01 ("10 missões"; estatística "missões"), ATM-02 (pedido no rádio) |

A estatística "tempo de voo" da PRG-01 não ganha evento: o `AER` expõe `GetFlightSeconds()` de leitura (gancho sem funcionalidade).

#### A10 — Provas da E0 — 🔧 sonda nova `ARC_AirProbe`; S19–S24, P15

| Prova | Pergunta | Critério lido do log | Plano B |
|---|---|---|---|
| **S19** dano | O `HijackDamageHandling` do `modded` recebe o dano do UH-1H e do Mi-8? Qual classe de dano, tipo e valor por golpe (fuzil, metralhadora, foguete, explosão, colisão)? | `[ARC][PRB] S19 class=<cls> hijackHit=<n> types=<KINETIC:n,EXPLOSIVE:n,COLLISION:n> maxExpl=<v>` com `hijackHit > 0` | subclasse (A8); sem nenhuma → AER-05 cai no modelo (a) "ler a vida vanilla" (B1), registrado como desvio |
| **S20** sem motor | (i) `RotorSetForceScaleState(0, 0,3)` com o **manche** reduz a sustentação? (ii) com motor desligado e o **atuador de física**, a velocidade pedida é seguida e o rotor desacelera em quanto tempo? (iii) `EngineStop()` + religar pelo jogador: o motor fica desligado se o mod desligar a 2 Hz? | `S20 stickScale=0.3 vsFullColl=<m/s>`; `S20 physicsNoEngine vsErr=<m/s> rpmHalfSec=<s>`; `S20 engineLock held=<b>` | define o `flight.autorot.mode` (C3) e o `flight.damage.powerMode` (B4) |
| **S21** Q2 | Lançadores portáteis e funções antiaéreas por facção carregada (rótulos, nomes, inventário do prefab); armas montadas | `S21 faction=<f> manpads=<n> roleAA=<n> mountedAA=<n>` por facção; `S21 rdb manpadsPrefabs=<n>` | critério da Q2 (D2) |
| **S22** míssil | A IA vanilla usa o lançador contra um helicóptero vazio a 500 m (preset automático)? O `GetOnWeaponFired` entrega o projétil? Dá para ler posição e velocidade e apagar o projétil em voo? | `S22 aiFired=<b> projectile=<prefab> speed=<m/s> deletable=<b>` | D5 (planos B/C), D11 (plano B) |
| **S23** efeitos | Despistador nativo (componente ou ação) em alguma aeronave carregada; prefab de sinalizador/partícula; fumaça de motor; fumaça colorida por facção (reusa a S17b se já rodou); lista de `SCR_SoundEvent` usáveis | `S23 nativeCM=<b> flarePrefab=<p> engineSmoke=<p> coloredSmoke=<p> sounds=<lista>` | sem prefab: efeito omitido com log; som: mesmo som em ritmos diferentes (G3) |
| **S24** serviço | Componente de combustível e como encher; recarga de casulos de foguete; conserto de zonas e de rotor (referência: `CLD_RIS.c:1299-1355`, o único conserto que compila); `HelipadComponent` (reusa a S14e se já rodou) | `S24 fuel=<b> rockets=<b> repairZones=<b> repairRotor=<b> helipads=<n>` | item que falhar sai do rearme com log (F4) |
| **P15** teclas | A ação vanilla de despistador existe e em que contexto? K, B, Z livres no assento do piloto e nos outros assentos do helicóptero, **e não tomadas pela P7 da Fase 3 nem pela P13 da Fase 4**? (L excluída por padrão: provável luz de veículo [API]) | `P15 vanillaCM=<action|none> K=<free> B=<free> Z=<free> chosen=<k>` | a primeira livre (D12) |

- Por que sonda nova: a `ARC_FlightProbe` solta a sessão (F1) e é da decisão da Fase 2, que não pode ser misturada. A `ARC_AirProbe` só lê, a 2 Hz, e convive com a sessão.
- S21 e P15 são estáticas (sem jogo). S22 roda pelo `tools/fumaca.sh` com o preset `F5-E0` (helicóptero vazio a 500 m de um esquadrão inimigo do diretor, pelo orçamento). S19, S20 e S23 rodam na sessão livre do usuário (com `debugging.airProbe`), como a E0 da 2.1.

#### A11 — Combinações desligadas (RNF-05) — 🔧 tabela fechada

| Desligado | Comportamento | Log (uma vez) |
|---|---|---|
| `modules.aer = false` | Nada das Fases 5 e 5.1 do lado da aeronave; o gancho passa direto (`s_bActive = false`). `AAA` continua pondo antiaéreos (eles atiram pelo vanilla); `MSN` não pede nada (sem estado da aeronave) | `[ARC][MSN] No requests: AER absent` |
| `simplifiedHeliDamage = false` | Dano vanilla. A descida controlada ainda dispara pela falha vanilla do motor (C1 b) | `[ARC][AER] Damage model=VANILLA` |
| `autorotation = false` | Falha de motor (do mod ou vanilla) = queda vanilla; o motor fica travado | `[ARC][AER] Autorotation off: vanilla fall` ao falhar |
| `flight.flares.enabled = false` | Sem tecla, sem cargas; o alerta de míssil continua | — |
| `flight.rearm.enabled = false` | Sem áreas, sem ícones | — |
| `modules.aaa = false` | Cota antiaérea 0; sem travamento nem disparo seguido; sem alerta; despistador ainda solta (visual) e nunca engana | `[ARC][CORE] Module disabled by config: AAA` |
| `modules.msn = false` | Sem missões | `[ARC][CORE] Module disabled by config: MSN` |
| `modules.esc = false` | `AAA` e `MSN` descartados pela dependência (`01` §5.2) | mensagem padrão |
| `REQ`, `MRK`, `BHV`, `FRT` ausentes | tabela da A4 | idem |

Presets: `RNF05-sem-aer`, `RNF05-sem-dano` (`simplifiedHeliDamage = false`), `RNF05-sem-aaa`, `RNF05-sem-msn`.

---

### B. Dano simplificado (AER-05)

#### B1 — Modelo — 🔧 (b) interceptar, ❓ S19; (a) só como plano B registrado

A (b) é a única que cumpre "barra única" e "destruição só com explosivo pesado". O gancho já está decidido na A8. Regras do `StaticHijack` (`D-NOVA-6`):
1. Só aeronave registrada; senão `false`.
2. Golpe explosivo acima de `flight.damage.instantKillDamage` (tipo e valor pela S19) → `false` (o vanilla aplica e destrói). Colisão com velocidade relativa acima de `flight.damage.crashPassThroughMs` (15 m/s) → `false`.
3. Senão: `bar -= valor × flight.damage.scale` (mínimo 0), retorna `true` (descarta o dano vanilla). As zonas vanilla não se destroem: motor, rotor de cauda e tanque só falham pelo mod.
4. Troca de faixa → evento, efeitos, som (só na entrada).
- Plano B (S19 sem gancho): (a) lê `GetHealthScaled()` e aplica os efeitos por faixa; a "destruição só com explosivo pesado" vira desvio registrado.

#### B2 — Quais aeronaves — 🔧 a que o jogador embarcou nesta sessão; nunca a de apoio

- Registro na primeira vez que o jogador entra em **qualquer assento** de uma entidade com `VehicleHelicopterSimulation` (no escopo da A7). Comprada, achada ou da loja herdada, tanto faz. A barra começa em `GetHealthScaled()` do registro e **pertence à aeronave** (persiste quando ele sai e volta).
- Fora do registro: o helicóptero de apoio da 4.1 (`D-113`: é do `SEQ`, com vida própria), qualquer aeronave da IA. Assim o gancho não muda o equilíbrio do apoio.
- Remoção do `map`: a cada 5 s, **no começo do `DoTick`, antes do teste (1)** (entidade nula ou destruída), e no `OnSkirmishDetached`/`Shutdown`. É o único trabalho do `AER` fora da aeronave e custa um laço sobre poucas entradas.

#### B3 — Convivência com o gancho da Fase 2 — ✅ ordem fixa; tolerância continua só com sessão e `assistedLanding`

- Ordem: `ProcessCollision` zera a colisão leve **antes** do `super` (já é assim, `Core/ARC_Hooks.c:57-62`); o `HijackDamageHandling` só vê o que sobrou. A tolerância a toques continua sendo da AER-04 (não passa a valer sempre): mudar isso mudaria um critério da Fase 2.
- Durante a descida controlada, a tolerância usa `flight.autorot.touchToleranceMs` (8 m/s) no lugar dos 5 m/s (C7), com a mesma condição de sessão (a descida engata a sessão).
- **A E2 repete os testes de toque da `fase-2/E4`** (registro da etapa).

#### B4 — Faixas e potência — 🔧 escritor único `ARC_HeliPower` em duas camadas

- `powerFactor` = 1,0 / 0,8 / 0,5 / 0 por faixa (`flight.damage.powerDamaged`, `powerCritical`).
- **Camada 1, motor:** `RotorSetForceScaleState(0, cfg.rotorForceScale × powerFactor)`, escrita **só** pelo `ARC_HeliPower`. O atuador de física deixa de escrever a escala (`ARC_HeliActuator.c:315-318`) e, no `End()`, chama `ARC_HeliPower.Apply(vehicle)` em vez de voltar a 1 (`:368-369`). Vale também no voo vanilla, sem sessão (o caminho da aeronave aplica a 2 Hz). [API: efeito real, S20(i)]
- **Camada 2, guia:** com sessão, `maxClimbMs` e `maxSpeedKmh` × `powerFactor` (o atuador de física ignora a sustentação, F3).
- Plano B (S20 mostra que a escala não muda nada com o manche): só a camada 2; no voo vanilla, a perda de potência vira desvio registrado (`flight.damage.powerMode = "GUIDE_ONLY"`).

#### B5 — Fumaça — ✅ partícula presa à aeronave, guarda `VehicleHelicopterSimulation`

Prefab pela S23 (`ARC_Resources.c`, GUID pelo `rdb_lookup.py`). Uma por aeronave, criada na entrada da faixa DAMAGED, apagada ao voltar a NORMAL (rearme) ou quando a aeronave some. Sem prefab: log `Smoke off: no prefab`, o resto vale.

#### B6 — Destruição imediata — 🔧 limite por golpe explosivo e colisão grande; ❓ S19

`instantKillDamage` padrão provisório = o maior valor de explosão de foguete visto na S19 × 1,5 (um RPG não destrói; um míssil antiaéreo, sim); a E2 reescreve com o número da S19. Colisão acima de 15 m/s passa ao vanilla. Ficam no `config.json` (`flight.damage.*`).

#### B7 — Quanto cada arma tira [J/U] — ✅ fator único (J); a sensação vai ao usuário (U)

Um fator só (`flight.damage.scale`) por tipo de dano (`kineticScale`, `explosiveScale`, `collisionScale`), calibrado na E2 pela S19 para "~150 tiros de fuzil ou 2 foguetes levam a 25%". Valores por classe de arma ficam fora (dependeria de classificar armas de mods, RNF-06). `QT-NOVA-1`.

#### B8 — Voltar ao vanilla — 🔧 aplicar a barra à vida vanilla ao desligar; restauração no fim

- Desligar (F11, `m_OnSettingsChanged`): para cada aeronave registrada, `SetHealthScaled(bar)` na zona padrão [API]; a fumaça do mod some; potência volta a 1 (`ARC_HeliPower`); log `[ARC][AER] Restored vanilla n=<k>`. Plano B (API ausente): a vanilla fica como estava, desvio registrado.
- Ligar: a barra começa em `GetHealthScaled()`.
- Fim da escaramuça, `Shutdown`, `OnSkirmishDetached`: mesma restauração (molde da `D-90`).
- F11: `ItemPhase(7)` passa ao `CURRENT_PHASE` vigente quando a E2 entra (F9).

#### B9 — Barra na tela [U/J] — 🔧 no `ARC_AircraftHud` (J); formato ao usuário (U)

Elemento próprio, que existe com ou sem sessão (G1), em qualquer assento de uma aeronave registrada. Padrão: 10 segmentos ASCII `[#######---] 70%`, abaixo da linha de estado do HUD do voo (canto inferior esquerdo, região da `01` §8.1), branco/amarelo/vermelho. `QT-NOVA-2`.

#### B10 — §1.4 e a barra — ✅ confirmado, com regra escrita

A barra é estado da própria aeronave (como o HUD de ferimento, `D-92`): muda de valor, **sem piscar, sem som e sem cor nova por golpe**. Som só na entrada de faixa (B11). Nada sobre o atirador inimigo. Evidência por ausência: nenhum `[ARC][AER] Alert` com `reason=hit`.

#### B11 — Alerta sonoro e alarme da AER-03 — 🔧 uma fonte de vida, um canal de som

- `ARC_AircraftDamage.GetHealth01(vehicle)`: a barra com a AER-05 ligada; senão `GetHealthScaled()`. O `CheckAlarm` (`Flight/ARC_FlightModule.c:710-735`) passa a ler só isso (F7).
- Um alarme só (o da AER-03 com o texto "Aperte Y" fora do piloto; o de faixa no piloto e nos outros assentos). Som pelo `ARC_AlertSound` (G3). Padrão: na entrada de cada faixa e a cada 10 s abaixo de 25% (`flight.damage.alarmRepeatCriticalSec`). `QT-NOVA-3`.

#### B12 — O piloto automático religa o motor — 🔧 regra no `KeepEngineRunning` e trava a 2 Hz

- `KeepEngineRunning` (`Flight/ARC_FlightModule.c:400-410`) só religa se `!state.m_bEngineFailed && !state.m_bUnusable && !autorot.IsActive()`.
- **Trava:** com `m_bEngineFailed`, o caminho da aeronave chama `EngineStop()` a 2 Hz se `EngineIsOn()` (o jogador pode ter dado partida pelo vanilla) e registra `[ARC][AER] Engine lock: restart blocked` uma vez. [API: S20(iii)]
- Rearme não desfaz falha de motor de aeronave inutilizada (F4); desfaz `CRITICAL` e `DAMAGED`.

#### B13 — Tripulação — ✅ não mexer

O gancho é do veículo; o dano nos ocupantes continua vanilla e, na escaramuça, é do `WND` (Fase 3). Explosão que passa ao vanilla (B1, regra 2) mata como no vanilla.

#### B14 — Pontos e crédito — ✅ nada a pagar

`D-106`: só vítima hostil paga; a aeronave do jogador nunca paga a ninguém e a perda não tira pontos. Inimigo não tem aeronave (`Content/ARC_ContentRules.c:105-124`).

---

### C. Descida controlada automática (AER-06)

#### C1 — O que dispara — 🔧 três gatilhos, todos acima de 5 m

`ARC_Autorotation.Start(reason)` com a aeronave no ar (AGL > `flight.autorot.minAglM` = 5 m) e `autorotation` ligada:
- `BAR_ZERO`: a barra chega a 0 (AER-05 ligada);
- `VANILLA_ENGINE`: com a AER-05 desligada, zona do motor destruída [API: S19 lê o estado das zonas]; plano B: `EngineIsOn()` falso com o acelerador pedido > 0,5 há 1 s sem o jogador ter usado a ação vanilla de desligar;
- `FUEL`: combustível 0 [API: S24].
- Rotor principal destruído (só no dano vanilla): **sem descida**, aviso e queda. Rotor de cauda destruído: descida **só** com `autorot.mode = "PHYSICS"` (o manche não segura o giro); senão queda, com log.
- Abaixo de 5 m: motor travado, sem modo (pousa como está).
- Toda entrada grava `m_bEngineFailed` (B12).

#### C2 — Modo do guia — ✅ `AUTOROTATE`, topo do árbitro, sem cancelamento

Valor novo no `ARC_EFlightMode` (`Flight/ARC_FlightGuidance.c:8-19`), linha 0 da tabela da `fase-2-1/E1` (A3). Cancela órbita, travas, voo até ponto, ataque, pouso automático; nenhuma tecla de movimento o cancela; termina no toque ou com a aeronave destruída. **O `AnyAssist` passa a ser verdadeiro com a descida ativa** (`Flight/ARC_FlightModule.c:124-126`), mesmo com as quatro assistências de voo desligadas: a sessão engata só para ela.

#### C3 — Quem move a aeronave sem motor — 🔧 decidido pela S20, em cadeia; ❌ improvisar

`flight.autorot.mode` (padrão `"AUTO"` = a cadeia abaixo, reescrita com o resultado da S20):
1. **`STICK_SCALED`** (preferido se a S20(i) passar: `vsFullColl` ≤ −5 m/s com escala 0,3): o motor fica **ligado por baixo** com a escala do rotor baixa (`flight.autorot.forceScale`), o manche (ou o atuador em uso) segura o planeio; o estado do mod diz "motor falhou" (HUD, som, trava depois do toque). Vantagem: o rotor continua girando (C4) e não depende do portão do `PHYSICS`.
2. **`PHYSICS`** (se 1 reprovar e o portão do `PHYSICS` estiver aberto, `D-102`): o atuador de física ganha a exceção "sem motor" só no modo `AUTOROTATE` (`ARC_HeliActuator.c:325`).
3. **`NONE`**: a E3 fica registrada como bloqueada; falha = comportamento da C11.
- Exceção do teste `m_bEngineOn` do manche (`:154-155`) e da física (`:325`) **só** com `m_eSpecial == AUTOROTATE`; no resto, nada muda.

#### C4 — Rotação do rotor — 🔧 vem de graça no `STICK_SCALED`; no `PHYSICS`, desvio aceito

Com `PHYSICS`, o rotor desacelera no vanilla; o mod não segura a rotação (seria outra escrita no motor). Desvio registrado; o HUD mostra "DESCIDA SEM MOTOR" de qualquer forma.

#### C5 — O que o jogador controla [J/U] — ✅ padrão da pauta

A direção do modo em uso: mira pela câmera com `flightCamera`; sem ela, A/D giram (`keyTurnRateDegS`). W/S, Q/E, Shift/Ctrl, H, N, J sem efeito (log DEBUG). Velocidade e descida do mod. `QT-NOVA-4`.

#### C6 — Onde pousar [J/U] — ✅ (c)

Busca do `ARC_LandingZoneFinder` a 5 Hz (já existe, `Flight/ARC_FlightModule.c:627-636`, `:661-682`), no cone da frente até `flight.autorot.lzSearchM` (alcance de planeio estimado); marcador do ponto no HUD; a primeira entrada de direção do jogador desliga o alvo e passa a valer a direção. `QT-NOVA-5`.

#### C7 — Frenagem final — ✅ como na pauta

`flareAglM` 15 m, toque com `vs ≤ 3 m/s` e `hs ≤ 5 m/s`; avisos de inclinação e água da Fase 2; tolerância de toque da B3.

#### C8 — Sucesso, inutilizada e tripulação — 🔧 inutilizada não se conserta; limpeza pelo core

- Sucesso = toque abaixo dos limites, não destruída; `crewAlive/crewTotal` contados no toque.
- **Inutilizada:** `m_bUnusable = true`, motor travado (B12), escala do rotor 0; o rearme **não** a conserta (a especificação diz "inutilizada"; consertar transformaria a AER-06 num pouso sem custo).
- Tripulação: ordem vanilla de desembarque à IA a bordo [API; plano B: nada, a IA fica]; o jogador sai quando quiser.
- Depois do toque: `ARC_Core.Get().GetDirector().GetCleanup().RegisterAbandoned(vehicle)` com teste de `null` (F14); fora da escaramuça, nada.
- `m_OnAutorotationEnded(vehicle, success, crewAlive, crewTotal)`.

#### C9 — Jogador fora do assento do piloto — ✅ confirmado

O piloto automático **vira** a descida (não espera o jogador); o alarme "Aperte Y" continua; com Y, o jogador volta e só dirige. Não é piloto de IA (`D-113`). Sessão destacada (`D-114`): só se a `fase-4/E2b` estiver no código (A4).

#### C10 — Medida da meta de 80% — 🔧 `Summary` + sonda automática, sem tecla

- `[ARC][AER] Autorotation start reason=<r> agl=<m> speed=<km/h> mode=<STICK_SCALED|PHYSICS>`; `Autorotation end result=OK|CRASH vs=<m/s> hs=<m/s> slope=<deg> crewAlive=<a>/<t>`; no `Summary`: `autorot=<ok>/<total> flat=<okFlat>/<totalFlat>` (só `slope < 10°`).
- Casos na sessão livre: `debugging.airProbe = "engine_fail"` (preset `F5-falha-motor`): na primeira vez que o jogador passa 45 s acima de 60 m numa aeronave registrada, a barra vai a 0 (log `[ARC][PRB] AirProbe forced engine_fail agl=<m>`). Sem tecla de depuração nova (precedente da A10 da sabatina 7).

#### C11 — Assistência desligada — ✅ padrão da pauta

`autorotation = false`: motor falha e trava, queda vanilla, mesmo com a AER-05 ligada. A barra a 0 nunca destrói por si (só B1 regra 2 destrói). `ItemPhase(8)` ao vigente quando a E3 entra.

---

### D. Ameaça antiaérea, alerta de míssil e despistadores (AER-08)

#### D1 — Verificação da Q2 — 🔧 S21 estática + checagem em cada `StartSkirmish`

- Estática (E0): S21 por facção carregada.
- **Em jogo** (E5), pela descoberta por catálogo (RNF-06, sem nome fixo de arma no código; tokens de nome só como reserva, como os de função já são, `Content/ARC_ContentRules.c:30`): `[ARC][AAA] Content faction=<f> manpads=<n> roleAA=<n>`. A Q2 é respondida **pela facção inimiga da escaramuça**, não pelo jogo inteiro: a RHS carregada não ajuda se as facções da partida forem vanilla.

#### D2 — Critério com 0 portáteis [J/U] — 🔧 a Q2 vale, lida como "o mod não cria ameaça montada"

- 0 portáteis na facção inimiga → `ARC_Log.Warn("AAA", "No MANPADS for <f>: threat=MOUNTED_ONLY (Q2)")`. "Armas montadas" = as que o conteúdo já põe em jogo (metralhadoras dos veículos do diretor), que atiram pelo vanilla. **O mod não cria posição antiaérea com guarnição** (seria IA nova por reserva, módulo de surgimento novo e escopo fora do requisito). Sem travamento nem disparo de míssil, o alerta nunca toca; o despistador existe e o log diz.
- Vai ao usuário (`QT-NOVA-6`) se ele quer posições antiaéreas montadas nesse caso (padrão não); a resposta "sim" é pedido novo, não valor: registrar como tal.

#### D3 — Lançador de outra facção [U/J] — ✅ padrão "não"

`airThreat.crossFactionWeapons = false` (pilar 5, RNF-06). `QT-NOVA-7`. Com `true`, a entrega do lançador é por inventário de um corpo que **já existe** na vaga (S15 da Fase 4 provou trocar arma), nunca um corpo novo.

#### D4 — Como a IA antiaérea aparece (`D-34`) — 🔧 cota de função no diretor; só o inimigo; sempre presente

- `ARC_ERole.ANTIAIR` novo na classificação (rótulo [API: existe rótulo antiaéreo em `EEditableEntityLabel`?] e reserva por token de nome).
- **Cota pedida ao diretor, não IA nova:** `ARC_DirectorModule.SetRoleQuota(string owner, ARC_ERole role, string faction, int maxActive)` (molde da reserva por dono, `D-112`). O `AAA` chama no `OnSkirmishStart` com `owner = "AAA"`, só para a facção inimiga; desligado, a cota é 0 e o diretor compõe como hoje. A composição troca **uma vaga** de fuzileiro por antiaéreo enquanto `ativos < maxActive`. O tamanho do esquadrão e a porta `AllowedSquadSize` não mudam.
- `maxActive` por intensidade (`airThreat.maxActiveLow/Medium/High` = 1/2/3; a especificação fixa 2 na média).
- Sempre presente (não só com o jogador no ar): aparecer quando ele decola seria o diretor reagindo à decolagem, sem lógica no requisito.

#### D5 — A IA usa o lançador? [API] — ❓ S22; plano B ordem de alvo; plano C nada

Plano B: o `AAA` dá ao grupo do antiaéreo, a até o alcance, a aeronave do jogador como alvo pelo mesmo caminho de prioridade da marcação (`RequestFocus`, `D-95`) [API]. Plano C: nenhum disparo de lançador; o alerta fica sem uso, log `Warn`, e vai ao usuário junto com a Q2. Proibido: o mod criar o míssil por script "em nome" da IA (seria comportamento fabricado).

#### D6 — Travamento — ✅ (a) simulado, 5 Hz

Antiaéreo conhecido, `IsActive`, com a aeronave do jogador na percepção (`GetTargetsList(..., ENEMY)`, `GetTimeSinceSeen < 1 s`; padrão do `ARC_FireSupportModule.c:1008-1033`) e a até `airThreat.lockRangeM` por `airThreat.lockSec` (1,5 s) = `LOCK`. Sem traçado novo: a percepção já viu. Perdeu por 2 s = `LOCK_LOST`.

#### D7 — Disparo e míssil — ✅ (a); (b) só como plano B com limites

(a) `GetOnWeaponFired` nos lançadores dos antiaéreos conhecidos (apêndice A §16, provado no ART) entrega o projétil; o `ARC_MissileTracker` segue no máximo `airThreat.maxTracked` (2) projéteis a 5 Hz. (b) só se a S22 reprovar (a): esfera de 1.500 m em volta da aeronave **só enquanto houver `LOCK`**, a 5 Hz. Míssil de soldado que o mod não conhece não avisa (desvio aceito).

#### D8 — Indicador de direção [U] — ✅ padrão; no `ARC_AircraftHud`

Seta na borda da tela (fonte e posição reprojetadas por quadro a partir da posição de 5 Hz, como a `D-81`), "MÍSSIL!" piscando, qualquer assento; nada no mundo. `QT-NOVA-8`.

#### D9 — Sons [U/API] — ✅ padrão; canal com prioridade

`LAUNCH` > `LOCK` > falha de motor > faixa (G3). `QT-NOVA-9`.

#### D10 — Despistadores nativos — ❓ S23

Se a aeronave tem despistador nativo [API], o mod usa o efeito dela e só acrescenta cargas, recarga e a decisão de engano; a tecla continua a do mod (uma só, P15). Senão, efeito do prefab da S23.

#### D11 — Como engana — 🔧 decidido no evento, sem 10 Hz; (a) com plano B (c)

- **Decisão no momento do toque** e a cada leitura de 5 Hz enquanto o despistador queima (`flight.flares.activeSec` 2 s): para cada míssil seguido com tempo até o impacto ≤ `windowSec` (2 s), **uma** jogada com `successChance` (0,85). Tempo até o impacto calculado na hora com as posições atuais, por isso a precisão não depende da frequência.
- Enganou: (a) apaga o projétil e cria uma explosão sem dano a `flight.flares.decoyDistM` atrás da aeronave [API: S22 `deletable`]. Plano B (c): marca o projétil como "enganado" e o `StaticHijack` anula o dano explosivo vindo dele (só com a AER-05 ligada; senão, desvio registrado).
- `m_OnMissileWarning(DEFEATED)` / `HIT`. O alarme para; **nenhum texto de sucesso** (§5 discreta; o fim do alarme é o retorno).

#### D12 — Tecla e assentos [U/J] — 🔧 contexto novo `ARC_AircraftContext`

- Ação `ARC_AerFlare` (clique) num contexto **novo**, `ARC_AircraftContext`, ativo com o jogador em **qualquer assento** de uma aeronave registrada, na escaramuça, sem painel aberto, **com ou sem sessão**. Não vai no `ARC_FlightContext` (só com sessão) nem no `ARC_Context` (ocuparia a tecla a pé).
- Candidatas: ação vanilla de despistador (se a P15 achar uma no contexto do helicóptero) → K → B → Z, conferidas contra a P7 da Fase 3 e a P13 da Fase 4 (F15). L fora por padrão. F5, Insert, F6–F9 e as herdadas nunca. `QT-NOVA-10`.

#### D13 — Cargas e recarga [U] — ✅ padrão

Um toque = uma carga; 3 cargas; 20 s por carga; o rearme enche. `QT-NOVA-11`.

#### D14 — Despistador automático [U] — ✅ padrão "não"

`flight.flares.autoFromAutopilot = false`. `QT-NOVA-12`.

#### D15 — Aeronave de apoio — ✅ padrão

A IA antiaérea pode atirar em qualquer aeronave (vanilla); alerta e despistador só na aeronave registrada do jogador.

#### D16 — Custo — 🔧 cabe na `D-47` sem exceção

5 Hz para travamento (no máximo 3 antiaéreos × 1 aeronave) e para 2 projéteis; nenhum `TraceMove`; decisão de engano por evento (D11). **Não registrar exceção de 10 Hz.** `costMs` no `Summary` do `AAA`.

---

### E. Missões de apoio aéreo dinâmicas (AER-09, Fase 5.1)

#### E1 — "Aeronave armada" — ✅ pela 2.1; no ar

`ARC_AerWeapons.HasMountedWeapons(vehicle)` (A3) e o jogador em qualquer assento, AGL > 5 m. O `MSN` lê pelo getter estático `ARC_FlightModule.GetPlayerAircraft(out vehicle, out armed, out airborne)` (core consulta global, `01` §5.4).

#### E2 — Quem pede — 🔧 esquadrão do diretor, nunca o do jogador nem o comprado

`ARC_Squad` aliado do diretor, fora do esquadrão comandado (`INF`) e do comprado (`m_bPlayerFollower`, `D-112`), com algum membro `IsActive` vendo inimigo há menos de `mission.contactAgeSec` (20 s) pela percepção (padrão do ART), a até `mission.maxRangeM` (2.000 m) do jogador. Escolha: o que mais inimigos vê; empate, o mais perto. Varredura com o rodízio `squadsPerTick`.

#### E3 — Tipos de alvo [J/U] — ✅ padrão

Infantaria (esquadrão), veículo (pela classificação da Fase 4 quando existir; sem ela, "veículo" genérico), antiaéreo (só com o `AAA` e se o esquadrão-alvo tiver um). `QT-NOVA-13`.

#### E4 — Posição e alvo — ✅ última posição vista, atualizada a cada 10 s

Nunca a posição real lida por script (`D-73`, `D-95`). A posição exibida é arredondada a `mission.markerSnapM` (25 m), para o marcador não "seguir" ninguém.

#### E5 — Fumaça [J/API/U] — ✅ (a) `BHV`, plano B (b) S17b; ❌ (c) morteiro

(c) gastaria estoque e guarnição de outro módulo (o ART) sem o jogador pedir. Lado marcado e cor ao usuário (`QT-NOVA-14`, padrão vermelha no alvo).

#### E6 — Marcador [J/U] — 🔧 mapa sempre; HUD pelo `MRK`, que já tem duração fixa

Mapa: `ARC_AirMap` (9410, filtro do minimapa como o `ARC_EnemyIntel`). HUD: `MRK.Mark(pos, SUPPORT)` com duração = a da missão; sem `MRK`, nada no HUD. Some **só** no fim da missão (que é atrasado, E10), nunca na morte do alvo. `QT-NOVA-15`.

#### E7 — Texto do pedido [U] — ✅ padrão, pelo `ARC_Notify` (`D-97`, `D-120`)

`QT-NOVA-16`.

#### E8 — Aceitar, recusar, ignorar — 🔧 vira [J]: sem aceitar; "Recusar pedido" na roda T; ignorar = expira

A especificação diz "recusar ou ignorar". Tecla nova no piloto não cabe (D12) e a resposta [U] teria de criar ação (fere a `D-87`). A roda T ganha a entrada "Recusar pedido de apoio" só com pedido ativo, pelo mesmo caminho do submenu "Apoios" da 4.1 (`D-119`), sem tecla. No assento do piloto com sessão a roda não abre (`D-119`): ali, ignorar basta.

#### E9 — Frequência [U] — ✅ padrão

`intervalSec = 90` (≥ 60 da especificação, validado), primeiro pedido 60 s depois de decolar armado, 30 s de silêncio depois do fim. `QT-NOVA-17`.

#### E10 — Quando é cumprida — 🔧 uma regra só, por "sem ameaça" + contribuição

- `DONE` quando o esquadrão que pediu está sem inimigo visto há `mission.clearSec` (30 s) **e** o jogador contribuiu: abate creditado de um membro do esquadrão-alvo (qualquer motivo do `m_OnKillCredited`) **ou** `contributeSec` (20 s) no ar a até `contributeRangeM` (800 m) da posição da missão.
- "Alvo eliminado" não é gatilho separado: elimina-se o alvo, o esquadrão para de vê-lo, e a regra fecha 30 s depois. Isso cumpre o texto ("eliminado **ou** sem ameaça") e evita que o fim da missão vire confirmação de abate (E11).
- Sem contribuição: `FAILED reason=no_contribution` (sem pagar, sem penalidade).

#### E11 — Recompensa e §1.4 [J/U] — 🔧 pagamento pelo `REQ` via evento; aviso atrasado por construção

- O `MSN` dispara `m_OnAirMissionChanged(DONE)`; o `REQ` assina e faz `Earn(MISSION, req.mission × earnMultiplier, "id=<n>", "Missão cumprida")` — a chave `req.mission = 750` nasce agora (`D-106`; a `D-120` deixou o motivo sem chave).
- O aviso só sai com o `DONE`, que é no mínimo `clearSec` depois do último inimigo visto: nunca no quadro da explosão. (a) da pauta, por regra e não por atraso arbitrário. `QT-NOVA-18` só para a duração do aviso e se mostra pontos.

#### E12 — Falha e cancelamento — ✅

`FAILED` sem penalidade: esquadrão que pediu removido; jogador fora da aeronave ou no chão por mais de 30 s; aeronave destruída ou inutilizada; `DECIDED` (Fase 4, se existir); `maxDurationSec` (300 s) depois de engajada. `EXPIRED`: 120 s sem engajar (engajar = entrar no raio de contribuição). Aviso curto pelo `ARC_Notify`.

#### E13 — Diretor e teto — ✅ só o combate que existe

O `MSN` nunca cria IA, nunca pede onda nem desvio ao diretor e não muda o foco (ESC-04). Sem pedidos por falta de combate: a ESC-05 já resolve.

#### E14 — Apoios e ART — ✅ convivem

O jogador pede apoios e morteiro normalmente; abate por eles conta como contribuição (qualquer motivo de crédito). A missão não aparece no F6 (o painel é da economia, `D-107`); o mapa e o HUD bastam.

#### E15 — De onde — ✅ só `RUNNING`; getter estático; o `AER` não conhece o `MSN`

---

### F. Rearme e reparo rápidos (AER-10)

#### F1 — Onde [J/U] — 🔧 três fontes, todas sem Fase 4 obrigatória

`ARC_RearmService.BuildZones()` no início da escaramuça e quando um setor muda de dono (`m_OnSectorOwnerChanged` se existir; senão a cada 30 s): (1) helipontos (`HelipadComponent`, S24/S14e) em setor do jogador; (2) o ponto de surgimento aliado do `TRC`; (3) com o `REQ`, o ponto de surgimento de aeronaves comprado (`fase-4/E6`). Raio 25 m. `QT-NOVA-19`.

#### F2 — Fora da escaramuça — ✅ não

#### F3 — Condição — ✅ com o jogador a bordo

No chão (`IsGrounded`), < 1 m/s, dentro da área, jogador em qualquer assento, nenhum inimigo `IsActive` a até `flight.rearm.enemyBlockM` (100 m, a mesma régua da REQ-02) pelo diretor (sem diretor, sem bloqueio). Decolar interrompe e guarda o progresso feito. Aeronave vazia não rearma (o `DoTick` sai cedo sem o jogador a bordo; abrir isso pediria tick fora da aeronave).

#### F4 — O que é restaurado — 🔧 cada item com prova e saída limpa

Combustível [S24], munição das armas montadas pelo `ARC_AerWeapons` (carregadores; caminho do `VEH`, `Legacy/ARC_VehicleModule.c:256-298`) e casulos [S24], cargas de despistador (contador), barra a 100% e zonas vanilla consertadas [S24; referência `CLD_RIS.c:1299-1355`, citada, não portada]. Item que a S24 reprovar sai com log `Rearm item off: <x>`. **Inutilizada não é consertada** (C8).

#### F5 — Tempo e progresso [U] — ✅ paralelo, barra "REARME 60%" no `ARC_AircraftHud`

`QT-NOVA-20`.

#### F6 — Custo [U] — ✅ grátis; com custo, débito pelo `REQ`

`flight.rearm.cost = 0`. Com custo > 0 e `REQ` presente: o rearme pede o débito por uma consulta pública que o `REQ` expõe (`TrySpend(n, reason=PURCHASE, label)`), com débito só depois do sucesso (`D-107`). `QT-NOVA-21`.

#### F7 — Tecla — 🔧 vira [J]: automático; **F9 continua reservada**

A função herdada de F9 era "consertar e abastecer qualquer veículo" (`D-44` a cortou por decisão do usuário). Reaproveitar F9 para rearme só de aeronave seria dar função nova a tecla reservada (`00` §10) e reabrir uma decisão do usuário. A especificação não pede tecla. Uma opção [U] "por tecla" criaria ação nova (fere a `D-87`).

#### F8 — Só aeronaves — ✅ guarda `VehicleHelicopterSimulation` no `ARC_RearmService`

#### F9 — Mostrar as áreas [U] — ✅ padrão

Ícone no `ARC_AirMap` sempre; aviso "Área de rearme a 600 m, sudoeste" ao entrar em `DAMAGED` ou ao zerar munição, uma vez por faixa. `QT-NOVA-22`.

#### F10 — Ocupantes — ✅ não cura (Fase 3)

---

### G. Interface, teclas, desempenho, configuração e evidência

#### G1 — HUD sem sessão — ✅ (a), com ordem fixa no `DoTick`

Ordem no `DoTick` (atualiza a `fase-2-1/E1` §3):
0. **(Fase 5)** limpeza do registro de aeronaves a cada 5 s (B2).
1. Veículo com `VehicleHelicopterSimulation`; sonda; destruído; `InScope`.
2. Armas da 2.1 (`m_Weapons.Update`, mira da porta, retícula, busca de alvos).
3. **(Fase 5) caminho da aeronave:** registro; faixas e `ARC_HeliPower` (2 Hz); trava do motor (2 Hz); gatilhos da descida; despistador (tecla por quadro, recarga 2 Hz); rearme (2 Hz); `ARC_AircraftHud` (por quadro, só desenho).
4. `AnyAssist` **ou descida ativa**; `IsSupported`.
5. Estado, contextos, intenção, teclas…
6.–9. como na `fase-2-1/E1` (o árbitro escolhe `AUTOROTATE` antes de tudo).

O `ARC_FlightHud` continua só com sessão; o `ARC_AircraftHud` existe com o jogador em qualquer assento de uma aeronave registrada no escopo. Mesma camada (9500), regiões que não se sobrepõem (barra e cargas sob a linha de estado; seta de míssil na borda; progresso de rearme ao centro-baixo).

#### G2 — Mapa de teclas — ✅ uma tecla, num contexto novo

`ARC_AerFlare` no `ARC_AircraftContext` (D12). Sem tecla para rearme (F7) nem missão (E8). `01` §10 ganha a linha do contexto e a nota "F9 continua reservada; a AER-10 é automática".

#### G3 — Sons — 🔧 `ARC_AlertSound` com prioridade

Canal único com prioridade e ritmo por tipo (`LAUNCH` contínuo rápido, `LOCK` lento, motor, faixa), substituindo o `PlayAlert` de 2 s compartilhado (F8). Eventos pela S23; plano B: o mesmo `ACTION_FAILED` em ritmos diferentes.

#### G4 — Desempenho — 🔧 o caminho da aeronave entra no `Perf`

- Por quadro, só a malha da descida (dentro do teto de 0,3 ms da `D-47`), a leitura da tecla do despistador e o desenho do HUD. Faixas, potência, motor, rearme a 2 Hz; travamento, mísseis e seta a 5 Hz; missão a 1 s. Nenhum `TraceMove` novo.
- `Perf` do `AER` passa a contar quadros com sessão **ou** com o caminho da aeronave ativo (F16).
- `Summary` por minuto: `AER` (novo nesta fase), `AAA`, `MSN`, com `costMs`; seções no `tools/log.sh`.

#### G5 — Configuração — ✅ nenhuma chave nova em `ARC_Assists`

As duas da PRG-04 já existem (`Config/ARC_Settings.c:53-54`). Despistador e rearme desligam por `flight.flares.enabled` e `flight.rearm.enabled`; ameaça e missões por `modules.*`. A especificação não lista AER-08/09/10 na PRG-04: não acrescentar linha ao F11 (sem `D-xx` novo de PRG-04). Lista completa na §4.

#### G6 — Log — ✅ com as linhas da §3

#### G7 — Presets e depuração — 🔧 sondas automáticas por config; ❌ tecla de depuração

`F5-E0`, `F5-falha-motor` (`debugging.airProbe = "engine_fail"`), `F5-dano` (`"damage30"`: tira 30% da barra uma vez depois de 60 s no ar), `F5-antiaereo` (`airThreat.debugNearM = 600`, `lockSec = 0,5`), `F51-missoes` (`mission.intervalSec = 30`, `firstDelaySec = 10`), `RNF05-sem-*`. O usuário não aperta tecla de depuração numa sessão livre (`D-87`); as F3–F5 ficam como estão.

#### G8 — Quadros — ✅ §3

#### G9 — Ganchos para a Fase 6 — ✅ só eventos (A9) e `GetFlightSeconds()`

---

### H. Questões de gosto

Todas confirmadas com o padrão da pauta, salvo: **F7 e E8 viram [J]** (uma resposta "tecla" criaria ação nova, `D-87`); **D2 ganha a questão das posições montadas** (`QT-NOVA-6`, resposta "sim" = pedido novo); **B7** fica [U] só na sensação (o modelo é [J]). Tabela final na §4.

---

## 2. Coerência com `00`–`03`, decisões e especificação

| # | Ponto | Proposta |
|---|---|---|
| K1 | `01` §4.1 lista fechada × método novo na classe `modded` | `D-NOVA-5`: item 6 reescrito com o `HijackDamageHandling` e o plano B na subclasse; "nenhum outro" |
| K2 | `D-37`/`D-48` × alcance | `D-NOVA-4`: 05/06 pelo `flight.scope`; 08/09/10 só na escaramuça (molde `D-63`/`D-80`) |
| K3 | `D-34` × antiaéreo | `D-NOVA-9`: cota de função numa vaga, `SetRoleQuota(owner, ...)`, nenhuma IA nova, nenhuma posição montada |
| K4 | `D-113` × descida e piloto automático | A descida é o piloto automático do mod; nenhum soldado de IA pilota; sessão destacada só com a E2b |
| K5 | `D-47` × mísseis | Sem exceção de 10 Hz: decisão por evento (D11, D16) |
| K6 | `D-74`/`D-86`/`D-102` × portão | `D-NOVA-1`: molde da `D-74` (o código mexe no voo) com portão duro na `fase-2-1/E1` |
| K7 | `D-76` × modo novo | `D-NOVA-2`: linha `AUTOROTATE` reservada já no documento da `fase-2-1/E1` |
| K8 | `D-61` "num lugar só" × "aeronave armada" e rearme de armas | `ARC_AerWeapons` é a fonte única; `HasMountedWeapons` de leitura |
| K9 | `D-44` × AER-10 e F9 | F9 continua reservada; rearme automático, só aeronave; `CLD_RIS.c:1299-1355` só como referência de API citada (não é port, não reabre os testes de ouro) |
| K10 | `D-106`/`D-108`/`D-120` × pagamento | `MSN` dispara evento; `REQ` paga `MISSION`; chave `req.mission = 750` |
| K11 | §1.4 × barra, alerta, missão | Barra sem efeito por golpe; nenhum texto de "míssil despistado"; fim da missão só por "sem ameaça" (≥ 30 s); marcador arredondado e que não reage a morte (`D-NOVA-12`) |
| K12 | §1.4 × "mudanças em veículos terrestres" | Guarda `VehicleHelicopterSimulation` no gancho, na fumaça, na potência e no rearme |
| K13 | `D-12`, `D-97` | Avisos só pelo `ARC_Notify`; "rádio" em texto até a ATM-02 |
| K14 | `00` §10 teclas reservadas, F5/Insert | Nenhuma; contexto novo com tecla da P15 |
| K15 | `D-87` × [U] que criam ação | F7 e E8 viram [J] |
| K16 | `D-90` (padrão do gancho) | Mesmo molde: repasse, bandeira estática, restauração do vanilla no fim (B8) |
| K17 | `D-70` (escolhas da E0 como chave) | `flight.autorot.mode` e `flight.damage.powerMode` nascem com `"AUTO"`; a E0 reescreve |
| K18 | `GUIA` fila item 13 ("Fases 5 e 6: não implemente") | Reescrever: E0 da Fase 5 já; E1+ com `fase-2-1/E1`; 5.1 com `fase-3/E1` e `fase-5/E1` |
| K19 | Q2 (`02:226`; `03:133`) | Respondida por facção inimiga da partida; Warn; questão ao usuário só depois (D1, D2) |
| K20 | `Core/ARC_Hooks.c:5` comentário errado (F17) | Corrigido na E1 |

---

## 3. Quebra em etapas, com dependências e evidência no log

Formato das pastas igual ao da `fase-4/`: `00-visao-geral.md`, uma etapa por arquivo, cada uma abrindo com **"Padrões de gosto em uso"** e fechando com **"Critério → evidência no log"**. Provas: **S19–S24** e **P15**.

### Fase 5 (pasta `fase-5/`, ramo `fase-5`)

| Etapa | Conteúdo | Depende de | Pode rodar antes da Fase 2 aprovada? |
|---|---|---|---|
| **E0 — Provas** | `ARC_AirProbe` (`debugging.airProbe`); `HijackDamageHandling` no `modded` só registrando; S19–S24, P15; preset `F5-E0` | — | **Sim** |
| **E1 — Base** | DTOs `flight.damage/autorot/flares/rearm`, `airThreat`, `modules.aaa`, `logging.aaa`; eventos e enums da A9; `ARC_AircraftState` e registro; caminho da aeronave no `DoTick` (G1); `ARC_AircraftHud` (vazio); `ARC_AlertSound`; `ARC_HeliPower` (atuador deixa de escrever a escala); `AnyAssist` com a descida; `AAA` vazio e desligável; `SetRoleQuota` no diretor; `HasMountedWeapons`; `Perf` e `Summary` do `AER`; presets `RNF05-*`; seção do `log.sh`; correção do comentário do `ARC_Hooks.c` | E0; **`fase-2-1/E1` no código** | Não |
| **E2 — Dano simplificado** | AER-05: `StaticHijack`, barra, faixas, potência, fumaça, destruição imediata, colisão grande, restauração, alarme único, falha de motor e trava, `KeepEngineRunning`; F11 item 7; testes de toque da `fase-2/E4` | E1; S19, S20, S23 | Não |
| **E3 — Descida controlada** | AER-06: `AUTOROTATE`, modo pela S20, exceção dos atuadores, direção, ponto, frenagem, fim, inutilizada, tripulação, limpeza, evento; F11 item 8; preset `F5-falha-motor` | E2; **S20 com modo aprovado** (`STICK_SCALED` ou `PHYSICS` + portão do `PHYSICS`) | Não |
| **E4 — Rearme e reparo** | AER-10: áreas, condição, restauração, progresso, `ARC_AirMap` (9410), aviso de área | E1 (E2 para a barra); S24; moles: `FRT`, `REQ`, S14e | Não |
| **E5 — Ameaça antiaérea** | AER-08 inimigo: `ANTIAIR`, cota, Q2 em jogo, travamento, disparo, `ARC_MissileTracker`, `m_OnMissileWarning`; preset `F5-antiaereo` | E1; S21, S22; mole: `IsActive` | Não |
| **E6 — Alerta e despistadores** | AER-08 aeronave: `ARC_AircraftContext`, `ARC_AerFlare`, cargas, recarga, efeito, decisão de engano no `AAA`, seta, sons | E5; S22, S23, P15 | Não |
| **E7 — Teste integrado** | Sessões livres de 30 min em Everon e Arland; quadros E1–E6; `Perf` ≤ 0,3 ms; `costMs`; `RNF05-*`; meta de 80% pelo `Summary` | E1–E6 (E3 pode ficar registrada como bloqueada); **Fases 2.1 e 3 aprovadas** | Não |

### Fase 5.1 (pasta `fase-5-1/`, ramo `fase-5-1`)

| Etapa | Conteúdo | Depende de | Antes das fases anteriores aprovadas? |
|---|---|---|---|
| **E1 — Pedidos e marcação** | `MSN` desligável; `mission.*`; `m_OnAirMissionChanged`; escolha do esquadrão e do alvo; texto; mapa; HUD pelo `MRK`; expiração; "Recusar pedido" na roda; preset `F51-missoes`, `RNF05-sem-msn` | `fase-5/E1`, `fase-3/E1`; moles: `fase-3/E3` | Não (mesmo portão da Fase 5) |
| **E2 — Fumaça, cumprimento e recompensa** | Fumaça (BHV / S17b), regra de cumprimento e contribuição, falhas, `req.mission` e assinatura no `REQ` | E1; moles: `fase-3/E6`, S17b, `fase-4/E5` | Não |
| **E3 — Teste integrado** | Idem à E7 | E1–E2; **Fases 5 e 4 aprovadas** | Não |

### "Critério → evidência no log"

| Etapa | Critério | Evidência no log |
|---|---|---|
| E0 | Provas | `[ARC][PRB] S19 class=SCR_VehicleDamageManagerComponent hijackHit=37 types=KINETIC:31,EXPLOSIVE:4,COLLISION:2 maxExpl=<v>`; `S20 stickScale=0.3 vsFullColl=-7.8`; `S20 physicsNoEngine vsErr=0.6 rpmHalfSec=4.2`; `S20 engineLock held=1`; `S21 faction=USSR manpads=0 roleAA=0 mountedAA=2`; `S22 aiFired=1 projectile=<p> speed=<v> deletable=1`; `S23 nativeCM=0 flarePrefab=<p> engineSmoke=<p> coloredSmoke=<p> sounds=<n>`; `S24 fuel=1 rockets=0 repairZones=1 repairRotor=1 helipads=3`; `P15 vanillaCM=none K=free B=free Z=free chosen=K` |
| E1 | Módulos e RNF-05 | `[ARC][CORE] Module initialized: AAA`; com `false`: `Module disabled by config: AAA`, nenhuma exceção com `ARC` |
| E1 | Caminho da aeronave sem sessão | `[ARC][AER] Aircraft registered prefab=<p> health=<0..1>` com as 4 assistências de voo desligadas |
| E1 | Escritor único da potência | `[ARC][AER] Power factor=1.00 scale=<s> by=HeliPower` e nenhuma `RotorSetForceScaleState` fora do `ARC_HeliPower` (conferência por `grep` no código, registro da etapa) |
| E2 | Barra e faixas | `[ARC][AER] Damage band NORMAL->DAMAGED health=0.49 power=0.80`; `->CRITICAL health=0.24 power=0.50`; `->FAILED reason=BAR_ZERO` |
| E2 | Interceptação | `[ARC][AER] Hijack n=<k> absorbed=<v> passThrough=<j>` no `Summary` |
| E2 | Destruição imediata | `[ARC][AER] Instant kill type=EXPLOSIVE value=<v> limit=<l>` seguida de `Session released: destroyed` |
| E2 | Motor travado | `[ARC][AER] Engine lock: restart blocked` e **nenhuma** `Autopilot: engine restarted` depois de `FAILED` na mesma aeronave |
| E2 | §1.4 | nenhuma linha `[ARC][AER] Alert reason=hit`; no máximo uma `Alert reason=band` por troca de faixa (`grep`) |
| E2 | Voltar ao vanilla | `[ARC][AER] Restored vanilla n=<k> health=<v>` ao desligar no F11 e no fim |
| E3 | Descida | `[ARC][AER] Autorotation start reason=BAR_ZERO agl=<m> speed=<km/h> mode=STICK_SCALED`; `Autorotation end result=OK vs=2.1 hs=3.4 slope=4 crewAlive=3/3` |
| E3 | Meta de 80% | `[ARC][AER] Summary ... autorot=<ok>/<n> flat=<okFlat>/<nFlat>` com `okFlat/nFlat ≥ 0,8` ao fim da E7 (sondas incluídas) |
| E3 | Sem cancelamento | nenhuma `Arbiter mode` diferente de `AUTOROTATE` entre `start` e `end` |
| E4 | Rearme | `[ARC][AER] Rearm start zone=<HELIPAD|ALLIED_SPAWN|REQ_SPAWN> dist=<m>`; `Rearm done fuel=1 ammo=<n> flares=3 health=1.00 sec=20.0`; `Rearm item off: rockets` se a S24 reprovar |
| E4 | Interrupção | `[ARC][AER] Rearm paused reason=airborne|enemy_near dist=<m>|moving` |
| E5 | Q2 em jogo | `[ARC][AAA] Content faction=<f> manpads=<n> roleAA=<n>`; com 0: `WARN ... No MANPADS for <f>: threat=MOUNTED_ONLY (Q2)` |
| E5 | Teto | `[ARC][ESC] Role quota owner=AAA role=ANTIAIR faction=<f> max=2`; `[ARC][AAA] Summary ... active=<≤2>`; `TotalAlive` nunca acima do teto (linha de orçamento existente) |
| E5 | Travamento e disparo | `[ARC][AAA] Lock shooter=<id> dist=<m>`; `Launch projectile=<p> dist=<m> tti=<s>`; `Missile end result=HIT|DEFEATED|LOST` |
| E6 | Despistador | `[ARC][AER] Flare n=<left> seat=<PILOT|DOOR|PASSENGER>`; `[ARC][AAA] Flare roll tti=1.4 chance=0.85 result=DEFEATED|FAILED`; `Flare early tti=3.2 no_roll` |
| E6 | Recarga | `[ARC][AER] Flare recharged n=<k>` a cada 20 s |
| E6 | Alerta | `[ARC][AER] Missile warning stage=LOCK|LAUNCH dir=<deg>`; `Alert sound=LAUNCH prio=1` |
| 5.1/E1 | Pedido | `[ARC][MSN] Mission requested id=<n> squad=<nome> type=INFANTRY dist=<m> dir=<NW>`; `Mission expired id=<n>`; `Mission refused id=<n>` |
| 5.1/E1 | Marcador | `[ARC][MSN] Marker pos=<snap> map=1 hud=1|0` e nenhuma remoção antes de `DONE|FAILED|EXPIRED` |
| 5.1/E2 | Fumaça | `[ARC][MSN] Smoke by=BHV|SCRIPT|NONE color=RED at=TARGET` |
| 5.1/E2 | Cumprimento | `[ARC][MSN] Mission done id=<n> clearSec=30 contrib=KILL|PRESENCE after=<s>`; `[ARC][REQ] Earn reason=MISSION pts=750 total=<n>` (com `REQ`) |
| 5.1/E2 | §1.4 | entre a última `[ARC][CORE] Kill credited` de um alvo da missão e o `Mission done`, ≥ 30 s (conferido no registro) |
| Todas | Custo | `[ARC][AER] Summary t=<s> aircraft=<n> band=<b> hijack=<n> autorot=<ok>/<n> flares=<n> rearms=<n> costMs=<ms>`; `[ARC][AAA] Summary t=<s> active=<n> locks=<n> launches=<n> defeated=<n> hits=<n> costMs=<ms>`; `[ARC][MSN] Summary t=<s> requested=<n> done=<n> failed=<n> expired=<n> costMs=<ms>`; `Perf ... avg=` ≤ 0,3 ms |

---

## 4. Decisões, riscos e questões propostas

### Decisões

| ID | Decisão | Motivo |
|---|---|---|
| D-NOVA-1 | **Quarta exceção e divisão.** Fase 5 (AER-05, 06, 08, 10) e Fase 5.1 (AER-09); ramos `fase-5` (do `fase-4-1`) e `fase-5-1` (do `fase-5`). E0 já (sonda passiva). E1+ da Fase 5 só com a `fase-2-1/E1` no código; E3 só com a S20 aprovando um modo; 5.1 com `fase-5/E1` e `fase-3/E1`. Teste integrado da 5 com as Fases 2.1 e 3 aprovadas; da 5.1 com as Fases 5 e 4 aprovadas; merge pela cadeia | Pedido do usuário; molde da `D-74` (o código mexe no voo) e da `D-102` (divisão) |
| D-NOVA-2 | **Sem segundo lugar de prioridade.** `AUTOROTATE` entra já como linha 0 do árbitro e da tabela de cancelamento da `fase-2-1/E1` (documento); `ARC_AerWeapons` é a fonte única de "aeronave armada" e de armas a rearmar (`HasMountedWeapons`) | `D-76`, `D-61` |
| D-NOVA-3 | **Lugar:** aeronave no `AER` (classes sem tick: `ARC_AircraftState`, `ARC_AircraftDamage`, `ARC_HeliPower`, `ARC_Autorotation`, `ARC_Countermeasures`, `ARC_RearmService`; UI `ARC_AircraftHud` 9500, `ARC_AirMap` 9410, `ARC_AlertSound`); core: `AAA` (`ARC_AirThreatModule`, 0,2 s, depende de `ESC`) e `MSN` (`ARC_AirMissionModule`, 1 s, depende de `ESC`), registrados depois do `SEQ`. Caminho da aeronave no `DoTick` depois das armas da 2.1 e antes do `AnyAssist`; `AnyAssist` vale com a descida ativa. O `AER` nunca conhece `AAA`/`MSN` | `D-48`, `D-77`, `D-88`, `01` §5.3–5.4 |
| D-NOVA-4 | **Alcance:** AER-05 e AER-06 seguem o `flight.scope`; AER-08 (inteira), AER-09 e AER-10 só na escaramuça | `D-37`, `D-48`, `D-63`, `D-80` |
| D-NOVA-5 | **Ponto de entrada:** §4.1 item 6 ganha `SCR_VehicleDamageManagerComponent.HijackDamageHandling` (repasse puro, `super` primeiro, bandeira estática, só aeronave registrada); plano B pré-autorizado na subclasse do helicóptero pela S19; nenhum outro `modded`; na E0 só registra | `01` §4.1; `D-49`, `D-90` |
| D-NOVA-6 | **Dano simplificado por interceptação**: barra por aeronave registrada (primeiro embarque; nunca a de apoio); explosivo acima do limite e colisão > 15 m/s passam ao vanilla; faixas 50/25/0 com potência 0,8/0,5; fumaça; restauração ao desligar e no fim; fonte única de vida (`GetHealth01`) para o alarme da AER-03; nada por golpe (§1.4). Plano B (S19): ler a vida vanilla | AER-05; F7, F10 |
| D-NOVA-7 | **Potência com escritor único** (`ARC_HeliPower`): escala do rotor = `rotorForceScale × powerFactor` (o atuador de física deixa de escrever e não volta a 1), mais teto de subida e velocidade no guia; plano B `GUIDE_ONLY` | F2, F3 |
| D-NOVA-8 | **Motor em falha**: estado do mod; `KeepEngineRunning` não religa; trava a 2 Hz; inutilizada não é consertada | F6; AER-06 |
| D-NOVA-9 | **Descida controlada**: gatilhos `BAR_ZERO`, `VANILLA_ENGINE`, `FUEL` acima de 5 m; modo `AUTOROTATE` sem cancelamento; movimento por `flight.autorot.mode` (`STICK_SCALED` → `PHYSICS` com portão → `NONE`), exceção dos atuadores só nesse modo; direção do modo em uso; ponto livre à frente até o jogador mexer; frenagem a 15 m; tolerância de 8 m/s; tripulação desembarca; limpeza pelo core; é o piloto automático do mod (`D-113`) | AER-06; F4 |
| D-NOVA-10 | **Ameaça antiaérea sem IA nova**: função `ANTIAIR`; `SetRoleQuota(owner, role, faction, max)` na composição (1/2/3 por intensidade), só inimigo, sempre presente; Q2 respondida pela facção inimiga da partida; sem posição montada criada pelo mod; sem arma de outra facção por padrão; travamento simulado pela percepção a 5 Hz; disparo pelo `GetOnWeaponFired`; nada de míssil criado por script | `D-34`, Q2, RNF-06 |
| D-NOVA-11 | **Despistador**: contexto novo `ARC_AircraftContext` (qualquer assento, escaramuça, com ou sem sessão), ação `ARC_AerFlare` pela P15; cargas e recarga do mod; engano decidido no evento (sem exceção de 10 Hz); (a) apagar o projétil, plano B (c) anular no gancho; só a aeronave do jogador; sem texto de sucesso | AER-08; `D-47`; §5 |
| D-NOVA-12 | **Missões (5.1)**: pedido de esquadrão do diretor em combate (nunca o comandado nem o comprado); alvo na última posição vista, arredondada; fumaça pelo `BHV` (plano B S17b); cumprida só por "sem ameaça há 30 s" + contribuição do jogador; pagamento pelo `REQ` ao assinar o evento (`req.mission = 750`); marcador some só no fim; recusar pela roda T; nunca cria IA nem mexe no diretor | AER-09; `D-106`, `D-108`, `D-111`, `D-119` |
| D-NOVA-13 | **Eventos da Fase 5** (assinaturas da A9), um escritor cada; `GetFlightSeconds()` de leitura | `01` §7; PRG-01, ATM-02 |
| D-NOVA-14 | **Rearme automático**, só aeronave, F9 reservada; áreas por heliponto aliado, ponto de surgimento aliado e (com `REQ`) ponto de aeronaves; paralelo 10/20 s; grátis; jogador a bordo; restaura o que a S24 aprovar | AER-10; `D-44`, `00` §10 |
| D-NOVA-15 | **Evidência sem tecla**: sondas automáticas por `debugging.airProbe` (`engine_fail`, `damage30`) e presets `F5-*`, `F51-*`, `RNF05-*`; `Perf` do `AER` cobre o caminho da aeronave; `Summary` de `AER`, `AAA`, `MSN` | `D-87`; F16 |
| D-NOVA-16 | **F11**: `ItemPhase` 7 e 8 passam ao `CURRENT_PHASE` vigente quando a E2 e a E3 entram; o aviso "só na escaramuça" cobre também 7 e 8; nenhuma linha nova (AER-08/09/10 não estão na PRG-04) | F9; molde da `D-83` |

### Riscos

| ID | Risco | Prob./impacto | Mitigação | Situação |
|---|---|---|---|---|
| R-NOVO-1 | O dano do helicóptero não passa pelo `HijackDamageHandling` da classe `modded` (subclasse sem `super`) | Média / alto | S19; plano B na subclasse pré-autorizado; plano (a) | Aberto até a E0 |
| R-NOVO-2 | Tipo e valor de dano não distinguem foguete de míssil: a destruição imediata erra | Média / médio | S19 mede; `instantKillDamage` no config | Aberto até a E2 |
| R-NOVO-3 | A escala do rotor não muda a sustentação com o manche | Média / médio | S20(i); camada 2 no guia; `GUIDE_ONLY` | Aberto até a E0 |
| R-NOVO-4 | Dois escritores do estado do motor (atuador × potência) apagam a perda de potência ou deixam a escala errada depois de soltar | Alta se não tratado / médio | `ARC_HeliPower` escritor único; conferência por `grep` | Aberto até a E1 |
| R-NOVO-5 | Nenhum modo da descida funciona (S20 reprova os dois) | Média / alto | E3 bloqueada; C11 (queda vanilla) | Aberto até a E0 |
| R-NOVO-6 | O jogador religa o motor em falha pelo vanilla, ou o `EngineStop` a 2 Hz briga com o vanilla | Média / médio | S20(iii); log `Engine lock` | Aberto até a E2 |
| R-NOVO-7 | A meta de 80% não é alcançada (frenagem, inclinação, dano vanilla nos ocupantes) | Média / médio | Sonda `engine_fail`; `Summary flat=`; ajuste de `autorot.*` | Aberto até a E7 |
| R-NOVO-8 | A facção inimiga da partida não tem lançador portátil (vanilla) | Alta / médio | Q2 em jogo, `Warn`; questão ao usuário (`QT-NOVA-6`, `QT-NOVA-7`) | Aberto até a E5 |
| R-NOVO-9 | A IA vanilla não usa o lançador contra helicóptero | Média / alto | S22; plano B foco; plano C | Aberto até a E0 |
| R-NOVO-10 | O projétil do míssil não pode ser apagado ou lido | Média / médio | S22; plano B (c) no gancho | Aberto até a E0 |
| R-NOVO-11 | A tecla do despistador colide com a substituta da Fase 3 (K) num assento de passageiro | Média / baixo | P15 lê a P7 e a P13; candidatas K → B → Z | Aberto até a E0 |
| R-NOVO-12 | Sons insuficientes para distinguir travamento, disparo e faixa | Alta / baixo | `ARC_AlertSound` com ritmos; S23 | Aberto até a E6 |
| R-NOVO-13 | Combustível, casulos ou conserto de rotor sem API | Média / médio | S24; item sai com log | Aberto até a E4 |
| R-NOVO-14 | Nenhum heliponto em setor aliado (Arland, mapas de terceiros) | Média / baixo | Ponto de surgimento aliado sempre existe | Aberto até a E4 |
| R-NOVO-15 | Missões raras numa sessão de 10 min (precisa de aeronave armada no ar e esquadrão aliado em combate) | Alta / médio | Preset `F51-missoes` | Aberto até a 5.1/E1 |
| R-NOVO-16 | Fim de missão, marcador ou alerta vazam confirmação de abate (§1.4) | Média / médio | Regra única de "sem ameaça" ≥ 30 s; marcador arredondado; sem texto de engano; conferência no registro | Aberto até a 5.1/E2 |
| R-NOVO-17 | Conflito de merge no `ARC_FlightModule.c` entre ajustes de voo (`fase-2-e0`) e a Fase 5 | Alta / médio | Portão na `fase-2-1/E1`; caminho da aeronave em classes próprias, poucas linhas no `DoTick` | Aberto até a E1 |
| R-NOVO-18 | O gancho de dano custa em batalhas com muitos veículos | Baixa / baixo | Teste de `bool` antes de tudo; `map` só de aeronaves registradas | Aberto até a E7 |

### Questões para o usuário (com padrão e chave)

| ID | Questão (linguagem de jogador) | Padrão em uso | Chave |
|---|---|---|---|
| QT-NOVA-1 | O helicóptero aguenta muito ou pouco? | ~150 tiros de fuzil ou 2 foguetes levam a 25% | `flight.damage.kineticScale`, `explosiveScale` |
| QT-NOVA-2 | Barra de vida da aeronave: formato e onde | 10 segmentos e %, sob a linha de estado, em qualquer assento, branco/amarelo/vermelho | `flight.damage.hudSegments = 10`, `hudShowPercent = true`, `hudAllSeats = true` |
| QT-NOVA-3 | Alarme de dano: só ao piorar, ou repetindo enquanto está grave? | Ao entrar em cada faixa e a cada 10 s abaixo de 25% | `flight.damage.alarmRepeatCriticalSec = 10` (0 = não repete) |
| QT-NOVA-4 | Sem motor, você dirige como? | A direção do modo em uso (câmera ou A/D) | `flight.autorot.steer = "CURRENT"` (`"KEYS"`) |
| QT-NOVA-5 | Sem motor, a aeronave procura onde pousar sozinha? | Sim, até você mexer na direção | `flight.autorot.autoTarget = "UNTIL_INPUT"` (`"ALWAYS"`, `"NEVER"`) |
| QT-NOVA-6 | Se o inimigo não tiver míssil portátil, o mod deve criar posições antiaéreas montadas? | Não (só as armas que o jogo já põe) | `airThreat.mountedFallback = false` (resposta "sim" = pedido novo) |
| QT-NOVA-7 | Dar ao inimigo um lançador de outra facção carregada (por exemplo da RHS)? | Não | `airThreat.crossFactionWeapons = false` |
| QT-NOVA-8 | Indicador de míssil | Seta na borda e "MÍSSIL!" piscando | `flight.flares.warnArrow = true`, `warnText = true` |
| QT-NOVA-9 | Sons do alerta | Bipe lento ao travar, rápido ao disparar | `flight.flares.lockBeepSec = 1.0`, `launchBeepSec = 0.25` |
| QT-NOVA-10 | Tecla do despistador | A primeira livre da P15 (vanilla, K, B, Z), de qualquer assento | `ARC_AerFlare` no `.conf` |
| QT-NOVA-11 | Despistadores: quantos e quanto demora | 1 toque = 1 carga; 3 cargas; 20 s por carga | `flight.flares.charges = 3`, `rechargeSec = 20`, `perPress = 1` |
| QT-NOVA-12 | O piloto automático solta despistador sozinho quando você está na porta? | Não | `flight.flares.autoFromAutopilot = false` |
| QT-NOVA-13 | Tipos de pedido de apoio | Infantaria e veículo; antiaéreo se houver | `mission.targetTypes = "INFANTRY,VEHICLE,ANTIAIR"` |
| QT-NOVA-14 | Fumaça do pedido: cor e onde | Vermelha, no alvo | `mission.smokeColor = "RED"`, `mission.smokeOn = "TARGET"` (`"SELF"`) |
| QT-NOVA-15 | Marcador da missão | Mapa + losango no HUD | `mission.hudMarker = true` |
| QT-NOVA-16 | Texto do pedido | Esquadrão, tipo, distância, direção, cor da fumaça; lembrete a cada 30 s | `mission.notifyDurationSec = 8`, `reminderSec = 30` |
| QT-NOVA-17 | Frequência | 90 s; primeiro 60 s depois de decolar armado | `mission.intervalSec = 90`, `firstDelaySec = 60`, `cooldownAfterEndSec = 30` |
| QT-NOVA-18 | Aviso de missão cumprida | "+750 PR · Missão cumprida", 4 s, quando o esquadrão confirma | `mission.notifyDone = true` |
| QT-NOVA-19 | Onde rearmar | Helipontos aliados, ponto de surgimento aliado e (com a loja) o das aeronaves; raio 25 m | `flight.rearm.radiusM = 25`, `rearm.useHelipads/useAlliedSpawn/useReqSpawn = true` |
| QT-NOVA-20 | Tempo de rearme | 10 s e 20 s em paralelo, barra de progresso | `flight.rearm.supplySec = 10`, `healthSec = 20`, `parallel = true` |
| QT-NOVA-21 | Custo do rearme | Grátis | `flight.rearm.cost = 0` |
| QT-NOVA-22 | Mostrar as áreas | Ícone no mapa sempre; aviso abaixo de 50% | `flight.rearm.mapIcons = true`, `notifyBelowHealth = 0.5`, `notifyRangeM = 1000` |

Não vão ao usuário: F7 (rearme automático; F9 reservada), E8 (sem aceitar; recusar pela roda), B1 (modelo), D16 (custo), C3 (modo da descida: prova).

### Chaves novas de `config.json` (padrões)

```
modules:   aaa=true, msn=true
logging:   aaa="", msn=""
flight.damage:  kineticScale=<S19>, explosiveScale=<S19>, collisionScale=1.0, instantKillDamage=<S19>,
                crashPassThroughMs=15, bandDamaged=0.5, bandCritical=0.25, powerDamaged=0.8, powerCritical=0.5,
                powerMode="AUTO", smoke=true, alarmRepeatCriticalSec=10, hudSegments=10, hudShowPercent=true, hudAllSeats=true
flight.autorot: mode="AUTO", minAglM=5, descentMs=10, forwardKmh=70, forceScale=0.3, lzSearchM=600,
                autoTarget="UNTIL_INPUT", steer="CURRENT", flareAglM=15, touchMaxVsMs=3, touchMaxHsMs=5,
                touchToleranceMs=8, crewExit=true
flight.flares:  enabled=true, charges=3, perPress=1, rechargeSec=20, windowSec=2, activeSec=2, successChance=0.85,
                decoyDistM=60, autoFromAutopilot=false, warnArrow=true, warnText=true, lockBeepSec=1.0, launchBeepSec=0.25
flight.rearm:   enabled=true, radiusM=25, maxSpeedMs=1, supplySec=10, healthSec=20, parallel=true, cost=0,
                enemyBlockM=100, useHelipads=true, useAlliedSpawn=true, useReqSpawn=true, mapIcons=true,
                notifyBelowHealth=0.5, notifyRangeM=1000
airThreat (AAA): maxActiveLow=1, maxActiveMedium=2, maxActiveHigh=3, lockSec=1.5, lockLostSec=2, lockRangeM=1500,
                maxTracked=2, crossFactionWeapons=false, mountedFallback=false, debugNearM=0, summarySec=60
mission (MSN, 5.1): intervalSec=90, firstDelaySec=60, cooldownAfterEndSec=30, expireSec=120, maxDurationSec=300,
                maxRangeM=2000, contactAgeSec=20, clearSec=30, contributeRangeM=800, contributeSec=20,
                markerSnapM=25, targetTypes="INFANTRY,VEHICLE,ANTIAIR", smokeColor="RED", smokeOn="TARGET",
                hudMarker=true, notifyDurationSec=8, reminderSec=30, notifyDone=true, summarySec=60
req (5.1):      mission=750
debugging:      airProbe=""   // "" | "s19..s24" (E0) | "engine_fail" | "damage30"
```

---

## 5. O que muda em `01-arquitetura.md` e `03-roteiro-de-fases.md`

### `01-arquitetura.md`

1. **§1 e diagrama:** módulos `..., SEQ, AAA, MSN`; no `AER`, "dano simplificado, descida controlada, despistadores e rearme (Fase 5)".
2. **§3 (pastas):** `Flight/ARC_AircraftState.c`, `ARC_AircraftDamage.c`, `ARC_HeliPower.c`, `ARC_Autorotation.c`, `ARC_Countermeasures.c`, `ARC_RearmService.c`, `ARC_AirProbe.c`; `UI/ARC_AircraftHud.c`, `ARC_AirMap.c`, `ARC_AlertSound.c`; `Air/ARC_AirThreatModule.c`, `ARC_MissileTracker.c`, `ARC_AirMissionModule.c` (5.1).
3. **§4.1, item 6:** o `HijackDamageHandling` com o código-modelo da A8 e o plano B na subclasse; frase final: "Fase 5 conferida: só este método; AER-08, AER-09 e AER-10 sem `modded`".
4. **§4.3 (ticks):** `AAA` 0,2 s com saída cedo; `MSN` 1,0 s; linha do `AER` acrescenta "Fase 5: caminho da aeronave entre as armas da 2.1 e o `AnyAssist`, a 2 Hz/5 Hz; por quadro só a malha da descida, a tecla do despistador e o desenho".
5. **§5.2:** ordem com `AAA`, `MSN`; dependências duras `AAA → ESC`, `MSN → ESC`; tabela RNF-05 da A11.
6. **§5.4 (`AER`):** alcance da `D-NOVA-4`; registro de aeronaves; escritor único da potência; `AnyAssist` com a descida; o `AER` não conhece `AAA`/`MSN`.
7. **§6 (serviços):** `ARC_DirectorModule.SetRoleQuota(owner, role, faction, max)` ao lado da porta do teto; `ARC_ContentCatalog` com `ANTIAIR`; `ARC_AerWeapons.HasMountedWeapons`.
8. **§7 (eventos):** os cinco da A9, com escritor único.
9. **§8.1:** camada 9410 (`ARC_AirMap`); `ARC_AircraftHud` em 9500; regra §1.4 da Fase 5 (barra sem efeito por golpe, sem texto de engano, fim de missão só por "sem ameaça", marcador arredondado e que não reage a morte).
10. **§10:** contexto `ARC_AircraftContext` e ação `ARC_AerFlare` (tecla da P15); linha nova no mapa por contexto ("Qualquer assento de aeronave, escaramuça"); nota "F9 continua reservada; a AER-10 é automática"; "Recusar pedido" na roda T (5.1), sem tecla.
11. **§13:** caminho da aeronave sem traçado; `AAA` com no máximo 3 antiaéreos e 2 projéteis a 5 Hz, decisão de engano por evento; `Perf` do `AER` com o caminho da aeronave; `costMs` no `Summary` de `AER`, `AAA`, `MSN`.

### `03-roteiro-de-fases.md`

1. **Tabela:** linha 5 → "Sabatina 8 feita; detalhada em `fase-5/` (ramo `fase-5`); quarta exceção (`D-NOVA-1`); E0 já, E1+ com a `fase-2-1/E1`"; linha nova **5.1** (AER-09; `fase-5-1/`, ramo `fase-5-1`).
2. **Regra do portão:** quarta exceção registrada, com os portões da A2.
3. **Seção "Fase 5", reescrita:** dano por interceptação no `HijackDamageHandling` (não "por `modded class` do gerenciador" genérico); alerta de míssil pelo disparo dos antiaéreos conhecidos (não "detecção de projéteis guiados próximos", que fica como plano B); Q2 respondida pela facção inimiga da partida; AER-10 automática e só aeronave; etapas E0–E7.
4. **Seção nova "Fase 5.1":** escopo, portões, etapas E1–E3; pagamento pelo `REQ` via `m_OnAirMissionChanged`.
5. **Ganchos para a Fase 6:** `m_OnAircraftBandChanged`, `m_OnAutorotationEnded`, `m_OnMissileWarning`, `m_OnAirMissionChanged`, `GetFlightSeconds()` (PRG-01: medalhas e estatísticas; ATM-02: rádio).

Também mudam, fora de `01` e `03`: `fase-2-1/E1-arbitro-e-base.md` (linha 0 `AUTOROTATE` e linha de cancelamento; ordem do `DoTick` com o passo da Fase 5); `GUIA-IMPLEMENTADOR.md` §2 (ramos `fase-5`, `fase-5-1`), §4 (fila: E0 da Fase 5 a qualquer momento; E1+ depois da `fase-2-1/E1`; 5.1 depois da `fase-5/E1` e da `fase-3/E1`; testes integrados com os portões da A2), §6.3 (presets `F5-*`, `F51-*`); `00` §10 e `GUIA` §8 (alcance da `D-NOVA-4`); `CLAUDE.md` (Fases 5 e 5.1, módulos `AAA` e `MSN`, item 6 da lista de entradas); `02` (as decisões, riscos e questões acima; Q2 com a leitura "por facção da partida").
