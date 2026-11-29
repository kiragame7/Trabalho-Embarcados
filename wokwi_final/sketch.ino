/*
  =====================================================================
   PROJETO FINAL - SISTEMAS EMBARCADOS
   SmartAccess: controle de acesso com RFID  -  VERSAO SIMULACAO (WOKWI)

   Alunos: ______________________ e ______________________
   Professor: Cleber Lourenco Izidoro
  =====================================================================

   ATENCAO: o Wokwi nao tem o leitor RFID RC522.
   Por isso, na simulacao, cada BOTAO representa "encostar um chaveiro":
     - botao AZUL  = chaveiro do CHEFE     (UID AA BB CC DD)
     - botao VERDE = chaveiro 1            (UID 11 22 33 44)
     - botao CINZA = chaveiro 2            (UID 55 66 77 88)
   O botao AMARELO e o BOTAO DE SAIDA (abre a porta por dentro).
   O resto do programa e igual ao da montagem fisica.

   SITUACAO-PROBLEMA
   Laboratorios e salas restritas usam chaves fisicas, que podem ser
   perdidas ou copiadas, e nao da para saber quem tem permissao.
   O SmartAccess libera a porta somente para chaveiros RFID cadastrados.

   COMO FUNCIONA
   - Chaveiro cadastrado    -> "ACESSO LIBERADO", LED verde, bip agudo, trava abre 4 s
   - Chaveiro desconhecido  -> "ACESSO NEGADO", LED vermelho, bip grave
   - 3 erros seguidos       -> sistema bloqueado por 30 s (contagem no display)
   - Chaveiro do CHEFE      -> modo administrador:
        * chaveiro novo          = CADASTRA
        * chaveiro ja cadastrado = EXCLUI
        * chaveiro do chefe      = sai do modo administrador
   - Botao de saida         -> abre a porta por dentro
   - Na primeira vez que liga, o primeiro chaveiro lido vira o CHEFE.
   - Os cadastros ficam salvos na EEPROM.

   REQUISITOS DO TRABALHO
   - Entradas digitais : botao de saida (pino 7) + leitura dos chaveiros
   - Saidas digitais   : LED verde (5), LED vermelho (6), buzzer (4), servo (3)
   - Display           : LCD 16x2 com modulo I2C
   - Recurso novo      : leitor RFID (SPI, na montagem fisica), LCD I2C,
                         servo motor e memoria EEPROM

   MONITOR SERIAL (9600): digite L = listar cartoes | X = apagar tudo
  =====================================================================
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <EEPROM.h>

// ---------------- PINOS ----------------
#define PINO_SERVO         3
#define PINO_BUZZER        4
#define PINO_LED_VERDE     5
#define PINO_LED_VERMELHO  6
#define PINO_BOTAO         7    // botao de saida

// botoes que simulam os chaveiros (so na simulacao)
#define PINO_CHAVEIRO_CHEFE  A0
#define PINO_CHAVEIRO_1      A1
#define PINO_CHAVEIRO_2      A2

// ---------------- CONFIGURACOES ----------------
#define ENDERECO_LCD    0x27
#define ANGULO_FECHADO  0      // posicao do servo com a porta trancada
#define ANGULO_ABERTO   90     // posicao do servo com a porta aberta
#define TEMPO_ABERTA    4000   // tempo que a porta fica aberta (ms)
#define MAX_TENTATIVAS  3      // erros seguidos ate bloquear
#define TEMPO_BLOQUEIO  30     // tempo de bloqueio (segundos)
#define TEMPO_ADMIN     15000  // modo admin sai sozinho apos 15 s sem uso (ms)
#define MAX_CARTOES     10     // quantidade maxima de chaveiros cadastrados

// ---------------- MENSAGENS (max. 16 letras, sem acento) ----------------
#define MSG_TITULO     "  SMARTACCESS"
#define MSG_AGUARDANDO "Aproxime cartao"
#define MSG_LIBERADO   "ACESSO LIBERADO"
#define MSG_BEM_VINDO  "Bem-vindo!"
#define MSG_NEGADO     "ACESSO NEGADO"

// ---------------- MAPA DA EEPROM ----------------
// endereco 0      : marca (indica que a memoria ja foi configurada)
// enderecos 1 a 4 : numero (UID) do chaveiro do chefe
// endereco 5      : quantidade de chaveiros cadastrados
// endereco 6 em diante: chaveiros cadastrados (4 bytes cada)
#define END_MARCA    0
#define END_CHEFE    1
#define END_QTD      5
#define END_CARTOES  6
#define MARCA        0xA5

// numeros (UID) dos chaveiros simulados
byte UID_SIM_CHEFE[4] = {0xAA, 0xBB, 0xCC, 0xDD};
byte UID_SIM_1[4]     = {0x11, 0x22, 0x33, 0x44};
byte UID_SIM_2[4]     = {0x55, 0x66, 0x77, 0x88};

// ---------------- OBJETOS ----------------
LiquidCrystal_I2C lcd(ENDERECO_LCD, 16, 2);
Servo trava;

// ---------------- VARIAVEIS GLOBAIS ----------------
byte uidLido[4];          // numero do ultimo chaveiro lido
byte uidChefe[4];         // numero do chaveiro do chefe
int tentativasErradas = 0;


// =====================================================================
//  DISPLAY E SOM
// =====================================================================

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
  tone(PINO_BUZZER, 2000, 150);   // agudo e curto
}

void bipErro() {
  tone(PINO_BUZZER, 300, 500);    // grave e longo
}


// =====================================================================
//  BOTOES
// =====================================================================

// Retorna true se o botao foi apertado (espera soltar para nao repetir)
bool botaoApertado(int pino) {
  if (digitalRead(pino) == LOW) {     // INPUT_PULLUP: apertado = LOW
    delay(50);                        // debounce simples
    while (digitalRead(pino) == LOW) {
      // espera soltar o botao
    }
    return true;
  }
  return false;
}


// =====================================================================
//  LEITURA DO CHAVEIRO (na simulacao: botoes)
// =====================================================================

void copiarUid(byte* destino, byte* origem) {
  for (int i = 0; i < 4; i++) {
    destino[i] = origem[i];
  }
}

// Retorna true quando um chaveiro foi lido. O numero fica em uidLido.
bool lerCartao() {
  if (botaoApertado(PINO_CHAVEIRO_CHEFE)) {
    copiarUid(uidLido, UID_SIM_CHEFE);
    return true;
  }
  if (botaoApertado(PINO_CHAVEIRO_1)) {
    copiarUid(uidLido, UID_SIM_1);
    return true;
  }
  if (botaoApertado(PINO_CHAVEIRO_2)) {
    copiarUid(uidLido, UID_SIM_2);
    return true;
  }
  return false;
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


// =====================================================================
//  MEMORIA EEPROM
// =====================================================================

int quantidadeCartoes() {
  return EEPROM.read(END_QTD);
}

// Procura o chaveiro na lista. Retorna a posicao ou -1 se nao achar.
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

// Exclui copiando o ultimo da lista para a posicao apagada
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

// Primeira vez que liga: o primeiro chaveiro lido vira o chefe
void configurarChefe() {
  mostrarTela("PRIMEIRO USO", "Passe o CHEFE");
  Serial.println("Memoria vazia. Aperte o botao AZUL (chaveiro do CHEFE).");

  while (!lerCartao()) {
    // espera ate alguem encostar um chaveiro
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


// =====================================================================
//  ACOES DO SISTEMA
// =====================================================================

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

  // contagem regressiva no display
  for (int s = TEMPO_BLOQUEIO; s > 0; s--) {
    lcd.setCursor(0, 1);
    lcd.print("Aguarde ");
    lcd.print(s);
    lcd.print("s  ");
    digitalWrite(PINO_LED_VERMELHO, s % 2);   // LED pisca
    delay(1000);
  }

  digitalWrite(PINO_LED_VERMELHO, LOW);
  tentativasErradas = 0;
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
    digitalWrite(PINO_LED_VERDE, (millis() / 300) % 2);   // LED verde pisca no admin

    if (lerCartao()) {
      Serial.print("Admin leu: ");
      imprimirUid(uidLido);

      if (uidIgual(uidLido, uidChefe)) {
        break;   // chefe de novo: sai do modo admin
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
      inicio = millis();   // reinicia o tempo do modo admin
    }
  }

  digitalWrite(PINO_LED_VERDE, LOW);
  Serial.println("Saindo do modo admin.");
  mostrarTela("SAINDO DO ADMIN", "");
  delay(1000);
  telaInicial();
}

// Comandos pelo Monitor Serial
void verificarSerial() {
  if (Serial.available() == 0) return;
  char comando = Serial.read();

  if (comando == 'L' || comando == 'l') {
    listarCartoes();
  } else if (comando == 'X' || comando == 'x') {
    apagarTudo();
  }
}

// Botao de saida: abre a porta por dentro
void verificarBotaoSaida() {
  if (botaoApertado(PINO_BOTAO)) {
    Serial.println("Botao de saida apertado");
    abrirPorta();
  }
}


// =====================================================================
//  SETUP E LOOP
// =====================================================================

void setup() {
  Serial.begin(9600);

  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_LED_VERDE, OUTPUT);
  pinMode(PINO_LED_VERMELHO, OUTPUT);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  pinMode(PINO_CHAVEIRO_CHEFE, INPUT_PULLUP);
  pinMode(PINO_CHAVEIRO_1, INPUT_PULLUP);
  pinMode(PINO_CHAVEIRO_2, INPUT_PULLUP);

  lcd.init();
  lcd.backlight();
  mostrarTela(MSG_TITULO, " Iniciando...");

  trava.attach(PINO_SERVO);
  trava.write(ANGULO_FECHADO);

  Serial.println("=== SmartAccess iniciado (SIMULACAO) ===");
  Serial.println("Botoes: AZUL = chefe | VERDE = chaveiro 1 | CINZA = chaveiro 2 | AMARELO = saida");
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

  if (!lerCartao()) return;   // nenhum chaveiro: volta ao inicio do loop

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
