# ArcadeSkirmish

Mod single player de escaramuça arcade para **Arma Reforger 1.9**. Você comanda um esquadrão numa batalha contínua entre duas facções; ao morrer, assume outro soldado aliado. O mod também inclui a direção pelo posto de artilheiro, a mira da torre e uma loja de veículos, herdadas do `CLD_RIS`.

## Como jogar

- **Everon:** `tools\jogar.bat`. **Arland:** `tools\jogar-arland.bat`. Os dois abrem o jogo direto no cenário do mod, com os mods do Workshop instalados.
- Ao entrar, abre a página de configuração da escaramuça: centro (sua posição, marcador do mapa ou aleatório), raio, facções, intensidade, hora e clima. Enter (ou o botão Iniciar) começa.
- **Não carregue o `CLD_RIS` junto.** As funcionalidades dele já estão aqui. Se ele for carregado, o ArcadeSkirmish detecta, desliga as próprias cópias das funcionalidades herdadas e avisa.

## Teclas

### Escaramuça (só nos cenários do mod)

| Tecla | Ação |
|---|---|
| F10 | Configuração da escaramuça (iniciar ou reiniciar) |
| F11 | Assistências (troca automática de corpo, idioma e as das próximas fases) |
| T | Roda de comandos do esquadrão, quando você o lidera; o alvo é o centro da mira, até 800 m |
| Setas, Enter, Backspace/Esc, Espaço | Navegar, confirmar, voltar e ação rápida nas páginas do mod |

### Herdadas do CLD_RIS (em qualquer cenário)

| Tecla | Ação |
|---|---|
| F6 | Abrir ou fechar a loja de veículos (sem pontos: toda compra é de graça, D-44) |
| F7 | Comprar o veículo selecionado |
| PgUp/PgDn, `-`/`=`, Num9/Num3 | Veículo anterior ou próximo na loja |
| Home/End, Num7/Num1 | Categoria anterior ou próxima na loja |
| W/A/S/D no posto de artilheiro | Dirigir o veículo sem motorista |
| Shift | Travar a mira da torre |
| Caps Lock | Câmera lenta da torre |
| R | Recarregar a torre |

### Depuração (só com `-arcDebug`, que o `jogar.bat` já passa)

F3 cria um soldado de teste, F4 assume esse soldado, F5 mostra o estado (grade de setores, diretor e ordens), Delete mata o corpo atual e Insert inicia a escaramuça sem a página.

## Arquivos de configuração

Ficam em `Documentos\My Games\ArmaReforger\profile\ArcadeSkirmish\`:

- `config.json`: números de balanceamento, módulos liga/desliga (`modules`), log (`logging.level`), depuração. É criado com os valores padrão na primeira execução.
- `settings.json`: preferências do jogador (idioma, assistências e a última configuração da escaramuça). O F11 e a página de configuração gravam aqui.

Se um dos arquivos estiver corrompido, o jogo cria uma cópia `.corrupt.json`, restaura os padrões e avisa.

Para os protocolos de teste da Fase 1: `python tools/testes/aplicar.py --listar`.
