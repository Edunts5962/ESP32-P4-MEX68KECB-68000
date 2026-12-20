# Wi-Fi et pilotage Web (bêta)

[English](WIFI_EN.md) · [Accueil](../README.md)

La carte ESP32-P4 utilise le module ESP32-C6 associé via ESP-Hosted/SDIO. Le projet est utilisable en local sans réseau. Aucun identifiant personnel n'est inclus.

**Procédure :**
1. Dans le dossier `MEX68KECB_P4`, dupliquer `WifiPrivate.example.h` et appeler la copie `WifiPrivate.h` (respecter la casse). Ne pas modifier le modèle.
2. Ouvrir la copie avec Arduino IDE/éditeur texte et renseigner vos identifiants :
```cpp
namespace MEKWiFiConfig {
    inline constexpr char SSID_BOX[] = "NOM_DE_VOTRE_WIFI";
    inline constexpr char MOT_DE_PASSE_BOX[] = "MOT_DE_PASSE_WIFI";
}
```
Réseau Wi-Fi 2,4 GHz compatible avec le module de la carte. N'envoyez jamais ce fichier sur GitHub ; le fichier est ignoré par Git. La version bêta ne propose pas de saisie complète SSID/mot de passe depuis le TFT.
3. Compiler et téléverser avec les paramètres indiqués dans Installation.
4. Sur le TFT : **Paramètres → Connexions → Wi-Fi / Web → Wi-Fi au démarrage ON**, puis redémarrer l'ESP32.
5. Revenir à la page Wi-Fi / Web : relever l'adresse IP et vérifier Radio / Web ON. Sur un PC ou smartphone connecté au même réseau, ouvrir `http://ADRESSE_IP_DE_L_ESP32/` (port 80).
6. La page affiche les ateliers pour piloter l'émulateur : TUTOR, ASM, BASIC, mémoire, débogueur, fichiers, cassettes, Academy, captures, diagnostic. Les opérations sensibles demandent une confirmation ou restent locales selon leurs protections. Le navigateur et le TFT partagent l'état de la machine ; ne pas supposer que toutes les commandes sont simultanément sûres.

**Bêta :** la fonctionnalité Web n'est pas finalisée, des anomalies de connexion, ergonomie ou synchronisation sont possibles. Utiliser un réseau local de confiance. HTTP local sans garantie de chiffrement/authentification ; ne pas exposer le port sur Internet.

En cas d'erreur : vérifier SSID/mot de passe, bande 2,4 GHz, adresse IP, même réseau ; redémarrer. Si le module ne démarre pas, désactiver Wi-Fi au démarrage et relancer, puis réessayer après diagnostic. Sans SSID configuré, le démarrage réseau est ignoré et le mode autonome reste disponible. Les changements de SSID nécessitent recompile/téléversement. N'envoyer aucun secret dans les Issues.
