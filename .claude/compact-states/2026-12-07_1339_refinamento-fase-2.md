# Snapshot de sessão — Refinamento da Fase 2 (voo assistido)

- **Data:** 2026-12-07 13:39
- **Diretório:** C:\Users\Paulo\dev\game\arma-reforger-arcade-mode
- **Branch/commit:** master, HEAD 1811d88 ("feat: E0 (fundação) e EM (port do CLD_RIS, escopo D-44)"). Nada desta sessão foi commitado.

## Objetivo
Refinar (detalhar tecnicamente) a Fase 2 do mod ArcadeSkirmish (voo assistido de helicóptero: AER-01 a AER-04 + itens de PRG-04), no mesmo formato da Fase 1, respeitando as premissas do projeto: decisões importantes debatidas por juízes Opus (que delegam leitura pesada a Haiku/Sonnet), questões de gosto de jogo vão para o usuário, API só de fontes verificadas, nada de fases futuras. Critério de pronto do goal ("concluir o refinamento da fase 2 respeitando as premissas estabelecidas"): **atingido** — docs escritos, sabatina 3 feita e consolidada, registros/emendas feitos, QT-04/05/06 respondidas pelo usuário.

## Pedidos e decisões do usuário
- Iniciar o refinamento — "vamos iniciar o refinamento da parte 2" e depois "inicie o refinamento da fase 2" (implicitamente aceitou detalhar antes do teste integrado da Fase 1 → registrado como exceção D-50).
- Goal definido — "concluir o refinamento da fase 2 respeitando as premissas estabelecidas".
- QT-04 (alcance) — "Só na escaramuça (Recomendado)" → `flight.scope = "SKIRMISH"`.
- QT-05 (teclas) — "Aprovar as propostas (Recomendado)" → trava H, órbita G, sentido I, altura da órbita Num8/Num2, raio Num6/Num4, próximo assento U, voltar ao piloto Y, pouso automático J; movimento W/S/A/D e Shift/Ctrl (ações próprias `ARC_Aer*`); C continua autohover vanilla.
- QT-06 (câmera) — "Presa no mundo (Recomendado)" (sujeito à prova E0, P7).
- QT-07 (plano C / animação de troca de assento) só será perguntada se a E0 reprovar.

## Concluído
- Pesquisa de API (vanilla.py, doxygen, código do mod) e busca na Workshop (nenhum mod de voo assistido arcade; Advanced Helicopter Controls tem só piloto automático, não instalado).
- Rascunho de `docs/tecnica/fase-2/` (00, E0–E6).
- Sabatina 3: Juiz A (viabilidade na engine) e Juiz B (arquitetura/regras/cobertura), Opus em paralelo; pareceres consolidados (sem 2ª rodada).
- E0 e E1 reescritas; E2–E6 emendadas; E4/E5 invertidas (E4 = pouso, E5 = órbita).
- Registros em `02`: D-35 revista, D-45..D-51, R-08 atualizado, R-16..R-18, QT-04..QT-07 (04/05/06 com resposta do usuário).
- Emendas: `01-arquitetura.md` (§3 pastas Flight/ e Vehicle/, §4.1 item 6 ganchos da Fase 2, §4.3 tick AER, §5.2, §5.4 AER global, §10 teclas, §13 exceção D-47), `00-processo-e-regras.md` §10, `03-roteiro-de-fases.md` (Fase 2 pronta, exceção D-50), `README.md`, `apendice-a-api-verificada.md` (nova §14, APIs não compiladas), `CLAUDE.md`.
- Relatório `docs/tecnica/06-sabatina-3-2026-12-07.md` com respostas do usuário.

## Estado atual
Refinamento concluído; nenhum código escrito. Fase 1 ainda tem P1, P2, P3, P5 do teste integrado (E9) pendentes com o usuário, e a decisão de antecipar TRC-02 também está pendente com ele (anterior a esta sessão). Nenhum commit feito (usuário não pediu).

## Próximos passos
1. (Opcional, se o usuário pedir) commit dos docs da Fase 2 (ver attribution no system-reminder; mensagem citando D-45..D-51 e AER-T0).
2. Implementar a E0 da Fase 2 (`docs/tecnica/fase-2/E0-prova-tecnica-de-voo.md`) **no ramo `fase-2-e0`**, sem merge no master antes do P3 da Fase 1 (D-50): `Flight/ARC_FlightProbe.c`, ganchos temporários de log em `Core/ARC_Hooks.c` (SCR_HelicopterControllerComponent.OnPrepareControls, SCR_CharacterControllerComponent.OnPrepareControls, SCR_VehicleDamageManagerComponent.ProcessCollision, todos com super primeiro e só com debugging.enabled), tecla `ARC_DebugFlight` (Num8) no `ARC_Debug.c` e no patch de input; compilar com `& tools\compilar.ps1`; regenerar rdb com `powershell -File tools/empacotar.ps1` se mexer no .conf; entregar o PEDIDO DE TESTE da E0.
3. Depois da E0: preencher a tabela "Decisão" da E0, completar D-45/D-46, mover APIs confirmadas do apêndice §14 para as seções verificadas; se reprovar P4/P5, perguntar QT-07.
4. E1+ só depois de a Fase 1 passar no teste integrado; aí reescrever as linhas "decidir na E0" de E1–E5.

## Arquivos tocados
| Arquivo | Ação | Resumo da mudança |
|---|---|---|
| C:\Users\Paulo\dev\game\arma-reforger-arcade-mode\docs\tecnica\fase-2\00-visao-geral.md | criado | Fluxo do jogador, princípios (cadeia intenção→guia→atuador, D-51, ações próprias, D-47, D-48), tabela de etapas E0–E6, matriz, critério de saída |
| ...\fase-2\E0-prova-tecnica-de-voo.md | criado/reescrito | Modos A1, A1H, A2, A3, P1(a–d), P2, S, C; perguntas P1–P9; tabela de decisão; plano C1/C2; pedido de teste; ramo fase-2-e0 |
| ...\fase-2\E1-base-de-controle-e-modulo-aer.md | criado/reescrito | ARC_VehicleControlBase (só ciclo), ARC_FlightModule global, sessão acompanhar≠engatar, telemetria, PID, ARC_HeliTarget com m_iAxes, ARC_CfgFlight, teclas aprovadas |
| ...\fase-2\E2-voo-pela-camera.md | criado/emendado | Intenção por ARC_Aer*, mira virtual + câmera presa (técnica ARC_TurretAim), guia MANUAL, atuador manche/física, retícula, testes 1–11 |
| ...\fase-2\E3-travas.md | criado/emendado | ALT_LOCK/HOVER_LOCK na tecla H, testes 1–8 (vento, sem flightCamera, RNF-05) |
| ...\fase-2\E4-pouso-assistido.md | criado (era E5) /emendado | LANDING, inclinação, tolerância por m_fDamageShare=0, AUTOLAND com busca em 2 fases, testes 1–8 |
| ...\fase-2\E5-orbita-e-troca-de-assento.md | criado (era E4) /emendado | ORBIT, ajustes Num8/2/6/4, sentido I, seat switch por GetInVehicle direto, AUTOPILOT, alarme, plano C, testes 1–11 |
| ...\fase-2\E6-teste-integrado.md | criado/emendado | PRG-04-T4 (nota assist.flight_skirmish_only), critérios de aceite, desempenho 0,3 ms, regressão, UH-1H/Mi-8/UH-60 |
| ...\docs\tecnica\06-sabatina-3-2026-12-07.md | criado | Relatório da sabatina 3 + respostas do usuário |
| ...\docs\tecnica\02-decisoes-riscos-questoes.md | editado | D-35 revista; D-45..D-51; R-08; R-16..R-18; QT-04..QT-07 |
| ...\docs\tecnica\01-arquitetura.md | editado | §3, §4.1 (item 6), §4.3, §5.2, §5.4, §10, §13 |
| ...\docs\tecnica\00-processo-e-regras.md | editado | §10: exceção ANYWHERE (D-48) |
| ...\docs\tecnica\03-roteiro-de-fases.md | editado | Fase 2 "Pronto", exceção D-50, nota na seção Fase 2 |
| ...\docs\tecnica\README.md | editado | Fase 2 e relatório 06 no mapa |
| ...\docs\tecnica\apendice-a-api-verificada.md | editado | Nova §14 com APIs de helicóptero levantadas (não compiladas) |
| C:\Users\Paulo\dev\game\arma-reforger-arcade-mode\CLAUDE.md | editado | Fase 2 detalhada, AER global, ganchos D-49, teclas, spike de voo, 3 sabatinas |
| Scratchpad C:\Users\Paulo\AppData\Local\Temp\claude\s\354608749297\scratchpad\edit_*.py | criados | Scripts temporários de edição (descartáveis) |

Obs.: `git status` também mostra `docs/tecnica/fase-1/*` e vários `.c` modificados — eram mudanças pré-existentes da sessão anterior, não desta.

## Ambiente e comandos
- Compilar: `& tools\compilar.ps1` (confiar só em "RESULTADO: OK/FALHOU"). Rdb: `powershell -File tools/empacotar.ps1`.
- Lookup: `python tools/vanilla.py class|find|grep|enum ...`; GUIDs: `python tools/rdb_lookup.py`.
- Bash tool: comandos longos (heredoc grande) falham no Windows — salvar script no scratchpad e rodar com `python <arquivo>`.
- Nenhum processo em background.

## Erros, tentativas e lições
- Premissa "ler intenção das ações vanilla do helicóptero" → rejeitada pelo Juiz A: `HelicopterCyclic*` têm `mouse:y_rel/x_rel` sem filtro (chimeraInputCommon.conf:6199,6237,6275,6313) e são as mesmas que o manche escreve → solução: ações próprias `ARC_Aer*`.
- Gancho do personagem → melhor `SCR_HelicopterControllerComponent.OnPrepareControls()` (roda antes da coleta de entradas; o SCR reaplica o modo do coletivo a cada chamada, então fixar o modo ali depois do super).
- "Provado no vanilla" era exagero: SetActionValue só em `SCR_CharacterControllerComponent_Test.c` (exemplo); SetVelocity só em pulso de 2 s no `SCR_HelicopterCinematicFlyComponent`.
- X (GetOut/JumpOut) e V (TurretNextWeapon) conflitam; B = binóculo; Shift/WASD na porta são da torre herdada.
- Busca de zona de pouso original estourava orçamento (~14 s) → 2 fases (GetSurfaceY/GetOceanBaseHeight; QueryEntitiesBySphere só nos 3 melhores).
- Contradição autohover com aeronave vazia → depende de P6 da E0.
- Script de edição falhou duas vezes por `old_text` desatualizado (assert) → corrigido e reaplicado; verificar que nada ficou pela metade (verificado por grep).

## Questões em aberto
- QT-07 (condicional à E0): plano C1 (só pairar) vs C2 (metralhadora à distância); aceitar animação vanilla de troca de assento.
- Fase 1: P1/P2/P3/P5 do E9 pendentes com o usuário; decisão de antecipar TRC-02 pendente.
- `.claude/compact-states/` não está no .gitignore.

## Trechos essenciais
- Gancho preferido do manche (D-49):
```c
modded class SCR_HelicopterControllerComponent
{
	override protected event void OnPrepareControls()
	{
		super.OnPrepareControls();
		ARC_FlightModule.StaticPrepareControls(this);
	}
}
```
- Tolerância a toques: `collision.m_fDamageShare = 0` antes de `super.ProcessCollision(collision)` (campo público em SCR_CollisionDamageContainer.c:11; FilterContact descarta impulso < 5, SCR_VehicleDamageManagerComponent.c:278,1335).
- Troca de assento: `access.GetInVehicle(slot.GetOwner(), slot, true, -1, ECloseDoorAfterActions.INVALID, false)` (como SCR_CompartmentAccessComponent.c:306).
- Câmera presa: `head.SetLimitAnglesOverride(p, p, y, y)` (técnica ARC_TurretAim.c:218-224).
- Mouse no cíclico: `CharacterControllerComponent.SetMouseControlAircraft(false)` reafirmado a cada quadro; restaurar por `m_bMouseControlAircraft` (SCR_PlayerController.c:266-282, reaplicado também na linha 234).
- Testes de ouro após extrair ARC_VehicleControlBase: EM §7 testes 2, 6, 7, 12, contextos (a) e (b); remover `ARC_Drive.IsActive()`.
