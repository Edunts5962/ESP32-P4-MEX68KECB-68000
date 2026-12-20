#pragma once
#include <cmath>
#include <stdint.h>
namespace TouchMath {
    struct Point {
        int x,y;
    };
    struct Calibration {
        uint32_t magic=0x50345432;
        int32_t swap=0;
        float ax=0,bx=0,ay=0,by=0;
    };
    constexpr Point targets[5]={
        {
            70,65
        },{
            729,65
        },{
            729,414
        },{
            70,414
        },{
            400,240
        }
    };
    inline bool valid(const Calibration &c) {
        return c.magic==0x50345432 && (c.swap==0||c.swap==1) &&
        std::isfinite(c.ax)&&std::isfinite(c.ay)&&std::isfinite(c.bx)&&std::isfinite(c.by)&&
        std::fabs(c.ax)>=0.1f&&std::fabs(c.ax)<=5 && std::fabs(c.ay)>=0.1f&&std::fabs(c.ay)<=5 &&
        std::fabs(c.bx)<10000 && std::fabs(c.by)<10000;
    }
    inline Point map(const Calibration &c,Point p,bool clamp=true) {
        int x=int(std::lround(c.ax*(c.swap?p.y:p.x)+c.bx));
        int y=int(std::lround(c.ay*(c.swap?p.x:p.y)+c.by));
        if(clamp){
            x=x<0?0:x>799?799:x;
            y=y<0?0:y>479?479:y;
        }
        return {
            x,y
        };
    }
    inline int dist2(Point a,Point b){
        int x=a.x-b.x,y=a.y-b.y;
        return x*x+y*y;
    }
    inline bool fitAxis(const Point *p,int swap,bool y,float &a,float &b) {
        float su=0,sv=0,suu=0,suv=0;
        for(int i=0;i<4;i++){
            float u=(swap!=y)?p[i].y:p[i].x;
            float v=y?targets[i].y:targets[i].x;
            su+=u;
            sv+=v;
            suu+=u*u;
            suv+=u*v;
        }
        float d=4*suu-su*su;
        if(d<40000)return false;
        a=(4*suv-su*sv)/d;
        b=(sv-a*su)/4;
        return true;
    }
    inline bool fit(const Point *raw,Calibration &out) {
        int best=0x7fffffff;
        Calibration winner;
        for(int swap=0;swap<2;swap++){
            Calibration c;
            c.swap=swap;
            if(!fitAxis(raw,swap,false,c.ax,c.bx)||!fitAxis(raw,swap,true,c.ay,c.by)||!valid(c))continue;
            int err=0;
            bool ok=true;
            for(int i=0;i<5;i++){
                int e=dist2(map(c,raw[i],false),targets[i]);
                if(e>30*30)ok=false;
                err+=e;
            }
            if(ok&&err<best){
                best=err;
                winner=c;
            }
        }
        if(best==0x7fffffff)return false;
        out=winner;
        return true;
    }
}
