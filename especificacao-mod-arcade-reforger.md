# Especificação Funcional — Mod "Escaramuça Arcade" para Arma Reforger

> **Versão:** 1.0 — 05/12/2026
> **Autor:** Direção criativa
> **Público-alvo deste documento:** agente implementador técnico, que vai traduzir estes requisitos funcionais em requisitos técnicos (arquitetura, classes, prefabs, configurações e scripts no Enfusion Workbench / Enforce Script).

---

## 0. Como ler este documento

- Cada requisito tem um **identificador único** (ex.: `ESC-03`). Use esses identificadores ao gerar os requisitos técnicos, tarefas e testes, para manter a rastreabilidade.
- **Prioridade:**
  - **P0**: essencial. Sem isso o mod não tem identidade.
  - **P1**: importante. Entra logo depois do P0.
  - **P2**: desejável. Camadas extras.
- **Parâmetros configuráveis** aparecem com um valor padrão sugerido. Todos devem poder ser ajustados sem recompilar (arquivo de configuração e/ou menu do jogo), salvo indicação em contrário.
- **Critérios de aceite** seguem o formato *Dado / Quando / Então* e devem virar testes manuais ou automatizados.
- Este documento descreve **o quê** e **por quê**. O **como** fica a cargo do agente implementador, que deve respeitar a seção 8 (diretrizes de implementação).
- Unidades: metros, segundos, quilômetros por hora.

---

## 1. Visão do produto

### 1.1 Proposta

Um modo de jogo **single player** para Arma Reforger que entrega uma experiência **arcade**: combate constante ao redor do jogador, decisões rápidas e o mínimo de atrito operacional. A inspiração é o mod *Random Infantry Skirmish* do Arma 3: batalhas dinâmicas entre esquadrões de IA, com o jogador inserido no meio delas.

### 1.2 Pilares de design

1. **Ação contínua**: o jogador nunca deve ficar mais de 60 segundos sem contato ou sem um objetivo claro por perto.
2. **Atrito mínimo**: tarefas tediosas (procurar munição, pilotar com as duas mãos, esperar o respawn) são simplificadas ou automatizadas.
3. **Controle total do jogador**: as assistências reduzem o trabalho, mas não tiram as decisões. Toda assistência pode ser desligada.
4. **Legibilidade**: o jogador sempre entende o que está acontecendo (onde está o inimigo, o que os aliados estão fazendo, por que morreu).
5. **Preservar a identidade do Reforger**: balística, ambiente e armas continuam críveis. O arcade está no **ritmo e na fricção**, não em efeitos exagerados na tela.

### 1.3 Funcionalidades já existentes (não reimplementar)

| Funcionalidade | Observação para integração |
|---|---|
| Mira em terceira pessoa | Os novos sistemas devem funcionar tanto em primeira quanto em terceira pessoa. |
| Direção de veículos terrestres sem motorista | O jogador pode dirigir e atirar ao mesmo tempo. O sistema de aeronaves (seção 4.7) deve reaproveitar o mesmo conceito, adaptado para o voo. |

### 1.4 Fora de escopo (decisão da direção criativa)

Os itens abaixo foram **avaliados e descartados**. Não devem ser implementados:

- Marcadores visuais ou sonoros de acerto, som de confirmação de abate e lista de abates na tela.
- Assistência de mira (atração da mira, ímã de projéteis ou similares), em qualquer dispositivo de entrada. **Não** entra nesta proibição a zeragem automática (INF-07), que só ajusta o degrau da mira e mantém a balística real (decisão do usuário, 08/12/2026). Também **não** entra a atração leve da mira nas armas montadas na aeronave e operadas de um assento dela (AER-13), com chave no menu de assistências (decisão do usuário, 11/12/2026). Essa exceção não vale para armas pessoais (inclusive as de um passageiro atirando de dentro da aeronave), armas a pé, torres de veículos terrestres nem morteiro e artilharia.
- Mudanças em veículos terrestres (física, reparo, fumaça, câmera, alertas de ameaça).
- Multiplayer: não é objetivo. O código não deve **impedir** uma adaptação futura, mas não precisa suportá-la.

---

## 2. Glossário

| Termo | Definição |
|---|---|
| **Escaramuça** | Sessão de jogo ativa, com uma área de combate, facções e regras definidas. |
| **Área de combate** | Região circular no mapa onde a escaramuça acontece. |
| **Setor** | Subdivisão da área de combate que pode pertencer a uma facção ou estar neutra/disputada. |
| **Linha de frente** | Fronteira entre os setores controlados por facções diferentes. |
| **Esquadrão** | Grupo de soldados de IA com um líder e uma ordem atual. |
| **Ponto de surgimento** | Local onde novos esquadrões aparecem. |
| **Pontos de requisição (PR)** | Moeda do jogador dentro da escaramuça. |
| **Sequência de abates** | Contagem de abates consecutivos do jogador sem morrer. |
| **Apoio** | Ação especial liberada por sequência de abates ou comprada com PR (morteiro, drone etc.). |
| **Troca de corpo** | Mecanismo pelo qual o jogador assume o controle de outro soldado aliado vivo. |
| **Voo assistido** | Conjunto de assistências de pilotagem de aeronaves (seção 4.7). |

---

## 3. Arquitetura funcional (visão geral)

```
┌──────────────────────────────────────────────────────────┐
│ Configuração da Escaramuça (menu inicial)                │
└───────────────┬──────────────────────────────────────────┘
                ▼
┌──────────────────────────┐    ┌──────────────────────────┐
│ Diretor de Escaramuça    │◄──►│ Linha de Frente / Setores│
│ (orçamento de IA, ondas, │    └──────────────────────────┘
│  eventos, intensidade)   │
└───────┬──────────────────┘
        ▼
┌──────────────────┐ ┌──────────────────┐ ┌──────────────────┐
│ Esquadrões de IA │ │ Economia (PR,    │ │ Eventos e        │
│ (comportamento   │ │ sequências,      │ │ Atmosfera        │
│  legível)        │ │ apoios)          │ │ (música, rádio)  │
└──────────────────┘ └──────────────────┘ └──────────────────┘
        ▲                     ▲
        │                     │
┌───────┴─────────────────────┴────────────────────────────┐
│ Jogador: troca de corpo, ferimentos, munição, comandos,  │
│ marcação, voo assistido                                  │
└───────────────┬──────────────────────────────────────────┘
                ▼
┌──────────────────────────────────────────────────────────┐
│ Progressão persistente (perfil, desbloqueios, medalhas)  │
└──────────────────────────────────────────────────────────┘
```

**Requisito estrutural:** cada módulo da seção 4 deve poder ser **ligado ou desligado** de forma independente, sem quebrar os outros. Onde houver dependência, ela está declarada no requisito.

---

## 4. Requisitos funcionais

### 4.1 Gerador de Escaramuças — `ESC` (P0)

**Objetivo:** criar batalhas dinâmicas e contínuas em qualquer ponto do mapa, sem missão roteirizada.

#### ESC-01 — Configuração da escaramuça (P0)
O jogador configura a escaramuça antes de começar, em um menu, com os campos:

| Campo | Tipo | Padrão | Faixa |
|---|---|---|---|
| Centro da área | Ponto escolhido no mapa | Posição atual do jogador | Qualquer ponto em terra |
| Raio da área | Metros | 800 | 300 – 3000 |
| Facção do jogador | Lista | Primeira facção disponível | Facções jogáveis carregadas |
| Facção inimiga | Lista | Facção oposta | Diferente da do jogador |
| Intensidade | Baixa / Média / Alta / Extrema | Média | — |
| Dificuldade | Ver PRG-03 | Normal | — |
| Modo de jogo | Ver PRG-02 | Escaramuça livre | — |
| Hora do dia e clima | Fixo ou aleatório | Atual do mapa | — |

- A configuração mais recente deve ficar salva e vir preenchida na próxima sessão.
- Deve existir o botão **"Aleatório"**, que sorteia todos os campos com valores válidos.

**Critérios de aceite**
- Dado o menu aberto, quando o jogador escolhe um ponto na água ou fora do mapa, então o sistema recusa e pede outro ponto.
- Dado uma configuração concluída, quando o jogador inicia, então a escaramuça começa em até 10 segundos (excluindo o carregamento do mapa).

#### ESC-02 — Surgimento de esquadrões fora da visão (P0)
- Esquadrões novos devem surgir **fora do campo de visão do jogador** e a uma distância mínima dele.
- Parâmetros:
  - `distancia_minima_surgimento`: 300 m
  - `distancia_maxima_surgimento`: raio da área + 200 m
- O sistema deve verificar a linha de visão: nenhum soldado deve "aparecer do nada" na frente do jogador, inclusive quando ele estiver olhando por mira telescópica ou binóculo.
- O surgimento deve acontecer preferencialmente nos setores que a facção controla (ver FRT).

**Critérios de aceite**
- Dado o jogador olhando em qualquer direção com mira telescópica, quando um esquadrão surge, então ele não está visível na tela no momento do surgimento.

#### ESC-03 — Diretor de escaramuça e orçamento de IA (P0)
Um componente central ("diretor") controla quantos soldados existem e quando novos esquadrões surgem.

| Parâmetro | Baixa | Média | Alta | Extrema |
|---|---|---|---|---|
| Soldados de IA ativos (total, as duas facções) | 30 | 50 | 70 | 90 |
| Tamanho do esquadrão | 4 – 6 | 4 – 8 | 6 – 8 | 6 – 10 |
| Intervalo mínimo entre ondas | 90 s | 60 s | 45 s | 30 s |
| Chance de esquadrão motorizado | 10% | 20% | 30% | 40% |

- Os valores da tabela são padrões configuráveis.
- O teto de soldados ativos é **rígido**: o diretor nunca ultrapassa esse número.
- O diretor deve manter as facções **aproximadamente equilibradas** (diferença máxima configurável, padrão 30%), com correção gradual a favor da facção perdedora para manter a batalha viva.
- Corpos e veículos destruídos devem ser removidos depois de um tempo e/ou acima de um limite, sempre fora da visão do jogador:
  - `tempo_limpeza_corpos`: 180 s
  - `limite_corpos`: 40

#### ESC-04 — Objetivos dos esquadrões (P0)
Cada esquadrão de IA recebe uma ordem coerente com o estado da linha de frente:

- **Atacar** um setor inimigo ou disputado adjacente;
- **Defender** um setor próprio ameaçado;
- **Reforçar** um setor disputado;
- **Patrulhar** a retaguarda (baixa prioridade).

O diretor deve concentrar a maior parte dos combates **perto do jogador**:
- `raio_foco_jogador`: 500 m
- `percentual_combate_no_foco`: 70%

#### ESC-05 — Garantia de ação contínua (P0)
Se o jogador ficar mais de `tempo_sem_contato` (padrão 60 s) sem contato inimigo num raio de 400 m, o diretor deve criar uma situação de combate próxima: desviar um esquadrão inimigo ou criar uma onda direcionada.

**Critério de aceite:** dado o jogador parado num setor seguro, quando passam 60 s sem contato, então em até 90 s há um inimigo a menos de 400 m vindo na direção dele.

---

### 4.2 Linha de Frente Dinâmica — `FRT` (P1)

**Depende de:** ESC.

#### FRT-01 — Divisão em setores (P1)
- A área de combate é dividida em setores. A forma (grade hexagonal, grade quadrada ou baseada em localidades do mapa) fica a critério do implementador. O padrão sugerido é usar as localidades nomeadas do mapa quando existirem, completando com uma grade.
- Tamanho-alvo do setor: 150 a 300 m.
- No início, cada facção controla uma metade da área, dividida por uma linha aleatória que passa perto do centro. Os setores na linha começam disputados.

#### FRT-02 — Captura (P1)
- Um setor muda de dono quando uma facção tem presença **dominante** nele por um tempo contínuo:
  - `razao_dominancia`: 2:1 em número de soldados vivos
  - `tempo_captura`: 45 s
- Só é possível capturar setores **adjacentes** a um setor próprio.
- O jogador conta como **3 soldados** na presença (configurável).

#### FRT-03 — Efeitos da linha de frente (P1)
- Os pontos de surgimento de cada facção avançam e recuam conforme os setores que ela controla (ESC-02).
- Um setor cercado por inimigos (sem ligação com a área principal da facção) não gera reforços.

#### FRT-04 — Visualização (P1)
- O mapa do jogo mostra os setores com as cores das facções e marca os disputados.
- Ao capturar ou perder um setor, aparece uma notificação curta no canto da tela e uma frase no rádio (ver ATM-02).

#### FRT-05 — Condição de vitória (P1)
- A escaramuça livre **não tem fim obrigatório**.
- Se uma facção controlar 100% dos setores, a escaramuça termina com tela de resultado e opção de recomeçar ou continuar com uma contraofensiva (o diretor devolve 30% dos setores ao perdedor).

---

### 4.3 Troca de Corpo — `TRC` (P0)

**Objetivo:** substituir o respawn tradicional, mantendo o ritmo no single player.

#### TRC-01 — Troca ao morrer (P0)
- Quando o jogador morre, abre a **tela de troca**: um mapa tático com os soldados aliados vivos e elegíveis.
- O jogador escolhe um soldado e assume o controle dele na hora (tempo-alvo de transição: até 2 s).
- Atalho: tecla para "assumir o aliado mais próximo da linha de frente".
- Opção de configuração **"troca automática"**: assume o aliado elegível mais próximo do local da morte, sem abrir a tela.

#### TRC-02 — Troca voluntária (P1)
- Com o jogador vivo, uma tecla abre a mesma tela e permite trocar a qualquer momento.
- `recarga_troca_voluntaria`: 30 s
- Não é permitido trocar com inimigos a menos de 50 m do soldado de **origem** (evita fugir de um combate perdido). Configurável; pode ser desligado.

#### TRC-03 — Elegibilidade (P0)
Um soldado aliado é elegível quando:
- está vivo e não está caído (ver INF-01);
- não está a menos de `distancia_minima_inimigo_troca` (padrão 30 m) de um inimigo visível para ele.

A tripulação de veículos é elegível; o jogador assume o assento que aquele soldado ocupa.

#### TRC-04 — Corpo deixado para trás (P0)
- Na troca voluntária, o corpo anterior volta a ser IA e **entra no esquadrão mais próximo**.
- Na troca por morte, o corpo segue as regras normais de limpeza (ESC-03).

#### TRC-05 — Sem aliados elegíveis (P0)
Se não houver nenhum aliado elegível, o sistema cria um esquadrão aliado no ponto de surgimento aliado mais próximo da linha de frente e o jogador assume o líder. Há uma espera de `tempo_espera_sem_aliados` (padrão 10 s), mostrada na tela.

#### TRC-06 — Equipamento (P1)
O jogador assume o soldado **com o equipamento que ele tem**. O kit escolhido com PR (REQ-02) só vale para o soldado em que o jogador está no momento da compra.

**Critérios de aceite**
- Dado o jogador morto e 5 aliados elegíveis, quando escolhe um, então controla esse soldado em até 2 s, com a câmera no modo em que estava antes.
- Dado o jogador num helicóptero controlado por ele, quando troca voluntariamente para um soldado no chão, então a aeronave passa para um piloto de IA, que pousa em segurança ou segue o último comando de órbita (ver AER-03).

---

### 4.4 Pontos de Requisição — `REQ` (P1)

#### REQ-01 — Ganho de pontos (P1)

| Ação | PR (padrão) |
|---|---|
| Abate de infantaria | 10 |
| Abate de tripulante ou veículo leve destruído | 25 |
| Veículo blindado destruído | 75 |
| Aeronave destruída | 100 |
| Participação na captura de setor (estar no setor) | 50 |
| Esquadrão aliado sob seu comando captura setor | 25 |
| Cumprir missão de apoio aéreo (AER-09) | 75 |
| Resgatar soldado aliado caído (INF-01) | 15 |

- A sequência de abates (SEQ) **não** é perdida ao trocar de corpo voluntariamente; é zerada na morte.
- Os PR **não** são perdidos na morte.

#### REQ-02 — Loja de requisição (P1)
Abre pelo menu tático. Categorias:

- **Kits de infantaria:** fuzileiro, metralhador, antitanque, atirador de precisão, médico, sapador. Os kits são montados a partir do arsenal das facções carregadas.
- **Veículos:** leve, de transporte, blindado, helicóptero de transporte, helicóptero armado (se existir no conteúdo carregado).
- **Apoios:** os mesmos de SEQ-02, a preço fixo.
- **Esquadrão de reforço:** um esquadrão aliado de IA que segue o jogador.

Regras:
- Os itens só podem ser comprados com o jogador num **setor aliado** e a mais de 100 m do inimigo mais próximo.
- Os veículos surgem num ponto livre próximo (até 50 m) ou no heliponto/base aliado mais próximo, no caso das aeronaves.
- Os preços ficam num arquivo de configuração. Os valores padrão são a cargo do implementador, para balanceamento, desde que um helicóptero armado custe ao menos 10 vezes mais que um kit de infantaria.

---

### 4.5 Sequências de Abates e Apoios — `SEQ` (P1)

#### SEQ-01 — Liberação (P1)

| Abates consecutivos | Apoio liberado |
|---|---|
| 3 | Drone de reconhecimento |
| 5 | Barragem de morteiro |
| 7 | Lançamento de suprimentos |
| 10 | Helicóptero armado de IA |

- Os apoios liberados ficam guardados (até 1 de cada tipo) e o jogador usa quando quiser.
- Cada apoio também pode ser comprado com PR (REQ-02).

#### SEQ-02 — Comportamento dos apoios (P1)
- **Drone de reconhecimento:** por 45 s, revela e marca (ver INF-04) os inimigos em um raio de 300 m em torno do ponto escolhido. Os inimigos marcados aparecem para o jogador e são anunciados pelos aliados.
- **Barragem de morteiro:** 8 projéteis com dispersão de 40 m num ponto marcado, começando 10 s depois da solicitação, com aviso no rádio. O fogo amigo é possível; a área deve ser mostrada no mapa.
- **Lançamento de suprimentos:** caixa com munição para todas as armas da facção e kits de primeiros socorros, que cai num ponto marcado em até 20 s.
- **Helicóptero armado de IA:** por 90 s, um helicóptero armado aliado orbita o ponto marcado e ataca os inimigos detectados. Se for abatido, o apoio acaba.

#### SEQ-03 — Interface de solicitação (P1)
- Uma tecla abre uma roda com os apoios disponíveis.
- Depois de escolher, o jogador marca o alvo **olhando para o ponto** (com distância máxima de 1500 m) ou pelo mapa.

---

### 4.6 Infantaria — `INF`

#### INF-01 — Ferimentos simplificados (P0)
Substituir o sistema de ferimentos padrão (para jogador e IA aliada/inimiga, configurável) por três estados:

| Estado | Condição | Efeito |
|---|---|---|
| **Ferido** | Vida abaixo de 60% | Leve oscilação da mira; regeneração parcial possível |
| **Sangrando** | Acertado e ainda não tratado | Perde 1% de vida por segundo até tratar |
| **Caído** | Vida chega a 0 sem dano letal na cabeça | Não pode agir; morre em `tempo_caido` (padrão 45 s) se não for socorrido |

Regras:
- **Bandagem com uma tecla:** segurar por 3 s interrompe o sangramento e recupera 10% da vida. Requer um kit de primeiros socorros (o kit padrão tem 3 usos; as caixas de suprimento reabastecem).
- **Regeneração fora de combate:** sem tomar dano nem atirar por 10 s, a vida se regenera até 60%, a 5% por segundo.
- **Acima de 60%**, só com kit médico (que restaura até 100% em 6 s).
- **Caído:** um aliado (jogador ou IA) pode reanimar em 5 s, levantando o soldado com 30% de vida. A IA aliada próxima tenta reanimar o jogador quando ele estiver caído; nesse caso, a troca de corpo só é oferecida ao fim do tempo ou se o jogador desistir.
- **Dano na cabeça** acima do limite leva à morte imediata (sem estado caído).
- A tela deve indicar o estado atual de forma discreta (por exemplo, um ícone e o escurecimento das bordas), coerente com o pilar de legibilidade e sem marcadores de acerto.

#### INF-02 — Munição sem atrito (P0)
- Ao passar a menos de 2 m de corpos ou caixas de munição, o jogador **recolhe automaticamente** os carregadores compatíveis com as armas que já carrega, até o limite do inventário.
- Uma notificação curta mostra o que foi recolhido (por exemplo, "+3 carregadores 5,45 mm").
- Itens que não são munição continuam exigindo interação manual.
- Opção de configuração para desligar.

#### INF-03 — Roda de comandos do esquadrão (P0)
- O jogador lidera o esquadrão do soldado que controla, se for o líder, ou passa a liderar automaticamente ao assumir um soldado (configurável: "sempre liderar o esquadrão ao assumir").
- Uma tecla abre uma roda com os comandos:

| Comando | Comportamento esperado |
|---|---|
| **Seguir** | Formação solta atrás do jogador, abrigando-se quando ele para |
| **Segurar posição** | Ficam onde estão, abrigados, atirando em quem aparecer |
| **Atacar ali** | Avançam até o ponto mirado usando cobertura e fogo e movimento |
| **Suprimir ali** | Fogo contínuo de supressão na direção/ponto mirado por 15 s |
| **Entrar no veículo** | Embarcam no veículo mirado ou no do jogador |
| **Sair do veículo** | Desembarcam e assumem posição defensiva |
| **Reagrupar** | Voltam correndo para perto do jogador, ignorando alvos secundários |
| **Formação** (submenu) | Cunha, linha, coluna ou coluna escalonada. Sem efeito com o esquadrão embarcado |
| **Modo de combate** (submenu) | Atirar à vontade, segurar fogo ou só revidar. Vale também para os artilheiros de IA embarcados |
| **Curar** | Um soldado vai até o ferido mirado (ou o mais próximo) e o trata |
| **Veículo** (submenu) | Entrar no veículo mirado, desembarque instantâneo e desvirar o veículo mirado |

- A roda é organizada em submenus: a primeira roda mantém os 7 comandos originais e dá acesso aos submenus.
- A formação e o modo de combate escolhidos acompanham o jogador quando ele passa a liderar outro esquadrão. O esquadrão deixado volta ao que tinha antes.

- O alvo do comando é o ponto no centro da mira do jogador (alcance até 800 m).
- A roda deve funcionar a pé e dentro de veículos e aeronaves.
- Os soldados confirmam o comando com uma frase curta no rádio (ATM-02).

#### INF-04 — Marcação de inimigos (P0)
- Uma tecla marca o inimigo, veículo ou ponto no centro da mira (alcance até 1000 m).
- Um marcador aparece no mundo por `duracao_marcacao` (padrão 10 s para soldados, 20 s para veículos) e no mapa.
- Os aliados de IA num raio de 300 m:
  - recebem o conhecimento do alvo (passam a saber da existência e posição dele);
  - um deles anuncia no rádio com a direção e a distância aproximada (por exemplo, "Contato, noroeste, 300 metros!");
  - priorizam o alvo se estiverem livres.
- O marcador **não** acompanha o alvo se ele sair da linha de visão do jogador por mais de 3 s; fica a última posição conhecida.

#### INF-05 — IA legível (P1)
Mudanças de comportamento da IA (amiga e inimiga) para tornar a batalha compreensível e mais viva:

- **Falas contextuais** audíveis a até 40 m: contato, recarregando, granada, ferido, "avançando", "cobrindo", pedido de médico.
- **Flanqueio visível:** ao atacar uma posição, parte do esquadrão fixa o alvo com fogo enquanto outra parte contorna. O padrão deve ser reconhecível pelo jogador.
- **Uso de fumaça:** a IA lança granada de fumaça para atravessar áreas abertas sob fogo ou para recolher feridos, se tiver.
- **Reação à supressão:** fogo próximo (projéteis passando a menos de 3 m) faz o soldado procurar abrigo, reduzir a precisão e a cadência de tiro. Isso vale para a IA, não para o jogador.
- **Socorro a feridos:** a IA tenta reanimar aliados caídos (INF-01) quando é razoavelmente seguro.
- **Abandono de veículo danificado:** a tripulação sai de veículos muito danificados antes da destruição.

**Critério de aceite:** num teste de 10 minutos em intensidade média, um observador consegue identificar ao menos 3 flanqueios e 3 usos de fumaça pela IA.

---

#### INF-06 — Lista do esquadrão (P1)
- Sempre na tela, durante a escaramuça: o esquadrão do soldado que o jogador controla, liderando ou não.
- Cabeçalho com `vivos/total`; o total é o tamanho inicial do esquadrão, contando o jogador.
- Uma linha por soldado vivo, com nome e função (por exemplo, "Ivanov — Metralhador"). Os mortos não aparecem.
- Desligável no menu de assistências (PRG-04), ligada por padrão.

#### INF-07 — Zeragem automática da mira (P1)
- Ao entrar na mira de uma arma a pé, a distância até o ponto no centro da mira é medida e a zeragem da mira vai para o degrau mais próximo. A medida congela até o jogador soltar a mira.
- Só a mira se ajusta: a balística continua real (ver 1.4).
- A zeragem automática prevalece sobre o ajuste manual.
- A distância medida aparece de forma discreta perto da retícula, só enquanto o jogador mira.
- Vale em qualquer cenário em que o mod esteja carregado. Desligável no menu de assistências, ligada por padrão.
- Torres de veículos ficam de fora, por enquanto.

### 4.7 Aeronaves — Voo Assistido — `AER`

**Escopo de aeronaves:** helicópteros disponíveis no jogo base (UH-1H e Mi-8) e quaisquer helicópteros de mods carregados que sigam a mesma estrutura de simulação. Aeronaves de asa fixa ficam fora do escopo desta versão, mas a arquitetura não deve impedir a inclusão futura.

**Problema a resolver:** pilotar helicópteros no Reforger exige atenção total e as duas mãos, o que impede atirar, comandar e acompanhar a batalha.

**Princípio:** tirar a carga de pilotagem sem tirar o controle. Todas as assistências podem ser ligadas e desligadas individualmente (PRG-04) e o modo de voo padrão (original do jogo) continua disponível.

#### AER-01 — Voo pela câmera (P0)
- No modo assistido, o helicóptero segue a **direção para onde a câmera aponta**.
- Controles:
  - **Mouse/câmera:** direção desejada (rumo e inclinação de subida/descida).
  - **Frente/trás (W/S):** velocidade desejada (acelera / desacelera até pairar).
  - **Esquerda/direita (A/D):** deslocamento lateral.
  - **Subir/descer (teclas dedicadas):** ajuste direto de altitude.
  - **Tecla de "olhar livre":** segurar desacopla a câmera do voo, para olhar em volta sem mudar o rumo.
- A assistência cuida automaticamente do pedal de cauda (anti-torque), do equilíbrio de inclinação e rolagem e da potência do motor.
- Limites de segurança do voo assistido (configuráveis):
  - inclinação máxima: 30°
  - rolagem máxima: 35°
  - altitude mínima sobre o terreno em voo de cruzeiro: 15 m (com aviso sonoro abaixo disso, exceto em pouso)
- Uma retícula mostra a direção desejada e a direção real da aeronave.
- As respostas devem ser suaves, sem oscilações perceptíveis nem trepidação da câmera.

**Critérios de aceite**
- Dado um jogador sem experiência no voo do Reforger, quando decola, voa 2 km e pousa num ponto marcado usando o voo assistido, então conclui sem acidente em até 3 tentativas.
- Dado o helicóptero em cruzeiro a 150 km/h, quando o jogador gira a câmera 90°, então a aeronave faz a curva de forma contínua, sem perder mais de 20 m de altitude.

#### AER-02 — Trava de altitude e de posição (P0)
- **Toque curto:** trava a altitude atual (o jogador continua controlando rumo e velocidade).
- **Toque longo:** trava altitude **e** posição (pairar no lugar). O jogador só gira a aeronave em torno do próprio eixo e mira.
- Qualquer comando de movimento correspondente destrava aquela trava.
- Indicação na tela de qual trava está ativa.
- A trava compensa vento e o recuo das armas.

#### AER-03 — Órbita automática e troca de assento (P0)
Esta é a extensão aérea do "dirigir e atirar" que já existe nos veículos terrestres.

- O jogador marca um ponto (olhando para ele ou pelo mapa) e ativa a **órbita**.
- O helicóptero circula o ponto com:
  - `raio_orbita`: 300 m (ajustável na hora, com teclas, entre 150 e 800 m)
  - `altitude_orbita`: 150 m sobre o terreno (ajustável entre 50 e 500 m)
  - sentido horário ou anti-horário, escolhido pelo jogador; o padrão deixa a porta da metralhadora principal voltada para o centro.
- Com a órbita ativa, o jogador pode **trocar de assento na hora** (sem animação de deslocamento longa) para:
  - metralhadora da porta esquerda/direita;
  - posição de passageiro (para usar a própria arma);
  - e voltar ao assento do piloto.
- Enquanto o jogador não está no assento do piloto, o **piloto automático** mantém a órbita, a trava de pairar ou o voo reto nivelado, conforme o último estado.
- Se a aeronave tomar dano crítico com o jogador fora do assento do piloto, um alerta sonoro avisa e uma tecla devolve o jogador ao assento do piloto.

**Critério de aceite:** dado o helicóptero em órbita num ponto com inimigos, quando o jogador troca para a metralhadora da porta, então a órbita continua estável por pelo menos 3 voltas sem intervenção, mantendo a altitude com variação máxima de 15 m.

#### AER-04 — Pouso assistido (P0)
- Abaixo de 30 m de altura, aparece um **indicador de proximidade do solo** (altura e velocidade de descida).
- Com o pouso assistido ativo, a aeronave:
  - reduz a velocidade de descida automaticamente para no máximo 2 m/s nos últimos 10 m;
  - nivela a aeronave e anula a velocidade horizontal ("frenagem") antes do toque;
  - avisa se o terreno estiver inclinado demais (acima de 12°).
- **Tecla de pouso automático:** pousa no ponto livre e plano mais próximo, num raio de 100 m da posição atual.
- **Tolerância a toques:** contato com o solo a até 5 m/s não causa dano relevante (configurável).

#### AER-05 — Dano simplificado (P1)
- A aeronave tem uma **barra de vida única**, mostrada na tela, que representa a integridade geral.
- Faixas:
  - **Acima de 50%:** voo normal.
  - **Entre 50% e 25%:** fumaça, alerta sonoro e perda de 20% da potência máxima.
  - **Abaixo de 25%:** falha de motor iminente; perda de 50% da potência.
  - **0%:** falha do motor, ver AER-06.
- A destruição imediata só acontece com dano explosivo pesado acima de um limite (por exemplo, um míssil acertando em cheio).
- Opção de configuração para voltar ao modelo de dano original do jogo.

#### AER-06 — Descida controlada automática (P1)
- Quando o motor falha, a assistência entra automaticamente em **descida controlada sem motor** (autorrotação): mantém a rotação do rotor e o jogador só escolhe a direção.
- Perto do solo, a assistência faz a manobra final de frenagem automaticamente.
- Resultado esperado: com terreno razoavelmente plano, a tripulação sobrevive na maioria dos casos (meta: 80% em terreno com inclinação abaixo de 10°).
- Depois de uma descida controlada bem-sucedida, a aeronave fica inutilizada, mas a tripulação sai.

#### AER-07 — Retícula de ponto de impacto (P1)
- Para foguetes e canhões fixos da aeronave (operados pelo piloto), mostrar um **círculo no ponto previsto de impacto**, calculado em tempo real com a velocidade, a inclinação, a gravidade e o vento.
- Para metralhadoras de porta, mostrar o mesmo tipo de indicador **opcionalmente** (configuração separada, desligado por padrão), por coerência com a remoção da assistência de mira.
- O indicador mostra a previsão, mas não corrige a mira automaticamente.

#### AER-08 — Despistadores térmicos e alerta de míssil (P1)
- As aeronaves recebem **despistadores térmicos** com recarga:
  - `cargas_despistador`: 3 disparos
  - `recarga_despistador`: 20 s por carga
- **Alerta de míssil:** um som de aviso quando um lança-mísseis de ombro inimigo trava na aeronave e um som diferente quando o míssil é disparado, com indicador de direção na tela.
- Despistar com sucesso depende do momento: disparar até 2 s antes do impacto tem 85% de chance de enganar o míssil (configurável).
- Se o conteúdo carregado não tiver mísseis antiaéreos, o diretor de escaramuça (ESC) pode dar à IA inimiga um equivalente do mod ou não usar a ameaça. O implementador deve verificar o que existe e propor a solução.
- A IA inimiga com armas antiaéreas surge em quantidade limitada: no máximo 2 por facção ativas ao mesmo tempo, no padrão de intensidade média.

#### AER-09 — Missões de apoio aéreo dinâmicas (P1)
- Quando o jogador está numa aeronave armada, esquadrões aliados em combate podem **pedir apoio pelo rádio**.
- Frequência: no máximo um pedido ativo por vez, com intervalo mínimo de 60 s entre pedidos.
- O pedido inclui: o esquadrão que pede, a posição do alvo e o tipo de alvo. O alvo é marcado com **fumaça colorida** lançada pela IA e com um marcador no mapa.
- A missão é cumprida quando o alvo é eliminado ou o esquadrão para de estar sob ameaça. Recompensa conforme REQ-01.
- O jogador pode **recusar ou ignorar** o pedido sem penalidade (expira em 120 s).

#### AER-10 — Rearme e reparo rápidos (P1)
- Helipontos e bases aliadas têm uma **área de rearme**.
- Pousado na área, com o motor ligado ou desligado:
  - combustível, munição e despistadores são restaurados em 10 s;
  - a vida volta a 100% em 20 s.
- Indicação na tela do progresso de rearme.

#### AER-11 — Inserção por helicóptero (P2)
- Pelo menu tático, o jogador pode chamar um **transporte aéreo de IA** até a posição dele, se estiver num setor aliado e não houver inimigos a menos de 200 m.
- O jogador e o esquadrão dele embarcam, e o jogador escolhe o destino no mapa.
- Formas de desembarque:
  - **pouso** no ponto livre mais próximo do destino;
  - **descida por corda** (se a animação existir no conteúdo; senão, pouso rápido com permanência máxima de 5 s no solo).
- O piloto da IA evita sobrevoar setores inimigos quando houver rota alternativa e avisa se a zona de pouso estiver sob fogo.
- Custo em PR configurável (padrão gratuito, com recarga de 180 s).

#### AER-12 — Mira em terceira pessoa nas armas da aeronave (P1)
- Na **metralhadora de porta** e nas **armas do piloto** (foguetes e canhões fixos), o jogador mira e atira também em terceira pessoa, com a câmera do jogo.
- Metralhadora de porta: a arma segue o ponto para onde a câmera aponta, como a mira de torre dos veículos terrestres.
- Armas do piloto: uma retícula mostra o ponto previsto de impacto (AER-07).
- Não usa teclas novas.

**Critério de aceite:** dado o jogador na metralhadora de porta em terceira pessoa com a órbita ativa, quando mira num alvo a 300 m e atira, então os disparos caem a menos de 10 m do ponto mirado.

#### AER-13 — Atração da mira nas armas da aeronave (P1)
- Exceção à seção 1.4, só para as armas montadas na aeronave e operadas de um assento dela.
- **Metralhadora de porta:** a mira é atraída levemente para um inimigo perto da retícula.
- **Armas fixas do piloto:** com o gatilho apertado, a aeronave corrige o rumo em no máximo 2–3° na direção de um inimigo perto da retícula. Nunca mexe no nariz para cima ou para baixo.
- A atração nunca trava no alvo e cede quando o jogador mexe a mira com força. Só atrai para inimigos.
- Ligada por padrão; chave no menu de assistências (PRG-04). Desligada no voo padrão do jogo.

#### AER-14 — Voo até um ponto do mapa (P1)
- O jogador marca um ponto no mapa e o helicóptero voa sozinho até ele, na altitude de cruzeiro escolhida.
- Qualquer comando de movimento do jogador cancela o voo automático.
- O comportamento ao chegar (pairar, entrar em órbita ou pousar) será definido no detalhamento (`QT-15`).

#### AER-15 — Desvio de terreno (P1)
- Em voo assistido, a aeronave olha o terreno à frente e sobe antes de morros, árvores e prédios, mantendo a altura mínima sobre o terreno (AER-01).
- Vale no voo pela câmera, no voo manual estabilizado (AER-17) e no voo até um ponto (AER-14).

#### AER-16 — Estabilização em combate (P1)
- Ao atirar, a aeronave fica estável para a mira. O que isso acrescenta à trava de posição (AER-02) será definido no detalhamento (`QT-15`).

#### AER-17 — Voo manual estabilizado, estilo Battlefield (P1)
- Terceiro modo de voo, ao lado do voo pela câmera (AER-01) e do voo padrão do jogo.
- **Mouse:** inclina e rola a aeronave. **A/D:** giram a aeronave (pedal). **W/S:** sobem e descem (coletivo).
- Não há torque para corrigir. Ao soltar o mouse, a aeronave nivela sozinha; com o coletivo neutro, ela paira.

**Critério de aceite:** dado um jogador sem experiência no voo do Reforger, quando decola no voo manual estabilizado, voa 1 km e paira sobre um ponto, então conclui sem acidente em até 3 tentativas.

---

### 4.8 Atmosfera e Eventos — `ATM` (P1/P2)

#### ATM-01 — Música dinâmica (P1)
- A música reage à **intensidade de combate**, calculada com base no número de tiros e explosões próximos, de inimigos detectados e de dano recebido nos últimos 20 s.
- Pelo menos 3 níveis: exploração, tensão e combate.
- As transições são suaves (no mínimo 4 s de fade) e não mudam de nível mais de uma vez a cada 15 s.
- Volume próprio no menu de áudio; pode ser desligada.

#### ATM-02 — Conversas de rádio (P1)
- Mensagens de rádio contextuais, curtas, para eventos como: contato, pedido de apoio, setor capturado ou perdido, aliado caído, apoio a caminho, confirmação de comandos.
- Prioridade das mensagens (de maior para menor): ameaça imediata ao jogador > confirmação de comando > eventos de setor > ambientação.
- Fila com descarte: mensagens de baixa prioridade com mais de 5 s na fila são descartadas.
- Texto opcional na tela (legendas).
- O áudio pode usar as falas que já existem no jogo. Novas falas gravadas ou sintetizadas são desejáveis (P2).

#### ATM-03 — Eventos aleatórios (P2)
O diretor de escaramuça pode disparar eventos, com no mínimo `intervalo_eventos` (padrão 4 min) entre eles:

| Evento | Descrição | Recompensa sugerida |
|---|---|---|
| **Comboio inimigo** | 2 a 4 veículos inimigos atravessam a área por uma estrada | 150 PR se todo o comboio for destruído |
| **Bombardeio de artilharia** | Artilharia inimiga bate um setor aliado com aviso de 10 s no rádio | — |
| **Helicóptero aliado abatido** | Uma aeronave aliada cai; a tripulação sobrevivente precisa de resgate e escolta até um setor aliado | 200 PR |
| **Atirador de elite** | Um atirador de precisão inimigo se posiciona num ponto elevado com visão do jogador | 75 PR |
| **Contra-ataque** | Ondas extras concentradas em um setor recém-capturado pelo jogador | 100 PR se o setor resistir 3 min |

- Todo evento é anunciado no rádio e marcado no mapa (com exceção do atirador de elite, cuja posição só é revelada depois do primeiro disparo).

---

### 4.9 Meta e Progressão — `PRG`

#### PRG-01 — Perfil persistente (P1)
- Salvo localmente entre sessões. Contém:
  - estatísticas: abates por arma e por tipo de alvo, mortes, setores capturados, tempo de voo, missões de apoio aéreo, resgates, escaramuças vencidas;
  - **experiência e nível** do perfil;
  - medalhas conquistadas;
  - itens desbloqueados.
- Desbloqueios por nível: kits extras na loja de requisição (REQ-02), variações de camuflagem e opções cosméticas. **Nenhum desbloqueio deve dar vantagem de combate decisiva** (por exemplo, armas claramente superiores).
- Medalhas (exemplos, lista final a cargo do implementador com aprovação da direção criativa): "10 abates numa única vida", "Descida controlada com toda a tripulação viva", "Capturar 5 setores numa escaramuça", "Cumprir 10 missões de apoio aéreo".
- Opção de **zerar o perfil** com confirmação dupla.

#### PRG-02 — Modos de jogo (P1/P2)

| Modo | Prioridade | Regras |
|---|---|---|
| **Escaramuça livre** | P0 | Tudo descrito acima, sem fim obrigatório |
| **Conquista** | P1 | Começa com o jogador controlando 1 setor; vence ao capturar 100%. Ondas inimigas crescem conforme o progresso |
| **Sobrevivência em ondas** | P2 | Defender um setor contra ondas cada vez maiores; o placar é o número de ondas sobrevividas. Sem linha de frente |
| **Caça ao oficial** | P2 | Um oficial inimigo com escolta se esconde num setor aleatório; pistas (interrogatório de inimigos caídos, documentos) reduzem a área de busca. Vence ao eliminá-lo ou capturá-lo |

#### PRG-03 — Predefinições de dificuldade (P1)

| Parâmetro | Fácil | Normal | Difícil |
|---|---|---|---|
| Precisão da IA inimiga | 60% | 80% | 100% (padrão do jogo) |
| Tempo de reação da IA inimiga | +50% | +20% | Padrão do jogo |
| Dano recebido pelo jogador | 60% | 80% | 100% |
| Tempo no estado caído (INF-01) | 60 s | 45 s | 30 s |
| Multiplicador de PR | 1,5× | 1× | 0,8× |
| Experiência ganha (PRG-01) | 0,8× | 1× | 1,3× |

Todas as opções também podem ser ajustadas individualmente (modo "personalizado").

#### PRG-04 — Menu de assistências (P0)
Menu único para ligar e desligar cada assistência, inclusive durante a partida:

- Troca automática de corpo (TRC-01)
- Recolha automática de munição (INF-02)
- Regeneração fora de combate (INF-01)
- Lista do esquadrão (INF-06)
- Zeragem automática da mira (INF-07)
- Voo pela câmera (AER-01) — se desligado, volta ao voo padrão do jogo
- Trava de altitude/posição (AER-02)
- Piloto automático em órbita (AER-03)
- Pouso assistido (AER-04)
- Dano simplificado de aeronaves (AER-05)
- Descida controlada automática (AER-06)
- Retícula de ponto de impacto: armas do piloto / metralhadoras de porta (AER-07)
- Atração da mira nas armas da aeronave (AER-13)
- Desvio de terreno (AER-15)
- Estabilização em combate (AER-16)
- Voo manual estabilizado (AER-17)
- Música dinâmica (ATM-01)
- Legendas do rádio (ATM-02)

As configurações ficam salvas no perfil.

---

### 4.10 Apoio de Morteiro — `ART` (P1)

Vale só na escaramuça. Decisões `D-66` a `D-68`.

#### ART-01 — Time de morteiro no mapa (P1)
- Cada lado tem **um time de morteiro**: um morteiro da facção (M252 para US, 2B14 para USSR e FIA) com uma guarnição de 2 soldados.
- O time fica num setor aliado, atrás da linha, e surge fora da vista do jogador.
- A posição e o alcance do time aliado aparecem no mapa.
- A guarnição conta no teto de IA e não entra na troca de corpo.

#### ART-02 — Missão de fogo pedida pelo jogador (P1)
- **Só o jogador** pede fogo, de duas formas:
  - pela **roda de comandos**, no ponto do centro da mira (até 800 m);
  - pelo **mapa**, clicando no ponto (até o alcance da arma).
- Cada missão dispara **6 granadas** reais, atiradas pelo time.
- Aviso no rádio ao pedir e antes da chegada. A área aparece no mapa. O fogo amigo é possível.
- Se o alvo estiver a menos de 100 m do jogador, o pedido pede confirmação.
- Alvo fora do alcance, time destruído ou sem munição: o pedido é recusado com aviso.
- Inimigos mortos por uma missão pedida pelo jogador pagam **metade** da recompensa de um abate dele.

#### ART-03 — Munição e recriação (P1)
- O time tem um estoque de **24 granadas** (4 missões). O estoque só volta quando o time é recriado.
- Time destruído: um novo time surge depois de **3 min**, com **metade do estoque**, e o jogador é avisado.

#### ART-04 — Morteiro inimigo (P2)
- Chave de configuração, **desligada por padrão**.
- Ligada: o time inimigo atira por iniciativa própria em posições aliadas que a IA inimiga percebeu, nunca no jogador que ela não viu. Há aviso no rádio antes da chegada.

**Critérios de aceite**
- Dado o jogador mirando um ponto a 400 m dentro do alcance, quando pede fogo pela roda, então 6 granadas caem perto do ponto e o estoque do time cai de 6.
- Dado o time de morteiro destruído, quando passam 3 min, então um novo time surge fora da vista do jogador com 12 granadas.
- Dado `ART` desligado no `config.json`, quando a escaramuça roda, então não há time, nem item na roda, nem erro no log.

> A barragem de morteiro da SEQ-02 (sequência de abates) é **independente** do time de morteiro (decisão do usuário, 11/12/2026).

---

## 5. Interface — princípios gerais

- **Discreta e diegética quando possível:** preferir informação no mundo (falas, fumaça, sons) a elementos de tela.
- **Nada de feedback de acerto** (ver 1.4).
- Elementos de tela previstos neste documento: estado de ferimento, notificações curtas (captura, munição recolhida, apoio liberado), marcadores de inimigos marcados, retículas e indicadores de voo, barra de vida da aeronave, lista do esquadrão (INF-06), distância medida pela zeragem automática ao mirar (INF-07), indicador de PR e de sequência de abates (apenas no menu tático ou em notificação ao mudar), alertas de míssil.
- Todas as rodas de seleção (comandos, apoios) funcionam com mouse e com controle.
- Textos em **português do Brasil e inglês**, com estrutura pronta para outros idiomas.

---

## 6. Requisitos não funcionais

| ID | Requisito |
|---|---|
| **RNF-01 Desempenho** | Em intensidade média, o mod não deve reduzir a taxa de quadros em mais de 15% em relação a uma cena equivalente sem o mod, com o mesmo número de soldados. Máquina de referência: placa de vídeo RTX 3070, 32 GB de RAM. |
| **RNF-02 Orçamento de IA** | O teto de soldados ativos (ESC-03) é rígido. Soldados e veículos longe do jogador (acima de 1,5 km) podem usar uma simulação simplificada, desde que o resultado seja coerente quando o jogador se aproximar. |
| **RNF-03 Estabilidade** | Sessão de 2 horas em intensidade alta sem travamento, sem crescimento contínuo de memória e sem acúmulo de entidades (corpos, destroços, efeitos). |
| **RNF-04 Configuração** | Todos os parâmetros deste documento ficam em arquivo(s) de configuração legíveis e editáveis, com valores padrão documentados. |
| **RNF-05 Modularidade** | Cada módulo (ESC, FRT, TRC, REQ, SEQ, INF, AER, ATM, PRG) pode ser desativado sem erro. Dependências declaradas devem ser verificadas no início, com mensagem clara. |
| **RNF-06 Compatibilidade de conteúdo** | Facções, armas, veículos e aeronaves devem ser **descobertos a partir do conteúdo carregado**, e não fixados no código, para funcionar com mods de conteúdo de terceiros. |
| **RNF-07 Compatibilidade com o que já existe** | Não quebrar a mira em terceira pessoa nem a direção de veículos terrestres sem motorista. |
| **RNF-08 Mapas** | Funcionar nos mapas oficiais (Everon e Arland) e em mapas de terceiros que tenham malha de navegação para a IA. |
| **RNF-09 Persistência** | Perfil e configurações salvos localmente; arquivo corrompido não pode impedir o jogo de iniciar (recriar com valores padrão e avisar). |
| **RNF-10 Registro** | Registro (log) com níveis configuráveis para o diretor de escaramuça, a linha de frente e o voo assistido, para depuração e balanceamento. |

---

## 7. Plano de entregas

| Marco | Conteúdo | Resultado esperado |
|---|---|---|
| **M1 — Núcleo jogável** | ESC-01 a ESC-05, TRC-01, TRC-03 a TRC-05, INF-03, PRG-04 (parcial) | Escaramuça contínua, troca de corpo, comando de esquadrão |
| **M1.2 — Apoio de morteiro** | ART-01 a ART-04 | Time de morteiro por lado e missões de fogo pedidas pelo jogador |
| **M2 — Voo assistido** | AER-01 a AER-04 | Helicóptero pilotável por iniciantes, órbita com troca para a metralhadora da porta |
| **M2.1 — Helicóptero de combate** | AER-07, AER-12 a AER-17 | Mira em terceira pessoa e atração nas armas da aeronave, voo até ponto, desvio de terreno, estabilização, voo manual estabilizado |
| **M3 — Infantaria arcade** | INF-01, INF-02, INF-04, INF-05 | Combate a pé fluido e legível |
| **M4 — Estrutura de batalha** | FRT-01 a FRT-05, REQ-01, REQ-02, SEQ-01 a SEQ-03, TRC-02, TRC-06 | Linha de frente, economia e apoios |
| **M5 — Aeronaves completas** | AER-05, AER-06, AER-08 a AER-10 | Dano simplificado, ameaças antiaéreas, missões de apoio aéreo, rearme |
| **M6 — Atmosfera e meta** | ATM-01 a ATM-03, PRG-01 a PRG-03, AER-11 | Música, rádio, eventos, perfil, modos e dificuldade |

Cada marco termina com um teste de jogo de pelo menos 30 minutos e verificação dos critérios de aceite dos requisitos incluídos.

---

## 8. Diretrizes para o agente implementador

1. **Traduza cada requisito em requisitos técnicos rastreáveis**, mantendo o identificador original (ex.: `AER-03` → `AER-03-T1`, `AER-03-T2`...).
2. **Mapeie para a plataforma**: identifique os sistemas existentes do Arma Reforger (modo de jogo, gerenciamento de facções, grupos e pontos de rota de IA, simulação de helicóptero, sistema de dano, interface) e prefira **estender ou compor** o que já existe a reescrever do zero. Use a documentação e os exemplos oficiais da Bohemia Interactive como referência e cite a fonte das decisões técnicas.
3. **Verifique a viabilidade** de cada requisito na versão atual do jogo e do Workbench. Quando algo não for viável como descrito, proponha a alternativa mais próxima do comportamento pretendido e registre a diferença; não remova requisitos por conta própria.
4. **Respeite o escopo** da seção 1.4. Itens fora de escopo não devem voltar, nem como "opcional".
5. **Parâmetros**: todo número deste documento é um padrão inicial para balanceamento, não uma constante. Exponha-os em configuração (RNF-04).
6. **Lacunas**: quando um comportamento não estiver especificado, escolha a opção mais coerente com os pilares (seção 1.2), documente a decisão numa lista de "decisões assumidas" e siga em frente. Só pare para perguntar em decisões difíceis de reverter (por exemplo, formato do arquivo de perfil ou arquitetura do diretor).
7. **Entregáveis esperados do agente**:
   - documento de requisitos técnicos com rastreabilidade;
   - visão de arquitetura (componentes, responsabilidades, fluxo de dados e eventos);
   - lista de arquivos de configuração e seus campos;
   - plano de testes derivado dos critérios de aceite;
   - lista de riscos técnicos e de decisões assumidas.

---

## 9. Questões em aberto

| # | Questão | Impacto |
|---|---|---|
| Q1 | O voo assistido deve valer também para helicópteros pilotados pela IA aliada (para movimentos mais suaves e previsíveis) ou só para o jogador? | AER, SEQ-02, AER-11 |
| Q2 | O conteúdo base tem armas antiaéreas portáteis suficientes para AER-08, ou será necessário um mod de conteúdo como dependência? | AER-08 |
| Q3 | Ferimentos simplificados (INF-01) valem para a IA inimiga também, ou só para o jogador e aliados? Padrão proposto: para todos. | INF-01, equilíbrio |
| Q4 | Os PR e a sequência de abates devem persistir entre escaramuças diferentes ou zerar a cada sessão? Padrão proposto: zerar. | REQ, PRG |
| Q5 | Deve existir salvamento no meio de uma escaramuça (salvar e continuar depois)? | ESC, FRT, RNF-09 |
