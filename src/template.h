#pragma once
#ifdef NEWSC
#include "n4.h"
static vector<Scene> baseScenes(){return vector<Scene>{SET1,SET2,SET3,SET4};}
#else
#include "scenes.h"
static vector<Scene> baseScenes(){return vector<Scene>(EARLY,EARLY+sizeof(EARLY)/sizeof(EARLY[0]));}
#endif

// Copy this function and register the copy in customScenes() to create another shot.
// Coordinates: y is up, the floor is y = 0, and figures are about 1.8 units tall.
DR(d_starter){
 float t=S.t;
 Ctx c=S.at(0,.8f);
 Fig F=fig(0,2,{0,0,0},0,1,.6f);
 who(o,F,t,0,t*1.4f,th,nth,1,1,.25f);
 grnd(o,S,ss(0,.8f,t)*5.f,8000,th,nth);
 wr(o,S,ss(.3f,1.5f,t),16,th,nth);
 fall(o,c,9900000,180,th,nth,LO,HI,-.25f,.035f,.009f,TEA,GOL,.2f);
 dust(o,c,9910000,200,th,nth,VIO,GOL,.6f);
}

static vector<Scene> customScenes(){
 vector<Scene> c;
#ifdef NEWSC
 c.push_back(SC1(starter,5,MT,K(-.18f,3.6f,1.4f,1.1f,1.05f),K(.18f,3.1f,1.4f,1.1f,1.05f)));
 // Register additional functions here, inside #ifdef NEWSC.
#endif
 return c;
}

static vector<Scene> allScenes(){
 vector<Scene> s=customScenes();
 for(auto&e:baseScenes())s.push_back(e);
 return s;
}
