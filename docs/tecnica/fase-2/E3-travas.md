# E3 — Trava de altitude e trava de posição

> **Objetivo:** toque curto na tecla de trava segura a altitude atual; toque longo segura altitude e posição (pairar no lugar). Qualquer comando de movimento correspondente solta aquela trava. A trava compensa vento e recuo das armas.
> **Requisitos:** AER-02.
> **Depende de:** E2.

## Arquivos

- `Flight/ARC_FlightGuidance.c`: modos `ALT_LOCK` e `HOVER_LOCK`.
- `Flight/ARC_FlightModule.c`: tecla `ARC_AerLock` e regras de destravamento.
- `Flight/ARC_FlightHud.c`: indicador de trava.

---

## AER-02-T1 — Tecla (toque curto ou longo)

`ARC_AerLock` é lida por valor (`GetActionValue`) a cada quadro, no `ARC_FlightContext`:

- Ao apertar: guardar o instante.
- Se continuar apertada por `lockLongPressSec`: ativar `HOVER_LOCK` **na hora** (sem esperar soltar) e marcar a tecla como consumida.
- Ao soltar antes de `lockLongPressSec`: alternar `ALT_LOCK` (liga se estiver desligada; desliga se estiver ligada). Com `HOVER_LOCK` ativa, o toque curto desliga as duas.

Só vale com `settings.assists.flightLocks`. Desligada a assistência com uma trava ativa, a trava cai e a guia volta a `MANUAL` (ou a sessão é solta, AER-01-T5).

## AER-02-T2 — `ALT_LOCK`

- Ao ativar: `m_fAltLock = asl` atual.
- Vertical: `m_fVSpeed = PID_alt(m_fAltLock, asl)`, limitado a `maxClimbMs`. A câmera inclinada **não** muda a altitude (a trava manda no eixo vertical).
- Rumo, velocidade e lateral: como no `MANUAL`.
- Com `flightCamera` desligado: `m_iAxes = COLLECTIVE` (o jogador pilota o cíclico e o pedal no vanilla; o mod só segura a altitude).
- **Destrava** com subir ou descer (`|m_fClimbIn| > 0.1`, Shift/Ctrl). Ao destravar, `m_fAltHold` do `MANUAL` começa na altitude atual.

## AER-02-T3 — `HOVER_LOCK`

- Ao ativar: `m_vPosLock = posição atual` (x, z), `m_fAltLock = asl` atual, `m_fSpeedWanted = 0`.
- Horizontal: `m_vHorizVel = clamp(Ppos × (m_vPosLock - pos), maxLateralMs)` no plano horizontal, mais o termo integral (`cfg.flight.pid.pos`) que absorve vento e recuo. O PID de posição tem integral limitada (`iMax`) e é zerado ao ativar.
- Vertical: como no `ALT_LOCK`.
- Rumo: segue a câmera (o jogador "só gira a aeronave em torno do próprio eixo e mira"). A curva é feita só com o pedal, sem rolagem (velocidade ~0).
- Com `flightCamera` desligado: `m_iAxes = CYCLIC | COLLECTIVE` (o pedal fica com o jogador no vanilla).
- **Destrava:** W/S/A/D (`|m_fFwdIn| > 0.1` ou `|m_fLatIn| > 0.1`) soltam a posição e deixam `ALT_LOCK` ativa (o jogador continua a altitude travada); Shift/Ctrl soltam a altitude e deixam a posição travada (a posição segue travada, e a altura segue a tecla). Com as duas soltas, volta a `MANUAL`.

## AER-02-T4 — Indicador

Na linha de estado da retícula: `aer.lock_alt` (`ALT ▣`) ou `aer.lock_hover` (`PAIRAR ▣`), em destaque. Ao destravar por comando de movimento, o `ARC_Notify` mostra `aer.unlocked` por 1,5 s.

## Chaves de localização (E3)

| Chave | pt_br | en |
|---|---|---|
| `aer.lock_alt` | `ALTITUDE TRAVADA` | `ALTITUDE LOCK` |
| `aer.lock_hover` | `PAIRAR TRAVADO` | `HOVER LOCK` |
| `aer.unlocked` | `Trava solta` | `Lock released` |

## Testes da etapa

| # | Teste | Esperado |
|---|---|---|
| 1 | Trava de altitude | Em cruzeiro a 80 m, toque curto em H: indicador aparece; apontar a câmera para baixo por 10 s: altitude varia ≤ 5 m |
| 2 | Pairar | Toque longo em H: a aeronave para e fica no lugar; 60 s depois, deriva ≤ 5 m na horizontal e ≤ 3 m na vertical (o agente mede no log) |
| 3 | Girar pairando | Com `HOVER_LOCK`, girar a câmera 180°: a aeronave gira no próprio eixo sem sair do lugar (≤ 5 m) |
| 4 | Recuo | UH-1H armado: com `HOVER_LOCK`, disparar as armas do piloto por 5 s; a aeronave volta à posição travada em até 5 s depois |
| 5 | Destravar | Com `HOVER_LOCK`, W: a posição solta, a altitude continua travada (indicador `ALT`); Shift: a altitude solta |
| 6 | Vento | Num dia de vento forte (hora e clima pela configuração da escaramuça), `HOVER_LOCK` por 60 s: deriva ≤ 5 m (o integral absorve o vento) |
| 7 | Sem voo pela câmera | `flightCamera` desligado, `flightLocks` ligado: o mouse continua no cíclico (voo vanilla); a trava de altitude só segura o coletivo; o pairar segura cíclico e coletivo e deixa o pedal com o jogador |
| 8 | RNF-05 | `modules.aer = false`: a tecla de trava não faz nada e não há erro |

## Registro de implementação

**Implementado em 11/12/2026** junto com a E1 (ver o registro da E1, com a tabela de campos do `flight` que recebem as decisões da E0, `D-70`). Compila. Testes pendentes com o usuário (`fase-2/roteiro-gameplay.md`).

### Desvios

1. **A trava longa (pairar) também cancela a órbita e o pouso automático.** Segurar H é o gesto de "parar aqui".
2. **Sem a câmera (`flightCamera` desligado):**
   - a trava de altitude assume só o coletivo;
   - a de pairar assume o cíclico e o coletivo, com o pedal do jogador.
   Isso segue a máscara de eixos do atuador. Com o atuador de física, a máscara parcial não existe: a física assume tudo, uma limitação conhecida do plano B.
