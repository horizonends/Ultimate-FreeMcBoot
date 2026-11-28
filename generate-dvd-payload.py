from pathlib import Path
import json,hashlib
repo=Path(__file__).resolve().parent
manifest=json.loads((repo/'BACKUP-MANIFEST.json').read_text())
root=repo/'installer_res/custom-payload'
blob=bytearray()
rows=[]
for entry in manifest['files']:
    data=(root/entry['path']).read_bytes()
    assert len(data)==entry['size'] and hashlib.sha256(data).hexdigest()==entry['sha256']
    rows.append(('INSTALL/'+entry['path'],len(blob),len(data)))
    blob.extend(data)
font=(repo/'installer_res/__base/lang/kimberley-bl.ttf').read_bytes()
while len(blob)%64: blob.append(0)
rows.append(('DVD_FONT',len(blob),len(font)))
blob.extend(font)
for path in sorted((repo/'installer_res/region-extra').iterdir()):
    data=path.read_bytes()
    while len(blob)%64: blob.append(0)
    rows.append(('REGION/'+path.name,len(blob),len(data)))
    blob.extend(data)
(repo/'installer/resources/dvd-payload.bin').write_bytes(blob)
header=['/* Generated read-only resource index. */','struct DVDResource { const char *path; unsigned int offset,size; };','static const struct DVDResource DVDResources[] = {']
header.extend('    {%s,%du,%du},'%(json.dumps(p),o,s) for p,o,s in rows)
header.extend(['};',''])
(repo/'installer/dvd_index.h').write_text('\n'.join(header))
(repo/'DVD-EMBEDDED-MANIFEST.json').write_text(json.dumps({'blob_bytes':len(blob),'blob_sha256':hashlib.sha256(blob).hexdigest(),'resources':[{'path':p,'offset':o,'size':s} for p,o,s in rows]},indent=2)+'\n')
print(f'Embedded {len(manifest["files"])} exact-case backup files plus installer font: {len(blob)} bytes.')
