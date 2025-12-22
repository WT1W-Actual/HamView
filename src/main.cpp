#include <TFT_eSPI.h>       // Hardware-specific library
#include <FS.h>             // File System support - must be before WiFiManager
using namespace fs;         // Make fs::FS available as FS for WiFiManager
#include <WiFiManager.h>    // https://github.com/tzapu/WiFiManager
#include <WiFi.h>
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <esp_wifi.h>

// --- PREFERENCES STORAGE ---
Preferences preferences;

// --- USER CONFIGURATION (now loaded from preferences) ---
String hamAlertUser = "";
String hamAlertPass = "";
String filterCallsign = "";  // Optional: filter for specific callsign
String filterBand = "";      // Optional: filter by band (e.g., "20m")
const char* hamAlertHost = "hamalert.org";
const int   hamAlertPort = 7300;

// --- OBJECTS ---
TFT_eSPI tft = TFT_eSPI(); 
WiFiClient client;
static constexpr uint16_t APP_HTTP_PORT = 8080;
AsyncWebServer server(APP_HTTP_PORT);

static constexpr int WIFI_RESET_PIN = 0; // BOOT button on most ESP32-S3 dev boards
static constexpr unsigned long WIFI_RECONNECT_MIN_INTERVAL_MS = 5000;
static constexpr unsigned long WIFI_RESTART_AFTER_MS = 5UL * 60UL * 1000UL; // only as a last resort

static volatile bool g_wifiHasIp = false;
static unsigned long g_lastReconnectAttemptMs = 0;
static unsigned long g_firstDisconnectMs = 0;

static void configureWiFiRadioEarly() {
  // Safe before WiFi starts.
  WiFi.persistent(false);
}

static void configureWiFiRadioAfterStart() {
  // Only call once AP/STA has been started.
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  (void)esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
}

static bool connectStaWithTimeout(const String &ssid, const String &pass, unsigned long timeoutMs) {
  if (ssid.length() == 0) return false;

  Serial.print("[WiFi] Connecting to SSID: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  // Do NOT erase saved credentials; avoid heavy WiFi resets.
  WiFi.disconnect(false, false);
  delay(50);
  configureWiFiRadioAfterStart();
  WiFi.begin(ssid.c_str(), pass.c_str());

  const unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < timeoutMs) {
    delay(250);
  }

  return WiFi.status() == WL_CONNECTED;
}

static void attachWiFiEventLogging() {
  WiFi.onEvent([](arduino_event_id_t event, arduino_event_info_t info) {
    switch (event) {
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        Serial.println("[WiFi] STA connected");
        break;
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        g_wifiHasIp = true;
        g_firstDisconnectMs = 0;
        Serial.println("[WiFi] Got IP");
        break;
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        g_wifiHasIp = false;
        if (g_firstDisconnectMs == 0) g_firstDisconnectMs = millis();
        Serial.print("[WiFi] Disconnected, reason=");
        Serial.println(info.wifi_sta_disconnected.reason);
        break;
      default:
        break;
    }
  });
}

// --- VARIABLES ---
#define MAX_SPOTS 10

static constexpr int HEADER_TITLE_H = 30;
static constexpr int HEADER_COL_H = 25;
static constexpr int HEADER_H = HEADER_TITLE_H + HEADER_COL_H; // 55
static constexpr int STATUS_H = 25;

static int screenW() { return tft.width(); }
static int screenH() { return tft.height(); }

// Display mode
bool hasScreen = true;  // Will be detected at startup
bool webModeActive = false;

// Spot history
struct Spot {
  String callsign;
  String frequency;
  String mode;
  String spotter;
  String time;
  String dxcc;
  String continent;
  String comment;
  unsigned long receivedTime;  // millis() when spot was received
  bool isNew;
};

Spot spots[MAX_SPOTS];
int spotCount = 0;
int displayOffset = 0;  // For scrolling
unsigned long lastFetchTime = 0;
const unsigned long FETCH_INTERVAL = 30000; // Fetch every 30 seconds
bool useRestAPI = false;  // Use REST API instead of telnet (legacy; Telnet is recommended)

static String formatAge(unsigned long receivedTime) {
  unsigned long ageMs = millis() - receivedTime;
  unsigned long ageSec = ageMs / 1000;
  
  if (ageSec < 60) {
    return String(ageSec) + "s";
  } else if (ageSec < 3600) {
    return String(ageSec / 60) + "m";
  } else if (ageSec < 86400) {
    return String(ageSec / 3600) + "h";
  } else {
    return String(ageSec / 86400) + "d";
  }
}

static String formatFrequency(const String &freq) {
  // Convert frequency to float and format to 3 decimal places
  float freqVal = freq.toFloat();
  if (freqVal > 0) {
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%.3f", freqVal);
    return String(buffer);
  }
  return freq; // Return original if conversion fails
}

static String urlEncode(const String &value) {
  static const char *hex = "0123456789ABCDEF";
  String out;
  out.reserve(value.length() * 3);
  for (size_t i = 0; i < value.length(); i++) {
    const uint8_t c = static_cast<uint8_t>(value[i]);
    const bool safe =
      (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
      c == '-' || c == '_' || c == '.' || c == '~';
    if (safe) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[(c >> 4) & 0x0F];
      out += hex[c & 0x0F];
    }
  }
  return out;
}

// --- FUNCTION DECLARATIONS ---
void saveParamsCallback();
bool detectScreen();
void setupWebServer();
String generateWebPage();
void drawHeader();
void displayStatus(String message);
static void showMainMessage(const String &line1, const String &line2 = "", const String &line3 = "");
void fetchAlertsREST();
void parseAlertsJSON(String json);
void addSpot(JsonObject spot);
void connectToHamAlert();
void processLineTelnet(String line);
void displayAllSpots();
void displaySpotLine(int index, int yPos);

void setup() {
  Serial.begin(115200);
  delay(1000);

  configureWiFiRadioEarly();
  attachWiFiEventLogging();
  
  // 1. Detect if screen is attached
  hasScreen = detectScreen();
  
  if (hasScreen) {
    Serial.println("Screen detected - using TFT display mode");
    displayStatus("Initializing...");
  } else {
    Serial.println("No screen detected - will use web mode");
    webModeActive = true;
  }
  
  // Load preferences
  preferences.begin("hamalert", false);
  hamAlertUser = preferences.getString("username", "");
  hamAlertPass = preferences.getString("password", "");
  filterCallsign = preferences.getString("callsign", "");
  filterBand = preferences.getString("band", "");
  // Default to Telnet on first boot; REST is kept as a legacy option.
  useRestAPI = preferences.getBool("useREST", false);
  
  // Try to load saved WiFi credentials
  String savedSSID = preferences.getString("wifi_ssid", "");
  String savedPassword = preferences.getString("wifi_pass", "");
  
  bool connectedToSavedWiFi = false;
  
  // If we have saved credentials, try to connect first
  if (savedSSID.length() > 0) {
    if (hasScreen) {
      showMainMessage("Connecting to saved WiFi:", savedSSID, "");
    }
    Serial.println("[WiFi] Attempting connection to saved network: " + savedSSID);
    
    connectedToSavedWiFi = connectStaWithTimeout(savedSSID, savedPassword, 10000);
    
    if (connectedToSavedWiFi) {
      Serial.println("[WiFi] Connected to saved network successfully!");
      if (hasScreen) {
        showMainMessage("WiFi Connected!", savedSSID, WiFi.localIP().toString());
        delay(2000);
      }
    } else {
      Serial.println("[WiFi] Failed to connect to saved network, will show config portal");
      if (hasScreen) {
        showMainMessage("Saved WiFi failed", "Opening config portal...", "");
        delay(1000);
      }
    }
  }
  
  // Only show captive portal if we didn't connect to saved WiFi
  if (!connectedToSavedWiFi) {
    if (hasScreen) {
      showMainMessage("Connect to WiFi AP:", "HamAlert-Setup", "to configure network.");
    }

  // 2. WiFi Manager (Captive Portal) with custom parameters
  // IMPORTANT: keep WiFiManager in a limited scope so its internal WebServer
  // gets destructed before we start our AsyncWebServer (port 80 conflict).
  String newHamAlertUser = hamAlertUser;
  String newHamAlertPass = hamAlertPass;
  String newFilterCallsign = filterCallsign;
  String newFilterBand = filterBand;
  bool newUseRestAPI = useRestAPI;

  {
  WiFiManager wm;

  // Only wipe WiFi credentials when BOOT is held at boot.
  pinMode(WIFI_RESET_PIN, INPUT_PULLUP);
  delay(25);
  if (digitalRead(WIFI_RESET_PIN) == LOW) {
    Serial.println("BOOT held: resetting WiFiManager settings...");
    wm.resetSettings();
    delay(250);
  }
  
  // Set custom AP IP address (172.16.27.1)
  wm.setAPStaticIPConfig(IPAddress(172,16,27,1), IPAddress(172,16,27,1), IPAddress(255,255,255,0));
  
  // Add custom parameters for HAM Alert credentials
  WiFiManagerParameter custom_username("username", "HAM Alert Username", hamAlertUser.c_str(), 40);
  WiFiManagerParameter custom_password("password", "HAM Alert Password", hamAlertPass.c_str(), 40, "type='password'");
  WiFiManagerParameter custom_callsign("callsign", "Filter Callsign (optional)", filterCallsign.c_str(), 20);
  WiFiManagerParameter custom_band("band", "Filter Band (optional, e.g. 20m)", filterBand.c_str(), 10);
  WiFiManagerParameter custom_api(
    "<br><label>Use REST API <span style='opacity:.75'>(legacy)</span></label>"
    "<div style='font-size:.9em;opacity:.75;margin:4px 0 8px 0'>"
    "If REST fails (404/403/401), HamView auto-falls back to Telnet."
    "</div>"
  );
  WiFiManagerParameter custom_apicheck(
    "userest",
    "Use REST API",
    "T",
    2,
    useRestAPI ? "type='checkbox' checked='checked'" : "type='checkbox'"
  );
  
  wm.addParameter(&custom_username);
  wm.addParameter(&custom_password);
  wm.addParameter(&custom_callsign);
  wm.addParameter(&custom_band);
  wm.addParameter(&custom_api);
  wm.addParameter(&custom_apicheck);
  
  // Custom connection timeout (optional)
  // Keep portal available until the user finishes setup.
  wm.setConfigPortalTimeout(0);
  wm.setConnectTimeout(30);       // keep connect attempts bounded
  wm.setBreakAfterConfig(true);   // always exit portal after Save
  wm.setWiFiAutoReconnect(true);
  wm.setHostname("hamview");
  wm.setCountry("US");
  wm.setCleanConnect(true);
  wm.setCaptivePortalEnable(true);
  wm.setAPClientCheck(false);
  wm.setWebPortalClientCheck(false);
  wm.setEnableConfigPortal(true);
  // Fix the AP channel to avoid client flapping due to channel changes.
  wm.setWiFiAPChannel(6);
  wm.setSaveParamsCallback(saveParamsCallback);
  
  bool res = wm.autoConnect("HamAlert-Setup"); // AP Name

  // Ensure WiFiManager's portal server/DNS are stopped (prevents port 80 conflicts).
  (void)wm.stopConfigPortal();
  (void)wm.stopWebPortal();

  // WiFiManager can return false even after "Save" if STA connect was flaky.
  // Treat "saved" credentials as success and connect ourselves in STA-only mode.
  const String savedSsid = wm.getWiFiSSID(true);
  const String savedPass = wm.getWiFiPass(true);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Not connected after portal, attempting STA connect...");
    (void)connectStaWithTimeout(savedSsid, savedPass, 20000);
  }

  while (WiFi.status() != WL_CONNECTED) {
    if (hasScreen) {
      tft.println("WiFi connect failed.");
      tft.println("Check credentials.");
      tft.println("Reopen setup portal...");
    }
    Serial.println("WiFi connect failed; keeping setup portal open...");

    // Start the portal again (blocks until Save/Exit).
    (void)wm.startConfigPortal("HamAlert-Setup");
    (void)wm.stopConfigPortal();
    (void)wm.stopWebPortal();

    const String retrySsid = wm.getWiFiSSID(true);
    const String retryPass = wm.getWiFiPass(true);
    (void)connectStaWithTimeout(retrySsid, retryPass, 20000);
  }
  
  // Capture parameters before WiFiManager is destroyed.
  newHamAlertUser = custom_username.getValue();
  newHamAlertPass = custom_password.getValue();
  newFilterCallsign = custom_callsign.getValue();
  newFilterBand = custom_band.getValue();
  newUseRestAPI = String(custom_apicheck.getValue()) == "T";

  preferences.putString("username", newHamAlertUser);
  preferences.putString("password", newHamAlertPass);
  preferences.putString("callsign", newFilterCallsign);
  preferences.putString("band", newFilterBand);
  preferences.putBool("useREST", newUseRestAPI);
  
  // Save WiFi credentials for next boot
  preferences.putString("wifi_ssid", WiFi.SSID());
  preferences.putString("wifi_pass", WiFi.psk());

  // Belt-and-suspenders: ensure portal components are stopped before destruct.
  (void)wm.stopConfigPortal();
  (void)wm.stopWebPortal();
  }

  // Apply captured settings.
  hamAlertUser = newHamAlertUser;
  hamAlertPass = newHamAlertPass;
  filterCallsign = newFilterCallsign;
  filterBand = newFilterBand;
  useRestAPI = newUseRestAPI;
  
  } // End of if (!connectedToSavedWiFi)
  
  Serial.println("\n=== WiFi Connected ===");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("WiFi MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.print("Mode: ");
  Serial.println(useRestAPI ? "REST API" : "Telnet");
  Serial.print("Display: ");
  Serial.println(webModeActive ? "Web Server" : "TFT Screen");
  
  // Properly stop WiFiManager AP mode and clean up
  Serial.println("Stopping AP mode...");
  WiFi.mode(WIFI_STA); // Force Station mode only, stop AP
  delay(500);
  Serial.println("Waiting for port cleanup...");
  delay(2000);
  
  if (hasScreen) {
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(0, 0);
    tft.println("WiFi Connected!");
    tft.print("IP: ");
    tft.println(WiFi.localIP());
    tft.println("");
    tft.print("Mode: ");
    tft.println(useRestAPI ? "REST API" : "Telnet");
    delay(2000);
    
    // Initialize display
    tft.fillScreen(TFT_BLACK);
    drawHeader();
    displayStatus("Ready to fetch alerts...");
  }

  // Start web server in all modes (TFT + headless).
  Serial.print("Starting web server on port ");
  Serial.print(APP_HTTP_PORT);
  Serial.println("...");
  delay(500); // Extra delay before server start
  setupWebServer();
  Serial.println("Web server started!");
  Serial.print("View alerts at: http://");
  Serial.println(WiFi.localIP());
  Serial.print("Server is ready and listening on port ");
  Serial.println(APP_HTTP_PORT);

  // mDNS for easier discovery (works on most home LANs): http://hamview.local/
  if (MDNS.begin("hamview")) {
    MDNS.addService("http", "tcp", APP_HTTP_PORT);
    Serial.print("mDNS started: http://hamview.local:");
    Serial.print(APP_HTTP_PORT);
    Serial.println("/");
  } else {
    Serial.println("mDNS failed to start");
  }
  
  // Trigger first fetch immediately
  Serial.println("Performing initial data fetch...");
  lastFetchTime = millis() - FETCH_INTERVAL; // Force immediate first fetch
}

void saveParamsCallback() {
  Serial.println("Parameters saved via callback");
}

void loop() {
  static unsigned long lastStatusPrint = 0;
  
  // Print status every 30 seconds for debugging
  if (millis() - lastStatusPrint > 30000) {
    Serial.println("\n=== Status Update ===");
    Serial.print("WiFi: ");
    Serial.println(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("Mode: ");
    Serial.println(useRestAPI ? "REST API" : "Telnet");
    Serial.print("Telnet Connected: ");
    Serial.println(client.connected() ? "Yes" : "No");
    Serial.print("Spots: ");
    Serial.println(spotCount);
    Serial.print("Free Heap: ");
    Serial.println(ESP.getFreeHeap());
    lastStatusPrint = millis();
  }
  
  if (useRestAPI) {
    // REST API mode - fetch periodically
    if (millis() - lastFetchTime > FETCH_INTERVAL) {
      fetchAlertsREST();
      lastFetchTime = millis();
    }
  } else {
    // Telnet mode - maintain persistent connection
    static unsigned long lastConnectAttempt = 0;
    static unsigned long lastDataReceived = 0;
    static bool wasConnected = false;
    
    if (!client.connected()) {
      if (wasConnected) {
        Serial.println("[HamAlert] Connection lost");
        wasConnected = false;
      }
      
      // Reconnect every 10 seconds
      if (millis() - lastConnectAttempt > 10000) {
        lastConnectAttempt = millis();
        connectToHamAlert();
        if (client.connected()) {
          wasConnected = true;
          lastDataReceived = millis();
        }
      }
    } else {
      wasConnected = true;
      
      // Check for incoming data
      if (client.available()) {
        String line = client.readStringUntil('\n');
        processLineTelnet(line);
        lastDataReceived = millis();
      }
      
      // Send keepalive if no data for 2 minutes
      if (millis() - lastDataReceived > 120000) {
        Serial.println("[HamAlert] Sending keepalive");
        client.print("\r\n");
        client.flush();
        lastDataReceived = millis();
      }
    }
  }
  
  // Check for WiFi disconnection
  if (WiFi.status() != WL_CONNECTED) {
    displayStatus("WiFi disconnected - retrying...");

    const unsigned long now = millis();
    if (g_firstDisconnectMs == 0) g_firstDisconnectMs = now;

    if (now - g_lastReconnectAttemptMs >= WIFI_RECONNECT_MIN_INTERVAL_MS) {
      g_lastReconnectAttemptMs = now;
      Serial.println("[WiFi] reconnect()");
      WiFi.reconnect();
    }

    // Last resort: if we have been offline for a long time, reboot.
    if (now - g_firstDisconnectMs > WIFI_RESTART_AFTER_MS) {
      Serial.println("[WiFi] offline too long, restarting");
      delay(250);
      ESP.restart();
    }
  }
  
  delay(100);
}

// REST API fetch function
void fetchAlertsREST() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  displayStatus("Fetching alerts...");
  
  HTTPClient http;
  
  // NOTE: HamAlert's legacy /api.php now returns HTTP 404.
  // We keep this path for compatibility, but automatically fall back to Telnet.
  String url = "https://hamalert.org/api.php";
  bool hasQuery = false;

  // Add authentication if available
  if (hamAlertUser.length() > 0) {
    url += "?user=" + urlEncode(hamAlertUser) + "&pass=" + urlEncode(hamAlertPass);
    hasQuery = true;
  }

  // Add filters
  if (filterCallsign.length() > 0) {
    url += (hasQuery ? "&" : "?");
    url += "callsign=" + urlEncode(filterCallsign);
    hasQuery = true;
  }
  if (filterBand.length() > 0) {
    url += (hasQuery ? "&" : "?");
    url += "band=" + urlEncode(filterBand);
    hasQuery = true;
  }
  
  // Avoid logging credentials.
  String logUrl = url;
  int passPos = logUrl.indexOf("pass=");
  if (passPos >= 0) {
    int valueStart = passPos + 5;
    int valueEnd = logUrl.indexOf('&', valueStart);
    if (valueEnd < 0) valueEnd = logUrl.length();
    logUrl = logUrl.substring(0, valueStart) + "***" + logUrl.substring(valueEnd);
  }
  Serial.println("Fetching from: " + logUrl);
  
  http.begin(url);
  http.addHeader("Accept", "application/json");
  http.setTimeout(10000);
  
  int httpCode = http.GET();
  
  if (httpCode > 0) {
    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      Serial.println("Response: " + payload);
      parseAlertsJSON(payload);
      displayAllSpots();
      displayStatus("Updated: " + String(spotCount) + " spots");
    } else {
      Serial.printf("HTTP Error: %d\n", httpCode);
      displayStatus("HTTP Error: " + String(httpCode));

      // Auto-fallback: HamAlert's legacy /api.php endpoint is gone (404).
      // Rather than spamming errors forever, switch to the Telnet interface.
      if (httpCode == 404 || httpCode == 403 || httpCode == 401) {
        Serial.println("[HamAlert] REST endpoint unavailable; switching to Telnet");
        useRestAPI = false;
        preferences.putBool("useREST", false);
        http.end();
        if (!client.connected()) {
          connectToHamAlert();
        }
        return;
      }
    }
  } else {
    Serial.printf("Connection failed: %s\n", http.errorToString(httpCode).c_str());
    displayStatus("Connection failed");
  }
  
  http.end();
}

// Parse JSON alerts from REST API
void parseAlertsJSON(String json) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, json);
  
  if (error) {
    Serial.print("JSON parse error: ");
    Serial.println(error.c_str());
    displayStatus("JSON parse error");
    return;
  }
  
  spotCount = 0;
  
  // Parse based on HAM Alert API structure
  // Adjust keys based on actual API response
  if (doc.is<JsonArray>()) {
    JsonArray spots_array = doc.as<JsonArray>();
    for (JsonObject spot : spots_array) {
      if (spotCount >= MAX_SPOTS) break;
      addSpot(spot);
    }
  } else if (doc["spots"].is<JsonArray>()) {
    JsonArray spots_array = doc["spots"].as<JsonArray>();
    for (JsonObject spot : spots_array) {
      if (spotCount >= MAX_SPOTS) break;
      addSpot(spot);
    }
  }
  
  Serial.printf("Parsed %d spots\n", spotCount);
}

void addSpot(JsonObject spot) {
  spots[spotCount].callsign = spot["callsign"] | spot["dx"] | "";
  spots[spotCount].frequency = spot["frequency"] | spot["freq"] | "";
  spots[spotCount].mode = spot["mode"] | "";
  spots[spotCount].spotter = spot["spotter"] | spot["de"] | "";
  spots[spotCount].time = spot["time"] | "";
  spots[spotCount].dxcc = spot["dxcc"] | spot["country"] | "";
  spots[spotCount].continent = spot["continent"] | spot["cont"] | "";
  spots[spotCount].comment = spot["comment"] | spot["comments"] | "";
  spots[spotCount].receivedTime = millis();
  spots[spotCount].isNew = true;
  
  spotCount++;
}

// Telnet connection function
void connectToHamAlert() {
  displayStatus("Connecting to HamAlert telnet...");
  Serial.println("[HamAlert] Attempting connection...");

  if (client.connect(hamAlertHost, hamAlertPort)) {
    Serial.println("[HamAlert] TCP connected");
    
    // Perform Login Sequence - properly read responses
    // HamAlert Telnet expects standard login
    delay(1000); // Wait for banner
    
    // Read and display banner
    String banner = "";
    unsigned long startTime = millis();
    while (client.available() && (millis() - startTime < 2000)) {
      banner += client.readString();
      delay(100);
    }
    if (banner.length() > 0) {
      Serial.println("[HamAlert] Banner: " + banner);
    }
    
    // Send username
    Serial.println("[HamAlert] Sending username: " + hamAlertUser);
    client.print(hamAlertUser);
    client.print("\r\n");
    client.flush();
    delay(1000);
    
    // Read username prompt response
    String userResponse = "";
    startTime = millis();
    while (client.available() && (millis() - startTime < 2000)) {
      userResponse += client.readString();
      delay(100);
    }
    Serial.println("[HamAlert] Username response: " + userResponse);
    
    // Send password
    Serial.println("[HamAlert] Sending password");
    client.print(hamAlertPass);
    client.print("\r\n");
    client.flush();
    delay(1000);
    
    // Read password response
    String passResponse = "";
    startTime = millis();
    while (client.available() && (millis() - startTime < 2000)) {
      passResponse += client.readString();
      delay(100);
    }
    Serial.println("[HamAlert] Password response: " + passResponse);

    // CRITICAL: Switch to JSON mode for easier parsing
    // Standard cluster text is hard to parse; JSON is clean.
    Serial.println("[HamAlert] Requesting JSON mode");
    client.print("set/json\r\n");
    client.flush();
    delay(1000);
    
    // Read JSON mode confirmation
    String jsonResponse = "";
    startTime = millis();
    while (client.available() && (millis() - startTime < 2000)) {
      jsonResponse += client.readString();
      delay(100);
    }
    Serial.println("[HamAlert] JSON mode response: " + jsonResponse);
    Serial.println("[HamAlert] Login complete - waiting for spots");

    if (hasScreen) {
      tft.fillScreen(TFT_BLACK);
      drawHeader();
      displayStatus("Connected - waiting for spots");
    }
  } else {
    Serial.println("[HamAlert] Connection failed");
    displayStatus("Connection Failed. Retrying...");
    delay(5000);
  }
}

void drawHeader() {
  if (!hasScreen) return;  // Skip if no screen

  const int w = screenW();
  
  // Title bar at very top
  tft.fillRect(0, 0, w, HEADER_TITLE_H, TFT_DARKGREY);
  tft.setTextColor(TFT_CYAN, TFT_DARKGREY);
  tft.setTextSize(3);
  const char* title = "WT1W Alerts";
  const int titleW = tft.textWidth(title);
  const int titleX = (w - titleW) / 2;
  tft.setCursor(titleX, 5);
  tft.print(title);
  
  // WiFi status indicator in title bar
  if (WiFi.status() == WL_CONNECTED) {
    tft.fillCircle(w - 15, 15, 8, TFT_GREEN);
  } else {
    tft.fillCircle(w - 15, 15, 8, TFT_RED);
  }
  
  // Column headers below title
  tft.fillRect(0, HEADER_TITLE_H, w, HEADER_COL_H, TFT_NAVY);
  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(1);
  tft.setCursor(5, 37);
  tft.print("Call");
  tft.setCursor(90, 37);
  tft.print("Freq");
  tft.setCursor(200, 37);
  tft.print("Mode");
  tft.setCursor(260, 37);
  tft.print("Cont");
  tft.setCursor(315, 37);
  tft.print("Spotter");
  tft.setCursor(420, 37);
  tft.print("Age");
}

void displayStatus(String message) {
  Serial.println(message);
  
  if (!hasScreen) return;  // Skip if no screen

  const int w = screenW();
  const int h = screenH();
  const int statusY = h - STATUS_H;
  
  // Status bar at bottom
  tft.fillRect(0, statusY, w, STATUS_H, TFT_DARKGREY);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.setTextSize(1);
  // Center text vertically in the status bar (empirically good for size=1).
  tft.setCursor(5, statusY + 7);
  tft.print(message);
}

static void showMainMessage(const String &line1, const String &line2, const String &line3) {
  if (!hasScreen) return;

  const int w = screenW();
  const int h = screenH();
  const int contentY = HEADER_H;
  const int contentH = h - HEADER_H - STATUS_H;

  tft.fillRect(0, contentY, w, contentH, TFT_BLACK);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextSize(2);
  int y = contentY + 20;
  tft.setCursor(10, y);
  tft.println(line1);
  if (line2.length()) {
    y += 26;
    tft.setCursor(10, y);
    tft.println(line2);
  }
  if (line3.length()) {
    y += 26;
    tft.setCursor(10, y);
    tft.println(line3);
  }
}

// Process telnet line
void processLineTelnet(String line) {
  line.trim(); // Remove whitespace
  
  // Debug - show all lines received
  if (line.length() > 0) {
    Serial.println("[HamAlert RX]: " + line);
  }
  
  // We only care about lines that look like JSON
  if (!line.startsWith("{")) return;

  // Parse JSON
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, line);

  if (error) {
    Serial.print("[HamAlert] JSON parse error: ");
    Serial.println(error.c_str());
    Serial.println("[HamAlert] Failed line: " + line);
    return;
  }

  // Insert newest spot at the front (index 0).
  const int lastIndex = (spotCount < MAX_SPOTS) ? spotCount : (MAX_SPOTS - 1);
  for (int i = lastIndex; i > 0; i--) {
    spots[i] = spots[i - 1];
  }
  if (spotCount < MAX_SPOTS) spotCount++;

  JsonObject spot = doc.as<JsonObject>();
  spots[0].callsign = spot["callsign"] | spot["dx"] | "";
  spots[0].frequency = spot["frequency"] | spot["freq"] | "";
  spots[0].mode = spot["mode"] | "";
  spots[0].spotter = spot["spotter"] | spot["de"] | "";
  spots[0].time = spot["time"] | "";
  spots[0].dxcc = spot["dxcc"] | spot["country"] | "";
  spots[0].continent = spot["continent"] | spot["cont"] | "";
  spots[0].comment = spot["comment"] | spot["comments"] | "";
  spots[0].receivedTime = millis();
  spots[0].isNew = true;
  
  Serial.println("[HamAlert] New spot: " + spots[0].callsign + " on " + spots[0].frequency);
  
  // Refresh display
  displayAllSpots();
}

void displayAllSpots() {
  if (!hasScreen) return;  // Skip if no screen

  const int w = screenW();
  const int h = screenH();
  
  // Clear display area (below header, above status)
  tft.fillRect(0, HEADER_H, w, h - HEADER_H - STATUS_H, TFT_BLACK);
  
  if (spotCount == 0) {
    tft.setCursor(10, 80);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(2);
    tft.println("No spots available yet...");
    return;
  }
  
  int yPos = HEADER_H + 3;
  int lineHeight = 28;  // Increased for larger text
  int maxDisplaySpots = (h - HEADER_H - STATUS_H) / lineHeight;
  
  for (int i = displayOffset; i < spotCount && i < (displayOffset + maxDisplaySpots); i++) {
    displaySpotLine(i, yPos);
    yPos += lineHeight;
  }
}

void displaySpotLine(int index, int yPos) {
  if (!hasScreen) return;  // Skip if no screen

  const int w = screenW();
  
  Spot &spot = spots[index];
  
  // Alternate row colors for better readability
  if (index % 2 == 0) {
    tft.fillRect(0, yPos, w, 28, TFT_BLACK);
  } else {
    tft.fillRect(0, yPos, w, 28, 0x0841); // Very dark blue
  }
  
  // Highlight new spots
  uint16_t textColor = spot.isNew ? TFT_CYAN : TFT_GREEN;
  tft.setTextColor(textColor, (index % 2 == 0) ? TFT_BLACK : 0x0841);
  tft.setTextSize(2);
  
  // Callsign
  tft.setCursor(5, yPos + 5);
  String displayCall = spot.callsign;
  if (displayCall.length() > 9) displayCall = displayCall.substring(0, 9);
  tft.print(displayCall);
  
  // Frequency
  tft.setCursor(90, yPos + 5);
  String displayFreq = formatFrequency(spot.frequency);
  if (displayFreq.length() > 8) displayFreq = displayFreq.substring(0, 8);
  tft.print(displayFreq);
  
  // Mode
  tft.setCursor(200, yPos + 5);
  String displayMode = spot.mode;
  if (displayMode.length() > 5) displayMode = displayMode.substring(0, 5);
  tft.print(displayMode);
  
  // Continent
  tft.setCursor(260, yPos + 5);
  String displayCont = spot.continent;
  if (displayCont.length() > 4) displayCont = displayCont.substring(0, 4);
  tft.print(displayCont);
  
  // Spotter
  tft.setCursor(315, yPos + 5);
  String displaySpotter = spot.spotter;
  if (displaySpotter.length() > 10) displaySpotter = displaySpotter.substring(0, 10);
  tft.print(displaySpotter);
  
  // Age
  tft.setCursor(420, yPos + 5);
  tft.print(formatAge(spot.receivedTime));
  
  // Mark as not new after first display
  spots[index].isNew = false;
}

// Detect if TFT screen is connected and working
bool detectScreen() {
  // Safe mode: hold BOOT (GPIO0) during reset to skip TFT init.
  pinMode(WIFI_RESET_PIN, INPUT_PULLUP);
  delay(10);
  if (digitalRead(WIFI_RESET_PIN) == LOW) {
    Serial.println("[TFT] BOOT held: skipping TFT init (safe mode)");
    Serial.flush();
    return false;
  }

  // If the display backlight is wired to a GPIO, turn it on early.
  // Many TFT breakouts default the LED pin to OFF unless driven.
#if defined(TFT_BL)
  pinMode(TFT_BL, OUTPUT);
  #if defined(TFT_BACKLIGHT_ON)
    digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
  #else
    digitalWrite(TFT_BL, HIGH);
  #endif
  Serial.printf("[TFT] Backlight pin TFT_BL=%d -> ON\n", (int)TFT_BL);
#else
  Serial.println("[TFT] No TFT_BL defined; assuming backlight is hardwired/powered.");
  Serial.println("[TFT] If the screen stays totally dark, wire LED/BL to 3.3V (or a GPIO through a resistor).");
#endif

  // Optional: a manual reset pulse before library init can help some modules.
#if defined(TFT_RST) && (TFT_RST >= 0)
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, HIGH);
  delay(5);
  digitalWrite(TFT_RST, LOW);
  delay(20);
  digitalWrite(TFT_RST, HIGH);
  delay(120);
#endif

  Serial.println("=== TFT SCREEN INITIALIZATION ===");
  Serial.println("Attempting to initialize display...");
  Serial.println("Pin configuration:");
  Serial.println("   MOSI=11, MISO=13, SCLK=12, CS=10, DC=9, RST=8");
  
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Serial.println("[TFT] Target macro: CONFIG_IDF_TARGET_ESP32S3=1");
#else
  Serial.println("[TFT] Target macro: CONFIG_IDF_TARGET_ESP32S3 is NOT defined");
#endif

  // Diagnostic: if these addresses look tiny (e.g. 0x10/0x1C), TFT_eSPI is using an invalid base.
#if defined(SPI_PORT) && defined(SPI_USER_REG) && defined(SPI_CMD_REG)
  Serial.printf("[TFT] SPI_PORT=0x%08lX\n", (unsigned long)SPI_PORT);
  Serial.printf("[TFT] SPI_USER_REG(SPI_PORT)=0x%08lX\n", (unsigned long)SPI_USER_REG(SPI_PORT));
  Serial.printf("[TFT] SPI_CMD_REG(SPI_PORT)=0x%08lX\n", (unsigned long)SPI_CMD_REG(SPI_PORT));
#else
  Serial.println("[TFT] SPI register macros not available for diagnostics");
#endif

  Serial.flush();
  delay(50);

  // NOTE: Exceptions are typically disabled on embedded targets; a failed init may reboot.
  Serial.println("[TFT] Calling tft.init()...");
  Serial.flush();
  tft.init();
  Serial.println("[TFT] tft.init() returned");
  Serial.flush();

  tft.setRotation(1); // Landscape mode
  tft.fillScreen(TFT_BLACK);

  // Quick visible bring-up: color flash + big text.
  // If you see nothing here, it's almost always backlight/power or wiring/driver.
  tft.fillScreen(TFT_RED);
  delay(200);
  tft.fillScreen(TFT_GREEN);
  delay(200);
  tft.fillScreen(TFT_BLUE);
  delay(200);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 70);
  tft.println("TFT OK");

  // Test if we can write to the screen
  hasScreen = true; // allow drawHeader/displayStatus to render during setup
  drawHeader();
  displayStatus("Display OK");

  Serial.println("Display initialized successfully!");
  Serial.println("=================================");
  return true;
}

// Setup the web server for headless mode
void setupWebServer() {
  Serial.println("Configuring web server routes...");
  
  // Main page - shows current alerts
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    Serial.println("Serving main page");
    request->send(200, "text/html", generateWebPage());
  });
  
  // API endpoint for JSON data (for auto-refresh)
  server.on("/api/spots", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "[";
    for (int i = 0; i < spotCount; i++) {
      if (i > 0) json += ",";
      json += "{";
      json += "\"callsign\":\"" + spots[i].callsign + "\",";
      json += "\"frequency\":\"" + formatFrequency(spots[i].frequency) + "\",";
      json += "\"mode\":\"" + spots[i].mode + "\",";
      json += "\"spotter\":\"" + spots[i].spotter + "\",";
      json += "\"time\":\"" + spots[i].time + "\",";
      json += "\"dxcc\":\"" + spots[i].dxcc + "\",";
      json += "\"continent\":\"" + spots[i].continent + "\",";
      json += "\"comment\":\"" + spots[i].comment + "\",";
      json += "\"age\":\"" + formatAge(spots[i].receivedTime) + "\",";
      json += "\"isNew\":" + String(spots[i].isNew ? "true" : "false");
      json += "}";
    }
    json += "]";
    request->send(200, "application/json", json);
  });
  
  // Status endpoint
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{";
    json += "\"connected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
    json += "\"spotCount\":" + String(spotCount) + ",";
    json += "\"mode\":\"" + String(useRestAPI ? "REST" : "Telnet") + "\",";
    json += "\"filterCallsign\":\"" + filterCallsign + "\",";
    json += "\"filterBand\":\"" + filterBand + "\"";
    json += "}";
    request->send(200, "application/json", json);
  });
  
  // Add a simple test endpoint
  server.on("/test", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "Server is working! Spots: " + String(spotCount));
  });
  
  Serial.print("Starting AsyncWebServer on port ");
  Serial.print(APP_HTTP_PORT);
  Serial.println("...");
  
  // Verify WiFi is in STA mode before starting server
  if (WiFi.getMode() != WIFI_STA) {
    Serial.println("WARNING: WiFi not in STA mode, forcing...");
    WiFi.mode(WIFI_STA);
    delay(1000);
  }
  
  server.begin();
  Serial.println("AsyncWebServer started successfully!");
  Serial.print("Access web interface at: http://");
  Serial.println(WiFi.localIP());
}

// Generate HTML page for web display
String generateWebPage() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>HAM Alert Viewer</title>";
  html += "<style>";
  html += "body { font-family: 'Courier New', monospace; background: #000; color: #0f0; margin: 0; padding: 20px; }";
  html += "h1 { color: #0ff; text-align: center; border-bottom: 2px solid #0ff; padding-bottom: 10px; }";
  html += ".status { background: #112; padding: 10px; margin-bottom: 20px; border-radius: 5px; }";
  html += ".status-item { display: inline-block; margin-right: 20px; }";
  html += ".status-label { color: #888; }";
  html += ".status-value { color: #0f0; font-weight: bold; }";
  html += "table { width: 100%; border-collapse: collapse; background: #001; }";
  html += "th { background: #004; color: #ff0; padding: 12px; text-align: left; border-bottom: 2px solid #0ff; }";
  html += "tr:nth-child(even) { background: #002; }";
  html += "tr:hover { background: #114; }";
  html += "td { padding: 10px; border-bottom: 1px solid #222; }";
  html += ".new-spot { color: #0ff; font-weight: bold; }";
  html += ".old-spot { color: #0f0; }";
  html += ".no-data { text-align: center; padding: 40px; color: #888; font-style: italic; }";
  html += ".footer { text-align: center; margin-top: 20px; color: #666; font-size: 12px; }";
  html += "@media (max-width: 768px) { ";
  html += "  table { font-size: 12px; }";
  html += "  td, th { padding: 6px; }";
  html += "}";
  html += "</style>";
  html += "<script>";
  html += "function refreshData() {";
  html += "  fetch('/api/spots').then(r => r.json()).then(data => {";
  html += "    let tbody = document.getElementById('spots-body');";
  html += "    tbody.innerHTML = '';";
  html += "    if (data.length === 0) {";
  html += "      tbody.innerHTML = '<tr><td colspan=\"9\" class=\"no-data\">No spots available yet...</td></tr>';";
  html += "    } else {";
  html += "      data.forEach(spot => {";
  html += "        let row = tbody.insertRow();";
  html += "        row.className = spot.isNew ? 'new-spot' : 'old-spot';";
  html += "        row.innerHTML = `<td>${spot.callsign}</td><td>${spot.frequency}</td><td>${spot.mode}</td><td>${spot.spotter}</td><td>${spot.time}</td><td>${spot.continent}</td><td>${spot.dxcc}</td><td>${spot.age}</td><td>${spot.comment}</td>`;";
  html += "      });";
  html += "    }";
  html += "  });";
  html += "  fetch('/api/status').then(r => r.json()).then(status => {";
  html += "    document.getElementById('spot-count').textContent = status.spotCount;";
  html += "    document.getElementById('ip-address').textContent = status.ip;";
  html += "    document.getElementById('mode').textContent = status.mode;";
  html += "  });";
  html += "}";
  html += "setInterval(refreshData, 5000);";
  html += "window.onload = refreshData;";
  html += "</script>";
  html += "</head><body>";
  html += "<h1>📻 HAM Alert Viewer</h1>";
  html += "<div class='status'>";
  html += "<div class='status-item'><span class='status-label'>IP:</span> <span class='status-value' id='ip-address'>" + WiFi.localIP().toString() + "</span></div>";
  html += "<div class='status-item'><span class='status-label'>Mode:</span> <span class='status-value' id='mode'>" + String(useRestAPI ? "REST" : "Telnet") + "</span></div>";
  html += "<div class='status-item'><span class='status-label'>Spots:</span> <span class='status-value' id='spot-count'>" + String(spotCount) + "</span></div>";
  html += "<div class='status-item'><span class='status-label'>Filter:</span> <span class='status-value'>" + (filterCallsign.length() > 0 ? filterCallsign : "None");
  if (filterBand.length() > 0) html += " / " + filterBand;
  html += "</span></div>";
  html += "</div>";
  html += "<table><thead><tr>";
  html += "<th>Callsign</th><th>Frequency</th><th>Mode</th><th>Spotter</th><th>Time</th><th>Continent</th><th>DXCC</th><th>Age</th><th>Comment</th>";
  html += "</tr></thead><tbody id='spots-body'>";
  
  if (spotCount == 0) {
    html += "<tr><td colspan='9' class='no-data'>No spots available yet...</td></tr>";
  } else {
    for (int i = 0; i < spotCount; i++) {
      String rowClass = spots[i].isNew ? "new-spot" : "old-spot";
      html += "<tr class='" + rowClass + "'>";
      html += "<td>" + spots[i].callsign + "</td>";
      html += "<td>" + formatFrequency(spots[i].frequency) + "</td>";
      html += "<td>" + spots[i].mode + "</td>";
      html += "<td>" + spots[i].spotter + "</td>";
      html += "<td>" + spots[i].time + "</td>";
      html += "<td>" + spots[i].continent + "</td>";
      html += "<td>" + spots[i].dxcc + "</td>";
      html += "<td>" + formatAge(spots[i].receivedTime) + "</td>";
      html += "<td>" + spots[i].comment + "</td>";
      html += "</tr>";
    }
  }
  
  html += "</tbody></table>";
  html += "<div class='footer'>Auto-refreshes every 5 seconds | Last update: <span id='update-time'></span></div>";
  html += "<script>document.getElementById('update-time').textContent = new Date().toLocaleTimeString();</script>";
  html += "</body></html>";
  
  return html;
}