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
    if(a<4)selected=a;
    else if(a<=Hard)level=a-Easy+1;
    else if(a==Back)linkToServer.out+="EXIT\n";
    else linkToServer.out+=string(a==Bot?"BOT ":a==Watch?"WATCH ":"JOIN ")+
        to_string(selected)+" "+nick+(a==Bot?" "+to_string(level):"")+"\n";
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
void draw(){
    box(0,0,240,240,0);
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
        centered(212,"1-4 ROOM    LEFT/RIGHT LEVEL",cyan);
        centered(226,"ARROWS MOVE    SPACE PEPPER",white);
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
    if(state!=2){
        box(32,86,176,39,0);
        centered(93,state==1?"WAITING FOR PLAYER 2":g.p[0].score==g.p[1].score?"DRAW":names[g.p[1].score>g.p[0].score]+" WINS!",yellow);
        button(Back,"ESC RETURN TO LOBBY");
    }
    label(3,209,(id==0?">":" ")+names[0]+(g.p[0].crushed?"*":""),white);
    centered(209,to_string((g.ticks+9)/10)+" S",yellow);
    label(153,209,(id==1?">":" ")+names[1]+(g.p[1].crushed?"*":""),cyan);
    string msg=typing?"> "+entry+"_":chat==" -"?string(id<0?"WATCH":"ROOM "+to_string(room+1))+"   T CHAT   ESC LOBBY":chat;
    centered(220,msg.substr(0,39),green);
    if(msg.size()>39)centered(230,msg.substr(39),green);
}
void key(int k){linkToServer.out+="KEY "+to_string(k)+"\n";}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_MOUSELEAVE:hover=-1;return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:{
        RECT area{};
        GetClientRect(h,&area);
        if(!area.right || !area.bottom)return 0;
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
    RECT work{};
    SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);
    int scale=clamp(int(work.bottom-work.top-50)/240,1,4);
    RECT r{0,0,240*scale,240*scale};
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    AdjustWindowRect(&r,style,FALSE);
    auto h=CreateWindowA(wc.lpszClassName,"Stack Shift",style|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!h)return 1;
    SetTimer(h,1,25,nullptr);
    MSG msg;
    while(GetMessageA(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}
    closesocket(s);WSACleanup();return 0;
}
