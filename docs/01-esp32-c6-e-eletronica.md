# ESP32-C6 e eletrônica

[Início](../README.md)

## A placa ESP32-C6-DevKitC-1

É o cérebro do aparelho: lê os sensores, decide o alarme, serve a página web e cuida da rede.

| Característica | Por que importa aqui |
|---|---|
| Processador RISC-V de 160 MHz, 512 KB de SRAM | sobra para página, MQTT e grupo ao mesmo tempo |
| Wi-Fi de 2,4 GHz | página web, MQTT e atualização sem cabo |
| ESP-NOW no mesmo rádio | os sensores conversam direto, sem servidor |
| ADC nos GPIO0 a GPIO6 | lê a tensão do MQ-135 |
| LED RGB na placa (GPIO8) e botão BOOT (GPIO9) | diagnóstico com a tampa aberta e resgate de acesso |

O C6 também tem Zigbee e Thread. O projeto usa Wi-Fi porque a página web e o MQTT dependem dele. Rodar Zigbee junto dividiria o mesmo rádio.

## Como as partes se ligam

```mermaid
flowchart LR
  F["Fonte 5 V / 2 A<br>jack P4"] --> P["Barramento 5 V<br>C3 e C4"]
  P --> E["ESP32-C6-DevKitC-1"]
  P --> M["MQ-135<br>gás"]
  P --> B["Buzzer ativo 5 V"]
  E -- "3,3 V" --> D["DHT22<br>temperatura e umidade"]
  M -- "AO, divisor R1/R2, GPIO6" --> E
  D -- "GPIO1" --> E
  E -- "GPIO2, R4, Q1" --> B
  E -- "GPIO3, R7" --> L["LED da tampa"]
```

## Esquema elétrico, revisão 4.4

![Esquema elétrico do Aurora Sensor, revisão 4.4](../hardware/esquema/Aurora_Sensor_esquema_rev4.4.png)

[Versão em PDF](../hardware/esquema/Aurora_Sensor_esquema_rev4.4.pdf)

## Pinos

| Função | GPIO | Conector | Circuito |
|---|---|---|---|
| MQ-135, saída AO | 6 | J1-5 | R1 20 kΩ e R2 10 kΩ, com C1 100 nF |
| DHT22, DATA | 1 | J1-8 | R3 10 kΩ para 3,3 V, com C2 100 nF |
| Buzzer | 2 | J1-12 | R4 1 kΩ, Q1 e D1; R5 10 kΩ segura desligado |
| LED da tampa | 3 | J1-13 | R7 330 Ω |
| LED RGB | 8 | na própria placa | diagnóstico |
| Botão BOOT | 9 | na própria placa | segurar 5 s apaga o Wi-Fi e volta à senha padrão |
| 5 V, GND, 3,3 V | | J1-14, J1-15, J1-1 | alimentação |

Não existe R6: ele saiu na revisão 4.3.

## Por que cada parte está ali

- **Divisor R1/R2.** O MQ-135 trabalha com 5 V e a saída dele pode chegar a 5 V. A ESP32 aceita no máximo 3,3 V. O divisor reduz para um terço, até 1,67 V. Ligar o AO direto no GPIO pode queimar a placa.
- **Transistor Q1.** O pino da ESP32 não fornece a corrente nem os 5 V do buzzer. O transistor faz a ligação e o pino só comanda.
- **Diodo D1.** Absorve o pico de tensão quando o buzzer desliga. A faixa fica no lado do +5 V.
- **C4 de 470 µF.** Segura os 5 V nos picos de corrente do Wi-Fi e do aquecedor do MQ-135.

## Placa perfurada 5 × 7 cm, versão 1.1

São 18 × 24 furos com ilhas separadas. As colunas vão de A a R e as linhas de 1 a 24.

| Frente (peças) | Traseira (solda) |
|---|---|
| ![Frente da placa com a posição das peças](../hardware/placa/Aurora_placa_frente.png) | ![Traseira da placa com as ligações](../hardware/placa/Aurora_placa_traseira.png) |

[PDF com frente, traseira, gabarito 1:1 e testes](../hardware/placa/Aurora_placa_5x7_montagem.pdf)

| Peça | Furos |
|---|---|
| Soquete J1 (lado do GPIO) | coluna J, linhas 6 a 21 |
| Soquete J3 | coluna A, linhas 6 a 21 |
| Jack P4 | Q14 = +5 V, R14 = GND |
| MQ-135 | P16 = AO, Q16 = 5 V, R16 = GND |
| DHT22 | L20 = DATA, L21 = GND, L22 = 3,3 V |
| LED | L2 = GND, L3 = LED (perna longa) |
| Buzzer | M12 = +, P12 = − |
| C4 | Q18 = +, Q20 = − |
| D1 | M9 = lado da faixa, P9 = outro lado |
| Q1 | P7 = coletor, P6 = base, P5 = emissor, face plana para a direita |

O arquivo `layout.json` guarda as mesmas posições contando a partir do zero: a linha 5 dele é a linha 6 do desenho.

## Trocas aceitas

| Peça | Pode usar | Atenção |
|---|---|---|
| BC547 | BC338 | mesma ordem de pernas (C, B, E). O PN2222A tem outra ordem: não use neste desenho |
| R1 de 20 kΩ | 22 kΩ | mude `DIVISOR` no programa para `(22.0f + 10.0f) / 10.0f` |
| Buzzer ativo | passivo de 5 V | desmarque "Buzzer ativo" na página |

Lista completa por sensor: [`hardware/BOM.csv`](../hardware/BOM.csv).
