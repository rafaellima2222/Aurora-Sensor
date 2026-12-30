# Servidor MQTT do Aurora Sensor

Mosquitto com senha e permissões. Só o usuário `servidor` manda comandos.

| Arquivo | Função |
|---|---|
| `docker-compose.yml` | sobe o Mosquitto na porta 1883 |
| `config/mosquitto.conf` | configuração |
| `config/permissoes.acl` | quem lê e quem escreve em cada tópico |
| `config/senhas` | criado por você; **não vai para o GitHub** |

## Com Docker

```bash
docker compose run --rm mosquitto mosquitto_passwd -c /mosquitto/config/senhas servidor
docker compose run --rm mosquitto mosquitto_passwd /mosquitto/config/senhas sensores
docker compose up -d
docker compose logs mosquitto
```

O `-c` cria o arquivo do zero. Use só na primeira senha.

## Sem Docker (Debian, Ubuntu, Raspberry Pi OS)

```bash
sudo apt install mosquitto mosquitto-clients
sudo cp config/permissoes.acl /etc/mosquitto/aurora.acl
sudo mosquitto_passwd -c /etc/mosquitto/aurora.senhas servidor
sudo mosquitto_passwd /etc/mosquitto/aurora.senhas sensores
sudo chown mosquitto: /etc/mosquitto/aurora.acl /etc/mosquitto/aurora.senhas
sudo chmod 600 /etc/mosquitto/aurora.acl /etc/mosquitto/aurora.senhas

sudo tee /etc/mosquitto/conf.d/aurora.conf >/dev/null <<'FIM'
listener 1883
allow_anonymous false
password_file /etc/mosquitto/aurora.senhas
acl_file /etc/mosquitto/aurora.acl
FIM

sudo systemctl restart mosquitto
```

Não copie o `mosquitto.conf` desta pasta neste caso: o do sistema já cuida da persistência.

## Conferir

```bash
mosquitto_sub -h IP_DO_SERVIDOR -u servidor -P 'SUA_SENHA' -t 'auroralab/#' -v
```

## Cuidados

- Use senhas diferentes para `servidor` e `sensores`.
- Não abra a porta 1883 no roteador.
- Se mudou o tópico base nos aparelhos, ajuste o `permissoes.acl`.
- Com Docker, os arquivos de `config` passam a pertencer ao usuário do Mosquitto. Para editar depois, use `sudo`.
- Trocou uma senha? Rode `docker compose restart` ou `sudo systemctl restart mosquitto`.
