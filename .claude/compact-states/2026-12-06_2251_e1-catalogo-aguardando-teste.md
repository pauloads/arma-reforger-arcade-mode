# Snapshot de sessão — E0 e EM aceitas e commitadas, E1 escrita e aguardando teste

- **Data:** 2026-12-06 22:51
- **Diretório:** C:\Users\Paulo\dev\game\arma-reforger-arcade-mode
- **Branch/commit:** master. Último commit: `1811d88 feat: E0 (fundação) e EM (port do CLD_RIS, escopo D-44)`, sobre `738b931 docs`. Todo o trabalho da E1 está sem commit.

## Objetivo
Implementar o mod ArcadeSkirmish (Arma Reforger 1.9) seguindo `docs/tecnica/`, Fase 1, na ordem E0 → EM → E1…E9. As fases 2 a 6 estão só esboçadas em `03-roteiro-de-fases.md`.
- E0 e EM: aceitas pelos testes de gameplay do usuário.
- E1 (catálogo de conteúdo): escrita e compilando, aguardando o teste de gameplay.

Objetivo de sessão (`/goal`, já atendido): "entregar uma versão jogável e debugavel com um roteiro de testes de gameplay ( é mais interessante testar jogando )". Isso fixa o estilo: cada etapa deve ser testável jogando, com um roteiro em `docs/tecnica/fase-1/roteiro-gameplay.md`.

## Pedidos e decisões do usuário
- O usuário só faz testes de gameplay; o agente compila e cria os recursos (CLAUDE.md e memória `only-gameplay-tests`).
- "Lembre-se, leituras pesadas com modelos mais baratos." Leituras pesadas vão para agentes Haiku (memória `subagent-model-choice`).
- "Lembre-se de criar um catálogo de fácil acesso para essas esses valores que você precisa buscar no código fonte… uma espécie de banco de dados onde você pode buscar pelo que precisa, pondere sobre isso." Resultado: `tools/vanilla.py` e a memória `durable-lookup-indexes.md`.
- O aceite da EM: "Tudo funcionou. Está legal. Controle da viatura blindada funciona, dispara, recarrega. O menu com F10 abre, o ESC fecha, o personagem para quando o menu está aberto. Todo o roteiro de teste parece ok."
- "faça um commit": feito (`1811d88`), sem `.claude/`.
- "Beleza, vamos prosseguir para a E1."
- Pediu e recebeu, só no chat, uma tabela com o roteiro de implementação do mod inteiro (Fase 1, E0–E9 com status, e Fases 2–6).
- Regras anteriores, ainda valendo: sem teclado numérico (debug em F3/F4/F5/Delete); CLD_RIS fora do `jogar.bat` durante o desenvolvimento; escopo D-44 da EM ("Direção e mira da torre, somente a loja sem o sistema de pontos e somente veiculos"); commit só quando pedido; nunca editar o CLD_RIS; nunca digitar GUID de memória.

## Concluído
- **Build jogável e fácil de depurar:**
  - `tools/jogar.bat` passa `-arcDebug`.
  - `ARC_Runtime.Init`: `System.IsCLIParam("arcDebug")` força `debugging.enabled`, e o log ganha a linha `[ARC][CORE] Config: debug=… veh=… shp=… …`.
  - `tools/log.sh` resume o último log: linhas `[ARC]`, exceções com quadro do ARC (ignora `ARC_Hooks.c:N Function OnUpdate`) e aviso se o ArcadeSkirmish não estava carregado. A variável `ARC_LOG_FILE` troca o arquivo.
- **Textos `legacy.*` em pt_br** com acentos; a ajuda da loja não cita mais Num7/Num1.
- **Teste de fumaça feito pelo próprio agente** (log `logs_2026-12-06_22-08-24`): runtime, SHP, VEH, HUD e core subiram; boas-vindas disparada; nenhuma exceção do ARC.
- **Teste 3b da E0 respondido:** o `ReadValue` tolera campos ausentes; o `config.json` antigo foi regravado com as seções novas. Registrado no fim de `E0-fundacao.md`.
- **EM aceita** (log `22-24`): loja com 31 de 42 veículos; compras do BTR-70 e do BMP-1; recarga +50 duas vezes; uma vez "Arma sem carregador" no BMP-1 (comportamento do original). O registro de aceite está no fim de `EM-migracao-cld-ris.md`.
- **Roteiro** `docs/tecnica/fase-1/roteiro-gameplay.md`: passos 1–17 (E0 e EM) e a seção E1, passos 18–20.
- **Commit `1811d88`.**
- **E1 escrita, compilando ("RESULTADO: OK", log do Workbench `22-44-51`):**
  - `Content/ARC_ContentRules.c`: `ARC_ERole`, `ClassifyCharacter`, `IsTransport`, `BaseName`, `HasToken`, `RoleName`.
  - `Content/ARC_ContentCatalog.c`: `ARC_FactionContent` (com `PickRole`, `RoleForSlot`, `BuildSquadComposition(size, out, outRoles=null)`) e `ARC_ContentCatalog` (`Build`, `Find`, `GetEnemiesOf`, `GetDefaultPlayerFaction`, `GetDefaultEnemyFaction`, `SummaryLine`, `DumpSummary`, `DumpFaction`, `DumpEnums`).
  - `ARC_Core`: `m_Content` montado no `Init` logo depois de `m_Registry.Build`; getter `GetContent()`.
  - `ARC_Debug`: o F3 cria o soldado de teste pelo catálogo, na ordem de um esquadrão de 8, e notifica `debug.test_soldier`; se faltar catálogo, volta para os prefabs fixos com aviso `debug.catalog_empty`. O F5 mostra um `SummaryLine` por facção e grava no log `DumpEnums`, `DumpFaction` da facção do jogador e uma composição de 8.
  - Chaves de localização novas: `debug.test_soldier`, `debug.catalog_empty`, `cat.no_factions`.
  - O registro de implementação da E1 está preenchido em `E1-catalogo-de-conteudo.md`: enums, tabela rótulo → papel e 5 desvios.
- **CAT-T0 resolvida pelo fonte vanilla:** `EEntityCatalogType.CHARACTER = 20`, `VEHICLE = 30`; rótulos `ROLE_*`, `VEHICLE_*` e `TRAIT_UNARMED/REFUELING/REPAIRING/REARMING` (todos conferidos no enum).
- **`tools/vanilla.py`:** `extract`, `build`, `enum`, `class [--all]`, `find`, `grep [--glob] [--limit]` e `info`. A pasta `vanilla/` (62 MB, 7.650 arquivos) e o `vanilla/index.db` (8.188 classes, 41.736 métodos, 628 enums, 5.096 valores de enum) foram gerados. O `.gitignore` foi criado com `vanilla/`. Documentado no CLAUDE.md (Sources of truth, item 2).

## Estado atual
A E1 compila e não foi testada no jogo. O usuário recebeu o pedido para fechar o jogo (que estava aberto com o build antigo, PID 93400 na hora), reabrir pelo `tools\jogar.bat` e fazer os passos 18–20 do roteiro:
- 18: F5 mostra uma linha por facção; pelo menos US, USSR e FIA, com R > 0.
- 19: F3 oito vezes: 1/8 LEADER, 2/8 MACHINEGUNNER, 3/8 ANTITANK, 4/8 MEDIC, depois RIFLEMAN ou OTHER; sem tripulante, piloto, civil nem desarmado.
- 20: F4 assume o último soldado criado.

A última resposta ao usuário foi a tabela do roteiro geral; depois ele rodou o /pre-compact.

## Próximos passos
1. Quando o usuário trouxer o resultado da E1, rodar `bash tools/log.sh 200` e conferir:
   - `Content: N eligible factions`;
   - as linhas `Faction X (...) L=.. R=..`;
   - `Debug composition`;
   - que não há exceções do ARC.
   Se houver `Content: faction X skipped, no character catalog` para as facções vanilla, investigar (os rótulos podem não vir pelo `GetEditableEntityLabels`, e então só o nome decide). Corrigir e recompilar com `powershell -File tools/compilar.ps1`.
2. Com a E1 aceita: anotar o aceite no registro da E1 e propor um commit (só fazer quando o usuário pedir).
3. Começar a E2 (`docs/tecnica/fase-1/E2-area-e-setores.md`):
   - ler antes `README`, `00`, `01` e o apêndice A, delegando leituras pesadas a Haiku;
   - consultar as APIs primeiro com `tools/vanilla.py`;
   - acrescentar a seção E2 ao `roteiro-gameplay.md`, testável jogando.
4. Pendências que não bloqueiam:
   - testes de ouro da EM 10 (com o CLD_RIS) e 12 (desligar módulos), não rodados;
   - "Loadout manager is missing" no log;
   - remapear as teclas herdadas do CLD_RIS no futuro;
   - o `.claude/compact-states/` continua não rastreado (dá para pôr no `.gitignore`, se o usuário quiser).

## Arquivos tocados
| Arquivo | Ação | Resumo da mudança |
|---|---|---|
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_Runtime.c | editado (commitado) | `-arcDebug` e linha de log `Config:` |
| tools/jogar.bat | editado (commitado) | `-arcDebug` |
| tools/log.sh | criado (commitado) | Resumo do log do ARC |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_LocTable.c | editado | Acentos nos `legacy.*` (commitado); depois `debug.test_soldier`, `debug.catalog_empty` e `cat.no_factions` (sem commit) |
| docs/tecnica/fase-1/roteiro-gameplay.md | criado e editado | Passos 1–17 (commitado); seção E1, passos 18–20 (sem commit) |
| docs/tecnica/fase-1/E0-fundacao.md | editado (commitado) | Resultado do teste 3b |
| docs/tecnica/fase-1/EM-migracao-cld-ris.md | editado (commitado) | Desvios 7 e 8, ferramentas e aceite da EM |
| CLAUDE.md | editado | `tools/log.sh` e o roteiro (commitado); seção do `tools/vanilla.py` e fontes de verdade renumeradas (sem commit) |
| ArcadeSkirmish/scripts/Game/ARC/Content/ARC_ContentRules.c | criado | CAT-T1 |
| ArcadeSkirmish/scripts/Game/ARC/Content/ARC_ContentCatalog.c | criado | CAT-T0, CAT-T2 e CAT-T3 |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_Core.c | editado | `m_Content`, `Build()` no `Init` e `GetContent()` |
| ArcadeSkirmish/scripts/Game/ARC/Core/ARC_Debug.c | editado | F3 pelo catálogo (`m_iSquadSlot`, `TEST_SQUAD_SIZE = 8`); F5 com resumo e dumps |
| docs/tecnica/fase-1/E1-catalogo-de-conteudo.md | editado | Registro de implementação preenchido |
| tools/vanilla.py | criado | Extrator e índice SQLite do código vanilla |
| .gitignore | criado | `vanilla/` |
| ArcadeSkirmish/resourceDatabase.rdb | modificado pelo Workbench/jogo | Regerado automaticamente, não mexer à mão |
| ~/.claude/projects/…/memory/durable-lookup-indexes.md e MEMORY.md | criado/editado | Memória de feedback |

## Ambiente e comandos
- Compilar: `powershell -File tools/compilar.ps1`. Confie só na linha "RESULTADO: OK/FALHOU"; os avisos de obsolescência do `SCR_Json*` são esperados.
- Rodar o jogo: `cmd //c "tools\\jogar.bat"`, que o agente pode lançar para teste de fumaça. Para esperar o log, use o padrão em background: um laço até `grep "Runtime created"` no `script.log` do log mais novo. Não feche o jogo do usuário sem pedir; para conferir, use `tasklist //FI "IMAGENAME eq ArmaReforgerSteam.exe"`.
- Log: `bash tools/log.sh [N]`. Logs ficam em `C:\Users\Paulo\Documents\My Games\ArmaReforger\logs\<data>\script.log`.
- API vanilla: `python tools/vanilla.py enum|class|find|grep …`. Depois de atualizar o jogo, rode `python tools/vanilla.py extract` (~27 s).
- GUIDs: `python tools/rdb_lookup.py …`.
- Profile: `C:\Users\Paulo\Documents\My Games\ArmaReforger\profile\ArcadeSkirmish\config.json`, já com as seções novas e `debugging.enabled = true`.

## Erros, tentativas e lições
- O log de 21:33 não tinha ARC: o jogo foi aberto sem o `jogar.bat`. O `log.sh` agora avisa disso.
- O filtro de exceções tinha falso positivo: toda pilha de update passa por `ARC_Hooks.c:12 Function OnUpdate`. Esse quadro passou a ser excluído.
- O primeiro `sed` de edição do awk não casou (escape); foi refeito com a ferramenta Edit.
- O fonte vanilla extraído antes estava em pasta temporária (`AppData/Local/Temp/claude/f9f9…/scratchpad/src`) e podia sumir. Agora fica em `vanilla/` no repositório (ignorado pelo git).
- O agente Haiku de pesquisa demorou ~5,6 min e consumiu 83k tokens. Com o `vanilla.py`, isso não é mais necessário para APIs e enums.

## Questões em aberto
- Resultado do teste E1 (passos 18–20).
- Os rótulos de função chegam pelo `SCR_EntityCatalogEntry.GetEditableEntityLabels` nas entradas de catálogo de personagem? O fonte indica que sim; se não chegarem, a classificação por nome assume.
- O notify mostra no máximo 4 linhas: com muitas facções de mods, o F5 enfileira as demais. O log tem tudo.

## Trechos essenciais
- Valores reais: `EEntityCatalogType`: `NONE=0, OBJECT=10, CHARACTER=20, VEHICLE=30, GROUP=40, COMPOSITION=50, ITEM=60, SYSTEM=70, WEAPONS_TRIPOD=80, RESPAWN_LOADOUT=90, SUPPLY_CONTAINER_ITEM=100`. `ROLE_ANTITANK=40 … ROLE_RIFLEMAN=46`; `ROLE_GUARD=141`; `TRAIT_UNARMED=22`.
- Assinaturas conferidas no fonte:
  - `SCR_EntityCatalog SCR_Faction.GetFactionEntityCatalogOfType(EEntityCatalogType, bool printNotFound = true)`;
  - `int SCR_EntityCatalog.GetEntityList(notnull out array<SCR_EntityCatalogEntry>)`;
  - `ResourceName SCR_EntityCatalogEntry.GetPrefab()`;
  - `int GetEditableEntityLabels(notnull out array<EEditableEntityLabel>)`;
  - `bool Faction.IsFactionEnemy(Faction)`;
  - `static proto string FilePath.StripPath/StripExtension`;
  - `bool System.IsCLIParam(string)`.
