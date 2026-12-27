/*
=========================================================
L-CAM FINAL ULTIMATE STABLE
ESP32-CAM AI THINKER
=========================================================
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>

#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

#include <Wire.h>

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <FluxGarage_RoboEyes.h>

#include "esp_camera.h"

#include "FS.h"
#include "SD_MMC.h"

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

#include "kucing_scuba_scuba_cat.h"

/*
=========================================================
WIFI CREDENTIALS
=========================================================
*/

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

/*
=========================================================
TELEGRAM
=========================================================
*/

String BOTtoken = "YOUR_TELEGRAM_BOT_TOKEN";
String CHAT_ID  = "YOUR_TELEGRAM_CHAT_ID";

WiFiClientSecure clientTCP;

UniversalTelegramBot bot(
  BOTtoken,
  clientTCP
);

unsigned long lastTimeBotRan = 0;
int botRequestDelay = 1200;

/*
=========================================================
OLED
=========================================================
*/

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT   64
#define OLED_RESET      -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

RoboEyes<Adafruit_SSD1306> roboEyes(display);

/*
=========================================================
BUTTON PINS
=========================================================
*/

#define SHUTTER_BUTTON 13
#define FLASH_BUTTON   12

/*
=========================================================
FLASH LED
=========================================================
*/

#define FLASH_LED 4

/*
=========================================================
BUZZER
=========================================================
*/

#define BUZZER_PIN        14
#define BUZZER_RESOLUTION  8

/*
=========================================================
GLOBAL STATE
=========================================================
*/

bool flashState      = false;
bool lastFlashButton = HIGH;
bool isCapturing     = false;
bool offlineMode     = false;

int pictureNumber = 0;
int currentEffect = 0;

/*
=========================================================
CAMERA PINS - AI THINKER
=========================================================
*/

#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27
#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22

/*
=========================================================
BUZZER FUNCTIONS
Pakai ledcWriteTone(pin, freq) langsung — ESP32 Arduino >=3.x
Tidak perlu channel eksplisit karena ledcAttach sudah
mengikat pin ke timer internal secara otomatis
=========================================================
*/

void playBuzzer(int freq, int duration) {
  ledcWriteTone(BUZZER_PIN, freq);
  delay(duration);
  // Frekuensi 0 = matikan PWM tone
  ledcWriteTone(BUZZER_PIN, 0);
}

void beepBoot() {
  playBuzzer(1800, 100);
  delay(140);
  playBuzzer(2400, 120);
}

void beepFlash() {
  playBuzzer(1400, 90);
}

// beepShutter dipanggil SEKALI di awal savePhoto — tidak diulang
void beepShutter() {
  playBuzzer(2600, 120);
}

void beepCommand() {
  playBuzzer(2000, 60);
}

void beepOnline() {
  playBuzzer(2500, 120);
  delay(150);
  playBuzzer(3200, 160);
}

void beepOffline() {
  playBuzzer(1200, 250);
  delay(280);
  playBuzzer(800, 350);
}

/*
=========================================================
OLED HELPER
oledCenterText  — cetak teks center horizontal di baris Y
oledMessage     — clear display lalu tampilkan 1 pesan center
Semua teks dipaksa UPPERCASE sebelum ditampilkan
=========================================================
*/

void oledCenterText(String text, int y, int textSize) {

  display.setTextSize(textSize);
  display.setTextColor(WHITE);

  int16_t  x1, y1;
  uint16_t w, h;

  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  // Hitung posisi X agar teks berada tepat di tengah layar
  int x = (SCREEN_WIDTH - w) / 2;
  display.setCursor(x, y);
  display.print(text);
}

void oledMessage(String text) {

  // Paksa semua karakter jadi kapital
  text.toUpperCase();

  display.clearDisplay();

  // Tampilkan di tengah layar, vertikal sekitar baris 28
  oledCenterText(text, 28, 1);

  display.display();
}

/*
=========================================================
BOOT SCREEN
=========================================================
*/

void showBootScreen() {

  display.clearDisplay();

  // "L-CAM" ukuran besar, center
  oledCenterText("L-CAM", 22, 2);

  display.display();

  delay(1200);
}

/*
=========================================================
LOADING ANIMATION
Dua bola berputar bersamaan:
- Bola SOLID  : orbit luar, searah jarum jam, cepat
- Bola HOLLOW : orbit dalam, berlawanan arah, lambat
Teks "LOADING..." di bawah dengan titik beranimasi
=========================================================
*/

void showLoadingAnimation() {

  // Pusat animasi sedikit ke atas agar ada ruang teks di bawah
  int cx = 64;
  int cy = 24;

  int outerRadius = 16; // radius orbit bola solid
  int innerRadius = 9;  // radius orbit bola hollow

  for (int i = 0; i < 48; i++) {

    display.clearDisplay();

    // --- Bola SOLID (orbit luar, searah jarum jam) ---
    float angle1 = (float)i * 0.20f;
    int sx = cx + (int)(cos(angle1) * outerRadius);
    int sy = cy + (int)(sin(angle1) * outerRadius);
    display.fillCircle(sx, sy, 4, WHITE);

    // --- Bola HOLLOW (orbit dalam, berlawanan arah) ---
    float angle2 = -(float)i * 0.30f;
    int hx = cx + (int)(cos(angle2) * innerRadius);
    int hy = cy + (int)(sin(angle2) * innerRadius);
    display.drawCircle(hx, hy, 3, WHITE);

    // Titik kecil di tengah sebagai sumbu
    display.fillCircle(cx, cy, 1, WHITE);

    // --- Teks "LOADING" + titik animasi di bawah ---
    // Titik berganti setiap 5 frame: 0 → 1 → 2 → 3 → ulang
    int dotCount = (i / 5) % 4;
    String loadingText = "LOADING";
    for (int d = 0; d < dotCount; d++) {
      loadingText += ".";
    }

    oledCenterText(loadingText, 50, 1);

    display.display();

    delay(38);
  }
}

/*
=========================================================
WIFI ICON HELPER
Menggambar ikon WiFi klasik: titik akses di bawah + busur bertingkat
level 0 = hanya titik
level 1 = titik + busur kecil
level 2 = titik + busur kecil + sedang
level 3 = titik + semua busur
cx, cy = koordinat titik akses (bagian bawah ikon)
=========================================================
*/

void drawWifiIcon(int cx, int cy, int level) {

  // Titik akses (dot di bawah)
  display.fillCircle(cx, cy, 2, WHITE);

  if (level >= 1) {
    // Busur kecil — hanya bagian atas setengah lingkaran
    display.drawCircle(cx, cy, 6, WHITE);
    // Hapus bagian bawah busur dengan persegi hitam
    display.fillRect(cx - 7, cy, 15, 8, BLACK);
  }

  if (level >= 2) {
    // Busur sedang
    display.drawCircle(cx, cy, 11, WHITE);
    display.fillRect(cx - 12, cy, 25, 13, BLACK);
  }

  if (level >= 3) {
    // Busur besar
    display.drawCircle(cx, cy, 16, WHITE);
    display.fillRect(cx - 17, cy, 35, 18, BLACK);
  }
}

/*
=========================================================
WIFI SEARCH ANIMATION
Ikon WiFi dengan animasi pulse level 1 → 2 → 3
Teks "CARI WIFI..." dengan titik beranimasi di atas ikon
Dipakai di dalam connectWiFi() selama polling status
=========================================================
*/

void showWifiSearchFrame(int frame) {

  display.clearDisplay();

  // Pulse level 0→1→2→3→ulang setiap 3 frame
  int level = (frame % 4);

  // Posisi ikon WiFi: center X, Y agak ke bawah
  int iconX = 64;
  int iconY = 42;
  drawWifiIcon(iconX, iconY, level);

  // Teks di atas ikon
  int dotCount = (frame / 2) % 4;
  String wifiText = "CARI WIFI";
  for (int d = 0; d < dotCount; d++) {
    wifiText += ".";
  }

  oledCenterText(wifiText, 6, 1);

  display.display();
}

/*
=========================================================
GIF SPLASH
=========================================================
*/

void showCatGIF() {

  for (int i = 0; i < KUCING_SCUBA_SCUBA_CAT_FRAME_COUNT; i++) {

    display.clearDisplay();

    display.drawBitmap(
      0, 0,
      kucing_scuba_scuba_cat[i],
      KUCING_SCUBA_SCUBA_CAT_WIDTH,
      KUCING_SCUBA_SCUBA_CAT_HEIGHT,
      WHITE
    );

    display.display();

    delay(kucing_scuba_scuba_cat_delays[i]);
  }
}

/*
=========================================================
ROBO EYES INIT
Mood ANGRY hanya untuk flash toggle — tidak dipakai di sini
Mood awal: DEFAULT atau HAPPY secara random
=========================================================
*/

void initRoboEyes() {

  roboEyes.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 100);

  roboEyes.setAutoblinker(ON, 3, 2);

  roboEyes.setIdleMode(ON, 2, 2);

  roboEyes.setCuriosity(ON);

  // Flicker singkat saat pertama menyala (efek "bangun")
  roboEyes.setHFlicker(ON, 2);

  for (int i = 0; i < 15; i++) {
    roboEyes.update();
    delay(40);
  }

  roboEyes.setHFlicker(OFF, 0);

  // Mood awal random antara DEFAULT dan HAPPY
  int mood = random(0, 2);
  if (mood == 0) roboEyes.setMood(DEFAULT);
  if (mood == 1) roboEyes.setMood(HAPPY);
}

/*
=========================================================
SD MOUNT
=========================================================
*/

bool mountSD() {

  if (SD_MMC.begin("/sdcard", true, false, SDMMC_FREQ_DEFAULT)) {
    return true;
  }

  return false;
}

/*
=========================================================
CAMERA INIT
=========================================================
*/

void initCamera(framesize_t frameSize, int quality) {

  // Deinit dulu sebelum reinit — wajib untuk ganti resolusi
  esp_camera_deinit();
  delay(200);

  camera_config_t config;

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;

  config.pin_d0    = Y2_GPIO_NUM;
  config.pin_d1    = Y3_GPIO_NUM;
  config.pin_d2    = Y4_GPIO_NUM;
  config.pin_d3    = Y5_GPIO_NUM;
  config.pin_d4    = Y6_GPIO_NUM;
  config.pin_d5    = Y7_GPIO_NUM;
  config.pin_d6    = Y8_GPIO_NUM;
  config.pin_d7    = Y9_GPIO_NUM;

  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = frameSize;
  config.jpeg_quality = quality;

  // Gunakan 2 frame buffer jika PSRAM tersedia
  // Analoginya: double buffering di game — satu frame diproses,
  // satu lagi sudah siap — hasilnya lebih smooth
  config.fb_count    = psramFound() ? 2 : 1;
  config.fb_location = CAMERA_FB_IN_PSRAM;

  esp_err_t err = esp_camera_init(&config);

  if (err != ESP_OK) {
    Serial.println("Camera Init Failed");
    oledMessage("CAM ERROR");
    delay(2000);
    return;
  }

  sensor_t* s = esp_camera_sensor_get();

  /*
  =========================================================
  IMAGE QUALITY SETTINGS
  =========================================================
  */

  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, -1);
  s->set_sharpness(s, 2);
  s->set_denoise(s, 1);

  /*
  =========================================================
  EFFECT
  =========================================================
  */

  s->set_special_effect(s, currentEffect);

  /*
  =========================================================
  WHITE BALANCE
  =========================================================
  */

  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);

  /*
  =========================================================
  EXPOSURE
  =========================================================
  */

  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 1);
  s->set_ae_level(s, 1);

  /*
  =========================================================
  GAIN
  =========================================================
  */

  s->set_gain_ctrl(s, 1);
  s->set_agc_gain(s, 0);
  s->set_gainceiling(s, GAINCEILING_64X);

  /*
  =========================================================
  IMAGE CORRECTION
  =========================================================
  */

  s->set_bpc(s, 1);
  s->set_wpc(s, 1);
  s->set_raw_gma(s, 1);
  s->set_lenc(s, 1);
  s->set_dcw(s, 1);

  /*
  =========================================================
  FLIP
  =========================================================
  */

  s->set_hmirror(s, 0);
  s->set_vflip(s, 0);
}

/*
=========================================================
SAVE PHOTO
- beepShutter() dipanggil SEKALI di awal, tidak diulang
- Tidak ada mood change di sini (ANGRY hanya untuk flash)
- Setelah file tersimpan ke SD, tampilkan "SAVED" besar di center
=========================================================
*/

String savePhoto(bool previewMode) {

  isCapturing = true;

  // Buzz SATU KALI — karena savePhoto hanya dipanggil sekali
  // per tekan tombol, buzz ini tidak akan berulang
  beepShutter();

  oledMessage(previewMode ? "PREVIEW" : "CAPTURE");

  if (previewMode) {
    initCamera(FRAMESIZE_QVGA, 18);
  } else {
    initCamera(FRAMESIZE_SXGA, 6);
  }

  // Bersihkan OLED sebelum flash agar tidak ada ghosting
  display.clearDisplay();
  display.display();
  delay(40);

  // Flash kilat singkat saat capture
  digitalWrite(FLASH_LED, HIGH);
  delay(60);
  digitalWrite(FLASH_LED, LOW);
  delay(100);

  // Mount SD card
  if (!mountSD()) {
    oledMessage("SD FAIL");
    isCapturing = false;
    return "";
  }

  // Ambil frame buffer dari kamera
  camera_fb_t* fb = esp_camera_fb_get();

  if (!fb) {
    SD_MMC.end();
    oledMessage("CAM FAIL");
    isCapturing = false;
    return "";
  }

  // Tentukan path file
  String path;

  if (previewMode) {
    path = "/preview.jpg";
  } else {
    pictureNumber++;
    path = "/photo" + String(pictureNumber) + ".jpg";
  }

  // Buka file untuk ditulis
  File file = SD_MMC.open(path.c_str(), FILE_WRITE);

  if (!file) {
    esp_camera_fb_return(fb);
    SD_MMC.end();
    oledMessage("WRITE FAIL");
    isCapturing = false;
    return "";
  }

  // Tulis data gambar ke SD card
  file.write(fb->buf, fb->len);
  file.close();

  // Kembalikan frame buffer ke pool agar memori dibebaskan
  esp_camera_fb_return(fb);

  SD_MMC.end();

  // Tampilkan "SAVED" besar + nama file kecil di bawahnya
  // Ini muncul SETELAH data benar-benar tersimpan ke SD
  display.clearDisplay();
  oledCenterText("SAVED", 18, 2);
  oledCenterText(path, 46, 1);
  display.display();
  delay(1200);

  isCapturing = false;

  return path;
}

/*
=========================================================
SEND PHOTO VIA TELEGRAM
Kirim file JPEG dari SD card ke Telegram menggunakan
multipart/form-data — sama seperti upload form di browser
=========================================================
*/

void sendPhotoFromSD(String filename) {

  if (offlineMode) return;

  if (!filename.startsWith("/")) {
    filename = "/" + filename;
  }

  if (!mountSD()) return;

  File file = SD_MMC.open(filename);

  if (!file) {
    SD_MMC.end();
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  String head =
    "--ESP32\r\n"
    "Content-Disposition: form-data; name=\"chat_id\";\r\n\r\n"
    + CHAT_ID +
    "\r\n--ESP32\r\n"
    "Content-Disposition: form-data; name=\"photo\"; filename=\""
    + filename +
    "\"\r\nContent-Type: image/jpeg\r\n\r\n";

  String tail = "\r\n--ESP32--\r\n";

  uint32_t imageLen = file.size();
  uint32_t totalLen = head.length() + imageLen + tail.length();

  if (!client.connect("api.telegram.org", 443)) {
    file.close();
    SD_MMC.end();
    return;
  }

  client.println("POST /bot" + BOTtoken + "/sendPhoto HTTP/1.1");
  client.println("Host: api.telegram.org");
  client.println("Content-Length: " + String(totalLen));
  client.println("Content-Type: multipart/form-data; boundary=ESP32");
  client.println();

  client.print(head);

  // Kirim data gambar per 1024 byte
  // Jangan langsung kirim semua — ESP32 RAM terbatas
  uint8_t buffer[1024];

  while (file.available()) {
    size_t len = file.read(buffer, sizeof(buffer));
    client.write(buffer, len);
  }

  client.print(tail);

  file.close();
  SD_MMC.end();

  // Tunggu sebentar agar server Telegram selesai menerima data
  delay(500);
}

/*
=========================================================
STORAGE INFO
=========================================================
*/

String getStorageInfo() {

  if (!mountSD()) {
    return "SD FAIL";
  }

  uint64_t total = SD_MMC.totalBytes() / (1024 * 1024);
  uint64_t used  = SD_MMC.usedBytes()  / (1024 * 1024);

  SD_MMC.end();

  return "USED " + String(used) + "MB / " + String(total) + "MB";
}

/*
=========================================================
GALLERY LIST
=========================================================
*/

String getGalleryList() {

  if (!mountSD()) {
    return "SD FAIL";
  }

  File   root = SD_MMC.open("/");
  String list = "GALLERY\n\n";
  File   file = root.openNextFile();

  while (file) {
    list += String(file.name()) + "\n";
    file = root.openNextFile();
  }

  SD_MMC.end();

  return list;
}

/*
=========================================================
HANDLE TELEGRAM COMMANDS
=========================================================
*/

void handleNewMessages(int numNewMessages) {

  if (offlineMode) return;

  for (int i = 0; i < numNewMessages; i++) {

    String text    = bot.messages[i].text;
    String chat_id = bot.messages[i].chat_id;

    // Abaikan pesan dari chat ID yang bukan milik kita
    if (chat_id != CHAT_ID) continue;

    beepCommand();

    /*
    =========================================================
    /start
    =========================================================
    */

    if (text == "/start") {

      String msg;
      msg += "L-CAM ONLINE\n\n";
      msg += "/preview\n";
      msg += "/shutter\n";
      msg += "/gallery\n";
      msg += "/storage\n";
      msg += "/flash\n";
      msg += "/effect_negative\n";
      msg += "/effect_normal\n";

      bot.sendMessage(CHAT_ID, msg, "");
    }

    /*
    =========================================================
    /preview — ambil foto kualitas rendah lalu kirim
    =========================================================
    */

    if (text == "/preview") {

      String path = savePhoto(true);

      if (path != "") {
        sendPhotoFromSD(path);
      }
    }

    /*
    =========================================================
    /shutter — ambil foto kualitas tinggi lalu kirim ke Telegram
    =========================================================
    */

    if (text == "/shutter") {

      String path = savePhoto(false);

      // Setelah tersimpan di SD, langsung kirim ke Telegram
      if (path != "") {
        sendPhotoFromSD(path);
      }
    }

    /*
    =========================================================
    /gallery
    =========================================================
    */

    if (text == "/gallery") {
      bot.sendMessage(CHAT_ID, getGalleryList(), "");
    }

    /*
    =========================================================
    /storage
    =========================================================
    */

    if (text == "/storage") {
      bot.sendMessage(CHAT_ID, getStorageInfo(), "");
    }

    /*
    =========================================================
    /flash — toggle flash + ubah mood ANGRY saat flash nyala
    ANGRY hanya dipakai di sini dan di flash button fisik
    =========================================================
    */

    if (text == "/flash") {

      flashState = !flashState;

      digitalWrite(FLASH_LED, flashState);

      // Ekspresi ANGRY otomatis saat flash berubah state
      roboEyes.setMood(ANGRY);
      beepFlash();

      bot.sendMessage(
        CHAT_ID,
        flashState ? "FLASH ON" : "FLASH OFF",
        ""
      );

      delay(250);

      roboEyes.setMood(DEFAULT);
    }

    /*
    =========================================================
    /effect_negative
    =========================================================
    */

    if (text == "/effect_negative") {

      currentEffect = 1;
      initCamera(FRAMESIZE_QVGA, 18);
      playBuzzer(2200, 120);
      oledMessage("NEGATIVE");
      bot.sendMessage(CHAT_ID, "NEGATIVE MODE", "");
    }

    /*
    =========================================================
    /effect_normal
    =========================================================
    */

    if (text == "/effect_normal") {

      currentEffect = 0;
      initCamera(FRAMESIZE_QVGA, 18);
      playBuzzer(1800, 120);
      oledMessage("NORMAL");
      bot.sendMessage(CHAT_ID, "NORMAL MODE", "");
    }
  }
}

/*
=========================================================
CONNECT WIFI
Tampilkan animasi "CARI WIFI..." dengan ikon WiFi pulse
sambil polling status koneksi (max 10 detik)
Setelah selesai tampilkan ONLINE atau OFFLINE
=========================================================
*/

void connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startTime = millis();
  int frame = 0;

  // Loop animasi selama menunggu koneksi
  while (
    WiFi.status() != WL_CONNECTED
    && millis() - startTime < 10000
  ) {
    showWifiSearchFrame(frame);
    frame++;

    // update() di sini agar roboEyes tidak freeze
    // tapi OLED sedang dipakai animasi, jadi skip update display
    delay(280);
  }

  if (WiFi.status() == WL_CONNECTED) {

    offlineMode = false;
    oledMessage("ONLINE");
    beepOnline();
    clientTCP.setInsecure();

  } else {

    offlineMode = true;
    oledMessage("OFFLINE");
    beepOffline();
  }

  // Tahan layar status sebentar sebelum lanjut
  delay(1000);
}

/*
=========================================================
SETUP
=========================================================
*/

void setup() {

  // Matikan brownout detector
  // ESP32-CAM sering restart saat beban tinggi karena drop tegangan
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);

  pinMode(SHUTTER_BUTTON, INPUT_PULLUP);
  pinMode(FLASH_BUTTON,   INPUT_PULLUP);
  pinMode(FLASH_LED,      OUTPUT);

  digitalWrite(FLASH_LED, LOW);

  /*
  =========================================================
  BUZZER INIT
  ESP32 Arduino >=3.x: ledcAttach(pin, freq_default, resolution)
  Setelah ini cukup panggil ledcWriteTone(BUZZER_PIN, freq)
  Tidak perlu BUZZER_CHANNEL lagi
  =========================================================
  */

  ledcAttach(BUZZER_PIN, 2000, BUZZER_RESOLUTION);

  /*
  =========================================================
  OLED I2C
  GPIO 1 = SDA, GPIO 3 = SCL pada AI Thinker
  =========================================================
  */

  Wire.begin(1, 3, 100000);

  display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);

  /*
  =========================================================
  BOOT SEQUENCE
  =========================================================
  */

  beepBoot();

  showBootScreen();

  showLoadingAnimation();   // Dual circle + teks LOADING...

  showCatGIF();

  initRoboEyes();

  /*
  =========================================================
  CAMERA INIT
  Mulai dengan resolusi rendah (cepat)
  =========================================================
  */

  initCamera(FRAMESIZE_QVGA, 18);

  /*
  =========================================================
  WIFI + ANIMASI CARI WIFI
  =========================================================
  */

  connectWiFi();

  /*
  =========================================================
  NOTIFIKASI TELEGRAM
  =========================================================
  */

  if (!offlineMode) {
    bot.sendMessage(CHAT_ID, "L-CAM ONLINE", "");
  }
}

/*
=========================================================
LOOP
=========================================================
*/

void loop() {

  roboEyes.update();

  /*
  =========================================================
  TELEGRAM POLLING
  Cek pesan baru setiap botRequestDelay ms
  =========================================================
  */

  if (
    !offlineMode
    && millis() > lastTimeBotRan + botRequestDelay
  ) {

    int numNewMessages = bot.getUpdates(
      bot.last_message_received + 1
    );

    while (numNewMessages) {

      handleNewMessages(numNewMessages);

      numNewMessages = bot.getUpdates(
        bot.last_message_received + 1
      );
    }

    lastTimeBotRan = millis();
  }

  /*
  =========================================================
  FLASH BUTTON FISIK
  Deteksi falling edge (HIGH→LOW) = satu kali tekan
  ANGRY saat flash toggle — mood kembali DEFAULT setelah 200ms
  =========================================================
  */

  bool currentFlashButton = digitalRead(FLASH_BUTTON);

  if (lastFlashButton == HIGH && currentFlashButton == LOW) {

    flashState = !flashState;

    digitalWrite(FLASH_LED, flashState);

    // ANGRY hanya saat flash berubah state
    roboEyes.setMood(ANGRY);
    beepFlash();
    delay(200);
    roboEyes.setMood(DEFAULT);
  }

  lastFlashButton = currentFlashButton;

  /*
  =========================================================
  SHUTTER BUTTON FISIK
  Debounce 20ms — cek dua kali sebelum eksekusi
  beepShutter() hanya dipanggil DI DALAM savePhoto()
  sehingga buzz hanya terjadi SEKALI per foto
  Kirim ke Telegram setelah file tersimpan di SD
  =========================================================
  */

  if (digitalRead(SHUTTER_BUTTON) == LOW && !isCapturing) {

    delay(20); // debounce: tunggu 20ms lalu cek lagi

    if (digitalRead(SHUTTER_BUTTON) == LOW) {

      // savePhoto sudah termasuk beepShutter di dalamnya
      String path = savePhoto(false);

      // Kirim ke Telegram hanya jika online dan file valid
      if (path != "" && !offlineMode) {
        sendPhotoFromSD(path);
      }

      // Tunggu tombol dilepas agar tidak trigger ulang
      while (digitalRead(SHUTTER_BUTTON) == LOW);

      delay(100);
    }
  }
}
