#ifndef MIDEA_H
#define MIDEA_H
#include <stdint.h>
typedef enum 
{
	POWER,
	SPEED,
	SWING,
	MODE,
	SILENT,
}Midea_FunctionEnumTypeDef;
typedef enum 
{
	MIDEA_MODE_NORMAL = 0,
	MIDEA_MODE_RHYTHM = 1,
	MIDEA_MODE_NIGHT  = 2,
	MIDEA_MODE_SILENT = 3,
	MIDEA_MODE_COUNT  = 4
} Midea_ModeTypeDef;

typedef struct
{
	uint8_t           on;    // 0: OFF, 1: ON
	Midea_ModeTypeDef mode;  // NORMAL -> RHYTHM -> NIGHT -> SILENT -> NORMAL
	uint8_t           speed; // 0: SP1, 1: SP2, 2: SP3
} Midea_FanState;
static const uint8_t function__bit_arr[6][48] = {
    {1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0,      //power
    0, 0, 1, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 1, 1, 1, 1, 1},
		
		{1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 0, 0, 0, 0, 0,      //speed
    0, 0, 0, 1, 1, 1, 1, 1,
    1, 1, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 1, 1, 1, 1},

		{1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 1, 0, 0, 0,      //swing
    0, 0, 1, 1, 0, 1, 1, 1,
    1, 1, 0, 0, 1, 0, 0, 0,
    0, 0, 1, 1, 0, 1, 1, 1},
		
		{1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 0, 1, 0, 0, 0, 0,      //mode
    0, 0, 1, 0, 1, 1, 1, 1,
    1, 1, 0, 1, 0, 0, 0, 0,
    0, 0, 1, 0, 1, 1, 1, 1},

		{1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 1, 1, 1,      //silent
    1, 1, 1, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 1, 1, 1},
		
		{1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 1, 0, 1, 0,
    1, 1, 1, 1, 0, 1, 0, 1,
    0, 0, 0, 0, 1, 0, 1, 0,
    1, 1, 1, 1, 0, 1, 0, 1}
};
void Midea_Delay_us(uint16_t time);
void delay_ms(uint32_t ms);
void Midea_Function(Midea_FunctionEnumTypeDef function);
void Midea_SetState(Midea_FanState target);
void Midea_UpdateByTemp(float temp);
Midea_FanState Midea_GetState(void);
#endif









