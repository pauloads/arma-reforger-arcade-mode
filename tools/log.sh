#!/usr/bin/env bash
# Resumo do log da ultima partida, so com o que e do ArcadeSkirmish.
# Uso: bash tools/log.sh [N]   (N = quantas linhas [ARC] mostrar; padrao 80)
# Os mods do Workshop (JWK, chat etc.) enchem o log de erros; aqui so entram as linhas [ARC]
# e as excecoes de script cuja pilha passa por scripts/Game/ARC.
N="${1:-80}"
L=$(ls -td "$USERPROFILE/Documents/My Games/ArmaReforger/logs/"*/ 2>/dev/null | head -1)
[ -z "$L" ] && L=$(ls -td "/c/Users/$USERNAME/Documents/My Games/ArmaReforger/logs/"*/ | head -1)
S="${ARC_LOG_FILE:-$L/script.log}"
echo "== Log: $L"
if ! grep -q "C37777D48D50050B" "$L/console.log" 2>/dev/null; then
  echo "!! ArcadeSkirmish (C37777D48D50050B) NAO estava na lista de addons: o jogo foi aberto sem tools/jogar.bat?"
fi
echo "== Linhas [ARC] (ultimas $N de $(grep -c '\[ARC' "$S"))"
grep -n "\[ARC" "$S" | tail -n "$N"
echo
echo "== Excecoes de script com ARC na pilha"
awk '
  /Virtual Machine Exception/ { buf=$0; inexc=1; next }
  inexc { if ($0 ~ /^[0-9][0-9]:[0-9][0-9]:/ ) { if (hit) { print buf; print "----" } inexc=0; hit=0; next }
          buf=buf "\n" $0
          # o OnUpdate do ARC_Hooks aparece em toda pilha de update: nao conta
          if ($0 ~ /scripts\/Game\/ARC/ && $0 !~ /ARC_Hooks\.c:[0-9]+ Function OnUpdate/) hit=1 }
' "$S" | head -120
echo "== Erros de compilacao/recurso do ARC"
grep -n -E "ARC_|ArcadeSkirmish" "$L/error.log" 2>/dev/null | grep -v "\[ARC\]\[" | head -20
