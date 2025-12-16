#include <SPI.h>
#include <TFT_eSPI.h>       // Hardware-specific library
#include <FS.h>             // File System support - must be before WiFiManager
using namespace fs;         // Make fs::FS available as FS for WiFiManager
#include <WiFiManager.h>    // https://github.com/tzapu/WiFiManager
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>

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

// --- VARIABLES ---
#define SCREEN_WIDTH  480
#define SCREEN_HEIGHT 320
#define MAX_SPOTS 50

// Spot history
struct Spot {
  String callsign;
  String frequency;
  String mode;
  String spotter;
  String time;
  String dxcc;
  String comment;
  bool isNew;
};

Spot spots[MAX_SPOTS];
int spotCount = 0;
int displayOffset = 0;  // For scrolling
unsigned long lastFetchTime = 0;
const unsigned long FETCH_INTERVAL = 30000; // Fetch every 30 seconds
bool useRestAPI = true;  // Use REST API instead of telnet

// --- FUNCTION DECLARATIONS ---
void saveParamsCallback();
void drawHeader();
void displayStatus(String message);
void fetchAlertsREST();
void parseAlertsJSON(String json);
void addSpot(JsonObject spot);
void connectToHamAlert();
void processLineTelnet(String line);
void displayAllSpots();
void displaySpotLine(int index, int yPos);

void setup() {
  Serial.begin(115200);
  
  // 1. Initialize Screen
  tft.init();
  tft.setRotation(1); // Landscape
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  
  tft.println("Initializing...");
  
  // Load preferences
  preferences.begin("hamalert", false);
  hamAlertUser = preferences.getString("username", "");
  hamAlertPass = preferences.getString("password", "");
  filterCallsign = preferences.getString("callsign", "");
  filterBand = preferences.getString("band", "");
  useRestAPI = preferences.getBool("useREST", true);
  
  tft.println("Connect to WiFi AP:");
  tft.println(" 'HamAlert-Setup'");
  tft.println("to configure network.");

  // 2. WiFi Manager (Captive Portal) with custom parameters
  WiFiManager wm;
  // wm.resetSettings(); // Uncomment this if you get stuck and need to reset wifi
  
  // Add custom parameters for HAM Alert credentials
  WiFiManagerParameter custom_username("username", "HAM Alert Username", hamAlertUser.c_str(), 40);
  WiFiManagerParameter custom_password("password", "HAM Alert Password", hamAlertPass.c_str(), 40, "type='password'");
  WiFiManagerParameter custom_callsign("callsign", "Filter Callsign (optional)", filterCallsign.c_str(), 20);
  WiFiManagerParameter custom_band("band", "Filter Band (optional, e.g. 20m)", filterBand.c_str(), 10);
  WiFiManagerParameter custom_api("<br><label>Use REST API (recommended)</label>");
  WiFiManagerParameter custom_apicheck("userest", "Use REST API", "T", 2, "type='checkbox' checked='checked'");
  
  wm.addParameter(&custom_username);
  wm.addParameter(&custom_password);
  wm.addParameter(&custom_callsign);
  wm.addParameter(&custom_band);
  wm.addParameter(&custom_api);
  wm.addParameter(&custom_apicheck);
  
  // Custom connection timeout (optional)
  wm.setConfigPortalTimeout(300); // 5 minutes
  wm.setSaveParamsCallback(saveParamsCallback);
  
  bool res = wm.autoConnect("HamAlert-Setup"); // AP Name

  if(!res) {
    tft.println("Failed to connect. Restarting...");
    delay(3000);
    ESP.restart();
  } 
  
  // Save parameters
  hamAlertUser = custom_username.getValue();
  hamAlertPass = custom_password.getValue();
  filterCallsign = custom_callsign.getValue();
  filterBand = custom_band.getValue();
  useRestAPI = String(custom_apicheck.getValue()) == "T";
  
  preferences.putString("username", hamAlertUser);
  preferences.putString("password", hamAlertPass);
  preferences.putString("callsign", filterCallsign);
  preferences.putString("band", filterBand);
  preferences.putBool("useREST", useRestAPI);
  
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

void saveParamsCallback() {
  Serial.println("Parameters saved via callback");
}

void loop() {
  if (useRestAPI) {
    // REST API mode - fetch periodically
    if (millis() - lastFetchTime > FETCH_INTERVAL) {
      fetchAlertsREST();
      lastFetchTime = millis();
    }
  } else {
    // Telnet mode - maintain persistent connection
    if (!client.connected()) {
      connectToHamAlert();
    }
    
    if (client.available()) {
      String line = client.readStringUntil('\n');
      processLineTelnet(line);
    }
  }
  
  // Check for WiFi disconnection
  if (WiFi.status() != WL_CONNECTED) {
    displayStatus("WiFi disconnected! Reconnecting...");
    delay(5000);
    ESP.restart();
  }
  
  delay(100);
}

// REST API fetch function
void fetchAlertsREST() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  displayStatus("Fetching alerts...");
  
  HTTPClient http;
  
  // Build URL for HAM Alert API
  // Note: HAM Alert may require authentication or specific API endpoints
  // Check https://hamalert.org/api.php for documentation
  String url = "https://hamalert.org/api.php";
  
  // Add authentication if available
  if (hamAlertUser.length() > 0) {
    url += "?user=" + hamAlertUser + "&pass=" + hamAlertPass;
  }
  
  // Add filters
  if (filterCallsign.length() > 0) {
    url += "&callsign=" + filterCallsign;
  }
  if (filterBand.length() > 0) {
    url += "&band=" + filterBand;
  }
  
  Serial.println("Fetching from: " + url);
  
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
  spots[spotCount].comment = spot["comment"] | spot["comments"] | "";
  spots[spotCount].isNew = true;
  
  spotCount++;
}

// Telnet connection function
void connectToHamAlert() {
  displayStatus("Connecting to HamAlert telnet...");

  if (client.connect(hamAlertHost, hamAlertPort)) {
    Serial.println("Connected to HamAlert");
    
    // Perform Login Sequence
    // HamAlert Telnet expects standard login
    delay(500);
    if (client.available()) Serial.println(client.readString()); // Clear banner
    
    client.print(hamAlertUser);
    client.print("\r\n");
    delay(500);
    
    client.print(hamAlertPass);
    client.print("\r\n");
    delay(500);

    // CRITICAL: Switch to JSON mode for easier parsing
    // Standard cluster text is hard to parse; JSON is clean.
    client.print("set/json\r\n");
    
    tft.fillScreen(TFT_BLACK);
    drawHeader();
    displayStatus("Connected to telnet");
  } else {
    Serial.println("Connection failed");
    displayStatus("Connection Failed. Retrying...");
    delay(5000);
  }
}

void drawHeader() {
  tft.fillRect(0, 0, SCREEN_WIDTH, 35, TFT_NAVY);
  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(2);
  tft.setCursor(5, 8);
  tft.print("Callsign");
  tft.setCursor(140, 8);
  tft.print("Freq");
  tft.setCursor(250, 8);
  tft.print("Mode");
  tft.setCursor(340, 8);
  tft.print("Spotter");
  
  // WiFi status indicator
  if (WiFi.status() == WL_CONNECTED) {
    tft.fillCircle(SCREEN_WIDTH - 15, 18, 8, TFT_GREEN);
  } else {
    tft.fillCircle(SCREEN_WIDTH - 15, 18, 8, TFT_RED);
  }
}

void displayStatus(String message) {
  // Status bar at bottom
  tft.fillRect(0, SCREEN_HEIGHT - 25, SCREEN_WIDTH, 25, TFT_DARKGREY);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(5, SCREEN_HEIGHT - 18);
  tft.print(message);
  Serial.println(message);
}

// Process telnet line
void processLineTelnet(String line) {
  Serial.println(line); // Debug
  
  // We only care about lines that look like JSON
  if (!line.startsWith("{")) return;

  // Parse JSON
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, line);

  if (error) {
    Serial.print("deserializeJson() failed: ");
    Serial.println(error.c_str());
    return;
  }

  // Add new spot to the beginning of array
  if (spotCount < MAX_SPOTS) {
    // Shift existing spots down
    for (int i = spotCount; i > 0; i--) {
      spots[i] = spots[i-1];
    }
    spotCount++;
  } else {
    // Array full, shift everything
    for (int i = MAX_SPOTS - 1; i > 0; i--) {
      spots[i] = spots[i-1];
    }
  }
  
  // Add new spot at position 0
  JsonObject spot = doc.as<JsonObject>();
  addSpot(spot);
  
  // Refresh display
  displayAllSpots();
}

void displayAllSpots() {
  // Clear display area (below header, above status)
  tft.fillRect(0, 35, SCREEN_WIDTH, SCREEN_HEIGHT - 60, TFT_BLACK);
  
  if (spotCount == 0) {
    tft.setCursor(10, 60);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(2);
    tft.println("No spots available yet...");
    return;
  }
  
  int yPos = 40;
  int lineHeight = 22;
  int maxDisplaySpots = (SCREEN_HEIGHT - 60) / lineHeight;
  
  for (int i = displayOffset; i < spotCount && i < (displayOffset + maxDisplaySpots); i++) {
    displaySpotLine(i, yPos);
    yPos += lineHeight;
  }
}

void displaySpotLine(int index, int yPos) {
  Spot &spot = spots[index];
  
  // Alternate row colors for better readability
  if (index % 2 == 0) {
    tft.fillRect(0, yPos, SCREEN_WIDTH, 22, TFT_BLACK);
  } else {
    tft.fillRect(0, yPos, SCREEN_WIDTH, 22, 0x0841); // Very dark blue
  }
  
  // Highlight new spots
  uint16_t textColor = spot.isNew ? TFT_CYAN : TFT_GREEN;
  tft.setTextColor(textColor, (index % 2 == 0) ? TFT_BLACK : 0x0841);
  tft.setTextSize(1);
  
  // Callsign
  tft.setCursor(5, yPos + 5);
  String displayCall = spot.callsign;
  if (displayCall.length() > 12) displayCall = displayCall.substring(0, 12);
  tft.print(displayCall);
  
  // Frequency
  tft.setCursor(140, yPos + 5);
  String displayFreq = spot.frequency;
  if (displayFreq.length() > 10) displayFreq = displayFreq.substring(0, 10);
  tft.print(displayFreq);
  
  // Mode
  tft.setCursor(250, yPos + 5);
  String displayMode = spot.mode;
  if (displayMode.length() > 8) displayMode = displayMode.substring(0, 8);
  tft.print(displayMode);
  
  // Spotter
  tft.setCursor(340, yPos + 5);
  String displaySpotter = spot.spotter;
  if (displaySpotter.length() > 12) displaySpotter = displaySpotter.substring(0, 12);
  tft.print(displaySpotter);
  
  // Mark as not new after first display
  spots[index].isNew = false;
}