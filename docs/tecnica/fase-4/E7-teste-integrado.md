# E7 — Teste integrado da Fase 4

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que a frente, a troca voluntária, os pontos e a loja de requisição funcionam juntos, dentro do orçamento, desligáveis e sem estragar o herdado. Os critérios de aceite de FRT-01..05, TRC-02, TRC-06, REQ-01 e REQ-02 precisam estar no log.
> **Requisitos:** RNF-01 (desempenho), RNF-03 (sem crescimento de memória), RNF-05 (módulos desligáveis) e RNF-07 (testes de ouro), mais os aceites de FRT-01..05, TRC-02, TRC-06, REQ-01 e REQ-02 (sem apoios). Tarefas F4-E7-T1 a F4-E7-T6.
> **Decisões:**
> - `D-102`: **só depois das Fases 2 e 3 aprovadas**, e o merge no `master` também;
> - `D-87`: aceite pelo log;
> - `D-111`: §1.4;
> - `D-120`: rádio em texto, desvio aceito.
>
> **Depende de:** E0–E6 prontas pela definição de pronto revista (`00-visao-geral.md` §0, item 6). A E2b está pronta ou registrada como "esperando o portão do `PHYSICS`". As Fases 2 e 3 têm de estar aprovadas. Sem isso, o implementador para aqui e registra.
> **Ramo:** `fase-4` (merge no `master` ao fim, com a aprovação do usuário, depois do merge das Fases 2 e 3).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-41` a `QT-48`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele".

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log. As conferências que dispensam o usuário (RNF-05, presets `F4-captura`, `F4-vitoria`, `F4-carteira`) o agente roda sozinho com o `tools/fumaca.sh`.
- Todas as regras duras da fase continuam valendo: teto, §1.4, um escritor por evento, teclas, desligável, lógica fora da UI e uma loja só.

## Tarefas

## F4-E7-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga, do jeito dele, **30 min em Everon (`ARC_Eden`) e 30 min em Arland (`ARC_Arland`)**, intensidade média, com os padrões. Ele deve usar a loja F6 e a troca F1 pelo menos algumas vezes. O agente lê cada sessão com `bash tools/log.sh` e confere:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção "Exceções de script com ARC na pilha" vazia | zero |
| Memória | `Health` a cada minuto: `chars`, `cleanup`, `wp` sem crescer sem parar; `[ARC][REQ] Summary` sem `purchases` acumulando veículos vivos acima do limite | tendência plana nos últimos 20 min |
| Teto | `Health ... total=<n>/<cap>`; `Budget mode=PURCHASE` nunca acima do `allowed` | nunca acima |
| Frente viva | `[ARC][FRT] Summary ... captures=` + `lost=` ≥ 3 em 30 min; `stall` ≤ 10 | se falhar, registrar (`R-66`) e propor ao usuário `front.captureTimeSec` ou `captureRatio` menores |
| Economia | `REQ Summary earned=` entre 1.000 e 10.000 em 30 min | fora da faixa: registrar (`R-69`) e propor `req.earnMultiplier` |

## F4-E7-T2 — Quadros de evidência das etapas

O agente refaz, com o log das duas sessões, o quadro "Critério → evidência no log" de **cada** etapa (E1 a E6, e E2b se estiver pronta) e marca OK ou FALHOU no registro desta etapa.

Itens que dependem de acaso podem não ter acontecido nas duas sessões: blindado destruído, resgate pago, contraofensiva, setor do ART capturado. Nesse caso:
1. rodar os presets `F4-captura`, `F4-vitoria` e `F4-carteira` (`bash tools/fumaca.sh <preset> 300`);
2. se ainda faltar, pedir na nota de entrega uma sessão curta "experimente à vontade" com o preset.

## F4-E7-T3 — Custo por módulo (RNF-01)

No último `Summary` de cada módulo, nas duas sessões longas:

| Módulo | Orçamento de `costMs` (média por tick) |
|---|---|
| `FRT` (1 s) | ≤ 0,50 |
| `REQ` (0,5 s) | ≤ 0,10 |
| `ARC_FrontMap` (por redesenho, P14) | ≤ 2 ms, só com o mapa aberto |
| `AER` com a sessão destacada (E2b) | ≤ 0,3 ms por quadro, soma das duas |

Mais o FPS: se o usuário relatar queda, repetir uma sessão com `debugging.freezeAfterSec` e comparar com e sem os módulos da fase (`RNF05-sem-frt`, `RNF05-sem-req`).

## F4-E7-T4 — Módulos desligáveis (RNF-05)

O agente roda sozinho, cada um por 300 s:

```bash
bash tools/fumaca.sh RNF05-sem-frt 300
bash tools/fumaca.sh RNF05-sem-req 300
```

**Aprovação:**
- nenhuma exceção com `ARC_` na pilha;
- a linha `Module initialized: <X>` do módulo desligado não aparece;
- os outros módulos continuam escrevendo o `Summary`.

Mais três, por patch manual:
- `modules.esc = false`: `Module FRT disabled: missing dependency ESC`, a loja sem "Esquadrão", nenhuma exceção;
- `modules.trc = false`: F1 sem efeito, a roda sem "Trocar de corpo";
- `flight.autopilotActuator = "AUTOHOVER"`: a troca no ar recusada (`why=actuator`).

## F4-E7-T5 — Testes de ouro da EM (RNF-07)

Testes **2 (loja), 6 (direção pelo artilheiro), 7 (mira e recarga), 11 e 12 (desligar módulos)**, nos contextos:
- **(a)** `ARC_Eden` sem escaramuça;
- **(b)** um cenário do jogo base (`fase-1/EM-migracao-cld-ris.md` §7).

A loja muda nesta fase, por isso o 2 e o 11 são obrigatórios nos dois contextos. O 12 o agente roda pelos presets. Os outros vão na nota de entrega como "experimente à vontade" e são conferidos pelo log (`[ARC][SHP]`, `[ARC][VEH]`, sem exceção).

No contexto (b), confere também:
- **nenhuma linha `[ARC][FRT]` ou `[ARC][REQ]`**;
- nenhuma `[ARC][SHP] provider=REQ`.

## F4-E7-T6 — Fechamento

1. **Aceites.**
   - FRT-01..05, TRC-02, TRC-06, REQ-01 e REQ-02, pelos quadros (F4-E7-T2), sem objeção do usuário.
   - O critério do helicóptero da TRC-02 vale só com a E2b; sem ela, fica registrado como "esperando o portão do `PHYSICS`" (`D-102`).
   - **Rádio:** desvio aceito até a Fase 6 (`D-120`), registrado aqui.
2. **§1.4.** Ler as duas sessões em busca de qualquer aviso depois de um abate (com `logging.hud = DEBUG`, se o `ARC_Notify` registra) e conferir que a tela de resultado não tem abates. Qualquer vazamento é defeito (`R-80`).
3. **Sonda.** Apagar `Core/ARC_BattleProbe.c` e as chamadas dela, salvo o que alguma etapa aproveitou (registrar). Os presets `F4-E0`, `F4-captura`, `F4-vitoria` e `F4-carteira` ficam, porque servem a uma futura atualização do jogo.
4. **Documentos:**
   - resultado da E0 e assinaturas confirmadas no apêndice A, com as divergências na §11;
   - no `02-decisoes-riscos-questoes.md`, os riscos `R-65` a `R-84` fechados ou reabertos e as respostas às `QT-41` a `QT-48`, ou "padrão mantido com a aceitação do usuário".
5. **Merge no `master`** só com as Fases 2 e 3 aprovadas (`D-102`) e com o "sim" do usuário. Mensagem de commit com os IDs das tarefas. Depois, o ramo `fase-4-1` sai do `fase-4` (se a E0 da 4.1 já rodou num ramo próprio, rebase).

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Memória estável | `Health` e `REQ Summary` planos | F4-E7-T1 |
| Frente anda | `FRT Summary captures+lost ≥ 3`, `stall ≤ 10` | F4-E7-T1 |
| Custo | `costMs` de `FRT` e `REQ`; `Map draw ms` | F4-E7-T3 |
| RNF-05 | dois presets + três patches | F4-E7-T4 |
| Herdado intacto | testes de ouro 2, 6, 7, 11, 12 (a)/(b) | F4-E7-T5 |
| Vitória e contraofensiva | `Decided winner=`, `Result option=COUNTER returned=` | F4-E7-T2 |
| §1.4 | nenhum aviso de abate; página sem abates | F4-E7-T6 |
| FRT, TRC-02, TRC-06, REQ | quadros das etapas | F4-E7-T2 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4 / E7 (teste integrado)
O que mudou: nada novo; é a conferência final da fase.
Experimente à vontade: jogue 30 min em Everon e 30 min em Arland, intensidade média, do seu jeito.
  Use a loja (F6) e a troca de corpo (F1) algumas vezes; se der, jogue até um lado perder e escolha
  Contraofensiva. Dentro e fora da escaramuça, e num cenário do jogo base, use a loja de sempre,
  dirija um blindado pelo assento do artilheiro e mire/recarregue a torre.
Padrões em uso: todos os da fase (ver a lista de perguntas). Diga quais quer trocar, ou se aceita os padrões.
O que o agente vai ler: erros, memória, custo de cada módulo, se a frente andou, quanto você ganhou
  e gastou, a vitória e a contraofensiva, e os testes de sempre da loja e do blindado.
```

## Registro de implementação

*(vazio — preencher: Fases 2 e 3 aprovadas em <data>; estado da E2b; quadros de E1–E6 marcados; custos; RNF-05; testes de ouro; §1.4; respostas às QT; o que da sonda ficou; data do merge)*
