#include <SPI.h>
#include <DMD.h>
#include <TimerOne.h>
#include <SoftwareSerial.h>
#include "Fonts/SansFam.h"
#include <Arial_Black_16_ISO_8859_1.h>

#define DISPLAYS_ACROSS 3
#define DISPLAYS_DOWN 1
#define DISPLAYS_BRIGHTNESS 10
int clipOffset = 7;
SoftwareSerial Serial2(2, 3);  // RX = D2, TX = D3

DMD dmd(DISPLAYS_ACROSS, DISPLAYS_DOWN);

String text[2] = { "5D", "Kampung Melayu" };

unsigned long lastUpdate;
int staticWidth;
int screenWidth;
int textWidth;
int scrollX;
int start_static_pixel;

String dataIn = "";
bool flagComplete = false;
bool incomingMsg = false;
int idxList = 0;
int idxScreen = 2;
String dataFix[10];

bool doOnce = false;

int id = 0;
String kode = "";
String lokasi = "";
int index = 0;

void ScanDMD() {
  dmd.scanDisplayBySPI();
}

int getTextWidth(const char *text) {
  int w = 0;
  while (*text) {
    w += dmd.charWidth(*text++);
    w++;
  }
  return w;
}

void drawClippedString(int x, int y, const char *text) {
  int pos = x;
  if (idxScreen == 1) {
    for (int i = 0; i < strlen(text); i++) {
      char c = text[i];
      int cw = dmd.charWidth(c);
      // kalau karakter berada di luar area statis, gambar
      dmd.drawChar(pos, y, c, GRAPHICS_NORMAL);
      pos += cw + 1;  // +1 spacing antar huruf
    }
  } else if (idxScreen == 2) {
    for (int i = 0; i < strlen(text); i++) {
      char c = text[i];
      int cw = dmd.charWidth(c);

      // kalau karakter berada di luar area statis, gambar
      if (pos + cw >= staticWidth + clipOffset) {
        dmd.drawChar(pos, y, c, GRAPHICS_NORMAL);
      }
      pos += cw + 1;  // +1 spacing antar huruf
    }
  }
}

int getStartPixelX(int pixelWidth, int divider){
  int sisa, hasil;
  sisa = pixelWidth % divider;
  if(sisa == 0){
    hasil = sisa/2;
  }
  else{
    hasil = sisa/2;
  }
  return hasil;
}

void setup() {
  Serial.begin(9600);
  Serial2.begin(2400);

  Timer1.initialize(1000);
  Timer1.attachInterrupt(ScanDMD);
  Timer1.pwm(9, DISPLAYS_BRIGHTNESS);

  // dmd.setBrightness(DISPLAYS_BRIGHTNESS);
  dmd.clearScreen(true);
  dmd.selectFont(Arial_Black_16_ISO_8859_1);
  
  screenWidth = DISPLAYS_ACROSS * 32;
  staticWidth = getTextWidth(text[0].c_str());
  textWidth = getTextWidth(text[1].c_str());

  start_static_pixel = getStartPixelX(staticWidth, 8);

  scrollX = screenWidth;  // mulai dari kanan
  lastUpdate = millis();
}

void loop() {
  while(Serial.available()) {
    incomingMsg = true;
    char inChar = (char) Serial.read();
    dataIn += inChar;
    if (inChar == '%'){
      flagComplete = true;
    }
  }

  if (flagComplete) {
    Serial.println(dataIn);
    Serial.println("Do PARSE");
    parseData(dataIn);

    staticWidth = getTextWidth(text[0].c_str());
    textWidth = getTextWidth(text[1].c_str());
    
    flagComplete = false;
    doOnce = false;
    dataIn = "";
    
    dmd.clearScreen(true);
    dmd.clearScreen(true);
    dmd.clearScreen(true);

    Serial.print(text[0]); Serial.print(" || "); Serial.println(text[1]);
  }

  if(!flagComplete){
    chScreen(idxScreen);
  }
}

void chScreen(int index) {
  // dmd.clearScreen(true);
  if (index == 1) {
    dmd.drawMarquee(text[0].c_str(), strlen(text[0].c_str()), (32 * DISPLAYS_ACROSS) - 1, 3);
    long start = millis();
    long timer = start;
    boolean ret = false;
    while (!ret) {
      if ((timer + 30) < millis()) {
        ret = dmd.stepMarquee(-1, 0, 0);
        timer = millis();
      }
      if(Serial.available()){
        timer = millis();
        break;
      }
    }

  }
  else if (index == 2) {
    // 1. Static text
    if(!doOnce){
      dmd.drawFilledBox(staticWidth+1, 0, staticWidth+2, 16, GRAPHICS_NORMAL );
      dmd.drawString(1, 3, text[0].c_str(), strlen(text[0].c_str()), GRAPHICS_NORMAL);
      doOnce = true;
    }

    // 2. Dynamic Text Scrolling
    dmd.drawMarquee(text[1].c_str(), strlen(text[1].c_str()), (32 * DISPLAYS_ACROSS) - 1, 3);
    long start = millis();
    long timer = start;
    boolean ret = false;
    while (!ret) {
      if ((timer + 30) < millis()) {
        ret = dmd.stepMarquee(-1, 0, staticWidth + 3);
        timer = millis();
      }
      if(Serial.available()){
        timer = millis();
        break;
      }
    }
  }
}

void parseData(String input) {
  input.trim();  // hapus \r, \n, dan spasi ekstra

  if (!input.startsWith("$") || !input.endsWith("%")) {
    Serial.println("⚠️ Format data tidak valid!");
    Serial.println("Input yang diterima: " + input);
    return;
  }
  // buang $ dan %
  input = input.substring(1, input.length() - 1);

  // pisahkan berdasarkan ~
  int pos1 = input.indexOf('~');
  int pos2 = input.indexOf('~', pos1 + 1);

  if (pos1 == -1) return;

  // ambil masing-masing bagian
  String s_id = input.substring(0, pos1);
  String s_kode = input.substring(pos1 + 1, pos2);
  String s_lokasi = input.substring(pos2 + 1);

  // buang spasi
  s_id.trim();
  s_kode.trim();
  s_lokasi.trim();

  // konversi ID ke int
  id = s_id.toInt();
  kode = s_kode;
  lokasi = s_lokasi;

  // cek apakah ada karakter '|'
  if (kode.indexOf('|') != -1){
    idxScreen = 2;
    kode.replace("|", "");
  }
  else{
    idxScreen = 1;
  }

  text[0] = kode;
  text[1] = lokasi;
}