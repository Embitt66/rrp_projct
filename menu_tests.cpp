#include "client.cpp"
#define CHECK(x) if(!(x))return __LINE__
int main(){
    activate(hit(15,102));
    CHECK(selected==2);
    activate(hit(170,170));
    CHECK(level==3);
    activate(hit(100,190));
    CHECK(linkToServer.out=="BOT 2 Pilot 3\n");
    statuses[2]=2;
    CHECK(hit(100,190)==-1 && hit(20,190)==-1 && hit(180,190)==Watch);
    room=2;state=1;
    CHECK(hit(100,110)==Back);
    state=2;
    CHECK(hit(100,110)==-1);
    for(int i=1;i<=3;i++){
        Game round;
        round.difficulty=i;
        for(int t=0;t<3;t++)round.step(0,0,true);
        CHECK(round.p[1].x==20-3/(4-i));
        while(round.ticks)round.step(0,0,true);
        CHECK(round.p[1].score>0);
    }
}
