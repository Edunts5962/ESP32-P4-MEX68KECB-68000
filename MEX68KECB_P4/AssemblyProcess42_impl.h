#include "AssemblyProfile42.h"
static unsigned processTab42=0;
static unsigned tutorRow42=0;
static unsigned architectureDetail42=0;
// Deliberately manual: never reset, run, or inject a command merely by choosing a route.
bool openTutorAsm42(){
    if(!ready||!powerOn||basicActive()||basicSending||basicWaitTutor38||(strcmp(programName,"TUTOR")&&strcmp(programName,"TUTOR 1.3"))){
        notice(tr("Revenir a TUTOR avant assemblage","Return to TUTOR before assembly"));return false;
    }
    setView(TERM);termAscii=false;keyboard=true;termHelp=false;
    if(!inputLen)recall133("MM 1400;DI");
    notice(tr("Verifier invite TUTOR et adresse avant ENTER","Check TUTOR prompt and address before ENTER"));
    return true;
}
// Source line is only copied to the editable terminal field. ENTER remains explicit.
bool tutorLine42(unsigned row,char* out,size_t cap){
    if(!freeEditor||row>=freeEditor->rows()||!cap)return false;
    const char* a=freeEditor->draft.text+freeEditor->rowStart(row);
    const char* z=a;while(*z&&*z!='\n')++z;
    while(a<z&&(*a==' '||*a=='\t'))++a;
    while(z>a&&(z[-1]==' '||z[-1]=='\t'||z[-1]=='\r'))--z;
    size_t n=size_t(z-a);if(!n||n>=cap)return false;
    memcpy(out,a,n);out[n]=0;return true;
}
bool prepareTutorLine42(){
    char line[sizeof input]{};line[0]=' ';
    if(!tutorLine42(tutorRow42,line+1,sizeof line-1)||Assembly42::tutor(line).line){notice(tr("Ligne a adapter; aucune transmission","Adapt line; nothing sent"));return false;}
    if(inputLen){notice(tr("Terminer la saisie terminal avant de copier","Finish terminal input before copying"));return false;}
    if(!openTutorAsm42())return false;
    selectAsmProfile42(1);recall133(line);
    notice(tr("Verifier le contexte MM avant ENTER","Verify MM context before ENTER"));return true;
}
void drawProcess42(){
    button(12,56,190,42,tr("Assemblage","Assembly"),processTab42==0?green:blue);
    button(208,56,190,42,tr("Architecture","Architecture"),processTab42==1?green:blue);
    button(404,56,190,42,tr("Guide TUTOR","TUTOR guide"),processTab42==2?green:blue);
    button(600,56,188,42,tr("Fichiers","Files"),processTab42==3?green:blue);
    if(processTab42==3){
        TypeUI::label(12,105,776,36,tr("Source et code objet : deux parcours distincts","Source and object code: two distinct routes"),mint,POLICE_22);
        button(12,150,380,54,".ASM / .BAS");button(408,150,380,54,".S19 / .SREC");
        TypeUI::label(12,213,380,30,tr("Ouvrir, editer, assembler / interpreter","Open, edit, assemble / interpret"),white,POLICE_16);
        TypeUI::label(408,213,380,30,tr("Verifier, charger, arreter au PC","Verify, load, halt at PC"),white,POLICE_18);
        TypeUI::label(12,258,776,32,tr(".BIN : adresse et format requis; pas de chargeur brut nouveau",".BIN: address and format required; no new raw loader"),amber,POLICE_18);
        TypeUI::label(12,299,776,32,tr("Profils : asm/tutor, asm/resident, asm/modern, asm/common","Profiles: asm/tutor, asm/resident, asm/modern, asm/common"),white,POLICE_18);
        TypeUI::label(12,340,776,32,tr("Dossiers facultatifs; fichiers existants conserves","Optional folders; existing files preserved"),mint,POLICE_18);
        button(12,402,380,42,tr("Ouvrir source ASM","Open ASM source"));
        button(408,402,380,42,tr("Ouvrir code objet S19","Open S19 object"));return;
    }
    if(processTab42==2){
        TypeUI::label(12,109,776,34,tr("Assembler avec la ROM historique","Assemble with the historical ROM"),mint,POLICE_22);
        TypeUI::label(12,150,776,32,tr("1. Ouvrir TUTOR : MM adresse;DI puis ENTER","1. Open TUTOR: MM address;DI then ENTER"),white,POLICE_18);
        TypeUI::label(12,184,776,32,tr("2. Copier une instruction (espace initial), ENTER","2. Copy instruction (leading space), then ENTER"),white,POLICE_18);
        char line[120]{}, label[120];tutorLine42(tutorRow42,line,sizeof line);
        snprintf(label,sizeof label,"L%u | %.90s",tutorRow42+1,freeEditor?freeEditor->draft.name:"-");
        TypeUI::bounded(15,226,770,label,mint,POLICE_18);
        rect(12,250,776,44,panel);TypeUI::bounded(20,259,760,*line?line:"-",white,POLICE_22);
        button(12,305,110,42,"<");button(130,305,110,42,">");
        button(250,305,538,42,tr("Preparer la ligne dans TUTOR","Prepare line in TUTOR"),green);
        TypeUI::label(12,355,776,28,tr("3. Quitter MM, verifier MD;DI, puis GO ou DEBUG","3. Exit MM, verify MD;DI, then GO or DEBUG"),white,POLICE_18);
        button(12,402,380,42,tr("Ouvrir terminal","Open terminal"));
        button(408,402,380,42,tr("DEBUG : fixer entree","DEBUG: set entry"));return;
    }
    if(processTab42==1){
        button(20,113,245,48,"Studio TUTOR");button(277,113,245,48,"Studio ASM");button(534,113,245,48,"Studio BASIC");
        TypeUI::label(16,172,255,36,"ACIA 1 / RS-232",mint,POLICE_18);
        TypeUI::label(272,172,255,36,tr("ClownAssembler > RAM","ClownAssembler > RAM"),amber,POLICE_18);
        TypeUI::label(528,172,255,36,"ACIA 1 / RS-232",mint,POLICE_18);
        // Routes are shown above the emulated board; ClownAssembler writes RAM,
        // never the TUTOR ROM. ACIA1 is shared by the two historical terminals.
        trait(142,202,142,214,2,mint);trait(656,202,656,214,2,mint);
        trait(400,202,400,208,2,amber);trait(400,208,650,208,2,amber);trait(650,208,650,215,2,amber);
        rect(20,216,760,148,panel);
        TypeUI::label(20,220,760,32,tr("Carte Motorola emulee dans ESP32-P4","Motorola board emulated inside ESP32-P4"),white,POLICE_22);
        button(32,262,230,62,"MC68000 / Musashi",green);
        button(285,262,230,62,"ROM TUTOR 1.3");button(538,262,230,62,"RAM 32 Kio");
        TypeUI::label(25,328,750,28,tr("Tiny BASIC en RAM | ACIA 2 : hote | SD : fichiers","Tiny BASIC in RAM | ACIA 2: host | SD: files"),mint,POLICE_18);
        const char* detail[]={tr("Tout est local sur ESP32-P4","Everything is local on ESP32-P4"),tr("Musashi execute les instructions du MC68000","Musashi executes MC68000 instructions"),tr("ROM : moniteur et assembleur interactif TUTOR","ROM: monitor and interactive TUTOR assembler"),tr("RAM : Tiny BASIC ou code objet, pas la ROM","RAM: Tiny BASIC or object code, not ROM")};
        TypeUI::label(12,377,776,34,detail[architectureDetail42],white,POLICE_18);
        return;
    }
    const char* labels[]={"TUTOR","ClownAssembler",tr("Resident","Resident")};
    const char* routes[]={tr("ACIA 1 / ROM 68000","ACIA 1 / 68000 ROM"),tr("Natif ESP32-P4","Native ESP32-P4"),tr("Non disponible","Unavailable")};
    for(unsigned i=0;i<3;++i){
        int x=12+int(i)*260;
        button(x,110,252,48,labels[i],processChoice42==i?green:blue);
        TypeUI::label(x,164,252,28,routes[i],i==2?amber:mint,POLICE_16);
        trait(x+126,195,x+126,218,2,mint);
    }
    trait(138,218,658,218,2,mint);trait(398,218,398,235,2,mint);
    button(142,235,516,42,tr("Code machine / RAM MC68000","Machine code / MC68000 RAM"),panel);
    trait(398,277,398,290,2,mint);
    button(142,290,516,42,tr("Debogueur commun","Common debugger"),green);
    if(processChoice42==0){
        auto c=Assembly42::tutor(freeEditor?freeEditor->draft.text:nullptr);char b[100];
        if(c.line)snprintf(b,sizeof b,"%s %u: %s",tr("Adapter ligne","Adapt line"),c.line,en?c.reason:Assembly42::reasonFR(c.reason));
        else snprintf(b,sizeof b,"%s",tr("Structure plausible : verifier dans TUTOR","Plausible structure: verify in TUTOR"));
        TypeUI::bounded(15,340,770,b,amber,POLICE_18);
        TypeUI::label(12,366,776,28,tr("Saisie manuelle MM adresse;DI, puis instructions","Manual MM address;DI, then instructions"),white,POLICE_18);
    }else if(processChoice42==1){
        TypeUI::label(12,340,776,28,tr("Source ASM > assemblage > chargement RAM > execution","ASM source > assembly > RAM load > execution"),white,POLICE_18);
        TypeUI::label(12,366,776,28,tr("Verifier le dialecte avec le moteur natif","Check dialect with the native assembler"),mint,POLICE_18);
    }else{
        TypeUI::label(12,340,776,28,tr("Binaire historique et licence a retrouver","Historical binary and license required"),amber,POLICE_18);
        TypeUI::label(12,366,776,28,tr("Compatibilite RAM non qualifiee","RAM compatibility not qualified"),white,POLICE_18);
    }
    button(12,402,245,42,tr("Retour ASM","Back to ASM"));
    button(267,402,521,42,processChoice42==0?tr("Choisir TUTOR / guide","Choose TUTOR / guide"):processChoice42==1?tr("Ouvrir Studio ASM","Open Studio ASM"):tr("Indisponible","Unavailable"),processChoice42==2?panel:green);
}
void tapProcess42(int x,int y){
    if(y>=56&&y<98)processTab42=x<205?0:x<402?1:x<598?2:3;
    else if(processTab42==3&&((y>=150&&y<204)||(y>=402&&y<444))){if(x<400)openEditorFiles38(false,false);else{setView(FILES);fileRoot(2);}}
    else if(processTab42==2){
        if(y>=305&&y<347){if(x<125){if(tutorRow42)--tutorRow42;}else if(x<245){if(freeEditor&&tutorRow42+1<freeEditor->rows())++tutorRow42;}else prepareTutorLine42();}
        else if(y>=402&&y<444){if(x<400)openTutorAsm42();else if(ready&&mex_is_stopped()&&!basicActive()&&!basicSending&&!basicWaitTutor38){setView(DEBUG);openEdit(EDIT_ENTRY);}else notice(tr("Arreter CPU puis choisir entree","Stop CPU then choose entry"));}
    }
    else if(processTab42==0&&y>=110&&y<192)processChoice42=unsigned(x<268?0:x<528?1:2);
    else if(processTab42==0&&y>=235&&y<277)notice(tr("RAM: code machine charge aux adresses verifiees","RAM: machine code loaded at verified addresses"));
    else if(processTab42==0&&y>=290&&y<332)notice(tr("DEBUG: execution commune apres chargement valide","DEBUG: common execution after valid load"));
    else if(processTab42==0&&y>=402&&y<444){if(x<260)setView(ASM);
        else if(processChoice42==1){selectAsmProfile42(0);setView(ASM);}
        else if(processChoice42==0){selectAsmProfile42(1);processTab42=2;notice(tr("Profil TUTOR actif pour cette source","TUTOR profile active for this source"));}}
    else if(processTab42==1&&y>=113&&y<161){if(x<270)openTutorAsm42();else setView(x<530?ASM:BASIC);}
    else if(processTab42==1&&y>=262&&y<324)architectureDetail42=x<270?1:x<530?2:3;
    dirty=true;
}
