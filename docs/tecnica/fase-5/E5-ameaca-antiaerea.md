# E5 — Ameaça antiaérea do inimigo (AER-08, lado inimigo)

> **Objetivo:** o inimigo passa a ter soldados antiaéreos dentro dos esquadrões que o diretor já cria (sem IA nova). O módulo `AAA` simula o travamento sobre a aeronave do jogador, percebe o disparo real do lançador e segue os mísseis até o fim, publicando tudo pelo evento `m_OnMissileWarning`. Esta etapa não mostra nada ao jogador: o alerta e os despistadores são da E6.
> **Requisitos:** AER-08 (critérios do lado inimigo), Q2 da especificação, RNF-06. Tarefas AER-08-T1 a AER-08-T6.
> **Decisões:** `D-34`, `D-123`, `D-124`, `D-130`, `D-133`, `D-138`. **Riscos:** `R-92`, `R-93`, `R-94`. **Questão:** `QT-56`.
> **Depende de:** E1; E0 linhas S21 (Q2 por facção) e S22 (a IA atira? o disparo entrega o projétil?). **Com a Q2 em 0 lançadores** na facção inimiga, a etapa entra igual (conteúdo, cota, `Warn`) e a parte de míssil fica registrada como "sem atirador" (`R-92`).
> **Ramo:** `fase-5`.
> **Saída:**
> ```
> [ARC][AAA] Content faction=<f> manpads=<n> roleAA=<n> mode=ROLE_PREFAB|INVENTORY|NONE
> [ARC][AAA] AA soldier ready squad=<id> char=<prefab> launcher=<prefab>
> [ARC][AAA] Lock vehicle=<id> shooter=<squad> dist=<m>
> [ARC][AAA] Lock lost vehicle=<id> shooter=<squad>
> [ARC][AAA] Launch vehicle=<id> shooter=<squad> dist=<m> projectile=<id> tracked=<n>/<max>
> [ARC][AAA] Missile end projectile=<id> result=HIT|DEFEATED|LOST sec=<s>
> [ARC][AAA] Summary t=<s> active=<n> quota=<n> locks=<n> launches=<n> defeated=<n> hits=<n> costMs=<ms>
> ```

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-56` | Sem lançador de outra facção; sem posições montadas criadas pelo mod | `airThreat.crossFactionWeapons = false`, `airThreat.mountedFallback = false` |

## Regras que valem nesta etapa

- **Teto sem exceção (`D-34`).** O `AAA` nunca cria IA: pede uma cota de função ao diretor, que troca uma vaga de fuzileiro de um esquadrão que já ia nascer. O tamanho do esquadrão não muda.
- **O mod nunca cria míssil em nome da IA** (`D-130`). O míssil é o projétil real do lançador.
- **Só a aeronave do jogador** (registrada na E1). A aeronave de apoio da 4.1 não é alvo do travamento simulado (a IA vanilla pode atirar nela; o mod não segue).
- **Só na escaramuça** (`D-124`). Com `modules.aer = false`, o `AAA` ainda põe os antiaéreos (eles atiram pelo vanilla), sem travamento nem alerta: log uma vez `No aircraft side: AER absent`.
- **O `AAA` lê o `AER` por métodos estáticos de leitura** (`ARC_FlightModule.GetPlayerAircraft`, `ARC_AircraftRegistry`), nunca o contrário.
- **5 Hz** para travamento e mísseis (acumulador dentro do tick de 0,2 s). Nenhum `TraceMove` por míssil.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Air/ARC_AirThreatModule.c` | Conteúdo, cota, travamento, disparo, fim, `Summary` (AER-08-T1 a T6) |
| `Air/ARC_MissileTracker.c` | Projéteis seguidos, tempo até o impacto, fim (AER-08-T4) |
| `Content/ARC_ContentCatalog.c` | Classificação `ANTIAIR` (prefab de função e lançador); vaga trocada na composição pela cota (AER-08-T1, T2) |
| `Content/ARC_ContentRules.c` | Regras de reconhecimento de lançador antiaéreo e de função antiaérea (as da S21) |
| `Director/ARC_DirectorModule.c` | Composição consulta `RoleQuota(ANTIAIR, faction)` (já preparado na E1) e entrega o lançador depois do nascimento quando o modo é `INVENTORY` |
| `Flight/ARC_FlightModule.c` | `static bool GetPlayerAircraft(out IEntity vehicle, out bool armed, out bool airborne)` (leitura) |
| `tools/testes/F5-antiaereo/` | **Novo** preset (AER-08-T6) |

## 2. Tarefas

## AER-08-T1 — Conteúdo antiaéreo da facção inimiga (Q2)

No `OnSkirmishStart`, para a facção inimiga da partida, pelo `ARC_ContentCatalog` (as regras da S21, nunca GUID de memória):

- `manpads`: prefabs de lançador portátil antiaéreo (arma com projétil guiado de `BaseMissileGuidanceComponent` e alvo aéreo, como a S21 os reconheceu);
- `roleAA`: prefabs de personagem cuja carga já traz um desses lançadores.

Modo:
- `ROLE_PREFAB`: há `roleAA` → a vaga usa esse personagem;
- `INVENTORY`: há `manpads` e não há `roleAA` → a vaga usa o fuzileiro, e o diretor põe o lançador no inventário dele depois do nascimento (molde vanilla de dar item, citado no registro);
- `NONE`: nenhum → `Warn` `[ARC][AAA] Content faction=<f> manpads=0: only mounted weapons the game already places` e a cota fica 0.

`crossFactionWeapons = true` (só se o usuário mudar a `QT-56`): procurar `manpads` nas outras facções carregadas, usar o primeiro, log `cross-faction launcher=<prefab> from=<faction>`.
`mountedFallback = true`: só registra `Warn ... mounted positions are a new request (QT-56)`; nada é criado nesta fase.

Log `Content` em **toda** partida (é a resposta viva da Q2).

## AER-08-T2 — Cota e soldado antiaéreo

- `SetRoleQuota("AAA", ANTIAIR, enemyFaction, maxActive)` no início, com `maxActiveLow/Medium/High` (1/2/3) pela intensidade; `0` no modo `NONE` e no `Shutdown`.
- **Composição** (`ARC_ContentCatalog.BuildSquadComposition`): se `RoleQuota(ANTIAIR, faction)` menos os antiaéreos **ativos** for > 0, a primeira vaga de fuzileiro do esquadrão vira `ANTIAIR` (modo `ROLE_PREFAB` ou `INVENTORY`). Uma vaga por esquadrão, no máximo.
- **Ativos** = membros `ANTIAIR` vivos e não incapacitados (`ARC_Util.IsActive`, Fase 3; sem ela, `IsAlive`, log DEBUG uma vez). Reposição natural: quando um morre, o próximo esquadrão que nascer pode trazer outro.
- O `AAA` guarda, por soldado: esquadrão, personagem, arma(s) antiaérea(s); log `AA soldier ready`.
- Sempre presente (não depende de o jogador ter embarcado): o inimigo tem antiaéreo desde o início.

## AER-08-T3 — Travamento simulado (5 Hz)

Para a aeronave do jogador (`GetPlayerAircraft`; só com `airborne`) e cada soldado antiaéreo ativo:

1. distância ≤ `lockRangeM` (1.500 m; a E5 sobe para a distância de disparo medida na S22, se maior, `D-138`);
2. o soldado (ou o grupo dele) percebe a aeronave: pela percepção da IA (o serviço de visibilidade do core, `ARC_Visibility`, ou a lista de alvos do grupo vanilla; a mesma leitura que o `BHV` já usa, citada no registro);
3. condição contínua por `lockSec` (1,5 s) → `LOCK`: `m_OnMissileWarning(vehicle, LOCK, posDoAtirador)`; log `Lock`;
4. condição falsa por `lockLostSec` (2 s) → `LOCK_LOST`; log `Lock lost`.

Um travamento por atirador; vários atiradores geram vários `LOCK` (a E6 mostra o mais perto).

## AER-08-T4 — Disparo e mísseis seguidos

- **Disparo**: ao marcar o soldado (T2), assinar `GetOnWeaponFired` do gerenciador de armas dele (molde e assinatura da S22). No disparo de uma arma `manpads` com a aeronave do jogador a até `lockRangeM × 1,5`: o projétil (como a S22 o entregou) entra no `ARC_MissileTracker` se houver vaga (`maxTracked` = 2); `m_OnMissileWarning(vehicle, LAUNCH, posDoAtirador)`; log `Launch`.
- **Plano B da entrega do projétil** (só se a S22 disser que o evento não entrega): com um `LOCK` ativo do mesmo atirador, varrer uma esfera de 30 m em volta dele por 0,5 s procurando um projétil novo com `MissileMoveComponent`. Nunca sem `LOCK`. Com `scanUnknown = true`, a varredura vale para qualquer projétil guiado a até `scanRadiusM` da aeronave (só depuração).
- **`ARC_MissileTracker`**, por projétil a 5 Hz: posição, velocidade (`ProjectileMoveComponent`/`MissileMoveComponent.GetVelocity`), distância à aeronave e **tempo até o impacto** = distância / velocidade de aproximação (∞ se afastando). Métodos de leitura: `Count()`, `NearestTimeToImpact(vehicle)`, `ForEach`.
- **Fim**:
  - `HIT`: a aeronave recebeu dano com `damageSource` igual ao projétil (o `ARC_AircraftDamage` publica o último `damageSource` por leitura estática), ou o projétil sumiu a menos de 15 m da aeronave;
  - `DEFEATED`: marcado pela E6;
  - `LOST`: sumiu longe, ou passou de 20 s.
  Cada fim: `m_OnMissileWarning(vehicle, HIT|DEFEATED|LOST, pos)`; log `Missile end`.

## AER-08-T5 — Planos B e C da IA que não atira

Pelo resultado da S22 (`R-93`):
- **A IA atira** (padrão): nada a fazer.
- **Plano B** (a IA vê e não atira): com um `LOCK` ativo há mais de 5 s, o `AAA` aponta a aeronave como alvo do grupo do atirador pelo caminho vanilla de designar alvo (achado na S22 e citado). Nada mais: quem dispara é a IA.
- **Plano C** (nem assim): nada; `Warn` uma vez por partida `AA AI does not fire (S22)`. O travamento continua (a E6 mostra o bipe de travamento), sem disparo.

## AER-08-T6 — `Summary`, custo e preset

- `[ARC][AAA] Summary` a cada `summarySec` (60 s), com `costMs` (média do tick).
- Orçamento: `costMs` ≤ 0,05 ms por tick (medido na E7).
- `debugNearM > 0` (só depuração): a vaga `ANTIAIR` só é dada a esquadrões que nascem a até `debugNearM` do jogador, para o alerta aparecer numa sessão curta; a cada 5 s, log DEBUG da distância de cada antiaéreo ativo. Nenhum soldado a mais (a vaga continua sendo de fuzileiro).
- **Preset `tools/testes/F5-antiaereo/`**: `config.patch.json` com `{"logging": {"aaa": "DEBUG", "aer": "DEBUG"}, "airThreat": {"debugNearM": 600, "lockSec": 0.5}}`; `settings.patch.json` com `{"lastSetup": {"intensity": 2}}`; `LEIA.txt`: "voe um helicóptero na frente por 15 min, a 100–300 m de altura".

## 3. API usada

| Chamada | Fonte |
|---|---|
| `BaseMissileGuidanceComponent`, `MissileMoveComponent`, `ProjectileMoveComponent.GetVelocity` | **[doc online]**; S21, S22 |
| `GetOnWeaponFired` (gerenciador de armas do personagem) | **[doc online]**; S22; `python tools/vanilla.py grep "GetOnWeaponFired" --limit 10` |
| Dar item ao inventário | vanilla citado (`python tools/vanilla.py grep "TrySpawnPrefabToStorage\|InsertItem" --limit 10`) |
| Percepção da IA | `ARC_Visibility` (core) ou a leitura que o `BHV` usa |
| `ARC_DirectorModule.SetRoleQuota`, `RoleQuota` | E1 |

## 4. Chaves de texto

Nenhuma (esta etapa não mostra nada).

## 5. Critério → evidência no log

| Critério (AER-08, inimigo) | Evidência | Como conferir |
|---|---|---|
| Q2 respondida em cada partida | `[ARC][AAA] Content faction=<f> manpads=<n> roleAA=<n> mode=<m>` | `grep "AAA\] Content"` |
| Sem IA nova | contagem do diretor igual com e sem `AAA`; `Role quota` e `AA soldier ready` | `bash tools/log.sh` (seção ESC) |
| Travamento | `Lock` e `Lock lost` com distâncias ≤ `lockRangeM` | preset `F5-antiaereo` |
| Disparo real | `Launch ... projectile=<id>` | idem; `R-92`/`R-93` se 0 |
| Fim de cada míssil | `Missile end result=HIT|LOST` (e `DEFEATED` depois da E6) | `grep "Missile end"` |
| Desligável | `RNF05-sem-aaa`: nenhuma linha `[ARC][AAA]` além do `Module disabled` | `bash tools/fumaca.sh RNF05-sem-aaa 120` |
| Custo | `Summary ... costMs=` ≤ 0,05 | `bash tools/log.sh` |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E5 (ameaça antiaérea do inimigo)
O que mudou: alguns soldados inimigos agora carregam lançador antiaéreo (sem soldado a mais: eles entram no
  lugar de um fuzileiro). Você ainda não vê aviso nenhum; o mod só registra quando eles travam e disparam.
  O aviso e os despistadores chegam na próxima entrega.
Experimente à vontade: voe na frente a 100–300 m de altura por uns 15 min (preset F5-antiaereo).
Padrões em uso: nada de lançador de outra facção nem posição montada criada pelo mod (QT-56,
  airThreat.crossFactionWeapons / mountedFallback).
O que o agente vai ler: "[ARC][AAA] Content", "Lock", "Launch", "Missile end", "Summary".
```

## Registro de implementação

*(vazio — preencher ao concluir: resposta da Q2 por facção e mapa; modo usado; molde vanilla de dar item; leitura de percepção usada; caminho do projétil (evento ou plano B); plano da IA (A, B ou C); `lockRangeM` final; quadro de evidências marcado)*
