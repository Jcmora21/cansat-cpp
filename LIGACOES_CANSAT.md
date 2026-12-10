# Ligações do CanSat

Mapa de ligações para o firmware em `Sensores/CanSat/CanSat.ino`, usando um
**ESP32-C6 Dev Module**. Confirma os nomes dos pinos na tua placa e a tensão
exigida por cada módulo antes de ligares a alimentação.

## Sensores e buzzer

| Componente | Pino do componente | ESP32-C6 | Interface / notas |
|---|---|---|---|
| BME680 | SCK | GPIO18 | SPI |
| BME680 | MOSI / SDI | GPIO19 | SPI |
| BME680 | MISO / SDO | GPIO20 | SPI |
| BME680 | CS / CSB | GPIO21 | SPI |
| SGP30 | SDA | GPIO6 | I²C partilhado, endereço 0x58 |
| SGP30 | SCL | GPIO7 | I²C partilhado, 100 kHz |
| TSL2561 | SDA | GPIO6 | I²C partilhado, endereço esperado 0x39 |
| TSL2561 | SCL | GPIO7 | I²C partilhado, 100 kHz |
| HMC5883L | SDA | GPIO6 | I²C partilhado, endereço 0x1E |
| HMC5883L | SCL | GPIO7 | I²C partilhado, 100 kHz |
| Gravity SEN0465 (O₂) | SDA | GPIO6 | I²C partilhado, endereço 0x74 |
| Gravity SEN0465 (O₂) | SCL | GPIO7 | I²C partilhado, 100 kHz |
| GUVA-S12SD (UV) | AOUT | GPIO2 | Saída analógica |
| MAX4466 | OUT | GPIO0 | Saída analógica; mesmo pino do sketch de teste |
| Buzzer ativo | S / SIG | GPIO3 | Saída digital; apito periódico |
| Buzzer ativo | VCC | 3,3 V | Confirmar que o módulo é compatível com 3,3 V |
| HuskyLens | TX | GPIO4 (RX do ESP32) | UART1, 9600 baud, 8N1 |
| HuskyLens | RX | GPIO5 (TX do ESP32) | UART1, 9600 baud, 8N1 |

## Rádio APC220

| Pino do APC220 ligado ao CanSat | ESP32-C6 | Interface / notas |
|---|---|---|
| TXD | GPIO17 (RX do ESP32) | UART0, 9600 baud, 8N1 |
| RXD | GPIO16 (TX do ESP32) | UART0, 9600 baud, 8N1 |

## Alimentação e cuidados

- Liga todos os GND à massa comum do circuito, incluindo ESP32, sensores,
  HuskyLens, buzzer e APC220.
- Alimenta cada módulo de acordo com as especificações do respetivo fabricante.
  A tabela não implica que todos os módulos aceitem 3,3 V na alimentação.
- Os GPIO do ESP32-C6 usam lógica de 3,3 V e não toleram sinais de 5 V.
  Confirma ou adapta os níveis lógicos antes de ligar qualquer saída ao ESP32.
- Não alimentes um buzzer diretamente por um GPIO se exceder a corrente
  permitida pela placa; usa um driver adequado.
- Os sensores I²C partilham SDA GPIO6 e SCL GPIO7. Confirma que não há
  endereços I²C duplicados e que as resistências pull-up do barramento são
  compatíveis com 3,3 V.
- As ligações UART são cruzadas: TX de um dispositivo vai ao RX do outro.
- Ativa **USB CDC On Boot** na placa ESP32-C6. A USB CDC mantém `Serial` na
  ligação USB enquanto a UART0 fica dedicada ao APC220.
- O MAX4466 usa GPIO0, tal como o sketch de teste; o UV usa GPIO2 para evitar
  conflito entre as entradas analógicas.

## Configuração da HuskyLens

Configura o protocolo da HuskyLens para **Serial 9600**. No ecrã da câmera,
seleciona **Object Classification** para corresponder ao firmware. Para testar
a câmera isoladamente, usa o sketch
[`HuskyLens_Test.ino`](Sensores/HuskyLens_Test/HuskyLens_Test.ino).
