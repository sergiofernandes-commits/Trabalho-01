#include "driverlib.h"
#include "device.h"
#include "board.h"
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>

//Parametros do sistema 
#define LED_APAGADO     1
#define LED_LIGADO      0    

//Variaveis 
#define BUFFER_SIZE 256
#define FILTRO_TAM 16

float Senoide[BUFFER_SIZE];
static float theta = 0.0f;
uint16_t idx = 0;

float SenoideFiltrada[BUFFER_SIZE];

float bufferFiltro[FILTRO_TAM] = {0};
uint16_t idxFiltro = 0;
float somaFiltro = 0.0f;

uint16_t SinalDigital[BUFFER_SIZE];

uint16_t pwmCounter = 0;
#define PWM_MAX 100 // Definindo a resolução do brilho

volatile bool g_enableModulation = true;

// Main
void main(void)
{
    // Device Initialization
    Device_init();
    Device_initGPIO();

    // Configuração dos LEDs 
    GPIO_setDirectionMode(31, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(31, GPIO_PIN_TYPE_STD);
    GPIO_writePin(31, LED_APAGADO);

    GPIO_setDirectionMode(34, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(34, GPIO_PIN_TYPE_STD);
    GPIO_writePin(34, LED_APAGADO);

    Interrupt_initModule();
    Interrupt_initVectorTable();
    EINT;
    ERTM;

    while (1) 
    {
        // Modela a senoide
        theta += 0.05f;

        if(theta >= 6.283185f)
            theta = 0.0f;

        float ruido = ((float)rand() / RAND_MAX) * 100.0f - 50.0f;
        Senoide[idx] = 2048.0f + 1000.0f * sinf(theta) + ruido;

        // Filtro de media movel
        somaFiltro -= bufferFiltro[idxFiltro];
        bufferFiltro[idxFiltro] = Senoide[idx];
        somaFiltro += bufferFiltro[idxFiltro];

        idxFiltro++;
        if(idxFiltro >= FILTRO_TAM)
            idxFiltro = 0;

        SenoideFiltrada[idx] = somaFiltro / FILTRO_TAM;

        // Converte para digital
        if(SenoideFiltrada[idx] >= 2048.0f)
            SinalDigital[idx] = 1;
        else
            SinalDigital[idx] = 0;

        // PWM
        float diferenca = SenoideFiltrada[idx] - 2048.0f;
        if(diferenca < 0) diferenca = -diferenca; 
        
        uint16_t dutyCycle = (uint16_t)(diferenca / 10.0f); 


        // Acedimento dos leds 
        if (g_enableModulation == true) 
        {
            
            for(pwmCounter = 0; pwmCounter < PWM_MAX; pwmCounter++)
            {
                if(SinalDigital[idx] == 0) 
                {
                    
                    if(pwmCounter < dutyCycle) GPIO_writePin(31, LED_LIGADO);
                    else GPIO_writePin(31, LED_APAGADO);
                    
                    GPIO_writePin(34, LED_APAGADO);
                }
                else 
                {
                    GPIO_writePin(31, LED_APAGADO);
                    
                    if(pwmCounter < dutyCycle) GPIO_writePin(34, LED_LIGADO);
                    else GPIO_writePin(34, LED_APAGADO);
                }
                
                
                DEVICE_DELAY_US(800); 
            }
        }
        else 
        {
            GPIO_writePin(31, LED_APAGADO);
            GPIO_writePin(34, LED_APAGADO);
            DEVICE_DELAY_US(80000); 
        }

        idx++;
        if(idx >= BUFFER_SIZE)
            idx = 0;

        
    }
}