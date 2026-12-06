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
| ESC-03 | Teto rígido sem exceção (`D-34`); equilíbrio; motorizados; limpeza | E3 testes 4–7; E6 teste 8; nas linhas `Health` do P4, `total` nunca passa do teto | | |
| ESC-04 | Ordens coerentes com a frente; foco ≥ 70% perto do jogador | E4 testes 1–3 | | |
| ESC-05 | Sem contato por 60 s → inimigo a < 400 m em ≤ 90 s | P1 passo 4; E4 teste 4 | | |
| TRC-01 | Troca em ≤ 2 s, mesmo modo de câmera; troca automática | P1 passo 3; E6 testes 1–3 | | |
| TRC-03 | Só elegíveis; tripulação de veículo elegível | E6 teste 4 | | |
| TRC-04 | Corpo deixado segue a limpeza | E6 teste 5 | | |
| TRC-05 | Sem aliados → reforço em 10 s (com vaga no teto; sem vaga, aviso `swap.reinforce_delayed` e espera, `D-34`) | E6 testes 6 e 8; maior valor de `Reinforcement after` no P1 | | |
| INF-03 | 7 comandos a pé e em veículo; alcance de 800 m | P1 passo 2; E7 testes 1–8 | | |
| PRG-04 (parcial) | Menu único, salvo no perfil, mudança durante a partida | E8 testes 1–3 | | |
| RNF-01 | Custo ≤ 15% de FPS | P3 | | |
| RNF-03 | 2 h sem travar nem acumular | P4 | | |
| RNF-07 | Funcionalidades herdadas intactas (direção, mira, loja, conserto, HUD, chat), em qualquer cenário | EM testes 1–12; P5 | | |
| RNF-05 | Cada módulo desligável sem erro | E0 teste 4; repetir P2 com `modules.inf = false` e depois com `modules.trc = false` (5 min cada) | | |
| RNF-08 | Everon e Arland | P1, P2 | | |
| RNF-09 | Arquivo corrompido não impede o jogo | E0 teste 3; E8 teste 3 | | |

## Definição de pronto da Fase 1

1. Todas as linhas da tabela acima com resultado "OK", ou com desvio aceito pelo usuário e registrado em `02-decisoes-riscos-questoes.md`.
2. "Registro de implementação" preenchido em todas as etapas E0–E9 e EM.
3. Riscos `R-01`, `R-03`, `R-05` e `R-11` atualizados com o que foi observado.
4. O README do addon (`ArcadeSkirmish/README.md`, criado nesta tarefa) explica: como instalar, teclas (F10, F11, T e as herdadas: F6, F7, F8, F9, PgUp/PgDn, Home/End, `-`/`=`, Num1/3/7/9, W/A/S/D no posto de artilheiro, Shift, Caps Lock, R), onde ficam os arquivos de configuração e que o `CLD_RIS` não deve mais ser carregado (se for, o mod desliga as funcionalidades herdadas e avisa).

## Registro de implementação

*(preencher: FPS medidos, memória, valores finais de desempenho, problemas encontrados)*
