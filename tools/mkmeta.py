# Cria <arquivo>.meta com GUID aleatorio (se ainda nao existir) e imprime "{GUID}caminho".
# Uso: python tools/mkmeta.py ArcadeSkirmish/<caminho relativo ao addon> ...
import sys, os, secrets
CLS = {'.et': 'EntityTemplateResourceClass', '.layout': 'LayoutResourceClass', '.ent': 'ENTResourceClass',
       '.conf': 'CONFResourceClass', '.layer': 'EntityLayerResourceClass'}
for p in sys.argv[1:]:
    rel = p.replace(chr(92), '/').split('ArcadeSkirmish/', 1)[1]
    m = p + '.meta'
    if os.path.exists(m):
        name = [l for l in open(m, encoding='utf-8') if 'Name' in l][0].split('"')[1]
    else:
        name = '{%s}%s' % (secrets.token_hex(8).upper(), rel)
        cls = CLS[os.path.splitext(p)[1]]
        open(m, 'w', encoding='utf-8', newline='\n').write(
            'MetaFileClass {\n Name "%s"\n Configurations {\n  %s PC {\n  }\n }\n}' % (name, cls))
    print(name)
