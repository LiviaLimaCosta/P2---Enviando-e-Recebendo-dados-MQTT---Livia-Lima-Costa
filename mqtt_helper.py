"""
Helpers MQTT para testar o firmware do Pico 2 W.

Uso:
    python mqtt_helper.py led <valor>   # publica em /<nome>/<ra>/led
    python mqtt_helper.py temp          # escuta /<nome>/<ra>/temperatura

Exemplos:
    python mqtt_helper.py led 5         # LED pisca a cada 5 segundos
    python mqtt_helper.py led 0         # LED desliga
    python mqtt_helper.py led abc       # valor inválido -> LED desliga
    python mqtt_helper.py temp          # escuta temperatura (Ctrl+C para sair)
"""

# ==========================================================
# Importação das bibliotecas necessárias
# ==========================================================
import sys

# Biblioteca MQTT para cliente
import paho.mqtt.client as mqtt

# Biblioteca MQTT usada para publicar mensagens rapidamente
import paho.mqtt.publish as publish

# ==========================================================
# Configurações do Broker MQTT
# ==========================================================
# Endereço IP do broker MQTT
BROKER = "34.243.217.54"

# Porta padrão MQTT
PORT = 1883

# Nome do aluno/usuário
NOME = "Livia_Lima_Costa"

# RA do aluno
RA = "250029388"

# ==========================================================
# Definição dos tópicos MQTT
# ==========================================================
# Tópico usado para controlar o LED do Pico
TOPICO_LED = f"/{NOME}/{RA}/led"

# Tópico usado para receber/publicar temperatura
TOPICO_TEMPERATURA = f"/{NOME}/{RA}/temperatura"

# ==========================================================
# Função para publicar comando no tópico do LED
# ==========================================================
def publicar_led(valor: str) -> None:

    # Mostra no terminal o valor que será enviado
    print(f"Publicando '{valor}' em {TOPICO_LED} @ {BROKER}:{PORT}")

    # Publica uma mensagem MQTT no tópico do LED
    publish.single(
        TOPICO_LED,
        payload=valor,
        hostname=BROKER,
        port=PORT
    )

    # Confirma envio da mensagem
    print("Mensagem enviada.")

# ==========================================================
# Função para escutar mensagens de temperatura
# ==========================================================
def escutar_temperatura() -> None:

    # ------------------------------------------------------
    # Callback executado quando conecta ao broker
    # ------------------------------------------------------
    def on_connect(client, userdata, flags, rc, properties=None):

        # Exibe status da conexão
        print(f"Conectado (rc={rc}). Inscrevendo em {TOPICO_TEMPERATURA}")

        # Faz inscrição no tópico de temperatura
        client.subscribe(TOPICO_TEMPERATURA)


    # ------------------------------------------------------
    # Callback executado quando chega uma mensagem
    # ------------------------------------------------------
    def on_message(client, userdata, msg):

        # Decodifica a mensagem recebida em UTF-8
        payload = msg.payload.decode("utf-8", errors="replace")

        # Mostra tópico e conteúdo da mensagem
        print(f"[{msg.topic}] {payload}")

    # ======================================================
    # Criação do cliente MQTT
    # ======================================================
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)

    # Define as funções callback
    client.on_connect = on_connect
    client.on_message = on_message

    # Conecta ao broker MQTT
    client.connect(BROKER, PORT, 60)

    # Mensagem informando que está aguardando dados
    print("Escutando temperatura. Pressione Ctrl+C para sair.")

    # Mantém o programa rodando continuamente
    client.loop_forever()

# ==========================================================
# Função principal do programa
# ==========================================================
def main() -> int:

    # Verifica se o usuário passou algum argumento
    if len(sys.argv) < 2:

        # Exibe a documentação do programa
        print(__doc__)
        return 1


    # Lê o comando digitado no terminal
    comando = sys.argv[1].lower()

    # ======================================================
    # Comando para controlar LED
    # ======================================================
    if comando == "led":

        # Verifica se o valor do LED foi informado
        if len(sys.argv) < 3:
            print("Uso: python mqtt_helper.py led <valor>")
            return 1

        # Publica o valor informado
        publicar_led(sys.argv[2])

    # ======================================================
    # Comando para escutar temperatura
    # ======================================================
    elif comando == "temp":

        # Inicia escuta do tópico de temperatura
        escutar_temperatura()

    # ======================================================
    # Caso o comando seja inválido
    # ======================================================
    else:
        print(f"Comando desconhecido: {comando}")
        print(__doc__)
        return 1

    return 0
    
# ==========================================================
# Ponto de entrada do programa
# ==========================================================
if __name__ == "__main__":

    # Executa a função principal
    raise SystemExit(main())
