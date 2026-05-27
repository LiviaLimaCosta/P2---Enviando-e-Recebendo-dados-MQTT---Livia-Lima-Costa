"""
Helpers MQTT para testar o firmware do Pico 2 W.

Uso:
    python mqtt_helper.py led <valor>   # publica em /<nome>/<ra>/led
    python mqtt_helper.py temp          # escuta /<nome>/<ra>/temperatura

Exemplos:
    python mqtt_helper.py led 5         # LED pisca a cada 5 segundos
    python mqtt_helper.py led 0         # LED desliga
    python mqtt_helper.py led abc       # valor invalido -> LED desliga
    python mqtt_helper.py temp          # escuta temperatura (Ctrl+C para sair)
"""

import sys

import paho.mqtt.client as mqtt
import paho.mqtt.publish as publish

BROKER = "34.243.217.54"
PORT = 1883
NOME = "Livia_Lima_Costa"
RA = "250029388"

TOPICO_LED = f"/{NOME}/{RA}/led"
TOPICO_TEMPERATURA = f"/{NOME}/{RA}/temperatura"


def publicar_led(valor: str) -> None:
    print(f"Publicando '{valor}' em {TOPICO_LED} @ {BROKER}:{PORT}")
    publish.single(TOPICO_LED, payload=valor, hostname=BROKER, port=PORT)
    print("Mensagem enviada.")


def escutar_temperatura() -> None:
    def on_connect(client, userdata, flags, rc, properties=None):
        print(f"Conectado (rc={rc}). Inscrevendo em {TOPICO_TEMPERATURA}")
        client.subscribe(TOPICO_TEMPERATURA)

    def on_message(client, userdata, msg):
        payload = msg.payload.decode("utf-8", errors="replace")
        print(f"[{msg.topic}] {payload}")

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(BROKER, PORT, 60)
    print("Escutando temperatura. Pressione Ctrl+C para sair.")
    client.loop_forever()


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 1

    comando = sys.argv[1].lower()
    if comando == "led":
        if len(sys.argv) < 3:
            print("Uso: python mqtt_helper.py led <valor>")
            return 1
        publicar_led(sys.argv[2])
    elif comando == "temp":
        escutar_temperatura()
    else:
        print(f"Comando desconhecido: {comando}")
        print(__doc__)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
