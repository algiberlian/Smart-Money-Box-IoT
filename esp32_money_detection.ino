#include <Arduino.h>
#include <EEPROM.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// LCD I2C
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- PIN ESP32 ---
#define COIN_ACCEPTOR_PIN 2
#define S0 4
#define S1 5
#define S2 18
#define S3 19
#define signal 33
#define OE 17
#define buttonPin 15
#define SERVO_PIN 14
#define BUZZER_PIN 12

Servo myServo;

// EEPROM
#define EEPROM_SIZE 64

// WiFi
const char* ssid = "apanya?";
const char* password = "OMONGANaksi";
const char* serverName = "https://script.google.com/macros/s/AKfycbwSyg7n8npuAfEvTrlEQDDWDCQu37eU7CQq6fCnDEF2nohwMtjo-_EeTfelVuuTJ-G2/exec";

// Coin
volatile int impulsCount = 0;
unsigned long lastImpulsTime = 0;
const unsigned long COIN_PROCESS_DELAY = 200;
float total_amount = 0.0;

#define NUM_SAMPLES 12

// Struktur white balance
struct WhiteBalance {
  int r_white;
  int g_white;
  int b_white;
  bool calibrated;
};

WhiteBalance whiteBalance = {255, 255, 255, false};

// Struktur data warna
struct WarnaReference {
  int nominal;
  int r, g, b;
  String kondisi;
};

// DATABASE WARNA
WarnaReference warnaDB[] = {
  {1000, 284, 317, 328, "ref1"},
  {1000, 325, 357, 354, "ref2"},
  {1000, 243, 266, 269, "ref3"},
  {1000, 189, 186, 187, "ref4"},
  {1000, 160, 161, 162, "ref5"},
  {1000, 195, 206, 210, "ref6"},
  // {1000, 173, 191, 196, "ref7"},
  // {1000, 126, 140, 148, "ref8"},
  // {1000, 131, 148, 156, "ref9"},
  // {1000, 140, 146, 145, "ref10"},
  // {1000, 160, 159, 160, "ref11"},
  // {1000, 172, 174, 178, "ref12"},
  
  // {2000, 175, 193, 175, "ref1"},
  // {2000, 188, 206, 188, "ref2"},
  // {2000, 172, 184, 167, "ref3"},
  // {2000, 168, 184, 172, "ref4"},
  // {2000, 145, 157, 146, "ref5"},
  // {2000, 133, 144, 133, "ref6"},
  // {2000, 161, 172, 159, "ref7"},
  // {2000, 140, 151, 141, "ref8"},
  // {2000, 117, 128, 120, "ref9"},
  // {2000, 189, 200, 183, "ref10"},
  // {2000, 163, 174, 154, "ref11"},
  // {2000, 153, 156, 137, "ref12"},
  
  // {5000, 147, 200, 198, "ref1"}, 
  // {5000, 128, 175, 177, "ref2"}, 
  // {5000, 140, 195, 197, "ref3"},
  // {5000, 167, 244, 218, "ref4"},
  // {5000, 159, 254, 235, "ref5"},
  // {5000, 156, 252, 250, "ref6"},
  // {5000, 179, 218, 220, "ref7"},
  // {5000, 181, 222, 231, "ref8"},
  // {5000, 180, 244, 252, "ref9"},
  // {5000, 143, 182, 177, "ref10"},
  // {5000, 134, 159, 154, "ref11"},
  // {5000, 141, 164, 159, "ref12"},
  
  // {10000, 131, 142, 125, "ref1"}, 
  // {10000, 122, 131, 111, "ref2"}, 
  // {10000, 150, 157, 132, "ref3"},
  // {10000, 156, 210, 191, "ref4"},
  // {10000, 154, 210, 196, "ref5"},
  // {10000, 172, 212, 184, "ref6"},
  // {10000, 167, 211, 188, "ref7"},
  // {10000, 192, 241, 207, "ref8"},
  // {10000, 175, 208, 170, "ref9"},
  // {10000, 135, 139, 116, "ref10"},
  // {10000, 152, 158, 135, "ref11"},
  // {10000, 161, 169, 142, "ref12"},
  
  // {20000, 97, 94, 87, "ref1"}, 
  // {20000, 164, 152, 152, "ref2"}, 
  // {20000, 220, 209, 200, "ref3"},
  // {20000, 118, 133, 127, "ref4"},
  // {20000, 101, 133, 129, "ref5"},
  // {20000, 182, 182, 186, "ref6"},
  // {20000, 116, 109, 107, "ref7"},
  // {20000, 210, 200, 194, "ref8"},
  // {20000, 164, 158, 148, "ref9"},
  // {20000, 117, 111, 100, "ref10"},
  // {20000, 131, 121, 112, "ref11"},
  // {20000, 186, 176, 169, "ref12"},
  
  // {50000, 128, 115, 98, "ref1"}, 
  // {50000, 108, 99, 88, "ref2"}, 
  // {50000, 252, 231, 194, "ref3"},
  // {50000, 193, 193, 181, "ref4"},
  // {50000, 184, 186, 182, "ref5"},
  // {50000, 230, 215, 193, "ref6"},
  // {50000, 239, 212, 174, "ref7"},
  // {50000, 288, 250, 200, "ref8"},
  // {50000, 271, 228, 179, "ref9"},
  // {50000, 149, 140, 120, "ref10"},
  // {50000, 168, 174, 169, "ref11"},
  // {50000, 192, 212, 204, "ref12"},
  
  // {100000, 144, 193, 164, "ref1"}, 
  // {100000, 148, 232, 211, "ref2"}, 
  // {100000, 172, 266, 244, "ref3"},
  // {100000, 150, 208, 200, "ref4"},
  // {100000, 146, 198, 188, "ref5"},
  // {100000, 154, 210, 189, "ref6"},
  // {100000, 113, 164, 145, "ref7"},
  // {100000, 163, 225, 207, "ref8"},
  // {100000, 177, 227, 215, "ref9"},
  // {100000, 172, 237, 220, "ref10"},
  // {100000, 168, 242, 230, "ref11"},
  // {100000, 185, 278, 283, "ref12"}
};

const int totalReferences = sizeof(warnaDB) / sizeof(warnaDB[0]);

unsigned long red, green, blue;

// Forward declarations
void bacaSensorAverage(int &r_avg, int &g_avg, int &b_avg);
int getMedianAverage(int* arr, int size);
void whiteBalanceCalibration();
int deteksiNominalKNN(int r, int g, int b, int k);
void resetSaldo();
void cekSaldo();
void kirimKeSpreadsheet(int nominal, float total);
void modeKalibrasiMenu();
void masukModeDeteksi();
void tampilkanPesanMotivasi();
void tampilkanPesanGagal();

void IRAM_ATTR incomingImpuls() {
  impulsCount++;
  lastImpulsTime = millis();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
  lcd.setCursor(0, 1); lcd.print("Saldo: Rp 0");
  delay(200);

  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, total_amount);
  if (isnan(total_amount) || total_amount < 0 || total_amount > 10000000) {
    total_amount = 0.0;
    EEPROM.put(0, total_amount);
    EEPROM.commit();
    Serial.println("EEPROM reset ke Rp 0");
  }

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("WiFi: OK");
  delay(1000);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(COIN_ACCEPTOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(COIN_ACCEPTOR_PIN), incomingImpuls, FALLING);
  pinMode(buttonPin, INPUT_PULLUP);

  pinMode(S0, OUTPUT); pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT); pinMode(S3, OUTPUT);
  pinMode(signal, INPUT); pinMode(OE, OUTPUT);
  digitalWrite(S0, HIGH);
  digitalWrite(S1, LOW);
  digitalWrite(OE, LOW);

  myServo.attach(SERVO_PIN);
  myServo.write(90);

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
  lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);

  Serial.println("\n========================================");
  Serial.println("  SISTEM TABUNGAN - MULTI REF v2.0");
  Serial.println("========================================");
  Serial.print("Total referensi: "); Serial.println(totalReferences);
  Serial.print("Saldo: Rp "); Serial.println(total_amount, 0);
  Serial.println("\nCommand:");
  Serial.println("  K - Kalibrasi Uang");
  Serial.println("  W - White Balance");
  Serial.println("  R - Reset Saldo");
  Serial.println("  S - Cek Saldo");
  Serial.println("========================================\n");
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'K' || cmd == 'k') {
      modeKalibrasiMenu();
    } else if (cmd == 'W' || cmd == 'w') {
      whiteBalanceCalibration();
    } else if (cmd == 'R' || cmd == 'r') {
      resetSaldo();
    } else if (cmd == 'S' || cmd == 's') {
      cekSaldo();
    }
  }

  if (impulsCount > 0 && (millis() - lastImpulsTime > COIN_PROCESS_DELAY)) {
    int nominalKoin = 0;
    if (impulsCount == 1) nominalKoin = 100;
    else if (impulsCount == 2) nominalKoin = 200;
    else if (impulsCount == 3) nominalKoin = 500;
    else if (impulsCount == 4) nominalKoin = 1000;

    if (nominalKoin > 0) {
      total_amount += nominalKoin;
      EEPROM.put(0, total_amount);
      EEPROM.commit();

      Serial.print("Koin: Rp "); Serial.print(nominalKoin);
      Serial.print(" | Total: Rp "); Serial.println(total_amount, 0);

      // // Bunyi buzzer untuk koin
      // digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW);

      // Tampilkan info koin dan saldo
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("Koin: Rp "); lcd.print(nominalKoin);
      lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
      delay(2000);

      // Tampilkan pesan motivasi
      tampilkanPesanMotivasi();

      kirimKeSpreadsheet(nominalKoin, total_amount);
      
      // Kembali ke tampilan default
      delay(1000);
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
      lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
    }
    impulsCount = 0;
  }

  if (digitalRead(buttonPin) == LOW) {
    delay(100);
    masukModeDeteksi();
  }
}

void bacaSensorAverage(int &r_avg, int &g_avg, int &b_avg) {
  int r_samples[NUM_SAMPLES];
  int g_samples[NUM_SAMPLES];
  int b_samples[NUM_SAMPLES];
  
  for (int i = 0; i < NUM_SAMPLES; i++) {
    digitalWrite(S2, LOW); digitalWrite(S3, LOW);
    r_samples[i] = pulseIn(signal, HIGH, 100000);
    
    digitalWrite(S2, HIGH); digitalWrite(S3, HIGH);
    g_samples[i] = pulseIn(signal, HIGH, 100000);
    
    digitalWrite(S2, LOW); digitalWrite(S3, HIGH);
    b_samples[i] = pulseIn(signal, HIGH, 100000);
    
    delay(25);
  }
  
  int r_raw = getMedianAverage(r_samples, NUM_SAMPLES);
  int g_raw = getMedianAverage(g_samples, NUM_SAMPLES);
  int b_raw = getMedianAverage(b_samples, NUM_SAMPLES);
  
  r_avg = r_raw;
  g_avg = g_raw;
  b_avg = b_raw;
  
  Serial.print("Raw: R="); Serial.print(r_raw);
  Serial.print(" G="); Serial.print(g_raw);
  Serial.print(" B="); Serial.println(b_raw);
}

int getMedianAverage(int* arr, int size) {
  for (int i = 0; i < size - 1; i++) {
    for (int j = 0; j < size - i - 1; j++) {
      if (arr[j] > arr[j + 1]) {
        int temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
  
  int start = (size >= 5) ? 2 : 0;
  int end = (size >= 5) ? size - 2 : size;
  
  long sum = 0;
  int count = 0;
  for (int i = start; i < end; i++) {
    sum += arr[i];
    count++;
  }
  
  return (count > 0) ? (sum / count) : arr[size/2];
}

void whiteBalanceCalibration() {
  Serial.println("\n========================================");
  Serial.println("     WHITE BALANCE CALIBRATION");
  Serial.println("========================================");
  Serial.println("PENTING: Letakkan KERTAS PUTIH atau");
  Serial.println("         UANG PALING TERANG di sensor");
  Serial.println("1. Pastikan LED ON maksimal");
  Serial.println("2. Tekan tombol\n");
  
  while (digitalRead(buttonPin) == HIGH) {
    delay(10);
  }
  delay(200);
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("White Balance");
  lcd.setCursor(0, 1); lcd.print("Reading...");
  
  bool temp = whiteBalance.calibrated;
  whiteBalance.calibrated = false;
  
  int r, g, b;
  bacaSensorAverage(r, g, b);
  
  whiteBalance.r_white = r * 1.2;
  whiteBalance.g_white = g * 1.2;
  whiteBalance.b_white = b * 1.2;
  whiteBalance.calibrated = true;
  
  Serial.println("WHITE BALANCE SAVED:");
  Serial.print("  Raw: R="); Serial.print(r);
  Serial.print(" G="); Serial.print(g);
  Serial.print(" B="); Serial.println(b);
  Serial.print("  Reference (with margin): R="); Serial.print(whiteBalance.r_white);
  Serial.print(" G="); Serial.print(whiteBalance.g_white);
  Serial.print(" B="); Serial.println(whiteBalance.b_white);
  Serial.println("========================================\n");
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("WB OK!");
  lcd.setCursor(0, 1); lcd.print("R:"); lcd.print(whiteBalance.r_white); 
  lcd.print(" G:"); lcd.print(whiteBalance.g_white);
  
  digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW);
  delay(2000);
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
  lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
}

int deteksiNominalKNN(int r, int g, int b, int k) {
  if (r == 0 && g == 0 && b == 0) return 0;
  
  struct Match {
    float distance;
    int nominal;
    int index;
  };
  
  Match matches[totalReferences];
  
  for (int i = 0; i < totalReferences; i++) {
    float dist = sqrt(
      pow(r - warnaDB[i].r, 2) +
      pow(g - warnaDB[i].g, 2) +
      pow(b - warnaDB[i].b, 2)
    );
    matches[i].distance = dist;
    matches[i].nominal = warnaDB[i].nominal;
    matches[i].index = i;
  }
  
  for (int i = 0; i < totalReferences - 1; i++) {
    for (int j = 0; j < totalReferences - i - 1; j++) {
      if (matches[j].distance > matches[j + 1].distance) {
        Match temp = matches[j];
        matches[j] = matches[j + 1];
        matches[j + 1] = temp;
      }
    }
  }
  
  Serial.println("\nK-Nearest:");
  for (int i = 0; i < k && i < totalReferences; i++) {
    Serial.print("  #"); Serial.print(i + 1);
    Serial.print(" Rp"); Serial.print(matches[i].nominal);
    Serial.print(" ("); Serial.print(warnaDB[matches[i].index].kondisi);
    Serial.print(") Dist: "); Serial.println(matches[i].distance, 2);
  }
  
  int votes[7] = {0};
  int nominals[7] = {1000, 2000, 5000, 10000, 20000, 50000, 100000};
  
  for (int i = 0; i < k && i < totalReferences; i++) {
    for (int j = 0; j < 7; j++) {
      if (matches[i].nominal == nominals[j]) {
        votes[j]++;
        break;
      }
    }
  }
  
  int maxVote = 0;
  int secondMaxVote = 0;
  int winnerIndex = -1;
  
  for (int i = 0; i < 7; i++) {
    if (votes[i] > maxVote) {
      secondMaxVote = maxVote;
      maxVote = votes[i];
      winnerIndex = i;
    } else if (votes[i] > secondMaxVote) {
      secondMaxVote = votes[i];
    }
  }
  
  float winMargin = (k > 1) ? ((float)maxVote / k) : 1.0;
  float maxAcceptableDistance = 80.0;
  float minWinMargin = 0.8;
  
  Serial.print("\nVoting: ");
  
  bool confidentMatch = (winMargin >= minWinMargin) && 
                        (matches[0].distance < maxAcceptableDistance) &&
                        (maxVote > secondMaxVote);
  
  if (winnerIndex >= 0 && confidentMatch) {
    Serial.print("Rp"); Serial.print(nominals[winnerIndex]);
    Serial.print(" ("); Serial.print(maxVote); Serial.print("/"); Serial.print(k);
    Serial.print(") Dist: "); Serial.print(matches[0].distance, 2);
    Serial.print(" Conf: "); Serial.print(winMargin * 100, 1); Serial.println("%");
    return nominals[winnerIndex];
  } else {
    Serial.println("NOT CONFIDENT");
    Serial.print("  Dist: "); Serial.print(matches[0].distance, 2);
    Serial.print(" | Margin: "); Serial.print(winMargin * 100, 1); Serial.print("%");
    if (winnerIndex >= 0) {
      Serial.print(" | Vote: "); Serial.print(maxVote); 
      Serial.print(" vs "); Serial.println(secondMaxVote);
    }
    return 0;
  }
}

void resetSaldo() {
  Serial.println("\n========================================");
  Serial.println("          RESET SALDO");
  Serial.println("========================================");
  Serial.print("Saldo: Rp "); Serial.println(total_amount, 0);
  Serial.println("\nKetik Y untuk reset, N untuk batal: ");
  
  unsigned long timeout = millis();
  while (!Serial.available()) {
    if (millis() - timeout > 30000) {
      Serial.println("Timeout\n");
      return;
    }
    delay(10);
  }
  
  char confirm = Serial.read();
  Serial.println(confirm);
  
  if (confirm == 'Y' || confirm == 'y') {
    float old = total_amount;
    total_amount = 0.0;
    EEPROM.put(0, total_amount);
    EEPROM.commit();
    
    Serial.println("\nSALDO DIRESET!");
    Serial.print("  Lama: Rp "); Serial.println(old, 0);
    Serial.print("  Baru: Rp 0");
    Serial.println("\n========================================\n");
    
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Saldo Direset!");
    lcd.setCursor(0, 1); lcd.print("Saldo: Rp 0");
    
    for(int i = 0; i < 2; i++) {
      digitalWrite(BUZZER_PIN, HIGH); delay(100);
      digitalWrite(BUZZER_PIN, LOW); delay(100);
    }
    
    delay(2000);
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
    lcd.setCursor(0, 1); lcd.print("Saldo: Rp 0");
  } else {
    Serial.println("Reset dibatalkan\n");
  }
}

void cekSaldo() {
  Serial.println("\n========================================");
  Serial.println("          CEK SALDO");
  Serial.println("========================================");
  
  float saldo_eeprom;
  EEPROM.get(0, saldo_eeprom);
  
  Serial.print("Memory: Rp "); Serial.println(total_amount, 0);
  Serial.print("EEPROM: Rp "); Serial.println(saldo_eeprom, 0);
  
  if (abs(total_amount - saldo_eeprom) < 0.01) {
    Serial.println("Data OK");
  } else {
    Serial.println("Data mismatch! Using EEPROM...");
    total_amount = saldo_eeprom;
  }
  Serial.println("========================================\n");
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Saldo:");
  lcd.setCursor(0, 1); lcd.print("Rp "); lcd.print((int)total_amount);
  
  delay(3000);
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
  lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
}

void kirimKeSpreadsheet(int nominal, float total) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(serverName) + "?nominal=" + nominal + "&total=" + total;
    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      Serial.println("Data sent to Spreadsheet");
    } else {
      Serial.println("Failed to send");
    }
    http.end();
  }
}

void modeKalibrasiMenu() {
  Serial.println("\n========================================");
  Serial.println("       MODE KALIBRASI");
  Serial.println("========================================");
  Serial.println("1. Letakkan uang di sensor");
  Serial.println("2. Tekan tombol");
  Serial.println("3. Catat RGB");
  Serial.println("4. Update warnaDB[]");
  
  if (whiteBalance.calibrated) {
    Serial.println("\nWhite Balance: ON");
  } else {
    Serial.println("\nWhite Balance: OFF");
    Serial.println("Ketik W untuk kalibrasi WB dulu!");
  }
  
  Serial.println("\nTekan tombol atau X untuk keluar\n");
  
  while (true) {
    if (digitalRead(buttonPin) == LOW) {
      delay(200);
      
      int r, g, b;
      bacaSensorAverage(r, g, b);
      
      Serial.println("\n----------------------------------------");
      Serial.println("HASIL KALIBRASI:");
      Serial.print("  R: "); Serial.println(r);
      Serial.print("  G: "); Serial.println(g);
      Serial.print("  B: "); Serial.println(b);
      Serial.println("\nCopy ke warnaDB[]:");
      Serial.print("  {NOMINAL, ");
      Serial.print(r); Serial.print(", ");
      Serial.print(g); Serial.print(", ");
      Serial.print(b); Serial.println(", \"kondisi\"},");
      Serial.println("----------------------------------------\n");
      
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("R:"); lcd.print(r); lcd.print(" G:"); lcd.print(g);
      lcd.setCursor(0, 1); lcd.print("B:"); lcd.print(b);
      
      delay(2000);
    }
    
    if (Serial.available() > 0) {
      char cmd = Serial.read();
      if (cmd == 'X' || cmd == 'x') {
        Serial.println("Keluar kalibrasi\n");
        break;
      }
    }
  }
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
  lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
}

// ========================================
// FUNGSI BARU: TAMPILKAN PESAN MOTIVASI
// ========================================
void tampilkanPesanMotivasi() {
  String pesan = "Ayo nabung lagi! Sedikit demi sedikit, lama-lama jadi bukit";
  
  lcd.clear();
  
  int panjangPesan = pesan.length();
  
  if (panjangPesan <= 16) {
    lcd.setCursor(0, 0);
    lcd.print(pesan);
  } else {
    for (int posisi = 0; posisi < panjangPesan - 15; posisi++) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(pesan.substring(posisi, posisi + 16));
      lcd.setCursor(0, 1);
      lcd.print(pesan.substring(posisi + 16, min(posisi + 32, panjangPesan)));
      delay(300);
    }
  }
  
  delay(2000);
}

// ========================================
// FUNGSI BARU: TAMPILKAN PESAN GAGAL
// ========================================
void tampilkanPesanGagal() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ups! Uangnya");
  lcd.setCursor(0, 1);
  lcd.print("belum bisa yaa");
  delay(3000);
}

// ========================================
// FUNGSI DETEKSI UANG - DENGAN NOTIF LCD
// ========================================
void masukModeDeteksi() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Membaca...");
  
  int r_avg, g_avg, b_avg;
  bacaSensorAverage(r_avg, g_avg, b_avg);

  Serial.println("\n========================================");
  Serial.println("       DETEKSI UANG KERTAS");
  Serial.println("========================================");
  Serial.print("RGB: R="); Serial.print(r_avg);
  Serial.print(", G="); Serial.print(g_avg);
  Serial.print(", B="); Serial.println(b_avg);
  
  if (whiteBalance.calibrated) {
    Serial.println("(Normalized)");
  } else {
    Serial.println("(Raw - not normalized)");
  }

  int nilai = deteksiNominalKNN(r_avg, g_avg, b_avg, 5);

  if (nilai > 0) {
    // ===== UANG TERDETEKSI =====
    total_amount += nilai;
    EEPROM.put(0, total_amount);
    EEPROM.commit();

    Serial.print("\nTERDETEKSI: Rp "); Serial.println(nilai);
    Serial.print("Saldo: Rp "); Serial.println(total_amount, 0);
 
    digitalWrite(BUZZER_PIN, HIGH); delay(300); digitalWrite(BUZZER_PIN, LOW);

    myServo.write(0); 
    delay(1000); 

    // Tampilkan info nominal dan saldo dulu
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Uang: Rp "); lcd.print(nilai);
    lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
    delay(2000);

    myServo.write(90);

    // Tampilkan pesan motivasi
    tampilkanPesanMotivasi();

    kirimKeSpreadsheet(nilai, total_amount);
  } else {
    // ===== UANG TIDAK DIKENALI =====
    Serial.println("\nTIDAK DIKENALI");
    Serial.println("Coba mode kalibrasi (K)\n");
    
    for(int i = 0; i < 3; i++) {
      digitalWrite(BUZZER_PIN, HIGH); delay(100); 
      digitalWrite(BUZZER_PIN, LOW); delay(100);
    }

    // Tampilkan pesan gagal
    tampilkanPesanGagal();
  }
  
  Serial.println("========================================\n");
  delay(1000);
  
  // Kembali ke tampilan default
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Mendeteksi...");
  lcd.setCursor(0, 1); lcd.print("Saldo: Rp "); lcd.print((int)total_amount);
}