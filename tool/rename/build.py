# 建置 UAO-Rename.exe 並打包成 tool/uao-rename.zip。需要 Visual Studio 2022 Build Tools 與 Windows SDK。
# 用法：python build.py [--vc MSVC工具目錄] [--kits "Windows Kits\10"]
import argparse, os, subprocess, tempfile, zipfile
from pathlib import Path
H = Path(__file__).resolve().parent
newest = lambda p: max((d for d in p.iterdir() if d.name[0].isdigit()), key=lambda d: [int(x) for x in d.name.split('.')])
a = argparse.ArgumentParser()
a.add_argument('--vc', type=Path)
a.add_argument('--kits', type=Path, default=Path(r'C:\Program Files (x86)\Windows Kits\10'))
o = a.parse_args()
vc = o.vc or newest(Path(r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC'))
v = newest(o.kits / 'Include').name
inc = [o.kits / 'Include' / v / d for d in ('ucrt', 'shared', 'um')]
env = dict(os.environ, INCLUDE=';'.join(map(str, [vc / 'include', *inc])), LIB=';'.join(map(str, [vc / 'lib/x86', *[o.kits / 'Lib' / v / d / 'x86' for d in ('ucrt', 'um')]])))
b = vc / 'bin/Hostx64/x86'
env['PATH'] = f"{b};{vc / 'bin/Hostx64/x64'};{env['PATH']}"
with tempfile.TemporaryDirectory() as t:
    t = Path(t)
    subprocess.run([o.kits / 'bin' / v / 'x64/rc.exe', '/nologo', f'/fo{t / "r.res"}', 'uao-rename.rc'], cwd=H, env=env, check=True)
    subprocess.run([b / 'cl.exe', '/nologo', '/std:c++20', '/utf-8', '/O2', '/W4', '/WX', '/EHsc', '/MT', f'/Fo{t}\\', f'/Fe{t / "UAO-Rename.exe"}', 'uao-rename.cpp', t / 'r.res',
                    '/link', '/SUBSYSTEM:WINDOWS,6.01', '/MANIFEST:NO', '/OPT:REF', '/OPT:ICF', *[f'{l}.lib' for l in ('user32', 'gdi32', 'comctl32', 'comdlg32', 'shell32', 'ole32')]], cwd=H, env=env, check=True)
    with zipfile.ZipFile(H.parent / 'uao-rename.zip', 'w', zipfile.ZIP_DEFLATED) as z:
        z.write(t / 'UAO-Rename.exe', 'UAO-Rename.exe')
        z.write(H / 'readme.txt', 'readme.txt')
print('OK', (H.parent / 'uao-rename.zip').stat().st_size)
