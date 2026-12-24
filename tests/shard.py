"""Run one part of a long check: python3 tests/shard.py graphics.py PART PARTS

A part is every PARTS-th stretch between two PASS lines, together with whatever
earlier lines it uses. All the parts together are the whole check, and each part
says which PASS lines it is answerable for."""
import ast
from pathlib import Path
import sys

from fresh import fresh

fresh("build/crown")
path = Path(__file__).with_name(sys.argv[1])
part, parts = int(sys.argv[2]), int(sys.argv[3])
body = ast.parse(path.read_text(), str(path)).body
stores, loads = [], []
for s in body:
    a, b = set(), set()
    for n in ast.walk(s):
        if isinstance(n, ast.Name):
            (b if isinstance(n.ctx, ast.Load) else a).add(n.id)
        elif isinstance(n, ast.alias):
            a.add((n.asname or n.name).split(".")[0])
        elif isinstance(n, (ast.FunctionDef, ast.ClassDef)):
            a.add(n.name)
        elif isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and isinstance(n.func.value, ast.Name):
            if n.func.attr in ("append", "update", "extend", "add", "insert"):
                a.add(n.func.value.id)
    # Names that a lambda, a comprehension or a loop makes for its own use don't come from anywhere else
    own = {n.arg for n in ast.walk(s) if isinstance(n, ast.arg)}
    for n in ast.walk(s):
        if isinstance(n, (ast.For, ast.comprehension)):
            own |= {m.id for m in ast.walk(n.target) if isinstance(m, ast.Name)}
    if isinstance(s, (ast.For, ast.If, ast.With)):
        # Set in here before it's read in here
        for n in sorted((n for n in ast.walk(s) if isinstance(n, ast.Assign)), key=lambda n: n.lineno):
            names = {m.id for t in n.targets for m in ast.walk(t) if isinstance(m, ast.Name) and isinstance(m.ctx, ast.Store)}
            read = {m.id for m in ast.walk(s) if isinstance(m, ast.Name) and isinstance(m.ctx, ast.Load) and m.lineno <= n.end_lineno and m.lineno < n.lineno}
            read |= {m.id for m in ast.walk(n.value) if isinstance(m, ast.Name)}
            own |= names - read
    if isinstance(s, ast.FunctionDef):
        own |= {n.id for n in ast.walk(s) if isinstance(n, ast.Name) and isinstance(n.ctx, ast.Store)}
        a = {s.name}
    stores.append(a), loads.append(b - own)
stretch, where = 0, []
for s in body:
    where.append(stretch)
    if isinstance(s, ast.Expr) and isinstance(s.value, ast.Call) and getattr(s.value.func, "id", "") == "print":
        stretch += 1
keep = {i for i in range(len(body)) if where[i] % parts == part or isinstance(body[i], (ast.Import, ast.ImportFrom))
        or (isinstance(body[i], ast.Expr) and "sys.path" in ast.unparse(body[i]))}
todo = list(keep)
while todo:
    i = todo.pop()
    # Every earlier line that gives one of these names a value, or adds to it
    for j in range(i):
        if j not in keep and stores[j] & loads[i] & (stores[j] - {"_"}):
            later = any(stores[j] & loads[i] <= stores[k] and isinstance(body[k], (ast.Assign, ast.FunctionDef)) for k in range(j + 1, i))
            if not later:
                keep.add(j), todo.append(j)
sys.argv = [str(path)] + sys.argv[4:]
if "--list" in sys.argv:
    print(*(body[i].lineno for i in sorted(keep) if "capture(" in ast.unparse(body[i]) and where[i] % parts != part), "for", part), sys.exit()
exec(compile(ast.Module([body[i] for i in sorted(keep)], []), str(path), "exec"), {"__name__": "__main__", "__file__": str(path)})
print("PART", part + 1, "of", parts, "covers", sum(1 for i, s in enumerate(body) if where[i] % parts == part and i in keep and "PASS" in ast.unparse(s)[:14]), "stretches")
