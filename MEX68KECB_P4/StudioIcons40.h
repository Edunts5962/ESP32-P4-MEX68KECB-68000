#pragma once
#include "gfx.h"
namespace Icons40 {
    enum Symbol {
        Home, Terminal, Code, Basic, Bug, Memory, Learn, Extension, Settings, Folder, Trace, Stack, Irq, Save, Play, Stop, Over, Step, Registers, Summary, More, Back, Check };
    inline void draw(Symbol symbol,int x,int y,uint16_t color) {
        using namespace gfx;
        switch(symbol){
            case Play: triangle(x+4,y+1,x+4,y+20,x+19,y+10,color);
            return;
            case Stop: rect_arrondi(x+3,y+3,15,15,2,color);
            return;
            case Step: trait(x+10,y+1,x+10,y+15,2,color);
            trait(x+4,y+9,x+10,y+15,2,color);
            trait(x+16,y+9,x+10,y+15,2,color);
            trait(x+3,y+20,x+18,y+20,2,color);
            return;
            case Over: trait(x+2,y+12,x+2,y+5,2,color);
            trait(x+2,y+5,x+15,y+5,2,color);
            trait(x+15,y+5,x+15,y+16,2,color);
            trait(x+10,y+11,x+15,y+16,2,color);
            trait(x+20,y+11,x+15,y+16,2,color);
            return;
            case Code: trait(x+6,y+3,x+1,y+10,2,color);
            trait(x+1,y+10,x+6,y+17,2,color);
            trait(x+15,y+3,x+20,y+10,2,color);
            trait(x+20,y+10,x+15,y+17,2,color);
            trait(x+12,y+1,x+9,y+20,2,color);
            return;
            case Registers: contour_arrondi(x+1,y+1,19,19,2,2,color);
            for(int i=0;i<3;i++)trait(x+5,y+5+i*5,x+15,y+5+i*5,2,color);
            return;
            case Memory: contour_arrondi(x+4,y+4,13,13,2,2,color);
            for(int i=0;i<3;i++){
                rect(x+1,y+5+i*5,3,2,color);
                rect(x+17,y+5+i*5,4,2,color);
            }
            return;
            case Summary: for(int i=0;i<4;i++)contour_arrondi(x+1+(i%2)*11,y+1+(i/2)*11,9,9,1,1.5,color);
            return;
            default: break;
        }
        // Seven by seven monochrome pictograms; 3 pixels per cell.
        static constexpr uint8_t rows[][7]={
            {
                8,28,62,107,99,107,127
            }, {
                127,65,81,73,81,65,127
            }, {
                0,18,36,73,18,36,0
            }, {
                62,34,62,34,62,34,62
            },
            {
                20,8,62,107,62,107,62
            }, {
                62,42,62,42,62,0,0
            }, {
                8,28,62,127,62,28,8
            }, {
                42,127,65,93,65,127,42
            },
            {
                8,42,28,99,28,42,8
            }, {
                56,68,127,65,65,65,127
            }, {
                64,94,0,94,0,94,64
            }, {
                62,65,62,0,62,65,62
            },
            {
                8,16,32,126,4,8,16
            }, {
                127,81,81,127,65,93,127
            }, {
                32,48,56,60,56,48,32
            }, {
                0,62,62,62,62,62,0
            },
            {
                0,28,34,2,14,4,0
            }, {
                8,8,8,42,28,8,62
            }, {
                127,65,93,65,93,65,127
            }, {
                119,85,119,0,119,85,119
            },
            {
                0,0,0,73,0,0,0
            }, {
                8,16,32,127,32,16,8
            }, {
                0,1,2,68,40,16,0
            }
        };
        for(int r=0;r<7;++r)for(int c=0;c<7;++c)if(rows[symbol][r]&(1u<<(6-c)))gfx::rect(x+c*3,y+r*3,3,3,color);
    }
}
