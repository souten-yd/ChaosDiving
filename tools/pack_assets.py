import json, pathlib, struct, zlib, hashlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
def pack():
    colors=json.loads((ROOT/'assets/palette.json').read_text())['colors']
    assert len(colors)==12
    def rgb(s):
        r,g,b=bytes.fromhex(s[1:])
        return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
    data=b''.join(struct.pack('<H',rgb(s)) for s in colors)
    out=ROOT/'build/asset-pack';out.mkdir(parents=True,exist_ok=True)
    (out/'palette.bin').write_bytes(data)
    (out/'manifest.json').write_text(json.dumps({'files':[{'path':'palette.bin','size':len(data),'sha256':hashlib.sha256(data).hexdigest(),'crc32':zlib.crc32(data)}]},indent=2)+'\n')
    header=ROOT/'include/generated_palette.h'
    header.write_text('#pragma once\n#include <stdint.h>\nstatic const uint8_t kPalette[] = {'+','.join(map(str,data))+'};\nstatic constexpr uint32_t kPaletteCRC = '+str(zlib.crc32(data))+'u;\n')
if __name__=='__main__': pack()
