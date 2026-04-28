#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== LCD =====
LiquidCrystal_I2C lcd(0x27, 16, 2); // try 0x3F if not working

// ===== WiFi =====
const char* ssid = "LAND-MINE";
const char* password = "Blast_2611";

// ===== Telegram =====
#define BOTtoken "YOUR_NEW_TOKEN"
#define CHAT_ID "2133150991"

WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);

// ===== Motor Pins =====
const int IN1 = 26;
const int IN2 = 25;
const int IN3 = 33;
const int IN4 = 32;

// ===== Metal Sensor =====
const int METAL_PIN = 34;

// ===== Relay & Buzzer =====
const int RELAY_PIN = 5;
const int BUZZER_PIN = 15;

// ===== Variables =====
unsigned long lastTimeBotRan;
bool lastMetal = LOW;
unsigned long lastDetectTime = 0;

// =================================================
void setup() {
  Serial.begin(115200);

  // ===== LCD INIT =====
  Wire.begin(21, 22);   // ESP32 I2C pins
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Landmine Robot");
  lcd.setCursor(0,1);
  lcd.print("Connecting...");

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(METAL_PIN, INPUT);

  digitalWrite(RELAY_PIN, HIGH);

  WiFi.begin(ssid, password);
  client.setInsecure();

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("WiFi Connected!");

  // LCD update
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("WiFi Connected");
  lcd.setCursor(0,1);
  lcd.print("Ready");

  // Telegram buttons
  String keyboardJson = "[[\"⬆️ Forward\"],[\"⬅️ Left\",\"⏹ Stop\",\"➡️ Right\"],[\"⬇️ Backward\"]]";
  bot.sendMessageWithReplyKeyboard(CHAT_ID, "🎮 Control Robot:", "", keyboardJson, true);
}

// =================================================
void loop() {
  if (millis() - lastTimeBotRan > 1000) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);

    while (numNewMessages) {
      handleMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }

    lastTimeBotRan = millis();
  }

  checkMetal();
}

// =================================================
void handleMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {

    String text = bot.messages[i].text;

    if (text == "⬆️ Forward") {
      forward();
      lcdPrint("Moving", "Forward");
    }
    else if (text == "⬇️ Backward") {
      backward();
      lcdPrint("Moving", "Backward");
    }
    else if (text == "⬅️ Left") {
      left();
      lcdPrint("Turning", "Left");
    }
    else if (text == "➡️ Right") {
      right();
      lcdPrint("Turning", "Right");
    }
    else if (text == "⏹ Stop") {
      stopRobot();
      lcdPrint("Stopped", "");
    }
  }
}

// =================================================
void lcdPrint(String l1, String l2) {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(l1);
  lcd.setCursor(0,1);
  lcd.print(l2);
}

// =================================================
void forward() {
  digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);
  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);
}

void backward() {
  digitalWrite(IN1,LOW); digitalWrite(IN2,HIGH);
  digitalWrite(IN3,LOW); digitalWrite(IN4,HIGH);
}

void left() {
  digitalWrite(IN1,LOW); digitalWrite(IN2,HIGH);
  digitalWrite(IN3,HIGH); digitalWrite(IN4,LOW);
}

void right() {
  digitalWrite(IN1,HIGH); digitalWrite(IN2,LOW);
  digitalWrite(IN3,LOW); digitalWrite(IN4,HIGH);
}

void stopRobot() {
  digitalWrite(IN1,LOW); digitalWrite(IN2,LOW);
  digitalWrite(IN3,LOW); digitalWrite(IN4,LOW);
}

// =================================================
void checkMetal() {
  int metal = digitalRead(METAL_PIN);

  if (metal == HIGH && lastMetal == LOW && millis() - lastDetectTime > 5000) {
    lastDetectTime = millis();
    detectAction();
  }

  lastMetal = metal;
}

// =================================================
void detectAction() {

  stopRobot();

  bot.sendMessage(CHAT_ID, "🚨 Landmine Detected!!", "");

  lcdPrint("!!! ALERT !!!", "Landmine Found");

  digitalWrite(BUZZER_PIN, HIGH);
  delay(4000);
  digitalWrite(BUZZER_PIN, LOW);

  digitalWrite(RELAY_PIN, LOW);
  delay(3000);
  digitalWrite(RELAY_PIN, HIGH);

  lcdPrint("Scanning...", "Ready");
}