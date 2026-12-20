#pragma once
#include "ReleaseIdentity.h"
#include "gfx.h"
#include <cstring>
#include <initializer_list>
#include <cstdio>
namespace PowerMotorola {
    inline constexpr int SwitchX=637, SwitchY=303, SwitchW=96, SwitchH=140;
    inline bool switchHit(int x,int y){
        return x>=SwitchX&&x<SwitchX+SwitchW&&y>=SwitchY&&y<SwitchY+SwitchH;
    }
    inline constexpr char Message[]="MOTOROLA MEX68KECB - 1982   |   MC68000 - TUTOR 1.3    |    ESP32-P4 PROFESSIONAL STUDIO    |    ";
    inline constexpr char MessageFR[]="MOTOROLA MEX68KECB - 1982   |   MC68000 - TUTOR 1.3    |    STUDIO ESP32-P4    |    ";
    inline uint8_t glyph(char ch,unsigned col){
        if(col>=5)return 0;
        static constexpr uint8_t font[36][5]={
            {
                0x7e,0x11,0x11,0x11,0x7e
            },{
                0x7f,0x49,0x49,0x49,0x36
            },{
                0x3e,0x41,0x41,0x41,0x22
            },{
                0x7f,0x41,0x41,0x22,0x1c
            },{
                0x7f,0x49,0x49,0x49,0x41
            },{
                0x7f,0x09,0x09,0x09,0x01
            },{
                0x3e,0x41,0x49,0x49,0x7a
            },{
                0x7f,0x08,0x08,0x08,0x7f
            },{
                0,0x41,0x7f,0x41,0
            },{
                0x20,0x40,0x41,0x3f,1
            },{
                0x7f,8,0x14,0x22,0x41
            },{
                0x7f,0x40,0x40,0x40,0x40
            },{
                0x7f,2,0x0c,2,0x7f
            },{
                0x7f,4,8,0x10,0x7f
            },{
                0x3e,0x41,0x41,0x41,0x3e
            },{
                0x7f,9,9,9,6
            },{
                0x3e,0x41,0x51,0x21,0x5e
            },{
                0x7f,9,0x19,0x29,0x46
            },{
                0x46,0x49,0x49,0x49,0x31
            },{
                1,1,0x7f,1,1
            },{
                0x3f,0x40,0x40,0x40,0x3f
            },{
                0x1f,0x20,0x40,0x20,0x1f
            },{
                0x3f,0x40,0x38,0x40,0x3f
            },{
                0x63,0x14,8,0x14,0x63
            },{
                7,8,0x70,8,7
            },{
                0x61,0x51,0x49,0x45,0x43
            },
            {
                0x3e,0x51,0x49,0x45,0x3e
            },{
                0,0x42,0x7f,0x40,0
            },{
                0x42,0x61,0x51,0x49,0x46
            },{
                0x21,0x41,0x45,0x4b,0x31
            },{
                0x18,0x14,0x12,0x7f,0x10
            },{
                0x27,0x45,0x45,0x45,0x39
            },{
                0x3c,0x4a,0x49,0x49,0x30
            },{
                1,0x71,9,5,3
            },{
                0x36,0x49,0x49,0x49,0x36
            },{
                6,0x49,0x49,0x29,0x1e
            }
        };
        static constexpr uint8_t lower[26][5]={
            {
                0x20,0x54,0x54,0x54,0x78
            },{
                0x7f,0x48,0x44,0x44,0x38
            },{
                0x38,0x44,0x44,0x44,0x20
            },{
                0x38,0x44,0x44,0x48,0x7f
            },{
                0x38,0x54,0x54,0x54,0x18
            },{
                8,0x7e,9,1,2
            },{
                0x0c,0x52,0x52,0x52,0x3e
            },{
                0x7f,8,4,4,0x78
            },{
                0,0x44,0x7d,0x40,0
            },{
                0x20,0x40,0x44,0x3d,0
            },{
                0x7f,0x10,0x28,0x44,0
            },{
                0,0x41,0x7f,0x40,0
            },{
                0x7c,4,0x18,4,0x78
            },{
                0x7c,8,4,4,0x78
            },{
                0x38,0x44,0x44,0x44,0x38
            },{
                0x7c,0x14,0x14,0x14,8
            },{
                8,0x14,0x14,0x18,0x7c
            },{
                0x7c,8,4,4,8
            },{
                0x48,0x54,0x54,0x54,0x20
            },{
                4,0x3f,0x44,0x40,0x20
            },{
                0x3c,0x40,0x40,0x20,0x7c
            },{
                0x1c,0x20,0x40,0x20,0x1c
            },{
                0x3c,0x40,0x30,0x40,0x3c
            },{
                0x44,0x28,0x10,0x28,0x44
            },{
                0x0c,0x50,0x50,0x50,0x3c
            },{
                0x44,0x64,0x54,0x4c,0x44
            }
        };
        if(ch>='A'&&ch<='Z')return font[ch-'A'][col];
        if(ch>='a'&&ch<='z')return lower[ch-'a'][col];
        if(ch>='0'&&ch<='9')return font[26+ch-'0'][col];
        const uint8_t at[]={
            0x3e,0x41,0x5d,0x55,0x1e
        }, slash[]={
            0x20,0x10,8,4,2
        }, amp[]={
            0x36,0x49,0x56,0x20,0x50
        };
        switch(ch){
            case '@':return at[col];
            case '/':return slash[col];
            case '&':return amp[col];
            case '.':return col==2?0x60:0;
            case '-':return 8;
            case '_':return 0x40;
            case '|':return col==2?0x7f:0;
            default:return 0;
        }
    }
    // The approved artwork is immutable RGB565 flash data. No DMA/heap allocation.
    inline constexpr uint16_t face[800*480]={
#include "Power44FaceMotorola_impl.h"
    };
    inline void marquee(uint32_t elapsed,bool fr){
        using namespace gfx;
        const char* msg=fr?MessageFR:Message;
        const int period=int(std::strlen(msg))*6;
        const int start=int((elapsed/65)%period);
        rect(49,160,702,77,rgb(3,14,6));
        for(int c=0;c<116;++c){
            int q=(start+c)%period;
            uint8_t v=glyph(msg[q/6],q%6);
            for(int r=0;r<7;++r)disque(54+c*6,179+r*6,2.1f,(v&(1<<r))?rgb(119,255,90):rgb(12,36,13));
        }
    }
    inline void label(int x,int y,const char* t,const PoliceAA& p,uint16_t c){
        gfx::texte(x,y,t,p,c,255,gfx::CENTRE);
    }
    inline void draw(bool fr,uint32_t elapsed,bool /*sd*/,bool /*wifi*/,bool on){
        using namespace gfx;
        sans_decoupe();
        copier(face);
        marquee(elapsed,fr);
        // Recessed rocker, physical-looking alternate raised/depressed faces.
        rect_arrondi(653,320,64,108,5,rgb(5,5,5));
        if(on){
            rect_arrondi_degrade(658,327,54,94,4,rgb(20,20,20),rgb(76,73,71));
            rect_arrondi(659,328,52,39,3,rgb(19,19,19));
            trait(659,371,711,371,1.4f,rgb(99,95,91));
            trait(660,419,710,419,2,rgb(133,128,121));
        }
        else{
            rect_arrondi_degrade(658,325,54,94,4,rgb(82,79,76),rgb(18,18,18));
            trait(660,326,710,326,2,rgb(142,136,127));
            trait(659,371,711,371,1.4f,rgb(78,75,71));
            rect_arrondi(659,374,52,43,3,rgb(19,19,19));
        }
        const auto light=rgb(231,227,218);
        trait(685,on?341:337,685,on?354:350,2.4f,light);
        anneau(685,on?395:399,8,2,light);
        // LED lens and bezel are independently driven by the power state.
        if(on)halo(600,359,36,rgb(255,17,5),110);
        disque(600,359,20,rgb(56,44,37));
        anneau(600,359,19,2,rgb(193,170,149));
        disque(600,359,15,on?rgb(255,33,13):rgb(67,15,12));
        disque(598,356,11,on?rgb(255,86,28):rgb(99,24,17));
        disque(597,353,4,on?rgb(255,242,164):rgb(141,65,50));
        char clock[64];
        snprintf(clock,sizeof(clock),"MC68000 CLOCK  %lu.%03lu MHz",(unsigned long)(4000000u/1000000u),(unsigned long)((4000000u%1000000u)/1000u));
        label(287,421,clock,POLICE_22,rgb(20,18,17));
        label(287,448,MEX_IDENTITY,POLICE_16,rgb(50,45,41));
    }
    inline void closeMask(uint32_t t){
        using namespace gfx;
        sans_decoupe();
        if(t>=420){
            rect(0,0,800,480,0);
            return;
        }
        if(t<300){
            int h=int(t*240/300);
            rect(0,0,800,h,0);
            rect(0,480-h,800,h,0);
            if(h>220)rect(0,239,800,2,rgb(168,230,185));
        }
        else{
            rect(0,0,800,480,0);
            int w=int((420-t)*800/120);
            rect((800-w)/2,239,w,2,rgb(144,209,161));
        }
    }
}
