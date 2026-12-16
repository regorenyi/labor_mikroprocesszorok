#include "motor.h"
#include "tim.h"

int32_t set_speed_percent;
uint16_t Motor_PWMDuty;
uint8_t encoder_state;
int32_t encoder_position_act;
int32_t encoder_position_prev;
int32_t enc_error;
float encoder_speed_rpm;
float output_speed_rpm;

void Motor_init(void)
{
	enc_error = 0;
	Motor_PWMDuty = 0;
	encoder_state = 0;
	encoder_position_act = 0;
	encoder_position_prev = 0;
	encoder_speed_rpm = 0.0f;
	output_speed_rpm = 0.0f;

	/* Alapertelmezett Standby allapot (FIN = L, RIN = L) */
	Motor_setStandby();

	/* TIM10 tenyleges elinditasa megszakitasos uzemmodban az RPM mereshez */
	HAL_TIM_Base_Start_IT(&htim10);
	HAL_TIM_PWM_Start(&htim14, TIM_CHANNEL_1);
}

void Motor_setPWMDuty(uint16_t value)
{
	Motor_PWMDuty = value;
	__HAL_TIM_SET_COMPARE(&htim14, TIM_CHANNEL_1, value);
}

void Motor_setDirection(uint8_t dir)
{
	if (dir == Motor_DIR_FORWARD)
	{
		HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_RESET);
#ifdef MOTOR_FIN_Pin
		HAL_GPIO_WritePin(MOTOR_FIN_GPIO_Port, MOTOR_FIN_Pin, GPIO_PIN_SET);
#endif
#ifdef MOTOR_RIN_Pin
		HAL_GPIO_WritePin(MOTOR_RIN_GPIO_Port, MOTOR_RIN_Pin, GPIO_PIN_RESET);
#endif
	}
	else if (dir == Motor_DIR_REVERSE)
	{
		HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_SET);
#ifdef MOTOR_FIN_Pin
		HAL_GPIO_WritePin(MOTOR_FIN_GPIO_Port, MOTOR_FIN_Pin, GPIO_PIN_RESET);
#endif
#ifdef MOTOR_RIN_Pin
		HAL_GPIO_WritePin(MOTOR_RIN_GPIO_Port, MOTOR_RIN_Pin, GPIO_PIN_SET);
#endif
	}
}

void Motor_setBrake(void)
{
	Motor_setPWMDuty(0);
#ifdef MOTOR_FIN_Pin
	HAL_GPIO_WritePin(MOTOR_FIN_GPIO_Port, MOTOR_FIN_Pin, GPIO_PIN_SET);
#endif
#ifdef MOTOR_RIN_Pin
	HAL_GPIO_WritePin(MOTOR_RIN_GPIO_Port, MOTOR_RIN_Pin, GPIO_PIN_SET);
#endif
}

void Motor_setStandby(void)
{
	Motor_setPWMDuty(0);
#ifdef MOTOR_FIN_Pin
	HAL_GPIO_WritePin(MOTOR_FIN_GPIO_Port, MOTOR_FIN_Pin, GPIO_PIN_RESET);
#endif
#ifdef MOTOR_RIN_Pin
	HAL_GPIO_WritePin(MOTOR_RIN_GPIO_Port, MOTOR_RIN_Pin, GPIO_PIN_RESET);
#endif
}

void Motor_setPWMDutyPercent(float value)
{
	uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim14);
	uint32_t duty = 0;

	if (value > 0.0f)
	{
		Motor_setDirection(Motor_DIR_FORWARD);
		if (value > 100.0f) value = 100.0f;
		duty = (uint32_t)((float)arr * (value / 100.0f));
		Motor_setPWMDuty((uint16_t)duty);
	}
	else if (value < 0.0f)
	{
		Motor_setDirection(Motor_DIR_REVERSE);
		if (value < -100.0f) value = -100.0f;
		duty = (uint32_t)((float)arr * (-value / 100.0f));
		Motor_setPWMDuty((uint16_t)duty);
	}
	else
	{
		/* 0% eseten dinamikus fekezes (vagy Motor_setStandby() szabadonfutashoz) */
		Motor_setBrake();
	}
}

void updateEncoderPosition(uint8_t phaseA, uint8_t phaseB)
{
	uint8_t s = encoder_state & 3;
	if (phaseA) s |= 4;
	if (phaseB) s |= 8;

	switch (s) {
		case 0: case 5: case 10: case 15:
			break;
		case 1: case 7: case 8: case 14:
			encoder_position_act++; break;
		case 2: case 4: case 11: case 13:
			encoder_position_act--; break;
		default:
			enc_error++; break;
	}
	encoder_state = (s >> 2);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == ENC_PHASE_A_Pin || GPIO_Pin == ENC_PHASE_B_Pin)
	{
		updateEncoderPosition(
			HAL_GPIO_ReadPin(ENC_PHASE_A_GPIO_Port, ENC_PHASE_A_Pin),
			HAL_GPIO_ReadPin(ENC_PHASE_B_GPIO_Port, ENC_PHASE_B_Pin)
		);
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM10)
	{
		int32_t position_difference = encoder_position_act - encoder_position_prev;
		encoder_position_prev = encoder_position_act;

		float frequency = (float)SystemCoreClock / ((float)(htim->Init.Period + 1) * (float)(htim->Init.Prescaler + 1));
		float speed = (float)position_difference * frequency;
		speed /= (MOTOR_ENCODER_RESOLUTION * MOTOR_ENCODER_STEPS);

		encoder_speed_rpm = speed * 60.0f;
		output_speed_rpm = encoder_speed_rpm / MOTOR_GEAR_RATIO;
	}
}
