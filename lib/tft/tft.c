#include "tft.h"
static void TFT_WriteCMD(uint8_t cmd) 
{
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 0);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, 0);
	spi1_master_transmit(cmd);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 1);
}

static void TFT_WriteData(uint8_t data) 
{
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 0);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, 1); //A0 data
	spi1_master_transmit(data);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 1);
}

static void TFT_SetPos(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) 
{
	//col
	TFT_WriteCMD(0x2A);
	TFT_WriteData(0x00);
	TFT_WriteData(x1); //x start
	TFT_WriteData(0x00);
	TFT_WriteData(x2); // x end
	TFT_WriteCMD(0x2B);
	TFT_WriteData(0x00);
	TFT_WriteData(y1); //y start
	TFT_WriteData(0x00);
	TFT_WriteData(y2); // y end
}

void TFT_Init(const uint8_t* cmdList) 
{
	// Hardware reset
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
	HAL_Delay(20);

	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
	HAL_Delay(120);
	while (*cmdList != TFT_CMD_EOF) 
	{
		TFT_WriteCMD(*cmdList++);
		uint8_t len = *cmdList;
		cmdList++;
		for (uint8_t i = 0; i < len; i++) TFT_WriteData(*cmdList++);
	}
	HAL_Delay(100);
}
void TFT_FillScreen (uint16_t color) 
{
	TFT_SetPos(0, 0, 127, 159);
	TFT_WriteCMD(0x2C);
	for (uint32_t i = 0; i < 128 * 160; i++)
	{
			TFT_WriteData(color >> 8);
			TFT_WriteData(color & 0xFF);
	}
}
void TFT_WriteChar(uint8_t ch) 
{
	if (ch < 32 || ch >=126) return;
	uint8_t index = ch - 32;
	TFT_SetPos(x, y, x + 6, y + 9);
	TFT_WriteCMD(0x2C);
	for (uint8_t i = 0; i < 10; i++) 
	{
		for (uint8_t j = 0; j < 7; j++) 
		{
			uint16_t color = ((Font7x10[index*10+i]>>(15-j))&1) ? WHITE : BLACK; // set color
			
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 0); //en pulse
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, 1); //data
			
			uint8_t data[2] = {color >> 8, color & 0xFF}; // msb
			HAL_SPI_Transmit(&hspi1, data, 2, 100);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, 1);
		}
	}
}
void TFT_WriteString(const char* str) 
{
	while (*str) 
	{
		TFT_WriteChar((uint8_t)*str);
		str++;
		x+=7;
	}
}
void TFT_PlayBadApple(void)
{
    const uint8_t *video_ptr = (const uint8_t *)VIDEO_START;

    uint32_t frame_pixel_count;
    uint16_t line_pixel_count;
    uint16_t line_number;

    uint16_t run_remaining;
    uint16_t run_length;
    uint8_t value;

    for (uint16_t frame = 0; frame < FRAME_COUNT; frame++)
    {
        /* --------------------------------
         * Reset state for this frame
         * -------------------------------- */
        frame_pixel_count = 0;
        line_pixel_count = 0;
        line_number = 0;

        /* --------------------------------
         * Set full-screen window
         * x = 0..127
         * y = 0..159
         * -------------------------------- */
        TFT_SetPos(0, 0, 127, 159);

        /* --------------------------------
         * Start Memory Write
         * -------------------------------- */
        TFT_WriteCMD(0x2C);


        /* ================================================
         * Decode one frame
         * ================================================ */
        while (frame_pixel_count < FRAME_PIXELS)
        {
            /* --------------------------------
             * Read RLE token
             *
             * bit 7     = pixel value
             * bit 6..0  = length
             * -------------------------------- */
            uint8_t token = *video_ptr++;

            value = token >> 7;
            run_length = token & 0x7F;


            /* --------------------------------
             * Long run
             *
             * length == 0 means that the
             * actual length follows in
             * the next two bytes.
             * -------------------------------- */
            if (run_length == 0)
            {
                uint8_t low_byte  = *video_ptr++;
                uint8_t high_byte = *video_ptr++;

                run_length =
                    (uint16_t)low_byte |
                    ((uint16_t)high_byte << 8);
            }


            /* --------------------------------
             * Safety check:
             * a run must not cross frame boundary
             * -------------------------------- */
            if (frame_pixel_count + run_length > FRAME_PIXELS)
            {
                while (1)
                {
                    /* RLE data error */
                }
            }

            run_remaining = run_length;


            /* ============================================
             * Put this run into line buffer
             * ============================================ */
            while (run_remaining > 0)
            {
                uint16_t line_remaining =
                    LINE_PIXELS - line_pixel_count;

                uint16_t pixels_to_write;

                if (run_remaining < line_remaining)
                    pixels_to_write = run_remaining;
                else
                    pixels_to_write = line_remaining;


                /* --------------------------------
                 * Write pixels into line buffer
                 * -------------------------------- */
                for (uint16_t i = 0; i < pixels_to_write; i++)
                {
                    if (value == 0)
                    {
                        /* BLACK = RGB565 0x0000 */
                        line_buffer[(line_pixel_count + i) * 2]     = 0x00;
                        line_buffer[(line_pixel_count + i) * 2 + 1] = 0x00;
                    }
                    else
                    {
                        /* WHITE = RGB565 0xFFFF */
                        line_buffer[(line_pixel_count + i) * 2]     = 0xFF;
                        line_buffer[(line_pixel_count + i) * 2 + 1] = 0xFF;
                    }
                }


                /* --------------------------------
                 * Update counters
                 * -------------------------------- */
                line_pixel_count += pixels_to_write;
                frame_pixel_count += pixels_to_write;
                run_remaining -= pixels_to_write;


                /* ========================================
                 * Line buffer full
                 * ======================================== */
                if (line_pixel_count == LINE_PIXELS)
                {
									HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
									HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
                    /* Send 128 RGB565 pixels = 256 bytes */
                    HAL_SPI_Transmit(
                        &hspi1,
                        line_buffer,
                        LINE_BYTES,
                        HAL_MAX_DELAY
                    );
									HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
                    line_pixel_count = 0;
                    line_number++;
                }
            }
        }


        /* --------------------------------
         * Safety checks after frame
         * -------------------------------- */
        if (frame_pixel_count != FRAME_PIXELS ||
            line_pixel_count != 0 ||
            line_number != 160)
        {
            while (1)
            {
                /* Frame decode error */
            }
        }
			uint32_t target_time = 
				start_time + ((frame+1)*1000)/15;
			while ((int32_t)(HAL_GetTick()-target_time)<0) 
			{
			}
    }
}
















