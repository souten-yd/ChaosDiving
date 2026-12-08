import pathlib,sys,hashlib,json,shutil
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
(sd/'app.json').write_text(json.dumps({'name':'ChaosDiving','version':'0.0.14','sha256':hashlib.sha256(data).hexdigest(),'color':'#236CA0'},indent=2)+'\n')
shutil.copytree('build/asset-pack',sd/'data',dirs_exist_ok=True)
