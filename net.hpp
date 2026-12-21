#pragma once
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <sstream>
#include "game.hpp"
constexpr int port=39183;
inline void nonblock(SOCKET s){
    u_long flag=1;
    if(ioctlsocket(s,FIONBIO,&flag))exit(2);
}
struct Stream {
    SOCKET s=INVALID_SOCKET;
    string in,out;
    bool pump(){
        if(out.size()>65536)return false;
        if(!out.empty()){
            int n=send(s,out.data(),int(out.size()),0);
            if(n>0)out.erase(0,n);
            else if(WSAGetLastError()!=WSAEWOULDBLOCK)return false;
        }
        char buf[4096];
        int n=recv(s,buf,sizeof buf,0);
        if(n>0)in.append(buf,n);
        return (n>0 || (n<0 && WSAGetLastError()==WSAEWOULDBLOCK)) && in.size()<8192;
    }
    bool line(string &v){
        auto pos=in.find('\n');
        if(pos==string::npos)return false;
        v=in.substr(0,pos);
        in.erase(0,pos+1);
        return true;
    }
};
inline ostream& operator<<(ostream& o,const Actor &a){
    return o<<' '<<a.x<<' '<<a.y<<' '<<a.timer<<' '<<a.score<<' '<<a.pepper<<' '<<a.crushed;
}
inline istream& operator>>(istream& i,Actor &a){
    return i>>a.x>>a.y>>a.timer>>a.score>>a.pepper>>a.crushed;
}
