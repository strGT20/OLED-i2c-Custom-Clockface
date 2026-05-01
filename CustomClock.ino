#include <U8g2lib.h>
#include <WiFi.h>
#include "time.h"

// --- KONFIGURASI WIFI (Ganti ini dulu) ---
const char* ssid       = "Dakita lt 2B";
const char* password   = "waskitobudi";

// --- KONFIGURASI WAKTU ---
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 25200; // WIB
const int   daylightOffset_sec = 0;

// --- KAMUS HARI JEPANG ---
// Urutan: Minggu, Senin, Selasa, Rabu, Kamis, Jumat, Sabtu
// Format: Hari + Youbi (Senin = Getsuyoubi / 月曜日)
const char* hariJepang[] = {
  "日曜日", // Minggu (Nichiyoubi)
  "月曜日", // Senin (Getsuyoubi)
  "火曜日", // Selasa (Kayoubi)
  "水曜日", // Rabu (Suiyoubi)
  "木曜日", // Kamis (Mokuyoubi)
  "金曜日", // Jumat (Kinyoubi)
  "土曜日"  // Sabtu (Doyoubi)
};

// --- DEFINISI 2 LAYAR (SH1106 1.3 Inch) ---
// 1. OLED BIRU (Tampilkan JAM)
// SCK = 23, SDA = 22
U8G2_SH1106_128X64_NONAME_F_SW_I2C oledBiru(U8G2_R0, 23, 22, U8X8_PIN_NONE);

// 2. OLED PUTIH (Tampilkan TANGGAL + SPACE LAIN)
// SCK = 19, SDA = 21 <-- Sesuai request Anda
U8G2_SH1106_128X64_NONAME_F_SW_I2C oledPutih(U8G2_R0, 19, 21, U8X8_PIN_NONE);

void setup() {
  Serial.begin(115200);

  // Nyalakan kedua layar
  oledBiru.begin();
  oledPutih.begin();
  oledPutih.enableUTF8Print();

// --- LAYAR BIRU ---
  oledBiru.clearBuffer();
  // Ganti ke font pixel kotak (valid & tidak error)
  oledBiru.setFont(u8g2_font_04b_03b_tr); 
  oledBiru.drawStr(10, 30, "LOADING SYSTEM...");
  
  // Hiasan loading bar kotak
  oledBiru.drawFrame(10, 35, 100, 6);
  oledBiru.drawBox(12, 37, 50, 2); // Ceritanya sudah 50%
  oledBiru.sendBuffer();

  // --- LAYAR PUTIH ---
  oledPutih.clearBuffer();
  // Bisa pakai font yang sama biar seragam
  oledPutih.setFont(u8g2_font_04b_03b_tr);
  oledPutih.drawStr(10, 30, "INITIALIZING...");
  
  // Hiasan loading bar kotak
  oledPutih.drawFrame(10, 35, 100, 6);
  oledPutih.drawBox(12, 37, 20, 2); // Ceritanya baru 20%
  oledPutih.sendBuffer();

  // Koneksi WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  // Ambil waktu dari internet
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
}

void loop() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    Serial.println("Gagal update waktu");
    return;
  }

  // ==========================================
  // UPDATE LAYAR 1 (BIRU): JAM "STRETCHED"
  // ==========================================
  oledBiru.clearBuffer();
  
  // Ganti font ke ukuran 42 (Sangat Besar & Tinggi)
  // _tn artinya Transparent Numbers (Angka saja, hemat memori)
  oledBiru.setFont(u8g2_font_logisoso42_tn); 
  
  char jamStr[10];
  sprintf(jamStr, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  
  // Hitung lebar tulisan agar tetap di tengah (Center Alignment)
  int w1 = oledBiru.getStrWidth(jamStr);
  int xPos = (128 - w1) / 2;
  
  // Posisi Y kita turunkan ke 52 agar memenuhi area atas
  // (Layar tinggi 64, Font tinggi 42, sisa ruang untuk bar)
  oledBiru.drawStr(xPos, 52, jamStr); 
  
  // --- PROGRESS BAR DETIK DI BAWAH ---
  // Kita gambar kotak frame kosong dulu (biar terlihat batasnya)
  oledBiru.drawFrame(0, 58, 128, 6); 
  
  // Lalu isi kotaknya sesuai detik berjalan
  // Rumus: (detik_sekarang / 60) * lebar_layar
  int lebarBar = (timeinfo.tm_sec * 126 / 60); // 126 biar ada margin dikit
  oledBiru.drawBox(2, 60, lebarBar, 2); // Bar isi ada di dalam frame

  oledBiru.sendBuffer();


  // ==========================================
  // UPDATE LAYAR 2 (PUTIH): TANGGAL & INFO LAIN
  // ==========================================
  oledPutih.clearBuffer();

  oledPutih.setFont(u8g2_font_profont17_tf); 
  char tglStr[20];
  // Format: 17-02-2026 (Format teknis)
  sprintf(tglStr, "%02d-%02d-%04d", timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900);
  
  // Cari posisi tengah
  int wDate = oledPutih.getStrWidth(tglStr);
  oledPutih.drawStr((128 - wDate) / 2, 15, tglStr);

  // Garis pemisah
  oledPutih.drawLine(0, 20, 127, 20);

  // --- BAGIAN BAWAH: HARI (Rata Kiri) ---
  oledPutih.setFont(u8g2_font_unifont_t_japanese1); 
  const char* hariIni = hariJepang[timeinfo.tm_wday];
  oledPutih.setCursor(6, 40); // Posisi X=10 untuk rata kiri
  oledPutih.print(hariIni);

  // --- BAGIAN BAWAH: STATUS (Rata Kiri) ---
  oledPutih.setFont(u8g2_font_04b_03b_tr);
  oledPutih.drawStr(4, 60, "[ SYSTEM OK ]"); // Posisi X=10 untuk rata kiri

  // --- BAGIAN SAMPING KANAN: ANIMASI PIXELATED ---
// --- ICON DARI FONT BAWAAN (RAPI & ANTI GLITCH) ---
  
  // Pilih kategori icon:
  // u8g2_font_open_iconic_human_4x_t    -> Orang/User
  // u8g2_font_open_iconic_embedded_4x_t -> Simbol Teknis (Wifi, Centang, Baterai)
  // u8g2_font_open_iconic_weather_4x_t  -> Cuaca (Matahari, Awan)
  // u8g2_font_open_iconic_thing_4x_t    -> Benda (Hati, Gunting, Folder)
  oledPutih.setFont(u8g2_font_streamline_all_t); 
  // Posisi X=90, Y=50 (Karena font dihitung dari bawah)
  oledPutih.drawGlyph(80, 55, 480);

  oledPutih.sendBuffer();
  // Update setiap 1 detik
  delay(1000);
}