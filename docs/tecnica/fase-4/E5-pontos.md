# E5 — Pontos de requisição (ganhos)

> **Objetivo:** o jogador ganha pontos por abate, por setor tomado com ele presente, por setor tomado pelo esquadrão que ele comanda e por resgate. Abate nunca mostra nada na tela (§1.4). Setor e resgate mostram "+500 PR · Setor Morton". O saldo aparece no topo do F6.
> **Requisitos:** REQ-01 (critério de aceite: "matar um blindado dá 800 PR, e o saldo aparece no menu"; "tomar um setor presente dá 500 PR, com aviso"). Tarefas REQ-01-T1 a REQ-01-T6.
> **Decisões:** `D-41` (escala), `D-105`, `D-106`, `D-108`, `D-111`, `D-120`; `D-89` (crédito, da Fase 3). **Riscos:** `R-69` (economia), `R-80` (§1.4), `R-72` (Fase 3 ausente).
> **Depende de:**
> - E1 (carteira, `REQ`, `ARC_ShopProvider`);
> - E3 (evento de setor com as marcas);
> - E0, linhas S14(a) e S14(d) da tabela de decisão;
> - da Fase 3, `m_OnKillCredited` (portão duro), e `m_OnCharacterRevived` e `DOWNED_LATER` (moles: `fase-4/00` §3).
>
> **Ramo:** `fase-4`.
> **Saída:**
> ```
> [ARC][REQ] Earn reason=KILL class=ARMOR pts=800 total=1800 credit=DIRECT
> [ARC][REQ] Earn reason=SECTOR pts=500 total=2300 name=Morton
> [ARC][REQ] No pay: reason=friendly victim=<prefab>
> ```

---

## Padrões de gosto em uso

| Chave | Padrão | Questão |
|---|---|---|
| `req.killInfantry` | 100 | `QT-45` |
| `req.killCrew` | 100 | `QT-45` |
| `req.killLightVehicle` | 400 (inclui transporte) | `QT-45` |
| `req.killArmor` | 800 | `QT-45` |
| `req.killAir` | 1000 | `QT-45` |
| `req.sectorCapture`, `squadCapture`, `revive` | 500, 250, 150 (REQ-01 × 10, `D-106`) | `QT-45` |
| `req.notifyDurationSec` | 4 | `QT-43` |

A alternativa da `QT-45` ("× 10 em tudo": abates 1.000/4.000/8.000/10.000) é só trocar os números no `config.json`. Nenhuma lógica muda.

## Regras que valem nesta etapa

- **§1.4 (`D-111`, `R-80`):** abate não gera aviso, som nem número na tela. O pagamento por abate escreve só o log. Confira com `grep -rn "Notify" Economy/` depois de escrever: nenhuma chamada no caminho do abate.
- **Um escritor (`D-108`):** só a `ARC_Wallet` dispara `m_OnPointsChanged`. O `REQ` chama `wallet.Add`, nunca o evento.
- **Sem cópia de evento (`D-103`):** o `REQ` ouve `m_OnKillCredited`, `m_OnCharacterRevived` e `m_OnSectorOwnerChanged` como estão.
- **Sem pontos fora da escaramuça** (`D-105`): a carteira só existe com o core em `RUNNING`.
- **Desligável:**
  - `modules.req = false`: sem carteira, sem ganho, sem cabeçalho no F6;
  - sem `FRT`: sem ganho por setor;
  - sem `WND`: sem ganho por resgate (`[ARC][REQ] Revive earn off: no WND`, uma vez por partida).
- **Enforce:** sem ternário; `ref set<IEntity>` dos pagos inicializado e limpo no `OnSkirmishEnd`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Economy/ARC_RequisitionModule.c` | Ganhos, filtros, contadores, `Summary` (REQ-01-T1 a T6) |
| `Content/ARC_VehicleClass.c` | **Novo.** `ARC_EVehicleClass` e a classificação (REQ-01-T2; usada também na E6) |
| `Economy/ARC_ReqShopProvider.c` | **Novo.** Fornecedor só de cabeçalho nesta etapa (REQ-01-T6) |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## REQ-01-T1 — `Earn` e contadores

```
//! Único caminho de ganho. Aplica req.earnMultiplier e arredonda. label = texto do aviso (vazio = sem aviso).
protected void Earn(ARC_EPointsReason reason, int basePts, string logExtra, string label = "");
int GetEarnedThisSkirmish();         // soma dos ganhos (para a tela de resultado, E4)
```

`Earn`:
1. `pts = Math.Round(basePts × cfg.req.earnMultiplier)`. Com `pts <= 0`, sai. **Sabatina 9 (`D-146`):** multiplica também por `ARC_MatchRules.PointsMult()` (1,0 até a `fase-6/E2`; o `ARC_MatchRules` nasce na `fase-6/E1`, e até lá o fator é 1,0).
2. `m_Wallet.Add(pts, reason)`.
3. Soma a `m_iEarned` e ao contador por motivo.
4. Log `[ARC][REQ] Earn reason=<r> pts=<p> total=<t> <logExtra>`.
5. Com `label` não vazio, avisa: `ARC_Notify.Show(string.Format(ARC_Loc.T("req.earn"), pts, label), cfg.req.notifyDurationSec)`, que mostra "+500 PR · Setor Morton".

`ARC_EPointsReason.MISSION` existe, mas nada o usa (AER-09, Fase 5, `D-120`).

## REQ-01-T2 — Classe da vítima (`ARC_VehicleClass`)

`Content/ARC_VehicleClass.c` (sem estado; cache estático por prefab):

```
enum ARC_EVehicleClass { UNKNOWN, LIGHT, TRANSPORT, ARMOR, HELI_TRANSPORT, HELI_ARMED }

class ARC_VehicleClass
{
    static ARC_EVehicleClass OfPrefab(ResourceName prefab, array<EEditableEntityLabel> labels);   // pelo catálogo
    static ARC_EVehicleClass OfEntity(IEntity vehicle);    // prefab da entidade → cache → OfPrefab; senão, pelos componentes
    static void ClearCache();
}
```

**Regra**, na ordem; a S14(a) confirma ou ajusta e o registro diz qual ficou:

1. **Aeronave.** Rótulo `VEHICLE_HELICOPTER`, ou componente `VehicleHelicopterSimulation`. Fica `HELI_ARMED` se a aeronave tem arma operada do assento do piloto ou do copiloto (`TurretControllerComponent`, ou arma no compartimento do piloto, pela S14(a)). Fica `HELI_TRANSPORT` se só tem metralhadoras de porta (`ARC_SeatSwitcher.GetDoorGuns`) ou nenhuma arma.
2. **Blindado.** Rótulo `VEHICLE_APC`, ou outro rótulo blindado que a S14(a) achar. Antes de escrever, confira os nomes com `python tools/vanilla.py enum EEditableEntityLabel VEHICLE_` e `TRAIT_`.
3. **Transporte.** `ARC_ContentRules.IsTransport(prefab, labels)` (`Content/ARC_ContentRules.c:105`).
4. **Leve.** O resto com rótulo `VEHICLE_CAR` ou `VEHICLE_TRUCK`.
5. **`UNKNOWN`.** O que sobra: não paga e não aparece na loja. Log DEBUG `[ARC][REQ] Vehicle class unknown prefab=<p>`.

**Pagamento por classe:**

| Classe | Paga |
|---|---|
| `LIGHT`, `TRANSPORT` | `killLightVehicle` |
| `ARMOR` | `killArmor` |
| `HELI_TRANSPORT`, `HELI_ARMED` | `killAir` |

## REQ-01-T3 — Pagamento por abate

O `REQ` assina `events.m_OnKillCredited` no `OnSkirmishStart` e remove no `OnSkirmishEnd`.

`OnKillCredited(IEntity victim, int reason, float factor)`:

1. **Filtros**, cada um com `No pay: reason=<motivo> victim=<prefab>` (DEBUG):
   - `paid`: a vítima já está em `m_PaidVictims`;
   - `bought`: a vítima está no conjunto de veículos comprados (`m_BoughtVehicles`, preenchido na E6; vazio até lá);
   - `friendly`: a facção da vítima não é hostil à do jogador. Personagem: `FactionAffiliationComponent` do corpo. Veículo: o do veículo; sem facção, a do último ocupante que o `ARC_KillCredit` viu. Sem nenhuma, não paga, com `reason=no_faction`;
   - `no_class`: veículo `UNKNOWN`.
2. **Classe:**
   - personagem dentro de veículo **no momento do evento** (`CompartmentAccessComponent.GetVehicleIn(victim)`, S14(d)) paga `killCrew`; fora, `killInfantry`. Se a S14(d) mostrou que o evento chega já fora do veículo, tudo paga `killInfantry`, que dá o mesmo valor na escala da `D-106`;
   - veículo paga pela tabela da T2.
3. **Base × fator.** `basePts × factor`. O `FIRE_SUPPORT` traz o fator do ART; o `DIRECT` e o `DOWNED_LATER`, 1,0.
4. `Earn(KILL, pts, "class=<c> credit=<reason>")`, **sem `label`** (§1.4).
5. Põe a vítima em `m_PaidVictims`.

Veículo com tripulantes: o veículo e cada tripulante chegam como eventos separados do `ARC_KillCredit`, e cada um paga (`D-106`).

**Abate do esquadrão comandado não paga.** O `ARC_KillCredit` só credita o que o jogador fez (`fase-3/E1`, CORE-T16), e o `REQ` não acrescenta nada.

## REQ-01-T4 — Pagamento por setor

O `REQ` assina `m_OnSectorOwnerChanged`. Em `OnSectorChanged(index, old, new, flags)`:

1. Sai se `new` não é a facção do jogador.
2. Sai, com `No pay: reason=counter idx=<i>`, se `flags & COUNTER_OFFENSIVE`.
3. Com `flags & PLAYER_PRESENT`: `Earn(SECTOR, req.sectorCapture, "name=<n>", nome)`. O aviso sai como "+500 PR · Setor Morton" (chave `req.label_sector`).
4. Senão, com `flags & LED_SQUAD_PRESENT`: `Earn(SQUAD_SECTOR, req.squadCapture, "name=<n>", nome)` (`req.label_squad_sector`: "Setor Morton (esquadrão)").
5. Sem marca nenhuma: não paga (DEBUG `No pay: reason=absent idx=<i>`).

`PROBE` paga como qualquer outra captura. É a forma de ver o aviso no preset `F4-captura` (E3), onde o jogador está perto do setor, mas não dentro: para pagar, o preset precisa de `PLAYER_PRESENT`. Por isso, na sonda `capture` do `FRT`, marque `PLAYER_PRESENT` se o jogador está no setor **ou** a até 300 m dele, só com `PROBE`, e registre isso.

**Ordem dos avisos.** O `FRT` avisa a captura (E4) e o `REQ` avisa o ganho, no mesmo tick. O `ARC_Notify` mostra os dois em sequência, como já faz com mensagens próximas. Se o primeiro sumir antes da hora, registre e junte os dois numa linha (`frt.captured` + `req.earn`) no `FRT`, lendo o valor do `REQ`.

## REQ-01-T5 — Pagamento por resgate (dependência mole)

Com o `WND` ligado e o evento presente, o `REQ` assina `m_OnCharacterRevived`. Em `OnRevived(revived, reviver)`:
- paga só se `reviver` é o corpo atual do jogador e `revived` é aliado;
- `Earn(REVIVE, req.revive, "victim=<prefab>", ARC_Loc.T("req.label_revive"))`, que mostra "+150 PR · Resgate".

Sem o `WND` (`ARC_WoundModule.Get()` nulo): uma linha por partida, `Revive earn off: no WND`, e nada mais.

## REQ-01-T6 — Saldo no F6, `Summary` e preset

**Fornecedor só de cabeçalho** (`Economy/ARC_ReqShopProvider.c`, herda `ARC_ShopProvider`):
- `GetName()` = `"REQ"`;
- `ProvidesItems()` = `false` nesta etapa;
- `GetHeader()` = `string.Format(ARC_Loc.T("req.points_header"), FormatPoints(wallet.Get()))`, que mostra "Pontos: 1.600". O separador de milhar vem de `ARC_Loc`: ponto em pt_br, vírgula em en (ajudante `ARC_Loc.FormatInt`, novo, se não existir).

O `REQ` registra o fornecedor no `OnSkirmishStart` (`ARC_ShopModule.SetProvider(m_Provider)`) e o tira no `OnSkirmishEnd` e no `Shutdown` (`SetProvider(null)`). Com o F6 aberto, o cabeçalho se atualiza a cada `m_OnPointsChanged`: o `REQ` chama `ARC_ShopModule.RequestRefresh()`, método estático novo que só marca para o próximo quadro.

Nesta etapa, a lista do F6 continua a fixa de 42 veículos, de graça; só o cabeçalho é novo. A E6 troca a lista. **Testes de ouro 2, 11 e 12 nos contextos (a) e (b)** (RNF-07): o cabeçalho não pode mexer na seleção nem nas teclas.

**`Summary`** (formato da E1):
```
[ARC][REQ] Summary t=<s>s total=<saldo> earned=<n> spent=<n> purchases=<n> refused=<n> kills=<n> sectors=<n> revives=<n> costMs=<ms>
```

**Preset `tools/testes/F4-carteira/`** (servirá à E6; nasce aqui):
- `config.patch.json`: `{"req": {"startPoints": 20000}}`;
- `LEIA.txt`: "Começa com 20.000 PR para comprar de tudo numa sessão curta. Confira `Wallet reset start=20000`."

## 3. API usada

| Chamada | Fonte |
|---|---|
| `FactionAffiliationComponent.GetAffiliatedFaction`, `Faction.IsFactionEnemy` | apêndice A (facções); `Director/` já usa |
| `CompartmentAccessComponent.GetVehicleIn` | `Flight/ARC_FlightModule.c:183` |
| `EntityPrefabData.GetPrefabName` (prefab de uma entidade) | apêndice A; `Flight/ARC_HeliSession.PrefabName` |
| `SCR_EditableEntityComponent` / rótulos do catálogo | `Content/ARC_ContentCatalog.c` (como já lê os rótulos) |

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `req.earn` | +%1 PR · %2 | +%1 RP · %2 |
| `req.label_sector` | Setor %1 | Sector %1 |
| `req.label_squad_sector` | Setor %1 (esquadrão) | Sector %1 (squad) |
| `req.label_revive` | Resgate | Revive |

(`req.points_header` nasceu na E1.)

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Blindado dá 800 (REQ-01) | `Earn reason=KILL class=ARMOR pts=800` | sessão livre com antitanque, ou kit AT (E6) |
| Saldo no menu (REQ-01) | o cabeçalho do F6 mostra o `total=` da última `Earn` | sessão livre |
| Setor presente dá 500 com aviso (REQ-01) | `Captured ... flags=PLAYER_PRESENT` seguido de `Earn reason=SECTOR pts=500`; o aviso na tela | preset `F4-captura`; sessão livre |
| §1.4 | nenhum aviso com `req.earn` logo depois de `Earn reason=KILL` (no log de notificações em DEBUG) | `logging.hud = DEBUG`, se o `ARC_Notify` registra; senão, nota do usuário |
| Filtros | `No pay: reason=friendly` em fogo amigo; `reason=counter` na contraofensiva | sessão livre; preset `F4-vitoria` |
| Tripulante (S14(d)) | `Earn reason=KILL class=CREW` depois de destruir um veículo ocupado | sessão livre |
| Resgate | `Earn reason=REVIVE pts=150` (com a Fase 3); ou `Revive earn off: no WND` | sessão livre |
| Escala | os `pts=` batem com `req.*` × `earnMultiplier` | `grep "Earn reason"` |
| Loja herdada intacta | testes de ouro 2, 11 e 12 em (a) e (b) | registro |
| RNF-05 | `RNF05-sem-req`: nenhuma `Earn`, F6 sem cabeçalho, nenhuma exceção | `fumaca.sh RNF05-sem-req 120` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E5 (pontos)
O que mudou: você ganha pontos de requisição (PR). Abates pagam em silêncio (nada aparece na tela;
  o saldo só se vê no F6). Tomar um setor estando lá dá +500 com aviso; seu esquadrão tomar um setor
  dá +250; resgatar um aliado caído dá +150. O F6 mostra "Pontos: N" no topo (a loja ainda é a de
  sempre; a de requisição vem na próxima etapa).
Experimente à vontade: lute 20 min, destrua um veículo, tome um setor com seu esquadrão, resgate
  alguém; abra o F6 de vez em quando.
Padrões em uso: abates 100 / 400 / 800 / 1.000 (req.kill*); setor 500, esquadrão 250, resgate 150.
O que o agente vai ler: "Earn reason=... pts=... total=..."; "No pay: reason=..."; o Summary do REQ.
```

## Registro de implementação

*(vazio — preencher ao concluir: regra de classe final e prefabs desconhecidos; se o tripulante chega dentro do veículo no evento; como os dois avisos (captura e ganho) apareceram; quadro de evidências marcado)*
