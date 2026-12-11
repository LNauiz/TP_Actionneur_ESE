/*
 * control.c
 *
 *  Created on: Mar 25, 2026
 *      Author: nicolas
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "stm32g4xx_hal.h"
#include "user_interface/shell.h"
#include "control/control.h"
#include "control/motor.h"




h_control_t h_control1;
/**
 * @brief Initialise le contrôleur
 */
void controlInit(h_control_t *hctrl,
		h_motor_t *hmotor,
		h_encoder_t *hencoder,
		float a1, float a2, float b0, float b1, float b2){
	hctrl->hmotor = hmotor;
	hctrl->hencoder = hencoder;
	hctrl->target = 0;

	hctrl->a0 = 1.0;
	hctrl->a1 = a1;
	hctrl->a2 = a2;
	hctrl->b0 = b0;
	hctrl->b1 = b1;
	hctrl->b2 = b2;

	hctrl->loop_status = LOOP_OPENED;
	hctrl->pwm_status = PWM_DISABLED;

	hctrl->reset = 1;

	/* Reset mémoire */
	hctrl->e_k = 0;
	hctrl->e_k_1 = 0;
	hctrl->e_k_2 = 0;

	hctrl->u_k = 0;
	hctrl->u_k_1 = 0;
	hctrl->u_k_2 = 0;

	hctrl->i_max = 10.0f;       // Limite de sécurité par défaut (A)
	hctrl->i_target = 0.0f;
	hctrl->i_meas = 0.0f;
	hctrl->kp_i = 0.0f;
	hctrl->ki_i = 0.0f;
	hctrl->i_err = 0.0f;
	hctrl->i_integral = 0.0f;
	hctrl->v_cmd = 0.0f;

	shellAdd(&hshell1, "setCurrentGains", controlShellSetCurrentGains, "set kp_i and ki_i");
	shellAdd(&hshell1, "setIMax", controlShellSetIMax, "set max current saturation (A)");
	shellAdd(&hshell1, "getCurrent", controlShellGetCurrent, "print measured and target current (A)");

	shellAdd(&hshell1, "setControlMode", controlShellSetMode, "Change open/close loop");
	shellAdd(&hshell1, "setControlCoeff", controlShellSetCoeff, "set a1, a2, b0, b1 and b2 coeff");
	shellAdd(&hshell1, "setControlResetCoeff", controlShellResetCoeff, "reset a1, a2, b0, b1 and b2 coeff");
	shellAdd(&hshell1, "setControlPwmEnable", controlShellSetPwnEnable, "activate pwm");
	shellAdd(&hshell1, "setControlPwmDisable", controlShellSetPwnDisable, "deactivate pwm");
	shellAdd(&hshell1, "setControlTarget", controlShellSetTarget, "set motor target speed");

}

/**
 * @brief Change le mode de boucle
 */
void controlSetLoop(h_control_t *hctrl, loop_t mode){
	hctrl->pwm_status = PWM_DISABLED;
	hctrl->loop_status = mode;
	hctrl->reset = 1;
}

/**
 * @brief Mise à jour du contrôleur
 * @param hctrl Pointeur sur la structure de contrôle
 */
void controlUpdate(h_control_t *hctrl)
{
	/* Calcul erreur vitesse */
	hctrl->e_k = hctrl->target - encoderGetSpeed(hctrl->hencoder);

	if (hctrl->loop_status == LOOP_CLOSED)
	{
		/* Correcteur de vitesse C_Omega(s) */
		hctrl->u_k =  hctrl->b0 * hctrl->e_k
				+ hctrl->b1 * hctrl->e_k_1
				+ hctrl->b2 * hctrl->e_k_2
				- hctrl->a1 * hctrl->u_k_1
				- hctrl->a2 * hctrl->u_k_2;

		/* Bloc de saturation : la sortie de C_Omega devient la consigne de courant */
		if (hctrl->u_k > hctrl->i_max) {
			hctrl->i_target = hctrl->i_max;
		} else if (hctrl->u_k < -hctrl->i_max) {
			hctrl->i_target = -hctrl->i_max;
		} else {
			hctrl->i_target = hctrl->u_k;
		}
	}
	else if (hctrl->loop_status == LOOP_OPENED)
	{
		/* En boucle ouverte, target pilote directement la commande */
		hctrl->u_k = hctrl->target;
		hctrl->i_target = 0.0f;
	}
	else
	{
		hctrl->u_k = 0.0f;
		hctrl->i_target = 0.0f;
		hctrl->i_integral = 0.0f;
	}

	hctrl->e_k_2 = hctrl->e_k_1;
	hctrl->e_k_1 = hctrl->e_k;
	hctrl->u_k_2 = hctrl->u_k_1;
	hctrl->u_k_1 = hctrl->u_k;
}

void controlUpdateMotorSpeed(h_control_t *hctrl){
	if(hctrl->pwm_status == PWM_DISABLED || hctrl->loop_status == LOOP_UNDEFINED){
		if(hctrl->hmotor->started){
			motorStop(hctrl->hmotor);
		}
	}
	else{
		if(!hctrl->hmotor->started){
			motorStart(hctrl->hmotor);
		}
		motorSetDutyCycle(hctrl->hmotor, (1.0f + hctrl->u_k / hctrl->hmotor->speed_max) / 2.0f);
	}

}

int controlSetCoeff(h_control_t *hctrl, char* coeff, float value){
	hctrl->pwm_status = PWM_DISABLED;
	hctrl->target = 0;
	hctrl->reset = 1;
	hctrl->hmotor->ccr = __HAL_TIM_GET_AUTORELOAD(hctrl->hmotor->htim)/2;
	hctrl->hmotor->ccr_target = __HAL_TIM_GET_AUTORELOAD(hctrl->hmotor->htim)/2;

	if(strcmp(coeff,"a1")==0){
		hctrl->a1 = value;
		return 0;
	}
	else if(strcmp(coeff,"a2")==0){
		hctrl->a2 = value;
		return 0;
	}
	else if(strcmp(coeff,"b0")==0){
		hctrl->b0 = value;
		return 0;
	}
	else if(strcmp(coeff,"b1")==0){
		hctrl->b1 = value;
		return 0;
	}
	else if(strcmp(coeff,"b2")==0){
		hctrl->b2 = value;
		return 0;
	}


	return 1;
}

void controlCurrentUpdate(h_control_t *hctrl, float measured_current)
{
	hctrl->i_meas = measured_current;

	if (hctrl->pwm_status == PWM_DISABLED || hctrl->loop_status == LOOP_UNDEFINED)
	{
		hctrl->i_integral = 0.0f;
		hctrl->v_cmd = 0.0f;
		return;
	}

	if (hctrl->loop_status == LOOP_CLOSED)
	{
		/* Erreur de courant : e_I = I_ref - I_mes */
		hctrl->i_err = hctrl->i_target - hctrl->i_meas;

		/* Correcteur PI de courant C_I(s) avec anti-windup */
		hctrl->i_integral += hctrl->ki_i * hctrl->i_err;
		if (hctrl->i_integral > 1.0f)  hctrl->i_integral = 1.0f;
		if (hctrl->i_integral < -1.0f) hctrl->i_integral = -1.0f;

		hctrl->v_cmd = (hctrl->kp_i * hctrl->i_err) + hctrl->i_integral;

		/* Saturation de la tension de commande V(s) entre -1 et +1 */
		if (hctrl->v_cmd > 1.0f)  hctrl->v_cmd = 1.0f;
		if (hctrl->v_cmd < -1.0f) hctrl->v_cmd = -1.0f;

		/* Application directe au pont en H (0.5 = 0V, 1.0 = +Vmax, 0.0 = -Vmax) */
		float duty = 0.5f * (1.0f + hctrl->v_cmd);
		motorSetDutyCycle(hctrl->hmotor, duty);
	}
}

int controlShellSetMode(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	if(strcmp(argv[1],"close")==0){
		controlSetLoop(&h_control1,LOOP_CLOSED);
		return 0;
	}
	else if(strcmp(argv[1],"open")==0){
		controlSetLoop(&h_control1,LOOP_OPENED);
		return 0;
	}
	return 1;
}

int controlShellSetCoeff(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 3) return 1;

	return controlSetCoeff(&h_control1, argv[1],atof(argv[2]));
}

int controlShellResetCoeff(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;

	controlSetCoeff(&h_control1, "a1", 0);
	controlSetCoeff(&h_control1, "a2", 0);
	controlSetCoeff(&h_control1, "b0", 0);
	controlSetCoeff(&h_control1, "b1", 0);
	controlSetCoeff(&h_control1, "b2", 0);
	return 0;
}

int controlShellSetPwnEnable(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;
	h_control1.pwm_status = PWM_ENABLED;
	return 0;
}

int controlShellSetPwnDisable(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;
	h_control1.pwm_status = PWM_DISABLED;
	return 0;
}

int controlShellSetTarget(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	h_control1.target = atof(argv[1]);
	return 0;
}

int controlShellSetCurrentGains(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 3) return 1;

	h_control1.kp_i = atof(argv[1]);
	h_control1.ki_i = atof(argv[2]);
	h_control1.i_integral = 0.0f;

	return 0;
}

int controlShellSetIMax(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;

	float val = atof(argv[1]);
	if(val < 0.0f) val = -val;
	h_control1.i_max = val;

	return 0;
}

int controlShellGetCurrent(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;

	int size = snprintf(h_shell->print_buffer, SHELL_PRINT_BUFFER_SIZE,
			"I_meas: %.3f A | I_target: %.3f A | I_err: %.3f A | V_cmd: %.3f\r\n",
			h_control1.i_meas,
			h_control1.i_target,
			h_control1.i_err,
			h_control1.v_cmd);
	h_shell->drv.transmit(h_shell->print_buffer, size);

	return 0;
}
