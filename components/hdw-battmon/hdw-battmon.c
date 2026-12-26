//==============================================================================
// Includes
//==============================================================================

#include <stdint.h>
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "hdw-battmon.h"

#ifdef CONFIG_HARDWARE_FAIRY
    #include "hdw-ch32v003.h"
#endif

//==============================================================================
// Defines
//==============================================================================

// Legacy Swadge battery-monitor thresholds, in millivolts at the ESP ADC input
#define LEGACY_BATT_EMPTY_MV 452
#define LEGACY_BATT_FULL_MV  872

#ifdef CONFIG_HARDWARE_FAIRY

    // Fairy Rechargeable battery-monitor thresholds, measured using benchtop power supply @2.94V & 4.2V
    // This was the lowest the Swadge still functioned, i increased the numbers slightly for a buffer. Battery Datasheet
    // gives Minimum discharge cutoff @2.75V.
    #define FAIRY_BATT_EMPTY_RAW     600
    #define FAIRY_BATT_FULL_RAW      900
    #define FAIRY_BATT_CHG_NOTIF_RAW 770 // corresponds to 10% SoC or 3.6V for the INR18650L22 battery; currently unused
    #define FAIRY_BATT_CHG_NOTIF_PCT 10  // corresponds to 770 on ADC or 3.6V for the INR18650L22 battery
    #define FAIRY_BATT_NUMSAMPLES_ADC 32 //define the number of adc samples required to determine battery level

    // Bits returned by getCh32v003Chargemon()
    #define CH32_CHARGE_STANDBY (1u << 0)
    #define CH32_CHARGE_ACTIVE  (1u << 1)

#endif

//==============================================================================
// Variables
//==============================================================================

/// @brief Tag for debugging
static const char* TAG = "BMN";

/// @brief GPIO used for battery monitoring
static gpio_num_t battMonGpio;

/// @brief The ADC channel to monitor the battery voltage on
static adc_channel_t battMonChannel;
/// @brief The handle to monitor the battery voltage
static adc_oneshot_unit_handle_t adc_handle;
/// @brief True if calibration was performed, false if it was not
static bool is_calibrated;
/// @brief The handle to calibrate the ADC readings
static adc_cali_handle_t adc_cali_handle = NULL;
/// @brief True if the ADC is initialized, false if it is not
static bool is_initialized = false;

#ifdef CONFIG_HARDWARE_FAIRY
/// @brief ADC value read on CH32 vs estimation of SoC % for the INR18650L22 battery

typedef struct
{
    uint16_t adc;
    uint8_t soc;
} SocLookup_t;

static const SocLookup_t soc_lookup[]
    = {{630, 0}, {740, 5}, {770, 10}, {795, 15}, {815, 30}, {840, 60}, {860, 85}, {900, 100}};

    uint32_t avgVoltage    = 0;
    uint32_t rawVoltage    = 0;
    uint32_t avgPercent    = 100;

#else
/// @brief A history of raw ADC readings
static int adc_raw[2][10];
/// @brief A history of calibrated voltage ADC readings
static int voltage[2][10];
#endif

//==============================================================================
// Function Prototypes
//==============================================================================

static bool adc_calibration_init(adc_unit_t unit, adc_atten_t atten, adc_cali_handle_t* out_handle);
static void adc_calibration_deinit(adc_cali_handle_t handle);
static bool batteryPercentFromReading(int reading, int emptyReading, int fullReading, uint8_t* percentOut);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a oneshot analog-to-digital unit to read the battery voltage
 *
 * @param gpio The GPIO to initialize the ADC on
 */
void initBattmon(gpio_num_t gpio)
{
    if (GPIO_NUM_NC == gpio)
    {
        // VMON is not directly connected to the ESP32 on this hardware
        battMonGpio    = GPIO_NUM_NC;
        is_initialized = false;
        return;
    }

    // Save for later
    battMonGpio = gpio;

    adc_unit_t unit;
    adc_channel_t channel;
    if (ESP_OK == adc_oneshot_io_to_channel(gpio, &unit, &channel))
    {
        // Save channel to read later
        battMonChannel = channel;

        // ADC init
        adc_oneshot_unit_init_cfg_t init_config1 = {
            .unit_id = unit,
        };
        ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc_handle));

        // ADC config
        adc_oneshot_chan_cfg_t config = {
            .bitwidth = ADC_BITWIDTH_DEFAULT,
            .atten    = ADC_ATTEN_DB_12,
        };
        ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, battMonChannel, &config));

        // ADC calibration
        is_calibrated = adc_calibration_init(unit, ADC_ATTEN_DB_12, &adc_cali_handle);

        // Set it as initialized
        is_initialized = true;
    }
}

/**
 * @brief Deinitialize the analog-to-digital unit used to read the battery voltage
 */
void deinitBattmon(void)
{
    if (is_initialized)
    {
        // Tear Down
        ESP_ERROR_CHECK(adc_oneshot_del_unit(adc_handle));
        if (is_calibrated)
        {
            adc_calibration_deinit(adc_cali_handle);
        }
        is_initialized = false;
    }
}

/**
 * @brief Power down the battery monitor
 */
void powerDownBattmon(void)
{
    deinitBattmon();
}

/**
 * @brief Power up the battery monitor
 */
void powerUpBattmon(void)
{
    initBattmon(battMonGpio);
}

/**
 * @brief Read the battery percentage and charging state.
 * Fairy hardware gets its battery signals from the CH32 coprocessor.
 * Other hardware uses the legacy ESP32 battery ADC.
 *
 * @return Current battery status. valid is false if voltage calibration
 *         has not been configured or no measurement is available.
 */
batteryStatus_t readBatteryStatus(void)
{
    batteryStatus_t status = {
        .adc         = 0,
        .percent     = 100,
        .lowState    = 0,
        .chargeState = BATT_UNKNOWN,
        .valid       = false,
    };

#ifdef CONFIG_HARDWARE_FAIRY

    rawVoltage    = getCh32v003Vmon();

        //exponential rolling average over 8 samples to smooth things out
        if (avgVoltage == 0) {
            avgVoltage = rawVoltage;
        }
        else {
            avgVoltage = (avgVoltage * (FAIRY_BATT_NUMSAMPLES_ADC - 1) + rawVoltage) / FAIRY_BATT_NUMSAMPLES_ADC;
        }

    rawVoltage = avgVoltage; //putting it back into rawVoltage for use later/backwards compatibility
    status.adc = rawVoltage;
    uint32_t chargeSignals = getCh32v003Chargemon();
    // ESP_LOGI(TAG, "Fairy VMON raw=%lu, charge=0x%lx", (unsigned long)rawVoltage, (unsigned long)chargeSignals);
    // //Batt Logging

    bool standbyLow  = (chargeSignals & CH32_CHARGE_STANDBY) != 0;
    bool chargingLow = (chargeSignals & CH32_CHARGE_ACTIVE) != 0;

    if (chargingLow && !standbyLow)
    {
        // CHARGE low, STANDBY high
        status.chargeState = BATT_CHARGING;
    }
    else if (standbyLow && !chargingLow)
    {
        // STANDBY low, CHARGE high
        status.chargeState = BATT_FULL;
    }
    else if (standbyLow && chargingLow)
    {
        // Both pins low
        status.chargeState = BATT_NOT_CHARGING;
    }
    else
    {
        // Both pins high aka battery missing or something is wrong
        status.chargeState = BATT_UNKNOWN;
    }

    status.valid = batteryPercentFromReading(rawVoltage, FAIRY_BATT_EMPTY_RAW, FAIRY_BATT_FULL_RAW, &status.percent);
    
    if (!status.lowState && status.percent <= FAIRY_BATT_CHG_NOTIF_PCT)
    {
        status.lowState = true;
    }
    else if (status.lowState && status.percent > FAIRY_BATT_CHG_NOTIF_PCT+3) //add a little hysteresis as a treat
    {
        status.lowState = false;
    }
    else
    {
        status.lowState = false;
    }
#else

    int measuredMv = -1;
    if (is_initialized)
    {
        ESP_ERROR_CHECK(adc_oneshot_read(adc_handle, battMonChannel, &adc_raw[0][0]));
        // ESP_LOGI(TAG, "ADC%d Channel[%d] Raw Data: %d", ADC_UNIT_1 + 1, battMonChannel, adc_raw[0][0]);
        if (is_calibrated)
        {
            ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc_cali_handle, adc_raw[0][0], &voltage[0][0]));
            // ESP_LOGI(TAG, "ADC%d Channel[%d] Cali Voltage: %d mV", ADC_UNIT_1 + 1, battMonChannel, voltage[0][0]);
            measuredMv = voltage[0][0];
        }
    }
    if (measuredMv >= 0)
    {
        status.valid
            = batteryPercentFromReading(measuredMv, LEGACY_BATT_EMPTY_MV, LEGACY_BATT_FULL_MV, &status.percent);
        status.chargeState = BATT_NOT_CHARGING;
    }

#endif

    return status;
}

/**
 * @brief Convert a reading within a known range to a clamped percentage.
 */
static bool batteryPercentFromReading(int reading, int emptyReading, int fullReading, uint8_t* percentOut)
{
    if ((NULL == percentOut) || (fullReading <= emptyReading))
    {
        return false;
    }
#ifdef CONFIG_HARDWARE_FAIRY
    // use the SoC map
        int percent = 0;

        if (reading >= FAIRY_BATT_FULL_RAW)
        {
            percent = 100;
        }
        else
        {
            for (int z = 1; z < 8; z++)
            {
                if (reading <= soc_lookup[z].adc)
                {
                    percent = soc_lookup[z - 1].soc
                            + ((reading - soc_lookup[z - 1].adc) * (soc_lookup[z].soc - soc_lookup[z - 1].soc))
                                    / (soc_lookup[z].adc - soc_lookup[z - 1].adc);
                    break;
                }
            }
            
        //exponential rolling average over 8 samples to smooth things out
            avgPercent = (avgPercent * (FAIRY_BATT_NUMSAMPLES_ADC-1) + percent) / FAIRY_BATT_NUMSAMPLES_ADC;  
    }

#else
    // Linear interpolation of battery percentage
    int percent = (reading - emptyReading) * 100 / (fullReading - emptyReading);
#endif

    if (percent <= 0)
    {
        percent = 0;
    }
    else if (percent >= 100)
    {
        percent = 100;
    }

    *percentOut = percent;
    return true;

}

/**
 * @brief Initialize analog-to-digital calibration.
 */
static bool adc_calibration_init(adc_unit_t unit, adc_atten_t atten, adc_cali_handle_t* out_handle)
{
    adc_cali_handle_t handle = NULL;
    esp_err_t ret            = ESP_FAIL;
    bool calibrated          = false;

#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    // ESP32-C3, ESP32-S3 support this
    if (!calibrated)
    {
        adc_cali_curve_fitting_config_t cali_config = {
            .unit_id  = unit,
            .atten    = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
        if (ret == ESP_OK)
        {
            calibrated = true;
        }
    }
#elif ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    if (!calibrated)
    {
        adc_cali_line_fitting_config_t cali_config = {
            .unit_id  = unit,
            .atten    = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_line_fitting(&cali_config, &handle);
        if (ret == ESP_OK)
        {
            calibrated = true;
        }
    }
#endif

    *out_handle = handle;
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Calibration Success");
    }
    else if (ret == ESP_ERR_NOT_SUPPORTED || !calibrated)
    {
        ESP_LOGW(TAG, "eFuse not burnt, skip software calibration");
    }
    else
    {
        ESP_LOGE(TAG, "Invalid arg or no memory");
    }

    return calibrated;
}

/**
 * @brief Deinitialize analog-to-digital calibration
 *
 * @param handle The ADC calibration handle to deinitialize
 */
static void adc_calibration_deinit(adc_cali_handle_t handle)
{
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    ESP_LOGI(TAG, "deregister %s calibration scheme", "Curve Fitting");
    ESP_ERROR_CHECK(adc_cali_delete_scheme_curve_fitting(handle));
#elif ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    ESP_LOGI(TAG, "deregister %s calibration scheme", "Line Fitting");
    ESP_ERROR_CHECK(adc_cali_delete_scheme_line_fitting(handle));
#endif
}