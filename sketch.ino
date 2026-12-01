#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>

// Wi-Fi: no Wokwi use Wokwi-GUEST sem senha; no circuito real, a rede local.
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_SENHA = "";

const int BOTAO_1 = 25;
const int BOTAO_2 = 26;
const int LED_1 = 18;
const int LED_2 = 19;
const int MOTOR_STEP = 14;
const int MOTOR_DIR = 23;
const int MOTOR_ENABLE = 13;

// Calibrar na montagem: posicoes em passos completos e sentido da subida.
const long POSICAO_ANDAR_1 = 0;
const long POSICAO_ANDAR_2 = 1000;
const int SENTIDO_SUBIDA = HIGH;
const unsigned long INTERVALO_PASSO_US = 3000;

static_assert(POSICAO_ANDAR_2 > POSICAO_ANDAR_1, "Posicao do andar 2 deve ser maior que a do andar 1");
static_assert(SENTIDO_SUBIDA == HIGH || SENTIDO_SUBIDA == LOW, "Sentido deve ser HIGH ou LOW");
static_assert(INTERVALO_PASSO_US >= 10, "Intervalo entre passos deve ser de pelo menos 10 us");

const unsigned long DEBOUNCE_MS = 30;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

enum Estado { POSICAO_DESCONHECIDA, PARADO, MOVENDO };
enum ResultadoChamada { ACEITA, MESMO_ANDAR, OCUPADO, INDISPONIVEL, INVALIDA };

void atualizarInterface();
void pararMotor();
ResultadoChamada chamarAndar(int andar);
void processarChamada(int andar, bool ocupadaNaPressao, bool semReferenciaNaPressao);

Estado estado = POSICAO_DESCONHECIDA;
int andarAtual = 0;
int destino = 0;
long posicaoAtual = POSICAO_ANDAR_1;
long posicaoDestino = POSICAO_ANDAR_1;
unsigned long ultimoPasso = 0;

struct Botao {
  int pino;
  bool leituraAnterior = HIGH;
  bool estadoEstavel = HIGH;
  bool ocupadaNaPressao = false;
  bool semReferenciaNaPressao = false;
  unsigned long ultimaMudanca = 0;

  Botao(int pino) : pino(pino) {}

  bool pressionado() {
    bool leitura = digitalRead(pino);
    unsigned long agora = millis();
    if (leitura == LOW && estado == MOVENDO) {
      ocupadaNaPressao = true;
    }
    if (leitura == LOW && estado == POSICAO_DESCONHECIDA) {
      semReferenciaNaPressao = true;
    }
    if (leitura != leituraAnterior) {
      ultimaMudanca = agora;
      leituraAnterior = leitura;
    }
    if (leitura != estadoEstavel && agora - ultimaMudanca >= DEBOUNCE_MS) {
      estadoEstavel = leitura;
      if (estadoEstavel == LOW) return true;
    }
    if (leitura == HIGH && agora - ultimaMudanca >= DEBOUNCE_MS) {
      ocupadaNaPressao = false;
      semReferenciaNaPressao = false;
    }
    return false;
  }
};

Botao botao1 = { BOTAO_1 };
Botao botao2 = { BOTAO_2 };

void atualizarInterface() {
  digitalWrite(LED_1, estado == PARADO && andarAtual == 1 ? HIGH : LOW);
  digitalWrite(LED_2, estado == PARADO && andarAtual == 2 ? HIGH : LOW);

  display.clearBuffer();
  display.setFont(u8g2_font_6x12_tr);
  display.drawStr(0, 12, "Elevador");
  if (estado == PARADO) {
    display.drawStr(0, 32, andarAtual == 1 ? "Parado no andar 1" : "Parado no andar 2");
  } else if (estado == MOVENDO) {
    display.drawStr(0, 32, destino == 2 ? "Subindo para andar 2" : "Descendo para andar 1");
  } else {
    display.drawStr(0, 32, "Posicione no andar 1");
    display.drawStr(0, 48, "Confirme: Chamar 1");
  }
  display.sendBuffer();
}

void pararMotor() {
  digitalWrite(MOTOR_ENABLE, HIGH);
  digitalWrite(MOTOR_STEP, LOW);
}

ResultadoChamada chamarAndar(int andar) {
  if (andar != 1 && andar != 2) return INVALIDA;
  if (estado == MOVENDO) return OCUPADO;
  if (estado != PARADO) return INDISPONIVEL;
  if (andar == andarAtual) return MESMO_ANDAR;

  destino = andar;
  posicaoDestino = andar == 1 ? POSICAO_ANDAR_1 : POSICAO_ANDAR_2;
  andarAtual = 0;
  estado = MOVENDO;
  digitalWrite(MOTOR_DIR, destino == 2 ? SENTIDO_SUBIDA : !SENTIDO_SUBIDA);
  digitalWrite(MOTOR_STEP, LOW);
  digitalWrite(MOTOR_ENABLE, LOW);
  ultimoPasso = micros();
  atualizarInterface();
  return ACEITA;
}

void processarChamada(int andar, bool ocupadaNaPressao, bool semReferenciaNaPressao) {
  ResultadoChamada resultado = semReferenciaNaPressao ? INDISPONIVEL :
                              ocupadaNaPressao ? OCUPADO : chamarAndar(andar);
  Serial.print("Chamada andar ");
  Serial.print(andar);
  Serial.print(": ");
  switch (resultado) {
    case ACEITA: Serial.println("aceita"); break;
    case MESMO_ANDAR: Serial.println("ja esta no andar"); break;
    case OCUPADO: Serial.println("recusada: ocupado"); break;
    case INDISPONIVEL: Serial.println("recusada: confirme a referencia"); break;
    case INVALIDA: Serial.println("recusada: andar invalido"); break;
  }
}

WebServer servidor(80);
bool servidorIniciado = false;

String estadoJson() {
  const char* nome = estado == PARADO ? "PARADO" : estado == MOVENDO ? "MOVENDO" : "SEM_REFERENCIA";
  return String("\"estado\":\"") + nome + "\",\"andar\":" + andarAtual + ",\"destino\":" + destino;
}

void responderEstado() {
  servidor.send(200, "application/json", "{" + estadoJson() + "}");
}

void responderChamada() {
  if (servidor.method() != HTTP_POST) {
    servidor.send(405, "application/json", "{\"resultado\":\"INVALIDA\"," + estadoJson() + "}");
    return;
  }
  int andar = servidor.hasArg("andar") ? servidor.arg("andar").toInt() : 0;
  ResultadoChamada resultado = chamarAndar(andar);
  const char* nome = resultado == ACEITA ? "ACEITA" :
                     resultado == MESMO_ANDAR ? "MESMO_ANDAR" :
                     resultado == OCUPADO ? "OCUPADO" :
                     resultado == INDISPONIVEL ? "INDISPONIVEL" : "INVALIDA";
  Serial.print("Chamada remota andar ");
  Serial.print(andar);
  Serial.print(": ");
  Serial.println(nome);
  servidor.send(resultado == INVALIDA ? 400 : 200, "application/json",
                String("{\"resultado\":\"") + nome + "\"," + estadoJson() + "}");
}

void setup() {
  digitalWrite(MOTOR_ENABLE, HIGH);
  pinMode(MOTOR_ENABLE, OUTPUT);
  pinMode(MOTOR_STEP, OUTPUT);
  pinMode(MOTOR_DIR, OUTPUT);
  pararMotor();
  pinMode(BOTAO_1, INPUT_PULLUP);
  pinMode(BOTAO_2, INPUT_PULLUP);
  pinMode(LED_1, OUTPUT);
  pinMode(LED_2, OUTPUT);
  Serial.begin(115200);
  Wire.begin(21, 22);
  display.begin();
  atualizarInterface();
  Serial.println("Posicione a cabine no andar 1 e pressione Chamar 1");
  servidor.on("/estado", HTTP_GET, responderEstado);
  servidor.on("/chamar", responderChamada);
  // Conexao assincrona: o controle local nao depende do Wi-Fi.
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!servidorIniciado) {
      servidor.begin();
      servidorIniciado = true;
      Serial.print("Servidor HTTP em http://");
      Serial.println(WiFi.localIP());
    }
    servidor.handleClient();
  }

  bool chamada1 = botao1.pressionado();
  bool chamada2 = botao2.pressionado();

  if (estado == POSICAO_DESCONHECIDA) {
    if (chamada2) processarChamada(2, false, true);
    if (chamada1) {
      posicaoAtual = POSICAO_ANDAR_1;
      andarAtual = 1;
      estado = PARADO;
      Serial.println("Referencia do andar 1 confirmada");
      atualizarInterface();
    }
    return;
  }

  if (estado == MOVENDO && micros() - ultimoPasso >= INTERVALO_PASSO_US) {
    ultimoPasso = micros();
    // Mantem o driver ativo por um intervalo apos o ultimo pulso.
    if (posicaoAtual == posicaoDestino) {
      pararMotor();
      andarAtual = destino;
      destino = 0;
      estado = PARADO;
      Serial.println("Chegou ao andar");
      atualizarInterface();
    } else {
      digitalWrite(MOTOR_STEP, HIGH);
      delayMicroseconds(5);
      digitalWrite(MOTOR_STEP, LOW);
      posicaoAtual += destino == 2 ? 1 : -1;
    }
  }

  if (chamada1) processarChamada(1, botao1.ocupadaNaPressao, botao1.semReferenciaNaPressao);
  if (chamada2) processarChamada(2, botao2.ocupadaNaPressao, botao2.semReferenciaNaPressao);
}
