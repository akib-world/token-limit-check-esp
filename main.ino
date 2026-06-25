#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// সরাসরি কোডের ভেতরে পিন ম্যাপিং
#define TFT_MOSI 47
#define TFT_SCLK 21
#define TFT_CS   14
#define TFT_DC   48
#define TFT_RST  39

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// ==========================================
// Max Brightness RGB565 Coral-Orange Code
// ==========================================
#define COL_BG        ST77XX_BLACK
#define COL_WHITE     ST77XX_WHITE
#define COL_RED       ST77XX_RED
// image_744c62.png এর মতো উজ্জ্বল মাটির রঙা অরেঞ্জ পেতে কাস্টম হেক্স (সর্বোচ্চ ব্রাইটনেস)
#define CLAUDE_ORANGE 0xFBE4   

// ==========================================
// State variables & Counters
// ==========================================
long usedTokens   = 0;
long limitTokens  = 200000;   
float displayPct  = 0.0;      
unsigned long lastTick = 0;
int lastPctInt = -1; // ফ্লিকারিং রোখার জন্য ট্র্যাকার

// ---- ফাংশন ঘোষণা ----
void drawStaticUI();
void drawAsymmetricClaudeLogo(int cx, int cy);
void updateProgress(float pct);

void setup() {
  Serial.begin(115200);
  delay(500);
  
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  tft.init(240, 320); 
  tft.setSPISpeed(24000000); 

  tft.setRotation(1);           // Landscape মোড
  tft.fillScreen(COL_BG); 
  tft.invertDisplay(false);     

  drawStaticUI();
}

void loop() {
  unsigned long now = millis();

  // প্রতি ৮০ মিলি-সেকেন্ড পর পর কাউন্টার আপডেট
  if (now - lastTick > 80) {
    lastTick = now;
    usedTokens += 400; 
    if (usedTokens > limitTokens) {
      usedTokens = 0; 
    }
    float pct = (float)usedTokens / (float)limitTokens;
    updateProgress(pct);
  }
}

void drawStaticUI() {
  tft.fillScreen(COL_BG);

  // 🎨 image_744c62.png এর মতো কাস্টম অসম লোগো ড্র করা
  drawAsymmetricClaudeLogo(50, 48);

  // মূল টাইটেল
  tft.setTextColor(COL_WHITE);
  tft.setTextSize(3);
  tft.setCursor(95, 22);
  tft.print("Claude AI");

  // সাবটাইটেল
  tft.setTextSize(1);
  tft.setTextColor(COL_WHITE);
  tft.setCursor(95, 55);
  tft.print("Context Window Monitor");

  // প্রোগ্রেস বারের লেবেল
  tft.setTextSize(1);
  tft.setCursor(20, 102);
  tft.print("TOKEN USAGE LIMIT");

  // প্রোগ্রেস বারের বর্ডার
  tft.drawRoundRect(18, 118, 284, 28, 6, COL_WHITE);

  // ফুটারে আপনার নাম
  tft.setCursor(20, 215);
  tft.setTextSize(1);
  tft.print("User: Mahbub Akib");
}

// ==========================================
// 🎨 image_744c62.png এর মতো রিয়েল লোগো ইঞ্জিন
// ==========================================
void drawAsymmetricClaudeLogo(int cx, int cy) {
  // ১. অসম কেন্দ্র বা কোর (Irregular central blob)
  tft.fillCircle(cx, cy, 7, CLAUDE_ORANGE);
  tft.fillCircle(cx + 2, cy - 1, 6, CLAUDE_ORANGE);

  // ২. image_744c62.png এর সুনির্দিষ্ট ১১টি ভিন্ন দৈর্ঘ্যের এবং কোণের রশ্মি (Custom Rays)
  // angle (ডিগ্রি), length, thickness
  int rays[11][3] = {
    {-75, 22, 3},  // টপ রে (সবচেয়ে দীর্ঘ ও খাড়া)
    {-45, 18, 3},  // টপ রাইট ১
    {-15, 21, 3},  // টপ রাইট ২
    {10,  20, 3},  // রাইট মিডল
    {35,  19, 3},  // বটম রাইট ১
    {65,  23, 3},  // বটম রাইট ২ (দীর্ঘ)
    {95,  20, 3},  // বটম সেন্ট্রাল
    {135, 17, 3},  // বটম লেফট
    {175, 21, 3},  // লেফট মিডল (দীর্ঘ)
    {-140, 16, 3}, // টপ লেফট ১
    {-110, 19, 3}  // টপ লেফট ২
  };

  for (int i = 0; i < 11; i++) {
    float rad = rays[i][0] * (PI / 180.0);
    int len = rays[i][1];
    int thick = rays[i][2];

    int x_end = cx + cos(rad) * len;
    int y_end = cy + sin(rad) * len;

    // স্ট্রোকটিকে মোটা করার জন্য মাল্টিপল থিকনেস লাইন ড্রয়িং
    for (int t = -thick/2; t <= thick/2; t++) {
      tft.drawLine(cx, cy + t, x_end, y_end + t, CLAUDE_ORANGE);
      tft.drawLine(cx + t, cy, x_end + t, y_end, CLAUDE_ORANGE);
    }
    // পাপড়ির মাথাগুলো গোল (Smooth brush feel) করার জন্য অ্যান্ড-ক্যাপ ডট
    tft.fillCircle(x_end, y_end, thick/2 + 1, CLAUDE_ORANGE);
  }
}

// ==========================================
// নো-ফ্লিকার প্রোগ্রেস এবং টেক্সট ইঞ্জিন
// ==========================================
void updateProgress(float pct) {
  if (pct > 1.0) pct = 1.0;
  if (pct < 0.0) pct = 0.0;

  displayPct += (pct - displayPct) * 0.35;

  int maxBarWidth = 278;
  int fillWidth = (int)(maxBarWidth * displayPct);
  int currentPctInt = (int)(displayPct * 100);

  // 🛠️ ট্রিক ১: পুরো বার না মুছে শুধু ফ্রন্টের প্রোগ্রেসটুকু ড্র করা
  uint16_t barColor = CLAUDE_ORANGE;
  if (displayPct > 0.85) barColor = COL_RED;

  if (fillWidth > 2) {
    tft.fillRoundRect(21, 121, fillWidth, 22, 4, barColor);
  }
  // যদি রিসেট হয়ে আবার লুপ শুরু হয় তখন বার খালি করার জন্য
  if (currentPctInt == 0) {
    tft.fillRoundRect(21, 121, maxBarWidth, 22, 4, COL_BG);
  }

  // 🛠️ ট্রিক ২: মান পরিবর্তন হলেই কেবল টেক্সট এরিয়া ওভাররাইট হবে (ফ্লিকারিং ০%)
  if (currentPctInt != lastPctInt) {
    lastPctInt = currentPctInt;

    // পার্সেন্টেজ টেক্সট ওভাররাইট
    tft.fillRect(20, 155, 90, 20, COL_BG); 
    tft.setTextColor(COL_WHITE);
    tft.setTextSize(2);
    tft.setCursor(20, 155);
    char pctBuf[8];
    snprintf(pctBuf, sizeof(pctBuf), "%d%%", currentPctInt);
    tft.print(pctBuf);

    // টোকেন নিউমেরিক কাউন্টার ওভাররাইট
    tft.fillRect(20, 185, 260, 15, COL_BG); 
    tft.setTextSize(1);
    tft.setCursor(20, 187);
    char tokBuf[45];
    snprintf(tokBuf, sizeof(tokBuf), "%ld / %ld tokens", usedTokens, limitTokens);
    tft.print(tokBuf);
  }
}
