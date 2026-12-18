# Monitoramento de Tanque com ESP32 e MQTT

Protótipo de Internet das Coisas (IoT) para monitorar o nível e estimar o volume de água em um reservatório. O sistema utiliza um ESP32 e um sensor ultrassônico HC-SR04 para realizar medições locais e responder a consultas remotas por MQTT.

Projeto acadêmico desenvolvido na disciplina de Sistemas Digitais Embarcados, do curso de Engenharia de Computação da Universidade Federal de Santa Catarina (UFSC).

## Funcionalidades

- Medição da distância entre o sensor e a superfície da água.
- Cálculo da altura da coluna de água e estimativa de volume em litros.
- Cálculo geométrico e calibração experimental por interpolação linear.
- Filtro de mediana para reduzir a influência de leituras discrepantes.
- Validação de amostras e aviso de extrapolação da faixa calibrada.
- Comunicação Wi-Fi e MQTT, com respostas a comandos remotos.
- Monitoramento local pelo terminal serial, inclusive sem conexão à rede.
- Scripts BAT para facilitar os testes MQTT no Windows.

## Tecnologias

| Tecnologia | Utilização |
| --- | --- |
| ESP32 | Microcontrolador |
| HC-SR04 | Sensor ultrassônico |
| C++ | Programação orientada a objetos |
| ESP-IDF 5.5.6 | Desenvolvimento e compilação do firmware |
| FreeRTOS | Temporização, eventos e fila de comandos |
| MQTT | Comunicação por publicação e inscrição |
| Eclipse Mosquitto | Cliente MQTT de linha de comando |
| CMake | Organização da compilação |

## Arquitetura

```mermaid
flowchart LR
    A["Computador ou celular"] -->|"Publica comando MQTT"| B["Broker MQTT"]
    B -->|"Encaminha comando"| C["ESP32"]
    D["Sensor HC-SR04"] -->|"Distância"| C
    C -->|"Publica resposta MQTT"| B
    B -->|"Entrega resposta"| A
    C -->|"Medições locais"| E["Monitor serial USB"]
```

O ESP32 mede a distância, calcula a altura e estima o volume. Ao receber um comando MQTT, publica a informação solicitada no tópico de respostas. O broker faz a intermediação entre os clientes. Não há publicação periódica automática de todas as medições: as respostas remotas são enviadas sob demanda.

## Componentes e montagem

- ESP32, sensor HC-SR04, protoboard, jumpers e cabo USB de dados.
- Resistores de 1 kΩ e 2 kΩ.
- Recipiente circular de capacidade nominal de 1,5 L e tampa para fixar o sensor.
- Recipiente graduado para os testes de calibração.

| Pino HC-SR04 | Ligação utilizada no protótipo |
| --- | --- |
| VCC | 5 V (pino adequado da placa ESP32 alimentada via USB) |
| GND | GND comum |
| TRIG | GPIO 18 |
| ECHO | GPIO 19, por meio do divisor de tensão |

Divisor de tensão usado no ECHO:

```text
ECHO ---[ 1 kΩ ]---+--- GPIO 19
                   |
                [ 2 kΩ ]
                   |
                  GND
```

O divisor reduz nominalmente um sinal de 5 V para aproximadamente 3,33 V. Confirme os limites elétricos da placa e do sensor e os pinos antes de ligar a alimentação. Não conecte diretamente a saída ECHO de 5 V à entrada GPIO do ESP32.

O sensor permanece fixo acima da água, perpendicular à superfície. A montagem não é à prova d'água: mantenha os componentes secos e respeite a distância operacional mínima adotada de 5 cm.

## Estrutura do projeto

```text
MonitoramentoTanque/
├── CMakeLists.txt
├── sdkconfig
├── .gitignore
├── README.md
├── LerAltura.bat
├── LerDistancia.bat
├── LerLitros.bat
├── ReceberRespostas.bat
└── main/
    ├── CMakeLists.txt
    ├── main.cpp
    ├── SensorDistancia.cpp
    ├── SensorDistancia.h
    ├── WIFI.cpp
    ├── WIFI.h
    ├── MQTT.cpp
    └── MQTT.h
```

| Classe / arquivo | Responsabilidade |
| --- | --- |
| `SensorDistancia` | Configuração GPIO, disparo do ultrassom e medição do tempo do eco. |
| `WIFI` | Inicialização da rede e acompanhamento dos eventos de conexão. |
| `MQTT` | Conexão ao broker, inscrição, fila de comandos e publicação de respostas. |
| `main.cpp` | Integração dos componentes, filtragem, cálculos e tratamento dos comandos. |
| `CMakeLists.txt` | Configuração do projeto, fontes e dependências. |
| `*.bat` | Atalhos para executar os testes MQTT. |

## Funcionamento das medições

### Distância e altura

A distância é calculada a partir do tempo de ida e volta da onda ultrassônica, considerando a velocidade aproximada do som no ar de 0,0343 cm/µs.

```text
d = (tempo_do_eco_em_us × 0,0343) / 2
h = H - d
```

- **d:** distância do sensor à superfície, em cm.
- **H:** distância de referência com o recipiente vazio, medida como 12,00 cm.
- **h:** altura estimada da coluna de água, em cm.

A referência de 12 cm corresponde à montagem do sensor, não à altura física externa do recipiente.

### Volume geométrico

O reservatório foi aproximado por um tronco de cone, usando as dimensões aproximadas: altura física de 13,5 cm, diâmetro inferior de 11,5 cm e diâmetro superior de 14 cm.

Para uma altura de água h:

```text
r(h) = Ri + (Rs - Ri) × h / Hr
V = π × h × (Ri² + Ri × r(h) + r(h)²) / 3
V_L = V / 1000
```

Ri e Rs são os raios inferior e superior; Hr é a altura física do recipiente. O resultado em cm³ é convertido para litros. O modelo geométrico é aproximado e depende das dimensões internas e da forma real do recipiente.

### Calibração experimental

A estimativa calibrada utiliza interpolação linear entre os pontos experimentais:

| Volume de referência | Altura | Distância |
| ---: | ---: | ---: |
| 0 mL | 0,00 cm | 12,00 cm |
| 250 mL | 1,92 cm | 10,08 cm |
| 500 mL | 3,84 cm | 8,16 cm |
| 750 mL | 6,08 cm | 5,92 cm |

O volume geométrico é mantido para comparação no monitor serial. A resposta MQTT ao comando de volume utiliza a estimativa calibrada.

O filtro faz cinco tentativas de medição com intervalos de aproximadamente 70 ms, descarta as amostras inválidas e retorna a mediana quando há pelo menos três amostras válidas.

## Como executar

### 1. Pré-requisitos

- ESP32 conectado ao computador e circuito montado.
- Ambiente ESP-IDF 5.5.6 configurado.
- Git e Eclipse Mosquitto para os testes.
- Rede Wi-Fi de 2,4 GHz com acesso à Internet para comunicação remota.

### 2. Configuração local

Clone o repositório pela URL disponível no botão **Code** do GitHub e entre na pasta do projeto.

No arquivo `main/main.cpp`, configure as credenciais da sua rede:

```cpp
const char* REDE = "NOME_DA_REDE";
const char* SENHA = "SENHA_DA_REDE";
```

Não publique credenciais reais. Defina tópicos MQTT exclusivos para evitar colisões com outros dispositivos. Se modificar os tópicos, atualize também os arquivos BAT e os clientes MQTT.

### 3. Compilar e gravar

Abra o ESP-IDF Command Prompt, navegue até a pasta que contém o CMakeLists.txt principal e execute:

```cmd
idf.py -p COM11 build flash monitor
```

Substitua COM11 pela porta serial da sua placa. Use `Ctrl + ]` para sair do monitor serial.

## Comunicação MQTT

| Parâmetro | Configuração |
| --- | --- |
| Broker de demonstração | broker.emqx.io |
| URI | mqtt://broker.emqx.io:1883 |
| Porta | 1883 |
| Tópico de entrada | Consultar TOPICO_COMANDOS em main.cpp |
| Tópico de saída | Consultar TOPICO_TANQUE em main.cpp |

| Comando | Resposta |
| --- | --- |
| `leia distancia` | Distância em centímetros |
| `leia altura` | Altura em centímetros |
| `leia litros` | Volume calibrado em litros |

Para reproduzir o teste, use os três terminais abaixo. Se os executáveis do Mosquitto não estiverem no PATH, abra o CMD na pasta de instalação.

**Terminal 1 — ESP32:**

```cmd
idf.py -p COM11 monitor
```

**Terminal 2 — Receber respostas:**

```cmd
mosquitto_sub -h broker.emqx.io -t "TOPICO_DE_RESPOSTAS" -v
```

**Terminal 3 — Enviar comandos:**

```cmd
mosquitto_pub -h broker.emqx.io -t "TOPICO_DE_COMANDOS" -m "leia distancia"
mosquitto_pub -h broker.emqx.io -t "TOPICO_DE_COMANDOS" -m "leia altura"
mosquitto_pub -h broker.emqx.io -t "TOPICO_DE_COMANDOS" -m "leia litros"
```

Substitua os nomes ilustrativos dos tópicos pelos valores configurados no firmware. Também é possível executar os scripts `ReceberRespostas.bat`, `LerDistancia.bat`, `LerAltura.bat` e `LerLitros.bat`. Ajuste os caminhos do Mosquitto nos BATs caso necessário.

O broker é público e a porta utilizada não usa TLS. Esta configuração é destinada a demonstrações com dados não confidenciais, não a aplicações de produção.

## Resultados experimentais

Faixas observadas no monitor serial, com o sensor fixado na tampa e volumes de referência de 0 a 750 mL:

| Volume de referência | Distância medida | Volume geométrico | Volume calibrado |
| ---: | ---: | ---: | ---: |
| 0 mL | 11,99–12,01 cm | 0,00 L | 0,00 L |
| 250 mL | 10,07–10,12 cm | 0,20–0,21 L | 0,24–0,25 L |
| 375 mL | 9,09–9,14 cm | 0,31–0,32 L | 0,37–0,38 L |
| 500 mL | 8,20–8,25 cm | 0,41–0,42 L | 0,49–0,50 L |
| 625 mL | 7,10–7,12 cm | 0,55 L | 0,62 L |
| 750 mL | 5,81–6,23 cm | 0,66–0,71 L | 0,72–0,76 L |

Os testes de 375 e 625 mL avaliaram níveis intermediários que não são pontos da curva de calibração. No segundo teste de 750 mL, as 12 leituras exibiram 0,75 L.

A calibração aproximou os resultados dos volumes de referência nas condições testadas. Os números são valores exibidos com arredondamento de 0,01 L; não representam certificação metrológica da exatidão do sensor.

## Limitações e próximos passos

- A capacidade nominal do recipiente é 1,5 L, mas a faixa experimental validada foi somente de 0 a 750 mL.
- Estimativas acima do último ponto de calibração são extrapolações e podem gerar um aviso.
- O sensor não é à prova d'água e a posição da montagem influencia a calibração.
- O broker público sem TLS é adequado apenas à demonstração.
- A comunicação MQTT foi testada em uma etapa anterior; os resultados finais de calibração foram obtidos localmente. A repetição dos testes MQTT e a compilação da cópia destinada à publicação ainda precisam ser confirmadas.
- Melhorias futuras: conexão MQTT autenticada e criptografada, gerenciamento local de credenciais, interface de visualização e ampliação da faixa calibrada com uma montagem adequada.

## Autores

Projeto em grupo:

- Ludivino
- Lucas
- Hermenigildo

Engenharia de Computação — UFSC | Sistemas Digitais Embarcados

