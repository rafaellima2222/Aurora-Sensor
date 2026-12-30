# Telas e uso

[Início](../README.md)

As imagens são do programa V1.6 rodando no simulador, com quatro sensores e um servidor Mosquitto.

## Painel

| Tudo normal | Alarme em outro cômodo |
|---|---|
| <img src="img/tela-painel.png" width="300" alt="Painel com leituras normais"> | <img src="img/tela-alarme.png" width="300" alt="Painel avisando alarme na Cozinha"> |

Mostra as leituras, os outros sensores do grupo e a conexão.

- **Silenciar sirene em todos** cala o alarme atual nos quatro. Um alarme novo volta a tocar.
- **Testar este** toca só neste aparelho. **Testar todos do grupo** toca em todos.
- Se o servidor desabilitou a sirene, aparece o tempo restante e o botão **Reativar sirene**, que vale só para este aparelho.

## Sensores

<img src="img/tela-sensores.png" width="300" alt="Tela Sensores">

- **Ajuste** e **ganho** corrigem a leitura: valor = leitura × ganho + ajuste.
- **Calcular ajuste** faz a conta a partir de um medidor de referência.
- **Calibrar em ar limpo** define o índice 100 do gás. Só funciona depois dos 3 minutos de aquecimento.
- Desabilitar o MQ-135 para só a leitura. O aquecedor dele continua ligado.

## LED e buzzer

<img src="img/tela-led-buzzer.png" width="300" alt="Tela LED e buzzer">

Os tempos do LED da tampa são livres. De fábrica:

| Situação | Aceso | Apagado |
|---|---|---|
| Tudo certo | 100 ms | 2900 ms |
| Erro de sensor, Wi-Fi, MQTT ou sensor do grupo sem contato | 500 ms | 500 ms |
| Alarme | 100 ms | 100 ms |

O LED colorido da placa só aparece com a tampa aberta:

| Cor | Significado |
|---|---|
| Vermelho piscando | alarme ou teste |
| Amarelo | erro |
| Magenta | sirene desabilitada por comando |
| Azul | MQ-135 aquecendo |
| Verde | tudo certo |

## Grupo

<img src="img/tela-grupo.png" width="300" alt="Tela Grupo">

Nome e senha iguais em todos. Desmarque **Tocar a sirene quando outro sensor disparar** num aparelho que deve só piscar.

## Rede

<img src="img/tela-rede.png" width="300" alt="Tela Rede">

Só redes de 2,4 GHz. Se o Wi-Fi da casa ficar fora por 30 segundos, o aparelho liga a rede própria `Aurora-XXXXXX`, com a mesma senha da página. Ele continua tentando voltar ao Wi-Fi a cada 30 segundos, ou a cada 3 minutos se houver alguém na rede própria. A página cai por alguns segundos em cada tentativa.

## MQTT

<img src="img/tela-mqtt.png" width="300" alt="Tela MQTT">

Com **Conexão segura (TLS)**, cole o certificado do servidor no formato PEM. O aparelho precisa de internet para acertar a hora. Detalhes em [Rede, MQTT e API](06-rede-mqtt-api.md).

## Sistema

<img src="img/tela-sistema.png" width="300" alt="Tela Sistema">

Troca de nome, de senha e do programa. Para atualizar sem cabo:

1. No Arduino IDE, use **Rascunho > Exportar binário compilado**.
2. Na página, escolha o arquivo `AuroraSensor.ino.bin`, não o `bootloader` nem o `merged`.
3. Toque em **Atualizar** e espere reiniciar. As configurações ficam.

## Perdi a senha

Abra a tampa e, com o aparelho ligado, segure o botão **BOOT** por 5 segundos. Ele esquece o Wi-Fi e volta à senha `aurora1234`. Calibração, limites, grupo e MQTT ficam.
