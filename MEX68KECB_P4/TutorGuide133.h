#pragma once
// documentation-based examples; no command is executed by the guide.
// Motorola MEX68KECB/D2 July 1982, chapter 3; port 4 chapter 6.
namespace Tutor133 {
    struct Card {
        const char* command;
        const char* fr;
        const char* en;
        const char* caution;
        unsigned category;
        const char* syntax;
        const char* expectedFr;
        const char* expectedEn;
    };
    static constexpr Card cards[] = {
        {
            "HE", "Liste des commandes", "List monitor commands", "Lecture / Read", 1, "HE", "Liste du moniteur", "Monitor command list"
        },
        {
            "DC FF", "Convertir une expression hex", "Convert a hex expression", "Lecture / Read", 1, "DC expression", "Valeurs decimale et hexadecimale", "Numeric representations"
        },
        {
            "MD 1500 10", "Lire $10 octets depuis $1500", "Read $10 bytes from $1500", "Lecture / Read", 2, "MD adresse [nombre]", "Octets et adresses", "Bytes and addresses"
        },
        {
            "MD 1400 10;DI", "Desassembler $10 octets", "Disassemble $10 bytes", "Lecture / Read", 2, "MD adresse [nombre];DI", "Instructions decodees", "Decoded instructions"
        },
        {
            "DF", "Registres utilisateur sauvegardes", "Saved user registers", "Lecture / Read", 3, "DF", "Registres utilisateur", "Saved user registers"
        },
        {
            "OF", "Decalages de relocation", "Relocation offsets", "Lecture / Read", 3, "OF", "Offsets de relocation", "Relocation offsets"
        },
        {
            ".PC", "Consulter / modifier PC sauvegarde", "Inspect / edit saved PC", "Interactif / Interactive", 3, ".PC [valeur]", "PC sauvegarde; saisie interactive", "Saved PC; interactive input"
        },
        {
            ".SR", "Consulter / modifier SR sauvegarde", "Inspect / edit saved SR", "Interactif / Interactive", 3, ".SR [valeur]", "SR sauvegarde; saisie interactive", "Saved SR; interactive input"
        },
        {
            "MM 1400", "Modifier la memoire", "Modify memory", "RAM modifiee / RAM write", 2, "MM adresse [;option]", "Invite de modification; quitter avec .", "Edit prompt; exit with ."
        },
        {
            "MM 1400;DI", "Assembleur interactif de la ROM", "Interactive ROM assembler", "RAM modifiee / RAM write", 2, "MM adresse;DI", "Invite assembleur; . puis ENTER", "Assembler prompt; . then ENTER"
        },
        {
            "MS 1400 4E71", "Ecrire le mot NOP en RAM", "Write NOP word to RAM", "RAM modifiee / RAM write", 2, "MS adresse donnees...", "NOP en RAM; verifier avec MD", "NOP in RAM; verify with MD"
        },
        {
            "BR", "Lister les points arret TUTOR", "List TUTOR breakpoints", "Lecture / Read", 4, "BR [adresse[;compte]]", "Liste des points arret", "Breakpoint list"
        },
        {
            "GO 1400", "Executer le code a $1400", "Execute code at $1400", "Execution / Execute", 4, "GO [adresse]", "Execution du code deja charge", "Runs previously loaded code"
        },
        {
            "TR", "Tracer une instruction", "Trace one instruction", "Execution / Execute", 4, "TR [nombre]", "Trace depuis PC sauvegarde", "Trace from saved PC"
        },
        {
            "DU 1400 140F", "Export historique S-record", "Historical S-record export", "Port non verifie / Unverified port", 5, "DU[port] debut fin [texte]", "Flux S-record sur port choisi", "S-record stream on selected port"
        },
        {
            "LO2", "Chargement historique S-record", "Historical S-record load", "Port non verifie / RAM write", 5, "LO[port] [;options] [=texte]", "Attend S-record; RAM modifiee", "Waits for S-record; RAM written"
        },
        {
            "VE2", "Comparer S-record et memoire", "Compare S-record with memory", "Port non verifie / Unverified port", 5, "VE[port] [;options] [=texte]", "Compare flux S-record et RAM", "Compares S-record stream and RAM"
        },
        {
            "DC 10+2", "Calcul hexadecimal", "Hex arithmetic", "Lecture / Read", 1, "DC expression", "Resultat hexadecimal 12", "Hex result 12"
        },
        {
            "M 1500", "Alias de MM", "Alias for MM", "RAM ou etat modifie / Writes state", 2, "M adresse [;option]", "Invite de modification", "Edit prompt"
        },
        {
            "BF 1500 150E 0000", "Remplir huit mots de RAM", "Fill eight RAM words", "RAM ou etat modifie / Writes state", 2, "BF debut fin mot", "RAM 1500-150F ecrasee", "RAM 1500-150F overwritten"
        },
        {
            "BM 1500 150F 1600", "Copier 16 octets", "Copy 16 bytes", "RAM ou etat modifie / Writes state", 2, "BM debut fin destination", "RAM 1600-160F ecrasee", "RAM 1600-160F overwritten"
        },
        {
            "BS 1500 150F 05;B", "Chercher un octet", "Find a byte", "Lecture / Read", 2, "BS debut fin data [masque] [;B/W/L]", "Adresses correspondantes", "Matching addresses"
        },
        {
            "BT 1500 150E", "Tester une zone RAM jetable", "Test disposable RAM", "RAM ou etat modifie / Writes state", 2, "BT debut fin", "Test destructif RAM 1500-150F", "Destructive RAM test 1500-150F"
        },
        {
            "BR 1402", "Poser un point arret", "Set breakpoint", "RAM ou etat modifie / Writes state", 4, "BR [adresse[;compte]]", "Point arret TUTOR a 1402", "TUTOR breakpoint at 1402"
        },
        {
            "NOBR 1402", "Retirer un point arret", "Remove breakpoint", "RAM ou etat modifie / Writes state", 4, "NOBR [adresses...]", "Point arret retire", "Breakpoint removed"
        },
        {
            "NOBR", "Retirer tous les points arret", "Remove all breakpoints", "RAM ou etat modifie / Writes state", 4, "NOBR [adresses...]", "Table des points arret vide", "Empty breakpoint table"
        },
        {
            "G 1400", "Alias de GO", "Alias for GO", "Execution / Execute", 4, "G [adresse]", "Execute le code deja charge", "Runs previously loaded code"
        },
        {
            "GD 1400", "Executer sans installer les points arret", "Run without installing breakpoints", "Execution / Execute", 4, "GD [adresse]", "Execution directe", "Direct execution"
        },
        {
            "GT 1402", "Executer jusqu au point arret", "Run until breakpoint", "Execution / Execute", 4, "GT adresse", "Arret si adresse atteinte", "Stops if address reached"
        },
        {
            "T", "Alias de TR", "Alias for TR", "Execution / Execute", 4, "T [nombre]", "Trace une instruction", "Trace one instruction"
        },
        {
            "TR 2", "Tracer deux instructions", "Trace two instructions", "Execution / Execute", 4, "TR [nombre]", "Trace depuis PC sauvegarde", "Trace from saved PC"
        },
        {
            "TT 1402", "Tracer jusqu au point arret", "Trace until breakpoint", "Execution / Execute", 4, "TT adresse", "Arret si adresse atteinte", "Stops if address reached"
        },
        {
            "DU2 1400 140F", "Exporter vers ACIA2", "Export to ACIA2", "Port non qualifie / Unqualified port", 5, "DU[port] debut fin [texte]", "S-record sur port 2", "S-record on port 2"
        },
        {
            "PA", "Attacher imprimante historique", "Attach historical printer", "Port non qualifie / Unqualified port", 5, "PA", "Sortie imprimante active si disponible", "Printer output if available"
        },
        {
            "NOPA", "Detacher imprimante", "Detach printer", "Port non qualifie / Unqualified port", 5, "NOPA", "Sortie imprimante desactivee", "Printer output disabled"
        },
        {
            "PF2", "Consulter/configurer port serie 2", "Inspect/configure serial port 2", "Port non qualifie / Unqualified port", 5, "PF[port]", "Dialogue de configuration", "Configuration dialogue"
        },
        {
            "TM", "Mode transparent; verifier sortie avant", "Transparent mode; plan exit first", "Port non qualifie / Unqualified port", 5, "TM [options]", "Relais serie historique", "Historical serial relay"
        },
        {
            "* HELLO", "Message vers port 2", "Message to port 2", "Port non qualifie / Unqualified port", 5, "* texte", "Texte transmis si port disponible", "Text sent if port available"
        },
        {
            "DU4 1400 140F", "Exporter cassette historique", "Historical tape export", "Port non qualifie / Unqualified port", 5, "DU4 debut fin", "Port 4 non implemente fidelement", "Port 4 not faithfully implemented"
        },
        {
            "LO4", "Charger cassette historique", "Historical tape load", "Port non qualifie / Unqualified port", 5, "LO4", "Port 4 non implemente fidelement", "Port 4 not faithfully implemented"
        },
        {
            "VE4", "Verifier cassette historique", "Historical tape verify", "Port non qualifie / Unqualified port", 5, "VE4", "Port 4 non implemente fidelement", "Port 4 not faithfully implemented"
        },
        {
            ".D0", "Consulter / modifier registre de donnees 0", "Inspect / edit data register 0", "Interactif / Interactive", 3, ".D0 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D1", "Consulter / modifier registre de donnees 1", "Inspect / edit data register 1", "Interactif / Interactive", 3, ".D1 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D2", "Consulter / modifier registre de donnees 2", "Inspect / edit data register 2", "Interactif / Interactive", 3, ".D2 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D3", "Consulter / modifier registre de donnees 3", "Inspect / edit data register 3", "Interactif / Interactive", 3, ".D3 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D4", "Consulter / modifier registre de donnees 4", "Inspect / edit data register 4", "Interactif / Interactive", 3, ".D4 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D5", "Consulter / modifier registre de donnees 5", "Inspect / edit data register 5", "Interactif / Interactive", 3, ".D5 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D6", "Consulter / modifier registre de donnees 6", "Inspect / edit data register 6", "Interactif / Interactive", 3, ".D6 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".D7", "Consulter / modifier registre de donnees 7", "Inspect / edit data register 7", "Interactif / Interactive", 3, ".D7 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A0", "Consulter / modifier registre adresse 0", "Inspect / edit address register 0", "Interactif / Interactive", 3, ".A0 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A1", "Consulter / modifier registre adresse 1", "Inspect / edit address register 1", "Interactif / Interactive", 3, ".A1 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A2", "Consulter / modifier registre adresse 2", "Inspect / edit address register 2", "Interactif / Interactive", 3, ".A2 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A3", "Consulter / modifier registre adresse 3", "Inspect / edit address register 3", "Interactif / Interactive", 3, ".A3 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A4", "Consulter / modifier registre adresse 4", "Inspect / edit address register 4", "Interactif / Interactive", 3, ".A4 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A5", "Consulter / modifier registre adresse 5", "Inspect / edit address register 5", "Interactif / Interactive", 3, ".A5 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A6", "Consulter / modifier registre adresse 6", "Inspect / edit address register 6", "Interactif / Interactive", 3, ".A6 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".A7", "Consulter / modifier registre adresse 7", "Inspect / edit address register 7", "Interactif / Interactive", 3, ".A7 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R0", "Consulter / modifier offset TUTOR 0", "Inspect / edit TUTOR offset 0", "Interactif / Interactive", 3, ".R0 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R1", "Consulter / modifier offset TUTOR 1", "Inspect / edit TUTOR offset 1", "Interactif / Interactive", 3, ".R1 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R2", "Consulter / modifier offset TUTOR 2", "Inspect / edit TUTOR offset 2", "Interactif / Interactive", 3, ".R2 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R3", "Consulter / modifier offset TUTOR 3", "Inspect / edit TUTOR offset 3", "Interactif / Interactive", 3, ".R3 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R4", "Consulter / modifier offset TUTOR 4", "Inspect / edit TUTOR offset 4", "Interactif / Interactive", 3, ".R4 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R5", "Consulter / modifier offset TUTOR 5", "Inspect / edit TUTOR offset 5", "Interactif / Interactive", 3, ".R5 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".R6", "Consulter / modifier offset TUTOR 6", "Inspect / edit TUTOR offset 6", "Interactif / Interactive", 3, ".R6 [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".SS", "Pile superviseur", "Supervisor stack", "Interactif / Interactive", 3, ".SS [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
        {
            ".US", "Pile utilisateur", "User stack", "Interactif / Interactive", 3, ".US [valeur]", "Valeur sauvegardee; saisie interactive", "Saved value; interactive input"
        },
    };
    constexpr unsigned Count = sizeof(cards) / sizeof(cards[0]);
    inline bool matches(unsigned index, unsigned category) {
        return index < Count && (!category || cards[index].category == category);
    }
    inline unsigned advance(unsigned index, unsigned category, bool forward) {
        for (unsigned n = 0; n < Count; ++n) {
            index = (index + (forward ? 1 : Count - 1)) % Count;
            if (matches(index, category)) return index;
        }
        return 0;
    }
    inline unsigned first(unsigned category) {
        for (unsigned i = 0; i < Count; ++i) if (matches(i, category)) return i;
        return 0;
    }
}
