# Installation guidée des ROM historiques et de la microSD

[English](ROMS_EN.md) · [Accueil](../README.md)

**À faire avant le premier démarrage.** Le moniteur TUTOR et l'interpréteur Tiny BASIC authentiques ne sont pas des logiciels de remplacement intégrés au moteur MC68000. Sans leurs images correctes, les parcours historiques ne peuvent pas fonctionner normalement. Le dépôt ne contient pas les ROM : droits de redistribution de TUTOR non confirmés et licence Tiny BASIC 1.2 limitée à l'usage personnel.

## 1. Obtenir les fichiers

Utiliser des images obtenues légalement (lecture de vos propres EPROM ou source autorisée). Ces références servent à identifier la bonne version, pas à accorder des droits de redistribution.

- TUTOR 1.3 Motorola : [manuel MEX68KECB/D2, juillet 1982](https://www.bitsavers.org/components/motorola/68000/MEX68KECB/MEX68KECB_D2_EduCompBd_Jul82.pdf), [documentation du kit](https://forgottencomputer.com/retro/MEX68KECB/index.html), [source historique répertoriée](https://github.com/jefftranter/68000/blob/master/tutor/tutor13.s). Obtenir soit `tutor13.bin` (16 384 octets), soit les deux parties de 8 192 octets `tutor13u.bin` et `tutor13l.bin`. Attention : les variantes adaptées à d'autres ordinateurs ne sont pas compatibles.
- Tiny BASIC 1.2 (Gordon Brandly, 9 avril 1985) : [répertoire de référence historique tbi68k12](https://github.com/douggilliland/Retro-Computers/tree/39f0de2bdf5cb93888f7bc90ad69e3cfeeba5adf/68000/ReferenceDesigns/MECB/tbi68k12). Obtenir l'image binaire de 2 966 octets ou le S-record d'origine, chargé à $0900. En cas de S-record portant une extension différente, renommer votre copie locale en .s19.

Les références externes peuvent changer ; la disponibilité et les droits des téléchargements ne sont pas garantis. L'assistant n'effectue aucun téléchargement automatique et n'accepte pas une autre ROM sous le même nom.

## 2. Identités et contrôles

| Fichier | Taille | CRC-32 de référence |
|---|---:|---|
| tutor13u.bin (octets pairs) | 8192 | 7D11A0E9 |
| tutor13l.bin (octets impairs) | 8192 | 2BB3A4E2 |

[Catalogue public des CRC séparés](https://www.planetemu.net/en/rom/mame-roms-merged/mex68kecb) (référence d'identification uniquement). Les deux parties sont entrelacées, puis l'image finale est vérifiée avec SHA-256 et vecteurs de reset.

| Image finale | Taille | SHA-256 attendu |
|---|---:|---|
| tutor13.bin | 16384 | `f9e64c892ee6b704d06678b96f7af7d68561d6fb097905aa7726c8f166c93c6b` |
| tbi12.bin | 2966 | `22793f7912b7903628fecfbafa8993c1b29559eb9e7feed8bb4ccbb6c881d50f` |

L'assistant vérifie le CRC des deux EPROM, contrôle chaque S-record (checksum, adresses, continuité) et valide **obligatoirement** le SHA-256 des fichiers finaux, plus fiable que CRC seul. Il affiche également le CRC32 calculé des deux images finales après validation SHA-256. Les valeurs CRC32 finales ne sont pas pré-renseignées car les ROM elles-mêmes n'ont pas été disponibles dans l'environnement de livraison.

## 3. Installer sans manipulations manuelles

1. Installer Python 3 (Windows : inclure Tkinter et le lanceur py). Insérer votre microSD préparée dans le PC. Sauvegarder ses fichiers.
2. Double-cliquer sur `INSTALLER_ROMS.bat`.
3. Répondre oui si TUTOR est un fichier complet, non si vous avez les deux EPROM. Sélectionner la ou les images. Pour BASIC sélectionner le binaire ou S-record original.
4. Sélectionner **la racine** de la microSD (ex. E:\), pas le dossier MEX68K. Lire les contrôles d'intégrité et confirmer l'installation.
5. Les ROM et exemples vérifiés sont copiés ; les fichiers existants identiques sont conservés, les fichiers différents sont refusés. Aucun formatage. Éjecter la carte, l'insérer dans l'ESP32 éteint, allumer.

L'assistant crée cette structure :
```
MEX68K/
  rom/tutor13.bin
  basic/tbi12.bin
  asm/
  s19/
  tapes/
  examples/asm/
  examples/basic/
  examples/atlas44/
```

Windows CLI (dans la racine du dépôt) :
```powershell
py -3 outils/installer_roms.py --sd E:/ --tutor C:/ROM/tutor13.bin --basic C:/ROM/TBI68K.S19
py -3 outils/installer_roms.py --sd E:/ --tutor C:/ROM/tutor13.bin --basic C:/ROM/TBI68K.S19 --install
py -3 outils/verifier_roms.py E:/
```
La première commande simule sans écrire ; remplacer chemins et lettre par les vôtres. Pour les deux EPROM, remplacer `--tutor ...` par `--upper chemin/tutor13u.bin --lower chemin/tutor13l.bin`. Linux/macOS : `python3` et chemin de montage réel.

## 4. Intégration locale sans microSD (facultative)

Une ROM vérifiée peut être transformée en fichier d'en-tête **privé** par `python outils/rom_historique142.py tutor chemin/tutor13.bin --header` (idem `basic`), puis recompiler. Cette option ne doit être utilisée que localement et ses fichiers sont ignorés par Git. Ne jamais partager un binaire compilé qui contient les ROM sans les droits nécessaires. La méthode microSD est recommandée ; elle ne nécessite pas de recompilation après installation.

## 5. Erreurs

- Taille, CRC ou SHA incorrect : vérifier la version et l'ordre des EPROM ; aucune écriture de ROM non reconnue.
- Fichier existant différent : sauvegarder la carte et choisir manuellement une nouvelle carte/dossier ; pas d'écrasement par l'assistant.
- SD absente/illisible : vérifier carte, insertion et démarrage hors Wi-Fi.
- ROM absente au premier démarrage : contrôler le chemin exact et exécuter `verifier_roms.py`. Le test d'identification de ROM n'est pas un test sur carte.
