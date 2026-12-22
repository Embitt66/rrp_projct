#pragma once
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <sstream>
#include "game.hpp"
#include <sodium.h>
#include <fstream>
#include <array>
using Bytes=array<unsigned char,32>;
inline int port=39183;
inline string hexOf(const void *p,size_t n){
    string h(2*n+1,0);
    sodium_bin2hex(h.data(),h.size(),(const unsigned char*)p,n);
    h.pop_back();return h;
}
inline string unhex(const string &h){
    if(h.size()%2)return {};
    string s(h.size()/2,0);
    if(sodium_hex2bin((unsigned char*)s.data(),s.size(),h.data(),h.size(),nullptr,nullptr,nullptr))return {};
    return s;
}
inline bool validName(const string &n){
    return !n.empty() && n.size()<=12 && n.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")==string::npos;
}
inline Bytes pub{},secret{};
inline bool loadPin(){
    string h;ifstream("server.pub")>>h;
    string b=unhex(h);
    if(b.size()!=32)return false;
    memcpy(pub.data(),b.data(),32);return true;
}
inline void nonblock(SOCKET s){
    u_long flag=1;
    if(ioctlsocket(s,FIONBIO,&flag))exit(2);
}
struct Stream {
    SOCKET s=INVALID_SOCKET;
    string in,out;
    string raw,wire,session;
    Bytes rx{},tx{};
    uint64_t sent=0,received=0,udpSeq=0;
    bool host=false,ready=false;
    void start(bool server){
        host=server;
        if(!host){
            Bytes pk,sk;
            crypto_kx_keypair(pk.data(),sk.data());
            if(crypto_kx_client_session_keys(rx.data(),tx.data(),pk.data(),sk.data(),pub.data()))exit(3);
            sodium_memzero(sk.data(),32);
            wire.assign((char*)pk.data(),32);
        }
    }
    string seal(const string &plain,uint64_t seq){
        string packet=session+string((char*)&seq,8);
        packet.resize(24+16+plain.size());
        auto p=(unsigned char*)packet.data();
        crypto_secretbox_easy(p+24,(const unsigned char*)plain.data(),plain.size(),p,tx.data());
        return hexOf(p,packet.size());
    }
    bool openPacket(const string &line,bool udp,string &plain){
        string pkt=unhex(line);
        if(pkt.size()<41 || pkt.compare(0,16,session))return false;
        uint64_t seq;memcpy(&seq,pkt.data()+16,8);
        if(udp ? (seq>>63)!=1 || seq<=udpSeq : seq!=received+1 || (seq>>63))return false;
        plain.resize(pkt.size()-40);
        auto p=(unsigned char*)pkt.data();
        if(crypto_secretbox_open_easy((unsigned char*)plain.data(),p+24,pkt.size()-24,p,rx.data()))return false;
        (udp?udpSeq:received)=seq;return true;
    }
    bool pump(){
        if(wire.size()+out.size()>65536)return false;
        if(ready && !out.empty()){
            wire+=seal(out,++sent)+"\n";
            out.clear();
        }
        if(!wire.empty()){
            int n=send(s,wire.data(),int(wire.size()),0);
            if(n>0)wire.erase(0,n);
            else if(WSAGetLastError()!=WSAEWOULDBLOCK)return false;
        }
        char buf[8192];
        int n=recv(s,buf,sizeof buf,0);
        if(n<0)return WSAGetLastError()==WSAEWOULDBLOCK;
        if(!n)return false;
        raw.append(buf,n);
        if(!ready){
            if(raw.size()<(host?32u:16u))return true;
            if(host){
                if(crypto_kx_server_session_keys(rx.data(),tx.data(),pub.data(),secret.data(),(unsigned char*)raw.data()))return false;
                session.resize(16);randombytes_buf(session.data(),16);
                wire=session;
            }else session=raw.substr(0,16);
            raw.erase(0,host?32:16);ready=true;
        }
        size_t pos;
        while((pos=raw.find('\n'))!=string::npos){
            string v;
            if(!openPacket(raw.substr(0,pos),false,v))return false;
            raw.erase(0,pos+1);
            in+=v;
        }
        return raw.size()<131072 && in.size()<65536;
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
