# 🌊 Sistema Inteligente de Monitoramento e Controle de Nível de Água (IoT)

![Status](https://img.shields.io/badge/Status-Concluído-success)
![Hardware](https://img.shields.io/badge/Hardware-ESP32-blue)
![Protocolo](https://img.shields.io/badge/Protocolo-MQTT-orange)
![Dashboard](https://img.shields.io/badge/Dashboard-Node--RED-red)

Projeto de Internet das Coisas (IoT) desenvolvido para a disciplina de Automação de Sistemas da Universidade do Estado de Santa Catarina (UDESC) - Centro de Educação do Planalto Norte (CEPLAN). 

O sistema automatiza o controle de nível de um reservatório utilizando um microcontrolador ESP32. Ele monitora a água através de um sensor de boia, aciona uma bomba submersa automaticamente para evitar o funcionamento a seco e transmite dados de telemetria bidirecional via MQTT para um painel web (Dashboard) construído em Node-RED.

---

## 🎥 Vídeo de Demonstração

Para entender na prática como a arquitetura e a eletrônica do sistema funcionam, assista ao nosso vídeo explicativo com o passo a passo da montagem, demonstração de funcionamento e dicas de *troubleshooting* (resolução de problemas comuns):

[![Vídeo de Demonstração do Projeto](https://img.youtube.com/vi/q3hStKQeLew/0.jpg)](https://youtu.be/q3hStKQeLew)

*(Clique na imagem acima para assistir no YouTube)*

---

## ✨ Funcionalidades Principais

* **Controle de Malha Fechada:** Monitoramento contínuo do nível da água e acionamento automático da bomba via módulo relé.
* **Acionamento Híbrido:** O sistema pode ser ligado/desligado tanto fisicamente (push-button na protoboard) quanto remotamente (botão no Dashboard web).
* **Segurança Intertravada (Timeout):** Sistema de proteção inteligente que corta a energia da bomba, emite um alarme sonoro contínuo e pisca um LED vermelho caso a bomba trabalhe por mais de 60 segundos sem que o reservatório encha (falha de abastecimento).
* **Painel Visual Local:** Sinalização instantânea na protoboard via LEDs configurados em paralelo para economizar portas do microcontrolador (Sistema Ativo, Nível Baixo, Bomba Ligada e Falha).
* **Telemetria Descentralizada:** Utilização do broker público HiveMQ, permitindo que o ESP32 e o servidor Node-RED operem em redes Wi-Fi ou locais totalmente diferentes.

---

## 🏗️ Arquitetura do Sistema

O projeto adota a topologia Publicador/Inscrito (Pub/Sub) do protocolo MQTT.

1. **Hardware (ESP32):** Conecta-se à internet local e atua como cliente MQTT. Ele lê os sensores, controla a bomba localmente e publica os status (Bomba, Alarme e Sistema) no broker na nuvem.
2. **Nuvem (HiveMQ):** O broker público (`broker.hivemq.com`) recebe e distribui as mensagens instantaneamente.
3. **Servidor (Node-RED + Docker):** Rodando em um contêiner Docker isolado, o Node-RED assina os tópicos do broker para atualizar o Dashboard e publica os comandos remotos de intervenção do usuário.

---

## 🔌 Hardware e Circuito

* 1x Módulo DOIT ESP32 DevKit V1 (30 pinos)
* 1x Módulo Relé v3.1 (1 Canal)
* 1x Sensor de Nível de Líquidos (Chave magnética tipo boia)
* 1x Mini Bomba Submersa DC (3V - 6V)
* 1x Sirene / Buzzer Ativo (5V)
* 4x LEDs (2x Verde, 1x Amarelo, 1x Vermelho)
* 4x Resistores (220Ω ou 330Ω)
* 1x Fonte de Alimentação Externa (ex: Bateria 9V para a bomba)

*A imagem do diagrama de montagem (Fritzing) está disponível na pasta principal deste repositório e na Documentação Técnica.*

---

## 🚀 Como Configurar e Executar

### 1. Configurando o Microcontrolador (ESP32)
1. Abra o arquivo `codigo_esp32.ino` na **Arduino IDE**.
2. Instale a biblioteca `PubSubClient` (por Nick O'Leary) no Gerenciador de Bibliotecas.
3. Edite as variáveis de rede nas linhas iniciais do código para refletir a sua conexão:
   ```cpp
   const char* ssid = "NOME_DO_SEU_WIFI";
   const char* password = "SENHA_DO_SEU_WIFI";
   ```
4. Conecte o ESP32 ao computador e faça o upload do código.

### 2. Configurando o Dashboard (Node-RED via Docker)
Como o Node-RED está conteinerizado, ele pode rodar em qualquer máquina que tenha o Docker instalado, independentemente da rede em que o ESP32 estiver:
1. Inicie o seu contêiner do Node-RED.
2. Acesse a interface web em `http://localhost:1880`.
3. Certifique-se de que o pacote `@flowfuse/node-red-dashboard` está instalado (Menu > Manage Palette).
4. Importe o fluxo do projeto acessando o menu lateral e clicando em **Import**. Cole o código JSON fornecido nos arquivos deste repositório.
5. Acesse a interface final do usuário em `http://localhost:1880/dashboard`.

---

## 📁 Estrutura de Arquivos

* `codigo_esp32.ino`: Código-fonte completo em C/C++ para o ESP32.
* `documentacao_projeto.md`: Documentação técnica acadêmica exigida, contendo o embasamento teórico, pinagem completa e solução de problemas.
* `esquema_sistema_agua.jpg`: Diagrama de montagem eletrônica projetado no Fritzing.
* `fluxo_nodered.json`: *(Opcional)* Arquivo para importação direta do Dashboard.

---

## 👨‍💻 Autores
Projeto desenvolvido com foco na integração prática entre eletrônica, física computacional e redes de computadores.

* **Daniel Giraldi Michels**
* **Davi Giraldi Michels**
* **Olyver Alvez**
