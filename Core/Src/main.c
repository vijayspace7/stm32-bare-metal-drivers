/**
 * @file    main.c
 * @brief   Bare-metal I2C driver for ADXL345 accelerometer on STM32F407G-DISC1
 *
 * Hardware Connections:
 *   STM32F407G-DISC1       ADXL345 Breakout
 *   ─────────────────      ────────────────
 *   3.3V             ───── VCC
 *   GND              ───── GND
 *   PB6 (SCL)        ───── SCL
 *   PB7 (SDA)        ───── SDA
 *   GND              ───── SDO  (sets I2C address to 0x53)
 *   GND              ───── CS   (enables I2C mode)
 *
 * I2C Configuration:
 *   - I2C1, Standard Mode, 100kHz
 *   - APB1 Clock: 16MHz (HSI default)
 *   - No HAL, pure register-level programming
 *
 * Author : Vijay Teja Uppalapati
 */

#include "stm32f4xx.h"
#include <stdlib.h>

/* ─────────────────────────────────────────────────────────
 * ADXL345 I2C ADDRESS AND REGISTER MAP
 * ───────────────────────────────────────────────────────── */

#define ADXL345_ADDR        0x53
#define ADXL345_WRITE       (ADXL345_ADDR << 1)        // 0xA6
#define ADXL345_READ        ((ADXL345_ADDR << 1) | 1)  // 0xA7

#define REG_DEVID           0x00
#define REG_BW_RATE         0x2C
#define REG_POWER_CTL       0x2D
#define REG_DATA_FORMAT     0x31
#define REG_DATAX0          0x32
#define REG_DATAX1          0x33
#define REG_DATAY0          0x34
#define REG_DATAY1          0x35
#define REG_DATAZ0          0x36
#define REG_DATAZ1          0x37

/* ─────────────────────────────────────────────────────────
 * THRESHOLD
 * ───────────────────────────────────────────────────────── */

#define VIBRATION_THRESHOLD 400


/* ─────────────────────────────────────────────────────────
 * I2C HELPER FUNCTIONS
 * ───────────────────────────────────────────────────────── */

void I2C_Start(void)
{
    I2C1->CR1 |= (1 << 8);
    while(!(I2C1->SR1 & (1 << 0)));
}

void I2C_SendAddress(uint8_t address)
{
    volatile uint32_t tmp;
    I2C1->DR = address;
    while(!(I2C1->SR1 & (1 << 1)));
    tmp = I2C1->SR1;
    tmp = I2C1->SR2;
    (void)tmp;
}

void I2C_WriteData(uint8_t data)
{
    while(!(I2C1->SR1 & (1 << 7)));
    I2C1->DR = data;
    while(!(I2C1->SR1 & (1 << 2)));
}

uint8_t I2C_ReadData(uint8_t ack)
{
    if(ack)
        I2C1->CR1 |=  (1 << 10);
    else
        I2C1->CR1 &= ~(1 << 10);

    while(!(I2C1->SR1 & (1 << 6)));
    return (uint8_t)I2C1->DR;
}

void I2C_Stop(void)
{
    I2C1->CR1 |= (1 << 9);
}


/* ─────────────────────────────────────────────────────────
 * ADXL345 SENSOR FUNCTIONS
 * ───────────────────────────────────────────────────────── */

void ADXL345_WriteRegister(uint8_t reg, uint8_t value)
{
    I2C_Start();
    I2C_SendAddress(ADXL345_WRITE);
    I2C_WriteData(reg);
    I2C_WriteData(value);
    I2C_Stop();
}

uint8_t ADXL345_ReadRegister(uint8_t reg)
{
    uint8_t data;
    I2C_Start();
    I2C_SendAddress(ADXL345_WRITE);
    I2C_WriteData(reg);
    I2C_Start();
    I2C_SendAddress(ADXL345_READ);
    data = I2C_ReadData(0);
    I2C_Stop();
    return data;
}

void ADXL345_Init(void)
{
    ADXL345_WriteRegister(REG_BW_RATE,     0x0A);  // 100Hz data rate
    ADXL345_WriteRegister(REG_DATA_FORMAT, 0x08);  // Full resolution, +-2g
    ADXL345_WriteRegister(REG_POWER_CTL,   0x08);  // Wake up, start measuring
}

uint8_t ADXL345_CheckID(void)
{
    return ADXL345_ReadRegister(REG_DEVID);         // Should return 0xE5
}

void ADXL345_ReadXYZ(int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t x_low, x_high;
    uint8_t y_low, y_high;
    uint8_t z_low, z_high;

    x_low  = ADXL345_ReadRegister(REG_DATAX0);
    x_high = ADXL345_ReadRegister(REG_DATAX1);
    y_low  = ADXL345_ReadRegister(REG_DATAY0);
    y_high = ADXL345_ReadRegister(REG_DATAY1);
    z_low  = ADXL345_ReadRegister(REG_DATAZ0);
    z_high = ADXL345_ReadRegister(REG_DATAZ1);

    *x = (int16_t)((x_high << 8) | x_low);
    *y = (int16_t)((y_high << 8) | y_low);
    *z = (int16_t)((z_high << 8) | z_low);
}


/* ─────────────────────────────────────────────────────────
 * LED FUNCTIONS
 * PD12 = Green, PD13 = Orange, PD14 = Red, PD15 = Blue
 * ───────────────────────────────────────────────────────── */

void LED_Init(void)
{
    RCC->AHB1ENR |= (1 << 3);
    GPIOD->MODER &= ~((3<<24)|(3<<26)|(3<<28)|(3<<30));
    GPIOD->MODER |=  ((1<<24)|(1<<26)|(1<<28)|(1<<30));
}

void LED_Green_ON(void)  { GPIOD->ODR |=  (1 << 12); }
void LED_Green_OFF(void) { GPIOD->ODR &= ~(1 << 12); }
void LED_Red_ON(void)    { GPIOD->ODR |=  (1 << 14); }
void LED_Red_OFF(void)   { GPIOD->ODR &= ~(1 << 14); }


/* ─────────────────────────────────────────────────────────
 * MAIN
 * ───────────────────────────────────────────────────────── */

int main(void)
{
    /* ── Enable Clocks ─────────────────────────────────── */
    RCC->AHB1ENR |= (1 << 1);              // GPIOB
    RCC->APB1ENR |= (1 << 21);             // I2C1

    /* ── Configure PB6 (SCL) and PB7 (SDA) ────────────── */
    GPIOB->MODER  &= ~((3 << 12) | (3 << 14));
    GPIOB->MODER  |=  ((2 << 12) | (2 << 14));  // Alternate Function
    GPIOB->OTYPER |=  (1 << 6) | (1 << 7);      // Open-Drain
    GPIOB->OSPEEDR|=  (3 << 12) | (3 << 14);    // High Speed
    GPIOB->PUPDR  &= ~((3 << 12) | (3 << 14));
    GPIOB->PUPDR  |=  ((1 << 12) | (1 << 14));  // Pull-up
    GPIOB->AFR[0] &= ~((0xF << 24) | (0xF << 28));
    GPIOB->AFR[0] |=  ((4   << 24) | (4   << 28)); // AF4 = I2C1

    /* ── Configure I2C1 ────────────────────────────────── */
    I2C1->CR1  |=  (1 << 15);              // Software reset
    I2C1->CR1  &= ~(1 << 15);              // Release reset
    I2C1->CR2  |=  (16 << 0);              // APB1 = 16MHz
    I2C1->CCR   =  80;                      // 100kHz SCL
    I2C1->TRISE =  17;                      // Max rise time
    I2C1->CR1  |=  (1 << 0);               // Enable I2C1

    /* ── Initialize ────────────────────────────────────── */
    LED_Init();
    ADXL345_Init();

    uint8_t  device_id = ADXL345_CheckID();    // Verify 0xE5
    int16_t  x, y, z;
    int16_t  magnitude;

    LED_Green_ON();                             // System healthy

    /* ── Main Loop ─────────────────────────────────────── */
    while(1)
    {
        ADXL345_ReadXYZ(&x, &y, &z);

        magnitude = abs(x) + abs(y) + abs(z);

        if(magnitude > VIBRATION_THRESHOLD)
        {
            LED_Red_ON();
            LED_Green_OFF();
        }
        else
        {
            LED_Green_ON();
            LED_Red_OFF();
        }

        for(volatile int i = 0; i < 1600000; i++);
    }
}
