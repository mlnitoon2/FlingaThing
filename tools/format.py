import argparse, pathlib, subprocess
p=argparse.ArgumentParser()
p.add_argument("--check",action="store_true")
p.add_argument("--clang-format",default="clang-format")
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
files=[str(p) for d in ("src","include","tests","tools") for p in sorted((root/d).rglob("*")) if p.suffix in (".cpp",".h",".hpp",".c",".cc")]
if files:
    subprocess.run([a.clang_format,*(["--dry-run","--Werror"] if a.check else ["-i"]),*files],cwd=root,check=True)
