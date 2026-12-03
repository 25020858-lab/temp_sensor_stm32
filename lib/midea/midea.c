#include "midea.h"
#include "stm32f1xx.h"

void Midea_Delay_us(uint16_t time) 
{
	TIM4->CNT = 0;
	TIM4->CR1 |= TIM_CR1_CEN;
	while (TIM4->CNT < time) 
	{
		// do nothing
	}
	TIM4->CR1 &= ~TIM_CR1_CEN;
}
void delay_ms(uint32_t ms)
{
	while (ms--)
	{
		Midea_Delay_us(1000);
	}
}
void Midea_Send_mark_us(uint16_t time) 
{
	TIM3->CCR1 = 577;
	TIM3->CCER |= TIM_CCER_CC1E;
	TIM3->CR1 |= TIM_CR1_CEN;

	TIM4->CR1 |= TIM_CR1_CEN;
	uint16_t start = TIM4->CNT;
	while ((uint16_t)(TIM4->CNT - start) < time) 
	{
	}

	TIM3->CCR1 = 0;
	TIM3->CCER &= ~TIM_CCER_CC1E;
	TIM3->CR1 &= ~TIM_CR1_CEN;
	GPIOA->BSRR = GPIO_BSRR_BR6;
	TIM4->CR1 &= ~TIM_CR1_CEN;
}
void Midea_Function (Midea_FunctionEnumTypeDef function) 
{
	//header
	Midea_Send_mark_us(9000);
	Midea_Delay_us(4500);
	// 48 bit
	for (uint16_t i = 0; i < 48; i++) 
	{
		Midea_Send_mark_us(560);
		if (function__bit_arr[function][i] == 0) Midea_Delay_us(560);
		else Midea_Delay_us(1690);
	}
	Midea_Send_mark_us(560);
}
static Midea_FanState cur_state = {
	.on    = 0,
	.mode  = MIDEA_MODE_NORMAL,
	.speed = 0
};

static void Midea_SendRepeat(Midea_FunctionEnumTypeDef btn, uint8_t count)
{
	for (uint8_t i = 0; i < count; i++)
	{
		Midea_Function(btn);
		delay_ms(1000);
	}
}

Midea_FanState Midea_GetState(void)
{
	return cur_state;
}

void Midea_SetState(Midea_FanState target)
{
	// 1. Cần TẮT quạt
	if (!target.on)
	{
		if (cur_state.on)
		{
			Midea_SendRepeat(POWER, 1);
			cur_state.on = 0;
		}
		return;
	}

	// 2. Cần BẬT quạt (khi ON mặc định ở NORMAL, speed = 1)
	if (!cur_state.on)
	{
		Midea_SendRepeat(POWER, 1);
		cur_state.on    = 1;
		cur_state.mode  = MIDEA_MODE_NORMAL;
		cur_state.speed = 0; // speed 1
	}

	// 3. Chuyển MODE theo vòng tròn: NORMAL -> RHYTHM -> NIGHT -> SILENT -> NORMAL
	//    (khi về NORMAL, quạt giữ nguyên speed cũ nên cur_state.speed giữ nguyên)
	if (cur_state.mode != target.mode)
	{
		uint8_t presses = (uint8_t)((target.mode + MIDEA_MODE_COUNT - cur_state.mode) % MIDEA_MODE_COUNT);
		Midea_SendRepeat(MODE, presses);
		cur_state.mode = target.mode;
	}

	// 4. Chỉnh SPEED (chỉ chỉnh khi đang ở NORMAL)
	if (cur_state.mode == MIDEA_MODE_NORMAL && cur_state.speed != target.speed)
	{
		uint8_t presses = (uint8_t)((target.speed + 3 - cur_state.speed) % 3);
		Midea_SendRepeat(SPEED, presses);
		cur_state.speed = target.speed;
	}
}

typedef struct
{
	float          max_temp;
	Midea_FanState state;
} Midea_TempRule;

static const Midea_TempRule temp_table[] = {
	{ 23.0f,  { .on = 0, .mode = MIDEA_MODE_NORMAL, .speed = 0 } }, // < 23°C  : OFF
	{ 25.0f,  { .on = 1, .mode = MIDEA_MODE_SILENT, .speed = 0 } }, // < 25°C  : SILENT
	{ 28.0f,  { .on = 1, .mode = MIDEA_MODE_NORMAL, .speed = 0 } }, // < 28°C  : NORMAL SP1
	{ 32.0f,  { .on = 1, .mode = MIDEA_MODE_NORMAL, .speed = 1 } }, // < 32°C  : NORMAL SP2
	{ 999.0f, { .on = 1, .mode = MIDEA_MODE_NORMAL, .speed = 2 } }, // >= 32°C : NORMAL SP3
};

void Midea_UpdateByTemp(float temp)
{
	for (uint8_t i = 0; i < (uint8_t)(sizeof(temp_table) / sizeof(temp_table[0])); i++)
	{
		if (temp < temp_table[i].max_temp)
		{
			Midea_SetState(temp_table[i].state);
			return;
		}
	}
}











