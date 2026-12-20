# Installation complète — ESP32-P4-MEX68KECB-68000 (bêta)

[English](INSTALLATION_EN.md) · [Accueil](../README.md)

## 1. Prérequis

- Carte GUITION JC4880P443C_I_W, câble USB de données, microSD déjà préparée et sauvegardée, lecteur microSD pour PC.
- Windows 10/11, Arduino IDE 2.x et Python 3 (assistant ROM : installation standard avec Tkinter). Sous Linux/macOS utiliser les commandes Python et Arduino IDE.
- Disposer légalement des fichiers historiques TUTOR 1.3 et Tiny BASIC 1.2. Ils ne sont pas inclus pour des raisons de droits. [Assistant ROM et microSD](ROMS_FR.md) : à effectuer avant le premier démarrage.
- La carte a été développée et utilisée pour cette référence précise ; autre carte non garantie.

## 2. Télécharger et préparer

Télécharger Code → Download ZIP et extraire l'intégralité, pas seulement le .ino. Le dossier `MEX68KECB_P4` doit conserver son nom et tous ses fichiers. La racine contient l'assistant ROM et les sources. Sauvegarder la microSD avant toute opération. Utiliser une carte FAT compatible déjà formatée, sans effacer une carte existante. Le logiciel n'effectue aucun formatage.

Préparer la microSD avec `INSTALLER_ROMS.bat` (voir guide ROM), l'éjecter proprement puis l'insérer, carte ESP32 éteinte. Les exemples sont également disponibles dans `sd-card/MEX68K`. Ne pas recopier par-dessus des fichiers personnels existants.

## 3. Arduino IDE

Dans Fichier → Préférences → URL de gestionnaire de cartes supplémentaires, ajouter :
`https://espressif.github.io/arduino-esp32/package_esp32_index.json`

Dans Gestionnaire de cartes, rechercher **esp32 by Espressif Systems** et installer **3.3.10**. Le profil de référence ne qualifie pas 3.3.12. Les sources des composants spécifiques sont intégrées, aucune bibliothèque Arduino supplémentaire n'est requise pour le profil standard. Ne pas activer les options expérimentales.

Ouvrir `MEX68KECB_P4/MEX68KECB_P4.ino`, puis Outils :

| Paramètre | Valeur |
|---|---|
| Board | ESP32P4 Dev Module |
| Chip Variant | v3.00 or newer (400 MHz) |
| Flash Size | 16MB (128Mb) |
| Flash Frequency | 80MHz |
| Flash Mode | QIO |
| PSRAM | Enabled (32 Mio physiques) |
| Partition Scheme | Custom (partitions.csv fourni) |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| USB DFU On Boot | Disabled |
| USB Firmware MSC On Boot | Disabled |
| JTAG Adapter | Disabled |
| Upload Mode | UART0 / Hardware CDC |
| Upload Speed | 921600 |
| Core Debug Level | None |
| Erase All Flash Before Sketch Upload | Disabled |
| Port | sélectionner le port COM réel de la carte |
| Moniteur série | 115200 baud |

`partitions.csv` : application 8 Mio, FFat 0x7E0000 octets, NVS, OTA data et coredump. Ne pas modifier le fichier ni utiliser un profil ESP32-S3. `sketch.yaml` contient ce profil pour Arduino CLI ; les menus Arduino IDE sont à contrôler manuellement.

Option CLI (si Arduino CLI installé) depuis la racine :
```sh
arduino-cli compile --profile GUITION_P4 MEX68KECB_P4
```

## 4. Wi-Fi facultatif

Le mode autonome fonctionne sans Wi-Fi configuré. Pour l'interface distante : copier le modèle local `WifiPrivate.example.h` sous `WifiPrivate.h`, renseigner vos propres SSID et mot de passe, puis compiler. Voir [Wi-Fi](WIFI_FR.md).

## 5. Compilation et téléversement

Cliquer Vérifier, puis Téléverser. Si transfert instable, vérifier câble/port, fermer le moniteur série et réduire Upload Speed (115200 si nécessaire). Ne pas effacer toute la Flash, ne pas formater la SD. Ne pas utiliser les réglages de cette carte sur un autre matériel sans adaptation. La version publique n'a pas encore été recompilée avec le core cible dans l'environnement de livraison : vérifier avant usage.

## 6. Premier démarrage

Le port série doit afficher la version bêta. Vérifier LCD, tactile, SD dans Paramètres/Diagnostic. Actionner le bouton d'alimentation virtuel. Avec les ROM correctes, TUTOR s'initialise et l'atelier BASIC est accessible. Si ROM manquante ou invalide, arrêter et exécuter `python outils/verifier_roms.py E:/` (adapter E: à la carte). Le succès de la vérification d'identité ne certifie pas l'exécution sur matériel.

## 7. Mise à jour

Sauvegarder microSD et sources personnelles ; conserver `WifiPrivate.h` localement, jamais dans le dépôt. Extraire une nouvelle version dans un dossier séparé ; reconfigurer, compiler et vérifier les réglages. Ne jamais écraser une ROM ou une sauvegarde sans contrôle. En cas d'anomalie, revenir à la version testée avec ses fichiers de configuration et signaler le bug.
