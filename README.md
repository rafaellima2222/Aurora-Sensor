# Aurora Sensor

![Casa em 3D com um Aurora Sensor na sala, na cozinha, no quarto e na garagem](docs/img/casa-3d.png)

Monitor de **qualidade do ar, temperatura e umidade** com ESP32-C6, que também dá um **aviso extra de fumaça**. Tem alarme sonoro, página web própria e caixa impressa em 3D. Funciona sozinho ou em grupo: se a cozinha dispara, a sirene toca também no quarto, mesmo sem servidor e sem internet.

> **Atenção:** o Aurora Sensor **não substitui detector de fumaça ou de gás certificado**. O MQ-135 reage à fumaça, mas pode demorar ou não perceber um incêndio real. Use-o junto com detectores certificados, nunca no lugar deles.

## Escolha a sua opção

| | Opção 1: um sensor | Opção 2: quatro sensores em rede |
|---|---|---|
| Para quê | um cômodo, sem servidor | a casa toda, com dados num servidor |
| Aparelhos | 1 | 4 (o grupo aceita até 8) |
| Alarme | no próprio aparelho | dispara em todos, direto entre eles (ESP-NOW) |
| Servidor MQTT | não precisa | sim, com a configuração pronta neste repositório |
| Passo a passo | **[Montar um sensor](docs/03-opcao-1-um-sensor.md)** | **[Montar a rede com 4](docs/04-opcao-2-quatro-sensores.md)** |

Comece pela Opção 1. A Opção 2 é o mesmo aparelho repetido quatro vezes, mais a configuração do grupo e do servidor.

## O que ele faz

- Mede temperatura e umidade (DHT22) e um índice de qualidade do ar (MQ-135), que não é uma medida em ppm.
- Avisa quando o índice de gás sobe, como acontece com fumaça, ou quando o cômodo esquenta demais.
- Toca a sirene e pisca o LED quando uma leitura passa do limite que você definiu.
- Tem página web no próprio aparelho para ver as leituras, calibrar, ajustar limites, LED, rede e MQTT.
- Conversa com até 8 sensores por ESP-NOW, com mensagens assinadas por senha.
- Publica leituras e alarmes por MQTT, e aceita do servidor os comandos de silenciar, desabilitar por um prazo e religar a sirene.
- Recebe programa novo pela página, sem cabo.

| Painel | Alarme em outro cômodo | Grupo | MQTT |
|---|---|---|---|
| <img src="docs/img/tela-painel.png" width="190" alt="Tela Painel"> | <img src="docs/img/tela-alarme.png" width="190" alt="Aviso de alarme vindo da Cozinha"> | <img src="docs/img/tela-grupo.png" width="190" alt="Tela Grupo"> | <img src="docs/img/tela-mqtt.png" width="190" alt="Tela MQTT"> |

Todas as telas, explicadas: [Telas e uso](docs/05-telas-e-uso.md).

## Fumaça e incêndio

A fumaça altera a leitura do MQ-135 e faz o índice de gás subir. Ao passar do limite em duas leituras seguidas, o aparelho toca a sirene, avisa os outros cômodos por ESP-NOW e publica o alarme no servidor. A temperatura serve de segundo sinal.

| Ajuda a | Não garante |
|---|---|
| ouvir no quarto um alarme que começou na cozinha | perceber todo incêndio, ou a tempo |
| saber em qual cômodo começou | separar fumaça de álcool, perfume ou fritura |
| receber o aviso no servidor | funcionar sem energia: não há bateria |

O projeto **nunca foi ensaiado com fumaça ou fogo** e não detecta monóxido de carbono. Limites, configuração e o que fazer se tocar: [Fumaça e incêndio](docs/10-fumaca-e-incendio.md).

## O aparelho

**Eletrônica.** Placa ESP32-C6-DevKitC-1 encaixada numa placa perfurada de 5 × 7 cm, alimentada por fonte de 5 V / 2 A. O MQ-135 entra por um divisor de tensão, e o buzzer é acionado por um transistor. [Descrição completa e esquema](docs/01-esp32-c6-e-eletronica.md).

**Caixa.** Duas peças em PETG, sem suportes, com tampa de pressão, o nome gravado, a cabeça do sensor de gás para fora e furos para fixar na parede. [Descrição completa e impressão](docs/02-caixa-3d.md).

<img src="docs/img/caixa-montagem.png" width="560" alt="Montagem da caixa: placa, sensores, tampa por dentro e corte">

## Rede com quatro sensores

![Arquitetura: quatro sensores em grupo ESP-NOW, roteador Wi-Fi, servidor MQTT e celular](docs/img/arquitetura-rede.png)

Tópicos, mensagens e comandos: [Rede, MQTT e API](docs/06-rede-mqtt-api.md).

## Documentação

1. [ESP32-C6 e eletrônica](docs/01-esp32-c6-e-eletronica.md)
2. [Caixa para impressão 3D](docs/02-caixa-3d.md)
3. [Opção 1: um sensor, passo a passo](docs/03-opcao-1-um-sensor.md)
4. [Opção 2: quatro sensores e servidor MQTT, passo a passo](docs/04-opcao-2-quatro-sensores.md)
5. [Telas e uso](docs/05-telas-e-uso.md)
6. [Rede, MQTT e API](docs/06-rede-mqtt-api.md)
7. [Perguntas frequentes](docs/07-faq.md)
8. [Versões e tentativas](docs/08-versoes-e-tentativas.md)
9. [Testes e revisão](docs/09-testes-e-revisao.md)
10. [Fumaça e incêndio](docs/10-fumaca-e-incendio.md)

## Arquivos finais

| Pasta | Conteúdo | Versão |
|---|---|---|
| [`firmware/AuroraSensor`](firmware/AuroraSensor) | programa para o Arduino IDE | V1.6 |
| [`hardware/esquema`](hardware/esquema) | esquema elétrico em PNG e PDF | 4.4 |
| [`hardware/placa`](hardware/placa) | frente, traseira e gabarito 1:1 da placa perfurada | 1.1 |
| [`hardware/caixa`](hardware/caixa) | STL para imprimir, STEP e código paramétrico | v3 |
| [`hardware/BOM.csv`](hardware/BOM.csv) | lista de materiais por sensor | |
| [`servidor-mqtt`](servidor-mqtt) | Mosquitto com senha e permissões | |
| [`testes`](testes) | simulador e testes automáticos | |

## Situação do projeto

| Parte | Já conferido | Ainda falta |
|---|---|---|
| Programa V1.6 | compila sem erros nos pacotes esp32 3.3.13 e 4.0.0; 145 testes aprovados em simulador | registrar o resultado em placa real |
| Placa 1.1 | ligações comparadas por programa com o esquema 4.4 | montagem física |
| Caixa v3 | modelo fechado e encaixe conferido em 3D | impressão, e medir o seu MQ-135 antes |
| Servidor MQTT | configuração testada com Mosquitto de verdade | o `docker-compose.yml` ainda não foi executado |

## Segurança

- **Nunca ligue o cabo USB com a fonte de 5 V conectada.** Grave o programa com a ESP32 fora do soquete.
- **Encaixe a ESP32 com o USB para cima e a antena para baixo.** Invertida, os 5 V entram num pino de sinal e podem queimá-la.
- Troque a senha padrão no primeiro acesso.
- A página usa HTTP, sem criptografia. Use só na rede local e não abra portas do roteador para a internet.
- Quem publica nos tópicos de comando pode calar os alarmes. Mantenha a senha e as permissões do servidor MQTT.

## Licença

[MIT](LICENSE), para o programa, a caixa, os desenhos e a documentação. Você pode usar, modificar e vender, desde que mantenha o aviso de autoria. As bibliotecas usadas pelo programa têm as licenças dos próprios autores.
