#pragma once
#include <algorithm>
#include <string>
#include <cstdlib>
using namespace std;

struct Actor {
    int x=0,y=0, timer=0, score=0, pepper=4, crushed=0;
};
struct Layer { int y=0, mask=0; };
inline int center(int i){return 3+7*(i/3);}
inline int distanceTo(Actor a,Actor b){return abs(a.x-b.x)+4*abs(a.y-b.y);}
inline void moveOne(Actor &a,int key){
    if(key==1 && a.x>0) --a.x;
    if(key==2 && a.x<20) ++a.x;
    if(a.x%7==0 || a.x==20){
        if(key==3 && a.y>0) --a.y;
        if(key==4 && a.y<4) ++a.y;
    }
}
inline int chase(Actor a,Actor b){
    int goal=b.x;
    if(a.y!=b.y){
        int cost=100;
        for(int x:{0,7,14,20}){
            int d=abs(x-a.x)+abs(x-b.x);
            if(d<cost){cost=d;goal=x;}
        }
        if(a.x==goal)return a.y>b.y?3:4;
    }
    return goal==a.x?0:(goal<a.x?1:2);
}
struct Game {
    Actor p[2]={{0,0},{20,0}}, enemy[2]={{7,3},{14,4}};
    Layer layer[9];
    int ticks=1200;
    Game(){for(int i=0;i<9;i++)layer[i].y=i%3;}
    int burgers[2]={},hits[2]={},stuns[2]={};
    int difficulty=2;
    int botKey(){
        int best=1000,key=0;
        for(int i=0;i<9;i++)if(layer[i].y<5)
            for(int j=0;j<5;j++)if(!(layer[i].mask&(1<<j))){
                Actor target{center(i)-2+j,layer[i].y};
                int d=distanceTo(p[1],target);
                if(difficulty==3){
                    // Account for the detour to a ladder and prefer nearly finished layers.
                    if(target.y!=p[1].y){
                        int walk=100;
                        for(int x:{0,7,14,20})
                            walk=min(walk,abs(p[1].x-x)+abs(target.x-x));
                        d=walk+abs(target.y-p[1].y);
                    }
                    for(int bits=layer[i].mask;bits;bits&=bits-1)--d;
                }
                if(d<best){best=d;key=chase(p[1],target);}
            }
        return key;
    }
    void drop(int i,Actor &a){
        auto &l=layer[i];
        ++l.y;
        l.mask=0;
        if(i%3==0 && l.y==5)++burgers[&a==&p[1]];
        a.score+=l.y==5?100:30;
        for(auto &e:enemy)if(e.y==l.y && abs(e.x-center(i))<=2){
            a.score+=75;
            ++a.crushed;
            e={10,0,25};
        }
        if(i%3<2 && l.y<5 && layer[i+1].y==l.y)drop(i+1,a);
    }
    void step(int k0,int k1,bool bot){
        if(!ticks)return;
        --ticks;
        if(bot){
            k1=0;
            if(difficulty==1 ? ticks%5==0 || ticks%5==2 : difficulty==3 || ticks%2==0){
                k1=botKey();
                for(auto e:enemy)if(difficulty>1 && !e.timer &&
                    distanceTo(p[1],e)<=(difficulty==3?3:1))k1|=8;
            }
        }
        for(auto &e:enemy)if(e.timer)--e.timer;
        for(int n=0;n<2;n++){
            int id=(ticks+n)%2;
            auto &a=p[id];
            int k=id?k1:k0;
            if(a.timer)--a.timer;
            if((k&8)&&a.pepper){
                --a.pepper;
                for(auto &e:enemy)if(distanceTo(a,e)<=4){if(!e.timer)++stuns[id];e.timer=35;}
            }
            moveOne(a,k&7);
            for(int i=0;i<9;i++){
                auto &l=layer[i];
                int bit=a.x-center(i)+2;
                if(l.y==a.y && bit>=0 && bit<5){
                    l.mask|=1<<bit;
                    if(l.mask==31)drop(i,a);
                }
            }
        }
        for(int j=0;j<2;j++){
            auto &e=enemy[j];
            if(e.timer)continue;
            for(int phase=0;phase<2;phase++){
                if(phase && ticks%3==0)moveOne(e,chase(e,p[j]));
                for(int id=0;id<2;id++){
                    auto &a=p[id];
                    if(!a.timer && !distanceTo(a,e)){
                        ++hits[id];
                        a.score=max(0,a.score-50);
                        a.x=id?20:0;a.y=0;a.timer=25;
                    }
                }
            }
        }
        if(layer[0].y==5 && layer[3].y==5 && layer[6].y==5)ticks=0;
    }
};
