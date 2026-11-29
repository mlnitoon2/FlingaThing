"""Rebuild browser-sized archive parts from the original IPA; no git required."""
import argparse, hashlib, pathlib, zipfile
p=argparse.ArgumentParser()
p.add_argument("ipa",type=pathlib.Path)
p.add_argument("--out",type=pathlib.Path,default=pathlib.Path("fling-upload"))
a=p.parse_args()
a.out.mkdir(parents=True,exist_ok=True)
for file in a.out.glob("assets.zip.part[0-9][0-9]"): file.unlink()
archive=a.out/"assets.zip"
with zipfile.ZipFile(a.ipa) as z, zipfile.ZipFile(archive,"w",zipfile.ZIP_DEFLATED,compresslevel=9) as out:
    prefix=next(n.split("/data/")[0]+"/data/" for n in z.namelist() if n.startswith("Payload/") and "/data/" in n)
    files=sorted(n for n in z.namelist() if n.startswith(prefix) and not n.endswith("/"))
    digest=hashlib.sha256()
    if len(files)!=412:raise ValueError(f"Expected 412 assets, got {len(files)}")
    for n in files:
        relative=pathlib.PurePosixPath(n[len(prefix):])
        if relative.is_absolute() or ".." in relative.parts:raise ValueError(n)
        name="assets/"+relative.as_posix()
        data=z.read(n);out.writestr(name,data)
        digest.update(name.encode()+b"\0"+hashlib.sha256(data).digest())
    if digest.hexdigest()!="33a0aa12aad40c9406268f5f0ef2a2cf3d97f06a58fe11fe3be6e41914b683eb":
        raise ValueError("Not the expected original IPA assets")
with archive.open("rb") as inp:
    i=1
    while chunk:=inp.read(20*1024*1024):
        dest=a.out/f"assets.zip.part{i:02}";dest.write_bytes(chunk);print(dest.resolve())
        i+=1
archive.unlink()
print("Upload all printed parts together to the repository root.")
