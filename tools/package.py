import pathlib,sys,hashlib,json,shutil,base64,zlib
env=sys.argv[1]
assert env in ('cores3-launcher','stopwatch-launcher')
data=pathlib.Path('.pio/build',env,'firmware.bin').read_bytes()
assert 65536<=len(data)<=4*1024*1024, len(data)
assert b'CDLAUNCHER-SHIM:1' in data
name='chaosdiving-'+('cores3-' if env.startswith('cores3') else '')+'launcher.bin'
out=pathlib.Path('dist');out.mkdir(exist_ok=True)
(out/name).write_bytes(data)
sd=out/'apps/chaosdiving';sd.mkdir(parents=True,exist_ok=True)
(sd/'app.bin').write_bytes(data)
icon=pathlib.Path('build/launcher-icon/icon.base64').read_text()
assert len(icon)==2732 and len(base64.b64decode(icon,validate=True))==2048
shutil.copyfile('build/launcher-icon/icon.png',out/'icon.png')
(sd/'app.json').write_text(json.dumps({'name':'ChaosDiving','version':'0.9.12','sha256':hashlib.sha256(data).hexdigest(),'color':'#236CA0','description':'Dive, catch, serve sushi and explore a changing starship sea.','icon':icon},indent=2)+'\n')
shutil.copytree('build/asset-pack',sd/'data',dirs_exist_ok=True)
# Validate the complete packaged asset inventory, not only the firmware.
manifest=json.loads((sd/'data/manifest.json').read_text())
expected=set()
for item in manifest['files']:
    name=item['path']
    assert name not in expected and pathlib.PurePosixPath(name).name==name
    expected.add(name)
    buf=(sd/'data'/name).read_bytes()
    assert len(buf)==item['size'] and hashlib.sha256(buf).hexdigest()==item['sha256'] and zlib.crc32(buf)==item['crc32']
assert {'palette.bin','art.bin','audio.bin','manifest2.bin'}<=expected  # engine v2 の素材（assets/v2 か仮素材）も目録に入る
assert len(expected)<=64
assert {p.name for p in (sd/'data').iterdir()}==expected|{'manifest.json'}
assert hashlib.sha256((sd/'app.bin').read_bytes()).hexdigest()==json.loads((sd/'app.json').read_text())['sha256']
