#define BLYNK_TEMPLATE_ID "********"
#define BLYNK_TEMPLATE_NAME "********"
#define BLYNK_AUTH_TOKEN "*****************"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

char ssid[] = "******";
char pass[] = "*********";

int relayPin = D3;
int ledPin = D4;

int mgnSpinacOtevreno = D5;
int mgnSpinacZavreno = D6;

bool isButtonActive = true;
BlynkTimer timer;

int lastOtevreno = -1;
int lastZavreno = -1;
bool lastPohybu = false;
bool lastChyba = false;
unsigned long pohybStartCas = 0;

bool planovaneZavreni = false;
unsigned long zacatekZavreni = 0;
const unsigned long DOBA_ZAVRENI_MS = 10000; // 10 sekund

BLYNK_WRITE(V4) {
  if (!isButtonActive) return;

  int value = param.asInt();
  if (value == 1) {
    isButtonActive = false;
    Blynk.virtualWrite(V1, 1);

    digitalWrite(relayPin, LOW);
    digitalWrite(ledPin, LOW);
    Blynk.virtualWrite(V2, 1);

    delay(1000);

    digitalWrite(relayPin, HIGH);
    digitalWrite(ledPin, HIGH);
    Blynk.virtualWrite(V2, 0);

    timer.setTimeout(3000L, []() {
      isButtonActive = true;
      Blynk.virtualWrite(V1, 0);
    });
  }
}

BLYNK_WRITE(V8) {
  int value = param.asInt();
  if (value == 1 && !planovaneZavreni) {
    // Otevři vrata - sepni relé
    digitalWrite(relayPin, LOW);
    digitalWrite(ledPin, LOW);
    Blynk.virtualWrite(V2, 1);

    // Pulz relé 1 sekunda
    timer.setTimeout(1000L, []() {
      digitalWrite(relayPin, HIGH);
      digitalWrite(ledPin, HIGH);
      Blynk.virtualWrite(V2, 0);
    });

    planovaneZavreni = false; // Ještě není naplánováno zavření
  }
}

void setup() {
  pinMode(relayPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(mgnSpinacOtevreno, INPUT_PULLUP);
  pinMode(mgnSpinacZavreno, INPUT_PULLUP);

  digitalWrite(relayPin, HIGH);
  digitalWrite(ledPin, HIGH);

  Serial.begin(115200);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lastOtevreno = digitalRead(mgnSpinacOtevreno);
  lastZavreno = digitalRead(mgnSpinacZavreno);
  lastPohybu = (lastOtevreno == HIGH && lastZavreno == HIGH);

  Blynk.virtualWrite(V3, (lastOtevreno == LOW) ? 1 : 0);
  Blynk.virtualWrite(V5, (lastZavreno == LOW) ? 1 : 0);
  Blynk.virtualWrite(V6, lastPohybu ? 1 : 0);
  Blynk.virtualWrite(V7, 0);
}

void loop() {
  Blynk.run();
  timer.run();

  int currentOtevreno = digitalRead(mgnSpinacOtevreno);
  int currentZavreno = digitalRead(mgnSpinacZavreno);
  bool currentPohybu = (currentOtevreno == HIGH && currentZavreno == HIGH);

  if (currentPohybu != lastPohybu) {
    Blynk.virtualWrite(V6, currentPohybu ? 1 : 0);
    lastPohybu = currentPohybu;
    pohybStartCas = millis();

    if (!currentPohybu && lastChyba) {
      Blynk.virtualWrite(V7, 0); // Zhasni chybu
      lastChyba = false;
    }
  }

  if (currentPohybu && !lastChyba) {
    if (millis() - pohybStartCas >= 60000) {
      Blynk.virtualWrite(V7, 1);  // Zapni chybu
      Blynk.virtualWrite(V6, 0);  // Zhasni pohyb
      Blynk.logEvent("chyba");
      lastChyba = true;
    }
  }

  if (currentOtevreno != lastOtevreno) {
    Blynk.virtualWrite(V3, (currentOtevreno == LOW) ? 1 : 0);
    lastOtevreno = currentOtevreno;

    if (currentOtevreno == LOW && !planovaneZavreni) {
      planovaneZavreni = true;
      zacatekZavreni = millis();
    } else if (currentOtevreno == HIGH && planovaneZavreni) {
      planovaneZavreni = false;
    }
  }

  if (currentZavreno != lastZavreno) {
    Blynk.virtualWrite(V5, (currentZavreno == LOW) ? 1 : 0);
    lastZavreno = currentZavreno;

    if (currentZavreno == LOW && planovaneZavreni) {
      planovaneZavreni = false;
    }
  }

  if (planovaneZavreni) {
    if (millis() - zacatekZavreni >= DOBA_ZAVRENI_MS) {
      digitalWrite(relayPin, LOW);
      digitalWrite(ledPin, LOW);
      Blynk.virtualWrite(V2, 1);

      timer.setTimeout(1000L, []() {
        digitalWrite(relayPin, HIGH);
        digitalWrite(ledPin, HIGH);
        Blynk.virtualWrite(V2, 0);
      });

      planovaneZavreni = false;
    }
  }
}

