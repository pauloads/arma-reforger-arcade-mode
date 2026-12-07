import sys,fnmatch
sys.path.insert(0,'')
exec(open(sys.argv[1]).read().split('def main')[0])
pat=sys.argv[2]
for pk in sys.argv[3:]:
    for f,p,off,cl,ol,comp in entries(pk):
        if fnmatch.fnmatch(p,pat): print(pk.split('/')[-2] if '/' in pk else pk,'|',p)
