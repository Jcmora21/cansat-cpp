#include "HUSKYLENS.h"

HUSKYLENS huskylens;

#define HUSKY_RX 4  // ESP32-C6 recebe do TX do HuskyLens
#define HUSKY_TX 5  // ESP32-C6 transmite para o RX do HuskyLens

void setup() {
  Serial.begin(115200);

  // UART1: RX = GPIO 4, TX = GPIO 5
  Serial1.begin(9600, SERIAL_8N1, HUSKY_RX, HUSKY_TX);

  Serial.println();
  Serial.println("A iniciar HUSKYLENS...");

  while (!huskylens.begin(Serial1)) {
    Serial.println("Erro de comunicacao! Verifica as ligacoes.");
    delay(1000);
  }

  // Selecionar Object Classification
  huskylens.writeAlgorithm(ALGORITHM_OBJECT_CLASSIFICATION);

  Serial.println("HUSKYLENS ligado com sucesso!");
  Serial.println("A procurar objetos treinados...");
}

void loop() {
  if (!huskylens.request()) {
    Serial.println("Erro ao pedir dados ao HUSKYLENS!");
    delay(300);
    return;
  }

  if (huskylens.available()) {
    while (huskylens.available()) {
      HUSKYLENSResult result = huskylens.read();

      Serial.print("Objeto detetado - ID: ");
      Serial.println(result.ID);
    }
  } else {
    Serial.println("Nenhum objeto detetado.");
  }

  delay(300);
}
