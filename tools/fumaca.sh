#!/usr/bin/env bash
# Teste de fumaca automatico (sem jogador): aplica um protocolo de tools/testes, abre o jogo com inicio automatico,
# espera N segundos, resume o log do ARC e fecha o jogo que ele abriu. Restaura o perfil no fim.
# Uso: bash tools/fumaca.sh <protocolo|-> <segundos> [arland] [args extras para o jogo...]
#   bash tools/fumaca.sh RNF05-sem-inf 180 arland
#   bash tools/fumaca.sh P4 7200 - -arcIntensity 2
# Recusa rodar se o jogo ja estiver aberto (pode ser o jogo do usuario).
set -u
cd "$(dirname "$0")/.."
PROTO="$1"; SECS="$2"; MAP="${3:--}"; shift 3 2>/dev/null || shift $#
if tasklist //FI "IMAGENAME eq ArmaReforgerSteam.exe" | grep -q ArmaReforger; then
  echo "O jogo ja esta aberto; nao vou mexer."; exit 1
fi
[ "$PROTO" != "-" ] && python tools/testes/aplicar.py "$PROTO"
BAT="tools\\jogar.bat"; [ "$MAP" = "arland" ] && BAT="tools\\jogar-arland.bat"
cmd //c "$BAT -arcAutoStart $*"
LOGS="/c/Users/Paulo/Documents/My Games/ArmaReforger/logs"
sleep 20
for i in $(seq 1 60); do L=$(ls -td "$LOGS"/*/ | head -1); grep -q "DebugAutoStart" "$L/script.log" 2>/dev/null && break; sleep 5; done
END=$(( $(date +%s) + SECS ))
MEMFIRST=""
while [ "$(date +%s)" -lt "$END" ]; do
  sleep 60
  tasklist //FI "IMAGENAME eq ArmaReforgerSteam.exe" | grep -q ArmaReforger || { echo "JOGO FECHOU antes do fim"; break; }
  MEM=$(tasklist //FI "IMAGENAME eq ArmaReforgerSteam.exe" //FO CSV //NH | head -1 | awk -F'","' '{print $5}' | tr -dc '0-9')
  [ -z "$MEMFIRST" ] && [ $(( END - $(date +%s) )) -lt $(( SECS - 240 )) ] && MEMFIRST="$MEM"
  MEMLAST="$MEM"
done
taskkill //IM ArmaReforgerSteam.exe //F >/dev/null 2>&1
[ "$PROTO" != "-" ] && python tools/testes/aplicar.py --restaurar
echo "== log: $L"
echo "== memoria (KB): ~5 min=${MEMFIRST:-?} fim=${MEMLAST:-?}"
echo "== erros/avisos do ARC e excecoes com frame ARC:"
grep -a -E "\[ARC\].*\((E|W)\)|SCRIPT +\((E|W)\): \[ARC" "$L/script.log" | cut -c1-200 | sort -k2 | uniq -c -f2 | head -30
grep -a -A12 "Virtual Machine Exception" "$L/script.log" | grep -a "scripts/Game/ARC" | sort | uniq -c | head
echo "== resumo:"
grep -a -E "\[ARC\]\[(CORE|ESC|TRC|INF|PRG)\].*(Content: [0-9]|Skirmish start|Initial fill|Health|Player killed|Swap took|Reinforcement|minimal respawn|disabled|Frozen)" "$L/script.log" | cut -c1-200 | tail -40
