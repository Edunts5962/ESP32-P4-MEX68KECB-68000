#pragma once
#include "gfx.h"
#include <cstring>
// Measured bounds, shared by all controls. Never truncate inside a UTF-8 character.
namespace TypeUI {
    inline const PoliceAA& best(const char* label,int w,int h,const PoliceAA& preferred=POLICE_22){
        const PoliceAA* fonts[]={
            &preferred,&POLICE_20,&POLICE_18,&POLICE_16,&POLICE_13,&POLICE_11
        };
        for(auto f:fonts)if(f->interligne<=preferred.interligne && f->interligne<=h && gfx::largeur_texte(label,*f)<=w)return *f;
        return POLICE_11;
    }
    inline void fit(char* out,size_t cap,const char* text,const PoliceAA& font,int width){
        if(!cap)return;
        size_t n=0;
        // Copy complete UTF-8 characters only.
        while(text[n]&&n+1<cap){
            unsigned char c=text[n];
            size_t len=c<0x80?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1;
            size_t k=0;
            while(k<len&&text[n+k])++k;
            if(k!=len||n+len>=cap)break;
            n+=len;
        }
        memcpy(out,text,n);
        out[n]=0;
        if(!text[n]&&gfx::largeur_texte(out,font)<=width)return;
        if(cap<4||gfx::largeur_texte("...",font)>width){
            out[0]=0;
            return;
        }
        while(n&&(n+3>=cap||gfx::largeur_texte(out,font)+gfx::largeur_texte("...",font)>width)){
            --n;
            while(n&&((unsigned char)out[n]&0xc0)==0x80)--n;
            out[n]=0;
        }
        strcat(out,"...");
    }
    inline void label(int x,int y,int w,int h,const char* s,uint16_t color,const PoliceAA& preferred=POLICE_22){
        const auto& f=best(s,w-10,h-4,preferred);
        char b[256];
        fit(b,sizeof(b),s,f,w-10);
        gfx::texte(x+w/2,y+(h-gfx::hauteur(f))/2,b,f,color,255,gfx::CENTRE);
    }
    inline void bounded(int x,int y,int width,const char* s,uint16_t color,const PoliceAA& font=POLICE_18){
        char b[256];
        fit(b,sizeof(b),s,font,width);
        gfx::texte(x,y,b,font,color);
    }
}
