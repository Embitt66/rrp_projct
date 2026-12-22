#include "net.hpp"
#include <vector>
Stream linkToServer;
Game g;
int room=-1,id=-1,state=0,statuses[4]={},selected=0;
string names[2],chat,entry,nick="Pilot";
bool typing=false,logged=false,profile=false,passwordField=false;
string password,errorText,autoJoin;
wstring draft;
vector<string> chatLog;
int stats[7]={};
SOCKET udp=INVALID_SOCKET;
unsigned epoch=0;
int held=0,scrollBack=0;
ULONGLONG repeatAt=0;
string utf8(const wstring &w){
    string s(w.size()*4,0);
    s.resize(WideCharToMultiByte(CP_UTF8,0,w.data(),w.size(),s.data(),s.size(),nullptr,nullptr));
    return s;
}
void login(bool reg){
    if(!validName(nick)||password.size()<8){errorText="CHECK NAME AND PASSWORD";return;}
    linkToServer.out+=string(reg?"REGISTER ":"LOGIN ")+nick+" "+password+"\n";
    sodium_memzero(password.data(),password.size());password.clear();
    errorText="PLEASE WAIT";
}
vector<string> scores;
void parse(string line){
    istringstream in(line);
    string op;
    in>>op;
    if(op=="ERR"){in>>errorText;autoJoin.clear();return;}
    if(op=="OK"){in>>nick;logged=true;errorText.clear();linkToServer.out+=autoJoin;autoJoin.clear();return;}
    if(op=="CHANNEL"){in>>epoch;errorText.clear();held=0;chatLog.clear();typing=profile=false;draft.clear();scrollBack=0;return;}
    if(op=="STATS"){for(int &v:stats)in>>v;return;}
    if(op=="MSG"){chatLog.push_back(line.substr(4));if(chatLog.size()>12)chatLog.erase(chatLog.begin());return;}
    if(op=="LOBBY"){
        room=-1;
        for(auto &s:statuses)in>>s;
        scores.clear();
        string n,v;
        while(in>>n>>v)scores.push_back(n+"    "+v);
    }else if(op=="GAME"){
        in>>room>>id>>state>>names[0]>>names[1]>>g.ticks;
        for(auto &a:g.p)in>>a;
        for(auto &a:g.enemy)in>>a;
        for(auto &l:g.layer)in>>l.y>>l.mask;
        getline(in,chat);
    }
}
#include "arcade.hpp"
int level=2,hover=-1;
enum Action { Easy=4,Normal,Hard,Join,Bot,Watch,Back };
struct Button {int x,y,w,h;};
constexpr Button buttons[]={
    {4,67,108,14},{4,82,108,14},{4,97,108,14},{4,112,108,14},
    {5,164,74,17},{83,164,74,17},{161,164,74,17},
    {5,186,74,19},{83,186,74,19},{161,186,74,19},{45,105,150,17}
};
bool enabled(int a){
    if(room>=0)return a==Back && state!=2;
    if(a==Back)return false;
    if(a==Join)return statuses[selected]<2;
    if(a==Bot)return statuses[selected]==0;
    if(a==Watch)return statuses[selected]!=0;
    return a>=0 && a<Join;
}
int hit(int x,int y){
    for(int i=0;i<=Back;i++){
        auto b=buttons[i];
        if(enabled(i) && x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h)return i;
    }
    return -1;
}
void activate(int a){
    if(!enabled(a))return;
    errorText.clear();
    if(a<4)selected=a;
    else if(a<=Hard)level=a-Easy+1;
    else if(a==Back)linkToServer.out+="EXIT\n";
    else linkToServer.out+=string(a==Bot?"BOT ":a==Watch?"WATCH ":"JOIN ")+
        to_string(selected)+(a==Bot?" "+to_string(level):"")+"\n";
}
void button(int a,string text,bool chosen=false){
    auto b=buttons[a];
    Color c=!enabled(a)?RGB(95,95,115):chosen?yellow:hover==a?cyan:white;
    box(b.x,b.y,b.w,b.h,c);
    box(b.x+1,b.y+1,b.w-2,b.h-2,hover==a && enabled(a)?RGB(0,0,120):0);
    label(b.x+(b.w-int(text.size())*6)/2,b.y+(b.h-7)/2,text,c);
}
int X(int i){
    static const int pos[]={12,31,38,45,52,59,68,80,103,110,117,124,131,140,152,175,182,189,196,203,224};
    return pos[i];
}
int Y(int j){return 39+34*j;}
void chatLine(int y,string s){
    wstring w(s.size(),0);
    w.resize(MultiByteToWideChar(CP_UTF8,0,s.data(),s.size(),w.data(),w.size()));
    auto font=CreateFontW(-10,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
    auto old=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,white);
    RECT r{4,y,237,y+19};
    DrawTextW(dc,w.c_str(),int(w.size()),&r,DT_NOPREFIX|DT_WORDBREAK|DT_END_ELLIPSIS);
    SelectObject(dc,old);DeleteObject(font);
}
void draw(){
    box(0,0,240,240,0);
    if(!logged){
        centered(20,"STACK SHIFT",red,2);
        centered(53,"ACCOUNT",cyan);
        label(22,78,"NAME   "+nick+(!passwordField?"_":""),passwordField?white:yellow);
        label(22,102,"PASS   "+string(min(size_t(23),password.size()),'*')+(passwordField?"_":""),passwordField?yellow:white);
        box(18,127,94,22,blue);box(128,127,94,22,blue);
        label(50,134,"LOGIN");label(151,134,"REGISTER");
        centered(163,"TAB FIELD    ENTER LOGIN",cyan);
        centered(179,"NAME 1-12    PASSWORD 8-64",white);
        centered(192,"ENGLISH LETTERS AND DIGITS",white);
        centered(214,errorText,red);return;
    }
    if(profile){
        centered(10,"MY STATS",yellow,2);
        centered(35,nick,cyan);
        centered(49,"GAMES "+to_string(stats[0])+"   WINS "+to_string(stats[1])+"   BEST "+to_string(stats[2]),white);
        string titles[]={"FIRST VICTORY","MASTER CHEF","CRUSHER","PEPPER MASTER","SURVIVOR","CHAMPION","RECORD BREAKER","BOT DESTROYER"};
        for(int i=0;i<8;i++){
            bool done=stats[6]&(1<<i);
            label(24,70+16*i,(done?"*  ":"-  ")+titles[i],done?green:white);
        }
        centered(204,"BURGERS "+to_string(stats[3])+"  CRUSH "+to_string(stats[4])+"  STUN "+to_string(stats[5]),cyan);
        centered(225,"ESC BACK",yellow);return;
    }
    if(typing){
        centered(5,room<0?"LOBBY CHAT":"ROOM CHAT",cyan);
        int y=19;
        int last=int(chatLog.size())-scrollBack;
        for(int i=max(0,last-8);i<last;i++){chatLine(y,chatLog[i]);y+=22;}
        centered(192,"PGUP PGDN HISTORY",cyan);
        box(3,201,234,1,blue);
        chatLine(204,"> "+utf8(draft)+"_");
        centered(228,"ENTER SEND    ESC BACK",yellow);return;
    }
    if(room<0){
        sprite(28,14,0);sprite(196,14,2);
        centered(15,"STACK SHIFT",red,2);
        centered(35,"1UP "+nick,white);
        const char* title[]={"OPEN","WAITING","LIVE","FINISHED"};
        label(14,55,"ROOM",cyan);label(133,55,"HI-SCORE",red);
        for(int i=0;i<4;i++){
            button(i,to_string(i+1)+"  "+title[statuses[i]],i==selected);
        }
        int y=71;
        if(scores.empty())label(133,y,"000000",white);
        for(auto s:scores){
            auto pos=s.find(' ');
            label(121,y,s.substr(0,min(pos,size_t(10))),white);
            label(189,y,s.substr(pos+4),yellow);
            y+=12;
        }
        box(7,140,226,2,blue);
        for(int i=0;i<4;i++)food(20+56*i,135,i);
        centered(151,"CPU DIFFICULTY",green);
        button(Easy,"EASY",level==1);
        button(Normal,"NORMAL",level==2);
        button(Hard,"HARD",level==3);
        button(Join,"ENTER JOIN");
        button(Bot,"B VS CPU");
        button(Watch,"V WATCH");
        centered(212,errorText.empty()?"1-4 ROOM    LEFT/RIGHT LEVEL":errorText,cyan);
        centered(226,"T CHAT     A ACHIEVEMENTS",white);
        return;
    }
    label(10,1,"1UP",red);label(63,1,"HI-SCORE",red);
    label(137,1,"2UP",red);label(194,1,"PEPPER",green);
    int hi=scores.empty()?0:atoi(scores.front().substr(scores.front().find(' ')).c_str());
    label(10,10,to_string(g.p[0].score));
    label(63,10,to_string(max({hi,g.p[0].score,g.p[1].score})));
    label(137,10,to_string(g.p[1].score));
    label(202,10,to_string(g.p[0].pepper),white);
    label(217,10,to_string(g.p[1].pepper),cyan);
    for(int i:{0,7,14,20}){
        int x=X(i);
        for(int y=Y(0)+2;y<Y(4);y+=2)box(x-5,y,10,1,white);
    }
    for(int j=0;j<5;j++){
        box(4,Y(j),228,2,blue);
        for(int i:{0,7,14,20})box(X(i)-8,Y(j),16,2,cyan);
    }
    for(int x:{45,117,189}){
        box(x-17,204,34,1,white);
        box(x-18,202,1,2,white);box(x+17,202,1,2,white);
    }
    for(int i=0;i<9;i++){
        auto l=g.layer[i];
        food(X(center(i))-16,l.y==5?183+i%3*7:Y(l.y)-5,i==4?3:i%3,l.mask);
    }
    for(int i=3;i>=0;i--){
        auto a=i<2?g.p[i]:g.enemy[i-2];
        int dx=i<2 && !distanceTo(g.p[0],g.p[1])?(i?5:-5):0;
        sprite(clamp(X(a.x)-8+dx,0,224),Y(a.y)-16,i,a.timer && (i>=2 || g.ticks%2),a.x>10);
    }
    if(port==39184 && state==2 && g.ticks==450){box(34,91,172,18,0);centered(96,"MOVE TO START BOTH GAMES",yellow);}
    if(state!=2){
        box(32,86,176,39,0);
        centered(93,state==1?"WAITING FOR PLAYER 2":g.p[0].score==g.p[1].score?"DRAW":names[g.p[1].score>g.p[0].score]+" WINS!",yellow);
        button(Back,"ESC RETURN TO LOBBY");
    }
    label(3,209,(id==0?">":" ")+names[0]+(g.p[0].crushed?"*":""),white);
    centered(209,to_string((g.ticks+9)/10)+" S",yellow);
    label(153,209,(id==1?">":" ")+names[1]+(g.p[1].crushed?"*":""),cyan);
    if(chatLog.empty())centered(223,"T CHAT    A STATS    ESC LOBBY",green);
    else chatLine(220,chatLog.back());
}
void key(int k){
    if(k!=8)held=k;
    if(id<0 || room<0 || state!=2 || !linkToServer.ready)return;
    string msg="KEY "+to_string(epoch)+" "+to_string(held|(k&8));
    string pkt=linkToServer.seal(msg,(1ULL<<63)|++linkToServer.udpSeq);
    send(udp,pkt.data(),int(pkt.size()),0);
    repeatAt=GetTickCount64()+90;
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_MOUSELEAVE:hover=-1;return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:{
        RECT area{};
        GetClientRect(h,&area);
        if(!area.right || !area.bottom)return 0;
        int x=LOWORD(l)*240/area.right,y=HIWORD(l)*240/area.bottom;
        if(!logged || typing || profile || (room<0 && y>=222)){
            if(m==WM_LBUTTONDOWN){
                if(!logged){
                    if(y>=70 && y<118)passwordField=y>=94;
                    if(y>=127 && y<149 && ((x>=18 && x<112)||(x>=128 && x<222)))login(x>=128);
                }else if(typing || profile){if(y>=220)typing=profile=false;}
                else if(x<100){typing=true;draft.clear();scrollBack=0;}else profile=true;
            }
            return 0;
        }
        hover=hit(LOWORD(l)*240/area.right,HIWORD(l)*240/area.bottom);
        TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,h,0};
        TrackMouseEvent(&track);
        SetCursor(LoadCursor(nullptr,hover>=0?IDC_HAND:IDC_ARROW));
        if(m==WM_LBUTTONDOWN)activate(hover);
        InvalidateRect(h,nullptr,FALSE);
        return 0;
    }
    case WM_TIMER:{
        if(!linkToServer.pump()){
            KillTimer(h,1);MessageBoxA(h,"Disconnected","Stack Shift",0);DestroyWindow(h);return 0;
        }
        string line;
        while(linkToServer.line(line))parse(line);
        static string previous;
        string caption="Stack Shift";
        if(logged)caption+=(port==39184?" DEMO ":" ")+nick+
            (room<0?" - Lobby":" - Room "+to_string(room+1)+(id<0?" WATCH":state==3?" FINAL":state==1?" WAIT":" PLAY"));
        if(previous!=caption){SetWindowTextA(h,caption.c_str());previous=caption;}
        if(held && GetTickCount64()>=repeatAt)key(held);
        InvalidateRect(h,nullptr,FALSE);return 0;
    }
    case WM_CHAR:
        if(!logged){
            string &field=passwordField?password:nick;
            if(w==9)passwordField=!passwordField;
            else if(w==13){if(passwordField)login(false);else passwordField=true;}
            else if(w==8 && !field.empty())field.pop_back();
            else if(w>=33 && w<=126 && field.size()<(passwordField?64:12))field+=char(w);
        }else if(typing){
            if(w==13){
                if(!draft.empty())linkToServer.out+="SAY "+utf8(draft)+"\n";
                draft.clear();scrollBack=0;typing=false;
            }else if(w==8 && !draft.empty())draft.pop_back();
            else if(w>=32 && draft.size()<56 && utf8(draft+wchar_t(w)).size()<=112)draft+=wchar_t(w);
        }else if(!profile && (w=='t'||w=='T'||w==L'е'||w==L'Е')){typing=true;draft.clear();scrollBack=0;key(0);}
        else if(w=='a'||w=='A'||w==L'ф'||w==L'Ф'){profile=!profile;key(0);}
        return 0;
    case WM_KILLFOCUS:key(0);return 0;
    case WM_KEYUP:
        if(w>=VK_LEFT && w<=VK_DOWN)key(0);
        return 0;
    case WM_KEYDOWN:
        if(!logged)return 0;
        if(typing && w==VK_PRIOR)scrollBack=max(0,int(chatLog.size())-8);
        if(typing && w==VK_NEXT)scrollBack=0;
        if(typing || profile){if(w==VK_ESCAPE)typing=profile=false;return 0;}
        if(room<0){
            if(w>='1' && w<='4')activate(int(w-'1'));
            if(w==VK_LEFT)level=max(1,level-1);
            if(w==VK_RIGHT)level=min(3,level+1);
            if(w==VK_RETURN || w=='B'||w=='V')activate(w=='B'?Bot:w=='V'?Watch:Join);
        }else if(w==VK_ESCAPE)linkToServer.out+="EXIT\n";
        else if(w==VK_SPACE && !(l&(1LL<<30)))key(8);
        else if(w>=VK_LEFT && w<=VK_DOWN){
            int keys[]={1,3,2,4};key(keys[w-VK_LEFT]);
        }
        return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps;
        auto screen=BeginPaint(h,&ps);
        dc=CreateCompatibleDC(screen);
        auto bmp=CreateCompatibleBitmap(screen,240,240);
        auto old=SelectObject(dc,bmp);
        RECT area{};
        GetClientRect(h,&area);
        draw();
        SetStretchBltMode(screen,COLORONCOLOR);
        StretchBlt(screen,0,0,area.right,area.bottom,dc,0,0,240,240,SRCCOPY);
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(h,&ps);return 0;
    }
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int){
    istringstream input(args);
    string ip="127.0.0.1";
    nick.clear();
    string mode;
    input>>ip>>nick>>mode;
    if(mode=="demo"){
        port=39184;
        if(!SetCurrentDirectoryA("demo-data"))return 1;
        string action,r;input>>action>>r;
        linkToServer.out="DEMO "+nick+"\n";
        if(!action.empty())autoJoin=action+" "+r+"\n";
    }
    if(sodium_init()<0 || !loadPin()){
        MessageBoxA(nullptr,"Start the server first and check server.pub in the working directory.","Stack Shift",0);return 1;
    }
    if(nick.size()>12||nick.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=string::npos){
        MessageBoxA(nullptr,"Name: 1-12 letters A-Z, digits or underscore","Stack Shift",0);return 1;
    }
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return 1;
    auto s=linkToServer.s=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;addr.sin_port=htons(port);
    if(inet_pton(AF_INET,ip.c_str(),&addr.sin_addr)!=1 || connect(s,(sockaddr*)&addr,sizeof addr)){
        MessageBoxA(nullptr,"Cannot connect. Start server first.","Stack Shift",0);return 1;
    }
    udp=socket(AF_INET,SOCK_DGRAM,0);
    if(connect(udp,(sockaddr*)&addr,sizeof addr))return 1;
    nonblock(udp);nonblock(s);linkToServer.start(false);
    WNDCLASSW wc{};
    wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=L"StackShift";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    RegisterClassW(&wc);
    RECT work{};
    SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);
    int scale=clamp(int(work.bottom-work.top-50)/240,1,4);
    int slot=nick=="Ada"?0:nick=="Max"?1:nick=="Eve"?2:nick=="Leo"?3:4;
    int x=CW_USEDEFAULT,y=CW_USEDEFAULT;
    if(mode=="demo"){
        int width=(work.right-work.left)/3,height=(work.bottom-work.top)/2;
        scale=max(1,min((width-20)/240,(height-45)/240));
        x=work.left+slot/2*width;y=work.top+slot%2*height;
    }
    RECT r{0,0,240*scale,240*scale};
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    AdjustWindowRect(&r,style,FALSE);
    wstring title=L"Stack Shift";
    if(mode=="demo")title+=L" DEMO - "+wstring(nick.begin(),nick.end());
    auto h=CreateWindowW(wc.lpszClassName,title.c_str(),style|WS_VISIBLE,x,y,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!h)return 1;
    SetTimer(h,1,25,nullptr);
    MSG msg;
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    closesocket(udp);closesocket(s);WSACleanup();return 0;
}
