#pragma once
// TFT geometry shared by both editors. No changes to the LCD or touch drivers.
namespace EditorLayout34 {
    constexpr int X=14, Right=786, Top=130, TextX=68;
    constexpr int KeyTop=224, KeyPitch=43, KeyHeight=40;
    constexpr int Footer=398, Bottom=445;
    // shared geometry for paint and touch.
    struct KeyRect60 {
        int x,w;
        constexpr bool hit(int px) const {
            return px>=x&&px<x+w;
        }
    };
    constexpr KeyRect60 File60[]={
        {
            14,120
        },{
            140,130
        },{
            276,138
        },{
            420,140
        },{
            566,106
        },{
            678,108
        }
    };
    constexpr KeyRect60 Action60[]={
        {
            14,78
        },{
            98,48
        },{
            152,48
        },{
            206,90
        },{
            302,90
        },{
            398,76
        },{
            480,90
        },{
            576,112
        },{
            694,92
        }
    };
    inline int hit60(const KeyRect60* cells,int count,int x){
        for(int i=0;i<count;++i)if(cells[i].hit(x))return i;
        return -1;
    }

    inline int bottom(bool keyboard){
        return keyboard?KeyTop-4:Footer-4;
    }
    inline bool textHit(int x,int y,bool keyboard){
        return x>=X&&x<Right&&y>=Top&&y<bottom(keyboard);
    }
    inline int keyHit(int x,int y){
        if(x<X||x>=794||y<KeyTop||y>=KeyTop+4*KeyPitch)return -1;
        if((x-X)%78>=74||(y-KeyTop)%KeyPitch>=KeyHeight)return -1;
        return (y-KeyTop)/KeyPitch*10+(x-X)/78;
    }
}
const PoliceAA& editorFont34(const FreeTextEditor& e){
    const PoliceAA* f[]={
        &POLICE_13,&POLICE_16,&POLICE_18,&POLICE_20,&POLICE_22
    };
    return *f[e.zoom];
}
int editorPitch34(const FreeTextEditor& e){
    const int pitch[]={
        18,21,24,26,29
    };
    return pitch[e.zoom];
}
int editorCell34(const FreeTextEditor& e){
    return max(8,gfx::largeur_texte("M",editorFont34(e))+1);
}
unsigned editorVisible34(const FreeTextEditor& e){
    return unsigned((EditorLayout34::bottom(e.keyboard)-EditorLayout34::Top)/editorPitch34(e));
}
unsigned editorCols34(const FreeTextEditor& e){
    return unsigned((EditorLayout34::Right-EditorLayout34::TextX)/editorCell34(e));
}
void editorReveal34(FreeTextEditor& e){
    e.reveal(editorVisible34(e),editorCols34(e));
    dirty=true;
}
void editorZoom34(FreeTextEditor& e,int direction){
    e.zoom=unsigned(max(0,min(4,int(e.zoom)+direction)));
    editorReveal34(e);
}
void editorScroll34(FreeTextEditor& e,int direction){
    int last=max(0,int(e.rows())-int(editorVisible34(e)));
    e.top=unsigned(max(0,min(last,int(e.top)+direction)));
    dirty=true;
}

int editorMaxLeft34(const FreeTextEditor& e){
    unsigned longest=0;
    for(const char* line=e.draft.text;;){
        const char* end=line;
        while(*end&&*end!='\n')++end;
        longest=max(longest,EditorRC1::column(line,end));
        if(!*end)break;
        line=end+1;
    }
    return max(0,int(longest)-int(editorCols34(e))+1);
}
// Keep the text under the midpoint of the two fingers approximately stationary.
void editorPinchZoom34(FreeTextEditor& e,int direction,int x,int y){
    const int oldPitch=editorPitch34(e),oldCell=editorCell34(e);
    const unsigned row=e.top+unsigned(max(0,y-EditorLayout34::Top)/oldPitch);
    const unsigned col=e.left+unsigned(max(0,x-EditorLayout34::TextX)/oldCell);
    e.zoom=unsigned(max(0,min(4,int(e.zoom)+direction)));
    const int visible=int(editorVisible34(e));
    e.top=unsigned(max(0,min(max(0,int(e.rows())-visible),int(row)-max(0,y-EditorLayout34::Top)/editorPitch34(e))));
    e.left=unsigned(max(0,min(editorMaxLeft34(e),int(col)-max(0,x-EditorLayout34::TextX)/editorCell34(e))));
    dirty=true;
}
