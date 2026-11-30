/*
 * TESTE DO DISPLAY com a biblioteca hd44780 (autor: Bill Perry)
 * Ela descobre sozinha o endereco e a ligacao interna da plaquinha I2C.
 * Use quando o display acende mas so mostra retangulos.
 *
 * Ligacoes: GND->GND, VCC->5V, SDA->A4, SCL->A5
 * Monitor Serial: 9600
 */
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

hd44780_I2Cexp lcd;   // descobre o endereco e a ligacao sozinho

void setup() {
  Serial.begin(9600);
  int status = lcd.begin(16, 2);
  if (status != 0) {
    Serial.print("ERRO ao iniciar o display. Codigo: ");
    Serial.println(status);
    return;
  }
  Serial.println("Display iniciado com a biblioteca hd44780!");
  lcd.print("SmartAccess");
  lcd.setCursor(0, 1);
  lcd.print("Teste OK!");
}

void loop() {
}
