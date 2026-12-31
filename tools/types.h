// scenery catalogue: name, largest size it was drawn at (unused now), usual distance from the road centre, bounding size, model
#pragma once
#define NSC 19
struct ObjT{const char*n;float maxp,u,w,h;function<void()> f;};
static vector<ObjT> objs={
#define OB(n,p,u,w,h,...) {#n,p,u,w,h,[]{__VA_ARGS__;}}
OB(PALM_A,16,9,7.5f,8.2f,palm(0)),OB(PALM_B,16,9,8,8.6f,palm(1)),OB(HUT_A,20,10,11,5.6f,hut(0)),OB(HUT_B,20,10,11,5.6f,hut(1)),OB(BOAT_A,10,36,8,9.4f,boat(0)),OB(LIGHTHOUSE,10,14,5,13.4f,lighthouse()),
OB(ROCK_SEA,20,9,7,4,rock(1,0xd8b490,0x907860)),OB(LAMP_DAY,20,-7,4.5f,6.6f,lamp(0x587890,0xf8f0d0)),OB(BILL_A,20,-10,7,5,billboard(0)),
OB(PINE_A,14,9,6,9.4f,pine(0,false)),OB(PINE_B,13,10,7,10.6f,pine(1,false)),OB(ROCK_MOSS,20,9,7,4.4f,rock(1,0x90a890,0x486048)),OB(WATCH,12,11,6.4f,11,watchtower(0)),OB(BUSH,22,8,5,2,bush(0x3a8a34)),
OB(TURB_A,7,16,17,24,turbine(0)),OB(TURB_B,7,16,17,24,turbine(1)),OB(CACT_A,20,9,4.4f,5.6f,cactus(0)),OB(CACT_B,20,9,4.4f,6,cactus(1)),OB(ROCK_SALT,20,9,7,4,rock(0,0xfcd8fc,0xb490b4)),OB(BILL_B,20,-10,7,5,billboard(1)),
OB(HOUSE_A,13,12,16,10,house(0)),OB(HOUSE_B,13,12,17,9,house(1)),OB(HOUSE_C,12,13,18,10,house(2)),OB(LAMP_TOWN,20,-7,4.5f,6.6f,lamp(0x2848a0,0xffe890)),
OB(SPIRE_A,9,16,11,12.4f,spire(0)),OB(SPIRE_B,8,17,14,15.6f,spire(1)),OB(ROCK_RED,20,9,7,4,rock(1,0xf0783c,0x902400)),OB(BILL_C,20,-10,7,5,billboard(2)),
OB(PINE_SNOW,14,9,6,9.4f,pine(0,true)),OB(PINE_SNOWB,13,10,7,10.6f,pine(1,true)),OB(CRYST_A,20,9,6,5.6f,crystal(0)),OB(CRYST_B,20,9,6,6.4f,crystal(1)),
OB(LANTERN,18,7.5f,5,6.8f,lantern(0)),OB(CITY_A,8,14,13,17,tower_city(0)),OB(CITY_B,7,14,13,22,tower_city(1)),OB(CITY_C,6,15,13,27,tower_city(2)),OB(PYLON,8,0,16,18,pylon()),OB(CITY_D,8,30,16,20,tower_city(3)),OB(CITY_E,8,30,16,25,tower_city(4)),OB(CITY_F,8,30,16,31,tower_city(5)),
OB(ORCH_A,20,9,6,5.4f,roundtree(0)),OB(ORCH_B,20,9,6,5.4f,roundtree(1)),OB(BARN,13,12,17,8,house(1)),
OB(CHEVRON,26,8,3.4f,2.8f,chevron(0)),OB(FORKSIGN,26,0,7,4.6f,sign_fork()),OB(GPOST,28,6.3f,1.6f,8,gpost()),OB(GSTART,28,0,4,8,gbanner(0)),OB(GFINISH,28,0,4,8,gbanner(1)),
OB(PORTAL_A,5.5f,0,26,14.5f,portal(0x8aa060,0x6c8048,0xc89858)),OB(PORTAL_B,5.5f,0,26,14.5f,portal(0xc05830,0xa04424,0xe0a060)),
};
static const int N_OBJ=objs.size();
