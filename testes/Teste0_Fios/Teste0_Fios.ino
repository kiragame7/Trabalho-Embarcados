/*
 * TESTE 0 - TESTADOR DE FIOS
 * Objetivo: descobrir quais fios estao bons antes de montar.
 *
 * Montagem (so 2 coisas):
 *   1. Buzzer: perninha comprida (+) no pino 4, a outra no GND.
 *   2. Nada mais! O fio a ser testado vai do pino 2 ate o GND.
 *
 * Como usar:
 *   - Encaixe uma ponta do fio no pino 2 e a outra ponta no GND.
 *     (Se o fio tiver ponta "femea", encaixe um pedacinho de outro fio
 *      ou uma perninha de componente dentro dela.)
 *   - Fio BOM: o buzzer apita continuo e o Monitor Serial diz "FIO OK".
 *   - Agora MEXA e dobre o fio, principalmente perto das pontas desfiadas.
 *     Se o apito falhar/picotar enquanto mexe = mau contato -> separar.
 *   - Nao apita nada = fio rompido -> descartar.
 *
 * O LED "L" da placa do Arduino tambem acende quando o fio esta bom.
 */

const byte PINO_TESTE  = 2;
const byte PINO_BUZZER = 4;
const byte PINO_LED    = 13;   // LED "L" da propria placa

bool estavaConectado = false;
unsigned int falhas = 0;

void setup() {
  Serial.begin(9600);
  pinMode(PINO_TESTE, INPUT_PULLUP);
  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_LED, OUTPUT);
  Serial.println(F("=== TESTADOR DE FIOS ==="));
  Serial.println(F("Ligue o fio do pino 2 ate o GND."));
}

void loop() {
  bool conectado = (digitalRead(PINO_TESTE) == LOW);

  digitalWrite(PINO_LED, conectado ? HIGH : LOW);
  if (conectado) tone(PINO_BUZZER, 1000);
  else           noTone(PINO_BUZZER);

  if (conectado && !estavaConectado) {
    Serial.println(F("FIO OK - agora mexa nas pontas para ver se falha"));
  }
  if (!conectado && estavaConectado) {
    falhas++;
    Serial.print(F("Contato perdido (vezes: "));
    Serial.print(falhas);
    Serial.println(F(") - se voce nao tirou o fio, ele tem MAU CONTATO"));
  }
  estavaConectado = conectado;
  delay(5);
}
