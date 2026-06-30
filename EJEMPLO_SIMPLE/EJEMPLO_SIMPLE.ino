/*
  EJEMPLO SIMPLE: WEMOS DATALOGGER + ESP32-C3 T-OI PLUS

  Guarda cada 3 segundos:
    counter,fecha,hora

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

RTC_DS1307 rtc;
SPIClass spiSD(SPI);

unsigned long counter = 0;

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
      archivo.println("counter,fecha,hora");
      archivo.close();
    }
  }

  // Abre el archivo sin borrar los datos anteriores.
  File archivo = SD.open(nombreArchivo, FILE_APPEND);

  if (archivo) {
    counter++;

    archivo.printf("%lu,%04u-%02u-%02u,%02u:%02u:%02u\n",
                   counter,
                   ahora.year(), ahora.month(), ahora.day(),
                   ahora.hour(), ahora.minute(), ahora.second());
    archivo.close();

    Serial.printf("Registro %lu guardado en %s\n", counter, nombreArchivo);
  } else {
    Serial.println("No se pudo abrir el archivo.");
  }

  delay(3000);
}
