# Testes e revisão

[Início](../README.md)

Revisão completa de 30/12/2026, na versão V1.6.

## Programa

| Compilação | Memória de programa | RAM | Resultado |
|---|---|---|---|
| esp32 4.0.0 | 1.382.263 bytes (70%) | 49.836 bytes (15%) | sem erros |
| esp32 3.3.13 | 1.320.019 bytes (67%) | 48.740 bytes (14%) | sem erros |

O simulador compila **o mesmo `AuroraSensor.ino`** para rodar no computador, com sensores, rádio e Wi-Fi simulados.

| Teste | O que confere | Aprovados |
|---|---|---|
| `teste_aparelho.py` | página, limites, memória, MQTT, atualização | 55 |
| `teste_grupo.py` | quatro sensores, alarme compartilhado, mensagens falsas | 31 |
| `teste_comandos.py` | comandos do servidor | 17 |
| `teste_led_rgb.py` | cores do LED da placa | 8 |
| `teste_revisao_v15.py` | os defeitos corrigidos na V1.5 | 10 |
| `teste_revisao_v16.py` | os defeitos corrigidos na V1.6 | 14 |
| `teste_mosquitto.py` | quatro sensores com Mosquitto de verdade e as permissões deste repositório | 10 |
| **Total** | | **145, nenhuma falha** |

Para repetir: [guia dos testes](../testes/LEIA-ME.md).

## Eletrônica e placa

- As 11 ligações e os 44 pontos da placa 1.1 foram comparados por programa com o esquema 4.4. Sem curto e sem ligação faltando.
- As peças foram encaixadas em 3D dentro da caixa. A menor folga é a do C1, justo: solde-o rente à placa.

## Caixa

| Peça | Medidas do STL | Malha |
|---|---|---|
| Base | 76,8 × 164,8 × 32,4 mm | fechada, uma peça só |
| Tampa | 76,8 × 140,8 × 26,1 mm | fechada, uma peça só |

## O que estes testes não provam

- **Placa real.** O simulador não mede ruído elétrico, alcance do rádio nem a precisão dos sensores.
- **Wi-Fi e TLS.** A nova reconexão e o limite de 8 segundos do TLS foram conferidos no código da Espressif e, em parte, no simulador. Falta medir em placa real, desligando o roteador.
- **Fumaça e fogo.** Nenhum ensaio foi feito. O tempo de resposta é desconhecido.
- **MQ-135.** A resposta ao gás depende de cada peça e da calibração.
- **Impressão.** O aperto das travas varia com a impressora. As medidas do MQ-135 são supostas.
- **Docker.** A configuração do Mosquitto foi testada, mas não dentro do contêiner.

Montou o seu? Abra uma issue contando o que funcionou e o que precisou ajustar.
