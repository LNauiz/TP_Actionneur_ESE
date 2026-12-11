#include <stdio.h>
#include <stdlib.h>
#include "acquisition/analog.h"
#include "user_interface/shell.h"
#include "control/motor.h"
#include "adc.h"
#include "main.h"
#include "tim.h"
#include "control/control.h"

#define DIV_FREQ 400
h_analoginput_t h_analogInput1;
uint32_t idx_div = 0;
float I_u = 0;
volatile uint8_t analog_overcurrent_flag = 0;

HAL_StatusTypeDef analogInputInit(h_analoginput_t *analogInput, ADC_HandleTypeDef* hadc, int nb_channels){
	analogInput->hadc = hadc;
	analogInput->nb_channels = nb_channels;
    HAL_ADC_Start_DMA(analogInput->hadc, (uint32_t*) analogInput->raw_values, (uint32_t) analogInput->nb_channels);
    return HAL_OK;
}

HAL_StatusTypeDef analogInputPrint(h_analoginput_t *analogInput)
{
	for(int idx = 0; idx < analogInput->nb_channels; idx++){
		analogInput->values[idx] = (((float)analogInput->raw_values[idx]*3.3f/4096.0f)-analogInput->offset[idx])*analogInput->gain[idx];
//		printf("%4d, %2.3f %c \t", analogInput->raw_values[idx], analogInput->values[idx], analogInput->unit[idx]);

	}
//	printf("U_u:%.3f,",analogInput->values[0]);
//	printf("U_v:%.3f,",analogInput->values[1]);
//	printf("I_u:%.3f,",analogInput->values[3]);
//	printf("I_v:%.3f",analogInput->values[4]);
//	printf("\r\n");
    return HAL_OK;
}

#include "control/control.h" // À ajouter en haut de analog.c

void analogInputUpdate(h_analoginput_t *analogInput)
{
    for (int idx = 0; idx < analogInput->nb_channels; idx++) {
        analogInput->values[idx] = (((float)analogInput->raw_values[idx] * 3.3f / 4096.0f)
                                    - analogInput->offset[idx]) * analogInput->gain[idx];
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    /* 1. Conversion immédiate des mesures brutes en Volt / Ampères */
    analogInputUpdate(&h_analogInput1);

    /* 2. Récupération du courant phase U (capteur LEM GO 10-SME/SP3) */
    I_u = h_analogInput1.values[3];

    /* 3. Protection surintensité matérielle/logicielle (sans printf !) */
    if (I_u > 20.0f || I_u < -20.0f) {
        h_control1.pwm_status = PWM_DISABLED;
        motorStop(&h_motor1);
        return;
    }

    /* 4. Exécution de la boucle interne de courant C_I(s) */
    controlCurrentUpdate(&h_control1, I_u);
}
