#include <Arduino.h>
#include <Wire.h>

/*
  Ocarina mando - ESP8266 + MPR121 (sin libreria, solo Wire)
  Envia por serie a 9600 baud lineas con el formato:
      101111100011,1.00
  = 12 bits (electrodos 0..11 = q w e r 2 y u i o 7 c n) + coma + 1.00 fijo
*/

#define DEBUG_RAW 0   // 1 = muestra valores para calibrar (el sitio NO funciona asi)

const int NUM_HOLES = 12;
const int SDA_PIN = 4;             // D2
const int SCL_PIN = 5;             // D1
uint8_t MPR_ADDR = 0x5A;           // si no responde se prueba 0x5B

// ---------- CALIBRACION ----------
const uint8_t TOUCH_THRESHOLD   = 12;    // mas bajo = mas sensible
const uint8_t RELEASE_THRESHOLD = 6;     // menor que el de toque
// --------------------------------

void mprWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPR_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

bool mprPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

uint16_t mprRead16(uint8_t reg) {
  Wire.beginTransmission(MPR_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPR_ADDR, (uint8_t)2);
  uint16_t lo = Wire.available() ? Wire.read() : 0;
  uint16_t hi = Wire.available() ? Wire.read() : 0;
  return (hi << 8) | lo;
}

uint8_t mprRead8(uint8_t reg) {
  Wire.beginTransmission(MPR_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPR_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

void mprInit() {
  mprWrite(0x80, 0x63);          // soft reset
  delay(1);
  mprWrite(0x5E, 0x00);          // modo parada para configurar

  // Umbrales de toque/suelta para los 12 electrodos
  for (uint8_t i = 0; i < 12; i++) {
    mprWrite(0x41 + 2 * i, TOUCH_THRESHOLD);
    mprWrite(0x42 + 2 * i, RELEASE_THRESHOLD);
  }

  // Filtros de linea base (valores tipicos de Adafruit)
  mprWrite(0x2B, 0x01); mprWrite(0x2C, 0x01);
  mprWrite(0x2D, 0x0E); mprWrite(0x2E, 0x00);
  mprWrite(0x2F, 0x01); mprWrite(0x30, 0x05);
  mprWrite(0x31, 0x01); mprWrite(0x32, 0x00);
  mprWrite(0x33, 0x00); mprWrite(0x34, 0x00); mprWrite(0x35, 0x00);

  mprWrite(0x5B, 0x00);          // debounce
  mprWrite(0x5C, 0x10);          // config1: corriente de carga
  mprWrite(0x5D, 0x20);          // config2

  // Autoconfiguracion
  mprWrite(0x7B, 0x0B);
  mprWrite(0x7D, 200);
  mprWrite(0x7E, 130);
  mprWrite(0x7F, 180);

  mprWrite(0x5E, 0x8F);          // activa 12 electrodos
}

void setup() {
  Serial.begin(9600);   // igual que baudRate en el sitio
  Wire.begin(SDA_PIN, SCL_PIN);

  while (true) {
    if (mprPresent(0x5A)) { MPR_ADDR = 0x5A; break; }
    if (mprPresent(0x5B)) { MPR_ADDR = 0x5B; break; }
    Serial.println("MPR121 no encontrado: revisa SDA/SCL/VCC/GND");
    delay(1000);
  }

  mprInit();
}

void loop() {
  uint16_t t = mprRead16(0x00) & 0x0FFF;   // bit i = electrodo i tocado

#if DEBUG_RAW
  Serial.print("filtrado: ");
  for (int i = 0; i < NUM_HOLES; i++) { Serial.print(mprRead16(0x04 + 2 * i)); Serial.print(' '); }
  Serial.print("| base: ");
  for (int i = 0; i < NUM_HOLES; i++) { Serial.print((uint16_t)mprRead8(0x1E + i) << 2); Serial.print(' '); }
  Serial.print("| tocados: ");
  for (int i = 0; i < NUM_HOLES; i++) Serial.print((t & (1 << i)) ? '1' : '0');
  Serial.println();
  delay(100);
#else
  for (int i = 0; i < NUM_HOLES; i++) Serial.print((t & (1 << i)) ? '1' : '0');
  Serial.println(",1.00");
  delay(20);
#endif
}