# Testes

O simulador compila o programa do sensor para Linux e roda até quatro aparelhos ao mesmo tempo.

## Rodar

```bash
sudo apt install g++ libssl-dev mosquitto mosquitto-clients curl
sudo systemctl stop mosquitto
cd testes/simulador
pip install -r requirements.txt
bash preparar.sh     # baixa as bibliotecas em versões fixas
bash compilar.sh
bash rodar.sh        # cerca de 10 minutos
```

`python3 telas.py ../../docs/img` refaz as imagens das telas (rode depois de `teste_mosquitto.py`, com o Google Chrome instalado).

As bibliotecas são baixadas dos autores e não ficam neste repositório: ArduinoJson (MIT), PubSubClient (MIT) e partes do arduino-esp32 (LGPL 2.1).
