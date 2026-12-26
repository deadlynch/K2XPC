"""linux/native.py: writes build/native/build.ninja, the build of K2XPC on the Linux PC that will run it, with the system's own clang and libraries.
For processors without AVX2 (runtime/include/kz/avx1_compat.h). KZ_MARCH chooses the processor, bdver2 (AMD FX-x3xx) by default. Run from the root: python3 linux/native.py && ninja -f build/native/build.ninja"""
import glob, os, re, subprocess, sys
PGO = os.environ.get('KZ_PGO', '1') != '0' # as the released Linux version: across files, with the counts of tools/pgo (ninja.py, KZ_PGO_RT=use); KZ_PGO=0 builds without
OUT = 'build/native'; O = OUT + ('/obj_pgo' if PGO else '/obj'); D = OUT + '/sysdeps/usr'; GEN = OUT + '/gen'; MARCH = os.environ.get('KZ_MARCH', 'bdver2')
WINDOWS_ONLY = 'dialogs display_sync ds4 launcher profile ps3pad sampler'.split() # as in ninja.py
GLSLC = os.environ.get('GLSLC') or (os.path.abspath(D + '/bin/glslc') if os.path.exists(D + '/bin/glslc') else 'glslc')
VERSION = re.search(r'"FileVersion",\s*"([0-9]+\.[0-9]+\.[0-9]+)', open('runtime/res/k2xpc.rc', encoding='utf-8', errors='ignore').read())[1]
os.makedirs(GEN, exist_ok=True); subprocess.check_call([sys.executable, 'linux/game/exports.py', 'runtime/game/k2xpc_game.def', GEN])
W = ' '.join('-Wno-' + w for w in 'everything'.split())
CF = f'-include linux/include/keywords.h -std=c++20 -O2 -g1 -fno-pie -march={MARCH} -ffp-contract=off -fno-strict-aliasing -ffunction-sections -fdata-sections -pthread {W} -DKZ_RUNTIME -DK2XPC_LINUX -DK2XPC_VERSION=\\"{VERSION}\\" -Ilinux/include/winlite -Ilinux/include -Iruntime/include -I{OUT}/gpu -isystem {D}/include/freetype2 -isystem {D}/include'
RT = ' -flto=thin -fprofile-use=tools/pgo/runtime_linux.profdata' if PGO else '' # K2XPC only, not the tools and tests
o = open(OUT + '/build.ninja', 'w'); p = lambda *a: print(*a, file=o)
p('cf =', CF)
p('rule cc\n  command = clang++ $cf $x -MD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n  description = $in')
p('rule as\n  command = clang -c $in -o $out')
p('rule link\n  command = clang++ -fuse-ld=lld -no-pie -pthread -Wl,--no-dependent-libraries -Wl,--gc-sections -Wl,-z,stack-size=16777216 $in $libs -o $out\n  description = $out')
p(f'rule glsl\n  command = cmake -DGLSLC={GLSLC} -DSRC=runtime/src/gpu/glsl -DOUT=$out -P runtime/src/gpu/glsl/make.cmake\n  description = shaders')
INC = OUT + '/gpu/util_shaders.inc'; os.makedirs(OUT + '/gpu', exist_ok=True); p(f'build {INC}: glsl |', *glob.glob('runtime/src/gpu/glsl/*'))
def cc(src, x='', to=None):
    if src.startswith(('runtime/', 'linux/')): x = (x + RT).strip()
    ob = f'{O}/{to or src}.o'; p(f'build {ob}: cc {src} | {INC if "/gpu/" in src else ""}'); x and p('  x =', x); return ob
rt = [f for f in sorted(glob.glob('runtime/src/*.cpp') + glob.glob('runtime/src/gpu/*.cpp')) if f[len('runtime/src/'):-4] not in WINDOWS_ONLY]
obj = {f: cc(f) for f in rt + sorted(glob.glob('linux/src/*.cpp')) if f != 'runtime/src/main.cpp'}
main = cc('runtime/src/main.cpp', '-DK2XPC_GUI'); p(f'build {O}/trampolines.o: as {GEN}/trampolines.S')
LIBS = '-lSDL3 -l:libfreetype.so.6 -l:libpng16.so.16 -lz -lvulkan -lavcodec -lavutil -ldl -lrt -lm'
EXP = ' '.join(f"-Wl,--export-dynamic-symbol='{s}'" for s in ('exit', 'kz_*', '_Z*kz_*', '_Z12sub_*', '_ZN2kz*'))
p(f'build {OUT}/K2XPC: link {main} {O}/trampolines.o', *obj.values()); p('  libs =', EXP.replace('$', '$$'), LIBS)
rec = [cc(f'tools/ppurecomp/{n}.cpp') for n in ('main', 'emit', 'regs')]; p(f'build {OUT}/ppurecomp: link', *rec); p('  libs =')
p(f'default {OUT}/K2XPC {OUT}/ppurecomp'); o.close()
# The renderer's tests: python3 linux/native.py && ninja -f build/native/build.ninja build/native/rsx_tests
with open(OUT + '/build.ninja', 'a') as o:
    host = cc('tests/rsx/host.cpp', '-Iruntime/src'); t = [cc(f'tests/rsx/{n}.cpp', '-Iruntime/src') for n in ('test', 'programs', 'eval')]
    gpu = [b for s, b in obj.items() if '/gpu/' in s] + [obj[f'linux/src/{n}.cpp'] for n in ('winlite', 'window_thread', 'canvas', 'pads')] + [obj['runtime/src/port_text.cpp']]
    p(f'build {OUT}/rsx_tests: link', *t, host, *gpu); p('  libs =', LIBS)
