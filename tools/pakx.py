import struct, sys, os, zlib, fnmatch
def entries(path):
    f=open(path,'rb'); f.seek(12); pos=12
    while True:
        f.seek(pos); t=f.read(8)
        if len(t)<8: return
        tag=t[:4]; sz=struct.unpack('>I',t[4:])[0]
        if tag==b'FILE': buf=f.read(sz); break
        pos+=8+sz
    i=0
    def rd(prefix):
        nonlocal i
        typ=buf[i]; n=buf[i+1]; name=buf[i+2:i+2+n].decode('utf-8','replace'); i+=2+n
        p=(prefix+'/'+name) if prefix else name
        if typ==0:
            c=struct.unpack_from('<I',buf,i)[0]; i+=4
            for _ in range(c): yield from rd(p)
        else:
            off,cl,ol,_u,_u2,comp,lvl,ts=struct.unpack_from('<IIIIHBBI',buf,i); i+=24
            yield p,off,cl,ol,comp
    yield from ((f,)+e for e in rd(''))
def main():
    out=sys.argv[1]; pats=sys.argv[2].split(','); paks=sys.argv[3:]
    n=0
    for pk in paks:
        for f,p,off,cl,ol,comp in entries(pk):
            if not any(fnmatch.fnmatch(p,pt) for pt in pats): continue
            f.seek(off); d=f.read(cl)
            if comp: d=zlib.decompress(d)
            dst=os.path.join(out,p); os.makedirs(os.path.dirname(dst),exist_ok=True)
            open(dst,'wb').write(d); n+=1
    print('extracted',n)
main()
