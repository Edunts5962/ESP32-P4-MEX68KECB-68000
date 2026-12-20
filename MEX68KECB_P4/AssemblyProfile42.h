#pragma once
#include <stddef.h>
#include <ctype.h>
#include <string.h>
namespace Assembly42 {
// Conservative structural check only. Never claims actual ROM acceptance.
struct Check { unsigned line; const char* reason; };
inline bool token(const char* p,size_t n,const char* s) {
    if(strlen(s)!=n)return false;
    for(size_t i=0;i<n;++i)if(toupper((unsigned char)p[i])!=s[i])return false;
    return true;
}
inline const char* reasonFR(const char* reason){
    if(!strcmp(reason,"Empty source"))return "Source vide";
    if(!strcmp(reason,"Expected mnemonic"))return "Mnémonique attendu";
    if(!strcmp(reason,"Label or comment"))return "Label ou commentaire";
    if(!strcmp(reason,"Directive needs adaptation"))return "Directive a adapter";
    if(!strcmp(reason,"Unknown mnemonic or directive"))return "Mnémonique / directive inconnu";
    if(!strcmp(reason,"Line too long"))return "Ligne trop longue";
    return "Verification par TUTOR requise";
}
inline Check tutor(const char* source) {
    unsigned line=1;
    if(!source||!*source)return {1,"Empty source"};
    bool content=false;
    for(const char* p=source;*p;++line){
        const char* end=p;while(*end&&*end!='\n')++end;
        const char* a=p;while(a<end&&(*a==' '||*a=='\t'||*a=='\r'))++a;
        if(a<end){
            content=true;
            const char* z=a;while(z<end&&!isspace((unsigned char)*z))++z;
            if(!isalpha((unsigned char)*a))return {line,"Expected mnemonic"};
            for(const char* q=a;q<end;++q)if(*q==':'||*q==';')return {line,"Label or comment"};
            const char* blocked[]={"ORG","EQU","END","INCLUDE","MACRO","ENDM","IF","ELSE","ENDIF","SET","SECTION","ALIGN","EVEN","DC.B","DC.L","DS.B","DS.W","DS.L"};
            for(auto s:blocked)if(token(a,size_t(z-a),s))return {line,"Directive needs adaptation"};
            // Do not accept terminal commands, unknown pseudo-ops or a bare label as instructions.
            const char* dot=a;while(dot<z&&*dot!='.')++dot;
            const char* mn[]={"ABCD","ADD","ADDA","ADDI","ADDQ","ADDX","AND","ANDI","ASL","ASR","BCC","BCHG","BCLR","BCS","BEQ","BGE","BGT","BHI","BLE","BLS","BLT","BMI","BNE","BPL","BRA","BSET","BSR","BTST","BVC","BVS","CHK","CLR","CMP","CMPA","CMPI","CMPM","DBCC","DBCS","DBEQ","DBF","DBRA","DBGE","DBGT","DBHI","DBLE","DBLS","DBLT","DBMI","DBNE","DBPL","DBT","DBVC","DBVS","DIVS","DIVU","EOR","EORI","EXG","EXT","JMP","JSR","LEA","LINK","LSL","LSR","MOVE","MOVEA","MOVEM","MOVEP","MOVEQ","MULS","MULU","NBCD","NEG","NEGX","NOP","NOT","OR","ORI","PEA","RESET","ROL","ROR","ROXL","ROXR","RTE","RTR","RTS","SBCD","SCC","SCS","SEQ","SF","SGE","SGT","SHI","SLE","SLS","SLT","SMI","SNE","SPL","ST","STOP","SUB","SUBA","SUBI","SUBQ","SUBX","SVC","SVS","SWAP","TAS","TRAP","TRAPV","TST","UNLK"};
            bool known=token(a,size_t(z-a),"DC.W");
            if(dot==z||(z-dot==2&&(toupper((unsigned char)dot[1])=='B'||toupper((unsigned char)dot[1])=='W'||toupper((unsigned char)dot[1])=='L'||toupper((unsigned char)dot[1])=='S'))){
                for(auto s:mn)if(token(a,size_t(dot-a),s))known=true;
            }
            if(!known)return {line,"Unknown mnemonic or directive"};
            if(end-a>=118)return {line,"Line too long"};
        }
        p=*end?end+1:end;
    }
    return content?Check{0,"ROM verification required"}:Check{1,"Empty source"};
}
}
