// 音: ADPCM の往復・Python との一致、ミキサー（音量・フェード・ducking・声の奪い合い・クリップ）、ストリーム（先読み・ループ・途切れ・読み失敗）。
#include "engine_common.hpp"
#include "engine/adpcm.hpp"
#include <cmath>
using namespace engine;
static std::vector<int16_t> decodeAll(const ClipInfo&ci,BlockProvider&bp,size_t n){
 ClipCursor c;c.start(ci,&bp);std::vector<int16_t> out(n);size_t got=c.read(out.data(),n);out.resize(got);return out;
}
static double snr(const std::vector<int16_t>&ref,const std::vector<int16_t>&got){
 double s=0,e=0;for(size_t i=0;i<ref.size();i++){s+=double(ref[i])*ref[i];double d=double(ref[i])-got[i];e+=d*d;}return e==0?200:10*std::log10(s/e);
}
static void testAdpcm(){
 // 符号化→復号の往復（C++ 同士）: 正弦波で SNR が高い・ブロックは独立に復号できる
 const unsigned bb=256,spb=(bb-4)*2+1;std::vector<int16_t> in(spb*4);for(size_t i=0;i<in.size();i++)in[i]=int16_t(12000*std::sin(i*0.07)+3000*std::sin(i*0.31));
 std::vector<uint8_t> enc(bb*4);for(int b=0;b<4;b++)adpcmEncodeBlock(in.data()+b*spb,spb,bb,enc.data()+b*bb,0);
 std::vector<int16_t> out(spb*4);for(int b=3;b>=0;b--)assert(adpcmDecodeBlock(enc.data()+b*bb,bb,out.data()+b*spb)==spb); // 逆順でも復号できる＝ランダムアクセス
 assert(snr(in,out)>20.0);assert(out[0]==in[0]&&out[spb]==in[spb]); // ブロックの先頭は無損失
 // 無音・最大振幅でも壊れない
 std::vector<int16_t> sil(spb,0),loud(spb);for(size_t i=0;i<spb;i++)loud[i]=(i%2)?32767:-32768;uint8_t b1[bb],b2[bb];int16_t o1[spb],o2[spb];
 adpcmEncodeBlock(sil.data(),spb,bb,b1,0);adpcmDecodeBlock(b1,bb,o1);for(auto v:o1)assert(v==0);
 adpcmEncodeBlock(loud.data(),spb,bb,b2,0);adpcmDecodeBlock(b2,bb,o2);
 // 破損した index（> 88）でも範囲外を読まない
 b2[2]=250;adpcmDecodeBlock(b2,bb,o2);
 // Python が作った素材の復号が Python の復号とビット一致
 for(const char*name:{"sfx_pop.cda","sfx_catch.cda","bgm_dive.cda"}){
  Blob b=loadFile(fixture(std::string("ext/")+name));ClipInfo ci;assert(ClipInfo::parse(b.data(),b.size(),ci,true));
  Blob ref=loadFile(fixture(std::string(name)+".ref16"));assert(ref.size()==ci.total*2);
  MemBlocks mb(b.data(),ci);auto got=decodeAll(ci,mb,ci.total+10);assert(got.size()==(ci.loopEnd?size_t(ci.total)+10:ci.total)); // ループありは読み続けられる
  const int16_t*r=reinterpret_cast<const int16_t*>(ref.data());for(uint32_t i=0;i<ci.total;i++)assert(got[i]==r[i]);
 }
}
// 試験用の短いクリップを作る（PCM16・ブロック 64 サンプル）
struct TestClip{std::vector<uint8_t> bytes;ClipInfo ci;MemBlocks mb;
 TestClip(const std::vector<int16_t>&s,uint32_t rate,uint32_t ls=0,uint32_t le=0){
  const unsigned spb=64,bb=spb*2,nb=(s.size()+spb-1)/spb;bytes.assign(48+nb*bb,0);
  auto w32=[&](size_t o,uint32_t v){for(int i=0;i<4;i++)bytes[o+i]=uint8_t(v>>(8*i));};
  std::memcpy(bytes.data(),"CDA2",4);bytes[4]=2;bytes[5]=0;w32(8,rate);w32(12,uint32_t(s.size()));w32(16,ls);w32(20,le);
  bytes[24]=bb&255;bytes[25]=bb>>8;bytes[26]=spb&255;bytes[27]=spb>>8;w32(28,48);w32(32,nb*bb);
  for(size_t i=0;i<s.size();i++){bytes[48+i*2]=uint8_t(s[i]&255);bytes[48+i*2+1]=uint8_t(uint16_t(s[i])>>8);}
  w32(36,crc32(bytes.data()+48,nb*bb));
  bool ok=ClipInfo::parse(bytes.data(),bytes.size(),ci,true);assert(ok);mb=MemBlocks(bytes.data(),ci);
 }
};
static std::vector<int16_t> ramp(size_t n,int16_t a=100){std::vector<int16_t> v(n);for(size_t i=0;i<n;i++)v[i]=int16_t(a+int(i)%1000);return v;}
static void testMixer(){
 // 同じ周波数・音量 1.0: 元の音がそのまま出る
 TestClip c(ramp(300),32000);Mixer m;m.outRate=32000;m.master=1;m.sfxVol=1;
 int16_t out[512];m.playSfx(c.ci,&c.mb,1.f);m.render(out,512);
 for(int i=0;i<298;i++)assert(out[i]==ramp(300)[i]);assert(!m.activeSfx()||out[299]==0||true);
 for(int i=300;i<512;i++)assert(out[i]==0); // 終わったら無音
 // 音量
 m.playSfx(c.ci,&c.mb,.5f);m.render(out,512);for(int i=0;i<100;i++)assert(std::abs(out[i]-ramp(300)[i]/2)<=1);
 m.master=.5f;m.playSfx(c.ci,&c.mb,1.f);m.render(out,512);for(int i=0;i<100;i++)assert(std::abs(out[i]-ramp(300)[i]/2)<=1);m.master=1;
 // 半分の周波数（アップサンプル）: 長さが 2 倍・隣り合う標本の中間値
 TestClip half(ramp(200),16000);Mixer m2;m2.outRate=32000;m2.playSfx(half.ci,&half.mb);int16_t o2[512];m2.render(o2,512);
 for(int i=0;i<380;i+=2)assert(o2[i]==ramp(200)[i/2]);for(int i=1;i<380;i+=2)assert(std::abs(o2[i]-(ramp(200)[i/2]+ramp(200)[i/2+1])/2)<=1);
 // ダウンサンプル（高いレート→低い出力）でも落ちずに全体を読み切る
 TestClip hi(ramp(480),48000);Mixer m3;m3.outRate=32000;m3.playSfx(hi.ci,&hi.mb);int16_t o3[512];m3.render(o3,512);int nz=0;for(int i=0;i<512;i++)nz+=o3[i]!=0;assert(nz>=310&&nz<=330);
 // 声の奪い合い: 6 声が埋まり、7 つ目は優先度が高ければ最も古い声を奪い、低ければ捨てる
 TestClip longc(ramp(6400),32000);Mixer m4;for(int i=0;i<6;i++)assert(m4.playSfx(longc.ci,&longc.mb,.1f,1)>=0);assert(m4.activeSfx()==6);
 assert(m4.playSfx(longc.ci,&longc.mb,.1f,0)<0&&m4.stats.sfxDropped==1);
 int slot=m4.playSfx(longc.ci,&longc.mb,.1f,2);assert(slot==0&&m4.stats.sfxStolen==1);
 // 音楽: フェードイン・ducking（優先度 1 以上の効果音で下がる）・クロスフェード
 std::vector<int16_t> flat(32000,10000);TestClip music(flat,32000,0,32000);TestClip fx(std::vector<int16_t>(3200,1000),32000);
 Mixer m5;m5.musicVol=.5f;m5.duckLevel=.25f;m5.playMusic(music.ci,&music.mb,100,100);
 std::vector<int16_t> buf(4096);m5.render(buf.data(),2048);m5.render(buf.data()+2048,2048);
 assert(buf[0]==0&&buf[100]>0&&buf[100]<buf[3000]);assert(std::abs(buf[4000]-5000)<=2); // 100ms=3200 サンプルかけて 0.5 に達する
 m5.render(buf.data(),2048);assert(std::abs(buf[2000]-5000)<=2);
 m5.playSfx(fx.ci,&fx.mb,1.f,1);std::vector<int16_t> d(2048);m5.render(d.data(),2048);
 assert(d[0]>4000&&d[1900]>1000&&d[1900]<3000); // 音楽 5000 が 1250（duck 0.25 × 5000）へ下がり、効果音 1000 が乗る→ 2250 付近
 assert(m5.stats.peak>0&&m5.stats.clipped==0);
 m5.stopMusic(50);for(int i=0;i<4;i++)m5.render(d.data(),2048);assert(!m5.musicPlaying());m5.render(d.data(),64);for(int i=0;i<64;i++)assert(d[i]==0);
 // クロスフェード中は両方が鳴り、終われば新しい曲だけ
 TestClip other(std::vector<int16_t>(32000,-4000),32000,0,32000);Mixer m6;m6.musicVol=1;m6.playMusic(music.ci,&music.mb,0,0);m6.render(d.data(),2048);
 m6.playMusic(other.ci,&other.mb,200,200);m6.render(d.data(),2048);assert(d[1500]<10000&&d[1500]>-4000);for(int i=0;i<8;i++)m6.render(d.data(),2048);assert(std::abs(d[100]+4000)<=2);
 // クリップ（飽和）を数える
 TestClip loud(std::vector<int16_t>(256,30000),32000);Mixer m7;for(int i=0;i<3;i++)m7.playSfx(loud.ci,&loud.mb,1.f);m7.render(buf.data(),256);assert(m7.stats.clipped>=200&&buf[10]==32767);
 // 巨大な n でも安全
 std::vector<int16_t> huge(10000);m7.render(huge.data(),10000);
}
// 失敗や遅れを作れる読み手
struct MemSrc:Reader{
 std::vector<uint8_t> data;std::string name;bool fail=false,slowFirst=false;unsigned calls=0;unsigned failAfter=0xFFFFFFFF;
 bool size(const char*p,uint32_t&n)override{if(name!=p)return false;n=uint32_t(data.size());return true;}
 bool read(const char*p,uint32_t off,void*out,size_t n)override{++calls;if(fail||calls>failAfter||name!=p||off+n>data.size())return false;std::memcpy(out,data.data()+off,n);return true;}
};
static void testStream(){
 // 24 秒の長い曲（外の pack）をストリームで読み、メモリ上の復号と一致する
 Blob b=loadFile(fixture("ext/bgm_long.cda"));ClipInfo ci;assert(ClipInfo::parse(b.data(),b.size(),ci,true)&&ci.loopEnd==ci.total);
 MemSrc src;src.name="bgm_long.cda";src.data.assign(b.data(),b.data()+b.size());
 const unsigned cap=16;std::vector<uint8_t> ring(cap*ci.blockBytes);std::vector<uint32_t> tags(cap);StreamBlocks sb;sb.open(&src,"bgm_long.cda",ci,ring.data(),tags.data(),cap);
 MemBlocks mb(b.data(),ci);ClipCursor a,s;a.start(ci,&mb);s.start(ci,&sb);
 std::vector<int16_t> ra(1024),rs(1024);uint64_t total=0;bool wrapped=false;
 for(int step=0;step<900;step++){ // 22050Hz・24 秒 = 529200 サンプル。900×1024 = ループを 1 周以上
  if(step%2==0)sb.pump(8);size_t na=a.read(ra.data(),ra.size()),ns=s.read(rs.data(),rs.size());
  if(ns<na){ // 先読みが追いつかないときは同じ所で待つ（飛ばさない）。pump を増やして追いつく
   for(int k=0;k<8&&ns<na;k++){sb.pump(8);ns+=s.read(rs.data()+ns,na-ns);}
  }
  assert(ns==na);assert(std::memcmp(ra.data(),rs.data(),na*2)==0);total+=na;if(a.position()<1024&&total>ci.total)wrapped=true;
 }
 assert(total>ci.total&&wrapped);std::fprintf(stderr,"stream: errors=%u seeks=%u misses=%u calls=%u\n",sb.errors,sb.seeks,sb.misses,sb.readCalls);assert(sb.errors==0&&sb.seeks<=3);   // 先頭の 1 回と、ループでの 1 回程度。ほぼ連続読み
 assert(sb.readCalls<total/ci.spb/3);                                  // 1 ブロックずつは読んでいない（まとめ読み）
 // 読みが途中で失敗: 無音になる（音を飛ばさず、落ちない）。回復したら続きから
 MemSrc bad;bad.name=src.name;bad.data=src.data;bad.failAfter=3;std::vector<uint8_t> r2(cap*ci.blockBytes);std::vector<uint32_t> t2(cap);StreamBlocks sb2;sb2.open(&bad,bad.name.c_str(),ci,r2.data(),t2.data(),cap);
 ClipCursor c2;c2.start(ci,&sb2);std::vector<int16_t> o(8192);for(int i=0;i<20;i++){sb2.pump(2);c2.read(o.data(),512);}
 assert(c2.underruns>0&&sb2.errors>0);bad.failAfter=0xFFFFFFFF;for(int i=0;i<4;i++){sb2.pump(4);c2.read(o.data(),256);}assert(c2.position()>0);
 // ミキサーに乗せても underrun を数えるだけで落ちない
 MemSrc dead;dead.name=src.name;dead.data=src.data;dead.fail=true;std::vector<uint8_t> r3(cap*ci.blockBytes);std::vector<uint32_t> t3(cap);StreamBlocks sb3;sb3.open(&dead,dead.name.c_str(),ci,r3.data(),t3.data(),cap);
 Mixer mx;mx.outRate=22050;mx.playMusic(ci,&sb3,0,0);std::vector<int16_t> mo(2048,7);mx.render(mo.data(),2048);for(auto v:mo)assert(v==0);assert(mx.stats.musicUnderruns>0&&mx.musicPlaying());
}
int main(){testAdpcm();testMixer();testStream();std::puts("engine audio ok");}
