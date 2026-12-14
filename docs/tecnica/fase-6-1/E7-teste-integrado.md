# E7 — Teste integrado da Fase 6.1

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que eventos aleatórios, sobrevivência, caça ao oficial e inserção funcionam juntos e com a Fase 6, dentro do orçamento e do teto, desligáveis, sem confirmar abate (§1.4) e sem estragar o herdado nem as Fases 3 a 6. Os critérios de aceite de ATM-03, PRG-02 (sobrevivência e caça) e AER-11 precisam estar no log.
> **Requisitos:** RNF-01 (desempenho), RNF-03 (memória), RNF-05 (módulos desligáveis), RNF-07 (testes de ouro), mais os aceites de ATM-03, PRG-02 e AER-11. Tarefas F61-E7-T1 a F61-E7-T5.
> **Decisões:**
> - `D-139`: **só depois da Fase 6 aprovada**; a parte da AER-11 só com as Fases 4.1 e 5 aprovadas; merge no `master` só depois do merge da Fase 6;
> - `D-87`: aceite pelo log;
> - `D-144`: §1.4 (atraso de confirmação);
> - `D-153`: orçamento `CREW`;
> - `D-158`: presets com perfil de teste.
>
> **Depende de:** E0–E6 prontas pela definição de pronto revista (`00-visao-geral.md` §0). A E6 pronta ou registrada como "bloqueada: sem piloto"; com ela bloqueada, as linhas da AER-11 nos quadros ficam "n/d". Cada evento pronto ou registrado como fora (com a prova da E0 que reprovou). Sem a Fase 6 aprovada, o implementador para aqui e registra.
> **Ramo:** `fase-6-1` (merge no `master` ao fim, com a aprovação do usuário, depois do merge da Fase 6).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-71` a `QT-73`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele".

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log. As conferências que dispensam o usuário (RNF-05, eventos forçados) o agente roda sozinho com o `tools/fumaca.sh`.
- **Perfil real intocado.** Toda sessão desta etapa usa `profile.file = "profile-test.json"` (`R-117`).
- Todas as regras duras da fase continuam valendo: teto (`CREW` incluso), §1.4, nenhuma IA no piloto da aeronave do jogador, apoio fora do registro, sem `if (mode == ...)` espalhado, desligável.

## Tarefas

## F61-E7-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga **30 min em Everon (`ARC_Eden`) e 30 min em Arland (`ARC_Arland`)**, intensidade média, com os padrões: uma sessão em "Escaramuça livre" com eventos (pelo menos dois aparecem com os padrões; se não, o preset `F61-eventos`), pedindo ao menos uma inserção; a outra em "Sobrevivência" ou "Caça ao oficial", à escolha dele. O agente lê cada sessão com `bash tools/log.sh`:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção "Exceções de script com ARC na pilha" vazia | zero |
| Memória | `Health` a cada minuto sem crescer; `EVT Summary` e `INS Summary` estáveis; nenhum esquadrão com dono (`owner=EVT` ou `INS`) vivo 5 min depois do fim do seu evento ou inserção | tendência plana nos últimos 20 min |
| Teto | `Health ... total=<n>/<cap>` nunca acima, inclusive com ondas da sobrevivência e tripulações `CREW` | nunca acima |
| Reservas | `External reserve owner=EVT n=0` e `owner=INS n=0` aparecem depois de cada evento e inserção | sempre |
| Uso real | ao menos um `Event start`, um `Event done` (ou `ended`), um `Insertion requested` (se a E6 estiver pronta) e um `Survival wave` ou `Officer area` | se faltar, T2 |

## F61-E7-T2 — Quadros de evidência das etapas

O agente refaz, com o log das duas sessões, o quadro "Critério → evidência no log" de **cada** etapa (E1 a E6) e marca OK, FALHOU ou "n/d" no registro desta etapa.

Itens que dependem de acaso podem não ter acontecido. Nesse caso, o agente roda sozinho os eventos forçados (`debugging.forceEvent`), cada um por 300 s, e pede na nota de entrega uma sessão curta só para o que precisa de jogador:

```bash
bash tools/fumaca.sh F61-eventos 300      # um de cada, com debugging.forceEvent=<tipo> no patch
```

- `F61-eventos` com o jogador perto do comboio e do helicóptero abatido (cumprir, resgatar);
- `F61-sobrevivencia` (chegar à onda que bate no teto e perder o setor);
- `F61-oficial` (achar um documento e eliminar o oficial);
- `F61-insercao` (embarcar, marcar destino, descer; tentar U/Y e o assento do piloto).

## F61-E7-T3 — Custo por módulo (RNF-01)

No último `Summary` de cada módulo, nas duas sessões longas:

| Peça | Orçamento |
|---|---|
| `EVT` (1 s) | `costMs` médio ≤ 0,1 ms por tick; procura de poleiro (E3) ≤ 6 traços por tick; percepção "sem ameaça" só com evento em `CONFIRMING` |
| `INS` (0,5 s) | `costMs` ≤ 0,1 ms por tick; `ARC_LandingZoneFinder` dentro do orçamento de passos dele |
| Sobrevivência | o custo do `ESC` com ondas no teto igual ao da Fase 4 com o mesmo número de IA (± 10%) |
| `AER` com piloto destacado da inserção | o custo do `AER` igual ao da `fase-4/E2b` (± 10%) |

## F61-E7-T4 — Módulos desligáveis (RNF-05)

O agente roda sozinho, cada um por 300 s:

```bash
bash tools/fumaca.sh RNF05-sem-evt 300
bash tools/fumaca.sh RNF05-sem-ins 300
```

**Aprovação:** nenhuma exceção com `ARC_` na pilha; sem `EVT`, a F10 não mostra "Sobrevivência" nem "Caça ao oficial" (`Mode unavailable why=evt_off` se pedidas no `settings.json`); sem `INS`, a linha do F6 não aparece; os outros módulos continuam escrevendo o `Summary`.

Mais dois, por patch manual: `modules.frt = false` com `F61-eventos` (contra-ataque fora do sorteio; sobrevivência fora da F10; inserção a até 300 m do surgimento) e `modules.req = false` (`Event done ... paid=0 why=req_off`; `Insertion refused why=no_req`).

## F61-E7-T5 — Fases anteriores, §1.4 e fechamento

1. **Fases 3 a 6:** pela nota de entrega, "experimente à vontade" ferimentos, marcação, loja de requisição, apoios, aeronaves, rádio, música e perfil; o agente confere os `Summary` de `WND`, `MRK`, `FRT`, `REQ`, `SEQ`, `ATM`, `PRG` sem regressão. O helicóptero de apoio da 4.1 com o quadro da `fase-4-1/E5` (se a E6 extraiu o `ARC_SupportHeli`, `R-128`).
2. **Testes de ouro da EM:** 2, 6, 7, 11 e 12, nos contextos (a) `ARC_Eden` sem escaramuça e (b) um cenário do jogo base; no (b), **nenhuma linha `[ARC][EVT]` nem `[ARC][INS]`**.
3. **§1.4.** Para cada evento ligado a abate (comboio, atirador, oficial): ≥ `events.confirmDelaySec` entre o último `Kill credited` ligado a ele e o `Event done`/`ended` ou o `SetDecided`; nenhuma fala de rádio de evento entre um abate e o fim do atraso; o placar da sobrevivência só em ondas. Qualquer vazamento é defeito (`R-119`).
4. **Aeronave do jogador.** Nenhuma IA em assento de piloto de aeronave registrada (`D-113`): `grep` de `Owned squad owner=INS` mais `[ARC][AER] Session start` com o mesmo veículo dá zero.
5. **Sonda.** Apagar as provas S29–S32 do `Progress/ARC_MetaProbe.c`. Se nada mais usa a classe, apagar a classe e a chave `debugging.metaProbe` (última fase). Os presets `F61-*` ficam.
6. **Documentos:**
   - resultado da E0 e assinaturas confirmadas no apêndice A (as marcadas "[doc online, versão a confirmar]": estradas, waypoints de pouso e embarque, documento), com as divergências na §11;
   - no `02-decisoes-riscos-questoes.md`, os riscos `R-119` e `R-124` a `R-129` fechados ou reabertos, e as respostas às `QT-71` a `QT-73`, ou "padrão mantido com a aceitação do usuário".
7. **Merge no `master`** só com a Fase 6 aprovada e mesclada (`D-139`) e com o "sim" do usuário. Mensagem de commit com os IDs das tarefas.

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Memória e reservas | `Health`, `EVT Summary`, `INS Summary` planos; `External reserve owner=EVT n=0`, `owner=INS n=0` | F61-E7-T1 |
| ATM-03 | `Event start`, `Event marker`, `Event done`/`ended`/`failed` dos cinco tipos (ou registro de fora) | F61-E7-T2 |
| PRG-02 (sobrevivência, caça) | `Survival wave`, `Survival lost`; `Officer area`, `Officer confirming`, `Decided` | F61-E7-T2 |
| AER-11 | `Insertion requested` → `boarded` → `destination` → `landed` → `ended reason=DONE` (ou "n/d" com a E6 bloqueada) | F61-E7-T2 |
| Custo | `EVT costMs` ≤ 0,1; `INS costMs` ≤ 0,1 | F61-E7-T3 |
| RNF-05 | dois presets + dois patches | F61-E7-T4 |
| Herdado e fases anteriores intactos | testes de ouro 2, 6, 7, 11, 12 (a)/(b); `Summary` das Fases 3–6 | F61-E7-T5 |
| §1.4 e `D-113` | atraso ≥ 40 s; nenhuma IA no piloto da aeronave do jogador | F61-E7-T5 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6.1 / E7 (teste integrado)
O que mudou: nada novo; é a conferência final da fase (e do mod).
Experimente à vontade: jogue 30 min em Everon (Escaramuça livre, com eventos; peça uma inserção pelo F6)
  e 30 min em Arland (Sobrevivência ou Caça ao oficial, à sua escolha). Fora da escaramuça e num cenário do
  jogo base, use a loja de sempre, dirija um blindado pelo assento do artilheiro e mire/recarregue a torre.
Seu perfil de verdade não é usado nestes testes (os presets gravam num perfil de teste).
Padrões em uso: QT-71 a QT-73. Diga quais quer trocar, ou se aceita os padrões.
O que o agente vai ler: erros, memória, teto, custo, eventos, ondas, caça, inserção, o atraso de 40 s nos
  eventos ligados a abate e os testes de sempre da loja e do blindado.
```

## Registro de implementação

*(vazio — preencher: Fase 6 aprovada em <data>; estado da E6 (pronta ou bloqueada); eventos fora e por quê; quadros de E1–E6 marcados; custos; RNF-05; testes de ouro; §1.4; o que da sonda ficou; respostas às QT; data do merge)*
