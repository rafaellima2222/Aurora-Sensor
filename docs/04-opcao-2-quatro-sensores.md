# Opção 2: quatro sensores e servidor MQTT, passo a passo

[Início](../README.md)

![Arquitetura de rede](img/arquitetura-rede.png)

São duas redes ao mesmo tempo, e uma não depende da outra:

- **Grupo ESP-NOW:** os sensores avisam o alarme direto uns aos outros.
- **MQTT pelo Wi-Fi:** o servidor recebe os dados e pode mandar comandos.

## 1. Montar os quatro aparelhos

Repita a [Opção 1](03-opcao-1-um-sensor.md) para cada um, até o passo 7. Use nomes diferentes: Sala, Cozinha, Quarto e Garagem. O nome aparece nos outros quando há alarme.

**Use a V1.6 nos quatro.** Aparelhos com a V1.5 conversam com ela, então dá para atualizar um de cada vez.

## 2. Preparar o roteador

1. Use a **mesma rede de 2,4 GHz** para todos.
2. **Fixe o canal** (1, 6 ou 11), em vez de automático. O ESP-NOW usa o canal do roteador, e sensores em canais diferentes não se ouvem.
3. Reserve um IP para cada aparelho. Exemplo usado nesta documentação:

| Aparelho | IP |
|---|---|
| Servidor MQTT | 192.168.1.10 |
| Sala | 192.168.1.51 |
| Cozinha | 192.168.1.52 |
| Quarto | 192.168.1.53 |
| Garagem | 192.168.1.54 |

Em casas com vários pontos de acesso (mesh), confira se todos usam o mesmo canal de 2,4 GHz.

## 3. Criar o grupo

Em **cada** sensor, na aba **Grupo**:

1. Marque **Participar do grupo**.
2. Use o **mesmo nome** e a **mesma senha** nos quatro. A senha tem de 8 a 63 caracteres.
3. Salve. Em alguns segundos os outros três aparecem em **Sensores encontrados**.
4. No Painel de um deles, toque em **Testar todos do grupo**. As quatro sirenes tocam por 5 segundos.

A partir daqui o alarme compartilhado já funciona, mesmo sem servidor.

## 4. Subir o servidor MQTT

Precisa de um computador ligado o tempo todo (um notebook antigo ou uma Raspberry Pi servem). A pasta [`servidor-mqtt`](../servidor-mqtt) traz o Mosquitto com senha e permissões.

```bash
cd servidor-mqtt

# cria a senha do servidor (quem lê tudo e manda comandos)
docker compose run --rm mosquitto mosquitto_passwd -c /mosquitto/config/senhas servidor

# cria a senha dos sensores (sem o -c, que apagaria a anterior)
docker compose run --rm mosquitto mosquitto_passwd /mosquitto/config/senhas sensores

docker compose up -d
docker compose logs mosquitto
```

Sem Docker, veja o [guia da pasta](../servidor-mqtt/LEIA-ME.md). Não abra a porta 1883 no roteador.

## 5. Ligar os sensores ao servidor

Em **cada** sensor, na aba **MQTT**:

| Campo | Valor |
|---|---|
| Enviar dados por MQTT | marcado |
| Endereço | 192.168.1.10 |
| Porta | 1883 |
| Usuário | `sensores` |
| Senha | a que você criou para `sensores` |
| Tópico base | **deixe o que já vem**, como `auroralab/aurora-a1b2c3` |
| Comandos para todos | `auroralab/todos/comando` |

A situação muda para **conectado**. As permissões do servidor contam com o tópico padrão. Se mudar, ajuste também o `permissoes.acl`.

## 6. Conferir no servidor

```bash
mosquitto_sub -h 192.168.1.10 -u servidor -P 'SUA_SENHA' -t 'auroralab/#' -v
```

Devem aparecer os quatro, como neste exemplo:

```
auroralab/aurora-513a10/status online
auroralab/aurora-513a10/telemetria {"id":"aurora-513a10","nome":"Sala","ts":1798646400,"temp":24.6,"umid":55, ...}
```

## 7. Testar os comandos

```bash
# desliga a sirene dos quatro por 1 minuto
mosquitto_pub -h 192.168.1.10 -u servidor -P 'SUA_SENHA' \
  -t auroralab/todos/comando -m '{"acao":"desabilitar","minutos":1}'

# religa antes do prazo
mosquitto_pub -h 192.168.1.10 -u servidor -P 'SUA_SENHA' \
  -t auroralab/todos/comando -m '{"acao":"habilitar"}'
```

> **Nunca publique comando com a opção retain (`-r`).** O servidor guardaria a mensagem e a repetiria a cada reconexão. Um "desabilitar" guardado calaria as sirenes de novo, sem aviso.

## 8. Teste final

1. Num sensor, baixe o limite de temperatura para menos que a leitura atual e salve.
2. Os quatro devem tocar. O Painel dos outros mostra **Alarme em outro sensor** e o nome do cômodo.
3. Toque em **Silenciar sirene em todos** em qualquer página.
4. Volte o limite ao normal.
5. Desligue o servidor e repita. O alarme em grupo tem de funcionar do mesmo jeito.

## Quando algo cai

| Situação | O que continua | O que para |
|---|---|---|
| Servidor MQTT fora | leituras, alarme local e em grupo, página | histórico e comandos remotos |
| Internet fora | tudo na rede local | acerto da hora, se o aparelho reiniciar |
| Roteador fora | leituras e alarme local; o grupo tenta seguir no último canal usado | página pelo Wi-Fi da casa, MQTT |
| Um sensor fora | os outros três | aparece "sem contato" após 30 s, e o LED dos outros pisca erro |

Sem o roteador, os sensores ficam no último canal e procuram a rede a cada 30 segundos. O alarme é repetido a cada meio segundo, mas algumas mensagens podem se perder durante a procura. Isso ainda não foi medido em placa real, então trate o grupo como incerto nessa situação.
