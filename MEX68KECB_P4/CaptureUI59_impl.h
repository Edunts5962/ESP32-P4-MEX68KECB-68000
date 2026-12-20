// All operations run on the application thread, not the LCD DMA or CPU worker.
static bool captureEnabled59=false,captureIndividual59=false,captureOverlay59=false;
static unsigned captureCount59=0,captureSequence59=0;
static int captureResult59=0;
static char captureDetail59[112]={};
static bool captureFailUI59(const char* detail){
    captureResult59=-1;
    Serial.printf("[CAP59R4] %s\n",detail);
    // Keep numeric FatFs/ESP error codes visible in both languages.
    const char* text=detail;
    if(!en){
        struct Translation {const char* from;const char* to;};
        static const Translation labels[]={
            {"Create session","Creation session"},{"Create folder","Creation dossier"},
            {"Read short session","Lecture session courte"},{"Read session","Lecture session"},
            {"Read folder","Lecture dossier"},{"Protected folder","Dossier protege"},
            {"Folder name is a file","Dossier occupe par un fichier"},
            {"SD not mounted","SD non montee"},{"SD busy","SD occupee"},
            {"Destination not free","Destination occupee"},{"Temporary file not free","Fichier temporaire occupe"},
            {"Open JPEG temporary file","Ouverture fichier JPEG"},{"Write JPEG","Ecriture JPEG"},
            {"SD full or short write","SD pleine ou ecriture incomplete"},{"Sync JPEG","Synchronisation JPEG"},
            {"Close JPEG","Fermeture JPEG"},{"Publish JPEG","Publication JPEG"},
            {"Verify temporary JPEG","Verification JPEG temporaire"},{"Verify saved JPEG","Verification JPEG final"},
            {"JPEG memory allocation","Memoire JPEG insuffisante"},{"JPEG engine init","Initialisation JPEG"},
            {"JPEG encode","Compression JPEG"},{"JPEG invalid output","JPEG invalide"},
            {"Session image limit","Limite images session"},{"Session limit reached","Limite sessions"}};
        for(const auto& item:labels){
            const size_t n=strlen(item.from);
            if(!strncmp(detail,item.from,n)&&(detail[n]==0||detail[n]==' ')){
                snprintf(captureDetail59,sizeof captureDetail59,"%s%s",item.to,detail+n);
                text=nullptr;break;
            }
        }
    }
    if(text)snprintf(captureDetail59,sizeof captureDetail59,"%s",text);
    notice(captureDetail59);return false;
}
static char captureFrameName59[48]={};
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
static uint32_t captureEpochUI59=0;
#endif
static char captureSession59[13]={};
// One volatile JPEG only, retained if SD publication fails. Never counted as saved.
static uint8_t* capturePending59=nullptr;
static size_t capturePendingSize59=0;
static char capturePendingName59[48]={};
static void captureDiscardPending59(){free(capturePending59);capturePending59=nullptr;capturePendingSize59=0;capturePendingName59[0]=0;}
static uint16_t captureBackground59[Capture59::W*Capture59::H];
static bool captureBusy59(){return TapeAudio9::playing||tape46Busy()||basicSending||basicWaitTutor38||captureReady47;}
static bool captureStartUI59(bool individual){
    Serial.printf("[CAP59R4] UI start individual=%u mounted=%u busy=%u jpeg=%u\n",unsigned(individual),unsigned(SafeSD::mounted),unsigned(captureBusy59()),unsigned(Capture59::available()));
    if(capturePending59)return captureFailUI59(tr("Capture RAM : recuperer via Web","RAM capture: recover via Web"));
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
    if(SafeSD::captureWriteLocked59())return captureFailUI59(tr("SD protegee apres erreur : redemarrer","SD read-only after write error; reboot"));
#endif
    if(!SafeSD::mounted)return captureFailUI59(tr("SD non montee","SD not mounted"));
    if(captureBusy59())return captureFailUI59(tr("Terminer le transfert avant capture","Finish transfer before capture"));
    if(!Capture59::available())return captureFailUI59(tr("Encodeur JPEG indisponible","JPEG encoder unavailable"));
    if(captureEnabled59)return false;
    captureSession59[0]=0;captureCount59=0;captureSequence59=0;captureResult59=0;captureDetail59[0]=0;captureIndividual59=individual;
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
    captureEpochUI59=SafeSD::captureEpoch59();
    if(!individual&&!SafeSD::captureStart59(captureSession59,sizeof captureSession59))return captureFailUI59(SafeSD::captureError59());
#endif
    captureEnabled59=true;notice(tr("Capture active","Capture enabled"));return true;
}
static void captureStopUI59(){captureEnabled59=false;captureOverlay59=false;notice(tr("Session terminee","Session finished"));}
static void captureDraw59(){
    captureOverlay59=captureEnabled59&&!calibrating&&!seq.pending&&!offAt;
    if(!captureOverlay59)return;
    const char* name=powerOn?viewId(view):"POWER";
    if(powerOn&&view==DEBUG){static const char* labels[]={"DEBUG_REGISTRES","DEBUG_CODE","DEBUG_MEMOIRE","DEBUG_VUE"};if(debugPage9<4)name=labels[debugPage9];}
    snprintf(captureFrameName59,sizeof captureFrameName59,"%s%s",name,(studioModal||editKind>=0||menu||slide)?"_DIALOG":"");
    Capture59::patch(captureBackground59,gfx::fb,false);
    const uint16_t color=captureResult59<0?red:captureResult59>0?green:blue;
    rect_arrondi(Capture59::X,Capture59::Y,Capture59::W,Capture59::H,5,color);
    rect(Capture59::X+9,Capture59::Y+15,28,21,white);
    rect(Capture59::X+16,Capture59::Y+10,14,6,white);
    disque(Capture59::X+23,Capture59::Y+25,7,color);
    char count[8];if(captureCount59>99)strcpy(count,"99+");else snprintf(count,sizeof count,"%u",captureCount59);
    TypeUI::label(Capture59::X+40,Capture59::Y,46,Capture59::H,count,white,captureCount59>99?POLICE_13:POLICE_20);
}
static void captureTake59(){
    if(!captureOverlay59||!captureEnabled59)return;
    if(capturePending59){captureFailUI59(tr("Capture RAM : recuperer via Web","RAM capture: recover via Web"));return;}
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
    if(SafeSD::captureWriteLocked59()){captureFailUI59(tr("SD protegee apres erreur : redemarrer","SD read-only after write error; reboot"));return;}
#endif
    Serial.printf("[CAP59R4] UI shutter screen=%s session=%s count=%u individual=%u mounted=%u\n",captureFrameName59,captureSession59,captureCount59,unsigned(captureIndividual59),unsigned(SafeSD::mounted));
    if(!SafeSD::mounted){captureFailUI59(tr("SD non montee","SD not mounted"));return;}
    if(captureBusy59()){captureFailUI59(tr("Terminer le transfert avant capture","Finish transfer before capture"));return;}
    // Logical canvas is app-thread owned, separate from LCD DMA buffers.
    if(!Display::ready()||!Display::canvas()){captureFailUI59(tr("Image LCD indisponible","LCD frame unavailable"));return;}
#if defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)
    if(captureEpochUI59!=SafeSD::captureEpoch59()){
        captureStopUI59();captureFailUI59(tr("SD changee : nouvelle session","SD changed: start new session"));return;
    }
    // Fail before allocating JPEG buffers if the active folder cannot be read.
    if(!captureIndividual59&&!SafeSD::captureCheckSession59(captureSession59)){
        captureFailUI59(SafeSD::captureError59());return;
    }
    uint8_t* data=nullptr;size_t n=0;
    bool ok=false;char detail[112]={};
    { CpuTask139::Window parallel(cpu139);
      Serial.printf("[CAP59R4] JPEG encode begin 800x480\n");
      ok=Capture59::encode(Display::canvas(),captureBackground59,data,n);
      Serial.printf("[CAP59R4] JPEG encode result=%u bytes=%u code=%d\n",unsigned(ok),unsigned(n),Capture59::encodeCode59);
      if(!ok)snprintf(detail,sizeof detail,"%s (%d)",Capture59::encodeError59,Capture59::encodeCode59);
      if(ok&&captureIndividual59){
          ok=SafeSD::captureStart59(captureSession59,sizeof captureSession59);captureSequence59=0;
          if(!ok)snprintf(detail,sizeof detail,"%s",SafeSD::captureError59());
      }
      if(ok&&captureSequence59<Capture59::MaxImage){
          char p[100];const unsigned index=++captureSequence59;
          ok=Capture59::imagePath(p,sizeof p,captureSession59,index,captureFrameName59);
          if(ok){ok=SafeSD::captureSave59(p,data,n);if(!ok)snprintf(detail,sizeof detail,"%s",SafeSD::captureError59());}
          else snprintf(detail,sizeof detail,"Invalid capture filename");
          if(ok)++captureCount59;
      }else if(ok){ok=false;snprintf(detail,sizeof detail,"Session image limit");}
      if(!ok&&Capture59::jpeg(data,n)){
          capturePending59=data;capturePendingSize59=n;
          snprintf(capturePendingName59,sizeof capturePendingName59,"%s",captureFrameName59);
          data=nullptr;
          Serial.printf("[CAP59R4] RAM fallback retained screen=%s bytes=%u; download via /captures before reboot\n",capturePendingName59,unsigned(n));
      }
      free(data);
    }
    if(ok){captureResult59=1;captureDetail59[0]=0;dirty=true;notice(tr("Capture enregistree","Capture saved"));Serial.printf("[CAP59R4] saved count=%u session=%s bytes=%u\n",captureCount59,captureSession59,unsigned(n));}
    else captureFailUI59(detail[0]?detail:tr("Echec capture","Capture failed"));
#else
    captureFailUI59("JPEG hardware unavailable on host");
#endif
}
