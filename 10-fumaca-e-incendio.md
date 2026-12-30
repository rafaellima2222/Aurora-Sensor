# Fumaça e incêndio

[Início](../README.md)

> **O Aurora Sensor é um aviso extra, não um detector de incêndio.** Instale também detectores de fumaça certificados. Não retire nem deixe de instalar um detector por causa deste projeto.

## Como ele percebe a fumaça

O MQ-135 reage a vários gases e vapores, entre eles os da fumaça. Quando ela chega ao sensor, o **índice de gás sobe** em relação ao ar limpo da calibração. O DHT22 acrescenta um segundo sinal: a **temperatura** do cômodo.

```mermaid
flowchart LR
  A["Fumaça chega<br>ao MQ-135"] --> B["Índice de gás<br>passa do limite"]
  C["Cômodo<br>esquenta"] --> D["Temperatura<br>passa do limite"]
  B --> E["2 leituras seguidas<br>confirmam"]
  D --> E
  E --> F["Sirene e LED<br>no cômodo"]
  F --> G["Sirene nos outros<br>por ESP-NOW"]
  F --> H["Aviso ao servidor<br>por MQTT"]
```

- As leituras são feitas a cada 2,5 segundos, e o alarme precisa de duas seguidas acima do limite. Somado à suavização do sinal, ele leva alguns segundos para tocar **depois** que a fumaça chega ao sensor.
- Com quatro aparelhos, um alarme na cozinha toca também no quarto, mesmo sem servidor e sem internet.
- O Painel dos outros mostra o cômodo de origem.

## O que ele não faz

| Limite | Consequência |
|---|---|
| Não distingue fumaça de álcool, perfume, produto de limpeza ou fritura | pode tocar sem incêndio |
| A sensibilidade varia de peça para peça e muda com o tempo, a temperatura e a umidade | pode demorar ou **não tocar** num incêndio real |
| Não é um detector de monóxido de carbono (CO) | o CO não tem cheiro e mata; use um detector próprio |
| Não tem bateria | para quando falta energia, o que pode acontecer num incêndio |
| Nos 3 minutos depois de ligar, e enquanto não for calibrado, o alarme de gás não funciona | não há aviso de fumaça nesse período |
| A sirene pode ser desabilitada pelo servidor | nesse prazo, ninguém é acordado |
| Nunca foi ensaiado com fumaça nem com fogo | não há tempo de resposta conhecido |

## Como configurar

1. Deixe o sensor ligado de 24 a 48 horas e faça a **calibração em ar limpo**.
2. Na aba **Sensores**, confira se o alarme de gás está habilitado. O limite de fábrica é 200.
3. Observe o índice por alguns dias, inclusive ao cozinhar. Ajuste o limite para ficar acima do uso normal. Um limite menor avisa antes, mas toca mais vezes à toa.
4. Veja se o limite de temperatura (35 °C de fábrica) serve para o cômodo. Em lugares quentes, suba um pouco para não tocar em dias de calor.
5. Crie o **grupo** e use **Testar todos do grupo**. Confira se a sirene acorda quem dorme no quarto, com a porta fechada.
6. Refaça a calibração de tempos em tempos, sempre em ar limpo.

Para testar o caminho completo, baixe o limite de gás para menos que o índice atual, espere a sirene e volte o valor. **Não faça fogo nem fumaça para testar.** Esse teste prova que o alarme funciona, não que ele perceberia um incêndio.

## Onde instalar

- A fumaça sobe. Prefira a parte alta da parede, longe de cantos, janelas e ventiladores.
- Na cozinha, afaste do fogão para reduzir alarmes falsos.
- Perto do teto, a temperatura lida é maior que a do resto do cômodo.
- O detector certificado vai no lugar indicado pelo fabricante. O Aurora Sensor não ocupa o lugar dele.

## Se o alarme tocar

1. Trate como verdadeiro até ter certeza do contrário.
2. Havendo fumaça ou fogo, **saia com todos** e feche as portas ao passar. Não volte para buscar nada.
3. De fora, ligue para os bombeiros: **193** no Brasil.
4. Só silencie a sirene depois de confirmar que não há perigo.
