
#include <WiFi.h>
#include <WiFiClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
//tên & mk wf kết nối
char ssid[] = "IP PT";
char pass[] = "88888888";

// IP MAY 1
IPAddress serverIP(172, 20, 10, 3);

const int TCP_PORT = 1234;
#define LED_PIN 23
#define BUTTON_PIN 16
#define BUZZER_PIN 25

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

//tcp
WiFiClient client;

unsigned long lanKetNoi = 0;
const unsigned long KHOANG_KET_NOI = 3000;

//nút nhấn
bool trangThaiNutCu = HIGH;
unsigned long thoiGianChongDoi = 0;

const unsigned long DEBOUNCE = 50;

bool daNhan = false;
//hiển thị
String duLieuNhan = "";

unsigned long thoiGianHienThi = 0;
bool dangHienThi = false;

const unsigned long THOI_GIAN_LED = 5000;
//nhận TCP
bool choByteMaMon = false;

// chuyển vdu:a->mon
String layTenMon(char ma) {

  switch (ma) {
    case 'A': return "TRA";
    case 'B': return "DG";
    case 'C': return "SUA";
    case 'D': return "SUOI";
    case 'E': return "TAN";
    case 'F': return "THEM";

    default: return "KHONG RO";
  }
}

void hienThi(String noiDung) {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("THONG BAO TU MAY 1");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setTextSize(2);

  display.setCursor(0, 25);
  display.println(noiDung);

  display.display();
}
//trạng thái oled
void hienThiTrangThai() {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("MAY 3");

  display.setCursor(0, 20);
  display.print("WiFi: ");

  display.println(
    WiFi.status() == WL_CONNECTED ? "OK" : "LOI"
  );

  display.setCursor(0, 35);
  display.print("TCP: ");

  display.println(
    client.connected() ? "OK" : "LOI"
  );

  display.setCursor(0, 50);
  display.println("SAN SANG");

  display.display();
}

//wf (serial)
void ketNoiWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  WiFi.begin(ssid, pass);

  Serial.print("DANG KET NOI WIFI");

  while (WiFi.status() != WL_CONNECTED) {

    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WIFI DA KET NOI");

  Serial.print("IP MAY 3: ");
  Serial.println(WiFi.localIP());
}

//kết nói máy 1(tcp)
void ketNoiMay1() {

  if (WiFi.status() != WL_CONNECTED) return;

  if (client.connected()) return;

  if (millis() - lanKetNoi < KHOANG_KET_NOI) return;

  lanKetNoi = millis();

  client.stop();

  choByteMaMon = false;

  Serial.println("DANG KET NOI MAY 1...");

  if (client.connect(serverIP, TCP_PORT)) {

    client.setNoDelay(true);

    Serial.println("DA KET NOI MAY 1");

//kết nói máy 3 với máy 1 đăng kí
    client.write((uint8_t)'3');
    client.write((uint8_t)'H');

    Serial.println("DA GUI DANG KY 3H");

  } else {

    Serial.println("KET NOI THAT BAI");
  }

  hienThiTrangThai();
}

//nhận dữ liệu(từ máy 1)
void xuLyDuLieu() {

  if (!client.connected()) return;

  while (client.available() > 0) {

    char duLieu = client.read();

    //ack
    if (!choByteMaMon && duLieu == 'K') {

      Serial.println("NHAN ACK TU MAY 1");

      continue;
    }

//nhận byte đầu tiên
    if (!choByteMaMon) {

      if (duLieu == '1') {

        choByteMaMon = true;

        Serial.println("NHAN ID MAY 1");
      }
    }
//nhận byte mã món
    else {

      choByteMaMon = false;

      if (duLieu >= 'A' && duLieu <= 'F') {

        duLieuNhan = "V1: " + layTenMon(duLieu);

        // HIEN THI OLED
        hienThi(duLieuNhan);

        // BAT LED CHAN 23 TRONG 5 GIAY
        digitalWrite(LED_PIN, HIGH);

        thoiGianHienThi = millis();
        dangHienThi = true;

        // GUI ACK VE MAY 1
        client.write((uint8_t)'K');

        Serial.print("MAY 3 NHAN: ");
        Serial.println(duLieuNhan);

        Serial.println("DA GUI ACK VE MAY 1");
      }
    }
  }
}

//nút gọi quần
void xuLyNutNhan() {

  bool trangThaiNut = digitalRead(BUTTON_PIN);

  if (trangThaiNut != trangThaiNutCu) {

    thoiGianChongDoi = millis();
  }

  if (millis() - thoiGianChongDoi > DEBOUNCE) {

    if (trangThaiNut == LOW && !daNhan) {

      daNhan = true;

      if (client.connected()) {
//gửi id máy 3 và lệnh gọi QUAY
        uint8_t goiDuLieu[2] = {'3', 'Q'};

        client.write(goiDuLieu, 2);

        Serial.println("DA GUI YEU CAU VE MAY 1");

      } else {

        Serial.println("CHUA KET NOI MAY 1");
      }
    }

    if (trangThaiNut == HIGH) {

      daNhan = false;
    }
  }

  trangThaiNutCu = trangThaiNut;
}
////////////////////////////////////////////
void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // OLED SDA 4, SCL 15
  Wire.begin(4, 15);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("LOI OLED");

    while (true);
  }

  hienThi("KHOI DONG");

  ketNoiWiFi();

  ketNoiMay1();

  hienThiTrangThai();
}

////////////////////////////
void loop() {

  ketNoiMay1();

//nhận dl từ máy 1
  xuLyDuLieu();

  //nút gọi quầy
  xuLyNutNhan();

// sau 5s tắt led
  if (dangHienThi &&
      millis() - thoiGianHienThi >= THOI_GIAN_LED) {

    dangHienThi = false;

    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    hienThiTrangThai();
  }
}
