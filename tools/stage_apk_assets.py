import pathlib, sys, zipfile
source,destination=map(pathlib.Path,sys.argv[1:3])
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
