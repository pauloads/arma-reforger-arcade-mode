# E6 — Teste integrado da Fase 4.1

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que a sequência e os apoios funcionam junto com a frente e a loja da Fase 4, dentro do orçamento, desligáveis e sem estragar o herdado. Os critérios de aceite de SEQ-01, SEQ-02 e SEQ-03 e da categoria "Apoios" da REQ-02 precisam estar no log.
> **Requisitos:** RNF-01, RNF-03, RNF-05 e RNF-07, mais os aceites de SEQ-01..03 e da REQ-02 (Apoios). Tarefas F41-E6-T1 a F41-E6-T5.
> **Decisões:**
> - `D-102`: **só depois da Fase 4 aprovada**, e o merge também;
> - `D-87`: aceite pelo log;
> - `D-113`;
> - `D-118`;
> - `D-120`: rádio em texto, desvio aceito.
>
> **Depende de:** E0–E5 prontas pela definição de pronto revista. A E4 pode estar "esperando a S6"; a E5, "esperando o portão do `PHYSICS`". **Fase 4 aprovada** (o teste integrado dela passou). Sem isso, o implementador para aqui e registra.
> **Ramo:** `fase-4-1` (merge no `master` ao fim, com a aprovação do usuário, depois do merge da Fase 4).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-49` a `QT-52`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele".

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log. O agente roda sozinho, com o `tools/fumaca.sh`, o `F41-seq`, o `RNF05-sem-seq` e o `F4-carteira`.
- Todas as regras duras da fase continuam valendo.

## Tarefas

## F41-E6-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga **30 min em Everon e 30 min em Arland**, intensidade média, com os padrões, e pede apoios quando quiser. O agente confere, em cada sessão:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção de exceções do `log.sh` vazia | zero |
| Memória | `Health` plano nos últimos 20 min; nenhuma caixa, granada ou helicóptero de apoio depois do fim deles (`Supply removed`, `Gunship removed`) | tendência plana |
| Teto | `Health total` nunca acima; `External reserve owner=SEQ` volta a 0 | nunca acima |
| Sequência viva | `SEQ Summary unlocked=` ≥ 1 por sessão | se 0, registrar e propor `seq.thresholds` menores (`QT-49`) |

## F41-E6-T2 — Quadros de evidência das etapas

O agente refaz, com o log das duas sessões, o quadro "Critério → evidência no log" de **cada** etapa (E1 a E5, conforme estiverem prontas) e marca OK ou FALHOU no registro.

Se um apoio não foi pedido nas sessões, roda `bash tools/fumaca.sh F41-seq 300`, que libera os quatro. Os pedidos precisam do usuário, então vão à nota de entrega como "experimente à vontade" com o preset.

## F41-E6-T3 — Custo (RNF-01)

| Módulo | Orçamento de `costMs` (média por tick) |
|---|---|
| `SEQ` (0,25 s) | ≤ 0,10 (≤ 0,30 durante um drone ou uma barragem) |
| `MRK` com 12 marcas `SUPPORT` | o orçamento da Fase 3 (≤ 0,10), porque as marcas de apoio não traçam |
| `AER` com o helicóptero de apoio (`pilot = AER`) | ≤ 0,3 ms por quadro, soma das sessões |

## F41-E6-T4 — Desligável e herdado (RNF-05, RNF-07)

```bash
bash tools/fumaca.sh RNF05-sem-seq 300
bash tools/fumaca.sh RNF05-sem-req 300
```

**Aprovação:** nenhuma exceção com `ARC_`; sem `SEQ`, a roda sem "Apoios" e a loja sem a categoria; sem `REQ`, os apoios só pela sequência.

Mais dois patches manuais, sem exceção:
- `modules.mrk = false` (drone só com conhecimento);
- `modules.art = false` (o `ARC_MapPick` serve só ao `SEQ`).

**Testes de ouro 2, 11 e 12** da EM nos contextos (a) e (b), porque a loja ganhou uma categoria. No contexto (b), nenhuma linha `[ARC][SEQ]`.

## F41-E6-T5 — Fechamento

1. **Aceites.**
   - SEQ-01, SEQ-02 e SEQ-03 pelos quadros, sem objeção do usuário.
   - O helicóptero vale só com a E5; o mapa, só com a E4. Sem elas, registro "esperando o portão do `PHYSICS`" ou "esperando a S6".
   - **Rádio:** desvio aceito até a Fase 6 (`D-120`).
2. **§1.4.** Nenhum aviso por abate; marcas do drone sem `Expired` antes do fim; tela de resultado só com a **melhor** sequência.
3. **Sonda.** Apagar as provas S16–S18 do `ARC_BattleProbe` (o arquivo inteiro, se a E7 da Fase 4 já tirou o resto), salvo o que alguma etapa aproveitou. O preset `F41-E0` fica.
4. **Documentos:**
   - resultado da E0 e assinaturas no apêndice A (§11);
   - no `02`, `R-78` e `R-79` fechados ou reabertos e as respostas às `QT-49` a `QT-52` (a `QT-52` fechada pela E5, se ela estiver pronta).
5. **Merge no `master`** só com a Fase 4 aprovada (`D-102`) e com o "sim" do usuário; mensagem de commit com os IDs das tarefas.

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Memória e sobras | `Health` plano; `Supply removed`, `Gunship removed` | F41-E6-T1 |
| Teto | reserva `SEQ` volta a 0 | F41-E6-T1 |
| Custo | `SEQ`, `MRK`, `AER` | F41-E6-T3 |
| RNF-05 e herdado | presets e testes de ouro | F41-E6-T4 |
| SEQ-01..03, Apoios | quadros das etapas | F41-E6-T2 |
| §1.4 | nenhum aviso por abate; marcas do drone até o fim | F41-E6-T5 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E6 (teste integrado)
O que mudou: nada novo; é a conferência final da sequência e dos apoios.
Experimente à vontade: jogue 30 min em Everon e 30 min em Arland, intensidade média; quando liberar um
  apoio, use-o (pela mira, pelo "no meu local" ou pelo mapa); compre um apoio no F6.
Padrões em uso: todos os da fase (ver a lista de perguntas). Diga quais quer trocar, ou se aceita os padrões.
O que o agente vai ler: erros, memória, custo, quantos apoios você liberou e usou, se a caixa e o
  helicóptero sumiram depois, e os testes de sempre da loja.
```

## Registro de implementação

*(vazio — preencher: Fase 4 aprovada em <data>; estado da E4 e da E5; quadros marcados; custos; RNF-05; testes de ouro; §1.4; respostas às QT; data do merge)*
