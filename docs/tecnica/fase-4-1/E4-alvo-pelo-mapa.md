# E4 — Alvo pelo mapa (`ARC_MapPick`, comum ao ART e ao `SEQ`)

> **Objetivo:** escolher o alvo de um apoio clicando no mapa, pelo mesmo caminho que o pedido de morteiro do ART já usa. A escolha no mapa sai do `ARC_FireSupportMap` para uma classe comum, `ARC_MapPick`, que o ART e o `SEQ` usam. O ART não muda de comportamento.
> **Requisitos:** SEQ-03, parte "ou pelo mapa" (critério: "o jogador escolhe o ponto pelo mapa e o apoio vai ao ponto escolhido"). Tarefas SEQ-03-T4 a SEQ-03-T6.
> **Decisões:** `D-119`; o padrão do E11 para abrir o mapa (pelo item mapa do personagem, `Support/ARC_FireSupportMap.c:57-85`). **Riscos:** `R-34` (mapa no mundo do mod).
> **Depende de:**
> - E1;
> - **S6 aprovada** (ART-02-T5 da `fase-1/E11-fase-1-2.md`): o clique no mapa funciona nesta versão. Com a S6 reprovada ou ainda não jogada, **não comece**. Registre "esperando a S6"; o alvo dos apoios fica só pela mira.
>
> **Ramo:** `fase-4-1`.
> **Saída:**
> ```
> [ARC][MAP] Pick armed owner=SEQ type=BARRAGE via=GADGET
> [ARC][MAP] Pick done owner=SEQ world=<x>,<z> via=RADIAL|SELECTION
> [ARC][SEQ] Call type=BARRAGE via=MAP dist=<m>
> ```

---

## Padrões de gosto em uso

Nenhum novo. O texto da entrada no radial do mapa segue o do ART ("Pedir <apoio> aqui").

## Regras que valem nesta etapa

- **Comportamento do ART idêntico.** O pedido de morteiro pelo mapa continua com as mesmas mensagens e os mesmos logs `[ARC][ART]`. Refaça as linhas B1–B4 do quadro do E11 (`fase-1/E11-fase-1-2.md`, §"Critério → evidência"), pelo log de uma sessão livre ou pela nota de entrega.
- **Abrir o mapa pelo item mapa** do personagem, como o E11 aprendeu: aberto pelo `MenuManager`, o M não fecha o mapa (CLAUDE.md, "Mirror how the game does it"). Sem item mapa, abre a tela direto e fecha sozinho depois da escolha.
- **Um pedido armado por vez**, de qualquer dono. Armar um novo cancela o anterior (`Pick cancelled reason=replaced`).
- **Fechar o mapa sem escolher não gasta nada.**
- **Por quadro, nada novo.** O desenho do ART continua no `ARC_FireSupportMap`.
- **Desligável.** `modules.art = false` e `modules.seq = false`, juntos ou não, não geram erro. O `ARC_MapPick` existe sem os dois, mas ninguém o arma.
- **Enforce:** assinaturas dos invocadores do mapa inscritas e removidas em pares, sem sobra no `Shutdown`.

## 1. Arquivos

| Arquivo | Ação |
|---|---|
| `World/ARC_MapPick.c` | **Novo.** Escolha no mapa, comum (SEQ-03-T4) |
| `Support/ARC_FireSupportMap.c` | Passa a usar o `ARC_MapPick` para armar, ouvir o radial e o clique; fica só com o desenho (SEQ-03-T4) |
| `Streak/ARC_StreakModule.c` | `CallFromMap(type)`, a resposta do `ARC_MapPick` (SEQ-03-T6) |
| `UI/ARC_CommandWheelPage.c` | Entradas "(mapa)" no submenu `SUPPORT` (SEQ-03-T5) |
| `Core/ARC_Core.c` | Cria o `ARC_MapPick` (serviço, sem tick) e o destrói no fim |
| `Core/ARC_LocTable.c` | Chaves da §4 |

## 2. Tarefas

## SEQ-03-T4 — Extrair o `ARC_MapPick`

```
//! Resposta: true = usou o ponto (o mapa pode fechar). false = recusou (o mapa fica aberto para outra escolha).
void ARC_MapPickFn(vector worldPos, string via);
typedef func ARC_MapPickFn;

class ARC_MapPick
{
    void Init();                                          // GetOnMapOpen/Close (como o ART, :43-44)
    void Shutdown();
    //! Arma a escolha e abre o mapa pelo item mapa (copiado de ARC_FireSupportMap.ArmAndOpen, :57-83).
    void ArmAndOpen(string owner, string radialLabel, ARC_MapPickFn callback);
    void Cancel(string reason);
    bool IsArmed();
    string GetOwner();
    static ARC_MapPick Get();                             // pelo ARC_Core; null sem core
}
```

**Movido do `ARC_FireSupportMap` para o `ARC_MapPick`, sem mudar a lógica:**
- `ArmAndOpen` (`:57-83`);
- a inscrição no radial e no clique dentro do `OnMapOpen` (`:85-112`);
- `Detach` (só a parte do radial e da seleção, `:122-136`);
- `OnRadialInit`, `OnRadialPerformed`, `OnSelection` (`:139-169`);
- a conversão de `Pick` para mundo (`ARC_Util.SnapToGround`, `:171-184`);
- o fechamento do mapa quando foi aberto direto.

**Diferenças:**
- **Radial.** A entrada do radial é criada só com `IsArmed()`, com o rótulo do dono. Hoje o ART cria a entrada sempre que o mapa abre com o ART ativo. Para não mudar o ART, o `ARC_FireSupportMap` chama `ARC_MapPick.EnsureRadialEntry("ART", ARC_Loc.T("art.map_entry"), cb)` no próprio `OnMapOpen`. Assim, o ART tem uma entrada permanente; o `SEQ`, só a armada.
- **Clique.** O clique (plano B) só vale armado, como hoje.
- **Callback.** `Pick` chama o callback do dono. Com `true`, desarma e, se o mapa foi aberto direto, fecha.
- **Logs.** Os logs passam a `[ARC][MAP]`: `Pick armed owner= via=GADGET|MENU`, `Pick done owner= world= via=` e `Pick cancelled owner= reason=closed|replaced`. O ART mantém o próprio `map pick ...` em DEBUG, para os quadros do E11 continuarem valendo.

O `ARC_FireSupportMap` fica com `CreateCanvas`, `DestroyCanvas`, `Update`, `Circle` e `FilledCircle`, e passa a chamar `ARC_MapPick.Get().ArmAndOpen("ART", ..., OnArtPick)` na entrada "Fogo pelo mapa" da roda. `OnArtPick(pos, via)` chama `m_Owner.RequestFire(pos, true)` e devolve `true`.

**Log de módulo.** `[ARC][MAP]` usa o nível de `logging.art`. Nenhuma chave nova: `ARC_Log.SetModule("MAP", cfg.art)`.

## SEQ-03-T5 — Entradas "(mapa)" na roda

`BuildSupportEntries()` (E1). Para cada tipo **guardado** e disponível, com a S6 aprovada (constante `MAP_PICK_ENABLED` em `ARC_StreakModule`, escrita no registro desta etapa), entra uma segunda entrada logo depois da do tipo:
- texto `string.Format(ARC_Loc.T("seq.entry_map"), ARC_Loc.T(nome))`, que mostra "Drone (mapa)";
- id `"map<i>"`.

Os tipos não guardados continuam com uma entrada só, com "—". Com os quatro guardados, o submenu tem oito entradas: confira a legibilidade, como na Fase 4 E2, e registre.

Escolher `"map<i>"` fecha a roda e chama `seq.ArmMapCall(type)`.

## SEQ-03-T6 — Pedido pelo mapa

`ARC_StreakModule`:

```
protected ARC_ESupport m_eMapType;
void ArmMapCall(ARC_ESupport type);       // valida o que não depende do ponto; arma o pick
protected bool OnMapPick(vector pos, string via);
```

**`ArmMapCall(type)`:**
1. Roda os testes do `Call` que não dependem do alvo: `decided`, `state`, `pilot`, `not_stocked`, `unavailable` (E1, SEQ-03-T2). Com recusa, avisa e não abre o mapa.
2. `m_eMapType = type`.
3. `ARC_MapPick.Get().ArmAndOpen("SEQ", string.Format(ARC_Loc.T("seq.map_entry"), nome), OnMapPick)`.
4. Aviso `seq.map_armed` ("Escolha o ponto no mapa: botão direito > Pedir aqui", ou a versão do clique, como o ART faz com `art.map_armed` e `art.map_armed_click`).

**`OnMapPick(pos, via)`:**
- `string r = Call(m_eMapType, null, "MAP", pos)`;
- devolve `true` se `r` vazio;
- com `r == "confirm"` (barragem perto do jogador, E3), devolve `false` e mantém o pick armado. O jogador clica de novo em até 5 s no mesmo lugar para confirmar;
- com outra recusa, devolve `true` (o aviso já saiu) e o mapa fica como o jogador deixou.

**Sem limite de 1.500 m pelo mapa.** A especificação limita a distância só para o "olhando para o ponto". O limite pelo mapa é a área da escaramuça (`out_of_area`, E1).

O mapa fechado sem escolha chama `Cancel("closed")`: nada é gasto, com log `[ARC][MAP] Pick cancelled owner=SEQ reason=closed`.

## 3. API usada

Tudo já compila no mod (E11):
- `SCR_GadgetManagerComponent.GetGadgetManager`, `GetGadgetByType(EGadgetType.MAP)`, `SetGadgetMode`;
- `SCR_MapRadialUI.GetInstance`, `AddRadialEntry`, `GetOnMenuInitInvoker`, `GetOnEntryPerformedInvoker`;
- `SCR_MapEntity.GetOnSelection`, `ScreenToWorld`, `GetOnMapOpen/Close`;
- `ARC_Util.SnapToGround`.

Fontes: `Support/ARC_FireSupportMap.c:57-184`; padrões vanilla citados lá (`SCR_TaskManagerUIComponent.c:197-205`, `SCR_SetRallyPointCommand.c:57-66`, `SCR_MapEntity.c:848`).

## 4. Chaves de texto

| Chave | pt_br | en |
|---|---|---|
| `seq.entry_map` | %1 (mapa) | %1 (map) |
| `seq.map_entry` | Pedir %1 aqui | Call %1 here |
| `seq.map_armed` | Escolha o ponto no mapa: botão direito > Pedir aqui | Pick the spot on the map: right click > Call here |
| `seq.map_armed_click` | Clique no ponto do mapa | Click the spot on the map |

## 5. Critério → evidência no log

| Critério | Evidência | Como conferir |
|---|---|---|
| Ponto pelo mapa (SEQ-03) | `Pick armed owner=SEQ` → `Pick done owner=SEQ world=` → `Call type=... via=MAP`; o apoio começa no ponto (`Drone start pos=` / `Barrage start pos=` a menos de 20 m do `world=`) | sessão livre |
| Fechar não gasta | `Pick cancelled owner=SEQ reason=closed` e nenhum `Call` | sessão livre |
| ART idêntico | linhas B1–B4 do E11 de novo OK; `map pick ... via=` do ART continua | sessão livre com o morteiro |
| M fecha o mapa | nota do usuário (o mapa aberto pela roda fecha com M) | nota de entrega |
| RNF-05 | `modules.art=false` com `seq` ligado, e o contrário: nenhuma exceção | `fumaca.sh` com patch |

## 6. Nota de entrega (modelo)

```
NOTA DE ENTREGA — Fase 4.1 / E4 (alvo pelo mapa)
O que mudou: os apoios guardados ganham, na roda, uma segunda opção "(mapa)": o mapa abre e você escolhe
  o ponto (botão direito > "Pedir ... aqui"). Fechar o mapa sem escolher não gasta o apoio. O pedido de
  morteiro pelo mapa continua igual.
Experimente à vontade: peça um drone pelo mapa num ponto longe; abra e feche o mapa sem escolher;
  peça o morteiro pelo mapa como antes; feche o mapa com M.
Padrões em uso: nenhum novo.
O que o agente vai ler: "Pick armed/done/cancelled", "Call ... via=MAP", e as linhas do morteiro de sempre.
```

## Registro de implementação

*(vazio — preencher ao concluir: data e resultado da S6; plano usado (radial ou clique); legibilidade da roda com oito entradas; quadro de evidências marcado)*
