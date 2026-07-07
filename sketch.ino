#include <Keypad.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>               // ADDED for I2C
#include <LiquidCrystal_I2C.h>  // ADDED for LCD
const char* ssid = "Wokwi-GUEST";
const char* password = "";
String apiKey = "ISHKH1RWA5AFYSNC";
//every sesor have firebase
String firebaseURL = "https://sample-project-f4d22-default-rtdb.asia-southeast1.firebasedatabase.app/sensor_data.json";
LiquidCrystal_I2C lcd(0x27, 16, 2);
int ldrPin = 34; // Analog pin
int ledPin = 2; // LED pin
const int PIR_PIN = 15;    // PIR Sensor Output
const int TRIG_PIN = 5;  // Trig Pin
const int ECHO_PIN = 18;
const int gasLedPin = 4; // NEW: LED for Gas Alarm
const int MQ2_PIN = 32;
const byte ROWS = 4; 
const byte COLS = 4; 
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {13, 12, 14, 27}; 
byte colPins[COLS] = {26, 25, 33, 19}; 
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

String inputCode = "";
const String secretCode = "1234"; // Set your password here
String authStatus = "Locked";

void setup() {
  Serial.begin(115200);
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Loading...");
  pinMode(ledPin, OUTPUT);
  pinMode(PIR_PIN, INPUT); //  Initialize PIR pin
  pinMode(TRIG_PIN, OUTPUT); 
  pinMode(ECHO_PIN, INPUT);
  // No pinMode needed for analogRead(MQ2_PIN) usually, but it's good practice
  pinMode(gasLedPin, OUTPUT); // Initialize the new LED
  pinMode(MQ2_PIN, INPUT);
  WiFi.begin(ssid, password);
  Serial.println("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  lcd.clear();
  lcd.print("WiFi Connected");
  delay(2000);
  lcd.clear();

  Serial.println("\nWiFi Connected 11 !");
  Serial.println(WiFi.status());
  Serial.println(WL_CONNECTED);
  Serial.println("\nWiFi Connected 22 !");
  
}
unsigned long lastCloudUpdate = 0;
const long cloudInterval = 15000; // 15 seconds for ThingSpeak
void loop() {
  char key = keypad.getKey();
  lcd.setCursor(0, 0);
  lcd.print("Status: " + authStatus);
  lcd.setCursor(0, 1);
  lcd.print("Code: " + inputCode);

  if (key) {
    if (key == '#') { 
      lcd.clear();
      if (inputCode == secretCode) {
        authStatus = "Authorized";
        lcd.print("ACCESS GRANTED");
      } else {
        authStatus = "Denied";
        lcd.print("WRONG CODE");
      }
      delay(2000);
      lcd.clear();
      inputCode = ""; 
    } else if (key == '*') {
      inputCode = "";
      authStatus = "Locked";
      lcd.clear();
      lcd.print("System Locked");
      delay(1000);
      lcd.clear();
    } else {
      inputCode += key;
    }
  }

  if (key) {
    Serial.print("Key Pressed: ");
    Serial.println(key);
    
    if (key == '#') { // Submit code
      
      if (inputCode == secretCode) {
        authStatus = "Authorized";
        Serial.println(">>> ACCESS GRANTED <<<");
      } else {
        authStatus = "Access Denied";
        Serial.println(">>> WRONG CODE <<<");
      }
      inputCode = ""; 
    } else if (key == '*') { // Clear input
      inputCode = "";
      authStatus = "Locked";
      Serial.println("Status: Locked");
    } else {
      inputCode += key;
    }
  }
  unsigned long currentMillis = millis();
  if (currentMillis - lastCloudUpdate >= cloudInterval) {
    lastCloudUpdate = currentMillis;
  int lightValue = analogRead(ldrPin);
  int motion = digitalRead(PIR_PIN);
  int gasValue = analogRead(MQ2_PIN); // ADDED: Read gas levels
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  

  long duration = pulseIn(ECHO_PIN, HIGH);
  // Formula: Distance = (duration * speed of sound) / 2
  float distanceCM = duration * 0.034 / 2;

  Serial.print("Light Value: ");
  Serial.println(lightValue);
  Serial.print(" | Motion: "); 
  Serial.println(motion);
  Serial.print(" | Gas: "); 
  Serial.print(gasValue);
  Serial.print(" | Distance: "); 
  Serial.print(distanceCM);
  Serial.println(" cm");
  Serial.println("Signal lightValue");
  Serial.println(lightValue);
  

  String ledStatus;
  if (lightValue < 2000 && motion == HIGH) { // Dark
    digitalWrite(ledPin, HIGH);
    ledStatus = "ON";
  Serial.println("Action: LED ON - Movement in the dark");
  } else { // Bright
      digitalWrite(ledPin, LOW);
      ledStatus = "OFF";
      Serial.println("Action: LED OFF ");
  }
  // If gas level is high (threshold 400), turn on the Red LED
  if (gasValue > 900) { 
    lcd.setCursor(0, 1);
    lcd.print("!!! GAS ALERT !!!");
    digitalWrite(gasLedPin, HIGH);
    Serial.println("!!! GAS DETECTED !!!");
  } else {
    digitalWrite(gasLedPin, LOW);
    Serial.println("Gas level safe.");
  }

  //Api work here
  if (WiFi.status() == WL_CONNECTED) {
     HTTPClient http;
     int authValue = (authStatus == "Authorized") ? 1 : 0;
     // https://api.thingspeak.com/update?api_key=3KRH587RCFEQSIBQ&field1=0
     String url = "https://api.thingspeak.com/update?api_key=" + apiKey + 
                 "&field1=" + String(lightValue) + 
                 "&field2=" + String(motion) +
                 "&field3=" + String(distanceCM) + 
                 "&field4=" + String(gasValue)+
                 "&field5=" + String(authValue);
                
     http.begin(url);
     int response = http.GET();
     Serial.print("ThingSpeak Response: ");
     Serial.println(response);
     http.end();

    // ---- Send to Firebase ----

    HTTPClient httpFirebase; //library we import 
    String firebaseData = "{" //all this data in this variable
    "\"lightValue\":" + String(lightValue) + ","
    "\"motionDetected\":" + String(motion) + ","
    "\"distance\":" + String(distanceCM) + ","
    "\"gasLevel\":" + String(gasValue) + ","
    "\"authStatus\":\"" + authStatus + "\","
    "\"ledStatus\":\"" + ledStatus + "\","
    "\"timestamp\": {\".sv\": \"timestamp\"}"
    "}";
    httpFirebase.begin(firebaseURL);
    httpFirebase.addHeader("Content-Type", "application/json");
    int firebaseResponse = httpFirebase.POST(firebaseData); 
    Serial.print("Firebase Response: ");
    Serial.println(firebaseResponse);
    httpFirebase.end();

    Serial.println("--- Cloud Data Synchronized ---");

   }
} }