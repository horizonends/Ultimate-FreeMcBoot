from pathlib import Path
import hashlib, json, lzma, struct

root = Path(__file__).resolve().parents[1]
release = root.parent / 'ULTIMATE FREE MC BOOT INSTALLER-DUPLICATOR-v1.0.7'
payload = root / 'installer_res/custom-payload'
assert not (release / 'INSTALL').exists(), 'release still contains an external INSTALL folder'
manifest = json.loads((root / 'BACKUP-MANIFEST.json').read_text())
blob = (root / 'installer/resources/dvd-payload.bin').read_bytes()
index = json.loads((root / 'DVD-EMBEDDED-MANIFEST.json').read_text())
assert hashlib.sha256(blob).hexdigest() == index['blob_sha256']
for row in manifest['files']:
    name = row['path']
    data = (payload / name).read_bytes()
    assert hashlib.sha256(data).hexdigest() == row['sha256'], name
    embedded = next(item for item in index['resources'] if item['path'] == 'INSTALL/' + name)
    assert data == blob[embedded['offset']:embedded['offset'] + embedded['size']], name

for region in ('NTSC', 'PAL'):
    ini = (payload / f'APPS/CheatDevice_{region}/CheatDevicePS2.ini').read_bytes()
    assert b'boot1 = mc1:/APPS/RIPTOPL.ELF' in ini
    assert b'WOPNPS2LD.ELF' not in ini
cnf = (payload / 'SYS-CONF/FREEMCB.CNF').read_bytes()
assert b'Ultimate Free McBoot' in cnf and b'Ultimate FreeMcBoot' not in cnf
for name in ('OSDSYS.XLF', 'OSD110.XLF', 'DEV9.IRX', 'ATAD.IRX', 'HDDLOAD.IRX'):
    data = (root / 'installer_res/region-extra' / name).read_bytes()
    embedded = next(item for item in index['resources'] if item['path'] == 'REGION/' + name)
    assert data == blob[embedded['offset']:embedded['offset'] + embedded['size']], name
assert 'SYS_UI_LBL_ALL_PAL' in (root / 'installer/menu.c').read_text()
assert 'SYS_UI_LBL_ALL_NTSC_AMERICA' in (root / 'installer/menu.c').read_text()
assert 'SYS_UI_LBL_ALL_NTSC_JAPAN' in (root / 'installer/menu.c').read_text()
settings = (payload / 'APPS/settings_riptopl.cfg').read_text()
assert 'app_mode=2' in settings and 'remember_last=0' in settings

packed = (release / 'ULTIMATE.ELF').read_bytes()
unpacked = (root / 'build-v1.0.7/UNC_FMCBInstaller_EXFAT.elf').read_bytes()
assert b'v1.0.7' in unpacked and unpacked.count(blob) == 1
def segment(elf):
    assert elf[:7] == b'\x7fELF\x01\x01\x01'
    entry, phoff = struct.unpack_from('<II', elf, 24)
    phsize, phnum = struct.unpack_from('<HH', elf, 42)
    loads = [struct.unpack_from('<8I', elf, phoff + i * phsize)
             for i in range(phnum)]
    loads = [p for p in loads if p[0] == 1]
    assert len(loads) == 1
    p = loads[0]
    assert p[1] + p[4] <= len(elf)
    return entry, p[1], p[2], p[4], p[5]
entry, off, base, size, memory = segment(packed)
original_entry, unc_off, unc_base, unc_size, unc_memory = segment(unpacked)
assert unc_base + unc_memory < base
pointer = struct.unpack_from('<I', packed, off + entry - base - 24)[0]
pos = off + pointer - base
saved_entry, count = struct.unpack_from('<II', packed, pos)
assert saved_entry == original_entry and count == 1
original_size, zeros, address, compressed = struct.unpack_from('<4I', packed, pos + 8)
pos += 24
prop = packed[pos]
dictionary = struct.unpack_from('<I', packed, pos + 1)[0]
decoder = lzma.LZMADecompressor(format=lzma.FORMAT_RAW,
    filters=[{'id': lzma.FILTER_LZMA1, 'dict_size': dictionary,
              'lc': prop % 9, 'lp': prop // 9 % 5, 'pb': prop // 45}])
body = decoder.decompress(packed[pos + 5:pos + compressed])
assert decoder.eof and address == unc_base and len(body) <= original_size
assert body == unpacked[unc_off:unc_off + len(body)]
assert unpacked[unc_off + len(body):unc_off + unc_size] == b'\0' * (unc_size - len(body))
print(f'PASS: {len(manifest["files"])} payload files, both Cheat Device paths, Free McBoot title, packed ELF roundtrip')
print(f'ULTIMATE.ELF SHA-256: {hashlib.sha256(packed).hexdigest()}')
