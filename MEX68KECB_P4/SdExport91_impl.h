// explicit, create-new-only export, never touches ROM or existing files.
bool exportSd91(bool basic){
    if(!SafeSD::mounted||TapeAudio9::playing||basicSending||(ready&&!mex_is_stopped())){
        notice(tr("SD : STOP CPU/audio requis","SD: STOP CPU/audio required"));
        return false;
    }
    const char* source=basic?basicCanonical34():(freeEditor?freeEditor->draft.text:nullptr);
    if(!source||!*source){
        notice(tr("Source vide","Empty source"));
        return false;
    }
    // A new name each attempt, no replacement even across reboot.
    char path[80];
    snprintf(path,sizeof(path),"/MEX68K/%s/EXP%08lX.%s",basic?"basic":"asm",(unsigned long)millis(),basic?"BAS":"ASM");
    bool ok=SafeSD::saveNewSource(path,source,strlen(source));
    if(ok){
        notice(path);
    }
    else notice(tr("SD echec : dossier absent, nom existant ou erreur FAT; aucun formatage","SD failed: missing folder, existing name or FAT error; no format"));
    return ok;
}
void exportSdConfirm91(bool basic){
    static uint32_t confirmedAt=0;
    static bool previousBasic=false;
    uint32_t now=millis();
    if(confirmedAt&&previousBasic==basic&&uint32_t(now-confirmedAt)<10000u){
        confirmedAt=0;
        exportSd91(basic);
        return;
    }
    confirmedAt=now?now:1;
    previousBasic=basic;
    notice(tr("Reouvrir menu et confirmer Export SD (nouveau)","Reopen menu and confirm Export SD (new)"));
}
