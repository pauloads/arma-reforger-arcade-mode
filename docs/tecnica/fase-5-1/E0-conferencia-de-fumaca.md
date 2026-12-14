# E0 — Conferência da fumaça (sem prova nova)

> **Objetivo:** saber, antes de escrever a E2, por qual caminho a fumaça colorida do pedido de apoio vai sair. Esta etapa não roda o jogo nem cria código de funcionalidade: lê o resultado das provas que outras fases já fizeram (S11 da Fase 3, S17b da Fase 4.1), procura os prefabs de fumaça vermelha por facção e registra uma tabela de decisão.
> **Requisitos:** AER-09 (fumaça da missão). Tarefa AER-09-T0.
> **Decisões:** `D-121`, `D-137`. **Questão:** `QT-61`.
> **Depende de:** nada. Pode rodar no ramo `fase-5` ou no `fase-5-1`, a qualquer momento.
> **Ramo:** `fase-5-1` (ou `fase-5`, só o registro).
> **Saída:** a tabela da §3 preenchida no registro desta etapa.

---

## Padrões de gosto em uso

| Questão | Padrão | Onde trocar |
|---|---|---|
| `QT-61` | Fumaça vermelha no alvo | `mission.smokeColor = "RED"`, `mission.smokeOn = "TARGET"` |

## Regras que valem nesta etapa

- **Nenhum GUID de memória.** Todo prefab vem do `python tools/rdb_lookup.py`, com a saída copiada no registro. Se a ferramenta imprimir "layout check FAILED", não confie no resultado.
- **Nenhuma prova nova** e nenhuma sessão de jogo. Se a S11 ou a S17b ainda não rodaram, registrar "pendente" e seguir; a E2 usa a ordem de planos da §3 e esta etapa é refeita quando a prova rodar.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `Core/ARC_Resources.c` | Constantes dos prefabs de granada de fumaça vermelha por facção, se achados (nomes `SMOKE_RED_<FACÇÃO>`), com o comentário da linha do `rdb_lookup.py` |
| Este arquivo | Registro e tabela de decisão |

## 2. Tarefa

## AER-09-T0 — Ler a S11 e a S17b e procurar a fumaça vermelha

1. **S11 (Fase 3).** No registro da `fase-3/E0-provas-tecnicas.md` (linha "S11 fumaça" da tabela de decisão) e no da `fase-3/E6-ia-legivel.md`: plano da fumaça do `BHV` (`EXECUTE` ou `WAYPOINT`), facções sem fumaça, e se o `BHV` está no código (`grep -rn "class ARC_BehaviorModule" ArcadeSkirmish/scripts`, ou o nome que a E6 usou).
2. **S17b (Fase 4.1).** No registro da `fase-4-1/E0-provas-tecnicas.md`: linha `S17b smoke=<prefab> ok=<b>` e o prefab usado.
3. **Prefabs vermelhos.**
   ```bash
   python tools/rdb_lookup.py --regex "Smoke.*\.et$" --limit 80
   python tools/rdb_lookup.py --regex "(?i).*smoke.*red.*\.et$" --limit 40
   ```
   Para cada facção jogável dos dois mapas (as do `ARC_ContentCatalog`), anotar: granada de fumaça vermelha (sim/não, prefab), granada branca (prefab).
4. **Cor pedida e cor possível.** Com `smokeColor = "RED"` e nenhum prefab vermelho na facção do jogador, a E2 usa a fumaça que houver e o texto do pedido diz a cor real (chave da cor), nunca "vermelha" falsa.

## 3. Tabela de decisão

*(preencher; cada linha reescreve a E2)*

| Pergunta | Resultado | Escolha para a E2 |
|---|---|---|
| `BHV` no código? Plano da S11 | | caminho 1 (o esquadrão joga) vale / não vale |
| S17b passou? Prefab | | caminho 2 (granada criada pelo script no ponto) vale / não vale |
| Vermelha por facção | | prefab de `SMOKE_RED_<F>` ou "sem vermelha: cor <c>" |
| Ordem final | | 1 → 2 → nenhuma (padrão), ou a que sobrou |

Ordem padrão da E2 (`D-137`): **(1)** o esquadrão que pediu joga a fumaça pelo `BHV` (com a granada vermelha dada ao líder, se houver prefab e ele não tiver); **(2)** plano B: a granada colorida criada pelo script no ponto e acionada pelo gatilho, como na S17b; **(3)** sem fumaça, log `Smoke off`. Morteiro nunca (`D-137`).

## Registro de implementação

*(vazio — preencher ao concluir: linhas copiadas dos registros da S11 e da S17b (ou "pendente"); saída do `rdb_lookup.py`; tabela da §3)*
