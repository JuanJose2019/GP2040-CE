/**************************************************************************/
/*!
    @file     ADS1115.cpp
    @brief    Driver for ADS1115 adapted for GP2040-CE / PicoPeripherals
*/
/**************************************************************************/
#include "interfaces/i2c/ads1115/ADS1115.h"

/**************************************************************************/
/*!
    @brief  Constructor
*/
/**************************************************************************/
ADS1115::ADS1115(PeripheralI2C *i2c, uint8_t addr) {
  _i2c = i2c;
  _addr = addr;
  m_gain = ADS_GAIN_ONE;      // <--- Coincide con tu nuevo enum
  m_dataRate = RATE_ADS1115_860SPS; 
}

/**************************************************************************/
/*!
    @brief  Initialization logic
*/
/**************************************************************************/
void ADS1115::init() {
  // Opcional
}

/**************************************************************************/
/*!
    @brief  Sets the gain
*/
/**************************************************************************/
void ADS1115::setGain(Ads1115Gain gain) { m_gain = gain; } // <--- Tipo actualizado

/**************************************************************************/
/*!
    @brief  Gets the gain
*/
/**************************************************************************/
Ads1115Gain ADS1115::getGain() { return m_gain; } // <--- Tipo actualizado

/**************************************************************************/
/*!
    @brief  Sets the data rate
*/
/**************************************************************************/
void ADS1115::setDataRate(uint16_t rate) { m_dataRate = rate; }

/**************************************************************************/
/*!
    @brief  Gets the data rate
*/
/**************************************************************************/
uint16_t ADS1115::getDataRate() { return m_dataRate; }

/**************************************************************************/
/*!
    @brief  Gets a single-ended ADC reading
*/
/**************************************************************************/
int16_t ADS1115::readADC_SingleEnded(uint8_t channel) {
  if (channel > 3) {
    return 0;
  }
  startADCReading(MUX_BY_CHANNEL[channel], false);
  while (!conversionComplete());
  return getLastConversionResults();
}

int16_t ADS1115::readADC_Differential_0_1() {
  startADCReading(ADS1115_REG_CONFIG_MUX_DIFF_0_1, false);
  while (!conversionComplete());
  return getLastConversionResults();
}

int16_t ADS1115::readADC_Differential_0_3() {
  startADCReading(ADS1115_REG_CONFIG_MUX_DIFF_0_3, false);
  while (!conversionComplete());
  return getLastConversionResults();
}

int16_t ADS1115::readADC_Differential_1_3() {
  startADCReading(ADS1115_REG_CONFIG_MUX_DIFF_1_3, false);
  while (!conversionComplete());
  return getLastConversionResults();
}

int16_t ADS1115::readADC_Differential_2_3() {
  startADCReading(ADS1115_REG_CONFIG_MUX_DIFF_2_3, false);
  while (!conversionComplete());
  return getLastConversionResults();
}

void ADS1115::startComparator_SingleEnded(uint8_t channel, int16_t threshold) {
  uint16_t config =
      ADS1115_REG_CONFIG_CQUE_1CONV |   
      ADS1115_REG_CONFIG_CLAT_LATCH |   
      ADS1115_REG_CONFIG_CPOL_ACTVLOW | 
      ADS1115_REG_CONFIG_CMODE_TRAD |   
      ADS1115_REG_CONFIG_MODE_CONTIN |  
      ADS1115_REG_CONFIG_MODE_CONTIN;   

  config |= m_gain;
  config |= m_dataRate;
  config |= MUX_BY_CHANNEL[channel];

  writeRegister(ADS1115_REG_POINTER_HITHRESH, threshold);
  writeRegister(ADS1115_REG_POINTER_CONFIG, config);
}

int16_t ADS1115::getLastConversionResults() {
  return (int16_t)readRegister(ADS1115_REG_POINTER_CONVERT);
}

/**************************************************************************/
/*!
    @brief  Return the current fs range. ACTUALIZADO CON TUS NUEVOS NOMBRES
*/
/**************************************************************************/
float ADS1115::getFsRange() {
  switch (m_gain) {
  case ADS_GAIN_TWOTHIRDS: return 6.144f;
  case ADS_GAIN_ONE:       return 4.096f;
  case ADS_GAIN_TWO:       return 2.048f;
  case ADS_GAIN_FOUR:      return 1.024f;
  case ADS_GAIN_EIGHT:     return 0.512f;
  case ADS_GAIN_SIXTEEN:   return 0.256f;
  default:                 return 0.0f;
  }
}

float ADS1115::computeVolts(int16_t counts) {
  return counts * (getFsRange() / 32768.0f);
}

void ADS1115::startADCReading(uint16_t mux, bool continuous) {
  uint16_t config =
      ADS1115_REG_CONFIG_CQUE_1CONV |   
      ADS1115_REG_CONFIG_CLAT_NONLAT |  
      ADS1115_REG_CONFIG_CPOL_ACTVLOW | 
      ADS1115_REG_CONFIG_CMODE_TRAD;    

  if (continuous) {
    config |= ADS1115_REG_CONFIG_MODE_CONTIN;
  } else {
    config |= ADS1115_REG_CONFIG_MODE_SINGLE;
  }

  config |= m_gain;
  config |= m_dataRate;
  config |= mux;
  config |= ADS1115_REG_CONFIG_OS_SINGLE;

  writeRegister(ADS1115_REG_POINTER_CONFIG, config);
  writeRegister(ADS1115_REG_POINTER_HITHRESH, 0x8000);
  writeRegister(ADS1115_REG_POINTER_LOWTHRESH, 0x0000);
}

bool ADS1115::conversionComplete() {
  return (readRegister(ADS1115_REG_POINTER_CONFIG) & 0x8000) != 0;
}

void ADS1115::writeRegister(uint8_t reg, uint16_t value) {
  uint8_t buffer[3];
  buffer[0] = reg;
  buffer[1] = (uint8_t)(value >> 8);
  buffer[2] = (uint8_t)(value & 0xFF);
  _i2c->write(_addr, buffer, 3);
}

uint16_t ADS1115::readRegister(uint8_t reg) {
  uint8_t buffer[2];
  _i2c->readRegister(_addr, reg, buffer, 2);
  return ((buffer[0] << 8) | buffer[1]);
}