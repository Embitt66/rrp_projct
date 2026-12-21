#include "game.hpp"
#include <iostream>
#define CHECK(x) if(!(x)){std::cerr<<"Failed line "<<__LINE__;return 1;}
int main(){
    Game g;
    g.enemy[0]={3,1,20};
    for(int i=0;i<5;i++)g.step(2,0,false);
    CHECK(g.layer[0].y==1 && g.layer[2].y==3 && g.p[0].score==165)
    CHECK(g.p[0].crushed==1)
    g.enemy[0]={5,0};
    g.step(8,0,false);
    CHECK(g.enemy[0].timer==35 && g.p[0].pepper==3)
    g.p[0].pepper=0;g.enemy[0].timer=0;
    g.step(8,0,false);
    CHECK(g.p[0].score==115 && g.p[0].timer>0)
    Game solo;
    while(solo.ticks)solo.step(0,0,true);
    CHECK(solo.p[1].score>0)
    Game finish;
    for(auto &l:finish.layer)l.y=5;
    finish.layer[0]={4,30};finish.p[0]={1,4};
    finish.step(0,0,false);
    CHECK(!finish.ticks && finish.p[0].score==100)
}
