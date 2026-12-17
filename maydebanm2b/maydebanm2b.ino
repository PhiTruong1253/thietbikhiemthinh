
#include <WiFi.h>
#include <WiFiClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// WIFI
char ssid[] = "IP PT";
char pass[] = "88888888";

// IP MAY 1
IPAddress serverIP(172, 20, 10, 3);

// ID MAY GUI
const char ID_MAY = 'b';

// TCP CLIENT
WiFiClient client;
const int TCP_PORT = 1234;

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// LED
#define LED_PIN 23

// CAC NUT NHAN
const int nutNhan[6] = {
  16, 17, 18, 19, 21, 22
};

// MA GUI DI
const char kyTu[6] = {
  'A', 'B', 'C', 'D', 'E', 'F'
};

// DOI MA THANH TEN MON
String layTenMon(char ma) {
  switch (ma) {
    case 'A': return "TRA";
    case 'B': return "DG";
    case 'C': return "SUA";
    case 'D': return "SUOI";
    case 'E': return "TAN";
    case 'F': return "THEM";
  }

  return "KHONG RO";
}

// CHONG DOI NUT
int trangThaiCu[6] = {
  HIGH, HIGH, HIGH, HIGH, HIGH, HIGH
};

int trangThaiDoc[6] = {
  HIGH, HIGH, HIGH, HIGH, HIGH, HIGH
};

unsigned long thoiGianChongDoi[6] = {
  0, 0, 0, 0, 0, 0
};

const unsigned long DELAY_CHONG_DOI = 25;

// LED GUI
unsigned long thoiGianLED = 0;
bool ledDangBat = false;

// TCP
unsigned long thoiGianKetNoiCuoi = 0;
unsigned long thoiGianChoACK = 0;

bool dangChoACK = false;
const unsigned long TIMEOUT_ACK = 1500;

char kyTuDangCho = 0;

// HANG DOI GUI
const int KICH_THUOC_HANG_DOI = 10;

char hangDoi[KICH_THUOC_HANG_DOI];

int dauHangDoi = 0;
int cuoiHangDoi = 0;
int soLuongHangDoi = 0;

// OLED
String noiDungOLED = "SAN SANG";

// HIEN THI OLED
void hienThiOLED() {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("MAY 2B - TCP CLIENT");

  display.setCursor(0, 16);
  display.print("WIFI: ");

  if (WiFi.status() == WL_CONNECTED)
    display.println("DA KET NOI");
  else
    display.println("MAT WIFI");

  display.setCursor(0, 29);
  display.print("TCP: ");

  if (client.connected())
    display.println("DA KET NOI");
  else
    display.println("MAT KET NOI");

  display.setCursor(0, 44);
  display.println(noiDungOLED);

  display.display();
}

// KET NOI TCP
void ketNoiTCP() {

  if (WiFi.status() != WL_CONNECTED) return;

  if (client.connected()) return;

  if (millis() - thoiGianKetNoiCuoi < 1000) return;

  thoiGianKetNoiCuoi = millis();

  client.stop();

  Serial.println();
  Serial.println("DANG KET NOI MAY 1...");

  Serial.print("IP MAY 1: ");
  Serial.println(serverIP);

 if (client.connect(serverIP, TCP_PORT, 2000)) {

    client.setNoDelay(true);

    Serial.println("MAY 2B DA KET NOI TCP MAY 1!");

    noiDungOLED = "TCP DA KET NOI";
    hienThiOLED();

  } else {

    Serial.println("KET NOI TCP THAT BAI!");

    noiDungOLED = "TCP THAT BAI";
    hienThiOLED();
  }
}

// THEM DU LIEU VAO HANG DOI
void themHangDoi(char ma) {

  if (soLuongHangDoi >= KICH_THUOC_HANG_DOI) {

    Serial.println("HANG DOI DAY!");
    return;
  }

  hangDoi[cuoiHangDoi] = ma;

  cuoiHangDoi++;

  if (cuoiHangDoi >= KICH_THUOC_HANG_DOI) {
    cuoiHangDoi = 0;
  }

  soLuongHangDoi++;

  Serial.print("MAY 2B DA THEM VAO HANG DOI: ");
  Serial.println(layTenMon(ma));

  noiDungOLED = layTenMon(ma);
  hienThiOLED();
}

// GUI DU LIEU THEO HANG DOI
void xuLyHangDoi() {

  if (dangChoACK) return;
  if (soLuongHangDoi == 0) return;
  if (!client.connected()) return;

  kyTuDangCho = hangDoi[dauHangDoi];

  // GUI 2 BYTE: ID MAY + MA MON
  char duLieu[2] = {
    ID_MAY,
    kyTuDangCho
  };

  Serial.println("========================");
  Serial.println("MAY 2B DANG GUI");

  Serial.print("ID MAY: ");
  Serial.println(ID_MAY);

  Serial.print("MA MON: ");
  Serial.println(kyTuDangCho);

  Serial.print("TEN MON: ");
  Serial.println(layTenMon(kyTuDangCho));

  size_t soByte = client.write(
    (uint8_t*)duLieu, 2
  );

  if (soByte == 2) {

    dangChoACK = true;
    thoiGianChoACK = millis();

    Serial.println("DA GUI THANH CONG 2 BYTE");

  } else {

    Serial.println("GUI THAT BAI!");
    client.stop();
  }

  Serial.println("========================");
}

// KIEM TRA ACK
void kiemTraACK() {

  if (!dangChoACK) return;

  if (client.available()) {

    char phanHoi = client.read();

    if (phanHoi == 'K') {

      Serial.print("MAY 1 DA NHAN DON TU MAY 2B: ");
      Serial.println(layTenMon(kyTuDangCho));

      dauHangDoi++;

      if (dauHangDoi >= KICH_THUOC_HANG_DOI) {
        dauHangDoi = 0;
      }

      soLuongHangDoi--;

      dangChoACK = false;
      kyTuDangCho = 0;

      digitalWrite(LED_PIN, HIGH);

      thoiGianLED = millis();
      ledDangBat = true;
    }
  }

  // QUA THOI GIAN CHO ACK
  if (dangChoACK &&
      millis() - thoiGianChoACK >= TIMEOUT_ACK) {

    Serial.println("MAY 2B KHONG NHAN DUOC ACK!");

    dangChoACK = false;
    kyTuDangCho = 0;

    client.stop();
  }
}

// DIEU KHIEN LED
void dieuKhienLED() {

  if (ledDangBat &&
      millis() - thoiGianLED >= 2000) {

    digitalWrite(LED_PIN, LOW);
    ledDangBat = false;
  }
}

void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  for (int i = 0; i < 6; i++) {
    pinMode(nutNhan[i], INPUT_PULLUP);
  }

  // OLED SDA 4 - SCL 15
  Wire.begin(4, 15);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("LOI OLED!");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("MAY 2B");
  display.println("DANG KHOI DONG...");
  display.display();

  // WIFI
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  Serial.println("MAY 2B DANG KET NOI WIFI...");

  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WIFI DA KET NOI!");

  Serial.print("IP MAY 2B: ");
  Serial.println(WiFi.localIP());

  ketNoiTCP();

  noiDungOLED = "SAN SANG";
  hienThiOLED();
}

void loop() {

  dieuKhienLED();

  ketNoiTCP();

  kiemTraACK();

  // DOC 6 NUT NHAN
  for (int i = 0; i < 6; i++) {

    int docNut = digitalRead(nutNhan[i]);

    if (docNut != trangThaiDoc[i]) {

      thoiGianChongDoi[i] = millis();

      trangThaiDoc[i] = docNut;
    }

    if (millis() - thoiGianChongDoi[i] >
        DELAY_CHONG_DOI) {

      if (docNut != trangThaiCu[i]) {

        trangThaiCu[i] = docNut;

        if (trangThaiCu[i] == LOW) {

          Serial.print("MAY 2B NHAN NUT: ");
          Serial.println(kyTu[i]);

          themHangDoi(kyTu[i]);
        }
      }
    }
  }

  xuLyHangDoi();
}
