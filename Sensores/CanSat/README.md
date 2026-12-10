# Firmware integrado dos sensores

`CanSat.ino` foi preparado para a placa **ESP32-C6 Dev Module**. Após ligar,
aguarda 10 segundos antes do primeiro pacote. Depois envia cinco pacotes por
segundo pela USB serial a 115200 baud e pelo APC220 a 9600 baud.
Os valores dos sensores ficam em cache entre leituras: o BME680 atualiza a
200 ms e o SGP30 a 1000 ms. O envio usa AES-256-GCM; a GS aceita também
pacotes CANSAT-TLM antigos protegidos apenas por CRC.

## Chave AES-GCM

1. Se ainda não existir `CanSatSecrets.h`, copia `CanSatSecrets.example.h`
   para esse nome nesta pasta. Não substituas um ficheiro existente: a mesma
   chave tem de ser usada pelo ESP32 e pela GS.
2. Só se acabaste de copiar o exemplo, gera uma chave aleatória de 32 bytes:

   ```powershell
   py -3 -c "import secrets; print(secrets.token_hex(32))"
   ```

3. Coloca os 64 caracteres gerados no valor de `CANSAT_AES_KEY_HEX` em
   `CanSatSecrets.h`. Esta cópia local já tem uma chave privada configurada,
   por isso não a regeneres. A GS lê a chave do mesmo ficheiro. Não a
   partilhes nem a commits; o ficheiro real está no `.gitignore`.
4. Instala as dependências da GS, se necessário, com
   `py -3 -m pip install -r requirements.txt`. Só depois compila e carrega o
   firmware.

O firmware não transmite telemetria se a chave estiver ausente ou inválida.
Cada pacote usa um nonce novo e a autenticação AES-GCM; pela USB, o nonce,
ciphertext e tag aparecem em Base64 no envelope JSON. Pelo APC220, seguem
como bytes no frame binário. O contador de arranques guardado na NVS impede
reutilizar nonces após um reinício normal; não apagues a NVS mantendo a mesma
chave AES.

## Formato compacto da telemetria

O conteúdo cifrado pela USB é um array JSON posicional de 20 valores, sem
nomes de campos (a GS continua a aceitar arrays antigos de 17 e 18 valores). A
ordem é fixa: `[mission_time_ms, sensor_status, temperature,
humidity, pressure, gas_resistance_kohm, eco2, tvoc, lux, uv_millivolts,
oxygen_percent, mag_x, mag_y, mag_z, sound_adc_sum,
sound_adc_sum_squares, sound_sample_count, huskylens_id,
visible_light_counts, infrared_light_counts]`. Uma medição
indisponível aparece como `null`, sem deslocar as posições seguintes; o ID
HuskyLens é `null` quando não há deteção. O CanSat ID está no envelope
autenticado; a GS obtém o número de sequência a partir do nonce autenticado.
USB e APC220 mantêm sequências independentes e prefixos de nonce distintos,
para que pacotes recebidos por ligações diferentes não reutilizem nonces.
Pela USB, o conteúdo AES-GCM é o array JSON. Pelo APC220, a telemetria atual
é codificada num frame binário compacto de 109 bytes, abaixo do buffer de
256 bytes indicado para o módulo.

O frame APC220 versão 3 tem esta estrutura: `C3 5A` (sincronização), versão
`03`, CanSat ID (1 byte), nonce (12 bytes), ciphertext (77 bytes) e tag
AES-GCM (16 bytes). O plaintext binário é little-endian e tem 77 bytes:
`mission_time_ms` uint32, estado dos sensores (1 byte; bits 0–4 para BME680,
SGP30, TSL2561, HMC5883L e SEN0465; bits 5–6 para MAX4466 e UV configurados;
bit 7 para HuskyLens pronta), 14 valores float32
(`temperature`, `humidity`, `pressure`, `gas_resistance_kohm`, `eco2`,
`tvoc`, `lux`, `visible_light_counts`, `infrared_light_counts`,
`uv_millivolts`, `oxygen_percent`, `mag_x`, `mag_y`, `mag_z`),
`sound_adc_sum` uint32, `sound_adc_sum_squares` uint64 e
`sound_sample_count` uint16, seguido de `huskylens_id` int16 (-1 significa
sem deteção). NaN significa uma leitura indisponível; zero amostras significa
que as estatísticas do som não estão disponíveis. Os canais visível e IR são
contagens brutas do sensor e não representam lux. A GS também aceita frames
versão 1 de 99 bytes e versão 2 de 101 bytes.

## Bibliotecas Arduino

Instala pelo Arduino IDE > Library Manager:

- Adafruit BME680 Library
- Adafruit Unified Sensor
- Adafruit SGP30 Sensor
- Adafruit TSL2561
- Adafruit HMC5883 Unified
- Adafruit BusIO (dependência das bibliotecas Adafruit)
- ArduinoJson
- HuskyLens (cópia incluída em `CanSat_ESP/HUSKYLENS/HUSKYLENS`)

O sensor Gravity SEN0465 usa `DFRobot_MultiGasSensor`. A biblioteca está no
ZIP `../Gravity O₂ SEN0465/DFRobot_MultiGasSensor-main.zip`; extrai a pasta da
biblioteca para a pasta `libraries` do Arduino IDE ou instala a biblioteca
DFRobot correspondente.

`Wire`, `SPI` e as funções ADC são fornecidas pelo core ESP32 Arduino.
O sketch foi compilado com o core ESP32 Arduino 4.0.0 para a placa
**ESP32-C6 Dev Module**. A cifra AES-GCM usa a API PSA (`psa/crypto.h`) do core.

Para a IDE reconhecer a cópia incluída da biblioteca HuskyLens, copia a pasta
`Sensores/CanSat_ESP/HUSKYLENS/HUSKYLENS` para a pasta
`libraries/HUSKYLENS` do sketchbook Arduino e reinicia a IDE.

## Mapa de ligações usado pelo sketch

Para uma tabela autónoma de ligações, incluindo o APC220 recetor e notas de
alimentação, consulta [`LIGACOES_CANSAT.md`](../../LIGACOES_CANSAT.md).

| Sensor | Interface | Pinos/endereços |
|---|---|---|
| BME680 | SPI | SCK GPIO18, MOSI GPIO19, MISO GPIO20, CS GPIO21 |
| SGP30 | I2C | SDA GPIO6, SCL GPIO7, endereço 0x58 |
| TSL2561 | I2C | SDA GPIO6, SCL GPIO7, endereço esperado 0x39 |
| HMC5883L | I2C | SDA GPIO6, SCL GPIO7, endereço 0x1E |
| Gravity SEN0465 O2 | I2C | SDA GPIO6, SCL GPIO7, endereço 0x74 |
| GUVA-S12SD UV | Analógico | AOUT GPIO2 |
| MAX4466 | Analógico | OUT GPIO0 |
| Buzzer ativo | Digital | S GPIO3, VCC 3,3 V, GND comum |
| HuskyLens | UART1, 9600 baud | Husky TX para ESP RX GPIO4; Husky RX para ESP TX GPIO5 |
| APC220 | UART0, 9600 baud | ESP TX GPIO16, ESP RX GPIO17 |

O MAX4466 usa o GPIO0, igual ao sketch de teste validado. Para evitar conflito,
o UV foi movido para o GPIO2. Confirma estas ligações na placa antes de
alimentar o circuito. Os sensores I2C partilham o mesmo barramento configurado
a 100 kHz.
O buzzer ativo emite um apito curto a cada segundo. Usa um módulo compatível
com lógica de 3,3 V; não ligues diretamente ao GPIO um buzzer que exceda a
corrente permitida pelo ESP32-C6.

## HuskyLens: reconhecimento e IDs

Liga a HuskyLens por UART cruzada: TX da câmera ao GPIO4 (RX do ESP32-C6),
RX da câmera ao GPIO5 (TX do ESP32-C6) e GND comum. A alimentação e os níveis
lógicos devem seguir as especificações do teu módulo; não apliques 5 V aos
GPIOs do ESP32-C6. A UART da HuskyLens usa 9600 baud. Mantém **USB CDC On
Boot** ativado na configuração da placa para a saída USB a 115200 baud.

No ecrã da HuskyLens, seleciona **Object Classification** e aprende os objetos
com os IDs pretendidos. O firmware usa a UART1 (Serial1) nos GPIO4/5, como o
sketch de teste, e tenta selecionar esse algoritmo ao iniciar. Os pedidos UART
têm timeout de 100 ms e ocorrem a cada 300 ms. A cada pedido, lê todos os
resultados devolvidos e transmite o primeiro ID positivo, sem filtrar pelo tipo
de comando nem pelas dimensões do objeto. Sem ID envia `null` pela USB e `-1`
no payload binário. Se a câmera estiver desligada ou não responder ao pedido,
o firmware continua a transmitir os outros sensores e indica
`huskylens=missing` em `sensor_status`.

Na Ground Station, o botão **Dicionário HuskyLens** permite associar um nome
ou significado a cada ID. O dicionário é guardado no armazenamento local do
navegador e pode conter quantas entradas o espaço disponível permitir. A
descrição não é enviada pelo CanSat nem ocupa espaço no APC220; o rádio envia
apenas o ID numérico. IDs aprendidos na HuskyLens e descrições na GS são duas
configurações independentes que têm de corresponder.

### Teste isolado da HuskyLens

Para testar a câmera sem os outros sensores, abre
`../HuskyLens_Test/HuskyLens_Test.ino` no Arduino IDE, seleciona **ESP32C6 Dev
Module**, ativa **USB CDC On Boot** e carrega o sketch. Abre o Monitor Serial a
115200 baud. O teste usa
UART1 a 9600 baud nos GPIO4 (RX) e GPIO5 (TX), tenta selecionar
**Object Classification** e imprime o resultado de cada pedido.

- `[OK] Handshake recebido` confirma a comunicação UART.
- `[OK] Object Classification selecionado` confirma o comando do algoritmo.
- `[OK] Pedido recebido; sem deteccoes neste frame` confirma a comunicação,
  mas indica que não houve resultado nesse frame.
- `[DETECAO ...]` mostra cada resultado e o ID devolvido pela câmera.
- `[ERRO]` no handshake aponta para protocolo, baudrate ou ligações; erro
  apenas no pedido indica que a câmera deixou de responder depois de iniciar.

O sketch tenta novamente inicializar a câmera a cada 2 segundos após uma
falha. Fecha o Monitor Serial antes de voltares a carregar o firmware principal.

## Ligação e receção pelo APC220

Liga o APC220 ao ESP32-C6 com UART cruzada:

| APC220 | ESP32-C6 |
|---|---|
| TXD | RX GPIO17 |
| RXD | TX GPIO16 |
| GND | GND |
| VCC | Alimentação especificada para a versão do teu módulo |

Confirma no manual do módulo a tensão de alimentação e os níveis lógicos;
GPIOs do ESP32-C6 são de 3,3 V e não toleram 5 V. O sketch e a GS usam UART
a 9600 baud, 8N1; confirma/configura ambos os módulos e o dongle USB para
essa velocidade. Usa antena adequada e configura os dois módulos com
parâmetros RF compatíveis (canal, taxa de ar e endereço, se aplicável). A
taxa UART não é a taxa de transmissão pelo ar.

No computador, liga o segundo APC220 a um adaptador USB-UART com lógica de
3,3 V: TXD do rádio ao RX do adaptador, RXD ao TX, e GND comum. O adaptador
USB-UART tem de ser uma interface serial TTL; não ligues sinais UART
diretamente aos pinos USB do computador. Fecha o Serial Monitor do Arduino
IDE e inicia a GS no modo binário APC220:

```powershell
py -3 groundstation_serial.py --port COM8 --apc220-binary
```

O rádio transmite cinco frames binários AES-GCM de 109 bytes por segundo. O
produto indica buffer de 256 bytes e alcance especificado a 9600 bps; o
formato compacto cabe no buffer e ocupa cerca de 56,8% da capacidade da UART
a 9600 baud (8N1). O recetor continua a aceitar os frames anteriores de
99 e 101 bytes. O desempenho RF real depende da configuração dos módulos e
deve ser confirmado em teste.

## Dados e limitações nesta fase

- O ESP envia as leituras medidas numa lista posicional fixa. Leituras
  indisponíveis ocupam o respetivo índice como `null`; não envia campos
  derivados. A GS calcula altitude, velocidade, aceleração, rumo, índice UV e
  métricas do som. P0 é configurado na GS e mantém-se por CanSat durante a
  sessão.
- `oxygen_percent` representa a concentração reportada pelo SEN0465 em
  percentagem de volume; humidade e oxigénio são transmitidos arredondados a
  duas casas decimais. `gas_resistance_kohm` é a resistência do sensor de gás
  do BME680; não é uma medição de O2.
- O índice UV é convertido pela GS a partir de tensão: 6 mV = índice 0 e
  900 mV = índice 10, limitado à escala 0–10. É uma estimativa a validar
  contra uma referência UV.
- `sound_level_dbfs` é relativo à escala ADC e não é dB SPL calibrado.
- O MAX4466 no GPIO0 recolhe grupos de 500 amostras e envia `sound_adc_sum`,
  `sound_adc_sum_squares` e `sound_sample_count` pela USB e pelo APC220. A GS
  descodifica estes campos, calcula `sound_rms_adc` e, se o RMS for maior que
  zero, `sound_level_dbfs`. Antes do primeiro grupo completo, as três posições
  são `null` pela USB e a contagem é zero no APC220; isso não interrompe os
  restantes campos nem a telemetria.
- O HMC5883L produz magnetómetro/rumo magnético; não substitui um IMU.
  Acelerómetro, giroscópio, atitude, paraquedas e métricas de rádio não são
  incluídos porque esta versão não os mede. Os sensores não encontrados são
  indicados como `missing` em `sensor_status`; os respetivos índices levam
  `null`.
- O estado de voo é enviado como `SENSOR`; esta versão não implementa uma
  máquina de estados de voo.

## Teste USB serial com a GS

1. Configura a chave conforme a secção anterior, liga a placa por USB e fecha
   o Serial Monitor do Arduino IDE.
2. Descobre a porta COM da placa e inicia a GS serial:

   ```powershell
   py -3 groundstation_serial.py --port COM5
   ```

3. Abre o painel em <http://127.0.0.1:8050>. O botão **Sensores** abre um
   widget com os sensores, as medições, unidades e estado visual. O2 e
   humidade são apresentados com duas casas decimais; o painel UV usa a escala
   0–10. O nível do microfone em dBFS é calculado na GS e é relativo; não é
   dB SPL calibrado. O widget de sensores apresenta o ID reconhecido e a
   descrição configurada no dicionário HuskyLens.
4. No painel **Referência de pressão para altitude**, introduz P0 em hPa e
   clica **Aplicar P0**. Com um CanSat selecionado, a referência fica
   associada a esse ID; sem seleção, é usada para o último CanSat que
   transmitiu. Altitude, velocidade e aceleração passam a ser calculadas pela
   GS e guardadas no CSV.
5. Em alternativa, ativa **P0 automático**. A GS calcula, independentemente
   para cada CanSat, a média das pressões válidas recebidas entre 0 e 600 s
   de tempo de missão (cerca de 3000 amostras a 5 Hz) e aplica-a quando a
   janela termina; até lá, altitude, velocidade e aceleração derivadas ficam
   indisponíveis. Para usar essa média como referência de lançamento, mantém
   o CanSat à mesma altitude durante os primeiros 10 minutos. Se a GS começar
   a receber depois da janela ou não houver leituras válidas, o painel avisa
   que o P0 automático não ficou disponível; usa então o modo manual.
6. O altímetro hipsométrico usa o mesmo P0 ativo e a média das temperaturas
   válidas dos primeiros 300 s (cerca de 1500 leituras a 5 Hz) como T0. O
   painel apresenta o progresso dessa média e só mostra a altitude quando
   T0 e P0 estão disponíveis; a recolha de T0 é independente do modo P0.

O agendamento USB e APC220 usa intervalos nominais de 200 ms. Aos 190 ms o
firmware guarda uma cópia dos valores em cache para o pacote seguinte; se não
conseguir fazê-lo antes do prazo, envia no slot dos 200 ms os últimos valores
que já estavam guardados, em vez de esperar por uma nova leitura. O SGP30
atualiza a 1 Hz, pelo que o último valor é repetido nos pacotes intermédios.
O estado dos sensores é atualizado durante o ciclo de execução e enviado na
telemetria, permitindo à GS mostrar falhas sem reiniciar a placa. O alarme
rápido do buzzer é decidido apenas pela verificação inicial, durante os 10
segundos antes do primeiro pacote; falhas detetadas depois do arranque não
ativam esse alarme. Depois desse período mantém o apito curto normal de 1 em
1 segundo.
