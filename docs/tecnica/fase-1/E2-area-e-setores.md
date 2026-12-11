# E2 — Área de combate e setores

> **Objetivo:** representar a área circular da escaramuça como uma grade de setores com dono (facção A, facção B ou disputado), separados por uma linha divisória aleatória. Na Fase 1 a posse é **estática**. A Fase 4 (FRT) só acrescenta captura e visualização em cima desta estrutura (`D-05`).
> **Requisitos:** base de ESC-02 e ESC-04; antecipa a geometria de FRT-01.
> **Depende de:** E0, E1.

## Arquivos

- `World/ARC_SectorGrid.c`: `ARC_Sector`, `ARC_SectorGrid`.
- `ARC_Core`: membro `ref ARC_SectorGrid m_Grid`, criado vazio em `Init()`; `GetGrid()`. É reconstruído em cada `StartSkirmish` **antes** de chamar `OnSkirmishStart` dos módulos (`m_Grid.Build(...)` dentro de `ARC_Core.StartSkirmish`).

---

## FRT-01-T1 (antecipado) — Estrutura

```c
class ARC_Sector
{
	int m_iIndex;          // indice no array da grade
	int m_iGridX;          // coluna
	int m_iGridZ;          // linha
	vector m_vCenter;      // centro com altura do terreno
	string m_sOwner;       // FactionKey do dono; "" = disputado
	ref array<int> m_aNeighbors = {};  // indices dos vizinhos (4-vizinhanca), so setores validos

	bool IsContested() { return m_sOwner == ""; }
}

class ARC_SectorGrid
{
	protected ref array<ref ARC_Sector> m_aSectors = {};
	protected ref map<int, int> m_mCellToIndex = new map<int, int>();   // chave = gridZ * 1000 + gridX
	protected vector m_vCenter;
	protected float m_fRadius;
	protected float m_fCell;
	protected float m_fOriginX;    // canto minimo da grade (x)
	protected float m_fOriginZ;    // canto minimo da grade (z)
	protected vector m_vLinePoint; // ponto da linha divisoria
	protected vector m_vLineNormal;// normal da linha no plano XZ (y = 0, normalizada)
	protected string m_sSideA;     // faccao do lado positivo da normal
	protected string m_sSideB;
	protected ref array<int> m_aBoundary = {};  // setores de fronteira (cache)
	protected bool m_bBoundaryDirty = true;

	bool Build(vector center, float radius, float cellSize, string factionA, string factionB) { ... }
	...
}
```

## FRT-01-T2 — Construção (`Build`)

Parâmetros: `center` (já no chão), `radius` (da configuração da escaramuça), `cellSize` (`cfg.area.sectorSize`), `factionA` = facção do jogador, `factionB` = facção inimiga.

1. `m_fOriginX = center[0] - radius`, `m_fOriginZ = center[2] - radius`, `n = Math.Ceil(2 * radius / cellSize)`.
2. Para cada `gx` e `gz` em `[0, n)`: centro da célula `cx = m_fOriginX + (gx + 0.5) * cellSize`, `cz = m_fOriginZ + (gz + 0.5) * cellSize`.
   - descartar se a distância XZ ao centro for maior que `radius`;
   - descartar se **não for terra**: amostrar 5 pontos (centro e os 4 pontos a `± cellSize / 3` em x e z). Um ponto é terra quando `world.GetSurfaceY(x, z) > world.GetOceanBaseHeight() + 0.5` (se `!world.IsOcean()`, todo ponto é terra). A célula é válida se pelo menos 3 dos 5 pontos forem terra;
   - criar o `ARC_Sector` com `m_vCenter = Vector(cx, GetSurfaceY(cx, cz), cz)` e registrar em `m_mCellToIndex`.
3. Vizinhos: para cada setor, os índices válidos de `(gx±1, gz)` e `(gx, gz±1)`.
4. **Linha divisória** (FRT-01): ângulo `theta = Math.RandomFloat(0, Math.PI2)`; deslocamento `off = Math.RandomFloat(0, cfg.area.lineOffsetMaxFrac * radius)` numa direção aleatória; `m_vLinePoint = center + deslocamento`; `m_vLineNormal = Vector(Math.Cos(theta), 0, Math.Sin(theta))`.
5. Lado: sortear se o lado positivo é `factionA` ou `factionB` (50%).
6. Posse de cada setor pela distância com sinal `d = vector.Dot(m_vCenter - m_vLinePoint, m_vLineNormal)` (com y zerado nos dois vetores):
   - `|d| <= cellSize / 2` → disputado (`""`);
   - `d > 0` → `m_sSideA`;
   - `d < 0` → `m_sSideB`.
7. **Garantia mínima:** cada facção precisa ter **pelo menos 2 setores próprios**. Se não tiver, repetir os passos 4–6 com novo ângulo (até 10 vezes). Na última tentativa, usar `m_vLinePoint = center`. Se mesmo assim falhar (área muito pequena ou quase toda na água), `Build` retorna `false`. A E5 mostra o erro `area.too_small` e não inicia.
8. Marcar `m_bBoundaryDirty = true` e registrar no log (`Info`, módulo `ESC`): número de setores, quantos por facção e disputados, ângulo em graus.
9. Com o log em `DEBUG`, imprimir um **mapa ASCII** da grade (uma linha de texto por `gz`, de cima para baixo): `A` = facção do jogador, `B` = inimiga, `=` = disputado, `.` = sem setor (fora da área ou água).

## FRT-01-T3 — Consultas

| Método | Retorno | Regra |
|---|---|---|
| `int GetSectorIndexAt(vector pos)` | índice ou -1 | `gx = Math.Floor((pos[0] - m_fOriginX) / m_fCell)`, idem `gz`; procurar em `m_mCellToIndex` |
| `ARC_Sector GetSector(int index)` | setor ou `null` | |
| `string GetOwnerAt(vector pos)` | FactionKey, `""` ou `"?"` | `"?"` quando fora da grade |
| `bool IsInArea(vector pos)` | | distância XZ ao centro ≤ raio |
| `void GetOwnedSectors(string key, notnull out array<int> outIdx)` | | setores com `m_sOwner == key` |
| `void GetContestedSectors(notnull out array<int> outIdx)` | | |
| `void GetBoundarySectors(notnull out array<int> outIdx)` | | **Fronteira** = disputados + setores com algum vizinho de dono diferente. Recalcula se `m_bBoundaryDirty` |
| `float DistanceToFront(vector pos)` | metros | menor distância XZ de `pos` aos centros dos setores de fronteira |
| `void GetAttackTargets(string key, notnull out array<int> outIdx)` | | setores **não** pertencentes a `key` (inimigos ou disputados) que têm pelo menos 1 vizinho de `key` (FRT-02: só se ataca o adjacente) |
| `void GetRearSectors(string key, notnull out array<int> outIdx)` | | setores de `key` cuja distância à frente é ≥ 2 × célula |
| `vector RandomPointInSector(int index)` | ponto no chão | centro + deslocamento aleatório de até ±0,35 × célula em x e z, com y = `GetSurfaceY` |
| `vector GetCenter()`, `float GetRadius()`, `float GetCellSize()`, `int Count()` | | |
| `void SetOwner(int index, string key)` | | **Gancho da Fase 4.** Muda o dono e marca `m_bBoundaryDirty = true`. Sem uso na Fase 1 |

> Todas as distâncias desta etapa são **no plano XZ** (ignorar altura). Use um utilitário `ARC_Util.DistXZ(vector a, vector b)`.

## Chaves de localização (E2)

| Chave | pt_br | en |
|---|---|---|
| `area.too_small` | `A área escolhida não comporta duas frentes. Aumente o raio ou mude o centro.` | `The chosen area cannot hold two fronts. Increase the radius or move the center.` |

## Testes da etapa

Até a E5 existir, o teste usa `debug.autoStart = true`: 3 s depois da posse do corpo de preparação, o core chama `StartSkirmish` com uma `ARC_SkirmishSetup` padrão (centro = posição do jogador, raio 800, facções padrão do catálogo, intensidade média). Implementar esse início automático em `ARC_Core` agora (método `DebugAutoStart()`).

| # | Teste | Esperado |
|---|---|---|
| 1 | Início automático no centro de Everon, log em `DEBUG` | Log com contagem de setores (cerca de 30 a 40 para raio 800 e célula 250), ambas as facções com ≥ 2 setores, mapa ASCII coerente: dois blocos de `A` e `B` separados por uma faixa de `=` |
| 2 | Repetir 3 vezes | Ângulos diferentes a cada vez |
| 3 | Centro na costa (por exemplo, perto de Saint-Philippe) | Células sobre o mar não aparecem (`.` no mapa ASCII) |
| 4 | Raio 300, `cfg.area.sectorSize = 300` | Ou constrói com ≥ 2 setores por facção, ou `Build` retorna `false` e o log explica; nenhum erro de script |

## Registro de implementação

**Feito em 06/12/2026.** Compila ("RESULTADO: OK"). Aguarda o teste de gameplay (roteiro, passos 21–25).

- `World/ARC_SectorGrid.c`: `ARC_Sector` e `ARC_SectorGrid` como na especificação (FRT-01-T1 a T3), mais `GetLineAngleDeg()` e `IsBuilt()`.
- `ARC_Util.DistXZ`.
- `ARC_Core`:
  - `m_Grid`, criada vazia no `Init`, e `GetGrid()`;
  - `StartSkirmish` preenche as facções vazias com os padrões do catálogo (`ResolveFactions`) e reconstrói a grade antes do `OnSkirmishStart` dos módulos (`BuildGrid`). Se a grade falhar, mostra `area.too_small` e fica em `IDLE`;
  - `DebugAutoStart()`: centro na posição do jogador, raio `area.radiusDefault`, facção do corpo atual (se elegível) contra a inimiga padrão, intensidade média.
- Chave `area.too_small` e as chaves de debug `debug.skirmish_started` e `debug.sector_*`.

### Desvios

1. **O início automático é agendado pelo evento de posse**, não por um temporizador depois do surgimento. O core guarda o corpo de preparação e, no primeiro `m_OnPlayerBodyChanged` com ele, chama `DebugAutoStart()` 3 s depois. É a regra que a E5 (passo 3) já descreve; foi antecipada para que a E5 só troque o ramo "senão" pelo menu.
2. **`-arcAutoStart` na linha de comando** força `debugging.autoStart` (como o `-arcDebug`), sem gravar no `config.json`. O `tools/jogar.bat` passa os dois. Motivo: o usuário só testa jogando e não edita o arquivo.
3. **Ferramentas de teste jogável** (só com debug ligado):
   - a tecla **Insert** (`ARC_Debug5`) recomeça a escaramuça centrada no jogador. Permite os testes 2 e 3 sem reabrir o jogo. A tecla está livre no vanilla e fora da lista reservada (a função do CLD_RIS que a usava foi removida pelo usuário);
   - **aviso de setor:** a cada 0,5 s o debug confere o setor do jogador e avisa quando o dono muda (seu, inimigo, disputado, fora da área), com a distância da frente;
   - **F5** também grava o mapa ASCII em nível `INFO` (`DumpAscii(true)`), para não depender do nível `DEBUG`.
4. **`MarkGridPrebuilt()`** é o gancho da flag `m_bGridPrebuilt` da E5 (E5, passo 2), já presente: o `StartSkirmish` não reconstrói a grade quando ela foi validada pelo menu.
5. **Falha de grade com escaramuça rodando:** a escaramuça anterior já foi encerrada quando a nova grade é construída (há uma grade só). O core fica em `IDLE` até o próximo início.

