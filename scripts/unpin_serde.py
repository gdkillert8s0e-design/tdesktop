# Adds one line to Telegram/build/prepare/prepare.py: after wallet-engine is
# checked out and patched, every Cargo.toml there moves from the yanked
# serde pin =1.0.229 to =1.0.230 (crates.io yanked 1.0.229).
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
text = path.read_text(encoding='utf-8')
anchor = '    git apply ../patches/wallet-engine.patch\n'
fix = (
    '    python -c "import glob,pathlib;[pathlib.Path(f).write_text('
    "pathlib.Path(f).read_text(encoding='utf-8').replace('=1.0.229','=1.0.230'),"
    "encoding='utf-8') for f in glob.glob('**/Cargo.toml',recursive=True)]\"\n"
)
if fix in text:
    print('already patched')
    sys.exit(0)
count = text.count(anchor)
print('anchor count', count)
if count != 1:
    sys.exit(3)
path.write_text(text.replace(anchor, anchor + fix, 1), encoding='utf-8')
print('patched')
