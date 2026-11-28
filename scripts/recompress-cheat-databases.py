"""Losslessly re-compress the two supplied Cheat Device databases for 8 MB cards."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import subprocess

root = Path(__file__).resolve().parents[1]
payload = root / 'installer_res/custom-payload/APPS'
backup = root / 'installer_res/card-backup/APPS'
for region in ('NTSC', 'PAL'):
    relative = Path(f'CheatDevice_{region}/CheatDatabase.zip')
    source = backup / relative
    target = payload / relative
    with ZipFile(source) as old:
        entries = [(info, old.read(info.filename)) for info in old.infolist()]
        comment = old.comment
    assert [info.filename for info, _ in entries] == ['CheatDatabase.txt']
    with ZipFile(target, 'w', compression=ZIP_DEFLATED, compresslevel=9) as new:
        new.comment = comment
        for info, data in entries:
            new.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    subprocess.run(['advzip', '-z', '-4', '-i', '15', str(target)], check=True)
    with ZipFile(target) as check:
        assert [(info.filename, check.read(info.filename)) for info, _ in entries] == [
            (info.filename, data) for info, data in entries
        ]
    print(f'{relative}: {source.stat().st_size} -> {target.stat().st_size} bytes')
