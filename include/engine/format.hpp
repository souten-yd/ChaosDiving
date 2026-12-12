#pragma once
// 素材の形式 v2（CDS2 スプライト / CDL2 層 / CDA2 音 / CDM2 目録）の読み取り。docs/ENGINE_V2.md が正本。
// 書く側は tools/cdpack.py。全部リトルエンディアン。読む側は範囲を全部確かめ、壊れたファイルは false で返す（落ちない）。
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "crc32.hpp"
namespace engine {
inline uint16_t rd16(const uint8_t*p){return uint16_t(p[0]|(p[1]<<8));}
inline uint32_t rd32(const uint8_t*p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
constexpr uint8_t kFormatVersion=2;
enum class Kind:uint8_t{Sprite=1,Layer=2,Music=3,Sfx=4};
enum PixelMode:uint8_t{ModeKey=0,ModeA4=1,ModeOpaque=2,ModePalKey=3,ModePalOpaque=4};   // 3・4 は CDL2 だけ（8bit の番号＋256 色の表）。CDS2 は 0〜1
constexpr uint16_t kDefaultKey=0xF81F; // MediaForge の rgb565 と同じ透過色

struct Frame{
 const uint8_t* px=nullptr;      // w*h の RGB565（リトルエンディアン・2 バイト境界）
 const uint8_t* alpha=nullptr;   // ModeA4 のとき w*h 個の 4bit（連続・上位ニブルが先）。他は nullptr
 uint16_t w=0,h=0;int16_t ox=0,oy=0;uint16_t ms=100;
};
struct SpriteInfo{char name[17]{};uint16_t first=0,count=0;uint8_t loop=0;}; // loop: 0=繰り返し 1=1 回 2=往復

// ---- CDS2 ---------------------------------------------------------------
// 0 "CDS2" 4 ver 5 mode 6 u16 nSprites 8 u16 key 10 u16 nFrames 12 u32 crc(16..末尾) | 16 dir[nSprites*24] | frames[nFrames*16] | pixels
// dir: name[16] u16 first u16 count u8 loop u8 rsvd u16 rsvd / frame: u32 off u16 w u16 h i16 ox i16 oy u16 ms u16 rsvd
class SpriteSet{
 const uint8_t* d_=nullptr;size_t n_=0;uint8_t mode_=0;uint16_t key_=kDefaultKey,ns_=0,nf_=0;
 public:
 bool parse(const uint8_t*d,size_t n,bool verifyCrc=true){
  *this=SpriteSet{};
  if(!d||n<16||std::memcmp(d,"CDS2",4)||d[4]!=kFormatVersion||d[5]>ModeA4||(uintptr_t(d)&1))return false;
  uint16_t ns=rd16(d+6),nf=rd16(d+10);
  if(size_t(16)+size_t(ns)*24+size_t(nf)*16>n)return false;
  if(verifyCrc&&crc32(d+16,n-16)!=rd32(d+12))return false;
  for(unsigned i=0;i<ns;i++){const uint8_t*e=d+16+i*24;unsigned f=rd16(e+16),c=rd16(e+18);if(f+c>nf||!c)return false;}
  for(unsigned i=0;i<nf;i++){
   const uint8_t*e=d+16+size_t(ns)*24+i*16;size_t off=rd32(e);size_t px=size_t(rd16(e+4))*rd16(e+6);
   size_t need=px*2+(d[5]==ModeA4?(px+1)/2:0);
   if(!px||off<16||off%2||off+need>n)return false;
  }
  d_=d;n_=n;mode_=d[5];key_=rd16(d+8);ns_=ns;nf_=nf;return true;
 }
 bool valid()const{return d_!=nullptr;}
 uint8_t mode()const{return mode_;}
 uint16_t key()const{return key_;}
 unsigned spriteCount()const{return ns_;}
 unsigned frameCount()const{return nf_;}
 bool sprite(unsigned i,SpriteInfo&out)const{
  if(i>=ns_)return false;const uint8_t*e=d_+16+i*24;std::memcpy(out.name,e,16);out.name[16]=0;
  out.first=rd16(e+16);out.count=rd16(e+18);out.loop=e[20];return true;
 }
 int find(const char*name)const{SpriteInfo s;for(unsigned i=0;i<ns_;i++)if(sprite(i,s)&&!std::strncmp(s.name,name,16))return int(i);return -1;}
 bool frame(unsigned i,Frame&f)const{
  if(i>=nf_)return false;const uint8_t*e=d_+16+size_t(ns_)*24+i*16;size_t off=rd32(e);
  f.w=rd16(e+4);f.h=rd16(e+6);f.ox=int16_t(rd16(e+8));f.oy=int16_t(rd16(e+10));f.ms=rd16(e+12);
  f.px=d_+off;f.alpha=mode_==ModeA4?d_+off+size_t(f.w)*f.h*2:nullptr;return true;
 }
};

// ---- CDL2 ---------------------------------------------------------------
// 0 "CDL2" 4 ver 5 kind(0 画像 1 タイル) 6 mode 7 flags(bit0 wrapX bit1 wrapY) 8 u16 parX(q8.8) 10 u16 parY 12 u16 key 14 i16 offY
// 16 u32 crc(48..末尾) 20 u16 w(画像の幅|タイルの幅) 22 u16 h 24 u16 cols 26 u16 rows 28 u16 tileCount 32 u32 pixOff 36 u32 mapOff 40 u32 alphaOff
// 画像: w*h の RGB565 / タイル: tileCount 枚（w*h）と、cols*rows の u16 の番号（0xFFFF=空）
// mode 3（パレット＋色キー）・4（パレット＋不透明）: 画素は 1 画素 1 バイトの番号（w*h バイト・タイルは枚ごとに w*h バイト）。
//  44 u32 palOff（256×u16 の RGB565 の表。4 の倍数）・30 u8 keyIdx（mode 3 のとき、この番号の画素は透明。表の keyIdx 番は key の色）。alphaOff は使わない（A4 は 16bit のまま）
//  古い読み手は mode>2 を false で拒む（先頭の parse の d[6] の範囲）。2 バイトの色にしたいときは palette[番号]
struct LayerView{
 bool tiles=false;uint8_t mode=ModeOpaque,flags=0,keyIdx=255;uint16_t parX=256,parY=256,key=kDefaultKey;int16_t offY=0;
 const uint8_t* pal=nullptr;   // pal: mode 3・4 の 256×u16 の表（それ以外 nullptr）。px は mode 3・4 では 1 画素 1 バイトの番号
 uint16_t w=0,h=0,cols=0,rows=0,tileCount=0;
 const uint8_t* px=nullptr;const uint8_t* alpha=nullptr;const uint8_t* map=nullptr;
 bool wrapX()const{return flags&1;}
 bool wrapY()const{return flags&2;}
 bool parse(const uint8_t*d,size_t n,bool verifyCrc=true){
  *this=LayerView{};
  if(!d||n<48||std::memcmp(d,"CDL2",4)||d[4]!=kFormatVersion||d[5]>1||d[6]>ModePalOpaque||(uintptr_t(d)&1))return false;
  tiles=d[5]==1;mode=d[6];flags=d[7];parX=rd16(d+8);parY=rd16(d+10);key=rd16(d+12);offY=int16_t(rd16(d+14));
  w=rd16(d+20);h=rd16(d+22);cols=rd16(d+24);rows=rd16(d+26);tileCount=rd16(d+28);
  size_t pixOff=rd32(d+32),mapOff=rd32(d+36),alphaOff=rd32(d+40);
  if(verifyCrc&&crc32(d+48,n-48)!=rd32(d+16))return false;
  if(!w||!h||pixOff<48||pixOff%2)return false;
  size_t count=tiles?tileCount:1,px=size_t(w)*h;
  if(tiles&&(!tileCount||!cols||!rows||mapOff<48||mapOff%2||mapOff+size_t(cols)*rows*2>n))return false;
  if(mode>=ModePalKey){
   size_t palOff=rd32(d+44);keyIdx=d[30];
   if(palOff<48||palOff%2||palOff+512>n||pixOff+px*count>n)return false;
   pal=d+palOff;this->px=d+pixOff;if(tiles)map=d+mapOff;
   if(tiles)for(size_t i=0;i<size_t(cols)*rows;i++){uint16_t t=rd16(map+i*2);if(t!=0xFFFF&&t>=tileCount)return false;}
   return true;
  }
  if(pixOff+px*count*2>n)return false;
  if(mode==ModeA4){size_t a=(px*count+1)/2;if(alphaOff<48||alphaOff+a>n)return false;alpha=d+alphaOff;}
  this->px=d+pixOff;if(tiles)map=d+mapOff;
  if(tiles)for(size_t i=0;i<size_t(cols)*rows;i++){uint16_t t=rd16(map+i*2);if(t!=0xFFFF&&t>=tileCount)return false;}
  return true;
 }
 bool pal8()const{return mode>=ModePalKey;}
 bool opaqueMode()const{return mode==ModeOpaque||mode==ModePalOpaque;}
 uint16_t paletteAt(unsigned i)const{return rd16(pal+(i&255)*2);}
 // 画像（または 0 番のタイル）の i 番目の画素の RGB565（どの mode でも）。描かない読み取り用（scenefx の組み分けなど）
 uint16_t pixelAt(size_t i)const{return pal?paletteAt(px[i]):rd16(px+i*2);}
 uint16_t tileAt(int c,int r)const{if(!tiles||c<0||r<0||c>=cols||r>=rows)return 0xFFFF;return rd16(map+(size_t(r)*cols+c)*2);}
};

// ---- CDA2 ---------------------------------------------------------------
// 0 "CDA2" 4 ver 5 codec(0 PCM16 1 IMA-ADPCM) 6 role(0 効果音 1 音楽) 8 u32 rate 12 u32 totalSamples 16 u32 loopStart 20 u32 loopEnd(0=ループなし)
// 24 u16 blockBytes 26 u16 samplesPerBlock 28 u32 dataOff 32 u32 dataBytes 36 u32 crc(データ部) | 48 から固定長ブロックの列
// IMA: ブロックの先頭 4 バイト = i16 予測値・u8 index・u8 0 のあと 4bit×2 の列（下位ニブルが先）。spb = (blockBytes-4)*2+1
// PCM: ブロックは spb = blockBytes/2 サンプル（末尾のブロックは 0 で埋める）
constexpr unsigned kAudioHeader=48,kMaxSamplesPerBlock=1024;
struct ClipInfo{
 uint8_t codec=0,role=0;uint32_t rate=0,total=0,loopStart=0,loopEnd=0,dataOff=0,dataBytes=0,crc=0;uint16_t blockBytes=0,spb=0;
 uint32_t blocks()const{return blockBytes?dataBytes/blockBytes:0;}
 static bool header(const uint8_t*d,size_t n,ClipInfo&c){
  c=ClipInfo{};
  if(!d||n<kAudioHeader||std::memcmp(d,"CDA2",4)||d[4]!=kFormatVersion||d[5]>1)return false;
  c.codec=d[5];c.role=d[6];c.rate=rd32(d+8);c.total=rd32(d+12);c.loopStart=rd32(d+16);c.loopEnd=rd32(d+20);
  c.blockBytes=rd16(d+24);c.spb=rd16(d+26);c.dataOff=rd32(d+28);c.dataBytes=rd32(d+32);c.crc=rd32(d+36);
  if(c.rate<4000||c.rate>48000||!c.total||c.dataOff!=kAudioHeader||!c.blockBytes||c.dataBytes%c.blockBytes)return false;
  if(c.spb==0||c.spb>kMaxSamplesPerBlock)return false;
  if(c.codec==1){if(c.blockBytes<8||c.spb!=(c.blockBytes-4)*2+1)return false;}
  else if(c.blockBytes%2||c.spb!=c.blockBytes/2)return false;
  if(!c.blocks()||uint64_t(c.blocks())*c.spb<c.total||(uint64_t(c.blocks()-1)*c.spb>=c.total))return false;
  if(c.loopEnd&&(c.loopStart>=c.loopEnd||c.loopEnd>c.total))return false;
  return true;
 }
 static bool parse(const uint8_t*d,size_t n,ClipInfo&c,bool verifyCrc){
  if(!header(d,n,c))return false;if(size_t(c.dataOff)+c.dataBytes>n)return false;
  return !verifyCrc||crc32(d+c.dataOff,c.dataBytes)==c.crc;
 }
};

// ---- CDM2（目録）----------------------------------------------------------
// 0 "CDM2" 4 ver 6 u16 count 8 u32 packVersion | 16 から 40 バイト × count: path[28] u8 kind u8 flags(bit0 ストリーム可) u16 rsvd u32 size u32 crc
struct ManifestEntry{char path[29]{};Kind kind=Kind::Sprite;uint8_t flags=0;uint32_t size=0,crc=0;bool stream()const{return flags&1;}};
class Manifest{
 const uint8_t* d_=nullptr;uint16_t n_=0;uint32_t version_=0;
 public:
 bool parse(const uint8_t*d,size_t n){
  *this=Manifest{};
  if(!d||n<16||std::memcmp(d,"CDM2",4)||d[4]!=kFormatVersion)return false;
  uint16_t c=rd16(d+6);if(size_t(16)+size_t(c)*40!=n)return false;
  for(unsigned i=0;i<c;i++){uint8_t k=d[16+i*40+28];if(k<1||k>4)return false;}   // 名前は 28 文字まで（終端の 0 は要らない。entry() が 29 バイト目へ 0 を付ける）
  d_=d;n_=c;version_=rd32(d+8);return true;
 }
 unsigned count()const{return n_;}
 uint32_t packVersion()const{return version_;}
 bool entry(unsigned i,ManifestEntry&e)const{
  if(i>=n_)return false;const uint8_t*p=d_+16+i*40;std::memcpy(e.path,p,28);e.path[28]=0;
  e.kind=Kind(p[28]);e.flags=p[29];e.size=rd32(p+32);e.crc=rd32(p+36);return true;
 }
 bool find(const char*path,ManifestEntry&e)const{for(unsigned i=0;i<n_;i++)if(entry(i,e)&&!std::strncmp(e.path,path,28))return true;return false;}
};
}
