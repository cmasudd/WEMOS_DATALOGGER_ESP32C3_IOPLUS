# Wemos Datalogger Shield con ESP32-C3 T-OI Plus

Ejemplo para usar un **Wemos D1 mini Datalogger Shield** (RTC DS1307 +
microSD) con la placa **LILYGO T-OI Plus ESP32-C3**.

Autor: Alejandro Rebolledo  
Correo: arebolledo@udd.cl

![LILYGO T-OI Plus ESP32-C3](TOI_Plus_600x600.webp)

![Wemos D1 mini Datalogger Shield](S11c6169bb90447dba9b5202619ee98504.webp)

## Cambios respecto de un Wemos D1 mini

El shield fue diseñado para el pinout de un Wemos D1 mini o D1 mini Pro. Al
montarlo sobre el T-OI Plus, las señales del shield llegan a GPIO diferentes
de los pines predeterminados del ESP32-C3. El programa debe asignar
explícitamente tanto I²C como SPI.

| Función | Pin impreso en el shield | GPIO del ESP32-C3 |
|---|---:|---:|
| RTC SCL | D1 | GPIO19 |
| RTC SDA | D2 | GPIO18 |
| SD SCLK | D5 | GPIO5 |
| SD MISO | D6 | GPIO6 |
| SD MOSI | D7 | GPIO7 |
| SD CS | D8 | **GPIO10** |

Los dos puntos principales son:

1. No se deben usar los pines I²C y SPI predeterminados del ESP32-C3. En este
   montaje las señales quedan cruzadas respecto del pinout original del Wemos,
   por lo que se llaman `Wire.begin(18, 19)` y
   `spiSD.begin(5, 6, 7, 10)`.
2. La selección de la tarjeta microSD (`CS`) corresponde al **GPIO10** del
   ESP32-C3.

> `Wire.begin()` recibe primero SDA y luego SCL, aunque en muchas tablas y
> esquemas se presente SCL antes que SDA.

## Qué hace el ejemplo

- Inicializa el DS1307 en GPIO18/GPIO19.
- Inicializa la microSD por SPI en GPIO5/GPIO6/GPIO7 y CS GPIO10.
- Si el RTC está detenido, lo ajusta una vez con la fecha y hora de compilación.
- Crea automáticamente un archivo nuevo para cada día, por ejemplo
  `/2026-06-30.csv`.
- Escribe el encabezado solamente al crear el archivo.
- Agrega una fila cada 3 segundos mediante `FILE_APPEND`, sin borrar registros
  anteriores.
- Mide el voltaje de la batería mediante el ADC del GPIO2.
- Guarda el voltaje de la batería, la fecha y la hora:

```csv
voltaje_bateria_v,fecha,hora
4.12,2026-06-30,14:25:10
4.11,2026-06-30,14:25:13
```

La lectura utiliza GPIO2, ADC de 12 bits, atenuación máxima (`ADC_ATTEN_DB_12`)
y calibración nominal de 1100 mV. En versiones anteriores del core esta
atenuación se denominaba `ADC_ATTEN_DB_11`; ambas constantes representan el
mismo comportamiento en el ESP32-C3. El resultado se multiplica por dos para
compensar el divisor resistivo de la placa. Ese factor debe ajustarse si se
utiliza una placa o un divisor diferente.

### Referencia de la medición de batería

La implementación fue adaptada del código **Proyecto HIRI usando BLE,
versión 0.02**, desarrollado por Alejandro Rebolledo D. En ese proyecto la
batería se mide mediante el ADC del GPIO2 con esta conversión:

```cpp
esp_adc_cal_characterize(
    ADC_UNIT_1,
    ADC_ATTEN_DB_12,
    ADC_WIDTH_BIT_12,
    1100,
    &adcCaracteristicas);

uint32_t milivoltios = esp_adc_cal_raw_to_voltage(
    analogRead(2),
    &adcCaracteristicas);

float voltajeBateria = (milivoltios * 2.0f) / 1000.0f;
```

El código HIRI original utilizaba `ADC_ATTEN_DB_11`. En el core ESP32 actual
esa constante está obsoleta y se reemplazó por `ADC_ATTEN_DB_12`, que conserva
el mismo comportamiento para esta placa. El factor `2.0` corresponde al
divisor resistivo empleado para medir la batería.

## Requisitos

- LILYGO T-OI Plus con ESP32-C3.
- Wemos D1 mini Datalogger Shield con RTC DS1307.
- Tarjeta microSD formateada en FAT16 o FAT32.
- Pila para mantener la hora del RTC cuando la placa está apagada.
- Arduino IDE con el paquete de placas ESP32.
- Biblioteca `RTClib` de Adafruit. Las bibliotecas `Wire`, `SPI`, `FS` y `SD`
  forman parte del core de ESP32.

## Uso

1. Monte el shield respetando la orientación y confirme visualmente las
   conexiones de alimentación antes de energizarlo.
2. Inserte la pila del RTC y una tarjeta microSD.
3. Abra `WEMOS_DATALOGGER_ESP32C3_IOPLUS.ino` en Arduino IDE.
4. Seleccione una placa ESP32-C3 compatible y compile/cargue el programa.
5. Abra el monitor serie a `115200` baudios.
6. Compruebe que aparezcan los mensajes `RTC DS1307 inicializado`,
   `Tarjeta microSD inicializada` y `Datalogger listo`.

Para cambiar el período de muestreo, modifique
`INTERVALO_REGISTRO_MS`. Para registrar sensores, agregue sus columnas a
`CSV_HEADER` y sus valores al formato construido en `guardarRegistro()`.

## Ejemplo simplificado

La carpeta [`EJEMPLO_SIMPLE`](EJEMPLO_SIMPLE/) contiene una segunda versión
con un flujo más directo y menos funciones. Conserva los mismos pines, el
archivo CSV diario, el modo append, el voltaje de batería y la fecha/hora,
pero utiliza un `delay(3000)` para que sea más fácil de estudiar.

Abra `EJEMPLO_SIMPLE/EJEMPLO_SIMPLE.ino` como un sketch independiente en
Arduino IDE. No copie ambos archivos `.ino` dentro de la misma carpeta porque
cada ejemplo contiene sus propias funciones `setup()` y `loop()`.

## Ajuste de fecha y hora

Cuando el DS1307 está detenido, el ejemplo usa automáticamente la fecha y hora
de compilación:

```cpp
rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
```

Este valor puede tener algunos segundos de diferencia debido al tiempo de
compilación y carga. Después del primer ajuste, la pila del RTC debe conservar
la hora con la placa apagada. Si la hora vuelve a perderse, revise o cambie la
pila.

## Descargo de responsabilidad

Este proyecto se entrega con fines educativos y experimentales, tal como está,
sin garantías expresas ni implícitas. El autor no garantiza que el código sea
adecuado para una aplicación específica ni que funcione sin errores en todas
las combinaciones de placas, shields, tarjetas o bibliotecas.

Antes de energizar el circuito, el usuario debe comprobar el pinout, la
orientación del shield y los niveles de alimentación. El autor no se hace
responsable por pérdida de datos, daños a componentes, fallas de funcionamiento
ni daños directos o indirectos derivados del montaje, modificación o uso de
este material. No se recomienda utilizar este ejemplo, sin validaciones y
protecciones adicionales, en sistemas críticos, médicos, de seguridad o de
control industrial.

## Licencia

El código y la documentación original de este proyecto están disponibles bajo
la licencia
[Creative Commons Atribución 4.0 Internacional (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/deed.es).
Se permite compartir y adaptar el material, incluso con fines comerciales,
siempre que se reconozca adecuadamente la autoría, se incluya un enlace a la
licencia y se indiquen los cambios realizados.

Copyright © 2026 Alejandro Rebolledo, `arebolledo@udd.cl`.

Consulte el archivo [`LICENSE`](LICENSE) para conocer los términos aplicables.
Las fotografías, marcas, logotipos, bibliotecas y demás materiales de terceros
no quedan relicenciados por este proyecto y conservan las licencias y derechos
de sus respectivos titulares.
