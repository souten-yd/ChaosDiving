// HUD の数字の整形 fmtI・fmtII が snprintf（"%s%d%s"・"%d/%d"）と同じ文字列・返り値・切り詰めになるか
// （ESP32 の newlib の snprintf は 1 回数十 µs なので、帯ごとに呼ぶ HUD では自前の整形を使う。2026-12-13）
#include "../src/dive3_view.h"
#include <climits>
#include <cstdio>
#include <cstring>
static int fails=0,checks=0;
#define CHECK(c,m) do{checks++;if(!(c)){printf("NG: %s\n",m);fails++;}}while(0)
int main(){
 using v3::fmtI;using v3::fmtII;
 const int vs[]={0,1,-1,9,10,-10,99,123,-456,99999,INT_MAX,INT_MIN,1234567};const char*pres[]={"","Y","x","+"};const size_t ns[]={24,16,12,5,3,1};
 for(int v:vs)for(const char*p:pres)for(size_t n:ns){
  char a[32],b[32];
  memset(a,7,32);memset(b,7,32);int ra=snprintf(a,n,"%s%d",p,v),rb=fmtI(b,n,p,v);CHECK(ra==rb&&!memcmp(a,b,32),"%s%d");
  memset(a,7,32);memset(b,7,32);ra=snprintf(a,n,"%dm",v);rb=fmtI(b,n,"",v,"m");CHECK(ra==rb&&!memcmp(a,b,32),"%dm");
  const int w=v%1000*3;memset(a,7,32);memset(b,7,32);ra=snprintf(a,n,"%d/%d",v,w);rb=fmtII(b,n,v,w);CHECK(ra==rb&&!memcmp(a,b,32),"%d/%d");
 }
 printf("fmt: %d/%d\n",checks-fails,checks);return fails?1:0;
}
