/*
 * ============================================================
 * BIODIGESTOR PORTUARIO
 * ============================================================
 */

#include "DHT.h"

// ── Pines ──────────────────────────────────────
#define PIN_TEMP_DATA  2
#define PIN_GAS        A0
#define PIN_PH         A1
#define PIN_TRIG       9
#define PIN_ECHO       10
#define PIN_LED_OK     5
#define PIN_LED_ALERT  6
#define PIN_BUZZER     8

#define DHTTYPE DHT11
DHT dht(PIN_TEMP_DATA, DHTTYPE);

// ── Rangos óptimos ─────────────────────────────
#define TEMP_MIN    12.0
#define TEMP_MAX    55.0

#define PH_MIN       6.5
#define PH_MAX       7.5

#define NIVEL_MIN   30.0
#define NIVEL_MAX   80.0

#define GAS_MIN      0.0
#define GAS_MAX     60.0 // Límite de alerta para el gas (%)

#define ALTURA_TANQUE 100.0

unsigned long tAnterior = 0;
const long INTERVALO = 2000;

// ───────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  dht.begin();
  
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_OK, OUTPUT);
  pinMode(PIN_LED_ALERT, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  // Test inicial de LEDs
  digitalWrite(PIN_LED_OK, HIGH);
  delay(400);
  digitalWrite(PIN_LED_OK, LOW);
}

// ───────────────────────────────────────────────
void loop() {
  unsigned long ahora = millis();
  
  if (ahora - tAnterior >= INTERVALO) {
    tAnterior = ahora;

    float temp  = leerTemperatura();
    float ph    = leerPH();
    float nivel = leerNivel();
    float gas   = leerGas();
    
    bool alerta = fueraDeRango(temp, ph, nivel, gas);

    // Actuadores
    digitalWrite(PIN_LED_OK, !alerta);
    digitalWrite(PIN_LED_ALERT, alerta);
    
    if (alerta) {
      tone(PIN_BUZZER, 1000, 150);
    }

    // Armado del JSON para enviar por puerto serial
    Serial.print("{\"temp\":");
    Serial.print(temp, 1);
    Serial.print(",\"ph\":");
    Serial.print(ph, 2);
    Serial.print(",\"nivel\":");
    Serial.print(nivel, 0);
    Serial.print(",\"gas\":");
    Serial.print(gas, 2);
    Serial.print(",\"alerta\":");
    Serial.print(alerta ? "true" : "false");
    Serial.println("}");
  }
}

// ───────────────────────────────────────────────
float leerTemperatura() {
  float t = dht.readTemperature();
  if (isnan(t)) {
    return 35.0; // Valor seguro por defecto si hay error de lectura
  }
  return t;
}

// ───────────────────────────────────────────────
float leerPH() {
  int raw = analogRead(PIN_PH);
  float v = raw * (5.0 / 1023.0);
  // Fórmula genérica, requiere calibración física
  float ph = 7.0 + ((2.5 - v) / 0.18);
  return constrain(ph, 0.0, 14.0);
}

// ───────────────────────────────────────────────
float leerNivel() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long dur = pulseIn(PIN_ECHO, HIGH, 30000);
  if (dur == 0) {
    return 50.0; // Valor seguro si no detecta rebote
  }

  float dist = (dur * 0.0343) / 2.0;
  float lvl = ((ALTURA_TANQUE - dist) / ALTURA_TANQUE) * 100.0;
  return constrain(lvl, 0.0, 100.0);
}

// ───────────────────────────────────────────────
float leerGas() {
  int raw = analogRead(PIN_GAS);
  // Mapeo simple a porcentaje (0 a 100%)
  float gasPorcentaje = (raw / 1023.0) * 100.0;
  return constrain(gasPorcentaje, 0.0, 100.0);
}

// ───────────────────────────────────────────────
bool fueraDeRango(float t, float ph, float n, float g) {
  return (
    t < TEMP_MIN || t > TEMP_MAX ||
    ph < PH_MIN || ph > PH_MAX ||
    n < NIVEL_MIN || n > NIVEL_MAX ||
    g < GAS_MIN || g > GAS_MAX
  );
}