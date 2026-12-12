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
| R | Na torre: recarrega com a munição guardada no veículo **só quando a recarga do jogo não consegue** (desde 09/12/2026, `turret.reloadMode = "FALLBACK"`), por exemplo no Kurganets-25 do RHS |
| F10 | Painel de teste (Esc fecha). Da E5 em diante: página de configuração da escaramuça |
| F3 / F4 / Delete | Debug: cria soldado / assume o soldado criado / mata o corpo e assume outro (da E6 em diante, com a escaramuça rodando, o Delete só mata e a tela de troca assume) |
| F5 | Debug: 3 notificações de teste (da E1 em diante, também o resumo do catálogo e, da E2 em diante, o mapa da grade no log; da E3 em diante, o estado do diretor) |
| Insert | Debug (E2): recomeça a escaramuça centrada em você |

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

---

# E1 — Catálogo de conteúdo (5 min)

O mod agora descobre sozinho as facções, os soldados de cada uma por função e os veículos de transporte. O F3 passou a criar soldados tirados desse catálogo, e o F5 mostra o resumo.

18. **F5.** Aparece uma linha por facção, por exemplo `US: L3 R4 MG2 AT2 MED1 O6 TR7` (líderes, fuzileiros, metralhadores, anti-tanque, médicos, outros e transportes). Devem aparecer pelo menos US, USSR e FIA, todas com R acima de zero. As facções de mods, como RHS, podem aparecer também. Como o canto mostra só 4 linhas por vez, as outras entram em seguida.
19. **F3 oito vezes seguidas, olhando para um lugar aberto.** Cada aperto cria um soldado da sua facção e mostra *"Soldado de teste 1/8: LEADER (character_…)"*, depois 2/8 MACHINEGUNNER, 3/8 ANTITANK, 4/8 MEDIC e de 5/8 a 8/8 RIFLEMAN ou OTHER.
    - Confira pelo equipamento: o líder com rádio ou binóculo, o metralhador com metralhadora, o anti-tanque com lança-foguetes.
    - Não deve aparecer tripulante, piloto, civil nem soldado desarmado.
20. **F4 num deles.** Você assume o último soldado criado, que deve ter o equipamento da função anunciada.

Responda como antes: só os passos que falharam ou ficaram estranhos.

---

# E2 — Área de combate e setores (10 min)

Ao entrar, abre a página de configuração da escaramuça (E5). **Para os testes da E2 à E4, basta apertar Enter (Iniciar) com os valores que vierem.** O mod desenha um círculo de 800 m em volta de você, divide em setores de 250 m e passa uma linha divisória aleatória. Um lado é seu, o outro é do inimigo, e a faixa da linha fica disputada. Ainda não há inimigos (isso é a E3); por enquanto o teste é andar e ver os avisos de setor.

21. **Abra o jogo pelo `tools\jogar.bat` e aperte Enter na página de configuração.** Aparece *"Escaramuça US x USSR: N setores (X seus, Y inimigos, Z disputados), raio 800 m."* Espere de 30 a 40 setores, com X e Y pelo menos 2 cada. Logo depois aparece o setor onde você está, por exemplo *"Você entrou num setor seu (US). Frente a 420 m."*
22. **Ande ou dirija numa direção por 1 a 2 km** (F6 abre a loja, se quiser um veículo). Os avisos devem mudar ao cruzar a linha: seu → disputado → inimigo (ou ao contrário), e no fim *"Você saiu da área da escaramuça."* A distância da frente deve diminuir quando você se aproxima da faixa disputada.
23. **Aperte F5 em qualquer momento.** Além do catálogo, o mapa da grade vai para o log. Não aparece na tela; é para eu conferir.
24. **Aperte Insert três vezes, em lugares diferentes.** Cada aperto recomeça a escaramuça centrada em você, com uma linha nova (você passa para o líder de um esquadrão novo, perto da frente; o corpo antigo some). O aviso do passo 21 deve se repetir, e o lado seu/inimigo deve mudar de direção (às vezes a frente fica a norte, às vezes a leste, etc.).
25. **Vá até a costa** (praia ou porto) e aperte Insert lá. O número de setores deve cair, porque o mar não conta, e andar sobre a água não mostra setor. Se o lugar for pequeno demais para duas frentes, aparece *"A área escolhida não comporta duas frentes…"*, e isso também está certo: a escaramuça anterior continua como estava.

Responda como antes: só os passos que falharam ou ficaram estranhos. Diga também onde apertou o Insert do passo 25 (nome da cidade ou "costa oeste", por exemplo).

---

# E3 — Diretor: esquadrões, teto de soldados e limpeza (20 min)

Agora a escaramuça se povoa. O diretor faz nascer esquadrões das duas facções, sempre em setor próprio, longe de você e fora da sua visão, e manda cada um caçar no setor disputado mais próximo (ordem provisória; a E4 traz o planejador de verdade). Corpos e destroços somem sozinhos quando você não está olhando.

26. **Abra pelo `tools\jogar.bat`, aperte Enter na página e espere uns 30 s depois do aviso da escaramuça.** Aperte F5. Uma das linhas mostra algo como *"AI 31/50 (reserve 4) | US 16 | USSR 15 | squads 6 (1 motorized) | …"*. Espere perto de 30 soldados no total, divididos quase meio a meio. Em seguida você deve ouvir tiros ao longe, na direção da faixa disputada.
27. **Fique parado e gire a câmera devagar, 360°, por uns 3 minutos.** Nenhum soldado deve surgir do nada na sua frente. Soldados que já existiam e vêm andando contam como normais.
28. **Com binóculo ou luneta, olhe por 3 minutos para o lado inimigo, a uns 400–800 m** (o aviso de setor da E2 diz se você está olhando para o lado certo). Ninguém deve aparecer do nada na imagem.
29. **Vá até a faixa disputada e entre no combate.** Os esquadrões devem estar lá caçando uns aos outros. Mate alguns inimigos, afaste-se uns 100 m e não olhe para os corpos por 3 minutos. Ao voltar, os corpos e as armas do chão em volta devem ter sumido. Nenhum corpo deve sumir enquanto você olha para ele.
30. **Feche o jogo e abra pelo `tools\jogar-extremo.bat`** (teto de 90 soldados; ele pula a página e começa sozinho, centrado em você). Jogue 10 minutos e aperte F5 a cada minuto mais ou menos.
    - O número de `AI` nunca passa de 90.
    - Os números das duas facções ficam parecidos (diferença de até um terço, mais ou menos).
    - Devem aparecer veículos com esquadrões embarcados (`motorized` acima de 0 no F5), com motorista andando de verdade.
31. **Se o jogo engasgar** em algum momento (FPS caindo muito), diga quando e o que o F5 mostrava.

Responda como antes: só os passos que falharam ou ficaram estranhos.

---

# E4 — Ordens dos esquadrões e ação contínua (15 min)

Os esquadrões agora recebem ordens de verdade: atacar setores inimigos vizinhos, reforçar a faixa disputada, defender setores ameaçados e patrulhar a retaguarda. A maior parte das ordens cai perto de você. Se você passar um minuto sem inimigos a menos de 400 m, o diretor manda alguém até você.

32. **Abra pelo `tools\jogar.bat`, aperte Enter na página, espere o povoamento (uns 30 s) e aperte F5.** Aparece uma linha extra parecida com *"US: A2 R1 D1 P1 X0 none0 | focus 3/5 || USSR: … | no contact 12 s"*: quantos esquadrões de cada facção estão atacando (A), reforçando (R), defendendo (D), patrulhando (P) ou vindo atrás de você (X), e quantos têm alvo perto de você (focus).
33. **Vá até a faixa disputada e fique por lá uns 5 minutos.** O combate deve acontecer em volta de você, não só longe. No F5, o `focus` de cada facção deve chegar perto do total (pelo menos 7 de cada 10).
34. **Vá para a retaguarda do seu lado** (o aviso de setor da E2 mostra *"Frente a 600 m"* ou mais) **e fique parado.** Se não houver inimigo por perto, o `no contact` do F5 sobe. Depois de uns 60 s sem contato, em até 90 s deve aparecer um esquadrão inimigo vindo na sua direção (você o vê chegando ou ouve tiros perto). Quando ele chegar, afaste-se de novo e repita. Faça isso 3 vezes.
35. **Abra pelo `tools\jogar-extremo.bat` e fique de olho nas estradas.** Os veículos com esquadrão devem dirigir até perto do alvo, parar, o pessoal desce e segue a pé. O veículo largado some alguns minutos depois, quando você não está olhando.

Responda como antes: só os passos que falharam ou ficaram estranhos.

---

# E5 — Página de configuração e início (15 min)

O início agora é o de verdade: você chega num soldado de preparação, a página de configuração abre sozinha e, ao iniciar, você passa para o líder de um esquadrão da sua facção, perto da frente.

36. **Abra pelo `tools\jogar.bat`.** Você nasce num soldado e a página *"Configurar escaramuça"* abre sozinha, com 9 linhas: centro, raio, sua facção, facção inimiga, intensidade, dificuldade (só leitura), modo (só leitura), hora e clima. Setas cima/baixo trocam a linha destacada; esquerda/direita mudam o valor. O mouse também funciona nos botões `<` e `>`.
37. **Aperte Enter com os valores padrão.** Em até 10 s a página fecha e você está no líder de um esquadrão (os companheiros em volta), e o soldado de preparação sumiu.
38. **Abra o mapa (M), ponha um marcador no mar e feche o mapa. F10, centro = *Marcador do mapa*, Enter.** Aparece em amarelo *"O centro está na água ou fora do mapa…"* e nada muda. Troque o centro para *Posição atual* e Enter: funciona. Sem marcador nenhum, *Marcador do mapa* mostra *"(nenhum — ponha um marcador no mapa)"*.
39. **F10 com a escaramuça rodando, mude alguma coisa e Enter.** O rodapé troca para *"Reiniciar a escaramuça"* / *"Voltar"*. Confirme: os esquadrões antigos somem, a nova escaramuça começa e você vai para o novo líder. Backspace no lugar de confirmar volta ao rodapé normal.
40. **Aperte Espaço (Aleatório) 5 vezes**, olhando os valores: centro vira *Aleatório*, o raio fica entre 500 e 1500 m, facções e intensidade mudam, hora e clima viram *Aleatório*. Inicie com dois desses sorteios: deve funcionar, levando você para outro lugar do mapa.
41. **Hora 06:00 e Enter:** amanhece. **Hora *Aleatório*:** fica dia (entre 5 h e 20 h).
42. **Clima:** a linha lista os climas do mapa com nome legível. Escolha um de chuva (se houver) e inicie. Deve chover e continuar chovendo por uns 10 minutos.
43. **Mude raio, facções e intensidade, inicie, feche o jogo e abra de novo.** A página deve vir com os valores que você escolheu.

Responda como antes: só os passos que falharam ou ficaram estranhos. No passo 42, diga o nome do clima que escolheu.

---

# E6 — Troca de corpo ao morrer (15 min)

Ao morrer, abre uma tela com um plano tático (os setores coloridos, um X vermelho onde você caiu e os aliados numerados) e uma lista. Você escolhe quem assumir. Sem aliados disponíveis, chega um esquadrão de reforço em 10 s. O **Delete** mata o seu corpo na hora, para testar sem precisar levar tiro.

44. **Inicie uma escaramuça (Enter na página), espere uns 30 s e aperte Delete.** Em ~1,5 s abre a tela *"Você caiu"*: à esquerda o plano com setores azuis (seus), vermelhos (inimigos) e amarelos (disputados), o X e os números; à direita a lista, com função, distância, esquadrão e *"em veículo"* quando for o caso. Nenhum inimigo aparece no plano.
45. **Setas cima/baixo e Enter.** Você assume o aliado escolhido em até 2 s, na mesma câmera de antes (primeira ou terceira pessoa). Clicar numa linha ou num número seleciona; clicar de novo no mesmo assume.
46. **Delete de novo e, na tela, Espaço.** Você assume o aliado mais perto da linha de frente.
47. **Backspace ou Esc na tela de troca** não fecha: aparece *"Escolha um soldado para continuar."*.
48. **Aliados em combate de perto** (inimigo visível a menos de 30 m deles) não aparecem na lista. Se houver um aliado dirigindo ou na torre de um veículo, ele aparece e, ao ser assumido, você fica no assento dele.
49. **O corpo que você deixou** fica no chão e some depois, quando você não estiver olhando (alguns minutos).
50. **Sem aliados:** use a intensidade *Baixa* na página, vá para longe do seu esquadrão (ou espere ele morrer em combate) e aperte Delete com nenhum aliado vivo. A tela mostra *"Nenhum aliado disponível. Reforços em 10 s."* contando; no fim você está no líder de um esquadrão novo, perto da frente. Se não houver vaga no teto, aparece *"Reforços a caminho. Aguardando uma posição segura."* e o reforço chega assim que abrir vaga.

Responda como antes: só os passos que falharam ou ficaram estranhos. No passo 48, diga se ficou no assento do veículo.

---

# E7 — Roda de comandos do esquadrão (20 min)

Você começa liderando o seu esquadrão. A tecla **T** abre uma roda com 7 comandos em volta do centro da tela; o alvo é o ponto que estava no centro da mira quando você apertou T (até 800 m). Mova o mouse na direção do comando (não precisa estar em cima do botão) e clique em qualquer lugar; ou use esquerda/direita e Enter; Backspace cancela. Ao dar um comando aparece uma confirmação curta e, nos comandos com alvo, um ◆ azul com a distância no ponto, por 4 s.

51. **Inicie uma escaramuça e aperte T.** A roda abre com o jogo visível atrás; no centro, *"Ponto — N m"* (ou *"Veículo — N m"* mirando um veículo, ou *"Fora de alcance — usando 800 m"* mirando o céu). *"Entrar no veículo"* fica cinza se não houver veículo mirado nem você estiver num; *"Sair do veículo"* fica cinza se ninguém do esquadrão estiver embarcado.
52. **Seguir:** ande uns 200 m. O esquadrão acompanha; pare por 4 s e eles se espalham e se abrigam perto de você.
53. **Segurar posição:** eles ficam onde estão e atiram em quem aparecer; não seguem você.
54. **Atacar ali:** mire um ponto a 150–300 m. Eles avançam até lá lutando **e você pode ficar parado** (isso testa se o seu corpo atrapalha o grupo, R-11). Ao terminar, voltam a seguir você.
55. **Suprimir ali:** mire uma linha de árvores a ~200 m. Fogo contínuo por ~15 s; depois ficam na posição.
56. **Entrar e sair:** mire um veículo vazio a ~50 m e mande entrar; embarcam (se em 45 s alguém não conseguir, entra direto). Depois, *"Sair do veículo"*: desembarcam e se espalham em defesa.
57. **Reagrupar** com o esquadrão longe (uns 150 m): voltam correndo até perto de você e depois passam a seguir.
58. **Em veículo:** dirija um veículo com o esquadrão a pé e aperte T: a roda abre; *"Atacar ali"* mira através do para-brisa; *"Entrar no veículo"* sem mirar em nada embarca o esquadrão no seu veículo.
59. **Depois de morrer e assumir um soldado** (E6), T continua funcionando no esquadrão novo. Se o esquadrão não tiver mais ninguém além de você, T mostra *"Seu esquadrão não tem mais soldados."*.

Desde 07/12/2026 o plano B (seu corpo fora do grupo de IA, `D-52`) é o padrão. Se no passo 54 os soldados ficarem parados perto de você, diga.

---

# E8 — Menu de assistências (10 min)

**F11** abre o menu de assistências a qualquer momento, inclusive no meio do combate. Na Fase 1 só a *Troca automática de corpo* tem efeito; as outras aparecem com *"Disponível na Fase N"* e ficam salvas para depois.

60. **Aperte F11 no meio da partida.** Abre um painel central com 13 assistências e o idioma; o jogo continua visível em volta. Setas cima/baixo escolhem a linha (o texto do botão fica amarelo); Enter ou esquerda/direita mudam o valor; clicar no botão também muda. Backspace fecha. F11 com o menu aberto não faz nada.
61. **Ligue a *Troca automática de corpo*, feche e aperte Delete** (ou morra em combate). Você passa direto para o aliado mais perto de onde caiu, **sem tela de troca**. (Este é o teste 3 da E6.)
62. **Saia do jogo e abra de novo** (`tools\jogar.bat`). F11: a troca automática continua ligada.
63. **Mude o Idioma para English.** O menu muda na hora para inglês; as notificações seguintes (por exemplo, a confirmação de um comando com T) também. Volte para Português.
64. **Arquivo corrompido:** com o jogo fechado, abra `Documentos\My Games\ArmaReforger\profile\ArcadeSkirmish\settings.json` e escreva qualquer lixo no lugar do conteúdo. Abra o jogo: ele inicia normalmente, aparece o aviso *"Configuração corrompida: valores padrão restaurados."*, e na pasta há um `settings.corrupt.json` e um `settings.json` novo.

Responda como antes: só os passos que falharam ou ficaram estranhos.

---

# E9 — Fechamento da Fase 1: Arland, partida longa, desempenho

Antes de cada protocolo eu aplico a configuração dele no seu perfil (com o jogo fechado) e depois restauro; você só joga. Se preferir fazer sozinho: `python tools/testes/aplicar.py P1` (troque pelo protocolo) e, no fim, `python tools/testes/aplicar.py --restaurar`.

65. **Arland (P2, 15 min):** `tools\jogar-arland.bat`. Na página, centro *Aleatório* e intensidade *Alta*. Lute, morra duas vezes, comande o esquadrão. Os soldados **andam** (vão até os setores, não ficam parados onde nasceram).
66. **Everon, os soldados andam:** em Everon, confira também que os esquadrões se movem e os motorizados dirigem pelas estradas. (Corrigi nesta etapa o navmesh dos dois mundos; antes a IA podia ficar parada.)
67. **Partida integrada (P1, 30 min, Everon):** comece pela página (o início leva até 10 s); use cada um dos 7 comandos pelo menos uma vez; morra 5 vezes (3 escolhendo na lista, 1 com Espaço = mais perto da frente, 1 com a troca automática ligada no F11 no meio da partida); fique 2 min parado num setor de retaguarda (3 vezes: em campo aberto, atrás de um morro ou dentro de uma casa, e dirigindo pela retaguarda) e diga se percebeu a ação chegar em até 90 s; olhe pela luneta para um setor inimigo por 3 min (ninguém pode surgir do nada); reinicie pelo F10 com outra intensidade.
68. **Desempenho (P3):** `tools\jogar.bat`. A escaramuça começa sozinha. Fique parado num ponto, olhando numa direção fixa, sem atirar. Anote o FPS médio entre **2:30 e 3:30** de partida e entre **4:20 e 5:20** (aos 4:00 a lógica do mod congela de propósito). Diga os dois números e a sua placa de vídeo.
69. **Estabilidade (P4, 2 h):** `tools\jogar.bat -arcIntensity 2`. Começa sozinha e troca de corpo sozinha; deixe rodando 2 horas. Anote a memória do processo no Gerenciador de Tarefas aos 5 min e no fim.
70. **Módulos desligados (RNF-05):** duas partidas curtas em Arland (5 min cada), uma com a roda de comandos desligada e outra com a troca de corpo desligada. Nada de erro; sem troca de corpo, ao morrer você volta em 5 s como líder de um esquadrão novo.
71. **Funcionalidades herdadas (P5):** repita os testes da EM (direção pelo posto de artilheiro, mira e recarga da torre, loja F6/F7) numa escaramuça e num cenário vanilla. Morra e troque de corpo em terceira pessoa e em primeira: o novo corpo mantém a câmera. Dirigindo pelo posto de artilheiro com a mira travada (Shift), morra: o veículo não fica acelerando sozinho.

Responda com os números do 68 e do 69 e só os passos que falharam ou ficaram estranhos.

---

# E10 — Fase 1.1: mira fina, comandos novos, lista e zeragem (40 min)

Jogue pelo `tools\jogar.bat` (liga os logs que as provas S1 e S2 precisam). Se a prova S2 (passo 75) ou a S1 (passo 84) falhar, pode pular o resto da seção: eu aplico a regra da etapa sem nova rodada.

**A — Mira fina (posto de artilheiro, terceira pessoa)**

72. **Mira fina:** segure Shift e depois Ctrl: a torre e a retícula andam bem mais devagar com o mesmo movimento do mouse. Solte o Ctrl: volta ao normal, sem pulo. Cuidado: com Ctrl seguro, a roda do mouse abre/fecha a escotilha.
73. **Ctrl sem efeito fora do Shift:** Ctrl sozinho, Caps Lock + Ctrl e mira pela ótica com Ctrl: nada muda.
74. **Herdadas:** repita direção pelo posto de artilheiro, mira e recarga da torre, em `ARC_Eden` sem escaramuça e num cenário vanilla.

**B — Roda e lista (escaramuça em Eden, intensidade Baixa)**

75. **Formação (prova S2):** T → Formação ▸ → Linha. Aparece `Esquadrão: formação em linha.` e o esquadrão anda em linha atrás de você. Depois de "Atacar ali" (até voltarem a seguir) e de um combate, continuam em linha.
76. **Modo de combate:** "Segurar fogo" com inimigos à vista: não atiram. "Só revidar": só atiram depois de levar tiro. "Atirar à vontade": normal. Com "Suprimir ali" em andamento, "Segurar fogo" interrompe a supressão.
77. **A escolha vai com você:** escolha Coluna e Segurar fogo, morra e assuma um soldado de outro esquadrão: o novo esquadrão fica em coluna e segurando fogo; o antigo volta a atirar.
78. **Curar:** ferido (sem morrer), T sem mirar ninguém → Curar: um soldado vem e trata você. Mirando um soldado ferido do esquadrão, o tratamento vai para ele. Ninguém ferido: Curar fica cinza.
79. **Veículo ▸:** "Entrar no veículo mirado" num caminhão a ~250 m: vão até ele e embarcam. "Desembarque imediato" com todos embarcados: saem na hora e se espalham. "Desvirar veículo" mirando um carro capotado: desviram; com o carro em pé, fica cinza.
80. **Navegação:** os 7 comandos de antes nos mesmos lugares, mais as 4 entradas novas. Entre num submenu e volte por "◂ Voltar" e pelo Backspace; Backspace na roda principal fecha. Diga se os símbolos ▸ ◂ ● aparecem ou viram quadradinhos, e se os botões ficaram encostados.
81. **Lista do esquadrão:** canto inferior esquerdo, `Esquadrão N/N`, você primeiro com `(você)`, uma linha por soldado com nome e função. Um soldado morre: `N-1/N` e a linha some. Assuma um soldado de outro esquadrão sem liderar: a lista muda para ele. Os nomes aparecem legíveis (sem `#AR-...`)?
82. **Lista e assistências:** no F11, desligue "Lista do esquadrão": some na hora; ligue: volta. Abra a loja (F6): a lista some enquanto ela está aberta.
83. **Desligar o INF:** eu desligo o módulo no perfil; partida curta de 3 min: sem roda, sem lista, sem erro.

**C — Zeragem automática**

84. **Prova S1:** com um fuzil de mira de ferro e depois com luneta, mire alvos a distâncias diferentes. Aparece a distância perto da retícula e, atirando a ~300 m, a bala cai no ponto mirado.
85. **Congela ao mirar:** mire um alvo a ~200 m: mostra `200 m`. Sem soltar a mira, olhe outro a ~400 m: continua 200. Solte e mire de novo: 400.
85b. **Medir de novo (N):** ainda na mira, no alvo a ~400 m, aperte **N**: muda para 400 m sem soltar a mira. Aperte N mirando o céu: continua 400.
86. **Céu e parede:** mirando o céu, mantém a última distância (ou `— m` se ainda não houver). Uma parede a 3 m é ignorada.
87. **A automática vence:** na mira, aperte PgUp: a zeragem volta sozinha em até meio segundo.
88. **Qualquer cenário:** num cenário vanilla de Everon, sem escaramuça, funciona igual.
89. **Desligar:** no F11 (dentro do mod), desligue a zeragem: mirar não mexe na zeragem e o texto não aparece. Na torre de um veículo, nada acontece.
90. **Desligar o ZER:** eu desligo o módulo no perfil; a zeragem manual (PgUp/PgDn) funciona como no jogo base, sem erro.

Responda só os passos que falharam ou ficaram estranhos, e o que viu nos passos 80 e 81.


---

## E11 — Fase 1.2: apoio de morteiro (passos 91–110)

Jogo pelo `tools\jogar.bat` (liga os logs das provas e as entradas DEBUG da roda). Escaramuça em `ARC_Eden`, intensidade Baixa. O seu morteiro fica atrás da linha, longe da frente: use o mapa (M) para achá-lo.

**A — Morteiro pela roda (prova S5)**

91. **Missão pela roda:** mire um ponto a ~400 m (num campo aberto, longe de você) → T → Apoio de fogo ▸ → "Fogo no ponto mirado (24)". Aparecem "pedido recebido, 6 granadas", depois "disparando" e "Granadas chegando!". As 6 granadas caem perto do ponto. Abra a roda de novo: a entrada mostra 18. Diga mais ou menos quanto tempo levou do pedido ao primeiro tiro.
92. **Alcance (DEBUG):** na roda de apoio aparecem "DEBUG: fogo a 1200 / 2500 / 4000 m". Use cada uma (esperando a missão anterior terminar): diga em quais as granadas caíram.
93. **Granada simulada (DEBUG):** mire um ponto a ~200 m e use "DEBUG: granada simulada". Diga se uma granada caiu do céu e explodiu (é o plano B, caso o tiro de verdade falhe).
94. **Guarnição sob fogo:** durante uma missão, atire perto dos dois soldados do morteiro (sem acertá-los). Eles continuam atirando, ou aparece "missão incompleta"?
95. **Alvo perto:** peça fogo a ~60 m de você. Aparece "Alvo perto de você! Peça de novo em 5 s". Peça de novo no mesmo ponto: a missão sai. (Afaste-se!)
96. **Recusas:** peça fogo com uma missão em andamento: "Morteiro ocupado". Gaste as granadas até acabarem: o pedido seguinte dá "sem granadas" e a entrada fica cinza com o motivo.
97. **Time perdido:** vá até o seu morteiro e mate a guarnição (ou destrua o morteiro com uma granada). Aparece "Time de morteiro perdido! Novo time em 180 s". Depois de 3 min: "Novo time de morteiro pronto, 12 granadas", em outro lugar, fora da sua vista.
98. **Troca de corpo:** morra perto do morteiro: os dois soldados do morteiro **não** aparecem na lista da troca de corpo.
99. **Sem liderar:** assuma um soldado que não lidera (ou fique sem esquadrão vivo) e aperte T: abre só a roda de apoio, sem "Voltar".
100. **Roda principal:** liderando, a roda tem 12 entradas: as 11 de antes nos mesmos lugares, mais "Apoio de fogo ▸". O "◂ Voltar" e o Backspace voltam.

**B — Morteiro pelo mapa (prova S6)**

101. **Abrir:** T → Apoio de fogo ▸ → "Fogo pelo mapa": o mapa abre, com a mensagem de como pedir. A tecla M também abre o mapa?
102. **Desenho:** no mapa, um losango azul no seu morteiro e dois círculos azuis (alcance máximo e mínimo). O morteiro inimigo não aparece. No canto, "Morteiro: N granadas". Os círculos ficam centrados no losango quando você arrasta e dá zoom?
103. **Pedido:** botão direito num cruzamento ou prédio isolado → "Pedir morteiro aqui". Um círculo vermelho aparece no ponto, e as granadas caem nele (diga se caíram longe).
104. **Fechar e reabrir:** feche e abra o mapa 3 vezes; o menu do botão direito tem uma entrada só de "Pedir morteiro aqui".
105. **Time perdido no mapa:** com o time morto, o mapa não mostra losango nem círculos, só "Morteiro: volta em N s".

**C — Morteiro inimigo (opcional; eu ligo a chave no perfil antes)**

106. Deixe-se ver pelo inimigo e depois espere em posição. Em até ~4 min aparece "Morteiro inimigo! Procure abrigo." e granadas caem perto de onde você foi visto. Escondido e sem ser visto, nada acontece.

**D — Pendentes da E10**

107. Passos 75–79 (formação, modo de combate, a escolha vai com você, curar, veículo).
108. Passos 81–82 (lista do esquadrão: nomes legíveis?).
109. Passo 72 com o aviso da escotilha: com Ctrl seguro, a roda do mouse abre/fecha a escotilha? Incomoda?
110. **Zeragem:** com o AK-74 (mira de ferro), mire um alvo a ~100 m: a distância mostrada deve ser **100 m**, não 440. Se houver uma luneta com degraus no arsenal, repita o passo 84 com ela.

Responda os passos que falharam ou ficaram estranhos, mais os números pedidos nos passos 91, 92, 93 e 103.
