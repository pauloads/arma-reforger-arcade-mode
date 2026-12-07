# Roteiro de testes jogando — build atual (E0 + EM)

Uma sessão de uns 15 minutos, numa ordem que dá para seguir jogando: chegar, comprar um carro, sair atirando, trocar de corpo. Cada passo tem um número. Se algo falhar, basta dizer o número e o que viu (por exemplo, "4: o carro não andou"). O agente lê o log sozinho (`bash tools/log.sh`).

**Como abrir:** dois cliques em `tools\jogar.bat`. O jogo vai direto para o mundo `ARC_Eden`, com o debug ligado (`-arcDebug`) e sem o CLD_RIS.

**Teclas desta build**

| Tecla | O que faz |
|---|---|
| F6 | Abre/fecha a loja |
| PgUp / PgDn (ou `-` / `=`) | Escolhe o item na loja |
| Home / End | Pula de categoria na loja |
| F7 | Compra o item selecionado (de graça nesta build, D-44) |
| W/A/S/D | No posto de artilheiro, com o motorista vazio: dirige |
| Shift (segurar) | Na torre: a torre segue a câmera |
| Caps Lock (segurar) | Na torre: câmera devagar, para mira fina |
| R | Na torre: recarrega com a munição guardada no veículo |
| F10 | Painel de teste (Esc fecha) |
| F3 / F4 / Delete | Debug: cria soldado / assume o soldado criado / mata o corpo e assume outro |
| F5 | Debug: 3 notificações de teste |

---

## Parte 1 — Chegada (1 min)

1. **Entrar no mundo.** Você nasce direto num soldado, sem tela de deploy. Em poucos segundos aparece no canto inferior direito: *"Loja ativa! Aperte F6 para abrir a loja."*
2. **F5.** Aparecem 3 notificações de teste empilhadas, que somem sozinhas em ~4 s.

## Parte 2 — Loja e garagem (3 min)

3. **F6.** O painel `===== LOJA =====` aparece à esquerda, com os veículos agrupados em `[Leves]`, `[Caminhoes]`, `[Blindados]`... e as instruções no fim. Nenhuma dica do jogo vanilla aparece.
   - **PgDn/PgUp:** o `>>` desce e sobe, e a lista rola quando passa do fim.
   - **End/Home:** o `>>` pula para a próxima/anterior categoria.
4. **Comprar um carro com metralhadora.** Selecione **Humvee M2** (em `[Leves]`) e aperte **F7**. Aparece *"Comprado: Humvee M2 (à sua frente)"*, e o veículo surge vazio, de lado, a uns 9 m à sua frente.
5. **Comprar um blindado.** Vire uns 90° para o lado (para não nascer em cima do Humvee), selecione **BTR-70** (em `[Blindados]`) e aperte **F7**. Ele surge mais longe (~13 m). Aperte **F6** para fechar a loja.

> Itens de mods do Workshop que não estiverem carregados simplesmente não aparecem na lista. Isso é esperado.

## Parte 3 — Torre e direção (5 min)

6. **Entrar no Humvee pelo posto de artilheiro** (deixe o banco do motorista vazio). Aparece uma vez: *"Banco do motorista vazio: dirija daqui com W/A/S/D…"*.
7. **Dirigir da torre.** W acelera, S freia e dá ré, A/D viram, e as marchas trocam sozinhas. Solte tudo: o carro para de acelerar.
8. **Retícula.** Em 3ª pessoa, um `+` mostra onde o cano aponta. Ele some quando você mira pela luneta e reaparece ao sair dela.
9. **Shift (segurando).** A torre segue a câmera. Na primeira vez aparece *"Segurando SHIFT: a torre segue a câmera."*
10. **Caps Lock (segurando).** A câmera fica lenta, para mira fina.
11. **Atirar e recarregar.** Dispare uma rajada e aperte **R**. O esperado é *"Recarregado: +N tiros (x/y)"*. Também contam como funcionando: *"Sem munição reserva no veículo."* (o veículo não tinha caixas guardadas) e *"Carregador já está cheio."* (você não tinha atirado).
12. **Repetir 6–11 no BTR-70** (torre fechada). A retícula e o Shift devem se comportar igual.
13. **Comparação com o CLD_RIS.** A sensação de dirigir e mirar está igual à que você lembra? Diga o que ficou diferente.

## Parte 4 — Troca de corpo (2 min)

14. **F3 e depois F4.** Você passa para o soldado criado, e o corpo antigo fica parado no mundo.
15. **Delete.** O corpo atual morre e você assume outro soldado (criado na hora, se não houver nenhum livre). Repita 3 vezes seguidas: deve funcionar todas as vezes.
16. **Loja depois da troca.** No corpo novo, **F6** e **F7** ainda funcionam.

## Parte 5 — Menu (1 min)

17. **F10.** Abre o painel de teste com o cursor visível, e o personagem não anda. **Esc** fecha.

---

## Como responder

Uma linha por passo que falhou ou ficou estranho basta, mais a resposta do passo 13. Passos não citados contam como OK.

## Para o agente (depois do teste)

```bash
bash tools/log.sh          # linhas [ARC] + exceções com ARC na pilha
```

- A linha `[ARC][CORE] Config: debug=... veh=... shp=... hud=...` confirma o que foi carregado.
- `Loja montada: X veiculos de 42` mostra quantos itens do catálogo existiam nesta instalação.
- Os testes de ouro da EM (§7 de `EM-migracao-cld-ris.md`) cobertos aqui: 1 e 2 (sem pontos), 6, 7 e 11. Os testes 3, 4, 5, 8 e 9 estão fora do escopo pela D-44. O 10 (com CLD_RIS) e o 12 (desligar módulos pelo `config.json`) o agente prepara à parte, se for preciso.
