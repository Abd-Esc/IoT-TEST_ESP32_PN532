#include <SPI.h>
#include <Adafruit_PN532.h>

/*
  Proyecto: Control de acceso para gimnasio
  Fase: Prueba básica de compatibilidad ESP32-S + PN532 + Relay
  Modo de comunicación PN532: SPI

  Objetivo:
  - Detectar una tarjeta NFC con el PN532.
  - Mostrar el UID en el monitor serial.
  - Activar el Relay 1 durante 3 segundos.

  Pines sugeridos para PN532 en SPI:
  SCK  -> GPIO 18
  MISO -> GPIO 19
  MOSI -> GPIO 23
  SS   -> GPIO 27

  Pines sugeridos para Relay:
  IN1  -> GPIO 26

  Importante:
  - Configurar el PN532 en modo SPI usando sus switches DIP.
  - Conectar GND del ESP32 con GND del PN532.
  - Conectar GND del ESP32 con GND del módulo Relay.
  - El ESP32 no debe alimentar directamente la cerradura eléctrica.
  - La cerradura debe tener fuente externa según su voltaje.
*/

// ===============================
// Pines PN532 - SPI
// ===============================
#define PN532_SCK   18
#define PN532_MISO  19
#define PN532_MOSI  23
#define PN532_SS    27

// ===============================
// Pin Relay
// ===============================
#define RELAY_1_PIN 26

/*
  Muchos módulos relay para Arduino/ESP32 son activo en LOW:
  LOW  = relay encendido
  HIGH = relay apagado

  Si tu relay funciona al revés, cambia:
  RELAY_ACTIVE_LEVEL LOW
  por:
  RELAY_ACTIVE_LEVEL HIGH
*/
// #define RELAY_ACTIVE_LEVEL   LOW
// #define RELAY_INACTIVE_LEVEL HIGH
#define RELAY_ACTIVE_LEVEL   HIGH
#define RELAY_INACTIVE_LEVEL LOW

// Tiempo de apertura de la cerradura
#define LOCK_OPEN_TIME_MS 3000

// Tiempo de espera para evitar múltiples lecturas muy seguidas
#define CARD_COOLDOWN_MS 1500

Adafruit_PN532 nfc(PN532_SCK, PN532_MISO, PN532_MOSI, PN532_SS);

String convertirUidAHex(uint8_t *uid, uint8_t uidLength) {
  String uidHex = "";

  for (uint8_t i = 0; i < uidLength; i++) {
    if (uid[i] < 0x10) {
      uidHex += "0";
    }

    uidHex += String(uid[i], HEX);

    if (i < uidLength - 1) {
      uidHex += ":";
    }
  }

  uidHex.toUpperCase();
  return uidHex;
}

void activarCerraduraPorTresSegundos() {
  Serial.println("Activando Relay 1...");
  Serial.println("Cerradura abierta por 3 segundos.");

  digitalWrite(RELAY_1_PIN, RELAY_ACTIVE_LEVEL);
  delay(LOCK_OPEN_TIME_MS);

  digitalWrite(RELAY_1_PIN, RELAY_INACTIVE_LEVEL);

  Serial.println("Relay 1 desactivado.");
  Serial.println("Cerradura cerrada.");
}

void configurarRelay() {
  /*
    Se escribe primero el estado inactivo antes de configurar como salida.
    Esto ayuda a evitar activaciones breves no deseadas al iniciar.
  */
  digitalWrite(RELAY_1_PIN, RELAY_INACTIVE_LEVEL);
  pinMode(RELAY_1_PIN, OUTPUT);

  Serial.println("Relay configurado correctamente.");
}

void configurarPN532() {
  nfc.begin();

  uint32_t versiondata = nfc.getFirmwareVersion();

  if (!versiondata) {
    Serial.println("ERROR: No se detecta el PN532.");
    Serial.println("Revisar:");
    Serial.println("1. Alimentacion VCC y GND.");
    Serial.println("2. Pines SCK, MISO, MOSI y SS.");
    Serial.println("3. Switches DIP en modo SPI.");
    Serial.println("4. Que el modulo PN532 no este en I2C o HSU.");

    while (true) {
      delay(1000);
    }
  }

  Serial.print("PN532 detectado. Chip: 0x");
  Serial.println((versiondata >> 24) & 0xFF, HEX);

  Serial.print("Firmware version: ");
  Serial.print((versiondata >> 16) & 0xFF, DEC);
  Serial.print(".");
  Serial.println((versiondata >> 8) & 0xFF, DEC);

  nfc.SAMConfig();

  Serial.println("PN532 configurado correctamente.");
}

void setup() {
  Serial.begin(115200);
  //Serial.begin(9600);
  delay(1000);

  Serial.println();
  Serial.println("================================================");
  Serial.println(" Prueba ESP32-S + PN532 + 2 Relay Module");
  Serial.println(" Control de acceso para gimnasio");
  Serial.println("================================================");

  configurarRelay();
  configurarPN532();

  Serial.println("Sistema listo.");
  Serial.println("Acerque una tarjeta o llavero NFC...");
}

void loop() {
  uint8_t uid[7];
  uint8_t uidLength;

  bool tarjetaDetectada = nfc.readPassiveTargetID(
    PN532_MIFARE_ISO14443A,
    uid,
    &uidLength,
    1000
  );

  if (tarjetaDetectada) {
    String uidHex = convertirUidAHex(uid, uidLength);

    Serial.println("--------------------------------------");
    Serial.println("Tarjeta detectada");
    Serial.print("UID: ");
    Serial.println(uidHex);
    Serial.print("Longitud UID: ");
    Serial.print(uidLength);
    Serial.println(" bytes");

    activarCerraduraPorTresSegundos();

    Serial.println("--------------------------------------");
    Serial.println("Esperando nueva lectura...");
    delay(CARD_COOLDOWN_MS);
  }
}
