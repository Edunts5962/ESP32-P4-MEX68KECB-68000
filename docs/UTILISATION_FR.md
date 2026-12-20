# Mode d'emploi — studio MC68000

[English](UTILISATION_EN.md) · [Accueil](../README.md)

Cette version bêta comporte deux interfaces, TFT autonome et Web distant. Préparer microSD et ROM avant utilisation. Les noms de certains boutons varient selon langue et contexte. L'interface Web reprend les principaux parcours, mais ne constitue pas encore une reproduction complète de toutes les actions tactiles.

## 1. Démarrage, navigation et TUTOR

Actionner l'interrupteur virtuel. L'accueil présente la carte historique et la console. Choisir le français ou l'anglais dans Paramètres → Interface. Utiliser le menu général pour changer d'atelier, le menu d'actions pour les commandes propres à l'écran. RESET redémarre la machine émulée ; ABORT correspond à l'interruption prévue par le moniteur. Ne pas confondre RESET du MC68000 et redémarrage physique de l'ESP32. Le moniteur TUTOR authentique exécute ses propres commandes ; consulter [référence TUTOR](TUTOR_REFERENCE_FR.html), notamment HE (aide), commandes mémoire, registres, assemblage en ligne et S-record.

## 2. Assembleur et workflow de programmation

Ouvrir ou créer un source, ou sélectionner un exemple. Le moteur natif ClownAssembler assemble les sources compatibles MC68000 ; le processus historique TUTOR est distinct (saisie ligne par ligne). Un assembleur résident historique supplémentaire n'est pas garanti/distribué. L'assemblage est une opération distincte du chargement en mémoire.

Exemple :
```asm
    ORG $2400
    MOVEQ #3,D0
LOOP:
    ADDQ.L #1,D0
    BRA.S LOOP
```
Assembler, vérifier l'adresse d'entrée et les diagnostics (6 octets attendus), arrêter le CPU si nécessaire, Charger RAM, ouvrir Débogueur. STEP fait passer D0 à 3 puis à 4. RUN lance, STOP suspend. Déboguer un source depuis l'atelier le prépare via le chemin protégé. Le bouton de visualisation du débogueur conserve le PC courant. Le retour à l'entrée change le PC ; rejouer restaure le snapshot d'entrée CPU/RAM lorsqu'il est disponible et accepté. Éditer le source associé au programme chargé, reconstruire puis charger à nouveau. Le brouillon et le programme en RAM sont distincts : une erreur d'assemblage ne doit pas écraser l'image chargée. Les raccourcis Web Ctrl+Entrée et Ctrl+Maj+Entrée correspondent aux actions de lancement/débogage.

## 3. Débogueur et mémoire

Afficher D0–D7, A0–A7, PC, SR/CCR, état et désassemblage. RUN, STOP, STEP et STEP OVER selon contexte ; points d'arrêt et condition (dans les limites du parseur). Modifier les registres ou mots mémoire uniquement CPU arrêté ; confirmer les modifications et contrôler résultat. Sélectionner l'adresse dans l'explorateur mémoire ; naviguer vers le code chargé ou une adresse donnée. Sauvegarder avant toute écriture. Carte émulée : RAM $000000–$007FFF, ROM TUTOR $008000–$00BFFF, périphériques émulés selon profil. Les adresses hors zones sûres et opérations protégées peuvent être refusées. S-record : vérifier intégrité, zone et entrée avant chargement.

## 4. Tiny BASIC

Ouvrir atelier BASIC et attendre l'invite réelle. Saisir un programme numéroté ou choisir Exemple. Vérifier les lignes (contrôle structurel, pas simulation du parseur historique). Transférer/charger en mémoire, attendre fin RX, faire LIST pour vérifier, puis RUN. Si WHAT s'affiche, vérifier syntaxe et ligne auprès de l'interpréteur. Le studio ne revendique pas un débogueur pas à pas BASIC au niveau des lignes. Enregistrer ses programmes avant de revenir à TUTOR. Import de snapshot PC protégé tant que BASIC actif.

Exemple :
```basic
10 FOR I=1 TO 5
20 PRINT I*I
30 NEXT I
```
Résultat mathématique attendu : 1, 4, 9, 16, 25. Vérifier sur l'interpréteur historique.

## 5. Fichiers et cassettes virtuelles

Gestionnaire microSD : choisir type de fichier, ouvrir, modifier, sauvegarder explicitement. Les brouillons non enregistrés déclenchent des protections ; lire les confirmations. Les dossiers de sources sont séparés des S-record et cassettes. La cassette virtuelle gère catalogue, face A/B, REC, REW, FF, STOP, pause, PLAY et volume ; utiliser les programmes compatibles avec le mode sélectionné. Ne pas supposer que l'archivage logique simule fidèlement la modulation analogique historique. Les anciennes archives et WAV restent distincts. Aucune opération de formatage SD. En cas d'échec d'écriture, conserver la source, ne pas répéter en boucle et vérifier Diagnostic.

## 6. Academy et Atlas

Sélectionner un exercice, lire l'objectif et le résultat attendu ; ouvrir le source, assembler, charger et déboguer. Vérifier les registres/mémoire, comparer aux objectifs pédagogiques. 74 exemples/exercices intégrés ; progression selon contrôle disponible. Consulter [Academy](ACADEMY_FR.html), [parcours guidé](ACADEMY_GUIDED_RC136_FR.html), [Atlas](ATLAS_MC68000_RC44_FR.html) et [référence ROM/S-record](HISTORIQUE_ROM_SREC_FR.html). Certaines vérifications concernent des périphériques émulés, non des mesures physiques.

## 7. Captures JPEG

Paramètres → Interface → Captures d'écran. Choisir Session groupée (conseillé) ou Mode individuel. Appuyer sur l'icône photo dans les écrans désirés, puis terminer. JPEG TFT 800×480 dans `/MEX68K/CAPTURES/` avec sous-dossier de session. Via navigateur, ouvrir `http://IP_DE_L_ESP32/captures` pour voir et récupérer les images / export de sélection. Si SD échoue, une image provisoire peut rester en RAM : la récupérer avant redémarrage si disponible ; aucun succès d'écriture ne doit être inféré en cas d'erreur. La capture du navigateur n'est pas identique à la capture physique TFT. Ne jamais publier de captures contenant SSID, IP privée ou autres données personnelles.

## 8. Paramètres et diagnostic

Wi-Fi, langue, tactile, stockage, émulation, mémoire et ressources. Vérifier la tension/alimentation conforme à la documentation constructeur, débrancher si comportement anormal. Ne pas modifier partitions ou broches sur la carte de référence sans étude. Désactiver Wi-Fi pour isoler un problème SD, ou essayer en mode hors réseau. Recueillir logs 115200 baud et préciser le parcours exact. Ne pas publier identifiants, ROM, ou chemins personnels.

## 9. Limitations bêta

Pas de garantie de compatibilité exhaustive MC68000/périphériques, accès Web en bêta, synchronisation TFT/Web et stockage à qualifier sur carte, ROM authentiques fournies séparément. N'utilisez pas ce projet pour des applications critiques. Vos retours sont les bienvenus.

Pour une capture de l'interface visible dans Chrome ou Edge, l'extension locale facultative est fournie avec le [mode d'installation](../outils/capture-web/README.md). Ne pas confondre avec les JPEG matériels de la carte.
