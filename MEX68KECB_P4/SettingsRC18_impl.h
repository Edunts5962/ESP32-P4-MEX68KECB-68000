// inspired settings families, without changing board or Flash policy.
void saveSetting();
void autosaveToggle18() {
    // Compatibility action: program writes are exclusively explicit SD saves.
    autosaveEnabled=false;
    Serial.printf("[FLASH56] auto=0 (manual SD only)\n");
    notice(tr("Sauvegarde manuelle SD uniquement","Manual SD save only"));
}
void markLcd18() {
    lcdMarkAt18=millis();
    ++lcdMarkCount18;
    Serial.printf("[LCD18] USER_OBSERVED_FLASH n=%lu ms=%lu auto=%u view=%s flashOps=%lu scan=%lu\n",
    (unsigned long)lcdMarkCount18,(unsigned long)lcdMarkAt18,unsigned(autosaveEnabled),
    viewId(view),(unsigned long)resources.flash.count,(unsigned long)Display::scanEvents());
    resourceReport("USER_OBSERVED_FLASH");
    notice(tr("Observation LCD marquee (manuelle)","LCD observation marked (manual)"));
}
void cycleRefresh18() {
    debugRefreshMs=debugRefreshMs==250?500:debugRefreshMs==500?1000:250;
    Serial.printf("[LCD52] debug_ms=%lu\n",(unsigned long)debugRefreshMs);
    dirty=true;
}
void drawSettings18() {
    char line[180];
    const auto text=[&](int y,const char* s){
        TypeUI::bounded(22,y,756,s,mint,POLICE_22);
    };
    button(14,79,190,42,tr("Retour","Back"));
    const char* names[]={
        "",tr("Wi-Fi / Web","Wi-Fi / Web"),tr("Navigation / vitesse","Navigation / speed"),tr("Configuration RAM / ROM","RAM / ROM configuration"),tr("Memoire / ressources","Memory / resources"),tr("Captures d'ecran","Screenshots")
    };
    TypeUI::bounded(220,90,560,names[settingsPage18],white,POLICE_22);
    rect_arrondi(14,132,772,190,7,panel);
    switch(settingsPage18) {
        case 1:
        snprintf(line,sizeof line,"Wi-Fi boot: %s | Radio: %s%s",wifiBoot?"ON":"OFF",radio?"ON":"OFF",wifiRecovery39?" (panic recovery)":"");
        text(145,line);
        snprintf(line,sizeof line,"Web: %s | IP: %s",webUp?"ON":"OFF",radio?WiFi.localIP().toString().c_str():"-");
        text(181,line);
        text(217,tr("STA prive ; changement au prochain redemarrage.","Private STA; change applies after reboot."));
        text(253,tr("Acces local seulement. Aucun secret affiche.","Local access only. No credentials displayed."));
        button(14,340,378,54,wifiBoot?tr("Wi-Fi au demarrage OFF*","Wi-Fi boot OFF*"):"Wi-Fi boot ON*");
        break;
        case 2:
        text(145,pageGestures18?tr("Balayage en-tete : ON","Header swipe: ON"):tr("Balayage en-tete : OFF","Header swipe: OFF"));
        snprintf(line,sizeof line,"DEBUG refresh: %lu ms",(unsigned long)debugRefreshMs);
        text(181,line);
        text(217,tr("Tiroirs et gestes locaux toujours disponibles.","Drawers and local gestures remain available."));
        text(253,tr("Reglages volatils, sans ecriture Flash.","Volatile settings, no Flash write."));
        button(14,340,378,54,tr("Balayage ON / OFF","Swipe ON / OFF"));
        button(408,340,378,54,tr("Cadence DEBUG","DEBUG refresh"));
        break;
        case 3:
        text(145,"RAM 32 KiB: $000000-$007FFF");
        text(181,"ROM 16 KiB: $008000-$00BFFF");
        text(217,ready?tr("Moteur MC68000 initialise","MC68000 engine initialized"):tr("TUTOR non initialise","TUTOR not initialized"));
        text(253,tr("ROM privee TUTOR 1.3 ; carte memoire fixe.","Private TUTOR 1.3 ROM; fixed memory map."));
        button(14,340,378,54,tr("Inspecter RAM","Inspect RAM"));
        button(408,340,378,54,tr("Inspecter ROM","Inspect ROM"));
        break;
        case 5:
        snprintf(line,sizeof line,"%s | %s | %u %s",captureEnabled59?"ON":"OFF",captureSession59,captureCount59,tr("images","images"));
        text(145,line);
        text(181,capturePending59?tr("JPEG de secours en RAM : telecharger avant reboot","RAM backup JPEG: download before reboot"):tr("JPEG 800 x 480 - sauvegarde immediate SD","JPEG 800 x 480 - immediate SD save"));
        text(217,tr("Galerie, ZIP et nettoyage : portail Web","Gallery, ZIP and cleanup: Web portal"));
        text(253,!Capture59::available()?tr("Encodeur JPEG indisponible","JPEG encoder unavailable"):captureResult59<0?captureDetail59:captureResult59>0?tr("Derniere capture enregistree et verifiee","Last capture saved and verified"):tr("Appuyer sur le bouton photo de chaque ecran","Tap camera on each screen"));
        if(captureEnabled59)button(14,340,772,54,tr("Terminer les captures","Finish captures"));
        else {
            button(14,340,378,54,tr("Session groupee (conseille)","Grouped session (recommended)"));
            button(408,340,378,54,tr("Mode individuel","Single capture mode"));
        }
        break;
        case 4:
        snprintf(line,sizeof line,"Internal free: %lu B",(unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
        text(145,line);
        snprintf(line,sizeof line,"PSRAM free: %lu B",(unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
        text(181,line);
        snprintf(line,sizeof line,"Flash cfg/phys: %lu/%lu MiB",(unsigned long)(flashConfigured>>20),(unsigned long)(flashPhysical>>20));
        text(217,line);
        snprintf(line,sizeof line,"LCD marks: %lu | Flash writes: %lu",(unsigned long)lcdMarkCount18,(unsigned long)resources.flash.count);
        text(253,line);
        button(14,340,378,54,"Diagnostic Center");
        button(408,340,378,54,tr("Rapport serie","Serial report"));
        break;
    }
}
void tapSettings18(int x,int y) {
    if(studioHit(x,y,14,79,190,42)){
        settingsPage18=0;
        return;
    }
    const bool left=studioHit(x,y,14,340,378,54),right=studioHit(x,y,408,340,378,54);
    if(settingsPage18==5){
        if(captureEnabled59&&y>=340&&y<394)captureStopUI59();
        else if(left||right)captureStartUI59(right);
        return;
    }
    if(settingsPage18==1&&left)menuActionRC45(NavRC45::Action::WifiBoot);
    if(settingsPage18==2){
        if(left)pageGestures18=!pageGestures18;
        else if(right)cycleRefresh18();
    }
    if(settingsPage18==3&&(left||right)){
        setView(MEM);
        memoryJump(left?0u:0x8000u);
    }
    if(settingsPage18==4){
        if(left)setView(DIAG);
        else if(right){
            resourceReport("MANUAL18");
            notice(tr("Rapport serie | 115200 bauds","Serial report | 115200 baud"));
        }
    }
}

// shared category and hit geometry; no drawer duplication.
static const NavRC45::Item settingsInterface462[]={
    {
        NavRC45::A::Calibrate,"Etalonnage tactile","Touch calibration"
    },
    {
        NavRC45::A::Language,"Francais / English","French / English"
    },
    {
        NavRC45::A::NavigationPage,"Navigation / vitesse","Navigation / speed"
    }
};
static const NavRC45::Item settingsConnections462[]={
    {
        NavRC45::A::WifiPage,"Wi-Fi / Web","Wi-Fi / Web"
    }
};
static const NavRC45::Item settingsStorage462[]={
    {
        NavRC45::A::Files,"Fichiers SD","SD files"
    },{
        NavRC45::A::MountToggle,"Monter / demonter SD","Mount / unmount SD"
    },
    {
        NavRC45::A::FileInfo24,"Espace SD","SD space"
    },{
        NavRC45::A::Autosave,"Politique de sauvegarde","Save policy"
    }
};
static const NavRC45::Item settingsEmu462[]={
    {
        NavRC45::A::RomPage,"Configuration RAM / ROM","RAM / ROM configuration"
    }
};
static const NavRC45::Item settingsMaint462[]={
    {
        NavRC45::A::Maintenance,"Diagnostic / maintenance","Diagnostics / maintenance"
    },
    {
        NavRC45::A::ResourcePage,"Memoire / ressources","Memory / resources"
    },{
        NavRC45::A::PowerOff,"POWER OFF","POWER OFF"
    }
};
static NavRC45::List settingsItems462(){
    switch(settingsFamily462){
        case 1:return NavRC45::list(settingsInterface462);
        case 3:return NavRC45::list(settingsConnections462);
        case 4:return NavRC45::list(settingsStorage462);
        case 5:return NavRC45::list(settingsEmu462);
        case 6:return NavRC45::list(settingsMaint462);
        default:return {
            nullptr,0
        };
    }
}
// a persistent category rail, shared geometry for drawing and hit testing.
static constexpr int settingsRailX61=14, settingsRailW61=220, settingsRailY61=64, settingsRailStep61=56;
static constexpr int settingsActionX61=250, settingsActionW61=536, settingsActionY61=112, settingsActionStep61=51;
static void drawSettingsHub462(){
    const char* names[]={
        tr("Interface","Interface"),"Audio",tr("Connexions","Connections"),tr("Stockage","Storage"),tr("Emulation","Emulation"),"Maintenance"
    };
    for(unsigned i=0;i<6;++i){
        const int y=settingsRailY61+int(i)*settingsRailStep61;
        rect_arrondi(settingsRailX61,y,settingsRailW61,50,6,settingsFamily462==i+1?green:blue);
        TypeUI::label(settingsRailX61+4,y,settingsRailW61-8,50,names[i],white,POLICE_22);
    }
    button(settingsRailX61,400,settingsRailW61,48,tr("Retour","Back"));
    if(!settingsFamily462){
        TypeUI::bounded(settingsActionX61,77,settingsActionW61,tr("Choisir une categorie","Choose a category"),mint,POLICE_30);
        TypeUI::bounded(settingsActionX61,140,settingsActionW61,tr("Interface : langue, tactile, captures","Interface: language, touch, screenshots"),white,POLICE_18);
        TypeUI::bounded(settingsActionX61,184,settingsActionW61,tr("Stockage : fichiers et carte SD","Storage: files and SD card"),white,POLICE_18);
        TypeUI::bounded(settingsActionX61,228,settingsActionW61,tr("Maintenance : diagnostic et ressources","Maintenance: diagnostics and resources"),white,POLICE_18);
        TypeUI::bounded(settingsActionX61,398,settingsActionW61,MEX_IDENTITY,mint,POLICE_16);
        return;
    }
    TypeUI::bounded(settingsActionX61,76,settingsActionW61,names[settingsFamily462-1],mint,POLICE_30);
    if(settingsFamily462==2){
        char vol[32];
        snprintf(vol,sizeof vol,"Volume : %u%%",TapeAudio9::volume);
        TypeUI::bounded(settingsActionX61,125,settingsActionW61,vol,white,POLICE_22);
        button(250,177,250,58,"- 10%");
        button(536,177,250,58,"+ 10%");
        rect_arrondi(250,280,536,20,4,panel);
        rect_arrondi(250,280,536*int(TapeAudio9::volume)/100,20,4,green);
        return;
    }
    const auto items=settingsItems462();
    for(unsigned i=0;i<items.count;++i)button(settingsActionX61,settingsActionY61+int(i)*settingsActionStep61,settingsActionW61,47,en?items.items[i].en:items.items[i].fr);
    if(settingsFamily462==1)button(settingsActionX61,settingsActionY61+3*settingsActionStep61,settingsActionW61,47,tr("Captures d'ecran","Screenshots"));
    if(settingsFamily462==4){
        button(settingsActionX61,settingsActionY61+4*settingsActionStep61,settingsActionW61,47,tr("Studio Cassette","Tape Studio"));
        button(settingsActionX61,settingsActionY61+5*settingsActionStep61,settingsActionW61,47,k46&&k46->fast?tr("K7 : Rapide","Tape: Fast"):tr("K7 : Vintage","Tape: Vintage"));
    }
}
static void tapSettingsHub462(int x,int y){
    for(unsigned i=0;i<6;++i)if(studioHit(x,y,settingsRailX61,settingsRailY61+int(i)*settingsRailStep61,settingsRailW61,50)){
        settingsFamily462=i+1;
        return;
    }
    if(studioHit(x,y,settingsRailX61,400,settingsRailW61,48)){
        if(settingsFamily462)settingsFamily462=0;
        else setView(HOME);
        return;
    }
    if(settingsFamily462==2){
        int v=int(TapeAudio9::volume);
        if(studioHit(x,y,250,177,250,58))v-=10;
        else if(studioHit(x,y,536,177,250,58))v+=10;
        else if(studioHit(x,y,250,266,536,48))v=(x-250)*100/535;
        else return;
        TapeAudio9::volume=unsigned(max(0,min(100,v)));
        return;
    }
    if(settingsFamily462==1&&studioHit(x,y,settingsActionX61,settingsActionY61+3*settingsActionStep61,settingsActionW61,47)){
        settingsPage18=5;
        return;
    }
    const auto items=settingsItems462();
    for(unsigned i=0;i<items.count;++i)if(studioHit(x,y,settingsActionX61,settingsActionY61+int(i)*settingsActionStep61,settingsActionW61,47)){
        menuActionRC45(items.items[i].action);
        return;
    }
    if(settingsFamily462==4&&studioHit(x,y,settingsActionX61,settingsActionY61+4*settingsActionStep61,settingsActionW61,47))setView(TAPE);
    if(settingsFamily462==4&&studioHit(x,y,settingsActionX61,settingsActionY61+5*settingsActionStep61,settingsActionW61,47)&&tape46Ensure()){
        k46->fast=!k46->fast;
        k46->confirmOp=0;
    }
}
