#include <EEPROM.h>
#include <RTClib.h>
#include "CTBot.h"
#include <Servo.h>

// RTC
RTC_DS3231 rtc;
char dataHari[7][12] = {"Minggu", "Senin", "Selasa", "Rabu", "Kamis", "Jumat", "Sabtu"};
String hari;
int tanggal, bulan, tahun, jam, menit, detik;
int jam1, menit1, jam2, menit2;
int jamMakan, menitMakan;
int makan, b, c;
float suhu;

// CTBot
CTBot myBot;
String ssid = "";
String pass = "";
String token = "";
const int id = ;
TBMessage msg;
String arrData[4];

// Servo
Servo mekanik;

// Relay
#define RL1 D5

// Ultrasonik
#define TRIG_PIN D7
#define ECHO_PIN D8
#define EMPTY_THRESHOLD 7 // Threshold distance in cm to consider the pakan as habis
long duration;
int distance;

// Function Prototypes
int getDistance();
void kasih_pakan(int jumlah);

void setup() {
  Serial.begin(9600);

  // Inisialisasi koneksi WiFi dan Telegram
  myBot.wifiConnect(ssid, pass);
  myBot.setTelegramToken(token);
  if (myBot.testConnection())
    Serial.println("Koneksi Berhasil");
  else
    Serial.println("Koneksi Gagal");

  // Inisialisasi EEPROM
  EEPROM.begin(6);
  jam1 = EEPROM.read(0);
  menit1 = EEPROM.read(1);
  jam2 = EEPROM.read(2);
  menit2 = EEPROM.read(3);
  jamMakan = EEPROM.read(4);
  menitMakan = EEPROM.read(5);
  delay(100);

  // Inisialisasi Servo
  mekanik.attach(12);
  mekanik.write(0);

  // Inisialisasi RTC
  if (!rtc.begin()) {
    Serial.println("RTC Tidak Ditemukan");
    Serial.flush();
    abort();
  }
  rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  // Inisialisasi Relay
  pinMode(RL1, OUTPUT);
  digitalWrite(RL1, HIGH);

  // Inisialisasi Sensor Ultrasonik
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
}

void loop() {
  DateTime now = rtc.now();
  hari = dataHari[now.dayOfTheWeek()];
  tanggal = now.day(), DEC;
  bulan = now.month(), DEC;
  tahun = now.year(), DEC;
  jam = now.hour(), DEC;
  menit = now.minute(), DEC;
  detik = now.second(), DEC;
  suhu = rtc.getTemperature();

  Serial.println(String() + hari + "," + tanggal + "-" + bulan + "-" + tahun);
  Serial.println(String() + jam + ":" + menit + ":" + detik);
  Serial.println();
  delay(1000);

  // Cek jarak menggunakan sensor ultrasonik
  distance = getDistance();
  Serial.println("Distance: " + String(distance) + " cm");
  if (distance >= EMPTY_THRESHOLD) {
    Serial.println("Pakan Habis!");
    myBot.sendMessage(id, "Pakan Habis!");
  }

  // Proses pesan Telegram
  if (myBot.getNewMessage(msg)) {
    Serial.println("Pesan masuk : " + msg.text);
    String message = msg.text;

    // Proses pesan untuk mengatur waktu pakan
    int index = 0;
    arrData[0] = "";
    arrData[1] = "";
    arrData[2] = "";
    arrData[3] = "";
    for (int i = 0; i < message.length(); i++) {
      char delimiter = '#';
      if (message[i] != delimiter)
        arrData[index] += message[i];
      else
        index++;
      delay(10);
    }
    if (index == 3) {
      jam1 = arrData[0].toInt();
      menit1 = arrData[1].toInt();
      jam2 = arrData[2].toInt();
      menit2 = arrData[3].toInt();

      EEPROM.write(0, jam1);
      EEPROM.write(1, menit1);
      EEPROM.write(2, jam2);
      EEPROM.write(3, menit2);
      EEPROM.commit();

      Serial.println("Atur Jam Makan....");
      myBot.sendMessage(id, "Pembaharuan Berhasil");
    }

    // Proses pesan untuk menu
    if (message == "menu") {
      myBot.sendMessage(id, "Silakan Kirim : \n1 = Pemberian pakan sekarang \n2 = Pengaturan pemberian pakan \n3 = Melihat jam makan terbaru \n4 = Pemberian pakan terakhir\non = Nyalakan lampu\noff = Matikan lampu");
    }

    // Proses pesan untuk pemberian pakan sekarang
    if (message == "1") {
      makan = 1;
    }

    // Proses pesan untuk pengaturan pemberian pakan
    if (message == "2") {
      myBot.sendMessage(id, "Silakan masukkan jam & menit \nFormat : Jam1#Menit1#Jam2#Menit2");
    }

    // Proses pesan untuk melihat jam makan terbaru
    if (message == "3") {
      myBot.sendMessage(id, String() + "Jam Makan1 = " + jam1 + ":" + menit1 + "\nJam Makan2 = " + jam2 + ":" + menit2);
      Serial.println(String() + "Jam Makan1=" + jam1 + ":" + menit1 + "\nJam Makan2= " + jam2 + ":" + menit2);
    }

    // Proses pesan untuk melihat pemberian pakan terakhir
    if (message == "4") {
      myBot.sendMessage(id, String() + "Terakhir Makan = " + jamMakan + ":" + menitMakan);
      Serial.println(String() + "Terakhir Makan = " + jamMakan + ":" + menitMakan);
    }

    // Proses pesan untuk mengontrol lampu
    if (message.equalsIgnoreCase("on")) {
      digitalWrite(RL1, LOW);
      myBot.sendMessage(msg.sender.id, "Lampu ON");
    } else if (message.equalsIgnoreCase("off")) {
      digitalWrite(RL1, HIGH);
      myBot.sendMessage(msg.sender.id, "Lampu OFF");
    }
  }
  delay(1000);

  Serial.println(String() + jam1 + ":" + menit1);
  Serial.println(String() + jam2 + ":" + menit2);
  if (jam == jam1 && menit == menit1 && b != 1) {
    kasih_pakan(1);
    Serial.println("Pemberian Makan Berhasil (Jam Makan 1)");
    myBot.sendMessage(id, "Pemberian Makan Berhasil (Jam Makan 1)");
    jamMakan = jam1;
    menitMakan = menit1;
    b = 1;
    c = 0;
    EEPROM.write(4, jamMakan);
    EEPROM.write(5, menitMakan);
    EEPROM.commit();
    delay(100);
  }
  if (jam == jam2 && menit == menit2 && c != 1) {
    kasih_pakan(3);
    Serial.println("Pemberian Makan Berhasil (Jam Makan 2)");
    myBot.sendMessage(id, "Pemberian Makan Berhasil (Jam Makan 2)");
    jamMakan = jam2;
    menitMakan = menit2;
    c = 1;
    b = 0;
    EEPROM.write(4, jamMakan);
    EEPROM.write(5, menitMakan);
    EEPROM.commit();
    delay(100);
  }
  if (makan == 1) {
    kasih_pakan(1);
    Serial.println("Pemberian Makan Berhasil");
    myBot.sendMessage(id, "Pemberian Makan Berhasil");
    jamMakan = jam;
    menitMakan = menit;
    makan = 0;
    EEPROM.write(4, jamMakan);
    EEPROM.write(5, menitMakan);
    EEPROM.commit();
    delay(100);
  }
}

int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH);
  if (duration == 0) {
    Serial.println("Tidak ada sinyal echo yang diterima.");
    return 999; // Return a high value to indicate error
  }
  distance = duration * 0.034 / 2;
  return distance;
}

void kasih_pakan(int jumlah) {
  for (int a = 1; a <= jumlah; a++) {
    mekanik.write(90);
    delay(90);
    mekanik.write(0);
    delay(90);
  }
}
