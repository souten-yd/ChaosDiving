#pragma once
#include <cstdint>
namespace chaos {
struct GuidePage {const char* title;const char* lines[4];};
inline constexpr GuidePage guidePages[]={
 {"1 / DIVE",{"Tap water to swim.","Tap a fish to catch.","Hold for the right","bubble size: HIGH grade."}},
 {"2 / RETURN",{"O2 is your time limit.","Gold ticks = return O2.","Tap RETURN before low O2.","A lost haul is not sold."}},
 {"3 / AWAYA",{"Return to sell sushi.","Choose menu and signature.","Match the request for G.","Fish at the pier too."}},
 {"4 / BEACONS",{"Light beacons at 3,6,9...","Return to keep the beacon.","Next dive starts there.","Send UKI from the harbor."}},
 {"5 / GROWTH",{"Collect ship records.","GEAR and LAB unlock tech.","Use coins and parts.","New fish fill your BOOK."}},
 {"6 / STORM",{"Day 7 resets the sea.","Running out of O2 too.","Gear and research remain.","Start a new sea cycle."}},
 {"7 / FISHING",{"Touch left/right to steer.","Touch a fish to reel up.","Tap the leaping fish.","Quick taps make combos."}}
};
constexpr unsigned GuideCount=sizeof(guidePages)/sizeof(guidePages[0]);
struct Guide {
 bool active=false;unsigned page=0;
 void open(){active=true;page=0;}
 bool advance(){if(!active)return false;if(page+1<GuideCount){++page;return false;}active=false;return true;}
 bool back(){if(active&&page>0){--page;return true;}return false;}
 void skip(){active=false;}
};
constexpr bool autoGuide(bool seen,bool existingSave){return !seen&&!existingSave;}
}
