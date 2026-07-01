/*
  EJEMPLO SIMPLE: WEMOS DATALOGGER + ESP32-C3 T-OI PLUS

  Guarda cada 3 segundos:
    voltaje_bateria_v,fecha,hora

  Crea un archivo CSV distinto cada día: /YYYY-MM-DD.csv

  Pines adaptados desde el shield Wemos D1 mini:
    RTC: SDA = GPIO18, SCL = GPIO19
    SD:  SCLK = GPIO5, MISO = GPIO6, MOSI = GPIO7, CS = GPIO10

  Autor: Alejandro Rebolledo
  Correo: arebolledo@udd.cl
*/

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include "esp_adc_cal.h"

RTC_DS1307 rtc;
SPIClass spiSD(SPI);
esp_adc_cal_characteristics_t adcCaracteristicas;

void setup() {
  Serial.begin(115200);

  // El shield requiere estos pines I2C en el ESP32-C3.
  Wire.begin(18, 19);

  if (!rtc.begin()) {
    Serial.println("No se encontro el RTC.");
    while (true) {
      delay(1000);
    }
  }

  // Ajusta el RTC solamente si esta detenido.
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  // Batería: GPIO2, ADC de 12 bits y atenuación máxima.
  esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_WIDTH_BIT_12,
                           1100, &adcCaracteristicas);

  // SCLK, MISO, MOSI y CS del shield.
  spiSD.begin(5, 6, 7, 10);

  if (!SD.begin(10, spiSD)) {
    Serial.println("No se pudo iniciar la tarjeta SD.");
    while (true) {
      delay(1000);
    }
  }

  Serial.println("Datalogger listo.");
}

void loop() {
  DateTime ahora = rtc.now();

  // Nombre del archivo correspondiente al día actual.
  char nombreArchivo[16];
  snprintf(nombreArchivo, sizeof(nombreArchivo), "/%04u-%02u-%02u.csv",
           ahora.year(), ahora.month(), ahora.day());

  // Si el archivo no existe, lo crea y agrega el encabezado.
  if (!SD.exists(nombreArchivo)) {
    File archivo = SD.open(nombreArchivo, FILE_WRITE);
    if (archivo) {
      archivo.println("voltaje_bateria_v,fecha,hora");
      archivo.close();
    }
  }

  // Abre el archivo sin borrar los datos anteriores.
  File archivo = SD.open(nombreArchivo, FILE_APPEND);

  if (archivo) {
    uint32_t lecturaRaw = analogRead(2);
    uint32_t milivoltios = esp_adc_cal_raw_to_voltage(
        lecturaRaw, &adcCaracteristicas);

    // El factor 2 compensa el divisor resistivo de la placa.
    float voltajeBateria = (milivoltios * 2.0f) / 1000.0f;

    archivo.printf("%.2f,%04u-%02u-%02u,%02u:%02u:%02u\n",
                   voltajeBateria,
                   ahora.year(), ahora.month(), ahora.day(),
                   ahora.hour(), ahora.minute(), ahora.second());
    archivo.close();

    Serial.printf("Bateria: %.2f V. Registro guardado en %s\n",
                  voltajeBateria, nombreArchivo);
  } else {
    Serial.println("No se pudo abrir el archivo.");
  }

  delay(3000);
}
