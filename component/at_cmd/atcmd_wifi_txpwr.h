/*
 * WiFi TX Power AT command header file
 * File: atcmd_wifi_txpwr.h
 */

#ifndef __ATCMD_WIFI_TXPWR_H__
#define __ATCMD_WIFI_TXPWR_H__

#include "ameba_soc.h"
#include "wifi_api_types.h"  // Include WiFi API types first

// WiFi TX Power AT command configuration parameters
#define WIFI_TXPWR_MIN_POWER    -96     // -24 dBm in 0.25 dBm units
#define WIFI_TXPWR_MAX_POWER     96     // 24 dBm in 0.25 dBm units

// WiFi TX Power AT command operation types
typedef enum {
    WIFI_TXPWR_AT_OP_DISABLE_FORCE = 0,     // Disable force TX power mode
    WIFI_TXPWR_AT_OP_SET_FORCE_POWER = 1,   // Set force TX power
    WIFI_TXPWR_AT_OP_GET_STATUS = 2,        // Get TX power status
    WIFI_TXPWR_AT_OP_GET_POWER_FOR_RATE = 3 // Get TX power for specific rate
} wifi_txpwr_at_operation_t;

// WiFi TX Power AT command control structure
typedef struct {
    bool force_enable;          // Force TX power mode status
    s8 tx_power;               // Current force TX power (0.25 dBm units)
    u8 last_queried_rate;      // Last queried rate for status display
} wifi_txpwr_at_control_t;

// Function declarations
void at_wifi_txpwr_init(void);
void print_wifi_txpwr_at(void);
void at_wifi_txpwr(void *arg);

// WiFi API function declarations (to avoid including wifi_api_ext.h)
extern s32 wifi_set_tx_power(struct rtw_tx_power_ctl_info *txpwr_ctrl_info);
extern s32 wifi_get_tx_power(u8 rate, s8 *txpwr);

#endif /* __ATCMD_WIFI_TXPWR_H__ */