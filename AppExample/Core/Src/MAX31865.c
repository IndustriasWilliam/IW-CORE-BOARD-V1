#include <math.h>
#include "MAX31865.h"
#include "MAX31865Conf.h"
#if (_MAX31865_USE_FREERTOS == 1)
#include "cmsis_os.h"
#endif

//#########################################################################################################################
#define MAX31865_CONFIG_REG             0x00
#define MAX31865_CONFIG_BIAS            0x80
#define MAX31865_CONFIG_MODEAUTO        0x40
#define MAX31865_CONFIG_1SHOT           0x20
#define MAX31865_CONFIG_3WIRE           0x10
#define MAX31865_CONFIG_FAULTSTAT       0x02
#define MAX31865_CONFIG_FILT50HZ        0x01

#define MAX31865_RTDMSB_REG             0x01
#define MAX31865_FAULTSTAT_REG          0x07

#define RTD_A 3.9083e-3f
#define RTD_B -5.775e-7f
//#########################################################################################################################
void Max31865_delay(uint32_t delay_ms)
{
#if (_MAX31865_USE_FREERTOS == 1)
  if (osKernelGetState() == osKernelRunning)
  {
    osDelay(delay_ms);
    return;
  }
#endif
  HAL_Delay(delay_ms);
}
//#########################################################################################################################
static void Max31865_lock(Max31865_t *max31865)
{
  while (__atomic_exchange_n(&max31865->lock, 1U, __ATOMIC_ACQUIRE) != 0U)
  {
    Max31865_delay(1);
  }
}
//#########################################################################################################################
static void Max31865_unlock(Max31865_t *max31865)
{
  __atomic_store_n(&max31865->lock, 0U, __ATOMIC_RELEASE);
}
//#########################################################################################################################
static void Max31865_readRegisterN(Max31865_t *max31865, uint8_t addr, uint8_t *buffer, uint8_t n)
{
  uint8_t tmp = 0xFF;

  addr &= 0x7F;
  HAL_GPIO_WritePin(max31865->cs_gpio, max31865->cs_pin, GPIO_PIN_RESET);
  HAL_SPI_Transmit(max31865->spi, &addr, 1, 100);
  while (n--)
  {
    HAL_SPI_TransmitReceive(max31865->spi, &tmp, buffer, 1, 100);
    buffer++;
  }
  HAL_GPIO_WritePin(max31865->cs_gpio, max31865->cs_pin, GPIO_PIN_SET);
}
//#########################################################################################################################
static uint8_t Max31865_readRegister8(Max31865_t *max31865, uint8_t addr)
{
  uint8_t ret = 0;

  Max31865_readRegisterN(max31865, addr, &ret, 1);
  return ret;
}
//#########################################################################################################################
static uint16_t Max31865_readRegister16(Max31865_t *max31865, uint8_t addr)
{
  uint8_t buffer[2] = {0, 0};
  uint16_t ret;

  Max31865_readRegisterN(max31865, addr, buffer, 2);
  ret = buffer[0];
  ret <<= 8;
  ret |= buffer[1];
  return ret;
}
//#########################################################################################################################
static void Max31865_writeRegister8(Max31865_t *max31865, uint8_t addr, uint8_t data)
{
  HAL_GPIO_WritePin(max31865->cs_gpio, max31865->cs_pin, GPIO_PIN_RESET);
  addr |= 0x80;
  HAL_SPI_Transmit(max31865->spi, &addr, 1, 100);
  HAL_SPI_Transmit(max31865->spi, &data, 1, 100);
  HAL_GPIO_WritePin(max31865->cs_gpio, max31865->cs_pin, GPIO_PIN_SET);
}
//#########################################################################################################################
static uint8_t Max31865_readFault(Max31865_t *max31865)
{
  return Max31865_readRegister8(max31865, MAX31865_FAULTSTAT_REG);
}
//#########################################################################################################################
static void Max31865_clearFault(Max31865_t *max31865)
{
  uint8_t t = Max31865_readRegister8(max31865, MAX31865_CONFIG_REG);

  t &= ~0x2C;
  t |= MAX31865_CONFIG_FAULTSTAT;
  Max31865_writeRegister8(max31865, MAX31865_CONFIG_REG, t);
}
//#########################################################################################################################
static void Max31865_enableBias(Max31865_t *max31865, uint8_t enable)
{
  uint8_t t = Max31865_readRegister8(max31865, MAX31865_CONFIG_REG);

  if (enable)
    t |= MAX31865_CONFIG_BIAS;
  else
    t &= ~MAX31865_CONFIG_BIAS;

  Max31865_writeRegister8(max31865, MAX31865_CONFIG_REG, t);
}
//#########################################################################################################################
static void Max31865_autoConvert(Max31865_t *max31865, uint8_t enable)
{
  uint8_t t = Max31865_readRegister8(max31865, MAX31865_CONFIG_REG);

  if (enable)
    t |= MAX31865_CONFIG_MODEAUTO;
  else
    t &= ~MAX31865_CONFIG_MODEAUTO;

  Max31865_writeRegister8(max31865, MAX31865_CONFIG_REG, t);
}
//#########################################################################################################################
static void Max31865_setWires(Max31865_t *max31865, uint8_t numWires)
{
  uint8_t t = Max31865_readRegister8(max31865, MAX31865_CONFIG_REG);

  if (numWires == 3U)
    t |= MAX31865_CONFIG_3WIRE;
  else
    t &= ~MAX31865_CONFIG_3WIRE;

  Max31865_writeRegister8(max31865, MAX31865_CONFIG_REG, t);
}
//#########################################################################################################################
static void Max31865_setFilter(Max31865_t *max31865, uint8_t filterHz)
{
  uint8_t t = Max31865_readRegister8(max31865, MAX31865_CONFIG_REG);

  if (filterHz == 50U)
    t |= MAX31865_CONFIG_FILT50HZ;
  else
    t &= ~MAX31865_CONFIG_FILT50HZ;

  Max31865_writeRegister8(max31865, MAX31865_CONFIG_REG, t);
}
//#########################################################################################################################
static uint16_t Max31865_readRTD(Max31865_t *max31865)
{
  uint8_t t;
  uint16_t rtd;

  Max31865_clearFault(max31865);
  Max31865_enableBias(max31865, 1U);
  Max31865_delay(10);
  t = Max31865_readRegister8(max31865, MAX31865_CONFIG_REG);
  t |= MAX31865_CONFIG_1SHOT;
  Max31865_writeRegister8(max31865, MAX31865_CONFIG_REG, t);
  Max31865_delay(65);
  rtd = Max31865_readRegister16(max31865, MAX31865_RTDMSB_REG);
  Max31865_enableBias(max31865, 0U);
  rtd >>= 1;
  return rtd;
}
//#########################################################################################################################
void Max31865_init(Max31865_t *max31865, SPI_HandleTypeDef *spi, GPIO_TypeDef *cs_gpio, uint16_t cs_pin, uint8_t numwires, uint8_t filterHz)
{
  if ((max31865 == 0) || (spi == 0) || (cs_gpio == 0))
    return;

  max31865->spi = spi;
  max31865->cs_gpio = cs_gpio;
  max31865->cs_pin = cs_pin;
  __atomic_store_n(&max31865->lock, 0U, __ATOMIC_RELEASE);

  HAL_GPIO_WritePin(max31865->cs_gpio, max31865->cs_pin, GPIO_PIN_SET);
  Max31865_delay(100);
  Max31865_setWires(max31865, numwires);
  Max31865_enableBias(max31865, 0U);
  Max31865_autoConvert(max31865, 0U);
  Max31865_clearFault(max31865);
  Max31865_setFilter(max31865, filterHz);
}
//#########################################################################################################################
bool Max31865_readTempC(Max31865_t *max31865, float *readTemp)
{
  bool isOk = false;
  float Z1;
  float Z2;
  float Z3;
  float Z4;
  float Rt;
  float temp;

  if ((max31865 == 0) || (readTemp == 0))
    return false;

  Max31865_lock(max31865);

  Rt = Max31865_readRTD(max31865);
  Rt /= 32768.0f;
  Rt *= _MAX31865_RREF;
  Z1 = -RTD_A;
  Z2 = RTD_A * RTD_A - (4.0f * RTD_B);
  Z3 = (4.0f * RTD_B) / _MAX31865_RNOMINAL;
  Z4 = 2.0f * RTD_B;
  temp = Z2 + (Z3 * Rt);
  temp = (sqrtf(temp) + Z1) / Z4;

  if (temp < 0.0f)
  {
    float rpoly;

    Rt /= _MAX31865_RNOMINAL;
    Rt *= 100.0f;
    rpoly = Rt;
    temp = -242.02f;
    temp += 2.2228f * rpoly;
    rpoly *= Rt;
    temp += 2.5859e-3f * rpoly;
    rpoly *= Rt;
    temp -= 4.8260e-6f * rpoly;
    rpoly *= Rt;
    temp -= 2.8183e-8f * rpoly;
    rpoly *= Rt;
    temp += 1.5243e-10f * rpoly;
  }

  *readTemp = temp;
  if (Max31865_readFault(max31865) == 0U)
    isOk = true;

  Max31865_unlock(max31865);
  return isOk;
}
//#########################################################################################################################
bool Max31865_readTempF(Max31865_t *max31865, float *readTemp)
{
  bool isOk = Max31865_readTempC(max31865, readTemp);

  if (readTemp != 0)
    *readTemp = (*readTemp * 9.0f / 5.0f) + 32.0f;

  return isOk;
}
//#########################################################################################################################
float Max31865_Filter(float newInput, float lastOutput, float efectiveFactor)
{
  return (lastOutput * (1.0f - efectiveFactor)) + (newInput * efectiveFactor);
}
//#########################################################################################################################
