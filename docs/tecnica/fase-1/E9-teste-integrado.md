# E9 — Arland, teste integrado, desempenho e estabilidade

> **Objetivo:** fechar a Fase 1: segundo mapa (Arland), limpeza do código de teste, medição de desempenho e estabilidade, e verificação registrada de todos os critérios de aceite da fase.
> **Requisitos:** todos os da Fase 1; RNF-01, RNF-03, RNF-08.
> **Depende de:** E0–E8.

---

## H-06 — Mundo de Arland (humano)

Igual ao H-04, com estas diferenças:

1. Mundo pai: `worlds/Arland/Arland.ent` (`{A9806AF617972E97}`). Sub-cena salva como `ArcadeSkirmish/worlds/ARC/ARC_Arland.ent`.
2. Na tabela de prefabs do H-04, trocar:
   - `SCR_AIWorld_Eden.et` por `Prefabs/AI/SCR_AIWorld_Arland.et` (`{01DC74137CFDDB6A}`);
   - `MapEntity_Everon.et` por `Prefabs/World/Game/Arland/MapEntity_Arland.et` (`{66FBC1063149819B}`).
3. `ARC_StagingPoint` em terreno aberto perto do centro da ilha.
4. Os demais itens do H-04 (game mode, facções, percepção, câmera, hora e clima) ficam iguais.

## H-07 — Cabeçalho de missão de Arland (humano)

Igual ao H-05: `ARC_Arland.conf`, **World** = `ARC_Arland.ent`, **Name** = `Arcade Skirmish — Arland`.

## E9-T1 — Limpeza do código de teste

1. Apagar `UI/ARC_TestPage.c` e qualquer referência a ela.
2. Conferir os padrões em `ARC_Config`: `debug.enabled = false`, `debug.autoStart = false`, `log.level = "INFO"`, todos os módulos ligados, `possession.method` = o método decidido no teste 8 da E0.
3. Procurar `Print(` no código do mod: todo log passa por `ARC_Log` (exceto dentro do próprio `ARC_Log`).
4. Procurar `TODO` e `FIXME`: resolver ou registrar no "Registro de implementação" com o motivo.
5. Compilar: 0 erros e 0 avisos novos do mod.

## E9-T2 — Linha de saúde no log

Em `ARC_Core`, com a escaramuça em `RUNNING`, a cada **300 s** registrar uma linha `Info("CORE", ...)`:

```
Health t=<min> alive=<A>/<B> total=<n>/<teto> squads=<n> cleanup=<n> chars=<n> vehicles=<n> wp=<n>
```

- `chars` e `vehicles`: contagem de **todas** as entidades de personagem (`ChimeraCharacter`) e de veículo (entidade raiz com `SCR_BaseCompartmentManagerComponent`) num raio de `raio + 2000 m` do centro, com `GetGame().GetWorld().QueryEntitiesBySphere(...)`. Isso mede acúmulo real, inclusive de corpos que o cleanup não conhece. Chamada única a cada 5 minutos: custo aceitável.
- `wp`: soma de `m_aWaypoints.Count()` de todos os esquadrões (detecta waypoints vazando).

## E9-T3 — Congelamento para medir desempenho (RNF-01)

Novo campo em `ARC_CfgDebug`: `float freezeAfterSec = 0;` (0 = desligado).

- Se `> 0`, quando `Now() - início da escaramuça >= freezeAfterSec`, o core entra em **congelado**: nenhum módulo recebe `Tick` e a UI do mod continua. Os soldados continuam existindo e a IA da engine continua agindo. Log `Warn("CORE", "Frozen for profiling")`.
- Assim, a mesma cena (mesmos soldados) é medida com e sem a lógica do mod.

## E9-T4 — Protocolos de teste (humano, com o agente preparando os arquivos de configuração)

Para cada protocolo, o agente escreve o `config.json` e o `settings.json` necessários numa pasta de exemplos `tools/testes/<protocolo>/` e o humano copia para `$profile:ArcadeSkirmish/` antes do teste. Depois, o agente lê o `script.log` (comandos de filtro em `00-processo-e-regras.md`, seção 6) e preenche os resultados.

### P1 — Partida integrada em Everon (30 min)

Configuração padrão, intensidade média, raio 800, centro = posição atual perto de Montignac.

Roteiro do jogador:

1. Iniciar pela página de configuração (medir: início ≤ 10 s).
2. Comandar o esquadrão com os 7 comandos ao longo da partida (pelo menos uma vez cada).
3. Morrer pelo menos 5 vezes: 3 com troca manual, 1 com "mais próximo da frente", 1 com troca automática (ligar no F11 no meio da partida).
4. Ficar 2 minutos parado num setor de retaguarda, sem contato (critério de ESC-05). Fazer três vezes: uma em terreno aberto, outra atrás de um morro ou dentro de uma construção e outra rodando de veículo pela retaguarda (com a direção herdada, 400 m passam em cerca de 25 s). Anotar nas duas se o jogador **percebeu** a ação chegar em até 90 s (`D-09`). Se não percebeu atrás do relevo, registrar no relatório: é o gatilho para reabrir a definição de contato com linha de visão.
5. Olhar pela luneta para um setor inimigo por 3 minutos (critério de ESC-02).
6. Reiniciar pelo F10 uma vez, com outra intensidade.

### P2 — Partida em Arland (15 min)

`ARC_Arland`, intensidade alta, centro = Aleatório. Roteiro resumido: iniciar, lutar, morrer duas vezes, comandar o esquadrão. Verifica RNF-08 (segundo mapa oficial, navmesh próprio).

### P3 — Desempenho (RNF-01)

1. Everon, intensidade média, `debug.freezeAfterSec = 240`.
2. O jogador fica num ponto fixo, olhando numa direção fixa (anotar o lugar), sem atirar.
3. Ler o FPS médio (contador de FPS do Steam ou o da ferramenta que o humano preferir, sempre o mesmo) por 60 s **antes** do congelamento (entre 150 s e 210 s de partida) e por 60 s **depois** (entre 260 s e 320 s).
4. **Critério:** FPS antes ≥ 85% do FPS depois (o mod custa no máximo 15%). Anotar a máquina usada. Se ela for mais fraca que a de referência (RTX 3070, 32 GB), o critério continua sendo relativo.
5. Se falhar: com `log.level = "DEBUG"`, ver a quantidade de traçados por tick (Num6) e reduzir `performance.maxTracesPerTick` e `performance.squadsPerTick`. Registrar os valores finais.

### P4 — Estabilidade (RNF-03, 2 h)

1. Everon, intensidade **alta**, `assists.autoSwap = true` (o jogo segue sem intervenção quando o jogador morre), `debug.autoStart = true`.
2. Deixar rodando 2 horas. O humano anota a memória do processo (Gerenciador de Tarefas) no início (5 min) e no fim.
3. **Critérios:**
   - sem travamento e sem erro de script do mod no log;
   - nas linhas `Health`, `chars` e `vehicles` não crescem continuamente: a média da última meia hora não passa da média da primeira meia hora (depois do povoamento) em mais de 20%;
   - `wp` fica limitado (no máximo 3 por esquadrão);
   - memória final ≤ memória inicial + 25% (estimativa de "sem crescimento contínuo"; registrar os valores).

### P5 — Regressão das funcionalidades herdadas (RNF-07, `D-40`)

Rodar **sem o `CLD_RIS`** (o `jogar.bat` já não o carrega desde a LEG-T8), em dois contextos: (a) numa escaramuça em Everon; (b) num cenário vanilla, sem escaramuça (`D-37`).

1. Repetir os testes de ouro 1 a 9 e 11 da etapa EM. Todos passam como na EM.
2. Em terceira pessoa, morrer e trocar de corpo (manual e automática): o novo corpo continua em terceira pessoa. Repetir em primeira pessoa. (Só no contexto a.)
3. **Troca de corpo no posto de artilheiro** (contexto a): dirigindo pela direção herdada e com a mira travada (Shift), morrer ou trocar de corpo. O veículo antigo não fica acelerado sem dono, a mira solta e o novo corpo controla normalmente.
4. Mirar e atirar em terceira pessoa a pé por 1 minuto: sem diferença em relação ao jogo sem o mod.
5. Abrir a loja (F6) durante a escaramuça, comprar um veículo vazio e conferir que os pontos começaram em 1.000 no início da escaramuça (o saldo de antes não entrou, `D-41`).

## Critérios de aceite da Fase 1 (preencher)

| Requisito | Critério (resumo da especificação funcional) | Como verificar | Resultado | Data |
|---|---|---|---|---|
| ESC-01 | Escaramuça começa em ≤ 10 s; ponto na água é recusado | P1 passo 1; E5 teste 3 | | |
| ESC-02 | Nenhum soldado aparece do nada na visão, inclusive pela luneta | P1 passo 5; E3 testes 2 e 3 | | |
| ESC-03 | Teto rígido sem exceção (`D-34`); equilíbrio; motorizados; limpeza | E3 testes 4–7; E6 teste 8; nas linhas `Health` do P4, `total` nunca passa do teto | Parcial: teto OK no P4 (máximo 64/70 em 2 h); equilíbrio, motorizados e limpeza aguardam o usuário | 07/12/2026 |
| ESC-04 | Ordens coerentes com a frente; foco ≥ 70% perto do jogador | E4 testes 1–3 | | |
| ESC-05 | Sem contato por 60 s → inimigo a < 400 m em ≤ 90 s | P1 passo 4; E4 teste 4 | | |
| TRC-01 | Troca em ≤ 2 s, mesmo modo de câmera; troca automática | P1 passo 3; E6 testes 1–3 | OK (usuário): ao morrer, assume outro soldado; troca medida em 0,014 s no log | 07/12/2026 |
| TRC-03 | Só elegíveis; tripulação de veículo elegível | E6 teste 4 | | |
| TRC-04 | Corpo deixado segue a limpeza | E6 teste 5 | | |
| TRC-05 | Sem aliados → reforço em 10 s (com vaga no teto; sem vaga, aviso `swap.reinforce_delayed` e espera, `D-34`) | E6 testes 6 e 8; maior valor de `Reinforcement after` no P1 | | |
| INF-03 | 7 comandos a pé e em veículo; alcance de 800 m | P1 passo 2; E7 testes 1–8 | OK (usuário): "Atacar" e "Suprimir" funcionam, com o plano B ligado por padrão (`D-52`; na primeira rodada, "Atacar" falhou, `R-11`) | 08/12/2026 |
| PRG-04 (parcial) | Menu único, salvo no perfil, mudança durante a partida | E8 testes 1–3 | | |
| RNF-01 | Custo ≤ 15% de FPS | P3 | Desvio aceito (`D-58`): o usuário avaliou o desempenho como aceitável, sem medir FPS | 08/12/2026 |
| RNF-03 | 2 h sem travar nem acumular | P4 | OK (agente, sem jogador; a troca automática não foi exercitada porque o jogador não morreu) | 07/12/2026 |
| RNF-07 | Funcionalidades herdadas intactas (direção, mira, loja, conserto, HUD, chat), em qualquer cenário | EM testes 1–12; P5 | OK (usuário): loja, mira em terceira pessoa, torre e direção pelo posto de artilheiro | 07/12/2026 |
| RNF-05 | Cada módulo desligável sem erro | E0 teste 4; repetir P2 com `modules.inf = false` e depois com `modules.trc = false` (5 min cada) | OK (agente, `tools/fumaca.sh`) | 07/12/2026 |
| RNF-08 | Everon e Arland | P1, P2 | Parcial: Arland inicia e povoa (agente); P1 e P2 aguardam o usuário | 07/12/2026 |
| RNF-09 | Arquivo corrompido não impede o jogo | E0 teste 3; E8 teste 3 | | |

## Definição de pronto da Fase 1

1. Todas as linhas da tabela acima com resultado "OK", ou com desvio aceito pelo usuário e registrado em `02-decisoes-riscos-questoes.md`.
2. "Registro de implementação" preenchido em todas as etapas E0–E9 e EM.
3. Riscos `R-01`, `R-03`, `R-05` e `R-11` atualizados com o que foi observado.
4. O README do addon (`ArcadeSkirmish/README.md`, criado nesta tarefa) explica: como instalar, teclas (F10, F11, T e as herdadas: F6, F7, F8, F9, PgUp/PgDn, Home/End, `-`/`=`, Num1/3/7/9, W/A/S/D no posto de artilheiro, Shift, Caps Lock, R), onde ficam os arquivos de configuração e que o `CLD_RIS` não deve mais ser carregado (se for, o mod desliga as funcionalidades herdadas e avisa).

## Registro de implementação

**Parte do agente feita em 06/12/2026.** Compila ("RESULTADO: OK") e o `resourceDatabase.rdb` foi regenerado. Os protocolos P1–P5 aguardam o usuário (roteiro, passos 65–71); FPS, memória e a tabela de critérios de aceite serão preenchidos com os resultados.

- **H-06/H-07 feitos pelo agente:** `worlds/ARC/ARC_Arland.ent` (sub-cena de `Arland.ent`), `ARC_Arland_Layers/default.layer` (as mesmas entidades do Eden, com `SCR_AIWorld_Arland.et`) e `Missions/ARC_Arland.conf`. `ARC_StagingPoint` em (2094, 53.8, 2940), na fazenda do aeródromo. Coordenada tirada do `GM_Arland.ent` vanilla (`Slots_Airfield_Farm`).
- **Navmesh (achado desta etapa, R-03):** os prefabs `SCR_AIWorld_Eden.et` e `SCR_AIWorld_Arland.et` trazem **vazios** os arquivos dos navmeshes `Soldiers` e `BTRlike`. Só o `LowRes` vem preenchido. Os mundos da Bohemia (GM, Combat Ops) preenchem esses arquivos na própria cena. Os dois layers do mod agora sobrescrevem os componentes `{5584F30E67F617AD}` (Soldiers) e `{5584F30EEFEE1223}` (BTRlike) com os `.nmn` do Game Master (`GM_Eden.nmn`/`GM_Eden_vehicles.nmn`, `GM_Arland.nmn`/`GM_Arland_vehicles.nmn`), copiados de `Configs/Navmesh/Navmesh_GM_*.conf`. Sem isso, a IA do `ARC_Eden` provavelmente não andava. A confirmação vem do teste (passos 65–66): o `Warn` do `ARC_PositionFinder` só detecta o componente ausente, não arquivos vazios, então não serve de prova.
- **E9-T1:** `UI/ARC_TestPage.c` e a chave `ui.test_page_title` apagados. Nenhum `Print(` fora do `ARC_Log` e nenhum `TODO`/`FIXME`. Padrões conferidos: `debugging.enabled = false`, `autoStart = false`, `logging.level = "INFO"`, todos os módulos ligados, `possession.method = "REQUEST_SPAWN"` (decisão do teste 8 da E0).
- **E9-T2:** linha `Health` a cada 300 s no `ARC_Core.LogHealth`. O `wp=` vai fora do `string.Format`, que aceita no máximo 9 argumentos.
- **E9-T3:** `debugging.freezeAfterSec`, com o log `Frozen for profiling`.
- **E9-T4:** em vez de arquivos completos para copiar, cada protocolo tem um patch (`tools/testes/<protocolo>/config.patch.json` e `settings.patch.json`), aplicado no perfil por `tools/testes/aplicar.py`, que guarda os originais e os restaura com `--restaurar`. O usuário só joga.
- **Ferramentas novas:** `tools/empacotar.ps1` (regenera o `.rdb`, mostra só os erros do mod) e `tools/jogar-arland.bat`; o `jogar.bat` aceita o mundo em `ARC_WORLD`.
- `ArcadeSkirmish/README.md` com instalação, teclas reais (F8 e F9 não existem: saíram com o escopo D-44) e arquivos de configuração.

### Teste de fumaça do agente (06–07/12/2026, Everon e Arland com `-arcAutoStart`)

O agente abriu o jogo e leu o log. Isso revelou dois defeitos que impediam a escaramuça, ambos corrigidos:

1. **Catálogo com 0 facções (E1):** o `FactionManager_Editor` traz US, USSR e FIA com `m_bIsPlayable 0` (o Game Master as liga depois). O filtro `IsPlayable()` da E1 descartava todas. Removido: a elegibilidade fica com o catálogo de personagens e com o par hostil. Resultado: 5 facções elegíveis (com as do RHS), US contra FIA.
2. **Surgimento recusado por navmesh:** o navmesh `Soldiers` é carregado por streaming. Longe do jogador, ou nos primeiros segundos, `GetReachablePoint` falha mesmo em terreno válido. Agora, se o tile não estiver carregado, o `ARC_PositionFinder` pede o carregamento (`LoadTileIn`) e aceita o ponto. Com o tile carregado e sem ponto alcançável, continua recusando. O diagnóstico no log (`Navmesh diag`, duas vezes, com 30 s de intervalo) mostrou `player point reachable=0` aos 3 s e `=1` aos 70 s. O override de navmesh nos layers é o mesmo padrão do mod FreedomFighters (Workshop).

Depois disso: preenchimento inicial com US 16 e FIA 15, ondas, ordens reatribuídas ao fim de cada ordem, desvio por falta de contato aos 60 s, início em cerca de 100 ms. 3. **Motorizados viravam infantaria** ("Motorized squad without driver"): o `GetInVehicle` com teleporte do vanilla registra o ocupante só depois, e o `GetOccupant()` checado no mesmo quadro voltava nulo. Agora vale o retorno do `SpawnCharacterInCompartment` para o assento do piloto. No teste com intensidade extrema surgiram esquadrões com `motorized=1`. A UAZ com menos de 4 assentos livres continua caindo para infantaria, pela regra `minSeats`.

4. **Equilíbrio travava o povoamento** (Arland, 8 contra 7): corrigido com a folga de um esquadrão. Ver o registro da E3.

**Verificações automáticas (`tools/fumaca.sh`, 07/12/2026):**
- RNF-05: Arland com `modules.inf = false` e depois com `modules.trc = false`, sem erro nem aviso do ARC.
- RNF-08: Arland inicia em cerca de 130 ms, com povoamento completo.
- P4, primeira tentativa: interrompida aos 10 min, porque o usuário jogou nessa sessão e a fechou.
- **P4 completo (00:32–02:32 de 07/12/2026, Everon, intensidade alta, sem jogador): aprovado.**
  - Sem travamento e sem erro do ARC. O log tem 4 "Virtual Machine Exception", nenhuma com frame do ARC (mod JWK). Os únicos avisos do ARC são 4 esquadrões removidos por travarem duas vezes.
  - `total` entre 59 e 64 contra o teto de 70.
  - `chars`: média de 67 na primeira meia hora (t=5–30) e 68,5 na última (t=95–120), +2% (o limite é +20%). `vehicles` entre 0 e 2.
  - `wp` igual ao número de esquadrões (1 por esquadrão; o limite é 3).
  - Memória do processo: 3.905.428 KB aos ~5 min e 4.098.064 KB no fim, +4,9% (o limite é +25%).
  - Observação 1: o número de esquadrões subiu de 9 para 21 com o total estável. Ou seja, esquadrões desfalcados continuam existindo, com média de 3 vivos por esquadrão no fim. Não é vazamento (`chars` estável), mas pode merecer uma regra de fusão ou retirada numa fase futura.
  - Observação 2: o jogador ficou parado no ponto de partida e não morreu nenhuma vez em 2 h. Por isso a troca automática não foi exercitada; ela é coberta pelo P1.
  - Observação 3: no fim, US 38 contra FIA 25, dentro da folga do equilíbrio.
- Primeiro teste do usuário: a troca ao morrer funcionou (automática, porque a configuração do P4 estava ativa) e a roda de comandos funcionou (Suprimir, Atacar). O usuário esperava trocar para soldados do grupo com o personagem vivo, que é o TRC-02 (Fase 4). A decisão de antecipar está pendente com o usuário.

As exceções de script do log são do mod JWK do Workshop, não do ArcadeSkirmish.

### Veredito do usuário (07/12/2026)

"Dou como aprovado, porém com ressalvas." Observado pelo usuário:

- troca de corpo ao morrer, loja, mira em terceira pessoa, torre e direção pelo posto de artilheiro funcionam;
- **ressalva 1:** "Suprimir" é obedecido, "Atacar" não. Log: `Squad 1 command ATTACK` às 22:24:25 e nenhum `Attack done` até a ordem seguinte (90 s depois). É o caso previsto no `R-11`; o plano B virou o padrão (`D-52`), no código e no perfil do usuário (cópia do original em `config.json.bak-planb`);
- **reteste (08/12/2026):** "Atacar funcionou", com o plano B; nenhuma exceção do ARC no log;
- **ressalva 2:** o esquadrão inicial parecia alheio ao combate. **Resolvida com o plano B** (reteste de 08/12/2026: "o esquadrão agora está mais consciente do combate. Revidam tiros mesmo sem que eu faça isso");
- P3: sem medição de FPS; o usuário considerou o desempenho aceitável (08/12/2026), registrado como desvio aceito (`D-58`).

**Fase 1 aprovada pelo usuário em 08/12/2026 (`D-58`).** As linhas da tabela de aceite sem resultado ficam aceitas pela aprovação geral.

As exceções do log continuam vindo do mod JWK do Workshop (`JWK_SCR_CharacterCameraHandlerComponent.c:45`), não do ArcadeSkirmish.

### Desvios

1. P4 com início automático: a intensidade vem do `-arcIntensity 2`, não do `lastSetup`, porque o `DebugAutoStart` monta a própria configuração.
2. Protocolos por patch em vez de arquivos completos (acima).

