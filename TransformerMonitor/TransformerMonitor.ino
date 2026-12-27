// Transformer Monitor | Sivasahoo | Classic ESP32 DevKit, bench demonstration only.
// Never connect to a transformer, mains or protection equipment.
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <string.h>

#define DEMO_MODE 1      // 1 = built-in test cases, 0 = conditioned bench signals
#define DISPLAY_TYPE 1   // 0 = serial only, 1 = 16x2 I2C LCD, 2 = SSD1306 OLED
#define CLOUD_ENABLED 0  // See README before enabling
#if !DEMO_MODE
#include <OneWire.h>
#include <DallasTemperature.h>
OneWire bus(4);
DallasTemperature probe(&bus);
#endif
#if DISPLAY_TYPE == 1
#include <LiquidCrystal_I2C.h>
constexpr uint8_t ADDRESS = 0x27;
LiquidCrystal_I2C lcd(ADDRESS, 16, 2);
#elif DISPLAY_TYPE == 2
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
constexpr uint8_t ADDRESS = 0x3C;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
#endif

constexpr uint8_t VP=35, IP=34, LEVEL=32, RESET_KEY=23;
constexpr uint8_t RELAY=33, WARN_LED=26, TRIP_LED=27, SOUND=25;
// Illustrative model units per RMS millivolt at the ADC, after conditioning.
constexpr float V_SCALE=0.024f, I_SCALE=0.002f;
constexpr uint16_t UNDER=1, OVER=2, AMPS=4, HOT=8, LOW_LEVEL=16, BAD_INPUT=32;
float volts=0, amps=0, tempC=0, levelPct=0;
bool inputsOK=false, armed=false, warning=false, displayOK=false;
uint16_t activeFaults=0, latched=0;
uint32_t lastScan=0, safeSince=0;
bool safeWindow=false;
char scenario='n';

#if CLOUD_ENABLED
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
// Fill locally only. Leave the switch off until a trusted PEM root CA is supplied.
const char SSID[]="", PASSWORD[]="", WRITE_KEY[]="";
const char ROOT_CA[] = R"PEM()PEM";
QueueHandle_t uploads=nullptr;
struct Reading { float v,i,t,l; unsigned int mask,run,valid; };
void cloudWorker(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID,PASSWORD);
  configTime(0,0,"pool.ntp.org","time.google.com");
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(20000));
    if (WiFi.status()!=WL_CONNECTED) { WiFi.reconnect(); continue; }
    Reading r;
    if (time(nullptr)<1700000000 || xQueueReceive(uploads,&r,0)!=pdTRUE) continue;
    WiFiClientSecure client;
    client.setCACert(ROOT_CA);
    HTTPClient http;
    if (!http.begin(client,"https://api.thingspeak.com/update")) continue;
    http.setTimeout(5000);
    http.addHeader("Content-Type","application/x-www-form-urlencoded");
    http.addHeader("THINGSPEAKAPIKEY",WRITE_KEY);
    char body[180];
    snprintf(body,sizeof body,"field5=%u&field6=%u&field7=%u&field8=%d",
             r.mask,r.run,r.valid,DEMO_MODE);
    if (r.valid) {
      size_t n=strlen(body);
      snprintf(body+n,sizeof body-n,"&field1=%.3f&field2=%.3f&field3=%.1f&field4=%.1f",
               r.v,r.i,r.t,r.l);
    }
    int status=http.POST(String(body));
    Serial.println(status==200 && http.getString().toInt()>0 ? "Cloud OK" : "Cloud update failed");
    http.end();
  }
}
#endif

void demoInputs() {
  volts=12; amps=0.6f; tempC=32; levelPct=75; inputsOK=true;
  switch(scenario) {
    case 'u': volts=9; break;
    case 'v': volts=15; break;
    case 'c': amps=1.4f; break;
    case 't': tempC=65; break;
    case 'l': levelPct=15; break;
    case 'w': tempC=52; break;
    case 'f': inputsOK=false; break;
    case 'm': tempC=65; amps=1.4f; break;
  }
}

#if !DEMO_MODE
void benchInputs() {
  // 200 ms covers 10 cycles at 50 Hz or 12 at 60 Hz. Remove each DC bias.
  double vs=0, is=0, vv=0, ii=0;
  unsigned count=0;
  bool clipped=false;
  const uint32_t start=micros();
  do {
    const double v=analogReadMilliVolts(VP), i=analogReadMilliVolts(IP);
    if (v<200 || v>2900 || i<200 || i>2900) clipped=true;
    vs+=v; is+=i; vv+=v*v; ii+=i*i; ++count;
    delayMicroseconds(150);
  } while ((uint32_t)(micros()-start)<200000UL);
  vs/=count; is/=count;
  volts=sqrt(fmax(0.0,vv/count-vs*vs))*V_SCALE;
  amps=sqrt(fmax(0.0,ii/count-is*is))*I_SCALE;
  const int mv=analogReadMilliVolts(LEVEL);
  levelPct=(mv-500)*0.05f;
  if (levelPct<0) levelPct=0;
  if (levelPct>100) levelPct=100;
  tempC=probe.getTempCByIndex(0);
  inputsOK=!clipped && count>=400 && vs>1300 && vs<2000 && is>1300 && is<2000
           && mv>=400 && mv<=2600 && isfinite(tempC) && tempC>=-40 && tempC<=125;
  probe.requestTemperatures();
}
#endif

const char* label() {
  if (latched & BAD_INPUT) return "INPUT";
  if (latched & HOT) return "HOT";
  if (latched & AMPS) return "O/C";
  if (latched & OVER) return "O/V";
  if (latched & UNDER) return "U/V";
  if (latched & LOW_LEVEL) return "LEVEL";
  if (warning) return "WARN";
  return armed ? "RUN" : "OFF";
}

void evaluate(uint32_t now, bool reset) {
  activeFaults=0;
  if (!inputsOK) activeFaults=BAD_INPUT;
  else {
    if (volts<10.5f) activeFaults|=UNDER;
    if (volts>13.5f) activeFaults|=OVER;
    if (amps>=1.2f) activeFaults|=AMPS;
    if (tempC>=60) activeFaults|=HOT;
    if (levelPct<=20) activeFaults|=LOW_LEVEL;
  }
  warning=inputsOK && !activeFaults && (tempC>=50 || amps>=1.0f || levelPct<30);
  latched|=activeFaults;
  if (latched) armed=false;
  if (activeFaults || warning) safeWindow=false;
  else if (!safeWindow) { safeWindow=true; safeSince=now; }
  if (reset && safeWindow && now-safeSince>=3000) {
    latched=0; armed=true;
  } else if (reset) Serial.println("Reset denied: wait for three healthy seconds.");
  // Only drive a normally-open indicator circuit in bench mode.
  digitalWrite(RELAY, armed && !DEMO_MODE ? HIGH : LOW);
  digitalWrite(WARN_LED, warning ? HIGH : LOW);
  digitalWrite(TRIP_LED, latched ? HIGH : LOW);
}

void showStatus() {
  Serial.printf("%s valid=%d V=%.2f I=%.3f T=%.1f level=%.1f active=%u latch=%u armed=%d warn=%d\n",
                label(),inputsOK,volts,amps,tempC,levelPct,(unsigned)activeFaults,
                (unsigned)latched,armed,warning);
  if (!displayOK) return;
  char top[32], bottom[32];
  if (inputsOK) {
    snprintf(top,sizeof top,"%4.1fV %4.2fA",volts,amps);
    snprintf(bottom,sizeof bottom,"%.0fC %.0f%% %s",tempC,levelPct,label());
  } else {
    snprintf(top,sizeof top,"INVALID INPUT");
    snprintf(bottom,sizeof bottom,"TRIP %u",(unsigned)latched);
  }
#if DISPLAY_TYPE == 1
  for(int row=0;row<2;row++) {
    char line[17];
    snprintf(line,sizeof line,"%-16.16s",row ? bottom : top);
    lcd.setCursor(0,row); lcd.print(line);
  }
#elif DISPLAY_TYPE == 2
  oled.clearDisplay(); oled.setCursor(0,0); oled.println(top); oled.println(bottom);
  oled.println(DEMO_MODE ? "DEMO" : "BENCH"); oled.display();
#endif
}

void setup() {
  pinMode(RELAY,OUTPUT); digitalWrite(RELAY,LOW);
  pinMode(WARN_LED,OUTPUT); pinMode(TRIP_LED,OUTPUT); pinMode(SOUND,OUTPUT);
  digitalWrite(SOUND,LOW); digitalWrite(WARN_LED,LOW); digitalWrite(TRIP_LED,LOW);
  pinMode(RESET_KEY,INPUT_PULLUP); Serial.begin(115200);
#if DISPLAY_TYPE
  Wire.begin(21,22); Wire.beginTransmission(ADDRESS);
  displayOK=Wire.endTransmission()==0;
#if DISPLAY_TYPE == 1
  if (displayOK) { lcd.init(); lcd.backlight(); }
#else
  if (displayOK) displayOK=oled.begin(SSD1306_SWITCHCAPVCC,ADDRESS,true,false);
  if (displayOK) { oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1); }
#endif
#endif
#if !DEMO_MODE
  analogSetAttenuation(ADC_11db);
  probe.begin(); probe.setResolution(12);
  probe.setWaitForConversion(false); probe.requestTemperatures();
#endif
#if CLOUD_ENABLED
  if (SSID[0] && WRITE_KEY[0] && ROOT_CA[0]) {
    uploads=xQueueCreate(1,sizeof(Reading));
    if (uploads && xTaskCreate(cloudWorker,"upload",12288,nullptr,1,nullptr)!=pdPASS)
      Serial.println("Cloud task unavailable");
  } else Serial.println("Cloud disabled: missing configuration");
#endif
  Serial.println(DEMO_MODE ? "DEMO | n w u v c t l f m | r resets" : "BENCH | press reset button to arm");
  lastScan=millis();
}

void loop() {
  static bool pending=false, raw=false, stable=false, buttonReady=false;
  static uint32_t changed=0;
  const uint32_t now=millis();
  const bool down=digitalRead(RESET_KEY)==LOW;
  if (down!=raw) { raw=down; changed=now; }
  if (now-changed>=40) {
    if (!down) buttonReady=true;
    if (down && !stable && buttonReady) pending=true;
    stable=down;
  }
#if DEMO_MODE
  while (Serial.available()) {
    int ch=Serial.read();
    if (ch=='r') pending=true;
    else if (ch>0 && strchr("nwuvctlfm",ch)) scenario=(char)ch;
  }
#endif
  if (now-lastScan>=1000) {
    lastScan=now;
#if DEMO_MODE
    demoInputs();
#else
    benchInputs();
#endif
    evaluate(millis(),pending); pending=false;
    showStatus();
#if CLOUD_ENABLED
    if (uploads) {
      Reading r={volts,amps,tempC,levelPct,latched,armed,inputsOK};
      xQueueOverwrite(uploads,&r);
    }
#endif
  }
  digitalWrite(SOUND,latched && millis()%2000<150 ? HIGH : LOW);
  delay(5);
}
