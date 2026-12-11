"""Indice consultavel do codigo vanilla do Arma Reforger (scripts e Configs extraidos dos .pak do jogo).

Os scripts vanilla ficam comprimidos nos .pak; este utilitario os extrai para vanilla/ (fora do git) e
indexa classes, metodos e valores de enum em vanilla/index.db (SQLite). Consultas:

  python tools/vanilla.py extract              # extrai scripts/ e Configs/ dos .pak e reconstroi o indice
  python tools/vanilla.py build                # so reconstroi o indice (vanilla/scripts ja extraido)
  python tools/vanilla.py enum EEditableEntityLabel [filtro]   # valores do enum (filtro = substring)
  python tools/vanilla.py class SCR_EntityCatalog [filtro]     # pai, arquivo e metodos (com --all: herdados)
  python tools/vanilla.py find GetFactionEntityCatalogOfType   # onde um nome e declarado (classe/metodo/enum)
  python tools/vanilla.py grep "EEntityCatalogType\\.VEHICLE" [--glob "*Spawn*"] [--limit 30]
  python tools/vanilla.py info                 # versao do jogo e contagens

Use isto antes de escrever uma chamada de engine que nao esteja no apendice A. A palavra final e do compilador.
"""
import os, re, sys, sqlite3, struct, zlib, fnmatch, glob, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VAN = os.path.join(ROOT, "vanilla")
DB = os.path.join(VAN, "index.db")
GAME = os.environ.get("ARMA_REFORGER_DIR", r"C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger")
PATTERNS = ["scripts/*", "Configs/*"]


# ---------------------------------------------------------------- extracao (mesmo formato de tools/pakx.py)
def pak_entries(path):
    f = open(path, "rb"); f.seek(12); pos = 12
    while True:
        f.seek(pos); t = f.read(8)
        if len(t) < 8:
            return
        tag = t[:4]; sz = struct.unpack(">I", t[4:])[0]
        if tag == b"FILE":
            buf = f.read(sz); break
        pos += 8 + sz
    i = 0
    def rd(prefix):
        nonlocal i
        typ = buf[i]; n = buf[i + 1]; name = buf[i + 2:i + 2 + n].decode("utf-8", "replace"); i += 2 + n
        p = (prefix + "/" + name) if prefix else name
        if typ == 0:
            c = struct.unpack_from("<I", buf, i)[0]; i += 4
            for _ in range(c):
                yield from rd(p)
        else:
            off, cl, ol, _u, _u2, comp, lvl, ts = struct.unpack_from("<IIIIHBBI", buf, i); i += 24
            yield p, off, cl, comp
    for e in rd(""):
        yield (f,) + e


def extract():
    paks = sorted(glob.glob(os.path.join(GAME, "addons", "data", "*.pak")))
    if not paks:
        sys.exit("nenhum .pak em " + GAME + r"\addons\data (defina ARMA_REFORGER_DIR)")
    n = 0
    for pk in paks:
        for f, p, off, cl, comp in pak_entries(pk):
            if not any(fnmatch.fnmatch(p, pt) for pt in PATTERNS):
                continue
            f.seek(off); d = f.read(cl)
            if comp:
                d = zlib.decompress(d)
            dst = os.path.join(VAN, p); os.makedirs(os.path.dirname(dst), exist_ok=True)
            open(dst, "wb").write(d); n += 1
    print("extraidos", n, "arquivos de", len(paks), "paks para", VAN)
    build()


# ---------------------------------------------------------------- indice
RE_CLASS = re.compile(r"^\s*(?:modded\s+|sealed\s+|abstract\s+)*class\s+(\w+)(?:<[^>]*>)?\s*(?:(?::|extends)\s*(\w+))?")
RE_ENUM = re.compile(r"^\s*enum\s+(\w+)(?:\s*:\s*(\w+))?")
RE_METHOD = re.compile(r"^\s*((?:[\w<>\[\],]+\s+)+?)(~?\w+)\s*\(([^;{]*)\)?\s*(?:;|\{|$)")
RE_ENUMVAL = re.compile(r"^\s*(\w+)\s*(?:=\s*([^,/]+?))?\s*,?\s*(?://.*)?$")
NOT_TYPES = {"return", "if", "else", "while", "for", "foreach", "switch", "case", "new", "delete", "typedef", "throw"}


def strip_comments(lines):
    out, inblock = [], False
    for ln in lines:
        s = ln
        if inblock:
            e = s.find("*/")
            if e < 0:
                out.append(""); continue
            s = s[e + 2:]; inblock = False
        while "/*" in s:
            b = s.find("/*"); e = s.find("*/", b + 2)
            if e < 0:
                s = s[:b]; inblock = True; break
            s = s[:b] + s[e + 2:]
        c = s.find("//")
        if c >= 0:
            s = s[:c]
        out.append(s)
    return out


def index_file(cur, rel, text):
    raw = text.splitlines()
    lines = strip_comments(raw)
    depth = 0
    cls = None; cls_depth = -1
    enum = None; enum_depth = -1; enum_next = 0
    pending_class = None; pending_enum = None
    for no, ln in enumerate(lines, 1):
        m = RE_CLASS.match(ln)
        if m and depth <= 1:
            pending_class = m.group(1)
            modded = 1 if re.match(r"^\s*modded", ln) else 0
            cur.execute("INSERT INTO classes VALUES (?,?,?,?,?)", (m.group(1), m.group(2) or "", modded, rel, no))
        m = RE_ENUM.match(ln)
        if m and depth == 0:
            pending_enum = m.group(1); enum_next = 0
            cur.execute("INSERT INTO enums VALUES (?,?,?)", (m.group(1), rel, no))
        if enum is not None and depth == enum_depth + 1:
            body = ln.strip()
            if body and body not in ("{", "}", "};"):
                for part in [x for x in body.split(",") if x.strip()]:
                    mv = RE_ENUMVAL.match(part.strip())
                    if mv:
                        val = mv.group(2).strip() if mv.group(2) else str(enum_next)
                        try:
                            enum_next = int(val, 0) + 1
                        except ValueError:
                            enum_next += 1
                        cur.execute("INSERT INTO enum_values VALUES (?,?,?,?,?)", (enum, mv.group(1), val, rel, no))
        elif cls is not None and depth == cls_depth + 1:
            mm = RE_METHOD.match(ln)
            if mm:
                words = mm.group(1).split()
                if words and words[0] not in NOT_TYPES and mm.group(2) not in NOT_TYPES:
                    cur.execute("INSERT INTO methods VALUES (?,?,?,?,?)", (cls, mm.group(2), raw[no - 1].strip(), rel, no))
        for ch in ln:
            if ch == "{":
                if pending_class:
                    cls, cls_depth, pending_class = pending_class, depth, None
                if pending_enum:
                    enum, enum_depth, pending_enum = pending_enum, depth, None
                depth += 1
            elif ch == "}":
                depth -= 1
                if cls is not None and depth == cls_depth:
                    cls = None
                if enum is not None and depth == enum_depth:
                    enum = None


def build():
    src = os.path.join(VAN, "scripts")
    if not os.path.isdir(src):
        sys.exit("vanilla/scripts nao existe: rode 'python tools/vanilla.py extract'")
    if os.path.exists(DB):
        os.remove(DB)
    con = sqlite3.connect(DB); cur = con.cursor()
    cur.executescript("""
        CREATE TABLE classes(name, parent, modded, file, line);
        CREATE TABLE methods(class, name, signature, file, line);
        CREATE TABLE enums(name, file, line);
        CREATE TABLE enum_values(enum, name, value, file, line);
        CREATE TABLE meta(key, value);
    """)
    n = 0
    for dp, _, fs in os.walk(src):
        for fn in fs:
            if fn.endswith(".c"):
                p = os.path.join(dp, fn); rel = os.path.relpath(p, VAN).replace("\\", "/")
                index_file(cur, rel, open(p, encoding="utf-8", errors="replace").read()); n += 1
    pak = os.path.join(GAME, "addons", "data", "data.pak")
    stamp = time.strftime("%Y-%m-%d", time.localtime(os.path.getmtime(pak))) if os.path.exists(pak) else "?"
    cur.executemany("INSERT INTO meta VALUES (?,?)", [("files", str(n)), ("data_pak_date", stamp), ("built", time.strftime("%Y-%m-%d %H:%M"))])
    for t in ("classes(name)", "methods(name)", "methods(class)", "enum_values(enum)", "enum_values(name)"):
        cur.execute("CREATE INDEX IF NOT EXISTS i_%s ON %s" % (re.sub(r"\W", "_", t), t))
    con.commit()
    info(con)


# ---------------------------------------------------------------- consultas
def connect():
    if not os.path.exists(DB):
        sys.exit("sem indice: rode 'python tools/vanilla.py extract'")
    return sqlite3.connect(DB)


def info(con=None):
    con = con or connect()
    meta = dict(con.execute("SELECT key, value FROM meta"))
    counts = {t: con.execute("SELECT COUNT(*) FROM " + t).fetchone()[0] for t in ("classes", "methods", "enums", "enum_values")}
    print("indice:", DB); print("meta:", meta); print("contagens:", counts)


def q_enum(name, filt=None):
    con = connect()
    rows = con.execute("SELECT name, file, line FROM enums WHERE name = ?", (name,)).fetchall()
    if not rows:
        rows = con.execute("SELECT name, file, line FROM enums WHERE name LIKE ? LIMIT 20", ("%" + name + "%",)).fetchall()
        print("enum exato nao achado; parecidos:"); [print("  %s  %s:%d" % r) for r in rows]; return
    for en, f, l in rows:
        print("enum %s  (%s:%d)" % (en, f, l))
        for vn, vv in con.execute("SELECT name, value FROM enum_values WHERE enum = ? AND file = ? ORDER BY line", (en, f)):
            if not filt or filt.lower() in vn.lower():
                print("  %s = %s" % (vn, vv))


def q_class(name, filt=None, inherited=False):
    con = connect()
    rows = con.execute("SELECT name, parent, modded, file, line FROM classes WHERE name = ?", (name,)).fetchall()
    if not rows:
        rows = con.execute("SELECT name, parent, modded, file, line FROM classes WHERE name LIKE ? LIMIT 20", ("%" + name + "%",)).fetchall()
        print("classe exata nao achada; parecidas:"); [print("  %s : %s  %s:%d" % (r[0], r[1], r[3], r[4])) for r in rows]; return
    chain, seen, cur = [], set(), name
    while cur and cur not in seen:
        seen.add(cur); chain.append(cur)
        p = con.execute("SELECT parent FROM classes WHERE name = ? AND parent != '' LIMIT 1", (cur,)).fetchone()
        cur = p[0] if p else None
    print("heranca: " + " -> ".join(chain) + ("  (fim do indice: classes nativas nao aparecem)" if len(chain) else ""))
    for n_, p_, m_, f_, l_ in rows:
        print("  %sclass %s : %s  %s:%d" % ("modded " if m_ else "", n_, p_ or "-", f_, l_))
    for c in (chain if inherited else [name]):
        ms = con.execute("SELECT signature, file, line FROM methods WHERE class = ? ORDER BY file, line", (c,)).fetchall()
        ms = [m for m in ms if not filt or filt.lower() in m[0].lower()]
        if ms:
            print("-- metodos de %s (%d)" % (c, len(ms)))
            for sig, f_, l_ in ms:
                print("  %s    [%s:%d]" % (sig, os.path.basename(f_), l_))
    print("(o fonte script so mostra o que e script; metodos 'proto' nativos tambem aparecem se declarados no .c)")


def q_find(name):
    con = connect(); like = name if "%" in name else name
    for r in con.execute("SELECT 'class', name, file, line FROM classes WHERE name LIKE ? LIMIT 30", (like,)):
        print("%-6s %s  %s:%d" % r)
    for r in con.execute("SELECT 'method', class || '.' || name, file, line, signature FROM methods WHERE name LIKE ? LIMIT 40", (like,)):
        print("%-6s %s  %s:%d\n         %s" % r)
    for r in con.execute("SELECT 'enum', name, file, line FROM enums WHERE name LIKE ? LIMIT 30", (like,)):
        print("%-6s %s  %s:%d" % r)
    for r in con.execute("SELECT 'value', enum || '.' || name || ' = ' || value, file, line FROM enum_values WHERE name LIKE ? LIMIT 30", (like,)):
        print("%-6s %s  %s:%d" % r)


def q_grep(pattern, globpat=None, limit=40):
    rx = re.compile(pattern); n = 0
    base = os.path.join(VAN, "scripts")
    for dp, _, fs in os.walk(base):
        for fn in fs:
            if not fn.endswith(".c") or (globpat and not fnmatch.fnmatch(fn, globpat)):
                continue
            p = os.path.join(dp, fn)
            for no, ln in enumerate(open(p, encoding="utf-8", errors="replace"), 1):
                if rx.search(ln):
                    print("%s:%d: %s" % (os.path.relpath(p, VAN).replace("\\", "/"), no, ln.strip()[:200])); n += 1
                    if n >= limit:
                        print("... (limite %d; use --limit)" % limit); return


def main(a):
    if not a or a[0] in ("-h", "--help", "help"):
        print(__doc__); return
    cmd, rest = a[0], a[1:]
    opts = {}
    for k in ("--glob", "--limit"):
        if k in rest:
            i = rest.index(k); opts[k] = rest[i + 1]; del rest[i:i + 2]
    allf = "--all" in rest
    rest = [r for r in rest if r != "--all"]
    if cmd == "extract": extract()
    elif cmd == "build": build()
    elif cmd == "info": info()
    elif cmd == "enum": q_enum(rest[0], rest[1] if len(rest) > 1 else None)
    elif cmd == "class": q_class(rest[0], rest[1] if len(rest) > 1 else None, allf)
    elif cmd == "find": q_find(rest[0])
    elif cmd == "grep": q_grep(rest[0], opts.get("--glob"), int(opts.get("--limit", 40)))
    else: print(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
