import argparse, hashlib, json, pathlib, plistlib, struct, zipfile
p=argparse.ArgumentParser()
p.add_argument("ipa",type=pathlib.Path)
p.add_argument("--out",type=pathlib.Path,default=pathlib.Path("assets.zip"))
a=p.parse_args()
with zipfile.ZipFile(a.ipa) as z:
    info=next(n for n in z.namelist() if n.startswith("Payload/") and n.count("/")==2 and n.endswith("/Info.plist"))
    root=info.rsplit("/",1)[0]+"/"
    meta=plistlib.loads(z.read(info));binary=z.read(root+meta["CFBundleExecutable"])
    records=[]
    with zipfile.ZipFile(a.out,"w",zipfile.ZIP_DEFLATED,compresslevel=9) as out:
        for n in sorted(z.namelist()):
            if not n.startswith(root+"data/") or n.endswith("/"):continue
            name=pathlib.PurePosixPath(n[len(root+"data/"):])
            if name.is_absolute() or ".." in name.parts:raise ValueError(n)
            data=z.read(n);out.writestr("assets/"+name.as_posix(),data)
            records.append({"path":name.as_posix(),"bytes":len(data),"sha256":hashlib.sha256(data).hexdigest()})
    print(json.dumps({"bundle":meta["CFBundleIdentifier"],"version":meta["CFBundleVersion"],"binary_sha256":hashlib.sha256(binary).hexdigest(),"hydra":b"HydraGameAppDelegate" in binary,"asset_count":len(records),"assets":records},indent=2))
