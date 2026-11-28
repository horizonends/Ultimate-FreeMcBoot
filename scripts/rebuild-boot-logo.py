"""Replace only FMCB 1.966's embedded GS texture, preserving its boot stub.

Uses UCL NRV2E, as used by the upstream loader. The signed/encrypted first
32 ELF bytes, the KELF header, and the original unpacker code are untouched.
This does not require private PS2 encryption keys.
"""
from pathlib import Path
import argparse, hashlib, json, struct
from PIL import Image

repo = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('operation',choices=['extract','patch','assemble'])
parser.add_argument('--work',type=Path,required=True)
args = parser.parse_args()
args.work.mkdir(parents=True,exist_ok=True)
packed = (repo / 'Decrypted_FreeMcBoot/FMCB-1.966.ELF').read_bytes()
template = (repo / 'installer_res/1966/INSTALL/SYSTEM/FMCB.XLF').read_bytes()
assert len(packed)==78608 and len(template)==78736
assert template[0x80+32:] == packed[32:]
if args.operation=='extract':
    (args.work/'original-n2e.bin').write_bytes(packed[0x6D0:])
elif args.operation=='patch':
    raw=(args.work/'FMCB-original-raw.bin').read_bytes()
    assert len(raw)==210848
    offset=0x22B00
    assert struct.unpack_from('<HHB',raw,offset)==(224,77,2)
    image=Image.open(repo/'installer/resources/installed-splash.png').convert('RGB')
    assert image.size==(224,77), 'Use the PS2-size generated artwork.'
    # GS PSMCT16: five bits per colour, alpha bit set. No artistic manipulation.
    pixels=b''.join(struct.pack('<H',(r>>3)|((g>>3)<<5)|((b>>3)<<10)|0x8000)
                    for r,g,b in image.getdata())
    start=offset+64
    patched=raw[:start]+pixels+raw[start+len(pixels):]
    assert len(patched)==len(raw)
    assert raw[:start]==patched[:start] and raw[start+len(pixels):]==patched[start+len(pixels):]
    (args.work/'FMCB-custom-raw.bin').write_bytes(patched)
else:
    original=(args.work/'FMCB-original-raw.bin').read_bytes()
    expected=(args.work/'FMCB-custom-raw.bin').read_bytes()
    verified=(args.work/'FMCB-custom-roundtrip.bin').read_bytes()
    assert verified==expected, 'Compression round-trip did not preserve the loader.'
    compressed=(args.work/'custom-n2e.bin').read_bytes()
    maximum=len(packed)-0x6D0
    assert len(compressed)<=maximum, 'New compressed data exceeds the original loader allocation.'
    body=compressed+b'\0'*(maximum-len(compressed))
    rebuilt=packed[:0x6D0]+body
    kelf=template[:0x80+0x6D0]+body
    assert len(kelf)==len(template) and kelf[:0x750]==template[:0x750]
    assert rebuilt[:0x6D0]==packed[:0x6D0]
    (args.work/'FMCB-custom-packed.elf').write_bytes(rebuilt)
    destination=repo/'installer_res/custom-payload/BEEXEC-SYSTEM/osdmain.elf'
    assert destination.parent.is_dir(), 'Stage the backup payload first.'
    destination.write_bytes(kelf)
    report={'upstream_version':'FMCB 1.966','raw_bytes':len(original),
            'texture_offset_raw':'0x22b40','texture_size_bytes':224*77*2,
            'texture_format':'GS PSMCT16','artwork':'User-supplied unchanged 224x77 PNG',
            'image_sha256':hashlib.sha256((repo/'installer/resources/installed-splash.png').read_bytes()).hexdigest(),
            'original_boot_stub_unchanged':True,'signed_encrypted_header_unchanged':True,
            'compression_roundtrip_verified':True,'compressed_bytes':len(compressed),
            'maximum_compressed_bytes':maximum,'kelf_sha256':hashlib.sha256(kelf).hexdigest(),
            'hardware_boot_tested':False}
    (repo/'BOOT-LOGO-VERIFICATION.json').write_text(json.dumps(report,indent=2)+'\n')
    print(f'Boot logo rebuilt: {len(compressed)}/{maximum} compressed bytes; signed stub unchanged.')
