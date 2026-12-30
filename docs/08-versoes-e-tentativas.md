# Versões e tentativas

[Início](../README.md)

Este repositório guarda só os arquivos finais. Aqui fica o que mudou e o que não deu certo.

## Versões finais

| Parte | Versão |
|---|---|
| Programa | V1.6 |
| Esquema elétrico | 4.4 |
| Placa perfurada | 1.1 |
| Caixa | v3 |

## Esquema elétrico

| Versão | O que mudou |
|---|---|
| Primeiro desenho | a revisão encontrou seis curtos-circuitos, e o circuito foi refeito |
| 3.5 | circuito corrigido, ainda previsto para Zigbee |
| 4.0 | troca para Wi-Fi e LED de estado |
| 4.1 | **abandonada:** resistores e capacitores que havia em estoque. Foi preferido comprar os valores originais para todos |
| 4.2 | volta aos valores originais, iguais para os quatro |
| 4.3 | buzzer ativo de 5 V; o diodo D1 entra e o R6 sai |
| **4.4** | MQ-135 passa do GPIO0 para o GPIO6 |

## Placa perfurada

| Versão | O que mudou |
|---|---|
| 1.0 | primeiro desenho com frente e traseira, para o GPIO0 |
| **1.1** | ligação do divisor levada ao GPIO6; as peças ficaram no mesmo lugar |

O primeiro aparelho foi montado antes deste desenho, com o MQ-135 no GPIO0. Veja a [pergunta sobre o GPIO0](07-faq.md#eletrônica).

## Caixa

| Versão | O que mudou |
|---|---|
| v1 | tampa com parafusos. Um túnel de parafuso furava a parede e foi corrigido |
| v2 | cabeça do MQ-135 para fora da tampa |
| **v3** | feita para a placa de 5 × 7 cm, tampa de pressão, nome gravado, suporte do MQ-135 e LED na tampa |

## Programa

| Versão | O que mudou |
|---|---|
| V0 | leituras, alarme, página web e MQTT |
| V1 | grupo por ESP-NOW: um dispara, todos tocam |
| V1.1 | o servidor pode silenciar, desabilitar e religar as sirenes |
| V1.1.1 | corrige dois erros que impediam compilar no Arduino IDE (`MsgNow` e `mbedtls_md_hmac`) |
| V1.2 | buzzer ativo, com opção para passivo |
| V1.3 | LED colorido da placa para diagnóstico |
| V1.4 | MQ-135 no GPIO6 |
| V1.5 | correções da revisão completa, abaixo |
| **V1.6** | correções da segunda revisão, abaixo |

### Correções da V1.6

- Num grupo, o LED piscava "erro" por um instante, de vez em quando, com tudo funcionando.
- A rede própria podia ligar logo na partida ou na primeira queda do Wi-Fi, em vez de esperar 30 segundos.
- Com o roteador fora, a placa procurava a rede sem parar, trocando de canal, o que atrapalhava o alarme em grupo. Agora procura a cada 30 segundos.
- Um celular preso à rede própria não impede mais a volta ao Wi-Fi da casa.
- Com TLS, um servidor que não respondia podia travar a página por até 2 minutos. Agora o limite é de 8 segundos.
- Ao renovar o prazo da sirene desabilitada, o servidor continuava com o prazo antigo.
- Ao trocar de grupo, os sensores do grupo antigo ficavam na lista como "sem contato".
- O tempo ligado voltava a zero a cada 49 dias, e a página podia mostrar "1 h 60 min".

### Correções da V1.5

- O grupo ficava mudo enquanto o aparelho tentava alcançar um servidor MQTT travado. Agora o aviso de alarme não espera a rede.
- Silenciar e os comandos do servidor iam ao grupo numa única mensagem, que podia se perder. Agora vão quatro vezes.
- O status continuava "online" no servidor depois de reiniciar ou trocar o tópico.
- A cada 49 dias ligado, o sensor de gás voltava a "aquecendo" por 3 minutos, sem alarme de gás.
- Um sensor com a memória apagada era recusado pelo grupo. Com internet, agora volta sozinho.
- Nomes compridos podiam ser cortados no meio de uma letra acentuada.

## Ideias avaliadas

| Ideia | Resultado |
|---|---|
| Zigbee | descartado: a página e o MQTT precisam de Wi-Fi |
| Fonte HLK-5M05 dentro da caixa | descartado: a caixa não é própria para tensão de rede |
| Acionar o buzzer direto pelo GPIO | descartado: falta tensão e corrente |
| Transistor PN2222A no lugar do BC547 | descartado: a ordem das pernas é outra |
