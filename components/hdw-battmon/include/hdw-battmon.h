#ifndef _HDW_BATTMON_H_
#define _HDW_BATTMON_H_

/*! \file hdw-battmon.h
 *
 * \section battmon_design Design Philosophy
 *
 * The battery monitor uses the <a
 * href="https://docs.espressif.com/projects/esp-idf/en/v5.2.8/esp32s2/api-reference/peripherals/adc_oneshot.html">Analog
 * to Digital Converter (ADC) Oneshot Mode Driver</a>.
 *
 * The battery monitor code is based on the <a
 * href="https://github.com/espressif/esp-idf/tree/v5.2.8/examples/peripherals/adc/oneshot_read">ADC Single Read
 * Example</a>.
 *
 * \warning The battery monitor and microphone (hdw-mic.h) cannot be used at the same time! Each mode can either
 * continuously sample the microphone or measure the battery voltage, not both.
 *
 * \section battmon_usage Usage
 *
 * You don't need to call initBattmon() or deinitBattmon(). The system does at the appropriate times.
 *
 * readBatteryStatus() should be called to read the battery charge level, charge state, and battery health.
 *
 * \section battmon_example Example
 *
 * \code{.c}
 * batteryStatus_t status = readBatteryStatus();
 * printf("Charge level: %d%%\n", status->percent);
 * \endcode
 */

#include <soc/gpio_num.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    BATT_NOT_CHARGING, ///< Neither charger signal is asserted. This is the normal unplugged state.
    BATT_CHARGING,     ///< Device is plugged in and charging the battery
    BATT_FULL,         ///< Device is plugged in and battery is full
    BATT_UNKNOWN,      ///< Battery is missing or other unknown state
} batteryChargeState_t;

typedef struct
{
    uint16_t adc;    ////< 0-1023
    uint8_t percent; ///< Always 0 through 100
    bool lowState;   ///< Is the swadge in a low battery state under a SoC threshold
    batteryChargeState_t chargeState;
    bool valid; ///< Whether the calculated battery percent reading was successful
} batteryStatus_t;

void initBattmon(gpio_num_t gpio);
void deinitBattmon(void);
void powerDownBattmon(void);
void powerUpBattmon(void);
batteryStatus_t readBatteryStatus(void);

#endif
