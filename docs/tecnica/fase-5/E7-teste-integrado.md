# E7 — Teste integrado da Fase 5

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que o dano simplificado, a descida controlada, o rearme, a ameaça antiaérea e os despistadores funcionam juntos, dentro do orçamento, desligáveis e sem estragar o voo das Fases 2 e 2.1 nem o herdado. Os critérios de aceite de AER-05, AER-06, AER-08 e AER-10 precisam estar no log.
> **Requisitos:** RNF-01 (desempenho), RNF-03 (memória), RNF-05 (módulos desligáveis) e RNF-07 (testes de ouro), mais os aceites de AER-05, AER-06 (meta de 80% em plano), AER-08 e AER-10. Tarefas F5-E7-T1 a F5-E7-T6.
> **Decisões:**
> - `D-121`: **só depois da Fase 2.1 aprovada**; merge no `master` só depois do merge da Fase 4.1;
> - `D-87`: aceite pelo log;
> - `D-134`: §1.4;
> - `D-135`: sondas por valor e presets.
>
> **Depende de:** E0–E6 prontas pela definição de pronto revista (`00-visao-geral.md` §0). A E3 está pronta ou registrada como "sem método aprovado na S20" (`R-89`). A Fase 2.1 tem de estar aprovada. Sem isso, o implementador para aqui e registra.
> **Ramo:** `fase-5` (merge no `master` ao fim, com a aprovação do usuário, depois do merge da Fase 4.1).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-53` a `QT-59`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele".

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log. As conferências que dispensam o usuário (RNF-05) o agente roda sozinho com o `tools/fumaca.sh`.
- Todas as regras duras da fase continuam valendo: teto, §1.4, um escritor por evento, um escritor da escala do rotor, teclas, desligável, `AER` sem conhecer o `AAA`.

## Tarefas

## F5-E7-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga **30 min em Everon (`ARC_Eden`) e 30 min em Arland (`ARC_Arland`)**, intensidade média, com os padrões, passando a maior parte do tempo em helicóptero armado na frente (piloto e artilheiro), pousando ao menos uma vez numa área de rearme. O agente lê cada sessão com `bash tools/log.sh`:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção "Exceções de script com ARC na pilha" vazia | zero |
| Memória | `Health` a cada minuto sem crescer; `AER Summary aircraft=` não cresce além das aeronaves embarcadas; `AAA Summary` sem mísseis seguidos acumulando (`tracked` volta a 0) | tendência plana nos últimos 20 min |
| Teto | `Health ... total=<n>/<cap>` nunca acima; antiaéreos ativos ≤ cota | nunca acima |
| Uso real | ao menos um `Damage band`, um `Rearm health done`, um `Lock` | se faltar, T2 |
| Escritor único | nenhuma `RotorScale apply` com fonte desconhecida; `scale=1.00` depois de toda saída da aeronave sem dano | sempre |

## F5-E7-T2 — Quadros de evidência das etapas

O agente refaz, com o log das duas sessões, o quadro "Critério → evidência no log" de **cada** etapa (E1 a E6) e marca OK ou FALHOU no registro desta etapa.

Itens que dependem de acaso (falha de motor, disparo de míssil, engano) podem não ter acontecido. Nesse caso:
1. pedir na nota de entrega uma sessão curta com o preset certo: `F5-falha-motor` (descidas), `F5-antiaereo` (míssil e despistador), `F5-dano` (faixas e rearme);
2. com a Q2 em 0 lançadores na facção inimiga das duas sessões, a parte de míssil fica registrada como "sem atirador" (`R-92`), e o resto da AER-08 vale.

**Meta de 80% da AER-06 (`R-91`):** somar `Summary ... flat=<a>/<b>` de todas as sessões com a E3 pronta. Aprovação com `b ≥ 5` e `a/b ≥ 0,8`. Abaixo: ajustar `flight.autorot.descentScale`, `flareAglM`, `flareSec` ou `forwardKmh` (uma chave por vez, registrando), e pedir nova sessão com `F5-falha-motor`.

## F5-E7-T3 — Custo por módulo (RNF-01)

No último `Summary` e no `Perf` de cada módulo, nas duas sessões longas:

| Peça | Orçamento |
|---|---|
| `AER` por quadro (sessão + caminho da aeronave) | ≤ 0,3 ms (`D-47`) |
| Caminho da aeronave sozinho (`aircraftMs`) | ≤ 0,1 ms |
| Gancho de dano (P16, `R-102`) | sem pico perceptível em batalha com muitos veículos; `costMs` do `Summary` dentro do teto acima |
| `AAA` (0,2 s) | ≤ 0,05 ms por tick |

Mais o FPS: se o usuário relatar queda, repetir uma sessão com `debugging.freezeAfterSec` e comparar com e sem `RNF05-sem-aaa` e `RNF05-sem-dano`.

## F5-E7-T4 — Módulos e chaves desligáveis (RNF-05)

O agente roda sozinho, cada um por 300 s:

```bash
bash tools/fumaca.sh RNF05-sem-aer 300
bash tools/fumaca.sh RNF05-sem-dano 300
bash tools/fumaca.sh RNF05-sem-descida 300
bash tools/fumaca.sh RNF05-sem-aaa 300
```

**Aprovação:** nenhuma exceção com `ARC_` na pilha; a linha esperada da tabela RNF-05 da E1 (CORE-T35) aparece; os outros módulos continuam escrevendo o `Summary`.

Mais dois, por patch manual: `flight.flares.enabled = false` (sem `Flare`, alerta continua) e `flight.rearm.enabled = false` (sem `Rearm zones`).

## F5-E7-T5 — Voo anterior e testes de ouro (RNF-07)

- **Voo (Fases 2 e 2.1):** pela nota de entrega, "experimente à vontade" o pouso assistido, o piloto automático, a órbita e as armas da aeronave; o agente confere `[ARC][AER]` sem regressão contra os quadros da `fase-2/E6` e da `fase-2-1` (pouso, toque, `Mode`).
- **Testes de ouro da EM:** 2 (loja), 6 (direção pelo artilheiro), 7 (mira e recarga), 11 e 12 (desligar módulos), nos contextos (a) `ARC_Eden` sem escaramuça e (b) um cenário do jogo base. A Fase 5 mexe no `modded SCR_VehicleDamageManagerComponent`, então o 6 e o 7 são obrigatórios nos dois contextos.
- No contexto (b): **nenhuma linha `[ARC][AAA]`**; com `flight.scope = "SKIRMISH"`, nenhuma `Aircraft registered`.

## F5-E7-T6 — Fechamento

1. **Aceites.** AER-05, AER-06, AER-08 e AER-10 pelos quadros (T2), sem objeção do usuário. A E3 sem método fica registrada como bloqueada (`R-89`); a falha de motor é a queda vanilla.
2. **§1.4.** Ler as duas sessões em busca de qualquer aviso por golpe, por acerto ou por míssil enganado; conferir os `grep` dos registros da E2 e da E6. Qualquer vazamento é defeito.
3. **Sonda.** Tirar do gancho a linha do `ARC_AirProbe.s_bHookOn` e apagar as provas S19–S24, P15 e P16 do `Flight/ARC_AirProbe.c`. Ficam só os modos por valor `engine_fail` e `damage30` (depuração), que servem a uma futura atualização do jogo e à meta de 80%. Conferir de novo o `grep` de `RotorSetForceScaleState` (só o `ARC_RotorScale`). Os presets `F5-*` ficam.
4. **Documentos:**
   - resultado da E0 e assinaturas confirmadas no apêndice A (as marcadas "[doc online]" nas etapas), com as divergências na §11;
   - no `02-decisoes-riscos-questoes.md`, os riscos `R-85` a `R-98` e `R-101` a `R-107` fechados ou reabertos, e as respostas às `QT-53` a `QT-59`, ou "padrão mantido com a aceitação do usuário".
5. **Merge no `master`** só com a Fase 2.1 aprovada, depois do merge da Fase 4.1 (`D-121`) e com o "sim" do usuário. Mensagem de commit com os IDs das tarefas. Depois, o ramo `fase-5-1` sai do `fase-5` (rebase, se já existir).

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Memória estável | `Health`, `AER Summary`, `AAA Summary` planos | F5-E7-T1 |
| AER-05 | `Damage band`, `Engine failed`, `Restored vanilla`, `Instant kill` só com explosivo pesado | F5-E7-T2 |
| AER-06 | `Autorotation end`; `flat ≥ 80%` | F5-E7-T2 |
| AER-08 | `Content`, `Lock`, `Launch`, `Missile warning`, `Flare roll` | F5-E7-T2 |
| AER-10 | `Rearm supply done`, `Rearm health done` | F5-E7-T2 |
| Custo | `Perf` do `AER` ≤ 0,3 ms; `AAA costMs` ≤ 0,05 | F5-E7-T3 |
| RNF-05 | quatro presets + dois patches | F5-E7-T4 |
| Voo e herdado intactos | quadros da Fase 2/2.1; testes de ouro 2, 6, 7, 11, 12 (a)/(b) | F5-E7-T5 |
| §1.4 | nenhum aviso por golpe ou engano | F5-E7-T6 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 5 / E7 (teste integrado)
O que mudou: nada novo; é a conferência final da fase.
Experimente à vontade: jogue 30 min em Everon e 30 min em Arland, intensidade média, a maior parte num
  helicóptero armado na frente (pilotando e na metralhadora). Leve dano, pouse para rearmar, fuja de mísseis
  com os despistadores. Fora da escaramuça e num cenário do jogo base, use a loja de sempre, dirija um
  blindado pelo assento do artilheiro e mire/recarregue a torre.
Padrões em uso: todos os da fase (ver a lista de perguntas). Diga quais quer trocar, ou se aceita os padrões.
O que o agente vai ler: erros, memória, custo, faixas de dano, descidas (meta de 80% em plano), rearmes,
  travamentos, mísseis e despistadores, e os testes de sempre da loja e do blindado.
```

## Registro de implementação

*(vazio — preencher: Fase 2.1 aprovada em <data>; estado da E3; quadros de E1–E6 marcados; taxa da descida; custos; RNF-05; testes de ouro; §1.4; respostas às QT; o que da sonda ficou; data do merge)*
