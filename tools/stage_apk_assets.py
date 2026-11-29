import hashlib, pathlib, sys, zipfile
source,destination=map(pathlib.Path,sys.argv[1:3])
if not source.is_file():
    parts=[source.with_name(source.name+f".part{i:02}") for i in (1,2)]
    if not all(p.is_file() for p in parts):
        raise FileNotFoundError("Upload assets.zip or BOTH assets.zip.part01 and assets.zip.part02 to repository root")
    with source.open("wb") as out:
        for p in parts:
            with p.open("rb") as inp:
                while chunk:=inp.read(1024*1024):out.write(chunk)
    if hashlib.sha256(source.read_bytes()).hexdigest()!="d305bdb89e1f420f6586b9c5af55f5e821877287bded14e08b75f4c574895d2e":
        source.unlink()
        raise ValueError("Split archive checksum mismatch")
destination.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(source) as z:
    if z.testzip():raise ValueError("Asset ZIP CRC failure")
    seen=set()
    for entry in z.infolist():
        p=pathlib.PurePosixPath(entry.filename)
        if p.is_absolute() or ".." in p.parts or not p.parts or p.parts[0]!="assets":
            raise ValueError(entry.filename)
        if entry.is_dir():continue
        if len(p.parts)<2 or p in seen:raise ValueError(entry.filename)
        seen.add(p)
        dest=destination.joinpath(*p.parts[1:]);dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(z.read(entry))
    if len(seen)!=412:raise ValueError(f"Expected 412 original files, got {len(seen)}")
for required in ("gfx/menus/title01.png","xml_resources/gameSprites1.xml","xml_bin/levelData.bin","xml_bin/store_def.bin","audio/music/music.mp3"):
    if not (destination/required).is_file():raise FileNotFoundError(required)
print(f"Staged {len(seen)} original data files")
