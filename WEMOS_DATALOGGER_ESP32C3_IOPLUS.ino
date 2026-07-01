/*
  WEMOS DATALOGGER SHIELD + LILYGO T-OI PLUS (ESP32-C3)
  =====================================================

  Ejemplo de registro diario en una tarjeta microSD usando la hora de un
  RTC DS1307. Cada registro se agrega (append) a un archivo CSV cuyo nombre
  corresponde a la fecha: /YYYY-MM-DD.csv.

  IMPORTANTE SOBRE LOS PINES
  --------------------------
  El shield fue diseñado para la distribución de pines del Wemos D1 mini.
  Al conectarlo al T-OI Plus, las señales no coinciden con los pines
  predeterminados del ESP32-C3. Por eso Wire y SPI deben inicializarse
  explícitamente con los siguientes GPIO:

    Shield D1 / SCL       -> GPIO19
    Shield D2 / SDA       -> GPIO18
    Shield D5 / SD clock  -> GPIO5
    Shield D6 / SD MISO   -> GPIO6
    Shield D7 / SD MOSI   -> GPIO7
    Shield D8 / SD CS     -> GPIO10

  Formato de cada fila:
    voltaje_bateria_v,fecha,hora
    4.12,2026-06-30,14:25:10

  La batería se mide en GPIO2 mediante el divisor de voltaje de la placa.

  Autor: Alejandro Rebolledo
  Correo: arebolledo@udd.cl
*/

#include <FS.h>
#include <RTClib.h>
#include <SD.h>
#include <SPI.h>
#include <Wire.h>
#include "esp_adc_cal.h"

// I2C: el orden de Wire.begin es SDA, SCL.
constexpr uint8_t I2C_SDA_PIN = 18;
constexpr uint8_t I2C_SCL_PIN = 19;

// SPI de la tarjeta microSD.
constexpr uint8_t SD_SCLK_PIN = 5;
constexpr uint8_t SD_MISO_PIN = 6;
constexpr uint8_t SD_MOSI_PIN = 7;
constexpr uint8_t SD_CS_PIN = 10;
constexpr uint8_t BAT_ADC_PIN = 2;

constexpr uint32_t SERIAL_BAUD_RATE = 115200;
constexpr uint32_t INTERVALO_REGISTRO_MS = 3000;
constexpr char CSV_HEADER[] = "voltaje_bateria_v,fecha,hora\n";

RTC_DS1307 rtc;
SPIClass spiSD(SPI);
esp_adc_cal_characteristics_t adcCaracteristicas;

bool rtcDisponible = false;
bool sdDisponible = false;
uint32_t ultimoRegistroMs = 0;

bool inicializarRTC();
bool inicializarSD();
bool asegurarArchivoDiario(const char *ruta);
bool guardarRegistro(const DateTime &fechaHora);
void construirRutaDiaria(const DateTime &fechaHora, char *ruta, size_t capacidad);
float leerVoltajeBateria();

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  delay(200);

  Serial.println();
  Serial.println("Datalogger ESP32-C3: inicio");

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  rtcDisponible = inicializarRTC();

  esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_WIDTH_BIT_12,
                           1100, &adcCaracteristicas);

  spiSD.begin(SD_SCLK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  sdDisponible = inicializarSD();

  if (rtcDisponible && sdDisponible) {
    // Permite crear el primer registro inmediatamente.
    ultimoRegistroMs = millis() - INTERVALO_REGISTRO_MS;
    Serial.println("Datalogger listo.");
  } else {
    Serial.println("Datalogger incompleto; revise los mensajes anteriores.");
  }
}

void loop() {
  if (!rtcDisponible || !sdDisponible) {
    delay(100);
    return;
  }

  const uint32_t ahoraMs = millis();
  if (ahoraMs - ultimoRegistroMs < INTERVALO_REGISTRO_MS) {
    return;
  }
  ultimoRegistroMs = ahoraMs;

  const DateTime ahora = rtc.now();
  if (!guardarRegistro(ahora)) {
    Serial.println("Error: no se pudo guardar el registro.");
  }
}

bool inicializarRTC() {
  if (!rtc.begin()) {
    Serial.println("Error: no se encontro el RTC DS1307.");
    return false;
  }

  if (!rtc.isrunning()) {
    Serial.println("Aviso: el RTC estaba detenido; se ajustara con la fecha de compilacion.");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  Serial.println("RTC DS1307 inicializado.");
  return true;
}

bool inicializarSD() {
  if (!SD.begin(SD_CS_PIN, spiSD)) {
    Serial.println("Error: no se pudo inicializar la tarjeta microSD.");
    return false;
  }

  Serial.println("Tarjeta microSD inicializada.");
  return true;
}

void construirRutaDiaria(const DateTime &fechaHora, char *ruta, size_t capacidad) {
  snprintf(ruta, capacidad, "/%04u-%02u-%02u.csv",
           fechaHora.year(), fechaHora.month(), fechaHora.day());
}

bool asegurarArchivoDiario(const char *ruta) {
  if (SD.exists(ruta)) {
    return true;
  }

  File archivo = SD.open(ruta, FILE_WRITE);
  if (!archivo) {
    Serial.printf("Error: no se pudo crear %s\n", ruta);
    return false;
  }

  const bool encabezadoGuardado = archivo.print(CSV_HEADER);
  archivo.close();

  if (!encabezadoGuardado) {
    Serial.printf("Error: no se pudo escribir el encabezado en %s\n", ruta);
  }
  return encabezadoGuardado;
}

bool guardarRegistro(const DateTime &fechaHora) {
  char ruta[16];
  construirRutaDiaria(fechaHora, ruta, sizeof(ruta));

  if (!asegurarArchivoDiario(ruta)) {
    return false;
  }

  char fila[48];
  const float voltajeBateria = leerVoltajeBateria();
  snprintf(fila, sizeof(fila), "%.2f,%04u-%02u-%02u,%02u:%02u:%02u\n",
           voltajeBateria,
           fechaHora.year(), fechaHora.month(), fechaHora.day(),
           fechaHora.hour(), fechaHora.minute(), fechaHora.second());

  File archivo = SD.open(ruta, FILE_APPEND);
  if (!archivo) {
    Serial.printf("Error: no se pudo abrir %s para agregar datos.\n", ruta);
    return false;
  }

  const bool registroGuardado = archivo.print(fila);
  archivo.close();

  if (registroGuardado) {
    Serial.printf("%s: %s", ruta, fila);
  }
  return registroGuardado;
}

float leerVoltajeBateria() {
  const uint32_t lecturaRaw = analogRead(BAT_ADC_PIN);
  const uint32_t milivoltiosADC =
      esp_adc_cal_raw_to_voltage(lecturaRaw, &adcCaracteristicas);

  // El divisor resistivo reduce a la mitad el voltaje que llega al ADC.
  return (milivoltiosADC * 2.0f) / 1000.0f;
}
