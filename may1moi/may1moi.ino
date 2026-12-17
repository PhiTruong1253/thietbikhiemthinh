
#define BLYNK_TEMPLATE_ID "TMPL6W9BWAEpp"
//tên blynk
#define BLYNK_TEMPLATE_NAME "GOI NHAN VIEN PV"
// token blynk
#define BLYNK_AUTH_TOKEN "1U8M5h30hnpCeRqir-vQTKkkqEBjUuvR"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiServer.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

//tên wf & mk
char ssid[] = "IP PT";
char pass[] = "88888888";

#define LED_PIN 23
#define BUTTON_PIN 16
#define RUNG_PIN 25

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

//tcp server
WiFiServer server(1234);

#define SO_MAY 3

WiFiClient tcpClient[SO_MAY];

//id của từng máy kết nối
char idClient[SO_MAY] = {0, 0, 0};

char byteDau[SO_MAY] = {0, 0, 0};
bool choByteThuHai[SO_MAY] = {false, false, false};

//blynk
bool quanLy = false;
unsigned long lanKetNoiBlynk = 0;

//don hang
String monMay2 = "";
String monMay2b = "";

bool dangHienThi = false;

unsigned long thoiGianBatDau = 0;
const unsigned long THOI_GIAN = 5000;

//rung
unsigned long thoiGianRung = 0;
bool dangRung = false;

const unsigned long THOI_GIAN_RUNG = 1000;

//nút nhấn
bool trangThaiNutCu = HIGH;
unsigned long thoiGianChongDoi = 0;

const unsigned long DEBOUNCE = 50;

bool daNhanNut = false;
//ten món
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

//dem cli
int demClient() {
  int dem = 0;

  for (int i = 0; i < SO_MAY; i++) {
    if (tcpClient[i] && tcpClient[i].connected()) {
      dem++;
    }
  }

  return dem;
}

//tìm máy 3
int timMay3() {
  for (int i = 0; i < SO_MAY; i++) {
    if (tcpClient[i] &&
        tcpClient[i].connected() &&
        idClient[i] == '3') {
      return i;
    }
  }

  return -1;
}

//rung
void batRung() {
  digitalWrite(RUNG_PIN, HIGH);

  dangRung = true;
  thoiGianRung = millis();
}

//oled trạng thái
void hienThiTrangThai() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("MAY 1 - SERVER");

  display.setCursor(0, 15);
  display.print("WiFi: ");
  display.println(
    WiFi.status() == WL_CONNECTED ? "OK" : "LOI"
  );

  display.setCursor(0, 27);
  display.print("Blynk: ");
  display.println(
    Blynk.connected() ? "OK" : "LOI"
  );

  display.setCursor(0, 39);
  display.print("TCP: ");
  display.print(demClient());
  display.println("/3");

  display.setCursor(0, 53);
  display.println("SAN SANG");

  display.display();
}

//oled hiển thị QUAN LY
void hienThiQuanLy() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);

  display.setCursor(15, 23);
  display.println("QUAN LY");

  display.display();
}

//oled hiển thị don hang
void hienThiDonHang() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("DON HANG");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setTextSize(2);

  display.setCursor(0, 19);
  display.print("2: ");
  display.println(monMay2 == "" ? "--" : monMay2);

  display.setCursor(0, 43);
  display.print("2b:");
  display.println(monMay2b == "" ? "--" : monMay2b);

  display.display();
}

//oled hiển thị QUAY
void hienThiQuay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);

  display.setCursor(15, 23);
  display.println("QUAY");

  display.display();
}

//cập nhật mh
void capNhatManHinh() {
  if (dangHienThi) return;

  if (quanLy) {
    hienThiQuanLy();
  } else {
    hienThiTrangThai();
  }
}

//xử lí đơn hàng
void xuLyDonHang(char idMay, char maMon) {

  String tenMon = layTenMon(maMon);

  if (idMay == '2') {
    monMay2 = tenMon;

    Serial.print("NHAN TU MAY 2: ");
    Serial.println(tenMon);
  }

  else if (idMay == 'b') {
    monMay2b = tenMon;

    Serial.print("NHAN TU MAY 2B: ");
    Serial.println(tenMon);
  }

  hienThiDonHang();

  digitalWrite(LED_PIN, HIGH);
  batRung();

  thoiGianBatDau = millis();
  dangHienThi = true;
}

//xử lí máy 3
void xuLyMay3GoiQuay() {

  Serial.println("MAY 3 DANG GOI QUAY");

  hienThiQuay();

  digitalWrite(LED_PIN, HIGH);
  batRung();

  thoiGianBatDau = millis();
  dangHienThi = true;
}

//tiep nhận client
void tiepNhanClient() {

  while (true) {

    WiFiClient incoming = server.accept();

    if (!incoming) break;

    incoming.setNoDelay(true);

    int viTri = -1;

    for (int i = 0; i < SO_MAY; i++) {

      if (!tcpClient[i] || !tcpClient[i].connected()) {

        tcpClient[i].stop();

        tcpClient[i] = incoming;

        idClient[i] = 0;
        byteDau[i] = 0;
        choByteThuHai[i] = false;

        viTri = i;
        break;
      }
    }

    if (viTri >= 0) {

      Serial.print("CLIENT MOI: ");
      Serial.println(viTri);

      Serial.print("IP: ");
      Serial.println(incoming.remoteIP());

    } else {

      Serial.println("DA DU 3 KET NOI!");

      incoming.stop();
    }
  }
}

//xử lý tcp
void xuLyTCP() {

  tiepNhanClient();

  for (int i = 0; i < SO_MAY; i++) {

    if (!tcpClient[i] || !tcpClient[i].connected()) {

      tcpClient[i].stop();

      idClient[i] = 0;
      byteDau[i] = 0;
      choByteThuHai[i] = false;

      continue;
    }

    while (tcpClient[i].available() > 0) {

      char duLieu = tcpClient[i].read();

      Serial.print("NHAN BYTE: ");
      Serial.println(duLieu);

//nhận ack may khác
      if (!choByteThuHai[i] && duLieu == 'K') {

        Serial.println("NHAN ACK XAC NHAN");

        continue;
      }

//byte đầu tiên
      if (!choByteThuHai[i]) {

        if (duLieu == '2' ||
            duLieu == 'b' ||
            duLieu == '3') {

          byteDau[i] = duLieu;
          choByteThuHai[i] = true;

        } else {

          byteDau[i] = 0;
        }
      }

//byte thứ 2
      else {

        char idMay = byteDau[i];
        char maDuLieu = duLieu;

        byteDau[i] = 0;
        choByteThuHai[i] = false;

//ghi nhận id client
        idClient[i] = idMay;

//máy 2 và máy 2b
        if ((idMay == '2' || idMay == 'b') &&
            maDuLieu >= 'A' &&
            maDuLieu <= 'F') {

          xuLyDonHang(idMay, maDuLieu);

          tcpClient[i].write((uint8_t)'K');

          Serial.println("DA GUI ACK VE MAY GUI");
        }

//máy 3 bắt tín hiệu 
        else if (idMay == '3' && maDuLieu == 'H') {

          Serial.println("MAY 3 DA DANG KY");

          tcpClient[i].write((uint8_t)'K');
        }

        else if (idMay == '3' && maDuLieu == 'Q') {

          xuLyMay3GoiQuay();

          tcpClient[i].write((uint8_t)'K');

          Serial.println("DA GUI ACK VE MAY 3");
        }

        else {

          Serial.println("DU LIEU KHONG HOP LE");
        }
      }
    }
  }
}

//gửi đến máy 3
void guiDuLieuMay3() {

  int viTri = timMay3();

  if (viTri < 0) {
    Serial.println("MAY 3 CHUA KET NOI");
    return;
  }

  char maMon = 0;

//lấy món gần nhất
  if (monMay2 != "") {
    if (monMay2 == "TRA") maMon = 'A';
    else if (monMay2 == "DG") maMon = 'B';
    else if (monMay2 == "SUA") maMon = 'C';
    else if (monMay2 == "SUOI") maMon = 'D';
    else if (monMay2 == "TAN") maMon = 'E';
    else if (monMay2 == "THEM") maMon = 'F';
  }

  if (monMay2b != "") {
    if (monMay2b == "TRA") maMon = 'A';
    else if (monMay2b == "DG") maMon = 'B';
    else if (monMay2b == "SUA") maMon = 'C';
    else if (monMay2b == "SUOI") maMon = 'D';
    else if (monMay2b == "TAN") maMon = 'E';
    else if (monMay2b == "THEM") maMon = 'F';
  }

  if (maMon == 0) {
    Serial.println("CHUA CO TEN MON DE GUI");
    return;
  }

  tcpClient[viTri].write((uint8_t)'1');
  tcpClient[viTri].write((uint8_t)maMon);

  Serial.print("MAY 1 GUI MAY 3: ");
  Serial.println(layTenMon(maMon));
}

// ================= NUT NHAN MAY 1 =================

void xuLyNutNhan() {

  bool trangThaiNut = digitalRead(BUTTON_PIN);

  if (trangThaiNut != trangThaiNutCu) {
    thoiGianChongDoi = millis();
  }

  if (millis() - thoiGianChongDoi > DEBOUNCE) {

    if (trangThaiNut == LOW && !daNhanNut) {

      daNhanNut = true;

      guiDuLieuMay3();

      digitalWrite(LED_PIN, HIGH);
      thoiGianBatDau = millis();
      dangHienThi = true;
    }

    if (trangThaiNut == HIGH) {
      daNhanNut = false;
    }
  }

  trangThaiNutCu = trangThaiNut;
}

// ================= BLYNK =================
BLYNK_WRITE(V1) {

  bool trangThaiMoi = param.asInt();

  quanLy = trangThaiMoi;

  if (quanLy) {

    hienThiQuanLy();

    digitalWrite(LED_PIN, HIGH);
    batRung();

  } else {

    if (!dangHienThi) {
      digitalWrite(LED_PIN, LOW);
      hienThiTrangThai();
    }
  }
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V1);
}

// ================= KET NOI LAI BLYNK =================
void ketNoiLaiBlynk() {

  if (WiFi.status() != WL_CONNECTED) return;

  if (!Blynk.connected()) {

    if (millis() - lanKetNoiBlynk >= 5000) {

      lanKetNoiBlynk = millis();

      Serial.println("DANG KET NOI LAI BLYNK...");

      Blynk.connect(100);
    }
  }
}

// ================= SETUP =================
void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RUNG_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(RUNG_PIN, LOW);

  // OLED cu: SDA 4, SCL 15
  Wire.begin(4, 15);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("LOI OLED");

    while (true);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println("DANG KHOI DONG...");
  display.display();

  // WIFI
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

  Serial.print("IP MAY 1: ");
  Serial.println(WiFi.localIP());

  // TCP SERVER
  server.begin();

  Serial.println("TCP SERVER PORT 1234 DA BAT");

  // BLYNK
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(5000);

  hienThiTrangThai();
}

// ================= LOOP =================
void loop() {

  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  // Xu ly TCP
  xuLyTCP();

  // Ket noi lai Blynk
  ketNoiLaiBlynk();

  // Xu ly nut nhan
  xuLyNutNhan();

  // Tat rung sau 1 giay
  if (dangRung &&
      millis() - thoiGianRung >= THOI_GIAN_RUNG) {

    dangRung = false;
    digitalWrite(RUNG_PIN, LOW);
  }

  // Het thoi gian hien thi
  if (dangHienThi &&
      millis() - thoiGianBatDau >= THOI_GIAN) {

    dangHienThi = false;

    digitalWrite(LED_PIN, quanLy ? HIGH : LOW);

    capNhatManHinh();
  }
}
