#pragma once
#include <cctype>
using Color=COLORREF;
constexpr Color red=RGB(255,0,0),yellow=RGB(255,255,0),white=RGB(255,255,220),
 green=RGB(0,255,0),cyan=RGB(0,255,255),blue=RGB(24,24,255),orange=RGB(255,160,0);
HDC dc;
void box(int x,int y,int w,int h,Color c){
    RECT r{x,y,x+w,y+h};
    SetDCBrushColor(dc,c);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
// Five columns per glyph, low bit at the top.
void label(int x,int y,string text,Color color=white,int scale=1){
    static const string alphabet="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-:.*>/!?_";
    static const unsigned char glyph[][5]={
        {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
        {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
        {54,73,73,73,54},{6,73,73,41,30},
        {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
        {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
        {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
        {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
        {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
        {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
        {3,4,120,4,3},{97,81,73,69,67},{8,8,8,8,8},{0,54,54,0,0},
        {0,96,96,0,0},{20,8,62,8,20},{0,65,34,20,8},{32,16,8,4,2},
        {0,0,95,0,0},{2,1,81,9,6},{64,64,64,64,64}
    };
    for(unsigned char ch:text){
        auto n=alphabet.find(char(toupper(ch)));
        if(n!=string::npos)for(int col=0;col<5;col++)for(int row=0;row<7;row++)
            if(glyph[n][col]&(1<<row))box(x+scale*col,y+scale*row,scale,scale,color);
        x+=6*scale;
    }
}
void centered(int y,string s,Color c,int scale=1){
    label(120-int(s.size())*3*scale,y,s,c,scale);
}
void sprite(int x,int y,int type,bool dim=false,bool flip=false){
    static const char *art[4][16]={
        {"....WWWWWWWW....","...WWWWWWWWWW...","....WWWWWWWW....","....WWWWWWWW....",
         "....WOWWWWOW....","....OOOOOOOO....","..WWWWWWWWWWWW..",".WWWWWWWWWWWWWW.",
         "WWWWWWWWWWWWWWWW","WW.WWWWWWWWWW.WW","OO.WWWWWWWWWW.OO","....WWWWWWWW....",
         ".....RR..RR.....",".....RR..RR.....","....GGG..GGG....","...GGGG..GGGG..."},
        {"....WWWWWWWW....","...WWWWWWWWWW...","....WWWWWWWW....","....CCCCCCCC....",
         "....WOWWWWOW....","....OOOOOOOO....","..CCCCCCCCCCCC..",".CCCCCCCCCCCCCC.",
         "CCCCCCCCCCCCCCCC","CC.CCCCCCCCCC.CC","OO.CCCCCCCCCC.OO","....CCCCCCCC....",
         ".....WW..WW.....",".....WW..WW.....","....YYY..YYY....","...YYYY..YYYY..."},
        {"...RRRRR........","..RRRRRRR.......","..RRRRRROR.O....","..RRRRRRORRO....",
         "...RRRRRRRR.....","....RRRRRRRR....",".....RRRRRRR....",".....RRRRRRR....",
         "....RRWRRRRR....","...RRRRRRRRR....","..RRWRRRRRR.....","..RWRRRRRRR..G..",
         "..RRRRRRRR..G...","....RRRR...G....",".....G....G.....","..GGGG....GGG..."},
        {".......WWWWW....","......WWWWWWW...",".....WWWWYWWW...","....WWWWWWYWWW..",
         "...WWWWWWWYWWW..",".WWYYYWWWWWYWWW.","WWYYYYYWWWWWWWWW","WYYYYYYYWWWWWWWW",
         "WRRYYYYYWWWWWWWW","WRRYYYYYWWWWWWWW",".WYYYYYWWWWWWWW.","..WYYYWWWWWWWWW.",
         "..WWWWWWWWWWWW..","...WWWWWWWW.....","....W.....WWW...",".WWW........W..."}
    };
    for(int j=0;j<16;j++)for(int i=0;i<16;i++){
        char p=art[type][j][i];
        if(p=='.')continue;
        Color c=p=='W'?white:p=='G'?green:p=='O'?orange:p=='R'?red:p=='C'?cyan:yellow;
        SetPixelV(dc,x+(flip?15-i:i),y+j,dim?blue:c);
    }
}
void food(int x,int y,int type,int mask=0){
    static const char *rows[4][7]={
        {"......RRYRRYRRYRRYRRYRRYRR......","....RYRRRRRRRRRRRRRRRRRRRRYR....",
         "..RYRRYYRYYRRYYRRYYRRYYRYYRRYR..",".RYYYYYYYYYYYYYYYYYYYYYYYYYYYYR.",
         "YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY","YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY","YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY"},
        {"...G.G...GG.G..GG..G.GG...G.G...","..GGG.G.G.GG.GGGGGG.GG.G.G.GGG..",
         ".GGG.GGGGGGGGG.GG.GGGGGGGGG.GGG.","GGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGG",
         ".GGGGGGGGGGGGGGGGGGGGGGGGGGGGGG.","GG.GGGGGGGGG.GGGGGG.GGGGGGGGG.G.","G.GG..GG.GG...GGGG...GG.GG..GG.."},
        {"YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY","YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY",
         "YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY","YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY",
         ".YYYYYYYYYYYYYYYYYYYYYYYYYYYYYY.",".RRRRRRRRRRRRRRRRRRRRRRRRRRRRRR.","..RRRRRRRRRRRRRRRRRRRRRRRRRRRR.."},
        {".....RYRYYRYYYYRRYYYYRYYRYR.....","...RYYRRRRRRRRRRRRRRRRRRRRYYR...",
         "..YYRRRRRRRRRRRRRRRRRRRRRRRRYY..","..YRRRRRRRRRRRRRRRRRRRRRRRRRRY..",
         "..RYRRRRRRRRRRRRRRRRRRRRRRRRYR..","...YYYRRRRRRRRRRRRRRRRRRRRYYY...",".....RYYRYYYRYRYYRYRYYYRYYR....."}
    };
    for(int j=0;j<7;j++)for(int i=0;i<32;i++){
        char p=rows[type][j][i];
        if(p!='.')SetPixelV(dc,x+i,y+j+((mask>>(i*5/32))&1)*3,p=='R'?red:p=='G'?green:yellow);
    }
}
