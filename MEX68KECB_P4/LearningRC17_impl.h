#include "Atlas44.h"
static bool atlasMode44=false, atlasList44=true;
static bool atlasReturnDebug47=false;
static unsigned atlasIndex44=0;
static bool atlasConfirm44=false;
static unsigned atlasConfirmIndex44=0;
static uint32_t atlasConfirmTime44=0;
static uint32_t atlasFocusGeneration45=0;
static bool atlasCurrent45() {
    if(view!=DEBUG || !ready || !mex_is_stopped()) {
        notice(tr("Arreter le MC68000 pour consulter le PC","Stop MC68000 to inspect PC"));
        return false;
    }
    char instruction[128]{
    };
    mex_disassemble(mex_reg(MEX_PC)&0xffffffu,instruction);
    const int index=atlasLookup45(instruction);
    if(index<0){
        notice(tr("Instruction absente de l'atlas","Instruction not in atlas"));
        return false;
    }
    atlasIndex44=unsigned(index);
    atlasMode44=true;
    atlasList44=false;
    atlasConfirm44=false;
    ++atlasFocusGeneration45;
    atlasReturnDebug47=true;
    setView(KNOWLEDGE);
    return true;
}
static bool atlasOpen44(unsigned index){
    if(index>=atlasCount44)return false;
    const auto& item=atlas44[index];
    if(!importFree(item.source,item.filename))return false;
    setView(ASM);
    notice(item.guided?tr("Exemple sensible : utiliser STEP","Sensitive example: use STEP"):tr("Exemple Atlas ouvert ; RAM inchangee","Atlas example opened; RAM unchanged"));
    return true;
}
// Dedicated pages, adapted from the lesson and settings layout.
// This include runs within the existing UI/CPU transaction.
unsigned lesson17=0, knowledge17=0;
bool lessonPicker17=false;

void lessonMove17(int delta) {
    lesson17=unsigned(max(0,min(int(studioExampleCount)-1,int(lesson17)+delta)));
    lessonConfirm17=false;
    dirty=true;
}
void lessonOpen17() {
    if(!lessonConfirm17){
        lessonConfirm17=true;
        notice(tr("Confirmer remplacement du brouillon par exercice", "Confirm replacing draft with lesson"));
        return;
    }
    lessonConfirm17=false;
    if(!studioOpenExample(lesson17))notice(tr("Ouverture exercice refusee","Example import refused"));
}
static char checkpointName51[80]{
};
static bool checkpointBasic51=false, checkpointEntryKnown51=false;
static unsigned checkpointEntry51=0;
static uint32_t checkpointGeneration52=0;
static bool checkpointCompatible52(){
    return mex_checkpoint_available() && checkpointGeneration52==mex_image_generation52() &&
    checkpointBasic51==basicActive() && checkpointName51[0] &&
    !strcmp(checkpointName51,programName) && checkpointEntryKnown51==entryKnown &&
    (!entryKnown||checkpointEntry51==entryPC);
}
bool checkpointSave17() {
    checkpointConfirm17=false;
    if(!ready||basicSending||TapeAudio9::playing||port2Active15||!mex_checkpoint_capture()){
        notice(tr("Capture refusee : STOP / CPU sans faute requis","Capture refused: STOP / fault-free CPU required"));
        return false;
    }
    snprintf(checkpointName51,sizeof checkpointName51,"%s",programName);
    checkpointBasic51=basicActive();
    checkpointEntryKnown51=entryKnown;
    checkpointEntry51=entryPC;
    checkpointGeneration52=mex_image_generation52();
    notice(tr("Etat CPU/RAM capture en RAM volatile","CPU/RAM state captured in volatile RAM"));
    return true;
}
bool checkpointRestore17(bool confirmed,bool discardBasic) {
    if(!discardBasic&&protectBasic49()){
        checkpointConfirm17=false;
        return false;
    }
    if(!ready||!mex_is_stopped()||basicSending||TapeAudio9::playing||port2Active15||!mex_checkpoint_available()){
        checkpointConfirm17=false;
        notice(tr("Restauration indisponible : STOP et capture requis","Restore unavailable: STOP and checkpoint required"));
        return false;
    }
    if(!checkpointCompatible52()){
        checkpointConfirm17=false;
        notice(tr("Capture d'un autre programme : restauration refusee","Checkpoint from another program: restore refused"));
        return false;
    }
    if(!confirmed&&!checkpointConfirm17){
        checkpointConfirm17=true;
        notice(tr("Reouvrir Actions et confirmer restauration CPU/RAM","Reopen Actions and confirm CPU/RAM restore"));
        return false;
    }
    checkpointConfirm17=false;
    if(!mex_checkpoint_restore()){
        notice(tr("Restauration refusee","Checkpoint restore refused"));
        return false;
    }
    forgetRam32();
    debugCompare=false;
    disFollow=true;
    tracePage=0;
    // Same-program checkpoint; any surviving source mapping still verifies RAM bytes.
    // A changed source already invalidates the mapping through the editor.
    terminal.reset();
    termOffset=0;
    inputLen=0;
    input[0]=0;
    cyclesAt=mex_cycles();
    lastRate=millis();
    rate=0;
    notice(tr("Etat restaure a STOP ; historique de trace reinitialise","State restored at STOP; trace history reset"));
    return true;
}
static bool checkpointRequest51(){
    if((!basicActive()&&!protectedObject52())||!checkpointCompatible52()||!mex_is_stopped()){
        notice(tr("Capture compatible et CPU arrete requis","Compatible checkpoint and STOP required"));
        return false;
    }
    requestTransition50(Transition50::Checkpoint);
    return transitionPending50;
}
struct KnowledgeCard17 {
    const char* fr;
    const char* en;
    const char* linesFR[5];
    const char* linesEN[5];
};
static constexpr KnowledgeCard17 knowledgeCards17[]={
    {
        "Registres et modes","Registers and modes", {
            "D0-D7 : registres de donnees 32 bits.","A0-A6 : registres d'adresse ; A7 : pile active.","PC : prochaine instruction ; adresse paire.","SR : mode superviseur, masque IRQ, trace, CCR.","USP et SSP : piles distinctes selon le bit S."
        },{
            "D0-D7: 32-bit data registers.","A0-A6: address registers; A7: active stack.","PC: next instruction; even address.","SR: supervisor mode, IRQ mask, trace, CCR.","USP and SSP: separate stacks selected by S."
        }
    },
    {
        "Instructions et adressage","Instructions and addressing", {
            "MOVE.B / .W / .L : 8 / 16 / 32 bits.","#valeur : immediat ; Dn / An : registres.","(An), (An)+, -(An) : indirect, auto-index.","d(An), d(PC) : deplacement relatif.","BSR / JSR : appel ; RTS : retour."
        },{
            "MOVE.B / .W / .L: 8 / 16 / 32 bits.","#value: immediate; Dn / An: registers.","(An), (An)+, -(An): indirect, auto-index.","d(An), d(PC): relative displacement.","BSR / JSR: call; RTS: return."
        }
    },
    {
        "Memoire et bus","Memory and bus", {
            "Bus d'adresse 24 bits ; donnees big endian.","RAM MEX : $000000-$007FFF (32 Kio).","ROM TUTOR : $008000-$00BFFF (16 Kio).","Mots et longs : adresse paire obligatoire.","Editer uniquement la RAM a STOP."
        },{
            "24-bit address bus; big-endian data.","MEX RAM: $000000-$007FFF (32 KiB).","TUTOR ROM: $008000-$00BFFF (16 KiB).","Words and longs require even addresses.","Edit RAM only at STOP."
        }
    },
    {
        "Flags et exceptions","Flags and exceptions", {
            "CCR : X extension, N signe, Z zero.","V debordement signe, C retenue.","IPL : masque des interruptions dans SR.","Exception : sauvegarde SR/PC sur pile superviseur.","RTE : retour d'exception ; ne pas confondre RTS."
        },{
            "CCR: X extend, N negative, Z zero.","V signed overflow, C carry.","IPL: interrupt mask in SR.","Exception: SR/PC saved on supervisor stack.","RTE: exception return; distinct from RTS."
        }
    },
    {
        "TUTOR et peripheriques","TUTOR and peripherals", {
            "ACIA1 : console historique ; ACIA2 : port hote.","PI/T : ports paralleles et temporisateur.","TUTOR 1.3 et Tiny BASIC : ROM privees requises.","S-Record : transfert de donnees avec controle.","Cassette virtuelle : sources, pas FSK authentique."
        },{
            "ACIA1: historical console; ACIA2: host port.","PI/T: parallel ports and timer.","TUTOR 1.3 and Tiny BASIC: private ROMs required.","S-Record: checksummed data transfer.","Virtual tape: source storage, not authentic FSK."
        }
    }
};
#include "LearningCenter47_impl.h"
void drawPages17() {
    if(view==LEARN||view==KNOWLEDGE){
        drawLearning47();
        return;
    }
    if(view==SETTINGS){
        if(settingsPage18)drawSettings18();
        else drawSettingsHub462();
        return;
    }
    const auto items=NavRC45::menu(unsigned(view),false);
    for(unsigned i=0;i<items.count;++i){
        const auto& item=items.items[i];
        button(14+(i%2)*390,88+(i/2)*66,378,58,en?item.en:item.fr);
    }
    if(view==MAINTENANCE)TypeUI::bounded(14,410,772,tr("Diagnostic et calibration manuels.","Manual diagnostics and calibration."),mint,POLICE_18);
}
void tapPages17(int x,int y) {
    if(view==LEARN||view==KNOWLEDGE){
        tapLearning47(x,y);
        return;
    }
    if(view==SETTINGS){
        if(settingsPage18)tapSettings18(x,y);
        else tapSettingsHub462(x,y);
        return;
    }
    const auto items=NavRC45::menu(unsigned(view),false);
    for(unsigned i=0;i<items.count;++i)if(studioHit(x,y,14+(i%2)*390,88+(i/2)*66,378,58)){
        menuActionRC45(items.items[i].action);
        return;
    }
}
