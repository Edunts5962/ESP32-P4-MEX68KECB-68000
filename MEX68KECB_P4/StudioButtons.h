#pragma once
namespace StudioButtons {
struct Button {int x,y,w,h;const char *op,*fr,*en;bool contains(int px,int py)const{return px>=x&&px<x+w&&py>=y&&py<y+h;}};
inline constexpr Button simple[]={{14,77,125,48,"openDialog","Ouvrir","Open"},{144,77,125,48,"saveDialog","Sauver","Save"},{274,77,125,48,"asm","Assembler","Assemble"},{404,77,130,48,"loadEdit","Charger RAM","Load RAM"},{538,77,121,48,"launch","RUN","RUN"},{664,77,122,48,"prepare","DEBUG","DEBUG"}};
inline constexpr auto& expert=simple;
inline constexpr int editorCount=sizeof(simple)/sizeof(simple[0]);
inline constexpr Button debug[]={{14,77,125,38,"editor","Source ASM","ASM source"},{144,77,125,38,"run","RUN","RUN"},{274,77,125,38,"stop","STOP","STOP"},{404,77,125,38,"step","STEP","STEP"},{534,77,125,38,"over","OVER","OVER"},{664,77,122,38,"bpPC","BP PC","BP PC"}};
// Only Overview changes order: keep STEP at the far right, away from the register grid.
inline constexpr Button debugSummary[]={{14,77,125,38,"editor","Source ASM","ASM source"},{144,77,125,38,"run","RUN","RUN"},{274,77,125,38,"stop","STOP","STOP"},{404,77,125,38,"bpPC","BP PC","BP PC"},{534,77,125,38,"over","OVER","OVER"},{664,77,122,38,"step","STEP","STEP"}};
inline const Button* hit(bool dbg,bool exp,int x,int y,bool summary=false){const Button* b=dbg?(summary?debugSummary:debug):exp?expert:simple;for(int i=0;i<(dbg?6:editorCount);++i)if(b[i].contains(x,y))return b+i;return nullptr;}
}
