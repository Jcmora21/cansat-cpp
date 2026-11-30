#include <Arduino.h>
#include <HUSKYLENS.h>

constexpr uint8_t HUSKYLENS_RX_PIN = 4;
constexpr uint8_t HUSKYLENS_TX_PIN = 5;
constexpr uint32_t HUSKYLENS_BAUD_RATE = 9600;
constexpr uint32_t HUSKYLENS_TIMEOUT_MS = 500;
constexpr uint32_t HUSKYLENS_RETRY_INTERVAL_MS = 2000;
constexpr uint32_t HUSKYLENS_REQUEST_INTERVAL_MS = 500;

HUSKYLENS huskylens;
bool huskyReady = false;
uint32_t nextInitializationAttempt = 0;
uint32_t nextRequestTime = 0;

bool initializeHuskyLens() {
  Serial.println("[HuskyLens] A tentar estabelecer comunicacao UART...");
  if (!huskylens.begin(Serial0)) {
    Serial.println(
        "[ERRO] Sem resposta ao handshake. Confirma UART 9600, TX/RX cruzados e GND.");
    return false;
  }

  Serial.println("[OK] Handshake recebido.");
  if (!huskylens.writeAlgorithm(ALGORITHM_OBJECT_CLASSIFICATION)) {
    Serial.println(
        "[ERRO] Comunicacao estabelecida, mas Object Classification nao confirmou.");
    return false;
  }

  Serial.println("[OK] Object Classification selecionado.");
  return true;
}

void printResult(const HUSKYLENSResult &result, int index) {
  Serial.printf(
      "[DETECAO %d] comando=0x%02X id=%d x=%d y=%d largura=%d altura=%d\n",
      index, result.command, result.ID, result.xCenter, result.yCenter,
      result.width, result.height);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== Teste autonomo HuskyLens / ESP32-C6 ===");
  Serial.println("USB Serial: 115200 baud");
  Serial.println("HuskyLens TX -> ESP32-C6 GPIO4 (RX)");
  Serial.println("HuskyLens RX -> ESP32-C6 GPIO5 (TX)");
  Serial.println("GND comum; UART da HuskyLens: 9600 baud");
  Serial.println("Algoritmo: Object Classification");

  Serial0.begin(HUSKYLENS_BAUD_RATE, SERIAL_8N1, HUSKYLENS_RX_PIN,
                HUSKYLENS_TX_PIN);
  huskylens.setTimeOutDuration(HUSKYLENS_TIMEOUT_MS);
  huskyReady = initializeHuskyLens();
  nextInitializationAttempt = millis() + HUSKYLENS_RETRY_INTERVAL_MS;
  nextRequestTime = millis();
}

void loop() {
  const uint32_t now = millis();
  if (!huskyReady) {
    if (static_cast<int32_t>(now - nextInitializationAttempt) >= 0) {
      huskyReady = initializeHuskyLens();
      nextInitializationAttempt = millis() + HUSKYLENS_RETRY_INTERVAL_MS;
    }
    delay(1);
    return;
  }

  if (static_cast<int32_t>(now - nextRequestTime) < 0) return;
  nextRequestTime = now + HUSKYLENS_REQUEST_INTERVAL_MS;

  if (!huskylens.request()) {
    Serial.println(
        "[ERRO] Handshake funcionou, mas o pedido de resultados falhou.");
    huskyReady = false;
    nextInitializationAttempt = millis() + HUSKYLENS_RETRY_INTERVAL_MS;
    return;
  }

  const int resultCount = huskylens.available();
  if (resultCount == 0) {
    Serial.println("[OK] Pedido recebido; sem deteccoes neste frame.");
    return;
  }

  Serial.printf("[OK] Pedido recebido; %d resultado(s):\n", resultCount);
  for (int index = 0; index < resultCount; ++index) {
    printResult(huskylens.read(), index + 1);
  }
}
