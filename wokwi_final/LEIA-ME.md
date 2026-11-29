# SmartAccess no Wokwi: versão final (plano B da apresentação)

Use esta pasta se a apresentação for feita no simulador. Ela tem o programa final **com botão e
LEDs funcionando**.

| Arquivo | Vai para a aba do Wokwi |
|---|---|
| `sketch.ino` | `sketch.ino` |
| `diagram.json` | `diagram.json` |
| `libraries.txt` | `libraries.txt` (ou instalar pelo Library Manager: **LiquidCrystal I2C** e **Servo**) |

## Montar no Wokwi (5 minutos)

1. Acesse **wokwi.com**, faça login e clique em **New Project → Arduino Uno**.
2. Aba **`sketch.ino`**: apague tudo e cole o conteúdo de `wokwi_final/sketch.ino`.
3. Aba **`diagram.json`**: apague tudo e cole o conteúdo de `wokwi_final/diagram.json`.
   O circuito aparece montado.
4. Clique na setinha ao lado das abas → **New file** → nome `libraries.txt` → cole o conteúdo de
   `wokwi_final/libraries.txt`. (Ou use o **Library Manager** e adicione `LiquidCrystal I2C` e `Servo`.)
5. Clique em **Save** (salvar) para guardar o projeto na sua conta e ter um link.
6. Clique no **▶** verde.

## Controles

| Botão | Tecla | Representa |
|---|---|---|
| 🔵 Azul | `1` | Encostar o chaveiro do **CHEFE** |
| 🟢 Verde | `2` | Encostar o **chaveiro 1** |
| ⚪ Cinza | `3` | Encostar o **chaveiro 2** |
| 🟡 Amarelo | `S` | **Botão de saída** (abre a porta por dentro) |

As teclas funcionam depois de clicar uma vez no simulador.
Monitor Serial: `L` = listar cadastrados, `X` = apagar tudo.

> O Wokwi apaga a EEPROM toda vez que a simulação reinicia. Por isso, **sempre que der ▶**,
> a tela pede **"Passe o CHEFE"**: aperte o botão **azul**.

## Roteiro da demonstração (2 minutos)

| # | Ação | O que acontece |
|---:|---|---|
| 1 | ▶ e botão **azul** | "PRIMEIRO USO" → "CHEFE SALVO!" |
| 2 | **Verde** | "ACESSO NEGADO / Tentativa 1/3", LED vermelho, bip grave |
| 3 | **Azul** → **Verde** → **Azul** | "MODO ADMIN" → "CARTAO SALVO!" → sai do admin |
| 4 | **Verde** | "ACESSO LIBERADO", LED verde, servo gira 90° e volta após 4 s |
| 5 | **Cinza** 3 vezes (esperar a tela voltar entre elas) | "BLOQUEADO!" com contagem de 30 s, LED vermelho piscando |
| 6 | Após o bloqueio, **amarelo** | Botão de saída: a porta abre |
| 7 | **Azul** → **Verde** → **Azul** | "CARTAO EXCLUIDO": o verde volta a ser negado |

## Diferença para a montagem física

Só a leitura do chaveiro muda: na simulação são botões (`A0`, `A1`, `A2`); na montagem física é o
leitor RFID RC522 (SPI). O programa físico é o `firmware/SmartAccess_Final/SmartAccess_Final.ino`.
