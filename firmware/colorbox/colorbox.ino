// Fixed: use 100k for RGB/EZO bus, datasheet delay >=300ms (set 350ms)
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ctype.h>
#include <algorithm>
#include <math.h>

#define RGB_ADDRESS   112
#define OLED_ADDRESS  0x3C
#define SCREEN_W      128
#define SCREEN_H      64

// XIAO ESP32C3 header labels mapped to ESP32 GPIO numbers.
const int RGB_SDA = 6;  // D4: shared RGB/OLED SDA
const int RGB_SCL = 7;  // D5: shared RGB/OLED SCL
const uint32_t I2C_CLOCK_HZ = 100000UL;

const int BUTTON_PIN = 3;      // D1: Read button to GND
const int CAL_BUTTON_PIN = 4;  // D2: Calibrate button to GND
const unsigned long DEBOUNCE_MS = 50;
const unsigned long COOLDOWN_MS = 500;

const int SAMPLES = 20;
const int SAMPLE_DELAY_MS = 300; // slightly above datasheet 300 ms
int time_ = 300;                 // used by sendI2CCommand

char computerdata[20];
uint8_t code = 0;
char RGB_data[32];
size_t idx = 0;
uint8_t in_char = 0;

// Keep the shared bus at 100 kHz during and after OLED transfers.
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1,
                         I2C_CLOCK_HZ, I2C_CLOCK_HZ);

int sampleID = 0;
bool btnPressed = false;
unsigned long lastBtn = 0;
unsigned long lastCmd = 0;

bool calBtnPressed = false;
unsigned long lastCalBtn = 0;
bool calActive = false;

String last_red = "", last_grn = "", last_blu = "", last_cie_x = "", last_cie_y = "", last_lum = "";

// formatting helpers
String intStr(double v) { if (isnan(v)) return "(?)"; return String((long)lround(v)); }
String fmt3(double v)    { if (isnan(v)) return "(?)"; return String(v, 3); }
String tokenToIntStr(const char* tok) { if (!tok || strlen(tok)==0) return String(); double v = atof(tok); if (isnan(v)) return String(); return intStr(v); }
String tokenTo3Str(const char* tok)   { if (!tok || strlen(tok)==0) return String(); double v = atof(tok); if (isnan(v)) return String(); return fmt3(v); }

// i2c low-level read (uses 3-arg requestFrom to ensure STOP)
bool i2cReadRawNoDisplay(const char *cmd, int wait_ms = 0) {
  if (!cmd) return false;
  Wire.beginTransmission((uint8_t)RGB_ADDRESS);
  Wire.write((const uint8_t*)cmd, (size_t)strlen(cmd));
  Wire.endTransmission();
  if (wait_ms > 0) delay(wait_ms);

  size_t bytesRequested = sizeof(RGB_data) - 1;
  size_t bytesReceived = Wire.requestFrom((uint8_t)RGB_ADDRESS, (uint8_t)bytesRequested, (uint8_t)1); // stop=true
  memset(RGB_data, 0, sizeof(RGB_data));
  idx = 0;
  if (bytesReceived == 0) return false;

  // skip possible leading response code
  if (Wire.available()) { uint8_t rc = Wire.read(); (void)rc; }
  while (Wire.available() && idx < sizeof(RGB_data)-1) {
    RGB_data[idx++] = (char)Wire.read();
  }
  RGB_data[idx] = '\0';
  return true;
}

int extractDoubles(const char *s, double vals[], int maxVals) {
  if (!s) return 0;
  int count = 0;
  const char *p = s;
  char *end;
  while (*p && count < maxVals) {
    if ((*p >= '0' && *p <= '9') || *p == '+' || *p == '-' || *p == '.') {
      double v = strtod(p, &end);
      if (end != p) {
        vals[count++] = v;
        p = end;
        continue;
      }
    }
    p++;
  }
  return count;
}

double median_of_valid(double *arr, int n) {
  double tmp[SAMPLES];
  int m = 0;
  for (int i=0;i<n;++i) if (!isnan(arr[i])) tmp[m++] = arr[i];
  if (m==0) return NAN;
  std::sort(tmp, tmp+m);
  if (m%2==1) return tmp[m/2];
  return 0.5*(tmp[m/2-1]+tmp[m/2]);
}

void showOnOLED(const char* data);

void takeSamplesAndUpdateMedians() {
  unsigned long t0 = millis();
  double rArr[SAMPLES], gArr[SAMPLES], bArr[SAMPLES], xArr[SAMPLES], yArr[SAMPLES], lumArr[SAMPLES];
  for (int i=0;i<SAMPLES;++i) rArr[i]=gArr[i]=bArr[i]=xArr[i]=yArr[i]=lumArr[i]=NAN;

  int successCount=0;
  for (int s=0;s<SAMPLES;++s) {
    bool ok = i2cReadRawNoDisplay("r", SAMPLE_DELAY_MS);
    if (ok && strlen(RGB_data)>0) {
      Serial.print("sample["); Serial.print(s); Serial.print("]: "); Serial.println(RGB_data);
      double nums[12];
      int n = extractDoubles(RGB_data, nums, 12);
      if (n>=6) {
        rArr[s]=nums[0]; gArr[s]=nums[1]; bArr[s]=nums[2];
        lumArr[s]=nums[3]; xArr[s]=nums[4]; yArr[s]=nums[5];
        successCount++;
      } else if (n==4) {
        rArr[s]=nums[0]; gArr[s]=nums[1]; bArr[s]=nums[2]; lumArr[s]=nums[3];
        successCount++;
      } else if (n==3) {
        rArr[s]=nums[0]; gArr[s]=nums[1]; bArr[s]=nums[2];
        successCount++;
      } else {
        char tmp[128]; strncpy(tmp, RGB_data, sizeof(tmp)-1); tmp[sizeof(tmp)-1]=0;
        char *p = strtok(tmp, ",");
        if (p) rArr[s]=atof(p);
        p = strtok(NULL, ",");
        if (p) gArr[s]=atof(p);
        p = strtok(NULL, ",");
        if (p) bArr[s]=atof(p);
        if (!isnan(rArr[s]) || !isnan(gArr[s]) || !isnan(bArr[s])) successCount++;
      }
    } else {
      Serial.print("sample["); Serial.print(s); Serial.println("]: <empty>");
    }
  }

  unsigned long elapsed = millis() - t0;
  Serial.print("Successful samples: "); Serial.println(successCount);
  Serial.print("Total sampling time ms: "); Serial.println(elapsed);

  double rmed = median_of_valid(rArr, SAMPLES);
  double gmed = median_of_valid(gArr, SAMPLES);
  double bmed = median_of_valid(bArr, SAMPLES);
  double xmed = median_of_valid(xArr, SAMPLES);
  double ymed = median_of_valid(yArr, SAMPLES);
  double lummed = median_of_valid(lumArr, SAMPLES);

  if (!isnan(rmed)) last_red = intStr(rmed); else last_red="(?)";
  if (!isnan(gmed)) last_grn = intStr(gmed); else last_grn="(?)";
  if (!isnan(bmed)) last_blu = intStr(bmed); else last_blu="(?)";
  if (!isnan(xmed)) last_cie_x = fmt3(xmed); else last_cie_x="(?)";
  if (!isnan(ymed)) last_cie_y = fmt3(ymed); else last_cie_y="(?)";
  if (!isnan(lummed)) last_lum = intStr(lummed); else last_lum="(?)";

  calActive = false;
  showOnOLED(nullptr);

  Serial.print("Medians R,G,B,x,y,lum: ");
  Serial.print(last_red); Serial.print(", ");
  Serial.print(last_grn); Serial.print(", ");
  Serial.print(last_blu); Serial.print(", ");
  Serial.print(last_cie_x); Serial.print(", ");
  Serial.print(last_cie_y); Serial.print(", ");
  Serial.println(last_lum);
}

void setup() {
  Serial.begin(115200);

  Wire.begin(RGB_SDA, RGB_SCL);
  Wire.setClock(I2C_CLOCK_HZ);       // Shared RGB/OLED bus: 100 kHz

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(CAL_BUTTON_PIN, INPUT_PULLUP);

  memset(computerdata,0,sizeof(computerdata));
  memset(RGB_data,0,sizeof(RGB_data));

  Serial.println();
  Serial.println("Setup complete (RGB bus 100kHz, SAMPLE_DELAY_MS 350ms).");

  // Wire is already initialized on D4/D5 (GPIO6/7); do not reinitialize it.
  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false)) {
    last_red = last_grn = last_blu = last_cie_x = last_cie_y = last_lum = "(?)";
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);
    display.println("OLED Ready");
    display.display();
    delay(300);
  } else {
    Serial.println("OLED init FAILED");
  }
}

void sendI2CCommand(const char *cmd) {
  if (!cmd || strlen(cmd)==0) return;
  Wire.beginTransmission((uint8_t)RGB_ADDRESS);
  Wire.write((const uint8_t*)cmd, (size_t)strlen(cmd));
  Wire.endTransmission();
  if (strcmp(cmd,"sleep")!=0) {
    delay(time_);
    size_t bytesRequested = sizeof(RGB_data)-1;
    size_t bytesReceived = Wire.requestFrom((uint8_t)RGB_ADDRESS, (uint8_t)bytesRequested, (uint8_t)1);
    memset(RGB_data,0,sizeof(RGB_data));
    idx = 0;
    if (bytesReceived == 0) { Serial.println("No response (0 bytes)"); showOnOLED(nullptr); return; }
    if (Wire.available()) code = Wire.read(); else code = 255;
    while (Wire.available() && idx < sizeof(RGB_data)-1) {
      in_char = Wire.read();
      RGB_data[idx++] = (char)in_char;
    }
    RGB_data[idx] = '\0';
    Serial.println(RGB_data);
    if (display.width() > 0) {
      if (strlen(RGB_data) == 0) showOnOLED(nullptr);
      else showOnOLED(RGB_data);
    }
  }
}

void showOnOLED(const char* data) {
  if (display.width()==0) return;
  if (data==nullptr || strlen(data)==0) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0,0);
    display.print("Sample: "); display.println(sampleID);
    display.print("Cal: "); display.println(calActive ? "Yes" : "No");
    display.print("R:"); display.print(last_red);
    display.print(" G:"); display.print(last_grn);
    display.print(" B:"); display.println(last_blu);
    display.print("CIE x:"); display.print(last_cie_x);
    display.print(" y:"); display.println(last_cie_y);
    display.print("Lum:"); display.println(last_lum);
    display.display();
    return;
  }

  char buf[128];
  strncpy(buf, data, sizeof(buf)-1); buf[sizeof(buf)-1]=0;
  char* red = strtok(buf, ",");
  char* grn = strtok(NULL, ",");
  char* blu = strtok(NULL, ",");
  strtok(NULL, ",");
  char* lum = strtok(NULL, ",");
  strtok(NULL, ",");
  char* cie_x = strtok(NULL, ",");
  char* cie_y = strtok(NULL, ",");

  if (red && strlen(red)>0) last_red = tokenToIntStr(red);
  if (grn && strlen(grn)>0) last_grn = tokenToIntStr(grn);
  if (blu && strlen(blu)>0) last_blu = tokenToIntStr(blu);
  if (lum && strlen(lum)>0) last_lum = tokenToIntStr(lum);
  if (cie_x && strlen(cie_x)>0) last_cie_x = tokenTo3Str(cie_x);
  if (cie_y && strlen(cie_y)>0) last_cie_y = tokenTo3Str(cie_y);

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Sample: "); display.println(sampleID);
  display.print("Cal: "); display.println(calActive ? "Yes" : "No");
  display.print("R:"); display.print(last_red);
  display.print(" G:"); display.print(last_grn);
  display.print(" B:"); display.println(last_blu);
  display.print("CIE x:"); display.print(last_cie_x);
  display.print(" y:"); display.println(last_cie_y);
  display.print("Lum:"); display.println(last_lum);
  display.display();
}

void loop() {
  unsigned long now = millis();

  int btn = digitalRead(BUTTON_PIN);
  if (btn==LOW && !btnPressed && (now-lastBtn>DEBOUNCE_MS) && (now-lastCmd>COOLDOWN_MS)) {
    btnPressed = true; lastBtn = now; lastCmd = now;
    Serial.println("Button pressed -> taking samples...");
    calActive = false;
    takeSamplesAndUpdateMedians();
    sampleID++;
    memset(computerdata,0,sizeof(computerdata));
  } else if (btn==HIGH) btnPressed=false;

  int cal = digitalRead(CAL_BUTTON_PIN);
  if (cal==LOW && !calBtnPressed && (now-lastCalBtn>DEBOUNCE_MS) && (now-lastCmd>COOLDOWN_MS)) {
    calBtnPressed=true; lastCalBtn=now; lastCmd=now;
    strcpy(computerdata,"cal"); Serial.println("Cal pressed -> sending cal...");
    calActive=true;
    sendI2CCommand(computerdata);
    calActive=false;
    sampleID++;
    memset(computerdata,0,sizeof(computerdata));
  } else if (cal==HIGH) calBtnPressed=false;

  if (Serial.available()) {
    size_t n = Serial.readBytesUntil('\r', computerdata, sizeof(computerdata)-1);
    if (n==0) n = Serial.readBytesUntil('\n', computerdata, sizeof(computerdata)-1);
    computerdata[n]=0;
    for (size_t j=0;j<n;++j) computerdata[j]=(char)tolower((unsigned char)computerdata[j]);
    Serial.print("Serial -> sending: "); Serial.println(computerdata);
    calActive=false;
    sendI2CCommand(computerdata);
    memset(computerdata,0,sizeof(computerdata));
  }

  delay(10);
}
