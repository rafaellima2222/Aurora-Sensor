# Caixa para impressão 3D

[Início](../README.md)

![Montagem da caixa v3](img/caixa-montagem.png)

## Como ela é

São duas peças, a base e a tampa, feitas para a placa perfurada de 5 × 7 cm.

- **Tampa de pressão.** Seis travas seguram a tampa. Não há parafusos.
- **Três áreas internas.** O MQ-135 fica em cima, a placa no meio e o DHT22 embaixo. As divisórias afastam o DHT22 do calor do MQ-135.
- **Cabeça do MQ-135 para fora**, em contato direto com o ar. O módulo fica preso na tampa com cola quente de alta temperatura.
- **LED e grade do buzzer na tampa**, com "Aurora Sensor" em baixo-relevo.
- **Entradas de ar** em cima, embaixo e na frente.
- **Jack P4 na lateral** e duas abas para parafusos de 4 mm na parede.

| Medida | Valor |
|---|---|
| Largura | 76,8 mm |
| Altura com as abas | 164,8 mm (140,8 mm sem elas) |
| Profundidade | 35,4 mm, mais a cabeça do MQ-135 |

## Meça o seu MQ-135 antes de imprimir

A caixa foi desenhada com medidas **supostas** do módulo. Confira com um paquímetro:

| Medida do módulo | Usada no desenho | Parâmetro |
|---|---|---|
| Altura, da plaquinha ao topo da cabeça | 17 mm | `MQ_ALT` |
| Plaquinha | 32 × 20 mm | `MQ_LX`, `MQ_LY` |
| Diâmetro da cabeça | 20 mm, em furo de 21,5 mm | `MQ_FURO` |

Se o seu for diferente, mude o valor em [`Aurora_caixa_v3_parametrica.py`](../hardware/caixa/Aurora_caixa_v3_parametrica.py) e gere de novo:

```bash
pip install cadquery trimesh
cd hardware/caixa
python3 Aurora_caixa_v3_parametrica.py
```

Os dois STL e o STEP são refeitos na mesma pasta. O programa também mostra se alguma peça bate em outra.

## Imprimir

Arquivos: [`base.stl`](../hardware/caixa/Aurora_caixa_v3_base.stl) e [`tampa.stl`](../hardware/caixa/Aurora_caixa_v3_tampa.stl). A tampa já vem virada, com a face externa na mesa.

| Ajuste | Valor |
|---|---|
| Material | PETG. O MQ-135 aquece, e o PLA pode amolecer |
| Altura de camada | 0,2 mm |
| Paredes | 3 |
| Preenchimento | 20% |
| Suportes | não precisa |
| Filamento | até 130 g |

Imprima a tampa primeiro. Ela é menor e mostra logo se o furo do MQ-135 e o anel do LED servem.

## Montar

1. Encaixe o **LED** no anel da tampa, por dentro.
2. Apoie o **MQ-135** no suporte da tampa, com a cabeça para fora. Confira o encaixe e prenda os quatro cantos com cola quente de alta temperatura. Não ponha cola na cabeça.
3. Prenda o **jack P4** no furo da lateral.
4. Deite o **DHT22** no berço de baixo, com a grade para a frente, e passe uma abraçadeira de 2,5 mm.
5. Encaixe a **placa** nos quatro cantos, com a antena para baixo.
6. Ligue os conectores e passe os fios pelos rasgos das divisórias, sem encostar no MQ-135.
7. Feche a tampa apertando perto de cada trava.

Para abrir, force de leve uma borda de cada vez.

## Fixar na parede

- Deixe as entradas de ar livres, com uns 10 cm em volta.
- Longe do sol, do fogão, do chuveiro e da saída do ar-condicionado.
- Use dois parafusos de 4 mm nas abas.

## O que não vai dentro dela

O conversor **HLK-5M05**, ligado à tomada, **não pode ser usado nesta caixa**. Ela não tem a separação necessária para tensão de rede. Use uma fonte pronta de 5 V.
