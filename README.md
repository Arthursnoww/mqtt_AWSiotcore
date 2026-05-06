# ESP32 MQTT Gateway com AWS IoT

Este projeto implementa um **gateway IoT utilizando ESP32 + FreeRTOS**, capaz de:

* Conectar ao Wi-Fi automaticamente
* Conectar ao AWS IoT Core via MQTT (TLS)
* Controlar um LED remotamente
* Simular dados de sensores e publicá-los periodicamente

---

## Funcionalidades

### Conectividade

* Conexão Wi-Fi com reconexão automática
* Comunicação segura via MQTT (`mqtts`)
* Autenticação com certificados (AWS IoT)

---

###  Controle de LED

* LED conectado ao GPIO 2
* Controlado via MQTT

Tópico de comando:

```
esp32/cmd
```

Tópico de status:

```
esp32/status
```

Comandos aceitos:

* `ON` → Liga o LED
* `OFF` → Desliga o LED

Exemplo de resposta:

```json
{"led":1}
```

---

### 📡 Simulação de Gateway (Sensores)

O sistema simula um nó sensor e envia dados a cada **2 segundos**.

Tópico:

```
esp32/dados
```

Formato do payload:

```
/n00/t25.7/h28.3/l2521/
```

Dados simulados:

* Temperatura: 25.0 – 26.0 °C
* Umidade: 28.0 – 29.0 %
* Luminosidade: 2500 – 2550

---

## Estrutura do Projeto

```
.
├── build/                  # Arquivos de build
├── main/                   # Código principal (app_main)
├── CMakeLists.txt          # Configuração de build
├── sdkconfig               # Configurações do ESP-IDF
│
├── Certificados AWS:
├── AmazonRootCA1.pem
├── AmazonRootCA3.pem
├── certificate.pem.crt
├── private.pem.key
├── public.pem.key
│
├── Arquivos formatados:
├── ca_formatted.txt
├── cert_formatted.txt
├── key_formatted.txt
│
└── TEXTOS                  # Arquivos auxiliares
```

---

## Configuração AWS IoT

O código utiliza autenticação TLS com:

* Root CA (Amazon)
* Certificado do dispositivo
* Chave privada

Definições no código:

```c
#define MQTT_BROKER_URI "mqtts://<endpoint>:8883"
#define MQTT_CLIENT_ID "doit32-led"
```

---

##  Configuração Wi-Fi

No código:

```c
#define WIFI_SSID  "SEU_WIFI"
#define WIFI_PASS  "SUA_SENHA"
```

---

## Arquitetura do Sistema

O sistema utiliza **FreeRTOS**, com tarefas independentes:

* 📶 Wi-Fi Manager (eventos)
* ☁️ MQTT Client (eventos)
* 📡 `gateway_task` (simulação de sensores)
* 💡 Controle de LED

---

## Como Compilar e Rodar

### Pré-requisitos

* ESP-IDF instalado
* ESP32 conectado via USB

### Passos:

```bash
idf.py build
idf.py flash
idf.py monitor
```

---

## Exemplo de Uso

### 1. Ligar LED via MQTT:

```bash
Topic: esp32/cmd
Payload: ON
```

### 2. Receber status:

```bash
Topic: esp32/status
Payload: {"led":1}
```

### 3. Receber dados simulados:

```bash
Topic: esp32/dados
Payload: /n00/t25.8/h28.7/l2510/
```

---

