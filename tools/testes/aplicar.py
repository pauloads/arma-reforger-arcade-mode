# E9-T4: aplica o patch de um protocolo de teste ao perfil do jogo (config.json e settings.json),
# guardando uma copia do original na primeira aplicacao. Rode com o jogo fechado.
# Uso:
#   python tools/testes/aplicar.py P3          # aplica tools/testes/P3/config.patch.json e settings.patch.json
#   python tools/testes/aplicar.py --restaurar # volta os arquivos guardados
#   python tools/testes/aplicar.py --listar    # mostra os protocolos
import sys, os, json, shutil

AQUI = os.path.dirname(os.path.abspath(__file__))
PERFIL = os.path.join(os.path.expanduser('~'), 'Documents', 'My Games', 'ArmaReforger', 'profile', 'ArcadeSkirmish')
ARQS = ('config', 'settings')


def merge(dst, patch):
    for k, v in patch.items():
        if isinstance(v, dict) and isinstance(dst.get(k), dict):
            merge(dst[k], v)
        else:
            if k not in dst:
                print('  aviso: chave nova "%s" (confira o nome)' % k)
            dst[k] = v


def main():
    if len(sys.argv) < 2 or sys.argv[1] == '--listar':
        for d in sorted(os.listdir(AQUI)):
            leia = os.path.join(AQUI, d, 'LEIA.txt')
            if os.path.isfile(leia):
                print(d, '-', open(leia, encoding='utf-8').readline().strip())
        return
    if sys.argv[1] == '--restaurar':
        for a in ARQS:
            bak = os.path.join(PERFIL, a + '.antes-do-teste.json')
            if os.path.exists(bak):
                shutil.move(bak, os.path.join(PERFIL, a + '.json'))
                print('restaurado', a + '.json')
        return
    proto = os.path.join(AQUI, sys.argv[1])
    if not os.path.isdir(proto):
        sys.exit('protocolo inexistente: ' + sys.argv[1])
    for a in ARQS:
        patch_path = os.path.join(proto, a + '.patch.json')
        if not os.path.exists(patch_path):
            continue
        alvo = os.path.join(PERFIL, a + '.json')
        bak = os.path.join(PERFIL, a + '.antes-do-teste.json')
        if not os.path.exists(bak):
            shutil.copy(alvo, bak)
        dados = json.load(open(alvo, encoding='utf-8'))
        merge(dados, json.load(open(patch_path, encoding='utf-8')))
        json.dump(dados, open(alvo, 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':'))
        print('aplicado', sys.argv[1], 'em', a + '.json')


main()
