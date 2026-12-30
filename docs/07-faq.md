# Perguntas frequentes

[Início](../README.md)

## Projeto

**Preciso de servidor ou internet?**
Não. Um sensor sozinho e o alarme em grupo funcionam sem os dois. O servidor MQTT serve para histórico e comandos. A internet só acerta a hora.

**Serve como detector de fumaça ou de vazamento de gás?**
Não. Ele pode dar um aviso extra de fumaça, mas não substitui detectores certificados. O MQ-135 reage a vários gases e vapores ao mesmo tempo, sem dizer qual nem quanto. Veja [Fumaça e incêndio](10-fumaca-e-incendio.md).

**Ele detecta monóxido de carbono?**
Não conte com isso. Use um detector de CO próprio.

**O índice de gás é ppm?**
Não. 100 é o ar limpo da sua calibração. Quanto maior, pior o ar.

**Por que Wi-Fi, e não Zigbee?**
A página web e o MQTT precisam de Wi-Fi, e o Zigbee dividiria o mesmo rádio.

**Posso usar outro ESP32?**
O programa foi feito e testado para o C6. Em outro modelo mudam os pinos, o LED da placa e o desenho da placa perfurada.

**Cabem mais de quatro sensores?**
Sim, até 8.

## Eletrônica

**Posso ligar o MQ-135 direto na ESP32?**
Não. A saída dele pode chegar a 5 V e o pino aceita 3,3 V. O divisor R1/R2 é obrigatório.

**Por que o buzzer precisa de transistor?**
O pino da ESP32 não entrega os 5 V nem a corrente dele.

**O buzzer está fraco, chiando ou mudo.**
Veja a polaridade (+ em M12) e se é ativo ou passivo. A opção na aba LED e buzzer precisa combinar com a peça.

**Só tenho resistor de 22 kΩ.**
Serve no lugar do R1. Mude `DIVISOR` no programa para `(22.0f + 10.0f) / 10.0f` e calibre de novo.

**Montei o meu com o MQ-135 no GPIO0. E agora?**
Era assim até o esquema 4.3. Escolha uma saída:

- passe o fio do meio do divisor de J1-7 para J1-5; ou
- troque `PIN_GAS = 6` por `PIN_GAS = 0` antes de compilar para esse aparelho.

Depois calibre de novo.

**Posso ligar o USB com o aparelho na fonte?**
Não. As duas alimentações se encontram no pino de 5 V. Grave com a ESP32 fora do soquete e depois atualize pela página.

**Posso embutir o HLK-5M05 e ligar na tomada?**
Não nesta caixa. Ela não foi feita para tensão de rede.

## Gravação

**"Sketch too big" ou "texto muito grande".**
Falta escolher **Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA)**.

**Falta um arquivo `.h`.**
`DHT.h`, `ArduinoJson.h`, `PubSubClient.h` e `Adafruit_Sensor.h` vêm das bibliotecas do [passo 1](03-opcao-1-um-sensor.md#1-preparar-o-arduino-ide). `pagina.h` precisa estar na mesma pasta do `.ino`.

**A compilação demora muito.**
A primeira leva alguns minutos, porque o pacote inteiro é compilado. Depois fica mais rápido.

**A placa não entra em modo de gravação.**
Segure **BOOT**, aperte e solte **RST**, solte BOOT e grave. Confira também se o cabo transmite dados.

**Como apago toda a memória da ESP32?**
No Arduino IDE, em **Ferramentas > Erase All Flash Before Sketch Upload**, escolha **Enabled** e grave. Isso apaga também calibração, grupo e MQTT. Depois volte para **Disabled**.

## Uso

**`http://sala.local` não abre.**
Alguns celulares Android e redes não resolvem `.local`. Use o IP do aparelho.

**Esqueci a senha.**
Segure **BOOT** por 5 segundos com o aparelho ligado. Ele volta à rede própria e à senha `aurora1234`.

**O alarme de gás nunca dispara.**
Falta calibrar em ar limpo. Nos primeiros 3 minutos depois de ligar, ele também não dispara.

**A temperatura está alta demais.**
Compare com outro medidor e use **Calcular ajuste**. Veja se as entradas de ar estão livres e se o DHT22 está no berço de baixo.

**Silenciei e tocou de novo.**
É o esperado quando surge um alarme novo, no mesmo aparelho ou em outro.

## Grupo e MQTT

**Os sensores não se enxergam.**
Confira, nesta ordem: mesmo nome e mesma senha de grupo, mesma rede Wi-Fi, mesmo canal (aparece na aba Grupo) e distância.

**Apaguei a memória de um sensor e os outros o ignoram.**
A partir da V1.5, ele volta a ser aceito assim que pega a hora da internet. Sem internet, toque em **Tirar da lista** nos outros, ou reinicie-os.

**O que acontece se o servidor cair?**
O alarme em grupo continua. As leituras desse período não são guardadas no sensor.

**"Usuário ou senha recusados" no MQTT.**
O usuário dos aparelhos é `sensores`, não `servidor`. Ao criar a segunda senha, não use `-c`, que apaga a primeira.

**Conecta, mas nada chega ao servidor.**
O tópico base foi trocado. As permissões esperam `auroralab/aurora-xxxxxx`.

**As sirenes ficam desabilitadas sozinhas.**
Provavelmente há um comando guardado com retain. Apague com uma mensagem vazia:

```bash
mosquitto_pub -h 192.168.1.10 -u servidor -P 'SUA_SENHA' -t auroralab/todos/comando -r -n
```

**Posso acessar de fora de casa?**
Não abra a porta do aparelho nem a 1883 no roteador. Use uma VPN até a rede de casa.
