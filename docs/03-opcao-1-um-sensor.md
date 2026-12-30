# Opção 1: um sensor, passo a passo

[Início](../README.md)

Ao final você terá um aparelho na parede, com página web e alarme próprio. Não precisa de servidor.

**Você vai precisar de:** as peças da [lista de materiais](../hardware/BOM.csv), ferro de solda, multímetro, impressora 3D e um computador com cabo USB.

## 1. Preparar o Arduino IDE

1. Em **Arquivo > Preferências**, adicione este endereço ao gerenciador de placas:

   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. No **Gerenciador de placas**, instale **esp32 by Espressif Systems** (3.3.13 ou 4.0.0).
3. No **Gerenciador de bibliotecas**, instale:

   | Biblioteca | Versão testada |
   |---|---|
   | ArduinoJson | 7.4.2 |
   | PubSubClient | 2.8 |
   | DHT sensor library (Adafruit) | 1.4.7 |
   | Adafruit Unified Sensor | 1.2.0 |

## 2. Gravar o programa

Faça isto com a **ESP32 fora da placa** e sem a fonte de 5 V.

1. Baixe o repositório e abra `firmware/AuroraSensor/AuroraSensor.ino`. Os três arquivos precisam ficar na mesma pasta.
2. Escolha a placa **ESP32C6 Dev Module**.
3. Em **Partition Scheme**, escolha **Minimal SPIFFS (1.9MB APP with OTA)**. Sem isso o programa não cabe.
4. Conecte o cabo na porta USB marcada **UART**, escolha a porta e grave.
5. Abra o monitor serial em 115200. Deve aparecer `Aurora Sensor V1.5` e o nome da rede do aparelho.

A primeira compilação demora alguns minutos. As seguintes são mais rápidas.

## 3. Montar a placa

Siga o [PDF de montagem](../hardware/placa/Aurora_placa_5x7_montagem.pdf). Imprima o gabarito em 100% e confira se a régua mede 50 mm.

1. Resistores e D1, com a faixa em M9.
2. C1, C2, C3 e Q1, com a face plana para a direita.
3. Soquetes J1 e J3. Use a ESP32 para alinhar, solde só as pontas, retire a ESP32 e solde o resto.
4. Buzzer (+ em M12) e C4 (+ em Q18).
5. Conectores e fios do LED.
6. Ligações da traseira, começando por GND e 5 V. São 27 trechos retos, sem cruzamento.

## 4. Testar antes de encaixar a ESP32

| Energia | Medir entre | Resultado esperado |
|---|---|---|
| desligada | J8 (5 V) e J7 (GND) | não pode dar zero; o valor sobe enquanto o C4 carrega |
| desligada | J21 (3,3 V) e J7 | não pode dar zero |
| desligada | J17 (GPIO6) e J7 | cerca de 10 kΩ, com o MQ-135 solto |
| desligada | J14 (GPIO1) e J21 | cerca de 10 kΩ, com o DHT22 solto |
| ligada | J8 e J7 | +5 V. Se der −5 V, desligue na hora, inverta os fios do jack e troque o C4 |
| ligada | J9, J10, J14, J17 e J21 contra J7 | 0 V, com o MQ-135 solto |

Só depois desligue a fonte e encaixe a ESP32, com o **USB para cima e a antena para baixo**.

## 5. Imprimir e fechar a caixa

Siga [Caixa para impressão 3D](02-caixa-3d.md). Antes de fechar, ligue a fonte e veja o LED da placa: azul enquanto o MQ-135 aquece. Amarelo é normal até o Wi-Fi ser configurado.

## 6. Primeiro acesso

1. No celular, entre na rede **Aurora-XXXXXX**, senha `aurora1234`.
2. Abra `http://192.168.4.1`. Usuário `admin`, senha `aurora1234`.
3. Na aba **Sistema**, dê um nome ao aparelho e **troque a senha**. Ele reinicia. A rede dele passa a usar a senha nova.
4. Entre de novo e, na aba **Rede**, escolha o seu Wi-Fi de **2,4 GHz**. Ele reinicia outra vez.
5. Volte ao seu Wi-Fi e abra `http://nome-do-aparelho.local`. Um aparelho chamado "Sala" fica em `http://sala.local`. Se não abrir, use o IP que o roteador deu.

## 7. Calibrar

- **Gás.** No primeiro uso, deixe ligado de 24 a 48 horas. Depois, com o ambiente bem ventilado, toque em **Calibrar em ar limpo**. O índice passa a ser 100. **Sem essa calibração o alarme de gás não funciona.**
- **Temperatura e umidade.** Ponha um medidor confiável ao lado, espere meia hora, digite o valor dele e toque em **Calcular ajuste**.

## 8. Ajustar os limites e testar

| Leitura | Limites de fábrica |
|---|---|
| Temperatura | abaixo de 10 °C ou acima de 35 °C |
| Umidade | abaixo de 30% ou acima de 80% |
| Gás | índice acima de 200 |

1. Ajuste na aba **Sensores**.
2. No **Painel**, toque em **Testar este**. A sirene e o LED funcionam por 5 segundos.

## Conferência final

- [ ] Leituras coerentes no Painel
- [ ] Senha padrão trocada
- [ ] Gás calibrado
- [ ] Sirene ouvida no teste
- [ ] LED da tampa com um pulso curto a cada 3 segundos

Vai montar mais aparelhos? Siga para a [Opção 2](04-opcao-2-quatro-sensores.md).
