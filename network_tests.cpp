#include "accounts.hpp"
#include <iostream>
sockaddr_in addr{};
struct TestPeer:Stream {
    void join(string req){
        s=socket(AF_INET,SOCK_STREAM,0);
        if(connect(s,(sockaddr*)&addr,sizeof addr))exit(3);
        nonblock(s);start(false);out=req+"\n";
    }
    string expect(string prefix){
        auto end=GetTickCount64()+6000;
        string v;
        while(GetTickCount64()<end && pump()){
            while(line(v)){
                if(v.rfind(prefix,0)==0)return v;
                if(v.rfind("ERR",0)==0)cerr<<v<<endl;
            }
            Sleep(4);
        }
        cerr<<"Expected "<<prefix<<" last "<<v<<endl;exit(4);
    }
};
int main(int argc,char **argv){
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data)||sodium_init()<0||!loadPin())return 2;
    Profile awards;
    Game game;
    game.p[0].score=1000;game.p[0].crushed=1;game.burgers[0]=1;game.stuns[0]=1;
    for(int i=0;i<10;i++)awards.finish(game,0,true);
    if(awards.badges!=255)return 7;
    addr.sin_family=AF_INET;addr.sin_port=htons(39185);addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    TestPeer p[5];
    if(argc>1){
        p[0].join("LOGIN User0 incorrect");p[0].expect("ERR AUTH");Sleep(1100);
        p[0].out="LOGIN User0 test12345\n";p[0].expect("STATS 1 ");
        cout<<"Restart + password check OK\n";return 0;
    }
    for(int i=0;i<5;i++){
        string name="User"+to_string(i);
        p[i].join("REGISTER "+name+" test12345");
        p[i].expect("OK "+name);p[i].expect("LOBBY");
    }
    p[0].out="SAY Привет\n";p[0].expect("MSG ");
    if(p[4].expect("MSG ").find("Привет")==string::npos)return 5;
    for(int i=0;i<4;i++){
        p[i].out="JOIN "+to_string(i/2)+"\n";
        p[i].expect("CHANNEL 2");
    }
    p[4].out="WATCH 0\n";p[4].expect("GAME 0 -1 2");
    p[2].expect("GAME 1 0 2");
    SOCKET udp=socket(AF_INET,SOCK_DGRAM,0);
    string pkt=p[0].seal("KEY 2 10",(1ULL<<63)+1);
    for(int i=0;i<2;i++){
        sendto(udp,pkt.data(),pkt.size(),0,(sockaddr*)&addr,sizeof addr);
        Sleep(130);
    }
    p[0].out="SAY test\n";p[0].expect("MSG ");
    p[4].expect("MSG ");
    istringstream view(p[4].expect("GAME 0 -1 2"));
    string field;for(int i=0;i<7;i++)view>>field;
    Actor a;if(!(view>>a)||!a.x||a.pepper!=3)return 6;
    p[4].expect("GAME 0 -1 3");
    p[0].expect("STATS 1 ");
    p[2].expect("GAME 1 0 3");
    p[1].out="EXIT\n";p[1].expect("LOBBY 0 3");
    p[4].expect("LOBBY 0 3");
    p[1].out="BOT 0 3\n";p[1].expect("GAME 0 0 2 User1 CPU-HARD");
    cout<<"Two rooms + watcher + chat + UDP + result OK\n";
}
