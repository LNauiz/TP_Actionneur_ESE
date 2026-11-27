#include <stdio.h>
#include <stdlib.h>
#include "control/motor.h"
#include "main.h"
#include "tim.h"

h_motor_t h_motor1;

/* Init */
HAL_StatusTypeDef motorInit(h_motor_t *motor,
		TIM_HandleTypeDef* htim,
		uint32_t channels,
		float k, float vmax, float speed_max){

	motor->htim = htim;
	motor->channels = channels;
	motor->k = k;
	motor->vmax = vmax;
	motor->speed_max = speed_max;

	motor->speed_target = 0;
	motor->duty = 0.5f + motor->speed_target / (2.0f * motor->speed_max);

	motor->ccr = __HAL_TIM_GET_AUTORELOAD(motor->htim) / 2;
	motor->ccr_target = __HAL_TIM_GET_AUTORELOAD(motor->htim) / 2;

	motor->started = 0;

	//	shellAdd(&hshell1, "setMotorDuty", motorShellSetDuty, "Set instant duty cycle");
	//	shellAdd(&hshell1, "setMotorRPM", motorShellSetRPM, "Set instant RPM Target");
	//	shellAdd(&hshell1, "setMotorStart", motorShellStart, "Start PWM");
	//	shellAdd(&hshell1, "setMotorStop", motorShellStop, "Stop PWM");

	return HAL_OK;
}


/* RPM -> duty */
HAL_StatusTypeDef motorSetSpeed(h_motor_t *motor, float rpm){

	if(rpm > motor->speed_max) rpm = motor->speed_max;
	if(rpm < -motor->speed_max) rpm = -motor->speed_max;

	motor->speed_target = rpm;

	motor->duty = 0.5f + (0.5f * rpm / motor->speed_max);

	motorUpdate(motor);

	return HAL_OK;
}


HAL_StatusTypeDef motorSetDutyCycle(h_motor_t *motor, float duty){
	if(duty > 1.0f) duty = 1.0f;
	if(duty < 0.0f) duty = 0.0f;

	motor->duty = duty;

	motorUpdate(motor);

	return HAL_OK;
}

/* Application PWM (complémentaire décalée) */
HAL_StatusTypeDef motorUpdate(h_motor_t *motor){

	uint32_t ARR = __HAL_TIM_GET_AUTORELOAD(motor->htim);
	motor->ccr_target = (uint32_t)(motor->duty * ARR);

	if(motor->ccr_target > ARR - 10) motor->ccr_target = ARR - 10;
	if(motor->ccr_target < 10) motor->ccr_target = 10;

	if(motor->ccr + 50 < motor->ccr_target){
		motor->ccr += 50;
	}
	else if (motor->ccr > motor->ccr_target + 50){
		motor->ccr -= 50;
	}
	else{
		motor->ccr = motor->ccr_target;
	}

	__HAL_TIM_SET_COMPARE(motor->htim, TIM_CHANNEL_1, motor->ccr);
	__HAL_TIM_SET_COMPARE(motor->htim, TIM_CHANNEL_2, ARR - motor->ccr);

	return HAL_OK;
}

/* Start */
HAL_StatusTypeDef motorStart(h_motor_t *motor){

	motor->speed_target = 0;
	motor->duty = 0.5f;
	motor->ccr = __HAL_TIM_GET_AUTORELOAD(motor->htim) / 2;

	motorUpdate(motor);

	HAL_TIM_PWM_Start(motor->htim, TIM_CHANNEL_1);
	HAL_TIMEx_PWMN_Start(motor->htim, TIM_CHANNEL_1);

	HAL_TIM_PWM_Start(motor->htim, TIM_CHANNEL_2);
	HAL_TIMEx_PWMN_Start(motor->htim, TIM_CHANNEL_2);

	motor->started = 1;

	return HAL_OK;
}

/* Stop */
HAL_StatusTypeDef motorStop(h_motor_t *motor){

	HAL_TIM_PWM_Stop(motor->htim, TIM_CHANNEL_1);
	HAL_TIMEx_PWMN_Stop(motor->htim, TIM_CHANNEL_1);

	HAL_TIM_PWM_Stop(motor->htim, TIM_CHANNEL_2);
	HAL_TIMEx_PWMN_Stop(motor->htim, TIM_CHANNEL_2);

	motor->speed_target = 0;
	motor->duty = 0.5f;
	motor->ccr = __HAL_TIM_GET_AUTORELOAD(motor->htim) / 2;

	motor->started = 0;

	return HAL_OK;
}

/* Debug */
HAL_StatusTypeDef motorPrint(h_motor_t *motor){

	printf("Speed: %.2f rpm\tDuty: %.2f\r\n",
			motor->speed_target,
			motor->duty);

	return HAL_OK;
}

int motorShellSetDuty(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	float duty = atof(argv[1]);
	if(duty < 0.0f || 1.0f < duty) return 1;

	motorSetSpeed(&h_motor1, (2.0f * duty - 1.0f) * h_motor1.speed_max);

	return 0;
}

int motorShellSetRPM(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	float rpm = atof(argv[1]);
	if(rpm < -h_motor1.speed_max || rpm > h_motor1.speed_max) return 1;

	motorSetSpeed(&h_motor1, rpm);

	return 0;
}

int motorShellStart(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;
	motorStart(&h_motor1);
	return 0;
}

int motorShellStop(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;
	motorStop(&h_motor1);
	return 0;
}
