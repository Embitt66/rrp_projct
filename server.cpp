#include "net.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <list>
struct Peer:Stream {
    int room=-1,id=-1;
    string name;
};
struct Room {
    Game g;
    string name[2]={"-","-"};
    int key[2]={};
    int tap[2]={};
    bool bot=false;
    string chat="-";
    int state()const{return name[0]=="-"?0:name[1]=="-"?1:g.ticks?2:3;}
} rooms[4];
vector<pair<int,string>> top;
list<Peer> clients;
void leave(Peer &c){
    if(c.room>=0 && c.id>=0){
        int r=c.room;
        rooms[r]=Room{};
        for(auto &other:clients)if(other.room==r)other.room=other.id=-1;
    }
    c.room=c.id=-1;
}
void command(Peer &c,string line){
    istringstream in(line);
    string op;
    in>>op;
    if(op=="EXIT"){leave(c);return;}
    if(c.room<0){
        int r;string name;
        if(!(in>>r>>name)||r<0||r>=4||name.size()>12||
           name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=string::npos)return;
        auto &m=rooms[r];
        int state=m.state();
        int level=2;
        if(op=="BOT"){
            string value;
            if(in>>value){
                if(value!="1" && value!="2" && value!="3")return;
                level=value[0]-'0';
            }
        }
        if(op=="WATCH" && state)c.id=-1;
        else if((op=="JOIN" && state<2)||(op=="BOT" && !state)){
            c.id=state;
            m.name[c.id]=name;
            if(op=="BOT"){
                m.bot=true;m.g.difficulty=level;
                m.name[1]=level==1?"CPU-EASY":level==2?"CPU-NORMAL":"CPU-HARD";
            }
        }else return;
        c.name=name;c.room=r;
    }else{
        auto &m=rooms[c.room];
        int k;
        if(op=="KEY" && c.id>=0 && m.state()==2 && in>>k && k>=0 && k<=12 && (k&7)<=4)
        {
            if(k&8)m.key[c.id]|=8;
            if(k!=8)m.key[c.id]=(m.key[c.id]&8)|(k&7);
            if(k&7)m.tap[c.id]=k&7;
        }
        if(op=="SAY" && line.size()>4 && line.size()<=60 &&
           all_of(line.begin(),line.end(),[](unsigned char b){return b>=32 && b<=126;}))
            m.chat=c.name+"> "+line.substr(4);
    }
}
void tick(){
    for(auto &m:rooms)if(m.state()==2){
        m.g.step(m.key[0]|m.tap[0],m.key[1]|m.tap[1],m.bot);
        m.tap[0]=m.tap[1]=0;
        for(int &k:m.key)k&=7;
        if(!m.g.ticks){
            for(int i=0;i<(m.bot?1:2);i++)top.emplace_back(m.g.p[i].score,m.name[i]);
            sort(top.rbegin(),top.rend());
            if(top.size()>5)top.resize(5);
            ofstream f("scores.txt");
            for(auto &v:top)f<<v.first<<" "<<v.second<<"\n";
            if(!f)cerr<<"Score write failed\n";
        }
    }
    for(auto &c:clients){
        ostringstream o;
        if(c.room<0){
            o<<"LOBBY";
            for(auto &m:rooms)o<<" "<<m.state();
            for(auto &v:top)o<<" "<<v.second<<" "<<v.first;
        }else{
            auto &m=rooms[c.room];
            o<<"GAME "<<c.room<<" "<<c.id<<" "<<m.state()<<" "<<m.name[0]<<" "<<m.name[1]<<" "<<m.g.ticks;
            for(auto a:m.g.p)o<<a;
            for(auto a:m.g.enemy)o<<a;
            for(auto l:m.g.layer)o<<" "<<l.y<<" "<<l.mask;
            o<<" "<<m.chat;
        }
        c.out+=o.str()+"\n";
    }
}
int main(int argc,char **argv){
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return 1;
    SOCKET s=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;addr.sin_port=htons(port);
    if(inet_pton(AF_INET,argc>1?argv[1]:"127.0.0.1",&addr.sin_addr)!=1 ||
       bind(s,(sockaddr*)&addr,sizeof addr)||listen(s,16)){
        cerr<<"Cannot listen on port "<<port<<"\n";return 1;
    }
    nonblock(s);
    ifstream f("scores.txt");
    int score;string name;
    while(top.size()<5 && f>>score>>name)top.emplace_back(score,name);
    f.close();
    cout<<"Stack Shift TCP "<<port<<endl;
    auto next=GetTickCount64();
    for(;;){
        SOCKET a=accept(s,nullptr,nullptr);
        if(a!=INVALID_SOCKET){
            if(clients.size()>=32)closesocket(a);
            else {nonblock(a);clients.emplace_back();clients.back().s=a;}
        }
        for(auto it=clients.begin();it!=clients.end();){
            if(!it->pump()){
                leave(*it);closesocket(it->s);it=clients.erase(it);
            }else{
                string line;
                while(it->line(line))command(*it,line);
                ++it;
            }
        }
        if(GetTickCount64()>=next){tick();next=GetTickCount64()+100;}
        Sleep(3);
    }
}
