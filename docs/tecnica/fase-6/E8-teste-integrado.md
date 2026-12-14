# E8 — Teste integrado da Fase 6

> **Objetivo:** confirmar, com sessões livres longas do usuário e as conferências automáticas do agente, que dificuldade, perfil, rádio, música e conquista funcionam juntos, dentro do orçamento, desligáveis, sem sujar o perfil real e sem estragar o herdado nem as Fases 3 a 5.1. Os critérios de aceite de PRG-03, PRG-01, ATM-02, ATM-01 e PRG-02 (livre e conquista) precisam estar no log, e a música e as falas precisam ter sido ouvidas.
> **Requisitos:** RNF-01 (desempenho), RNF-03 (memória), RNF-05 (módulos desligáveis), RNF-07 (testes de ouro), RNF-09 (arquivo corrompido), mais os aceites de PRG-03, PRG-01, ATM-02, ATM-01 e PRG-02 (livre e conquista). Tarefas F6-E8-T1 a F6-E8-T6.
> **Decisões:**
> - `D-139`: **só depois das Fases 3, 4 e 4.1 aprovadas**; merge no `master` só depois do merge da Fase 5.1;
> - `D-87`: aceite pelo log (e de ouvido, para música e voz);
> - `D-144`: §1.4;
> - `D-158`: sonda e presets com perfil de teste.
>
> **Depende de:** E0–E6 prontas pela definição de pronto revista (`00-visao-geral.md` §0). A E5 pronta ou registrada como "sem caminho de música aprovado na S25" (plano C). A E7 pronta ou registrada como "pendente: Fase 5 sem código"; com ela pendente, as linhas da E7 nos quadros ficam "n/d". Sem as Fases 3, 4 e 4.1 aprovadas, o implementador para aqui e registra.
> **Ramo:** `fase-6` (merge no `master` ao fim, com a aprovação do usuário, depois do merge da Fase 5.1).

---

## Padrões de gosto em uso

Todos os da fase (`00-visao-geral.md` §5, `QT-63` a `QT-70`). Esta etapa registra, para cada um, a resposta do usuário ou "padrão mantido com a aceitação dele". A `QT-74` (gamepad) fica "fora" se o usuário não disser nada.

## Regras que valem nesta etapa

- **Nenhum código novo de funcionalidade.** Só correções de defeitos achados, cada uma com o critério da etapa de origem refeito.
- **Sem roteiro para o usuário.** Ele joga livre; o agente lê o log. As conferências que dispensam o usuário (RNF-05, RNF-09, perfil) o agente roda sozinho com o `tools/fumaca.sh`.
- **Perfil real intocado.** Toda sessão desta etapa usa `profile.file = "profile-test.json"` (os presets já gravam). Antes e depois, a data do `profile.json` real (`R-117`).
- Todas as regras duras da fase continuam valendo: teto, §1.4, um caminho do rádio, um escritor da habilidade da IA, sem `if (mode == ...)` espalhado, áudio só do jogo ou do usuário, desligável.

## Tarefas

## F6-E8-T1 — Sessões livres longas (RNF-01, RNF-03)

O usuário joga **30 min em Everon (`ARC_Eden`) e 30 min em Arland (`ARC_Arland`)**, intensidade média, com os padrões: uma sessão em "Conquista" e "Difícil", a outra em "Escaramuça livre" e "Normal", liderando o esquadrão (comandos de voz), com combate de verdade (a música tem de subir). O agente lê cada sessão com `bash tools/log.sh`:

| Conferência | Evidência | Aprovação |
|---|---|---|
| Sem erro de script do mod | seção "Exceções de script com ARC na pilha" vazia | zero |
| Memória | `Health` a cada minuto sem crescer; `ATM Summary` com a fila (`queued`) voltando a 0; `PRG Summary` sem crescer além do buffer pendente | tendência plana nos últimos 20 min |
| Teto | `Health ... total=<n>/<cap>` nunca acima, inclusive com as ondas aceleradas da conquista | nunca acima |
| Uso real | ao menos um `Radio say cls=THREAT`, um `Music level=...->COMBAT`, um `Profile saved`, um `Wave interval factor` (sessão da conquista) | se faltar, T2 |
| Fechamento | um `Session merged` por partida, nunca dois; `pending=0` depois | sempre |

## F6-E8-T2 — Quadros de evidência das etapas

O agente refaz, com o log das duas sessões, o quadro "Critério → evidência no log" de **cada** etapa (E1 a E7) e marca OK, FALHOU ou "n/d" (E7 pendente) no registro desta etapa.

Itens que dependem de acaso podem não ter acontecido. Nesse caso, pedir na nota de entrega uma sessão curta com o preset certo:
- `F6-radio` (contato, homem ferido, fila e descarte);
- `F6-musica` (as três faixas e a descida depois de 20 s);
- `F6-perfil` (subir de nível, medalha, desbloqueio, gravação a cada 60 s);
- `F6-dificuldade` (fatores do Fácil);
- `F6-conquista` (posse inicial, aceleração e vitória).

**De ouvido.** Perguntar ao usuário: "a música trocou sem corte?", "ouviu as falas e o bipe?", "alguma fala atrapalhou?". Um "não" ou uma queixa vale como defeito da E4 ou da E5.

## F6-E8-T3 — Custo por módulo (RNF-01)

No último `Summary` de cada módulo, nas duas sessões longas:

| Peça | Orçamento |
|---|---|
| `ATM` (0,1 s, saída cedo) | `costMs` médio ≤ 0,1 ms por tick; nota da música a 1 Hz; fade só durante a troca |
| `PRG` (2 s) | `costMs` ≤ 0,05 ms por tick; gravação do perfil fora do tick (`Profile saved ... ms=<n>` ≤ 20 ms) |
| `ApplyDifficulty` | uma vez por soldado, ao surgir; nenhum custo por tick no modo `SKILL`; no plano B `PERCEPTION`, `TickReaction` ≤ 0,05 ms |
| Diretor com conquista | o custo do `ESC` igual ao da Fase 4 (± 10%) |

Mais o FPS: se o usuário relatar queda, repetir uma sessão com `debugging.freezeAfterSec` e comparar com e sem `RNF05-sem-atm`.

## F6-E8-T4 — Módulos desligáveis e arquivo corrompido (RNF-05, RNF-09)

O agente roda sozinho, cada um por 300 s:

```bash
bash tools/fumaca.sh RNF05-sem-atm 300
bash tools/fumaca.sh RNF05-sem-prg 300
```

**Aprovação:** nenhuma exceção com `ARC_` na pilha; a linha esperada da tabela RNF-05 da E1 (CORE-T40) aparece; os outros módulos continuam escrevendo o `Summary`; sem `ATM`, os `Notify:` de comando e de morteiro saem como antes da fase.

Mais três, por patch manual em cima do `F6-perfil`:
- `profile-test.json` truncado à mão → `Profile load ... source=BAK` (cascata da E1), partida normal;
- `profile-test.json` e `.bak` truncados → `.corrupt` criado e perfil novo, sem exceção;
- `modules.frt = false` → a F10 não mostra "Conquista" (`Mode unavailable` se pedida).

## F6-E8-T5 — Fases anteriores e testes de ouro (RNF-07)

- **Fases 3 a 5.1:** pela nota de entrega, "experimente à vontade" ferimentos, marcação, troca de corpo, loja de requisição, apoios e (se existirem) aeronaves; o agente confere os `Summary` de `WND`, `MRK`, `FRT`, `REQ`, `SEQ` sem regressão. Com "Normal", os valores de dano, tempo caído e pontos têm de ser os da Fase 4 (fatores 1,0, `D-147`).
- **Rádio migrado:** os textos da tabela de migração da E1 aparecem com o mesmo conteúdo (agora com "Quem:" na frente), a mesma duração e nenhum perdido (`Radio dropped ... textOut=1` conta como entregue).
- **Testes de ouro da EM:** 2 (loja), 6 (direção pelo artilheiro), 7 (mira e recarga), 11 e 12 (desligar módulos), nos contextos (a) `ARC_Eden` sem escaramuça e (b) um cenário do jogo base.
- No contexto (b): **nenhuma linha `[ARC][ATM]` nem `[ARC][PRG]`**; nenhum `Profile saved`; a música do jogo não é silenciada (nenhum `Music start`).

## F6-E8-T6 — Fechamento

1. **Aceites.** PRG-03, PRG-01, ATM-02, ATM-01 e PRG-02 (livre e conquista) pelos quadros (T2), sem objeção do usuário. A E5 sem caminho de música fica registrada como bloqueada (plano C); a E7 sem a Fase 5 fica pendente.
2. **§1.4.** Ler as duas sessões em busca de qualquer XP, medalha, nível ou contagem de abate mostrados durante a partida, ou fala de rádio ligada a abate; conferir os `grep` dos registros da E3, da E4 e da E7. Qualquer vazamento é defeito.
3. **Perfil real.** A data do `profile.json` real igual à anotada antes da E0 (ou ele ausente, se o usuário nunca jogou sem preset). Se mudou, defeito (`R-117`).
4. **Sonda.** Apagar as provas S25–S28, S33 e P17 do `Progress/ARC_MetaProbe.c`, menos o que a Fase 6.1 ainda usa (a classe e o modo `debugging.metaProbe` ficam para S29–S32). Os presets `F6-*` ficam.
5. **Documentos:**
   - resultado da E0 e assinaturas confirmadas no apêndice A (as marcadas "[doc online, versão a confirmar]" nas etapas), com as divergências na §11;
   - no `02-decisoes-riscos-questoes.md`, os riscos `R-108` a `R-123` e `R-129` a `R-132` fechados ou reabertos, e as respostas às `QT-63` a `QT-70` e `QT-74`, ou "padrão mantido com a aceitação do usuário".
6. **Merge no `master`** só com as Fases 3, 4 e 4.1 aprovadas, depois do merge da Fase 5.1 (`D-139`) e com o "sim" do usuário. Mensagem de commit com os IDs das tarefas. Depois, o ramo `fase-6-1` sai do `fase-6` (rebase, se já existir).

## Critério → evidência no log (resumo da fase)

| Critério | Evidência | Aprovação |
|---|---|---|
| Sessões longas sem erro | `log.sh` sem exceção do mod | 2 × 30 min |
| Memória estável | `Health`, `ATM Summary`, `PRG Summary` planos | F6-E8-T1 |
| PRG-03 | `Difficulty applied`, `Match rules difficulty=`; "Normal" com tudo 1,0 | F6-E8-T2 |
| PRG-01 | `Session merged xp=+ level=<a>-><b> medals=+`, `Unlocks level=`, `Profile saved` | F6-E8-T2 |
| ATM-02 | `Radio say`, `Radio voice start`, `Radio dropped`, `Radio dedup`; ouvido pelo usuário | F6-E8-T2 |
| ATM-01 | `Music level=`, `Music start ... vanillaMuted=1` seguida de `Vanilla music restored` nas quatro saídas; ouvido pelo usuário | F6-E8-T2 |
| PRG-02 | `Conquest initial owner`, `Wave interval factor`, `Decided` | F6-E8-T2 |
| Custo | `ATM costMs` ≤ 0,1; `PRG costMs` ≤ 0,05 | F6-E8-T3 |
| RNF-05, RNF-09 | dois presets + três patches | F6-E8-T4 |
| Herdado e fases anteriores intactos | testes de ouro 2, 6, 7, 11, 12 (a)/(b); `Summary` das Fases 3–5.1 | F6-E8-T5 |
| §1.4 e perfil real | nada durante a partida; data do `profile.json` igual | F6-E8-T6 |

## Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 6 / E8 (teste integrado)
O que mudou: nada novo; é a conferência final da fase.
Experimente à vontade: jogue 30 min em Everon (Conquista, Difícil) e 30 min em Arland (Escaramuça livre,
  Normal), liderando o esquadrão, com combate de verdade. Abra o Perfil na F10 no começo e no fim. Fora da
  escaramuça e num cenário do jogo base, use a loja de sempre, dirija um blindado pelo assento do artilheiro
  e mire/recarregue a torre.
Seu perfil de verdade não é usado nestes testes (os presets gravam num perfil de teste).
Padrões em uso: todos os da fase (ver a lista de perguntas). Diga quais quer trocar, ou se aceita os padrões.
Perguntas de ouvido: a música trocou sem corte? Ouviu as falas e o bipe? Alguma fala atrapalhou?
O que o agente vai ler: erros, memória, custo, falas, trocas de música, XP e medalhas no fim, conquista,
  e os testes de sempre da loja e do blindado.
```

## Registro de implementação

*(vazio — preencher: Fases 3, 4 e 4.1 aprovadas em <data>; estado da E5 e da E7; quadros de E1–E7 marcados; custos; RNF-05 e RNF-09; testes de ouro; §1.4; data do `profile.json` real antes e depois; respostas às QT; o que da sonda ficou; data do merge)*
