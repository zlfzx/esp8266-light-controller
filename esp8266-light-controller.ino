#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// WiFi credentials
const char* ssid = "Wifi ID";
const char* password = "********";

// Servo setup
Servo myServo;
int servoPin = D5;      // Pin kontrol servo
int posisiNyala = 90;   // Sudut untuk menyalakan lampu
int posisiMati = 0;     // Sudut untuk mematikan lampu
int posisiTengah = 45;  // Sudut servo setelah selesai (posisi tengah)

// NTP Client
WiFiUDP ntpUDP;
// NTPClient timeClient(ntpUDP, "3.id.pool.ntp.org", 7 * 3600, 60000); // GMT+7, refresh 1 menit
NTPClient timeClient(ntpUDP, "192.168.10.100");
unsigned long lastNTPUpdate = 0;
const unsigned long ntpInterval = 60000;  // 1 menit
int currentHour = 0;
int currentMinute = 0;

// Web server setup
ESP8266WebServer server(80);

bool lampuNyala = false;
bool modeOtomatis = true;  // Default mode otomatis

int LED = 2;                      // LED indikator
unsigned long lastBlinkTime = 0;  // Waktu terakhir LED berkedip
int blinkInterval = 5000;         // Interval berkedip dalam milidetik
bool ledState = LOW;              // Status LED

void setup() {
  // Initialize servo
  myServo.attach(servoPin);
  // myServo.write(posisiMati); // Default ke posisi mati
  // delay(1000); // Tunggu agar servo selesai bergerak
  myServo.write(posisiTengah);  // Kembalikan ke posisi tengah

  // Setup serial and WiFi
  Serial.begin(9600);
  WiFi.config(0U, 0U, 0U);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  pinMode(LED, OUTPUT);
  // digitalWrite(LED, HIGH);

  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED, LOW);
    delay(250);
    digitalWrite(LED, HIGH);
    delay(250);
    digitalWrite(LED, LOW);
    delay(250);
    digitalWrite(LED, HIGH);
    delay(1000);
    Serial.print(".");
  }
  digitalWrite(LED, HIGH);
  Serial.println("\nConnected to WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.println("MAC Address: ");
  Serial.println(WiFi.macAddress());

  // start NTP Client
  timeClient.begin();
  timeClient.setTimeOffset(25200);

  // Setup server routes
  server.on("/", handleRoot);
  server.on("/on", handleTurnOn);
  server.on("/off", handleTurnOff);
  server.on("/mode/otomatis", handleModeOtomatis);
  server.on("/mode/manual", handleModeManual);
  server.begin();
  Serial.println("Server started");
}

void loop() {

  unsigned long currentMillis = millis();
  // Update waktu NTP jika interval tercapai
  if (currentMillis - lastNTPUpdate >= ntpInterval) {
    if (!timeClient.update()) {
      Serial.println("Failed to get time from NTP server.");
    }
    lastNTPUpdate = currentMillis;

    currentHour = timeClient.getHours();
    currentMinute = timeClient.getMinutes();

    Serial.print("\nJam dari NTP : ");
    Serial.println(timeClient.getFormattedTime());
  }
  // timeClient.update();
  // int currentHour = timeClient.getHours();
  // int currentMinute = timeClient.getMinutes();

  // Serial.println("Jam : ");
  // Serial.print(timeClient.getFormattedTime());
  // Serial.println("");

  // int currentSecond = timeClient.getSeconds();
  // if (currentSecond >= 10 && currentSecond < 20 && !lampuNyala) {
  //   Serial.println("nyalakan lampu di detik 10");
  //   nyalakanLampu();
  // }
  // if (currentSecond >= 20 && lampuNyala) {
  //   Serial.println("matikan lampu di detik 20");
  //   matikanLampu();
  // }

  // Cek kondisi waktu otomatis
  if (modeOtomatis) {
    // if (currentHour == 18 && currentMinute >= 0 && !lampuNyala) {
    if ((currentHour >= 18 || currentHour < 5) && !lampuNyala) {
      Serial.println("Sekarang jam " + String(currentHour) + ":" + String(currentMinute));
      Serial.println("Lampu otomatis dinyalakan karena sudah lewat pukul 18:00 atau sebelum pukul 05:00.");
      nyalakanLampu();
    }
    // if (currentHour == 5 && currentMinute >= 0 && lampuNyala) {
    if (currentHour >= 5 && currentHour < 18 && lampuNyala) {
      Serial.println("Sekarang jam " + String(currentHour) + ":" + String(currentMinute));
      Serial.println("Lampu otomatis dimatikan karena sudah lewat pukul 05:00 dan sebelum pukul 18:00.");
      matikanLampu();
    }
  }

  // LED berkedip ketika lampu nyala
  if (lampuNyala) {
    unsigned long currentTime = millis();
    if (currentTime - lastBlinkTime >= blinkInterval) {
      lastBlinkTime = currentTime;
      ledState = !ledState;  // Toggle LED state
      digitalWrite(LED, ledState);
    }
  } else {
    digitalWrite(LED, HIGH);  // Pastikan LED mati ketika lampu mati
  }

  server.handleClient();

  delay(1000);
}

// Fungsi untuk halaman utama dengan Web UI
void handleRoot() {
  String html = "<html><head><title>Kontrol Lampu</title></head><body>";
  html += "<h1>Kontrol Lampu</h1>";
  html += "<p>Waktu saat ini: <span id='clock'></span></p>";
  html += lampuNyala ? "<p>Status: <b>MENYALA ABANGKUHH!!!</b></p>" : "<p>Status: <b>Mati lampunya</b></p>";
  html += "<button onclick=\"location.href='/on'\" style=\"margin-right: 10px;\">Nyalakan</button>";
  html += "<button onclick=\"location.href='/off'\">Matikan</button>";
  html += modeOtomatis ? "<p>Mode: <b>Otomatis</b></p>" : "<p>Mode: <b>Manual</b></p>";
  html += "<button onclick=\"location.href='/mode/otomatis'\" style=\"margin-right: 10px;\">Mode Otomatis</button>";
  html += "<button onclick=\"location.href='/mode/manual'\">Mode Manual</button>";

  // JS
  html += "<script>";
  html += "let initialTime = new Date();";  // Waktu browser sebagai fallback
  // html += "if (" + String(currentHour) + " >= 0) {"; // Gunakan waktu dari ESP8266 jika tersedia
  html += "initialTime = new Date();";
  html += "initialTime.setHours(" + String(currentHour) + ");";
  html += "initialTime.setMinutes(" + String(currentMinute) + ");";
  html += "initialTime.setSeconds(0);";
  html += "";
  // html += "}";
  html += "function updateClock() {";
  html += "  let now = new Date(initialTime.getTime() + (Date.now() - initialTime.getTime()));";
  html += "  let hours = now.getHours().toString().padStart(2, '0');";
  html += "  let minutes = now.getMinutes().toString().padStart(2, '0');";
  html += "  let seconds = now.getSeconds().toString().padStart(2, '0');";
  html += "  document.getElementById('clock').innerText = `${hours}:${minutes}:${seconds}`;";
  html += "  requestAnimationFrame(updateClock);";
  html += "}";
  html += "updateClock();";  // Panggil fungsi pertama kali
  html += "</script>";

  html += "</body></html>";
  server.send(200, "text/html", html);
}

// Fungsi untuk menyalakan lampu
void handleTurnOn() {
  if (!lampuNyala) {
    Serial.println("Lampu dinyalakan melalui HTTP.");
    nyalakanLampu();
  }
  // server.send(200, "text/html", "<p>Lampu dinyalakan! <a href='/'>Kembali</a></p>");
  server.sendHeader("Location", String("/"), true);
  server.send(302, "text/plain", "");
}

// Fungsi untuk mematikan lampu
void handleTurnOff() {
  if (lampuNyala) {
    Serial.println("Lampu dimatikan melalui HTTP.");
    matikanLampu();
  }
  // server.send(200, "text/html", "<p>Lampu dimatikan! <a href='/'>Kembali</a></p>");
  server.sendHeader("Location", String("/"), true);
  server.send(302, "text/plain", "");
}

void handleModeOtomatis() {
  modeOtomatis = true;
  Serial.println("Mode diubah ke otomatis.");
  server.sendHeader("Location", String("/"), true);
  server.send(302, "text/plain", "");
}

void handleModeManual() {
  modeOtomatis = false;
  Serial.println("Mode diubah ke manual.");
  server.sendHeader("Location", String("/"), true);
  server.send(302, "text/plain", "");
}

// Fungsi untuk menyalakan lampu
void nyalakanLampu() {
  myServo.write(posisiNyala);
  delay(1000);                  // Tunggu agar servo selesai bergerak
  myServo.write(posisiTengah);  // Kembalikan ke posisi tengah
  lampuNyala = true;
  // digitalWrite(LED, LOW);
  lastBlinkTime = millis();  // Reset waktu kedip
  ledState = LOW;            // Pastikan LED mulai menyala
}

// Fungsi untuk mematikan lampu
void matikanLampu() {
  myServo.write(posisiMati);
  delay(1000);                  // Tunggu agar servo selesai bergerak
  myServo.write(posisiTengah);  // Kembalikan ke posisi tengah
  lampuNyala = false;
  digitalWrite(LED, HIGH);
}