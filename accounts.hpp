#pragma once
#include "net.hpp"
#include <json.hpp>
#include <vector>
#include <stdexcept>
using Json=nlohmann::json;
struct Profile {
    string hash;
    int games=0,wins=0,best=0,burgers=0,crushed=0,stuns=0,badges=0;
    void finish(Game &g,int i,bool hard){
        auto &a=g.p[i];
        ++games;best=max(best,a.score);
        burgers+=g.burgers[i];crushed+=a.crushed;stuns+=g.stuns[i];
        if(a.score>g.p[1-i].score){
            ++wins;badges|=1;
            if(!g.hits[i])badges|=16;
            if(hard)badges|=128;
        }
        if(burgers>=10)badges|=2;
        if(crushed)badges|=4;
        if(stuns>=10)badges|=8;
        if(wins>=10)badges|=32;
        if(best>=1000)badges|=64;
    }
    string stats()const{
        ostringstream o;
        o<<"STATS "<<games<<" "<<wins<<" "<<best<<" "<<burgers<<" "<<crushed<<" "<<stuns<<" "<<badges<<"\n";
        return o.str();
    }
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Profile,hash,games,wins,best,burgers,crushed,stuns,badges)
};
inline string protect(string data,bool encrypt){
    DATA_BLOB src{DWORD(data.size()),(BYTE*)data.data()},dst{};
    BOOL ok=encrypt?CryptProtectData(&src,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&dst):
        CryptUnprotectData(&src,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&dst);
    if(!ok)throw runtime_error("DPAPI failure");
    string result((char*)dst.pbData,dst.cbData);
    SecureZeroMemory(dst.pbData,dst.cbData);LocalFree(dst.pbData);
    return result;
}
inline void atomicFile(string path,const string &data){
    string tmp=path+".tmp";
    ofstream f(tmp,ios::binary);
    f<<data;f.close();
    if(!f || !MoveFileExA(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw runtime_error("Cannot save "+path);
}
struct Database {
    map<string,Profile> users;
    vector<pair<int,string>> top;
    void save(){
        sort(top.rbegin(),top.rend());
        if(top.size()>5)top.resize(5);
        string body=protect(Json{{"users",users},{"top",top}}.dump(),true);
        atomicFile("users.json",Json{{"dpapi",hexOf(body.data(),body.size())}}.dump());
    }
    void load(){
        if(GetFileAttributesA("identity.bin")==INVALID_FILE_ATTRIBUTES){
            crypto_kx_keypair(pub.data(),secret.data());
            atomicFile("identity.bin",protect(string((char*)secret.data(),32),true));
        }else{
            ifstream f("identity.bin",ios::binary);
            string key=protect(string(istreambuf_iterator<char>(f),{}),false);
            if(key.size()!=32 || crypto_scalarmult_base(pub.data(),(unsigned char*)key.data()))throw runtime_error("Bad identity");
            memcpy(secret.data(),key.data(),32);
        }
        atomicFile("server.pub",hexOf(pub.data(),32));
        if(GetFileAttributesA("users.json")!=INVALID_FILE_ATTRIBUTES){
            auto j=Json::parse(ifstream("users.json"));
            auto db=Json::parse(protect(unhex(j.at("dpapi").get<string>()),false));
            db.at("users").get_to(users);db.at("top").get_to(top);
        }else{
            ifstream old("scores.txt");int score;string nick;
            while(old>>score>>nick && top.size()<5)if(validName(nick))top.emplace_back(score,nick);
            save();
        }
    }
    bool auth(string name,const string &pass,bool reg){
        if(!validName(name)||pass.size()<8||pass.size()>64)return false;
        if(reg){
            if(users.count(name))return false;
            char hash[crypto_pwhash_STRBYTES];
            if(crypto_pwhash_str_alg(hash,pass.data(),pass.size(),2,67108864,crypto_pwhash_ALG_ARGON2ID13))return false;
            users[name].hash=hash;save();return true;
        }
        return users.count(name) && !users.at(name).hash.empty() &&
            !crypto_pwhash_str_verify(users.at(name).hash.c_str(),pass.data(),pass.size());
    }
};
