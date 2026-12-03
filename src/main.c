#include "stm32f1xx.h"
#include <stdio.h>
#include "midea.h"
#include <math.h>
#include "tft.h"

void clock_init(void);
void systick_init(void);
uint32_t millis(void);
void gpio_init(void);
void tim3_init(void);
void tim4_init(void);
void adc1_init(void);
void adc1_start(void);
void adc1_poll(void);
uint16_t adc1_getvalue(void);
void spi1_init(void);
void spi1_master_transmit(uint8_t data);
void spi1_master_transmit_buf(const uint8_t *data, uint16_t len);

float temp;
uint16_t previous_time = 0;
uint16_t buffer[450];
// volatile uint16_t idx = 0;
// volatile uint8_t current_speed = 1;
// volatile uint8_t previous_speed = 1;
// volatile int diff = 0;
// volatile uint8_t on = 0;
// volatile uint8_t silent = 0;
uint16_t x = 0;
uint16_t y = 0;
uint32_t start_time;
static volatile uint32_t systick_ms = 0;

void SysTick_Handler(void)
{
  systick_ms++;
}

void systick_init(void)
{
  SysTick_Config(64000); // 64 MHz / 64000 = 1 kHz (1 ms)
}

uint32_t millis(void)
{
  return systick_ms;
}

int main(void)
{
  clock_init();
  systick_init();
  gpio_init();
  tim3_init();
  tim4_init();
  spi1_init();
  adc1_init();
	uint8_t flag = 1;
	volatile uint16_t bits_idx = 0;
	TFT_Init(u8InitCmdList);
	TFT_FillScreen(BLACK);
	delay_ms(100);
	start_time = millis();
  while (1)
  {
		char buffer[16];
		float sum = 0;
		for (uint8_t i = 0; i < 10; i++) 
		{
			adc1_start();
			adc1_poll();
			sum += adc1_getvalue() * 22.0/273;
			delay_ms(10);
		}
		temp = sum / 10.0 - 8;
		snprintf(buffer, sizeof(buffer), "%ld", lround(temp));
		TFT_WriteString(buffer);
		x = 0; y = 0;
		Midea_UpdateByTemp(temp);
		delay_ms(1000);
	}
}
void clock_init(void) 
{
  RCC->CR |= RCC_CR_HSEON;
  while (!(RCC->CR & RCC_CR_HSERDY));

  FLASH->ACR |= FLASH_ACR_LATENCY_2 | FLASH_ACR_PRFTBE;

  RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL8 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_ADCPRE_DIV8;

  RCC->CR |= RCC_CR_PLLON;
  while (!(RCC->CR & RCC_CR_PLLRDY));

  RCC->CFGR |= RCC_CFGR_SW_PLL;
  while (!(RCC->CFGR & RCC_CFGR_SWS_PLL));

  RCC->APB2ENR |= RCC_APB2ENR_SPI1EN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_ADC1EN | RCC_APB2ENR_AFIOEN;
  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN | RCC_APB1ENR_TIM4EN;
}


void adc1_init(void) 
{
  ADC1->CR1 = 0;
  ADC1->CR2 = (0b111<<17) | (1<<20);

  ADC1->SMPR2 &= ~(0b111<<0);
  ADC1->SMPR2 |= (0b111<<0);

  ADC1->SQR1 &= ~(0xF<<20);

  ADC1->SQR3 &= ~(0x1F);

  ADC1->CR2 |= ADC_CR2_ADON;

  for (volatile uint32_t i = 0; i< 100; i++) 
  {
    __NOP();
  }

  ADC1->CR2 |= ADC_CR2_RSTCAL;
  while (ADC1->CR2 & ADC_CR2_RSTCAL);

  ADC1->CR2 |= ADC_CR2_CAL;
  while (ADC1->CR2 & ADC_CR2_CAL);
}

void adc1_start(void) 
{
  ADC1->CR2 |= ADC_CR2_SWSTART;
}

void adc1_poll(void) 
{
  while (!(ADC1->SR & ADC_SR_EOC));
}

uint16_t adc1_getvalue(void) 
{
  return (uint16_t)ADC1->DR;
}
void tim3_init(void) 
{
  TIM3->CR1 &= ~TIM_CR1_CEN;

  TIM3->PSC = 0;
  TIM3->ARR = 1730;
  TIM3->CCMR1 |= TIM_CCMR1_OC1PE | (0b110<<TIM_CCMR1_OC1M_Pos); 

  TIM3->EGR |= TIM_EGR_UG;
  TIM3->SR &= ~TIM_SR_UIF;
  TIM3->CCER |= TIM_CCER_CC1E;
  TIM3->CR1 |= TIM_CR1_CEN;
}

void tim4_init(void) 
{
  TIM4->CR1 &= ~TIM_CR1_CEN;

  TIM4->PSC = 63;
  TIM4->ARR = 0xFFFF;

  TIM4->EGR |= TIM_EGR_UG;
  TIM4->SR &= ~TIM_SR_UIF;

  TIM4->CR1 |= TIM_CR1_CEN;
}

void gpio_init(void) 
{
  //b0, b1, b10, b5, b3, a6, a0
  GPIOB->CRH &= ~(GPIO_CRH_CNF10 | GPIO_CRH_MODE10);
  GPIOB->CRH |= GPIO_CRH_MODE10_Msk; //RST
  
  GPIOB->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0 | GPIO_CRL_MODE1 | GPIO_CRL_CNF1 | GPIO_CRL_CNF5 | GPIO_CRL_MODE5 | GPIO_CRL_MODE3 | GPIO_CRL_CNF3);
  //                 PB0: CS      PB1: A0                              PB5: MOSI                 PB3: SCK
  GPIOB->CRL |= GPIO_CRL_MODE0_1 | GPIO_CRL_MODE1_1 | GPIO_CRL_MODE5_Msk | GPIO_CRL_CNF5_1 | GPIO_CRL_MODE3_Msk | GPIO_CRL_CNF3_1;
  GPIOA->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0); //ADC_IN0

  GPIOA->CRL &= ~(GPIO_CRL_MODE6 | GPIO_CRL_CNF6);
  GPIOA->CRL |= GPIO_CRL_MODE6_1 | GPIO_CRL_CNF6_1; //TIM3_CH1 PWM

  AFIO->MAPR |= AFIO_MAPR_SPI1_REMAP | AFIO_MAPR_SWJ_CFG_JTAGDISABLE;
}
void spi1_init(void) 
{
  //reset
  SPI1->CR1 = 0;
  SPI1->CR2 = 0;

  //Master, 16MHZ
  SPI1->CR1 |= SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_BR_0;
  
  //Enable
  SPI1->CR1 |= SPI_CR1_SPE;
} 

void spi1_master_transmit(uint8_t data) 
{
  //If empty
  while (!(SPI1->SR & SPI_SR_TXE));
  SPI1->DR = data;
  
  //Wait for data transfer finished
  while (!(SPI1->SR & SPI_SR_TXE));

  //Wait for SPI done
  while (SPI1->SR & SPI_SR_BSY);
}

void spi1_master_transmit_buf(const uint8_t *data, uint16_t len)
{
  for (uint16_t i = 0; i < len; i++)
  {
    while (!(SPI1->SR & SPI_SR_TXE));
    SPI1->DR = data[i];
  }
  while (!(SPI1->SR & SPI_SR_TXE));
  while (SPI1->SR & SPI_SR_BSY);
}
