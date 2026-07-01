#include <WiFi.h>
#include <PubSubClient.h>

// --- MAPEAMENTO DOS PINOS (ESP32) ---
const int botao = 19;      // Botão Físico (Liga/Desliga Geral)
const int sensor = 18;     // Boia Magnética
const int ledLiga = 25;    // LED Verde 1 (Indica Sistema Ativo)
const int motor = 27;      // Relé da Bomba (Mantido no seu pino 27)
const int sirene = 23;     // Buzzer
const int ledAlarme = 33;  // LED Vermelho (Alarme Crítico)
const int ledNivel = 26;   // LED Amarelo (Indica Reservatório Vazio)
const int ledBomba = 14;   // LED Verde 2 (Indica Bomba Trabalhando)

// --- CONFIGURAÇÕES DE REDE WI-FI ---
const char* ssid = "Cris";           // Substitui pelo teu Wi-Fi
const char* password = "mcmddl16";   // Substitui pela tua palavra-passe

// --- CONFIGURAÇÕES DO BROKER MQTT ---
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

// --- VARIÁVEIS DE ESTADO E TEMPO ---
unsigned long tempoInicioBomba = 0;       
unsigned long tempoUltimoPiscaLED = 0;    
int sistemaAtivo = 0;      
int estadoMotor = 0;       
int precisaEncher = 0;     
int falhaPorTimeout = 0;   
int piscaAlertaLED = 0;    
int estadoSirene = 0;      

// Variáveis de memória para MQTT (evita SPAM)
int ultimoEstadoMotor = -1;
int ultimaFalhaTimeout = -1;
int ultimoEstadoSistema = -1;

void setup_wifi() {
  delay(10);
  Serial.println("\nA ligar à rede Wi-Fi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi ligado com sucesso!");
}

// ------------------------------------------------------------------
// FUNÇÃO CALLBACK (Recebe as mensagens remotas do Dashboard)
// ------------------------------------------------------------------
void callback(char* topic, byte* payload, unsigned int length) {
  String mensagem = "";
  for (int i = 0; i < length; i++) {
    mensagem += (char)payload[i];
  }
  
  if (String(topic) == "ceplan/projeto_agua/comando") {
    if (mensagem == "LIGAR") {
      sistemaAtivo = 1;
      Serial.println("Comando Remoto: LIGAR");
    } else if (mensagem == "DESLIGAR") {
      sistemaAtivo = 0;
      Serial.println("Comando Remoto: DESLIGAR (Reset acionado)");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("A tentar ligar ao Broker MQTT...");
    String clientId = "ESP32Cliente-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("Ligado!");
      client.publish("ceplan/projeto_agua/status", "SISTEMA ONLINE");
      client.subscribe("ceplan/projeto_agua/comando");
    } else {
      Serial.print("Falhou, rc=");
      Serial.print(client.state());
      Serial.println(" A tentar novamente em 5 segundos...");
      delay(5000);
    }
  }
}

void setup() {
  pinMode(botao, INPUT_PULLDOWN);
  pinMode(sensor, INPUT_PULLDOWN);
  
  pinMode(ledLiga, OUTPUT);
  pinMode(motor, OUTPUT);
  pinMode(sirene, OUTPUT);
  pinMode(ledAlarme, OUTPUT);
  pinMode(ledNivel, OUTPUT);
  pinMode(ledBomba, OUTPUT);
  
  Serial.begin(115200); 
  setup_wifi(); 
  client.setServer(mqtt_server, mqtt_port); 
  client.setCallback(callback); 
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop(); 

  unsigned long agora = millis();
  
  // ==========================================
  // 1. LEITURA BOTÃO FÍSICO (Alterna o estado)
  // ==========================================
  if (digitalRead(botao) == HIGH) {
      sistemaAtivo = !sistemaAtivo; 
      delay(550);                  
  }

  // ==========================================
  // 2. LEITURA DO SENSOR BOIA
  // ==========================================
  int nivelBaixo = digitalRead(sensor); 
  // Acende o LED Amarelo localmente sempre que o nível estiver baixo
  digitalWrite(ledNivel, nivelBaixo); 

  // ==========================================
  // 3. MÁQUINA DE ESTADOS PRINCIPAL BLINDADA
  // ==========================================
  if (sistemaAtivo == 0) {
    // DESLIGADO GERAL / RESET DE FALHAS
    estadoMotor = 0;
    precisaEncher = 0;
    falhaPorTimeout = 0;
    estadoSirene = 0;
    piscaAlertaLED = 0;
    digitalWrite(ledAlarme, LOW);
  } 
  else if (falhaPorTimeout == 0) {
    // SISTEMA ATIVO E SEM FALHAS
    
    if (nivelBaixo == 1) { // VAZIO
       if (precisaEncher == 0) {
          precisaEncher = 1;
          tempoInicioBomba = agora; // Inicia cronômetro limpo!
       }
       estadoMotor = 1;
    } 
    else { // CHEIO
       if (precisaEncher == 1) { // Só aplica o delay se a bomba estava tentando encher
           delay(1000); // Filtro contra marola da água (executa apenas 1x)
           if (digitalRead(sensor) == 0) {
              precisaEncher = 0;
              estadoMotor = 0;
           }
       } else {
           estadoMotor = 0; // Mantém desligada
       }
    }

    // CHECAGEM DE SEGURANÇA (TIMEOUT CRÍTICO 60s)
    if (estadoMotor == 1 && (agora - tempoInicioBomba >= 30000)) {
       falhaPorTimeout = 1; // Trava o sistema!
       estadoMotor = 0;     // Corta a bomba!
       precisaEncher = 0;
       estadoSirene = 1;    // Toca a Sirene!
    }
  }

  // ==========================================
  // 4. ATUALIZAÇÃO DOS SINAIS FÍSICOS
  // ==========================================
  digitalWrite(ledLiga, sistemaAtivo);
  digitalWrite(motor, estadoMotor);
  digitalWrite(ledBomba, estadoMotor); // LED Verde 2 segue o motor
  digitalWrite(sirene, estadoSirene);

  // Efeito Pisca do Alarme Vermelho apenas se estiver em falha
  if (falhaPorTimeout == 1) {
    if (agora - tempoUltimoPiscaLED >= 500) {
      tempoUltimoPiscaLED = agora;
      piscaAlertaLED = !piscaAlertaLED;
      digitalWrite(ledAlarme, piscaAlertaLED);
    }
  }

  // ==========================================
  // 5. BLOCO DE PUBLICAÇÃO MQTT OTIMIZADO
  // ==========================================
  
  if (estadoMotor != ultimoEstadoMotor) {
    if (estadoMotor == 1) {
      client.publish("ceplan/projeto_agua/bomba", "LIGADA");
    } else {
      client.publish("ceplan/projeto_agua/bomba", "DESLIGADA");
    }
    ultimoEstadoMotor = estadoMotor;
    delay(20);     // <--- Pausa para o pacote sair
    client.loop(); // <--- Força a biblioteca a limpar o buffer
  }

  if (falhaPorTimeout != ultimaFalhaTimeout) {
    if (falhaPorTimeout == 1) {
      // Mensagem encurtada para não estourar o limite de tamanho da biblioteca
      client.publish("ceplan/projeto_agua/alarme", "FALHA: TIMEOUT EXCEDIDO");
    } else {
      client.publish("ceplan/projeto_agua/alarme", "NORMAL");
    }
    ultimaFalhaTimeout = falhaPorTimeout;
    delay(20);
    client.loop();
  }

  if (sistemaAtivo != ultimoEstadoSistema) {
    if (sistemaAtivo == 1) {
      client.publish("ceplan/projeto_agua/sistema", "ATIVO");
    } else {
      client.publish("ceplan/projeto_agua/sistema", "DESATIVADO");
    }
    ultimoEstadoSistema = sistemaAtivo;
    delay(20);
    client.loop();
  }
}