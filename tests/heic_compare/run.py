# run.py : builds both programs and compares them on every photo from the tiles
import glob, os, subprocess, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
os.makedirs('b', exist_ok=True)
sh = lambda *a: subprocess.run(a, capture_output=True, text=True)
args = []
for f in sorted(glob.glob('h/*.heic')):
    args += [f, 'b/' + os.path.basename(f)[:-5] + '.yuv']
if len(glob.glob('b/*.yuv')) < len(args) // 2:
    r = sh('clang', '-fobjc-arc', '-O1', 'apple.m', '-o', 'apple', '-framework', 'Foundation', '-framework', 'VideoToolbox', '-framework', 'CoreMedia', '-framework', 'CoreVideo')
    if r.returncode: sys.exit(r.stderr[:1500])
    r = sh('./apple', *args); print('Apple:', r.stdout[:300], r.stderr[:300])
print('references', len(glob.glob('b/*.yuv')))
for name, opt in (('cmps', ['-O1', '-g', '-fsanitize=address,undefined']), ('cmpf', ['-O2'])):
    r = sh('cc', '-std=gnu99', '-Wall', '-Wextra', *opt, 'cmp.c', '-o', name)
    if r.stderr: print(r.stderr[:2500])
    if r.returncode: sys.exit(1)
    r = sh('./' + name, *args); print(name, r.stdout[:900], r.stderr[:900])
