/*
 * control.h
 *
 *  Created on: Mar 25, 2026
 *      Author: nicolas
 */

#ifndef SRC_CONTROL_CONTROL_H_
#define SRC_CONTROL_CONTROL_H_

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "stm32g4xx_hal.h"
#include "control/motor.h"
#include "acquisition/encoder.h"
#include "user_interface/shell.h"

typedef enum{
    LOOP_OPENED,
	LOOP_CLOSED,
	LOOP_UNDEFINED,
} loop_t;

typedef enum{
	PWM_DISABLED,
	PWM_ENABLED,
} enable_pwm_t;

typedef struct h_control_struct {
    h_motor_t* hmotor;
    h_encoder_t* hencoder;

    /* --- Boucle externe : Vitesse C_Omega(s) (100 Hz) --- */
    float target; // Consigne en RPM (Vr)
    float a0, a1, a2;
    float b0, b1, b2;
    float e_k, e_k_1, e_k_2;
    float u_k, u_k_1, u_k_2; // Sortie de C_Omega(s) -> consigne de courant I_ref

    /* --- Saturation --- */
    float i_max; // Courant max en Ampères (ex: 10.0 A)

    /* --- Boucle interne : Courant C_I(s) (Haute fréquence) --- */
    float i_target;     // Consigne de courant après saturation (A)
    float i_meas;       // Courant mesuré (A)
    float kp_i;         // Gain proportionnel de C_I
    float ki_i;         // Gain intégral de C_I (multiplié par Te_i)
    float i_err;        // Erreur de courant
    float i_integral;   // Terme intégral (avec anti-windup)
    float v_cmd;        // Tension de commande V(s) normalisée entre -1 et +1

    loop_t loop_status;
    enable_pwm_t pwm_status;
    uint8_t reset;
} h_control_t;

/* Nouvelle fonction rapide appelée depuis l'interruption ADC */
void controlCurrentUpdate(h_control_t *hctrl, float measured_current);
int controlShellSetCurrentGains(h_shell_t* h_shell, int argc, char** argv);
int controlShellSetIMax(h_shell_t* h_shell, int argc, char** argv);

extern h_control_t h_control1;

void controlInit(h_control_t *hctrl, h_motor_t *hmotor, h_encoder_t *hencoder, float a1, float a2, float b0, float b1, float b2);
void controlSetLoop(h_control_t *hctrl, loop_t mode);
void controlUpdate(h_control_t *hctrl);
void controlUpdateMotorSpeed(h_control_t *hctrl);
int controlSetCoeff(h_control_t *hctrl, char* coeff, float value);
int controlShellSetMode(h_shell_t* h_shell, int argc, char** argv);
int controlShellSetCoeff(h_shell_t* h_shell, int argc, char** argv);
int controlShellResetCoeff(h_shell_t* h_shell, int argc, char** argv);
int controlShellSetPwnEnable(h_shell_t* h_shell, int argc, char** argv);
int controlShellSetPwnDisable(h_shell_t* h_shell, int argc, char** argv);
int controlShellSetTarget(h_shell_t* h_shell, int argc, char** argv);
int controlShellGetCurrent(h_shell_t* h_shell, int argc, char** argv);

#endif /* SRC_CONTROL_CONTROL_H_ */
