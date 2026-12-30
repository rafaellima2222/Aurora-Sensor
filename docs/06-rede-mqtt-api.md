# Rede, MQTT e API

[Início](../README.md)

## Arquitetura

```mermaid
flowchart TB
  subgraph G["Grupo ESP-NOW: alarme direto, mensagens assinadas"]
    S["Sala"] <--> C["Cozinha"]
    C <--> Q["Quarto"]
    Q <--> A["Garagem"]
    S <--> Q
    S <--> A
    C <--> A
  end
  G <-- "Wi-Fi 2,4 GHz" --> R["Roteador"]
  R <-- "MQTT, porta 1883, com senha" --> M["Servidor Mosquitto"]
  R <-- "HTTP na rede local" --> P["Celular ou computador"]
```

## Grupo ESP-NOW

| Item | Valor |
|---|---|
| Alcance do grupo | todos ouvem todos, sem retransmissão entre sensores |
| Tamanho | até 8 sensores |
| Envio do estado | a cada 2 s; a cada 0,5 s em alarme ou teste |
| Online | mensagem há menos de 8 s |
| Sem contato | mais de 30 s |
| Segurança | HMAC-SHA256 com a senha do grupo e contador contra repetição |

As mensagens são **assinadas, não cifradas**: alguém perto pode ler nomes e leituras, mas não consegue forjar um alarme nem calar o grupo sem a senha.

Se um sensor some durante um alarme, os outros continuam tocando até alguém silenciar.

## Tópicos MQTT

A base padrão é `auroralab/aurora-xxxxxx`, com o código de cada placa.

| Tópico | Conteúdo | Retido |
|---|---|---|
| `<base>/status` | `online` ou `offline` | sim |
| `<base>/telemetria` | leituras, a cada 30 s (ajustável) | não |
| `<base>/alarme` | começo e fim de alarme deste aparelho | sim |
| `<base>/sirene` | sirene habilitada ou não | sim |
| `<base>/comando` | comando para um sensor | nunca use retain |
| `auroralab/todos/comando` | comando para todos | nunca use retain |

O `offline` é publicado pelo próprio servidor quando o sensor some sem avisar. Leva até uns 45 segundos.

### Telemetria

```json
{"id":"aurora-513a10","nome":"Sala","temp":24.6,"umid":55,"gas":100,"gas_v":0.9,
 "ts":1798646400,"alarme":false,"teste":false,"remoto":false,"sirene":true,
 "rssi":-55,"uptime":8010,"fw":"V1.5"}
```

| Campo | Significado |
|---|---|
| `temp`, `umid`, `gas` | °C, % e índice (100 = ar limpo); `null` se desabilitado ou sem leitura |
| `gas_v` | tensão na saída do MQ-135, em volts |
| `ts` | hora Unix em segundos; `null` se ainda não acertou a hora |
| `alarme` | alarme deste aparelho |
| `remoto` | alarme vindo de outro do grupo |
| `sirene` | `false` enquanto desabilitada |
| `rssi`, `uptime`, `fw` | sinal em dBm, segundos ligado, versão |

### Alarme e sirene

```json
{"id":"aurora-513a34","nome":"Cozinha","ts":1798646420,"ativo":true,"sensores":["temp"],
 "valores":{"temp":41.2,"umid":61,"gas":100}}
```

```json
{"id":"aurora-513a34","nome":"Cozinha","ts":1798646500,"habilitada":false,"restante_s":3599,"origem":"servidor"}
```

### Comandos

| Mensagem | Efeito |
|---|---|
| `{"acao":"silenciar"}` | cala agora. Um alarme novo volta a tocar |
| `{"acao":"desabilitar","minutos":60}` | desliga a sirene por 0,1 a 1440 minutos. Sem `minutos`, vale 60 |
| `{"acao":"habilitar"}` | religa antes do prazo |

- Com a sirene desabilitada, o sensor **continua detectando**, piscando e avisando o servidor.
- Ela volta sozinha no fim do prazo, ou se o aparelho reiniciar.
- O comando para todos também é repassado por ESP-NOW, e chega a quem estiver sem MQTT.

### Permissões do servidor

O arquivo [`permissoes.acl`](../servidor-mqtt/config/permissoes.acl) define dois usuários:

| Usuário | Pode |
|---|---|
| `servidor` | ler tudo e mandar comandos |
| `sensores` | publicar no próprio tópico e ler comandos |

Os quatro sensores dividem o usuário `sensores`, e a separação entre eles depende do identificador MQTT. Quem tiver essa senha pode se passar por outro sensor, mas não consegue mandar comandos.

## API da página

Autenticação **digest**, usuário `admin`. Todo `POST` precisa do cabeçalho `X-Aurora: 1`.

| Método e rota | Função |
|---|---|
| `GET /api/estado` | leituras, alarmes, grupo e conexão |
| `GET /api/config` | configuração, sem as senhas |
| `POST /api/config` | grava só os campos enviados |
| `POST /api/acao` | executa uma ação |
| `POST /api/atualiza` | recebe o arquivo `.bin` |

Ações: `teste`, `testeGrupo`, `silencia`, `habilitaSirene`, `calibraGas`, `reinicia` e `esquecePar` (com `"mac"`).

```bash
# o curl pergunta a senha
curl --digest -u admin http://192.168.1.51/api/estado

curl --digest -u admin -H 'X-Aurora: 1' -H 'Content-Type: application/json' \
  -d '{"acao":"teste"}' http://192.168.1.51/api/acao

curl --digest -u admin -H 'X-Aurora: 1' -H 'Content-Type: application/json' \
  -d '{"temp":{"max":32}}' http://192.168.1.51/api/config
```

Mudar `nome`, `rede`, a senha ou o tipo de buzzer reinicia o aparelho. A resposta traz `"reinicia":true`.
