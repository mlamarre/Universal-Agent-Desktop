"""After node scripts/package.mjs win32 --preview, create a portable ZIP and checksum."""
from pathlib import Path
from hashlib import file_digest
from zipfile import ZipFile, ZIP_DEFLATED
import json

root = Path(__file__).resolve().parents[1] / 'release/preview-build/win-unpacked'
version = json.loads((root / 'resources/app/package.json').read_text())['version']
out = root.parent / f'UAD-{version}-preview-windows-x64.zip'
with ZipFile(out, 'w', ZIP_DEFLATED, compresslevel=2, strict_timestamps=False) as archive:
    for f in sorted(root.rglob('*')):
        if f.is_file():
            archive.write(f, 'UAD/' + f.relative_to(root).as_posix())
with ZipFile(out) as archive:
    archive.getinfo('UAD/Pi Desktop.exe')
    archive.getinfo('UAD/resources/app/desktop/github.cjs')
    bad = archive.testzip()
    if bad:
        raise ValueError(bad)
    print(len(archive.namelist()), 'files verified')
with out.open('rb') as stream:
    digest = file_digest(stream, 'sha256').hexdigest()
out.with_suffix('.zip.sha256').write_text(f'{digest}  {out.name}\n')
print(out.name, digest)
