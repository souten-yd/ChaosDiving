import json, pathlib, struct, zlib, hashlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
def rgb(s):
    r,g,b=bytes.fromhex(s[1:])
    return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def header(name,data,extra=''):
    return '#pragma once\n#include <stdint.h>\nstatic const uint8_t k'+name+'[] = {'+','.join(map(str,data))+'};\nstatic constexpr uint32_t k'+name+'CRC = '+str(zlib.crc32(data))+'u;\n'+extra
def pack():
    colors=json.loads((ROOT/'assets/palette.json').read_text())['colors']
    assert len(colors)==12
    palette=b''.join(struct.pack('<H',rgb(s)) for s in colors)
    art=json.loads((ROOT/'assets/art.json').read_text())
    names=list(art['colors'])
    assert len(names)<255
    data=bytearray().join(struct.pack('<H',rgb(art['colors'][s])) for s in names)
    extra='enum ArtColor : uint8_t {'+','.join('C_'+s+'='+str(i) for i,s in enumerate(names))+'};\n'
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
    (out/'manifest.json').write_text(json.dumps({'files':manifest},indent=2)+'\n')
    (ROOT/'include/generated_palette.h').write_text(header('Palette',palette))
    (ROOT/'include/generated_art.h').write_text(header('Art',data,extra))
    (ROOT/'include/generated_audio.h').write_text(header('Audio',audio))
if __name__=='__main__': pack()
