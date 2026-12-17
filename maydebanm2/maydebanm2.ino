
#include <WiFi.h>
#include <WiFiClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
char ssid[] = "IP PT";
char pass[] = "88888888";

//địa chỉ ip máy 1(có thay đổi)
IPAddress serverIP(172, 20, 10, 3);

//id máy 2
const char ID_MAY = '2';

// TCP CLIENT
WiFiClient client;
const int TCP_PORT = 1234;

//ol 0.96
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

//led báo
#define LED_PIN 23
//nút nhấn s1,s2,s3,s4,s5,s6
const int nutNhan[6] = {
  16, 17, 18, 19, 21, 22
};
//mã gửi đi 
const char kyTu[6] = {
  'A', 'B', 'C', 'D', 'E', 'F'
};

//chuyển A-> "tên món)" trà đường sữa suối tàn thêm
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

//chống đổi nút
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

//led khi nhấn gửi
unsigned long thoiGianLED = 0;
bool ledDangBat = false;

// TCP
unsigned long thoiGianKetNoiCuoi = 0;
unsigned long thoiGianChoACK = 0;

bool dangChoACK = false;
const unsigned long TIMEOUT_ACK = 1500;

char kyTuDangCho = 0;

//đợi gửi
const int KICH_THUOC_HANG_DOI = 10;

char hangDoi[KICH_THUOC_HANG_DOI];

int dauHangDoi = 0;
int cuoiHangDoi = 0;
int soLuongHangDoi = 0;

//oled cho
String noiDungOLED = "SAN SANG";

//hiển thị lên màn hình
void hienThiOLED() {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("MAY 2 - TCP CLIENT");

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

//kết nối tcp
void ketNoiTCP() {

  if (WiFi.status() != WL_CONNECTED) return;

  if (client.connected()) return;

  if (millis() - thoiGianKetNoiCuoi < 1000) return;

  thoiGianKetNoiCuoi = millis();

  client.stop();

  Serial.println("DANG KET NOI MAY 1...");

  if (client.connect(serverIP, TCP_PORT, 500)) {

    client.setNoDelay(true);

    Serial.println("DA KET NOI TCP MAY 1!");

    noiDungOLED = "TCP DA KET NOI";
    hienThiOLED();

  } else {

    Serial.println("KET NOI TCP THAT BAI!");

    noiDungOLED = "TCP THAT BAI";
    hienThiOLED();
  }
}

//thêm dữ liệu vào hàng đợi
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

  Serial.print("DA THEM VAO HANG DOI: ");
  Serial.println(layTenMon(ma));

  noiDungOLED = layTenMon(ma);
  hienThiOLED();
}

//gửi dl theo hàng đợi
void xuLyHangDoi() {

  if (dangChoACK) return;
  if (soLuongHangDoi == 0) return;
  if (!client.connected()) return;

  kyTuDangCho = hangDoi[dauHangDoi];

  //id và mã món
  char duLieu[2] = {
    ID_MAY,
    kyTuDangCho
  };

  size_t soByte = client.write(
    (uint8_t*)duLieu, 2
  );

  if (soByte == 2) {

    dangChoACK = true;
    thoiGianChoACK = millis();

    Serial.print("MAY ");
    Serial.print(ID_MAY);
    Serial.print(" GUI: ");
    Serial.println(layTenMon(kyTuDangCho));

  } else {

    Serial.println("GUI THAT BAI!");
    client.stop();
  }
}

//kiểm tra ack(xem trên serial)
void kiemTraACK() {

  if (!dangChoACK) return;

  if (client.available()) {

    char phanHoi = client.read();

    if (phanHoi == 'K') {

      Serial.print("MAY 1 DA NHAN: ");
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

  //quá thời gian chờ ack 
  if (dangChoACK &&
      millis() - thoiGianChoACK >= TIMEOUT_ACK) {

    Serial.println("KHONG NHAN DUOC ACK!");

    dangChoACK = false;
    kyTuDangCho = 0;

    client.stop();
  }
}

//điều khiển led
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

//set chân  SDA/SCL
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
  display.println("DANG KHOI DONG...");
  display.display();
//WIFI
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  Serial.println("DANG KET NOI WIFI...");

  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WIFI DA KET NOI!");

  Serial.print("IP MAY 2: ");
  Serial.println(WiFi.localIP());

  ketNoiTCP();

  noiDungOLED = "SAN SANG";
  hienThiOLED();
}

void loop() {

  dieuKhienLED();

  ketNoiTCP();

  kiemTraACK();

//Đọc nút nhấn (6nut)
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

          Serial.print("NHAN NUT: ");
          Serial.println(kyTu[i]);

          themHangDoi(kyTu[i]);
        }
      }
    }
  }

  xuLyHangDoi();
}
