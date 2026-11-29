import hashlib, pathlib, sys, zipfile
source,destination=map(pathlib.Path,sys.argv[1:3])
if not source.is_file():
    parts=sorted(source.parent.glob(source.name+".part[0-9][0-9]"))
    if len(parts)<2 or [p.name for p in parts]!=[source.name+f".part{i:02}" for i in range(1,len(parts)+1)]:
        raise FileNotFoundError("Upload assets.zip or consecutive assets.zip.part01, part02, ...")
    with source.open("wb") as out:
        for p in parts:
            with p.open("rb") as inp:
                while chunk:=inp.read(1024*1024):out.write(chunk)
with zipfile.ZipFile(source) as z:
    if z.testzip():raise ValueError("Asset ZIP CRC failure")
    entries={}
    for entry in z.infolist():
        p=pathlib.PurePosixPath(entry.filename)
        if p.is_absolute() or ".." in p.parts or not p.parts or p.parts[0]!="assets":
            raise ValueError(entry.filename)
        if entry.is_dir():continue
        if len(p.parts)<2 or p in entries:raise ValueError(entry.filename)
        entries[p]=entry
    if len(entries)!=412:raise ValueError(f"Expected 412 original files, got {len(entries)}")
    digest=hashlib.sha256()
    for p in sorted(entries,key=lambda p:p.as_posix()):
        digest.update(p.as_posix().encode()+b"\0"+hashlib.sha256(z.read(entries[p])).digest())
    if digest.hexdigest()!="33a0aa12aad40c9406268f5f0ef2a2cf3d97f06a58fe11fe3be6e41914b683eb":
        raise ValueError("Original asset contents mismatch")
    destination.mkdir(parents=True,exist_ok=True)
    for p,entry in entries.items():
        dest=destination.joinpath(*p.parts[1:]);dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(z.read(entry))
print(f"Staged {len(entries)} original data files, verified all original contents")
