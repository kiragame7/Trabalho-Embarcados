/*
 * ============================================================================
 *  DIAGNOSTICO SmartAccess
 *  Testa cada peca separadamente OU todas de uma vez, e diz qual falhou.
 * ============================================================================
 *
 *  Como usar:
 *   1. Envie este programa para o Arduino.
 *   2. Abra o Monitor Serial (lupa no canto superior direito), velocidade 9600.
 *   3. Digite um numero e aperte Enter:
 *
 *        0 = TESTE COMPLETO (testa tudo e mostra um resumo no final)
 *        1 = Display LCD
 *        2 = Leitor RFID (e le um chaveiro)
 *        3 = Servo
 *        4 = Buzzer
 *        5 = LEDs
 *        6 = Botao
 *        7 = Mostrar o menu de novo
 *
 *  Pode rodar com apenas ALGUMAS pecas ligadas: as que nao estiverem ligadas
 *  simplesmente aparecem como FALHOU no resumo.
 *
 *  Pinos (iguais ao programa final SmartAccess):
 *   LCD: SDA=A4, SCL=A5 | RFID: SDA=10, SCK=13, MOSI=11, MISO=12, RST=9, 3.3V
 *   Servo=3 | Buzzer=4 | LED verde=5 | LED vermelho=6 | Botao=7 (outro lado no GND)
 * ============================================================================
 */
#include <Wire.h>
#include <SPI.h>
#include <EEPROM.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

const byte PINO_RFID_SS      = 10;
const byte PINO_RFID_RST     = 9;
const byte PINO_SERVO        = 3;
const byte PINO_BUZZER       = 4;
const byte PINO_LED_VERDE    = 5;
const byte PINO_LED_VERMELHO = 6;
const byte PINO_BOTAO        = 7;

// LED RGB com a perninha comprida no 5V -> true. LEDs comuns -> false.
const bool LED_ANODO_COMUM = false;

// Marcador na EEPROM para detectar se o Arduino reiniciou durante o teste do servo
// (endereco 100 nao e usado pelo programa final).
const int  END_MARCA_SERVO = 100;
const byte MARCA_SERVO     = 0x5A;

enum Resultado { NAO_TESTADO, OK, FALHOU, OLHE };

MFRC522 leitor(PINO_RFID_SS, PINO_RFID_RST);
LiquidCrystal_I2C* lcd = nullptr;
Servo servo;

// ---------------------------------------------------------------------------
//  Utilitarios
// ---------------------------------------------------------------------------
void ligarLed(byte pino, bool ligado) {
  if (LED_ANODO_COMUM) ligado = !ligado;
  digitalWrite(pino, ligado ? HIGH : LOW);
}

void titulo(const __FlashStringHelper* texto) {
  Serial.println();
  Serial.println(F("----------------------------------------"));
  Serial.println(texto);
  Serial.println(F("----------------------------------------"));
}

void imprimirResultado(const __FlashStringHelper* nome, Resultado r) {
  Serial.print(F("  "));
  Serial.print(nome);
  switch (r) {
    case OK:     Serial.println(F("OK")); break;
    case FALHOU: Serial.println(F("FALHOU  <-- verificar")); break;
    case OLHE:   Serial.println(F("OLHE/ESCUTE se funcionou")); break;
    default:     Serial.println(F("nao testado")); break;
  }
}

void mostrarNoLcd(const char* linha1, const char* linha2) {
  if (lcd == nullptr) return;
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print(linha1);
  lcd->setCursor(0, 1);
  lcd->print(linha2);
}

void imprimirHex(byte valor) {
  if (valor < 0x10) Serial.print('0');
  Serial.print(valor, HEX);
}

void imprimirMenu() {
  Serial.println();
  Serial.println(F("========== DIAGNOSTICO SmartAccess =========="));
  Serial.println(F("Digite um numero e aperte Enter:"));
  Serial.println(F("  0 = TESTE COMPLETO (tudo + resumo)"));
  Serial.println(F("  1 = Display LCD"));
  Serial.println(F("  2 = Leitor RFID (e ler um chaveiro)"));
  Serial.println(F("  3 = Servo"));
  Serial.println(F("  4 = Buzzer"));
  Serial.println(F("  5 = LEDs"));
  Serial.println(F("  6 = Botao"));
  Serial.println(F("  7 = Mostrar este menu"));
  Serial.println(F("============================================="));
}

// ---------------------------------------------------------------------------
//  1. DISPLAY LCD
// ---------------------------------------------------------------------------
Resultado testarLcd() {
  titulo(F("[1] DISPLAY LCD (I2C)"));
  Serial.println(F("  Procurando aparelhos I2C..."));

  byte encontrado = 0;
  byte quantidade = 0;
  for (byte endereco = 1; endereco < 127; endereco++) {
    Wire.beginTransmission(endereco);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("  Encontrado no endereco 0x"));
      imprimirHex(endereco);
      Serial.println();
      if (encontrado == 0) encontrado = endereco;
      quantidade++;
    }
  }

  if (quantidade == 0) {
    Serial.println(F("  FALHOU: nenhum display encontrado."));
    Serial.println(F("  Confira: GND->GND, VCC->5V, SDA->A4, SCL->A5 (SDA/SCL trocados e o erro mais comum)."));
    return FALHOU;
  }

  if (lcd == nullptr) {
    lcd = new LiquidCrystal_I2C(encontrado, 16, 2);
    lcd->init();
  }
  lcd->backlight();
  char linha2[17];
  snprintf(linha2, sizeof(linha2), "LCD OK! 0x%02X", encontrado);
  mostrarNoLcd("DIAGNOSTICO", linha2);

  Serial.println(F("  OK: o display respondeu."));
  Serial.print(F("  Use no programa final: ENDERECO_LCD = 0x"));
  imprimirHex(encontrado);
  Serial.println();
  Serial.println(F("  OLHE a tela: deve aparecer 'DIAGNOSTICO / LCD OK!'."));
  Serial.println(F("  So tem luz e nenhuma letra? Gire o parafusinho do quadrado AZUL atras do display."));
  return OK;
}

// ---------------------------------------------------------------------------
//  2. LEITOR RFID
// ---------------------------------------------------------------------------
Resultado testarRfid(unsigned long esperarMs) {
  titulo(F("[2] LEITOR RFID RC522 (SPI)"));
  leitor.PCD_Init();
  delay(50);

  byte versao = leitor.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.print(F("  Versao do chip: 0x"));
  imprimirHex(versao);
  Serial.println();

  if (versao == 0x00 || versao == 0xFF) {
    Serial.println(F("  FALHOU: o leitor nao respondeu."));
    Serial.println(F("  Confira: SDA->10, SCK->13, MOSI->11, MISO->12, RST->9, GND->GND, 3.3V->3.3V."));
    mostrarNoLcd("RFID:", "FALHOU");
    return FALHOU;
  }
  Serial.println(F("  OK: o leitor respondeu (0x91/0x92 = original; outros valores = clone, funciona igual)."));

  if (esperarMs == 0) {
    mostrarNoLcd("RFID:", "OK");
    return OK;
  }

  Serial.print(F("  Encoste um chaveiro no leitor (aguardando "));
  Serial.print(esperarMs / 1000);
  Serial.println(F(" s)..."));
  mostrarNoLcd("RFID OK", "Encoste chaveiro");

  unsigned long inicio = millis();
  while (millis() - inicio < esperarMs) {
    if (leitor.PICC_IsNewCardPresent() && leitor.PICC_ReadCardSerial()) {
      Serial.print(F("  Chaveiro lido! UID ("));
      Serial.print(leitor.uid.size);
      Serial.print(F(" bytes): "));
      for (byte i = 0; i < leitor.uid.size; i++) {
        imprimirHex(leitor.uid.uidByte[i]);
        Serial.print(' ');
      }
      Serial.println();
      if (leitor.uid.size == 4) {
        Serial.print(F("  Formato para o codigo: {"));
        for (byte i = 0; i < 4; i++) {
          Serial.print(F("0x"));
          imprimirHex(leitor.uid.uidByte[i]);
          if (i < 3) Serial.print(F(", "));
        }
        Serial.println('}');
      } else {
        Serial.println(F("  ATENCAO: nao tem 4 bytes; o SmartAccess nao aceita este chaveiro."));
      }
      leitor.PICC_HaltA();
      leitor.PCD_StopCrypto1();
      mostrarNoLcd("RFID OK", "Chaveiro lido!");
      return OK;
    }
  }
  Serial.println(F("  Nenhum chaveiro lido. O chip responde, mas confira a antena:"));
  Serial.println(F("  encoste o chaveiro bem no CENTRO do desenho de ondas e tente de novo (opcao 2)."));
  mostrarNoLcd("RFID: chip OK", "Nao leu chaveiro");
  return OLHE;
}

// ---------------------------------------------------------------------------
//  3. SERVO
// ---------------------------------------------------------------------------
Resultado testarServo() {
  titulo(F("[3] SERVO MOTOR"));
  Serial.println(F("  O braco vai girar: 0 -> 90 -> 0 graus, duas vezes."));
  mostrarNoLcd("SERVO:", "girando...");

  EEPROM.update(END_MARCA_SERVO, MARCA_SERVO);   // se reiniciar no meio, saberemos
  servo.attach(PINO_SERVO);
  for (byte i = 0; i < 2; i++) {
    servo.write(0);
    delay(700);
    servo.write(90);
    delay(700);
  }
  servo.write(0);
  delay(700);
  servo.detach();
  EEPROM.update(END_MARCA_SERVO, 0x00);

  Serial.println(F("  OLHE: o braco girou e voltou? Se nao mexeu: confira laranja->3, vermelho->5V, marrom->GND."));
  Serial.println(F("  Tremeu muito? Pode faltar energia (veja o aviso no inicio, se aparecer)."));
  mostrarNoLcd("SERVO:", "girou?");
  return OLHE;
}

// ---------------------------------------------------------------------------
//  4. BUZZER
// ---------------------------------------------------------------------------
Resultado testarBuzzer() {
  titulo(F("[4] BUZZER"));
  Serial.println(F("  Tocando 3 bips: grave, medio e agudo..."));
  mostrarNoLcd("BUZZER:", "bip bip bip");
  pinMode(PINO_BUZZER, OUTPUT);
  tone(PINO_BUZZER, 400, 300);  delay(450);
  tone(PINO_BUZZER, 1000, 300); delay(450);
  tone(PINO_BUZZER, 2000, 300); delay(450);
  noTone(PINO_BUZZER);
  Serial.println(F("  ESCUTE: ouviu 3 bips? Se nao: confira perninha comprida (+) no 4 e a outra no GND."));
  return OLHE;
}

// ---------------------------------------------------------------------------
//  5. LEDs
// ---------------------------------------------------------------------------
Resultado testarLeds() {
  titulo(F("[5] LEDs"));
  pinMode(PINO_LED_VERDE, OUTPUT);
  pinMode(PINO_LED_VERMELHO, OUTPUT);

  Serial.println(F("  VERDE aceso por 1,5 s..."));
  mostrarNoLcd("LED:", "VERDE");
  ligarLed(PINO_LED_VERDE, true);
  ligarLed(PINO_LED_VERMELHO, false);
  delay(1500);

  Serial.println(F("  VERMELHO aceso por 1,5 s..."));
  mostrarNoLcd("LED:", "VERMELHO");
  ligarLed(PINO_LED_VERDE, false);
  ligarLed(PINO_LED_VERMELHO, true);
  delay(1500);

  ligarLed(PINO_LED_VERMELHO, false);
  Serial.println(F("  OLHE: acenderam na ordem certa? Nenhum acendeu? Perninha comprida para o lado do pino."));
  Serial.println(F("  Acenderam ao contrario (apagados quando deviam acender)? Mude LED_ANODO_COMUM para true."));
  return OLHE;
}

// ---------------------------------------------------------------------------
//  6. BOTAO
// ---------------------------------------------------------------------------
Resultado testarBotao(unsigned long esperarMs) {
  titulo(F("[6] BOTAO"));
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  delay(20);

  if (digitalRead(PINO_BOTAO) == LOW) {
    Serial.println(F("  FALHOU: o botao parece APERTADO sem ninguem apertar."));
    Serial.println(F("  Ligue as perninhas na DIAGONAL (uma no 7, a oposta no GND)."));
    return FALHOU;
  }

  Serial.print(F("  Aperte o botao 3 vezes (aguardando "));
  Serial.print(esperarMs / 1000);
  Serial.println(F(" s)..."));
  mostrarNoLcd("BOTAO:", "aperte 3 vezes");

  byte apertos = 0;
  bool anterior = HIGH;
  unsigned long inicio = millis();
  while (millis() - inicio < esperarMs && apertos < 3) {
    bool atual = digitalRead(PINO_BOTAO);
    if (atual == LOW && anterior == HIGH) {
      apertos++;
      Serial.print(F("  Aperto "));
      Serial.println(apertos);
      tone(PINO_BUZZER, 1500, 60);
    }
    anterior = atual;
    delay(30);   // debounce simples (so no teste)
  }

  if (apertos == 0) {
    Serial.println(F("  FALHOU: nenhum aperto detectado. Confira: um lado no 7, lado oposto (diagonal) no GND."));
    Serial.println(F("  Sem botao? Encoste um fio do pino 7 num fio do GND: conta como aperto."));
    return FALHOU;
  }
  Serial.println(F("  OK: o botao funciona."));
  mostrarNoLcd("BOTAO:", "OK");
  return OK;
}

// ---------------------------------------------------------------------------
//  0. TESTE COMPLETO
// ---------------------------------------------------------------------------
void testeCompleto() {
  titulo(F("TESTE COMPLETO - acompanhe a tela, o servo, o som e os LEDs"));
  Resultado rLcd    = testarLcd();
  Resultado rRfid   = testarRfid(8000);
  Resultado rServo  = testarServo();
  Resultado rBuzzer = testarBuzzer();
  Resultado rLeds   = testarLeds();
  Resultado rBotao  = testarBotao(8000);

  Serial.println();
  Serial.println(F("================ RESUMO ================"));
  imprimirResultado(F("Display LCD ..... "), rLcd);
  imprimirResultado(F("Leitor RFID ..... "), rRfid);
  imprimirResultado(F("Servo ........... "), rServo);
  imprimirResultado(F("Buzzer .......... "), rBuzzer);
  imprimirResultado(F("LEDs ............ "), rLeds);
  imprimirResultado(F("Botao ........... "), rBotao);
  Serial.println(F("========================================"));
  Serial.println(F("FALHOU = o Arduino nao conseguiu falar com a peca: confira os fios dela."));
  Serial.println(F("OLHE/ESCUTE = o Arduino nao tem como saber sozinho; confirme com os olhos/ouvidos."));

  if (rLcd == OK) {
    char linha2[17];
    snprintf(linha2, sizeof(linha2), "LCD%c RFID%c BT%c",
             rLcd == OK ? '+' : 'X', rRfid == FALHOU ? 'X' : '+', rBotao == OK ? '+' : 'X');
    mostrarNoLcd("RESUMO (+=ok)", linha2);
  }
  imprimirMenu();
}

// ---------------------------------------------------------------------------
//  SETUP / LOOP
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);
  pinMode(PINO_LED_VERDE, OUTPUT);
  pinMode(PINO_LED_VERMELHO, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  ligarLed(PINO_LED_VERDE, false);
  ligarLed(PINO_LED_VERMELHO, false);

  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);   // evita travar se os fios do display estiverem errados
#endif
  SPI.begin();

  if (EEPROM.read(END_MARCA_SERVO) == MARCA_SERVO) {
    EEPROM.update(END_MARCA_SERVO, 0x00);
    Serial.println();
    Serial.println(F("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"));
    Serial.println(F("! O ARDUINO REINICIOU DURANTE O TESTE DO SERVO!"));
    Serial.println(F("! O USB nao esta dando energia suficiente para o servo."));
    Serial.println(F("! Solucao: alimentar o servo com pilhas/fonte 5V separada,"));
    Serial.println(F("! ligando o GND da fonte junto com o GND do Arduino."));
    Serial.println(F("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"));
  }

  imprimirMenu();
}

void loop() {
  if (Serial.available() == 0) return;
  char c = Serial.read();

  switch (c) {
    case '0': testeCompleto(); break;
    case '1': testarLcd(); break;
    case '2': testarRfid(15000); break;
    case '3': testarServo(); break;
    case '4': testarBuzzer(); break;
    case '5': testarLeds(); break;
    case '6': testarBotao(15000); break;
    case '7': imprimirMenu(); break;
    default:  break;   // ignora Enter, espacos etc.
  }
}
