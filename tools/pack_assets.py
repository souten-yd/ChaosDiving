import json, pathlib, struct, zlib, hashlib, base64, sys, tempfile, re
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
try:
    import cdpack, make_placeholder_v2   # PIL が要る（pip install pillow）
except ImportError as e:
    cdpack = None; V2_IMPORT_ERROR = e
ROOT=pathlib.Path(__file__).resolve().parents[1]
def rgb(s):
    r,g,b=bytes.fromhex(s[1:])
    return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def header(name,data,extra=''):
    return '#pragma once\n#include <stdint.h>\nstatic const uint8_t k'+name+'[] = {'+','.join(map(str,data))+'};\nstatic constexpr uint32_t k'+name+'CRC = '+str(zlib.crc32(data))+'u;\n'+extra
def build_v2(out):
    """engine v2 の素材。assets/v2/pack.json があればそれ（デザイン担当の素材）、無ければ仮素材。
    out へ全ファイル（+ manifest2.bin）を書き、本体の予備の表を include/generated_engine.h に作る。manifest.json 用の一覧を返す。"""
    if cdpack is None:   # PIL が無い環境（pio 既定の venv）: v2 の素材を作らず、予備は空。engine は手続きの形・トーンで動く
        print('WARNING: engine v2 の素材を作れない（%s）。pip install pillow'%V2_IMPORT_ERROR,file=sys.stderr)
        (ROOT/'include/generated_engine.h').write_text('#pragma once\n#include <stdint.h>\nstruct EngineFile {const char* path; const uint8_t* data; uint32_t size;};\nstatic const EngineFile kEngineFiles[] = {{"", nullptr, 0}};\nstatic constexpr unsigned kEngineFileCount = 0;\n')
        return {}
    spec_path=ROOT/'assets/v2/pack.json'
    stamp=hashlib.sha256()
    for f in [ROOT/'tools/cdpack.py',ROOT/'tools/make_placeholder_v2.py']+(sorted((ROOT/'assets/v2').rglob('*')) if (ROOT/'assets/v2').exists() else []):
        if f.is_file(): stamp.update(f.name.encode()+f.read_bytes())
    stampfile=out.parent/'.v2stamp'; header=ROOT/'include/generated_engine.h'
    if stampfile.exists() and stampfile.read_text()==stamp.hexdigest() and header.exists() and (out/'manifest2.bin').exists():
        files={p.name:p.read_bytes() for p in out.iterdir() if p.is_file() and p.name not in ('palette.bin','art.bin','audio.bin','manifest.json')}
        return files
    if spec_path.exists():
        files,builtin=cdpack.build_pack(json.loads(spec_path.read_text()),spec_path.parent,out)
    else:
        with tempfile.TemporaryDirectory() as tmp:
            spec=make_placeholder_v2.make(tmp)
            files,builtin=cdpack.build_pack(spec,tmp,out)
    lines=['#pragma once','#include <stdint.h>','// 自動生成（tools/pack_assets.py）。本体の予備の素材（外の道が全部だめなときの最小の組）','struct EngineFile {const char* path; const uint8_t* data; uint32_t size;};']
    names=[]
    for i,(name,blob) in enumerate(sorted(builtin.items())):
        lines.append('alignas(4) static const uint8_t kEng%d[] = {%s};'%(i,','.join(map(str,blob))))
        names.append('{"%s", kEng%d, %d}'%(name,i,len(blob)))
    lines.append('static const EngineFile kEngineFiles[] = {%s};'%','.join(names))
    lines.append('static constexpr unsigned kEngineFileCount = %d;'%len(names))
    header.write_text('\n'.join(lines)+'\n')
    stampfile.write_text(stamp.hexdigest())
    return files
def pack():
    colors=json.loads((ROOT/'assets/palette.json').read_text())['colors']
    assert len(colors)==12
    palette=b''.join(struct.pack('<H',rgb(s)) for s in colors)
    art=json.loads((ROOT/'assets/art.json').read_text())
    names=list(art['colors'])
    assert len(names)<255
    data=bytearray().join(struct.pack('<H',rgb(art['colors'][s])) for s in names)
    extra='enum ArtColor : uint8_t {'+','.join('C_'+s+'='+str(i) for i,s in enumerate(names))+'};\n'
    tiles={}
    for name,s in art['sprites'].items():
        rows=s['rows']; w=max(map(len,rows)); h=len(rows)
        # Aspect-preserving nearest-neighbour; centered in a 16x16 logical tile.
        dw=max(1,14*w//max(w,h)); dh=max(1,14*h//max(w,h))
        tile=bytearray([255]*256)
        for y in range(dh):
            row=rows[y*h//dh]
            for x in range(dw):
                sx=x*w//dw
                c=row[sx] if sx<len(row) else '.'
                if c!='.': tile[((16-dh)//2+y)*16+(16-dw)//2+x]=names.index(s['map'][c])
        extra+='static constexpr unsigned ART_'+name+'='+str(len(data))+';\n'
        data.extend(tile)
        tiles[name]=tile
    score=json.loads((ROOT/'assets/audio.json').read_text())
    assert score['format']==1 and len(score['tracks'])==6 and len(score['effects'])==8
    audio=bytearray()
    for group,count in [('tracks',16),('effects',3)]:
        for item in score[group]:
            notes=item['notes']; step=item['step']
            assert len(notes)==count and 80<=step<=1000
            assert all(n==0 or 36<=n<=96 for n in notes)
            audio.extend(struct.pack('<H',step))
            audio.extend(notes)
    out=ROOT/'build/asset-pack';out.mkdir(parents=True,exist_ok=True)
    manifest=[]
    for path,buf in [('palette.bin',palette),('art.bin',bytes(data)),('audio.bin',bytes(audio))]:
        (out/path).write_bytes(buf)
        manifest.append({'path':path,'size':len(buf),'sha256':hashlib.sha256(buf).hexdigest(),'crc32':zlib.crc32(buf)})
    # Launcher metadata uses 32x32 little-endian RGB565, not a runtime asset.
    # Keep the essential illustration inside the round crop and away from corner badges.
    icon=[]
    for y in range(32):
        for x in range(32):
            dx=x-16; dy=y-16; d=dx*dx+dy*dy
            c='B1' if y<12 else 'B2'
            if 148<=d<=188: c='H3' if (x+y)%7<3 else 'C1'
            if 195<=d<=210: c='C2'
            if d>224: c='K1'
            if (x,y) in [(9,6),(24,9),(25,19),(8,24)]: c='WH'
            # Reuse the gameplay diver with a larger nearest-neighbour raster.
            if 4<=x<28 and 4<=y<28:
                p=tiles['DIVER'][((y-4)*16//24)*16+(x-4)*16//24]
                if p!=255: c=names[p]
            icon.append(art['colors'][c])
    icon565=b''.join(struct.pack('<H',rgb(c)) for c in icon)
    assert len(icon565)==2048
    # Dependency-free PNG preview for maintainers, RGB888 exact palette.
    def chunk(kind,payload):
        return struct.pack('>I',len(payload))+kind+payload+struct.pack('>I',zlib.crc32(kind+payload))
    pixels=b''.join(b'\x00'+b''.join(bytes.fromhex(c[1:]) for c in icon[y*32:(y+1)*32]) for y in range(32))
    preview=ROOT/'build/launcher-icon';preview.mkdir(parents=True,exist_ok=True)
    (preview/'icon.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',32,32,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(pixels))+chunk(b'IEND',b''))
    (preview/'icon.rgb565').write_bytes(icon565)
    (preview/'icon.base64').write_text(base64.b64encode(icon565).decode('ascii'))
    for path,buf in sorted(build_v2(out).items()):
        manifest.append({'path':path,'size':len(buf),'sha256':hashlib.sha256(buf).hexdigest(),'crc32':zlib.crc32(buf)})
    (out/'manifest.json').write_text(json.dumps({'files':manifest},indent=2)+'\n')
    (ROOT/'include/generated_palette.h').write_text(header('Palette',palette))
    (ROOT/'include/generated_art.h').write_text(header('Art',data,extra))
    (ROOT/'include/generated_audio.h').write_text(header('Audio',audio))
if __name__=='__main__': pack()
