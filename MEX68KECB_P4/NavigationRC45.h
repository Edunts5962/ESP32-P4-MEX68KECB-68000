#pragma once
#include <stddef.h>
#include <stdint.h>
#include "StudioIcons40.h"
// Port of the drawer contract in Southern Cross P4 Navigation.h.
// Keep menu presentation and touch hit-testing on the same table.
// Screen IDs preserve the existing MEX Web API; never reorder the View enum.
namespace NavRC45 {
    enum Screen : unsigned {
        Home, Term, Asm, Debug, Mem, Basic, Files, Diag, Tape, Learn, Knowledge, Settings, Maintenance, Extensions36, Board36, Process42, ScreenCount };
    enum class Action : uint8_t {
        Home, Term, Asm, Debug, Mem, Basic, Files, Diag, Tape, Learn, Knowledge, Settings, Maintenance,
        Reset, CpuToggle, Calibrate, PowerOff, Keyboard, TutorHelp,
        NewAsm, SaveFlash, SearchLibrary, PcSource, Select, Copy, Cut, Paste,
        StopCpu, SaveSd, Trace, Watch, Stack, Irq, PcMemory, SpMemory,
        RomStart, RamStart, Columns, PrevPage, NextPage,
        NewBasic, StartBasic, BasicFiles, SaveBasic,
        Root, Parent, Refresh, Sort, Recent, Favorites, Search, OpenFile, FlashLibrary,
        MountToggle, Language, WifiBoot, TapeFiles, StopTape, LessonPrev, LessonNext, LessonOpen, LessonCheck, CheckpointSave, CheckpointRestore, WifiPage, NavigationPage, RomPage, ResourcePage, Autosave, MarkLcd, TermFirst, TermLast, StepOut23, SerialReport24, FileInfo24, ManageFiles26, RecoverSource28, Extensions36, Board36, BasicHelp39, ReturnTutor39, TermMode40, EditorTools40, Process42, AtlasPc45, OpenSd46, TapeRange46, TutorSave46, TutorLoad46, TapeHelp461, HelpHub461, SettingsBack462, OpenBasicTape47, SaveBasicTape47, LearnHome47, TerminalHelp47
    };
    struct Item {
        Action action;
        const char* fr;
        const char* en;
    };
    struct List {
        const Item* items;
        unsigned count;
    };
    template<size_t N> constexpr List list(const Item (&v)[N]) {
        return {
            v, N
        };
    }
    using A = Action;
    // Common pages retain the order of . Extensions Z80 are excluded;
    // BASIC and cassette are MEX-specific additions. Settings has its own hub.
    inline constexpr Item main[] = {
        {
            A::Home,"Retour accueil","Back to home"
        }, {
            A::Term,"Studio TUTOR","Studio TUTOR"
        },
        {
            A::Asm,"Studio ASM","Studio ASM"
        }, {
            A::Basic,"Studio BASIC","Studio BASIC"
        },
        {
            A::Debug,"Débogueur","Debugger"
        }, {
            A::Tape,"Studio Cassette","Tape Studio"
        },
        {
            A::Learn,"Apprendre","Learn"
        }, {
            A::Settings,"Paramètres","Settings"
        }
    };
    inline constexpr Item home[] = {
        {
            A::PowerOff,"Eteindre","Power off"
        }, {
            A::Diag,"Diagnostic materiel","Hardware diagnostics"
        }
    };
    inline constexpr Item editor[] = {
        {
            A::EditorTools40,"Outils d'edition","Editing tools"
        }, {
            A::SearchLibrary,"Rechercher dans le code","Find in code"
        },
        {
            A::PcSource,"Retrouver le code charge","Find loaded source"
        }, {
            A::OpenSd46,"Importer depuis SD","Import from SD"
        },
        {
            A::SaveSd,"Exporter vers SD","Export to SD"
        }, {
            A::RecoverSource28,"Recuperer un fichier SD","Recover SD file"
        }
    };
    inline constexpr Item debug[] = {
        {
            A::AtlasPc45,"Aide instruction au PC","Help for instruction at PC"
        },
        {
            A::Watch,"Points d'arrêt / Watch","Breakpoints / Watch"
        }, {
            A::Trace,"Trace","Trace"
        },
        {
            A::Stack,"Pile USP / SSP","USP / SSP stack"
        }, {
            A::Irq,"Interruptions","Interrupts"
        },
        {
            A::CheckpointSave,"Etat CPU/RAM (sauver)","Save CPU/RAM state"
        }, {
            A::CheckpointRestore,"Etat CPU/RAM (restaurer)","Restore CPU/RAM state"
        },
        {
            A::StepOut23,"STEP OUT","STEP OUT"
        }, {
            A::LessonCheck,"Vérifier exercice","Check exercise"
        },
        {
            A::TutorSave46,"Sauver code machine sur K7","Save machine code to tape"
        }
    };
    inline constexpr Item memory[] = {
        {
            A::PcMemory,"Adresse PC","PC address"
        }, {
            A::SpMemory,"Adresse SP","SP address"
        },
        {
            A::RomStart,"Début ROM","ROM start"
        }, {
            A::RamStart,"Début RAM","RAM start"
        },
        {
            A::Columns,"8 / 16 octets","8 / 16 bytes"
        }, {
            A::PrevPage,"Page précédente","Previous page"
        },
        {
            A::NextPage,"Page suivante","Next page"
        }, {
            A::Debug,"Débogueur","Debugger"
        }
    };
    inline constexpr Item terminal[] = {
        {
            A::TutorSave46,"Sauvegarder sur K7","Save to tape"
        }, {
            A::TutorLoad46,"Charger depuis K7","Load from tape"
        }
    };
    inline constexpr Item terminalBasic39[] = {
        {
            A::OpenBasicTape47,"Ouvrir un BASIC sur K7","Open BASIC from tape"
        },
        {
            A::SaveBasicTape47,"Sauvegarder le BASIC","Save BASIC"
        },
        {
            A::TermMode40,"Clavier / saisie","Keyboard / input"
        }
    };
    inline constexpr Item files[] = {
        {
            A::Recent,"Fichiers récents","Recent files"
        },
        {
            A::Refresh,"Actualiser","Refresh"
        }, {
            A::ManageFiles26,"Gérer fichiers / dossiers","Manage files / folders"
        }
    };
    inline constexpr Item settings[] = {
        {
            A::WifiBoot,"Wi-Fi au démarrage","Wi-Fi at boot"
        }, {
            A::Calibrate,"Étalonnage tactile","Touch calibration"
        },
        {
            A::Language,"Français / English","French / English"
        }, {
            A::Files,"Fichiers SD","SD files"
        },
        {
            A::Term,"Terminal","Terminal"
        }, {
            A::Home,"Accueil","Home"
        }, {
            A::PowerOff,"POWER OFF","POWER OFF"
        }
    };
    inline constexpr Item basic[] = {
        {
            A::EditorTools40,"Outils d'edition","Editing tools"
        },
        {
            A::OpenSd46,"Importer depuis SD","Import from SD"
        }, {
            A::SaveBasic,"Exporter vers SD","Export to SD"
        },
        {
            A::RecoverSource28,"Recuperer un fichier SD","Recover SD file"
        }
    };
    inline constexpr Item tape[] = {
        {
            A::TapeRange46,"Choisir une zone RAM","Choose RAM range"
        },
        {
            A::OpenSd46,"Importer depuis SD","Import from SD"
        }, {
            A::TapeFiles,"Fichiers audio / SD","Audio / SD files"
        }
    };
    inline constexpr Item learn[] = {
        {
            A::LearnHome47,"Centre d'apprentissage","Learning center"
        }
    };
    inline constexpr Item process42[] = {
        {
            A::Asm,"Studio ASM","Studio ASM"
        },{
            A::Term,"Studio TUTOR","Studio TUTOR"
        },{
            A::Files,"Fichiers","Files"
        },{
            A::Learn,"Apprendre","Learn"
        }
    };
    inline constexpr Item knowledge[] = {
        {
            A::LearnHome47,"Centre d'apprentissage","Learning center"
        }
    };
    inline constexpr Item settingsContext462[] = {
        {
            A::SettingsBack462,"Retour","Back"
        }
    };
    inline constexpr Item settingsHub[] = {
        {
            A::WifiPage,"Wi-Fi / Web","Wi-Fi / Web"
        }, {
            A::Autosave,"Politique de sauvegarde","Save policy"
        },
        {
            A::Calibrate,"Étalonnage tactile","Touch calibration"
        }, {
            A::NavigationPage,"Navigation / vitesse","Navigation / speed"
        },
        {
            A::Language,"Français / English","French / English"
        }, {
            A::Maintenance,"Maintenance","Maintenance"
        },
        {
            A::RomPage,"Configuration RAM / ROM","RAM / ROM configuration"
        }, {
            A::ResourcePage,"Mémoire / ressources","Memory / resources"
        },
        {
            A::MountToggle,"Monter / Démonter SD","Mount / unmount SD"
        }, {
            A::FileInfo24,"Espace SD","SD space"
        }, {
            A::Files,"Fichiers SD","SD files"
        }, {
            A::PowerOff,"POWER OFF","POWER OFF"
        }
    };
    inline constexpr Item maintenance[] = {
        {
            A::Diag,"Diagnostic matériel","Hardware diagnostics"
        },{
            A::Calibrate,"Étalonnage tactile","Touch calibration"
        },{
            A::Settings,"Paramètres","Settings"
        },{
            A::MarkLcd,"Marquer flash LCD","Mark LCD flash"
        },{
            A::SerialReport24,"Rapport série","Serial report"
        }
    };
    inline constexpr List menu(unsigned screen, bool general) {
        if (general) return list(main);
        switch(screen) {
            case Home: return list(home);
            case Term: return list(terminal);
            case Asm: return list(editor);
            case Debug: return list(debug);
            case Mem: return list(memory);
            case Basic: return list(basic);
            case Files: return list(files);
            case Diag: return list(settings);
            case Tape: return list(tape);
            case Learn:return list(learn);
            case Knowledge:return list(knowledge);
            case Settings:return list(settingsContext462);
            case Maintenance:return list(maintenance);
            case Process42:return list(process42);
            case Extensions36: case Board36: return list(knowledge);
            default: return {
                nullptr,0
            };
        }
    }
    // Extend header targets into unused margins, without overlapping Home/Help.
    inline constexpr int headerSide(int x, int y) {
        if (y < 0 || y >= 48 || x < 0 || x >= 800) return 0;
        return x < 82 ? 1 : x >= 718 ? 2 : 0;
    }
    inline constexpr int headerTap(int ax,int ay,int bx,int by) {
        const int dx=bx-ax,dy=by-ay;
        return dx>-35 && dx<35 && dy>-35 && dy<35 ? headerSide(ax,ay) : 0;
    }
    inline constexpr Icons40::Symbol icon40(A a){
        using namespace Icons40;
        switch(a){
            case A::Home:return Icons40::Home;
            case A::Term:case A::ReturnTutor39:case A::TermMode40:return Icons40::Terminal;
            case A::Process42:case A::Asm:case A::PcSource:return Icons40::Code;
            case A::Basic:case A::BasicHelp39:return Icons40::Basic;
            case A::Debug:case A::Watch:return Icons40::Bug;
            case A::Mem:case A::PcMemory:case A::SpMemory:return Icons40::Memory;
            case A::Learn:case A::Knowledge:case A::AtlasPc45:return Icons40::Learn;
            case A::Extensions36:case A::Tape:case A::Board36:return Icons40::Extension;
            case A::Settings:case A::Maintenance:case A::Diag:return Icons40::Settings;
            case A::OpenBasicTape47:case A::Files:case A::BasicFiles:case A::TapeFiles:case A::OpenFile:return Icons40::Folder;
            case A::Trace:case A::TermFirst:case A::TermLast:return Icons40::Trace;
            case A::Stack:return Icons40::Stack;
            case A::Irq:return Icons40::Irq;
            case A::SaveBasicTape47:case A::CheckpointSave:case A::SaveBasic:case A::SaveSd:case A::SaveFlash:return Icons40::Save;
            case A::CheckpointRestore:case A::Parent:case A::Reset:return Icons40::Back;
            case A::StopCpu:case A::PowerOff:return Icons40::Stop;
            case A::CpuToggle:case A::StartBasic:return Icons40::Play;
            case A::StepOut23:return Icons40::Step;
            case A::LessonCheck:return Icons40::Check;
            default:return Icons40::More;
        }
    }
    inline constexpr int top = 76;
    inline constexpr int pitch(List l) {
        return l.count > 11 ? 32 : l.count > 10 ? 35 : l.count > 9 ? 39 : 44;
    }
    inline constexpr int height(List l) {
        return l.count > 11 ? 28 : l.count > 10 ? 31 : l.count > 9 ? 35 : 40;
    }
    inline constexpr int rowY(List l, unsigned row) {
        return top + int(row)*pitch(l);
    }
    inline constexpr int hit(int x, int y, List l) {
        if (x < 12 || x >= 308 || y < top) return -1;
        int i=(y-top)/pitch(l);
        return unsigned(i)<l.count && (y-top)%pitch(l)<height(l) ? i : -1;
    }
    inline constexpr int destination(Action action) {
        if(action==A::Extensions36)return Extensions36;
        if(action==A::Board36)return Board36;
        if(action==A::Process42)return Process42;
        return unsigned(action) <= unsigned(A::Maintenance) ? int(action) : -1;
    }
    // Do not rotate through MEX's historical numeric View IDs. Use common order.
    inline constexpr unsigned pages[] = {
        Home, Asm, Debug, Mem, Term, Learn, Files, Basic, Tape, Extensions36, Board36, Process42, Settings, Maintenance, Diag, Knowledge };
    inline constexpr unsigned next(unsigned screen, int dir) {
        for (unsigned i=0;i<sizeof(pages)/sizeof(pages[0]);++i) if(pages[i]==screen) {
            constexpr unsigned n=sizeof(pages)/sizeof(pages[0]);
            return pages[(i+n+(dir>0?1:n-1))%n];
        }
        return Home;
    }
}
