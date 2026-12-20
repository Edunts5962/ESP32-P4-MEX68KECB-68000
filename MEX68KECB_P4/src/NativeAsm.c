#include "NativeAsm.h"
#include "nativeasm/NativeAlloc.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>
#include "nativeasm/semantic.h"
#define OBJMAX 32768u
struct Reader { const char* p; int continuation; };
/* Accept familiar free-form mnemonics at column one, but retain labels and EQU. */
static int mnemonic_at_start(const char* p) {
    static const char* words = " ABCD ADD ADDA ADDI ADDQ ADDX AND ANDI ASL ASR BRA BSR BCHG BCLR BSET BTST CHK CLR CMP CMPA CMPI CMPM DBRA DBF DBT DIVS DIVU EOR EORI EXG EXT JMP JSR LEA LINK LSL LSR MOVE MOVEA MOVEQ MOVEM MOVEP MULS MULU NBCD NEG NEGX NOP NOT OR ORI PEA RESET ROL ROR ROXL ROXR RTE RTR RTS SBCD STOP SUB SUBA SUBI SUBQ SUBX SWAP TAS TRAP TRAPV TST UNLK ORG DC DS DCB EVEN END INCLUDE INCBIN REPT ENDR MACRO ENDM WHILE ENDW IF ELSE ENDC ENDIF ";
    char word[24] = {0}; unsigned i=0;
    while (isalnum((unsigned char)p[i]) && i<sizeof(word)-3) {word[i+1]=(char)toupper((unsigned char)p[i]); ++i;}
    if (!i || p[i]==':' || (p[i] && p[i]!='.' && p[i]!=' ' && p[i]!='\t' && p[i]!='\r' && p[i]!='\n' && p[i]!=';')) return 0;
    const char* q=p+i; while (*q==' '||*q=='\t') ++q;
    if (!strncasecmp(q,"EQU",3) && (q[3]==' '||q[3]=='\t')) return 0;
    word[0]=' '; word[i+1]=' ';
    if (strstr(words,word)) return 1;
    static const char* cc[]={"CC","CS","EQ","GE","GT","HI","LE","LS","LT","MI","NE","PL","VC","VS","HS","LO","T","F"};
    for (unsigned j=0;j<sizeof(cc)/sizeof(cc[0]);j++) {
        if ((word[1]=='B'||word[1]=='S')&&!strncasecmp(word+2,cc[j],i-1)&&strlen(cc[j])==i-1) return 1;
        if (i>2&&word[1]=='D'&&word[2]=='B'&&!strncasecmp(word+3,cc[j],i-2)&&strlen(cc[j])==i-2) return 1;
    }
    return 0;
}
static uint16_t* active_map;
static unsigned active_map_count;
void mex_asm_note_line(unsigned line, unsigned address) {
    if (active_map && line && line<=active_map_count && address>=MEX_ASM_BASE && address<0x8000)
        active_map[line-1]=(uint16_t)address;
}
struct Object { unsigned pos, end; int overflow; uint8_t data[OBJMAX]; };
static char* read_line(void* v,char* b,size_t n) {
    struct Reader* r=v; size_t i=0;
    if(!n||!*r->p)return NULL;
    if(n==1){b[0]=0;return b;}
    if(!r->continuation && mnemonic_at_start(r->p)) b[i++]=' ';
    while(i+1<n&&*r->p) {char c=*r->p++; if(c=='\r'){if(*r->p=='\n')++r->p;c='\n';} b[i++]=c;if(c=='\n')break;}
    r->continuation=i&&b[i-1]!='\n';
    b[i]=0;return b;
}
static void seek(void* v,size_t n){struct Object* o=v;if(n>OBJMAX){o->overflow=1;o->pos=OBJMAX;}else o->pos=(unsigned)n;}
static void write_byte(void* v,int c){struct Object* o=v;if(o->pos>=OBJMAX){o->overflow=1;return;}o->data[o->pos++]=(uint8_t)c;if(o->end<o->pos)o->end=o->pos;}
static void write_bytes(void* v,const void* p,size_t n){const uint8_t* b=p;for(size_t i=0;i<n;i++)write_byte(v,b[i]);}
static void log_text(void* v,const char* s){MexAsmResult* r=v;size_t used=strlen(r->error);if(used<sizeof(r->error)-1)snprintf(r->error+used,sizeof(r->error)-used,"%s",s);}
static void log_char(void* v,int c){char b[2]={(char)c,0};log_text(v,b);}
static void log_format(void* v,const char* f,va_list a){MexAsmResult* r=v;char b[256];vsnprintf(b,sizeof b,f,a);if(!r->line){const char* l=strstr(b,"On line ");if(l)r->line=(unsigned)strtoul(l+8,NULL,10);}log_text(v,b);}
static int fail(MexAsmResult* r,const char* s){snprintf(r->error,sizeof r->error,"%s",s);return 0;}
int mex_assemble_text_mapped(const char* source,uint8_t* data,uint8_t* seen,MexAsmResult* r,uint16_t* map,unsigned count){
 if(map)memset(map,0,count*sizeof(*map));
 if(!r)return 0;memset(r,0,sizeof *r);if(!source||!data||!seen)return fail(r,"Buffers unavailable");
 size_t n=strlen(source);if(!n||n>8192)return fail(r,"Source empty or > 8192 bytes");
 unsigned col=0,line=1;for(size_t i=0;i<n;i++){unsigned char c=source[i];if(c=='\n'){line++;col=0;}else if(++col>240||(c<32&&c!='\t'&&c!='\r')||c>=127){r->line=line;return fail(r,"ASCII source, max 240 bytes per line");}}
 #if defined(ESP_PLATFORM)
 if(heap_caps_get_free_size(MEX_ASM_CAPS)<512u*1024u || heap_caps_get_largest_free_block(MEX_ASM_CAPS)<128u*1024u)return fail(r,"Insufficient PSRAM reserve for assembler");
#endif
 struct Object* o=calloc(1,sizeof *o);if(!o)return fail(r,"Assembler memory unavailable");
 struct Reader reader={source};ClownAssembler_TextInput in={&reader,read_line};ClownAssembler_BinaryStream out={o,NULL,NULL,write_byte,write_bytes,seek};ClownAssembler_TextOutput err={r,log_format,log_char,log_text};ClownAssembler_Settings settings={0};settings.case_insensitive=cc_true;settings.local_signifier='@';
 active_map=map;active_map_count=count;
 int ok=ClownAssembler_Assemble(&in,&out,&err,NULL,NULL,"LCD.asm",&settings,NULL,NULL);active_map=NULL;active_map_count=0;if(!ok||o->overflow){if(!r->error[0]||o->overflow)fail(r,o->overflow?"Object > 32 KiB":"Assembler error");free(o);return 0;}
 memset(seen,0,MEX_ASM_MASK);unsigned pos=2,first=0x8000;int terminated=0;
 if(o->end<3||o->data[0]!=0x89||o->data[1]!=0x14)goto invalid;
 while(pos<o->end){if(o->data[pos]==0){terminated=1;break;}if(o->data[pos++]!=1||o->end-pos<6)goto invalid;
 uint32_t a=(uint32_t)o->data[pos]|((uint32_t)o->data[pos+1]<<8)|((uint32_t)o->data[pos+2]<<16)|((uint32_t)o->data[pos+3]<<24);unsigned count=o->data[pos+4]|((unsigned)o->data[pos+5]<<8);pos+=6;
 if(count){if(a<MEX_ASM_BASE||a>=0x8000||count>0x8000-a||count>o->end-pos)goto invalid;if(a<first)first=a;unsigned off=a-MEX_ASM_BASE;for(unsigned i=0;i<count;i++,off++){uint8_t bit=1u<<(off&7);if(seen[off>>3]&bit)goto invalid;seen[off>>3]|=bit;data[off]=o->data[pos+i];}r->bytes+=count;if(off>r->span)r->span=off;}
 pos+=count;}
 if(!terminated||first==0x8000||(first&1)||first+1>=0x8000||!(seen[(first+1-MEX_ASM_BASE)>>3]&(1u<<((first+1-MEX_ASM_BASE)&7))))goto invalid;
 r->entry=first;free(o);r->error[0]=0;r->line=0;return 1;
 invalid:free(o);r->bytes=r->span=r->entry=0;return fail(r,"Object rejected: overlap, address outside user RAM, or invalid entry");
}

int mex_assemble_text(const char* source,uint8_t* data,uint8_t* seen,MexAsmResult* r) {return mex_assemble_text_mapped(source,data,seen,r,NULL,0);}
