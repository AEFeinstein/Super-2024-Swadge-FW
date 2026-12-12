#include "emu_main.h"
#include "hdw-battmon.h"

/**
 * @brief Initialize a oneshot analog-to-digital unit to read the battery voltage
 *
 * @param gpio The GPIO to initialize the ADC on
 */
void initBattmon(gpio_num_t gpio)
{
    // nothing to do
}

/**
 * @brief Deinitialize the analog-to-digital unit used to read the battery voltage
 */
void deinitBattmon(void)
{
    // nothing to do
}

/**
 * @brief
 */
void powerDownBattmon(void)
{
    WARN_UNIMPLEMENTED();
}

/**
 * @brief
 */
void powerUpBattmon(void)
{
    WARN_UNIMPLEMENTED();
}

/**
 * @brief Read and return the battery voltage
 *
 * @return The voltage if read, or -1 if there was an error
 */
int readBattmon(void)
{
    return -1;
}

batteryStatus_t readBatteryStatus(void)
{
    return (batteryStatus_t){
        .percent     = 50,
        .chargeState = BATT_NOT_CHARGING,
        .valid       = true,
    };
}
