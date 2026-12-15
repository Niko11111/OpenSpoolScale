// ============================================================
//  SpoolmanScale – Localization (i18n)
//  lang.cpp - String table DE / EN / FR
// ============================================================
#include <lvgl.h>
#include "services/tag_write.h"   // the TagWriteResult codes
#include "lang.h"

Lang   g_lang     = LANG_EN;
uint8_t g_date_fmt = DATE_FMT_DMY;

// Order MUST exactly match the StringID enum in lang.h!
// Format: { "Deutsch", "English", "Francais" }
const char* const STRINGS[][3] = {

  // Navigation
  { "Abbrechen",       "Cancel",       "Annuler" },  // STR_CANCEL
  { "Zurück",          "Back",         "Retour" },  // STR_BACK
  { "Bestätigen",      "Confirm",      "Confirmer" },  // STR_CONFIRM
  { "ID neu eingeben", "Enter new ID", "Ressaisir l'ID" },  // STR_ENTER_NEW_ID

  // Mainscreen Labels
  { "Spoolman",         "Spoolman",    "Spoolman" },  // STR_LBL_SPOOLMAN
  { "Waage",            "Scale",       "Balance" },  // STR_LBL_SCALE
  { "Letzte Benutzung", "Last used",   "Dernier usage" },  // STR_LBL_LAST_USED
  { "Letzte Trocknung", "Last dried",  "Dernier séchage" },  // STR_LBL_LAST_DRIED
  { "Temperatur",       "Temperature", "Température" },  // STR_LBL_TEMP
  { "Hersteller",       "Vendor",      "Fabricant" },  // STR_LBL_VENDOR

  // Mainscreen Status
  { "Spule an Reader halten...",    "Hold spool near reader...",    "Présentez la bobine..." },  // STR_WAIT_SCAN
  { "NFC Tag erkannt",              "NFC tag detected",             "Tag NFC détecté" },  // STR_TAG_FOUND
  { "Kein WLAN",                    "No WiFi",                      "Pas de WiFi" },  // STR_NO_WIFI
  { "Warte...",                     "Please wait...",               "Patientez..." },  // STR_WAIT
  { "Warte auf Scan...",            "Waiting for scan...",          "Attente du scan..." },  // STR_WAIT_SCAN_SM
  { "unbekannt",                    "unknown",                      "inconnu" },  // STR_UNKNOWN
  { "nicht lesbar",                 "not readable",                 "illisible" },  // STR_NOT_READABLE
  { "heute",                        "today",                        "aujourd'hui" },  // STR_TODAY
  { "gestern",                      "yesterday",                    "hier" },  // STR_YESTERDAY
  { "vor %d Tagen",                 "%d days ago",                  "il y a %d jours" },  // STR_DAYS_AGO
  { "Fehler beim Speichern",        "Error saving",                 "Échec de sauvegarde" },  // STR_ERR_SAVE
  { "Nicht in Spoolman",            "Not in Spoolman",              "Hors Spoolman" },  // STR_NOT_IN_SPOOLMAN
  { "Archiviert",                   "Archived",                     "Archivée" },  // STR_ARCHIVED
  { "Lese Tag...",                  "Reading tag...",               "Lecture du tag..." },  // STR_READING_TAG
  { "Durchsuche Inventar...", "Searching inventory...",
    "Parcours de l'inventaire..." },  // STR_SEARCHING_INVENTORY
  { "Durchsuche Inventar... %u KB", "Searching inventory... %u KB",
    "Parcours de l'inventaire... %u ko" },  // STR_SEARCHING_INVENTORY_KB

  // Mainscreen Buttons
  { "Gewicht updaten",  "Update Weight", "Envoyer le poids" },  // STR_BTN_WEIGHT
  { "Heute getrocknet", "Dried today",   "Noter le séchage" },  // STR_BTN_DRIED
  { "Spule verknüpfen", "Link Spool",    "Lier la bobine" },  // STR_BTN_LINK

  // Welcome Screen

  // WiFi Setup
  { "WLAN einrichten",          "WiFi setup",           "Réglage du WiFi" },  // STR_WIFI_TITLE
  { "Netzwerke suchen...",      "Scanning networks...", "Recherche des réseaux..." },  // STR_WIFI_SCAN
  { "Keine Netzwerke gefunden", "No networks found",    "Aucun réseau trouvé" },  // STR_WIFI_NO_NET
  { "Passwort für: %s",         "Password for: %s",     "Pour le réseau %s" },  // STR_WIFI_PASS_HINT
  { "Passwort...",              "Password...",          "Mot de passe..." },  // STR_WIFI_PASS_PLACEHOLDER
  { "Verbinde mit %s...",       "Connecting to %s...",  "Connexion à %s..." },  // STR_WIFI_CONNECTING

  // Spoolman IP
  { "Spoolman Server", "Spoolman Server", "Serveur Spoolman" },  // STR_SPOOLMAN_TITLE

  // Settings
  { "Einstellungen",                  "Settings",                       "Réglages" },  // STR_SETTINGS_TITLE
  { "Verbindung",                     "Connection",                     "Connexion" },  // STR_TILE_CONNECTION
  { "WLAN | Bluetooth | Spoolman", "WiFi | Bluetooth | Spoolman",
    "WiFi | Bluetooth | Spoolman" },  // STR_TILE_CONN_SUB
  { "Spulen & Waage",                 "Spools & scale",                 "Bobines et balance" },  // STR_TILE_SCALE
  { "Tags | Trocknung | Kalibrieren", "Tags | Drying | Calibration",
    "Tags | Séchage | Étalonnage" },  // STR_TILE_SCALE_SUB
  { "Display/Ton",                    "Display/Sound",                  "Affichage/Son" },  // STR_TILE_DISPLAY
  { "Helligkeit | Schlaf | Ton", "Brightness | Sleep | Sound",
    "Luminosité | Veille | Son" },  // STR_TILE_DISPLAY_SUB
  { "System",                         "System",                         "Système" },  // STR_TILE_SYSTEM
  { "Web | Update | Sprache | Info", "Web | Update | Language | Info",
    "Web | Mise à jour | Langue | Info" },  // STR_TILE_SYSTEM_SUB

  // Connection
  { "WLAN-Einstellungen", "WiFi settings",     "Réglages WiFi" },  // STR_BTN_WIFI_SETTINGS
  { "Nicht konfiguriert", "Not configured",    "Non configuré" },  // STR_BTN_WIFI_NONE
  { "WLAN-Status",        "WiFi status",       "État du WiFi" },  // STR_BTN_WIFI_STATUS
  { "Nicht verbunden",    "Not connected",     "Sans connexion" },  // STR_BTN_WIFI_STATUS_SUB
  { "Server, OTA, Logs",  "Server, OTA, logs", "Serveur, OTA, journaux" },  // STR_BTN_WEB_SUB
  { "Webserver",          "Web server",        "Serveur web" },  // STR_WEB_SERVER
  { "Wartung",            "Maintenance",       "Maintenance" },  // STR_WEB_MAINT
  { "Einstellungen",      "Settings",          "Réglages" },  // STR_WEB_CONFIG
  { "Aus: Port 80 antwortet nicht.",
    "Off: nothing answers on port 80.",
    "Désactivé : inaccessible depuis le navigateur." },  // STR_WEB_SERVER_HINT
  { "Schaltet die Weboberfläche im Netz an und aus. Ausgeschaltet antwortet Port 80 nicht mehr - außer FilaMan hat ein Geräte-Token hinterlegt, dann bleibt allein dessen Tag-Auslöser erreichbar.",
    "Turns the web interface on and off across the network. Switched off, port 80 stops answering - unless FilaMan holds a device token, in which case only its tag trigger stays reachable.",
    "Active ou désactive l'interface web sur le réseau. Désactivée, elle ne répond plus (port 80) - sauf avec FilaMan, si la balance y est associée : seules les lectures et écritures de tag demandées par FilaMan restent alors possibles." },  // STR_WEB_SERVER_INFO
  { "Liefert Firmware-Upload, Logs, Neustart und das Tag-Schreiben. Standardmäßig aus: schreibt Firmware und NFC-Tags, ohne Passwort.",
    "Serves firmware upload, logs, restart and tag writing. Off by default: these write firmware and NFC tags, with no password.",
    "Rend accessibles dans le navigateur l'envoi de firmware, les journaux, le redémarrage et l'écriture de tags. Désactivé par défaut : sans mot de passe, tout appareil du réseau pourrait installer un firmware et écrire des tags NFC." },  // STR_WEB_MAINT_HINT
  { "Firmware, Logs, Tags, Neustart",
    "Firmware, logs, tags, restart",
    "Firmware, journaux, tags, redémarrage" },  // STR_WEB_MAINT_SUB
  { "Liefert die Tag-Einstellungen, Trocknung, Drucker, Etiketten und das Backend mit seinen Zugangsdaten. Standardmäßig aus: ändert Einstellungen ohne Passwort.",
    "Serves the tag settings, drying, printer, labels and the backend with its credentials. Off by default: changes settings with no password.",
    "Rend accessibles dans le navigateur les réglages des tags, le séchage, l'imprimante, les étiquettes et le backend avec ses identifiants. Désactivé par défaut : sans mot de passe, tout appareil du réseau pourrait modifier les réglages." },  // STR_WEB_CONFIG_HINT
  { "Trocknung, Drucker, Etiketten, Backend",
    "Drying, printer, labels, backend",
    "Séchage, imprimante, étiquettes, backend" },  // STR_WEB_CONFIG_SUB

  // Scale
  { "Spulen & Waage", "Spools & scale", "Bobines et balance" },  // STR_SCALE_TITLE
  { "Kalibrierung",   "Calibration",    "Étalonnage" },  // STR_BTN_CALIBRATE
  { "Beutelgewicht",  "Bag weight",     "Poids du sachet" },  // STR_BTN_BAGWEIGHT

  // Calibration
  { "Kalibrierung",             "Calibration",              "Étalonnage" },  // STR_CAL_TITLE
  { "Fehler: Gewicht = 0",      "Error: weight = 0",        "Erreur : poids = 0" },  // STR_CAL_ZERO_ERR
  { LV_SYMBOL_OK "  Berechnen", LV_SYMBOL_OK "  Calculate", LV_SYMBOL_OK "  Calculer" },  // STR_BTN_CALCULATE

  // Bag weight
  { "Vakuumbeutel inkl. Silikagelpack in Gramm, 0 = kein Beutel",
    "Vacuum bag incl. silica gel pack in grams, 0 = no bag",
    "Sachet sous vide, gel de silice en g, 0 = sans sachet" },  // STR_BAG_DESC
  { "%.1fg gespeichert", "%.1fg saved",   "%.1fg enregistré" },  // STR_BAG_SAVED
  { "Ungültiger Wert",   "Invalid value", "Valeur invalide" },  // STR_BAG_INVALID

  // Display
  { "Display", "Display", "Affichage" },  // STR_DISPLAY_TITLE
  { LV_SYMBOL_IMAGE "  Helligkeit",
    LV_SYMBOL_IMAGE "  Brightness",
    LV_SYMBOL_IMAGE "  Luminosité" },  // STR_BRIGHT_LABEL
  { LV_SYMBOL_EYE_OPEN "  Dimmen nach (Min.)",
    LV_SYMBOL_EYE_OPEN "  Dim after (min.)",
    LV_SYMBOL_EYE_OPEN "  Atténuer après (min)" },  // STR_DIM_LABEL
  { LV_SYMBOL_POWER "  Tiefschlaf nach (Min.)",
    LV_SYMBOL_POWER "  Deep sleep after (min.)",
    LV_SYMBOL_POWER "  Veille profonde après (min)" },  // STR_SLEEP_LABEL

  // System
  { "System", "System",
    "Système" },  // STR_SYSTEM_TITLE
  { "Sprache, Datum, Zeitzone", "Language, date, time zone",
    "Langue, date, fuseau horaire" },  // STR_BTN_LANG_SUB
  { "Firmware Update", "Firmware Update",
    "Mise à jour firmware" },  // STR_BTN_FW_UPDATE
  { "Browser oder GitHub", "Browser or GitHub",
    "Navigateur ou GitHub" },  // STR_BTN_FW_SUB
  { "Info & Unterstützung", "Info & Support",
    "Info et soutien" },  // STR_BTN_INFO
  { "Anleitung - Ko-fi - GitHub - Discord - MakerWorld", "Manual - Ko-fi - GitHub - Discord - MakerWorld",
    "Manuel - Ko-fi - GitHub - Discord - MakerWorld" },  // STR_BTN_INFO_SUB

  // Language screen
  { "Sprache / Language", "Sprache / Language", "Langue / Language" },  // STR_LANG_TITLE
  { "Sprache und Datumsformat starten das Gerät neu.",
    "Language and date format restart the device.",
    "Choisir une langue ou un format de date redémarre l'appareil." },  // STR_LANG_HINT
  { "Datum / Date format:", "Datum / Date format:", "Format de date :" },  // STR_DATE_FMT_LABEL

  // OTA
  { "Firmware Update", "Firmware Update",
    "Mise à jour firmware" },  // STR_OTA_TITLE
  { "Upload via Webbrowser", "Upload via web browser",
    "Envoi par navigateur web" },  // STR_OTA_BROWSER
  { ".bin vom PC + SD-Logging", "Upload from PC + SD logging",
    "Depuis le PC + journal SD" },  // STR_OTA_BROWSER_SUB
  { "Update über GitHub", "Update from GitHub",
    "Mise à jour par GitHub" },  // STR_OTA_GITHUB
  { "Direkt-Update aus GitHub Releases", "Direct update from GitHub Releases",
    "Mise à jour directe depuis GitHub Releases" },  // STR_OTA_GITHUB_SUB
  { "Browser Update", "Browser Update",
    "Mise à jour par navigateur" },  // STR_OTA_BROWSER_TITLE
  { LV_SYMBOL_WARNING "  Kein WiFi\nBitte zuerst WiFi einrichten.",
    LV_SYMBOL_WARNING "  No WiFi\nPlease set up WiFi first.",
    LV_SYMBOL_WARNING "  Pas de WiFi\nConfigurez d'abord le WiFi." },  // STR_OTA_NO_WIFI
  { "Browser öffnen und aufrufen:",
    "Open browser and go to:",
    "Ouvrez un navigateur et allez à :" },  // STR_OTA_OPEN_BROWSER
  { LV_SYMBOL_WIFI "  Warte auf Upload...",
    LV_SYMBOL_WIFI "  Waiting for upload...",
    LV_SYMBOL_WIFI "  Attente de l'envoi..." },  // STR_OTA_WAITING
  { LV_SYMBOL_DOWNLOAD "  Lade hoch...",
    LV_SYMBOL_DOWNLOAD "  Uploading...",
    LV_SYMBOL_DOWNLOAD "  Envoi en cours..." },  // STR_OTA_UPLOADING
  { LV_SYMBOL_OK "  Update OK! Starte neu...",
    LV_SYMBOL_OK "  Update OK! Restarting...",
    LV_SYMBOL_OK "  Mise à jour OK ! Redémarrage..." },  // STR_OTA_SUCCESS
  { LV_SYMBOL_WARNING "  Update fehlgeschlagen",
    LV_SYMBOL_WARNING "  Update failed",
    LV_SYMBOL_WARNING "  Échec de la mise à jour" },  // STR_OTA_FAIL
  { "Aktuell: %s", "Current: %s", "Actuelle : %s" },  // STR_OTA_CURRENT

  // QR Popups
  { "Projekt gefällt dir? Kauf mir einen Kaffee!",
    "Support this project!",
    "Le projet vous plaît ? Offrez-moi un café !" },  // STR_QR_KOFI_DESC
  { "Quellcode, Releases & Dokumentation",
    "Source code, releases & docs",
    "Code source, versions et documentation" },  // STR_QR_GITHUB_DESC
  { "Community, Fragen & Support",
    "Community, questions & support",
    "Communauté, questions et entraide" },  // STR_QR_DISCORD_DESC
  { "3D-Modelle & Designs auf MakerWorld",
    "3D models & designs on MakerWorld",
    "Modèles 3D et créations sur MakerWorld" },  // STR_QR_MAKER_DESC

  // Weight popup
  { "Heute getrocknet\nspeichern?", "Save dried\ntoday?",
    "Enregistrer le séchage\nd'aujourd'hui ?" },  // STR_POPUP_DRIED_Q
  { "Ja, bestätigen",               "Yes, confirm",       "Oui, confirmer" },  // STR_BTN_CONFIRMED


  // Link Flow
  { "Bambu-Spule verknüpfen", "Link Bambu spool",  "Lier une bobine Bambu" },  // STR_LINK_BAMBU_TITLE
  { "Unbekannte Spule",       "Unknown spool",     "Bobine inconnue" },  // STR_LINK_NTAG_TITLE
  { "Spool-ID eingeben",      "Enter Spool-ID",    "Saisir l'ID de bobine" },  // STR_BTN_ENTER_ID
  { "Aus Liste wählen",       "Choose from list",  "Choisir dans la liste" },  // STR_BTN_FROM_LIST
  { "Spoolman Spool-ID",      "Spoolman Spool-ID", "ID de bobine Spoolman" },  // STR_LINK_ID_TITLE
  { "Prüfe...",               "Checking...",       "Vérification..." },  // STR_LINK_CHECKING
  { "ID nicht gefunden",      "ID not found",      "ID introuvable" },  // STR_LINK_ID_NOT_FOUND
  { "HTTP Fehler %d",         "HTTP Error %d",     "Erreur HTTP %d" },  // STR_LINK_HTTP_ERR
  { "JSON Fehler",            "JSON error",        "Erreur JSON" },  // STR_LINK_JSON_ERR
  { "Kein WLAN",              "No WiFi",           "Pas de WiFi" },  // STR_LINK_NO_WIFI
  { LV_SYMBOL_WARNING "  Spule bereits verknüpft",
    LV_SYMBOL_WARNING "  Tag already assigned!",
    LV_SYMBOL_WARNING "  Bobine déjà liée" },  // STR_WARN_A_TITLE
  { LV_SYMBOL_WARNING "  Trotzdem verknüpfen",
    LV_SYMBOL_WARNING "  Link anyway",
    LV_SYMBOL_WARNING "  Lier quand même" },  // STR_BTN_OVERWRITE
  { "Material stimmt nicht überein", "Material mismatch", "Le matériau ne correspond pas" },  // STR_WARN_B_TITLE
  { "Tag:      %s\nSpoolman: %s  (#%d)\n\nFalsche ID? Bitte nochmal prüfen.",
    "Tag:      %s\nSpoolman: %s  (#%d)\n\nWrong ID? Please double-check.",
    "Tag :      %s\nSpoolman : %s  (#%d)\n\nMauvais ID ? Vérifiez-le." },  // STR_WARN_B_DETAILS
  { "Hersteller wählen  (%d Spulen)", "Choose vendor  (%d spools)",
    "Choisir le fabricant  (%d bobines)" },  // STR_VENDOR_TITLE
  { "Material wählen",                "Choose material",            "Choisir le matériau" },  // STR_MAT_TITLE
  { "Keine Spulen ohne Tag\nin Spoolman gefunden.",
    "No unlinked spools\nfound in Spoolman.",
    "Aucune bobine sans tag\ntrouvée dans Spoolman." },  // STR_NO_VENDORS
  { "Keine Materialien gefunden.", "No materials found.",
    "Aucun matériau trouvé." },  // STR_NO_MATERIALS
  { "Keine passenden Spulen.\nBitte per ID verknüpfen.", "No matching spools.\nPlease link via ID.",
    "Aucune bobine correspondante.\nLiez la bobine par son ID." },  // STR_NO_SPOOLS
  { "Verknüpfen?", "Link this spool?",
    "Lier cette bobine ?" },  // STR_CONFIRM_LINK
  { LV_SYMBOL_OK "  Verknüpfen", LV_SYMBOL_OK "  Link",
    LV_SYMBOL_OK "  Lier" },  // STR_LINK_OK

  // Tare
  { LV_SYMBOL_WARNING "  Waage nicht bereit",
    LV_SYMBOL_WARNING "  Scale not ready",
    LV_SYMBOL_WARNING "  Balance non prête" },  // STR_TARE_NOT_READY
  { "API Fehler", "API Error", "Erreur d'API" },  // STR_API_ERROR

  // Reboot popup
  { "Neustart erforderlich", "Restart required", "Redémarrage nécessaire" },  // STR_REBOOT_TITLE
  { "Einstellung wird nach\ndem Neustart aktiv.",
    "Setting takes effect\nafter restart.",
    "Le réglage s'applique après\nle redémarrage." },  // STR_REBOOT_MSG
  { LV_SYMBOL_REFRESH "  Jetzt neu starten",
    LV_SYMBOL_REFRESH "  Restart now",
    LV_SYMBOL_REFRESH "  Redémarrer" },  // STR_REBOOT_BTN

  // WiFi quality
  { "Ausgezeichnet", "Excellent",    "Excellent" },  // STR_WIFI_QUAL_EXCELLENT
  { "Gut",           "Good",         "Bon" },  // STR_WIFI_QUAL_GOOD
  { "Mittel",        "Medium",       "Moyen" },  // STR_WIFI_QUAL_MEDIUM
  { "Schwach",       "Weak",         "Faible" },  // STR_WIFI_QUAL_WEAK
  { "Verbunden",     "Connected",    "Connecté" },  // STR_WIFI_STATUS_CONNECTED
  { "Getrennt",      "Disconnected", "Déconnecté" },  // STR_WIFI_STATUS_DISCONNECTED

  // Numpad buttons
  { LV_SYMBOL_OK "  Speichern", LV_SYMBOL_OK "  Save", LV_SYMBOL_OK "  Enregistrer" },  // STR_BTN_SAVE

  // Spool list title
  { "Alle", "All", "Toutes" },  // STR_SPOOLS_ALL

  // Settings calibration sub
  { "Faktor: %.2f", "Factor: %.2f", "Facteur : %.2f" },  // STR_CAL_FACTOR_SHORT

  // Archive confirm
  { "Spule wirklich\narchivieren?", "Really archive\nthis spool?",
    "Voulez-vous vraiment\narchiver cette bobine ?" },  // STR_ARCHIVE_CONFIRM


  // Bag weight current label
  { "Aktuell: %.0f g", "Current: %.0f g", "Actuel : %.0f g" },  // STR_BAG_CURRENT

  // Warn popup A fields
  { "Spule #%d  |  %s %s\nAkt. Tag: %s",
    "Spool #%d  |  %s %s\nCur. tag: %s",
    "Bobine #%d  |  %s %s\nTag : %s" },  // STR_WARN_A_SPOOL_INFO
  { "Spule #%d\nAkt. Tag: %s",
    "Spool #%d\nCur. tag: %s",
    "Bobine #%d\nTag : %s" },  // STR_WARN_A_SPOOL_SHORT

  // Link entry context
  { "%s | nicht in Spoolman", "%s | not in Spoolman", "%s | absente de Spoolman" },  // STR_LINK_CTX_NOT_IN_SM


  // First boot welcome screen
  { "Willkommen!",
    "Welcome!",
    "Bienvenue !" },  // STR_FIRSTBOOT_TITLE

  // Extra fields screen
  { "Spoolman Extra-Felder",
    "Spoolman Extra Fields",
    "Champs supplémentaires Spoolman" },  // STR_EXTRA_FIELDS_TITLE
  { "Prüfen...",
    "Checking...",
    "Vérification..." },  // STR_EXTRA_FIELDS_CHECKING
  { LV_SYMBOL_OK "  Vorhanden: %s",
    LV_SYMBOL_OK "  Present: %s",
    LV_SYMBOL_OK "  Présents : %s" },  // STR_EXTRA_FIELDS_ALL_OK
  { LV_SYMBOL_WARNING "  Fehlende Felder: %s",
    LV_SYMBOL_WARNING "  Missing fields: %s",
    LV_SYMBOL_WARNING "  Champs manquants : %s" },  // STR_EXTRA_FIELDS_MISSING
  { "Lege Felder an...",
    "Creating fields...",
    "Création des champs..." },  // STR_EXTRA_FIELDS_CREATING
  { LV_SYMBOL_WARNING "  Fehler beim Anlegen: %s",
    LV_SYMBOL_WARNING "  Error creating: %s",
    LV_SYMBOL_WARNING "  Échec de la création : %s" },  // STR_EXTRA_FIELDS_CREATE_FAIL
  { LV_SYMBOL_WARNING "  Kein WiFi",
    LV_SYMBOL_WARNING "  No WiFi",
    LV_SYMBOL_WARNING "  Pas de WiFi" },  // STR_EXTRA_FIELDS_NO_WIFI
  { LV_SYMBOL_WARNING "  Kein Spoolman konfiguriert",
    LV_SYMBOL_WARNING "  No Spoolman configured",
    LV_SYMBOL_WARNING "  Aucun Spoolman configuré" },  // STR_EXTRA_FIELDS_NO_SPOOLMAN

  // Calibration reminder screen
  { "Waage kalibrieren",
    "Calibrate scale",
    "Étalonner la balance" },  // STR_CAL_REMINDER_TITLE
  { LV_SYMBOL_EDIT "  Jetzt kalibrieren",
    LV_SYMBOL_EDIT "  Calibrate now",
    LV_SYMBOL_EDIT "  Étalonner" },  // STR_CAL_REMINDER_NOW

  // Calibration TARE hint

  // Extra fields test button

  // Spoolman IP validation
  { "Verbindung wird geprüft...",
    "Testing connection...",
    "Test de la connexion..." },  // STR_SPOOLMAN_TESTING
  { LV_SYMBOL_WARNING "  Spoolman nicht erreichbar",
    LV_SYMBOL_WARNING "  Spoolman not reachable",
    LV_SYMBOL_WARNING "  Spoolman injoignable" },  // STR_SPOOLMAN_FAIL
  { "Erneut versuchen",
    "Retry",
    "Réessayer" },  // STR_SPOOLMAN_RETRY
  { "Überspringen",
    "Skip",
    "Ignorer" },  // STR_SPOOLMAN_SKIP

  // More info filament screen
  { "Mehr Info",
    "More info",
    "Plus d'infos" },  // STR_BTN_MORE_INFO

  // GitHub OTA check screen
  { "GitHub Update",
    "GitHub Update",
    "Mise à jour GitHub" },  // STR_GH_OTA_TITLE
  { "Auf Updates prüfen",
    "Check for Updates",
    "Rechercher des mises à jour" },  // STR_GH_OTA_CHECK_BTN
  { "Prüfen...",
    "Checking...",
    "Recherche..." },  // STR_GH_OTA_CHECKING
  { "Kein WLAN - bitte zuerst verbinden",
    "No WiFi - please connect first",
    "Pas de WiFi - connectez-vous d'abord" },  // STR_GH_OTA_NO_WIFI
  { "Bereits aktuell",
    "Already up to date",
    "Déjà à jour" },  // STR_GH_OTA_UP_TO_DATE
  { "Update verfügbar: %s",
    "Update available: %s",
    "Mise à jour disponible : %s" },  // STR_GH_OTA_UPDATE_AVAIL
  { "Jetzt installieren",
    "Install Now",
    "Installer maintenant" },  // STR_GH_OTA_UPDATE_BTN
  { "Installiere... bitte warten",
    "Installing... please wait",
    "Installation... veuillez patienter" },  // STR_GH_OTA_FLASHING
  { "Update erfolgreich - startet neu...",
    "Update successful - restarting...",
    "Mise à jour réussie - redémarrage..." },  // STR_GH_OTA_FLASH_OK
  { "Update fehlgeschlagen",
    "Update failed",
    "Échec de la mise à jour" },  // STR_GH_OTA_FLASH_FAIL
  { "Installiert: %s",
    "Installed: %s",
    "Installée : %s" },  // STR_GH_OTA_INSTALLED
  { "Vorabversionen",
    "Pre-release",
    "Pré-versions" },  // STR_GH_OTA_PRERELEASE
  { "Automatisch suchen",
    "Auto check",
    "Recherche auto" },  // STR_GH_OTA_AUTOCHECK
  { "Ältere Version verfügbar: %s",
    "Older release available: %s",
    "Version plus ancienne disponible : %s" },  // STR_GH_OTA_OLDER
  { "Zurückstufen",
    "Downgrade",
    "Rétrograder" },  // STR_GH_OTA_DOWNGRADE_BTN
  { "Auf %s zurückstufen?\nDiese Version ist älter als die installierte.",
    "Downgrade to %s?\nThis release is older than the installed one.",
    "Revenir à %s ?\nCette version est plus ancienne que celle installée." },  // STR_GH_OTA_DOWNGRADE_ASK

  { "Last Used Modus",
    "Last Used Mode",
    "Mode Last Used" },  // STR_BTN_LASTUSED_MODE
  { "OpenSpoolMan oder SpoolmanScale",
    "OpenSpoolMan or SpoolmanScale",
    "OpenSpoolMan ou SpoolmanScale" },  // STR_BTN_LASTUSED_MODE_SUB
  { "Last Used Modus",
    "Last Used Mode",
    "Mode Last Used" },  // STR_LASTUSED_TITLE
  { "OpenSpoolMan",
    "OpenSpoolMan",
    "OpenSpoolMan" },  // STR_LASTUSED_OPT_OSM
  { "Zuletzt gewogen",
    "Last Weighed",
    "Dernière pesée" },  // STR_LASTUSED_OPT_WEIGHED
  { "Wird die Nutzung deines Filaments in Spoolman genau getrackt, z.B. automatisch durch OpenSpoolMan beim Bambu Lab Drucker, dann wird auf dem Hauptscreen das Datum der letzten Benutzung aus Spoolman angezeigt.",
    "If your filament usage is tracked in Spoolman, e.g. automatically via OpenSpoolMan with a Bambu Lab printer, the main screen will show the date of the last use from Spoolman.",
    "Si la consommation de votre filament est suivie avec précision dans Spoolman, par exemple automatiquement par OpenSpoolMan avec une imprimante Bambu Lab, l'écran principal affiche la date de dernière utilisation enregistrée dans Spoolman." },  // STR_LASTUSED_DESC_OSM
  { "Wird das 'Last Used' Feld in Spoolman nicht aktiv von dir genutzt, dann benutzt SpoolmanScale dieses Feld, um das Datum des letzten Gewichtsupdates zu speichern. Der Hauptscreen zeigt dann 'Zuletzt gewogen' statt 'Zuletzt benutzt'.",
    "If you don't actively use the 'Last Used' field in Spoolman, SpoolmanScale will use it to store the date of the last weight update. The main screen will then show 'Last Weighed' instead of 'Last Used'.",
    "Si vous ne vous servez pas du champ 'Last Used' (Dernière utilisation) de Spoolman, SpoolmanScale y inscrit la date de la dernière mise à jour du poids. L'écran principal affiche alors 'Dernière pesée' au lieu de 'Dernier usage'." },  // STR_LASTUSED_DESC_WEIGHED
  // FilaMan keeps both values itself, so the wording differs from Spoolman:
  // nothing is written, the scale only picks which source it reads.
  { "FilaMan",
    "FilaMan",
    "FilaMan" },  // STR_LASTUSED_OPT_FILAMAN
  { "FilaMan pflegt 'Zuletzt benutzt' selbst und trägt dort echten Druckverbrauch ein, z.B. über seine Druckeranbindung. Solange noch kein Druck erfasst wurde, zeigt der Hauptscreen ersatzweise die letzte Wägung an.",
    "FilaMan maintains 'Last Used' itself and records real print consumption there, e.g. through its printer integration. Until a print has been recorded, the main screen falls back to the last weighing.",
    "FilaMan renseigne lui-même la date de dernière utilisation d'après la consommation réelle des impressions, par exemple via sa connexion à l'imprimante. Tant qu'aucune impression n'est enregistrée, l'écran principal affiche à la place la dernière pesée." },  // STR_LASTUSED_DESC_FILAMAN_USED
  { "FilaMan protokolliert jede Wägung mit Zeitstempel, auch die von dieser Waage. Der Hauptscreen zeigt dann 'Zuletzt gewogen' und damit, wann du die Spule zuletzt in der Hand hattest. Es wird nichts zusätzlich gespeichert.",
    "FilaMan logs every weighing with a timestamp, including the ones from this scale. The main screen then shows 'Last Weighed', i.e. when you last handled the spool. Nothing extra is stored.",
    "FilaMan enregistre la date de chaque pesée, y compris celles faites avec cette balance. L'écran principal affiche alors 'Dernière pesée', c'est-à-dire la dernière fois que vous avez eu la bobine en main. La balance n'écrit rien de plus." },  // STR_LASTUSED_DESC_FILAMAN_WEIGHED
  { "Druckverbrauch oder Wägung",
    "Print usage or weighing",
    "Consommation ou pesée" },  // STR_BTN_LASTUSED_MODE_SUB_FM
  // BamBuddy keeps both dates itself: last_used is stamped when a print
  // consumes the spool, last_weighed_at when a weight is written. Neither is
  // ours to fill, so unlike Spoolman nothing is repurposed here.
  { "BamBuddy",
    "BamBuddy",
    "BamBuddy" },  // STR_LASTUSED_OPT_BAMBUDDY
  { "BamBuddy trägt 'Zuletzt benutzt' selbst ein, wenn ein Druck von dieser Spule verbraucht. Solange kein Druck erfasst wurde, zeigt der Hauptscreen ersatzweise die letzte Wägung an.",
    "BamBuddy fills 'last used' itself when a print consumes this spool. Until a print has been recorded, the main screen falls back to the last weighing.",
    "BamBuddy renseigne lui-même la date de dernier usage quand une impression consomme du filament de cette bobine. Tant qu'aucune impression n'a été enregistrée, l'écran principal affiche la dernière pesée à la place." },  // STR_LASTUSED_DESC_BAMBUDDY_USED
  { "BamBuddy stempelt jede Wägung mit Zeitstempel, auch die von dieser Waage. Der Hauptscreen zeigt dann 'Zuletzt gewogen'. Nur das BamBuddy-Inventar führt dieses Feld - mit einem Spoolman-Server dahinter bleibt es leer.",
    "BamBuddy stamps every weighing, including the ones from this scale. The main screen then shows 'last weighed'. Only the BamBuddy inventory keeps this field - with a Spoolman server behind it, it stays empty.",
    "BamBuddy enregistre la date de chaque pesée, y compris celles faites avec cette balance. L'écran principal affiche alors 'Dernière pesée'. Seul l'inventaire propre à BamBuddy conserve cette date : si BamBuddy s'appuie sur un serveur Spoolman, elle reste vide." },  // STR_LASTUSED_DESC_BAMBUDDY_WEIGHED
  { "Druckverbrauch oder Wägung",
    "Print usage or weighing",
    "Consommation ou pesée" },  // STR_BTN_LASTUSED_MODE_SUB_BB
  // BamBuddy's own inventory stores consumption and derives the rest, so it
  // cannot hold more filament than the label promises. Asked before writing
  // rather than letting the value snap back on the next scan.
  { "Mehr als das Etikett",
    "More than the label",
    "Dépasse l'étiquette" },  // STR_BB_CAP_TITLE
  { "Gemessen: %.0f g. Das Etikett sagt %.0f g. Mehr, als das Etikett hergibt, lässt sich nicht speichern - der Rest stünde danach wieder auf voll.",
    "Measured: %.0f g. The label says %.0f g. No more than the label allows can be stored, so the remainder would read as full again.",
    "Mesuré : %.0f g. L'étiquette indique %.0f g. Impossible d'enregistrer plus que l'étiquette : le poids restant serait ramené à celui d'une bobine pleine." },  // STR_BB_CAP_BODY
  { "Etikett auf %.0f g anheben",
    "Raise label to %.0f g",
    "Porter l'étiquette à %.0f g" },  // STR_BB_CAP_RAISE
  { "Etikett behalten",
    "Keep the label",
    "Garder l'étiquette" },  // STR_BB_CAP_KEEP
  { "Trocknungsdatum",
    "Drying date",
    "Date de séchage" },  // STR_BB_DRIED_TITLE
  { "Nicht speichern",
    "Do not store",
    "Ne pas mémoriser" },  // STR_BB_DRIED_OFF
  { "Das Datum bleibt leer",
    "The date stays empty",
    "La date reste vide" },  // STR_BB_DRIED_OFF_SUB
  { "Spoolman hinter BamBuddy",
    "Spoolman behind BamBuddy",
    "Spoolman derrière BamBuddy" },  // STR_BB_DRIED_SPOOLMAN
  { "In extra.last_dried auf dem Spoolman-Server",
    "Into extra.last_dried on the Spoolman server",
    "Dans extra.last_dried sur le serveur Spoolman" },  // STR_BB_DRIED_SPOOLMAN_SUB
  { "Nur wenn BamBuddy auf einen Spoolman-Server zeigt",
    "Only when BamBuddy points at a Spoolman server",
    "Si BamBuddy pointe vers un serveur Spoolman" },  // STR_BB_DRIED_SPOOLMAN_NA
  { "Ins Notizfeld",
    "Into the note field",
    "Dans le champ note" },  // STR_BB_DRIED_NOTE
  { "Als [last_dried:JJJJ-MM-TT] in der Notiz",
    "As [last_dried:YYYY-MM-DD] in the note",
    "[last_dried:AAAA-MM-JJ] dans la note" },  // STR_BB_DRIED_NOTE_SUB
  { "Neuere BamBuddy-Versionen haben ein eigenes Feld für das Trocknungsdatum, die Waage schreibt dann immer dorthin. Ältere haben keines: Das Notizfeld geht immer und behält den übrigen Text, der andere Weg schreibt in last_dried auf dem Spoolman-Server hinter BamBuddy.",
    "Newer BamBuddy versions have their own field for the drying date, and the scale always writes there. Older ones have none: the note field always works and keeps the rest of the text, the other route writes into last_dried on the Spoolman server behind BamBuddy.",
    "Les versions récentes de BamBuddy ont leur propre champ pour la date de séchage, la balance y écrit alors toujours. Les anciennes n'en ont pas : le champ note fonctionne dans tous les cas et garde le reste du texte, l'option 'Spoolman derrière BamBuddy' écrit dans last_dried, sur le serveur Spoolman relié à BamBuddy." },  // STR_BB_DRIED_INFO
  // Short forms for the connection test line, which has room for about 34
  // characters. The "Inventar:" prefix is what says this names the data
  // source and not the backend - bare "Spoolman" always means the native one.
  { "Inventar: BamBuddy",
    "Inventory: BamBuddy",
    "Inventaire : BamBuddy" },  // STR_BB_INV_OWN
  { "Inventar: Spoolman",
    "Inventory: Spoolman",
    "Inventaire : Spoolman" },  // STR_BB_INV_SPOOLMAN
  // Label above the database name on the backend screen. Same word as the
  // short form above, so the two places do not invent two vocabularies.
  { "Inventar",
    "Inventory",
    "Inventaire" },  // STR_BACKEND_INVENTORY

  // AMS view. The unit names are built here rather than taken from the
  // server: both backends generate their own "AMS A" style labels, and a
  // generated English label would land on the screen untranslated.
  { "AMS-Status",
    "AMS status",
    "État de l'AMS" },  // STR_AMSV_TITLE
  { "AMS ansehen",
    "Show the AMS",
    "Voir l'AMS" },  // STR_AMSV_BTN
  { "Fächer des Druckers",
    "The printer's bays",
    "Les bacs de l'imprimante" },  // STR_AMSV_BTN_SUB
  { "Neu laden",
    "Reload",
    "Recharger" },  // STR_AMSV_RELOAD
  { "AMS wird gelesen...",
    "Reading the AMS...",
    "Lecture de l'AMS..." },  // STR_AMSV_LOADING
  { "AMS %d",
    "AMS %d",
    "AMS %d" },  // STR_AMSV_UNIT
  { "AMS HT %d",
    "AMS HT %d",
    "AMS HT %d" },  // STR_AMSV_UNIT_HT
  { "Extern",
    "External",
    "Externe" },  // STR_AMSV_UNIT_EXT
  { "Leer",
    "Empty",
    "Vide" },  // STR_AMSV_EMPTY
  { "%d%%",
    "%d%%",
    "%d%%" },  // STR_AMSV_HUM_PCT
  { "Stufe %d",
    "Step %d",
    "Niveau %d" },  // STR_AMSV_HUM_LEVEL
  // Says why the bays are still there. FilaMan keeps the assignment in its
  // database but temperature and humidity are live MQTT readings, so an
  // unreachable printer shows full bays with no climate - which looks like a
  // fault in the scale unless the line explains it.
  { "offline, letzter Stand",
    "offline, last known state",
    "hors ligne, dernier état" },  // STR_AMSV_OFFLINE
  // Not the same as offline: the server has simply never heard from its
  // driver. Saying "offline" there blames the printer for the server.
  { "Status unbekannt",
    "state unknown",
    "état inconnu" },  // STR_AMSV_UNKNOWN
  { "Kein AMS gemeldet",
    "No AMS reported",
    "Aucun AMS signalé" },  // STR_AMSV_NO_AMS
  { "Kein Drucker gefunden",
    "No printer found",
    "Aucune imprimante trouvée" },  // STR_AMSV_NO_PRINTER
  { "Server antwortet %d",
    "The server answers %d",
    "Le serveur répond %d" },  // STR_AMSV_ERR_HTTP
  { "Kein Netz",
    "No network",
    "Pas de réseau" },  // STR_AMSV_ERR_NET
  { "Zu wenig Speicher für alle Fächer",
    "Not enough memory for every bay",
    "Mémoire insuffisante pour tous les bacs" },  // STR_AMSV_ERR_FULL
  { "Trocknet %d °C, %d min",
    "Drying %d °C, %d min",
    "Séchage %d °C, %d min" },  // STR_AMSV_DRYING_TIME
  { "Trocknet %d °C",
    "Drying %d °C",
    "Séchage %d °C" },  // STR_AMSV_DRYING_TEMP
  { "druckt %d%%",
    "printing %d%%",
    "imprime %d%%" },  // STR_AMSV_JOB
  // The printer's own states, in words. Bambu keeps the last job and its
  // 100 % on the wire after a print until the next one starts, so the
  // percentage alone would read "printing 100%" for days.
  { "pausiert bei %d%%",
    "paused at %d%%",
    "en pause à %d%%" },  // STR_AMSV_JOB_PAUSED
  { "Druck fertig",
    "print finished",
    "impression terminée" },  // STR_AMSV_STATE_FINISH
  { "Druck abgebrochen",
    "print failed",
    "impression échouée" },  // STR_AMSV_STATE_FAILED
  { "bereit",
    "idle",
    "prête" },  // STR_AMSV_STATE_IDLE
  { "bereitet vor",
    "preparing",
    "en préparation" },  // STR_AMSV_STATE_PREPARE
  // Which of several printers is on screen. Same in both languages, but
  // it goes through T() so a language that numbers differently can change it.
  { "%d/%d",
    "%d/%d",
    "%d/%d" },  // STR_AMSV_PRN_OF
  { "%s -> in welches Fach?",
    "%s -> into which bay?",
    "%s -> dans quel bac ?" },  // STR_AMSV_PICK_HEAD
  { "Spule ist zugeordnet",
    "The spool is assigned",
    "La bobine est affectée" },  // STR_AMSV_ASSIGNED
  { "Spule umgezogen",
    "The spool moved",
    "La bobine a changé de bac" },  // STR_AMSV_MOVED
  { "Zuordnung fehlgeschlagen",
    "Assignment failed",
    "Échec de l'affectation" },  // STR_AMSV_ASSIGN_FAIL
  { "Nach dem Wiegen ins AMS",
    "Into the AMS after weighing",
    "Vers l'AMS après la pesée" },  // STR_BBAMS_ASK
  { "Beim Abheben nach dem Fach fragen",
    "Ask for the bay on removal",
    "Demander le bac au retrait" },  // STR_BBAMS_ASK_SUB
  { "An: nach dem Wiegen einer bekannten Spule fragt die Waage beim Abheben, in welches AMS-Fach sie geht, und trägt das in BamBuddy ein.\n\nBamBuddy konfiguriert das Fach dabei über MQTT am Drucker mit - Material, Farbe und Temperaturen. Das ist gewollt, aber es wirkt auf den Drucker, nicht nur auf die Datenbank.",
    "On: after a known spool has been weighed, the scale asks on removal which AMS bay it goes into and records that in BamBuddy.\n\nBamBuddy also configures the bay on the printer over MQTT while doing so - material, colour and temperatures. That is intended, but it acts on the printer, not only on the database.",
    "Activé : quand vous retirez une bobine connue après sa pesée, la balance demande dans quel bac AMS vous la placez, puis l'enregistre dans BamBuddy.\n\nBamBuddy configure alors aussi ce bac sur l'imprimante par MQTT : matériau, couleur et températures. C'est voulu, mais cela agit sur l'imprimante, pas seulement sur la base de données." },  // STR_BBAMS_ASK_INFO
  { "Werkseinstellungen",         "Factory Reset",      "Réinitialisation" },  // STR_BTN_FACTORY_RESET
  { "Alle Einstellungen löschen", "Erase all settings", "Effacer tous les réglages" },  // STR_BTN_FACTORY_RESET_SUB
  { "Werkseinstellungen?",        "Factory Reset?",     "Réinitialiser ?" },  // STR_FACTORY_RESET_TITLE
  { "Alle Einstellungen werden gelöscht:\nWLAN, Server-Adresse, Kalibrierung,\nSprache und alle anderen Daten.\nDanach startet das Gerät neu.",
    "All settings will be erased:\nWiFi, server address, calibration,\nlanguage and all other data.\nThe device will restart afterwards.",
    "Tous les réglages seront effacés :\nWiFi, adresse du serveur, étalonnage,\nlangue et toutes les autres données.\nL'appareil redémarre ensuite." },  // STR_FACTORY_RESET_MSG
  { "Ja, alles löschen",     "Yes, erase everything", "Oui, tout effacer" },  // STR_FACTORY_RESET_CONFIRM
  { "Neu / Kopie",           "New / Copy",            "Nouveau / Copie" },  // STR_BTN_COPY_SPOOL
  { "Spule kopieren",        "Copy spool",            "Copier la bobine" },  // STR_COPY_TITLE
  { "Spoolman-ID eingeben",  "Enter Spoolman ID",     "Saisir l'ID Spoolman" },  // STR_COPY_ID_BTN
  { "Aktive Spulen",         "Active spools",         "Bobines actives" },  // STR_COPY_ACTIVE_BTN
  { "Archivierte Spulen",    "Archived spools",       "Bobines archivées" },  // STR_COPY_ARCHIVED_BTN
  { "Neue Spule anlegen?",   "Create new spool?",     "Créer une bobine ?" },  // STR_COPY_CONFIRM_TITLE
  { "Spule erstellt!",       "Spool created!",        "Bobine créée !" },  // STR_COPY_OK
  { "Fehler beim Erstellen", "Error creating spool",  "Échec de la création" },  // STR_COPY_FAIL
  { "Keine Spulen gefunden", "No spools found",       "Aucune bobine trouvée" },  // STR_COPY_NO_SPOOLS
  { "Unlink",                "Unlink",                "Dissocier" },  // STR_UNLINK_BTN
  { "Spule unlinken?",       "Unlink spool?",         "Dissocier la bobine ?" },  // STR_UNLINK_TITLE
  { "Löscht den Eintrag im Tag-Feld in Spoolman.\nDie Spule bleibt erhalten.",
    "Clears the tag field entry in Spoolman.\nThe spool itself is kept.",
    "Efface l'entrée du champ tag dans Spoolman.\nLa bobine elle-même est conservée." },  // STR_UNLINK_MSG
  { "Ja, unlinken", "Yes, unlink",
    "Oui, dissocier" },  // STR_UNLINK_CONFIRM
  { "Verbinde mit WLAN...", "Connecting to WiFi...",
    "Connexion au WiFi..." },  // STR_WIFI_CONNECTING_BOOT
  { "Gerät wird gestartet...", "Starting up, please wait...",
    "Démarrage de l'appareil..." },  // STR_BOOTING
  { "Neu starten", "Restart",
    "Redémarrer" },  // STR_BTN_REBOOT
  { "Gerät neu starten", "Restart device",
    "Redémarrer l'appareil" },  // STR_BTN_REBOOT_SUB
  { "Ganze Gramm", "Whole grams",
    "Grammes entiers" },  // STR_WHOLE_GRAM
  { "Mehr Hersteller gefunden - nicht gelistet? Per Spool-ID verknüpfen", "More vendors found - not listed? Use Spool-ID",
    "Liste incomplète - fabricant absent ? Liez par l'ID de bobine" },  // STR_LIST_MORE_VENDORS
  { "Mehr Materialien gefunden - nicht gelistet? Per Spool-ID verknüpfen", "More materials found - not listed? Use Spool-ID",
    "Liste incomplète - matériau absent ? Liez par l'ID de bobine" },  // STR_LIST_MORE_MATS

  // Auto-Weight: the help text behind the switch in the scale menu
  { "Liegt eine erkannte Spule 4 Sekunden still, wird ihr Gewicht ohne Beutel gesendet. Unter 1 g Änderung wird nichts gesendet. Ist sie mehr als 5 g schwerer als gespeichert, sendet die Waage nicht und fragt nach.",
    "When a recognised spool lies still for 4 seconds, its weight is sent, without the bag. Under 1 g of change nothing is sent. If it is more than 5 g heavier than stored, the scale sends nothing and asks.",
    "Quand une bobine reconnue reste immobile 4 secondes, son poids est envoyé, sans le sachet. En dessous de 1 g de différence, rien n'est envoyé. Si elle pèse plus de 5 g de plus que la valeur enregistrée, la balance n'envoie rien et demande." },  // STR_AUTO_WEIGHT_INFO
  { "Lagerort",
    "Location",
    "Emplacement" },  // STR_BTN_LOCATION
  { "Lagerort wählen",
    "Select location",
    "Choisir l'emplacement" },  // STR_LOCATION_TITLE
  { LV_SYMBOL_CLOSE " Kein Lagerort",
    LV_SYMBOL_CLOSE " No location",
    LV_SYMBOL_CLOSE " Aucun emplacement" },  // STR_LOCATION_NONE
  { "Lade...",
    "Loading...",
    "Chargement..." },  // STR_LOCATION_LOADING
  { "Kein WLAN",
    "No WiFi",
    "Pas de WiFi" },  // STR_LOCATION_NO_WIFI
  { "Keine Spoolman-Lagerorte gefunden",
    "No Spoolman locations found",
    "Aucun emplacement Spoolman trouvé" },  // STR_LOCATION_NO_LOCATIONS
  { "Leere Lagerorte werden nicht angezeigt",
    "Empty locations are not shown",
    "Les emplacements vides ne sont pas affichés" },  // STR_LOCATION_HINT_EMPTY
  { "Zu viele Lagerorte - nicht alle angezeigt",
    "Too many locations - not all shown",
    "Trop d'emplacements - tous ne sont pas affichés" },  // STR_LOCATION_LIMIT_HIT
  { "Ortsabfrage bei Entnahme", "Location on removal",
    "Demander l'emplacement au retrait" },  // STR_BTN_AUTO_LOC_POPUP
  { "Trocknungserinnerung",     "Drying Reminder",     "Rappel de séchage" },  // STR_BTN_DRYING_REMINDER
  { "Trocknungserinnerung",     "Drying Reminder",     "Rappel de séchage" },  // STR_DRYING_REMINDER_TITLE

  // Drying Reminder Screen
  { "Aus",      "Off",      "Désactivé" },  // STR_DRY_MODE_OFF
  { "Material", "Material", "Matériau" },  // STR_DRY_MODE_MATERIAL
  { "Manuell",  "Manual",   "Manuel" },  // STR_DRY_MODE_MANUAL
  { "Kein Ampelsignal aktiv.\n\nMaterial: Schwellwerte pro Filamenttyp\n(konfigurierbar im Browser).\n\nManuell: Eigene Grenzwerte in Tagen.",
    "No alert signal active.\n\nMaterial: Thresholds per filament type\n(configurable in browser).\n\nManual: Custom limits in days.",
    "Aucun code couleur (vert, jaune, rouge).\n\nMatériau : seuils par type de filament\n(réglables dans le navigateur).\n\nManuel : vos propres seuils, en jours." },  // STR_DRY_OFF_DESC
  { "Schwellwerte im Browser editierbar.", "Thresholds editable in browser.",
    "Seuils modifiables dans le navigateur." },  // STR_DRY_MAT_HINT
  { "Material", "Material",
    "Matériau" },  // STR_DRY_MAT_HDR_MAT
  { "Gelb (Tage)", "Yellow (days)",
    "Jaune (jours)" },  // STR_DRY_MAT_HDR_YELLOW
  { "Rot (Tage)", "Red (days)",
    "Rouge (jours)" },  // STR_DRY_MAT_HDR_RED
  { "Gelb ab", "Yellow from",
    "Jaune dès" },  // STR_DRY_MAN_YELLOW_LBL
  { "Rot ab", "Red from",
    "Rouge dès" },  // STR_DRY_MAN_RED_LBL
  { "Tippen zum Bearbeiten", "Tap to edit",
    "Touchez pour modifier" },  // STR_DRY_MAN_EDIT_HINT
  { "Grenzwerte gelten für alle Materialien.", "Limits apply to all materials.",
    "Ces seuils s'appliquent à tous les matériaux." },  // STR_DRY_MAN_INFO
  { "Tage", "days",
    "jours" },  // STR_DRY_DAYS_UNIT
  { "Gelb-Schwellwert", "Yellow threshold",
    "Seuil jaune" },  // STR_DRY_NUMPAD_YELLOW_TITLE
  { "Rot-Schwellwert", "Red threshold",
    "Seuil rouge" },  // STR_DRY_NUMPAD_RED_TITLE
  { "Effektive Werte (%.1fx Multiplikator eingerechnet)", "Effective values (%.1fx multiplier included)",
    "Valeurs effectives (facteur sous vide %.1fx inclus)" },  // STR_DRY_MAT_EFF_NOTE
  { "Versiegelt", "Sealed",
    "Sous vide" },  // STR_DRY_SEALED_HDR

  // Backend selection. "Spoolman" and "FilaMan" are product names and stay
  // untranslated, so they are not in this table.
  // "Server" described the technology, not the purpose. Both Spoolman and
  // FilaMan manage a filament inventory, and that is what the user picks
  // here. The address screen keeps "Server", because a server address is
  // literally what gets typed in there.
  { "Filamentverwaltung", "Filament manager", "Gestion du filament" },  // STR_BACKEND_TITLE
  { "Adresse",            "Address",          "Adresse" },  // STR_BACKEND_ADDRESS
  { "API-Key",            "API key",          "Clé d'API" },  // STR_BACKEND_APIKEY
  { "Device-Token",       "Device token",     "Jeton d'appareil" },  // STR_BACKEND_DEVICE_TOKEN
  { "gesetzt",            "set",              "en mémoire" },  // STR_BACKEND_SET
  { "fehlt",              "missing",          "à définir" },  // STR_BACKEND_MISSING

  // Web interface. The same server serves the firmware upload and the
  // FilaMan credentials, so the screen title stays neutral.
  { "Weboberfläche",         "Web interface",     "Interface web" },  // STR_WEB_TITLE
  { "Im Browser einrichten", "Set up in browser", "Config. navigateur" },  // STR_BTN_WEB_SETUP
  { "Weiter",                "Next",              "Suivant" },  // STR_BTN_NEXT
  // Shown instead of a spool count when the server answered but the number
  // could not be asked for yet, which is the normal FilaMan setup case.
  { "AN",                "ON",              "ON" },  // STR_ON
  { "AUS",               "OFF",             "OFF" },  // STR_OFF
  { "Im Browser öffnen", "Open in browser", "Navigateur" },  // STR_BTN_OPEN_BROWSER
  // Names every product in both languages and in every backend mode. Not
  // passed through backendText(), see the comment at the call site.
  { "Nicht mit Spoolman, FilaMan oder BamBuddy verbunden",
    "Not affiliated with Spoolman, FilaMan or BamBuddy",
    "Sans lien avec Spoolman, FilaMan ou BamBuddy" },  // STR_NOT_AFFILIATED
  { "Kein Tag erkannt, bitte neu auflegen",
    "No tag detected, place it again",
    "Aucun tag détecté, reposez-le" },  // STR_LINK_NO_TAG

  // Main screen weight box and More-info detail grid
  { "Waage - Spule",     "Scale - Spool",        "Balance - Bobine" },  // STR_LBL_SCALE_SPOOL_CAP
  { "Gesamt",            "Total",                "Total" },  // STR_LBL_TOTAL_CAP
  { "o. Beutel",         "w/o bag",              "s. sachet" },  // STR_LBL_WO_BAG_CAP
  { "Farbe",             "Hex Color",            "Couleur" },  // STR_LBL_HEX_COLOR
  { "Produktionsdatum",  "Production date",      "Date de production" },  // STR_LBL_PRODUCTION_DATE
  { "Artikelnr.",        "Article no.",          "Réf. article" },  // STR_LBL_ARTICLE_NO_SHORT
  { "Leergewicht Spule", "Spool weight (empty)", "Poids bobine vide" },  // STR_LBL_SPOOL_WEIGHT_EMPTY

  // Status bar address selector
  { "Im Statusbalken zeigen", "Show in status bar", "Afficher dans la barre d'état" },  // STR_BTN_IP_STATUSBAR
  { "Gerät",                  "Device",             "Appareil" },  // STR_IP_BAR_DEVICE

  // Remote link. Deliberately not passed through backendText(): this only
  // ever happens in FilaMan mode, so naming it outright is clearer than a
  // substitution that can never differ.
  { "FilaMan: Spule verknüpfen?", "FilaMan: link spool?", "FilaMan : lier la bobine ?" },  // STR_REMOTE_LINK_TITLE
  { "Aufliegenden Tag mit dieser Spule verknüpfen?",
    "Link the tag on the scale to this spool?",
    "Lier le tag posé sur la balance à cette bobine ?" },  // STR_REMOTE_LINK_QUESTION
  { "Verknüpfen",             "Link",                   "Lier" },  // STR_REMOTE_LINK_CONFIRM
  { "Details nicht abrufbar", "Details unavailable",    "Détails indisponibles" },  // STR_REMOTE_LINK_NO_DETAILS
  { "Verknüpfung abgelaufen", "Link request timed out", "Demande de liaison expirée" },  // STR_REMOTE_LINK_TIMEOUT

  // Tag versus spool comparison
  { "Tag",      "Tag",      "Tag" },  // STR_REMOTE_LINK_COL_TAG
  { "Spule",    "Spool",    "Bobine" },  // STR_REMOTE_LINK_COL_SPOOL
  { "Material", "Material", "Matériau" },  // STR_REMOTE_LINK_ROW_MATERIAL
  { "Farbe",    "Colour",   "Couleur" },  // STR_REMOTE_LINK_ROW_COLOR

  // FilaMan options sub screen
  { "Weitere Optionen",        "More options",       "Autres options" },  // STR_BTN_MORE_OPTIONS
  { "Mehrere Tags verknüpfen", "Link multiple tags", "Lier plusieurs tags" },  // STR_CU_WRITE
  { "Schreibt in Spoolmans Feld card_uids",
    "Writes to Spoolman's card_uids field",
    "Écrit dans le champ card_uids de Spoolman" },  // STR_CU_WRITE_SUB
  { "An: eine gescannte UID kommt an die Liste, statt sie zu ersetzen. "
    "Verknüpfte Spulen erscheinen wieder in der Liste zum Verknüpfen, damit "
    "ein zweiter Tag dazukommen kann.\n\n"
    "Aus: in card_uids steht immer nur eine UID.\n\n"
    "Nur für card_uids, weil es als einziges Extra-Feld eine Liste aufnimmt. "
    "Spoolman NFC kann mehrere Tags von Haus aus und braucht den Schalter "
    "nicht.",
    "On: a scanned UID is appended to the list instead of replacing it. Linked "
    "spools show up in the link list again so a second tag can join them.\n\n"
    "Off: card_uids only ever holds one UID.\n\n"
    "card_uids only, because it is the one extra field that holds a list. "
    "Spoolman NFC does several tags natively and needs no switch.",
    "Activé : un UID scanné s'ajoute à la liste au lieu de la remplacer. Les bobines déjà liées restent proposées au moment de lier, pour pouvoir leur ajouter un second tag.\n\nDésactivé : card_uids contient toujours un seul UID.\n\nCe réglage ne concerne que card_uids, seul champ supplémentaire qui accepte une liste. Spoolman NFC gère plusieurs tags de lui-même et n'en a pas besoin." },  // STR_CU_WRITE_INFO
  { "UID nicht hinzugefügt",        "UID not added",            "UID non ajouté" },  // STR_CU_NOT_WRITTEN
  { "Tag hängt schon an Spule #%d", "Tag already on spool #%d",
    "Ce tag est déjà sur la bobine #%d" },  // STR_TAG_ON_OTHER_SPOOL
  { LV_SYMBOL_WARNING "  Spule hat schon UIDs",
    LV_SYMBOL_WARNING "  Spool already has UIDs",
    LV_SYMBOL_WARNING "  La bobine a déjà des UID" },  // STR_WARN_A_ADD_TITLE
  { "Spule #%d  |  %s %s\nHat bereits %d UID(s)",
    "Spool #%d  |  %s %s\nAlready has %d UID(s)",
    "Bobine #%d  |  %s %s\nPorte déjà %d UID" },  // STR_WARN_A_ADD_INFO
  { "Spule #%d\nHat bereits %d UID(s)",
    "Spool #%d\nAlready has %d UID(s)",
    "Bobine #%d\nPorte déjà %d UID" },  // STR_WARN_A_ADD_SHORT
  { "UID hinzufügen", "Add UID", "Ajouter l'UID" },  // STR_BTN_ADD_UID
  { "Diese Spule ist mehrfach gebunden.\nNur den Tag auf der Waage lösen\noder die ganze Bindung?",
    "This spool is bound more than once.\nRemove only the tag on the scale\nor the whole binding?",
    "Cette bobine est liée plusieurs fois.\nDissocier le tag sur la balance\nou toute la liaison ?" },  // STR_UNLINK_MULTI_MSG
  { "Nur diesen Tag",                "Only this tag",                "Ce tag seulement" },  // STR_BTN_UNLINK_ONE
  { "Alle lösen",                    "Unlink all",                   "Tout dissocier" },  // STR_BTN_UNLINK_ALL
  { "Ohne Nachfrage verknüpfen",     "Link without asking",          "Lier sans demander" },  // STR_FLM_AUTOLINK
  { "wenn die Spule schon aufliegt", "when the spool is already on",
    "si la bobine est déjà posée" },  // STR_FLM_AUTOLINK_SUB
  { " (Filament)",                   " (filament)",                  " (filament)" },  // STR_TARE_FROM_FILAMENT
  { " (Hersteller)",                 " (brand)",                     " (fabricant)" },  // STR_TARE_FROM_BRAND
  { "Ohne Beutel wiegen - sonst %.0f g zu viel",
    "Weigh without the bag - %.0f g too much otherwise",
    "Pesez sans le sachet - sinon %.0f g de trop" },  // STR_SPOOL_WEIGHT_BAG_HINT
  { "Ohne Tag wiegen",              "Weigh without a tag",           "Peser sans tag" },  // STR_FLM_TAGLESS
  { "wenn kein Tag aufgelegt wird", "when no tag is presented",
    "si aucun tag n'est présenté" },  // STR_FLM_TAGLESS_SUB
  { "Spule gewählt - jetzt wiegen", "Spool selected - weigh it now",
    "Bobine choisie - pesez-la" },  // STR_REMOTE_LINK_WEIGH
  { LV_SYMBOL_EYE_CLOSE "  Bildschirm aus nach (Min.)",
    LV_SYMBOL_EYE_CLOSE "  Screen off after (min.)",
    LV_SYMBOL_EYE_CLOSE "  Écran éteint après (min)" },  // STR_SCREENOFF_LABEL
  { "Nie", "Never", "Jamais" },  // STR_SCREENOFF_NEVER
  { "Löst FilaMan eine Verknüpfung aus und die Spule liegt schon auf der Waage, wird ohne Rückfrage verknüpft. Passen Material oder Farbe nicht zusammen, fragt die Waage trotzdem nach.",
    "When FilaMan triggers a link and the spool is already on the scale, it is linked without asking. If the material or colour do not match, the scale asks anyway.",
    "Quand une liaison est lancée depuis FilaMan alors que la bobine est déjà sur la balance, la liaison se fait sans confirmation. Si le matériau ou la couleur du tag ne correspondent pas à la bobine choisie, la balance demande quand même." },  // STR_FLM_AUTOLINK_INFO
  { "Wird nach einer Verknüpfung aus FilaMan innerhalb von 10 Sekunden kein Tag aufgelegt, lädt die Waage die dort gewählte Spule trotzdem und zeigt sie an. Gewogen wird sie danach wie jede andere: bei eingeschalteter Automatik von selbst, sonst über den Gewichtsknopf. FilaMans eigener Dialog meldet dabei einen Fehler, weil dort kein Tag geschrieben wurde - geladen ist die Spule trotzdem. Auf einen Tag wird nie etwas geschrieben, und die Zuordnung endet, sobald die Spule wieder heruntergenommen wird.",
    "If no tag is presented within 10 seconds of a link from FilaMan, the scale loads the spool chosen there anyway and shows it. Weighing then works as for any other spool: on its own when automatic weighing is on, otherwise through the weight button. FilaMan's own dialog reports an error because no tag was written there - the spool is loaded regardless. Nothing is ever written to a tag, and the spool is released as soon as it is taken off the pad.",
    "Si aucun tag n'est posé dans les 10 secondes qui suivent une liaison lancée depuis FilaMan, la balance charge quand même la bobine choisie dans FilaMan et l'affiche. La pesée se fait ensuite comme pour toute autre bobine : toute seule si la pesée automatique est activée, sinon avec le bouton Envoyer le poids. FilaMan affiche de son côté une erreur, puisqu'aucun tag n'a été écrit, mais la bobine est bien chargée. Rien n'est jamais écrit sur un tag, et cette association temporaire prend fin dès que la bobine est retirée de la balance." },  // STR_FLM_TAGLESS_INFO

  // Auto AMS assignment. FilaMan marks a freshly weighed spool as pending on
  // every printer driver for a few seconds, so the next tray to be loaded
  // gets it. The wording avoids "auto assign" on its own because the whole
  // point of the ask mode is that it is not automatic.
  { "Auto AMS-Zuordnung",           "Auto AMS assign",                "Affectation AMS auto" },  // STR_AMS_TITLE
  { "Spule beim Einlegen zuordnen", "assign the spool as it goes in",
    "affecter la bobine à l'insertion" },  // STR_AMS_SUB
  { "FilaMan merkt eine gewogene Spule einige Sekunden vor. Wer in dieser Zeit ein AMS-Fach belädt, bekommt sie zugeordnet. Geöffnet wird das Fenster nur von einem Gewicht, deshalb bucht die Waage beim Zuordnen ein zweites Mal: die Messung steht dann doppelt im Protokoll, der Wert bleibt gleich. Wandert die Spule ohnehin gleich in den Drucker, genügt kurz auflegen.",
    "FilaMan reserves a weighed spool for a few seconds. Whoever loads an AMS tray in that time gets it assigned. Only a weight opens that window, so assigning books the value a second time: the measurement then shows twice in the log, the value stays the same. If the spool is going into the printer anyway, just resting it on the pad is enough.",
    "FilaMan réserve une bobine pesée pendant quelques secondes : si un bac AMS est chargé pendant cette fenêtre, la bobine lui est affectée. Seul un envoi de poids ouvre la fenêtre : pour affecter la bobine, la balance renvoie donc son poids, qui figure alors deux fois dans l'historique FilaMan, avec la même valeur. Si la bobine va de toute façon tout de suite dans l'imprimante, il suffit de la poser un instant sur la balance." },  // STR_AMS_INFO
  { "Aus",        "Off", "Désactivé" },  // STR_AMS_MODE_OFF
  { "Nachfragen", "Ask", "Demander" },  // STR_AMS_MODE_ASK
  // Not "Immer an": next to "Nachfragen" that reads as "the question is
  // always on", which is the opposite of what it does. Users asking for a way
  // out of the popup had the mode in front of them and did not recognise it.
  { "Automatisch", "Automatic", "Automatique" },  // STR_AMS_MODE_ALWAYS
  { "Es wird nichts vorgemerkt. Wiegen und Lagerort verhalten sich genau wie bisher.",
    "Nothing is reserved. Weighing and location behave exactly as before.",
    "Rien n'est réservé. La pesée et le choix de l'emplacement restent inchangés." },  // STR_AMS_OFF_DESC
  { "Beim Abnehmen wird gefragt, ob die Spule in den Drucker wandert. Ein Ja sendet das Gewicht und öffnet das Fenster.",
    "When the spool is lifted you are asked whether it goes into the printer. A yes sends the weight and opens the window.",
    "Au retrait, la balance demande si la bobine va dans l'imprimante. Un oui envoie le poids et ouvre la fenêtre d'affectation." },  // STR_AMS_ASK_DESC
  // The gain first, the price second: this is the mode people come looking
  // for when the popup is in their way, so it has to say so before it warns.
  { "Kein Popup, kein Countdown: jede Wiegung merkt die Spule vor. Der Preis ist, dass auch kurzes Nachwiegen sie vormerkt.",
    "No popup, no countdown: every weighing reserves the spool. The price is that checking a weight reserves it too.",
    "Ni question ni compte à rebours : chaque pesée réserve la bobine. Contrepartie : une pesée de contrôle la réserve aussi." },  // STR_AMS_ALWAYS_DESC
  { "Fenster",                               "Window",                            "Fenêtre" },  // STR_AMS_WINDOW_LBL
  { "wie lange die Spule vorgemerkt bleibt", "how long the spool stays reserved",
    "durée de réservation de la bobine" },  // STR_AMS_WINDOW_HINT
  { "s",                                     "s",                                 "s" },  // STR_AMS_SEC_UNIT
  { "Bei Ablauf", "When it runs out",
    "À l'expiration" },  // STR_AMS_TIMER_LBL
  { "wenn niemand antwortet", "when nobody answers",
    "si personne ne répond" },  // STR_AMS_TIMER_HINT
  { "Ja",                                    "Yes",                               "Oui" },  // STR_AMS_TIMER_YES
  { "Nein",                                  "No",                                "Non" },  // STR_AMS_TIMER_NO
  { "Spule jetzt ins AMS legen?", "Putting the spool into the AMS?",
    "Mettre la bobine dans l'AMS ?" },  // STR_AMS_POPUP_Q
  { "Zuordnung startet in %d s", "Assignment starts in %d s",
    "Affectation dans %d s" },  // STR_AMS_POPUP_STARTS_IN
  { "Ohne Zuordnung in %d s", "Without assigning in %d s",
    "Sans affectation dans %d s" },  // STR_AMS_POPUP_CLOSES_IN
  { "Ja, zuordnen", "Yes, assign",
    "Oui, affecter" },  // STR_AMS_BTN_YES
  { "Der ApiKey darf keine Geräte verwalten",
    "This ApiKey may not manage devices",
    "Cette clé d'API ne peut pas gérer les appareils" },  // STR_AMS_ERR_FORBIDDEN
  { "Server antwortet nicht (HTTP %d)", "Server not answering (HTTP %d)",
    "Le serveur ne répond pas (HTTP %d)" },  // STR_AMS_ERR_HTTP
  { "%.0f g sind gespeichert", "%.0f g are saved",
    "%.0f g sont enregistrés" },  // STR_AMS_POPUP_SAVED
  { "Zuordnung %d s", "Assigning %d s",
    "Affectation %d s" },  // STR_AMS_WINDOW_RUNNING
  { "Server: Zuordnung aktiv", "Server: assigning active",
    "Serveur : affectation active" },  // STR_AMS_SRV_ON
  { "Server: aus", "Server: off",
    "Serveur : désactivé" },  // STR_AMS_SRV_OFF
  { "%.0f g werden dabei gespeichert", "%.0f g will be saved too",
    "%.0f g seront enregistrés au passage" },  // STR_AMS_POPUP_WILL_SAVE
  { "Neu aus Tag anlegen", "Create from tag",
    "Créer depuis le tag" },  // STR_NEWTAG_BTN
  { "Spule aus Tag anlegen?", "Create spool from tag?",
    "Créer la bobine depuis le tag ?" },  // STR_NEWTAG_TITLE
  { "%s %s\nFarbe: %s\nWaagengewicht (netto): %.0f g", "%s %s\nColour: %s\nScale weight (net): %.0f g",
    "%s %s\nCouleur : %s\nPoids sur la balance (net) : %.0f g" },  // STR_NEWTAG_MSG
  { "Nenngewicht", "Label weight",
    "Poids nominal" },  // STR_NEWTAG_LABEL_W
  { "Spule angelegt!", "Spool created!",
    "Bobine créée !" },  // STR_NEWTAG_OK
  { "Anlegen fehlgeschlagen", "Could not create spool",
    "Création impossible" },  // STR_NEWTAG_FAIL

  { "Tag-Feld", "Tag field", "Champ du tag" },  // STR_TAG_FIELD
  { "Jedes Projekt legt die Tag-UID in ein anderes Extra-Feld, weil Spoolman "
    "lange keines dafür hatte. Seit Version 0.27 hat Spoolman ein eigenes "
    "Tag-Modell.\n\n"
    "Hier wird bestimmt, wohin die Waage schreibt. Kann der Server das native "
    "Modell, wählt sie es beim ersten Scan von selbst - eine Auswahl, die du "
    "selbst getroffen hast, bleibt stehen.\n\n"
    "Gelesen wird immer aus allen Quellen, damit beim Umstellen keine Spule "
    "unsichtbar wird. Beim nächsten Verknüpfen wandert eine anderswo gefundene "
    "UID in die gewählte Quelle.\n\n"
    "Fehlt das gewählte Extra-Feld auf dem Server, legt die Waage es beim "
    "ersten Schreiben selbst an. Für Spoolman NFC ist kein Feld nötig.",
    "Every project puts the tag UID in a different extra field, because "
    "Spoolman had none for it for a long time. Since version 0.27 Spoolman has "
    "a tag model of its own.\n\n"
    "This is where you say what the scale writes to. On a server that has the "
    "native model it picks that by itself on the first scan; a choice you made "
    "yourself is left alone.\n\n"
    "Every source is always read, so nothing goes missing when you switch. On "
    "the next link a UID found elsewhere moves into the selected source.\n\n"
    "If the selected extra field is missing on the server, the scale creates "
    "it on the first write. Spoolman NFC needs no field.",
    "Chaque logiciel range l'identifiant (UID) du tag dans son propre champ supplémentaire, car Spoolman n'en a longtemps proposé aucun. Depuis la version 0.27, Spoolman a sa propre gestion des tags.\n\nCe réglage indique où la balance écrit. Si le serveur gère les tags nativement, elle choisit cette gestion d'elle-même au premier tag lu, sauf si vous avez déjà fait votre choix.\n\nToutes les sources sont toujours lues, pour qu'aucune bobine ne devienne introuvable si vous changez de source. Quand vous liez à nouveau une bobine, son UID trouvé ailleurs passe dans la source choisie.\n\nSi le champ choisi manque sur le serveur, la balance le crée à la première écriture. Spoolman NFC n'a besoin d'aucun champ." },  // STR_TAG_FIELD_INFO

  { "Spoolman NFC (nativ)",   "Spoolman NFC (native)",    "Spoolman NFC (natif)" },  // STR_TF_NATIVE
  { "Vom Server unterstützt", "Supported by the server",  "Pris en charge par le serveur" },  // STR_TF_NATIVE_SUB
  { "Erst ab Spoolman v0.27", "Spoolman v0.27 and later", "À partir de Spoolman v0.27" },  // STR_TF_NATIVE_NA
  { "Spoolman hat seit Version 0.27 ein eigenes Tag-Modell, statt einer UID in "
    "einem Extra-Feld. Diese Zeile ist wählbar, sobald der Server es kann.\n\n"
    "Was es besser macht: eine Spule kann mehrere Tags tragen, ohne Liste in "
    "einem Textfeld. Ein Scan ist eine einzige Anfrage, die die Spule gleich "
    "mitliefert, statt Suche plus Nachprüfung. Und ein Tag, der schon an einer "
    "anderen Spule hängt, wird als solcher gemeldet statt still "
    "überschrieben.\n\n"
    "Die Extra-Felder bleiben trotzdem wählbar: SpoolLink, SpoolSense und "
    "FilaMan schreiben weiter ihre eigenen, und wer eines davon parallel "
    "betreibt, braucht es.",
    "Since version 0.27 Spoolman has a tag model of its own, instead of a UID "
    "in an extra field. This entry is selectable once the server has it.\n\n"
    "What it does better: a spool can hold several tags with no list squeezed "
    "into a text field. A scan is one request that returns the spool with it, "
    "rather than a search plus a verification pass. And a tag that already "
    "belongs to another spool is reported as such instead of being silently "
    "overwritten.\n\n"
    "The extra fields stay selectable regardless: SpoolLink, SpoolSense and "
    "FilaMan keep writing their own, and anyone running one of them alongside "
    "still needs it.",
    "Depuis la version 0.27, Spoolman gère les tags lui-même, au lieu d'un UID dans un champ supplémentaire. Cette ligne est sélectionnable dès que le serveur le permet.\n\nAvantages : une bobine peut porter plusieurs tags, sans liste tassée dans un champ texte. Lire un tag ne demande qu'une requête, qui renvoie directement la bobine, au lieu d'une recherche puis d'une vérification. Et un tag déjà lié à une autre bobine est signalé, au lieu d'être écrasé sans prévenir.\n\nLes champs supplémentaires restent malgré tout sélectionnables : SpoolLink, SpoolSense et FilaMan continuent d'écrire dans les leurs, et si vous utilisez l'un d'eux en parallèle, il vous faut son champ." },  // STR_TF_NATIVE_INFO
  { "extra.tag",                 "extra.tag",                "extra.tag" },  // STR_TF_TAG
  { "Diese Waage, OpenSpoolman", "This scale, OpenSpoolman", "Cette balance, OpenSpoolman" },  // STR_TF_TAG_SUB
  { "Das Feld, das diese Waage seit jeher benutzt, und das auch OpenSpoolman "
    "und spoolnymous schreiben.\n\n"
    "Ein Wert pro Spule, kein Listenformat. Die Waage legt die UID so ab, wie "
    "sie sie liest - als reines Hex ohne Trenner, bei Bambu-Tags die tray_uuid. "
    "OpenSpoolman legt dort eine eigene UUID ab, die Feldbelegung ist also "
    "gleich, der Inhalt nicht zwingend.\n\n"
    "Die richtige Wahl, wenn nichts dagegen spricht.",
    "The field this scale has always used, and the one OpenSpoolman and "
    "spoolnymous write as well.\n\n"
    "One value per spool, no list format. The scale stores the UID the way it "
    "reads it, as plain hex without separators, and the tray_uuid for Bambu tags. OpenSpoolman "
    "puts a UUID of its own in there, so the field matches but the contents "
    "need not.\n\n"
    "The right choice unless something speaks against it.",
    "Le champ que cette balance utilise depuis toujours, et où écrivent aussi OpenSpoolman et spoolnymous.\n\nUne seule valeur par bobine, pas de liste. La balance y écrit l'UID en hexadécimal majuscule sans séparateur (la tray_uuid pour un tag Bambu). OpenSpoolman y range son propre identifiant (UUID) : même champ, mais pas forcément même contenu.\n\nLe bon choix, sauf raison contraire." },  // STR_TF_TAG_INFO

  { "extra.nfc_id",                     "extra.nfc_id",                     "extra.nfc_id" },  // STR_TF_NFCID
  { "FilaMan, nfc2klipper, SpoolSense", "FilaMan, nfc2klipper, SpoolSense",
    "FilaMan, nfc2klipper, SpoolSense" },  // STR_TF_NFCID_SUB
  { "Das Feld, auf das sich FilaMan, nfc2klipper und SpoolSense geeinigt "
    "haben.\n\n"
    "Ein Wert pro Spule, kein Listenformat. Erwartet wird reines Hex in "
    "Großbuchstaben ohne Trenner - die Waage schreibt hier also "
    "04A1B2C3D4E5F6 statt 04:A1:B2:C3:D4:E5:F6, sonst finden die anderen "
    "Programme die UID nicht.\n\n"
    "Sinnvoll, wenn eines davon parallel auf dieselbe Spoolman-Datenbank "
    "zugreift.",
    "The field FilaMan, nfc2klipper and SpoolSense settled on.\n\n"
    "One value per spool, no list format. It expects plain uppercase hex "
    "without separators, so the scale writes 04A1B2C3D4E5F6 rather than "
    "04:A1:B2:C3:D4:E5:F6 - otherwise the other tools will not find the "
    "UID.\n\n"
    "Useful when one of them works on the same Spoolman database.",
    "Le champ sur lequel FilaMan, nfc2klipper et SpoolSense se sont accordés.\n\nUne seule valeur par bobine, pas de liste. Ces logiciels attendent de l'hexadécimal majuscule sans séparateur : la balance écrit donc 04A1B2C3D4E5F6 et non 04:A1:B2:C3:D4:E5:F6, sinon ils ne trouveraient pas l'UID.\n\nUtile si l'un d'eux accède en parallèle à la même base Spoolman." },  // STR_TF_NFCID_INFO

  { "extra.card_uids",         "extra.card_uids",         "extra.card_uids" },  // STR_TF_CARDUIDS
  { "SpoolLink, Snapmaker U1", "SpoolLink, Snapmaker U1", "SpoolLink, Snapmaker U1" },  // STR_TF_CARDUIDS_SUB
  { "Das Feld, das SpoolLink in der Snapmaker-Firmware und Spool Studio "
    "benutzen.\n\n"
    "Das einzige Extra-Feld, das eine Liste aufnimmt: mehrere UIDs, "
    "kommagetrennt, reines Hex in Großbuchstaben. Beim Snapmaker U1 ist das "
    "die Regel, weil eine Spule je einen Tag pro Flansch trägt und auf beide "
    "Seiten des Druckers passen muss.\n\n"
    "Von den Extra-Feldern lässt nur dieses die Option \"Mehrere Tags "
    "verknüpfen\" zu. Spoolman NFC kann das ebenfalls und braucht keinen "
    "Schalter dafür, weil mehrere Tags dort der Normalfall sind statt eines "
    "Formats in einem Textfeld. Wer die Wahl hat, nimmt Spoolman NFC - dieses "
    "Feld ist die richtige Wahl, wenn SpoolLink daneben laufen soll.",
    "The field SpoolLink in the Snapmaker firmware and Spool Studio use.\n\n"
    "The only extra field that holds a list: several UIDs, comma separated, "
    "plain uppercase hex. On the Snapmaker U1 that is the rule, because a "
    "spool carries one tag per flange so it fits either side of the "
    "printer.\n\n"
    "Of the extra fields only this one allows \"Link multiple tags\". Spoolman "
    "NFC can do it too and needs no switch, because several tags are the "
    "normal case there rather than a format squeezed into a text field. Given "
    "the choice, take Spoolman NFC - this field is the right one when "
    "SpoolLink is to run alongside.",
    "Le champ qu'utilisent SpoolLink (firmware Snapmaker) et Spool Studio.\n\nLe seul champ supplémentaire qui accepte une liste : plusieurs UID séparés par des virgules, en hexadécimal majuscule. C'est la règle sur le Snapmaker U1 : une bobine porte un tag par flasque, pour se monter d'un côté comme de l'autre de l'imprimante.\n\nParmi les champs supplémentaires, seul celui-ci permet l'option « Lier plusieurs tags ». Spoolman NFC le permet aussi, sans cette option, car plusieurs tags y sont la norme et non un format tassé dans un champ texte. Si vous avez le choix, prenez Spoolman NFC ; ce champ convient si SpoolLink doit tourner en parallèle." },  // STR_TF_CARDUIDS_INFO

  { "Trocknungsdatum", "Drying date", "Date de séchage" },  // STR_EF_LAST_DRIED
  { "Wann die Spule zuletzt getrocknet wurde. Spoolman hat dafür kein eigenes "
    "Feld, deshalb schreibt die Waage es nach extra.last_dried.\n\n"
    "Fehlt das Feld, legt die Waage es beim ersten Speichern einer Trocknung "
    "selbst an.",
    "When the spool was last dried. Spoolman has no field of its own for it, "
    "so the scale writes it to extra.last_dried.\n\n"
    "If the field is missing, the scale creates it the first time a drying is "
    "saved.",
    "Date du dernier séchage de la bobine. Spoolman n'a pas de champ pour cela : la balance l'écrit donc dans extra.last_dried.\n\nS'il manque, la balance le crée au premier séchage enregistré." },  // STR_EF_LAST_DRIED_INFO

  { "vorhanden",                   "present",                        "présent" },  // STR_EF_PRESENT
  { "fehlt auf dem Server",        "missing on the server",          "absent du serveur" },  // STR_EF_MISSING
  { "Feld auf dem Server anlegen", "Create the field on the server",
    "Créer le champ sur le serveur" },  // STR_EF_CREATE_ROW
  { "Lade Spulen ...", "Loading spools ...",
    "Chargement des bobines ..." },  // STR_LOADING_SPOOLS
  { "%d Spulen, sortiere ...", "%d spools, sorting ...",
    "%d bobines, tri en cours ..." },  // STR_LOADING_FILTER

  // ── Web interface ─────────────────────────────────────
  { "Status",
    "Status",
    "État" },  // STR_W_NAV_STATUS
  { "Backend",
    "Backend",
    "Backend" },  // STR_W_NAV_BACKEND
  { "Trocknung",
    "Drying",
    "Séchage" },  // STR_W_NAV_DRYING
  { "Tags",
    "Tags",
    "Tags" },  // STR_W_NAV_TAGS
  { "Einstellungen",
    "Settings",
    "Réglages" },  // STR_W_NAV_SETTINGS
  { "Logs",
    "Logs",
    "Journaux" },  // STR_W_NAV_LOGS
  { "Firmware",
    "Firmware",
    "Firmware" },  // STR_W_NAV_FIRMWARE
  { "Unabhängig von Spoolman, FilaMan und BamBuddy - Open-Source-Projekt",
    "Not affiliated with Spoolman, FilaMan or BamBuddy - Open Source Project",
    "Sans lien avec Spoolman, FilaMan ou BamBuddy - projet open source" },  // STR_W_DISCLAIMER
  { "Speichern",
    "Save",
    "Enregistrer" },  // STR_W_SAVE
  { "Gespeichert",
    "Saved",
    "Enregistré" },  // STR_W_SAVED
  { "Fehler",
    "Error",
    "Erreur" },  // STR_W_ERROR
  { "Auf Standard zurück",
    "Reset to defaults",
    "Rétablir les valeurs par défaut" },  // STR_W_DEFAULTS
  { "%s ist ausgeschaltet",
    "%s is switched off",
    "%s est désactivé" },  // STR_W_OFF_TITLE
  { "Dieser Bereich ist am Gerät abgeschaltet und wird deshalb nicht ausgeliefert.",
    "This section is disabled on the device, so it is not being served.",
    "Cette section est désactivée sur l'appareil, elle n'est donc pas servie." },  // STR_W_OFF_BODY
  { "Hier einschalten:",
    "Turn it on here:",
    "Activez-la ici :" },  // STR_W_OFF_WHERE
  { "Einstellungen &rsaquo; System &rsaquo; Weboberfläche",
    "Settings &rsaquo; System &rsaquo; Web interface",
    "Réglages &rsaquo; Système &rsaquo; Interface web" },  // STR_W_OFF_PATH
  { "Danach diese Seite neu laden.",
    "Then reload this page.",
    "Rechargez ensuite cette page." },  // STR_W_OFF_RELOAD
  { "Zurück zum Status",
    "Back to status",
    "Retour à l'état" },  // STR_W_BACK_STATUS
  { "Netzwerk",
    "Network",
    "Réseau" },  // STR_W_C_NETWORK
  { "Hardware",
    "Hardware",
    "Matériel" },  // STR_W_C_HARDWARE
  { "Bestandsverwaltung",
    "Inventory",
    "Gestion des stocks" },  // STR_W_C_INVENTORY
  { "Zugriff",
    "Access",
    "Accès" },  // STR_W_C_ACCESS
  { "Gerät",
    "Device",
    "Appareil" },  // STR_W_C_DEVICE
  { "WLAN",
    "WiFi",
    "WiFi" },  // STR_W_R_WIFI
  { "Adresse",
    "Address",
    "Adresse" },  // STR_W_R_ADDRESS
  { "Name",
    "Name",
    "Nom" },  // STR_W_R_NAME
  { "Gateway",
    "Gateway",
    "Passerelle" },  // STR_W_R_GATEWAY
  { "Waage",
    "Scale",
    "Balance" },  // STR_W_R_SCALE
  { "NFC-Leser",
    "NFC reader",
    "Lecteur NFC" },  // STR_W_R_NFC
  { "SD-Karte",
    "SD card",
    "Carte SD" },  // STR_W_R_SD
  { "Laufzeit",
    "Uptime",
    "Durée de marche" },  // STR_W_R_UPTIME
  { "Backend",
    "Backend",
    "Backend" },  // STR_W_R_BACKEND
  { "Erreichbar",
    "Reachable",
    "Joignable" },  // STR_W_R_REACHABLE
  { "Tags gescannt",
    "Tags scanned",
    "Tags scannés" },  // STR_W_R_SCANS
  { "bereit",
    "ready",
    "en service" },  // STR_W_S_READY
  { "fehlt",
    "missing",
    "introuvable" },  // STR_W_S_MISSING
  { "an",
    "on",
    "oui" },  // STR_W_S_ON
  { "aus",
    "off",
    "non" },  // STR_W_S_OFF
  { "ja",
    "yes",
    "oui" },  // STR_W_S_YES
  { "nein",
    "no",
    "non" },  // STR_W_S_NO
  { "nicht verbunden",
    "not connected",
    "hors ligne" },  // STR_W_S_NOWIFI
  { "Was ausgeschaltet ist, wird nicht ausgeliefert - auch die Endpunkte dahinter nicht. Umschalten am Gerät unter",
    "A section that is off is not served at all, and neither are the endpoints behind it. Switch it on the device under",
    "Une section désactivée est totalement inaccessible, y compris par ses adresses d'API. Se règle sur l'appareil, dans" },  // STR_W_ACCESS_NOTE
  { "Neu starten",
    "Restart",
    "Redémarrer" },  // STR_W_RESTART
  { "Alle Einstellungen liegen im NVS, ein Neustart verliert nichts.",
    "Settings are kept in NVS, so a restart loses nothing.",
    "Tous les réglages restent en mémoire permanente : un redémarrage n'en perd aucun." },  // STR_W_RESTART_NOTE
  { "Gerät jetzt neu starten?",
    "Restart the device now?",
    "Redémarrer l'appareil maintenant ?" },  // STR_W_RESTART_ASK
  { "Startet neu",
    "Restarting",
    "Redémarrage" },  // STR_W_RESTARTING
  { "warte auf das Gerät",
    "waiting for the device",
    "attente de l'appareil" },  // STR_W_RESTART_WAIT
  { " (SD-Karte steckt, der Start dauert rund 20 s länger)",
    " (SD card fitted, boot takes about 20s longer)",
    " (carte SD présente, le démarrage prend environ 20 s de plus)" },  // STR_W_RESTART_SD
  { "immer noch am Warten",
    "still waiting",
    "toujours en attente" },  // STR_W_RESTART_LONG
  { "Das Gerät hat nicht geantwortet. Vielleicht ist es nicht mehr im Netz -",
    "The device has not answered. It may be off the network -",
    "L'appareil n'a pas répondu. Il n'est peut-être plus sur le réseau -" },  // STR_W_RESTART_GONE
  { "neu laden",
    "reload",
    "recharger" },  // STR_W_RELOAD
  { "Adresse",
    "Address",
    "Adresse" },  // STR_W_C_BACKEND_ADDR
  { "Adresse des Backends",
    "Backend address",
    "Adresse du backend" },  // STR_W_HOST_LABEL
  { "Hostname oder IP, bei Bedarf mit Port. Ein Name funktioniert auch hinter einem Reverse Proxy, wo die IP allein nicht ans Ziel führt.",
    "Host name or IP, with a port when one is needed. A name also works behind a reverse proxy, where the IP alone does not reach the target.",
    "Nom d'hôte ou adresse IP, avec le port si besoin. Un nom fonctionne aussi derrière un proxy inverse, où l'adresse IP seule ne mène pas au serveur visé." },  // STR_W_HOST_HINT
  { "Ohne Port geht es auf 80. Üblich sind Spoolman 7912, FilaMan 8083, BamBuddy 8000.",
    "Without a port this goes to 80. The usual ones are Spoolman 7912, FilaMan 8083, BamBuddy 8000.",
    "Sans port indiqué, le port 80 est utilisé. Ports habituels : Spoolman 7912, FilaMan 8083, BamBuddy 8000." },  // STR_W_HOST_PORTHINT
  { "Die Adresse darf nicht leer sein.",
    "The address cannot be empty.",
    "L'adresse ne peut pas être vide." },  // STR_W_HOST_EMPTY
  { "https wird noch nicht unterstützt. Die Waage spricht nur http.",
    "https is not supported yet. The scale speaks plain http only.",
    "https n'est pas encore pris en charge. La balance ne parle que http." },  // STR_W_HOST_HTTPS
  { "Verbinde ...",
    "Connecting ...",
    "Connexion ..." },  // STR_W_HOST_TESTING
  { "Erreichbar",
    "Reachable",
    "Joignable" },  // STR_W_HOST_OK
  { "Nicht erreichbar",
    "Not reachable",
    "Injoignable" },  // STR_W_HOST_FAIL
  { "Zugangsdaten",
    "Credentials",
    "Identifiants" },  // STR_W_C_CREDS
  { "API-Key",
    "API key",
    "Clé d'API" },  // STR_W_APIKEY
  { "Gerätecode",
    "Device code",
    "Code d'appareil" },  // STR_W_DEVICE_CODE
  { "Registrieren",
    "Register",
    "Associer l'appareil" },  // STR_W_REGISTER
  { "hinterlegt",
    "set",
    "en mémoire" },  // STR_W_SET
  { "fehlt",
    "missing",
    "à définir" },  // STR_W_UNSET
  { "Spoolman braucht keine Zugangsdaten.",
    "Spoolman needs no credentials.",
    "Spoolman n'a besoin d'aucun identifiant." },  // STR_W_NO_CREDS
  { "Schwellwerte je Material",
    "Thresholds per material",
    "Seuils par matériau" },  // STR_W_C_DRYING
  { "Material",
    "Material",
    "Matériau" },  // STR_W_DRY_MATERIAL
  { "Lagerung",
    "Storage",
    "Stockage" },  // STR_W_DRY_STORAGE
  { "versiegelt",
    "sealed",
    "sous vide" },  // STR_W_DRY_SEALED
  { "Tage",
    "days",
    "jours" },  // STR_W_DRY_DAYS
  { "Faktor für versiegelte Lagerung",
    "Multiplier for sealed storage",
    "Facteur pour un stockage sous vide" },  // STR_W_DRY_MULT
  { "Versiegelt gelagert hält Filament länger. Die Schwellwerte oben werden für diese Materialien mit dem Faktor multipliziert.",
    "Filament stored sealed lasts longer. The thresholds above are multiplied by this factor for those materials.",
    "Stocké sous vide, le filament se conserve plus longtemps. Pour les matériaux marqués « sous vide », les seuils ci-dessus sont multipliés par ce facteur." },  // STR_W_DRY_MULT_HINT
  { "Gerätename",
    "Device name",
    "Nom de l'appareil" },  // STR_W_C_DEVNAME
  { "Name oder ganze Adresse, zum Beispiel scale.home.arpa. Der Teil vor dem ersten Punkt ist auch der Name, den der Router zeigt.",
    "A name, or a whole address such as scale.home.arpa. The part before the first dot is also the name your router shows.",
    "Un nom, ou une adresse complète comme scale.home.arpa. La partie avant le premier point est aussi le nom que votre routeur affiche." },  // STR_W_DEVNAME_HINT
  { "Buchstaben, Ziffern und Bindestriche, durch Punkte getrennt. Kein Bindestrich am Anfang oder Ende, keine Leerzeichen, kein leerer Teil zwischen zwei Punkten.",
    "Letters, digits and hyphens, separated by dots. No hyphen at the start or end, no spaces, no empty part between two dots.",
    "Lettres, chiffres et traits d'union, séparés par des points. Pas de trait d'union au début ni à la fin, pas d'espace, aucune partie vide entre deux points." },  // STR_W_DEVNAME_BAD
  { "Jetzt erreichbar unter %s - beim Router nach dem nächsten Verbinden.",
    "Reachable now at %s - the router shows it after the next connection.",
    "Joignable maintenant à %s - le routeur l'affiche après la prochaine connexion." },  // STR_W_DEVNAME_NOW
  { "Listenlimits",
    "List limits",
    "Limites de liste" },  // STR_W_C_LIMITS
  { "Spulenliste",
    "Spool list",
    "Liste des bobines" },  // STR_W_LIMIT_SPOOLS
  { "Standortliste",
    "Location list",
    "Liste des emplacements" },  // STR_W_LIMIT_LOCS
  { "Wie viele Einträge die Auswahl am Gerät zeigt.",
    "How many entries the picker on the device shows.",
    "Nombre maximal d'entrées affichées dans la liste de l'appareil." },  // STR_W_LIMIT_HINT
  { "Zu viele Einträge lassen die Anzeige einfrieren - ein Neustart erfolgt nicht von selbst.",
    "Too many entries freeze the display - it does not reboot by itself.",
    "Trop d'entrées figent l'affichage - et l'appareil ne redémarre pas de lui-même." },  // STR_W_LIMIT_WARN
  { "Anzeige",
    "Display",
    "Affichage" },  // STR_W_C_DISPLAY
  { "Helligkeitsanhebung",
    "Brightness lift",
    "Renfort de luminosité" },  // STR_W_GAIN
  { "100 ist aus. Die Hintergrundbeleuchtung ist bei 255 schon am Anschlag, das hier ist der verbleibende Hebel auf ein dunkles Panel.",
    "100 is off. The backlight is already at its ceiling at 255, so this is the only remaining lever on a dim panel.",
    "À 100, aucun renfort. Le rétroéclairage plafonne déjà à 255 : ce renfort reste le seul moyen d'éclaircir un écran trop sombre." },  // STR_W_GAIN_HINT
  { "Tag beschreiben",
    "Write a tag",
    "Écrire un tag" },  // STR_W_C_WRITETAG
  { "Spule",
    "Spool",
    "Bobine" },  // STR_W_TAG_SPOOL
  { "-- Spule wählen --",
    "-- pick a spool --",
    "-- choisir une bobine --" },  // STR_W_TAG_PICK
  { "Auf dem Tag",
    "On the tag",
    "Sur le tag" },  // STR_W_TAG_ONTAG
  { "Würde geschrieben",
    "Will be written",
    "Sera écrit" },  // STR_W_TAG_WILLBE
  { "Kein Tag auf dem Leser.",
    "No tag on the reader.",
    "Aucun tag sur le lecteur." },  // STR_W_TAG_NOTAG
  { "Tag auf dem Leser:",
    "Tag on the reader:",
    "Tag sur le lecteur :" },  // STR_W_TAG_ONREADER
  { "Erst eine Spule wählen.",
    "Pick a spool first.",
    "Choisissez d'abord une bobine." },  // STR_W_TAG_PICKFIRST
  { "Leerer Tag",
    "Blank tag",
    "Tag vierge" },  // STR_W_TAG_BLANK
  { "Daten, die diese Firmware nicht lesen kann",
    "Data this firmware cannot read",
    "Données que ce firmware ne sait pas lire" },  // STR_W_TAG_UNKNOWN
  { "Tag beschreiben",
    "Write tag",
    "Écrire le tag" },  // STR_W_TAG_WRITE
  { "Tag überschreiben",
    "Overwrite tag",
    "Écraser le tag" },  // STR_W_TAG_OVERWRITE
  { "Tag stimmt bereits überein",
    "Tag already matches",
    "Le tag correspond déjà" },  // STR_W_TAG_MATCHES
  { "Tag leeren",
    "Erase tag",
    "Vider le tag" },  // STR_W_TAG_ERASE
  { "Alles auf diesem Tag löschen?",
    "Erase everything on this tag?",
    "Effacer tout ce qui est sur ce tag ?" },  // STR_W_TAG_ERASE_ASK
  { "Spule mit diesem Tag verknüpfen",
    "Link the spool to this tag",
    "Lier la bobine à ce tag" },  // STR_W_TAG_LINK
  { "Diese Spule hängt an %s, das damit zum vorherigen Tag wird.",
    "This spool is linked to %s, which becomes its previous tag.",
    "Cette bobine est liée à %s, qui devient son tag précédent." },  // STR_W_TAG_RELINK
  { "Eingereiht.",
    "Queued.",
    "En file d'attente." },  // STR_W_TAG_QUEUED
  { "Spulenliste nicht verfügbar",
    "Spool list unavailable",
    "Liste indisponible" },  // STR_W_TAG_NOLIST
  { "SKU",
    "SKU",
    "Référence" },  // STR_W_TAG_SKU
  { "Düse",
    "Nozzle",
    "Buse" },  // STR_W_TAG_NOZZLE
  { "Bett",
    "Bed",
    "Plateau" },  // STR_W_TAG_BED
  { "Gewicht",
    "Weight",
    "Poids" },  // STR_W_TAG_WEIGHT
  { "Durchmesser",
    "Diameter",
    "Diamètre" },  // STR_W_TAG_DIA
  { "Länge",
    "Length",
    "Longueur" },  // STR_W_TAG_LENGTH
  { "Links steht, was gerade auf dem Tag liegt, rechts, was die gewählte Spule ergäbe. Abweichende Zeilen sind farbig.",
    "On the left what the tag holds right now, on the right what the selected spool would put there. Lines that differ are coloured.",
    "À gauche, ce que le tag contient en ce moment ; à droite, ce que la bobine choisie y mettrait. Les lignes qui diffèrent sont en couleur." },  // STR_W_TAG_COMPARE
  { "Protokoll",
    "Log",
    "Journal" },  // STR_W_C_LOGS
  { "Ansehen",
    "View",
    "Voir" },  // STR_W_LOG_VIEW
  { "Löschen",
    "Delete",
    "Supprimer" },  // STR_W_LOG_DELETE
  { "Diese Datei löschen?",
    "Delete this file?",
    "Supprimer ce fichier ?" },  // STR_W_LOG_DELETE_ASK
  { "Keine SD-Karte erkannt",
    "No SD card detected",
    "Aucune carte SD détectée" },  // STR_W_LOG_NOSD
  { "Eine FAT32-formatierte Karte einlegen, um die Diagnoseprotokolle zu aktivieren.",
    "Insert a FAT32 formatted card to enable diagnostic logging.",
    "Insérez une carte formatée en FAT32 pour activer les journaux de diagnostic." },  // STR_W_LOG_NOSD_HINT
  { "Noch keine Protokolle.",
    "No logs yet.",
    "Aucun journal pour l'instant." },  // STR_W_LOG_EMPTY
  { "Firmware",
    "Firmware",
    "Firmware" },  // STR_W_C_FIRMWARE
  { "Installiert",
    "Installed",
    "Version installée" },  // STR_W_FW_INSTALLED
  { "Datei hochladen",
    "Upload a file",
    "Envoyer un fichier" },  // STR_W_FW_FILE
  { "Flashen",
    "Flash",
    "Flasher" },  // STR_W_FW_FLASH
  { "Das Gerät startet nach dem Schreiben von selbst neu. Strom nicht trennen.",
    "The device restarts by itself once written. Do not cut the power.",
    "Après l'écriture du firmware, l'appareil redémarre de lui-même. Ne coupez pas l'alimentation." },  // STR_W_FW_HINT
  { "Update erfolgreich",
    "Update successful",
    "Mise à jour réussie" },  // STR_W_FW_OK
  { "Das Gerät startet neu ...",
    "Device is restarting ...",
    "L'appareil redémarre ..." },  // STR_W_FW_RESTARTING
  { "Update fehlgeschlagen",
    "Update failed",
    "Échec de la mise à jour" },  // STR_W_FW_FAIL
  { "Bitte erneut versuchen.",
    "Please try again.",
    "Veuillez réessayer." },  // STR_W_FW_RETRY
  { "Kanal",
    "Channel",
    "Canal" },  // STR_W_FW_CHANNEL
  { "Release",
    "Release",
    "Version stable" },  // STR_W_FW_CH_STABLE
  { "Vorabversion",
    "Pre-release",
    "Pré-version" },  // STR_W_FW_CH_PRE
  { "Neueste",
    "Latest",
    "Dernière version" },  // STR_W_FW_LATEST
  { "Nach Updates suchen",
    "Check for updates",
    "Rechercher des mises à jour" },  // STR_W_FW_CHECK
  { "Suche ...",
    "Checking ...",
    "Recherche ..." },  // STR_W_FW_CHECKING
  { "Bereits aktuell",
    "Already up to date",
    "Déjà à jour" },  // STR_W_FW_UPTODATE
  { "Update verfügbar",
    "Update available",
    "Mise à jour disponible" },  // STR_W_FW_AVAIL
  { "Installieren",
    "Install",
    "Installer" },  // STR_W_FW_INSTALL
  { "Wird installiert ...",
    "Installing ...",
    "Installation ..." },  // STR_W_FW_INSTALLING
  { "Kein WLAN",
    "No WiFi connection",
    "Pas de connexion WiFi" },  // STR_W_FW_NOWIFI
  { "Das Gerät prüft oder schreibt gerade",
    "The device is already checking or writing",
    "L'appareil est déjà en train de chercher ou d'écrire" },  // STR_W_FW_BUSY
  { "Suche fehlgeschlagen",
    "Check failed",
    "Échec de la recherche" },  // STR_W_FW_CHECK_FAIL
  { "Dieselbe Einstellung wie am Gerät. Das Image wird vom Gerät geladen, nicht vom Browser.",
    "The same setting as on the device. The image is fetched by the device, not by this browser.",
    "Le même réglage que sur l'appareil. C'est l'appareil qui télécharge le firmware, pas ce navigateur." },  // STR_W_FW_GH_HINT
  { "Veröffentlicht",
    "Released",
    "Publiée le" },  // STR_W_FW_RELEASED
  { "Installiert am",
    "Installed on",
    "Installée le" },  // STR_W_FW_SINCE
  { "Release Notes",
    "Release notes",
    "Notes de version" },  // STR_W_FW_NOTES
  { "Was ist neu",
    "What is new",
    "Nouveautés" },  // STR_W_FW_WHATSNEW
  { "Nicht als Release veröffentlicht",
    "Not a published release",
    "Version non publiée" },  // STR_W_FW_UNPUBLISHED
  { "unbekannt",
    "unknown",
    "inconnue" },  // STR_W_FW_UNKNOWN
  { "Ausblenden",
    "Hide",
    "Masquer" },  // STR_W_FW_HIDE
  { "{v} installieren?",
    "Install {v}?",
    "Installer {v} ?" },  // STR_W_FW_CONFIRM
  { "Das Gerät startet nach dem Download automatisch neu, die Seite lädt sich dann selbst. Strom nicht trennen.",
    "The device restarts by itself when the download finishes, and this page reloads. Do not cut the power.",
    "L'appareil redémarre tout seul à la fin du téléchargement, et cette page se recharge. Ne coupez pas l'alimentation." },  // STR_W_FW_REBOOTS
  { "Ältere Version",
    "Older release",
    "Version plus ancienne" },  // STR_W_FW_OLDER
  { "Auf {v} zurückstufen?",
    "Downgrade to {v}?",
    "Revenir à {v} ?" },  // STR_W_FW_DOWNGRADE
  { "{v} ist älter als die installierte {i}.",
    "{v} is older than the installed {i}.",
    "{v} est plus ancienne que la version installée {i}." },  // STR_W_FW_DOWNWARN
  { "Gewicht",
    "Weight",
    "Poids" },  // STR_W_R_WEIGHT
  { "Konnte nicht geladen werden.",
    "Could not be loaded.",
    "Chargement impossible." },  // STR_W_LOAD_FAIL
  { "Jede Zeile auf der Karte ist ein eigener Schreibzugriff. Läuft alles rund, lässt sich das Protokoll oben abschalten, ohne die Karte zu ziehen. Das Sitzungsprotokoll weiter unten läuft immer weiter.",
    "Every line on the card is a write of its own. When everything runs fine, switch the log off above instead of pulling the card. The session log further down keeps running either way.",
    "Chaque ligne du journal est une écriture distincte sur la carte. Quand tout fonctionne bien, désactivez le journal ci-dessus plutôt que de retirer la carte. Le journal de session, plus bas, continue dans tous les cas." },  // STR_W_LOG_NOTE
  { "Sitzungsprotokoll",
    "Session log",
    "Journal de session" },  // STR_W_C_SESSION
  { "Die letzten Zeilen seit dem Start, im Arbeitsspeicher gehalten und beim Neustart weg. Eine SD-Karte braucht es nur, um Protokolle zu behalten.",
    "The last lines since start, held in memory and gone on restart. An SD card is only needed to keep logs, not to have them.",
    "Les dernières lignes du journal depuis le démarrage, gardées en mémoire vive et perdues à chaque redémarrage. Une carte SD n'est nécessaire que pour conserver les journaux." },  // STR_W_SESSION_NOTE
  { "Noch nichts protokolliert.",
    "Nothing logged yet.",
    "Rien de journalisé pour l'instant." },  // STR_W_SESSION_EMPTY
  { "Aktualisieren",
    "Refresh",
    "Actualiser" },  // STR_W_SESSION_REFRESH
  { "Wird geladen...",
    "Loading...",
    "Chargement..." },  // STR_W_SESSION_BUSY
  { "Geholt um",
    "Fetched at",
    "Récupéré à" },  // STR_W_SESSION_UPDATED
  { "Zeilen",
    "lines",
    "lignes" },  // STR_W_SESSION_LINES
  { "Angehalten, zum Weiterlesen auf Aktualisieren tippen",
    "Paused, press refresh to follow again",
    "En pause, touchez Actualiser pour reprendre le suivi" },  // STR_W_SESSION_PAUSED
  { "neu",
    "new",
    "nouvelles" },  // STR_W_SESSION_NEW
  { "Text kopieren",
    "Copy text",
    "Copier" },  // STR_W_SESSION_COPY
  { "Kopiert",
    "Copied",
    "Copié" },  // STR_W_SESSION_COPIED
  { "Kopieren nicht möglich, bitte markieren",
    "Cannot copy, please select the text",
    "Copie impossible, sélectionnez le texte" },  // STR_W_SESSION_COPYFAIL
  { "Einen beschreibbaren NTAG auflegen, Spule wählen, schreiben. Was auf dem Tag steht, wird ersetzt. Tags ab Werk sind meist MIFARE Classic oder gesperrt und lassen sich nur lesen.",
    "Place a writable NTAG on the reader, pick a spool, and write it. Whatever is already on the tag is replaced. Factory tags are usually MIFARE Classic or locked, and can only be read.",
    "Posez un NTAG inscriptible sur le lecteur, choisissez une bobine, puis cliquez sur Écrire le tag. Tout ce que contient déjà le tag est remplacé. Les tags posés en usine sont le plus souvent des MIFARE Classic ou sont verrouillés : ils ne peuvent qu'être lus." },  // STR_W_TAG_NOTE
  { "<b>Welcher Tag für welches Format.</b> OpenSpool braucht rund 180 Byte und damit einen <b>NTAG215</b> (496 Byte) oder <b>NTAG216</b> (872 Byte). Auf einen NTAG213 (144 Byte) passt davon nichts, dort gehen TigerTag, der genau diese 144 Byte belegt, und Anycubic ACE, das mit 112 Byte auskommt. Meldet ein Tag keine Größe, rechnet die Waage sicherheitshalber mit den 144 Byte eines NTAG213 und schreibt keinen TigerTag - dann den Tag einmal mit einer NFC-App als NDEF formatieren, das trägt die Größe ein.",
    "<b>Which tag for which format.</b> OpenSpool needs about 180 bytes, so it wants an <b>NTAG215</b> (496 bytes) or an <b>NTAG216</b> (872 bytes). None of it fits an NTAG213 (144 bytes), which leaves TigerTag, which takes exactly those 144 bytes, and Anycubic ACE, which needs only 112. A tag that reports no size at all is treated as the 144 bytes of an NTAG213 to stay safe and gets no TigerTag - format such a tag as NDEF once with any NFC app and it will report its real size.",
    "<b>Quel tag pour quel format.</b> OpenSpool a besoin d'environ 180 octets, donc d'un <b>NTAG215</b> (496 octets) ou d'un <b>NTAG216</b> (872 octets). Un NTAG213 (144 octets) est trop petit pour OpenSpool : y tiennent TigerTag, qui occupe exactement ces 144 octets, et Anycubic ACE, qui se contente de 112 octets. Si un tag n'indique pas sa taille, la balance suppose par prudence qu'il n'a que 144 octets, comme un NTAG213, et n'y écrit pas de TigerTag - dans ce cas, formatez-le une fois en NDEF avec une application NFC, ce qui y inscrit sa taille." },  // STR_W_TAG_SIZES
  { "FilaMan legt beides an verschiedenen Stellen an und zeigt es jeweils nur einmal.<br><b>API-Key:</b> auf das Zahnrad neben dem Benutzernamen klicken, <b>API Keys</b> öffnen und einen Key erstellen. Oben eintragen und speichern.<br><b>Gerätecode:</b> <b>Admin-Bereich &gt; Geräte</b> öffnen und <b>Gerät erstellen</b> klicken. Den sechsstelligen Code oben eintragen und registrieren.<br>Ein Gerät anlegen kann nur ein Admin. Den Key mit demselben Konto erstellen, sonst lehnt FilaMan die AMS-Zuordnung ab.",
    "FilaMan creates the two in different places and shows each only once.<br><b>API key:</b> click the gear icon next to your user name, open <b>API Keys</b> and create a key. Enter it above and save.<br><b>Device code:</b> open <b>Admin Panel &gt; Devices</b> and click <b>Create Device</b>. Enter the six character code above and register.<br>Only an admin can create a device. Create the key with the same account, or FilaMan refuses the AMS assignment.",
    "FilaMan crée la clé et le code à deux endroits différents, et n'affiche chacun qu'une seule fois.<br><b>Clé d'API :</b> cliquez sur l'icône d'engrenage à côté de votre nom d'utilisateur, ouvrez <b>Clés API</b> (API Keys) et créez une clé. Saisissez-la ci-dessus et cliquez sur Enregistrer.<br><b>Code d'appareil :</b> ouvrez <b>Espace admin &gt; Appareils</b> (Admin Panel > Devices) et cliquez sur <b>Créer un appareil</b> (Create Device). Saisissez le code à six caractères ci-dessus, puis cliquez sur Associer l'appareil.<br>Seul un administrateur peut créer un appareil. Créez la clé avec ce même compte, sinon FilaMan refuse l'affectation AMS." },  // STR_W_FM_SETUP
  { "Der Schlüssel steht in BamBuddy unter den Einstellungen. Läuft die Instanz ohne Anmeldung, bleibt das Feld leer.",
    "The key is in BamBuddy under settings. Leave the field empty if the instance runs without authentication.",
    "La clé se trouve dans BamBuddy, dans les réglages. Laissez le champ vide si l'instance tourne sans authentification." },  // STR_W_BB_SETUP
  { "Strom nicht trennen",
    "Do not cut the power",
    "Ne coupez pas l'alimentation" },  // STR_OTA_KEEP_POWER
  { "Kaffee ausgeben",
    "Buy me a coffee",
    "Offrir un café" },  // STR_W_KOFI
  { "Adresse ist ein Name",
    "Address is a name",
    "L'adresse est un nom" },  // STR_SP_LOCKED_TITLE
  { "Dieser Ziffernblock kann nur Zahlen. Die Adresse im Browser ändern:",
    "This keypad can only make numbers. Change the address in the browser:",
    "Cet écran ne permet de saisir que des chiffres. Modifiez l'adresse depuis un navigateur :" },  // STR_SP_LOCKED_INFO
  { "Weboberfläche aus: Einstellungen > System > Weboberfläche",
    "Web interface off: Settings > System > Web interface",
    "Désactivée : Réglages > Système > Interface web" },  // STR_SP_WEB_OFF
  { "Adresse leeren",
    "Clear address",
    "Effacer l'adresse" },  // STR_SP_CLEAR
  { "Adresse verwerfen? Danach ist das Backend nicht mehr eingerichtet, und am Gerät lässt sich nur eine IP eingeben.",
    "Discard the address? The backend is then no longer set up, and the device itself can only enter an IP.",
    "Effacer l'adresse ? Le backend ne sera plus configuré, et sur l'appareil seule une adresse IP pourra être saisie." },  // STR_SP_CLEAR_ASK
  { "Alle löschen",
    "Delete all",
    "Tout supprimer" },  // STR_W_LOG_DELETE_ALL
  { "{n} Dateien löschen? Das Log von heute wird dabei neu begonnen.",
    "Delete {n} files? Today's log is started over.",
    "Supprimer {n} fichiers ? Le journal du jour est recommencé." },  // STR_W_LOG_DELETE_ALL_ASK
  { "{n} Dateien",
    "{n} files",
    "{n} fichiers" },  // STR_W_LOG_COUNT
  // Its own entry rather than a rule in code: which counts need their own
  // wording is a property of the language, not of the list.
  { "1 Datei",
    "1 file",
    "1 fichier" },  // STR_W_LOG_COUNT_ONE
  { "Eine Datei löschen? Das Log von heute wird dabei neu begonnen.",
    "Delete one file? Today's log is started over.",
    "Supprimer un fichier ? Le journal du jour est recommencé." },  // STR_W_LOG_DELETE_ALL_ASK_ONE
  { "Zeitzone",
    "Time zone",
    "Fuseau horaire" },  // STR_TZ_TITLE
  { "Gilt für jeden Zeitstempel des Geräts und für die Zählung der Trocknungstage. Kein Neustart nötig.",
    "Applies to every timestamp the device writes and to the drying day count. No restart needed.",
    "S'applique aux dates et heures notées par l'appareil et au décompte des jours depuis le dernier séchage. Sans redémarrage." },  // STR_TZ_HINT

  { "Felder",
    "Fields",
    "Champs" },  // STR_FLM_FIELDS
  { "wohin der Tag geschrieben wird",
    "where the tag is written",
    "où le tag est écrit" },  // STR_FLM_FIELDS_SUB
  { "FilaMan hat ein eigenes Feld für NFC-Tags, und die Waage benutzt es. Daneben führt das Bambu-Lab-Plugin zwei Felder für die RFID-Chips einer Bambu-Spule und merkt sich die Tray-UUID in external_id.\n\nGelesen werden alle vier, immer und ohne Schalter: eine Spule, die der Drucker kennt, soll die Waage auch erkennen. Geschrieben wird nur, was hier eingeschaltet ist.",
    "FilaMan has a field of its own for NFC tags and the scale uses it. Alongside it the Bambu Lab plugin keeps two fields for the RFID chips of a Bambu spool, and remembers the tray uuid in external_id.\n\nAll four are read, always and without a switch: a spool the printer knows is a spool this scale should recognise. Only what is switched on here is written.",
    "FilaMan possède son propre champ pour les tags NFC, et la balance l'utilise. Le module Bambu Lab gère en outre deux champs pour les puces RFID d'une bobine Bambu, et enregistre son identifiant Tray-UUID dans external_id.\n\nCes quatre champs sont lus dans tous les cas : une bobine connue de l'imprimante doit aussi être reconnue par la balance. Seul ce qui est activé ici est écrit." },  // STR_FLM_FIELDS_INFO

  { "Tag-Feld",
    "Tag field",
    "Champ du tag" },  // STR_FLM_TAGFIELD
  { "Anders als bei Spoolman gibt es hier nichts zu wählen, und das ist gut so. rfid_uid ist FilaMans eigenes Feld für genau diesen Zweck, es ist das einzige, das die Server-Suche durchsucht, und das Bambu-Plugin fasst es laut eigener Zusage nie an.\n\nEin Ausweichfeld würde jeden Scan vom Schnellpfad auf den vollen Inventar-Scan werfen: unter 1 kB gegen 176 kB bei 280 Spulen.",
    "Unlike Spoolman there is nothing to choose here, and that is a good thing. rfid_uid is FilaMan's own field for exactly this, it is the only one the server side search covers, and the Bambu plugin never touches it - its own documentation says so.\n\nWriting somewhere else would drop every scan from the fast path to a full inventory load: under 1 kB against 176 kB on a library of 280.",
    "Contrairement à Spoolman, il n'y a rien à choisir ici, et c'est une bonne chose. rfid_uid est le champ prévu par FilaMan pour cet usage : c'est le seul que la recherche du serveur parcourt, et le module Bambu s'engage à ne jamais y toucher.\n\nAvec un autre champ, chaque lecture de tag obligerait à télécharger tout l'inventaire au lieu d'une simple recherche : 176 ko au lieu de moins de 1 ko pour 280 bobines." },  // STR_FLM_TAGFIELD_INFO

  { "Bambu-Tag-Felder pflegen",
    "Maintain the Bambu tag fields",
    "Mettre à jour les champs Bambu" },  // STR_FLM_BTAGS
  { "Chip-UID in den ersten freien Slot",
    "chip uid into the first free slot",
    "UID de puce dans le premier champ libre" },  // STR_FLM_BTAGS_SUB
  { "Eine Bambu-Spule trägt zwei RFID-Chips, einen je Seite. Das Plugin füllt nur den ersten der beiden Felder, mit dem, was der Drucker gemeldet hat; den zweiten hält es für einen weiteren Leser frei.\n\nAn: die Waage trägt die Chip-UID der aufliegenden Seite in den ersten freien der beiden Slots ein. Ein belegter Slot wird nie überschrieben. Legt man beide Seiten auf, sind danach beide gefüllt.\n\nNutzen: die Spule wird auch dann gefunden, wenn sich ihr Tag nicht entschlüsseln lässt und nur seine Chip-UID hergibt.",
    "A Bambu spool carries two RFID chips, one per flange. The plugin fills only the first of the two fields, with what the printer reported, and keeps the second free for another reader.\n\nOn: the scale writes the chip uid of the side on the reader into the first free of the two slots. A slot that holds something is never overwritten. Present both sides and both end up filled.\n\nWhat it buys: the spool is still found when its tag will not decrypt and has nothing but its chip uid to offer.",
    "Une bobine Bambu porte deux puces RFID, une de chaque côté. Le module Bambu ne remplit que le premier des deux champs, avec ce que l'imprimante a signalé, et laisse le second libre pour un autre lecteur.\n\nActivé : la balance inscrit l'identifiant (UID) de la puce posée sur le lecteur dans le premier des deux champs resté vide. Un champ rempli n'est jamais écrasé. Posez un côté puis l'autre : les deux seront remplis.\n\nIntérêt : la bobine est retrouvée même si son tag ne peut pas être déchiffré et ne fournit que l'UID de sa puce." },  // STR_FLM_BTAGS_INFO

  { "external_id mitschreiben",
    "Write external_id too",
    "Écrire aussi external_id" },  // STR_FLM_EXTID
  { "verhindert doppelte Spulen",
    "stops duplicate spools",
    "évite les bobines en double" },  // STR_FLM_EXTID_SUB
  { "Das Bambu-Plugin prüft vor dem Anlegen einer Spule nur external_id. Eine von der Waage verknüpfte Spule trägt die Tray-UUID aber in rfid_uid und ist für diese Prüfung unsichtbar - sie wird ein zweites Mal angelegt.\n\nAn: die Waage trägt bambulab:<Tray-UUID> nach, solange das Feld leer ist. Damit hören die Doppel auf.\n\nDer Preis: das Plugin behandelt die Spule danach als seine und schreibt das Restgewicht aus der AMS-Schätzung fort. Bis zur nächsten Wägung steht dann eine Schätzung dort, wo ein gemessener Wert stand.",
    "Before creating a spool the Bambu plugin looks at external_id and nothing else. A spool linked by this scale carries the tray uuid in rfid_uid instead and is invisible to that check, so it gets created a second time.\n\nOn: the scale fills in bambulab:<tray uuid> while the field is empty. That ends the duplicates.\n\nThe price: the plugin then treats the spool as its own and maintains the remaining weight from the AMS estimate. Until the next weighing an estimate stands where a measured value stood.",
    "Avant de créer une bobine, le module Bambu ne vérifie que external_id. Or une bobine liée par la balance porte l'identifiant Tray-UUID dans rfid_uid : ce contrôle ne la voit pas, et elle est créée une seconde fois.\n\nActivé : la balance inscrit bambulab:<Tray-UUID> tant que le champ est vide. Il n'y a plus de doublons.\n\nL'inconvénient : le module considère ensuite la bobine comme la sienne et met à jour son poids restant d'après l'estimation de l'AMS. Jusqu'à la pesée suivante, ce poids est une estimation et non une mesure." },  // STR_FLM_EXTID_INFO

  { "Tag gefunden - mehrere Spulen",
    "Tag found - several spools",
    "Tag trouvé - plusieurs bobines" },  // STR_TAG_FOUND_DUP

  // ---- device name --------------------------------------------------
  { "mDNS",
    "mDNS",
    "mDNS" },  // STR_W_R_MDNS
  { "Auch erreichbar über",
    "Also reachable at",
    "Également joignable à" },  // STR_W_DEVNAME_ALSO
  { "wird geprüft ...",
    "checking ...",
    "vérification ..." },  // STR_W_DEVNAME_DNS_WAIT
  { "Der Name wird in deinem Netz aufgelöst und zeigt auf diese Waage.",
    "This name resolves on your network and points at this scale.",
    "Ce nom est résolu sur votre réseau et pointe vers cette balance." },  // STR_W_DEVNAME_DNS_OK
  { "Der Name zeigt auf %s, nicht auf diese Waage.",
    "This name points at %s, not at this scale.",
    "Ce nom pointe vers %s, pas vers cette balance." },  // STR_W_DEVNAME_DNS_OTHER
  { "Dein DNS-Server kennt diesen Namen nicht.",
    "Your DNS server does not know this name.",
    "Votre serveur DNS ne connaît pas ce nom." },  // STR_W_DEVNAME_DNS_NONE
  { "Im lokalen Netz auf .local antworten (mDNS)",
    "Answer to .local on the local network (mDNS)",
    "Répondre en .local sur le réseau local (mDNS)" },  // STR_W_MDNS
  { "Findet die Waage ohne DNS-Server. Aus, wenn in deinem Netz kein .local laufen soll.",
    "Finds the scale with no DNS server involved. Off if your network should carry no .local traffic.",
    "Permet de trouver la balance sans serveur DNS. À désactiver si vous ne voulez pas de noms en .local sur votre réseau." },  // STR_W_MDNS_HINT

  // Spool status (FilaMan). Id 6 is covered by STR_ARCHIVED above.
  { "Status wählen", "Select status", "Choisir le statut" },  // STR_STATUS_TITLE
  { "Neu",           "New",           "Neuve" },  // STR_STATUS_NEW
  { "Geöffnet",      "Opened",        "Ouverte" },  // STR_STATUS_OPENED
  { "Trocknet",      "Drying",        "Séchage" },  // STR_STATUS_DRYING
  { "Aktiv",         "Active",        "Active" },  // STR_STATUS_ACTIVE
  { "Leer",          "Empty",         "Vide" },  // STR_STATUS_EMPTY
  { "Unbekannt",     "Unknown",       "Inconnu" },  // STR_STATUS_UNKNOWN

  // Writing a tag
  { "Beschreiben + verknüpfen", "Write + link", "Écrire + lier" },  // STR_REMOTE_LINK_WRITE
  { "Tag im Format %s beschreiben und mit dieser Spule verknüpfen?",
    "Write the tag as %s and link it to this spool?",
    "Écrire le tag en %s et le lier à la bobine ?" },  // STR_REMOTE_LINK_Q_WRITE
  { "Tag beschreiben?", "Write tag?", "Écrire le tag ?" },  // STR_TW_ASK_TITLE
  { "Der Tag wird im Format %s beschrieben. Was jetzt darauf steht, geht verloren.",
    "The tag is written as %s. Whatever is on it now is lost.",
    "Le tag sera écrit au format %s. Son contenu actuel sera perdu." },  // STR_TW_ASK_HINT
  { "Beschreiben",               "Write",                      "Écrire" },  // STR_TW_BTN_WRITE
  { "Nicht jetzt",               "Not now",                    "Pas maintenant" },  // STR_TW_BTN_SKIP
  { "Tag beschrieben",           "Tag written",                "Tag écrit" },  // STR_TW_OK
  { "Kein Tag auf dem Leser",    "No tag on the reader",       "Aucun tag sur le lecteur" },  // STR_TW_ERR_NO_TAG
  { "Dieser Tag ist nur lesbar", "This tag can only be read",
    "Ce tag est en lecture seule" },  // STR_TW_ERR_NOT_NTAG
  { "Spule nicht abrufbar", "Spool could not be fetched",
    "Impossible de lire la bobine sur le serveur" },  // STR_TW_ERR_BACKEND
  { "Der Tag ist zu klein für dieses Format. OpenSpool braucht einen NTAG215 mit 496 Byte, TigerTag mindestens einen NTAG213 mit 144 Byte. Die Spule ist trotzdem mit dem Tag verknüpft - sie wird also erkannt, der Tag trägt nur keine Daten.",
    "This tag is too small for the format. OpenSpool wants an NTAG215 with 496 bytes, TigerTag at least an NTAG213 with 144. The spool is linked to the tag all the same, so it is still recognised - the tag just carries no data.",
    "Ce tag est trop petit pour ce format. OpenSpool demande un NTAG215 de 496 octets, TigerTag au moins un NTAG213 de 144 octets. La bobine est tout de même liée au tag et sera donc reconnue, mais le tag ne contient aucune donnée." },  // STR_TW_ERR_SPACE
  { "Fehlgeschlagen - Tag still halten", "Failed - keep the tag still",
    "Échec - gardez le tag immobile" },  // STR_TW_ERR_WRITE
  { "Tag beim Trigger beschreiben", "Write tag on trigger",
    "Écrire le tag au déclenchement" },  // STR_FLM_REMOTE_WRITE
  { "Nur wenn nicht gefragt wird", "Only when not asking",
    "Seulement si rien n'est demandé" },  // STR_FLM_REMOTE_WRITE_SUB
  { "Wenn der Filament-Manager einen Schreibvorgang auslöst, fragt die Waage nach - dort kannst du zwischen Beschreiben und nur Verknüpfen wählen. Ohne Nachfrage (Verknüpfen ohne Rückfrage) gibt es diese Wahl nicht. Dieser Schalter entscheidet dann, ob ein beschreibbarer NTAG die Spulendaten bekommt oder nur verknüpft wird. Bambu-Tags sind nur lesbar und werden immer nur verknüpft.",
    "When the filament manager triggers a write, the scale writes the tag and links it in one step. With the prompt turned off (link without asking) that happens without any question at all. Off, the trigger only links, exactly as it did before. Bambu tags are read-only and are always only linked.",
    "Quand FilaMan demande l'écriture d'un tag, la balance écrit le tag et le lie à la bobine en une seule étape. Si l'option Lier sans demander est activée, tout se fait sans aucune question. Si ce réglage est désactivé, la demande ne fait que lier le tag, sans rien y écrire. Les tags Bambu sont en lecture seule et sont toujours seulement liés." },  // STR_FLM_REMOTE_WRITE_INFO
  { "%s passt nicht: %u Byte nötig, %u vorhanden. Dafür braucht es einen NTAG215.",
    "%s does not fit: %u bytes needed, %u available. That wants an NTAG215.",
    "%s ne convient pas : %u octets nécessaires, %u disponibles. Il faut un NTAG215." },  // STR_W_TAG_TOOSMALL

  // Results of a write or an erase
  { "Tag nicht beschrieben", "Tag not written", "Tag non écrit" },  // STR_TW_FAILED
  { "Die Spulendaten stehen jetzt im Format %s auf dem Tag.",
    "The spool data is now on the tag, as %s.",
    "Les données de la bobine sont maintenant sur le tag, au format %s." },  // STR_TW_OK_INFO
  { "Tag auch löschen?", "Erase the tag too?", "Effacer aussi le tag ?" },  // STR_TW_ERASE_ASK_TITLE
  { "Die Verknüpfung ist gelöst. Der Tag trägt die Spulendaten aber weiter.",
    "The link is gone. The tag still carries the spool data though.",
    "La liaison est supprimée, mais le tag contient encore les données de la bobine." },  // STR_TW_ERASE_ASK_HINT
  { "Löschen",      "Erase",      "Effacer" },  // STR_TW_BTN_ERASE
  { "Behalten",     "Keep",       "Conserver" },  // STR_TW_BTN_KEEP
  { "Tag gelöscht", "Tag erased", "Tag effacé" },  // STR_TW_ERASED
  { "Der Tag ist leer und kann neu beschrieben werden.",
    "The tag is empty and ready to be written again.",
    "Le tag est vide et prêt à être réécrit." },  // STR_TW_ERASED_INFO
  { "Tag nicht gelöscht", "Tag not erased", "Tag non effacé" },  // STR_TW_ERASE_FAILED
  { "OK",                 "OK",             "OK" },  // STR_BTN_OK

  // Web access. The first line is an LVGL label and stays one row wide; the
  // other two are the web footer and carry HTML.
  { "Für diesen Schritt freigeschaltet",
    "Switched on for this step",
    "Activée pour cette étape" },  // STR_WEB_GATE_OPENED
  { "sind am Gerät ausgeschaltet und werden nicht ausgeliefert. Einschalten unter",
    "are switched off on the device and are not being served. Switch them on under",
    "sont désactivés sur l'appareil et ne sont pas servis. Activez-les dans" },  // STR_W_FOOT_GATE_OFF
  { "Welche Bereiche ausgeliefert werden, entscheidet das Gerät unter",
    "Which sections are served is decided on the device under",
    "Les sections proposées se choisissent sur l'appareil, dans" },  // STR_W_FOOT_GATE_ALL


  // Backend options, mirrored in the browser
  { "Wird geladen ...",
    "Loading ...",
    "Chargement ..." },  // STR_W_LOADING
  { "am Gerät",
    "on the device",
    "sur l'appareil" },  // STR_W_ON_DEVICE
  { "Dieses Backend hat keine weiteren Optionen.",
    "This backend has no further options.",
    "Ce backend n'a pas d'autre option." },  // STR_W_NO_OPTIONS
  { "Filamentverwaltung",
    "Filament manager",
    "Gestion du filament" },  // STR_W_C_BACKEND
  { "Adresse, Zugangsdaten und Optionen gehören jeweils zu einer Verwaltung und bleiben beim Wechsel erhalten.",
    "Address, credentials and options belong to one manager each and survive a switch.",
    "L'adresse, les identifiants et les options sont propres à chaque gestionnaire, et restent enregistrés quand vous passez de l'un à l'autre." },  // STR_W_BACKEND_NOTE
  // %s is the name of the backend being switched to.
  { "Auf %s umschalten? Die Waage spricht danach mit einem anderen Bestand.",
    "Switch to %s? The scale will talk to a different inventory afterwards.",
    "Basculer vers %s ? La balance dialoguera ensuite avec un autre inventaire." },  // STR_W_BACKEND_ASK
  { "Beim Auflegen aufwachen",
    "Wake when a spool is put down",
    "Réveiller l'écran à la pose d'une bobine" },  // STR_W_WAKE
  // Only the half a reader can act on. Why it is on by default is already in
  // the label; what belongs here is when to turn it off.
  { "Ausschalten, wenn die Waage neben etwas steht, das sie anstößt.",
    "Turn it off for a scale that shares a bench with something that knocks it.",
    "À désactiver si la balance est posée près de quelque chose qui la bouscule et risque de rallumer l'écran." },  // STR_W_WAKE_HINT

  // Resetting the calibration, and the two refusals that keep a bad one from
  // being stored in the first place.
  { "Kalibrierung und Tara zurücksetzen?",
    "Reset calibration and tare?",
    "Réinitialiser l'étalonnage et la tare ?" },  // STR_CAL_RESET_CONFIRM
  { "Referenz: 10 - 20000 g", "Reference: 10 - 20000 g", "Référence : 10 - 20000 g" },  // STR_CAL_RANGE_ERR
  { LV_SYMBOL_WARNING "  Messwert unplausibel, nicht gespeichert",
    LV_SYMBOL_WARNING "  Reading implausible, not saved",
    LV_SYMBOL_WARNING "  Mesure invraisemblable, non enregistrée" },  // STR_CAL_IMPLAUSIBLE
  { "I2C-Bus",          "I2C bus",    "Bus I2C" },  // STR_W_R_I2C
  { "Bus neu abfragen", "Rescan bus", "Réinterroger le bus" },  // STR_W_RESCAN

  // ---- Writing a tag after a link ----
  { "Tags schreiben",
    "Write tags",
    "Écrire les tags" },  // STR_TW_OPT_ASK
  { "Was nach dem Verknüpfen einer Spule mit dem Tag geschieht. Beim Schreiben "
    "wird der ganze Tag ersetzt, sein bisheriger Inhalt geht verloren.\n\n"
    "Aus: Nur die UID wird mit der Spule verknüpft, der Tag bleibt, wie er ist. "
    "Schreiben geht weiter über die Tag-Ansicht und die Tag-Seite im Browser.\n\n"
    "Fragen: Die Waage fragt jedes Mal.\n\n"
    "Immer: ohne Rückfrage, gemeldet wird nur das Ergebnis. Bei einem "
    "Tag mit Daten eines Herstellers fragt sie trotzdem, einen TigerTag ab Werk "
    "beschreibt sie gar nicht.\n\n"
    "Welcher Tag für welches Format reicht, steht unter Format. Bambu-Tags lassen "
    "sich nicht beschreiben.",
    "What happens to the tag once a spool is linked. Writing replaces the whole "
    "tag; whatever is on it now is lost.\n\n"
    "Off: only the UID is bound to the spool, the tag stays as it is. Writing is "
    "still available in the tag view and on the tag page in the browser.\n\n"
    "Ask: the scale asks every time.\n\n"
    "Always: no question, only the result is reported. A tag holding a "
    "maker's data is still asked about, and a factory TigerTag is never written.\n\n"
    "Which tag suits which format is under Format. Bambu tags cannot be written "
    "at all.",
    "Ce qui arrive au tag une fois la bobine liée. L'écriture remplace tout le tag : ce qui s'y trouve actuellement est perdu.\n\nDésactivé : seul l'UID est associé à la bobine, le tag reste tel quel. L'écriture reste possible depuis la vue du tag et la page Tags dans le navigateur.\n\nDemander : la balance demande à chaque fois.\n\nToujours : aucune question, seul le résultat est affiché. Un tag contenant les données d'un fabricant fait tout de même l'objet d'une question, et un TigerTag d'usine n'est jamais écrit.\n\nQuel tag convient à quel format : voir Format. Les tags Bambu ne peuvent pas être écrits." },  // STR_TW_OPT_ASK_INFO
  { "Format", "Format", "Format" },  // STR_TW_OPT_FMT
  { "Das Format entscheidet, wer den Tag lesen kann.\n\n"
    "OpenSpool ist ein NDEF-Datensatz mit Material, Farbe, Marke, "
    "Temperaturen und der Spulen-ID, den FilaMan und OpenSpool-Leser "
    "verstehen. Braucht einen NTAG215 oder NTAG216.\n\n"
    "FilaMan ist derselbe Datensatz unter dem Protokollnamen, den eine "
    "FilaMan-Installation erwartet.\n\n"
    "TigerTag schreibt rohe Seiten nach der offenen TigerTag-Spezifikation: "
    "Material, Marke, Farbe, Temperaturen, Gewicht und Rest. Das lesen die "
    "TigerTag-Apps und Drucker, die TigerTag kennen. Passt auf einen NTAG213.\n\n"
    "Anycubic ACE schreibt keinen Datensatz, sondern rohe Seiten mit "
    "Artikelnummer, Marke, Material, Farbe, Düsen- und Betttemperatur, "
    "Durchmesser, Länge und Gewicht. Das liest die ACE selbst. Passt auf "
    "einen NTAG213.",
    "The format decides who can read the tag.\n\n"
    "OpenSpool is an NDEF record carrying material, colour, brand, "
    "temperatures and the spool id, which FilaMan and OpenSpool readers "
    "understand. Needs an NTAG215 or NTAG216.\n\n"
    "FilaMan is the same record under the protocol name a FilaMan "
    "installation expects.\n\n"
    "TigerTag writes raw pages to the open TigerTag specification: material, "
    "brand, colour, temperatures, weight and what is left. The TigerTag apps "
    "read it, and the printers that know TigerTag. Fits an NTAG213.\n\n"
    "Anycubic ACE writes no record at all but raw pages holding SKU, brand, "
    "material, colour, nozzle and bed temperature, diameter, length and "
    "weight. The ACE reads those itself. Fits an NTAG213.",
    "Le format décide qui pourra lire le tag.\n\nOpenSpool est un enregistrement NDEF contenant le matériau, la couleur, la marque, les températures et l'ID de la bobine ; FilaMan et les lecteurs OpenSpool savent le lire. Demande un NTAG215 ou un NTAG216.\n\nFilaMan est le même enregistrement, sous le nom de protocole qu'attend une installation FilaMan.\n\nTigerTag écrit des pages brutes selon la spécification ouverte TigerTag : matériau, marque, couleur, températures, poids et reste. Les applications TigerTag le lisent, ainsi que les imprimantes qui connaissent TigerTag. Tient sur un NTAG213.\n\nAnycubic ACE n'écrit aucun enregistrement, mais des pages brutes contenant la référence article, la marque, le matériau, la couleur, les températures de buse et de plateau, le diamètre, la longueur et le poids. L'ACE les lit directement. Tient sur un NTAG213." },  // STR_TW_OPT_FMT_INFO
  { "OpenSpool",    "OpenSpool",    "OpenSpool" },  // STR_TW_FMT_OPENSPOOL
  { "FilaMan",      "FilaMan",      "FilaMan" },  // STR_TW_FMT_FILAMAN
  { "Anycubic ACE", "Anycubic ACE", "Anycubic ACE" },  // STR_TW_FMT_ACE
  { "Gilt für das, was die Waage nach dem Verknüpfen selbst tut. "
    "Beim Schreiben auf der Tag-Seite ist dieses Format voreingestellt.",
    "Applies to what the scale does on its own after a link. Writing on the "
    "tag page starts from this format.",
    "Ces réglages concernent ce que la balance fait d'elle-même après avoir lié un tag à une bobine. L'écriture depuis la page Tags part de ce format." },  // STR_W_TAGOPT_NOTE
  { "Speichern", "Download", "Enregistrer" },  // STR_W_LOG_DOWNLOAD
  { "Kein Material passte - Filter aufgehoben",
    "No material matched - filter dropped",
    "Aucun matériau ne correspondait - filtre levé" },  // STR_LIST_MAT_IGNORED
  { "Bei Abweichung fragen", "Ask on a mismatch", "Demander en cas d'écart" },  // STR_TW_OPT_MISM
  { "Wenn der Tag nicht zur Spule passt",
    "When the tag disagrees with the spool",
    "Si le tag ne correspond pas à la bobine" },  // STR_TW_OPT_MISM_SUB
  { "Trägt der Tag ein anderes Material, eine andere Marke oder eine deutlich "
    "andere Farbe als die verknüpfte Spule, bietet die Waage an, ihn neu zu "
    "beschreiben. Verglichen wird nur der Inhalt, nicht das Format. Aus "
    "bleibt der Tag unangetastet.",
    "If the tag carries a different material, brand or a clearly different "
    "colour than the spool it is bound to, the scale offers to write it again. "
    "Only the contents are compared, not the format. Off leaves the tag "
    "untouched.",
    "Si le tag indique un autre matériau, une autre marque ou une couleur nettement différente de celle de la bobine liée, la balance propose de le réécrire. Seul le contenu est comparé, pas le format. Désactivé : le tag reste intact." },  // STR_TW_OPT_MISM_INFO
  { "Tag weicht ab",                "Tag disagrees",       "Le tag ne correspond pas" },  // STR_TW_MISM_TITLE
  { "%s",                           "%s",                  "%s" },  // STR_TW_MISM_HINT
  { "Neu beschreiben",              "Write again",         "Réécrire" },  // STR_TW_BTN_REWRITE
  { "Tag",                          "Tag",                 "Tag" },  // STR_TW_MISM_TAG
  { "Server",                       "Server",              "Serveur" },  // STR_TW_MISM_SERVER
  { "Spule %d wird geschrieben...", "Writing spool %d...", "Écriture de la bobine %d..." },  // STR_W_TW_WRITING
  { "Tag wird geleert...",          "Erasing the tag...",  "Effacement du tag..." },  // STR_W_TW_ERASING
  { "Spule %d (%s) als %s geschrieben",
    "Wrote spool %d (%s) as %s",
    "Tag écrit pour la bobine %d (%s) au format %s" },  // STR_W_TW_WROTE
  { ", verknüpft",      ", linked to the spool", ", lié à la bobine" },  // STR_W_TW_LINKED
  { ", verknüpft (%s)", ", linked (%s)",         ", liaison établie (%s)" },  // STR_W_TW_LINKED_NOTE
  { ", aber das Verknüpfen schlug fehl (HTTP %d)",
    ", but linking failed (HTTP %d)",
    ", mais la liaison a échoué (HTTP %d)" },  // STR_W_TW_LINK_FAIL
  { "Tag geleert", "Tag erased", "Tag effacé" },  // STR_W_TW_ERASED
  { "Löschen fehlgeschlagen - Tag ruhig halten",
    "Erase failed - keep the tag still",
    "Échec de l'effacement - gardez le tag immobile" },  // STR_W_TW_ERASE_FAIL
  { "MIFARE Classic, nur lesbar", "MIFARE Classic, read-only",
    "MIFARE Classic, lecture seule" },  // STR_W_TAG_KIND_MIFARE
  { "NTAG, beschreibbar",         "NTAG, writable",            "NTAG, inscriptible" },  // STR_W_TAG_KIND_NTAG
  { ", %u Byte",                  ", %u bytes",                ", %u octets" },  // STR_W_TAG_KIND_BYTES
  { "Gebunden über: %s",          "Bound through: %s",         "Liée via : %s" },  // STR_UNLINK_SOURCES
  { "Aus",                        "Off",                       "Désactivé" },  // STR_TW_MODE_OFF
  { "Fragen",                     "Ask",                       "Demander" },  // STR_TW_MODE_ASK
  { "Immer",                      "Always",                    "Toujours" },  // STR_TW_MODE_ALWAYS

  // ---- Hardware self diagnosis -----------------------------------------
  { "  -  antippen", "  -  tap for help", "  -  touchez ici" },  // STR_DIAG_TAP
  { "Später",        "Later",             "Plus tard" },  // STR_DIAG_BTN_LATER
  { "Erneut prüfen", "Check again",       "Vérifier à nouveau" },  // STR_DIAG_BTN_RECHECK

  { "Kein Modul am I2C-Bus", "Nothing on the I2C bus", "Rien sur le bus I2C" },  // STR_DIAG_BUS_EMPTY_BANNER
  { "Kein Modul am I2C-Bus", "Nothing on the I2C bus", "Rien sur le bus I2C" },  // STR_DIAG_BUS_EMPTY_TITLE
  { "Weder der NFC-Reader noch der Waagen-ADC antworten.\n\n"
    "Das 7-polige Kabel muss bündig links in der 8-poligen I/O-Buchse sitzen. "
    "Ein Pin daneben und beide Module sind stromlos.\n\n"
    "Prüfe Pin 1 (5V, rot), Pin 2 (GND, schwarz), Pin 3 (SDA, gelb) und "
    "Pin 4 (SCL, grün).",
    "Neither the NFC reader nor the scale ADC answers.\n\n"
    "The 7 pin cable has to sit flush to the left in the 8 pin I/O socket. "
    "One pin off and both modules are unpowered.\n\n"
    "Check pin 1 (5V, red), pin 2 (GND, black), pin 3 (SDA, yellow) and "
    "pin 4 (SCL, green).",
    "Ni le lecteur NFC ni le convertisseur de la balance (NAU7802) ne répondent.\n\nDans la prise I/O à 8 broches, le câble à 7 broches doit être aligné sur le côté gauche. Décalé d'une seule broche, il n'alimente plus aucun des deux modules.\n\nVérifiez la broche 1 (5V, rouge), la broche 2 (GND, noir), la broche 3 (SDA, jaune) et la broche 4 (SCL, vert)." },  // STR_DIAG_BUS_EMPTY_TEXT

  { "Waagen-ADC fehlt (NAU7802)", "Scale ADC missing (NAU7802)",
    "Convertisseur absent (NAU7802)" },  // STR_DIAG_NAU_MISSING_BANNER
  { "Waagen-ADC fehlt", "Scale ADC missing",
    "Convertisseur de la balance absent" },  // STR_DIAG_NAU_MISSING_TITLE
  { "Die NAU7802 antwortet nicht auf 0x2A. Der NFC-Reader schon, SDA und SCL "
    "sind also grundsätzlich in Ordnung.\n\n"
    "Prüfe VIN, GND, SDA und SCL an der NAU7802.\n\n"
    "Bei fertigen STEMMA-QT-Kabeln von Drittanbietern stimmt die "
    "Pinreihenfolge oft nicht mit der des WT32-Kabels überein.\n\n"
    "Ist dieses Gerät bewusst ohne Waage gebaut, schalte sie unter "
    "Einstellungen > Spulen & Waage ab - dann verschwindet diese Meldung.",
    "The NAU7802 does not answer on 0x2A. The NFC reader does, so SDA and SCL "
    "are basically fine.\n\n"
    "Check VIN, GND, SDA and SCL on the NAU7802.\n\n"
    "On third party STEMMA QT cables the pin order often does not match the "
    "WT32 cable.\n\n"
    "If this device was deliberately built without a scale, switch it off "
    "under Settings > Spools & scale and this finding goes away.",
    "Le NAU7802 ne répond pas à l'adresse 0x2A. Le lecteur NFC, lui, répond : les fils SDA et SCL sont donc bons en principe.\n\nVérifiez les fils VIN, GND, SDA et SCL sur le NAU7802.\n\nSur les câbles STEMMA QT tout faits d'autres fabricants, l'ordre des broches diffère souvent de celui du câble WT32.\n\nSi cet appareil est volontairement monté sans balance, désactivez « Balance présente » dans Réglages > Bobines et balance : ce message disparaîtra." },  // STR_DIAG_NAU_MISSING_TEXT

  { "NFC-Reader fehlt (PN532)", "NFC reader missing (PN532)",
    "Lecteur NFC absent (PN532)" },  // STR_DIAG_PN532_MISSING_BANNER
  { "NFC-Reader fehlt",         "NFC reader missing",         "Lecteur NFC absent" },  // STR_DIAG_PN532_MISSING_TITLE
  { "Der PN532 antwortet nicht auf 0x24. Der Waagen-ADC schon, SDA und SCL "
    "sind also grundsätzlich in Ordnung.\n\n"
    "Prüfe zuerst die beiden DIP-Schalter auf dem Modul: für I2C muss "
    "SW1 = ON und SW2 = OFF stehen. In der HSU- oder SPI-Stellung meldet sich "
    "der Chip auf dem I2C-Bus überhaupt nicht - genau dieses Bild.\n\n"
    "Sonst braucht der PN532 5V von Pin 1 des I/O-Kabels. Schließe ihn nicht "
    "über den STEMMA-QT-Durchgang der NAU7802 an - der führt nur 3,3V.",
    "The PN532 does not answer on 0x24. The scale ADC does, so SDA and SCL "
    "are basically fine.\n\n"
    "Check the two DIP switches on the module first: I2C needs SW1 = ON and "
    "SW2 = OFF. Set to HSU or SPI the chip does not answer on the I2C bus at "
    "all - which is exactly what is happening here.\n\n"
    "Otherwise the PN532 needs 5V from pin 1 of the I/O cable. Do not daisy "
    "chain it through the NAU7802 STEMMA QT passthrough - that one only "
    "carries 3.3V.",
    "Le PN532 ne répond pas à l'adresse 0x24. Le convertisseur de la balance, lui, répond : les fils SDA et SCL sont donc bons en principe.\n\nVérifiez d'abord les deux interrupteurs DIP du module : pour l'I2C, SW1 doit être sur ON et SW2 sur OFF. En position HSU ou SPI, la puce ne répond pas du tout sur le bus I2C - c'est exactement le symptôme observé.\n\nSinon, le PN532 doit recevoir le 5V de la broche 1 du câble I/O. Ne le branchez pas à la suite du NAU7802, par le connecteur STEMMA QT de celui-ci : ce connecteur ne fournit que du 3,3V." },  // STR_DIAG_PN532_MISSING_TEXT

  { "NFC-Reader antwortet nicht", "NFC reader does not answer",
    "Le lecteur NFC ne répond pas" },  // STR_DIAG_PN532_MUTE_BANNER
  { "NFC-Reader meldet sich nicht", "NFC reader stays silent",
    "Le lecteur NFC reste muet" },  // STR_DIAG_PN532_MUTE_TITLE
  { "Der PN532 bestätigt 0x24, beantwortet aber keinen Befehl. Er steht damit "
    "auf I2C - sonst würde er sich gar nicht melden - und SDA und SCL "
    "stimmen ebenfalls.\n\n"
    "Prüfe zuerst die beiden DIP-Schalter: für I2C muss SW1 = ON und SW2 = OFF "
    "stehen. Ein Schalter zwischen zwei Stellungen ist die häufigste Ursache.\n\n"
    "Prüfe dann die 5V an Pin 1. Zu wenig Spannung lässt den Chip sich am Bus "
    "melden, ohne dass er arbeiten kann.\n\n"
    "Einen Reset zum Ziehen gibt es hier nicht: der orange RST-Draht liegt auf "
    "einem Ausgang des Moduls statt auf dessen Reset-Eingang. Aus- und wieder "
    "einstecken ist der einzige harte Reset.",
    "The PN532 acknowledges 0x24 but answers no command. That means it is set "
    "to I2C - it would not answer at all otherwise - and SDA and SCL are "
    "right too.\n\n"
    "Check the two DIP switches first: I2C needs SW1 = ON and SW2 = OFF. A "
    "switch resting between positions is the most common cause.\n\n"
    "Then check the 5V on pin 1. Too little supply lets the chip announce "
    "itself on the bus without being able to work.\n\n"
    "There is no reset to pull here: the orange RST wire sits on an output of "
    "the module rather than its reset input. Unplugging and replugging is the "
    "only hard reset there is.",
    "Le PN532 se signale à l'adresse 0x24, mais ne répond à aucune commande. Il est donc bien réglé en I2C - sinon il ne se signalerait pas du tout - et les fils SDA et SCL sont bons eux aussi.\n\nVérifiez d'abord les deux interrupteurs DIP : pour l'I2C, SW1 doit être sur ON et SW2 sur OFF. Un interrupteur resté entre deux positions est la cause la plus fréquente.\n\nVérifiez ensuite le 5V sur la broche 1. Avec une tension trop faible, la puce se signale sur le bus sans pouvoir fonctionner.\n\nIci, la balance ne peut pas réinitialiser la puce par un signal : le fil orange RST est relié à une sortie du module, et non à son entrée de réinitialisation. Débrancher puis rebrancher est la seule réinitialisation matérielle possible." },  // STR_DIAG_PN532_MUTE_TEXT

  { "Nicht kalibriert: Gewicht stimmt nicht", "Not calibrated: weight is wrong",
    "Non étalonnée : poids inexact" },  // STR_DIAG_UNCAL_BANNER
  { "Waage nicht kalibriert", "Scale not calibrated",
    "Balance non étalonnée" },  // STR_DIAG_UNCAL_TITLE
  { "Ohne Kalibrierung stimmt das Gewicht nicht: Es kann viel zu klein oder "
    "zu groß sein und schwanken. Das ist normal, kein Defekt und kein "
    "Verkabelungsfehler.\n\n"
    "Lege ein bekanntes Gewicht auf und kalibriere die Waage. Speichere bis "
    "dahin kein Gewicht im Inventar.\n\n"
    "Erst wenn das Gewicht nach der Kalibrierung noch falsch ist oder stark "
    "schwankt, lohnt sich die Fehlersuche.",
    "Without calibration the weight is wrong: it can be far too small or too "
    "large, and it may jump around. That is normal, not a defect and not a "
    "wiring mistake.\n\n"
    "Place a known weight on it and calibrate the scale. Until then, do not "
    "save a weight to your inventory.\n\n"
    "Only if the weight is still wrong or jumps a lot after calibrating is it "
    "worth looking for a fault.",
    "Sans étalonnage, le poids est faux : il peut être beaucoup trop petit ou trop grand, et varier. C'est normal, ce n'est ni une panne ni une erreur de câblage.\n\nPosez un poids connu et étalonnez la balance. D'ici là, n'enregistrez aucun poids dans l'inventaire.\n\nCe n'est que si le poids reste faux ou varie beaucoup après l'étalonnage qu'il faut chercher une panne." },  // STR_DIAG_UNCAL_TEXT

  { "Wägezelle verpolt (A+/A-)", "Load cell reversed (A+/A-)",
    "Capteur de pesée inversé (A+/A-)" },  // STR_DIAG_INVERTED_BANNER
  { "Wägezelle verpolt", "Load cell reversed",
    "Capteur de pesée inversé" },  // STR_DIAG_INVERTED_TITLE
  { "Die Waage liest bei leerer Plattform stark negativ und hat seit dem Start "
    "nie ein positives Gewicht gesehen. Auflegen macht die Zahl kleiner statt "
    "größer.\n\n"
    "Tausche an der NAU7802 die beiden Signaladern: A+ (weiß) und A- (grün).\n\n"
    "Danach neu tarieren und kalibrieren.",
    "The scale reads far below zero with an empty platform and has never seen "
    "a positive weight since it started. Loading it makes the number go down "
    "instead of up.\n\n"
    "Swap the two signal wires on the NAU7802: A+ (white) and A- (green).\n\n"
    "Then tare and calibrate again.",
    "À vide, la balance affiche une valeur très négative et n'a mesuré aucun poids positif depuis le démarrage. Poser un objet la fait baisser au lieu de l'augmenter.\n\nInversez les deux fils de signal sur le NAU7802 : A+ (blanc) et A- (vert).\n\nRefaites ensuite la tare et l'étalonnage." },  // STR_DIAG_INVERTED_TEXT

  { "Wägezelle unruhig", "Load cell unstable", "Capteur de pesée instable" },  // STR_DIAG_NOISY_BANNER
  { "Wägezelle unruhig", "Load cell unstable", "Capteur de pesée instable" },  // STR_DIAG_NOISY_TITLE
  { "Der Messwert schwankt dauerhaft um mehr als %d g, obwohl auf der "
    "Plattform nichts bewegt wird.\n\n"
    "Das ist typisch für eine lose Ader an der NAU7802. Prüfe E+ (rot), "
    "E- (schwarz), A+ (weiß) und A- (grün) auf kalte Lötstellen.\n\n"
    "Prüfe außerdem, ob ein Kabel gegen die Wiegeplattform drückt.",
    "The reading keeps swinging by more than %d g although nothing on the "
    "platform is moving.\n\n"
    "That is typical for a loose wire on the NAU7802. Check E+ (red), "
    "E- (black), A+ (white) and A- (green) for cold solder joints.\n\n"
    "Also check whether a cable is pressing against the weighing platform.",
    "La mesure varie en permanence de plus de %d g alors que rien ne bouge sur le plateau.\n\nC'est typique d'un fil mal fixé sur le NAU7802. Vérifiez E+ (rouge), E- (noir), A+ (blanc) et A- (vert), à la recherche d'une soudure froide.\n\nVérifiez aussi qu'aucun câble n'appuie contre le plateau de pesée." },  // STR_DIAG_NOISY_TEXT

  { "So kalibrierst du", "How to calibrate", "Comment étalonner" },  // STR_CAL_HELP_TITLE
  { "1. Plattform leer räumen und auf Nullen drücken. Die Anzeige muss auf 0 gehen.\n\n"
    "2. Ein Gewicht auflegen, das du genau kennst. Ideal sind etwa 1000 g - "
    "eine volle Spule, auf einer Küchenwaage nachgewogen, reicht völlig.\n\n"
    "3. Dieses Gewicht in Gramm eintippen und auf Berechnen drücken.\n\n"
    "Je genauer das Referenzgewicht, desto genauer misst die Waage danach.",
    "1. Clear the platform and press Zero. The reading has to go to 0.\n\n"
    "2. Place a weight you know exactly. Around 1000 g is ideal - a full spool "
    "checked on a kitchen scale is plenty.\n\n"
    "3. Type that weight in grams and press Calculate.\n\n"
    "The more precise the reference weight, the more accurate the scale is "
    "afterwards.",
    "1. Videz le plateau et appuyez sur Mettre à zéro. L'affichage doit passer à 0.\n\n2. Posez un poids que vous connaissez exactement. L'idéal est un poids d'environ 1000 g - une bobine pleine, pesée sur une balance de cuisine, suffit amplement.\n\n3. Saisissez ce poids en grammes et appuyez sur Calculer.\n\nPlus le poids de référence est précis, plus les mesures de la balance seront précises ensuite." },  // STR_CAL_HELP_TEXT

  { "Diagnose",    "Diagnosis",     "Diagnostic" },  // STR_W_R_DIAG
  { "ohne Befund", "nothing found", "rien à signaler" },  // STR_W_S_DIAG_OK

  // ---- PN532 reset line, the optional hardware modification ----
  { "Hardware-Umbau möglich", "A hardware change is available",
    "Modification matérielle possible" },  // STR_NFCRST_HINT_TITLE
  { "Der NFC-Leser dieser Waage musste schon einmal neu gestartet werden.\n\n"
    "Dagegen gibt es einen optionalen Umbau: der orange RST-Draht gehört auf "
    "RSTPDN. Dann kann die Waage den Leser wirklich zurücksetzen.\n\n"
    "Anleitung in der Doku unter Verkabelung. Prüfen danach unter "
    "System > NFC-Reset prüfen. Es geht nichts kaputt, wenn du es lässt.",
    "The NFC reader on this scale has had to be restarted at least once.\n\n"
    "There is an optional change against it: the orange RST wire belongs on "
    "RSTPDN. The scale can then genuinely reset the reader.\n\n"
    "Guide in the docs under Wiring. Check afterwards under System > Check NFC "
    "reset. Nothing breaks if you leave it.",
    "Le lecteur NFC de cette balance a déjà dû être redémarré au moins une fois.\n\nUne modification facultative y remédie : déplacer le fil orange RST sur RSTPDN. La balance pourra alors vraiment réinitialiser le lecteur.\n\nLa marche à suivre se trouve dans la documentation, section Wiring (câblage). Contrôlez ensuite le résultat dans Système > Vérifier la réinit. NFC. Si vous ne faites pas cette modification, rien ne sera endommagé." },  // STR_NFCRST_HINT_TEXT
  { "Später",              "Later",             "Plus tard" },  // STR_NFCRST_LATER
  { "Nicht mehr anzeigen", "Do not show again", "Ne plus afficher" },  // STR_NFCRST_NEVER

  { "NFC-Reset prüfen",       "Check NFC reset",       "Vérifier la réinit. NFC" },  // STR_NFCRST_ROW
  { "Nach dem Umlöten",       "After the rewiring",    "Après la modification du câblage" },  // STR_NFCRST_ROW_SUB
  { "Leitung geprüft, aktiv", "Line verified, in use", "Liaison vérifiée, active" },  // STR_NFCRST_ROW_DONE
  { "Reset-Leitung sitzt", "Reset line is there",
    "Liaison de réinitialisation présente" },  // STR_NFCRST_OK_TITLE
  { "Der Leser hat auf die Leitung reagiert. Ab dem nächsten Start benutzt "
    "die Waage den Hardware-Reset.",
    "The reader responded to the line. From the next start the scale uses the "
    "hardware reset.",
    "Le lecteur a réagi à la liaison. Dès le prochain démarrage, la balance utilisera la réinitialisation matérielle." },  // STR_NFCRST_OK_TEXT
  { "Keine Wirkung", "No effect", "Aucun effet" },  // STR_NFCRST_FAIL_TITLE
  { "Der Leser hat nichts gemerkt: Der orange Draht liegt noch auf dem alten "
    "Pad, oder die Lötstelle hat keinen Kontakt. Die Waage arbeitet weiter wie bisher.",
    "The reader did not notice: the orange wire is still on the old pad, or "
    "the joint is not making contact. The scale carries on as before.",
    "Le lecteur n'a pas réagi : le fil orange est encore sur l'ancienne pastille, ou la soudure ne fait pas contact. La balance continue comme avant." },  // STR_NFCRST_FAIL_TEXT

  // ── Hardware UID into extra.rfid_tag ──
  { "Chip-UID mitschreiben",  "Also write the chip UID", "Écrire aussi l'UID de la puce" },  // STR_HW_UID_WRITE
  { "Zusätzlich in rfid_tag", "Into rfid_tag as well",   "Également dans rfid_tag" },  // STR_HW_UID_WRITE_SUB
  { "An: die Hardware-UID des Chips, der gerade auf dem Leser liegt, kommt "
    "zusätzlich in das Extra-Feld rfid_tag, als kommagetrennte Liste. Die "
    "Bindung selbst bleibt unverändert in dem Feld, das oben gewählt ist.\n\n"
    "Happy Hare an einem Voron liest ausschließlich rfid_tag, und die Leser "
    "an den Gates sehen nur die Hardware-UID des Chips, nie die tray_uuid "
    "einer Bambu-Spule. Ohne dieses Feld findet der Drucker die Spule nicht, "
    "die auf der Waage längst erkannt wird.\n\n"
    "Eine Bambu-Spule trägt zwei Chips, also zwei UIDs. Die Liste wächst von "
    "selbst: einmal jede Seite auflegen, danach antwortet die Spule an beiden "
    "Gates.\n\n"
    "Die Waage schreibt dabei in jede Spule, die sie erkennt, nicht erst beim "
    "Verknüpfen. Steht die UID schon drin, geht keine Anfrage mehr raus. Fehlt "
    "das Feld, legt die Waage es beim ersten Schreiben an.",
    "On: the hardware UID of the chip currently on the reader goes into the "
    "rfid_tag extra field as well, as a comma separated list. The binding "
    "itself stays untouched in the field selected above.\n\n"
    "Happy Hare on a Voron reads rfid_tag and nothing else, and the readers at "
    "its gates only ever see the chip's hardware UID, never the tray_uuid of a "
    "Bambu spool. Without this field the printer cannot find the spool the "
    "scale recognises perfectly well.\n\n"
    "A Bambu spool carries two chips and therefore two UIDs. The list grows on "
    "its own: put each side on the reader once and the spool answers at both "
    "gates.\n\n"
    "The scale writes this into every spool it recognises, not only when a "
    "link is made. Once the UID is in there, no request goes out again. If the "
    "field is missing, the scale creates it on the first write.",
    "Activé : l'UID matériel de la puce posée sur le lecteur est aussi ajouté au champ supplémentaire rfid_tag, dans une liste séparée par des virgules. La liaison elle-même reste inchangée, dans le champ choisi plus haut.\n\nSur une Voron, Happy Hare ne lit que rfid_tag, et les lecteurs placés à ses entrées (gates) ne voient que l'UID matériel de la puce, jamais la tray_uuid d'une bobine Bambu. Sans ce champ, l'imprimante ne trouve pas une bobine que la balance reconnaît pourtant très bien.\n\nUne bobine Bambu porte deux puces, donc deux UID. La liste se complète toute seule : posez une fois chaque côté de la bobine sur le lecteur, et elle sera reconnue aux deux entrées.\n\nLa balance renseigne ce champ pour chaque bobine qu'elle reconnaît, pas seulement lors d'une liaison. Si l'UID y figure déjà, elle n'envoie plus aucune requête. Si le champ manque, la balance le crée à la première écriture." },  // STR_HW_UID_WRITE_INFO

  // ── A link that could not use the selected source ──
  { "Tag-Quelle nicht verfügbar", "Tag source unavailable", "Source de tag indisponible" },  // STR_TF_NOREL_TITLE
  { "Dieser Spoolman hat noch keine eigene Tag-Relation - die gibt es erst ab "
    "v0.27. Als Quelle sind aber die nativen Tags gewählt.\n\n"
    "Der Tag wurde deshalb in das Extra-Feld tag geschrieben. Die Spule wird "
    "damit gefunden, nur nicht auf dem schnellsten Weg.\n\n"
    "Dauerhaft besser: Spoolman auf v0.27 oder neuer aktualisieren. Dann zieht "
    "die Waage die Bindung beim nächsten Verknüpfen von selbst in die Relation "
    "um.",
    "This Spoolman has no tag relation of its own yet - that arrives in v0.27. "
    "The selected source is native tags all the same.\n\n"
    "The tag went into the extra field tag instead. The spool is found by it, "
    "just not by the fastest route.\n\n"
    "Better for good: update Spoolman to v0.27 or newer. The scale then moves "
    "the binding into the relation by itself, on the next link.",
    "Ce serveur Spoolman ne gère pas encore les tags nativement - cette fonction n'arrive qu'en v0.27. La source choisie est pourtant « Spoolman NFC (natif) ».\n\nLe tag a donc été enregistré dans le champ supplémentaire extra.tag. La bobine est bien retrouvée grâce à lui, mais pas par le chemin le plus rapide.\n\nSolution durable : mettre Spoolman à jour en v0.27 ou plus récent. La balance déplacera alors d'elle-même le tag vers la gestion native, lors de la prochaine liaison." },  // STR_TF_NOREL_TEXT

  // ── The tag on the other flange ──
  { "Zweiten Tag abfragen", "Ask for a second tag", "Demander un second tag" },  // STR_TAG2_ASK
  { "Nach dem Verknüpfen",  "Right after a link",   "Juste après une liaison" },  // STR_TAG2_ASK_SUB
  { "An: nach jedem erfolgreichen Verknüpfen fragt die Waage nach einem "
    "zweiten Tag. Spule umdrehen, Tag auflegen, fertig - er geht an dieselbe "
    "Spule wie der erste.\n\n"
    "Der Wunsch dahinter war ein zweiter Leser, einer je Gehäuseseite. Das "
    "gibt die Hardware nicht her, also macht hier ein Ablauf, was sonst ein "
    "Bauteil täte.\n\n"
    "Bei einer Bambu-Spule tragen beide Chips dieselbe tray_uuid, die zweite "
    "Chip-UID käme also ohnehin irgendwann dazu. Die Frage sagt nur, wann der "
    "Moment dafür ist. Zwei NTAGs teilen dagegen gar nichts, und ohne die "
    "Frage müsste die Spule ein zweites Mal von Hand gesucht werden.\n\n"
    "Die Zeile erscheint nur, wo die gewählte Quelle mehr als einen Tag halten "
    "kann. Ob der zweite Tag auch beschrieben wird, entscheidet weiterhin die "
    "Einstellung „Beim Verknüpfen schreiben“.",
    "On: after every successful link the scale asks for a second tag. Turn the "
    "spool over, put the tag on the reader, done - it goes to the same spool "
    "as the first one.\n\n"
    "What was asked for was a second reader, one per side of the case. The "
    "hardware has one, so here a flow does what a part would have done.\n\n"
    "On a Bambu spool both chips carry the same tray uuid, so the second chip "
    "uid would turn up eventually anyway. The question only says when that "
    "moment is. Two NTAGs share nothing at all, and without it the spool has "
    "to be looked up by hand a second time.\n\n"
    "The row only appears where the selected source can hold more than one "
    "tag. Whether the second tag is written as well is still decided by the "
    "\"Write when linking\" setting.",
    "Activé : après chaque liaison réussie, la balance demande un second tag. Retournez la bobine, posez le tag sur le lecteur, c'est fait - il est lié à la même bobine que le premier.\n\nLa demande d'origine était un second lecteur, un de chaque côté du boîtier. Le matériel ne le permet pas : c'est donc une étape à l'écran qui remplace ce composant.\n\nSur une bobine Bambu, les deux puces portent la même tray_uuid : l'UID de la seconde puce finirait donc par être ajouté de toute façon. La question indique seulement le bon moment pour le faire. Deux NTAG, en revanche, n'ont rien en commun : sans cette question, il faudrait rechercher la bobine à la main une seconde fois.\n\nCette ligne n'apparaît que si la source choisie peut contenir plus d'un tag. L'écriture des données sur le second tag reste décidée par le réglage « Écrire à la liaison »." },  // STR_TAG2_ASK_INFO
  { "Zweiter Tag", "Second tag", "Second tag" },  // STR_TAG2_TITLE
  { "Spule umdrehen und den zweiten Tag auflegen",
    "Turn the spool over and place the second tag",
    "Retournez la bobine et posez le second tag" },  // STR_TAG2_PROMPT
  { "Schließt in %d s",      "Closes in %d s",    "Se ferme dans %d s" },  // STR_TAG2_CLOSES_IN
  { "Fertig",                "Done",              "Terminer" },  // STR_TAG2_BTN_DONE
  { "Zweiter Tag verknüpft", "Second tag linked", "Second tag lié" },  // STR_TAG2_LINKED

  // ── A device built without a load cell ──
  { "Keine Waage angeschlossen", "No scale connected", "Aucune balance connectée" },  // STR_NO_SCALE
  { "Waage vorhanden",           "Scale fitted",       "Balance présente" },  // STR_SCALE_FITTED
  { "An: das Gerät hat eine Wiegezelle und verhält sich wie bisher.\n\n"
    "Aus: der ganze Waagenteil verschwindet. Der NAU7802 wird beim Start gar "
    "nicht erst gesucht, der Hauptbildschirm zeigt statt der Gewichte einen "
    "Hinweis und trägt an der Stelle von TARE nichts mehr, der Knopf "
    "\"Gewicht updaten\" wird zum Lagerort-Knopf, und Kalibrierung und "
    "Beutelgewicht verschwinden aus diesem Menü.\n\n"
    "Gedacht für ein Gerät, das nur aus Display und Leser gebaut ist: Tag "
    "auflegen, Spule sehen, Lagerort und Drucker zuordnen. Ohne diesen "
    "Schalter meldet so ein Gerät dauerhaft einen Defekt, den es nicht hat."
    "\n\n"
    "Die Umstellung braucht einen Neustart.",
    "On: the device has a load cell and behaves exactly as before.\n\n"
    "Off: the whole weighing side disappears. The NAU7802 is not even looked "
    "for at startup, the main screen carries a note instead of the weights and "
    "nothing where TARE used to be, the \"Update weight\" button becomes the "
    "location button, and calibration and bag weight leave this menu.\n\n"
    "Meant for a device built from display and reader alone: hold a tag "
    "against it, see the spool, give it a location and a printer. Without this "
    "switch such a device reports a fault it does not have, for good.\n\n"
    "Changing it needs a restart.",
    "Activé : l'appareil a un capteur de pesée et fonctionne exactement comme avant.\n\nDésactivé : toute la partie pesée disparaît. Le NAU7802 n'est même plus recherché au démarrage, l'écran principal affiche un message à la place des poids et plus rien là où se trouvait TARE, le bouton « Envoyer le poids » devient le bouton « Emplacement », et Étalonnage et Poids du sachet disparaissent de ce menu.\n\nPrévu pour un appareil composé seulement d'un écran et d'un lecteur : poser un tag, voir la bobine, lui attribuer un emplacement et une imprimante. Sans ce réglage, un tel appareil signale en permanence une panne qu'il n'a pas.\n\nLe changement nécessite un redémarrage." },  // STR_SCALE_FITTED_INFO
  { "Tags | Trocknung | Mehr", "Tags | Drying | More", "Tags | Séchage | Plus" },  // STR_TILE_SCALE_SUB_OFF
  { "Waage vorhanden",         "Scale fitted",         "Balance présente" },  // STR_W_SCALE_FITTED
  { "Aus, wenn das Gerät nur aus Display und Leser besteht. Braucht einen "
    "Neustart.",
    "Off if the device is display and reader only. Needs a restart.",
    "À désactiver si l'appareil se limite à un écran et un lecteur. Nécessite un redémarrage." },  // STR_W_SCALE_FITTED_HINT
  { "abgeschaltet", "switched off", "désactivée" },  // STR_W_S_SCALE_OFF

  { "Passwort", "Password", "Mot de passe" },  // STR_WEB_PASS
  { "Gesetzt - der Browser fragt danach",
    "Set - the browser asks for it",
    "Défini - le navigateur le demande" },  // STR_WEB_PASS_SET
  { "Nicht gesetzt", "Not set", "Non défini" },  // STR_WEB_PASS_UNSET
  { "Schützt die Bereiche Einstellungen und Gerät im Browser: Backend, "
    "Einstellungen, Tags, Logs und Firmware. Ohne Passwort darf jedes Gerät "
    "im Netz diese Bereiche nutzen, sobald sie eingeschaltet sind - auch "
    "Firmware flashen.\n\n"
    "4 bis 8 Ziffern. Der Browser fragt danach, der Benutzername ist egal. "
    "Leer speichern entfernt das Passwort.",
    "Protects the Settings and Device sections in the browser: backend, "
    "settings, tags, logs and firmware. Without a password any device on the "
    "network can use those sections once they are switched on - firmware "
    "upload included.\n\n"
    "4 to 8 digits. The browser asks for it, the user name does not matter. "
    "Save empty to remove the password.",
    "Protège les sections Réglages et Maintenance de l'interface web : backend, réglages, tags, journaux et firmware. Sans mot de passe, tout appareil du réseau peut utiliser ces sections dès qu'elles sont activées - y compris installer un firmware.\n\n4 à 8 chiffres. Le navigateur vous le demandera ; le nom d'utilisateur est ignoré. Validez sans rien saisir pour supprimer le mot de passe." },  // STR_WEB_PASS_INFO
  { "Web-Passwort", "Web password", "Mot de passe web" },  // STR_WEB_PASS_TITLE
  { "4 bis 8 Ziffern. Leer speichern entfernt das Passwort.",
    "4 to 8 digits. Save empty to remove the password.",
    "4 à 8 chiffres. Validez sans rien saisir pour supprimer le mot de passe." },  // STR_WEB_PASS_HINT
  { "Passwort",      "Password", "Mot de passe" },  // STR_W_R_PASSWORD
  { "gesetzt",       "set",      "défini" },  // STR_W_S_SET
  { "nicht gesetzt", "not set",  "non défini" },  // STR_W_S_NOTSET
  { "Ohne Passwort kann jedes Gerät im Netz die eingeschalteten Bereiche nutzen, "
    "Firmware flashen eingeschlossen. Setzen am Gerät unter",
    "Without a password any device on the network can use the sections that "
    "are on, firmware upload included. Set one on the device under",
    "Sans mot de passe, tout appareil du réseau peut utiliser les sections activées, y compris installer un firmware. Définissez-en un sur l'écran de la balance, dans" },  // STR_W_PASS_NOTE
  { "Passwort nötig: beliebiger Benutzername, das Web-Passwort der Waage.",
    "Password required: any user name, the scale's web password.",
    "Mot de passe requis : n'importe quel nom d'utilisateur, et le mot de passe web de la balance." },  // STR_W_AUTH_NEEDED
  { "Diese Adresse gehört nicht zur Waage. Bitte über die IP-Adresse oder den "
    "Gerätenamen aufrufen.",
    "This address does not belong to the scale. Open it by IP address or by "
    "its device name.",
    "Cette adresse n'appartient pas à la balance. Ouvrez-la par son adresse IP ou par son nom d'appareil." },  // STR_W_BAD_HOST
  { "Anfrage von einer fremden Seite abgelehnt.",
    "Request from a foreign page refused.",
    "Requête venue d'une page étrangère refusée." },  // STR_W_BAD_ORIGIN
  { "%d Spulen", "%d spools", "%d bobines" },  // STR_SPOOLS_COUNT
  { "Beide Tags gehören jetzt zu dieser Spule.",
    "Both tags now belong to this spool.",
    "Les deux tags appartiennent maintenant à cette bobine." },  // STR_TAG2_LINKED_INFO
  { "Zweiter Tag nicht verknüpft", "Second tag not linked", "Second tag non lié" },  // STR_TAG2_FAILED
  { "Spule #%d verliert den Tag.",
    "Spool #%d loses the tag.",
    "La bobine #%d perdra ce tag." },  // STR_TAGMOVE_HINT
  { "Umhängen",                "Move",           "Déplacer" },  // STR_TAGMOVE_BTN
  { "Umhängen fehlgeschlagen", "Move failed",    "Échec du déplacement" },  // STR_TAGMOVE_FAILED
  { "Hängt an:",               "On spool:",      "Lié à :" },  // STR_TAGMOVE_FROM
  { "Umhängen zu:",            "Move to:",       "Déplacer vers :" },  // STR_TAGMOVE_TO
  { "%d Min",                  "%d min",         "%d min" },  // STR_MINUTES_FMT
  { "%d T.",                   "%d d",           "%d j" },  // STR_DAYS_ABBR_FMT
  { "%.0f g neu",              "%.0f g new",     "%.0f g neuve" },  // STR_NEW_SPOOL_WEIGHT_FMT
  { "Diff",                    "Diff",           "Écart" },  // STR_LBL_DIFF_CAP
  { "Datei wählen",            "Choose file",    "Choisir un fichier" },  // STR_W_FW_CHOOSE
  { "Keine Datei gewählt",     "No file chosen", "Aucun fichier choisi" },  // STR_W_FW_NOFILE
  { "Wartung (Firmware, Logs, Tags)",
    "Maintenance (firmware, logs, tags)",
    "Maintenance (firmware, journaux, tags)" },  // STR_W_R_MAINT_GATE
  { "AMS-Ansicht", "AMS view", "Vue AMS" },  // STR_AMS_BTN_VIEW
  { "%s -> Fenster für die Zuordnung öffnen?",
    "%s -> open the assignment window?",
    "%s -> ouvrir la fenêtre d'affectation ?" },  // STR_AMSV_WINDOW_HEAD
  { "Fenster öffnen", "Open window", "Ouvrir la fenêtre" },  // STR_AMSV_BTN_WINDOW
  { "Gespeichert - Test übersprungen, das Gerät ist beschäftigt",
    "Saved - test skipped, the device is busy",
    "Enregistré - test ignoré, l'appareil est occupé" },  // STR_W_HOST_SAVED_ONLY
  { "WLAN ändern",                  "Change WiFi",             "Autre réseau" },  // STR_BTN_WIFI_CHANGE
  { "Per Handy einrichten",         "Set up by phone",         "Configurer par mobile" },  // STR_BTN_WIFI_PORTAL
  { "WLAN per Handy einrichten",    "Set up WiFi by phone",    "Configurer le WiFi par mobile" },  // STR_PORTAL_TITLE
  { "WLAN beitreten",               "Join the WiFi",           "Rejoignez le WiFi" },  // STR_PORTAL_STEP_JOIN
  { "Seite öffnen",                 "Open the page",           "Ouvrez la page" },  // STR_PORTAL_STEP_OPEN
  { "WLAN: %s",                     "WiFi: %s",                "WiFi : %s" },  // STR_PORTAL_NET_FMT
  { "Passwort: %s",                 "Password: %s",            "Mot de passe : %s" },  // STR_PORTAL_PASS_FMT
  { "Öffnet sich meist von selbst", "Usually opens by itself",
    "S'ouvre le plus souvent tout seul" },  // STR_PORTAL_OPENS_ITSELF
  { "Meldet das Handy \"kein Internet\", verbunden bleiben.",
    "If the phone reports \"no internet\", stay connected.",
    "Si le téléphone signale « pas d'Internet », restez quand même connecté." },  // STR_PORTAL_ANDROID_HINT
  { "Warte auf Eingabe am Handy...", "Waiting for the phone...",
    "Attente de la saisie sur le téléphone..." },  // STR_PORTAL_WAITING
  { "Daten empfangen, verbinde gleich...",
    "Received, connecting in a moment...",
    "Données reçues, connexion imminente..." },  // STR_PORTAL_RECEIVED
  { LV_SYMBOL_WARNING "  Das WLAN der Waage konnte nicht starten.",
    LV_SYMBOL_WARNING "  The scale's WiFi could not start.",
    LV_SYMBOL_WARNING "  Le WiFi de la balance n'a pas pu démarrer." },  // STR_PORTAL_START_FAILED
  { "Wähle das WLAN, mit dem sich die Waage verbinden soll.",
    "Choose the WiFi network the scale should join.",
    "Choisissez le réseau WiFi que la balance doit rejoindre." },  // STR_PORTAL_PAGE_INTRO
  { "Netzwerk",     "Network",       "Réseau" },  // STR_PORTAL_PAGE_NETWORK
  { "Bitte wählen", "Please choose", "Veuillez choisir" },  // STR_PORTAL_PAGE_CHOOSE
  { "Oder Namen eingeben (verstecktes Netz)",
    "Or type its name (hidden network)",
    "Ou saisissez son nom (réseau masqué)" },  // STR_PORTAL_PAGE_OTHER
  { "Passwort",  "Password", "Mot de passe" },  // STR_PORTAL_PAGE_PASS
  { "Verbinden", "Connect",  "Se connecter" },  // STR_PORTAL_PAGE_SUBMIT
  { "Die Waage verbindet sich jetzt mit %s. Das Ergebnis erscheint auf ihrem Display, dieses WLAN schaltet sich dabei ab.",
    "The scale is now connecting to %s. The result appears on its display, and this WiFi network switches off.",
    "La balance se connecte à %s. Le résultat apparaît sur son écran, et ce réseau WiFi s'éteint." },  // STR_PORTAL_PAGE_DONE
  { "Bitte ein Netzwerk wählen oder seinen Namen eingeben (höchstens 32 Zeichen).",
    "Please choose a network or type its name (32 characters at most).",
    "Veuillez choisir un réseau ou saisir son nom (32 caractères au plus)." },  // STR_PORTAL_PAGE_ERR_SSID
  { "Das Passwort hat 8 bis 64 Zeichen, bei einem offenen Netz bleibt es leer.",
    "The password has 8 to 64 characters, or stays empty for an open network.",
    "Le mot de passe compte 8 à 64 caractères, ou reste vide pour un réseau ouvert." },  // STR_PORTAL_PAGE_ERR_PASS
  { "API-Key fehlt noch", "API key still missing", "Clé d'API manquante" },  // STR_BB_KEY_MISSING
  { "API-Key abgelehnt",  "API key rejected",      "Clé d'API refusée" },  // STR_BB_KEY_REJECTED

  // AMS view: info mode and the detail card
  { "Info", "Info", "Infos" },  // STR_AMSV_INFO
  { "Fach antippen zeigt die Spule",
    "Tap a bay to see its spool",
    "Touchez un bac pour voir sa bobine" },  // STR_AMSV_INFO_HINT
  { "Der externe Halter kann nicht zugewiesen werden",
    "The external holder cannot be assigned",
    "Le support externe ne peut pas être affecté" },  // STR_AMSV_EXT_NO_PICK
  { "%s - Fach %d", "%s - bay %d", "%s - bac %d" },  // STR_AMSD_BAY
  { "Restmenge",    "Remaining",   "Reste" },  // STR_AMSD_REMAINING
  { "%s von %s",    "%s of %s",    "%s sur %s" },  // STR_AMSD_OF
  { "Kein Gewicht im Backend hinterlegt",
    "No weight stored in the backend",
    "Aucun poids enregistré dans le backend" },  // STR_AMSD_NO_WEIGHT
  { "Keine Spule im Backend verknüpft",
    "No spool linked in the backend",
    "Aucune bobine liée dans le backend" },  // STR_AMSD_NO_SPOOL
  { "Details werden geladen ...", "Loading details ...", "Chargement des détails ..." },  // STR_AMSD_LOADING
  { "Details nicht abrufbar",     "Details unavailable", "Détails indisponibles" },  // STR_AMSD_FAIL
  { "Ersatz %s",                  "Backup %s",           "Secours %s" },  // STR_AMSD_BACKUP
  { "Trocknung von heute für\ndiese Spule speichern?",
    "Record today's drying for\nthis spool?",
    "Enregistrer le séchage du jour\npour cette bobine ?" },  // STR_AMSD_DRIED_Q
  { "Wird gespeichert ...",     "Saving ...",    "Enregistrement ..." },  // STR_AMSD_SAVING
  { "Speichern fehlgeschlagen", "Saving failed", "Échec d'enregistrement" },  // STR_AMSD_WRITE_FAIL

  // The caption the main screen and More Info used to spell out as a literal.
  { "Material", "Material", "Matériau" },  // STR_LBL_MATERIAL

  // More captions that used to be literals, for the same reason.
  { "Status",             "Status",             "Statut" },  // STR_LBL_STATUS
  { "Status",             "Status",             "État" },  // STR_WIFI_ROW_STATUS
  { "Gateway",            "Gateway",            "Passerelle" },  // STR_WIFI_ROW_GATEWAY
  { "Name",               "Name",               "Nom" },  // STR_IP_BAR_NAME
  { "%s Server",          "%s Server",          "Serveur %s" },  // STR_SERVER_TITLE
  { "%s UUID",            "%s UUID",            "UUID %s" },  // STR_BACKEND_UUID
  { "Language / Sprache", "Language / Sprache", "Langue / Language / Sprache" },  // STR_LANG_SCREEN_TITLE
  { "DEL",                "DEL",                "Effacer" },  // STR_KEY_DEL

  // AMS detail card: drying for the whole unit, and the material conflict hint
  { "Trocknung von heute speichern?",
    "Record today's drying?",
    "Noter le séchage du jour ?" },  // STR_AMSD_DRIED_Q_ALL
  { "Alle %d Spulen in %s", "All %d spools in %s", "%d bobines (%s)" },  // STR_AMSD_DRIED_ALL
  { "Nur diese Spule",      "This spool only",     "Celle-ci seule" },  // STR_AMSD_DRIED_ONE
  { "%d Spulen werden gespeichert ...",
    "Saving %d spools ...",
    "Sauvegarde de %d bobines ..." },  // STR_AMSD_BATCH_RUNNING
  { "%d von %d gespeichert", "%d of %d saved", "%d sur %d sauvées" },  // STR_AMSD_BATCH_DONE
  { "Trocknet %d min",       "Drying %d min",  "Séchage %d min" },  // STR_AMSV_DRYING_MIN
  { "Trocknet",              "Drying",         "Séchage" },  // STR_AMSV_DRYING
  { "Drucker meldet %s - Zuordnung im Backend prüfen",
    "Printer reports %s - check the assignment in the backend",
    "Imprimante : %s - vérifier l'affectation" },  // STR_AMSD_TYPE_CONFLICT
  { "Liest Material und Farbe von Snapmaker-Tags. Automatisch: Die Snapmaker-Schlüssel gehen nur an einen Tag, der die Bambu-Schlüssel abgelehnt hat, und ab dem ersten Snapmaker-Tag gilt An. An: Jeder 4-Byte-Tag, der kein Bambu-Tag ist, bekommt sie, das kostet ihn etwa eine halbe Sekunde.",
    "Reads material and colour off Snapmaker tags. Automatic: Snapmaker's keys only go to a tag that has refused the Bambu keys, and from the first Snapmaker tag on it works as On. On: every 4 byte tag that is not a Bambu tag gets them, which costs it about half a second.",
    "Lit le matériau et la couleur des tags Snapmaker. Automatique : les clés Snapmaker ne sont envoyées qu'à un tag qui a refusé les clés Bambu, et à partir du premier tag Snapmaker la balance fonctionne comme en mode Activé. Activé : chaque tag de 4 octets qui n'est pas un tag Bambu les reçoit, ce qui lui coûte environ une demi-seconde." },  // STR_W_SNAPMAKER_HINT
  { "Einmalig kurz per USB aktualisieren",
    "A quick one-time update over USB",
    "Mise à jour USB rapide, une fois" },  // STR_PART_HINT_TITLE
  { "Für künftige Updates mit neuen Funktionen muss der Speicherbereich für die Firmware vergrößert werden. Das geht nur einmalig per USB-Kabel über den Web-Flasher: etwa 2 Minuten, alle Einstellungen bleiben erhalten. Danach kommen Updates wieder wie gewohnt drahtlos.",
    "For future updates with new features, the storage area for the firmware has to be enlarged. That only works once over a USB cable with the web flasher: about 2 minutes, every setting is kept. After that, updates arrive over the air as usual.",
    "Pour les futures mises à jour, la zone mémoire du firmware doit être agrandie. Cela ne se fait qu'une fois, par câble USB avec le Web Flasher : environ 2 minutes, tous les réglages sont conservés. Ensuite, les mises à jour arrivent sans fil comme avant." },  // STR_PART_HINT_TEXT
  { "Layout",   "Layout",   "Partitionnement" },  // STR_W_R_LAYOUT
  { "aktuell",  "current",  "actuel" },  // STR_W_S_LAYOUT_NEW
  { "veraltet", "outdated", "obsolète" },  // STR_W_S_LAYOUT_OLD
  { "Einmal per USB über den Web Flasher neu flashen bringt das aktuelle Layout. Die Einstellungen bleiben dabei erhalten.",
    "One flash over USB with the web flasher brings the current layout. Your settings are kept.",
    "Un flash par USB avec le Web Flasher apporte le partitionnement actuel. Les réglages sont conservés." },  // STR_W_S_LAYOUT_OLD_HINT
  { "Firmware",                                "Firmware",                    "Firmware" },  // STR_W_R_FIRMWARE
  { "%s von %s MB",                            "%s of %s MB",                 "%s sur %s Mo" },  // STR_W_S_MB_OF
  { "Datenbereich", "Data area",
    "Zone de données" },  // STR_W_R_DATA_AREA
  { "%s MB, noch nicht genutzt", "%s MB, not used yet",
    "%s Mo, pas encore utilisée" },  // STR_W_S_DATA_UNUSED
  { "nicht vorhanden",                         "not present",                 "absente" },  // STR_W_S_NONE
  { "Absturzspeicher", "Crash dump",
    "Rapport de plantage" },  // STR_W_R_COREDUMP
  { "Nicht verknüpft: keine Verbindung", "Not linked: no connection",
    "Non lié : pas de connexion" },  // STR_LINK_NO_CONNECTION
  { "Unlink fehlgeschlagen: keine Verbindung", "Not unlinked: no connection",
    "Non dissocié : pas de connexion" },  // STR_UNLINK_NO_CONNECTION
  { "Keine Verbindung", "No connection",
    "Pas de connexion" },  // STR_NO_CONNECTION
  { "Keine Verbindung zu Spoolman", "No connection to Spoolman",
    "Pas de connexion à Spoolman" },  // STR_NO_CONNECTION_TO
  { "Keine Verbindung zum Server", "No connection to the server",
    "Pas de connexion au serveur" },  // STR_SERVER_DOWN_TITLE
  { "Der Server hat nicht geantwortet. Prüfe, ob er läuft und ob die Waage im WLAN ist, und versuche es dann noch einmal.",
    "The server did not answer. Check that it is running and that the scale is on the WiFi, then try again.",
    "Le serveur n'a pas répondu. Vérifiez qu'il fonctionne et que la balance est connectée au WiFi, puis réessayez." },  // STR_SERVER_DOWN_TEXT
  { "Protokoll schreiben",
    "Write the log",
    "Écrire le journal" },  // STR_W_R_LOGDEST
  { "Aus",
    "Off",
    "Désactivé" },  // STR_W_S_DEST_OFF
  { "SD-Karte",
    "SD card",
    "Carte SD" },  // STR_W_S_DEST_SD
  { "Intern",
    "Internal",
    "Interne" },  // STR_W_S_DEST_INT
  { "Umfang",
    "Scope",
    "Niveau" },  // STR_W_R_LOGLVL
  { "Knapp",
    "Minimal",
    "Minimal" },  // STR_W_S_LVL_MIN
  { "Normal",
    "Normal",
    "Normal" },  // STR_W_S_LVL_NORM
  { "Ausführlich",
    "Verbose",
    "Détaillé" },  // STR_W_S_LVL_VERB
  { "Interner Speicher",
    "Internal storage",
    "Mémoire interne" },  // STR_W_LOG_INTERNAL
  { "{a} von {b} Zeilen",
    "{a} of {b} lines",
    "{a} sur {b} lignes" },  // STR_W_LOG_LINES_OF
  { "Alle",
    "All",
    "Tous" },  // STR_W_LOG_SRC_ALL
  { "Nicht verfügbar",
    "Not available",
    "Non disponible" },  // STR_W_LOG_INT_NONE
  { "Der interne Speicher fasst 4.096 Zeilen und überschreibt die ältesten. Das sind etwa zwei Tage im Umfang \"Normal\" und mehrere Stunden im Umfang \"Ausführlich\".",
    "The internal storage holds 4,096 lines and overwrites the oldest. That is about two days at normal scope and several hours at verbose.",
    "La mémoire interne contient 4 096 lignes et écrase les plus anciennes. Cela fait environ deux jours au niveau « Normal » et plusieurs heures au niveau « Détaillé »." },  // STR_W_LOG_INT_NOTE
  { "Spule hat sich geändert, Liste neu geladen",
    "That spool changed, the list was reloaded",
    "La bobine a changé, liste rechargée" },  // STR_LIST_SPOOL_CHANGED
  { "Stand: %02d:%02d (vor %s min)",
    "As of %02d:%02d (%s min ago)",
    "À %02d:%02d (il y a %s min)" },  // STR_LIST_AS_OF
  { "Neu laden",
    "Reload",
    "Recharger" },  // STR_LIST_RELOAD
  { "Tag wird beschrieben",
    "Writing the tag",
    "Écriture du tag" },  // STR_TW_BUSY_WRITE
  { "Tag wird gelöscht",
    "Erasing the tag",
    "Effacement du tag" },  // STR_TW_BUSY_ERASE
  { "Spule bitte liegen lassen, bis die Bestätigung kommt.",
    "Please leave the spool where it is until this is confirmed.",
    "Laissez la bobine en place jusqu'à la confirmation." },  // STR_TW_BUSY_HINT

  // Tag page in the browser: a MIFARE tag, and the spool the scale shows
  { "Nur lesbar, und nichts darauf, was die Waage kennt.",
    "Read-only, and nothing on it this scale knows.",
    "Lecture seule, sans contenu connu de cette balance." },  // STR_W_TAG_NOREC
  { "Tray-UUID",           "Tray UUID",          "Tray UUID" },  // STR_W_TAG_TRAY
  { "Spule auf der Waage", "Spool on the scale", "Bobine sur la balance" },  // STR_W_TAG_ONSCALE
  { "Die Waage zeigt gerade keine Spule.",
    "The scale shows no spool right now.",
    "La balance n'affiche aucune bobine pour le moment." },  // STR_W_TAG_NOSPOOL

  // Tag view on the device, from the NFC chip in the header
  { "NFC-Tag",   "NFC tag", "Tag NFC" },  // STR_TV_TITLE
  { "UID",       "UID",     "UID" },  // STR_TV_UID
  { "Chip",      "Chip",    "Puce" },  // STR_TV_CHIP
  { "leer",      "blank",   "vierge" },  // STR_TV_FMT_BLANK
  { "unbekannt", "unknown", "inconnu" },  // STR_TV_FMT_UNKNOWN
  { "keins",     "none",    "aucun" },  // STR_TV_FMT_NONE
  { "Auf dem Tag steht nichts. Er kann beschrieben werden.",
    "There is nothing on the tag. It can be written.",
    "Le tag est vide. Il peut être écrit." },  // STR_TV_BLANK_NOTE
  { "Kein Tag auf dem Leser. Leg einen auf, er erscheint hier sofort.",
    "No tag on the reader. Put one down and it shows up here right away.",
    "Aucun tag sur le lecteur. Posez-en un, il s'affiche ici aussitôt." },  // STR_TV_PLACE
  { "Der NFC-Leser antwortet gerade nicht. Tags werden erst wieder gelesen, wenn er zurück ist.",
    "The NFC reader is not answering right now. Tags are read again once it is back.",
    "Le lecteur NFC ne répond pas. Les tags seront relus dès son retour." },  // STR_TV_READER_DOWN
  { "Spule #%d schreiben", "Write spool #%d",     "Écrire bobine #%d" },  // STR_TV_WRITE
  { "Keine Spule erkannt", "No spool recognised", "Aucune bobine" },  // STR_TV_NOSPOOL
  { "Tag zu klein",        "Tag too small",       "Tag trop petit" },  // STR_TV_TOOSMALL
  { "Tag löschen?",        "Erase the tag?",      "Effacer le tag ?" },  // STR_TV_ERASE_TITLE
  { "Was darauf steht, geht verloren. Eine Verknüpfung mit einer Spule bleibt bestehen.",
    "Whatever is on it is lost. A link to a spool stays as it is.",
    "Son contenu sera perdu. Une liaison avec une bobine reste en place." },  // STR_TV_ERASE_HINT

  // Tag page in the browser: linking the tag on the reader without writing it
  { "Nur verknüpfen", "Link only", "Lier seulement" },  // STR_W_TAG_LINKONLY
  { "Dieser Tag ist nur lesbar. Verknüpfen geht trotzdem.",
    "This tag can only be read. It can still be linked.",
    "Ce tag est en lecture seule. On peut quand même le lier." },  // STR_W_TAG_RO_LINK
  { "Spule #%d ist schon mit Tag %s verknüpft. Stattdessen diesen Tag verknüpfen? Der bisherige verliert die Verknüpfung.",
    "Spool #%d is already linked to tag %s. Link this tag instead? The old one loses its link.",
    "La bobine #%d est déjà liée au tag %s. Lier ce tag à la place ? L'ancien perd sa liaison." },  // STR_W_TL_ASK_REPLACE
  { "Spule #%d ist schon mit Tag %s verknüpft. Diesen Tag dazu verknüpfen? Beide führen danach zur Spule.",
    "Spool #%d is already linked to tag %s. Link this tag as well? Both lead to the spool afterwards.",
    "La bobine #%d est déjà liée au tag %s. Lier aussi ce tag ? Les deux mèneront ensuite à la bobine." },  // STR_W_TL_ASK_ADD
  { "Nicht angenommen: es läuft schon eine Verknüpfung, oder Spule oder Tag fehlen.",
    "Not accepted: a link is already running, or the spool or the tag is missing.",
    "Refusé : une liaison est déjà en cours, ou la bobine ou le tag manque." },  // STR_W_TL_REFUSED
  { "Verknüpfe mit Spule #%d ...", "Linking to spool #%d ...",
    "Liaison avec la bobine #%d ..." },  // STR_W_TL_BUSY
  { "Tag mit Spule #%d verknüpft.", "Tag linked to spool #%d.",
    "Tag lié à la bobine #%d." },  // STR_W_TL_OK
  { "Der Tag ist schon mit Spule #%d verknüpft.", "The tag is already linked to spool #%d.",
    "Le tag est déjà lié à la bobine #%d." },  // STR_W_TL_ALREADY
  { "Der Tag gehört zu Spule #%d. Dort zuerst die Verknüpfung lösen.",
    "The tag belongs to spool #%d. Unlink it there first.",
    "Le tag appartient à la bobine #%d. Dissociez-le d'abord de cette bobine." },  // STR_W_TL_HELD
  { "Auf dem Leser liegt inzwischen ein anderer Tag. Nichts verknüpft.",
    "A different tag is on the reader now. Nothing was linked.",
    "Un autre tag est maintenant sur le lecteur. Rien n'a été lié." },  // STR_W_TL_CHANGED
  { "Der Server hat die Verknüpfung abgelehnt.", "The server refused the link.",
    "Le serveur a refusé la liaison." },  // STR_W_TL_FAILED
  { "%s | Vorlage #%d", "%s | template #%d",
    "%s | modèle #%d" },  // STR_COPY_CARD_TEMPLATE
  { "Neue Spule: %.0f g netto | leer %.0f g", "New spool: %.0f g net | empty %.0f g",
    "Bobine neuve : %.0f g net | vide %.0f g" },  // STR_COPY_CARD_WEIGHT
  { "Anlegen", "Create",
    "Créer" },  // STR_COPY_CARD_CREATE

  // Bluetooth: the Connection tile, the screen behind it, the device scan
  { "Bluetooth",                  "Bluetooth",                         "Bluetooth" },  // STR_BT_TITLE
  { "Bluetooth nutzen",           "Use Bluetooth",                     "Bluetooth" },  // STR_BT_SWITCH
  { "Funk nur bei Bedarf an", "Radio only on when needed",
    "Radio active au besoin" },  // STR_BT_SWITCH_SUB
  { "Bluetooth-Geräte suchen...", "Scanning for Bluetooth devices...", "Recherche Bluetooth..." },  // STR_BT_SCANNING
  { "Keine Geräte gefunden", "No devices found",
    "Aucun appareil trouvé" },  // STR_BT_NONE_FOUND
  { "(ohne Namen)",               "(no name)",                         "(sans nom)" },  // STR_BT_UNNAMED
  { "Bluetooth konnte nicht gestartet werden. Zu wenig freier Speicher, siehe Log.",
    "Bluetooth could not be started. Not enough free memory, see the log.",
    "Bluetooth n'a pas démarré. Mémoire insuffisante, voir le journal." },  // STR_BT_INIT_FAILED
  { "Aus: kein Bluetooth, nichts läuft im Hintergrund. An: Funktionen wie die Gerätesuche starten den Funk bei Bedarf und geben ihn danach wieder frei. Die Suche zeigt, was in Reichweite ist. Verbunden wird nur zum Drucken, mit dem eingerichteten Drucker. Nach dem Einschalten startet die Waage einmal neu.",
    "Off: no Bluetooth, nothing runs in the background. On: features such as the device scan start the radio when needed and release it afterwards. The scan lists what is in range. A connection is only made to print, to the printer that is set up. After switching it on, the scale restarts once.",
    "Désactivé : pas de Bluetooth, rien en arrière-plan. Activé : la recherche d'appareils et les autres fonctions allument la radio au besoin, puis la libèrent. La recherche montre ce qui est à portée. Une connexion n'est établie que pour imprimer, avec l'imprimante configurée. Après l'activation, la balance redémarre une fois." },  // STR_BT_HELP
  { "Geräte",                "Devices",          "Appareils" },  // STR_BT_DEVICES
  { "Noch nicht gesucht",    "Not searched yet", "Aucune recherche" },  // STR_BT_DEVICES_NONE_YET
  { "%d in Reichweite",      "%d in range",      "%d à portée" },  // STR_BT_DEVICES_FMT
  { "stark",                 "strong",           "fort" },  // STR_BT_SIG_STRONG
  { "mittel",                "medium",           "moyen" },  // STR_BT_SIG_MEDIUM
  { "schwach",               "weak",             "faible" },  // STR_BT_SIG_WEAK
  { "Adresse",               "Address",          "Adresse" },  // STR_BT_CARD_ADDRESS
  { "Signal",                "Signal",           "Signal" },  // STR_BT_CARD_SIGNAL
  { "Schließen",             "Close",            "Fermer" },  // STR_BT_CLOSE
  { "Als Drucker",           "As printer",       "Imprimante" },  // STR_BT_CARD_USE_PRINTER
  { "Eingestellter Drucker", "The printer",      "Imprimante choisie" },  // STR_BT_CARD_IS_PRINTER
  { "Entfernen",             "Remove",           "Retirer" },  // STR_BT_CARD_FORGET_PRINTER

  // The label printer: its screen, its rows, what a print came back with
  { "Drucker", "Printer",
    "Imprimante" },  // STR_PRN_TITLE
  { "Kein Drucker", "No printer",
    "Aucune imprimante" },  // STR_PRN_NONE
  { "Gerät", "Device",
    "Appareil" },  // STR_PRN_DEVICE
  { "Keines gewählt, auf der Gerätekarte wählen", "None picked, pick one on the device card",
    "Aucun, à choisir dans la liste" },  // STR_PRN_DEVICE_NONE
  { "Modell", "Model",
    "Modèle" },  // STR_PRN_MODEL
  { "(experimentell, ungetestet)", "(experimental, untested)",
    "(expérimental, non testé)" },  // STR_PRN_EXPERIMENTAL
  { "Etikett", "Label stock",
    "Étiquette" },  // STR_PRN_MEDIA
  { "%u x %u mm", "%u x %u mm",
    "%u x %u mm" },  // STR_PRN_MEDIA_FMT
  { "Testdruck", "Test print",
    "Test d'impression" },  // STR_PRN_TEST
  { "Rahmen, Name und QR-Code auf dem eingelegten Etikett", "Frame, name and QR code on the loaded label",
    "Cadre, nom et code QR sur l'étiquette chargée" },  // STR_PRN_TEST_SUB
  { "Drucker entfernen", "Remove printer",
    "Retirer l'imprimante" },  // STR_PRN_FORGET
  { "Das Etikett wurde an den Drucker übertragen.", "The label was sent to the printer.",
    "L'étiquette a été envoyée à l'imprimante." },  // STR_PRN_OK
  { "Kein Drucker gewählt.", "No printer picked.",
    "Aucune imprimante." },  // STR_PRN_ERR_NO_PRINTER
  { "Das Etikett konnte nicht gerendert werden.", "The label could not be rendered.",
    "Étiquette non générée." },  // STR_PRN_ERR_RASTER
  { "Das Etikett ist breiter als der Druckkopf.", "The label is wider than the print head.",
    "Étiquette plus large que la tête." },  // STR_PRN_ERR_TOO_WIDE
  { "Das Etikett passt nicht zum eingelegten Format.", "The label does not match the loaded stock.",
    "Étiquette et format chargé différents." },  // STR_PRN_ERR_MEDIA
  { "Bluetooth ist aus.", "Bluetooth is off.",
    "Bluetooth inactif." },  // STR_PRN_ERR_BLE_OFF
  { "Der Drucker antwortet nicht. Ist er eingeschaltet und in Reichweite?",
    "The printer does not answer. Is it on and in range?",
    "L'imprimante ne répond pas. Allumée et à portée ?" },  // STR_PRN_ERR_CONNECT
  { "Das Gerät ist kein Phomemo-Drucker.", "The device is not a Phomemo printer.",
    "Pas une imprimante Phomemo." },  // STR_PRN_ERR_NOT_PRINTER
  { "Die Verbindung ließ sich nicht trennen. Bitte neu starten.",
    "The link would not close. Please restart.",
    "Connexion bloquée. Redémarrez." },  // STR_PRN_ERR_STUCK
  { "Die Übertragung ist abgebrochen.", "The transfer was cut off.", "Transfert interrompu." },  // STR_PRN_ERR_WRITE
  { "Der Drucker wird auf der Gerätekarte gewählt. Modell und Etikett passen den Druck an den Druckkopf und das eingelegte Etikett an; der Testdruck zeigt, ob beides stimmt. Beim Drucken steht die Waage einige Sekunden.",
    "The printer is picked on the device card. Model and label stock fit the print to the head and the loaded label; the test print shows whether both are right. The scale pauses for a few seconds while printing.",
    "L'imprimante se choisit parmi les appareils. Modèle et étiquette adaptent l'impression à la tête et au support ; le test montre si les deux sont bons. La balance s'arrête quelques secondes pendant l'impression." },  // STR_PRN_HELP

  // The printer page in the browser
  { "Drucker", "Printer", "Imprimante" },  // STR_W_NAV_PRINTER
  { "Nur bei Bedarf an: der Funk läuft, während ein Gerät ihn braucht, und wird danach freigegeben. Nach dem Einschalten braucht die Waage einmal einen Neustart.",
    "Only when needed: the radio runs while a device needs it and is released afterwards. After switching it on, the scale needs one restart.",
    "Seulement au besoin : la radio tourne tant qu'un appareil l'utilise, puis est libérée. Après l'activation, la balance a besoin d'un redémarrage." },  // STR_W_P_BLE_HINT
  { "Weitere Modelle kommen mit Rückmeldungen aus der Community.",
    "More models come with feedback from the community.",
    "D'autres modèles viendront avec les retours de la communauté." },  // STR_W_P_SUPPORTED_HINT
  { "Geräte in Reichweite", "Devices in range", "Appareils à portée" },  // STR_W_P_DEVICES
  { "Geräte suchen",        "Scan for devices", "Rechercher" },  // STR_BT_SCAN_WEB
  { "Die Suche läuft auf der Waage und dauert etwa 5 Sekunden; solange steht sie.",
    "The scan runs on the scale and takes about 5 seconds; the scale pauses meanwhile.",
    "La recherche tourne sur la balance et dure environ 5 secondes ; la balance est en pause pendant ce temps." },  // STR_W_P_SCAN_HINT
  { "Breite quer zum Druckkopf mal Länge in Laufrichtung, wie auf der Rolle angegeben.",
    "Width across the head by length along the feed, as printed on the roll.",
    "Largeur (le long de la tête d'impression) × longueur (dans le sens du défilement), comme indiqué sur le rouleau." },  // STR_W_P_MEDIA_HINT
  { "Druckt Rahmen, Name und QR-Code auf das eingelegte Etikett. Das Ergebnis erscheint auch auf der Waage.",
    "Prints a frame, the name and a QR code on the loaded label. The verdict also shows on the scale.",
    "Imprime un cadre, le nom et un code QR sur l'étiquette chargée. Le résultat s'affiche aussi sur la balance." },  // STR_W_P_TEST_HINT
  { "Letzter Testdruck",               "Last test print",            "Dernier test" },  // STR_W_P_LAST_TEST
  { "An die Waage übergeben",          "Handed to the scale",        "Transmis à la balance" },  // STR_W_P_QUEUED
  { "Etikett drucken",                 "Print label",                "Imprimer" },  // STR_PRN_LABEL_PRINT
  { "Keine bekannte Spule aufgelegt.", "No known spool on the pad.",
    "Aucune bobine connue posée." },  // STR_PRN_ERR_NO_SPOOL
  // The captions on a printed label, short: the lines are 16 px on a 40 mm roll
  { "Farbe", "Colour", "Couleur" },  // STR_LBL_L_COLOR
  { "Etikett wird erstellt...",
    "Preparing the label...",
    "Préparation..." },  // STR_PRN_PH_RENDER
  { "Drucker wird gesucht...",
    "Looking for the printer...",
    "Recherche en cours..." },  // STR_PRN_PH_FIND
  { "Verbinde mit dem Drucker...",
    "Connecting to the printer...",
    "Connexion à l'imprimante..." },  // STR_PRN_PH_CONNECT
  { "Etikett wird gesendet",
    "Sending the label",
    "Envoi de l'étiquette" },  // STR_PRN_PH_SEND
  { "Drucker druckt...",
    "The printer is printing...",
    "Impression en cours..." },  // STR_PRN_PH_AWAIT
  { "Gedruckt",
    "Printed",
    "Imprimé" },  // STR_PRN_DONE_TITLE
  { "Der Drucker hat den Druck bestätigt.",
    "The printer confirmed the print.",
    "L'imprimante a confirmé." },  // STR_PRN_DONE_MSG
  { "Gesendet",
    "Sent",
    "Envoyé" },  // STR_PRN_UNCONF_TITLE
  { "Der Drucker hat den Druck nicht bestätigt. Papier und Deckel prüfen.",
    "The printer did not confirm the print. Check the paper and the lid.",
    "L'imprimante n'a pas confirmé. Vérifiez papier et capot." },  // STR_PRN_UNCONF_MSG
  { "Nicht gedruckt",
    "Not printed",
    "Non imprimé" },  // STR_PRN_FAIL_TITLE
  { "Nur Geräte mit Namen. Fehlt deins? Näher an die Waage bringen und neu suchen.",
    "Only devices with a name. Yours is missing? Bring it closer to the scale and scan again.",
    "Seulement les appareils nommés. Le vôtre manque ? Rapprochez-le et relancez." },  // STR_BT_FILTER_NOTE
  { "Alle anzeigen (+%d ohne Namen)",
    "Show all (+%d without a name)",
    "Tout afficher (+%d sans nom)" },  // STR_BT_SHOW_ALL_FMT
  { "Nur Geräte mit Namen",
    "Only devices with a name",
    "Appareils nommés seulement" },  // STR_BT_SHOW_NAMED
  { "Anleitung",
    "Manual",
    "Manuel" },  // STR_QR_DOCS_TITLE
  { "Einrichtung, Funktionen, häufige Fragen",
    "Setup, features, common questions",
    "Installation, fonctions, FAQ" },  // STR_QR_DOCS_DESC
  { "Auf der Waage",
    "On the scale",
    "Sur la balance" },  // STR_W_C_ONSCALE
  { "NFC-Tag",
    "NFC tag",
    "Tag NFC" },  // STR_W_TAG_BADGE_TAG
  { "Vorschau",
    "Preview",
    "Aperçu" },  // STR_W_TAG_PREVIEW
  { "Kein Eintrag in %s für diesen Tag.",
    "No record in %s for this tag.",
    "Aucune fiche dans %s pour ce tag." },  // STR_W_TAG_NOTLINKED
  { "Spulen-ID",
    "Spool ID",
    "ID bobine" },  // STR_W_TAG_SPOOLID
  { "Protokoll",
    "Protocol",
    "Protocole" },  // STR_W_TAG_PROTO
  { "Rohdaten",
    "Raw data",
    "Données brutes" },  // STR_W_TAG_RAW
  { "Rohdaten des Tags",
    "Raw tag data",
    "Données brutes du tag" },  // STR_W_TAG_RAW_TITLE
  { "Kopieren",
    "Copy",
    "Copier" },  // STR_W_COPY
  { "Kopiert",
    "Copied",
    "Copié" },  // STR_W_COPIED
  { "Schreibe...",
    "Writing...",
    "Écriture..." },  // STR_W_TW_BUSY_BTN
  { "Tag auf dem Leser liegen lassen",
    "Keep the tag on the reader",
    "Laissez le tag sur le lecteur" },  // STR_W_TW_KEEP
  { "Tag auflegen und noch einmal versuchen",
    "Put the tag on and try again",
    "Posez le tag et réessayez" },  // STR_W_TW_RETRY
  { "Zweiten Tag für diese Spule?",
    "A second tag for this spool?",
    "Un second tag pour cette bobine ?" },  // STR_W_T2_OFFER
  { "Etwa für den Halter oder die Box. Beide Tags finden dieselbe Spule.",
    "For the holder or the box, say. Both tags find the same spool.",
    "Par exemple pour le support ou la boîte. Les deux tags renvoient à la même bobine." },  // STR_W_T2_OFFER_HINT
  { "Zweiten Tag schreiben",
    "Write a second tag",
    "Écrire un second tag" },  // STR_W_T2_START
  { "Fertig",
    "Done",
    "Terminer" },  // STR_W_T2_DONE_BTN
  { "Jetzt den zweiten Tag auflegen",
    "Now put the second tag on",
    "Posez le second tag" },  // STR_W_T2_WAIT
  { "Ersten Tag abnehmen, zweiten auf den Leser legen. Die Waage zeigt dieselbe Frage.",
    "Take the first tag off, put the second on the reader. The scale asks the same.",
    "Retirez le premier tag et posez le second sur le lecteur. La balance affiche la même demande." },  // STR_W_T2_WAIT_HINT
  { "Noch %d s",
    "%d s left",
    "Encore %d s" },  // STR_W_T2_LEFT
  { "Zweiter Tag wird verknüpft...",
    "Linking the second tag...",
    "Liaison du second tag..." },  // STR_W_T2_LINKING
  { "Zweiter Tag verknüpft",
    "Second tag linked",
    "Second tag lié" },  // STR_W_T2_OK
  { "Spule #%d wird jetzt von beiden Tags gefunden.",
    "Spool #%d is now found by both tags.",
    "Les deux tags mènent désormais à la bobine #%d." },  // STR_W_T2_OK_HINT
  { "Zweiter Tag nicht verknüpft",
    "Second tag not linked",
    "Second tag non lié" },  // STR_W_T2_FAIL
  { "Kein zweiter Tag aufgelegt.",
    "No second tag was put on.",
    "Aucun second tag posé." },  // STR_W_T2_EXPIRED
  { "Diesen Tag mit Spule #%d beschreiben?",
    "Write spool #%d to this tag?",
    "Écrire la bobine #%d sur ce tag ?" },  // STR_W_ASK_WRITE
  { "Auf diesem Tag steht schon etwas",
    "This tag already holds something",
    "Ce tag contient déjà quelque chose" },  // STR_W_ASK_OVER_TITLE
  { "Überschreiben mit Spule #%d?",
    "Overwrite it with spool #%d?",
    "L'écraser avec la bobine #%d ?" },  // STR_W_ASK_OVER
  { "Überschreiben",
    "Overwrite",
    "Écraser" },  // STR_W_ASK_YES_OVER
  { "Beschreiben",
    "Write",
    "Écrire" },  // STR_W_ASK_YES_WRITE
  { "Nicht angenommen: es wird schon geschrieben, oder die Spulen-ID fehlt.",
    "Not accepted: a write is already running, or the spool ID is missing.",
    "Refusé : une écriture est déjà en cours, ou l'ID de bobine manque." },  // STR_W_TW_REFUSED
  { "Erstnutzung", "First used", "1re util." },  // STR_LBL_L_FIRST
  { "Angelegt",    "Added",      "Ajoutée" },  // STR_LBL_L_ADDED
  { "TESTDRUCK",   "TEST PRINT", "TEST" },  // STR_LBL_TEST_BAND
  { "Dieses Feature hat viel Zeit gekostet. Ich freue mich über eine Spende.",
    "This feature took a lot of time. I'd be glad about a donation.",
    "Cette fonction a pris beaucoup de temps. Un don me ferait plaisir." },  // STR_LBL_TEST_DONATE
  { "Alles eingerichtet", "All set",            "Tout est prêt" },  // STR_EF_HEAD_OK
  { "Es fehlen Felder",   "Fields are missing", "Champs absents" },  // STR_EF_HEAD_MISSING
  { "Anlegen",            "Create",             "Créer" },  // STR_EF_BTN_CREATE
  { "Kein Feld nötig",    "No field needed",    "Pas de champ" },  // STR_EF_NATIVE_SUB
  { "Für das Update %s muss der Speicherbereich für die Firmware vergrößert werden. Das geht nur einmalig per USB-Kabel über den Web-Flasher: etwa 2 Minuten, alle Einstellungen bleiben erhalten. Danach kommen Updates wieder wie gewohnt drahtlos.",
    "For the update %s, the storage area for the firmware has to be enlarged. That only works once over a USB cable with the web flasher: about 2 minutes, every setting is kept. After that, updates arrive over the air as usual.",
    "Pour la mise à jour %s, la zone mémoire du firmware doit être agrandie. Cela ne se fait qu'une fois, par câble USB avec le Web Flasher : environ 2 minutes, tous les réglages sont conservés. Ensuite, les mises à jour arrivent sans fil comme avant." },  // STR_PART_HINT_BLOCKED
  { "Später", "Later",
    "Plus tard" },  // STR_PART_HINT_LATER
  { "Web-Flasher", "Web flasher",
    "Web Flasher" },  // STR_PART_HINT_QR
  { "%s passt nicht mehr: einmal per USB flashen", "%s no longer fits: flash once over USB",
    "%s ne tient plus : flasher une fois par USB" },  // STR_GH_OTA_TOO_BIG
  { "Firmware wird hochgeladen", "Uploading the firmware",
    "Envoi du firmware" },  // STR_W_FW_UPLOADING
  { "Die Datei ist größer als der Speicher dieser Waage ({s}). Einmal per USB über den Web-Flasher aktualisieren, dann passt sie.",
    "The file is larger than the storage of this scale ({s}). Update once over USB with the web flasher, then it fits.",
    "Le fichier est plus grand que la mémoire de cette balance ({s}). Mettez à jour une fois par USB avec le Web Flasher, ensuite il tiendra." },  // STR_W_FW_TOOBIG
  { "Bietet der Flasher \"Install\" statt \"Update\" an, das Häkchen bei \"Erase\" nicht setzen, sonst sind WLAN und Kalibrierung weg.",
    "If the flasher offers \"Install\" instead of \"Update\", leave the \"Erase\" box unticked, or WiFi and calibration are gone.",
    "Si le flasher propose « Install » au lieu de « Update », ne cochez pas « Erase », sinon le WiFi et l'étalonnage sont perdus." },  // STR_PART_HINT_ERASE
  { "Der Server hat das Anfangsgewicht nicht übernommen. Es gilt weiter der alte Wert.",
    "The server did not accept the initial weight. The old value still stands.",
    "Le serveur n'a pas accepté le poids initial. L'ancienne valeur reste valable." },  // STR_INIT_W_FAIL_TEXT
  // Empty spool weight typed in (issue #40)
  { "Leergewicht eingeben", "Enter empty spool weight",
    "Saisir le poids à vide" },  // STR_TARE_ENTER_TITLE
  { "Waage %.0f g\n- Spule %.0f g\n= Rest %.0f g", "Scale %.0f g\n- spool %.0f g\n= %.0f g left",
    "Balance %.0f g\n- bobine %.0f g\n= reste %.0f g" },  // STR_TARE_ENTER_REST
  { "Leergewicht der Spule ohne Filament, %.0f bis %.0f g", "Weight of the spool without filament, %.0f to %.0f g",
    "Poids de la bobine sans filament, %.0f à %.0f g" },  // STR_TARE_ENTER_RANGE
  { "Mehr als auf der Waage liegt", "More than is on the scale",
    "Dépasse le poids pesé" },  // STR_TARE_ENTER_OVER
  // What else a Bambu tag says, on the tag card and the tags page
  { "Trocknen",     "Drying",        "Séchage" },  // STR_W_TAG_DRY
  { "Bambu-Code",   "Bambu code",    "Code Bambu" },  // STR_W_TAG_CODE
  { "Zweite Farbe", "Second colour", "2e couleur" },  // STR_W_TAG_COLOR2
  // The Bambu catalog's card on the tags page
  { "Bambu-Katalog", "Bambu catalog",
    "Catalogue Bambu" },  // STR_W_BCAT_TITLE
  { "Noch nicht geladen.", "Not loaded yet.",
    "Pas encore chargé." },  // STR_W_BCAT_NONE
  { "%d Farben, geladen am %s, zuletzt geprüft am %s.", "%d colours, loaded on %s, last checked on %s.",
    "%d couleurs, chargées le %s, dernière vérification le %s." },  // STR_W_BCAT_STATE
  { "Wird geladen ...", "Loading ...",
    "Chargement ..." },  // STR_W_BCAT_BUSY
  { "Laden fehlgeschlagen: %s.", "Loading failed: %s.",
    "Échec du chargement : %s." },  // STR_W_BCAT_FAIL
  { "Laden", "Load",
    "Charger" },  // STR_W_BCAT_LOAD
  { "Aktualisieren", "Update",
    "Mettre à jour" },  // STR_W_BCAT_UPDATE
  { "Die Waage holt die Farbtabelle aus BambuStudio (GitHub, rund 230 KB) und speichert eine kompakte Kopie. Danach zeigt sie bei jedem Bambu-Tag den Farbnamen und die Artikelnummer, auch ohne Internet. Bambu ergänzt die Tabelle, wenn neue Farben erscheinen: Die Waage sieht einmal am Tag nach und lädt nur, wenn sich etwas geändert hat. Das folgt dem Schalter für den automatischen Update-Check.",
    "The scale fetches the colour table from BambuStudio (GitHub, about 230 KB) and keeps a compact copy. From then on it shows the colour name and article number of every Bambu tag, offline as well. Bambu extends the table when new colours come out: the scale looks once a day and only downloads when something changed. This follows the switch for the automatic update check.",
    "La balance récupère la table des couleurs de BambuStudio (GitHub, environ 230 ko) et en garde une copie compacte. Elle affiche ensuite le nom de la couleur et la référence article de chaque tag Bambu, même hors ligne. Bambu complète la table à la sortie de nouvelles couleurs : la balance vérifie une fois par jour et ne télécharge que si quelque chose a changé. Cela dépend de l'option de recherche automatique des mises à jour." },  // STR_W_BCAT_NOTE
  { "Unverändert, nichts neu geladen.", "Unchanged, nothing downloaded.",
    "Inchangé, rien téléchargé." },  // STR_W_BCAT_UNCHANGED
  // https to the backend
  { "Zertifikat nicht prüfen (nur bei https)", "Do not check the certificate (https only)",
    "Ne pas vérifier le certificat (https uniquement)" },  // STR_W_TLS_INSECURE
  { "Eine Adresse mit https:// wird verschlüsselt angesprochen. Öffentliche Zertifikate wie Let's Encrypt prüft die Waage selbst. Zeigt der Browser bei deinem Server eine Warnung, weil das Zertifikat selbst signiert ist, schalte das hier ein: Die Verbindung bleibt verschlüsselt, die Waage prüft aber nicht, wer antwortet.",
    "An address with https:// is reached encrypted. Public certificates such as Let's Encrypt are checked by the scale itself. If your browser warns about your server because its certificate is self-signed, switch this on: the connection stays encrypted, but the scale does not check who answers.",
    "Une adresse en https:// est contactée de façon chiffrée. La balance vérifie elle-même les certificats publics comme Let's Encrypt. Si votre navigateur affiche un avertissement pour votre serveur parce que son certificat est auto-signé, activez ceci : la connexion reste chiffrée, mais la balance ne vérifie pas qui répond." },  // STR_W_TLS_INSECURE_HINT
  { "Verbindung offen halten (nur bei https)", "Keep the connection open (https only)",
    "Garder la connexion ouverte (https uniquement)" },  // STR_W_TLS_KEEP
  { "Der Aufbau einer https-Verbindung dauert auf der Waage etwa 0,6 s, eine offene Verbindung antwortet in rund 30 ms. Die Waage öffnet sie schon, wenn eine Spule aufgelegt wird, und schließt sie nach der gewählten Zeit ohne Anfrage. 30 Minuten lohnen sich nur, wenn dein Server die Verbindung so lange offen lässt.",
    "Opening an https connection takes the scale about 0.6 s, an open connection answers in about 30 ms. The scale opens it as soon as a spool is put on, and closes it after the chosen time without a request. 30 minutes only pay off if your server keeps the connection open that long.",
    "Ouvrir une connexion https prend environ 0,6 s à la balance, une connexion ouverte répond en 30 ms environ. La balance l'ouvre dès qu'une bobine est posée et la ferme si aucune requête n'arrive pendant le délai choisi. 30 minutes ne servent que si votre serveur garde la connexion ouverte aussi longtemps." },  // STR_W_TLS_KEEP_HINT
  // The address screen on the device
  { "https-Adresse", "https address", "Adresse https" },  // STR_SP_HTTPS_TITLE
  // The printer page's print position card, and the calibration page
  { "Druckposition",          "Print position",         "Position d'impression" },  // STR_W_P_CAL_TITLE
  { "Lage der Rolle",         "Roll position",          "Position du rouleau" },  // STR_W_P_CAL_ROLL
  { "Links",                  "Left",                   "Gauche" },  // STR_W_P_CAL_LEFT
  { "Mitte",                  "Centre",                 "Centre" },  // STR_W_P_CAL_CENTER
  { "Rechts",                 "Right",                  "Droite" },  // STR_W_P_CAL_RIGHT
  { "Versatz",                "Offset",                 "Décalage" },  // STR_W_P_CAL_OFFSET
  { "Kalibrierseite drucken", "Print calibration page", "Imprimer la page de calibrage" },  // STR_W_P_CAL_PRINT
  { "Trag die erste Zahl links auf dem Etikett oben ins Feld Versatz ein. Sitzt der Rahmen danach nicht mittig, stell mit − und + nach.",
    "Enter the first number on the left of the label in the Offset field above. If the frame is not centred afterwards, adjust with − and +.",
    "Saisissez le premier nombre à gauche de l'étiquette dans le champ Décalage ci-dessus. Si le cadre n'est pas centré ensuite, ajustez avec − et +." },  // STR_W_P_CAL_HINT
  { "Erste Zahl links = Versatz", "Leftmost number = offset", "Nombre à gauche = décalage" },  // STR_LBL_CAL_EDGE
  { "Mehr als 1 mm Rand links und rechts vom Rahmen: Etikettgröße prüfen.",
    "More than 1 mm margin left and right of the frame: check the label size.",
    "Plus de 1 mm de marge à gauche et à droite du cadre : vérifiez la taille de l'étiquette." },  // STR_W_P_CAL_HINT2
  // The print position screen on the device
  { "Kalibrierseite drucken, dann die erste Zahl links auf dem Etikett einstellen.",
    "Print the calibration page, then set the first number on the left of the label.",
    "Imprimez la page de calibrage, puis reportez ici le 1er nombre à gauche." },  // STR_PRN_OFFSET_HINT
  { "Wo die Rolle unter dem Druckkopf läuft, hängt davon ab, wie sie im Halter sitzt. Die Kalibrierseite druckt ein Lineal über den ganzen Kopf: Die erste Zahl links auf dem Etikett ist der Versatz. Sitzt der Rahmen danach mit gleichem Rand links und rechts, passt es. Gedrückt halten zählt schnell.",
    "Where the roll runs under the head depends on how it sits in the holder. The calibration page prints a ruler across the whole head: the first number on the left of the label is the offset. Once the frame has the same margin left and right, it is right. Hold a button to count fast.",
    "Le passage du rouleau sous la tête dépend de sa place dans le support. La page de calibrage imprime une règle sur toute la tête : le premier nombre à gauche de l'étiquette est le décalage. Quand le cadre a la même marge des deux côtés, c'est bon. Maintenez un bouton pour aller vite." },  // STR_PRN_OFFSET_HELP
  // Thermal labels and the dryer
  { "Beim Trocknen mit hoher Temperatur wird das Etikett auf der Spule schwarz.",
    "Drying at a high temperature turns the label on the spool black.",
    "Un séchage à haute température noircit l'étiquette sur la bobine." },  // STR_PRN_HEAT_SHORT
  { "Die Etiketten sind Thermopapier: Der Drucker färbt sie ohne Tinte, allein mit Wärme. Dieselbe Reaktion löst auch das Trocknen aus. Auf einer Spule, die mit hoher Temperatur getrocknet wird, färbt sich das ganze Etikett schwarz, im AMS HT bei 85 °C meist schon beim ersten Mal. Bei niedrigeren Temperaturen geschieht das langsamer und kann sich über mehrere Trocknungen aufbauen. Schrift und QR-Code sind danach nicht mehr lesbar.",
    "The labels are thermal paper: the printer colours them without ink, by heat alone. Drying sets off the same reaction. On a spool dried at a high temperature the whole label turns black, in the AMS HT at 85 °C mostly the very first time. At lower temperatures it happens more slowly and can build up over several drying runs. Text and QR code can no longer be read afterwards.",
    "Les étiquettes sont en papier thermique : l'imprimante les colore sans encre, par la chaleur. Le séchage déclenche la même réaction. Sur une bobine séchée à haute température, toute l'étiquette noircit, dans l'AMS HT à 85 °C souvent dès la première fois. Plus bas, cela va plus lentement et peut s'accumuler sur plusieurs séchages. Texte et code QR deviennent illisibles." },  // STR_PRN_HEAT_HELP
  // A Bambu tag that does not describe the spool it is linked to
  { "Passt nicht zum Tag",       "Does not match the tag",       "Diffère du tag" },  // STR_LINK_MISMATCH_TITLE
  { "Trotzdem verknüpfen",       "Link anyway",                  "Lier quand même" },  // STR_BTN_LINK_ANYWAY
  { "Tag passt nicht zur Spule", "Tag does not match the spool",
    "Le tag ne correspond pas" },  // STR_TAG_MISMATCH_STATUS
  { "Der Tag passt nicht zu Spule #%d.\nTag: %s\nSpule: %s\nTrotzdem verknüpfen?",
    "The tag does not match spool #%d.\nTag: %s\nSpool: %s\nLink anyway?",
    "Le tag ne correspond pas à la bobine #%d.\nTag : %s\nBobine : %s\nLier quand même ?" },  // STR_W_TL_MISMATCH
  { "Anzeige: Spule #%d", "Showing spool #%d", "Vue : bobine #%d" },  // STR_TAG_VIEW_SPOOL
  // Web: theme
  { "Theme", "Theme", "Thème" },  // STR_W_NAV_THEME
  { "Theme", "Theme", "Thème" },  // STR_W_C_THEME
  { "Gilt für die Waage und diese Weboberfläche. Die Waage startet dafür neu, alle Einstellungen bleiben erhalten.",
    "Applies to the scale and to this web interface. The scale restarts for it; every setting is kept.",
    "S'applique à la balance et à cette interface web. La balance redémarre pour cela, tous les réglages sont conservés." },  // STR_W_THEME_HINT
  { "Dunkel", "Dark",
    "Sombre" },  // STR_W_THEME_DARK
  { "Hell", "Light",
    "Clair" },  // STR_W_THEME_LIGHT
  { "Aktiv", "Active",
    "Actif" },  // STR_W_THEME_ACTIVE
  { "Übernehmen und neu starten", "Apply and restart",
    "Appliquer et redémarrer" },  // STR_W_THEME_APPLY
  { "Gespeichert. Gilt ab dem nächsten Neustart der Waage.", "Saved. Takes effect when the scale next restarts.",
    "Enregistré. Actif au prochain redémarrage de la balance." },  // STR_W_THEME_LATER
  { "Die Waage startet neu, die Seite lädt gleich von selbst.", "The scale is restarting, this page reloads by itself.",
    "La balance redémarre, la page se recharge d'elle-même." },  // STR_W_THEME_RESTARTING
  { "Spoolman dunkel", "Spoolman dark",
    "Spoolman sombre" },  // STR_W_THEME_SPOOLMAN_DARK
  { "Spoolman hell", "Spoolman light",
    "Spoolman clair" },  // STR_W_THEME_SPOOLMAN_LIGHT
  { "FilaMan dunkel", "FilaMan dark",
    "FilaMan sombre" },  // STR_W_THEME_FILAMAN_DARK
  { "FilaMan hell", "FilaMan light",
    "FilaMan clair" },  // STR_W_THEME_FILAMAN_LIGHT
  { "Farben vom Backend", "Backend colours",
    "Couleurs du backend" },  // STR_W_THEME_FOLLOW_H
  { "Farben folgen dem Backend", "Colours follow the backend",
    "Les couleurs suivent le backend" },  // STR_W_THEME_FOLLOW
  { "Spoolman, FilaMan, BamBuddy und Spooly bringen je eigene Farben mit. Hell oder dunkel kommt aus deiner Wahl oben.", "Spoolman, FilaMan, BamBuddy and Spooly each bring their own colours. Light or dark comes from your choice above.",
    "Spoolman, FilaMan, BamBuddy et Spooly apportent chacun leurs propres couleurs. Clair ou sombre suit votre choix ci-dessus." },  // STR_W_THEME_FOLLOW_HINT
  { "Theme nach dem Neustart", "Theme after restart",
    "Thème après redémarrage" },  // STR_W_THEME_AFTER
  { "Eigene Farben", "Your own colours",
    "Vos couleurs" },  // STR_W_THEME_OWN_H
  { "Auf dem gewählten Theme. Jede Farbe behält ihre Helligkeit, Text bleibt so gut lesbar wie vorher.", "On top of the theme. Every colour keeps its brightness, so text stays as readable as before.",
    "Par-dessus le thème. Chaque couleur garde sa luminosité, le texte reste aussi lisible qu'avant." },  // STR_W_THEME_OWN_HINT
  { "Akzent", "Accent",
    "Accent" },  // STR_W_THEME_ACCENT
  { "Titel, aktive Auswahl, Schieberegler, Links.", "Titles, the active choice, sliders, links.",
    "Titres, choix actif, curseurs, liens." },  // STR_W_THEME_ACCENT_HINT
  { "Grundton", "Ground tone",
    "Teinte de fond" },  // STR_W_THEME_TONE
  { "Hintergrund, Flächen, Linien und die graue Schrift.", "Background, surfaces, lines and the grey text.",
    "Fond, surfaces, lignes et texte gris." },  // STR_W_THEME_TONE_HINT
  { "Vom Theme", "Theme's own",
    "Celle du thème" },  // STR_W_THEME_SCHEME_OWN
  { "Eigene Farbe", "Own colour",
    "Couleur libre" },  // STR_W_THEME_OWN_COLOUR
  { "Farbton", "Hue",
    "Teinte" },  // STR_W_THEME_HUE
  { "Stärke", "Strength",
    "Intensité" },  // STR_W_THEME_STRENGTH
  { "Links grau, in der Mitte wie das Theme, rechts kräftiger.", "Grey on the left, as the theme in the middle, stronger on the right.",
    "Gris à gauche, comme le thème au milieu, plus soutenu à droite." },  // STR_W_THEME_STRENGTH_HINT
  { "Vorschau", "Preview",
    "Aperçu" },  // STR_W_THEME_PREVIEW
  { "Zurück zu den Farben des Themes", "Back to the theme's colours",
    "Revenir aux couleurs du thème" },  // STR_W_THEME_RESET
  { "auf dem Hintergrund", "on the background",
    "sur le fond" },  // STR_W_THEME_ON_BG
  { "+ eigene Farben", "+ own colours",
    "+ couleurs perso" },  // STR_W_THEME_PLUS_OWN
  { "Orange", "Orange",
    "Orange" },  // STR_W_COL_ORANGE
  { "Pink", "Pink",
    "Rose" },  // STR_W_COL_PINK
  { "Blau", "Blue",
    "Bleu" },  // STR_W_COL_BLUE
  { "Violett", "Violet",
    "Violet" },  // STR_W_COL_VIOLET
  { "Gelb", "Yellow",
    "Jaune" },  // STR_W_COL_YELLOW
  { "Petrol", "Petrol",
    "Pétrole" },  // STR_W_COL_PETROL
  { "Rot", "Red",
    "Rouge" },  // STR_W_COL_RED
  { "Grün", "Green",
    "Vert" },  // STR_W_COL_GREEN
  { "Sand", "Sand",
    "Sable" },  // STR_W_COL_SAND
  { "Helle Themes: Beim Scrollen und beim Wechsel zwischen Screens zeigt das Display sichtbare Schlieren, weil es jedes Bild in Streifen aufbaut. Dunkle Themes wirken dabei ruhiger.",
    "Light themes: while scrolling and when screens change, the display shows visible smearing, because it builds every frame in strips. Dark themes look calmer there.",
    "Thèmes clairs : pendant le défilement et lors des changements d'écran, l'affichage laisse des traînées visibles, car il construit chaque image par bandes. Les thèmes sombres paraissent plus calmes." },  // STR_W_THEME_LIGHT_NOTE
  { "Tag gehört zu Filament #%d", "Tag belongs to filament #%d",
    "Tag lié au filament #%d" },  // STR_TAG_ON_FILAMENT
  { "Server verlangt einen Zugang", "Server asks for access",
    "Authentification requise" },  // STR_SM_AUTH_MISSING
  { "Zugang abgelehnt", "Access rejected",
    "Accès refusé" },  // STR_SM_AUTH_REJECTED
  { "Nur ausfüllen, wenn ein Proxy mit Passwort davor steht oder der Server einen Schlüssel verlangt.", "Only fill this in when a proxy with a password sits in front of it or the server asks for a key.",
    "À remplir seulement si un proxy protégé par mot de passe se trouve devant le serveur, ou si le serveur demande une clé." },  // STR_W_SM_AUTH_HINT
  { "Zugang", "Access",
    "Accès" },  // STR_W_SM_AUTH_KIND
  { "Keiner", "None",
    "Aucun" },  // STR_W_SM_AUTH_NONE
  { "API-Key (X-API-Key)", "API key (X-API-Key)",
    "Clé d'API (X-API-Key)" },  // STR_W_SM_AUTH_KEY
  { "Token (Bearer)", "Token (Bearer)",
    "Jeton (Bearer)" },  // STR_W_SM_AUTH_BEARER
  { "Benutzer und Passwort", "User and password",
    "Utilisateur et mot de passe" },  // STR_W_SM_AUTH_BASIC
  { "Benutzer", "User",
    "Utilisateur" },  // STR_W_SM_USER
  { "Schlüssel oder Passwort", "Key or password",
    "Clé ou mot de passe" },  // STR_W_SM_SECRET
  { "Die Adresse beginnt mit http://, der Zugang geht also unverschlüsselt durchs Netz. Schützt vor fremden Schreibzugriffen, nicht vor Mitlesen im selben Netz.", "The address starts with http://, so the access crosses the network unencrypted. It keeps others from writing, not from listening on the same network.",
    "L'adresse commence par http:// : les identifiants circulent donc en clair sur le réseau. Cela empêche les écritures par des tiers, mais pas l'écoute sur le même réseau." },  // STR_W_SM_AUTH_PLAIN
  { "Webseite", "Web page",
    "Page web" },  // STR_W_THEME_WEB_H
  { "Hell oder dunkel wie das System", "Light or dark as the system sets it",
    "Clair ou sombre selon le système" },  // STR_W_THEME_WEB_OS
  { "Nur diese Webseite: Sie folgt der Einstellung von Gerät oder Browser, in der Farbfamilie der Waage. Die Waage bleibt, wie oben gewählt. Wirkt sofort, ohne Neustart.", "This web page only: it follows the device or browser setting, in the scale's colour family. The scale stays as chosen above. Takes effect at once, without a restart.",
    "Cette page web uniquement : elle suit le réglage de l'appareil ou du navigateur, dans la famille de couleurs de la balance. La balance garde le thème choisi ci-dessus. Effet immédiat, sans redémarrage." },  // STR_W_THEME_WEB_OS_HINT
  { "Zu lang: höchstens %u Zeichen. Nichts gespeichert.", "Too long: %u characters at most. Nothing saved.",
    "Trop long : %u caractères au maximum. Rien n'a été enregistré." },  // STR_W_SM_SECRET_LONG
  { "Der Zugang wurde für %s eingegeben und geht nicht an die neue Adresse. Bitte für diese Adresse neu eingeben.", "This access was entered for %s and is not sent to the new address. Enter it again for this address.",
    "Ces identifiants ont été saisis pour %s et ne sont pas envoyés à la nouvelle adresse. Saisissez-les à nouveau pour cette adresse." },  // STR_W_SM_AUTH_REBIND
  { "Für Schrift wird die Helligkeit angepasst, bis sie lesbar ist, auf der Waage wie hier. Flächen behalten die gewählte Farbe.",
    "For text its lightness is adjusted until it reads, on the scale as here. Fills keep the chosen colour.",
    "Pour le texte, la luminosité est ajustée jusqu'à ce qu'il soit lisible, sur la balance comme ici. Les surfaces gardent la couleur choisie." },  // STR_W_THEME_TEXT_ADJUSTED
  { "Die Farben folgen dem Backend und wechseln beim nächsten Neustart der Waage.",
    "The colours follow the backend and change when the scale next restarts.",
    "Les couleurs suivent le backend et changent au prochain redémarrage de la balance." },  // STR_W_BACKEND_THEME_NOTE
  { "Eigene Farben zurücksetzen", "Reset own colours",
    "Effacer les couleurs perso" },  // STR_THEME_RESET_OWN
  { "Akzent und Grundton aus dem Web", "Accent and ground tone from the web",
    "Accent et teinte de fond du web" },  // STR_THEME_RESET_OWN_SUB
  { "Noch nicht übernommen", "Not applied yet",
    "Pas encore appliqué" },  // STR_W_THEME_UNSAVED
  { "Ins AMS",                         "Into AMS",                            "Dans l'AMS" },  // STR_AMS_MAIN_ASSIGN
  { "Display-Screenshot",
    "Display screenshot",
    "Capture d'écran" },  // STR_W_C_SHOT
  { "Bilder der aktuellen Anzeige für Issues und Pull Requests. An der Waage selbst: zwei Finger eine Sekunde aufs Display legen, bis es kurz dunkel wird. Bis zu 6 Bilder bleiben bis zum Neustart hier, das älteste fällt zuerst raus.",
    "Pictures of what the display shows, for issues and pull requests. On the scale itself: rest two fingers on the display for a second until it blinks dark. Up to 6 pictures stay here until the next restart, the oldest goes first.",
    "Images de l'affichage actuel, pour les issues et les pull requests. Sur la balance elle-même : posez deux doigts sur l'écran pendant une seconde, jusqu'à ce qu'il s'assombrisse brièvement. Jusqu'à 6 images restent ici jusqu'au prochain redémarrage ; la plus ancienne est supprimée en premier." },  // STR_W_SHOT_NOTE
  { "Aufnehmen",
    "Capture",
    "Capturer" },  // STR_W_SHOT_TAKE
  { "Nimmt auf...",
    "Capturing...",
    "Capture en cours..." },  // STR_W_SHOT_BUSY
  { "Alle speichern",
    "Save all",
    "Tout enregistrer" },  // STR_W_SHOT_SAVE_ALL
  { "Alle löschen",
    "Delete all",
    "Tout supprimer" },  // STR_W_SHOT_DROP_ALL
  { "Aufgenommen um {t}",
    "Captured at {t}",
    "Capturée à {t}" },  // STR_W_SHOT_AT_WEB
  { "An der Waage aufgenommen um {t}",
    "Captured on the scale at {t}",
    "Capturée sur la balance à {t}" },  // STR_W_SHOT_AT_PANEL
  { "Screenshot fehlgeschlagen",
    "Screenshot failed",
    "Échec de la capture" },  // STR_W_SHOT_FAIL
  { "Noch keine Screenshots.",
    "No screenshots yet.",
    "Aucune capture pour l'instant." },  // STR_W_SHOT_EMPTY
  { "Filament wird gesucht ...",
    "Looking for the filament ...",
    "Recherche du filament ..." },  // STR_TAGNEW_SEARCHING
  { "Filament vorhanden: #%d",
    "Filament exists: #%d",
    "Filament existant : #%d" },  // STR_TAGNEW_FOUND
  { "Neues Filament aus der SpoolmanDB",
    "New filament from SpoolmanDB",
    "Nouveau filament de SpoolmanDB" },  // STR_TAGNEW_FROM_DB
  { "Neues Filament aus dem Tag",
    "New filament from the tag",
    "Nouveau filament du tag" },  // STR_TAGNEW_FROM_TAG
  { "BamBuddy legt die Spule direkt an",
    "BamBuddy creates the spool directly",
    "BamBuddy crée la bobine" },  // STR_TAGNEW_BAMBUDDY
  { "Bambu-Katalog fehlt (Tags-Seite)",
    "Bambu catalog missing (tags page)",
    "Catalogue Bambu absent (page Tags)" },  // STR_TAGNEW_NEEDS_CATALOG
  { "Suche fehlgeschlagen (HTTP %d)",
    "Lookup failed (HTTP %d)",
    "Recherche échouée (HTTP %d)" },  // STR_TAGNEW_FAILED
  { "Wird angelegt ...",
    "Creating ...",
    "Création ..." },  // STR_TAGNEW_CREATING
  { "Anlegen fehlgeschlagen (HTTP %d)",
    "Could not create (HTTP %d)",
    "Création impossible (HTTP %d)" },  // STR_TAGNEW_CREATE_FAIL
  { "Filament #%d angelegt, Spule nicht (HTTP %d)",
    "Filament #%d created, spool not (HTTP %d)",
    "Filament #%d créé, bobine non (HTTP %d)" },  // STR_TAGNEW_FILAMENT_ONLY
  { "Filament und Spule angelegt!",
    "Filament and spool created!",
    "Filament et bobine créés !" },  // STR_TAGNEW_OK_BOTH
  { "Ohne Antwort - erst Inventar prüfen",
    "No answer - check inventory first",
    "Sans réponse - vérifier l'inventaire" },  // STR_TAGNEW_SPOOL_UNSURE
  { "Vorlagen", "Presets",
    "Modèles" },  // STR_W_THEME_PRESETS
  { "Setzt Akzent, Grundton und Stärke auf einmal. Hell oder dunkel bleibt wie oben gewählt.", "Sets accent, ground tone and strength at once. Light or dark stays as chosen above.",
    "Règle accent, teinte de fond et intensité d'un coup. Clair ou sombre reste comme choisi plus haut." },  // STR_W_THEME_PRESETS_HINT
  { "BamBuddy dunkel", "BamBuddy dark",
    "BamBuddy sombre" },  // STR_W_THEME_BAMBUDDY_DARK
  { "BamBuddy hell", "BamBuddy light",
    "BamBuddy clair" },  // STR_W_THEME_BAMBUDDY_LIGHT
  { "Preis",
    "Price",
    "Prix" },  // STR_TAGNEW_PRICE_BTN
  { "Preis der Spule",
    "Price of the spool",
    "Prix de la bobine" },  // STR_PRICE_PAD_TITLE
  { "Leer = kein Preis. Währung wie im Server eingestellt.",
    "Empty = no price. Currency as set on the server.",
    "Vide = sans prix. Devise réglée sur le serveur." },  // STR_PRICE_PAD_INFO
  { "Spule angelegt, Preis nicht gespeichert",
    "Spool created, price not saved",
    "Bobine créée, prix non enregistré" },  // STR_TAGNEW_PRICE_LOST
  { "Neu aus Datenbank",
    "New from database",
    "Nouvelle de la base" },  // STR_DBPICK_BTN
  { "Filament-Datenbank wird geladen",
    "Loading the filament database",
    "Lecture de la base de filaments" },  // STR_DBPICK_LOADING
  { "Hersteller wählen",
    "Choose vendor",
    "Choisir le fabricant" },  // STR_DBPICK_MAKER_TITLE
  { "Schon im Bestand",
    "Already in the inventory",
    "Déjà dans l'inventaire" },  // STR_DBPICK_OWNED
  { "Weitere Hersteller A-Z",
    "Other vendors A-Z",
    "Autres fabricants A-Z" },  // STR_DBPICK_OTHER_MAKERS
  { "Nicht dabei? Dann direkt am Server anlegen.",
    "Not listed? Create it on the server instead.",
    "Absent ? Le créer sur le serveur." },  // STR_DBPICK_NOT_LISTED
  { "Farbe wählen",
    "Choose colour",
    "Choisir la couleur" },  // STR_DBPICK_COLOR_TITLE
  { "Alle (%d)",
    "All (%d)",
    "Toutes (%d)" },  // STR_DBPICK_ALL
  { "Rot",
    "Red",
    "Rouge" },  // STR_DBPICK_FAM_RED
  { "Orange",
    "Orange",
    "Orange" },  // STR_DBPICK_FAM_ORANGE
  { "Gelb",
    "Yellow",
    "Jaune" },  // STR_DBPICK_FAM_YELLOW
  { "Grün",
    "Green",
    "Vert" },  // STR_DBPICK_FAM_GREEN
  { "Blau",
    "Blue",
    "Bleu" },  // STR_DBPICK_FAM_BLUE
  { "Lila",
    "Purple",
    "Violet" },  // STR_DBPICK_FAM_PURPLE
  { "Pink",
    "Pink",
    "Rose" },  // STR_DBPICK_FAM_PINK
  { "Braun",
    "Brown",
    "Marron" },  // STR_DBPICK_FAM_BROWN
  { "Schwarz",
    "Black",
    "Noir" },  // STR_DBPICK_FAM_BLACK
  { "Grau",
    "Grey",
    "Gris" },  // STR_DBPICK_FAM_GREY
  { "Weiß",
    "White",
    "Blanc" },  // STR_DBPICK_FAM_WHITE
  { "Mehrfarbig",
    "Multicolour",
    "Multicolore" },  // STR_DBPICK_FAM_MULTI
  { "Klar",
    "Clear",
    "Transparent" },  // STR_DBPICK_FAM_CLEAR
  { "Welche Spulengröße?",
    "Which spool size?",
    "Quelle taille de bobine ?" },  // STR_DBPICK_SIZE_TITLE
  { "Die Auswahl aus der Datenbank braucht Spoolman 0.27 oder neuer.",
    "Picking from the database needs Spoolman 0.27 or newer.",
    "Le choix dans la base demande Spoolman 0.27 ou plus récent." },  // STR_DBPICK_NEEDS_NEWER
  { "Filament-Datenbank laden fehlgeschlagen (HTTP %d)",
    "Loading the filament database failed (HTTP %d)",
    "Échec de lecture de la base de filaments (HTTP %d)" },  // STR_DBPICK_FAILED
  { "Keine Filamente mit 1,75 mm gefunden.",
    "No 1.75 mm filaments found.",
    "Aucun filament de 1,75 mm trouvé." },  // STR_DBPICK_EMPTY
  { "Produktlinie wählen",
    "Choose product line",
    "Choisir la gamme" },  // STR_DBPICK_LINE_TITLE
  { "Sonstige",
    "Other",
    "Autres" },  // STR_DBPICK_LINE_OTHER
  { "Hersteller über die Buchstaben oben wählen.",
    "Pick a vendor by its letter above.",
    "Choisissez le fabricant par sa lettre ci-dessus." },  // STR_DBPICK_PICK_LETTER
  { "Die Auswahl aus der Datenbank braucht das FilamentDB-Plugin in FilaMan.",
    "Picking from the database needs the FilamentDB plugin in FilaMan.",
    "Le choix dans la base demande le plugin FilamentDB dans FilaMan." },  // STR_DBPICK_FM_NO_PLUGIN
  { "Neues Filament aus der FilamentDB",
    "New filament from the FilamentDB",
    "Nouveau filament de la FilamentDB" },  // STR_TAGNEW_FROM_FDB
  { "Tag und Datenbank weichen ab",
    "Tag and database disagree",
    "Le tag et la base diffèrent" },  // STR_TAGDB_TITLE
  { "Tag",
    "Tag",
    "Tag" },  // STR_TAGDB_TAG
  { "Datenbank",
    "Database",
    "Base" },  // STR_TAGDB_DB
  { "Farbe",
    "Colour",
    "Couleur" },  // STR_TAGDB_COLOR
  { "Düse min.",
    "Nozzle min",
    "Buse min." },  // STR_TAGDB_NOZZLE_MIN
  { "Düse max.",
    "Nozzle max",
    "Buse max." },  // STR_TAGDB_NOZZLE_MAX
  { "Gewicht",
    "Weight",
    "Poids" },  // STR_TAGDB_WEIGHT
  { "Tag behalten",
    "Keep the tag",
    "Garder le tag" },  // STR_TAGDB_KEEP
  { "Datenbank nehmen",
    "Use the database",
    "Prendre la base" },  // STR_TAGDB_TAKE
  { "Aus dem Tag, ergänzt aus der Datenbank",
    "From the tag, completed from the database",
    "Du tag, complété par la base" },  // STR_TAGNEW_TAG_PLUS_DB
  { "Welche Leerspule?",
    "Which empty spool?",
    "Quelle bobine vide ?" },  // STR_DBPICK_CORE_TITLE
  { "Keine passt",
    "None of these",
    "Aucune ne convient" },  // STR_DBPICK_CORE_NONE
  { "BamBuddy-Feld",
    "BamBuddy field",
    "Champ BamBuddy" },  // STR_BB_DRIED_NATIVE
  { "Wird automatisch genutzt",
    "Used automatically",
    "Utilisé automatiquement" },  // STR_BB_DRIED_NATIVE_SUB
  { "Nur für BamBuddy ohne eigenes Feld",
    "Only for a BamBuddy without its own field",
    "Seulement pour un BamBuddy sans ce champ" },  // STR_BB_DRIED_OLDER_ONLY
  // A NIIMBOT printer and what it reports (services/niimbot.cpp)
  { "Das Gerät ist kein NIIMBOT-Drucker.",
    "The device is not a NIIMBOT printer.",
    "Pas une imprimante NIIMBOT." },  // STR_PRN_ERR_NOT_NIIMBOT
  { "Der Deckel des Druckers ist offen.",
    "The printer's cover is open.",
    "Capot de l'imprimante ouvert." },  // STR_PRN_ERR_COVER
  { "Kein Etikett im Drucker.",
    "No label in the printer.",
    "Aucune étiquette." },  // STR_PRN_ERR_NO_PAPER
  { "Kein oder falsches Farbband im Drucker.",
    "No ribbon in the printer, or the wrong one.",
    "Ruban absent ou inadapté." },  // STR_PRN_ERR_NO_RIBBON
  { "Der Drucker ist beschäftigt. Kurz warten, dann noch einmal.",
    "The printer is busy. Wait a moment, then try again.",
    "Imprimante occupée. Patientez un instant, puis réessayez." },  // STR_PRN_ERR_BUSY
  { "Der Drucker meldet einen Fehler. Der Code steht im Log.",
    "The printer reports an error. The code is in the log.",
    "L'imprimante signale une erreur, code dans le journal." },  // STR_PRN_ERR_PRINTER
  { "Der Drucker ist ein anderes Modell als gewählt. Das Log nennt es.",
    "The printer is another model than the one picked. The log names it.",
    "Autre modèle que celui choisi. Le journal le nomme." },  // STR_PRN_ERR_MODEL_MISMATCH
  { "Dieses NIIMBOT-Modell kennt die Waage noch nicht. Bitte die Kennung aus dem Log melden.",
    "The scale does not know this NIIMBOT model yet. Please report the id from the log.",
    "Modèle NIIMBOT encore inconnu de la balance. Merci de signaler l'identifiant du journal." },  // STR_PRN_ERR_MODEL_UNKNOWN
  // Bluetooth switched on in the browser while the stack cannot start
  { "Bluetooth ist eingeschaltet, braucht aber einmal einen Neustart der Waage: Der Funk-Speicher wurde beim Start freigegeben.",
    "Bluetooth is on but needs one restart of the scale: its radio memory was released at boot.",
    "Bluetooth est activé mais la balance doit redémarrer une fois : la mémoire radio a été libérée au démarrage." },  // STR_W_P_RESTART_HINT
  { "Bluetooth braucht zuerst einen Neustart der Waage.",
    "Bluetooth needs a restart of the scale first.",
    "Bluetooth exige d'abord un redémarrage." },  // STR_PRN_ERR_BLE_RESTART
  // The printer page: the line under the print position strip when the label
  // fills the whole head
  { "Das Etikett füllt den ganzen Druckkopf, hier gibt es nichts zu verschieben.",
    "The label fills the whole print head, so there is nothing to move here.",
    "L'étiquette occupe toute la tête d'impression, il n'y a rien à décaler ici." },  // STR_W_P_CAL_FILLS
  // The label editor in the browser: its tab, the template card, the preview card
  { "Etiketten",
    "Labels",
    "Étiquettes" },  // STR_W_NAV_LABEL
  { "Vorlage",
    "Template",
    "Modèle" },  // STR_W_L_TEMPLATE
  { "Anordnung",
    "Arrangement",
    "Disposition" },  // STR_W_L_ARRANGE
  { "Standard",
    "Standard",
    "Standard" },  // STR_W_L_P_STANDARD
  { "Kompakt",
    "Compact",
    "Compact" },  // STR_W_L_P_COMPACT
  { "QR groß",
    "Large QR",
    "Grand QR" },  // STR_W_L_P_BIG_QR
  { "Standard: Hersteller groß oben. Kompakt: Hersteller klein bei den Angaben, der QR-Code wird größer. QR groß: der Code über die ganze Höhe, der Text daneben. Material groß: das Material über ein Viertel der Höhe, der Code klein. Nur Text: kein Code, die Angaben groß, wo Platz ist in zwei Spalten. Nummer groß: die Spulennummer so groß, wie sie passt, der Rest darunter. Nummer rechts: dasselbe mit dem Rest links daneben in voller Höhe.",
    "Standard: the vendor large on top. Compact: the vendor small among the details, the QR code grows. Large QR: the code across the full height, the text beside it. Large material: the material across a quarter of the height, the code small. Text only: no code, the details large, in two columns where they fit. Large number: the spool number as large as it fits, the rest under it. Number right: the same with the rest to its left, at full height.",
    "Standard : le fabricant en grand en haut. Compact : le fabricant en petit parmi les infos, le code QR grandit. Grand QR : le code sur toute la hauteur, le texte à côté. Matière en grand : la matière sur un quart de la hauteur, le code en petit. Texte seul : sans code, les infos en grand, sur deux colonnes si elles tiennent. Grand numéro : le numéro de bobine aussi grand que possible, le reste en dessous. Numéro à droite : idem, le reste à gauche sur toute la hauteur." },  // STR_W_L_ARRANGE_HINT
  { "Felder",
    "Fields",
    "Champs" },  // STR_W_L_FIELDS
  { "Name",
    "Name",
    "Nom" },  // STR_W_L_F_NAME
  { "Datum",
    "Date",
    "Date" },  // STR_W_L_F_DATE
  { "QR-Code",
    "QR code",
    "Code QR" },  // STR_W_L_F_QR
  { "Projektname",
    "Project name",
    "Nom du projet" },  // STR_W_L_F_BRAND
  { "Optionen",
    "Options",
    "Options" },  // STR_W_L_OPTIONS
  { "Material ohne schwarzen Balken",
    "Material without the black band",
    "Matériau sans bandeau noir" },  // STR_W_L_O_PLAIN
  { "Immer das Anlagedatum",
    "Always the date added",
    "Toujours la date d'ajout" },  // STR_W_L_O_ADDED
  { "Sonst steht als Datum die erste Nutzung, wo der Server sie kennt, und sonst der Tag, an dem die Spule angelegt wurde.",
    "Otherwise the date is the first use where the server records it, else the day the spool was added.",
    "Sinon, la date est la première utilisation si le serveur la connaît, sinon le jour d'ajout de la bobine." },  // STR_W_L_DATE_HINT
  { "Spule",
    "Spool",
    "Bobine" },  // STR_W_L_SPOOL
  { "Beispieldaten: Seit dem Start hat die Waage noch keine Spule erkannt. Danach zeigt die Vorschau die zuletzt gescannte.",
    "Sample data: the scale has not recognised a spool since it started. After that the preview shows the last one scanned.",
    "Données d'exemple : la balance n'a reconnu aucune bobine depuis son démarrage. Ensuite, l'aperçu montre la dernière scannée." },  // STR_W_L_SAMPLE
  { "Noch kein Drucker eingerichtet. Gerät, Modell und Etikett stehen unter",
    "No printer set up yet. Device, model and label stock are under",
    "Aucune imprimante configurée. Appareil, modèle et étiquette se règlent sous" },  // STR_W_L_NO_PRINTER
  { "Etikett drucken",
    "Print label",
    "Imprimer l'étiquette" },  // STR_W_L_PRINT
  { "Druckt die Spule aus der Vorschau mit dieser Vorlage. Das Ergebnis erscheint auch auf der Waage.",
    "Prints the spool in the preview with this template. The result also shows on the scale.",
    "Imprime la bobine de l'aperçu avec ce modèle. Le résultat s'affiche aussi sur la balance." },  // STR_W_L_PRINT_HINT
  { "Letzter Etikettendruck",
    "Last label print",
    "Dernière étiquette imprimée" },  // STR_W_L_LAST_PRINT
  { "Vorschau nicht möglich: Druckermodell und Etikett prüfen.",
    "No preview: check the printer model and label stock.",
    "Aperçu impossible : vérifiez le modèle d'imprimante et l'étiquette." },  // STR_W_L_PREVIEW_FAIL
  { "(nicht mehr auf der Waage)",
    "(no longer on the scale)",
    "(plus sur la balance)" },  // STR_W_L_OFF_PAD
  { "FilaMan hat das Etikett nicht gezeichnet.",
    "FilaMan did not draw the label.",
    "FilaMan n'a pas généré l'étiquette." },  // STR_PRN_ERR_SERVER_LABEL
  { "Waagen-Layout",
    "Scale layout",
    "Modèle balance" },  // STR_PRN_OWN_LAYOUT
  { "Quelle",
    "Source",
    "Source" },  // STR_W_L_SOURCE
  { "Waage",
    "Scale",
    "Balance" },  // STR_W_L_SRC_SCALE
  { "Vorlagen aus dem Etiketten-Designer von FilaMan. Wählbar sind die in der Größe der eingelegten Rolle.",
    "Presets from FilaMan's label designer. The ones the size of the loaded roll can be chosen.",
    "Modèles du concepteur d'étiquettes de FilaMan. Seuls ceux à la taille du rouleau chargé peuvent être choisis." },  // STR_W_L_SRC_HINT
  { "Vorlagen werden geladen ...",
    "Loading presets ...",
    "Chargement des modèles ..." },  // STR_W_L_SRC_LOADING
  { "FilaMan hat die Vorlagen nicht geliefert, gleich ein neuer Versuch.",
    "FilaMan did not send the presets, trying again shortly.",
    "FilaMan n'a pas envoyé les modèles, nouvel essai sous peu." },  // STR_W_L_SRC_FAILED
  { "Dieses Etikett zeichnet FilaMan. Anordnung und Felder stehen im Etiketten-Designer von FilaMan.",
    "FilaMan draws this label. Arrangement and fields are set in FilaMan's label designer.",
    "FilaMan génère cette étiquette. Disposition et champs se règlent dans le concepteur d'étiquettes de FilaMan." },  // STR_W_L_SRC_SERVER
  { "Etikett wird von FilaMan geladen ...",
    "Loading the label from FilaMan ...",
    "Chargement de l'étiquette depuis FilaMan ..." },  // STR_W_L_PREVIEW_LOADING
  { "Für die Vorschau eine Spule auf die Waage legen.",
    "Put a spool on the scale for the preview.",
    "Posez une bobine sur la balance pour l'aperçu." },  // STR_W_L_SRC_NO_SPOOL

  // Auto-tare while the pad is empty
  { "Auto-Tara (leere Waage)", "Auto-tare (empty pad)", "Auto-tare (plateau vide)" },  // STR_BTN_AUTO_TARE
  { "Korrigiert langsames Wegdriften des Nullpunkts, solange die Waage leer ist.\n\nLiegt das Gewicht 3 Sekunden lang ruhig zwischen 0,5 und 5 g (positiv oder negativ), wird dieser Wert als neuer Nullpunkt gespeichert. Sobald ein Tag erkannt wird oder eine Spule aufliegt, passiert nichts. Mehr als 5 g werden nie ausgeglichen, und zwischen zwei Korrekturen vergeht mindestens eine Minute.\n\nDie TARE-Taste funktioniert weiterhin wie gewohnt.",
    "Corrects slow drift of the zero point while the pad is empty.\n\nIf the weight sits steady between 0.5 and 5 g (positive or negative) for 3 seconds, that value is stored as the new zero. Nothing happens while a tag is detected or a spool is on the pad. More than 5 g is never corrected, and at least a minute passes between two corrections.\n\nThe TARE button still works as before.",
    "Corrige la dérive lente du zéro tant que le plateau est vide.\n\nSi le poids reste stable entre 0,5 et 5 g (positif ou négatif) pendant 3 secondes, cette valeur devient le nouveau zéro. Rien ne se passe tant qu'un tag est détecté ou qu'une bobine est posée. Plus de 5 g n'est jamais corrigé, et il s'écoule au moins une minute entre deux corrections.\n\nLe bouton TARE fonctionne toujours comme avant." },  // STR_BTN_AUTO_TARE_INFO
  // The mark on the TARE button while auto-tare is on
  { "A", "A", "A" },  // STR_TARE_AUTO_MARK
  // The bag weight at 0: the menu row says so, and the weight popup leaves
  // out its bag switch
  { "Aus - kein Beutel", "Off - no bag", "Sans sachet" },  // STR_BAG_OFF_SUB
  // The empty spool weight the netto subtracts, shown in the live zone
  // without a bag
  { "Spule", "Spool", "Bobine" },  // STR_LBL_SPOOL_TARE_CAP
  // Behind the help circle on the bag screen: what the value does to the
  // main screen and the weight popup, and that crossing 0 needs a restart
  { "Für Spulen, die im Vakuumbeutel auf der Waage liegen. Der Wert ist das Gewicht des leeren Beutels samt Silikagelpack und wird von jeder Messung abgezogen.\n\nMit Beutel (Wert über 0 g): Der Hauptschirm zeigt vier Zeilen: Waage minus Spule, Diff, Gesamt und das Gewicht ohne Beutel mit eigener Diff. Beim Übertragen fragt die Waage, ob die Spule mit oder ohne Beutel aufliegt.\n\nOhne Beutel (0 g): Der Hauptschirm zeigt Waage minus Spule, Diff, Gesamt und das Spulengewicht, größer und mit mehr Platz. Übertragen geht mit einem Knopf, ohne Rückfrage.\n\nAb Werk steht hier 0 g. Ein neuer Wert wirkt sofort, auch der Wechsel zwischen 0 g und einem Wert: Der Hauptschirm stellt dann seine Zeilen um.",
    "For spools that sit on the scale in a vacuum bag. The value is the weight of the empty bag with its silica gel pack, and it is subtracted from every reading.\n\nWith a bag (value above 0 g): the main screen shows four lines: scale minus spool, diff, total and the weight without the bag with a diff of its own. When sending the weight, the scale asks whether the spool is on the pad with or without its bag.\n\nWithout a bag (0 g): the main screen shows scale minus spool, diff, total and the spool weight, larger and with more room. Sending takes one button, no question asked.\n\nThe factory setting is 0 g. A new value takes effect at once, the change between 0 g and a value too: the main screen then rearranges its lines.",
    "Pour les bobines pesées dans un sachet sous vide. La valeur est le poids du sachet vide avec son gel de silice, soustrait de chaque mesure.\n\nAvec sachet (plus de 0 g) : l'écran principal affiche quatre lignes : balance moins bobine, écart, total et le poids sans sachet avec son propre écart. À l'envoi du poids, la balance demande si la bobine est posée avec ou sans sachet.\n\nSans sachet (0 g) : l'écran principal affiche balance moins bobine, écart, total et le poids de la bobine, en plus grand. L'envoi se fait d'un seul bouton, sans question.\n\nRéglage d'usine : 0 g. Une nouvelle valeur agit aussitôt, le passage entre 0 g et une valeur aussi : l'écran principal réorganise alors ses lignes." },  // STR_BAG_HELP_TEXT
  { "In %s anzeigen",
    "Show in %s",
    "Afficher dans %s" },  // STR_W_C_EMBED
  { "Mit dem Plugin „SpoolmanScale“ erscheint diese Weboberfläche in der Navigation von FilaMan und folgt dessen Hell- oder Dunkel-Modus.",
    "With the “SpoolmanScale” plugin, this web interface appears in FilaMan's navigation and follows its light or dark mode.",
    "Avec le plugin « SpoolmanScale », cette interface web apparaît dans la navigation de FilaMan et suit son mode clair ou sombre." },  // STR_W_EMBED_FM_INTRO
  { "Plugin herunterladen",
    "Download the plugin",
    "Télécharger le plugin" },  // STR_W_EMBED_FM_DOWNLOAD
  { "In FilaMan unter <b>Admin-Bereich › Plugins</b> hochladen",
    "Upload it in FilaMan under <b>Admin Panel › Plugins</b>",
    "Le téléverser dans FilaMan sous <b>Espace admin › Plugins</b>" },  // STR_W_EMBED_FM_UPLOAD
  { "%s im Browser mit genau dieser Adresse öffnen",
    "Open %s in the browser with exactly this address",
    "Ouvrez %s dans le navigateur avec exactement cette adresse" },  // STR_W_EMBED_OPEN_AS
  { "BamBuddy zeigt diese Weboberfläche ohne Plugin in seiner Seitenleiste und gibt seinen Hell- oder Dunkel-Modus weiter.",
    "BamBuddy shows this web interface in its sidebar without a plugin and passes on its light or dark mode.",
    "BamBuddy affiche cette interface web dans sa barre latérale, sans plugin, et lui transmet son mode clair ou sombre." },  // STR_W_EMBED_BB_INTRO
  { "In BamBuddy unter <b>Einstellungen › Allgemein › Seitenleiste</b> einen Link anlegen",
    "In BamBuddy, add a link under <b>Settings › General › Sidebar</b>",
    "Dans BamBuddy, ajoutez un lien sous <b>Paramètres › Général › Barre latérale</b>" },  // STR_W_EMBED_BB_STEP1
  { "Als URL die Adresse der Waage eintragen, „In neuem Tab öffnen“ aus lassen",
    "Enter the scale's address as the URL and leave “Open in new tab” off",
    "Saisissez l'adresse de la balance comme URL et laissez « Ouvrir dans un nouvel onglet » désactivé" },  // STR_W_EMBED_BB_STEP2
  { "Der Name bleibt gültig, wenn der Router der Waage eine neue IP gibt, manche Android-Geräte lösen ihn aber nicht auf. Die IP geht überall, dann im Router fest vergeben.",
    "The name keeps working when the router gives the scale a new IP, but some Android devices do not resolve it. The IP works everywhere; then give it a fixed lease in the router.",
    "Le nom reste valable si le routeur attribue une nouvelle IP à la balance, mais certains appareils Android ne le résolvent pas. L'IP fonctionne partout : réservez-la alors dans le routeur." },  // STR_W_EMBED_BB_IP
  { "Im Router eine feste IP für die Waage vergeben, sonst führt der Link nach einer neuen IP ins Leere.",
    "Give the scale a fixed IP in the router, otherwise the link leads nowhere once it gets a new one.",
    "Attribuez une IP fixe à la balance dans le routeur, sinon le lien ne mène nulle part après un changement d'IP." },  // STR_W_EMBED_BB_FIXIP
  { "Unter einer anderen Adresse (Name statt IP, Proxy) zeigt der Browser die Waage dort nicht an.",
    "Under any other address (a name instead of the IP, a proxy) the browser does not show the scale there.",
    "Sous une autre adresse (un nom au lieu de l'IP, un proxy), le navigateur n'y affiche pas la balance." },  // STR_W_EMBED_NOTE
  { "Oben steht eine https-Adresse. Eine https-Seite darf die Waage, die nur http spricht, nicht einbetten. Zum Einbetten das Backend oben mit http eintragen und so öffnen.",
    "The address above is https. An https page may not embed the scale, which only speaks http. To embed it, enter the backend above with http and open it that way.",
    "L'adresse ci-dessus est en https. Une page https ne peut pas intégrer la balance, qui ne parle que http. Pour l'intégrer, saisissez le backend ci-dessus en http et ouvrez-le ainsi." },  // STR_W_EMBED_HTTPS
  { "Öffnen",
    "Open",
    "Ouvrir" },  // STR_W_OPEN
  { "Kopieren fehlgeschlagen",
    "Copy failed",
    "Copie impossible" },  // STR_W_COPY_FAILED
  { "Spoolman hinter BamBuddy ist von der Waage aus nicht erreichbar:\n%s",
    "Spoolman behind BamBuddy cannot be reached from the scale:\n%s",
    "Spoolman derrière BamBuddy est injoignable depuis la balance :\n%s" },  // STR_DBPICK_SM_UNREACHABLE
  { "DD.MM.YYYY",
    "DD.MM.YYYY",
    "DD.MM.YYYY" },  // STR_DATE_FMT_DMY
  { "YYYY-MM-DD",
    "YYYY-MM-DD",
    "YYYY-MM-DD" },  // STR_DATE_FMT_ISO
  { "MM/DD/YYYY",
    "MM/DD/YYYY",
    "MM/DD/YYYY" },  // STR_DATE_FMT_US
  { "passt gedreht", "fits rotated", "compatible après rotation" },  // STR_W_L_SRC_ROTATED
  // Releasing the tags after a spool is archived
  { "Tag freigeben?\nAlle Tags werden von der Spule getrennt.",
    "Release the tag?\nAll tags of this spool are unlinked.",
    "Libérer le tag ?\nTous les tags sont dissociés." },  // STR_FREE_TAG_ASK
  { "Der aufliegende Tag wird gelöscht.",
    "The tag on the reader is erased.",
    "Le tag posé est effacé." },  // STR_FREE_TAG_ERASE_LINE
  { "Freigeben", "Release", "Libérer" },  // STR_BTN_FREE_TAG
  // Label editor: more arrangements, upright labels, a line budget
  { "Material groß", "Large material",
    "Matière en grand" },  // STR_W_L_P_MATERIAL_BIG
  { "Nur Text", "Text only",
    "Texte seul" },  // STR_W_L_P_TEXT_ONLY
  { "Ausrichtung", "Orientation",
    "Orientation" },  // STR_W_L_ORIENT
  { "Quer", "Landscape",
    "Paysage" },  // STR_W_L_FLAT
  { "Hochkant", "Portrait",
    "Portrait" },  // STR_W_L_UPRIGHT
  { "Zeilen: %d von %d", "Lines: %d of %d",
    "Lignes : %d sur %d" },  // STR_W_L_CAP
  { "Mehr Zeilen passen auf dieses Etikett nicht.", "No more lines fit on this label.",
    "Aucune ligne de plus ne tient sur cette étiquette." },  // STR_W_L_CAP_FULL
  { "Die letzten Zeilen passen nicht und fallen weg.", "The last lines do not fit and are left off.",
    "Les dernières lignes ne tiennent pas et sont omises." },  // STR_W_L_CAP_OVER
  // Label editor: more fields, an own line
  { "Leer", "Empty",
    "Vide" },  // STR_LBL_L_EMPTY
  { "Netto", "Net",
    "Net" },  // STR_LBL_L_NET
  { "Düse", "Nozzle",
    "Buse" },  // STR_LBL_L_NOZZLE
  { "Düse/Bett", "Nozzle/bed",
    "Buse/plat." },  // STR_LBL_L_TEMPS
  { "Lager", "Stored",
    "Lieu" },  // STR_LBL_L_STORED
  { "Getrocknet", "Dried",
    "Séchée" },  // STR_LBL_L_DRIED
  { "Leergewicht", "Empty weight",
    "Poids à vide" },  // STR_W_L_F_SPOOL_W
  { "Nettogewicht", "Net weight",
    "Poids net" },  // STR_W_L_F_NET_W
  { "Temperaturen", "Temperatures",
    "Températures" },  // STR_W_L_F_TEMPS
  { "Lagerort", "Location",
    "Emplacement" },  // STR_W_L_F_LOCATION
  { "Trocknungsdatum", "Drying date",
    "Date de séchage" },  // STR_W_L_F_DRIED
  { "Eigene Zeile", "Own line",
    "Ligne libre" },  // STR_W_L_F_TEXT
  { "Eigene Zeile: höchstens 40 Zeichen.", "Own line: 40 characters at most.",
    "Ligne libre : 40 caractères au plus." },  // STR_W_L_TEXT_HINT
  { "Lagerort und Trocknungsdatum ändern sich, das Etikett nicht. Temperaturen kennt nicht jedes Backend.", "Location and drying date change, the label does not. Not every backend knows temperatures.",
    "L'emplacement et la date de séchage changent, l'étiquette non. Tous les backends ne connaissent pas les températures." },  // STR_W_L_CHANGE_HINT
  // Label editor: the filament's label
  { "Etikett für", "Label for",
    "Étiquette pour" },  // STR_W_L_KIND
  { "Spule", "Spool",
    "Bobine" },  // STR_W_L_KIND_SPOOL
  { "Filament", "Filament",
    "Filament" },  // STR_W_L_KIND_FILAMENT
  { "Am Gerät wählst du die Art im Druckfenster, ohne Druckfenster kommt das der Spule.", "On the scale the print sheet picks the kind; without the sheet the spool's prints.",
    "Sur la balance, la fenêtre d'impression choisit le type ; sans elle, c'est celle de la bobine." },  // STR_W_L_KIND_HINT
  { "Dieses Backend hat keine Filamentseite: das Filament-Etikett kommt ohne Code.", "This backend has no filament page: the filament label prints without a code.",
    "Ce backend n'a pas de page filament : l'étiquette du filament s'imprime sans code." },  // STR_W_L_FIL_NO_PAGE
  // The print sheet on the scale
  { "Drucken", "Print",
    "Imprimer" },  // STR_PS_PRINT
  { "Vor dem Druck zeigen", "Show before printing",
    "Aperçu d'abord" },  // STR_PS_ASK
  { "Vorschau und Einstellungen", "Preview and settings",
    "Aperçu et réglages" },  // STR_PS_ASK_SUB
  { "Layout aus FilaMan", "Layout from FilaMan",
    "Mise en page FilaMan" },  // STR_PS_SERVER
  { "Im Browser unter Etiketten", "In the browser, under Labels",
    "Navigateur, Étiquettes" },  // STR_PS_SERVER_SUB
  { "Felder, eigene Zeile und FilaMan-Vorlagen stellst du im Browser ein:", "Fields, the own line and FilaMan presets are set in the browser:",
    "Champs, ligne libre et modèles FilaMan : dans le navigateur" },  // STR_PS_MORE_WEB
  // A fact on a printed label, caption and value on one line
  { "%s: %s", "%s: %s", "%s : %s" },  // STR_LBL_FACT_FMT
  // Label editor: the drying, and the switches that print nothing
  { "Trocknen",              "Dry",                  "Séchage" },  // STR_LBL_L_DRYING
  { "Trocknen (°C, h)",      "Drying (°C, h)",       "Séchage (°C, h)" },  // STR_W_L_F_DRYING
  { "bei dieser Spule leer", "empty for this spool", "vide pour cette bobine" },  // STR_W_L_GAP_SPOOL
  { "%s führt es nicht",     "%s does not keep it",  "%s ne le gère pas" },  // STR_W_L_GAP_BACKEND
  // Printer page: how a model prints, and the recommended printers
  { "Druckt per Thermodirekt, ohne Farbband.", "Prints direct thermal, without a ribbon.",
    "Impression thermique directe, sans ruban." },  // STR_W_P_METHOD_DIRECT
  { "Druckt per Thermotransfer mit Farbband: Wärme färbt das Etikett nicht.", "Prints by thermal transfer with a ribbon: heat does not colour the label.",
    "Impression par transfert thermique à ruban : la chaleur ne colore pas l'étiquette." },  // STR_W_P_METHOD_RIBBON
  { "Empfohlene Drucker", "Recommended printers",
    "Imprimantes recommandées" },  // STR_W_P_SHOP_TITLE
  { "Welche Drucker wir selbst testen und welche Etiketten dazu passen.", "The printers we test ourselves and the labels that go with them.",
    "Les imprimantes que nous testons nous-mêmes et les étiquettes qui leur conviennent." },  // STR_W_P_SHOP_HINT
  // Bluetooth screen: the way to the recommended printers
  { "Noch kein Drucker?", "No printer yet?",
    "Pas encore d'imprimante ?" },  // STR_BT_REC_NONE
  { "Welche passen: QR-Code zum Handbuch", "Which ones fit: QR code to the manual",
    "Lesquelles conviennent : QR code du manuel" },  // STR_BT_REC_NONE_SUB
  { "Empfohlene Drucker", "Recommended printers",
    "Imprimantes recommandées" },  // STR_BT_REC_OTHER
  { "Von uns getestet: QR-Code zum Handbuch", "Tested by us: QR code to the manual",
    "Testées par nous : QR code du manuel" },  // STR_BT_REC_OTHER_SUB
  { "Etiketten nachkaufen", "Buy more labels",
    "Racheter des étiquettes" },  // STR_BT_REC_LABELS
  { "Etiketten und Farbband", "Labels and ribbon",
    "Étiquettes et ruban" },  // STR_BT_REC_RIBBON
  { "Passende Rollen: QR-Code zum Handbuch", "Rolls that fit: QR code to the manual",
    "Rouleaux adaptés : QR code du manuel" },  // STR_BT_REC_SUPPLY_SUB
  // Printer page: the box worded for the printer at hand
  { "Zwei Drucker testen wir selbst mit jeder Version: Phomemo M220 und NIIMBOT M2. Welcher zu dir passt, zeigt der Vergleich im Handbuch.", "We test two printers ourselves with every release: the Phomemo M220 and the NIIMBOT M2. The comparison in the manual shows which one suits you.",
    "Nous testons nous-mêmes deux imprimantes à chaque version : la Phomemo M220 et la NIIMBOT M2. La comparaison dans le manuel montre laquelle vous convient." },  // STR_W_P_REC_NONE_TEXT
  { "Drucker vergleichen", "Compare printers",
    "Comparer les imprimantes" },  // STR_W_P_REC_NONE_BTN
  { "Neue Etikettenfunktionen bauen und testen wir zuerst auf M220 und M2. Was sie unterscheidet, steht im Handbuch.", "We build and test new label features on the M220 and the M2 first. What sets them apart is in the manual.",
    "Nous développons et testons les nouvelles fonctions d'étiquette d'abord sur la M220 et la M2. Ce qui les distingue est dans le manuel." },  // STR_W_P_REC_OTHER_TEXT
  { "Zum Vergleich", "See the comparison",
    "Voir la comparaison" },  // STR_W_P_REC_OTHER_BTN
  { "Passende Rollen für deinen M220, in 40 x 30 und 50 x 30 mm.", "Rolls that fit your M220, in 40 x 30 and 50 x 30 mm.",
    "Rouleaux adaptés à votre M220, en 40 x 30 et 50 x 30 mm." },  // STR_W_P_REC_M220_TEXT
  { "Zu den Etiketten", "To the labels",
    "Voir les étiquettes" },  // STR_W_P_REC_LABELS_BTN
  { "Passende Rollen und Farbband für deinen M2.", "Rolls and ribbon that fit your M2.",
    "Rouleaux et ruban adaptés à votre M2." },  // STR_W_P_REC_M2_TEXT
  { "Zu Etiketten und Farbband", "To labels and ribbon",
    "Voir étiquettes et ruban" },  // STR_W_P_REC_RIBBON_BTN
  { "Anderer Tag auf dem Leser - nicht gelöscht", "A different tag is on the reader - not erased",
    "Autre tag sur le lecteur - rien effacé" },  // STR_TW_ERR_OTHER_TAG
  { "Empfohlen", "Recommended",
    "Recommandée" },  // STR_PRN_TAG_RECOMMENDED
  { "experimentell", "experimental",
    "expérimentale" },  // STR_PRN_TAG_EXPERIMENTAL
  { "Auch in Extra-Feld", "Also in extra field",
    "Aussi dans un champ" },  // STR_TAG_COMP
  { "Nicht jedes Tool kennt die nativen Tags von Spoolman. Hier schreibt die Waage beim Verknüpfen zusätzlich in ein Extra-Feld und legt es an, falls es fehlt.\n\nextra.tag: die UUID einer Bambu-Spule, für OpenSpoolman. Andere Tags betrifft das nicht.\nextra.nfc_id: die UUID einer Bambu-Spule, bei anderen Tags die Chip-UID.\n\nBeim Auflegen füllt die Waage nur ein leeres Feld. Geleert wird es erst, wenn alle Tags der Spule gelöst werden oder der Tag, dessen UID darin steht.",
    "Not every tool knows Spoolman's native tags. With this, the scale also writes into an extra field when linking, and creates the field if it is missing.\n\nextra.tag: the UUID of a Bambu spool, for OpenSpoolman. Other tags are not affected.\nextra.nfc_id: the UUID of a Bambu spool, the chip UID for other tags.\n\nWhen a spool is placed, the scale only fills an empty field. It is cleared only when all of the spool's tags are unlinked, or the tag whose UID it holds.",
    "Certains outils ignorent les tags natifs de Spoolman. La balance écrit alors aussi dans un champ supplémentaire lors d'une liaison et le crée s'il manque.\n\nextra.tag : l'UUID d'une bobine Bambu, pour OpenSpoolman. Rien pour les autres tags.\nextra.nfc_id : l'UUID d'une bobine Bambu, sinon l'UID de la puce.\n\nUne bobine posée ne remplit qu'un champ vide. Il n'est vidé que si tous ses tags sont dissociés, ou le tag dont il contient l'UID." },  // STR_TAG_COMP_INFO
  { "Aus",                          "Off",                          "Désactivé" },  // STR_TAG_COMP_OFF
  { "Nur die nativen Tags", "Native tags only",
    "Tags natifs uniquement" },  // STR_TAG_COMP_OFF_SUB
  { "extra.tag",                    "extra.tag",                    "extra.tag" },  // STR_TAG_COMP_TAG
  { "Bambu-UUID, für OpenSpoolman", "Bambu UUID, for OpenSpoolman",
    "UUID Bambu, pour OpenSpoolman" },  // STR_TAG_COMP_TAG_SUB
  { "extra.nfc_id",                 "extra.nfc_id",                 "extra.nfc_id" },  // STR_TAG_COMP_NFCID
  { "Bambu-UUID oder Chip-UID", "Bambu UUID or chip UID",
    "UUID Bambu ou UID de puce" },  // STR_TAG_COMP_NFCID_SUB
  // Printer page: only BLE printers, and the way to what a printer needs
  { "Die Waage spricht nur Bluetooth Low Energy. Drucker mit klassischem Bluetooth, etwa Brother P-touch, kann sie nicht erreichen.",
    "The scale speaks Bluetooth Low Energy only. Printers on Classic Bluetooth, such as Brother P-touch, are out of its reach.",
    "La balance ne parle que le Bluetooth Low Energy. Les imprimantes en Bluetooth classique, comme les Brother P-touch, lui restent inaccessibles." },  // STR_W_P_BLE_ONLY
  { "Was ein Drucker können muss", "What a printer needs",
    "Ce qu'une imprimante doit savoir faire" },  // STR_W_P_NEEDS_LINK
  { "Neustart nötig", "Restart needed",
    "Redémarrage requis" },  // STR_W_P_RESTART_NEEDED
  { "Drucker einschalten, dann suchen.", "Switch the printer on, then scan.",
    "Allumez l'imprimante, puis lancez la recherche." },  // STR_W_P_EMPTY_HINT
  { "Wähle deinen Drucker aus der Liste unten.", "Pick yours from the list below.",
    "Choisissez la vôtre dans la liste ci-dessous." },  // STR_W_P_PICK_HINT
  { "Drucker wechseln", "Change printer",
    "Changer d'imprimante" },  // STR_W_P_CHANGE
  { "Farbband", "ribbon",
    "ruban" },  // STR_W_P_SPEC_RIBBON
  // ── The card for a spool the inventory does not know ──
  { "Bei unbekannter Spule fragen",
    "Ask about unknown spools",
    "Demander si bobine inconnue" },  // STR_UNK_ASK
  { "Beim Auflegen",
    "When one is put down",
    "À la pose" },  // STR_UNK_ASK_SUB
  { "An: Legst du eine Spule auf, die das Inventar noch nicht kennt, schlägt die Waage den nächsten Schritt vor - eine passende Spule ohne Tag verknüpfen oder eine neue aus dem Tag anlegen. \"Nur wiegen\" schließt die Frage, bis die Spule wieder heruntergenommen wird.\n\nAus: Es wechseln nur die beiden Knöpfe auf dem Hauptscreen, wie bisher.",
    "On: when you put down a spool the inventory does not know yet, the scale suggests the next step - link a matching spool without a tag, or create a new one from the tag. \"Just weigh\" closes the question until the spool is taken off again.\n\nOff: only the two buttons on the main screen change, as before.",
    "Activé : quand vous posez une bobine que l'inventaire ne connaît pas encore, la balance propose l'étape suivante - lier une bobine correspondante sans tag, ou en créer une nouvelle depuis le tag. « Juste peser » ferme la question jusqu'à ce que la bobine soit retirée.\n\nDésactivé : seuls les deux boutons de l'écran principal changent." },  // STR_UNK_ASK_INFO
  { "Vorschlag: diese Spule ohne Tag",
    "Suggestion: this spool without a tag",
    "Suggestion : cette bobine sans tag" },  // STR_UNK_SUGGEST_ONE
  { "Vorschlag: %d Spulen ohne Tag passen",
    "Suggestion: %d spools without a tag match",
    "Suggestion : %d bobines sans tag conviennent" },  // STR_UNK_SUGGEST_MANY
  { "Vorschlag: neu aus dem Tag",
    "Suggestion: new from the tag",
    "Suggestion : nouvelle depuis le tag" },  // STR_UNK_SUGGEST_NEW
  { "%s im Bestand, passt zur Waage",
    "%s on file, matches the scale",
    "%s en stock, comme la balance" },  // STR_UNK_STORED_HIT
  { "%s im Bestand",
    "%s on file",
    "%s en stock" },  // STR_UNK_STORED
  { "Noch keine Spule davon im Bestand",
    "No spool of it in the inventory yet",
    "Pas encore dans l'inventaire" },  // STR_UNK_NONE_LINE
  { "Neue Spule aus den Daten des Tags",
    "A new spool from the tag's data",
    "Nouvelle bobine selon le tag" },  // STR_UNK_NONE_SUB
  { "+%d weitere",
    "+%d more",
    "+%d autres" },  // STR_UNK_MORE
  { "Alle zeigen",
    "Show all",
    "Tout voir" },  // STR_UNK_BTN_ALL
  { "Andere Wege",
    "Other ways",
    "Autres choix" },  // STR_UNK_BTN_OTHER
  { "Nur wiegen",
    "Just weigh",
    "Juste peser" },  // STR_UNK_BTN_WEIGH
  { "Kopie",
    "Copy",
    "Copie" },  // STR_UNK_TILE_COPY
  { "%.0f g netto",
    "%.0f g net",
    "%.0f g net" },  // STR_UNK_NET
  { "%.0f g auf der Waage",
    "%.0f g on the scale",
    "%.0f g sur la balance" },  // STR_UNK_GROSS
  { "UID %s",
    "UID %s",
    "UID %s" },  // STR_UNK_UID
  { "?",
    "?",
    "?" },  // STR_UNK_NO_COLOR
  // ── What a spool created off the pad starts with ──
  { "%.0f von %d g",
    "%.0f of %d g",
    "%.0f sur %d g" },  // STR_TAGNEW_W_OF
  { "voll: %.0f g",
    "full: %.0f g",
    "pleine : %.0f g" },  // STR_TAGNEW_W_FULL
  { "nicht gewogen, voll: %d g",
    "not weighed, full: %d g",
    "non pesée, pleine : %d g" },  // STR_TAGNEW_W_NOT
  { "Leerspule unbekannt, voll: %d g",
    "empty spool unknown, full: %d g",
    "bobine vide inconnue, pleine : %d g" },  // STR_TAGNEW_W_NO_TARE
  { "zu schwer: %.0f g, voll: %d g",
    "too heavy: %.0f g, full: %d g",
    "trop lourde : %.0f g, pleine : %d g" },  // STR_TAGNEW_W_OVER
  { "zu schwer: %.0f g, Leerspule %d g prüfen",
    "too heavy: %.0f g, check empty spool %d g",
    "trop lourde : %.0f g, vérifier vide %d g" },  // STR_TAGNEW_W_OVER_TARE
  { "%s | leer %.0f g",
    "%s | empty %.0f g",
    "%s | vide %.0f g" },  // STR_COPY_CARD_TARE
  // Printing on the PC through FilaMan
  { "Am PC drucken",
    "Print on the PC",
    "Imprimer sur le PC" },  // STR_PCP_TITLE
  { "Über FilaMan. Dazu muss FilaMan am PC im Browser offen sein.",
    "Through FilaMan. FilaMan has to be open in a browser on the PC.",
    "Via FilaMan, qui doit être ouvert dans un navigateur sur le PC." },  // STR_PCP_SUB
  { "Spulen-Etikett",
    "Spool label",
    "Étiquette bobine" },  // STR_PCP_SPOOL
  { "Filament-Etikett",
    "Filament label",
    "Étiquette filament" },  // STR_PCP_FILAMENT
  { "Wird an FilaMan gesendet ...",
    "Sending to FilaMan ...",
    "Envoi à FilaMan ..." },  // STR_PCP_SENDING
  { "An FilaMan gesendet",
    "Sent to FilaMan",
    "Envoyé à FilaMan" },  // STR_PCP_SENT_TITLE
  { "Das Etikett erscheint im offenen FilaMan-Tab. Dort drucken.",
    "The label shows up in the open FilaMan tab. Print it from there.",
    "L'étiquette s'affiche dans l'onglet FilaMan ouvert. Imprimez-la." },  // STR_PCP_SENT_TEXT
  { "Nicht gesendet",
    "Not sent",
    "Non envoyé" },  // STR_PCP_FAIL_TITLE
  { "Dieses FilaMan nimmt noch keine Druckanfragen an. Nötig ist FilaMan 1.4.3 oder neuer.",
    "This FilaMan does not take print requests yet. It needs FilaMan 1.4.3 or newer.",
    "Ce FilaMan ne gère pas encore l'impression sur PC. Il faut FilaMan 1.4.3 ou plus récent." },  // STR_PCP_NO_ROUTE
  { "Spule per ID",
    "Spool by ID",
    "Bobine par ID" },  // STR_BTN_SPOOL_BY_ID
  { "Die ID steht in Spoolman und auf dem Etikett. Ohne Tag wird das Gewicht nur gespeichert, wenn du \"Gewicht updaten\" tippst.",
    "The ID is shown in Spoolman and on the label. Without a tag the weight is saved only when you tap \"Update Weight\".",
    "L'ID figure dans Spoolman et sur l'étiquette. Sans tag, le poids n'est enregistré que si vous touchez \"Envoyer le poids\"." },  // STR_IDPAD_INFO
  { "Suchen",
    "Search",
    "Chercher" },  // STR_IDPAD_SEARCH
  { "Suche ...",
    "Searching ...",
    "Recherche ..." },  // STR_IDPAD_SEARCHING
  { "Diese Spule",
    "This spool",
    "Cette bobine" },  // STR_IDPAD_THIS_SPOOL
  { "Keine Spule mit ID %d",
    "No spool with ID %d",
    "Aucune bobine ID %d" },  // STR_IDPAD_NOT_FOUND
  { "Ziffern prüfen und erneut suchen.",
    "Check the digits and search again.",
    "Vérifiez les chiffres et recherchez." },  // STR_IDPAD_NOT_FOUND_HINT
  { "Per ID geladen - kein Tag",
    "Loaded by ID - no tag",
    "Chargée par ID - sans tag" },  // STR_ID_SPOOL_STATUS
  { "An: nach dem Wiegen einer bekannten Spule fragt die Waage beim Abheben, in welches AMS-Fach sie geht, und meldet das der AMS-Quelle. Die trägt die Spule in Spoolman bei diesem Fach ein.\n\nDie AMS-Quelle konfiguriert das Fach dabei über MQTT am Drucker mit - Material, Farbe und Temperaturen. Das ist gewollt, aber es wirkt auf den Drucker, nicht nur auf die Datenbank.",
    "On: after a known spool has been weighed, the scale asks on removal which AMS bay it goes into and reports that to the AMS source, which records the spool in Spoolman for that bay.\n\nThe AMS source also configures the bay on the printer over MQTT while doing so - material, colour and temperatures. That is intended, but it acts on the printer, not only on the database.",
    "Activé : après la pesée d'une bobine connue, la balance demande au retrait dans quel bac AMS elle va, et le transmet à la source AMS, qui l'enregistre dans Spoolman pour ce bac.\n\nLa source AMS configure aussi ce bac sur l'imprimante par MQTT : matériau, couleur, températures. C'est voulu, mais cela agit sur l'imprimante, pas seulement sur la base." },  // STR_SMAMS_ASK_INFO
  { "AMS-Quelle", "AMS source", "Source AMS" },  // STR_W_C_AMS_SOURCE
  { "Spoolman kennt keine Drucker. Die AMS-Ansicht braucht deshalb einen zweiten Server, der den Drucker mithört und in dieselbe Spoolman-Datenbank bucht, zum Beispiel OpenSpoolman. Leer lassen schaltet die AMS-Ansicht ab.",
    "Spoolman knows no printers. The AMS view therefore needs a second server that listens to the printer and books into the same Spoolman database, OpenSpoolman for example. Leave it empty to switch the AMS view off.",
    "Spoolman ne connaît aucune imprimante. La vue AMS a donc besoin d'un second serveur qui écoute l'imprimante et enregistre dans la même base Spoolman, par exemple OpenSpoolman. Laissez vide pour désactiver la vue AMS." },  // STR_W_AMS_SOURCE_HINT
  { "Adresse",                    "Address",                   "Adresse" },  // STR_W_AMS_SOURCE_ADDR
  { "Lagerort beim Zuweisen",     "Location on assignment",    "Emplacement AMS" },  // STR_SMAMS_LOC
  { "Zum Beispiel \"X1C AMS 1\"", "For example \"X1C AMS 1\"", "Par exemple « X1C AMS 1 »" },  // STR_SMAMS_LOC_SUB
  { "An: wer eine Spule einem AMS-Fach zuweist, setzt damit auch ihren Lagerort in Spoolman auf die Einheit, etwa \"X1C AMS 1\". So sieht man auch in Spoolman, wo sie steckt.\n\nWird die Spule auf der Fachkarte wieder entnommen, fragt die Waage nach dem neuen Lagerort.",
    "On: assigning a spool to an AMS bay also sets its Spoolman location to the unit, for example \"X1C AMS 1\". That way Spoolman shows where it is too.\n\nWhen the spool is taken out again on the bay card, the scale asks for the new location.",
    "Activé : affecter une bobine à un bac AMS règle aussi son emplacement dans Spoolman sur l'unité, par exemple « X1C AMS 1 ». Spoolman montre ainsi où elle se trouve.\n\nSi la bobine est retirée depuis la fiche du bac, la balance demande le nouvel emplacement." },  // STR_SMAMS_LOC_INFO
  { "Server nimmt keine Zuweisung an", "The server accepts no assignment",
    "Le serveur refuse l'affectation" },  // STR_AMSV_ERR_READONLY
  { "Drucker, Spule oder Fach unbekannt", "Printer, spool or bay unknown",
    "Imprimante, bobine ou bac inconnu" },  // STR_AMSV_ERR_UNKNOWN
  { "Spoolman antwortet dem Server nicht", "Spoolman is not answering the server",
    "Spoolman ne répond pas au serveur" },  // STR_AMSV_ERR_INVENTORY
  { "Drucker nicht verbunden", "Printer not connected",
    "Imprimante hors ligne" },  // STR_AMSV_ERR_OFFLINE
  { "Spule aus dem AMS nehmen?", "Take the spool out of the AMS?",
    "Retirer la bobine de l'AMS ?" },  // STR_AMSD_TAKEOUT_Q
  { "Entnehmen", "Take out",
    "Retirer" },  // STR_AMSD_TAKEOUT_BTN
  { "Erkannt: %s %s", "Found: %s %s",
    "Détecté : %s %s" },  // STR_W_AMS_SOURCE_SEEN
  { "nur lesend, kann nicht zuweisen", "read only, cannot assign",
    "lecture seule, pas d'affectation" },  // STR_W_AMS_SOURCE_RO
  { "Noch nicht erreicht. Die Waage fragt etwa 20 s nach dem Start und beim Öffnen der AMS-Ansicht.", "Not reached yet. The scale asks about 20 s after starting and when the AMS view opens.",
    "Pas encore joint. La balance interroge environ 20 s après le démarrage et à l'ouverture de la vue AMS." },  // STR_W_AMS_SOURCE_UNSEEN
  { "Liest Creality-CFS-Tags (K2 Plus, K2 Pro, K2 Max, Hi): Material, Farbe und Gewicht. Bietet an, einen leeren MIFARE-Tag mit den Daten der Spule zu beschreiben, damit das CFS ihn erkennt. Automatisch: Der Creality-Schlüssel kommt erst an einen Tag, der die Bambu-Schlüssel abgelehnt hat, und ab dem ersten Creality-Tag gilt An. An: Ein neuer 4-Byte-Tag wird zuerst als Creality-Tag versucht, das kostet jeden neuen Bambu-Tag einmal etwa eine Sekunde.",
    "Reads Creality CFS tags (K2 Plus, K2 Pro, K2 Max, Hi): material, colour and weight. Offers to write a blank MIFARE tag with the spool's data so the CFS recognises it. Automatic: the Creality key only goes to a tag that has refused the Bambu keys, and from the first Creality tag on it works as On. On: a new 4 byte tag is tried as a Creality tag first, which costs every new Bambu tag about a second, once.",
    "Lit les tags Creality CFS (K2 Plus, K2 Pro, K2 Max, Hi) : matériau, couleur et poids. Propose d'écrire les données de la bobine sur un tag MIFARE vierge pour que le CFS le reconnaisse. Automatique : la clé Creality n'est envoyée qu'à un tag qui a refusé les clés Bambu, et à partir du premier tag Creality la balance fonctionne comme en mode Activé. Activé : un nouveau tag de 4 octets est d'abord essayé comme tag Creality, ce qui coûte une fois environ une seconde à chaque nouveau tag Bambu." },  // STR_W_CREALITY_HINT
  { "Kein leerer Tag. Er wurde nicht verändert.",
    "Not a blank tag. It was left as it is.",
    "Tag non vierge. Il est resté tel quel." },  // STR_TW_ERR_NOT_BLANK
  { "Als CFS-Tag beschreiben?", "Write as a CFS tag?", "Écrire comme tag CFS ?" },  // STR_TW_CFS_ASK_TITLE
  { "Der leere Tag bekommt die Daten dieser Spule, damit das Creality CFS sie erkennt.",
    "The blank tag gets this spool's data, so the Creality CFS recognises it.",
    "Le tag vierge reçoit les données de la bobine, que le CFS Creality reconnaîtra." },  // STR_TW_CFS_ASK_HINT
  { "Der Tag antwortet nicht. Spule kurz anheben und wieder genauso hinstellen.",
    "The tag does not answer. Lift the spool briefly and put it back the same way.",
    "Le tag ne répond pas. Soulevez un instant la bobine et reposez-la pareil." },  // STR_TW_CFS_REPLACE
  { "CFS-Tag aktualisieren?", "Update the CFS tag?", "Actualiser le tag CFS ?" },  // STR_TW_CFS_UPD_TITLE
  { "In Spoolman stehen andere Daten als auf dem Tag. Er wird mit den aktuellen Daten neu beschrieben.",
    "Spoolman holds different data than the tag. It is written again with the current data.",
    "Spoolman contient d'autres données que le tag. Il est réécrit avec les données actuelles." },  // STR_TW_CFS_UPD_HINT
  { "Creality-Tag überschreiben?", "Overwrite the Creality tag?",
    "Écraser le tag Creality ?" },  // STR_TW_CFS_OVR_TITLE
  { "Der Tag trägt die Daten eines anderen Filaments. Nur überschreiben, wenn die Spule neu bespult wurde.",
    "The tag carries another filament's data. Only overwrite it if the spool has been refilled.",
    "Le tag porte les données d'un autre filament. À n'écraser que si la bobine a été rembobinée." },  // STR_TW_CFS_OVR_HINT
  { "Spool-ID auf den Tag schreiben?", "Write the spool ID to the tag?",
    "Écrire l'ID de bobine sur le tag ?" },  // STR_TW_CFS_SID_TITLE
  { "Der Original-Tag trägt Crealitys Seriennummer statt der Spool-ID. Damit verknüpft CFSync die falsche Spule. Material und Farbe bleiben gleich.",
    "The original tag carries Creality's serial instead of the spool ID, so CFSync links the wrong spool. Material and colour stay the same.",
    "Le tag d'origine porte le numéro de Creality au lieu de l'ID de bobine, CFSync lie donc la mauvaise bobine. Matériau et couleur restent." },  // STR_TW_CFS_SID_HINT
  // Backend page: a second, parked server set
  // %s is the parked set's name, or its address when it has none.
  { "Zweiter Server",
    "Second server",
    "Second serveur" },  // STR_W_C_SERVER_SETS
  { "Die Waage merkt sich zwei Server-Sätze: Adressen und Zugangsdaten aller drei Backends und die AMS-Quelle. Wechseln tauscht sie aus, zum Beispiel zwischen Heimserver und Test-Pi. Welches Backend aktiv ist, bleibt gleich.",
    "The scale keeps two server sets: the addresses and credentials of all three backends and the AMS source. Switching exchanges them, between a home server and a test Pi, say. Which backend is active stays the same.",
    "La balance garde deux jeux de serveurs : adresses et identifiants des trois backends, et la source AMS. Basculer les échange, par exemple entre un serveur maison et un Pi de test. Le backend actif reste le même." },  // STR_W_SETS_HINT
  { "Aktiv",
    "Active",
    "Actif" },  // STR_W_SETS_ACTIVE
  { "Geparkt",
    "Parked",
    "En réserve" },  // STR_W_SETS_PARKED
  { "Wechseln zu: %s",
    "Switch to: %s",
    "Passer à : %s" },  // STR_SETS_SWITCH_TO
  { "Den jetzigen Satz parken? Danach sind alle Adressen leer, bis die des zweiten Servers eingetragen sind.",
    "Park the current set? Every address is empty afterwards, until the second server's are entered.",
    "Mettre le jeu actuel en réserve ? Toutes les adresses restent ensuite vides jusqu'à ce que vous saisissiez celles du second serveur." },  // STR_W_SETS_CREATE_ASK
  { "z. B. Zuhause",
    "e.g. Home",
    "p. ex. Maison" },  // STR_W_SETS_NAME_PH
  { "Für zwei Installationen, etwa Heimserver und Test-Pi: Die Waage merkt sich beide und wechselt mit einem Klick.",
    "For two installations, a home server and a test Pi, say: the scale keeps both and switches with one click.",
    "Pour deux installations, par exemple un serveur maison et un Pi de test : la balance garde les deux et bascule en un clic." },  // STR_W_SETS_OFF_HINT
  { "Bearbeiten",
    "Edit",
    "Modifier" },  // STR_W_SETS_EDIT
  { "Zweiten Server löschen",
    "Remove second server",
    "Supprimer le second serveur" },  // STR_W_SETS_DELETE
  // %s is the parked set's name, or its address when it has none.
  { "Den geparkten Satz %s löschen? Seine Adressen und Zugangsdaten sind dann weg. Der aktive Satz bleibt.",
    "Delete the parked set %s? Its addresses and credentials are gone then. The active set stays.",
    "Supprimer le jeu en réserve %s ? Ses adresses et identifiants sont alors perdus. Le jeu actif reste." },  // STR_W_SETS_DELETE_ASK
  // The colour tile a tap on a swatch opens: what kind of colour it shows,
  // beside its codes. A Bambu tag does not say gradient or dual colour.
  { "Zwei Farben",
    "Two colours",
    "Deux couleurs" },  // STR_COLOR_TILE_TWO
  { "Transluzent",
    "Translucent",
    "Translucide" },  // STR_COLOR_TILE_CLEAR
  // The screenshot card's copy button, its tooltip and what it turns into for
  // two seconds; the hint stands under a picture when the browser refuses.
  { "Bild kopieren",
    "Copy image",
    "Copier l'image" },  // STR_W_SHOT_COPY
  { "Kopiert",
    "Copied",
    "Copiée" },  // STR_W_SHOT_COPIED
  { "Über http lässt der Browser kein Bild kopieren. Rechtsklick aufs Bild, dann \"Bild kopieren\".",
    "Over http the browser does not let a page copy an image. Right-click the picture, then \"Copy image\".",
    "En http, le navigateur ne laisse pas copier une image. Clic droit sur l'image, puis « Copier l'image »." },  // STR_W_SHOT_COPY_HINT
  // The GitHub update screen's headline before anything was searched for.
  { "Noch nicht gesucht",
    "Not checked yet",
    "Pas encore vérifié" },  // STR_GH_OTA_NOT_CHECKED
  // The product name beside the version chip on Info & Support.
  { "SpoolmanScale",
    "SpoolmanScale",
    "SpoolmanScale" },  // STR_INFO_PRODUCT
  // Info & Support: the line under each tile's name.
  { "Projekt unterstützen",
    "Support the project",
    "Soutenir le projet" },  // STR_INFO_SUB_KOFI
  { "Code und Fehler melden",
    "Code and bug reports",
    "Code et signalements" },  // STR_INFO_SUB_GITHUB
  { "Fragen und Austausch",
    "Questions and chat",
    "Questions et échanges" },  // STR_INFO_SUB_DISCORD
  { "Gehäuse zum Drucken",
    "Case to print",
    "Boîtier à imprimer" },  // STR_INFO_SUB_MAKER
  // Under a QR code.
  { "Mit der Handykamera scannen",
    "Scan with your phone camera",
    "Scannez avec votre téléphone" },  // STR_QR_SCAN_HINT
  // The web hand-off: the button that shows the address as a QR code, and its page.
  { "QR-Code",
    "QR code",
    "QR code" },  // STR_WEB_QR_BTN
  { "Mit der Handykamera scannen, Tippen schließt",
    "Scan with your phone camera, tap to close",
    "Scannez avec votre téléphone, touchez pour fermer" },  // STR_WEB_QR_HINT
  // Before the IP address under the name.
  { "oder",
    "or",
    "ou" },  // STR_WEB_OR
  { "Im Browser API-Key und Gerätecode eintragen:",
    "Enter the API key and device code in a browser:",
    "Saisissez clé d'API et code d'appareil dans le navigateur :" },  // STR_WEB_STEP_CREDS
  { "Im Browser den API-Key eintragen:",
    "Enter the API key in a browser:",
    "Saisissez la clé d'API dans le navigateur :" },  // STR_WEB_STEP_CREDS_BB
  { "Dort die Grenzwerte für die Trocknungserinnerung einstellen.",
    "Set the limits for the drying reminder there.",
    "Réglez-y les seuils du rappel de séchage." },  // STR_WEB_DRY_HINT
  // The file the firmware upload expects, under its status.
  { "SpoolmanScale vX.Y.Z.bin",
    "SpoolmanScale vX.Y.Z.bin",
    "SpoolmanScale vX.Y.Z.bin" },  // STR_OTA_FILE_NAME
  // Over the running version, right in the firmware upload's status row.
  { "Installiert", "Installed", "Installée" },  // STR_OTA_INSTALLED_CAP
  // Replaces the file name under the status once an upload failed.
  { "Im Browser erneut versuchen", "Try again in the browser",
    "Réessayez dans le navigateur" },  // STR_OTA_RETRY_HINT
  // The weight button on the main screen, after the automatic weighing has
  // looked at a spool that lay still. 202 px at f16, behind an icon.
  { "%.0f g gesendet",     "%.0f g sent",       "%.0f g envoyés" },  // STR_WB_SENT
  { "%.0f g, unverändert", "%.0f g, unchanged", "%.0f g, inchangé" },  // STR_WB_UNCHANGED
  // Heavier than the backend by this much: nothing sent, a tap asks.
  { "%+.0f g, prüfen", "%+.0f g, check", "%+.0f g, à vérifier" },  // STR_WB_RISE
  // The weight popup (weight_popup.cpp). Its first line when the spool
  // reads heavier than stored; %s is the backend's name. 436 px at f14.
  { "Schwerer als in %s: Beutel drauf? Andere Spule?",
    "Heavier than in %s: bag on it? Another spool?",
    "Plus lourde que dans %s : sachet ? Autre bobine ?" },  // STR_WP_RISE_LINE
  // The large button, f24, 436 px with a tick before it.
  { "%.0f g senden",          "Send %.0f g",        "Envoyer %.0f g" },  // STR_WP_SEND
  { "%.0f g trotzdem senden", "Send %.0f g anyway", "Envoyer %.0f g quand même" },  // STR_WP_SEND_ANYWAY
  // Under it while the bag switch is on: the reading, and what came off it.
  { "%.0f g abzüglich %.0f g Beutel", "%.0f g less %.0f g for the bag",
    "%.0f g moins %.0f g de sachet" },  // STR_WP_BAG_MINUS
  { "Reaktivieren",                   "Reactivate",                     "Réactiver" },  // STR_WP_REACTIVATE
  { "Rest wird %.0f g", "Remaining becomes %.0f g",
    "Le reste passe à %.0f g" },  // STR_WP_REACT_SUB
  // The two switch rows under it: title f16, subtitle f12.
  { "Im Beutel gewogen",          "Weighed in the bag",              "Pesée dans le sachet" },  // STR_WP_BAG_ROW
  { "zieht %.0f g ab",            "takes off %.0f g",                "retire %.0f g" },  // STR_WP_BAG_SUB
  { "mit Beutel wären es %.0f g", "with the bag it would be %.0f g", "avec le sachet : %.0f g" },  // STR_WP_BAG_HINT
  { "Automatisch senden",         "Send automatically",              "Envoi automatique" },  // STR_WP_AUTO_ROW
  { "nach 4 s Ruhe, ohne Beutel", "after 4 s at rest, without bag",
    "après 4 s immobile, sans sachet" },  // STR_WP_AUTO_SUB
  // The bottom row: 120 px for Archive, 150 px each for the other two, f14.
  { "Archivieren", "Archive", "Archiver" },  // STR_WP_ARCHIVE
  { "Optionen",    "Options", "Options" },  // STR_WP_OPTIONS
  // The popup's Options, f16 titles and f12 subtitles.
  { "Als volle Spule übernehmen", "Take as a full spool",
    "Reprendre comme bobine pleine" },  // STR_WP_FULL
  { "Startgewicht wird %.0f g, Rest voll", "Initial weight becomes %.0f g, full",
    "Poids initial %.0f g, bobine pleine" },  // STR_WP_FULL_SUB
  { "Leere Spule wiegen", "Weigh the empty spool",
    "Peser la bobine vide" },  // STR_WP_WEIGH_EMPTY
  { "jetzt auf der Waage: %.0f g", "on the scale now: %.0f g",
    "sur la balance : %.0f g" },  // STR_WP_WEIGH_EMPTY_SUB
  { "Leergewicht eingeben", "Enter the empty weight",
    "Saisir le poids à vide" },  // STR_WP_TYPE_EMPTY
  { "bekannt oder vom Hersteller", "known, or from the maker",
    "connu ou donné par le fabricant" },  // STR_WP_TYPE_EMPTY_SUB
  // Where an empty spool weight goes. Title f16 on 436 px.
  { "%.0f g als Leergewicht speichern für", "Store %.0f g as the empty weight of",
    "Enregistrer %.0f g comme poids à vide pour" },  // STR_SW_SCOPE_TITLE
  { "Nur diese Spule", "This spool only",
    "Cette bobine seulement" },  // STR_SW_ONLY_SPOOL
  { "Alle Spulen dieses Filaments", "Every spool of this filament",
    "Toutes les bobines de ce filament" },  // STR_SW_ALL_FILAMENT
  { "Alle Spulen des Herstellers", "Every spool of this brand",
    "Toutes les bobines de la marque" },  // STR_SW_ALL_VENDOR
  // On the row whose value applies now, f14 right of the title.
  { "gilt: %.0f g", "now: %.0f g", "actuel : %.0f g" },  // STR_SW_CURRENT
  // The first setup frame: n of N right in the header, f14.
  { "%d von %d", "%d of %d", "%d sur %d" },  // STR_SETUP_STEP_OF
  // Under the logo on the language screen, before any language is chosen,
  // so it reads the same in every column. f16 on 456 px.
  { "Welcome / Willkommen / Bienvenue", "Welcome / Willkommen / Bienvenue",
    "Welcome / Willkommen / Bienvenue" },  // STR_WELCOME_TRILINGUAL
  // Above the four step tiles of the welcome screen, f14.
  { "Diese Schritte folgen:", "The steps ahead:", "Les étapes à venir :" },  // STR_WELCOME_STEPS_AHEAD
  // The step tiles, f14 under a number disc, 100 px.
  { "WLAN",       "WiFi",    "Wi-Fi" },  // STR_SETUP_TILE_WIFI
  { "Verwaltung", "Backend", "Gestion" },  // STR_SETUP_TILE_BACKEND
  { "Server",     "Server",  "Serveur" },  // STR_SETUP_TILE_SERVER
  { "Waage",      "Scale",   "Balance" },  // STR_SETUP_TILE_SCALE
  // The welcome screen's two answers, f16: quiet 150 px, main 306 px.
  { "Überspringen", "Skip",     "Passer" },  // STR_SETUP_SKIP
  { "Los geht's",   "Let's go", "C'est parti" },  // STR_SETUP_START
  // WiFi step. The rescan button, quiet, f16 in 150 px.
  { LV_SYMBOL_REFRESH "  Neu suchen", LV_SYMBOL_REFRESH "  Rescan",
    LV_SYMBOL_REFRESH "  Actualiser" },  // STR_WIFI_RESCAN
  // The connect card: its title f16 and the line under it f12, 420 px each.
  { "Verbunden mit %s", "Connected to %s",
    "Connecté à %s" },  // STR_WIFI_CONNECTED_TO
  { "IP %s  |  Signal: %s", "IP %s  |  Signal: %s",
    "IP %s  |  Signal : %s" },  // STR_WIFI_CONN_DETAIL
  { "Keine Verbindung zu %s", "Could not connect to %s",
    "Pas de connexion à %s" },  // STR_WIFI_NO_LINK
  { "Passwort falsch oder Router zu weit weg.", "Wrong password, or the router is too far away.",
    "Mot de passe erroné ou routeur trop loin." },  // STR_WIFI_FAIL_HINT
  // After a failed connect, the main button, f16.
  { "Passwort ändern", "Change password", "Modifier le mot de passe" },  // STR_WIFI_PASS_AGAIN
  // Backend step. The docs button across the bar f16.
  { "Noch keinen Server? Zur Anleitung", "No server yet? See the guide",
    "Pas encore de serveur ? Le guide" },  // STR_SETUP_NO_SERVER
  // Address step: the example under the field, f12 in 200 px, %s the port.
  { "z. B. 192.168.1.20:%s", "e.g. 192.168.1.20:%s", "ex. 192.168.1.20:%s" },  // STR_SP_EXAMPLE
  // The bar: main f16, quiet f16 in 150 px.
  { "Verbinden",  "Connect",    "Connecter" },  // STR_SP_CONNECT
  { "Im Browser", "In browser", "Navigateur" },  // STR_SP_IN_BROWSER
  // The result card: title f16 in 180 px, the line under it f12, wraps.
  { "Verbunden", "Connected",
    "Connecté" },  // STR_SP_CONNECTED
  { "Server gefunden", "Server found",
    "Serveur trouvé" },  // STR_SP_REACHED
  { "Keine Antwort", "No answer",
    "Pas de réponse" },  // STR_SP_NO_ANSWER
  { "Läuft der Server? Stimmt der Port?", "Is the server running? Is the port right?",
    "Serveur lancé ? Port correct ?" },  // STR_SP_NO_ANSWER_HINT
  // WiFi list, above the networks, f12: the ESP32-S3 has no 5 GHz radio.
  { "Nur 2,4-GHz-WLAN", "2.4 GHz WiFi only", "Wi-Fi 2,4 GHz uniquement" },  // STR_WIFI_24_ONLY
  // The quiet answer of a step that can wait, f16 in 150 px.
  { "Später", "Later", "Plus tard" },  // STR_SETUP_LATER
  // The credentials step's title, f18 in 300 px.
  { "Zugangsdaten", "Credentials", "Identifiants" },  // STR_SETUP_CREDS_TITLE
  // Guided calibration. The three step chips, f14.
  { "Leeren",   "Empty", "Vider" },  // STR_CAL_STEP_EMPTY
  { "Auflegen", "Place", "Poser" },  // STR_CAL_STEP_PLACE
  { "Prüfen",   "Check", "Vérifier" },  // STR_CAL_STEP_CHECK
  // Step 1: the instruction f16 in 270 px, the caption over the live weight f12.
  { "Bitte Auflagefläche leeren.", "Please clear the scale.", "Videz le plateau." },  // STR_CAL_EMPTY_PAN
  { "Waage jetzt",                 "Scale now",               "Balance" },  // STR_CAL_SCALE_NOW
  // Step 1, the line over the bar, f12 in 456 px: in the setup where to find
  // the calibration later (settings, scale menu, row), in the settings the
  // factor that stands.
  { "Kein Gewicht zur Hand? Später unter %s > %s > %s.",
    "No weight at hand? Later under %s > %s > %s.",
    "Pas de poids ? Plus tard : %s > %s > %s." },  // STR_CAL_LATER_WHERE
  { "Aktueller Faktor: %.2f", "Current factor: %.2f", "Facteur actuel : %.2f" },  // STR_CAL_CUR_FACTOR
  { "Nullen",                 "Zero",                 "Mettre à zéro" },  // STR_CAL_ZERO_BTN
  // Step 2: f16 in 200 px, wraps to two lines; the hint under it f14.
  { "Bekanntes Gewicht auflegen.", "Place a known weight.", "Posez un poids connu." },  // STR_CAL_PLACE_KNOWN
  { "Optimal ca. 1 kg.",           "Ideally about 1 kg.",   "Idéalement 1 kg." },  // STR_CAL_ABOUT_1KG
  // Step 3: the caption over the live weight f12, the entered weight f14,
  // the new factor f12.
  { "Die Waage zeigt jetzt", "The scale now reads", "La balance affiche" },  // STR_CAL_SHOWS_NOW
  { "Eingegeben: %s g",      "Entered: %s g",       "Saisi : %s g" },  // STR_CAL_ENTERED
  { "Neuer Faktor: %.2f",    "New factor: %.2f",    "Nouveau facteur : %.2f" },  // STR_CAL_NEW_FACTOR
  // Step 3's answers, f16: quiet 150 px, main 290 px.
  { "Nochmal", "Again",       "Refaire" },  // STR_CAL_AGAIN
  { "Passt",   "Looks right", "C'est juste" },  // STR_CAL_LOOKS_RIGHT
  // Scale menu rows, the line under the title f12.
  { "552 g statt 551,8 g", "552 g instead of 551.8 g",
    "552 g au lieu de 551,8 g" },  // STR_WHOLE_GRAM_SUB
  { "Kalibrierung zurücksetzen", "Reset calibration",
    "Réinitialiser l'étalonnage" },  // STR_CAL_RESET_ROW
  { "Faktor und Tara auf Anfang, mit Rückfrage", "Factor and tare back to the start, asks first",
    "Facteur et tare remis à zéro, après confirmation" },  // STR_CAL_RESET_ROW_SUB
  // The setup's closing screen. Title f18 in 300 px.
  { "Fertig eingerichtet", "All set", "Configuration terminée" },  // STR_SETUP_DONE_TITLE
  // Where something left open is found: settings > menu > row, f12.
  { "%s > %s > %s", "%s > %s > %s", "%s > %s > %s" },  // STR_SETUP_DONE_PATH
  // Under a summary row, f12 in 220 px; a row title f16 in 220 px.
  { "Zugangsdaten fehlen noch", "Credentials still missing", "Identifiants manquants" },  // STR_SETUP_DONE_CREDS
  { "Waage nicht kalibriert",   "Scale not calibrated",      "Balance non étalonnée" },  // STR_SETUP_DONE_UNCAL
  // Over the bar, f14 in 456 px.
  { "Spule auflegen und NFC-Tag zum Leser ausrichten.", "Place a spool and turn its NFC tag to the reader.",
    "Posez une bobine, tag NFC face au lecteur." },  // STR_SETUP_DONE_HINT
  { "Los", "Start",
    "C'est parti" },  // STR_SETUP_GO
  { "Waage jetzt: %s", "Scale now: %s",
    "Balance : %s" },  // STR_CAL_LIVE_G
  { "Messwert: %.0f", "Reading: %.0f",
    "Mesure : %.0f" },  // STR_CAL_LIVE_RAW
  { "Ab so vielen Tagen seit der letzten Trocknung wird die Spule gelb.", "After this many days since the last drying the spool turns yellow.",
    "Jaune après ce nombre de jours sans séchage." },  // STR_DRY_PAD_HINT_YELLOW
  { "Ab so vielen Tagen seit der letzten Trocknung wird die Spule rot.", "After this many days since the last drying the spool turns red.",
    "Rouge après ce nombre de jours sans séchage." },  // STR_DRY_PAD_HINT_RED
  { "So lange bleibt eine abgenommene Spule vorgemerkt, 5 bis 600 s.", "How long a lifted spool stays noted, 5 to 600 s.",
    "Durée pendant laquelle une bobine retirée reste notée, 5 à 600 s." },  // STR_AMS_PAD_HINT
  { "Spule per ID verknüpfen", "Link spool by ID",
    "Lier une bobine par ID" },  // STR_ID_PAD_LINK_TITLE
  { "Spule per ID kopieren", "Copy spool by ID",
    "Copier une bobine par ID" },  // STR_ID_PAD_COPY_TITLE
  { "Die ID steht in Spoolman und auf dem Etikett.", "The ID is shown in Spoolman and on the label.",
    "L'ID figure dans Spoolman et sur l'étiquette." },  // STR_ID_PAD_WHERE
  { "Dichte unbekannt, bitte eingeben", "Density unknown, please enter it",
    "Densité inconnue, à saisir" },  // STR_TAGNEW_NEEDS_DENSITY
  { "Eingeben", "Enter",
    "Saisir" },  // STR_TAGNEW_DENSITY_BTN
  { "Dichte des Filaments", "Filament density",
    "Densité du filament" },  // STR_DENSITY_PAD_TITLE
  { "In g/cm3, 0.50 bis 4.00. PLA etwa 1.24, PETG 1.27.", "In g/cm3, 0.50 to 4.00. PLA about 1.24, PETG 1.27.",
    "En g/cm3, 0.50 à 4.00. PLA env. 1.24, PETG 1.27." },  // STR_DENSITY_PAD_HINT
  { "Hinterlegte Dichte für %s: %.2f", "Typical density for %s: %.2f",
    "Densité typique pour %s : %.2f" },  // STR_TAGNEW_DENSITY_TYPICAL
  { "Typisch für %s: %.2f g/cm3. OK übernimmt den Wert, oder einen eigenen eintippen.", "Typical for %s: %.2f g/cm3. OK takes it, or type your own.",
    "Typique pour %s : %.2f g/cm3. OK la reprend, ou saisissez la vôtre." },  // STR_DENSITY_PAD_TYPICAL
  { "Übernehmen", "Use",
    "Utiliser" },  // STR_DENSITY_TAKE
  { "Ändern", "Change",
    "Modifier" },  // STR_DENSITY_CHANGE
  { "Für das schmale Band gibt es ein festes Etikett: Hersteller, Material, Name, auf dem Spulenetikett dazu die Nummer. Deine Vorlage bleibt gespeichert und gilt wieder, sobald ein anderer Drucker gewählt ist.",
    "The narrow tape has a fixed label: maker, material, name, and on a spool label its number. Your template stays saved and applies again once another printer is picked.",
    "Le ruban étroit a une étiquette fixe : fabricant, matière, nom et, sur l'étiquette de bobine, son numéro. Votre modèle reste enregistré et s'applique de nouveau dès qu'une autre imprimante est choisie." },  // STR_W_L_TAPE_FIXED
  { "Der Server nimmt den Zugang nicht an. Bitte die Zugangsdaten prüfen.", "The server does not accept the access. Please check the credentials.",
    "Le serveur n'accepte pas cet accès. Vérifiez les identifiants." },  // STR_REFUSED_ACCESS_TEXT
  { "Konto nicht aktiv", "Account not active",
    "Compte inactif" },  // STR_REFUSED_ACCOUNT
  { "Der Server lässt dieses Konto gerade nicht zu, zum Beispiel weil es abgelaufen ist.", "The server does not allow this account right now, for example because it has expired.",
    "Le serveur n'autorise pas ce compte pour le moment, par exemple s'il a expiré." },  // STR_REFUSED_ACCOUNT_TEXT
  { "Zu viele Anfragen", "Too many requests",
    "Trop de requêtes" },  // STR_REFUSED_BUSY
  { "Der Server bremst die Waage gerade aus. Bitte später noch einmal versuchen.", "The server is holding the scale back right now. Please try again later.",
    "Le serveur limite la balance pour le moment. Réessayez plus tard." },  // STR_REFUSED_BUSY_TEXT
  { "Leergewicht fehlt",
    "Empty weight missing",
    "Poids à vide absent" },  // STR_TARE_MISSING
  { "Der Server speichert das Gewicht erst, wenn das Leergewicht dieser Spule bekannt ist.",
    "The server stores the weight once this spool's empty weight is known.",
    "Le serveur n'enregistre le poids qu'une fois le poids à vide de cette bobine connu." },  // STR_TARE_MISSING_TEXT
  { "Eintragen",
    "Enter it",
    "Saisir" },  // STR_TARE_MISSING_ENTER
  { "Gewicht nicht gespeichert",
    "Weight not saved",
    "Poids non enregistré" },  // STR_WEIGHT_NOT_SAVED
  { "Der Server hat das Gewicht nicht angenommen. Bitte noch einmal senden.",
    "The server did not accept the weight. Please send it again.",
    "Le serveur n'a pas accepté le poids. Veuillez l'envoyer à nouveau." },  // STR_WEIGHT_NOT_SAVED_TEXT
  // The online services: the Internet button, its page, the web cards.
  { "Internet", "Internet",
    "Internet" },  // STR_BACKEND_INTERNET
  { "Online-Dienst wählen", "Choose online service",
    "Choisir le service en ligne" },  // STR_ONLINE_TITLE
  { "Anderer Dienst", "Other service",
    "Autre service" },  // STR_ONLINE_OTHER
  { "Adresse und Schlüssel im Browser", "Address and key in the browser",
    "Adresse et clé dans le navigateur" },  // STR_ONLINE_OTHER_SUB
  { "Die Auswahl stellt um. Adresse und Schlüssel deines lokalen Backends bleiben gespeichert.", "Choosing one switches over. The address and key of your local backend stay stored.",
    "Le choix bascule la balance. L'adresse et la clé de votre backend local restent enregistrées." },  // STR_ONLINE_NOTE
  { "Online-Dienst", "Online service",
    "Service en ligne" },  // STR_ONLINE_SERVICE
  { "Konto", "Account",
    "Compte" },  // STR_ONLINE_ACCOUNT
  { "Spooly Pro nötig", "Needs Spooly Pro",
    "Spooly Pro requis" },  // STR_ONLINE_PRO
  { "Aktiv bleibt %s, bis du unten einen Dienst verbindest.", "%s stays active until you connect a service below.",
    "%s reste actif tant que vous ne connectez pas un service ci-dessous." },  // STR_W_ONLINE_KEEPS
  { "Aktiv ist %s. Spoolman, FilaMan oder BamBuddy wechseln zurück, dort ist nichts verloren.", "%s is active. Spoolman, FilaMan or BamBuddy switch back, nothing is lost there.",
    "%s est actif. Spoolman, FilaMan ou BamBuddy ramènent en arrière, rien n'y est perdu." },  // STR_W_ONLINE_ACTIVE
  { "Die Schnittstelle läuft bei Spooly nur mit einem Pro-Konto.", "Spooly offers this interface with a Pro account only.",
    "Spooly ne propose cette interface qu'avec un compte Pro." },  // STR_W_ONLINE_PRO
  { "So bekommst du den Schlüssel:", "How to get the key:",
    "Pour obtenir la clé :" },  // STR_W_ONLINE_KEY_HINT
  { "Konto anlegen", "Create an account",
    "Créer un compte" },  // STR_W_ONLINE_ACCOUNT
  { "Prüfen und verbinden", "Check and connect",
    "Vérifier et connecter" },  // STR_W_ONLINE_CONNECT
  { "Für Online-Dienste mit Spoolman-Schnittstelle. Adresse und Schlüssel bekommst du vom Anbieter.", "For online services with Spoolman's interface. The provider gives you the address and key.",
    "Pour les services en ligne avec l'interface de Spoolman. Le fournisseur vous donne l'adresse et la clé." },  // STR_W_ONLINE_OTHER_HINT
  { "Komplette Adresse", "Full address",
    "Adresse complète" },  // STR_W_ONLINE_ADDR
  { "Ohne https:// geht der Schlüssel unverschlüsselt durchs Internet.", "Without https:// the key crosses the internet unencrypted.",
    "Sans https://, la clé circule en clair sur Internet." },  // STR_W_ONLINE_HTTP
  { "Ohne https:// geht der Schlüssel unverschlüsselt durchs Internet. Trotzdem verbinden?", "Without https:// the key crosses the internet unencrypted. Connect anyway?",
    "Sans https://, la clé circule en clair sur Internet. Connecter quand même ?" },  // STR_W_ONLINE_HTTP_ASK
  { "Für eine neue Adresse trägst du den Schlüssel neu ein.", "A new address needs the key entered again.",
    "Une nouvelle adresse demande de saisir à nouveau la clé." },  // STR_W_ONLINE_REKEY
  { "Nummer groß", "Large number",
    "Grand numéro" },  // STR_W_L_P_BIG_ID
  { "Nummer rechts", "Number right",
    "Numéro à droite" },  // STR_W_L_P_BIG_ID_SIDE
  { "Anteil der Nummer", "Share of the number",
    "Part du numéro" },  // STR_W_L_ID_SHARE
  { "Spooly dunkel", "Spooly dark",
    "Spooly sombre" },  // STR_W_THEME_SPOOLY_DARK
  { "Spooly hell", "Spooly light",
    "Spooly clair" },  // STR_W_THEME_SPOOLY_LIGHT
  { "Neue Spule", "New spool",
    "Nouvelle bobine" },  // STR_IDPAD_NEW
  { "Ohne Tag: Vorlage wählen oder neu anlegen",
    "No tag: pick a template or create a new one",
    "Sans tag : choisissez un modèle ou créez-en une" },  // STR_COPY_CTX_TAGLESS
  { "Ohne Tag",       "No tag",        "Sans tag" },  // STR_CTX_NO_TAG
  { "Spule angelegt", "Spool created", "Bobine créée" },  // STR_NEWSPOOL_DONE
  { "Ohne Tag findest du sie nur über diese Nummer. Schreib sie auf die Spule.",
    "Without a tag, this number is the only way back to it. Write it on the spool.",
    "Sans tag, il faut ce numéro pour la retrouver. Notez-le sur la bobine." },  // STR_NEWSPOOL_HINT_WRITE
  { "Ohne Tag findest du sie nur über diese Nummer. Das Etikett trägt sie groß.",
    "Without a tag, this number is the only way back to it. The label shows it large.",
    "Sans tag, il faut ce numéro pour la retrouver. L'étiquette l'affiche en grand." },  // STR_NEWSPOOL_HINT_LABEL
  { "Ohne Tag findest du sie nur über diese Nummer, mit \"Spule per ID\".",
    "Without a tag, this number is the only way back to it, with \"Spool by ID\".",
    "Sans tag, il faut ce numéro pour la retrouver, via \"Bobine par ID\"." },  // STR_NEWSPOOL_HINT_NOT_SHOWN
  // Weight button (weight_button.cpp): a tag is read but the pad weighs too
  // little for its spool, so nothing is written.
  { "Spule fehlt", "No spool", "Pas de bobine" },  // STR_WB_NO_SPOOL
  // Busy card while a MIFARE (CFS) tag is written (tag_busy_popup.cpp): a tag
  // that leaves the field before the last block keeps a half written record.
  { "Spule nicht berühren", "Do not touch the spool", "Ne touchez pas la bobine" },  // STR_TW_HANDS_OFF
  { "Der Tag wird geschrieben und danach geprüft. Fertig ist er erst, wenn die Bestätigung kommt.",
    "The tag is being written and then checked. It is only done once the confirmation appears.",
    "Le tag est écrit puis vérifié. Il n'est prêt qu'à la confirmation." },  // STR_TW_HANDS_OFF_HINT
  // Tag write popup (tag_write_popup.cpp): a tag put down whose write was cut
  // short and never read back (services/tag_pending.h). %s is the format.
  { "Tag fertig schreiben?", "Finish writing the tag?", "Terminer le tag ?" },  // STR_TW_UNF_TITLE
  { "Das Schreiben als %s wurde unterbrochen. Bis es fertig ist, kann der Tag falsch gelesen werden.",
    "Writing it as %s was cut short. Until it is finished, the tag may read wrong.",
    "L'écriture en %s a été interrompue. Tant qu'elle n'est pas terminée, le tag peut être mal lu." },  // STR_TW_UNF_HINT
  { "So lassen", "Leave it",
    "Laisser" },  // STR_TW_BTN_LEAVE
  { "Anderer Tag auf dem Leser - nicht geschrieben", "A different tag is on the reader - not written",
    "Autre tag sur le lecteur - rien écrit" },  // STR_TW_ERR_OTHER_TAG_W
  // Tag write popup (tag_write_popup.cpp): a MIFARE card that opens with the
  // factory key but already holds data. %s in the hint is one of the three
  // descriptions below; %s in those is the material and colour, or the text.
  { "Tag enthält Daten", "The tag holds data", "Le tag contient des données" },  // STR_TW_CFS_DATA_TITLE
  { "Darauf steht %s. Überschreiben macht ihn zum CFS-Tag dieser Spule, das Alte ist dann weg.",
    "It holds %s. Overwriting makes it this spool's CFS tag, and the old data is gone.",
    "Il contient %s. L'écraser en fait le tag CFS de cette bobine, et l'ancien contenu est perdu." },  // STR_TW_CFS_DATA_HINT
  { "ein unfertiger CFS-Datensatz (%s)", "an unfinished CFS record (%s)",
    "des données CFS inachevées (%s)" },  // STR_TW_CFS_DATA_CFS
  { "der Text '%s'", "the text '%s'",
    "le texte '%s'" },  // STR_TW_CFS_DATA_TEXT
  { "Daten, die die Waage nicht kennt", "data the scale does not recognise",
    "des données inconnues de la balance" },  // STR_TW_CFS_DATA_UNKNOWN
  { "Überschreiben",                     "Overwrite",                         "Écraser" },  // STR_TW_BTN_OVERWRITE
  // The browser's model picker: the recommended two as cards, the rest folded
  { "Weitere Modelle (%d)", "More models (%d)",
    "Autres modèles (%d)" },  // STR_W_P_MORE_MODELS_FMT
  { "Modell ändern", "Change model",
    "Changer de modèle" },  // STR_W_P_CHANGE_MODEL
  { "Fertig", "Done",
    "Terminé" },  // STR_W_P_MODEL_DONE
  { "Ohne Farbband, die günstigsten Etiketten.", "No ribbon, the cheapest labels.",
    "Sans ruban, les étiquettes les moins chères." },  // STR_W_P_WHY_M220
  { "Mit Farbband: Das Etikett übersteht das Trocknen.", "Ribbon: the label survives drying.",
    "Avec ruban : l'étiquette résiste au séchage." },  // STR_W_P_WHY_M2
  { "Details und Bezugsquellen", "Details and where to buy",
    "Détails et où l'acheter" },  // STR_W_P_BUY_LINK
  // After a model in a name that nobody has printed on yet
  { "exp.", "exp.", "exp." },  // STR_PRN_TAG_UNTRIED_SHORT
  // Logs page: the session log card (page_logs_session.cpp), its toolbar
  // and full screen view.
  { "Vollbild",         "Full screen",       "Plein écran" },  // STR_W_SESSION_FULL
  { "Live",             "Live",              "Direct" },  // STR_W_LIVE_FOLLOW
  { "Angehalten",       "Paused",            "En pause" },  // STR_W_LIVE_PAUSE
  { "Filter",           "Filter",            "Filtrer" },  // STR_W_LIVE_FILTER
  { "Kleinere Schrift", "Smaller text",      "Texte plus petit" },  // STR_W_LIVE_SMALLER
  { "Größere Schrift",  "Larger text",       "Texte plus grand" },  // STR_W_LIVE_LARGER
  { "Vollbild beenden", "Leave full screen", "Quitter le plein écran" },  // STR_W_SESSION_FULL_EXIT
  // The website's wish list, linked on the printer and the label page
  { "Drucker oder Etikettengröße fehlt? Hier wünschen", "Printer or label size missing? Request it",
    "Imprimante ou format d'étiquette manquant ? Demandez-le" },  // STR_W_P_WISH_LINK
  // The H3C's nine bay unit, by Bambu's own name
  { "AMS 3H", "AMS 3H", "AMS 3H" },  // STR_AMSV_UNIT_3H
  { "Tag nicht sicher gelesen. Spule kurz anheben und genauso wieder hinstellen.",
    "Tag not read reliably. Lift the spool briefly and put it back the same way.",
    "Tag mal lu. Soulevez un instant la bobine et reposez-la pareil." },  // STR_TAG2_UNCLEAR
  { "Tag wird noch gelesen. Spule bitte liegen lassen.",
    "Tag is still being read. Please leave the spool in place.",
    "Lecture du tag en cours. Laissez la bobine en place." },  // STR_TAG2_READING
  // Remembered WiFi networks: the WiFi list, the saved networks screen and its popup
  { "gespeichert", "saved",
    "connu" },  // STR_WIFI_KNOWN_WORD
  { "Gespeicherte Netze", "Saved networks",
    "Réseaux connus" },  // STR_WIFI_SAVED_TITLE
  { "%d gespeichert", "%d saved",
    "%d connu(s)" },  // STR_WIFI_SAVED_COUNT
  { "Verbunden, bevorzugt", "Connected, preferred",
    "Connecté, préféré" },  // STR_WIFI_ST_CONN_PREF
  { "Bevorzugt", "Preferred",
    "Préféré" },  // STR_WIFI_ST_PREFERRED
  { "Gespeichert", "Saved",
    "Connu" },  // STR_WIFI_ST_SAVED
  { "Jetzt verbinden", "Connect now",
    "Se connecter" },  // STR_WIFI_CONNECT_NOW
  { "Vergessen", "Forget",
    "Oublier" },  // STR_WIFI_FORGET
  { "Zum Vergessen erst ein anderes Netz wählen.", "To forget it, choose another network first.",
    "Pour l'oublier, choisissez un autre réseau." },  // STR_WIFI_PREF_KEEP
  { "Noch kein Netz gespeichert.", "No network saved yet.",
    "Aucun réseau connu." },  // STR_WIFI_SAVED_NONE
  // The WiFi card on the settings page in the browser
  { "In Reichweite", "In range",
    "À portée" },  // STR_W_WIFI_INRANGE
  { "Netze suchen", "Find networks",
    "Rechercher les réseaux" },  // STR_W_WIFI_SCAN_BTN
  { "offen", "open",
    "ouvert" },  // STR_W_WIFI_OPEN
  { "Verbinden", "Connect",
    "Se connecter" },  // STR_W_WIFI_CONNECT
  { "Mit %s verbinden?\nLiegt %s in einem anderen Netz als dieser Browser, verliert die Seite danach die Verbindung zur Waage.", "Connect to %s?\nIf %s is not the network this browser is on, the page loses the scale afterwards.",
    "Se connecter à %s ?\nSi %s n'est pas le réseau de ce navigateur, la page perdra ensuite la balance." },  // STR_W_WIFI_ASK
  { "%s vergessen?\nDie Waage wechselt dann nicht mehr von selbst in dieses Netz.", "Forget %s?\nThe scale then no longer switches to this network by itself.",
    "Oublier %s ?\nLa balance ne passera plus d'elle-même sur ce réseau." },  // STR_W_WIFI_ASK_FORGET
  { "Die Waage versucht %s …", "The scale is trying %s …",
    "La balance essaie %s …" },  // STR_W_WIFI_TRYING
  { "Liegt %s in einem anderen Netz, ist die Waage danach dort unter %s zu finden.", "If %s is another network, the scale is found there afterwards at %s.",
    "Si %s est un autre réseau, vous retrouverez ensuite la balance sous %s." },  // STR_W_WIFI_AWAY_NAME
  { "Liegt %s in einem anderen Netz, steht die neue Adresse danach im WLAN-Menü der Waage.", "If %s is another network, the new address is shown in the scale's WiFi menu afterwards.",
    "Si %s est un autre réseau, la nouvelle adresse s'affichera ensuite dans le menu WiFi de la balance." },  // STR_W_WIFI_AWAY_MENU
  { "Verbunden mit %s. Es ist jetzt das bevorzugte Netz.", "Connected to %s. It is the preferred network now.",
    "Connectée à %s. C'est désormais le réseau préféré." },  // STR_W_WIFI_UP
  { "%s ging nicht, bitte Passwort und Reichweite prüfen. Die Waage ist wieder in %s.", "%s did not work, please check the password and the range. The scale is back on %s.",
    "%s n'a pas fonctionné, vérifiez le mot de passe et la portée. La balance est de retour sur %s." },  // STR_W_WIFI_FAIL
  { "Keine Antwort mehr von der Waage. Sie ist jetzt wohl in %s.", "No answer from the scale any more. It is probably on %s now.",
    "La balance ne répond plus. Elle est sans doute maintenant sur %s." },  // STR_W_WIFI_GONE
  { "Ein neues Netz bekommt %d s. Klappt es nicht, bleibt die Waage im bisherigen Netz. Gespeicherte Passwörter verlassen die Waage nicht.", "A new network gets %d s. If it fails, the scale stays on the network it was on. Stored passwords never leave the scale.",
    "Un nouveau réseau dispose de %d s. En cas d'échec, la balance reste sur le réseau précédent. Les mots de passe enregistrés ne quittent jamais la balance." },  // STR_W_WIFI_HINT
  { "Die Suche ist fehlgeschlagen. Bitte noch einmal.", "The search failed. Please try again.",
    "La recherche a échoué. Veuillez réessayer." },  // STR_W_WIFI_SCAN_FAIL
  { "Die Waage ist gerade mit dem WLAN beschäftigt. Gleich noch einmal versuchen.", "The scale is busy with its WiFi. Please try again in a moment.",
    "La balance est occupée avec son WiFi. Réessayez dans un instant." },  // STR_W_WIFI_BUSY
  { "Netz wählen", "Choose a network",
    "Choisir un réseau" },  // STR_W_WIFI_PICK
  { "L", "L",
    "G" },  // STR_AMSV_HOTEND_L
  { "R", "R",
    "D" },  // STR_AMSV_HOTEND_R
  { "Druckt gerade", "Printing now",
    "Impression en cours" },  // STR_AMSD_PRINTING
  { "Im Drucker geladen", "Loaded in the printer",
    "Chargé dans l'imprimante" },  // STR_AMSD_LOADED
  { "Druckt gerade, linkes Hotend", "Printing now, left hotend",
    "Impression en cours, buse gauche" },  // STR_AMSD_PRINTING_LEFT
  { "Druckt gerade, rechtes Hotend", "Printing now, right hotend",
    "Impression en cours, buse droite" },  // STR_AMSD_PRINTING_RIGHT
  { "Im linken Hotend geladen", "Loaded in the left hotend",
    "Chargé dans la buse gauche" },  // STR_AMSD_LOADED_LEFT
  { "Im rechten Hotend geladen", "Loaded in the right hotend",
    "Chargé dans la buse droite" },  // STR_AMSD_LOADED_RIGHT
  { "keiner", "none",
    "aucun" },  // STR_OPT_PRICE_NONE
  { "Leerspule", "Empty spool",
    "Bobine vide" },  // STR_OPT_SPOOL
  { "gilt nur für diese Spule", "for this spool only",
    "pour cette bobine seule" },  // STR_OPT_SPOOL_SUB
  { "Dichte", "Density",
    "Densité" },  // STR_OPT_DENSITY
  { "Fertig", "Done",
    "Terminé" },  // STR_OPT_DONE
  { "Welche Leerspule?", "Which empty spool?",
    "Quelle bobine vide ?" },  // STR_SPICK_TITLE
  { "Automatisch", "Automatic",
    "Automatique" },  // STR_SPICK_AUTO
  { "vom Tag", "from the tag",
    "du tag" },  // STR_SPICK_FROM_TAG
  { "aus der Datenbank", "from the database",
    "de la base" },  // STR_SPICK_FROM_DB
  { "vom Filament", "from the filament",
    "du filament" },  // STR_SPICK_FROM_FILAMENT
  { "von der Marke", "from the brand",
    "de la marque" },  // STR_SPICK_FROM_VENDOR
  { "von der Vorlage", "from the template",
    "du modèle" },  // STR_SPICK_FROM_TEMPLATE
  { "nicht bekannt", "not known",
    "inconnu" },  // STR_SPICK_UNKNOWN
  { "zuletzt", "recent",
    "récent" },  // STR_SPICK_RECENT
  { "Eingegeben", "Typed in",
    "Saisi" },  // STR_SPICK_TYPED_NAME
  { "Hersteller", "Makers",
    "Fabricants" },  // STR_SPICK_MAKERS
  { "Eingeben", "Type in",
    "Saisir" },  // STR_SPICK_TYPE_BTN
  { "Aus der SpoolmanDB. Eine Spule: Tippen übernimmt sie.", "From SpoolmanDB. One spool: a tap takes it.",
    "Issu de SpoolmanDB. Une bobine : un appui la prend." },  // STR_SPICK_MAKERS_HINT
  { "Die häufigste zuerst, aus der SpoolmanDB.", "The most common first, from SpoolmanDB.",
    "La plus courante d'abord (SpoolmanDB)." },  // STR_SPICK_MAKER_HINT
  { "%d Spulen", "%d spools",
    "%d bobines" },  // STR_SPICK_SPOOLS
  { "Spule", "Spool",
    "Bobine" },  // STR_SPOOL_KIND_ANY
  { "Kunststoff", "Plastic",
    "Plastique" },  // STR_SPOOL_KIND_PLASTIC
  { "Karton", "Cardboard",
    "Carton" },  // STR_SPOOL_KIND_CARDBOARD
  { "Metall", "Metal",
    "Métal" },  // STR_SPOOL_KIND_METAL
  { "Leerspulen", "Empty spools",
    "Bobines vides" },  // STR_W_NAV_SPOOLS
  { "Eigene Leerspulen stehen an der Waage beim Anlegen einer Spule unter Optionen > Leerspule. Für Refills auf fremden Spulen, umgespultes Filament und selbst gedruckte Spulen.", "Your own empty spools appear on the scale when a spool is created, under Options > Empty spool. For refills on other makers' spools, respooled filament and printed spools.",
    "Vos bobines vides apparaissent sur la balance à la création d'une bobine, sous Options > Bobine vide. Pour les recharges sur la bobine d'une autre marque, le filament rebobiné et les bobines imprimées." },  // STR_W_SPOOLS_INTRO
  { "Name", "Name",
    "Nom" },  // STR_W_SPOOLS_NAME
  { "Leergewicht (g)", "Empty weight (g)",
    "Poids à vide (g)" },  // STR_W_SPOOLS_WEIGHT
  { "z. B. Sunlu Karton", "e.g. Sunlu cardboard",
    "p. ex. Sunlu carton" },  // STR_W_SPOOLS_NAME_PH
  { "Von der Waage", "From the scale",
    "De la balance" },  // STR_W_SPOOLS_TAKE
  { "Von der Waage übernommen", "Taken from the scale",
    "Repris de la balance" },  // STR_W_SPOOLS_TAKEN
  { "Entfernen", "Remove",
    "Retirer" },  // STR_W_SPOOLS_REMOVE
  { "Leerspule hinzufügen", "Add empty spool",
    "Ajouter une bobine vide" },  // STR_W_SPOOLS_ADD
  { "%d von %d", "%d of %d",
    "%d sur %d" },  // STR_W_SPOOLS_COUNT
  { "Waage leer: zum Übernehmen eine leere Spule auflegen", "Scale empty: put an empty spool on it to take its weight",
    "Balance vide : posez une bobine vide pour reprendre son poids" },  // STR_W_SPOOLS_EMPTY
  { "Waage jetzt: %s", "Scale now: %s",
    "Balance : %s" },  // STR_W_SPOOLS_NOW
  { "ruhig", "steady",
    "stable" },  // STR_W_SPOOLS_STEADY
  { "unruhig", "settling",
    "instable" },  // STR_W_SPOOLS_MOVING
  { "Jede Zeile braucht einen Namen (höchstens 31 Zeichen) und 10 bis 2000 g.", "Each row needs a name (31 characters at most) and 10 to 2000 g.",
    "Chaque ligne demande un nom (31 caractères au plus) et 10 à 2000 g." },  // STR_W_SPOOLS_INVALID
  { "Meine Spulen", "My spools",
    "Mes bobines" },  // STR_SPICK_MINE
  { "Vom Server", "From the server",
    "Du serveur" },  // STR_SPICK_SERVER
  { "Leerspule wählen", "Pick the empty spool",
    "Choisir la bobine vide" },  // STR_WP_PICK_EMPTY
  { "Aus der Liste, nur für diese Spule", "From the list, for this spool only",
    "Depuis la liste, pour cette bobine seule" },  // STR_WP_PICK_EMPTY_SUB
  { "von dieser Spule", "from this spool",
    "de cette bobine" },  // STR_SPICK_FROM_SPOOL
  { "Kein Abzug", "No offset",
    "Sans retrait" },  // STR_SPICK_NO_OFFSET
  { "ungeprüft", "unchecked",
    "non vérifié" },  // STR_PRN_MEDIA_UNCHECKED
  { "Andere Größe", "Other size",
    "Autre format" },  // STR_W_P_MEDIA_OTHER
  { "Breite", "Width",
    "Largeur" },  // STR_W_P_MEDIA_WIDTH
  { "Länge", "Length",
    "Longueur" },  // STR_W_P_MEDIA_LENGTH
  { "Übernehmen", "Use",
    "Utiliser" },  // STR_W_P_MEDIA_USE
  { "Dieser Drucker nimmt %u bis %u mm Breite und %u bis %u mm Länge.", "This printer takes %u to %u mm across and %u to %u mm along.",
    "Cette imprimante accepte %u à %u mm de largeur et %u à %u mm de longueur." },  // STR_W_P_MEDIA_RANGE
  { "Geprüfte Größe.", "Checked size.",
    "Format vérifié." },  // STR_W_P_MEDIA_ST_CHECKED
  { "Ungeprüft: Das Etikett wird für diese Größe berechnet. Sieh dir vor dem Druck die Vorschau unter Etiketten an.", "Unchecked: the label is worked out for this size. Look at the preview under Labels before you print.",
    "Non vérifié : l'étiquette est calculée pour ce format. Regardez l'aperçu sous Étiquettes avant d'imprimer." },  // STR_W_P_MEDIA_ST_UNCHECKED
  { "Diese Größe nimmt der Drucker nicht.", "The printer does not take this size.",
    "L'imprimante n'accepte pas ce format." },  // STR_W_P_MEDIA_ST_RANGE
  { "Zu groß für den Speicher der Waage.", "Too large for the scale's memory.",
    "Trop grand pour la mémoire de la balance." },  // STR_W_P_MEDIA_ST_LARGE
  { "Zu klein: Darauf passt kein Etikett mit Kopf und einer Zeile.", "Too small: no label fits on it with its header and one line.",
    "Trop petit : aucune étiquette n'y tient avec son en-tête et une ligne." },  // STR_W_P_MEDIA_ST_SMALL
  { "Ungeprüfte Etikettgröße: Die Zeilenzahl ist berechnet. Prüf die Vorschau, bevor du druckst.", "Unchecked label size: the number of lines is worked out. Check the preview before you print.",
    "Format d'étiquette non vérifié : le nombre de lignes est calculé. Vérifiez l'aperçu avant d'imprimer." },  // STR_W_LBL_UNCHECKED
  { "Farbe als", "Colour as",
    "Couleur en" },  // STR_W_L_COLOR_AS
  { "Hex-Code", "Hex code",
    "Code hex" },  // STR_W_L_COLOR_HEX
  { "Name", "Name",
    "Nom" },  // STR_W_L_COLOR_NAME
  { "Name: Der Farbname wandert vom Ende des Titels in die Farbzeile. Ohne Farbnamen steht der Hex-Code.", "Name: the colour name moves from the end of the title to the colour line. Without one, the hex code is printed.",
    "Nom : le nom de couleur passe de la fin du titre à la ligne Couleur. Sans nom de couleur, le code hex est imprimé." },  // STR_W_L_COLOR_HINT
  { "Ungeprüfte Größe.", "Unchecked size.",
    "Format non vérifié." },  // STR_W_P_MEDIA_ST_UNCHECKED_SHORT
  { "ISO 15693, nur lesbar", "ISO 15693, read-only",
    "ISO 15693, lecture seule" },  // STR_W_TAG_KIND_VICINITY
  // Settings page, device card: waking from deep sleep by a tag on the reader.
  { "Per NFC-Tag aus dem Tiefschlaf aufwachen", "Wake from deep sleep by NFC tag",
    "Sortir de la veille profonde avec un tag NFC" },  // STR_W_NFC_WAKE
  { "Ein Tag auf dem Reader weckt die Waage, die Spule wird gleich gelesen. Braucht Pin 8 am I/O-Stecker.",
    "A tag on the reader wakes the scale, and the spool is read straight away. Needs pin 8 of the I/O connector.",
    "Un tag posé sur le lecteur réveille la balance, et la bobine est lue aussitôt. Nécessite la broche 8 du connecteur E/S." },  // STR_W_NFC_WAKE_HINT
  // Shown instead of the hint while the switch is locked.
  { "Mit einem PN532 erst nach geprüftem Reset-Draht: am Gerät unter Einstellungen → System → „NFC-Reset prüfen“.",
    "With a PN532, only once its reset wire is checked: on the scale under Settings → System → “Check NFC reset”.",
    "Avec un PN532, seulement après vérification de sa liaison de réinitialisation : sur la balance, Réglages → Système → « Vérifier la réinit. NFC »." },  // STR_W_NFC_WAKE_LOCKED
  { "Im Tiefschlaf sucht der Reader weiter nach Tags und meldet einen über Pin 8 (IRQ). Dafür braucht es ein 8-poliges Kabel. Ein PN532 braucht dazu seinen Reset-Draht (RSTPDN) an Pin 7: Nach dem Aufwachen schaltet die Waage ihn darüber einmal aus und wieder ein, sonst startet er nicht sauber. Mit einem 7-poligen Kabel fehlt Pin 8, dann kann ein Tag die Waage nicht wecken. In den Tiefschlaf geht die Waage nur, wenn am Gerät unter Einstellungen → Display eine Zeit dafür eingestellt ist. Antippen des Displays weckt sie weiterhin.",
    "In deep sleep the reader keeps looking for tags and reports one over pin 8 (IRQ), which takes an 8-wire cable. A PN532 also needs its reset wire (RSTPDN) on pin 7: after waking, the scale switches it off and on once over that wire, or it does not start cleanly. With a 7-wire cable pin 8 is missing, and a tag cannot wake the scale. The scale only goes into deep sleep when a time is set for it on the scale under Settings → Display. Tapping the display still wakes it.",
    "En veille profonde, le lecteur continue de chercher des tags et en signale un par la broche 8 (IRQ), ce qui demande un câble à 8 fils. Un PN532 a aussi besoin de sa liaison de réinitialisation (RSTPDN) sur la broche 7 : au réveil, la balance l'éteint et le rallume une fois par cette liaison, sinon il ne démarre pas correctement. Avec un câble à 7 fils, la broche 8 manque et un tag ne peut pas réveiller la balance. La balance ne passe en veille profonde que si une durée est réglée sur la balance, sous Réglages → Affichage. Toucher l'écran la réveille toujours." },  // STR_W_NFC_WAKE_DETAIL
  { "Anleitung zum Umlöten, mit Foto", "How to rewire it, with a photo",
    "Comment déplacer le fil, avec une photo" },  // STR_W_NFC_WAKE_DOCS

  // Sound
  { "Ton",                           "Sound",                          "Son" },  // STR_SOUND_TITLE
  { "Lautsprecher am SPK-Anschluss", "Speaker on the SPK connector",   "Haut-parleur au port SPK" },  // STR_SOUND_SUB
  { "Piepen beim Tag-Lesen",         "Beep when a tag is read",        "Bip à la lecture d'un tag" },  // STR_SND_NFC
  { "Piepen nach Tag-Schreiben", "Beep when a tag is written",
    "Bip après écriture du tag" },  // STR_SND_WRITE
  { "Piepen bei Auto-Gewicht",       "Beep on auto weight",            "Bip au poids auto" },  // STR_SND_WEIGHT
  { "Lautstärke",                    "Volume",                         "Volume" },  // STR_SND_VOLUME_LABEL
  { "Klang",                         "Tone set",                       "Timbre" },  // STR_SND_SET
  { "Piepser (kurz und hell)", "Beeps (short and bright)",
    "Bips (courts et clairs)" },  // STR_SND_SET_BEEP
  { "Glocke (weich, klingt aus)", "Chimes (soft, ringing out)",
    "Carillon (doux, résonant)" },  // STR_SND_SET_CHIME
  { "Piepen bei Schreibauftrag",     "Beep on a write request",        "Bip si écriture demandée" },  // STR_SND_ASK
  { "Piepen nach Etikettendruck",    "Beep after a label print",       "Bip après impression" },  // STR_SND_PRINT
  { "Piepen nach Firmware-Update",   "Beep after a firmware update",   "Bip après mise à jour" },  // STR_SND_UPDATE
  { "Piepen bei Verbindungsabbruch", "Beep when the connection drops", "Bip si connexion perdue" },  // STR_SND_LINK
  { "Dieser Bambu-Tag gehört zu einer anderen Spule und wird nicht verknüpft.",
    "This Bambu tag belongs to another spool and is not linked.",
    "Ce tag Bambu appartient à une autre bobine, il ne sera pas lié." },  // STR_TAG2_OTHER_SPOOL

  // Remembered WiFi networks: the connected one becomes the preferred one
  { "Bevorzugen", "Make preferred", "Préférer" },  // STR_WIFI_PREFER

  // Tag page: unlink and move
  { "Verknüpfung lösen",
    "Unlink",
    "Dissocier" },  // STR_W_TAG_UNLINK
  { "Lösen",
    "Unlink",
    "Dissocier" },  // STR_W_TL_UNLINK_BTN
  { "Den Tag von Spule #%d lösen? Die Spule wird dann über diesen Tag nicht mehr gefunden. Auf dem Tag selbst ändert sich nichts. Bei einer Bambu-Spule gilt das für beide Chips.",
    "Unlink the tag from spool #%d? The spool is then no longer found by this tag. Nothing changes on the tag itself. On a Bambu spool this goes for both chips.",
    "Dissocier le tag de la bobine #%d ? La bobine ne sera plus trouvée par ce tag. Rien ne change sur le tag lui-même. Pour une bobine Bambu, cela vaut pour les deux puces." },  // STR_W_TL_UNLINK_ASK
  { "Den Tag von der Spule lösen, mit der er verknüpft ist? Auf dem Tag selbst ändert sich nichts.",
    "Unlink the tag from whichever spool it is linked to? Nothing changes on the tag itself.",
    "Dissocier le tag de la bobine à laquelle il est lié ? Rien ne change sur le tag lui-même." },  // STR_W_TL_UNLINK_ASK_ANY
  { "Der Tag gehört Spule #%d. Dort lösen und mit Spule #%d verknüpfen?",
    "The tag belongs to spool #%d. Unlink it there and link it to spool #%d?",
    "Le tag appartient à la bobine #%d. Le dissocier de celle-ci et le lier à la bobine #%d ?" },  // STR_W_TL_MOVE_ASK
  { "Der Tag gehört Spule #%d. Dort lösen, den Tag für Spule #%d beschreiben und verknüpfen?",
    "The tag belongs to spool #%d. Unlink it there, write it for spool #%d and link it?",
    "Le tag appartient à la bobine #%d. Le dissocier de celle-ci, l'écrire pour la bobine #%d et le lier ?" },  // STR_W_TL_MOVE_ASK_WRITE
  { "Löse die Verknüpfung ...",
    "Unlinking ...",
    "Dissociation ..." },  // STR_W_TL_UNLINKING
  { "Prüfe, ob der Tag schon einer Spule gehört ...",
    "Checking whether the tag already belongs to a spool ...",
    "Vérification : le tag appartient-il déjà à une bobine ..." },  // STR_W_TL_CHECKING
  { "Hänge den Tag von Spule #%d nach #%d um ...",
    "Moving the tag from spool #%d to #%d ...",
    "Déplacement du tag de la bobine #%d vers #%d ..." },  // STR_W_TL_MOVING
  { "Der Tag ist von Spule #%d gelöst.",
    "The tag is unlinked from spool #%d.",
    "Le tag est dissocié de la bobine #%d." },  // STR_W_TL_UNLINKED
  { "Der Tag ist von Spule #%d gelöst und mit Spule #%d verknüpft.",
    "The tag was unlinked from spool #%d and linked to spool #%d.",
    "Le tag a été dissocié de la bobine #%d et lié à la bobine #%d." },  // STR_W_TL_MOVED
  { "Der Tag ist mit keiner Spule verknüpft.",
    "The tag is not linked to any spool.",
    "Le tag n'est lié à aucune bobine." },  // STR_W_TL_NOT_LINKED
  { "Der Tag gehört Spule #%d, die Waage zeigt gerade eine andere. Tag kurz abnehmen, wieder auflegen und noch einmal versuchen.",
    "The tag belongs to spool #%d, but the scale is showing another one. Lift the tag, put it back and try again.",
    "Le tag appartient à la bobine #%d, mais la balance en affiche une autre. Retirez le tag, reposez-le et réessayez." },  // STR_W_TL_NOT_SHOWN
  { "Der Tag ist in Spoolman mit Filament #%d verknüpft, nicht mit einer Spule. Lösen geht nur in Spoolman.",
    "In Spoolman the tag is linked to filament #%d, not to a spool. Only Spoolman can unlink it.",
    "Dans Spoolman, le tag est lié au filament #%d, pas à une bobine. Seul Spoolman peut le dissocier." },  // STR_W_TL_ON_FILAMENT
  { "Nicht gelöst: Der Server findet Spule #%d weiter über diesen Tag.",
    "Not unlinked: the server still finds spool #%d by this tag.",
    "Non dissocié : le serveur trouve toujours la bobine #%d par ce tag." },  // STR_W_TL_UNLINK_FAILED
  { "Der Tag gehört Spule #%d. Nichts geschrieben, nichts verknüpft.",
    "The tag belongs to spool #%d. Nothing written, nothing linked.",
    "Le tag appartient à la bobine #%d. Rien n'a été écrit ni lié." },  // STR_W_TL_HELD_WRITE

  // Status and backend pages: the backend's own web interface
  { "%s öffnen", "Open %s", "Ouvrir %s" },  // STR_W_BACKEND_OPEN

  // Web tags page: a move that took the tag off and failed afterwards
  { "Von Spule #%d gelöst, aber nicht umgehängt: %s",
    "Taken off spool #%d, but not moved: %s",
    "Dissocié de la bobine #%d, mais pas déplacé : %s" },  // STR_W_TL_HALF_MOVED

  // Settings page: the fuel gauge's battery in the header
  { "Akku: Prozent anzeigen", "Battery: show percent", "Batterie : afficher le pourcentage" },  // STR_W_BAT_PCT
  { "Die Ladung als Zahl im Akku oben rechts. Aus: nur Füllung und Blitz.",
    "The charge as a number inside the battery at the top right. Off: fill and bolt only.",
    "La charge en chiffres dans la batterie en haut à droite. Désactivé : remplissage et éclair seulement." },  // STR_W_BAT_PCT_HINT
  { "Farbcode",                     "Colour code",                      "Code hex" },  // STR_W_TAG_COLOR_HEX
  { "Restgewicht auf OpenPrintTag", "Remaining weight to OpenPrintTag",
    "Poids restant sur OpenPrintTag" },  // STR_TW_OPT_OPTW
  { "Nach jedem gesendeten Gewicht, nur PN7160",
    "After every weight sent, PN7160 only",
    "Après chaque poids envoyé, PN7160" },  // STR_TW_OPT_OPTW_SUB
  { "Nach jedem gesendeten Gewicht schreibt die Waage den Verbrauch auf einen "
    "OpenPrintTag, so wie es ein Prusa-Drucker tut: Vollgewicht laut Tag minus "
    "das, was auf der Waage liegt. Beschrieben wird nur der Bereich für "
    "Druckerdaten, die Daten des Herstellers bleiben unberührt.\n\n"
    "Braucht den PN7160-Reader. Aus: Der Tag bleibt, wie er ist.",
    "After every weight it sends, the scale writes what was used onto an "
    "OpenPrintTag, as a Prusa printer does: the tag's full weight minus what "
    "lies on the scale. Only the area for printer data is written; the maker's "
    "data stays untouched.\n\n"
    "Needs the PN7160 reader. Off: the tag stays as it is.",
    "Après chaque poids envoyé, la balance écrit la quantité utilisée sur un OpenPrintTag, comme une imprimante Prusa : le poids plein du tag moins ce qui est sur la balance. Seule la zone des imprimantes est écrite ; les données du fabricant restent intactes.\n\nLecteur PN7160 requis. Désactivé : le tag reste tel quel." },  // STR_TW_OPT_OPTW_INFO
  { "Tag nicht beschrieben", "Tag not written", "Tag non écrit" },  // STR_OPTW_FAIL_TITLE
  { "Der Tag ließ sich nicht lesen oder lag nicht mehr auf. Das Gewicht steht "
    "im Backend, auf dem Tag steht noch der alte Wert.",
    "The tag could not be read or was no longer on the reader. The weight is in "
    "the backend; the tag still holds the old value.",
    "Le tag n'a pas pu être lu ou n'était plus sur le lecteur. Le poids est dans le backend ; le tag garde l'ancienne valeur." },  // STR_OPTW_FAIL_GONE
  { "Der Tag nennt kein Vollgewicht, ohne das lässt sich der Verbrauch nicht "
    "rechnen. Das Gewicht steht im Backend.",
    "The tag names no full weight, so what was used cannot be worked out. The "
    "weight is in the backend.",
    "Le tag n'indique pas de poids plein : la quantité utilisée ne peut pas être calculée. Le poids est dans le backend." },  // STR_OPTW_FAIL_FULL
  { "Der Tag hat keinen Bereich für Druckerdaten, oder der ist voll. Das "
    "Gewicht steht im Backend.",
    "The tag has no area for printer data, or it is full. The weight is in the "
    "backend.",
    "Le tag n'a pas de zone imprimante, ou elle est pleine. Le poids est dans le backend." },  // STR_OPTW_FAIL_AUX
  { "Schreiben abgebrochen. Die Spule liegen lassen und das Gewicht noch einmal "
    "senden.",
    "Writing broke off. Leave the spool where it is and send the weight "
    "again.",
    "Écriture interrompue. Laissez la bobine en place et renvoyez le poids." },  // STR_OPTW_FAIL_WRITE
  { "Verbraucht",    "Used",       "Utilisé" },  // STR_TV_CONSUMED
  { "Rest",          "Left",       "Restant" },  // STR_TV_LEFT
  { "Vorheizen",     "Preheat",    "Préchauffe" },  // STR_TV_PREHEAT
  { "Seriennr.",     "Serial no.", "N° de série" },  // STR_TV_SERIAL
  { "Charge",        "Batch",      "Lot" },  // STR_TV_BATCH
  { "Gruppe",        "Workgroup",  "Groupe" },  // STR_TV_WORKGROUP
  { "Eigenschaften", "Properties", "Propriétés" },  // STR_TV_PROPS
  { "Code",          "Code",       "Code" },  // STR_TV_CODE
  // ── The full weight of a spool created off the pad ──
  { "(angenommen)", "(assumed)",
    "(supposé)" },  // STR_TAGNEW_W_ASSUMED
  { "Füllmenge", "Full weight",
    "Poids plein" },  // STR_OPT_FULL
  { "%d g angenommen", "%d g assumed",
    "%d g supposé" },  // STR_OPT_FULL_ASSUMED
  { "Filament auf der vollen Spule, %d bis %d g", "Filament on the spool when full, %d to %d g",
    "Filament de la bobine pleine, %d à %d g" },  // STR_OPT_FULL_RANGE
  // ── Embedding from any address (issue #78) ──
  { "Von jeder Adresse einbetten",
    "Embed from any address",
    "Intégrer depuis toute adresse" },  // STR_EMBED_ANY
  { "Backend per Name oder IP öffnen",
    "Open the backend by name or IP",
    "Ouvrir le backend par nom ou IP" },  // STR_EMBED_ANY_SUB
  { "An: Das Backend zeigt die Waage in seiner Seite, egal ob du es über seinen Namen oder seine IP öffnest (über http). Dafür darf dann auch jede andere Seite, die in diesem Browser offen ist, die Waage einbetten und eigene Knöpfe darüberlegen und so anklicken lassen, was die Weboberfläche freigibt. Flashen, Löschen und Neustart bleiben gesperrt, solange „Wartung“ aus ist.\n\nAus: Nur die auf der Waage eingetragene Backend-Adresse darf sie einbetten.",
    "On: the backend shows the scale in its page whether you open it by its name or by its IP (over http). In exchange, any other page open in this browser may then embed the scale too, lay its own buttons over it and so get clicked whatever the web interface allows. Flashing, erasing and restarting stay locked as long as \"Maintenance\" is off.\n\nOff: only the backend address entered on the scale may embed it.",
    "Activé : le backend affiche la balance dans sa page, que vous l'ouvriez par son nom ou son IP (en http). Mais toute autre page ouverte dans ce navigateur peut alors aussi l'intégrer, poser ses boutons dessus et faire cliquer ce que l'interface web autorise. Flashage, effacement et redémarrage restent bloqués tant que Maintenance est désactivé.\n\nDésactivé : seule l'adresse du backend saisie sur la balance peut l'intégrer." },  // STR_EMBED_ANY_INFO
  { "%s im Browser über http öffnen, unter dieser oder einer anderen Adresse",
    "Open %s in the browser over http, at this address or any other",
    "Ouvrez %s dans le navigateur en http, à cette adresse ou à une autre" },  // STR_W_EMBED_OPEN_ANY
  { "„Von jeder Adresse einbetten“ ist an: Die Waage erscheint unter Name und IP gleichermaßen, solange das Backend über http geöffnet ist. Dafür dürfte auch jede andere Seite in diesem Browser sie einbetten.",
    "\"Embed from any address\" is on: the scale shows under a name and an IP alike, as long as the backend is opened over http. In exchange, any other page in this browser could embed it as well.",
    "« Intégrer depuis toute adresse » est activé : la balance s'affiche sous un nom comme sous une IP, tant que le backend est ouvert en http. En contrepartie, toute autre page de ce navigateur pourrait aussi l'intégrer." },  // STR_W_EMBED_NOTE_ANY
  // ── Diagnosis: a stored zero that holds a load (Issue #102) ──
  { "Nullpunkt passt nicht", "Zero point is off", "Point zéro décalé" },  // STR_DIAG_ZERO_BANNER
  { "Nullpunkt passt nicht", "Zero point is off", "Point zéro décalé" },  // STR_DIAG_ZERO_TITLE
  { "Beim Start zeigte die Waage deutlich unter 0 g. Meist lag beim "
    "gespeicherten Nullpunkt etwas auf, zum Beispiel eine Spule.\n\n"
    "Nimm alles von der Waage und drücke TARE.\n\n"
    "Sinkt die Zahl danach beim Auflegen, statt zu steigen, sind an der "
    "NAU7802 A+ und A- vertauscht.",
    "At start the scale read well below 0 g. Usually something lay on the "
    "pad as the stored zero was set, a spool for example.\n\n"
    "Take everything off the pad and press TARE.\n\n"
    "If the number then goes down instead of up when you load the pad, A+ and "
    "A- are swapped on the NAU7802.",
    "Au démarrage, la balance affichait bien moins de 0 g. Souvent, le zéro a été fait avec une bobine sur le plateau.\n\nRetirez tout du plateau et appuyez sur TARE.\n\nSi ensuite le nombre baisse en chargeant le plateau, A+ et A- sont inversés sur le NAU7802." },  // STR_DIAG_ZERO_TEXT
  { "Automatisch",                           "Automatic",                    "Automatique" },  // STR_W_TAGRD_AUTO
  { "An",                                    "On",                           "Activé" },  // STR_W_TAGRD_ON
  { "Aus",                                   "Off",                          "Désactivé" },  // STR_W_TAGRD_OFF
  { "Auf dieser Waage schon erkannt.", "Already seen on this scale.",
    "Déjà reconnu sur cette balance." },  // STR_W_TAGRD_SEEN
  { "Auf dieser Waage noch keiner erkannt.", "None seen on this scale yet.",
    "Aucun encore reconnu sur cette balance." },  // STR_W_TAGRD_UNSEEN
  { "Raumklima",                             "Room climate",                 "Climat ambiant" },  // STR_W_C_CLIMATE
  { "Luftfeuchte",                           "Humidity",                     "Humidité" },  // STR_W_R_HUMIDITY
  { "jetzt",                                 "now",                          "maintenant" },  // STR_W_CLIMATE_NOW
  { "Gemessen an der Waage einmal pro Minute, geglättet über 5 Minuten. Die letzten 24 Stunden überstehen Neustart und Standby. Jeder Tag wird um Mitternacht mit Mittel, Tief und Hoch gespeichert, über zwei Jahre lang, auch über Updates hinweg.",
    "Measured at the scale once a minute, smoothed over 5 minutes. The last 24 hours survive a restart and the standby. Every day is kept at midnight with its mean, low and high, for over two years, also through updates.",
    "Mesuré sur la balance une fois par minute, lissé sur 5 minutes. Les dernières 24 heures survivent à un redémarrage et à la veille. Chaque jour est enregistré à minuit avec sa moyenne, son minimum et son maximum, pendant plus de deux ans, même après une mise à jour." },  // STR_W_CLIMATE_NOTE
  { "Verlauf %s", "History %s",
    "Historique %s" },  // STR_CLIMATE_SPAN_FMT
  { "%d bis %d %%", "%d to %d %%",
    "%d à %d %%" },  // STR_CLIMATE_RH_RANGE_FMT
  { "%.1f bis %.1f %s", "%.1f to %.1f %s",
    "%.1f à %.1f %s" },  // STR_CLIMATE_T_RANGE_FMT
  { "Raumtemperatur", "Room temperature",
    "Température ambiante" },  // STR_CLIMATE_UNIT_LABEL
  { "°C",                                   "°C",                                     "°C" },  // STR_UNIT_CELSIUS
  { "°F",                                   "°F",                                     "°F" },  // STR_UNIT_FAHRENHEIT
  { "Sprache, Datum, Zeitzone, Temperatur", "Language, date, time zone, temperature",
    "Langue, date, fuseau horaire, température" },  // STR_BTN_LANG_SUB_TEMP
  { "Der Sensor misst einmal pro Minute Temperatur und Luftfeuchte. Angezeigt wird ein Mittel über etwa 5 Minuten, damit kurzer Luftzug den Wert nicht springen lässt.\n\nDer Verlauf reicht 24 Stunden zurück: die letzten 10 Minuten Messung für Messung, davor ein Mittelwert je 10 Minuten. Er übersteht Neustart und Standby, aber keinen Stromausfall. Dazu hält die Waage für jeden Tag Mittel- und Höchstwerte fest, über zwei Jahre lang, als Grundlage für die Trocknungserinnerung.\n\nWozu: Der Verlauf zeigt, wie trocken das Filament lagert. Je feuchter die Luft, desto schneller nimmt Filament Wasser auf und desto früher lohnt sich Trocknen. Gemessen wird an der Waage: Ihre Abwärme kann die Temperatur etwas höher und die Luftfeuchte etwas niedriger zeigen.\n\nDen Verlauf und alle gespeicherten Tage zeigt die Seite Trocknung im Browser.",
    "The sensor measures temperature and humidity once a minute. The value shown is an average over about 5 minutes, so a short draught does not make it jump.\n\nThe history reaches back 24 hours: the last 10 minutes reading by reading, before that one mean per 10 minutes. It survives a restart and the standby, but not a power cut. The scale also keeps the mean and highest values of every day for over two years, as the basis for the drying reminder.\n\nWhat for: the history shows how dry the filament is stored. The more humid the air, the faster filament takes up water and the sooner drying pays off. It is measured at the scale: its own heat can make the temperature read a little high and the humidity a little low.\n\nThe Drying page in the browser shows the history and every kept day.",
    "Le capteur mesure la température et l'humidité une fois par minute. La valeur affichée est une moyenne sur environ 5 minutes, pour qu'un courant d'air ne la fasse pas sauter.\n\nL'historique remonte sur 24 heures : les 10 dernières minutes mesure par mesure, avant cela une moyenne par tranche de 10 minutes. Il survit à un redémarrage et à la veille, mais pas à une coupure de courant. La balance garde aussi, pour chaque jour et pendant plus de deux ans, les valeurs moyennes et maximales, base du rappel de séchage.\n\nÀ quoi bon : l'historique montre à quel point le filament est stocké au sec. Plus l'air est humide, plus le filament absorbe vite l'eau et plus tôt un séchage s'impose. La mesure se fait sur la balance : sa propre chaleur peut afficher une température un peu plus haute et une humidité un peu plus basse.\n\nLa page Séchage du navigateur affiche l'historique et tous les jours enregistrés." },  // STR_CLIMATE_HELP
  { "Letzte 24 Stunden", "Last 24 hours", "Dernières 24 heures" },  // STR_W_CLIMATE_24H
  { "Alle Tage",         "All days",      "Tous les jours" },  // STR_W_CLIMATE_ALL_DAYS
  { "Tief {lo} um {lt} · Hoch {hi} um {ht} · Mittel {m}",
    "low {lo} at {lt} · high {hi} at {ht} · mean {m}",
    "min. {lo} à {lt} · max. {hi} à {ht} · moyenne {m}" },  // STR_W_CLIMATE_STATS_FMT
  { "{n} Tage seit {d} · Mittel {m} % · feuchtester Tag {x} % ({w})",
    "{n} days since {d} · mean {m} % · most humid {x} % ({w})",
    "{n} jours depuis le {d} · moyenne {m} % · jour le plus humide {x} % ({w})" },  // STR_W_CLIMATE_SUM_FMT
  { "1 Tag ({d}) · Mittel {m} % · Hoch {x} %",
    "1 day ({d}) · mean {m} % · high {x} %",
    "1 jour ({d}) · moyenne {m} % · max. {x} %" },  // STR_W_CLIMATE_SUM1_FMT
  { "heute",        "today",        "aujourd'hui" },  // STR_W_CLIMATE_TODAY
  { "Heute bisher", "Today so far", "Aujourd'hui jusqu'ici" },  // STR_W_CLIMATE_SO_FAR
  { "{d}: Mittel {m} %, Hoch {x} % · gemessen {t}",
    "{d}: mean {m} %, high {x} % · measured {t}",
    "{d} : moyenne {m} %, max. {x} % · mesuré {t}" },  // STR_W_CLIMATE_TIP_RH_FMT
  { "{d}: Mittel {m}, Tief {l}, Hoch {h} {u}",
    "{d}: mean {m}, low {l}, high {h} {u}",
    "{d} : moyenne {m}, min. {l}, max. {h} {u}" },  // STR_W_CLIMATE_TIP_T_FMT
  { "Heute bisher: Mittel {m} %, Hoch {x} %, {t}.",
    "Today so far: mean {m} %, high {x} %, {t}.",
    "Aujourd'hui jusqu'ici : moyenne {m} %, max. {x} %, {t}." },  // STR_W_CLIMATE_TODAY_FMT
  { "Der erste Tag wird um Mitternacht gespeichert, danach erscheint hier jeder Tag.",
    "The first day is kept at midnight; from then on every day shows up here.",
    "Le premier jour est enregistré à minuit ; ensuite, chaque jour apparaît ici." },  // STR_W_CLIMATE_DAYS_EMPTY
  { "Tagesmittel",             "daily mean",           "moyenne du jour" },  // STR_W_CLIMATE_KEY_MEAN
  { "bis zum Tageshöchstwert", "up to the daily high", "jusqu'au maximum du jour" },  // STR_W_CLIMATE_KEY_RH
  { "Tagestief bis -hoch",     "daily low to high",    "du minimum au maximum du jour" },  // STR_W_CLIMATE_KEY_T
  { "Raumklima einrechnen",    "Count room climate",   "Climat ambiant compris" },  // STR_DRY_CLIMATE_SWITCH
  { "Feuchte Tage zählen mehr, trockene weniger: das Tagesmittel der Luftfeuchte durch 50 %, zwischen einem halben und zwei Tagen. Nur für Filament in der Raumluft: im Modus Material nicht für Materialien, die als versiegelt markiert sind. Tage ohne Messung zählen einfach. Das Filament sollte im selben Raum wie die Waage lagern.",
    "Humid days count more, dry ones less: the day's mean humidity divided by 50 %, between half a day and two days. Only for filament in the room air: in the material mode not for materials marked as sealed. Days without a measurement count as one. The filament should be kept in the same room as the scale.",
    "Les jours humides comptent davantage, les jours secs moins : l'humidité moyenne du jour divisée par 50 %, entre une demi-journée et deux jours. Uniquement pour le filament à l'air ambiant : en mode matériau, pas pour les matériaux marqués comme stockés sous vide. Les jours sans mesure comptent pour un. Le filament doit être stocké dans la même pièce que la balance." },  // STR_W_DRY_CLIMATE_NOTE
  { "Letzte 30 Tage: %d %% im Mittel, ein Tag zählt wie %.2f",
    "Last 30 days: %d %% on average, a day counts as %.2f",
    "30 derniers jours : %d %% en moyenne, un jour compte pour %.2f" },  // STR_W_DRY_CLIMATE_RECENT_FMT
  { "Noch kein gemessener Tag, bis dahin zählt jeder Tag einfach.",
    "No measured day yet; until then every day counts as one.",
    "Aucun jour mesuré pour l'instant ; d'ici là, chaque jour compte pour un." },  // STR_W_DRY_CLIMATE_NO_DAYS
  { "Die Trocknungserinnerung färbt bei jeder Spule das Trocknungsdatum: grün, gelb ab der ersten Schwelle, rot ab der zweiten. Gezählt werden die Tage seit dem letzten Trocknen.\n\nMaterial: Jedes Material hat eigene Schwellen, einstellbar im Browser. Lagert ein Material versiegelt, werden seine Schwellen mit dem Faktor für versiegelte Lagerung multipliziert.\n\nManuell: Zwei Schwellen für alle Spulen, hier zum Antippen.",
    "The drying reminder colours the drying date of every spool: green, yellow from the first threshold, red from the second. It counts the days since the last drying.\n\nMaterial: every material has its own thresholds, set in the browser. A material stored sealed has its thresholds multiplied by the factor for sealed storage.\n\nManual: two thresholds for every spool, set here with a tap.",
    "Le rappel de séchage colore la date de séchage de chaque bobine : vert, jaune dès le premier seuil, rouge dès le second. Il compte les jours depuis le dernier séchage.\n\nMatériau : chaque matériau a ses propres seuils, réglables dans le navigateur. Pour un matériau stocké sous vide, ses seuils sont multipliés par le facteur de stockage sous vide.\n\nManuel : deux seuils pour toutes les bobines, réglables ici d'un appui." },  // STR_DRY_HELP
  { "Die Trocknungserinnerung färbt bei jeder Spule das Trocknungsdatum: grün, gelb ab der ersten Schwelle, rot ab der zweiten. Gezählt werden die Tage seit dem letzten Trocknen.\n\nMaterial: Jedes Material hat eigene Schwellen, einstellbar im Browser. Lagert ein Material versiegelt, werden seine Schwellen mit dem Faktor für versiegelte Lagerung multipliziert.\n\nManuell: Zwei Schwellen für alle Spulen, hier zum Antippen.\n\nRaumklima einrechnen: Mit dem Klimasensor zählt jeder Tag nach seiner mittleren Luftfeuchte. 50 % zählt als ein Tag. Bei 60 % zählen 5 Tage wie 6, bei 40 % wie 4. Höchstens zählt ein Tag doppelt, mindestens halb. Tage ohne Messung zählen als ein Tag, daher wirkt das Klima erst nach und nach. Im Modus Material gilt es nur für Materialien, die nicht versiegelt lagern, im Modus Manuell für alle Spulen. Das Filament sollte im selben Raum wie die Waage lagern.",
    "The drying reminder colours the drying date of every spool: green, yellow from the first threshold, red from the second. It counts the days since the last drying.\n\nMaterial: every material has its own thresholds, set in the browser. A material stored sealed has its thresholds multiplied by the factor for sealed storage.\n\nManual: two thresholds for every spool, set here with a tap.\n\nCount room climate: with the climate sensor, every day counts by its mean humidity. At 50 % a day counts as one. At 60 %, 5 days count as 6; at 40 %, as 4. A day counts at most double and at least half. Days without a measurement count as one day, so the climate shows its effect only over time. In the material mode it applies only to materials not stored sealed, in the manual mode to every spool. The filament should be kept in the same room as the scale.",
    "Le rappel de séchage colore la date de séchage de chaque bobine : vert, jaune dès le premier seuil, rouge dès le second. Il compte les jours depuis le dernier séchage.\n\nMatériau : chaque matériau a ses propres seuils, réglables dans le navigateur. Pour un matériau stocké sous vide, ses seuils sont multipliés par le facteur de stockage sous vide.\n\nManuel : deux seuils pour toutes les bobines, réglables ici d'un appui.\n\nClimat ambiant compris : avec le capteur, chaque jour compte selon son humidité moyenne. À 50 %, un jour compte pour un. À 60 %, 5 jours comptent pour 6 ; à 40 %, pour 4. Un jour compte au plus double et au moins pour moitié. Les jours sans mesure comptent pour un jour, l'effet du climat n'apparaît donc que peu à peu. En mode matériau, cela ne concerne que les matériaux non stockés sous vide ; en mode manuel, toutes les bobines. Le filament doit être stocké dans la même pièce que la balance." },  // STR_DRY_HELP_CLIMATE
  { "Modus",                                "Mode",                                 "Mode" },  // STR_W_DRY_MODE
  { "Kein Ampelsignal am Trocknungsdatum.", "No traffic light on the drying date.",
    "Aucun code couleur sur la date de séchage." },  // STR_W_DRY_MODE_OFF_HINT
  { "Jedes Material mit eigenen Schwellen, in der Tabelle darunter.",
    "Every material with its own thresholds, in the table below.",
    "Chaque matériau avec ses propres seuils, dans le tableau ci-dessous." },  // STR_W_DRY_MODE_MAT_HINT
  { "Zwei Schwellen für alle Spulen.", "Two thresholds for every spool.",
    "Deux seuils pour toutes les bobines." },  // STR_W_DRY_MODE_MAN_HINT
  { "Nachricht",                       "Message",                         "Message" },  // STR_TV_MESSAGE
  { "Dritte Farbe",                    "Third colour",                    "3e couleur" },  // STR_W_TAG_COLOR3
  { "TigerTag",                        "TigerTag",                        "TigerTag" },  // STR_TW_FMT_TIGERTAG
  { "Nach jedem gesendeten Gewicht („Gewicht updaten“)",
    "After every weight sent (\"Update Weight\")",
    "Après chaque poids envoyé (« Envoyer le poids »)" },  // STR_W_TAGOPT_TTW
  { "Nur eigene Tags", "Own tags only",  "Mes tags seuls" },  // STR_TTW_OWN
  { "Alle TigerTags",  "Every TigerTag", "Tout TigerTag" },  // STR_TTW_ALL
  { "Der TigerTag ist nicht mit dieser Spule verknüpft. Das Gewicht steht im "
    "Backend, der Tag bleibt, wie er ist.",
    "The TigerTag is not linked to this spool. The weight is in the backend; "
    "the tag stays as it is.",
    "Le TigerTag n'est pas lié à cette bobine. Le poids est dans le backend ; le tag reste tel quel." },  // STR_TTW_FAIL_SPOOL
  { "Beim Verknüpfen schreiben", "Write when linking",
    "Écrire à la liaison" },  // STR_TW_ROW_AFTER_LINK
  { "Nur verknüpfen, der Tag bleibt, wie er ist", "Link only, the tag stays as it is",
    "Lier seulement, le tag reste tel quel" },  // STR_TWM_OFF_SUB
  { "Vor jedem Schreiben nachfragen", "Ask before every write",
    "Demander avant chaque écriture" },  // STR_TWM_ASK_SUB
  { "Sofort schreiben, ohne Rückfrage", "Write straight away, without asking",
    "Écrire aussitôt, sans question" },  // STR_TWM_ALWAYS_SUB
  { "FilaMan und OpenSpool-Leser, ab NTAG215", "FilaMan and OpenSpool readers, NTAG215 and up",
    "FilaMan et lecteurs OpenSpool, dès NTAG215" },  // STR_TWF_OPENSPOOL_SUB
  { "Wie OpenSpool, unter FilaMans Namen, ab NTAG215", "As OpenSpool, under FilaMan's name, NTAG215 and up",
    "Comme OpenSpool, au nom de FilaMan, dès NTAG215" },  // STR_TWF_FILAMAN_SUB
  { "TigerTag-Apps und -Drucker, ab NTAG213", "TigerTag apps and printers, NTAG213 and up",
    "Applis et imprimantes TigerTag, dès NTAG213" },  // STR_TWF_TIGERTAG_SUB
  { "Anycubic ACE Pro, ab NTAG213", "Anycubic ACE Pro, NTAG213 and up",
    "Anycubic ACE Pro, dès NTAG213" },  // STR_TWF_ACE_SUB
  { "Gilt auch beim Schreiben in der Tag-Ansicht. Die Tag-Seite im Browser startet damit.",
    "Also used when writing from the tag view. The tag page in the browser starts from it.",
    "Vaut aussi dans la vue du tag. La page Tags du navigateur part de ce format." },  // STR_TWF_FOOTER
  { "Restgewicht auf TigerTag", "Remaining weight to TigerTag",
    "Poids restant sur TigerTag" },  // STR_TTW_ROW
  { "Der Tag bleibt, wie er ist", "The tag stays as it is",
    "Le tag reste tel quel" },  // STR_TTW_OFF_SUB
  { "Tags, die die Waage für die Spule schrieb", "Tags the scale wrote for the spool",
    "Tags écrits par la balance pour la bobine" },  // STR_TTW_OWN_SUB
  { "Auch Tags ab Werk, etwa von eSun oder Sunlu", "Factory tags too, from eSun or Sunlu",
    "Aussi les tags d'usine, eSun ou Sunlu" },  // STR_TTW_ALL_SUB
  { "Nach jedem gesendeten Gewicht schreibt die Waage das Restgewicht auf den aufgelegten "
    "TigerTag, in das Feld, das die TigerTag-Apps als Restmenge zeigen. Nur dieses "
    "Feld wird geschrieben, eine Echtheitssignatur des Herstellers bleibt gültig.\n\n"
    "Nur eigene: Tags, die die Waage selbst für genau diese Spule geschrieben hat.\n\n"
    "Alle: auch Tags ab Werk, sofern die Spule im Backend mit dem Tag verknüpft ist.\n\n"
    "Geschrieben wird nur, wenn der Tag seine Menge in Gramm angibt und das "
    "Leergewicht der Spule bekannt ist. Ein zweiter Tag der Spule behält seinen Wert.",
    "After every weight it sends, the scale writes the remaining weight onto the TigerTag on "
    "the reader, into the field the TigerTag apps show as the remaining amount. Only "
    "that field is written; a maker's signature of authenticity stays valid.\n\n"
    "Own tags only: tags the scale wrote itself for exactly this spool.\n\n"
    "Every TigerTag: factory tags as well, as long as the spool is linked to the tag "
    "in the backend.\n\n"
    "Nothing is written unless the tag states its amount in grams and the empty spool "
    "weight is known. A second tag of the spool keeps its value.",
    "Après chaque poids envoyé, la balance écrit le poids restant sur le TigerTag posé sur le lecteur, dans le champ que les applications TigerTag affichent comme quantité restante. Seul ce champ est écrit ; une signature d'authenticité du fabricant reste valide.\n\nMes tags seuls : les tags que la balance a écrits elle-même pour cette bobine précise.\n\nTout TigerTag : aussi les tags d'usine, à condition que la bobine soit liée au tag dans le backend.\n\nRien n'est écrit si le tag n'indique pas sa quantité en grammes ou si le poids de la bobine vide est inconnu. Un second tag de la bobine garde sa valeur." },  // STR_TTW_INFO
  { "Tags lesen", "Read tags", "Lire les tags" },  // STR_TAGS_READ_TITLE
  { "OpenSpool, TigerTag, Anycubic ACE und OpenPrintTag liest die Waage immer, das "
    "kostet nichts. Creality- und Snapmaker-Tags sind MIFARE-Tags mit eigenen "
    "Schlüsseln. Diese an jedem unbekannten Tag auszuprobieren, verzögert neue "
    "Bambu-Tags, darum lassen sie sich hier einstellen.\n\n"
    "Automatisch: Die Schlüssel gehen nur an einen Tag, der die Bambu-Schlüssel "
    "abgelehnt hat. Ab dem ersten erkannten Tag gilt An.\n\n"
    "An: Jeder neue Tag wird damit versucht.\n\n"
    "Aus: nie. Solche Tags lassen sich trotzdem über ihre UID verknüpfen.",
    "OpenSpool, TigerTag, Anycubic ACE and OpenPrintTag are always read, at no cost. "
    "Creality and Snapmaker tags are MIFARE tags with keys of their own. Trying those "
    "on every unknown tag slows down new Bambu tags, which is why they can be set "
    "here.\n\n"
    "Automatic: the keys only go to a tag that has refused the Bambu keys. From the "
    "first tag recognised on, it works as On.\n\n"
    "On: every new tag is tried with them.\n\n"
    "Off: never. Such tags can still be linked by their UID.",
    "OpenSpool, TigerTag, Anycubic ACE et OpenPrintTag sont toujours lus, sans aucun coût. Les tags Creality et Snapmaker sont des tags MIFARE avec leurs propres clés. Les essayer sur chaque tag inconnu ralentit les nouveaux tags Bambu ; c'est pourquoi ils se règlent ici.\n\nAutomatique : les clés ne sont envoyées qu'à un tag qui a refusé les clés Bambu. À partir du premier tag reconnu, la balance fonctionne comme en mode Activé.\n\nActivé : chaque nouveau tag est essayé avec ces clés.\n\nDésactivé : jamais. Ces tags restent liables par leur UID." },  // STR_TAGS_READ_INFO
  { "Creality CFS", "Creality CFS",
    "Creality CFS" },  // STR_TR_ROW_CREALITY
  { "Snapmaker", "Snapmaker",
    "Snapmaker" },  // STR_TR_ROW_SNAPMAKER
  { "Sobald einer erkannt ist, bisher keiner", "Once one is recognised, none so far",
    "Dès qu'un tag est reconnu, aucun jusqu'ici" },  // STR_TRM_AUTO_UNSEEN
  { "Einer wurde erkannt, liest wie An", "One was recognised, reads as On",
    "Un tag reconnu, lit comme Activé" },  // STR_TRM_AUTO_SEEN
  { "Immer, neue Tags brauchen etwas länger", "Always, new tags take a little longer",
    "Toujours, les nouveaux tags sont plus lents" },  // STR_TRM_ON_SUB
  { "Nie, nur über die UID verknüpfbar", "Never, linkable by UID only",
    "Jamais, liable par UID seulement" },  // STR_TRM_OFF_SUB
  { "Creality, Snapmaker: %s", "Creality, Snapmaker: %s",
    "Creality, Snapmaker : %s" },  // STR_TR_SUMMARY_SAME
  { "Creality %s, Snapmaker %s", "Creality %s, Snapmaker %s",
    "Creality %s, Snapmaker %s" },  // STR_TR_SUMMARY
  { "Harz (Resin)", "Resin",
    "Résine" },  // STR_TT_TYPE_RESIN
  { "Kein Filament", "Not filament",
    "Autre type" },  // STR_TT_TYPE_OTHER
  { "TigerTag ab Werk", "Factory TigerTag",
    "TigerTag d'usine" },  // STR_TT_MAKER_TITLE
  { "Dieser TigerTag trägt die Echtheitssignatur des Herstellers. Überschreiben "
    "oder Löschen entfernt sie für immer. Verknüpfen geht auch ohne Schreiben.",
    "This TigerTag carries the maker's signature of authenticity. Overwriting or "
    "erasing removes it for good. Linking works without writing.",
    "Ce TigerTag porte la signature d'authenticité du fabricant. L'écraser ou l'effacer la supprime définitivement. On peut le lier sans écrire." },  // STR_TT_MAKER_HINT
  { "Tags auf der Spule aktuell halten", "Keep the spool's tags up to date",
    "Garder les tags de la bobine à jour" },  // STR_TW_SECT_KEEP
  { "WLAN | Gerätename", "WiFi | Device name",
    "WiFi | Nom de l'appareil" },  // STR_W_SEC_CONN_SUB
  { "Tags | Waage | Listen", "Tags | Scale | Lists",
    "Tags | Balance | Listes" },  // STR_W_SEC_SCALE_SUB
  { "Aufwachen | Anzeige", "Waking | Display",
    "Réveil | Affichage" },  // STR_W_SEC_DISPLAY_SUB
  { "Zeitzone | NFC-Reset", "Time zone | NFC reset",
    "Fuseau horaire | Réinit. NFC" },  // STR_W_SEC_SYSTEM_SUB
  { "Aufwachen",                         "Waking",                           "Réveil" },  // STR_W_C_WAKE
  { "Prüft, ob der Reset-Draht des PN532 an Pin 7 (RSTPDN) sitzt. Der Leser ist dabei einen Moment aus, die Waage zeigt das Ergebnis ebenfalls.",
    "Checks whether the PN532's reset wire sits on pin 7 (RSTPDN). The reader is off for a moment, and the scale shows the result as well.",
    "Vérifie si le fil de réinitialisation du PN532 est sur la broche 7 (RSTPDN). Le lecteur est éteint un instant, et la balance affiche aussi le résultat." },  // STR_W_NFCRST_NOTE
  { "Jetzt prüfen", "Check now", "Vérifier maintenant" },  // STR_W_NFCRST_RUN
  { "Nur für einen PN532. Dieser Leser ist ein PN7160, den Pin 7 ein- und ausschaltet.",
    "Only for a PN532. This reader is a PN7160, which pin 7 switches on and off.",
    "Uniquement pour un PN532. Ce lecteur est un PN7160, que la broche 7 allume et éteint." },  // STR_W_NFCRST_PN7160
  { "Anzeigen", "Show", "Afficher" },  // STR_W_LOG_SHOW
  { "Alles für eine Fehlersuche, auch jeder Knopfdruck. Ohne die Spur, welcher Bildschirm wann aufging.",
    "Everything a fault report needs, every button press included. Without the trace of which screen opened when.",
    "Tout ce qu'il faut pour un rapport d'erreur, chaque appui sur un bouton compris. Sans la trace des écrans ouverts." },  // STR_W_LOG_LVL_MIN_SUB
  { "Wie Minimal, dazu welcher Bildschirm wann aufging. Reicht für fast jede Fehlermeldung.",
    "As Minimal, plus which screen opened when. Enough for almost every bug report.",
    "Comme Minimal, plus la trace des écrans ouverts. Suffit pour presque tout rapport de bug." },  // STR_W_LOG_LVL_NORM_SUB
  { "Dazu Einzelschritte und Speicherstände, rund vier von fünf Zeilen. Nur, wenn danach gefragt wird: füllt den Speicher schnell.",
    "Adds single steps and memory readings, about four lines in five. Only when asked for: it fills the storage fast.",
    "Ajoute les étapes détaillées et l'état de la mémoire, environ quatre lignes sur cinq. Seulement sur demande : remplit vite le stockage." },  // STR_W_LOG_LVL_VERB_SUB
  { "Leser antwortet nicht", "Reader not answering", "Lecteur sans réponse" },  // STR_NFCRST_NOREADER_TITLE
  { "Der Leser hat nach dem Test nicht geantwortet. Das sagt nichts über den Reset-Draht: Prüfe Kabel und Stecker und versuche es noch einmal. Der bisherige Befund bleibt.",
    "The reader did not answer after the check. That says nothing about the reset wire: check the cable and the connector and try again. The earlier verdict stays.",
    "Le lecteur n'a pas répondu après le test. Cela ne dit rien du fil de réinitialisation : vérifiez le câble et le connecteur, puis réessayez. Le résultat précédent est conservé." },  // STR_NFCRST_NOREADER_TEXT
  { "Die Waage ist gerade beschäftigt. Bitte gleich noch einmal versuchen.",
    "The scale is busy right now. Please try again in a moment.",
    "La balance est occupée. Veuillez réessayer dans un instant." },  // STR_W_NFCRST_BUSY
  { "Bei Aus wirkt der Umfang nur noch aufs Sitzungsprotokoll unten: Ausführlich legt dort die Zusatzzeilen ab.",
    "With Off, the scope only affects the session log below: Verbose adds its extra lines there.",
    "Sur Désactivé, le niveau n'agit plus que sur le journal de session ci-dessous : Détaillé y ajoute ses lignes supplémentaires." },  // STR_W_LOG_LVL_OFF_NOTE
  { "MIFARE Classic, als Creality CFS beschreibbar", "MIFARE Classic, writable as Creality CFS",
    "MIFARE Classic, inscriptible en Creality CFS" },  // STR_W_TAG_KIND_CFS
  { "Nur lesbar. Ist der Tag leer, beschreibt ihn die Waage als Creality CFS, sobald unter %s > %s „%s“ gewählt ist.",
    "Read only. If the tag is blank, the scale writes it as Creality CFS once %s > %s is set to \"%s\".",
    "Lecture seule. Si le tag est vierge, la balance l'écrit en Creality CFS dès que %s > %s est sur « %s »." },  // STR_W_CFS_OFF
  { "Ein CFS-Tag wird beim Schreiben immer mit der Spule verknüpft, wie an der Waage.",
    "A CFS tag is always linked to the spool when it is written, as on the scale.",
    "Un tag CFS est toujours lié à la bobine lors de l'écriture, comme sur la balance." },  // STR_W_CFS_LINK_NOTE
  { "Der Tag hat sich seit der Frage geändert. Nichts geschrieben, bitte noch einmal auf „Tag beschreiben“ drücken.",
    "The tag has changed since the question. Nothing was written; press \"Write tag\" again.",
    "Le tag a changé depuis la question. Rien n'a été écrit : appuyez à nouveau sur « Écrire le tag »." },  // STR_W_CFS_CHANGED
  { "Dieser Tag lässt sich nicht als Creality CFS beschreiben. Nichts geschrieben.",
    "This tag cannot be written as Creality CFS. Nothing was written.",
    "Ce tag ne peut pas être écrit en Creality CFS. Rien n'a été écrit." },  // STR_W_CFS_REFUSED
  { "Ein CFS-Tag wird erst verschoben und danach beschrieben: nach dem Verschieben noch einmal auf „Tag beschreiben“ drücken.",
    "A CFS tag is moved first and written afterwards: press \"Write tag\" again once it has moved.",
    "Un tag CFS est d'abord déplacé, puis écrit : une fois déplacé, appuyez à nouveau sur « Écrire le tag »." },  // STR_W_CFS_MOVE_NOTE
  { "Der Tag ließ sich nicht öffnen: Er ist nicht leer, oder er lag zu schwach auf. Spule ruhig auflegen und noch einmal versuchen.",
    "The tag would not open: it is not blank, or it lay too weakly on the reader. Put the spool down steadily and try again.",
    "Le tag ne s'est pas ouvert : il n'est pas vierge, ou il était mal posé sur le lecteur. Posez la bobine bien à plat et réessayez." },  // STR_W_CFS_WEAK
  { "Das Format hier gilt nur für dieses Schreiben. Dauerhaft änderst du es unter",
    "The format here is for this write only. To change it for good, go to",
    "Le format choisi ici ne vaut que pour cette écriture. Pour le changer durablement :" },  // STR_W_TAG_FMT_ONCE
  { "Creality-Material", "Creality material", "Matériau Creality" },  // STR_W_TAG_CODE_CR
  { "Dieses Format speichert Marke und Material nur als Nummer aus seinem eigenen Katalog. Steht die Spule dort nicht drin, kommt ein allgemeiner Eintrag auf den Tag, etwa „Generic PETG“ oder keine Marke.",
    "This format keeps brand and material only as a number from its own catalogue. A spool missing there goes onto the tag as a generic entry, such as \"Generic PETG\" or no brand.",
    "Ce format ne conserve la marque et le matériau que sous forme de numéro de son propre catalogue. Une bobine absente de celui-ci est écrite comme une entrée générique, par exemple « Generic PETG » ou sans marque." },  // STR_W_TAG_CATALOG_NOTE
  { "Im eigenen Netz, kostenlos", "On your own network, free",
    "Sur votre réseau, gratuit" },  // STR_W_BACKEND_ROW_LOCAL
  { "Online, ohne eigenen Server", "Online, no server of your own",
    "En ligne, sans votre serveur" },  // STR_W_BACKEND_ROW_ONLINE
  { "Auf spooly.eu anmelden.", "Sign in on spooly.eu.",
    "Connectez-vous sur spooly.eu." },  // STR_W_SPOOLY_KEY_STEP1
  { "Einstellungen › Drucker & Geräte › Geräte & Schlüssel öffnen.",
    "Open Settings › Printers & devices › Devices & keys.",
    "Ouvrez Paramètres › Imprimantes et appareils › Appareils et clés." },  // STR_W_SPOOLY_KEY_STEP2
  { "Einen neuen Schlüssel der Art „Waage“ anlegen und hier einfügen.",
    "Create a new key of the type “Scale” and paste it here.",
    "Créez une nouvelle clé de type « Balance » et collez-la ici." },  // STR_W_SPOOLY_KEY_STEP3
  { "Im eigenen Netz, kostenlos", "On your own network, free",
    "Sur votre réseau, gratuit" },  // STR_BACKEND_ROW_LOCAL
  { "Online, ohne eigenen Server", "Online, no server of your own",
    "En ligne, sans votre serveur" },  // STR_BACKEND_ROW_ONLINE
  { "Pro-Abo",                     "Pro plan",                      "Offre Pro" },  // STR_BACKEND_PRO_PLAN
  { "Schlüssel in %s anlegen",     "Create a key in %s",            "Créer une clé dans %s" },  // STR_SETUP_KEY_MAKE
  { "Einstellungen " LV_SYMBOL_RIGHT " Drucker & Geräte " LV_SYMBOL_RIGHT " Geräte & Schlüssel",
    "Settings " LV_SYMBOL_RIGHT " Printers & devices " LV_SYMBOL_RIGHT " Devices & keys",
    "Paramètres  Imprimantes et appareils  Appareils et clés" },  // STR_SETUP_SPOOLY_PATH
  { "Neuer Schlüssel der Art \"Waage\"", "New key of the type \"Scale\"",
    "Nouvelle clé de type « Balance »" },  // STR_SETUP_SPOOLY_KIND
  { "Im Browser eintragen", "Enter it in the browser",
    "La saisir dans le navigateur" },  // STR_SETUP_KEY_ENTER
  { "Einrichtung der Waage, Schritt %d von %d: Trag unten die Zugangsdaten ein und tippe danach an der Waage auf Weiter.",
    "Setting up the scale, step %d of %d: enter the credentials below, then tap Next on the scale.",
    "Configuration de la balance, étape %d sur %d : saisissez les identifiants ci-dessous, puis touchez Suivant sur la balance." },  // STR_W_SETUP_BANNER
  { "Farben der Waage und dieser Weboberfläche", "Colours of the scale and this web interface",
    "Couleurs de la balance et de cette interface web" },  // STR_W_SEC_THEME_SUB
  { "Die Waage startet neu in den Farben von %s.",
    "The scale restarts in the colours of %s.",
    "La balance redémarre aux couleurs de %s." },  // STR_SETUP_DONE_COLOURS
  { "Ohne QR-Code", "No QR code",
    "Sans code QR" },  // STR_QR_OFF_TITLE
  { "Passt nicht auf %s.", "Too large for %s.",
    "Dépasse %s." },  // STR_QR_OFF_STOCK
  { "Mit Anordnung %s passt er.", "It fits with the %s arrangement.",
    "Tient avec la disposition %s." },  // STR_QR_FIX_PRESET
  { "Hochkant passt er.", "It fits in portrait.",
    "Tient en portrait." },  // STR_QR_FIX_UPRIGHT
  { "Quer passt er.", "It fits in landscape.",
    "Tient en paysage." },  // STR_QR_FIX_FLAT
  { "Dafür braucht es ein größeres Etikett.", "It needs a larger label.",
    "Il faut une étiquette plus grande." },  // STR_QR_FIX_LARGER
  { "Gedruckt, ohne QR-Code", "Printed without QR code",
    "Imprimé sans code QR" },  // STR_PRN_DONE_NO_QR
  { "Akku",
    "Battery",
    "Batterie" },  // STR_W_C_BATTERY
  { "Akkuwächter",
    "Fuel gauge",
    "Jauge de batterie" },  // STR_W_R_BAT_CHIP
  { "Ladestand",
    "Charge",
    "Charge" },  // STR_W_R_BAT_CHARGE
  { "ruht",
    "resting",
    "au repos" },  // STR_W_S_BAT_RESTING
  { "lädt",
    "charging",
    "en charge" },  // STR_W_S_BAT_CHARGING
  { "entlädt",
    "discharging",
    "en décharge" },  // STR_W_S_BAT_DISCHARGING
  { "voll",
    "full",
    "pleine" },  // STR_W_S_BAT_FULL
  { "Spannung",
    "Voltage",
    "Tension" },  // STR_W_R_BAT_VOLTAGE
  { "Strom",
    "Current",
    "Courant" },  // STR_W_R_BAT_CURRENT
  { "Änderungsrate",
    "Rate of change",
    "Taux de variation" },  // STR_W_R_BAT_RATE
  { "Temperatur",
    "Temperature",
    "Température" },  // STR_W_R_BAT_TEMP
  { "Restlaufzeit",
    "Time left",
    "Autonomie" },  // STR_W_R_BAT_TO_EMPTY
  { "Voll in",
    "Full in",
    "Pleine dans" },  // STR_W_R_BAT_TO_FULL
  { "Restladung",
    "Charge left",
    "Charge restante" },  // STR_W_R_BAT_REMAINING
  { "%d von %d mAh",
    "%d of %d mAh",
    "%d sur %d mAh" },  // STR_W_S_BAT_MAH_OF
  { "Zustand",
    "Health",
    "État" },  // STR_W_R_BAT_HEALTH
  { "%d %%, %d Zyklen",
    "%d %%, %d cycles",
    "%d %%, %d cycles" },  // STR_W_S_BAT_HEALTH
  { "Schätzwerte bis zum ersten vollen Lade- und Entladezyklus, danach kennt der Akkuwächter die Zelle.",
    "Estimates until the first full charge and discharge, after that the fuel gauge knows the cell.",
    "Valeurs estimées jusqu'au premier cycle complet de charge et de décharge, ensuite la jauge connaît la cellule." },  // STR_W_BAT_LEARN_NOTE
  { "Dieser Akkuwächter misst keinen Strom. Die Restlaufzeit folgt der Änderungsrate und schwankt deshalb.",
    "This fuel gauge measures no current. The time left follows the charge rate and therefore varies.",
    "Cette jauge ne mesure pas le courant. L'autonomie suit le taux de charge et varie donc." },  // STR_W_BAT_RATE_NOTE
  { "Speicher",
    "Storage",
    "Stockage" },  // STR_W_C_STORAGE
  { "%d von %d Spulen gezeigt - fehlt eine? Per Spool-ID verknüpfen",
    "%d of %d spools shown - missing one? Use Spool-ID",
    "%d bobines sur %d affichées - absente ? Liez-la par son ID" },  // STR_LIST_SHOWN_OF
  { "Wägezelle",
    "Load cell",
    "Capteur de pesée" },  // STR_LOAD_CELL
  { "Nicht eingestellt",
    "Not set",
    "Non réglé" },  // STR_LOAD_CELL_NOT_SET
  { "%u kg",
    "%u kg",
    "%u kg" },  // STR_LOAD_CELL_KG
  { "Empfohlen in der Bauanleitung",
    "Recommended in the build guide",
    "Conseillé par le guide" },  // STR_LOAD_CELL_RECOMMENDED
  { "Die Nennlast steht auf der Zelle. Hinweis ab 100 %, kein Speichern über 120 %.",
    "The rated load is printed on the cell. A notice from 100 %, nothing saved above 120 %.",
    "Valeur inscrite sur le capteur. Avis dès 100 %, rien d'enregistré après 120 %." },  // STR_LOAD_CELL_FOOTER
  { "Nennlast %s",
    "Rated load %s",
    "Nominal %s" },  // STR_LOAD_CELL_SUB
  { "Nicht eingestellt, keine Prüfung",
    "Not set, nothing checked",
    "Non réglé, aucun contrôle" },  // STR_LOAD_CELL_SUB_NONE
  { "Die Nennlast steht auf dem Aufkleber der Wägezelle, beim YZC-133 meist 1, 2, 3, 5, 10 oder 20 kg.\n\n"
    "Ab der Nennlast (100 %) zeigt die Waage einen Hinweis und speichert weiter. Über 120 %, der sicheren Überlast laut Datenblatt, gilt das Gewicht als außerhalb des Messbereichs und wird nicht gespeichert, weder von Hand noch automatisch. Darüber kann sich die Zelle dauerhaft verbiegen.\n\n"
    "Gezählt wird die ganze Last auf der Zelle seit der Kalibrierung, auch wenn TARE sie auf 0 g gestellt hat. Dafür muss die Waage einmal mit dieser Firmware kalibriert sein, bis dahin zählt sie ab dem letzten TARE.\n\n"
    "Nicht eingestellt: keine Prüfung, wie bisher.",
    "The rated load is on the load cell's label, on a YZC-133 usually 1, 2, 3, 5, 10 or 20 kg.\n\n"
    "From the rated load (100 %) on, the scale shows a notice and still saves. Above 120 %, the safe overload in the datasheet, the weight counts as out of range and is not saved, neither by hand nor automatically. Beyond that the cell can bend for good.\n\n"
    "What counts is the whole load on the cell since the calibration, even when TARE has set it to 0 g. For that the scale has to be calibrated once with this firmware; until then it counts from the last TARE.\n\n"
    "Not set: nothing is checked, as before.",
    "Elle figure sur l'étiquette du capteur ; YZC-133 : souvent 1, 2, 3, 5, 10 ou 20 kg.\n\nDès la charge nominale (100 %), la balance affiche un avis et enregistre toujours. Au-delà de 120 %, la surcharge sûre de la fiche technique, le poids est hors plage et n'est pas enregistré, ni à la main ni automatiquement. Au-delà, le capteur peut se déformer pour de bon.\n\nCompte toute la charge sur le capteur depuis l'étalonnage, même si TARE l'a ramenée à 0 g. Il faut pour cela un étalonnage avec ce firmware ; avant, elle compte depuis le dernier TARE.\n\nNon réglé : aucun contrôle, comme avant." },  // STR_LOAD_CELL_INFO
  { "Nennlast laut Aufkleber. Hinweis ab 100 %, über 120 % wird nichts gespeichert.",
    "Rated load from the label. A notice from 100 %, nothing saved above 120 %.",
    "Charge nominale de l'étiquette. Avis dès 100 %, rien d'enregistré au-delà de 120 %." },  // STR_W_LOAD_CELL_HINT
  { "Überlast - Wägezelle über Nennlast",
    "Overload - load cell over rated load",
    "Surcharge - au-delà du nominal" },  // STR_DIAG_LOAD_NOTICE_BANNER
  { "Wägezelle an der Nennlast",
    "Load cell at its rated load",
    "Capteur à sa charge nominale" },  // STR_DIAG_LOAD_NOTICE_TITLE
  { "Auf der Wägezelle liegt ihre Nennlast oder mehr. Das Gewicht wird weiter angezeigt und gespeichert, ist am Rand des Messbereichs aber weniger genau.\n\n"
    "Über 120 %% der Nennlast speichert die Waage kein Gewicht mehr.\n\n"
    "Ist die falsche Größe eingestellt, ändere sie unter Spulen & Waage, Wägezelle.",
    "The load cell carries its rated load or more. The weight is still shown and saved, but at the edge of the range it is less accurate.\n\n"
    "Above 120 %% of the rated load the scale saves no weight any more.\n\n"
    "If the wrong size is set, change it under Spools & scale, Load cell.",
    "Le capteur de pesée porte sa charge nominale ou plus. Le poids est toujours affiché et enregistré, mais en limite de plage il est moins précis.\n\nAu-delà de 120 %% du nominal, plus aucun poids n'est enregistré.\n\nMauvaise taille ? Changez-la dans Bobines et balance, Capteur de pesée." },  // STR_DIAG_LOAD_NOTICE_TEXT
  { "Außer Messbereich - nicht gespeichert",
    "Out of range - weight not saved",
    "Hors plage - poids non enregistré" },  // STR_DIAG_LOAD_OVER_BANNER
  { "Wägezelle überlastet",
    "Load cell overloaded",
    "Capteur surchargé" },  // STR_DIAG_LOAD_OVER_TITLE
  { "Auf der Wägezelle liegen mehr als 120 %% ihrer Nennlast, die sichere Überlast laut Datenblatt. Darüber kann sich die Zelle dauerhaft verbiegen.\n\n"
    "Das Gewicht ist außerhalb des Messbereichs und wird nicht gespeichert, weder von Hand noch automatisch.\n\n"
    "Nimm die Spule ab. Ist die falsche Größe eingestellt, ändere sie unter Spulen & Waage, Wägezelle.",
    "The load cell carries more than 120 %% of its rated load, the safe overload in the datasheet. Beyond that the cell can bend for good.\n\n"
    "The weight is out of range and is not saved, neither by hand nor automatically.\n\n"
    "Take the spool off. If the wrong size is set, change it under Spools & scale, Load cell.",
    "Le capteur porte plus de 120 %% de sa charge nominale, la surcharge sûre de sa fiche technique. Au-delà, il peut se déformer pour de bon.\n\nLe poids est hors plage et n'est pas enregistré, ni à la main ni automatiquement.\n\nRetirez la bobine. Mauvaise taille réglée ? Changez-la dans Bobines et balance, Capteur de pesée." },  // STR_DIAG_LOAD_OVER_TEXT
  { "Nicht gespeichert",
    "Not saved",
    "Non enregistré" },  // STR_LOAD_REFUSED_TITLE
  { "Die Last liegt über 120 %% der Wägezelle (%s) und damit außerhalb ihres Messbereichs. Das Gewicht wurde nicht gespeichert.\n\n"
    "Nimm die Spule ab. Passt die Einstellung Wägezelle nicht zu deiner Zelle, ändere sie unter Spulen & Waage.",
    "The load is above 120 %% of the load cell (%s), outside the range it can measure. The weight was not saved.\n\n"
    "Take the spool off. If the load cell setting does not match your cell, change it under Spools & scale.",
    "La charge dépasse 120 %% du capteur (%s), hors de sa plage de mesure. Le poids n'a pas été enregistré.\n\nRetirez la bobine. Si le réglage Capteur de pesée ne convient pas, changez-le dans Bobines et balance." },  // STR_LOAD_REFUSED_TEXT
  { "Nennlast %s, neu kalibrieren",
    "Rated load %s, calibrate again",
    "Nominal %s, réétalonner" },  // STR_LOAD_CELL_SUB_NO_ZERO
  { "Die Nennlast steht auf dem Aufkleber der Zelle, die Bauanleitung empfiehlt 2 kg. Ab der Nennlast warnt die Waage, über 120 % wird nichts gespeichert. Später auch unter Spulen & Waage.",
    "The rated load is on the cell's label; the build guide recommends 2 kg. From the rated load the scale warns, above 120 %, nothing is saved. Later also under Spools & scale.",
    "La charge nominale figure sur l'étiquette du capteur ; le guide conseille 2 kg. Avis dès la charge nominale, rien d'enregistré au-delà de 120 %. Plus tard aussi dans Bobines et balance." },  // STR_SETUP_CELL_TEXT
};

StringID tagWriteResultString(uint8_t code) {
  switch (code) {
    case TW_OK:            return STR_TW_OK;
    case TW_ERR_NO_TAG:    return STR_TW_ERR_NO_TAG;
    case TW_ERR_NOT_NTAG:  return STR_TW_ERR_NOT_NTAG;
    case TW_ERR_BACKEND:   return STR_TW_ERR_BACKEND;
    case TW_ERR_SPACE:     return STR_TW_ERR_SPACE;
    case TW_ERR_OTHER_TAG: return STR_TW_ERR_OTHER_TAG;
    case TW_ERR_OTHER_TAG_WRITE: return STR_TW_ERR_OTHER_TAG_W;
    case TW_ERR_NOT_BLANK: return STR_TW_ERR_NOT_BLANK;
    default:               return STR_TW_ERR_WRITE;
  }
}

// Without this, a missing entry is not a compile error: every string from the
// gap onwards reads as the wrong one, in every language, and the only symptom
// is a UI that looks scrambled. That is what a merge produces when two
// branches both append here, and nothing else would catch it.
static_assert(sizeof(STRINGS) / sizeof(STRINGS[0]) == STR_COUNT,
              "STRINGS and the StringID enum are out of step");
