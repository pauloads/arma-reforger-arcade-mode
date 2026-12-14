# Especificação Técnica — Mod "Escaramuça Arcade" (Arma Reforger)

> **Versão:** 1.0 — 05/12/2026
> **Base:** `especificacao-mod-arcade-reforger.md` (especificação funcional v1.0, na raiz do repositório)
> **Plataforma alvo:** Arma Reforger **1.9.0.42** (build de 12/11/2026), Arma Reforger Tools (Workbench) instalado na mesma máquina.
> **Público:** agentes implementadores (modelos de linguagem). O humano (usuário) só testa jogando, livremente e sem roteiro (`D-87`); o agente compila, cria os recursos e lê os logs.

Este diretório traduz os requisitos funcionais (o **quê**) em instruções técnicas (o **como**). O objetivo é que um agente implementador consiga escrever o código **sem tomar decisões de arquitetura**. Quando uma decisão já foi tomada, ela está escrita aqui com o identificador `D-xx`. Quando algo depende de verificação na plataforma, há um procedimento explícito de verificação e um plano B.

---

## Ordem de leitura (obrigatória para qualquer agente)

0. **Agente implementador assíncrono:** comece pelo [`GUIA-IMPLEMENTADOR.md`](GUIA-IMPLEMENTADOR.md), que diz em que ramo e etapa trabalhar e como corre uma sessão.
1. [`00-processo-e-regras.md`](00-processo-e-regras.md): como trabalhar, como verificar APIs, o que é "pronto", a nota de entrega ao usuário. **Leia sempre.**
2. [`01-arquitetura.md`](01-arquitetura.md): estrutura do addon, módulos, ciclo de vida, eventos, configuração, convenções de código. **Leia sempre.**
3. [`02-decisoes-riscos-questoes.md`](02-decisoes-riscos-questoes.md): decisões assumidas (`D-xx`), riscos (`R-xx`) e questões em aberto.
4. [`03-roteiro-de-fases.md`](03-roteiro-de-fases.md): as 6 fases, o que cada uma entrega e as dependências.
5. A pasta da fase em que você vai trabalhar. Detalhadas: **Fase 1** ([`fase-1/`](fase-1/00-visao-geral.md)), **Fase 2** ([`fase-2/`](fase-2/00-visao-geral.md)), **Fase 2.1** ([`fase-2-1/`](fase-2-1/00-visao-geral.md)), **Fase 3** ([`fase-3/`](fase-3/00-visao-geral.md)), **Fase 4** ([`fase-4/`](fase-4/00-visao-geral.md)), **Fase 4.1** ([`fase-4-1/`](fase-4-1/00-visao-geral.md)), **Fase 5** ([`fase-5/`](fase-5/00-visao-geral.md)), **Fase 5.1** ([`fase-5-1/`](fase-5-1/00-visao-geral.md)), **Fase 6** ([`fase-6/`](fase-6/00-visao-geral.md)) e **Fase 6.1** ([`fase-6-1/`](fase-6-1/00-visao-geral.md)). As Fases 4 e 4.1 foram detalhadas na sabatina 7, antes das Fases 2 e 3 aprovadas, com os portões da `D-102`: as E0 rodam já; a E1 em diante só com a `fase-3/E1` no código; a `fase-4/E2b` e a `fase-4-1/E5` só com o portão do `PHYSICS`; teste integrado e merge só com as fases anteriores aprovadas. As Fases 5 e 5.1 foram detalhadas na sabatina 8, com os portões da `D-121`: as E0 rodam já; a Fase 5 E1 em diante só com a `fase-2-1/E1` no código (a `fase-5/E3` também com a S20 aprovando um método); a Fase 5.1 E1 em diante só com `fase-5/E1`, `fase-3/E1` e `fase-4/E5` no código; o teste integrado da 5 só com a Fase 2.1 aprovada, o da 5.1 só com as Fases 5 e 4.1 aprovadas. As Fases 6 e 6.1 foram detalhadas na sabatina 9, com os portões da `D-139` e da `D-140` (listados no `03-roteiro-de-fases.md` e no `GUIA-IMPLEMENTADOR.md`); com elas, todas as fases estão detalhadas.
6. [`apendice-a-api-verificada.md`](apendice-a-api-verificada.md): assinaturas de API já conferidas na documentação local e padrões de código já provados no addon `CLD_RIS`. Consulte antes de escrever qualquer chamada à engine.

## Mapa dos documentos

| Arquivo | Conteúdo |
|---|---|
| `GUIA-IMPLEMENTADOR.md` | Guia do agente implementador assíncrono: ramo e etapa da vez, sessão de trabalho de ponta a ponta (`D-87`) |
| `00-processo-e-regras.md` | Papéis (o usuário só joga), verificação de API, ferramentas, logs, nota de entrega, definição de pronto |
| `01-arquitetura.md` | Addon, pastas, classes-base, módulos, eventos, configuração JSON, log, localização, UI, entrada, duas camadas (runtime global e escaramuça), migração do `CLD_RIS` |
| `02-decisoes-riscos-questoes.md` | Decisões `D-xx`, riscos `R-xx`, respostas assumidas para Q1–Q5 da especificação funcional e questões técnicas `QT-xx` para o usuário |
| `03-roteiro-de-fases.md` | Fases 1–6 (iguais aos marcos M1–M6), escopo, critérios de saída e o que fica para depois |
| `04-sabatina-2026-12-06.md` | Relatório da sabatina dos pontos em aberto: posições, argumentos e decisões D-34 a D-36 |
| `05-sabatina-2-2026-12-06.md` | Relatório da sabatina 2 (juízes Opus): migração do `CLD_RIS`, revisão da sabatina 1 e respostas do usuário; decisões D-37 a D-43 |
| `06-sabatina-3-2026-12-07.md` | Relatório da sabatina 3 (juízes Opus): detalhamento da Fase 2 (voo assistido); decisões D-45 a D-50 |
| `07-pauta-sabatina-4-novos-requisitos.md` | Pauta da sabatina 4: dúvidas sobre os pedidos feitos depois do teste da Fase 1 |
| `08-sabatina-4-2026-12-08.md` | Relatório da sabatina 4 (juízes Opus): Fase 1.1 (comandos novos, lista do esquadrão, zeragem automática, mira fina na torre); decisões D-53 a D-57 |
| `09-pauta-sabatina-5-novos-requisitos.md` | Pauta da sabatina 5: dúvidas sobre o morteiro (Fase 1.2) e o helicóptero de combate (Fase 2.1) |
| `10-sabatina-5-2026-12-11.md` | Relatório da sabatina 5 (juízes Opus): Fases 1.2 e 2.1; decisões D-59 a D-68 |
| `11-pauta-sabatina-6-fase-3.md` | Pauta da sabatina 6: dúvidas da Fase 3 (infantaria arcade), com os fatos do código |
| `12-sabatina-6-2026-12-14.md` | Relatório da sabatina 6 (juízes Opus): Fase 3 e processo assíncrono; decisões D-86 a D-100, riscos R-46 a R-64, questões QT-29 a QT-40 |
| `12a-sabatina-6-parecer-juiz-a.md`, `12b-sabatina-6-parecer-juiz-b.md` | Anexo da sabatina 6: pareceres originais dos juízes (fontes de API e linhas de código). Onde divergirem do relatório, vale o relatório |
| `13-pauta-sabatina-7-fase-4.md` | Pauta da sabatina 7: dúvidas da Fase 4 (estrutura de batalha), com os fatos do código |
| `14-sabatina-7-2026-12-14.md` | Relatório da sabatina 7 (juízes Opus): Fases 4 e 4.1; decisões D-102 a D-120, riscos R-65 a R-84, questões QT-41 a QT-52 |
| `14a-sabatina-7-parecer-juiz-a.md`, `14b-sabatina-7-parecer-juiz-b.md` | Anexo da sabatina 7: pareceres originais dos juízes. Onde divergirem do relatório, vale o relatório |
| `15-pauta-sabatina-8-fase-5.md` | Pauta da sabatina 8: dúvidas da Fase 5 (aeronaves completas), com os fatos do código |
| `16-sabatina-8-2026-12-14.md` | Relatório da sabatina 8 (juízes Opus): Fases 5 e 5.1; decisões D-121 a D-138, riscos R-85 a R-107, questões QT-53 a QT-62 |
| `16a-sabatina-8-parecer-juiz-a.md`, `16b-sabatina-8-parecer-juiz-b.md` | Anexo da sabatina 8: pareceres originais dos juízes. Onde divergirem do relatório, vale o relatório |
| `17-pauta-sabatina-9-fase-6.md` | Pauta da sabatina 9: dúvidas da Fase 6 (atmosfera e meta), com os fatos do código |
| `18-sabatina-9-2026-12-14.md` | Relatório da sabatina 9 (juízes Opus): Fases 6 e 6.1; decisões D-139 a D-162, riscos R-108 a R-132, questões QT-63 a QT-74; seção 8: o que fica fora do mod depois da Fase 6 |
| `18a-sabatina-9-parecer-juiz-a.md`, `18b-sabatina-9-parecer-juiz-b.md` | Anexo da sabatina 9: pareceres originais dos juízes. Onde divergirem do relatório, vale o relatório |
| `fase-2/00-visao-geral.md`, `fase-2/E0-…` … `fase-2/E6-…` | Fase 2: prova técnica de voo (E0, bloqueante), base de controle e módulo `AER`, voo pela câmera, travas, pouso assistido, órbita e troca de assento, teste integrado |
| `fase-2-1/00-visao-geral.md`, `fase-2-1/E0-…` … `fase-2-1/E8-…`, `fase-2-1/roteiro-gameplay.md` | Fase 2.1 (helicóptero de combate): sonda S4 e medições (E0), árbitro de intenções, mira em terceira pessoa na porta e retícula de impacto, atração da mira, voo manual estabilizado, desvio de terreno, voo até ponto, estabilização em combate, teste integrado; decisões D-74 a D-85 |
| `fase-3/00-visao-geral.md`, `fase-3/E0-…` … `fase-3/E7-…`, `fase-3/roteiro-gameplay.md` | Fase 3 (infantaria arcade): provas automáticas (E0), base, munição sem atrito, marcação, ferimentos I e II, IA legível, teste integrado; ramo `fase-3` |
| `fase-4/00-visao-geral.md`, `fase-4/E0-…` … `fase-4/E7-…`, `fase-4/E2b-…`, `fase-4/roteiro-gameplay.md` | Fase 4 (estrutura de batalha): provas automáticas (E0), base, troca voluntária, passagem do helicóptero (E2b, com o portão do `PHYSICS`), captura e efeitos, mapa, avisos e vitória, pontos, loja de requisição, teste integrado; ramo `fase-4` |
| `fase-4-1/00-visao-geral.md`, `fase-4-1/E0-…` … `fase-4-1/E6-…`, `fase-4-1/roteiro-gameplay.md` | Fase 4.1 (sequência de abates e apoios): provas S16–S18 (E0), base e sequência, drone e suprimentos, barragem, alvo pelo mapa, helicóptero de IA, teste integrado; ramo `fase-4-1` |
| `fase-5/00-visao-geral.md`, `fase-5/E0-…` … `fase-5/E7-…`, `fase-5/roteiro-gameplay.md` | Fase 5 (aeronaves completas): provas S19–S24, P15, P16 (E0), base, dano simplificado, descida controlada, rearme e reparo, ameaça antiaérea, alerta e despistadores, teste integrado; ramo `fase-5` |
| `fase-5-1/00-visao-geral.md`, `fase-5-1/E0-…` … `fase-5-1/E3-…`, `fase-5-1/roteiro-gameplay.md` | Fase 5.1 (missões de apoio aéreo): conferência de fumaça (E0), pedidos e marcação, fumaça, cumprimento e recompensa, teste integrado; ramo `fase-5-1` |
| `fase-6/00-visao-geral.md`, `fase-6/E0-…` … `fase-6/E8-…`, `fase-6/roteiro-gameplay.md` | Fase 6 (atmosfera e meta): provas S25–S28, S33, P17 (E0), base, dificuldade, perfil e progressão, rádio e legendas, música dinâmica, modo conquista, ligações com a Fase 5, teste integrado; ramo `fase-6` |
| `fase-6-1/00-visao-geral.md`, `fase-6-1/E0-…` … `fase-6-1/E7-…`, `fase-6-1/roteiro-gameplay.md` | Fase 6.1 (eventos, modos com eventos e inserção): provas S29–S32 (E0), base dos eventos, contra-ataque e bombardeio, comboio e atirador, helicóptero abatido, sobrevivência e caça ao oficial, inserção por helicóptero, teste integrado; ramo `fase-6-1` |
| `fase-1/00-visao-geral.md` | Escopo da Fase 1, etapas E0–E9, matriz de rastreabilidade, teste final |
| `fase-1/E0-fundacao.md`, `fase-1/EM-migracao-cld-ris.md`, `fase-1/E1-…` … `fase-1/E9-teste-integrado.md`, `fase-1/E10-fase-1-1.md`, `fase-1/E11-fase-1-2.md` | Uma etapa por arquivo, com tarefas numeradas, código esperado e testes. A EM (migração do `CLD_RIS`) roda entre a E0 e a E1. A E10 é a Fase 1.1 (`D-53`); a E11, a Fase 1.2 (morteiro, `D-59`) |
| `apendice-a-api-verificada.md` | Referência de API (1.9) e trechos de código provados |
| `../../tools/rdb_lookup.py` | Ferramenta para descobrir o `{GUID}caminho` de qualquer prefab, vanilla ou de mod |

## Rastreabilidade

Cada tarefa técnica tem o identificador do requisito funcional seguido de `-T<n>`. Exemplo: `ESC-02-T3` é a terceira tarefa técnica de `ESC-02`. Tarefas de infraestrutura sem requisito funcional direto usam o prefixo `CORE-` (por exemplo, `CORE-T4`); as do catálogo de conteúdo, `CAT-T<n>`; as do teste integrado, `E9-T<n>`; as da migração do `CLD_RIS`, `LEG-T<n>`. Tarefas do humano no Workbench usam `H-<nn>` (desde 06/12/2026 o agente as faz sempre que uma ferramenta permitir, `D-87`). Tarefas antecipadas de uma fase futura mantêm o requisito de origem (por exemplo, `FRT-01-T1`, feita na E2). Mensagens de commit e comentários de cabeçalho dos arquivos devem citar esses identificadores.
