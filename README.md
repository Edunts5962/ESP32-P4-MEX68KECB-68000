# ESP32-P4-MEX68KECB-68000

> **⚠ Version BÊTA publique — projet en cours de développement.**
>
> Cette première version publique est une invitation à découvrir, expérimenter et contribuer, et non une version finalisée. Des anomalies peuvent subsister, tant sur la carte que sur l'interface Web. Vos retours d'expérience, suggestions ergonomiques et signalements de bugs seront particulièrement précieux pour poursuivre son développement. Merci de partager vos observations dans les [Issues](../../issues).
>
> **Public BETA — work in progress.** This is an experimental release, not a finished product. Constructive feedback, usability suggestions and reproducible bug reports are warmly welcome.

[English documentation](README_EN.md) • [Installation complète](docs/INSTALLATION_FR.md) • [Guide utilisateur](docs/UTILISATION_FR.md)

## Découvrir le projet

Une réinterprétation du **Motorola MEX68KECB (MC68000 Educational Computer Board, présenté en 1981 ; manuel de référence daté de juillet 1982)** sur ESP32-P4. Ce studio rétro-informatique associe un émulateur MC68000, le moniteur historique TUTOR 1.3 (fourni séparément par l'utilisateur), Tiny BASIC 1.2 et des outils modernes de programmation et d'apprentissage.

- Écran tactile 800 × 480, fonctionnement autonome, interface français/anglais.
- Atelier TUTOR, assembleur natif, édition de sources et fichiers Motorola S-record.
- Débogueur, registres D0–D7/A0–A7, SR/CCR, mémoire, désassemblage, pas à pas, points d'arrêt et inspection conditionnelle.
- Atelier Tiny BASIC, console réelle, exemples, gestion microSD, cassettes virtuelles et restauration de contexte.
- Academy : 74 exemples/exercices intégrés ; Atlas MC68000 et documentation pédagogique.
- Captures JPEG TFT et galerie de captures ; export de sessions.
- Interface Web sur réseau local : édition, exécution, débogage, mémoire, fichiers, ateliers et réglages disponibles. Elle est **elle aussi en bêta** : certaines opérations restent locales, et la synchronisation peut présenter des imperfections.

## Carte de développement

Conçu pour la **GUITION JC4880P443C_I_W**, ESP32-P4 double cœur jusqu'à 400 MHz (révision 3.00+), 32 Mio de PSRAM, Flash 16 Mio, écran ST7701 MIPI-DSI 800 × 480, tactile GT911, audio ES8311, Wi-Fi via ESP32-C6/ESP-Hosted SDIO et microSD. **Aucune garantie de fonctionnement sur une autre carte** : adapter le BSP, l'écran, le tactile, les broches, les partitions et les périphériques à son matériel.

## Télécharger et installer

1. Sur GitHub : **Code → Download ZIP**, ou télécharger l'archive source de la version bêta publiée dans Releases.
2. Extraire entièrement le dépôt. Ouvrir [le guide d'installation](docs/INSTALLATION_FR.md) avant de compiler.
3. Préparer les ROM historiques **TUTOR 1.3 et Tiny BASIC 1.2**, indispensables à l'expérience authentique, mais **non distribuées** ici. Suivre la procédure guidée dans [ROM historiques](docs/ROMS_FR.md) ; l'assistant Windows `INSTALLER_ROMS.bat` vérifie les identités SHA-256, CRC des ROM scindées, prépare microSD et exemples, sans formatage.
4. Si souhaité, configurer localement le [Wi-Fi](docs/WIFI_FR.md) avant compilation ; il est désactivé par défaut.
5. Ouvrir `MEX68KECB_P4/MEX68KECB_P4.ino` dans Arduino IDE 2.x et suivre les paramètres exacts (core Espressif 3.3.10, Flash 16 Mio, PSRAM activée, partition Custom).

Le ZIP n'inclut ni ROM historique, ni identifiants réseau, ni firmware précompilé. Les sources du projet et de l'assembleur sont incluses. Le guide indique comment préparer la carte sans autre fichier privé du projet.

## Documentation

| Français | English |
|---|---|
| [Installation](docs/INSTALLATION_FR.md) | [Installation](docs/INSTALLATION_EN.md) |
| [ROM et microSD](docs/ROMS_FR.md) | [ROMs and microSD](docs/ROMS_EN.md) |
| [Wi-Fi et interface Web](docs/WIFI_FR.md) | [Wi-Fi and Web](docs/WIFI_EN.md) |
| [Mode d'emploi](docs/UTILISATION_FR.md) | [User guide](docs/UTILISATION_EN.md) |
| [Academy](docs/ACADEMY_FR.html) · [Atlas](docs/ATLAS_MC68000_RC44_FR.html) · [TUTOR](docs/TUTOR_REFERENCE_FR.html) | [Academy](docs/ACADEMY_EN.html) · [Atlas](docs/ATLAS_MC68000_RC44_EN.html) · [TUTOR](docs/TUTOR_REFERENCE_EN.html) |

## Contribuer et licences

Signalez les bugs et propositions via Issues ; indiquez modèle exact de carte, version du core Arduino, version du logiciel, étapes reproductibles et résultat attendu. Ne publiez ni identifiants Wi-Fi, ni ROM, ni données personnelles.

Le code original réutilisable séparément est proposé sous [MIT](LICENSE-MIT). Le micrologiciel combiné avec ClownAssembler est distribué sous [AGPL-3.0-or-later](LICENSE), conformément à la licence de l'assembleur. Les bibliothèques et médias tiers conservent leurs licences propres. Voir [avis de licences et sources](NOTICE_TIERS.md). Ce projet indépendant n'est pas affilié aux fabricants cités.

**Version publique : 0.1.0-beta.1 — 20 décembre 2026.**
