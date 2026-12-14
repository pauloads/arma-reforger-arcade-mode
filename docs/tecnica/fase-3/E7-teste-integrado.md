# E7 — Teste integrado da Fase 3

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que os quatro módulos da fase funcionam juntos, dentro do orçamento, desligáveis, sem estragar o herdado, e que os critérios de aceite de INF-01, INF-02, INF-04 e INF-05 estão no log.
> **Requisitos:** RNF-01 (desempenho), RNF-03 (sem crescimento de memória), RNF-05 (módulos desligáveis), RNF-07 (testes de ouro), aceite de INF-01, INF-02, INF-04, INF-05. Tarefas E7-T1 a E7-T6.
> **Decisões:** `D-86` (**só depois da Fase 2 aprovada**; o merge no `master` também), `D-87` (aceite pelo log), `D-97` (falas: desvio aceito), `D-98` (testes de ouro).
> **Depende de:** E0–E6 prontas pela definição de pronto revista (`00-visao-geral.md` §0, item 6); **Fase 2 aprovada** (teste integrado da Fase 2 passado). Se a Fase 2 ainda não foi aprovada, o implementador para aqui e registra.
> **Ramo:** `fase-3` (merge no `master` ao fim, com a aprovação do usuário).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-29` a `QT-40`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele".

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log. As conferências que dispensam o usuário (RNF-05, P7, presets) o agente roda sozinho com o `tools/fumaca.sh`.
- Todas as regras duras da fase continuam valendo (teto, §1.4, teclas, desligável, lógica fora da UI).

## Tarefas

## E7-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga, do jeito dele, **30 min em Everon (`ARC_Eden`) e 30 min em Arland (`ARC_Arland`)**, intensidade média (`lastSetup.intensity = 1`), com os padrões. O agente lê cada sessão com `bash tools/log.sh` e confere:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção "Exceções de script com ARC na pilha" vazia | zero |
| Memória | `Health` a cada minuto: `chars`, `cleanup`, `wp` sem crescer sem parar; `[ARC][WND] Summary ... active=` estável (não cresce minuto a minuto) | tendência plana nos últimos 20 min |
| Teto | `Health ... total=<n>/<cap>` | nunca acima |
| Caídos | `Health ... down=<n>` | nunca mais que um terço do `total` por mais de 2 min seguidos (`R-50`); se passar, registrar e propor ao usuário `wounds.aiDownedTimeSec` menor |

## E7-T2 — Quadros de evidência das etapas

O agente refaz, com o log das duas sessões, o quadro "Critério → evidência no log" de **cada** etapa (E1 a E6) e marca OK ou FALHOU no registro desta etapa. Itens que dependem de acaso (`R-56`: tiro na cabeça, abandono de veículo, crédito `DOWNED_LATER`) que não aconteceram nas duas sessões: rodar uma sessão automática com `F3-bhv` (`bash tools/fumaca.sh F3-bhv 600 - -arcIntensity 2`) e, se ainda faltar, pedir na nota de entrega uma sessão curta "experimente à vontade" com o preset.

## E7-T3 — Custo por módulo (RNF-01)

No último `Summary` de cada módulo, nas duas sessões longas:

| Módulo | Orçamento de `costMs` (média por tick) |
|---|---|
| `WND` (0,25 s) | ≤ 0,10 |
| `AMO` (0,5 s) | ≤ 0,10 |
| `MRK` (0,2 s) | ≤ 0,10 |
| `BHV` (1 s) | ≤ 0,50 |

Mais o FPS: se o usuário relatar queda, repetir uma sessão com `debugging.freezeAfterSec` (E9-T3 da Fase 1) e comparar com e sem os módulos da fase (`RNF05-sem-*`).

## E7-T4 — Módulos desligáveis (RNF-05)

O agente roda sozinho, cada um por 300 s:

```bash
bash tools/fumaca.sh RNF05-sem-wnd 300
bash tools/fumaca.sh RNF05-sem-amo 300
bash tools/fumaca.sh RNF05-sem-mrk 300
bash tools/fumaca.sh RNF05-sem-bhv 300
```

Aprovação: nenhuma exceção com `ARC_` na pilha; a linha `Module initialized: <X>` do módulo desligado não aparece; os outros módulos continuam escrevendo o `Summary`. Mais um, com `modules.esc = false` por patch manual: `Module BHV disabled: missing dependency ESC` e nenhuma exceção.

## E7-T5 — Testes de ouro da EM (RNF-07, `D-98`)

Testes **2 (loja), 6 (direção pelo artilheiro), 7 (mira e recarga) e 12 (desligar módulos)**, nos contextos **(a)** `ARC_Eden` sem escaramuça e **(b)** um cenário do jogo base (`fase-1/EM-migracao-cld-ris.md` §7). O 12 o agente roda pelos presets (`modules.veh`, `shp`, `hud` desligados um de cada vez). Os 2, 6 e 7 vão na nota de entrega como "experimente à vontade" e são conferidos pelo log (`[ARC][SHP]`, `[ARC][VEH]`, sem exceção). No contexto (b), confere também: **nenhuma linha `[ARC][WND]`, `[AMO]`, `[MRK]` ou `[BHV]`** (`D-90`, B9).

## E7-T6 — Fechamento

1. **Aceite da INF-05:** o último `[ARC][BHV] Summary` de uma sessão de 10 min em intensidade média, com os padrões, tem `flanksNear ≥ 3` e `smokesNear ≥ 3`, e o usuário não discorda. Falta de fumaça por falta de granada (`smokeSkipped` e `smokesNear < 3`) é desvio registrado, não falha. **Falas:** desvio aceito até a Fase 6 (`D-97`), registrado aqui.
2. **Aceites de INF-01, INF-02 e INF-04:** pelos quadros da E2, E3, E4 e E5 (E7-T2), sem objeção do usuário.
3. **Sonda:** apagar `Infantry/ARC_InfProbe.c`, o repasse da sonda no `modded` e as chamadas no `ARC_Core`, salvo o que alguma etapa aproveitou (registrar). Os presets `F3-E0` e `F3-S11` ficam (servem a uma futura atualização do jogo).
4. **Documentos:** resultado da E0 e assinaturas confirmadas no apêndice A (§11 para divergências); `02-decisoes-riscos-questoes.md` com os riscos da fase fechados ou reabertos e as respostas às `QT-29` a `QT-40` (ou "padrão mantido com a aceitação do usuário").
5. **Merge no `master`** só com a Fase 2 aprovada (`D-86`) e com o "sim" do usuário; mensagem de commit com os IDs das tarefas.

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Memória estável | `Health` e `WND Summary active=` planos | E7-T1 |
| Custo | `costMs` dos quatro `Summary` | E7-T3 |
| RNF-05 | quatro presets + `esc` desligado | E7-T4 |
| Herdado intacto | testes de ouro 2, 6, 7, 12 (a)/(b) | E7-T5 |
| INF-05 | `BHV Summary flanksNear ≥ 3 smokesNear ≥ 3` | E7-T6 |
| INF-01, INF-02, INF-04 | quadros das etapas | E7-T2 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 3 / E7 (teste integrado)
O que mudou: nada novo; é a conferência final da fase.
Experimente à vontade: jogue 30 min em Everon e 30 min em Arland, intensidade média, do seu jeito.
  Se der, use a loja (F6), dirija um blindado pelo assento do artilheiro e mire/recarregue a torre,
  dentro e fora da escaramuça e num cenário do jogo base.
Padrões em uso: todos os da fase (ver a lista de perguntas). Diga quais quer trocar, ou se aceita os padrões.
O que o agente vai ler: erros, memória, custo de cada módulo, os resumos por minuto e, no resumo da IA,
  pelo menos 3 flanqueios e 3 fumaças perto de você numa sessão de 10 min.
```

## Registro de implementação

*(vazio — preencher: Fase 2 aprovada em <data>; quadros de E1–E6 marcados; custos; RNF-05; testes de ouro; aceite da INF-05; respostas às QT; o que da sonda ficou; data do merge)*
