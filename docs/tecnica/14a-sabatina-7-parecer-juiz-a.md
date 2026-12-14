> **Anexo da sabatina 7** ([`14-sabatina-7-2026-12-14.md`](14-sabatina-7-2026-12-14.md)). Parecer original do juiz, guardado para o implementador consultar as fontes de API e as linhas de código citadas. **Onde este parecer e o relatório divergirem, vale o relatório.** Os marcadores `D-NOVA-n`, `R-NOVO-n` e `QT-NOVA-n` daqui são provisórios: a tabela de correspondência está no relatório, seção 6.

# Sabatina 7 — Parecer do Juiz A (viabilidade na engine)

Data: 14/12/2026. Ramo lido: `fase-4` (código igual ao `fase-3`). Pauta: `docs/tecnica/13-pauta-sabatina-7-fase-4.md`.

## Fontes e convenções

- **[doc online]** = visto na documentação oficial online (`community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/...`), **versão do jogo não informada na página**. Toda linha marcada assim está com **versão a confirmar**, nesta ordem: `python tools/vanilla.py find|class|grep`, doc local (`D1`, sempre `grep | head`), compilador (`tools/compilar.ps1`). Se o compilador recusar, a linha vai para a §11 do apêndice A.
- **[apêndice §n]** = já está em `apendice-a-api-verificada.md`.
- **[mod arquivo:linha]** = já compila no mod (caminho relativo a `ArcadeSkirmish/scripts/Game/ARC/`).
- Nenhum nome foi inventado. Onde não achei, digo e proponho a prova. O índice vanilla não existe neste ambiente: toda conferência de fonte vanilla vira um passo `vanilla.py` da E0.

Páginas usadas: [`ProjectileMoveComponent`](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceProjectileMoveComponent.html) e [membros](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceProjectileMoveComponent-members.html); [`BaseTriggerComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseTriggerComponent-members.html); [`SCR_MapMarkerManagerComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__MapMarkerManagerComponent-members.html); [`MapEntity` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceMapEntity-members.html); [`MapItem` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceMapItem-members.html); [`MapDescriptorComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceMapDescriptorComponent-members.html); [`SCR_InventoryStorageManagerComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceSCR__InventoryStorageManagerComponent-members.html); [`AIHelicopterMovementComponent` (membros)](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceAIHelicopterMovementComponent-members.html); lista de classes ([annotated](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/annotated.html)).

## Achados que mudam o quadro (ler primeiro)

1. **A granada da S5 não caiu porque o script criou o item de inventário, não o projétil.** O `DebugSimulatedShell` cria `m_sShellPrefab` (`Support/ARC_FireSupportModule.c:1097-1110`), que vem de `GetAmmoResourceName(HIGH_EXPLOSIVE)` (`:375`): é a granada que a IA **pega na caixa** (apêndice §16), um item de inventário (carregador). Um item no mundo não tem movimento de projétil ligado. O caminho da engine para um projétil voar é `ProjectileMoveComponent.Launch(vector direction, vector parentVelocity, float initSpeedCoef, IEntity projectileEntity, IEntity gunner, IEntity parentEntity, IEntity lockedTarget, IEntity weaponComponent)` [doc online], sobre o **prefab do projétil**, não do item. E há um segundo caminho que dispensa o voo: `BaseTriggerComponent.OnUserTriggerOverrideInstigator(notnull IEntity owner, Instigator instigator)` [doc online] detona a ogiva no lugar, com o instigador escolhido (crédito do abate ao jogador). **A barragem da SEQ-02 é viável sem IA e sem o time do ART.** Ver H4.
2. **Marcadores do mapa vanilla não pintam área.** `SCR_MapMarkerManagerComponent` só tem marcadores de ponto (`InsertStaticMarkerByType(type, worldX, worldY, isLocal, ...)`, `InsertDynamicMarker`) [doc online]. O desenho de setores fica no `CanvasWidget` próprio, o padrão já provado do `ARC_FireSupportMap` (`Support/ARC_FireSupportMap.c:188-221`, `:248-295`). Ver C1.
3. **O desenho de 450 setores por quadro é barato se a projeção for afim.** Hoje cada vértice chama `SCR_MapEntity.WorldToScreen` (`Support/ARC_FireSupportMap.c:299-327`). Para a grade, bastam **3 chamadas por quadro** (origem, origem + 1 célula em x, origem + 1 célula em z): o resto é soma de vetores. Com as faixas de mesmo dono fundidas por linha, são ~50–80 polígonos, não 450.
4. **As localidades nomeadas existem no mapa como `MapItem`.** `MapEntity.GetInsideCircle(out notnull array<MapItem> outItems, vector origin, float range)` e `GetByType(out array<MapItem>, int type)`; cada `MapItem` tem `GetDisplayName()`, `GetPos()` e `GetBaseType()` [doc online]. Dá para **nomear** os setores da grade (B1, opção a) sem mudar a grade.
5. **O piloto de IA de helicóptero não está descartado pela engine.** A lista de classes tem `AIHelicopterMovementComponent` [doc online] (só membros herdados de `AIBaseMovementComponent`; nenhuma descrição). Não prova que a IA voe no 1.9, mas pede uma prova barata na E0 antes de qualquer escolha. A regra "piloto de IA proibido" (`D-16`, `D-34`) foi escrita para o piloto automático do `AER` (`fase-2/E5:63`), não para um apoio da SEQ. Ver H9 e J7.
6. **A troca com o corpo antigo vivo já acontece hoje, só não foi medida.** Todo início e todo recomeço da escaramuça possuem um corpo novo com o corpo de preparação (ou o atual) ainda vivo (`Core/ARC_Core.c:323-405`), pelo `REQUEST_SPAWN`. O que falta provar não é a posse, é **o corpo antigo voltar a ser IA ativa**. O `LogPreviousBody` já registra `alive` e `aiActive` (`Player/ARC_PossessionService.c:81-93`). O plano é chamar sempre `ActivateAI()` e `AddAIEntityToGroup` no corpo antigo depois da posse, qualquer que seja o método (o `SET_CONTROLLED` já faz a primeira parte, `:130-136`).
7. **Os kits de atirador de precisão e sapador já têm rótulo no código.** `ARC_ContentRules.ClassifyCharacter` lê `ROLE_SHARPSHOOTER` (para excluir, `Content/ARC_ContentRules.c:71`) e `ROLE_SAPPER` (para "outros", `:83-86`). Basta uma lista de kits separada da lista de esquadrões, sem mexer na composição da `D-06`. Os "loadouts" do Conflict são, eles mesmos, prefabs de personagem (`SCR_BasePlayerLoadout`, `SCR_ArsenalPlayerLoadout` existem [doc online]): o prefab da função **é** o kit.
8. **Já existe registro de veículo abandonado na limpeza** (`ARC_Cleanup.RegisterAbandoned`, `Director/ARC_Cleanup.c:33`). Os veículos comprados entram nele (F11) sem código novo de limpeza.

---

## A. Escopo e processo

### A1 — Tamanho da fase

**Veredito: 🔧 uma fase, com as duas peças de helicóptero numa etapa final com portão próprio.** Não dividir em 4/4.1 por número de requisitos: FRT, REQ, TRC-02 e SEQ (menos o helicóptero) usam só serviços que já existem (grade, posição, posse, roda, mapa do ART, catálogo). O risco alto real é **um só**: aeronave sem o jogador no assento do piloto, que aparece em dois lugares (helicóptero de apoio da SEQ-02 e critério de aceite da TRC-02). Ele depende do atuador `PHYSICS` do piloto automático, que só a `fase-2/E0` prova (`D-45`, `D-70`, a E0 ainda não foi jogada). A barragem deixou de ser risco alto (achado 1).

Proposta: etapas E0–E7 e E9 sem dependência da Fase 2; **E8 (helicóptero de apoio e saída do piloto no ar) só depois da `fase-2/E0` decidir o atuador** (`D-NOVA-1`). Sem a E8, a SEQ-02 tem 3 apoios e a TRC-02 recusa a troca com o jogador pilotando no ar (plano B da J7). Nada da arquitetura muda quando a E8 entra.

### A2 — Terceira exceção ao portão

**Veredito: ✅ molde da `D-86`.** Do ponto de vista técnico, a única coisa que muda é a ordem dos ramos: `fase-4` criado do `fase-3`. Atenção: o `fase-3` não tem código; se o implementador começar a Fase 4 antes da `fase-3/E1`, a REQ-01 não tem o que escutar (A3).

### A3 — Código da Fase 3 que não existe

**Veredito: 🔧 (c) com um piso de (a).** A Fase 4 não copia eventos da Fase 3 (dois produtores de abate seria o `R-46` de novo). Regra:
- **E1–E4 da Fase 4** (base, captura, mapa, vitória, troca voluntária) não dependem da Fase 3.
- **E5 (REQ-01) só começa depois da `fase-3/E1`** (`ARC_KillCredit`, `m_OnKillCredited`, `m_OnCharacterRevived`, `ARC_Util.IsActive`). Sem ela não existe fonte de abate (achado 1 da sabatina 6: `NotifyEntityDestroyed` sem chamador, `Core/ARC_Runtime.c:51-55`).
- **E7** usa `MRK.Mark(..., SUPPORT)` e `WND.RefillKit` só se existirem (teste do getter do core, RNF-05); sem `MRK`, o drone usa o próprio desenho (H2, plano c); sem `WND`, a caixa só dá munição.

### A4 — Ordem das etapas

**Veredito: 🔧 a TRC-02 sobe para logo depois da base**, porque é pedida pelo usuário, não depende de nada novo e tem prova própria (J2). Ordem proposta no fim deste parecer.

### A5 — Módulos

**Veredito: ✅ `FRT` (1 s), `REQ` (0,5 s), `SEQ` (0,25 s)**, registrados depois do `BHV`. Dependências duras:
- `FRT` → `ESC` (conta presença pelos esquadrões do diretor).
- `REQ`: **nenhuma dura**. Sem `ESC`, a categoria "esquadrão de reforço" some e a restrição "inimigo a 100 m" vira "sem inimigo conhecido" (nenhum esquadrão do diretor); sem `FRT`, "setor aliado" usa a grade estática.
- `SEQ`: nenhuma dura. Sem `REQ`, só a sequência e os apoios guardados, sem compra.
- **Carteira no runtime** (`D-41`; o getter já existe, `Core/ARC_Runtime.c:176`), mas **quem ganha e gasta é o `REQ`**. Motivo técnico: o `SHP` é global e precisa do saldo para mostrar (A9) sem conhecer o `ARC_Core`.
- `SEQ` tem tick de 0,25 s porque roda a cadência da barragem (1,5 s entre granadas) e a revelação do drone a 1 Hz sem `CallLater` em série (regra do `Shutdown`).

### A6 — Onde ficam TRC-02 e TRC-06

**Veredito: ✅** TRC-02 no `TRC` (estado novo `VOLUNTARY_CHOOSING`, reaproveita `ARC_SwapPage` e `ARC_PossessionService`). TRC-06: **serviço `ARC_KitService` no core** (não no `REQ`), porque a aplicação do kit usa posse ou inventário (F7) e o `TRC` também precisa saber que o corpo novo veio de uma compra (para não abrir a tela de troca).

### A7 — Pontos de entrada

**Veredito: ✅ nenhum `modded` novo.** Conferido item a item:
- desenho e clique no mapa: leitores `SCR_MapEntity.GetOnMapOpen/Close`, `SCR_MapRadialUI` (padrão do ART, `D-60`);
- destruição e crédito: `OnControllableDestroyed` (Fase 3, `D-89`);
- barragem: `Launch` ou `OnUserTriggerOverrideInstigator` são chamadas, não sobrescritas;
- veículo comprado, caixa, kit: `SpawnEntityPrefab` e posse;
- helicóptero de apoio (E8): se for o piloto automático do `AER`, o atuador `PHYSICS` escreve velocidade sem gancho; o `modded SCR_HelicopterControllerComponent.OnPrepareControls` (§4.1 item 6) já existe e não precisa de mudança.

### A8 — Eventos novos

**Veredito: ✅ com assinaturas fixas:**

| Evento | Assinatura | Quem dispara | Quem assina |
|---|---|---|---|
| `m_OnSectorOwnerChanged` | `(int index, string oldOwner, string newOwner, int playerShare)` | `FRT` (depois de `SetOwner` e do recálculo do cerco) | `REQ` (pagamento), `ART` (B11), UI do mapa, `ATM-02` (Fase 6) |
| `m_OnSkirmishDecided` | `(string winner)` | `FRT` | página de resultado, `SEQ` (para de liberar), `ESC` (B13) |
| `m_OnPointsChanged` | `(int delta, ARC_EPointsReason reason, int total)` | carteira (runtime) | `SHP` (painel), aviso agrupado |
| `m_OnStreakChanged` | `(int streak)` | `SEQ` | painel F6 |
| `m_OnSupportUnlocked` | `(ARC_ESupport type, bool fromStreak)` | `SEQ` | aviso |

`playerShare` = 0 (ausente), 1 (jogador presente), 2 (esquadrão do jogador presente sem ele): o `REQ` paga sem reler presença.

### A9 — Loja herdada × REQ

**Veredito: 🔧 o `SHP` pergunta a um provedor; não conhece o `REQ`.** Interface `ARC_IShopProvider` (classe-base com métodos virtuais vazios: `GetItems`, `CanBuy(item, out reason)`, `Charge(item)`, `Deliver(item)`), registrada no runtime pelo `REQ` no `OnSkirmishStart` e retirada no `OnSkirmishEnd`/`Shutdown`. Sem provedor, o `SHP` usa o `ARC_LegacyCatalog` de graça (como hoje). Isso mantém o `SHP` global sem `ARC_Core.Get()` espalhado e deixa o port fiel intacto fora da escaramuça. Testes de ouro: F12.

### A10 — Configuração, log e evidência

**Veredito: ✅** e duas ações de depuração úteis para a sessão livre de 10 min (sem tecla nova; entradas no `ARC_Debug` já existente):
- **"capturar o setor onde estou"** (chama o mesmo `FRT.ForceCapture(idx, faction)` que a captura normal usa: prova pagamento, aviso, cerco, desenho);
- **"+N abates na sequência"** (chama `SEQ.AddStreak`).
`Summary` por minuto: `FRT` (setores por dono, capturas, cercados, `costMs`), `REQ` (saldo, ganhos por motivo, compras, recusas por motivo), `SEQ` (sequência, apoios usados, granadas detonadas, marcas do drone). Presets em `tools/testes/` como na pauta.

### A11 — Combinações desligadas

| Desligado | Efeito técnico |
|---|---|
| `FRT` | Grade estática (`D-05`); sem vitória; sem ganho por setor; "setor aliado" na loja usa o dono estático; `FindSquadSpawn` igual a hoje |
| `REQ` | Na escaramuça, a loja volta à herdada (provedor não registrado, `SHP` de graça); sem carteira visível; `SEQ` sem compra |
| `SEQ` | Sem submenu de apoios na roda; sem apoios na loja; o `REQ` não lista a categoria |
| `ESC` | `FRT` e `TRC` caem por dependência (já é assim para o `TRC`); `REQ` sem esquadrão de reforço |
| `MRK` | Drone desenha os próprios marcadores (H2 c) |
| `WND` | Caixa só com munição; sem ganho por resgate |

---

## B. Setores e captura

### B1 — Forma dos setores [API]

**Veredito: ✅ (a), manter a grade e só dar nome.** Grade, adjacência, `PositionFinder`, planejador e ART já estão construídos sobre células (`World/ARC_SectorGrid.c:8-19`). Voronoi trocaria adjacência, `GetSectorIndexAt` (hoje uma conta e um `map`, `:298-311`) e todo o desenho.

Caminho [doc online]: no `Build`, uma vez:
```c
SCR_MapEntity mapEnt = SCR_MapEntity.GetMapInstance();
array<MapItem> items = {};
mapEnt.GetInsideCircle(items, center, radius);
foreach (MapItem it : items)
	if (IsSettlementType(it.GetBaseType()))   // EMapDescriptorType: valores a ler na E0
		// nome = it.GetDisplayName(); posicao = it.GetPos(); setor = GetSectorIndexAt(pos)
```
Cada setor recebe o nome da localidade cujo `GetPos()` cai dentro dele; os vizinhos sem nome herdam "arredores de X" se a localidade estiver a menos de `front.nameMaxDistM` (400 m), senão a coordenada da grade ("C4"). **Prova P-F1:** `vanilla.py enum EMapDescriptorType` (tipos de cidade, vila, localidade); confirmar que `GetMapInstance()` existe com o mapa fechado (o usuário tem o A3MiniMap, então existe; sem ele, plano B: guardar os nomes na primeira abertura do mapa, ou procurar as entidades com `MapDescriptorComponent` por `QueryEntitiesBySphere` e ler `Item()`). `GetDisplayName()` pode devolver chave de tradução (`#AR-...`): passar por `WidgetManager.Translate` (apêndice §15).

### B2 — Tamanho

**Veredito: 🔧 teto de setores, não de raio.** Custo técnico real com 450 setores é baixo (achado 3, B8), mas o desenho e a legibilidade pioram. Regra: se `Count() > front.maxSectors` (300), refazer o `Build` com `cell × 1,15` até caber, sem passar de 300 m (limite da FRT-01). Raio de 3.000 m com célula 300 m = ~314 setores: o teto praticamente não dispara. Custo do `Build` extra: só na partida.

### B3 — Faixa disputada

**Veredito: 🔧 mudar a regra da faixa para "a linha cruza a célula".** Hoje: disputado se `|d| <= meia célula` (`World/ARC_SectorGrid.c:209-222`). Com a linha a 45°, uma célula que a linha corta pelo canto fica com dono, e células de donos opostos podem ficar vizinhas (4-vizinhança) sem disputado entre elas. Correção de uma linha: `|d| <= (cell / 2) × (|n.x| + |n.z|)` (função de suporte do quadrado). O conjunto de células cortadas por uma reta é 4-conexo: a faixa fica contínua sem mudar a vizinhança. Faixa mais larga (~1,4 célula a 45°), o que é bom para a frente inicial.

### B4 — Adjacência

**Veredito: ✅ 4 na captura, 8 no cerco.** Captura com 4 mantém `GetAttackTargets` (`:405-422`) e o planejador. Cerco com 8 (B9) evita falsos bolsões criados por frentes em diagonal. Custo: o mesmo (ver B9).

### B5 — Quem conta

**Veredito: 🔧**
- Soldados `ARC_Util.IsActive` (Fase 3; sem `WND`: `IsAlive` e `LifeState == ALIVE`) dos `ARC_Squad` do diretor, incluindo o esquadrão de reforço comprado (ele é `ARC_Squad`, F8).
- **Tripulação de veículo terrestre conta** (a posição do personagem dentro do veículo é a do assento).
- **Aeronave no ar não conta:** personagem cujo `CompartmentAccessComponent.GetVehicleIn` tem `VehicleHelicopterSimulation` e altura sobre o terreno > `front.airborneIgnoreAglM` (10 m, `GetSurfaceY`). Pousada conta.
- **Guarnição do ART não conta** (não é `ARC_Squad`, `Director/ARC_DirectorModule.c:160`; e ela fica atrás da linha).
- Jogador = `front.playerWeight` (3), a pé ou em veículo terrestre; no ar, 0, pela mesma regra.

### B6 — Dominância e tempo (parte técnica)

**Veredito: ✅ o padrão proposto é barato e determinístico.** Estado por setor: `m_fCaptureProgress` (s), `m_sCapturer`. Uma tolerância (`front.captureGraceSec`) custa um `float` a mais; recomendo **2 s** em vez de 0, por motivo técnico: o tick é de 1 s e um soldado que atravessa a borda da célula entre dois ticks zeraria o relógio. Não é gosto, é ruído de amostragem.

### B7 — Presença mínima

**Veredito: 🔧 `front.minPresence = 2`** (o jogador sozinho, peso 3, basta). 1 contra 0 deixa um soldado perdido do diretor capturar a retaguarda.

### B8 — Custo do cálculo

**Veredito: ✅ O(soldados), sem traçados.** Por tick de 1 s: para cada membro de cada `ARC_Squad` (≤ teto, ~50–90), `GetOrigin` + `GetSectorIndexAt` + incremento num `array<int>` de `2 × setores` (zerado só nos índices tocados no tick anterior). Depois, só os setores com presença ou com progresso ativo. Estimativa < 0,1 ms; o `Summary` registra `costMs` (com resolução de 1 ms, como o ART: somar em janelas de 60 s, `fase-1/E11`, desvio 5).

### B9 — Setor cercado

**Veredito: ✅ BFS só na mudança de dono.** "Área principal" = maior componente conexo (8-vizinhança, B4) dos setores da facção; empate → o que contém o setor mais longe da frente. Custo: uma BFS por facção sobre ≤ 450 nós, só quando um dono muda (algumas vezes por minuto). Guardar `m_bCutOff` por setor.
Efeitos:
- `FindSquadSpawn` e `FindFriendlyFrontSpawn` (`World/ARC_PositionFinder.c:50-91`, `:239-266`) ignoram setores `m_bCutOff`.
- Reforço do jogador (TRC-05) e recriação do ART: mesma regra (o ponto vem do mesmo `PositionFinder`).
- **Cache de distância à frente:** `DistanceToFront` percorre toda a fronteira (`World/ARC_SectorGrid.c:389-401`) e `SortByFrontDistance` a chama por setor. Com a frente mudando, recalcular `m_fFrontDist` de todos os setores **uma vez por mudança de dono** (BFS de várias fontes a partir da fronteira, em células × tamanho) e ler o cache. Tira o O(setores × fronteira) de cada pedido de surgimento.

### B10 — Recaptura de bolsão

**Veredito: ✅ a regra de adjacência basta.** Um setor meu cercado é, por definição, vizinho de setores inimigos: já é alvo de `GetAttackTargets` do inimigo.

### B11 — Time de morteiro e frente móvel

**Veredito: 🔧 (b), recriar se o setor dele mudar de dono.** Assina `m_OnSectorOwnerChanged`; se o setor do morteiro passou ao inimigo (ou ficou cercado), o time sai pelo caminho que já existe para "time perdido" (`m_aLeftover` apaga a guarnição fora da vista, `fase-1/E11`, desvio 3) e é recriado por `FindRearSpawn` sem a espera de 3 min e com o estoque atual. Mover o time (c) exigiria pathing da peça e da caixa: não vale.

### B12 — Diretor e captura

**Veredito: ✅ nada novo na E2; medir.** O planejador já relê a grade a cada atribuição (`Director/ARC_OrderPlanner.c:37-76`), e "atacar" já mira setores adjacentes. Acrescentar ao `Summary` do `FRT`: capturas por facção por 10 min. Só se a frente ficar parada (0 capturas em 10 min com esquadrões em ataque), um ajuste: "reforçar" passa a preferir setor em captura (um `if` no planejador). Registrar como plano, não como código da E2.

### B13 — Facção com poucos setores

**Veredito: 🔧** Com 1–2 setores, a facção ainda nasce (lista não vazia). Com 0, derrota (FRT-05). A correção da `D-23` só encurta o intervalo de onda; não precisa de setor. Risco técnico: `FindSquadSpawn` com 1 setor e `spawnMinDistance` pode falhar sempre se o jogador estiver lá. Plano: com ≤ `front.lastStandSectors` (2), o `FRT` libera `FindSquadSpawn` com `strict = false` para essa facção (aceita ponto visível, como o reforço do jogador). Sem isso, a facção morre de fome e a "vitória" sai por falta de surgimento, não por captura.

---

## C. Visualização e avisos

### C1 — Setores no mapa [API]

**Veredito: ✅ (a) `CanvasWidget` próprio**, camada 9400, mesmo ciclo do `ARC_FireSupportMap` (abre e fecha com `GetOnMapOpen/Close`, filtro `FULLSCREEN`, `Support/ARC_FireSupportMap.c:85-119`). (b) não pinta área (achado 2). (c) "camada de desenho do mapa" não achei na doc online (só `MapDrawingProps`, sem uso conhecido): sem prova, não.

Caminho, por quadro com o mapa aberto (UI, §13 permite):
1. `WorldToScreen` em 3 pontos: `O` = canto mínimo da grade, `O + (cell, 0)`, `O + (0, cell)` → vetores `ex`, `ez` em pixels.
2. Se `O`, `ex`, `ez` e o "carimbo" de donos (contador incrementado a cada `SetOwner`) não mudaram desde o último quadro e nenhum setor está piscando, **não refazer** os comandos (o `SetDrawCommands` mantém o último desenho).
3. Para refazer: para cada linha `gz`, percorrer `gx` e fundir células vizinhas de mesmo estado (dono, disputado, em captura) num retângulo; cada retângulo vira um `PolygonDrawCommand` de 4 vértices calculados por `P = O + gx·ex + gz·ez`. ~50–80 comandos. Contorno da área: um `LineDrawCommand` fechado de 48 segmentos (como `Circle`, `:299-312`).
4. Setor em captura: alfa oscilando por `ARC_Util.Now()` (pisca), só nesses polígonos.

Custo estimado: < 0,2 ms no quadro que refaz; ~0 nos outros. **Prova P-F2** (`debugging`): grade de 3.000 m (~450 setores), mapa aberto, log do tempo de 60 quadros de rearranjo forçado e do número de comandos. Plano B, se `CanvasWidget` com muitos polígonos for caro: desenhar só a **linha de frente** (um `LineDrawCommand` por trecho de fronteira) e os disputados.

**Classe:** `ARC_FrontMap` (em `UI/`), separada do `ARC_FireSupportMap`. Os dois canvases convivem na mesma camada (o ART desenha por cima com ordem maior). Não refatorar o ART antes da S6 (`R-63`).

### C2 — Minimapa do A3MiniMap

**Veredito: ✅ nunca.** O canvas cobre a tela inteira e é posicionado pelo `WorldToScreen` do mapa em tela cheia; no modo minimapa a área visível é outro retângulo, e o filtro de modo já existe (`UI/ARC_EnemyIntel.c:39-66`). Desenhar ali é trabalho de UI sem prova e briga com outro mod.

### C4 — Plano da tela de troca

**Veredito: 🔧 (a) agora: atualizar o plano a 1 s sem recriar widgets.** Hoje é um `ImageWidget` por setor criado no `Build` (`UI/ARC_SwapPage.c:105-126`). Guardar o `array<ImageWidget>` e, no refresh de 1 s que a página já tem (`REFRESH_SEC`, `:17`), chamar `SetColor` só nos que mudaram. Custo desprezível. (b) "o mapa real com aliados clicáveis" depende da S6 e de um clique em soldado no mapa, que nenhuma API vista entrega pronto (o `GetOnSelection` dá coordenada de tela, `Support/ARC_FireSupportMap.c:156-168`; o soldado mais próximo do clique seria nosso). Fica para depois da S6.

### C6 — Frase no rádio

**Veredito: ✅ só o evento agora** (`m_OnSectorOwnerChanged`, A8).

---

## D. Vitória e contraofensiva

### D1 — Quando acaba

**Veredito: ✅ "nenhum setor do perdedor e nenhum disputado".** Contar no mesmo laço do B8. Disputados que ninguém ocupa: com a captura direta (B6), um disputado vizinho só de setores do vencedor é capturado pela presença dele; se ninguém entra, o jogo não acaba por um quadrado vazio. Por isso, **setor disputado sem vizinho de outro dono passa ao único dono vizinho** no recálculo do cerco (custo zero, já percorre a vizinhança). Derrota do jogador: mesma tela (texto diferente).

### D3 — Recomeçar

**Veredito: ✅ reaproveitar `RequestStart` com o último setup** (`Core/ARC_Core.c:323-395`): ele já valida, destaca o corpo e reinicia. Um botão "Configurar" abre a F10.

### D5 — Os 30% devolvidos

**Veredito: 🔧 (c) uma nova linha, mas recortando 30% a partir da borda mais longe do jogador.** Algoritmo: escolher a direção do centro da área para o ponto da borda mais longe do jogador; ordenar os setores pela projeção nessa direção; os 30% mais distantes viram do perdedor, a faixa de cruzamento vira disputada (mesma regra B3). Contíguo por construção e com vizinho do vencedor. Reusa `PlaceLine`/`AssignOwners` com outro ângulo e deslocamento. Orçamento: o perdedor tem 0 vivos; o `AllowedSquadSize` dele já libera pelo equilíbrio. **Soldados do vencedor que ficam dentro dos 30%:** `FreeBudgetFor` normal (longe e fora da vista) apaga os ocultos; os visíveis lutam.

### D6 — Durante a tela

**Veredito: 🔧 não pausar; congelar o diretor.** Não achei API de pausa verificada para usar fora do menu de pausa vanilla, e pausar com `ARC_PanelMenu` aberto mudaria o comportamento de todas as páginas. Com `m_OnSkirmishDecided`, o `ESC` para de criar esquadrões e de dar ordens novas (as atuais seguem). A página tem duas opções: "recomeçar" e "contraofensiva"; "continuar sem contraofensiva" não tem sentido técnico (B13: o perdedor não nasce). O fechamento com Backspace = contraofensiva? Não: fechar = recomeçar só com confirmação; fechar sem escolher deixa a tela reabrir em 10 s.

---

## E. Pontos e carteira

### E2 — Onde vive a carteira

**Veredito: ✅ runtime (`D-41`), só memória, sem arquivo.** `ARC_Wallet` com `int m_iBalance`, `Add(delta, reason)`, `TrySpend(cost)`, `Reset(start)`; `Reset` no `OnSkirmishStart` do `REQ`; morte não toca nela. Fora da escaramuça: existe, mas ninguém gasta (provedor ausente, A9). Persistência entre sessões: não (Q4).

### E3 — Classificar a vítima [API]

**Veredito: 🔧 mapa `prefab → classe` montado no catálogo; componentes como reserva.**
- No `ARC_ContentCatalog.Build`, ler o catálogo `VEHICLE` de **todas** as facções (não só transportes) e classificar cada prefab uma vez (`ARC_EVehClass`: `LIGHT`, `TRANSPORT`, `ARMOR`, `HELI_TRANSPORT`, `HELI_ARMED`, `OTHER`) por rótulo e nome (F3). Guardar num `map<ResourceName, int>`.
- Na morte: `victim.GetPrefabData().GetPrefabName()` → classe. Se não estiver no mapa (mod, prefab herdado): `VehicleHelicopterSimulation` → aeronave; senão, tokens do nome (`tank`, `apc`, `ifv`, `btr`, `bmp`, `lav`, `stryker`, `brdm`, `t72`, `m1a`) → blindado; senão veículo leve.
- **Tripulante** = personagem que, no evento de destruição, ainda está num veículo (`CompartmentAccessComponent.GetVehicleIn(victim)`) ou cuja última posição registrada pelo `BHV`/diretor era num assento. **Prova P-C1:** matar um motorista e um atirador de BTR e registrar `GetVehicleIn` no momento do `OnControllableDestroyed`.
- Veículo destruído com 3 tripulantes: o `ARC_KillCredit` já dispara uma vez por vítima (`D-89`): paga o veículo e cada tripulante que morreu com crédito do jogador. Sem regra nova.
- **Prova P-C2:** `vanilla.py enum EEditableEntityLabel VEHICLE_` e `TRAIT_` (existe `VEHICLE_TANK`? `TRAIT_ARMED`?). A classificação final só sai depois disso.

### E4 — Fatores de crédito

**Veredito: ✅ estender o enum, não o evento.** Abates da barragem e do helicóptero de apoio passam pelo `ARC_KillCredit` com motivo novo `SUPPORT` (fator `seq.supportCreditFactor`, 0,5). Como: a barragem usa o instigador do jogador (H5), então o `KillCredit` veria `DIRECT`; o `SEQ` registra uma janela "granada da barragem detonada em `pos` às `t`" e o `KillCredit` reclassifica para `SUPPORT` uma vítima a ≤ 60 m dentro de 3 s (mesmo padrão da janela do ART, `D-69`). Helicóptero: instigador = atirador de IA da porta; o `KillCredit` reconhece a tripulação do apoio como `SUPPORT` (lista de entidades do apoio ativa). Esquadrão comandado: não paga (instigador é a IA, cai fora sem código).

### E5 — Participação na captura

**Veredito: ✅ "presente no tick da captura ou em ≥ 50% dos ticks do progresso".** O laço do B8 já marca, por setor em captura, quantos ticks o jogador esteve dentro. Helicóptero no ar: não conta (B5).

### E6 — Esquadrão sob comando

**Veredito: ✅** esquadrão com `m_bPlayerLeads` com ≥ 1 membro ativo no setor no tick da captura e o jogador ausente (`playerShare = 2`, A8). Nunca as duas linhas.

### E7, E8, E11

**✅** `m_OnCharacterRevived` com `reviver == corpo atual`; `AddPoints(..., MISSION)` só como método; `req.earnMultiplier = 1.0` aplicado na carteira (um ponto só).

---

## F. Loja de requisição

### F2 — Fora da escaramuça

**Veredito: ✅ herdada, de graça.** Na escaramuça com `REQ` desligado: herdada (A11). Técnico: é o comportamento sem provedor (A9), zero código.

### F3 — Veículos do catálogo [API]

**Veredito: 🔧 classificação nova no `ARC_ContentRules`, só a facção do jogador.** `IsTransport` (`Content/ARC_ContentRules.c:105-124`) fica como está para o diretor; acrescentar `ClassifyVehicle(prefab, labels)` → `ARC_EVehClass`:
- aeronave: `VEHICLE_HELICOPTER` (já usado no código) ou token `heli`/`uh1h`/`mi8`; armada se tem rótulo de arma (P-C2) ou token `armed`/`gunship`; senão, se o prefab tem `BaseWeaponManagerComponent` num assento de piloto ou de torre **lido do prefab carregado** — caro; só se o rótulo faltar. Plano barato: criar o veículo uma vez num ponto escondido no `Build`? **Não**: custo de criar 20 veículos na partida. Ficar com rótulo + nome, e registrar no log os não classificados.
- blindado: `VEHICLE_APC` ou tokens (E3).
- de serviço (`TRAIT_REFUELING`/`REPAIRING`/`REARMING`): fora.
- **Prova P-C3:** dump da classificação de US, USSR e FIA no log (`Content: vehicle <prefab> class=<c> labels=<...>`), com os mods do usuário carregados. Sem helicóptero armado na facção (FIA), a linha some da loja (a especificação diz "se existir").

### F5 — Onde o veículo nasce

**Veredito: 🔧 ponto novo no `PositionFinder`; heliponto real quando houver.**
- Terrestre: `FindPurchaseDrop(vector around, float minDist, float maxDist, bool air)` = `CheckPoint(faction, vehicle = true, strict = false, p)` (`World/ARC_PositionFinder.c:271-311`) em anéis de 8 a `req.vehicleDropMaxM` (50) m. Sem `strict`: o ponto pode ser visível (o jogador quer ver o veículo chegar) e não testa inimigo (a compra já exige 100 m). A loja herdada nasce sem teste nenhum (`Legacy/ARC_ShopModule.c:223-271`), o que fora da escaramuça continua (RNF-07).
- Aeronave: (1) heliponto: `QueryEntitiesBySphere` em volta do jogador até `req.helipadSearchM` (1.500 m) aceitando entidades com `HelipadComponent` [doc online, classe listada] em setor aliado e não cercado; (2) senão, ponto aberto e plano perto do jogador: `CheckPoint` + `OpenFlatStep` (`:194`, o mesmo do morteiro) com raio de vão livre maior (`FindEmptyTerrainPosition(q, p, 25, 9.0, 4.0)` para rotor ~8 m), entre 30 e 150 m; (3) senão, `FindRearSpawn`. Aviso com direção e distância.
- **Prova P-V1:** contar entidades com `HelipadComponent` em Everon e Arland (log) e criar um UH-1H em cada um dos três caminhos.

### F6 — Kits de infantaria [API]

**Veredito: 🔧 fonte = prefab de personagem da função no catálogo da facção** (achado 7). Listas novas em `ARC_FactionContent`: `m_aKitSniper` (`ROLE_SHARPSHOOTER` ou tokens `sniper`, `marksman`, `sharpshooter`), `m_aKitSapper` (`ROLE_SAPPER` ou `sapper`, `engineer`), e os 4 restantes das listas existentes. Hoje esses dois rótulos excluem ou caem em "outros" antes de entrar em lista (`Content/ARC_ContentRules.c:67-86`): o `FillCharacters` passa a guardar os de kit **antes** da exclusão de esquadrão, sem mudar a composição da `D-06`. Sem a função na facção, o kit some (log). (b) loadouts do Conflict = os mesmos prefabs; (c) arsenal por função: não existe API de "kit por função" no arsenal; montar à mão seria inventar o kit.

### F7 — Aplicar o kit (TRC-06) [API]

**Veredito: ❓ prova P-K1 com duas variantes; plano A técnico = corpo novo pela posse.**
- **Plano A, "corpo novo":** criar o prefab do kit ao lado do jogador (`SpawnCharacterWithGroup` não: entrar no `SCR_AIGroup` do esquadrão atual por `AddAIEntityToGroup`, `Core/ARC_Util.c:10`), possuir pelo serviço provado (`ARC_PossessionService.Possess`), e apagar o corpo antigo quando o `m_OnPlayerBodyChanged` chegar. Vantagens: inventário exatamente o do vanilla, nenhuma operação de inventário assíncrona (`R-58`), mesmo caminho do recomeço (achado 6). Custos: (1) uma vaga do teto por ~1 s (o teto é rígido: exigir 1 vaga livre pela reserva do jogador, `AllowedSquadSize(..., forPlayerSquad = true)`, `Director/ARC_DirectorModule.c:167-180`; sem vaga, recusa sem débito); (2) nome e rosto mudam; o `ARC_Squad.m_aMembers` troca a entrada; (3) a vida e o kit médico da Fase 3 são copiados (`WND`), para a compra não virar cura; (4) só a pé.
- **Plano B, "transferência":** criar o mesmo prefab escondido (doador, IA desligada), mover os itens raiz para o jogador com `TryReplaceItem`/`TryMoveItemToStorage`/`EquipWeapon` [doc online, `SCR_InventoryStorageManagerComponent`] e apagar o doador com o que sobrar. Mantém o soldado, mas é assíncrono, pode falhar por espaço (colete do fuzileiro não comporta cintos de metralhadora) e precisa de callback para contar.
- O que o corpo tinha: no plano A some com o corpo; no B, os itens substituídos caem no chão (`TryReplaceAndDropItemAtSlot`) e entram na limpeza de armas soltas (`ARC_Cleanup.DeleteLooseWeapons`).
- Recomendo levar ao usuário só se as duas variantes passarem (QT-NOVA-3): é gosto (troca de rosto e piscada de ~1 s × manter o soldado).

### F8 — Esquadrão de reforço

**Veredito: 🔧 reserva geral, sem o equilíbrio, sem tocar na reserva do jogador; (a) seguir sem receber ordens.**
- Tamanho: `squadSizeMin`. Vagas: `cap − ReservedSlots() − TotalAlive()` (`:144-151`), **sem** o teste de `maxImbalance` (uma compra não pode ser recusada porque o inimigo está fraco); se faltar, `FreeBudgetFor(n)` uma vez (`:521`); se ainda faltar, recusa sem débito. Nunca usa a reserva do TRC-05.
- Nasce por `CreateSquad` em `FindRingSpawn(faction, playerPos, 80, 200, false)` (`World/ARC_PositionFinder.c:95-123`, fora da vista, perto), flag `m_bPurchased`; o planejador o ignora (como `PLAYER_COMMAND`).
- Segue o jogador pela mesma ordem de seguir do INF (`IssueDefaultFollow`, `Command/ARC_SquadCommandModule.c:133`), reemitida pelo `REQ` a cada 10 s. A roda comanda só o esquadrão do corpo atual: (b) "juntar ao esquadrão do jogador" mudaria o tamanho que o INF-06 mostra e o `m_iInitialSize`; não.

### F9 — Restrições

**Veredito: ✅** `director.HasEnemyNear(faction, pos, 100)` (`Director/ARC_DirectorModule.c:222-238`) já é "inimigo vivo dos esquadrões, sem linha de visão". Trocar `IsAlive` por `IsActive` quando a Fase 3 existir. Setor aliado = `GetOwnerAt(pos) == playerFaction` e não cercado (B9). Motivo da recusa no painel.

### F11 — Limites e limpeza

**Veredito: ✅ limite + limpeza existente.** `req.maxLiveVehicles = 3` (helicópteros contam). Na quarta compra, o mais antigo **vazio e fora da vista** vai para `RegisterAbandoned` (achado 8); se nenhum puder sair, recusa. Ao sair do veículo, nada (o jogador pode voltar).

### F12 — Testes de ouro da EM

**Veredito: ✅** Cada etapa que mexe no `SHP` (E5, E6) repete os testes da loja da EM (abrir/fechar F6, navegação PgUp/PgDn/Home/End/`=`/`-`/Num1/3/7/9, F7 compra, fora da escaramuça de graça) nos dois contextos (com e sem provedor). Evidência no log: `[ARC][SHP] provider=REQ|none`.

---

## G. Sequência de abates

### G1 — O que conta

**Veredito: ✅ `DIRECT` e `DOWNED_LATER`, 1 por vítima; `FIRE_SUPPORT` e `SUPPORT` não.** Técnico: contar apoios cria realimentação (helicóptero libera helicóptero). Veículo destruído conta 1 (a vítima veículo) e os tripulantes contam cada um, porque o `KillCredit` já os entrega separados; para não dar 4 de uma vez num BTR, contar **só personagens** na sequência (veículo vazio = 0, tripulação = 1 cada). Registrar.

### G2 — Quando zera

**Veredito: ✅** `m_OnPlayerKilled` (já existe; a desistência do caído passa por `Kill`, `D-89`). Não zera em `m_OnPlayerBodyChanged` sem morte. Zera no `OnSkirmishStart`.

### G3 — Acima de 10

**Veredito: 🔧 recomeça a contar a partir de 10 em ciclos** (11 → como 1 do próximo ciclo: 13 libera drone de novo). Técnico: um `streak % 10` com limiares relativos; "parar de liberar" deixa a sequência sem efeito depois de 10. Gosto marginal; não vejo risco.

### G4 — Guardar 1 de cada

**Veredito: ✅** Liberar um já guardado: perde (log). Comprar um já guardado: recusado ("já tem"). Compra vai ao estoque (o pedido é sempre pela roda, um caminho só).

---

## H. Apoios

### H1 — Drone [API]

**Veredito: ✅ (a) abstrato.** Não achei classe de drone na doc online (a lista visível não tem `Drone`). **Prova P-D1:** `vanilla.py find %Drone%` e `rdb_lookup.py --regex "(?i)drone"`. Se houver um drone de conteúdo, (b) uma entidade parada no céu como enfeite, sem IA e sem física (`SpawnAt` + `Physics` estático); nunca (c) drone voando com IA (teto e piloto).

### H2 — Drone e limite de marcas

**Veredito: ✅ (a) `MRK.Mark(target, pos, SUPPORT)` com regras próprias da fonte `SUPPORT`:** limite próprio `seq.droneMaxMarks` (12), sem teste de linha de visão, sem congelar (o drone vê de cima), duração = o que resta dos 45 s. Custo: nenhum traçado; a cada 1 s, percorrer os membros dos esquadrões inimigos (`HasEnemyNear` já faz esse laço) e marcar os ativos a ≤ 300 m do ponto. Ganchos da `D-99` já previstos. Sem `MRK` (A3): o `SEQ` desenha os próprios losangos na tela e no mapa com o mesmo código de projeção do `ARC_EnemyIntel`.

### H3 — Conhecimento e anúncio

**Veredito: ✅** passar a posição aos grupos aliados a ≤ 300 m do ponto pelo plano A da `D-95` (`SCR_AIGroupPerception.AddOrUpdateGunshot`), no máximo 1 vez por alvo a cada 5 s. Anúncio: **uma linha** no `ARC_Notify` ("Drone: 7 inimigos a noroeste"), atualizada a cada 15 s, nunca uma por alvo (4 linhas no máximo, §8.3).

### H4 — Barragem: como a granada chega [API]

**Veredito: ❓ prova P-S1 com as duas variantes; não há IA nem time.**
1. **Achar o prefab do projétil**, não o item: a partir do item que já sabemos ler (`GetAmmoResourceName`, `Support/ARC_FireSupportModule.c:375`, ou do catálogo `WEAPONS_TRIPOD` + `SCR_AIStaticArtilleryVehicleUsageComponent`, sem o time existir), ler o projétil do carregador do item. **Prova de leitura:** `vanilla.py grep "GetAmmoTemplate\|ProjectilePrefab\|AmmoConfig" --limit 20`, e `rdb_lookup.py --regex "(?i)Ammo.*(Mortar|Shell|81mm|82mm|60mm).*\.et$"`. Plano B da leitura: constantes em `ARC_Resources.c` por facção, com `rdb_lookup.py` (exceção documentada, como o 2B14 da FIA, `D-66`).
2. **Variante "Launch":** `SpawnEntityPrefab` do projétil a `seq.barrageDropHeightM` (250 m) acima do ponto disperso, `ProjectileMoveComponent.Launch(Vector(0, -1, 0), vector.Zero, coef, proj, player, null, null, null)` [doc online] e `SetInstigator(Instigator.CreateInstigator(player))` antes (`BaseProjectileComponent`). Tem o assobio de chegada e o choque com telhado.
3. **Variante "Trigger":** criar o projétil no chão no ponto e chamar `BaseTriggerComponent.OnUserTriggerOverrideInstigator(proj, instigator)` [doc online] (talvez `SetLive()` antes). Sem voo; o assobio sai de um `SCR_UISoundEntity.SoundEvent` 2 s antes (apêndice §14) ou do som 3D do projétil.
4. Critério: a granada explode a ≤ 5 m do ponto pedido, causa dano (um soldado inimigo de teste morre a 5 m), o `OnControllableDestroyed` chega com o instigador = jogador. A variante que passar vira o padrão de `seq.barrageMode`; se as duas passarem, `LAUNCH`.
5. (c) morteiro virtual de IA: **não** (teto, guarnição, `D-34`, e a especificação o separa do ART).

### H5 — Prefab, dano e crédito

**Veredito: ✅** granada HE do morteiro da facção do jogador (FIA: 2B14, `D-66`), lida do catálogo sem precisar do time vivo. Instigador = jogador (fogo amigo existe porque o dano vanilla não filtra facção; o crédito por fogo amigo não paga: o `KillCredit` já deve ignorar vítimas da mesma facção). Pagamento e sequência: E4, G1.

### H7 — Caixa de suprimentos [API]

**Veredito: 🔧 caixa de arsenal da facção sem custo de suprimentos (caminho provado no E11), com vida limitada e recarga de kit por proximidade.**
- Prefab: caixa de arsenal de munição da facção (`rdb_lookup.py --regex "(?i)AmmoBox.*Arsenal.*(US|USSR|FIA)"`; os de morteiro já estão em `ARC_Resources`, apêndice §16). Ao criar: `SCR_ResourceComponent.SetResourceTypeEnabled(false, EResourceType.SUPPLIES)` — **a lição do E11**: com custo de suprimentos e caixa vazia, a IA falha (`NO_AMMO`) e o jogador não tira nada (`Support/ARC_FireSupportModule.c:270-279`).
- "Munição para todas as armas da facção": é o arsenal da facção; conferir na P-S2 que a caixa escolhida lista carregadores de fuzil, metralhadora e lança-rojão (`IsPrefabInArsenalStorage`, apêndice §16).
- Infinita (`R-57`): a recolha automática do `AMO` já tem 30 s por caixa (`D-94`); o uso manual pelo inventário vanilla é infinito, limitado pela vida da caixa: `seq.supplyLifetimeSec` (300 s), depois apagada fora da vista (`ARC_Cleanup.RegisterAbandoned`).
- Kits de primeiros socorros: o `SEQ` chama `WND.RefillKit(e)` (`D-99`) no jogador e nos aliados ativos a ≤ `seq.supplyRefillRadiusM` (5 m) da caixa, uma vez por personagem por caixa. Sem `WND`, nada.
- Plano B (se a caixa sem custo não puder ser ligada): ligar os suprimentos e encher o contêiner com um valor fixo, tornando a caixa finita; **prova** do setter do `SCR_ResourceContainer` na P-S2 (não verificado).

### H8 — Como cai [API]

**Veredito: ✅ (b) no chão aos 20 s, com fumaça colorida; descida visual opcional.**
- Fumaça: a granada de fumaça colorida da facção detonada no ponto pelo mesmo `OnUserTriggerOverrideInstigator` da barragem (H4; uma prova serve às duas).
- (a) física dinâmica: as caixas de arsenal são, em geral, estáticas no prefab; torná-las dinâmicas não tem API vista. Não.
- Descida visual (gosto, `seq.supplyFallSec`, padrão 0): mover a caixa de 60 m ao chão em 4 s com `SetOrigin` a 20 Hz por um `CallLater` com `Remove` no `Shutdown`; é cinemática, sem física, só durante 4 s. Não é "por quadro" da lógica.
- (c) helicóptero ou paraquedas: não (IA de voo, H9).

### H9 — Helicóptero armado de IA × regra do piloto

**Veredito técnico: ❓ prova P-H1 (IA vanilla voa?) antes de escolher; plano A = (b) piloto automático do `AER` sem jogador; plano C = (d) abstrato. (c) adiar só se a `fase-2/E0` reprovar o atuador `PHYSICS`.**
- **Regra a registrar (`D-NOVA-6`):** o voo assistido nunca vale para a IA (Q1, `D-16`, intacto). "Piloto de IA" proibido **como substituto do piloto automático do jogador** (AER-03, `fase-2/E5:63`). Para um apoio da SEQ, o que vale é a `D-34`: toda IA do apoio passa pelo teto.
- **P-H1 (barata, só log):** criar um UH-1H armado no ar ou no chão com piloto e atiradores pelo `SpawnCharacterInCompartment` (apêndice §5), grupo com `AIWaypoint_Move` a 500 m, registrar a cada 2 s posição, altura sobre o terreno e `GetCurrentPath` do `AIHelicopterMovementComponent` [doc online]. Passa se o helicóptero decola e chega a 100 m do waypoint em 60 s.
- **Por que o plano A é o piloto automático e não a IA vanilla, mesmo se a P-H1 passar:** a especificação pede "orbita o ponto por 90 s"; a órbita já está escrita no `AER` (`ARC_FlightGuidance`, atuador `PHYSICS`, `D-45`: "preferido para o piloto automático com o assento vazio") e é determinística (raio, altitude, sentido com a porta para o centro). Uma IA vanilla de helicóptero precisaria de waypoints de órbita e não garante altitude nem lado. A IA fica **só nas metralhadoras da porta** (2 atiradores, `TURRET`), que é o uso vanilla mais comum e atira no que ela mesma percebe; o drone e as marcas aumentam o que ela percebe (`AddOrUpdateGunshot`).
- **Conflito com a `D-47`:** a sessão por quadro hoje é só do jogador (`Flight/ARC_FlightModule.c:166-200`: sem o jogador no helicóptero, `Release("exit")`). O plano A exige **uma sessão "solta"** (`ARC_DetachedHeli`): um `ARC_HeliSession` + guia + atuador `PHYSICS`, no máximo **uma** ativa, com o mesmo teto de 0,3 ms, sem traçado por quadro, ticada pelo `AER` depois da sessão do jogador. É uma extensão da `D-47`, não uma exceção nova (`D-NOVA-7`).
- O assento do piloto fica vazio (ou com um personagem sem IA, só visual, se o rotor exigir ocupante: **P-H2**).

### H10 — Teto, entrada e fim

**Veredito: ✅**
- Tripulação (2 atiradores) por uma reserva externa temporária no diretor: `TryReserveExternal(n)` = `SetExternalReserve(m_iExternalReserve + n)` só se `cap − ReservedSlots() − TotalAlive() ≥ n`, com `FreeBudgetFor(n)` uma vez (`Director/ARC_DirectorModule.c:144-160`, `:521`). Sem vaga: o apoio volta ao estoque com aviso, sem débito.
- Entrada: borda da área do lado aliado, no setor aliado mais longe da frente, a 150 m de altura, voando até a órbita.
- Fim: 90 s, abatido (`IsDestroyed`), ou piloto automático sem condição (combustível, rotor). Depois: voa para fora da área e é apagado fora da vista com a tripulação, liberando a reserva.
- Abates: `SUPPORT` (E4).

### H11 — Fogo amigo e §1.4

**Veredito: ✅** Nenhum marcador do apoio reage a acerto ou morte; as marcas do drone seguem a §8.1 da arquitetura (não somem quando o alvo cai).

---

## I. Pedir o apoio

### I3 — Alvo pela mira

**Veredito: ✅ `ARC_AimPoint.Compute(seq.aimMaxRange)` (1.500 m)**, um traçado no momento do pedido (`Player/ARC_AimPoint.c:24`). Sem acerto: recusa ("sem ponto"), como o ART; projetar no chão na direção daria alvos absurdos no céu.

### I4 — Alvo pelo mapa

**Veredito: 🔧 extrair `ARC_MapPick` depois da S6, não antes.** O clique hoje vive no `ARC_FireSupportMap` (radial + seleção armada, `Support/ARC_FireSupportMap.c:139-183`). Três clientes (ART, SEQ, AER-14) com três entradas no radial seriam três assinantes do mesmo invocador. Proposta: a etapa da SEQ cria `ARC_MapPick` com a mesma lógica e uma **única** entrada no radial ("Apoio aqui…") que abre a roda de apoios com o ponto já escolhido; o ART migra para ele na mesma etapa, com os testes do ART (S6 + passos 101–105 do E11). Se a S6 reprovar o radial, o plano B da S6 (clique armado) vale para todos.

### I5 — Cancelar e confirmar

**Veredito: ✅** Fechar a roda não gasta. Pedido pelo mapa armado: Backspace no mapa não existe para nós (o mapa é vanilla); o armamento expira em 30 s ou ao fechar o mapa (`OnMapClose` já desarma, `:114-135`). O estoque só é debitado quando o alvo é aceito.

---

## J. Troca voluntária e equipamento

### J2 — Posse com o corpo antigo vivo [API]

**Veredito: 🔧 provar, mas o plano não depende do método.** Achado 6. Desenho:
1. `Possess(target)` como hoje (`REQUEST_SPAWN`, `Player/ARC_PossessionService.c:97-109`).
2. No `m_OnPlayerBodyChanged(old, new)` de uma troca voluntária: `AIControlComponent.ActivateAI()` no corpo antigo se `!IsAIActivated()` (apêndice §4), e `AddAIEntityToGroup` no grupo escolhido (J5). O `ARC_SquadCommandModule.RestoreDetachedBody` já faz o retorno ao grupo (`Command/ARC_SquadCommandModule.c:296-313`).
3. **Prova P-T1:** 5 trocas voluntárias; para cada corpo antigo, 10 s depois: `aiActive`, arma na mão (`GetCurrentWeapon`), deslocamento > 5 m após uma ordem do diretor, e se o vanilla apagou o corpo (o `SCR_SpawnLogic` do mod não age, `Core/ARC_SpawnLogic.c:41-45`, mas o `SCR_RespawnComponent` pode). Plano B: `possession.voluntaryMethod = "SET_CONTROLLED"` só para a troca voluntária (a chave já existe para o método geral, `Config/ARC_Config.c:85`).

### J4 — Recarga e inimigo perto

**Veredito: ✅** `swap.voluntaryCooldownSec` contada da última voluntária (a troca por morte não zera nem inicia); inimigo ativo a ≤ `voluntaryEnemyBlockM` do corpo de **origem** pelo `HasEnemyNear` (sem linha de visão, sem traçado). Motivo na tela.

### J5 — Corpo deixado para trás

**Veredito: ✅ a regra proposta, com dois cuidados.**
- Próprio esquadrão se existir e não for o que o jogador acabou de assumir; senão o `ARC_Squad` aliado mais próximo com `AliveCount() < squadSizeMax` e que não seja do ART nem comprado; senão fica sozinho num `ARC_Squad` novo de 1 (precisa ser `ARC_Squad` para o diretor contar no teto, `D-15`, e para a limpeza) com ordem `DEFEND` no lugar.
- Mudar de grupo exige **as duas listas**: `SCR_AIGroup.RemoveAgent`/`AddAIEntityToGroup` **e** `ARC_Squad.m_aMembers` (o `FindSquadOf` lê a lista do mod, `Director/ARC_DirectorModule.c:197-208`). Um método único `director.MoveMember(e, toSquad)`.

### J6 — Em veículo terrestre

**Veredito: ✅ já é assim.** O `VEH` solta a direção sem motorista na troca de corpo (EM, S-02). O corpo antigo fica no assento como IA; motorista de IA sem waypoint para o veículo. Nada a fazer além de logar o assento.

### J7 — No helicóptero (conflito)

**Veredito técnico: 🔧 (b) quando houver piloto automático aprovado; (c) até lá.**
- **Até a E8 (e se a `fase-2/E0` reprovar o `PHYSICS`):** (c) troca voluntária **recusada** com o jogador no assento do piloto, sessão do `AER` ativa e altura > 2 m, com motivo ("pouse ou ligue a órbita"). Com a aeronave pousada, permitida.
- **Na E8:** (b) a `ARC_DetachedHeli` (H9) assume a aeronave no momento da troca: se a órbita estava ativa, continua por `swap.heliHandoffOrbitSec` (120 s) e depois pousa; senão, pousa já no ponto do `ARC_LandingZoneFinder` (pouso automático da AER-04, raio 100 m) e desliga o motor. O corpo antigo **sai do assento do piloto** (vai para um assento de carga pelo `ARC_SeatSwitcher`) antes de a sessão solta assumir, para a IA vanilla não disputar o controle (P-H2 confere se a IA tenta pilotar). Isso cumpre literalmente o critério de aceite ("pousa em segurança ou segue o último comando de órbita") sem piloto de IA.
- (a) corpo antigo como piloto de IA vanilla: só se a P-H1 mostrar que ela pousa; não recomendado pelo mesmo motivo de H9.
- (d) só pairar: é o que acontece hoje por acidente (`flight.emptyAutohover`, `Flight/ARC_HeliSession.c:224-232`); não cumpre o critério.

### J8, J9, J10

**✅** Caído: a troca voluntária fica bloqueada (o `TRC` já exige `LifeState == ALIVE`, `Player/ARC_BodySwapModule.c:247-249`, e a tecla é filtrada com o jogador caído, `D-93`). Sequência e apoios guardados vivem no `SEQ`, não no corpo; o kit fica no corpo (TRC-06). `autoSwap` (PRG-04) só na morte: a voluntária sempre abre a tela.

---

## Itens [U]: só o risco técnico dos padrões

| Item | Padrão | Risco técnico |
|---|---|---|
| B6 | Direta, 2:1, 45 s, sem tolerância | **Sem tolerância é ruído de amostragem** (B6): sugerir 2 s como padrão técnico, não de gosto |
| C3 | Translúcidos, pisca, nomes | Nomes dependem da P-F1; texto no canvas não existe (`CanvasWidget` desenha polígonos): os nomes são `TextWidget`s posicionados como os do `ARC_EnemyIntel`, até ~30 visíveis; acima disso, só os de cidade |
| C5 | `ARC_Notify`, 4 s, 1.000 m | Nenhum (agrupar no mesmo tick evita 4 linhas de uma vez) |
| C7 | Sem barra | Nenhum |
| D2 | Tela de resultado | "Setores com o jogador" exige o contador de E5; "maior sequência" do `SEQ`; nenhum risco |
| D4 | Oferecer contraofensiva | Nenhum, com o D5 |
| E1 | ×10 em tudo | Nenhum; é tabela de config |
| E9 | Agrupado a 10 s | Nenhum |
| E10 | Painel F6 evoluído | O painel herdado é texto em 22% da tela (`Legacy/ARC_ShopModule.c:273-336`); 4 categorias + saldo + sequência + apoios guardados cabem com `shop.listRows` 14; sem risco |
| F1 | Painel de texto | Nenhum; evita mexer no `ARC_PanelMenu` |
| F4 | Lista fixa só fora | Nenhum |
| F10 | Tabela de preços | Nenhum técnico; a regra "≥ 10 × kit" vale com 3.000 ≥ 10 × 300 |
| G5 | 5 s | Nenhum |
| H6 | 1,5 s; confirmação a 100 m | Nenhum (12 s de barragem; o tick de 0,25 s do `SEQ` dá a cadência) |
| H8 | Chão aos 20 s com fumaça | Nenhum; a fumaça depende da mesma prova da barragem |
| H9/J7 | Real ou abstrato | **Real depende da `fase-2/E0` e da P-H2**; perguntar ao usuário só depois |
| I1 | T, submenu "Apoios" | A roda já tem 11 entradas + submenus (`UI/ARC_CommandWheelPage.c`); o submenu "Fogo" vira "Apoio" (morteiro + 4), sem entrada nova no menu principal |
| I2 | A pé e assentos menos piloto | O `ARC_Context` (T) já fica ativo em todo lugar (`Input/ARC_Input.c:47-54`); com o piloto em sessão, filtrar no `OnCommandWheel` |
| I6 | Espaço = "no meu local" | O Espaço é a ação rápida do `ARC_MenuContext`; a roda já o usa? conferir no `ARC_CommandWheelPage.OnQuick` antes de prometer |
| J1 | Pela conferência da E0 | **Risco real:** a tecla precisa funcionar no assento do piloto, onde quase todas as letras são do voo, e o `ARC_Context` precisa estar ativo junto com o `ARC_FlightContext`. Candidatas a conferir (P-K2): tecla de função livre do vanilla (F1–F4, F12; F12 é captura de tela do Steam por padrão), Num0 (hoje só alternativa 2 do F10, não ligada), `P`. Entrada na roda T como segunda via (a pé e passageiro) |
| J3 | Tela atual, fecha com Backspace | Nenhum, com o C4 |

---

## Provas da E0 (no PC do usuário)

Todas só com `debugging.enabled` (o `jogar.bat` sempre liga), numa classe `ARC_Phase4Probe` com entradas no `ARC_Debug` (sem tecla nova), apagada na etapa final. Cada uma escreve uma linha `[ARC][P4] <prova> PASS|FAIL <dados>`.

| Prova | O que verifica | Bloqueia |
|---|---|---|
| P-F1 | `EMapDescriptorType`; `GetInsideCircle` devolve cidades e vilas com nome legível em Everon e Arland | Só os nomes (sem nome: coordenada) |
| P-F2 | Custo do canvas com ~450 setores (tempo de rearranjo, número de comandos) | Plano B do desenho |
| P-S1 | Prefab do projétil; variantes `LAUNCH` e `TRIGGER`; dano; instigador no `OnControllableDestroyed` | Barragem e fumaça da caixa |
| P-S2 | Caixa de arsenal da facção: conteúdo, `SetResourceTypeEnabled`, jogador e IA tiram munição | Caixa de suprimentos |
| P-H1 | IA vanilla voa helicóptero? (log de posição e altura, 60 s) | Só a escolha entre H9 (a) e (b) |
| P-H2 | Helicóptero com piloto vazio (ou personagem sem IA) e atuador `PHYSICS`: rotor, motor, estabilidade | E8 (junto com a `fase-2/E0`) |
| P-T1 | Corpo antigo vivo depois da troca: IA ativa, arma, movimento, não apagado | TRC-02 (plano B: `SET_CONTROLLED`) |
| P-K1 | Kit pelas duas variantes (corpo novo × transferência): tempo, itens, falhas | TRC-06 |
| P-K2 | Tecla da troca voluntária livre em todos os contextos, inclusive piloto (estática, `vanilla.py grep` nos `.conf`) | J1 |
| P-C1 | Tripulante: `GetVehicleIn` no momento da destruição | Classe "tripulante" da REQ-01 |
| P-C2 | `EEditableEntityLabel` `VEHICLE_*` e `TRAIT_*` | F3, E3 |
| P-C3 | Dump da classificação de veículos e kits por facção, com os mods do usuário | F3, F6 |
| P-V1 | Helipontos (`HelipadComponent`) nos dois mapas; os 3 caminhos de criação de aeronave | F5 |
| P-D1 | Existe drone no conteúdo? | Só o enfeite do H1 |

---

## (1) Etapas propostas

| Etapa | Entrega | Depende de |
|---|---|---|
| **E0** | Provas acima (`ARC_Phase4Probe`), linhas "decidir na E0" reescritas | — |
| **E1** | Base: `FRT`, `REQ`, `SEQ` vazios e registrados; `ARC_CfgFront/Req/Seq` com `Validate`; eventos da A8; `ARC_Wallet` no runtime; `ARC_IShopProvider`; `Summary` e seção no `tools/log.sh`; presets `tools/testes/F4-*`; ações de depuração da A10 | E0 |
| **E2** | TRC-02/TRC-06 parte 1: tecla, estado `VOLUNTARY_CHOOSING`, `ARC_SwapPage` que fecha e se atualiza (C4), recarga, bloqueio por inimigo, `MoveMember` (J5), reativação da IA (J2); helicóptero = recusa (J7 c) | E1 |
| **E3** | FRT-01..03: faixa B3, nomes B1, teto B2, captura B6–B8 com `SetOwner` + evento, cerco B9 com cache de distância à frente, `PositionFinder` sem cercados, ART recriado (B11), última trincheira (B13) | E1 |
| **E4** | FRT-04/05: `ARC_FrontMap` (C1), avisos (C5), vitória (D1), página de resultado, recomeçar (D3), contraofensiva (D5, D6) | E3 |
| **E5** | REQ-01: ganhos por `m_OnKillCredited`, setor, esquadrão, resgate; classificação da vítima (E3); aviso agrupado; saldo no painel F6; testes de ouro do `SHP` | E1, **`fase-3/E1`** |
| **E6** | REQ-02: provedor `REQ` no `SHP`, categorias, preços, restrições, classificação de veículos (F3), criação com heliponto (F5), limite e limpeza (F11), kits e `ARC_KitService` (F6, F7), esquadrão de reforço (F8); testes de ouro | E5 |
| **E7** | SEQ-01/03 e três apoios: sequência, estoque, submenu "Apoio" da roda, `ARC_MapPick` (I4, com o ART), drone (H1–H3), barragem (H4–H6), caixa (H7, H8); apoios na loja | E5; `MRK`/`WND` se existirem |
| **E8** | Helicóptero: `ARC_DetachedHeli` (extensão da `D-47`), apoio armado (H9, H10), saída do piloto no ar (J7 b) | **`fase-2/E0` com `PHYSICS` aprovado**; P-H2 |
| **E9** | Teste integrado; merge só depois das Fases 2 e 3 aprovadas | todas |

## (2) Decisões, riscos e questões propostas

**Decisões**

| Marcador | Texto |
|---|---|
| D-NOVA-1 | Fase 4 numa fase só; a etapa do helicóptero (E8) só depois da `fase-2/E0` aprovar o atuador `PHYSICS`. Sem a E8, 3 apoios e troca no ar recusada |
| D-NOVA-2 | Módulos `FRT` (1 s, depende do `ESC`), `REQ` (0,5 s, sem dependência dura), `SEQ` (0,25 s, sem dependência dura), registrados depois do `BHV`. Carteira no runtime; ganho e gasto no `REQ`; o `SHP` lê um `ARC_IShopProvider` registrado pelo `REQ` |
| D-NOVA-3 | Nenhum `modded` novo na Fase 4 (§4.1 conferida) |
| D-NOVA-4 | Grade mantida, com nome de localidade por `MapEntity.GetInsideCircle`; faixa inicial = células que a linha cruza; captura em 4-vizinhança, cerco em 8; área principal = maior componente; recálculo e cache de distância à frente só na mudança de dono |
| D-NOVA-5 | Setores no mapa por `CanvasWidget` próprio (camada 9400), projeção afim de 3 pontos, faixas fundidas por linha, redesenho só quando o mapa ou os donos mudam; nada no minimapa |
| D-NOVA-6 | Regra do piloto de IA: o voo assistido nunca vale para a IA (Q1); a IA não substitui o piloto automático do jogador; num apoio da SEQ vale só a `D-34`. Plano A do helicóptero de apoio: piloto automático do `AER` sem jogador, IA só nas metralhadoras |
| D-NOVA-7 | Extensão da `D-47`: no máximo uma sessão de voo "solta" (sem o jogador a bordo), mesmo teto de 0,3 ms, sem traçado por quadro, só para o apoio da SEQ-02 e a saída do piloto na TRC-02 |
| D-NOVA-8 | Barragem sem IA: projétil (não o item) por `ProjectileMoveComponent.Launch` ou detonação por `BaseTriggerComponent.OnUserTriggerOverrideInstigator`, instigador = jogador; crédito `SUPPORT` (0,5) por janela de posição e tempo |
| D-NOVA-9 | Caixa de suprimentos = arsenal da facção sem custo de suprimentos (lição do E11), no chão aos 20 s com fumaça, vida de 300 s, recarga de kit por proximidade |
| D-NOVA-10 | Troca voluntária: reativar a IA e mover o corpo antigo explicitamente (`ActivateAI`, `AddAIEntityToGroup` e `ARC_Squad.m_aMembers` por `MoveMember`), qualquer que seja o método de posse |
| D-NOVA-11 | Kits = prefab de personagem da função no catálogo (atirador e sapador em listas de kit próprias); aplicação por corpo novo ou transferência, escolhida na P-K1 |
| D-NOVA-12 | Esquadrão comprado: vagas gerais sem o teste de equilíbrio, nunca a reserva do TRC-05, `FreeBudgetFor` uma vez, recusa sem débito; segue o jogador e não recebe ordens |
| D-NOVA-13 | Sequência conta só personagens com crédito `DIRECT`/`DOWNED_LATER`; recomeça em ciclos de 10 |
| D-NOVA-14 | Fim da escaramuça sem pausa: o diretor para de criar e de dar ordens; a tela oferece recomeçar e contraofensiva (30% pelo lado mais longe do jogador) |

**Riscos**

| Marcador | Risco | Mitigação |
|---|---|---|
| R-NOVO-1 | Nem `Launch` nem a detonação funcionam com o projétil criado por script | P-S1; plano C: explosão por um prefab de efeito de explosão com dano (`rdb_lookup` de `Explosion`), sem crédito direto |
| R-NOVO-2 | O prefab do projétil não é legível do item da granada | Constantes por facção em `ARC_Resources.c` |
| R-NOVO-3 | O corpo antigo fica parado ou é apagado pelo respawn vanilla | P-T1; `SET_CONTROLLED` só na voluntária |
| R-NOVO-4 | Helicóptero sem piloto: motor desliga ou a simulação briga com o `PHYSICS` | P-H2 com a `fase-2/E0`; plano C abstrato |
| R-NOVO-5 | Kit por corpo novo: posse lenta ou rosto novo incomoda; por transferência: itens faltando | P-K1 e QT-NOVA-3 |
| R-NOVO-6 | Classificação de veículo erra em conteúdo de mod (helicóptero armado como transporte) | Dump P-C3; tokens; linha some se não houver |
| R-NOVO-7 | A frente não anda (0 capturas) | `Summary`; ajuste do planejador só se medido |
| R-NOVO-8 | Facção com 1–2 setores não consegue nascer e "perde" por fome | `lastStandSectors` com `strict = false` |
| R-NOVO-9 | Veículos comprados se acumulam | Limite de 3 e `RegisterAbandoned` |
| R-NOVO-10 | Tecla da troca voluntária não chega no assento do piloto | P-K2; entrada na roda |
| R-NOVO-11 | Nomes de localidade vêm como chave de tradução ou não existem com o mapa fechado | `WidgetManager.Translate`; ler na primeira abertura do mapa |
| R-NOVO-12 | Compra de kit vira cura | Copiar vida e kit médico do `WND` para o corpo novo |

**Questões ao usuário** (cada uma com padrão em uso)

| Marcador | Pergunta | Padrão |
|---|---|---|
| QT-NOVA-1 | Helicóptero de apoio: real (voa e atira) ou abstrato (rajadas simuladas)? Só perguntar depois da `fase-2/E0` | Real, se a E8 for possível |
| QT-NOVA-2 | Saindo do piloto no ar, a aeronave segue a órbita por 2 min e pousa, ou pousa logo? | Segue a órbita se estava em órbita; senão pousa |
| QT-NOVA-3 | Comprar um kit: trocar por um soldado novo com o kit (rosto muda, ~1 s) ou trocar só o equipamento do soldado atual? Só se a P-K1 aprovar as duas | O que passar na P-K1; empate: só o equipamento |
| QT-NOVA-4 | A caixa de suprimentos aparece no chão com fumaça, ou desce do céu em 4 s? | No chão, com fumaça |

## (3) Chaves de configuração propostas (padrões)

```
modules.frt = true, modules.req = true, modules.seq = true
logging.frt / logging.req / logging.seq = "INFO"

front.captureRatio = 2.0            front.captureTimeSec = 45
front.captureGraceSec = 2           front.minPresence = 2
front.playerWeight = 3              front.airborneIgnoreAglM = 10
front.encircleNeighbors = 8         front.maxSectors = 300
front.namesEnabled = true           front.nameMaxDistM = 400
front.notifyRadiusM = 1000          front.lastStandSectors = 2
front.offerCounterOffensive = true  front.counterOffensiveFrac = 0.3
front.mapDraw = true                front.mapFillAlpha = 0x50
front.blinkPeriodSec = 1.0

req.startPoints = 1000              req.earnMultiplier = 1.0
req.earnInfantry = 100              req.earnCrewOrLight = 250
req.earnArmor = 750                 req.earnAir = 1000
req.earnSector = 500                req.earnSquadSector = 250
req.earnMission = 750               req.earnRevive = 150
req.notifyGroupSec = 10             req.buyMinEnemyDistM = 100
req.vehicleDropMaxM = 50            req.helipadSearchM = 1500
req.airOpenMaxM = 150               req.maxLiveVehicles = 3
req.kitApply = "BODY"               (BODY | TRANSFER; P-K1)
req.price.* (tabela da F10 da pauta)

seq.thresholds = [3, 5, 7, 10]      seq.cycleAfterMax = true
seq.aimMaxRange = 1500              seq.confirmNearM = 100
seq.supportCreditFactor = 0.5
seq.droneDurationSec = 45           seq.droneRadiusM = 300
seq.droneMaxMarks = 12              seq.droneAnnounceSec = 15
seq.barrageShells = 8               seq.barrageSpreadM = 40
seq.barrageDelaySec = 10            seq.barrageIntervalSec = 1.5
seq.barrageMode = "LAUNCH"          (LAUNCH | TRIGGER; P-S1)
seq.barrageDropHeightM = 250
seq.supplyDelaySec = 20             seq.supplyLifetimeSec = 300
seq.supplyRefillRadiusM = 5         seq.supplyFallSec = 0
seq.heliMode = "AUTOPILOT"          (AUTOPILOT | AI_PILOT | ABSTRACT | OFF; OFF até a E8)
seq.heliDurationSec = 90            seq.heliOrbitRadiusM = 300
seq.heliAltitudeM = 150             seq.heliCrew = 2

swap.voluntaryEnabled = true        swap.voluntaryCooldownSec = 30
swap.voluntaryEnemyBlockEnabled = true   swap.voluntaryEnemyBlockM = 50
swap.voluntaryFromPilot = "REFUSE_AIRBORNE"   (REFUSE_AIRBORNE | AUTOPILOT; AUTOPILOT na E8)
swap.heliHandoffOrbitSec = 120
possession.voluntaryMethod = ""     (vazio = o mesmo de possession.method; plano B da P-T1)

debugging.phase4Probe = false
```
