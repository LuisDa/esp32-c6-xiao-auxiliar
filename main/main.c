#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "freertos/timers.h"
#define SOC_LEDC_SUPPORT_HS_MODE 1 //Para poder usar LEDC_HIGH_SPEED_MODE
#include "driver/ledc.h"

#define LOG_LOGICAL_LEVEL ESP_LOG_VERBOSE
#include "esp_log.h"

//#include <portmacro.h>

static const char* TAG = "MAIN";

#define pin_led 2

//Variables globales del proyecto
static uint8_t estado_salida = 0;
uint8_t count = 0;
TimerHandle_t xTimer;
int interval = 250; //Intervalo de tiempo de nuestro temporizador
int timerId = 1;
int duty1 = 0;
int duty2 = 300;
int duty3 = 600;


//Declaramos las funciones que implementaremos más abajo
esp_err_t init_led(void);
esp_err_t blink_led(void);
esp_err_t ejemplo_log(void);
esp_err_t set_pwm(void);
esp_err_t set_pwm_duty(void);

//Funciones del timer
esp_err_t set_timer(void);
void vTimerCallback(TimerHandle_t  pxTimer)
{
    ESP_LOGI("vTimerCallback", "EVENTO DEL TIMER");

    duty1 += 10;

    if (duty1 > 1023)
        duty1 = 0;

    duty2 += 10;

    if (duty2 > 1023)
        duty2 = 0;

    duty3 += 10;

    if (duty3 > 1023)
        duty3 = 0;

    blink_led();
    set_pwm_duty();
}


void app_main(void)
{  
    set_pwm();
    set_timer();
    init_led();   

    while(1)
    {
        //blink_led();
        vTaskDelay(1000/portTICK_PERIOD_MS);

        ejemplo_log();      
    }
}

esp_err_t init_led(void)
{
    gpio_reset_pin(pin_led);
    gpio_set_direction(pin_led, GPIO_MODE_OUTPUT);
    return ESP_OK;
}

esp_err_t blink_led(void)
{
    estado_salida = !estado_salida;
    gpio_set_level(pin_led, estado_salida);    
    return ESP_OK;
}

esp_err_t ejemplo_log(void)
{
    count++;

    if (count >= 30)
        count = 0;

    if (count < 10)        
        ESP_LOGI(TAG, "count = %d", count);
    else if (count < 20)
        ESP_LOGW(TAG, "count = %d", count);
    else if (count < 30)
        ESP_LOGE(TAG, "count = %d", count);    

    return ESP_OK;
}

esp_err_t set_timer(void)
{
    ESP_LOGI("set_timer", "Iniciando configuración del TIMER");

    //Configuramos el TIMER para que genere un evento cada segundo
    xTimer = xTimerCreate("Timer", //Nombre del timer, no relevante
        (pdMS_TO_TICKS(interval)), //Intervalo en ticks de la CPU (prviamente en ms, convertida con pdMS_TO_TICKS)
        pdTRUE,                     //Auto-refresco una vez vence el temporizador
        (void *)timerId,            //ID del timer
        vTimerCallback              //Callback de atención a la interrupción del timer
    );

    if (xTimer == NULL)
    {
        ESP_LOGE("set_timer", "SYSTEM FAILURE: el timer no se ha creado");
    }
    else
    {
        if (xTimerStart(xTimer, 0) != pdPASS)
        {
            ESP_LOGE("set_timer", "SYSTEM FAILURE: El timer no pudo inicializarse a activo");
        }
    }

    return ESP_OK;
}

esp_err_t set_pwm(void)
{
    ledc_channel_config_t channelConfig1 = {0};
    channelConfig1.gpio_num = 21;
    channelConfig1.speed_mode = LEDC_HIGH_SPEED_MODE; 
    channelConfig1.channel = LEDC_CHANNEL_0;
    channelConfig1.intr_type = LEDC_INTR_DISABLE;
    channelConfig1.timer_sel = LEDC_TIMER_0;
    channelConfig1.duty = 0;

    ledc_channel_config_t channelConfig2 = {0};
    channelConfig2.gpio_num = 22;
    channelConfig2.speed_mode = LEDC_HIGH_SPEED_MODE; 
    channelConfig2.channel = LEDC_CHANNEL_1;
    channelConfig2.intr_type = LEDC_INTR_DISABLE;
    channelConfig2.timer_sel = LEDC_TIMER_0;
    channelConfig2.duty = 0;

    ledc_channel_config_t channelConfig3 = {0};
    channelConfig3.gpio_num = 23;
    channelConfig3.speed_mode = LEDC_HIGH_SPEED_MODE; 
    channelConfig3.channel = LEDC_CHANNEL_2;
    channelConfig3.intr_type = LEDC_INTR_DISABLE;
    channelConfig3.timer_sel = LEDC_TIMER_0;
    channelConfig3.duty = 0;

    ledc_channel_config(&channelConfig1);
    ledc_channel_config(&channelConfig2);
    ledc_channel_config(&channelConfig3);

    //El mismo Timer Config aplica a todos los canales PWM
    ledc_timer_config_t timerConfig = {0};
    timerConfig.speed_mode = LEDC_HIGH_SPEED_MODE;
    timerConfig.duty_resolution = LEDC_TIMER_10_BIT;
    timerConfig.timer_num = LEDC_TIMER_0;
    timerConfig.freq_hz = 20000; //20 kHz

    ledc_timer_config(&timerConfig);
    

    return ESP_OK;
}

esp_err_t set_pwm_duty(void)
{
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, duty1);
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_1, duty2);
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_2, duty3);

    //Para que aplique el PWM, ahora hay que llamar a esta función
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0);
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_1);
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_2);

    return ESP_OK;
}
