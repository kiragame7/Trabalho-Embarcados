# Estratégia de testes: montar sem se perder

## A ideia: "acrescenta, testa tudo, segue"

1. Ligue **uma peça**.
2. Rode o **Diagnóstico** (`testes/Diagnostico/Diagnostico.ino`), opção **0 (teste completo)**.
3. A peça nova deu **OK**? Então **deixe ela ligada** e acrescente a próxima.
4. Deu **FALHOU**? O problema está **na última peça que você ligou**: confira só os fios dela.

Como o teste completo roda **tudo de novo** a cada peça, ele também avisa se a peça nova
**estragou uma que já funcionava** (fio esbarrado, mau contato, curto).

## Ordem recomendada

| Ordem | Peça | Opção do diagnóstico | O que esperar |
|---:|---|---|---|
| 0 | Fios (antes de tudo) | `Teste0_Fios` | Separar fios bons dos ruins |
| 1 | Energia da protoboard (5V e GND) | - | - |
| 2 | **Display** | 1 | "OK" + endereço (anotar!) |
| 3 | **Leitor RFID** | 2 | "OK" + número de cada chaveiro (anotar!) |
| 4 | **Buzzer** | 4 | 3 bips |
| 5 | **Servo** | 3 | Braço gira e volta |
| 6 | LEDs (opcional) | 5 | Verde e depois vermelho |
| 7 | Botão (opcional) | 6 | Conta os apertos |
| 8 | **Tudo junto** | 0 | Resumo sem nenhum FALHOU |
| 9 | Programa final | - | `SmartAccess.ino` com `MODO_SIMULACAO 0` |

O display entra primeiro porque, a partir daí, o próprio diagnóstico também mostra os
resultados na telinha.

## Como ler o resultado

| Resultado | Significa |
|---|---|
| **OK** | O Arduino conversou com a peça e ela respondeu |
| **FALHOU** | O Arduino não conseguiu falar com a peça: **confira os fios dela** |
| **OLHE/ESCUTE** | O Arduino não tem como saber sozinho (ex.: se o servo girou); confirme com os olhos ou ouvidos |

O diagnóstico também detecta **se o Arduino reiniciou durante o teste do servo**: na próxima
inicialização aparece um aviso de **falta de energia**.

## E se der erro depois de tudo montado?

1. Carregue o **Diagnóstico** e rode a opção **0**: o resumo aponta a peça.
2. Ainda assim não achou? Com o Arduino ligado, **mexa devagar em cada fio** daquela peça.
3. Último recurso: **desligue as peças uma a uma** até o problema sumir.

> O programa final também se testa sozinho ao ligar: se o leitor RFID não responder, a tela
> mostra **"ERRO NO RFID"**.
