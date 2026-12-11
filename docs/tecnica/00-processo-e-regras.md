# 00 — Processo de trabalho e regras para agentes implementadores

Este documento vale para **todas as fases**. Leia inteiro antes da primeira tarefa.

---

## 1. Papéis

| Papel | Faz | Não faz |
|---|---|---|
| **Agente implementador** | Escreve scripts Enforce Script (`.c`), o patch de configuração de entrada (`chimeraInputCommon.conf`), o `addon.gproj`, os arquivos de documentação e os padrões de configuração JSON. Lê logs. Corrige erros. | Não cria nem edita `.et`, `.ent`, `.layout` ou `.meta` à mão, salvo quando a etapa fornece o texto exato. Não altera arquivos vanilla nem o addon `CLD_RIS`. |
| **Humano (operador do Workbench)** | Cria prefabs, mundos e cabeçalhos de missão no Workbench seguindo os passos `H-xx` de cada etapa. Compila, roda o jogo, executa os testes manuais e devolve o resultado e os logs ao agente. | Não precisa tomar decisões técnicas: os passos `H-xx` são roteiros de cliques. |

Cada etapa lista no início as tarefas do humano (`H-xx`) e as do agente (`<REQ>-T<n>`). Quando uma tarefa do agente depende de um `H-xx`, isso está escrito.

## 2. Ambiente (caminhos fixos desta máquina)

| Item | Caminho |
|---|---|
| Repositório (raiz) | `C:\Users\Paulo\dev\game\arma-reforger-arcade-mode` |
| Addon novo (raiz do addon) | `C:\Users\Paulo\dev\game\arma-reforger-arcade-mode\ArcadeSkirmish` |
| Jogo | `C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger` |
| Workbench | `C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger Tools\Workbench` |
| **Documentação de API (doxygen, local)** | `C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger Tools\Workbench\docs\ArmaReforgerScriptAPIPublic\html` |
| Documentação da engine (secundária) | `...\Workbench\docs\EnfusionScriptAPI\html` (não contém classes `SCR_`) |
| Addon `CLD_RIS` do usuário: fonte do port da etapa EM (somente leitura; nunca editar) | `C:\Users\Paulo\Documents\My Games\ArmaReforgerWorkbench\addons\CLD_RIS` |
| Mods do Workshop instalados | `C:\Users\Paulo\Documents\My Games\ArmaReforger\addons` |
| `$profile:` do jogo (onde o mod grava JSON) | `C:\Users\Paulo\Documents\My Games\ArmaReforger\profile` |
| Logs do jogo | `C:\Users\Paulo\Documents\My Games\ArmaReforger\logs\<pasta mais recente>\` (`console.log`, `script.log`, `error.log`) |
| Logs do Workbench | `C:\Users\Paulo\Documents\My Games\ArmaReforgerWorkbench\logs\<pasta mais recente>\` (`console.log`, `script.log`, `error.log`) |
| Ferramenta de GUIDs | `tools/rdb_lookup.py` (Python 3.13: use o comando `python`, não `python3`) |

> Os scripts vanilla estão **comprimidos** dentro dos `.pak` e não podem ser lidos com `grep`. A referência é a documentação doxygen local, mais o código do `CLD_RIS`, que compila nesta versão do jogo.

## 3. Fluxo de trabalho por tarefa

1. **Ler** a etapa inteira (arquivo `fase-N/Ex-*.md`), incluindo testes e critérios de pronto.
2. **Verificar as APIs** que vai usar (seção 4). Se a assinatura já está no `apendice-a-api-verificada.md`, use-a como está.
3. **Descobrir GUIDs** de prefabs com `tools/rdb_lookup.py` (seção 5). Nunca invente um GUID.
4. **Escrever o código** nos arquivos e classes que a etapa nomeia. Não crie arquivos ou classes extras sem necessidade. Se precisar de um auxiliar privado, coloque-o no mesmo arquivo.
5. **Auto-revisão** com a lista da seção 7.
6. **Pedir teste ao humano** com o modelo da seção 8.
7. **Ler os logs** (seção 6) e corrigir até que os testes da etapa passem.
8. **Registrar** no fim do arquivo da etapa, na seção "Registro de implementação": o que foi feito, os desvios da especificação e o motivo de cada um.

## 4. Verificação de API (obrigatória)

Regra de ouro: **nunca use uma classe, método, enum ou atributo que você não viu na documentação local, no apêndice A ou no código do `CLD_RIS`.** O Enforce Script não tem autocompletar para você, e um nome inventado só aparece como erro de compilação.

### 4.1 Como procurar (Git Bash)

```bash
D1="/c/Program Files (x86)/Steam/steamapps/common/Arma Reforger Tools/Workbench/docs/ArmaReforgerScriptAPIPublic/html"
# 1) Achar a página da classe (sublinhados ficam duplicados: SCR_AIGroup -> SCR__AIGroup)
ls "$D1" | grep -i 'SCR__AIGroup' | grep -v -e '\.png' -e '\.js'
# 2) Listar os membros (página -members é a mais compacta)
sed -e 's/<[^>]*>//g' "$D1/interfaceSCR__AIGroup-members.html" | grep -v '^\s*$' | grep -i 'waypoint' | head -40
# 3) Assinatura completa de um método
grep -A4 'class="memname"' "$D1/interfaceSCR__AIGroup.html" | sed -e 's/<[^>]*>//g' | grep -v '^\s*$' | grep -i -A3 'AddWaypoint' | head
```

- **Nunca abra uma página HTML inteira**: elas são enormes. Use sempre `grep` com `head`.
- Classes da engine (`AIGroup`, `PlayerController`, `AIWaypoint`, `BaseWorld`) também estão em `ArmaReforgerScriptAPIPublic`.

### 4.2 Quando a API não existe como esperado

1. Procure alternativas por nome parcial (`ls "$D1" | grep -i parte_do_nome`).
2. Se houver uma alternativa óbvia e de mesmo comportamento (por exemplo, outro nome para o mesmo getter), use-a e registre o desvio no registro da etapa.
3. Se a alternativa mudar o comportamento ou a arquitetura, **pare** e escreva no registro da etapa: o que foi procurado, o que existe e duas opções. Não improvise uma arquitetura diferente.
4. A etapa pode prever um **plano B** explícito. Nesse caso, siga o plano B.

### 4.3 A documentação pode divergir do jogo

A documentação local vem do branch `stable 1.8/1.9` empacotado com o Workbench. O **compilador é a verdade final**. Se o compilador recusar uma assinatura documentada, ajuste conforme a mensagem de erro e registre a divergência no apêndice A (seção "Divergências encontradas").

## 5. GUIDs de recursos (`ResourceName`)

O Enforce Script e os arquivos `.conf`/`.et` referenciam recursos no formato `"{GUID}Caminho/Arquivo.et"`. Para descobrir o GUID:

```bash
cd /c/Users/Paulo/dev/game/arma-reforger-arcade-mode
python tools/rdb_lookup.py AIWaypoint_SearchAndDestroy.et
python tools/rdb_lookup.py --regex "^Prefabs/Groups/OPFOR/.*\.et$" --limit 100
python tools/rdb_lookup.py RHS --all-addons --limit 20    # inclui mods do Workshop
python tools/rdb_lookup.py --guid 750A8D1695BD6998         # caminho a partir do GUID
```

- A ferramenta faz um autoteste com um GUID conhecido. Se aparecer `layout check FAILED`, não confie no resultado e avise o humano.
- **Constantes de prefab vanilla** usadas pelo mod ficam todas em `ARC_Resources.c` (ver `01-arquitetura.md`). Não espalhe GUIDs pelo código.
- **Conteúdo de facção** (personagens, grupos, veículos) **não** é fixado no código: é descoberto em tempo de execução pelos catálogos das facções (RNF-06).

## 6. Logs

- Todo log do mod passa por `ARC_Log` e começa com `[ARC][<MÓDULO>]`, por exemplo `[ARC][ESC] Squad spawned...`.
- Para ler o resultado de um teste, **sempre filtre**, porque os arquivos têm dezenas de MB:

```bash
L=$(ls -td "/c/Users/Paulo/Documents/My Games/ArmaReforger/logs/"*/ | head -1)
grep -n "\[ARC" "$L/script.log" | tail -200
grep -n -i -E "error|exception|null pointer" "$L/script.log" | grep -i -E "ARC|ArcadeSkirmish" | head -50
# Erros de compilação (Workbench):
W=$(ls -td "/c/Users/Paulo/Documents/My Games/ArmaReforgerWorkbench/logs/"*/ | head -1)
grep -n -E "SCRIPT +\(E\)|Can't compile|error" "$W/script.log" | head -50
```

## 7. Lista de auto-revisão (antes de pedir teste)

- [ ] Todas as classes novas começam com `ARC_`, e todos os arquivos ficam em `ArcadeSkirmish/scripts/Game/ARC/<Pasta>/` conforme `01-arquitetura.md`.
- [ ] Nenhuma chamada de API fora da documentação, do apêndice A ou do `CLD_RIS`.
- [ ] Nenhum GUID digitado de memória: todos vêm do `rdb_lookup.py` e estão em `ARC_Resources.c`.
- [ ] Nenhum número mágico de jogo: todo parâmetro de balanceamento vem de `ARC_Config` (RNF-04).
- [ ] Toda referência a objeto `Managed` guardada em membro de classe usa `ref` quando a classe é dona do objeto. Arrays de objetos próprios usam `ref array<ref ARC_X>`.
- [ ] Todo `Cast` é seguido de teste de `null` antes do uso.
- [ ] Nada pesado roda por quadro. Lógica de jogo roda no tick do módulo (padrão de 1 s ou o que a etapa definir); apenas UI e entrada rodam por quadro.
- [ ] Todo `modded class` chama `super` em cada método sobrescrito.
- [ ] Textos visíveis ao jogador passam por `ARC_Loc.T("chave")` e existem nas duas línguas (pt_br e en).
- [ ] Logs nos pontos que a etapa pede, com o nível certo.
- [ ] Nada do que a seção 1.4 da especificação funcional exclui (marcador de acerto, assistência de mira, mudanças em veículos terrestres, multiplayer).

### 7.1 Armadilhas comuns de Enforce Script

| Armadilha | Correto |
|---|---|
| Operador ternário `a ? b : c` | **Não existe.** Use `if/else`. |
| Sobrecarga de métodos (dois métodos com o mesmo nome) | **Não existe.** Use nomes diferentes. |
| `array<int> a;` e depois `a.Insert(1)` | O array é `null`. Inicialize: `array<int> a = {};` ou `new array<int>()`. |
| Membro `array<ARC_Squad> m_aSquads;` | O objeto pode ser coletado. Use `ref array<ref ARC_Squad> m_aSquads = {};`. |
| Esquecer `override` | Métodos sobrescritos **precisam** de `override`. |
| `modded class` sem `super` | Quebra o vanilla e o `CLD_RIS`. Sempre chame `super.Metodo(...)`. |
| Divisão inteira `int / int` | Converta: `a / (float)b`. |
| Comparar `float` com `==` | Use tolerância ou `<=`/`>=`. |
| `CallLater` com método de objeto destruído | Remova da fila em `Stop()`: `GetGame().GetCallqueue().Remove(MeuMetodo);`. |
| Strings com `+` e números | Use `string.Format("%1 / %2", a, b)`. |
| `vector` é tipo valor | Copiar é seguro. Componentes: `v[0]` (x), `v[1]` (y, altura), `v[2]` (z). |
| Aleatório | `Math.RandomFloat(min, max)`, `Math.RandomInt(min, maxExclusivo)`, `Math.RandomFloat01()`. |

## 8. Modelo de pedido de teste ao humano

O agente termina cada tarefa testável com um bloco assim:

```
PEDIDO DE TESTE — <ID da tarefa>
Pré-requisitos: <H-xx concluídos; arquivos alterados>
1. No Workbench: Script Editor > compilar (Build > Compile). Esperado: 0 erros.
2. Abrir o mundo <caminho>, Play (F5) — ou jogo pelo tools/jogar.bat.
3. Passos: <passo a passo numerado do teste da etapa>
4. Resultado esperado: <o que deve acontecer>
5. Devolver: OK/FALHOU por passo + a pasta de log mais recente (o agente lê os arquivos sozinho).
```

## 9. Definição de pronto (por etapa)

Uma etapa está pronta quando:

1. compila sem erros e sem avisos novos em arquivos `ARC_`;
2. todos os testes da etapa passaram com o humano;
3. o log não tem erros de script originados do mod numa sessão de pelo menos 10 minutos;
4. desligar o módulo da etapa no `config.json` (`modules.<id> = false`) não gera erro (RNF-05);
5. o "Registro de implementação" da etapa está preenchido.

## 10. Proibições

- Não editar o addon `CLD_RIS`. Ele é só a fonte do port da etapa EM (`D-01`, `D-40`).
- Não mudar o comportamento das funcionalidades herdadas (direção, mira, loja, conserto, HUD, chat) fora de uma tarefa que peça isso. Cada mudança tem que repetir os testes de ouro da EM (RNF-07).
- Não usar as teclas reservadas às funcionalidades herdadas (F6, F7, F8, F9, PgUp, PgDn, Home, End, `-`, `=`, Num1, Num3, Num7, Num9, W/A/S/D no posto de artilheiro, Shift, Caps Lock, R) para funções novas (ver `01-arquitetura.md`, seção 10).
- Não usar `SCR_HintManagerComponent` para mensagens do mod: ele é compartilhado com o vanilla e com outros mods. Use `ARC_Notify`, o único canal de mensagens (`D-12`).
- Não usar o grupo jogável vanilla (`SCR_GroupsManagerComponent`, grupo escravo) em lugar nenhum: o mod só usa grupos próprios (`D-19`).
- Não aplicar regras da especificação funcional fora da escaramuça. Só as funcionalidades herdadas rodam em qualquer cenário (`D-37`) e, se o usuário escolher `flight.scope = "ANYWHERE"`, o voo assistido da Fase 2 (`D-48`, `QT-04`).
- Não implementar nada de fases futuras "porque é fácil". Ganchos (interfaces e eventos) sim, funcionalidades não.
