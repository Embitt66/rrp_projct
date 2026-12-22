#include "accounts.hpp"
#include <deque>
#include <ctime>
#include <iostream>
#include <fstream>
#include <vector>
#include <list>
struct Peer:Stream {
    int room=-1,id=-1;
    string name;
    ULONGLONG retry=0,lastInput=0;
    unsigned epoch=0;
};
struct Room {
    Game g;
    string name[2]={"-","-"};
    int key[2]={};
    int tap[2]={};
    bool bot=false,started=false;
    deque<string> history;
    int state()const{return name[0]=="-"?0:name[1]=="-"?1:g.ticks?2:3;}
} rooms[4];
Database db;
auto &top=db.top;
bool demo=false;
deque<string> lobby;
void change(Peer &p,int r,int id){
    p.room=r;p.id=id;
    p.out+="CHANNEL "+to_string(++p.epoch)+"\n";
    for(auto &msg:r<0?lobby:rooms[r].history)p.out+=msg;
}
list<Peer> clients;
void leave(Peer &c){
    if(c.room>=0 && c.id>=0){
        int r=c.room;
        rooms[r]=Room{};
        for(auto &other:clients)if(other.room==r)change(other,-1,-1);
        return;
    }
    change(c,-1,-1);
}
void command(Peer &c,string line){
    istringstream in(line);
    string op;
    in>>op;
    if(c.name.empty()){
        string name,pass;in>>name>>pass;
        if(GetTickCount64()<c.retry){c.out+="ERR WAIT\n";return;}
        c.retry=GetTickCount64()+1000;
        for(auto &p:clients)if(!name.empty() && p.name==name){c.out+="ERR ONLINE\n";return;}
        if(demo && op=="DEMO" && validName(name))db.users.try_emplace(name);
        else if(demo || (op!="LOGIN" && op!="REGISTER") || !db.auth(name,pass,op=="REGISTER")){
            c.out+="ERR AUTH\n";return;
        }
        c.name=name;c.out+="OK "+name+"\n"+db.users.at(name).stats();
        change(c,-1,-1);return;
    }
    if(op=="SAY"){
        string text=line.size()>4?line.substr(4):"";
        if(text.empty()||text.size()>112||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),text.size(),nullptr,0)
           ||any_of(text.begin(),text.end(),[](unsigned char b){return b<32;})){c.out+="ERR TEXT\n";return;}
        time_t now=time(nullptr);
        char stamp[8];strftime(stamp,sizeof stamp,"%H:%M",localtime(&now));
        string msg="MSG "+string(stamp)+" "+c.name+" "+text+"\n";
        auto &hist=c.room<0?lobby:rooms[c.room].history;
        hist.push_back(msg);if(hist.size()>12)hist.pop_front();
        for(auto &p:clients)if(!p.name.empty() && p.room==c.room)p.out+=msg;
        return;
    }
    if(op=="EXIT"){leave(c);return;}
    if(c.room<0){
        int r;string name=c.name;
        if(!(in>>r)||r<0||r>=4){c.out+="ERR ROOM\n";return;}
        auto &m=rooms[r];
        int state=m.state();
        int level=2;
        if(op=="BOT"){
            string value;
            if(in>>value){
                if(value!="1" && value!="2" && value!="3"){c.out+="ERR LEVEL\n";return;}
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
        }else {c.out+="ERR BUSY\n";return;}
        if(m.state()==2 && c.id>=0 && (demo || port==39185))m.g.ticks=demo?450:24;
        change(c,r,c.id);
    }else c.out+="ERR STATE\n";
}
void inputPacket(string packet){
    for(auto &c:clients){
        if(c.id<0 || c.room<0 || rooms[c.room].state()!=2)continue;
        string plain;
        if(!c.openPacket(packet,true,plain))continue;
        istringstream in(plain);
        string op;int k;unsigned epoch;
        if(!(in>>op>>epoch>>k)||op!="KEY"||epoch!=c.epoch||k<0||k>12||(k&7)>4)return;
        auto &m=rooms[c.room];
        if(demo && k)for(auto &other:rooms)if(other.state()==2)other.started=true;
        m.key[c.id]=(m.key[c.id]&8)|k;
        if(k&7)m.tap[c.id]=k&7;
        c.lastInput=GetTickCount64();
        return;
    }
}
void tick(){
    for(auto &c:clients)if(c.id>=0 && GetTickCount64()-c.lastInput>350)rooms[c.room].key[c.id]=0;
    for(auto &m:rooms)if(m.state()==2){
        if(demo && !m.started)continue;
        m.g.step(m.key[0]|m.tap[0],m.key[1]|m.tap[1],m.bot);
        m.tap[0]=m.tap[1]=0;
        for(int &k:m.key)k&=7;
        if(!m.g.ticks){
            for(int i=0;i<(m.bot?1:2);i++){
                top.emplace_back(m.g.p[i].score,m.name[i]);
                auto &u=db.users.at(m.name[i]);
                u.finish(m.g,i,m.bot && m.g.difficulty==3);
                for(auto &p:clients)if(p.name==m.name[i])p.out+=u.stats();
            }
            db.save();
        }
    }
    for(auto &c:clients){
        if(c.name.empty())continue;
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

        }
        c.out+=o.str()+"\n";
    }
}
int main(int argc,char **argv){
    if(sodium_init()<0)return 1;
    demo=argc>2 && string(argv[2])=="--demo";
    if(demo){
        port=39184;
        CreateDirectoryA("demo-data",nullptr);
        if(!SetCurrentDirectoryA("demo-data"))return 1;
    }
    if(argc>2 && string(argv[2])=="--test")port=39185;
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return 1;
    SOCKET s=socket(AF_INET,SOCK_STREAM,0);
    SOCKET udp=socket(AF_INET,SOCK_DGRAM,0);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;addr.sin_port=htons(port);
    if(inet_pton(AF_INET,port==39183 && argc>1?argv[1]:"127.0.0.1",&addr.sin_addr)!=1 ||
       bind(s,(sockaddr*)&addr,sizeof addr)||listen(s,16)||bind(udp,(sockaddr*)&addr,sizeof addr)){
        cerr<<"Cannot listen on port "<<port<<"\n";return 1;
    }
    nonblock(s);nonblock(udp);
    db.load();
    if(demo && db.top.empty()){
        for(string name:{"Ada","Max","Eve","Leo"}){
            Game match;
            match.difficulty=1+db.top.size()%3;
            while(match.ticks)match.step(0,0,true);
            db.users[name].finish(match,1,false);
            db.top.emplace_back(match.p[1].score,name);
        }
        db.save();
    }
    cout<<"Stack Shift TCP + UDP "<<port<<endl;
    auto next=GetTickCount64();
    bool hadClients=false;
    for(;;){
        if(!clients.empty())hadClients=true;
        if(demo && hadClients && clients.empty())return 0;
        SOCKET a=accept(s,nullptr,nullptr);
        if(a!=INVALID_SOCKET){
            if(clients.size()>=32)closesocket(a);
            else {nonblock(a);clients.emplace_back();clients.back().s=a;clients.back().start(true);}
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
        for(int i=0;i<64;i++){
            char buffer[256];
            int n=recvfrom(udp,buffer,sizeof buffer,0,nullptr,nullptr);
            if(n<=0)break;
            inputPacket(string(buffer,n));
        }
        if(GetTickCount64()>=next){tick();next=GetTickCount64()+100;}
        Sleep(3);
    }
}
