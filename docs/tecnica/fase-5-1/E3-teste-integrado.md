# E3 — Teste integrado da Fase 5.1

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que as missões de apoio aéreo funcionam junto com a Fase 5 inteira (dano, descida, rearme, ameaça antiaérea) e com a economia e os apoios das Fases 4 e 4.1, dentro do orçamento, desligáveis e sem vazar confirmação de abate.
> **Requisitos:** RNF-01, RNF-03, RNF-05, RNF-07 e o aceite da AER-09. Tarefas F51-E3-T1 a F51-E3-T5.
> **Decisões:** `D-121` (**só com as Fases 5 e 4.1 aprovadas**; merge no `master` depois do da Fase 5), `D-87`, `D-111`, `D-137`.
> **Depende de:** E0–E2 prontas pela definição de pronto revista; Fases 5 e 4.1 aprovadas. Sem isso, o implementador para aqui e registra.
> **Ramo:** `fase-5-1` (merge no `master` ao fim, com a aprovação do usuário, depois do merge da Fase 5).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-60` a `QT-62`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele".

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log.
- Todas as regras duras continuam valendo: teto, §1.4, um escritor por evento, `AER` sem conhecer o `MSN`, nenhuma tecla nova.

## Tarefas

## F51-E3-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga **30 min em Everon e 30 min em Arland**, intensidade média, com os padrões, a maior parte num helicóptero armado sobre a frente, atendendo os pedidos que quiser. O agente lê com `bash tools/log.sh`:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção de exceções vazia | zero |
| Memória | `Health` plano; nenhuma missão "pendurada" (toda `Mission requested` tem um fim) | tendência plana; contagem fecha |
| Teto | `Health ... total=<n>/<cap>` nunca acima | nunca acima |
| Frequência | `MSN Summary requested=` coerente com `intervalSec` e com o tempo em voo armado | registrar (`R-99`) |

## F51-E3-T2 — Quadros de evidência das etapas

Refazer o quadro "Critério → evidência no log" da E1 e da E2 com o log das sessões e marcar OK ou FALHOU. Faltando casos (missão cumprida, expirada, recusada), pedir uma sessão curta com o preset `F51-missoes`.

## F51-E3-T3 — Custo e módulos desligáveis

- `MSN Summary costMs` ≤ 0,05 ms por tick.
- `bash tools/fumaca.sh RNF05-sem-msn 300`: nenhuma exceção, a roda sem a entrada de recusa, os outros módulos com `Summary`.
- Patch manual `modules.aer = false`: `No request: AER absent`, sem exceção.
- Sem `MRK` (patch `modules.mrk = false`): `Hud marker off: MRK absent`, só o mapa.

## F51-E3-T4 — §1.4 e convivência

- Em cada `Mission done` das sessões: ≥ `clearSec` entre o último `Kill credited` numa vítima do alvo e o `Mission done`. Qualquer caso abaixo é defeito (`R-100`).
- Nenhum aviso entre o abate e o fim da missão; o marcador sem mudança na morte do alvo.
- Apoios da 4.1 e morteiro do `ART` usados durante uma missão: o abate conta como contribuição (`Contribution kind=KILL reason=SUPPORT` ou do `ART`), nenhum conflito.
- Testes de ouro da EM 2 e 11 (loja e desligar módulos) no contexto (a), porque a roda e o `REQ` mudaram; o resto na nota de entrega como "experimente à vontade".

## F51-E3-T5 — Fechamento

1. **Aceite** da AER-09 pelos quadros, sem objeção do usuário.
2. **Documentos:** no `02-decisoes-riscos-questoes.md`, `R-99` e `R-100` fechados ou reabertos; respostas às `QT-60` a `QT-62`, ou "padrão mantido com a aceitação do usuário"; assinaturas confirmadas no apêndice A.
3. **Merge no `master`** só depois do merge da Fase 5 e com o "sim" do usuário. Mensagem de commit com os IDs das tarefas.

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Pedido, marcador, fumaça | `Mission requested`, `Marker`, `Smoke` | F51-E3-T2 |
| Cumprida e paga | `Mission done`; `Earn reason=MISSION pts=750` | F51-E3-T2 |
| Ignorar e recusar | `Mission expired`, `Mission refused` | F51-E3-T2 |
| Custo | `MSN costMs` ≤ 0,05 | F51-E3-T3 |
| RNF-05 | preset e patches | F51-E3-T3 |
| §1.4 | ≥ 30 s entre abate e fim; nenhum aviso de abate | F51-E3-T4 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5.1 / E3 (teste integrado)
O que mudou: nada novo; é a conferência final das missões de apoio aéreo.
Experimente à vontade: jogue 30 min em Everon e 30 min em Arland, intensidade média, a maior parte num
  helicóptero armado sobre a frente. Atenda os pedidos que quiser, recuse um pela roda T e ignore outro.
  Use também os apoios da roda e o morteiro durante uma missão.
Padrões em uso: os da fase (QT-60 a QT-62). Diga quais quer trocar, ou se aceita os padrões.
O que o agente vai ler: erros, memória, custo, pedidos, fumaça, missões cumpridas e pagas, e o tempo entre o
  último abate e o fim de cada missão.
```

## Registro de implementação

*(vazio — preencher: Fases 5 e 4.1 aprovadas em <data>; quadros da E1 e da E2 marcados; custo; RNF-05; casos de §1.4; respostas às QT; data do merge)*
