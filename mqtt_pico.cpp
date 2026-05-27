#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/adc.h"
#include "lwip/apps/mqtt.h"
#include "bsp/board.h"

#define END_MQTT "34.243.217.54"

#define WIFI_SSID  "livialc"
#define WIFI_SENHA "livia1234@"
#define WIFI_AUTH  CYW43_AUTH_WPA2_AES_PSK
    
#define NOME "Livia_Lima_Costa"
#define RA   "250029388"

#define TOPICO_TEMPERATURA "/" NOME "/" RA "/temperatura"
#define TOPICO_LED         "/" NOME "/" RA "/led"

#define ADC_CANAL_TEMPERATURA 4

struct mqtt_connect_client_info_t info_cliente =
{
    "pico_w_aluno",
    NULL,
    NULL,
    0,
    NULL,
    NULL,
    0,
    0
};

static mqtt_client_t *mqtt_cliente = NULL;
static bool connectado_com_sucesso = false;

static volatile uint32_t led_intervalo_ms = 0;
static absolute_time_t proximo_toggle_led;
static bool estado_led = false;

#define TAM_BUFFER_DADOS 64
#define TAM_BUFFER_TOPICO 128
static char dados_recebidos[TAM_BUFFER_DADOS + 1];
static uint16_t pos_dados = 0;
static char topico_atual[TAM_BUFFER_TOPICO];

static float ler_temperatura_cpu(void) {
    adc_select_input(ADC_CANAL_TEMPERATURA);
    uint16_t leitura = adc_read();
    const float fator = 3.3f / (1 << 12);
    float tensao = leitura * fator;
    return 27.0f - (tensao - 0.706f) / 0.001721f;
}

static void configurar_piscar_led(uint32_t intervalo_seg) {
    if (intervalo_seg == 0) {
        led_intervalo_ms = 0;
        estado_led = false;
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
        printf("LED desligado\n");
        return;
    }

    led_intervalo_ms = intervalo_seg * 1000u;
    estado_led = true;
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    proximo_toggle_led = make_timeout_time_ms(led_intervalo_ms);
    printf("LED piscando a cada %u segundo(s)\n", (unsigned)intervalo_seg);
}

static void aparar_espacos(char *texto, uint16_t *tamanho) {
    if (texto == NULL || tamanho == NULL) {
        return;
    }
    while (*tamanho > 0) {
        char c = texto[*tamanho - 1];
        if (c == '\r' || c == '\n' || c == ' ' || c == '\t') {
            texto[--(*tamanho)] = '\0';
        } else {
            break;
        }
    }
    uint16_t inicio = 0;
    while (inicio < *tamanho) {
        char c = texto[inicio];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            inicio++;
        } else {
            break;
        }
    }
    if (inicio > 0) {
        uint16_t novo_tamanho = *tamanho - inicio;
        memmove(texto, texto + inicio, novo_tamanho);
        texto[novo_tamanho] = '\0';
        *tamanho = novo_tamanho;
    }
}

static bool eh_inteiro_valido(const char *texto, uint32_t *valor_saida) {
    if (texto == NULL || *texto == '\0') {
        return false;
    }
    uint32_t valor = 0;
    for (const char *p = texto; *p != '\0'; ++p) {
        if (!isdigit((unsigned char)*p)) {
            return false;
        }
        uint32_t digito = (uint32_t)(*p - '0');
        if (valor > (UINT32_MAX - digito) / 10u) {
            return false;
        }
        valor = valor * 10u + digito;
    }
    *valor_saida = valor;
    return true;
}

static void mqtt_dados_recebidos_cb(void *arg, const uint8_t *dados, uint16_t tamanho, uint8_t flags) {
    for (uint16_t i = 0; i < tamanho; ++i) {
        if (pos_dados < TAM_BUFFER_DADOS) {
            dados_recebidos[pos_dados++] = (char)dados[i];
        }
    }

    if (flags & MQTT_DATA_FLAG_LAST) {
        dados_recebidos[pos_dados] = '\0';
        aparar_espacos(dados_recebidos, &pos_dados);

        printf("Mensagem recebida no topico '%s' -> '%s'\n", topico_atual, dados_recebidos);

        if (strcmp(topico_atual, TOPICO_LED) == 0) {
            uint32_t intervalo = 0;
            bool eh_numero = eh_inteiro_valido(dados_recebidos, &intervalo);

            if (eh_numero && intervalo > 0) {
                printf("Valor valido (%u). Configurando piscar do LED.\n", (unsigned)intervalo);
                configurar_piscar_led(intervalo);
            } else if (eh_numero && intervalo == 0) {
                printf("Valor recebido = 0. Interrompendo temporizador e desligando LED.\n");
                configurar_piscar_led(0);
            } else {
                printf("Conteudo invalido ('%s'). Interrompendo temporizador e desligando LED.\n", dados_recebidos);
                configurar_piscar_led(0);
            }
        }

        pos_dados = 0;
    }
}

static void mqtt_recebendo_publicacao_cb(void *arg, const char *topico, uint32_t tamanho) {
    printf("Recebendo mensagem no topico %s\n", topico);
    strncpy(topico_atual, topico, sizeof(topico_atual) - 1);
    topico_atual[sizeof(topico_atual) - 1] = '\0';
    pos_dados = 0;
}

static void mqtt_requisicao_cb(void *arg, err_t error) {
    printf("Requisicao MQTT finalizada com codigo %d\n", error);
}

static void mqtt_conectado_cb(mqtt_client_t *cliente, void *arg, mqtt_connection_status_t status) {
    printf("Cliente MQTT conectado com o status %d\n", status);
    if (status == MQTT_CONNECT_ACCEPTED) {
        printf("Conexao MQTT aceita\n");
        connectado_com_sucesso = true;

        err_t err = mqtt_subscribe(cliente, TOPICO_LED, 0, mqtt_requisicao_cb, NULL);
        if (err != ERR_OK) {
            printf("Falha ao inscrever no topico %s (erro %d)\n", TOPICO_LED, err);
        } else {
            printf("Inscrito no topico %s\n", TOPICO_LED);
        }
    } else {
        connectado_com_sucesso = false;
    }
}

static void publicar_temperatura(void) {
    if (!connectado_com_sucesso || mqtt_cliente == NULL) {
        printf("MQTT nao conectado, ignorando publicacao\n");
        return;
    }

    float temperatura = ler_temperatura_cpu();
    char payload[32];
    int n = snprintf(payload, sizeof(payload), "%.2f \xC2\xB0""C", temperatura);
    if (n <= 0) {
        return;
    }

    printf("Publicando no topico '%s' o valor '%s'\n", TOPICO_TEMPERATURA, payload);

    err_t err = mqtt_publish(mqtt_cliente,
                             TOPICO_TEMPERATURA,
                             payload,
                             (u16_t)n,
                             0,
                             0,
                             mqtt_requisicao_cb,
                             NULL);
    if (err != ERR_OK) {
        printf("Falha ao publicar temperatura (erro %d)\n", err);
    }
}

int main() {
    stdio_init_all();
    board_init();

    adc_init();
    adc_set_temp_sensor_enabled(true);

    sleep_ms(5000);

    printf("=== Cliente MQTT - Pico 2 W ===\n");
    printf("Aluno: %s\n", NOME);
    printf("RA:    %s\n", RA);
    printf("Topico de publicacao (temperatura): %s\n", TOPICO_TEMPERATURA);
    printf("Topico de assinatura (LED):         %s\n", TOPICO_LED);
    printf("Broker MQTT: %s:1883\n", END_MQTT);
    printf("================================\n");

    if (cyw43_arch_init()) {
        printf("Wi-Fi init failed\n");
        return -1;
    }

    cyw43_arch_enable_sta_mode();
    printf("Conectando a rede %s\n", WIFI_SSID);

    if (cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_SENHA, WIFI_AUTH, 30000)) {
        printf("Erro ao conectar ao wifi\n");
        return -1;
    } else {
        printf("Conectado\n");
        uint8_t *end_ip = (uint8_t*) &(cyw43_state.netif[0].ip_addr.addr);
        printf("Endereco IP: %d.%d.%d.%d\n", end_ip[0], end_ip[1], end_ip[2], end_ip[3]);
    }

    ip_addr_t end_mqtt;
    ip4addr_aton(END_MQTT, &end_mqtt);

    mqtt_cliente = mqtt_client_new();
    if (mqtt_cliente == NULL) {
        printf("Falha ao alocar cliente MQTT\n");
        return -1;
    }

    mqtt_set_inpub_callback(mqtt_cliente, &mqtt_recebendo_publicacao_cb, &mqtt_dados_recebidos_cb, NULL);

    err_t houve_erro = mqtt_client_connect(mqtt_cliente, &end_mqtt, 1883, &mqtt_conectado_cb, NULL, &info_cliente);
    if (houve_erro != ERR_OK) {
        printf("Falha na requisicao de conexao MQTT\n");
        return 1;
    }

    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);

    bool botao_anterior = false;
    while (true) {
        bool botao_atual = board_button_read();
        if (botao_atual && !botao_anterior) {
            publicar_temperatura();
            sleep_ms(50);
        }
        botao_anterior = botao_atual;

        if (led_intervalo_ms > 0) {
            if (absolute_time_diff_us(get_absolute_time(), proximo_toggle_led) <= 0) {
                estado_led = !estado_led;
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, estado_led);
                proximo_toggle_led = make_timeout_time_ms(led_intervalo_ms);
            }
        }

        sleep_ms(50);
    }
}
