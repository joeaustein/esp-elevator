#include <Wire.h>
#include <U8g2lib.h>

const int BOTAO_1 = 25;
const int BOTAO_2 = 26;
const int SENSOR_1 = 32;
const int SENSOR_2 = 33;
const int LED_1 = 18;
const int LED_2 = 19;
const int MOTOR_STEP = 14;
const int MOTOR_DIR = 23;
const int MOTOR_ENABLE = 13;

const unsigned long DEBOUNCE_MS = 30;
const unsigned long PERDA_SENSOR_MS = 100;
const unsigned long TEMPO_MAXIMO_MS = 20000;
const unsigned long INTERVALO_PASSO_US = 3000;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

enum Estado { POSICAO_DESCONHECIDA, PARADO, MOVENDO, FALHA };
enum ResultadoChamada { ACEITA, MESMO_ANDAR, OCUPADO, INDISPONIVEL, INVALIDA };

void atualizarInterface();
void pararMotor();
void registrarFalha(const char *mensagem);
ResultadoChamada chamarAndar(int andar);
void processarChamada(int andar, bool ocupadaNaPressao);

Estado estado = POSICAO_DESCONHECIDA;
int andarAtual = 0;
int destino = 0;
unsigned long inicioViagem = 0;
unsigned long ultimoPasso = 0;
unsigned long inicioPerdaSensor = 0;
bool sensorEmPerda = false;
const char *mensagemFalha = "";

struct Botao {
  int pino;
  bool leituraAnterior = HIGH;
  bool estadoEstavel = HIGH;
  bool ocupadaNaPressao = false;
  unsigned long ultimaMudanca = 0;

  Botao(int pino) : pino(pino) {}

  bool pressionado() {
    bool leitura = digitalRead(pino);
    unsigned long agora = millis();
    if (leitura == LOW && estado == MOVENDO) {
      ocupadaNaPressao = true;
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
  } else if (estado == FALHA) {
    display.drawStr(0, 32, "FALHA");
    display.drawStr(0, 48, mensagemFalha);
  } else {
    display.drawStr(0, 32, "Posicao desconhecida");
    display.drawStr(0, 48, "Verifique os sensores");
  }
  display.sendBuffer();
}

void pararMotor() {
  digitalWrite(MOTOR_ENABLE, HIGH);
  digitalWrite(MOTOR_STEP, LOW);
}

void registrarFalha(const char *mensagem) {
  pararMotor();
  estado = FALHA;
  andarAtual = 0;
  destino = 0;
  mensagemFalha = mensagem;
  Serial.print("Falha: ");
  Serial.println(mensagem);
  atualizarInterface();
}

ResultadoChamada chamarAndar(int andar) {
  if (andar != 1 && andar != 2) return INVALIDA;
  if (estado == MOVENDO) return OCUPADO;
  if (estado != PARADO) return INDISPONIVEL;
  if (digitalRead(andarAtual == 1 ? SENSOR_1 : SENSOR_2) != LOW) return INDISPONIVEL;
  if (digitalRead(andarAtual == 1 ? SENSOR_2 : SENSOR_1) == LOW) return INDISPONIVEL;
  if (andar == andarAtual) return MESMO_ANDAR;

  destino = andar;
  andarAtual = 0;
  estado = MOVENDO;
  digitalWrite(MOTOR_DIR, destino == 2 ? HIGH : LOW);
  digitalWrite(MOTOR_STEP, LOW);
  digitalWrite(MOTOR_ENABLE, LOW);
  inicioViagem = millis();
  ultimoPasso = micros();
  atualizarInterface();
  return ACEITA;
}

void processarChamada(int andar, bool ocupadaNaPressao) {
  ResultadoChamada resultado = ocupadaNaPressao ? OCUPADO : chamarAndar(andar);
  Serial.print("Chamada andar ");
  Serial.print(andar);
  Serial.print(": ");
  switch (resultado) {
    case ACEITA:
      Serial.println("aceita");
      Serial.print("Aguardando sensor do andar ");
      Serial.println(destino);
      break;
    case MESMO_ANDAR: Serial.println("ja esta no andar"); break;
    case OCUPADO: Serial.println("recusada: ocupado"); break;
    case INDISPONIVEL: Serial.println("recusada: posicao desconhecida ou falha"); break;
    case INVALIDA: Serial.println("recusada: andar invalido"); break;
  }
}

void setup() {
  digitalWrite(MOTOR_ENABLE, HIGH);
  pinMode(MOTOR_ENABLE, OUTPUT);
  pinMode(MOTOR_STEP, OUTPUT);
  pinMode(MOTOR_DIR, OUTPUT);
  pararMotor();
  pinMode(BOTAO_1, INPUT_PULLUP);
  pinMode(BOTAO_2, INPUT_PULLUP);
  pinMode(SENSOR_1, INPUT_PULLUP);
  pinMode(SENSOR_2, INPUT_PULLUP);
  pinMode(LED_1, OUTPUT);
  pinMode(LED_2, OUTPUT);
  Serial.begin(115200);
  Wire.begin(21, 22);
  display.begin();
  atualizarInterface();
}

void loop() {
  bool chamada1 = botao1.pressionado();
  bool chamada2 = botao2.pressionado();
  bool sensor1 = digitalRead(SENSOR_1) == LOW;
  bool sensor2 = digitalRead(SENSOR_2) == LOW;

  if (estado != FALHA && sensor1 && sensor2) {
    registrarFalha("Sensores conflitantes");
  } else if (estado == POSICAO_DESCONHECIDA && (sensor1 || sensor2)) {
    andarAtual = sensor1 ? 1 : 2;
    estado = PARADO;
    sensorEmPerda = false;
    Serial.println("Posicao identificada");
    atualizarInterface();
  } else if (estado == PARADO) {
    bool sensorAtual = andarAtual == 1 ? sensor1 : sensor2;
    if (!sensorAtual) {
      if (!sensorEmPerda) {
        inicioPerdaSensor = millis();
        sensorEmPerda = true;
      } else if (millis() - inicioPerdaSensor >= PERDA_SENSOR_MS) {
        registrarFalha("Sensor liberado");
      }
    } else {
      sensorEmPerda = false;
    }
  } else if (estado == MOVENDO) {
    bool chegou = destino == 1 ? sensor1 : sensor2;
    if (chegou) {
      pararMotor();
      andarAtual = destino;
      destino = 0;
      estado = PARADO;
      sensorEmPerda = false;
      Serial.println("Chegou ao andar");
      atualizarInterface();
    } else if (millis() - inicioViagem >= TEMPO_MAXIMO_MS) {
      Serial.print("Sensor do andar ");
      Serial.print(destino);
      Serial.println(" nao detectado durante a viagem");
      registrarFalha("Tempo esgotado");
    } else if (micros() - ultimoPasso >= INTERVALO_PASSO_US) {
      ultimoPasso = micros();
      digitalWrite(MOTOR_STEP, HIGH);
      delayMicroseconds(5);
      digitalWrite(MOTOR_STEP, LOW);
    }
  }

  if (chamada1) processarChamada(1, botao1.ocupadaNaPressao);
  if (chamada2) processarChamada(2, botao2.ocupadaNaPressao);
}
