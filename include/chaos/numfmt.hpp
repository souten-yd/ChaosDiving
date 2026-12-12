#pragma once
// 数の短い表し方（全画面の共通）。64bit のお金・値段・経験を 万 億 兆 京 垓 で出す（スキル採用・インフレ感 6c）。
// 10000 未満はそのまま。それ以上は単位の最初の 2 桁を見せる（1.2万・35万・1.4億）。画面・釣り・港・結果が同じ関数を使う。
// unit: 0 なし・1 万(1e4)・2 億(1e8)・3 兆(1e12)・4 京(1e16)・5 垓(1e20)。uint64 の最大は約 1844 京なので垓は 128bit の入口（shortNum128）だけで出る。
#include <cstdint>
#include <cstdio>
namespace chaos {
struct ShortNum{char text[12]{};uint8_t unit=0;};
constexpr int ShortUnitMax=5;
inline ShortNum shortNum128(unsigned __int128 v){
 ShortNum s;if(v<10000){snprintf(s.text,sizeof s.text,"%u",unsigned(v));return s;}
 unsigned __int128 div=10000;int unit=1;while(unit<ShortUnitMax&&v>=div*10000){div*=10000;++unit;}
 unsigned __int128 q=v/div;s.unit=uint8_t(unit);
 if(q<10){unsigned d=unsigned(v/(div/10)%10);snprintf(s.text,sizeof s.text,"%u.%u",unsigned(q),d);}else snprintf(s.text,sizeof s.text,"%u",unsigned(q));
 return s;
}
inline ShortNum shortNum(uint64_t v){return shortNum128(v);}
}
