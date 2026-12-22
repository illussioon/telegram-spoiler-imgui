#!/usr/bin/env python3
"""Build a static, offline-after-download page using an existing WASI SDK and ImGui checkout."""
import argparse
import pathlib
import shutil
import subprocess

p=argparse.ArgumentParser()
p.add_argument("--wasi-sdk",type=pathlib.Path,required=True)
p.add_argument("--imgui",type=pathlib.Path,required=True,help="Dear ImGui v1.91.9b")
p.add_argument("--output",type=pathlib.Path,required=True)
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
out=a.output.resolve()
out.mkdir(parents=True,exist_ok=True)
files=[root/"demo/web/bridge.cpp",root/"demo/scene.cpp",root/"src/imgui_spoiler.cpp"]
files += [a.imgui/(n+".cpp") for n in ["imgui","imgui_widgets","imgui_tables","imgui_draw"]]
cmd=[a.wasi_sdk/"bin/clang++","-std=c++17","-O2","-fno-exceptions","-fno-rtti","-mexec-model=reactor",
     "-DIMGUI_DISABLE_FILE_FUNCTIONS","-DIMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS",
     "-I"+str(root/"include"),"-I"+str(a.imgui),*files,"-Wl,-z,stack-size=1048576","-Wl,--strip-all",
     "-o",out/"specimen.wasm"]
subprocess.run([str(x) for x in cmd],check=True)
for name in ["index.html","render.js","FONT-NOTICE.txt"]:
    shutil.copyfile(root/"demo/web"/name,out/name)
shutil.copyfile(a.imgui/"misc/fonts/Karla-Regular.ttf",out/"Karla-Regular.ttf")
print(f"Serve {out} via HTTP on localhost.")
