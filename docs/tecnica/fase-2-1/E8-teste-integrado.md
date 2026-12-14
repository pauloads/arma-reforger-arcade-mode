# E8 — Teste integrado da Fase 2.1

> **Objetivo:** fechar a Fase 2.1: conferir pelo log os critérios de aceite de todas as etapas numa sessão longa de jogo, medir o desempenho, repetir os testes de ouro da mira herdada, limpar o código de sonda e registrar as decisões.
> **Requisitos:** AER-07, AER-12 a AER-17, PRG-04 (itens novos), RNF-01, RNF-05, RNF-07.
> **Depende de:** E0 a E7.
> **Saída:** o critério de saída de `00-visao-geral.md` §5 cumprido e registrado abaixo.

---

## E8-T1 — Leitura do log de uma sessão longa

O usuário joga uma escaramuça de 30 minutos ou mais com o helicóptero armado, do jeito dele. O implementador roda `bash tools/log.sh` e preenche a tabela:

| Requisito | Linha do log | Critério | Resultado |
|---|---|---|---|
| AER-07 | `Impact model=...`; S4 da E0 | modelo aprovado na E0 ou plano B registrado | |
| AER-12 | `GunAim miss` (200–400 m, `clamped=0`) | `miss ≤ 10 m` em 80% | |
| AER-13 | `Assist bias` | nenhum `|deg| > 3`; nenhum `Assist` fora de assento de arma da aeronave | |
| AER-14 | `FlyTo start`/`arrive` | chegada a ≤ `arriveRadiusM`; nenhum `FlyTo` sem `cancel` ou `arrive` correspondente | |
| AER-15 | `Terrain avoid on/off` | nenhuma colisão com o terreno registrada com `terrainAvoid` ligado e voo para a frente (ver `Collision` da Fase 2) | |
| AER-16 | `Combat stab off dAlt= maxVs=` | `|dAlt| ≤ 5 m` e `maxVs ≤ 1 m/s` nos períodos ≥ 2 s com coletivo neutro | |
| AER-17 | `Manual brake done hoverDrift=` | `≤ 1 m/s`; avaliação do usuário (1 km e pairar em até 3 tentativas) | |
| RNF-01 | `Perf ... avg=` | média ≤ 0,3 ms em todas as linhas | |
| Erros | exceções com quadros `ARC_` | nenhuma | |

## E8-T2 — Desempenho

Com `logging.aer = "DEBUG"`, numa sessão com 60 ou mais IAs, com a mira da porta, a previsão, a atração, o desvio de terreno e a estabilização ligados ao mesmo tempo (porta atirando em órbita sobre morros):

- `Perf` do AER: média ≤ 0,3 ms (`D-47`).
- `Assist scan ms` ≤ 1 por busca; `Terrain scan ms` ≤ 0,1; `Impact ... ms` ≤ 0,5 por previsão.

Se passar do teto, a ordem de corte é: `gun.predictHz` 5 → 3; `gun.predictStepSec` 0,05 → 0,1; `aimAssist.maxScanned` 80 → 40; `gun.aimRefreshHz` 5 → 3. Registrar o que foi cortado.

## E8-T3 — Regressão

1. **Mira herdada (RNF-07):** se a guarda da E2 (`AER-12-T4`) entrou, repetir os testes de ouro da EM 6, 7 e 12, contextos a e b (`fase-1/EM-migracao-cld-ris.md`), num BTR e num carro armado. Registrar o resultado.
2. **Voo da Fase 2:** os critérios de aceite da Fase 2 E8 que o log cobre (órbita, travas, pouso automático, troca de assento) continuam passando na mesma sessão.
3. **Módulo desligado (RNF-05):** uma sessão curta com `modules.aer = false` e outra com as 4 assistências novas desligadas: nenhum erro.

## E8-T4 — Limpeza

- Apagar `Flight/ARC_AerProbe21.c` e as chamadas dele no `ARC_FlightModule`. O `ARC_ImpactPredictor` fica (é da AER-07).
- `ARC_FlightProbe.MeasureCosts` e `LogSeats` voltam a `protected` se o `ARC_FlightProbe` ainda existir.
- Confirmar que nenhuma linha `Probe21` aparece no log.

## E8-T5 — Documentação

- Preencher o "Registro de implementação" de cada etapa que ficou vazio.
- Em `/tmp` não há nada a manter. As decisões e as respostas do usuário às `QT-17` a `QT-28` são registradas em `02-decisoes-riscos-questoes.md`.
- Anotar para o apêndice A as assinaturas confirmadas pelo compilador (as marcadas "visto na doc online" nas etapas).

## Pedido de teste

```
PEDIDO DE TESTE — Fase 2.1 / E8 (teste integrado)
Pré-condição: RESULTADO: OK; logging.aer = "DEBUG" no config.json (o agente põe).
Passos (do seu jeito, por 30 minutos ou mais):
  1. Jogue uma escaramuça usando o helicóptero armado como quiser: voo pela câmera, voo manual,
     voo até ponto, órbita com a porta, ataque, pouso.
  2. No fim, dirija um BTR e use a torre (Shift e Caps) por um minuto.
  3. Diga o que achou de cada ajuda nova e o que mudaria.
Resultado esperado: nenhum erro; o agente confere os números no log.
Logs a colher: nenhum; o agente roda bash tools/log.sh.
```

## Registro de implementação

*(vazio — preencher ao concluir a etapa, com a tabela da E8-T1)*
