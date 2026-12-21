#include "net.hpp"
#include <vector>
Stream linkToServer;
Game g;
int room=-1,id=-1,state=0,statuses[4]={},selected=0;
string names[2],chat,entry,nick="Pilot";
bool typing=false;
vector<string> scores;
void parse(string line){
    istringstream in(line);
    string op;
    in>>op;
    if(op=="LOBBY"){
        room=-1;typing=false;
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
using Color=COLORREF;
const Color bg=RGB(13,17,34),panel=RGB(28,36,60),white=RGB(241,245,255),
 muted=RGB(158,176,207),mint=RGB(78,239,188),gold=RGB(255,185,69),
 pink=RGB(255,103,133),blue=RGB(116,162,255);
HDC dc;
void box(int x,int y,int w,int h,Color c){
    RECT r{x,y,x+w,y+h};
    SetDCBrushColor(dc,c);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
void label(int x,int y,string s,int size=20,Color c=white){
    auto f=CreateFontA(-size,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Consolas");
    auto old=SelectObject(dc,f);
    SetTextColor(dc,c);TextOutA(dc,x,y,s.data(),int(s.size()));
    SelectObject(dc,old);DeleteObject(f);
}
int X(int i){return 60+40*i;}
int Y(int j){return 148+85*j;}
void draw(){
    SetBkMode(dc,TRANSPARENT);
    box(0,0,920,680,bg);
    if(room<0){
        label(54,44,"STACK SHIFT",64,mint);
        label(58,125,"KITCHEN LEAGUE   /   "+nick,22,gold);
        const char* title[]={"OPEN","WAITING","LIVE","FINISHED"};
        for(int i=0;i<4;i++){
            int y=200+78*i;
            box(56,y,455,64,panel);
            if(i==selected)box(56,y,6,64,mint);
            label(80,y+18,to_string(i+1)+"   Kitchen 0"+to_string(i+1),24);
            label(348,y+20,title[statuses[i]],20,i==selected?mint:muted);
        }
        box(540,200,320,298,panel);
        label(565,220,"TOP FIVE",26,gold);
        int y=275;
        if(scores.empty())label(565,y,"No scores yet",20,muted);
        for(auto s:scores){label(565,y,s);y+=40;}
        label(56,536,"1-4  Select    ENTER  Join    B  Play CPU    V  Watch",23,mint);
        label(56,590,"Walk across all five tiles to drop a layer. Highest score wins.",20);
        label(56,625,"Arrows  Move     Space  Pepper     T  Chat     Esc  Leave",20,muted);
        return;
    }
    for(int i=0;i<2;i++){
        int x=22+540*i;
        auto a=g.p[i];
        box(x,14,336,72,panel);
        label(x+12,21,names[i]+(id==i?" * ":"   ")+to_string(a.score),24,i?gold:mint);
        label(x+12,54,"Pepper "+to_string(a.pepper)+(a.crushed?"   [Crusher]":""),18);
    }
    label(404,18,to_string((g.ticks+9)/10)+" s",30);
    label(398,57,id<0?"SPECTATOR":"ROOM 0"+to_string(room+1),18,muted);
    for(int i:{0,7,14,20}){
        int x=X(i);
        for(int y=Y(0);y<Y(4);y+=17)box(x-10,y,20,3,RGB(56,77,112));
        for(int dx:{-12,9})box(x+dx,Y(0),3,340,blue);
    }
    for(int i=0;i<5;i++){
        box(32,Y(i),856,9,panel);
        box(32,Y(i),856,2,muted);
    }
    for(int i:{3,10,17}){
        box(X(i)-110,574,220,6,white);
        box(X(i)-94,580,188,5,blue);
    }
    for(int i=0;i<9;i++){
        auto l=g.layer[i];
        int x=X(center(i))-100,y=l.y==5?538+i%3*12:Y(l.y)-9;
        Color color=i%3==1?mint:gold;
        box(x,y,200,11,color);
        box(x+3,y+8,194,3,i%3==1?RGB(31,160,119):RGB(211,106,42));
        if(i%3==0)for(int j=0;j<10;j++)box(x+8+j*20,y+2,5,3,white);
        if(l.y<5)for(int j=0;j<5;j++){
            box(x+j*40,y,2,11,bg);
            if(l.mask&(1<<j))box(x+3+j*40,y+1,35,7,panel);
        }
    }
    for(int i=0;i<4;i++){
        Actor a=i<2?g.p[i]:g.enemy[i-2];
        int x=X(a.x),y=Y(a.y)-38;
        if(i<2 && !distanceTo(g.p[0],g.p[1]))x+=i?14:-14;
        Color c=a.timer?muted:i==0?mint:i==1?gold:pink;
        box(x-14,y,28,21,c);
        box(x-11,y+4,22,10,bg);
        for(int d:{-7,4}){
            box(x+d,y+6,4,a.timer?2:6,white);
            box(x+d-2,y+21,8,6,c);
            if(i>=2)box(x+d-1,y-6,6,7,c);
        }
        if(i<2){box(x-2,y-8,4,8,c);box(x-5,y-10,10,4,white);}
    }
    if(state!=2){
        box(190,251,540,82,bg);
        string msg=state==1?"Waiting for player 2":g.p[0].score==g.p[1].score?"Draw":names[g.p[1].score>g.p[0].score]+" wins!";
        label(230,268,msg,30,mint);
        label(230,306,"Esc  Return to lobby",17);
    }
    label(32,603,typing?"> "+entry+"_":chat,18,mint);
    label(32,641,"Arrows  Move    Space  Pepper    T  Chat    Esc  Lobby",19,muted);
}
void key(int k){linkToServer.out+="KEY "+to_string(k)+"\n";}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_TIMER:{
        if(!linkToServer.pump()){
            KillTimer(h,1);MessageBoxA(h,"Disconnected","Stack Shift",0);DestroyWindow(h);return 0;
        }
        string line;
        while(linkToServer.line(line))parse(line);
        InvalidateRect(h,nullptr,FALSE);return 0;
    }
    case WM_CHAR:
        if(typing){
            if(w==13){linkToServer.out+="SAY "+entry+"\n";typing=false;}
            else if(w==8 && !entry.empty())entry.pop_back();
            else if(w>=32 && w<=126 && entry.size()<56)entry+=char(w);
        }else if(room>=0 && (w=='t'||w=='T')){typing=true;entry.clear();key(0);}
        return 0;
    case WM_KILLFOCUS:key(0);return 0;
    case WM_KEYUP:
        if(w>=VK_LEFT && w<=VK_DOWN)key(0);
        return 0;
    case WM_KEYDOWN:
        if(typing){if(w==VK_ESCAPE)typing=false;return 0;}
        if(room<0){
            if(w>='1' && w<='4')selected=int(w-'1');
            if(w==VK_RETURN || w=='B'||w=='V')
                linkToServer.out+=string(w=='B'?"BOT ":w=='V'?"WATCH ":"JOIN ")+to_string(selected)+" "+nick+"\n";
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
        auto bmp=CreateCompatibleBitmap(screen,920,680);
        auto old=SelectObject(dc,bmp);
        draw();BitBlt(screen,0,0,920,680,dc,0,0,SRCCOPY);
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(h,&ps);return 0;
    }
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int){
    istringstream input(args);
    string ip="127.0.0.1";
    input>>ip>>nick;
    if(nick.empty()||nick.size()>12||nick.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=string::npos){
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
    nonblock(s);
    WNDCLASSA wc{};
    wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName="StackShift";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    RegisterClassA(&wc);
    RECT r{0,0,920,680};
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    AdjustWindowRect(&r,style,FALSE);
    auto h=CreateWindowA(wc.lpszClassName,"Stack Shift",style|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!h)return 1;
    SetTimer(h,1,25,nullptr);
    MSG msg;
    while(GetMessageA(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}
    closesocket(s);WSACleanup();return 0;
}
