// smartaccess controle de acesso com rfid

#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <Servo.h>
#include <EEPROM.h>

// pinos
#define PINO_RFID_SS   10
#define PINO_RFID_RST  9
#define PINO_SERVO     3
#define PINO_BUZZER    4
#define PINO_LED_VERDE     5
#define PINO_LED_VERMELHO  6
#define PINO_BOTAO         7

// configuracoes
#define ANGULO_FECHADO  0
#define ANGULO_ABERTO   90
#define TEMPO_ABERTA    4000
#define MAX_TENTATIVAS  3
#define TEMPO_BLOQUEIO  30
#define TEMPO_ADMIN     15000
#define MAX_CARTOES     10

#define MSG_TITULO     "  SMARTACCESS"
#define MSG_AGUARDANDO "Aproxime cartao"
#define MSG_LIBERADO   "ACESSO LIBERADO"
#define MSG_BEM_VINDO  "Bem-vindo!"
#define MSG_NEGADO     "ACESSO NEGADO"

#define END_MARCA    0
#define END_CHEFE    1
#define END_QTD      5
#define END_CARTOES  6
#define MARCA        0xA5

MFRC522 rfid(PINO_RFID_SS, PINO_RFID_RST);
hd44780_I2Cexp lcd;
Servo trava;

byte uidLido[4];
byte uidChefe[4];
int tentativasErradas = 0;

void mostrarTela(const char* linha1, const char* linha2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(linha1);
  lcd.setCursor(0, 1);
  lcd.print(linha2);
}

void telaInicial() {
  mostrarTela(MSG_TITULO, MSG_AGUARDANDO);
}

void bipOk() {
  tone(PINO_BUZZER, 2000, 150);
}

void bipErro() {
  tone(PINO_BUZZER, 300, 500);
}

// leitura do chaveiro rfid
bool lerCartao() {
  if (!rfid.PICC_IsNewCardPresent()) return false;
  if (!rfid.PICC_ReadCardSerial()) return false;

  bool valido = (rfid.uid.size == 4);
  if (valido) {
    for (int i = 0; i < 4; i++) {
      uidLido[i] = rfid.uid.uidByte[i];
    }
  } else {
    Serial.println("Cartao com UID diferente de 4 bytes: nao suportado.");
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  return valido;
}

void imprimirUid(byte* uid) {
  for (int i = 0; i < 4; i++) {
    if (uid[i] < 0x10) Serial.print("0");
    Serial.print(uid[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

bool uidIgual(byte* a, byte* b) {
  for (int i = 0; i < 4; i++) {
    if (a[i] != b[i]) return false;
  }
  return true;
}

// memoria eeprom dos cadastros
int quantidadeCartoes() {
  return EEPROM.read(END_QTD);
}

int procurarCartao(byte* uid) {
  byte salvo[4];
  for (int pos = 0; pos < quantidadeCartoes(); pos++) {
    for (int i = 0; i < 4; i++) {
      salvo[i] = EEPROM.read(END_CARTOES + pos * 4 + i);
    }
    if (uidIgual(uid, salvo)) return pos;
  }
  return -1;
}

void cadastrarCartao(byte* uid) {
  int pos = quantidadeCartoes();
  for (int i = 0; i < 4; i++) {
    EEPROM.update(END_CARTOES + pos * 4 + i, uid[i]);
  }
  EEPROM.update(END_QTD, pos + 1);
}

void excluirCartao(int pos) {
  int ultimo = quantidadeCartoes() - 1;
  for (int i = 0; i < 4; i++) {
    byte valor = EEPROM.read(END_CARTOES + ultimo * 4 + i);
    EEPROM.update(END_CARTOES + pos * 4 + i, valor);
  }
  EEPROM.update(END_QTD, ultimo);
}

void lerChefe() {
  for (int i = 0; i < 4; i++) {
    uidChefe[i] = EEPROM.read(END_CHEFE + i);
  }
}

void configurarChefe() {
  mostrarTela("PRIMEIRO USO", "Passe o CHEFE");
  Serial.println("Memoria vazia. Encoste o chaveiro que sera o CHEFE.");

  while (!lerCartao()) {

  }

  for (int i = 0; i < 4; i++) {
    EEPROM.update(END_CHEFE + i, uidLido[i]);
  }
  EEPROM.update(END_QTD, 0);
  EEPROM.update(END_MARCA, MARCA);
  lerChefe();

  Serial.print("Chefe cadastrado: ");
  imprimirUid(uidChefe);
  bipOk();
  mostrarTela("CHEFE SALVO!", "");
  delay(2000);
}

void listarCartoes() {
  Serial.print("Chefe: ");
  imprimirUid(uidChefe);
  Serial.print("Cartoes cadastrados: ");
  Serial.println(quantidadeCartoes());
  byte uid[4];
  for (int pos = 0; pos < quantidadeCartoes(); pos++) {
    for (int i = 0; i < 4; i++) {
      uid[i] = EEPROM.read(END_CARTOES + pos * 4 + i);
    }
    Serial.print("  ");
    Serial.print(pos + 1);
    Serial.print(") ");
    imprimirUid(uid);
  }
}

void apagarTudo() {
  EEPROM.update(END_MARCA, 0);
  EEPROM.update(END_QTD, 0);
  Serial.println("Memoria apagada!");
  configurarChefe();
  telaInicial();
}

// acoes do sistema
void abrirPorta() {
  Serial.println("-> ACESSO LIBERADO");
  mostrarTela(MSG_LIBERADO, MSG_BEM_VINDO);
  digitalWrite(PINO_LED_VERDE, HIGH);
  bipOk();
  trava.write(ANGULO_ABERTO);

  delay(TEMPO_ABERTA);

  trava.write(ANGULO_FECHADO);
  digitalWrite(PINO_LED_VERDE, LOW);
  telaInicial();
}

void negarAcesso() {
  Serial.print("-> ACESSO NEGADO (tentativa ");
  Serial.print(tentativasErradas);
  Serial.println(")");

  mostrarTela(MSG_NEGADO, "");
  lcd.setCursor(0, 1);
  lcd.print("Tentativa ");
  lcd.print(tentativasErradas);
  lcd.print("/");
  lcd.print(MAX_TENTATIVAS);

  digitalWrite(PINO_LED_VERMELHO, HIGH);
  bipErro();
  delay(1500);
  digitalWrite(PINO_LED_VERMELHO, LOW);
  telaInicial();
}

void bloquear() {
  Serial.println("-> SISTEMA BLOQUEADO");
  tone(PINO_BUZZER, 200, 1500);
  mostrarTela("  BLOQUEADO!", "");

  for (int s = TEMPO_BLOQUEIO; s > 0; s--) {
    lcd.setCursor(0, 1);
    lcd.print("Aguarde ");
    lcd.print(s);
    lcd.print("s  ");
    digitalWrite(PINO_LED_VERMELHO, s % 2);
    delay(1000);
  }

  digitalWrite(PINO_LED_VERMELHO, LOW);
  tentativasErradas = 0;
  lerCartao();
  Serial.println("Bloqueio encerrado.");
  telaInicial();
}

void mostrarMenuAdmin() {
  mostrarTela("MODO ADMIN", "");
  lcd.setCursor(0, 1);
  lcd.print("Cadastrados: ");
  lcd.print(quantidadeCartoes());
}

void modoAdmin() {
  Serial.println("-> MODO ADMIN (novo = cadastra, cadastrado = exclui, chefe = sai)");
  bipOk();
  mostrarMenuAdmin();

  unsigned long inicio = millis();
  while (millis() - inicio < TEMPO_ADMIN) {
    if (lerCartao()) {
      Serial.print("Admin leu: ");
      imprimirUid(uidLido);

      if (uidIgual(uidLido, uidChefe)) {
        break;
      }

      int pos = procurarCartao(uidLido);
      if (pos >= 0) {
        excluirCartao(pos);
        Serial.println("Cartao EXCLUIDO");
        mostrarTela("CARTAO EXCLUIDO", "");
        bipErro();
      } else if (quantidadeCartoes() >= MAX_CARTOES) {
        Serial.println("Memoria cheia");
        mostrarTela("MEMORIA CHEIA", "");
        bipErro();
      } else {
        cadastrarCartao(uidLido);
        Serial.println("Cartao CADASTRADO");
        mostrarTela("CARTAO SALVO!", "");
        bipOk();
      }

      delay(1500);
      mostrarMenuAdmin();
      inicio = millis();
    }
  }

  Serial.println("Saindo do modo admin.");
  mostrarTela("SAINDO DO ADMIN", "");
  delay(1000);
  telaInicial();
}

void verificarSerial() {
  if (Serial.available() == 0) return;
  char comando = Serial.read();

  if (comando == 'L' || comando == 'l') {
    listarCartoes();
  } else if (comando == 'X' || comando == 'x') {
    apagarTudo();
  }
}

void verificarBotaoSaida() {
  if (digitalRead(PINO_BOTAO) == LOW) {
    delay(50);
    while (digitalRead(PINO_BOTAO) == LOW) {

    }
    Serial.println("Botao de saida apertado");
    abrirPorta();
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_LED_VERDE, OUTPUT);
  pinMode(PINO_LED_VERMELHO, OUTPUT);
  pinMode(PINO_BOTAO, INPUT_PULLUP);

  lcd.begin(16, 2);
  mostrarTela(MSG_TITULO, " Iniciando...");

  trava.attach(PINO_SERVO);
  trava.write(ANGULO_FECHADO);

  SPI.begin();
  rfid.PCD_Init();

  Serial.println("=== SmartAccess iniciado ===");
  Serial.println("Comandos: L = listar cartoes | X = apagar tudo");

  if (EEPROM.read(END_MARCA) != MARCA) {
    configurarChefe();
  }
  lerChefe();
  listarCartoes();

  delay(1000);
  telaInicial();
}

void loop() {
  verificarSerial();
  verificarBotaoSaida();

  if (!lerCartao()) return;

  Serial.print("Chaveiro lido: ");
  imprimirUid(uidLido);

  if (uidIgual(uidLido, uidChefe)) {
    modoAdmin();
  } else if (procurarCartao(uidLido) >= 0) {
    tentativasErradas = 0;
    abrirPorta();
  } else {
    tentativasErradas++;
    if (tentativasErradas >= MAX_TENTATIVAS) {
      bloquear();
    } else {
      negarAcesso();
    }
  }
}
