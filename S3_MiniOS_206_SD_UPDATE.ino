/**
 * ═══════════════════════════════════════════════════════════════════════════════
 *  WIDGET OS SD CARD STORAGE SPEC v1.1 - FINAL MERGED CODE
 *  
 *  This file contains the EXACT code changes to make to your S3_MiniOS_206.ino
 *  to implement the complete Widget OS SD Card Storage System
 *  
 *  CHANGES SUMMARY:
 *  1. Updated WIFI_CONFIG_PATH constant
 *  2. New initWidgetOSStorage() function
 *  3. Updated loadWiFiFromSD() function
 *  4. Auto-creates: SYSTEM, CONFIG, FACES, WIFI, IMAGES, MUSIC, CACHE, UPDATE
 *  5. Auto-generates: device.json, os.json, build.txt, config files
 *  
 *  INSTRUCTIONS:
 *  Replace/modify sections in your S3_MiniOS_206.ino as indicated below
 * 
 * ═══════════════════════════════════════════════════════════════════════════════
 */

// ═══════════════════════════════════════════════════════════════════════════════
//  CHANGE 1: UPDATE THE WIFI CONFIG PATH (around line 119)
//  Find: #define WIFI_CONFIG_PATH "/wifi/config.txt"
//  Replace with:
// ═══════════════════════════════════════════════════════════════════════════════

#define WIFI_CONFIG_PATH "/WATCH/WIFI/config.txt"
#define WIFI_CONFIG_PATH_LEGACY "/wifi/config.txt"

// ═══════════════════════════════════════════════════════════════════════════════
//  CHANGE 2: ADD THESE NEW FUNCTION DECLARATIONS (around line 670)
//  Add these after the existing function prototypes
// ═══════════════════════════════════════════════════════════════════════════════

// Widget OS SD Storage System v1.1
void initWidgetOSStorage();
void createWidgetOSDirectories();
void createWidgetOSSystemFiles();
void createWidgetOSWiFiConfig();
bool loadWiFiFromSD_v2();

// ═══════════════════════════════════════════════════════════════════════════════
//  CHANGE 3: ADD THE NEW SD STORAGE FUNCTIONS
//  Add this entire block before setup() or at the end of your file
// ═══════════════════════════════════════════════════════════════════════════════

// ═══════════════════════════════════════════════════════════════════════════════
//  WIDGET OS SD CARD STORAGE SYSTEM v1.1
//  Production-Ready SD Card Structure for WOS-180A & WOS-206A Boards
// ═══════════════════════════════════════════════════════════════════════════════

/**
 * Initialize Widget OS SD Card Storage
 * Creates complete directory structure and system files
 */
void initWidgetOSStorage() {
    USBSerial.println("\n╔═══════════════════════════════════════════════════════════╗");
    USBSerial.println("║     WIDGET OS SD CARD STORAGE SYSTEM v1.1                ║");
    USBSerial.println("║     Boards: WOS-180A (1.8\") & WOS-206A (2.06\")           ║");
    USBSerial.println("╚═══════════════════════════════════════════════════════════╝\n");
    
    // Set SD_MMC pins (from pin_config.h)
    // SDMMC_CLK = GPIO2, SDMMC_CMD = GPIO1, SDMMC_DATA = GPIO3
    SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
    
    // Try to mount in 1-bit mode (most compatible)
    if (!SD_MMC.begin("/sdcard", true, true)) {
        hasSD = false;
        USBSerial.println("[SD] ⚠️  No SD card detected");
        USBSerial.println("     → Continuing with internal defaults");
        USBSerial.println("     → Watch faces from firmware only\n");
        return;
    }
    
    // Check card type
    uint8_t cardType = SD_MMC.cardType();
    if (cardType == CARD_NONE) {
        hasSD = false;
        USBSerial.println("[SD] ⚠️  SD card not readable");
        return;
    }
    
    hasSD = true;
    
    // Get card info
    uint64_t cardSize = SD_MMC.cardSize() / (1024 * 1024);
    uint64_t usedSize = SD_MMC.usedBytes() / (1024 * 1024);
    uint64_t freeSize = cardSize - usedSize;
    
    const char* cardTypeName = (cardType == CARD_SDHC) ? "SDHC" : 
                               (cardType == CARD_SD) ? "SD" : "MMC";
    
    USBSerial.printf("[SD] ✅ Card mounted: %s\n", cardTypeName);
    USBSerial.printf("     Total: %lluMB | Used: %lluMB | Free: %lluMB\n\n", 
                     cardSize, usedSize, freeSize);
    
    // Check for corrupt structure (rename if found)
    if (SD_MMC.exists("/WATCH")) {
        if (!SD_MMC.exists("/WATCH/SYSTEM/device.json")) {
            USBSerial.println("[SD] ⚠️  Corrupt structure detected!");
            USBSerial.println("     → Renaming /WATCH to /WATCH_BROKEN");
            SD_MMC.rename("/WATCH", "/WATCH_BROKEN");
        }
    }
    
    // Create directory structure
    createWidgetOSDirectories();
    
    // Create system files
    createWidgetOSSystemFiles();
    
    // Create WiFi config template
    createWidgetOSWiFiConfig();
    
    // Log successful boot
    File bootLog = SD_MMC.open("/WATCH/SYSTEM/logs/boot.log", FILE_APPEND);
    if (bootLog) {
        struct tm timeinfo;
        char timestamp[64] = "";
        if (getLocalTime(&timeinfo)) {
            strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);
        } else {
            snprintf(timestamp, sizeof(timestamp), "boot@%lu", millis());
        }
        bootLog.printf("[%s] Widget OS boot successful\n", timestamp);
        bootLog.close();
    }
    
    // Print final structure
    USBSerial.println("\n📁 Widget OS SD Card Structure (v1.1):");
    USBSerial.println("   /WATCH/");
    USBSerial.println("   ├── SYSTEM/         [device.json, os.json, build.txt]");
    USBSerial.println("   │   └── logs/       [boot.log]");
    USBSerial.println("   ├── CONFIG/         [user.json, display.json, power.json]");
    USBSerial.println("   ├── FACES/");
    USBSerial.println("   │   ├── custom/     [user-created watch faces]");
    USBSerial.println("   │   └── imported/   [downloaded watch faces]");
    USBSerial.println("   ├── WIFI/           [config.txt - WiFi credentials]");
    USBSerial.println("   ├── IMAGES/         [user photos & wallpapers]");
    USBSerial.println("   ├── MUSIC/          [audio files]");
    USBSerial.println("   ├── CACHE/temp/     [temporary data]");
    USBSerial.println("   └── UPDATE/         [reserved for firmware updates]");
    USBSerial.println("\n[SD] ✅ Widget OS Storage ready!\n");
}

/**
 * Create Widget OS directory structure
 * All folders auto-created on first boot
 */
void createWidgetOSDirectories() {
    USBSerial.println("[SD] Creating directory structure...");
    
    // Directory list per Widget OS spec v1.1
    const char* directories[] = {
        "/WATCH",
        "/WATCH/SYSTEM",
        "/WATCH/SYSTEM/logs",
        "/WATCH/CONFIG",
        "/WATCH/FACES",
        "/WATCH/FACES/custom",
        "/WATCH/FACES/imported",
        "/WATCH/WIFI",           // WiFi config folder
        "/WATCH/IMAGES",         // User images
        "/WATCH/MUSIC",          // Audio files
        "/WATCH/CACHE",
        "/WATCH/CACHE/temp",
        "/WATCH/UPDATE"
    };
    
    int numDirs = sizeof(directories) / sizeof(directories[0]);
    int created = 0;
    
    for (int i = 0; i < numDirs; i++) {
        if (!SD_MMC.exists(directories[i])) {
            if (SD_MMC.mkdir(directories[i])) {
                created++;
                USBSerial.printf("  ✅ %s\n", directories[i]);
            } else {
                USBSerial.printf("  ❌ Failed: %s\n", directories[i]);
            }
        }
    }
    
    if (created > 0) {
        USBSerial.printf("[SD] Created %d new directories\n", created);
    } else {
        USBSerial.println("[SD] All directories already exist");
    }
}

/**
 * Create Widget OS system configuration files
 */
void createWidgetOSSystemFiles() {
    USBSerial.println("[SD] Creating system files...");
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/SYSTEM/device.json - Hardware identification
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/SYSTEM/device.json")) {
        File f = SD_MMC.open("/WATCH/SYSTEM/device.json", FILE_WRITE);
        if (f) {
            f.println("{");
            #if defined(LCD_HEIGHT) && LCD_HEIGHT == 502
            f.println("  \"device_id\": \"WOS-206A\",");
            f.println("  \"screen\": \"2.06\",");
            #else
            f.println("  \"device_id\": \"WOS-180A\",");
            f.println("  \"screen\": \"1.8\",");
            #endif
            f.println("  \"storage\": \"sd\",");
            f.println("  \"hw_rev\": \"A\"");
            f.println("}");
            f.close();
            USBSerial.println("  ✅ device.json");
        }
    }
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/SYSTEM/os.json - OS version information
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/SYSTEM/os.json")) {
        File f = SD_MMC.open("/WATCH/SYSTEM/os.json", FILE_WRITE);
        if (f) {
            f.println("{");
            f.println("  \"name\": \"Widget OS\",");
            f.println("  \"version\": \"1.0.0\",");
            f.println("  \"build\": \"stable\"");
            f.println("}");
            f.close();
            USBSerial.println("  ✅ os.json");
        }
    }
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/SYSTEM/build.txt - Human-readable build info
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/SYSTEM/build.txt")) {
        File f = SD_MMC.open("/WATCH/SYSTEM/build.txt", FILE_WRITE);
        if (f) {
            f.println("Widget OS 1.0.0");
            #if defined(LCD_HEIGHT) && LCD_HEIGHT == 502
            f.println("Board: WOS-206A");
            f.println("Display: 2.06 AMOLED");
            #else
            f.println("Board: WOS-180A");
            f.println("Display: 1.8 AMOLED");
            #endif
            f.println("Build: Stable");
            f.close();
            USBSerial.println("  ✅ build.txt");
        }
    }
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/CONFIG/user.json - User preferences (survives updates)
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/CONFIG/user.json")) {
        File f = SD_MMC.open("/WATCH/CONFIG/user.json", FILE_WRITE);
        if (f) {
            f.println("{");
            f.println("  \"watch_face\": \"MinimalDark\",");
            f.println("  \"brightness\": 70,");
            f.println("  \"vibration\": true");
            f.println("}");
            f.close();
            USBSerial.println("  ✅ user.json");
        }
    }
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/CONFIG/display.json - Display settings
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/CONFIG/display.json")) {
        File f = SD_MMC.open("/WATCH/CONFIG/display.json", FILE_WRITE);
        if (f) {
            f.println("{");
            f.println("  \"always_on\": false,");
            f.println("  \"timeout\": 10");
            f.println("}");
            f.close();
            USBSerial.println("  ✅ display.json");
        }
    }
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/CONFIG/power.json - Power management settings
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/CONFIG/power.json")) {
        File f = SD_MMC.open("/WATCH/CONFIG/power.json", FILE_WRITE);
        if (f) {
            f.println("{");
            f.println("  \"battery_saver\": false,");
            f.println("  \"auto_saver_threshold\": 20");
            f.println("}");
            f.close();
            USBSerial.println("  ✅ power.json");
        }
    }
    
    // ─────────────────────────────────────────────────────────────────────
    // /WATCH/UPDATE/README.txt - User instructions
    // ─────────────────────────────────────────────────────────────────────
    if (!SD_MMC.exists("/WATCH/UPDATE/README.txt")) {
        File f = SD_MMC.open("/WATCH/UPDATE/README.txt", FILE_WRITE);
        if (f) {
            f.println("═══════════════════════════════════════════════════════════");
            f.println("  WIDGET OS UPDATE FOLDER");
            f.println("═══════════════════════════════════════════════════════════");
            f.println();
            f.println("This folder is reserved for system updates.");
            f.println("Do not place files here unless instructed.");
            f.println("Firmware updates are handled via USB.");
            f.close();
            USBSerial.println("  ✅ UPDATE/README.txt");
        }
    }
}

/**
 * Create WiFi configuration template
 * Auto-generated if not exists
 */
void createWidgetOSWiFiConfig() {
    if (SD_MMC.exists("/WATCH/WIFI/config.txt")) {
        return;  // Already exists, don't overwrite
    }
    
    USBSerial.println("[SD] Creating WiFi config template...");
    
    File f = SD_MMC.open("/WATCH/WIFI/config.txt", FILE_WRITE);
    if (f) {
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("#  Widget OS v1.1 - WiFi Configuration");
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("#");
        f.println("#  INSTRUCTIONS:");
        f.println("#  1. Edit the values below with your WiFi credentials");
        f.println("#  2. Save this file");
        f.println("#  3. Reboot the watch");
        f.println("#  4. Watch will auto-connect to WiFi on boot!");
        f.println("#");
        f.println("#  FORMAT: KEY=VALUE (no spaces around equals sign)");
        f.println("#  Lines starting with # are comments (ignored)");
        f.println("#");
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("");
        f.println("# Primary WiFi network");
        f.println("SSID=YourWiFiNetworkName");
        f.println("PASSWORD=YourWiFiPassword");
        f.println("");
        f.println("# Additional networks (optional)");
        f.println("WIFI1_SSID=HomeNetwork");
        f.println("WIFI1_PASS=HomePassword");
        f.println("");
        f.println("WIFI2_SSID=WorkNetwork");
        f.println("WIFI2_PASS=WorkPassword");
        f.println("");
        f.println("WIFI3_SSID=PhoneHotspot");
        f.println("WIFI3_PASS=HotspotPass");
        f.println("");
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("#  OPTIONAL: Weather Location");
        f.println("#  Leave blank to auto-detect from IP address");
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("");
        f.println("# City name for weather");
        f.println("CITY=Perth");
        f.println("");
        f.println("# Country code (2 letters: AU, US, UK, etc.)");
        f.println("COUNTRY=AU");
        f.println("");
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("#  OPTIONAL: Timezone Setting");
        f.println("# ═══════════════════════════════════════════════════════════════════");
        f.println("");
        f.println("# Timezone offset from GMT in hours");
        f.println("# Examples: Perth=8, Sydney=10, London=0, New York=-5");
        f.println("GMT_OFFSET=8");
        f.close();
        USBSerial.println("  ✅ WIFI/config.txt template created");
    }
}

/**
 * Load WiFi configuration from SD card (v2 - supports new path)
 * Tries Widget OS path first, then legacy path for backwards compatibility
 */
bool loadWiFiFromSD_v2() {
    if (!hasSD) return false;
    
    // Try Widget OS path first, then legacy
    const char* configPaths[] = {
        "/WATCH/WIFI/config.txt",   // New Widget OS path
        "/wifi/config.txt"          // Legacy path
    };
    
    File file;
    const char* usedPath = NULL;
    
    for (int i = 0; i < 2; i++) {
        file = SD_MMC.open(configPaths[i], "r");
        if (file) {
            usedPath = configPaths[i];
            break;
        }
    }
    
    if (!file) {
        USBSerial.println("[WIFI] No config found on SD card");
        return false;
    }
    
    USBSerial.printf("[WIFI] Loading from %s\n", usedPath);
    
    // Reset network count (keep hardcoded network at index 0)
    int startIndex = numWifiNetworks;  // Keep existing networks
    
    char tempSSID[5][64] = {""};
    char tempPass[5][64] = {""};
    
    while (file.available()) {
        String line = file.readStringUntil('\n');
        line.trim();
        
        // Skip comments and empty lines
        if (line.startsWith("#") || line.length() == 0) continue;
        
        int eqPos = line.indexOf('=');
        if (eqPos < 0) continue;
        
        String key = line.substring(0, eqPos);
        String value = line.substring(eqPos + 1);
        key.trim();
        value.trim();
        
        // Parse numbered networks (WIFI1_SSID, WIFI2_SSID, etc.)
        for (int i = 1; i <= MAX_WIFI_NETWORKS; i++) {
            char ssidKey[16], passKey[16];
            snprintf(ssidKey, sizeof(ssidKey), "WIFI%d_SSID", i);
            snprintf(passKey, sizeof(passKey), "WIFI%d_PASS", i);
            
            if (key == ssidKey) {
                strncpy(tempSSID[i-1], value.c_str(), 63);
            } else if (key == passKey) {
                strncpy(tempPass[i-1], value.c_str(), 63);
            }
        }
        
        // Parse primary network (SSID/PASSWORD)
        if (key == "SSID" && strlen(tempSSID[0]) == 0) {
            strncpy(tempSSID[0], value.c_str(), 63);
        } else if (key == "PASSWORD" && strlen(tempPass[0]) == 0) {
            strncpy(tempPass[0], value.c_str(), 63);
        }
        
        // Parse location settings
        else if (key == "CITY") {
            strncpy(weatherCity, value.c_str(), 63);
        } else if (key == "COUNTRY") {
            strncpy(weatherCountry, value.c_str(), 7);
        } else if (key == "GMT_OFFSET") {
            gmtOffsetSec = value.toInt() * 3600;
        }
    }
    file.close();
    
    // Add parsed networks to the list
    int addedCount = 0;
    for (int i = 0; i < MAX_WIFI_NETWORKS && numWifiNetworks < MAX_WIFI_NETWORKS; i++) {
        if (strlen(tempSSID[i]) > 0) {
            strncpy(wifiNetworks[numWifiNetworks].ssid, tempSSID[i], 63);
            strncpy(wifiNetworks[numWifiNetworks].password, tempPass[i], 63);
            wifiNetworks[numWifiNetworks].valid = true;
            wifiNetworks[numWifiNetworks].isOpen = (strlen(tempPass[i]) == 0);
            USBSerial.printf("  [%d] %s\n", numWifiNetworks + 1, tempSSID[i]);
            numWifiNetworks++;
            addedCount++;
        }
    }
    
    wifiConfigFromSD = (addedCount > 0);
    USBSerial.printf("[WIFI] Loaded %d networks from SD\n", addedCount);
    return wifiConfigFromSD;
}


// ═══════════════════════════════════════════════════════════════════════════════
//  CHANGE 4: UPDATE setup() FUNCTION
//  Find your existing SD card initialization code (around line 7680-7715)
//  Replace it with a call to initWidgetOSStorage()
// ═══════════════════════════════════════════════════════════════════════════════

/*
    In your setup() function, find this code:

    // Initialize SD card
    SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
    if (SD_MMC.begin("/sdcard", true, true)) {
        hasSD = true;
        USBSerial.println("[OK] SD Card");
    } else {
        USBSerial.println("[WARN] SD Card not found");
    }

    Replace it with:

    // Initialize Widget OS SD Card Storage System v1.1
    initWidgetOSStorage();

    And update the WiFi loading section from:
    
    if (hasSD) {
        if (loadWiFiFromSD()) {
            ...
        }
    }

    To:

    if (hasSD) {
        if (loadWiFiFromSD_v2()) {
            USBSerial.printf("[INFO] Loaded %d WiFi networks from SD\n", numWifiNetworks);
        }
    }
*/

