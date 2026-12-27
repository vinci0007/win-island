"""Build, exercise and package the Windows x64 portable edition. Stdlib only."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / '.build'
DIST = ROOT / 'dist'
VERSION = (ROOT / 'VERSION').read_text(encoding='ascii').strip()
EXE = OUT / 'win-island.exe'
SEED = ROOT / 'assets/addons.official.json'
DEFAULTS = ROOT / 'assets/defaults.json'
LIBS = ('ole32 oleaut32 shcore d2d1 dwrite dwmapi gdi32 user32 shell32 runtimeobject '
        'windowscodecs setupapi shlwapi winhttp pdh winmm crypt32 ws2_32 iphlpapi version advapi32 psapi')


def run(*args, timeout=900, **kwargs):
    subprocess.run(args, cwd=ROOT, check=True, timeout=timeout, **kwargs)


def generate():
    if not re.fullmatch(r'\d+\.\d+\.\d+', VERSION):
        raise ValueError('Expected x.y.z in VERSION')
    if os.getenv('GITHUB_REF_TYPE') == 'tag' and os.getenv('GITHUB_REF_NAME') != 'v'+VERSION:
        raise ValueError('Release tag must match VERSION')
    defaults = DEFAULTS.read_text(encoding='utf-8-sig')
    json.loads(defaults)
    (OUT/'build-info.h').write_text(
        f'#define WIN_ISLAND_VERSION L"{VERSION}"\n#define WIN_ISLAND_VERSION_UTF8 "{VERSION}"\n'
        f'constexpr char kDefaultSettings[] = R"defaults({defaults})defaults";\n', encoding='utf-8')
    sdk = Path(os.environ['ProgramFiles(x86)']) / 'Windows Kits/10/bin'
    rc = shutil.which('rc.exe') or next(iter(sorted(sdk.glob('*/x64/rc.exe'), reverse=True)), None)
    if not rc:
        raise RuntimeError('Install the Windows 10/11 SDK (rc.exe)')
    resource = OUT/'version.rc'
    resource.write_text((ROOT/'src/version.rc.in').read_text(encoding='ascii')
                        .replace('@VERSION@', VERSION).replace('@NUMERIC@', VERSION.replace('.',',')+',0'),encoding='ascii')
    run(rc, '/nologo', '/fo', OUT/'version.res', resource)


def compile_all(compiler):
    cxx = compiler / 'bin/clang++.exe'
    args = [cxx,'--target=x86_64-w64-windows-gnu','-std=c++20','-DNDEBUG','-DUNICODE',
            '-D_UNICODE','-municode','-I'+str(compiler/'include'),'-I'+str(OUT)]
    libs = ['-Wl,-Bstatic','-lc++','-lc++abi','-lunwind','-Wl,-Bdynamic','-static-libgcc',
            '-static-libstdc++','-Wl,--no-insert-timestamp',*['-l'+name for name in LIBS.split()]]
    run(cxx, '--version')
    print('Building Win Island',VERSION,flush=True)
    run(*args, '-O2', '-mwindows', 'src/win-island.cpp', OUT/'version.res', '-o', EXE, *libs)
    shutil.copyfile(SEED, OUT/SEED.name)
    run(*args, '-O1', '-mconsole', 'tests/regression.cpp', '-o', OUT/'regression.exe', *libs)


def verify(cycles, ui):
    with tempfile.TemporaryDirectory(dir=OUT, prefix='fresh profile ') as tmp:
        data = Path(tmp)/'data'
        run(EXE, '--self-test', '--data-dir', data, timeout=30)
        path = data/'settings.json'
        original = json.loads(DEFAULTS.read_bytes())
        if json.loads(path.read_bytes()) != original:
            raise RuntimeError('incorrect first-run defaults')
        path.write_bytes(b'{')
        result = subprocess.run([EXE, '--self-test', '--data-dir',data], timeout=20)
        if result.returncode!=3 or path.read_bytes()!=b'{':
            raise RuntimeError('corrupt settings must not be overwritten')
        fixture = dict(original, **{'Modules.Weather':1, 'Modules.Transfers':1, 'Modules.Lyrics':True,
                                     'Modules.WeatherCity':'Test city','Modules.CustomKey':42})
        path.write_text(json.dumps(fixture),encoding='utf-8')
        run(EXE, '--self-test', '--data-dir',data)
        if json.loads(path.read_bytes())!=fixture:
            raise RuntimeError('existing settings modified')
        run(EXE, '--prepare-catalog', '--data-dir', data)
        catalog = json.loads((data/'addons.manifest.json').read_bytes())['addons']
        if (catalog[:-1] != json.loads(SEED.read_bytes())['addons'] or catalog[-1]['id']!='win-island'
                or catalog[-1]['version']!=VERSION or len({item['id'] for item in catalog})!=len(catalog)):
            raise RuntimeError('offline catalog merge failed')
        env = dict(os.environ,WIN_ISLAND_STRESS=str(cycles),PYTHONIOENCODING='utf-8')
        frames = OUT/'frames'
        frames.mkdir(exist_ok=True)
        run(OUT/'regression.exe',data,frames,env=env,timeout=1800)
        if ui:
            run(sys.executable, 'tests/settings.py',env=env,timeout=120)


def package():
    DIST.mkdir(exist_ok=True)
    dest = DIST/f'win-island-{VERSION}-x64.zip'
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        # Do not glob: runtime profiles, logs, build tools and test data are private.
        # Keep the release bytes reproducible across local verification and the bot runner.
        for path in [EXE, SEED, ROOT/'assets/win-island-logo.png', ROOT/'assets/win-island-logo.svg', ROOT/'assets/win-island.ico',
                     *[ROOT/name for name in ('VERSION','LICENSE','THIRD-PARTY-NOTICES.md','CHANGELOG.md',
                                                        'README.md','README.en.md')]]:
            info = zipfile.ZipInfo(path.name, (1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.create_system = 0
            info.external_attr = 0o644 << 16
            z.writestr(info, path.read_bytes())
    digest=hashlib.sha256(dest.read_bytes()).hexdigest()
    (DIST/(dest.name+'.sha256')).write_text(f'{digest}  {dest.name}\n',encoding='ascii')
    print(dest.name, dest.stat().st_size, digest)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--compiler',type=Path,default=os.getenv('WIN_ISLAND_COMPILER'))
    parser.add_argument('--cycles',type=int,default=100,choices=range(1,1001),metavar='1..1000')
    parser.add_argument('--ui',action='store_true',help='also run native settings tests on an interactive desktop')
    parser.add_argument('--test-only',action='store_true',help='use an existing build, without packaging')
    parser.add_argument('--compile-only',action='store_true')
    opts=parser.parse_args()
    OUT.mkdir(exist_ok=True)
    if not opts.test_only:
        if not opts.compiler:
            parser.error('pass --compiler pointing to the Compiler directory')
        generate()
        compile_all(opts.compiler.resolve())
    if not opts.compile_only:
        verify(opts.cycles,opts.ui)
        if not opts.test_only:
            package()
