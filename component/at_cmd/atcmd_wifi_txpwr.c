/*
 * WiFi TX Power AT command implementation
 * File: atcmd_wifi_txpwr.c
 */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "atcmd_service.h"
#include "atcmd_wifi_txpwr.h"

static const char *const TAG = "AT-WIFI-TXPWR";

// WiFi TX Power control status
static wifi_txpwr_at_control_t wifi_txpwr_at_ctrl = {0};
static bool wifi_txpwr_at_initialized = false;

/**
 * WiFi TX Power AT command initialization
 */
static int wifi_txpwr_at_init(void)
{
    if (wifi_txpwr_at_initialized) {
        return 0;
    }
    
    // Initialize the AT control state
    wifi_txpwr_at_ctrl.force_enable = false;
    wifi_txpwr_at_ctrl.tx_power = 0;  // 0 dBm in 0.25 dBm units
    wifi_txpwr_at_ctrl.last_queried_rate = RTW_RATE_1M;
    
    wifi_txpwr_at_initialized = true;
    RTK_LOGI(TAG, "WiFi TX Power AT command initialized\r\n");
    return 0;
}

/**
 * Set WiFi TX Power (force mode)
 */
static int wifi_txpwr_at_set_force_power(bool enable, s8 tx_power_quarter_dbm)
{
    if (!wifi_txpwr_at_initialized) {
        if (wifi_txpwr_at_init() != 0) {
            return -1;
        }
    }
    
    struct rtw_tx_power_ctl_info txpwr_ctrl_info = {0};
    
    if (enable) {
        // Basic range validation
        if (tx_power_quarter_dbm < WIFI_TXPWR_MIN_POWER || 
            tx_power_quarter_dbm > WIFI_TXPWR_MAX_POWER) {
            RTK_LOGW(TAG, "Power out of range (-96 to 96 in 0.25dBm units)\r\n");
            return -1;
        }
        
        txpwr_ctrl_info.b_tx_pwr_force_enbale = 1;
        txpwr_ctrl_info.tx_pwr_force = tx_power_quarter_dbm;
        
        wifi_txpwr_at_ctrl.force_enable = true;
        wifi_txpwr_at_ctrl.tx_power = tx_power_quarter_dbm;
        
        RTK_LOGI(TAG, "WiFi TX Power force enabled: %d (0.25dBm units)\r\n", tx_power_quarter_dbm);
    } else {
        txpwr_ctrl_info.b_tx_pwr_force_enbale = 0;
        txpwr_ctrl_info.tx_pwr_force = 0;
        
        wifi_txpwr_at_ctrl.force_enable = false;
        wifi_txpwr_at_ctrl.tx_power = 0;
        
        RTK_LOGI(TAG, "WiFi TX Power force disabled\r\n");
    }
    
    s32 result = wifi_set_tx_power(&txpwr_ctrl_info);
    if (result != RTK_SUCCESS) {
        RTK_LOGE(TAG, "Failed to set WiFi TX power\r\n");
        return -1;
    }
    
    return 0;
}

/**
 * Get WiFi TX Power for specific rate
 */
static int wifi_txpwr_at_get_power(u8 rate, s8 *tx_power)
{
    if (!wifi_txpwr_at_initialized) {
        if (wifi_txpwr_at_init() != 0) {
            return -1;
        }
    }
    
    s32 result = wifi_get_tx_power(rate, tx_power);
    if (result != RTK_SUCCESS) {
        RTK_LOGE(TAG, "Failed to get WiFi TX power for rate %d\r\n", rate);
        return -1;
    }
    
    wifi_txpwr_at_ctrl.last_queried_rate = rate;
    return 0;
}

/**
 * Convert rate string to rate enum
 */
static u8 wifi_txpwr_parse_rate(const char *rate_str)
{
    // CCK rates
    if (strcmp(rate_str, "1M") == 0) return RTW_RATE_1M;
    if (strcmp(rate_str, "2M") == 0) return RTW_RATE_2M;
    if (strcmp(rate_str, "5.5M") == 0) return RTW_RATE_5_5M;
    if (strcmp(rate_str, "11M") == 0) return RTW_RATE_11M;
    
    // OFDM rates
    if (strcmp(rate_str, "6M") == 0) return RTW_RATE_6M;
    if (strcmp(rate_str, "9M") == 0) return RTW_RATE_9M;
    if (strcmp(rate_str, "12M") == 0) return RTW_RATE_12M;
    if (strcmp(rate_str, "18M") == 0) return RTW_RATE_18M;
    if (strcmp(rate_str, "24M") == 0) return RTW_RATE_24M;
    if (strcmp(rate_str, "36M") == 0) return RTW_RATE_36M;
    if (strcmp(rate_str, "48M") == 0) return RTW_RATE_48M;
    if (strcmp(rate_str, "54M") == 0) return RTW_RATE_54M;
    
    // HT rates (MCS0-MCS7)
    if (strncmp(rate_str, "MCS", 3) == 0) {
        int mcs = atoi(rate_str + 3);
        if (mcs >= 0 && mcs <= 7) {
            return RTW_RATE_MCS0 + mcs;
        }
    }
    
    // VHT rates (VHT1SS_MCS0-MCS9)
    if (strncmp(rate_str, "VHT", 3) == 0) {
        int mcs = atoi(rate_str + 3);
        if (mcs >= 0 && mcs <= 9) {
            return RTW_RATE_VHT1SS_MCS0 + mcs;
        }
    }
    
    // HE rates (HE1SS_MCS0-MCS11)
    if (strncmp(rate_str, "HE", 2) == 0) {
        int mcs = atoi(rate_str + 2);
        if (mcs >= 0 && mcs <= 11) {
            return RTW_RATE_HE1SS_MCS0 + mcs;
        }
    }
    
    return 0xFF; // Invalid rate
}

/**
 * Convert rate enum to string
 */
static const char* wifi_txpwr_rate_to_string(u8 rate)
{
    static char rate_str[12];  // Static storage for rate strings
    
    switch (rate) {
        // CCK rates
        case RTW_RATE_1M: return "1M";
        case RTW_RATE_2M: return "2M";
        case RTW_RATE_5_5M: return "5.5M";
        case RTW_RATE_11M: return "11M";
        
        // OFDM rates
        case RTW_RATE_6M: return "6M";
        case RTW_RATE_9M: return "9M";
        case RTW_RATE_12M: return "12M";
        case RTW_RATE_18M: return "18M";
        case RTW_RATE_24M: return "24M";
        case RTW_RATE_36M: return "36M";
        case RTW_RATE_48M: return "48M";
        case RTW_RATE_54M: return "54M";
        
        default:
            // HT rates (MCS0-MCS7)
            if (rate >= RTW_RATE_MCS0 && rate <= RTW_RATE_MCS7) {
                snprintf(rate_str, sizeof(rate_str), "MCS%d", rate - RTW_RATE_MCS0);
                return rate_str;
            }
            // VHT rates (VHT1SS_MCS0-MCS9)
            else if (rate >= RTW_RATE_VHT1SS_MCS0 && rate <= RTW_RATE_VHT1SS_MCS9) {
                snprintf(rate_str, sizeof(rate_str), "VHT%d", rate - RTW_RATE_VHT1SS_MCS0);
                return rate_str;
            }
            // HE rates (HE1SS_MCS0-MCS11)
            else if (rate >= RTW_RATE_HE1SS_MCS0 && rate <= RTW_RATE_HE1SS_MCS11) {
                snprintf(rate_str, sizeof(rate_str), "HE%d", rate - RTW_RATE_HE1SS_MCS0);
                return rate_str;
            }
            return "Unknown";
    }
}

/**
 * Get WiFi TX Power status
 */
static void wifi_txpwr_at_get_status(void)
{
    if (!wifi_txpwr_at_initialized) {
        at_printf("WiFi TX Power not initialized\r\n");
        return;
    }
    
    s8 current_power = 0;
    
    at_printf("WiFi TX Power Status:\r\n");
    at_printf("  Force Mode: %s\r\n", wifi_txpwr_at_ctrl.force_enable ? "ENABLED" : "DISABLED");
    
    if (wifi_txpwr_at_ctrl.force_enable) {
        at_printf("  Force Power: %d (0.25dBm units)\r\n", wifi_txpwr_at_ctrl.tx_power);
    }
    
    // Get current power for last queried rate
    if (wifi_txpwr_at_get_power(wifi_txpwr_at_ctrl.last_queried_rate, &current_power) == 0) {
        at_printf("  Current Power (%s): %d (0.25dBm units)\r\n", 
                  wifi_txpwr_rate_to_string(wifi_txpwr_at_ctrl.last_queried_rate),
                  current_power);
    }
    
    at_printf("  Power Range: -96 to 96 (0.25dBm units) = -24 to 24 dBm\r\n");
}

/**
 * AT+WIFITXPWR command help information
 */
static void at_wifi_txpwr_help(void)
{
    RTK_LOGI(TAG, "\r\n");
    RTK_LOGI(TAG, "AT+WIFITXPWR=<operation>[,<param1>][,<param2>]\r\n");
    RTK_LOGI(TAG, "\t<operation>:\r\n");
    RTK_LOGI(TAG, "\t\t0 = DISABLE_FORCE\r\n");
    RTK_LOGI(TAG, "\t\t1 = SET_FORCE_POWER <power_quarter_dbm>\r\n");
    RTK_LOGI(TAG, "\t\t2 = GET_STATUS\r\n");
    RTK_LOGI(TAG, "\t\t3 = GET_POWER_FOR_RATE <rate>\r\n");
    RTK_LOGI(TAG, "\t<param1>:\r\n");
    RTK_LOGI(TAG, "\t\tpower_quarter_dbm: TX power in 0.25 dBm units\r\n");
    RTK_LOGI(TAG, "\t\t\tRange: -96 to 96 (-24 to 24 dBm)\r\n");
    RTK_LOGI(TAG, "\t\trate: PHY rate formats:\r\n");
    RTK_LOGI(TAG, "\t\t\tCCK: 1M, 2M, 5.5M, 11M\r\n");
    RTK_LOGI(TAG, "\t\t\tOFDM: 6M, 9M, 12M, 18M, 24M, 36M, 48M, 54M\r\n");
    RTK_LOGI(TAG, "\t\t\tHT: MCS0-MCS7\r\n");
    RTK_LOGI(TAG, "\t\t\tVHT: VHT0-VHT9\r\n");
    RTK_LOGI(TAG, "\t\t\tHE: HE0-HE11\r\n");
    RTK_LOGI(TAG, "Examples:\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=0\t\t\t# Disable force mode\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=1,40\t\t# Set force power to 10 dBm\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=2\t\t\t# Get status\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=3,1M\t\t# Get power for 1M rate\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=3,MCS0\t\t# Get power for HT MCS0 rate\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=3,VHT0\t\t# Get power for VHT MCS0 rate\r\n");
    RTK_LOGI(TAG, "\tAT+WIFITXPWR=3,HE0\t\t# Get power for HE MCS0 rate\r\n");
}

/**
 * AT+WIFITXPWR command processing function
 */
void at_wifi_txpwr(void *arg)
{
    int argc = 0;
    char *argv[MAX_ARGC] = {0};
    int operation = -1;
    int param1 = -1;
    char *rate_str = NULL;
    int error_no = 0;
    
    if (arg == NULL) {
        RTK_LOGW(TAG, "Missing parameters\r\n");
        error_no = 1;
        goto end;
    }
    
    // Parse parameters
    argc = parse_param(arg, argv);
    if (argc < 2 || argc > 4) {
        RTK_LOGW(TAG, "Invalid parameter count\r\n");
        error_no = 1;
        goto end;
    }
    
    // Get operation type
    if (strlen(argv[1]) == 0) {
        RTK_LOGW(TAG, "Missing operation parameter\r\n");
        error_no = 1;
        goto end;
    }
    operation = atoi(argv[1]);
    
    // Get parameter 1 (if any)
    if (argc >= 3 && strlen(argv[2]) > 0) {
        // For numeric parameters
        if (operation == WIFI_TXPWR_AT_OP_SET_FORCE_POWER) {
            param1 = atoi(argv[2]);
        }
        // For rate strings
        else if (operation == WIFI_TXPWR_AT_OP_GET_POWER_FOR_RATE) {
            rate_str = argv[2];
        }
    }
    
    // Perform the corresponding operation
    switch (operation) {
    case WIFI_TXPWR_AT_OP_DISABLE_FORCE:
        if (wifi_txpwr_at_set_force_power(false, 0) != 0) {
            RTK_LOGE(TAG, "Failed to disable force TX power mode\r\n");
            error_no = 3;
        }
        break;
        
    case WIFI_TXPWR_AT_OP_SET_FORCE_POWER:
        if (param1 < -200 || param1 > 200) { // Reasonable bounds check
            RTK_LOGW(TAG, "TX power parameter out of reasonable range\r\n");
            error_no = 2;
            break;
        }
        if (wifi_txpwr_at_set_force_power(true, (s8)param1) != 0) {
            RTK_LOGE(TAG, "Failed to set force TX power\r\n");
            error_no = 3;
        }
        break;
        
    case WIFI_TXPWR_AT_OP_GET_STATUS:
        wifi_txpwr_at_get_status();
        break;
        
    case WIFI_TXPWR_AT_OP_GET_POWER_FOR_RATE:
        if (rate_str == NULL) {
            RTK_LOGW(TAG, "Rate parameter required\r\n");
            error_no = 1;
            break;
        }
        
        u8 rate = wifi_txpwr_parse_rate(rate_str);
        if (rate == 0xFF) {
            RTK_LOGW(TAG, "Invalid rate: %s\r\n", rate_str);
            error_no = 2;
            break;
        }
        
        s8 tx_power = 0;
        if (wifi_txpwr_at_get_power(rate, &tx_power) != 0) {
            RTK_LOGE(TAG, "Failed to get TX power for rate %s\r\n", rate_str);
            error_no = 3;
            break;
        }
        
        at_printf("Rate %s TX Power: %d (0.25dBm units)\r\n", rate_str, tx_power);
        break;
        
    default:
        RTK_LOGW(TAG, "Invalid operation: %d\r\n", operation);
        error_no = 1;
        break;
    }
    
end:
    if (error_no == 0) {
        at_printf(ATCMD_OK_END_STR);
    } else {
        at_printf(ATCMD_ERROR_END_STR, error_no);
        if (error_no == 1) {
            at_wifi_txpwr_help();
        }
    }
}

// AT command table
log_item_t at_wifi_txpwr_items[] = {
    {"+WIFITXPWR", at_wifi_txpwr, {NULL, NULL}},
};

void print_wifi_txpwr_at(void)
{
    int i, cmd_len;
    
    cmd_len = sizeof(at_wifi_txpwr_items) / sizeof(at_wifi_txpwr_items[0]);
    for (i = 0; i < cmd_len; i++) {
        at_printf("AT%s\r\n", at_wifi_txpwr_items[i].log_cmd);
    }
}

void at_wifi_txpwr_init(void)
{
    // Register the AT command to the system
    atcmd_service_add_table(at_wifi_txpwr_items, sizeof(at_wifi_txpwr_items) / sizeof(at_wifi_txpwr_items[0]));
    RTK_LOGI(TAG, "WiFi TX Power AT commands initialized\r\n");
}