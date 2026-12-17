import hashlib
import os
from pathlib import Path

path=os.environ.get("THERON_SYSTEM_IRQ1_TRACE")
if not path:
    raise SystemExit(77)
data=Path(path).read_bytes()
assert hashlib.sha256(data).hexdigest()=="f1b6856d9d644e4277f19b98ec422f5d4e7af16fdba28f434822671b9638571f"
rows=[]
for line in data.decode("ascii").splitlines():
    frame,*fields=line.split()
    rows.append((int(frame),dict(field.split("=",1) for field in fields)))
assert len(rows)==65
for i,frame in enumerate(range(4230,4243)):
    group=rows[5*i:5*i+5]
    assert [f for f,_ in group]==[frame]*5
    assert [r["pc"] for _,r in group]==["e870","e86d","42bc","42bf","42c2"]
    for _,r in group:
        assert (r["mpr0"],r["mpr1"],r["mpr2"],r["f5"],r["v2202"],r["v2208"])==(
            "ff","f8","68","02","42bc","e8e2")
    assert group[-1][1]["a"]=="20"
print("PASS: cold JP direct IRQ1 path")
