/******************************************************************************

* Copyright (c) 2016, The Linux Foundation.
* All rights reserved.
* Redistribution and use in source and binary forms, with or without
* modification, are permitted (subject to the limitations in the disclaimer
* below) provided that the following conditions are met :
*  	Redistributions of source code must retain the above copyright notice,
*	   this list of conditions and the following disclaimer.
*  	Redistributions in binary form must reproduce the above copyright
*	   notice, this list of conditions and the following disclaimer in the
*   	   documentation and/or other materials provided with the distribution.
* NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
* THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
* CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT
* NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
* OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
* PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
* OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
* OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
* ADVISED OF THE POSSIBILITY OF SUCH DAMAGE

******************************************************************************/

#include "csr_synergy.h"
#include "csr_wifi_hip_log_text.h"
#include <linux/types.h>
#include <linux/etherdevice.h>
#include <linux/if_arp.h>
#include <asm/uaccess.h>
#include <linux/ctype.h>
#include "os_linux_priv.h"
#include <linux/rtnetlink.h>

#define CHECK_INITED(_priv, function)                             \
    do {                                                    \
        if (_priv->init_progress != UNIFI_INIT_COMPLETED) { \
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: %s:  unifi not ready, failing wext call\n", priv->instance, #function)); \
            return -ENODEV;                                 \
        }                                                   \
    } while (0)

/* Workaround for the wpa_supplicant hanging issue - disabled on Android */
#ifdef ANDROID_BUILD
#define CSR_WIFI_WEXT_HANG_WORKAROUND
#endif

#ifdef CSR_WIFI_WEXT_HANG_WORKAROUND
# define UF_RTNL_LOCK()    rtnl_lock()
# define UF_RTNL_UNLOCK()  rtnl_unlock()
#else
# define UF_RTNL_LOCK()
# define UF_RTNL_UNLOCK()
#endif


#define CSR_WIFI_WEXT_HT_CAP_CHANNEL_WIDTH   0x04
#define CSR_WIFI_WEXT_HT_CAP_SHORT_GI        0x60

/*
 * ---------------------------------------------------------------------------
 *      Helper functions
 * ---------------------------------------------------------------------------
 */

/*
 * ---------------------------------------------------------------------------
 *  wext_freq_to_channel
 *  channel_to_mhz
 *
 *      These functions convert between channel number and frequency.
 *
 *  Arguments:
 *      ch      Channel number, as defined in 802.11 specs
 *      m, e    Mantissa and exponent as provided by wireless extension.
 *
 *  Returns:
 *      channel or frequency (in MHz) value
 * ---------------------------------------------------------------------------
 */
static int wext_freq_to_channel(int m, int e)
{
    int mhz;

    mhz = m;
    while (e < 6)
    {
        mhz /= 10;
        e++;
    }
    while (e > 6)
    {
        mhz *= 10;
        e--;
    }

    if (mhz >= 5000)
    {
        return (mhz - 5000) / 5;
    }

    if (mhz == 2482)
    {
        return 14;
    }

    if (mhz >= 2407)
    {
        return (mhz - 2407) / 5;
    }

    return 0;
} /* wext_freq_to_channel() */

static int channel_to_mhz(int ch, int dot11a)
{
    if (ch == 0)
    {
        return 0;
    }
    if (ch > 200)
    {
        return 0;
    }

    /* 5G */
    if (dot11a)
    {
        return 5000 + (5 * ch);
    }

    /* 2.4G */
    if (ch == 14)
    {
        return 2484;
    }

    if ((ch < 14) && (ch > 0))
    {
        return 2407 + (5 * ch);
    }

    return 0;
}
static int validate_mibs(CsrUint16 psid, CsrWifiDataBlock *mibData, CsrUint8 offset)
{
    int ret_value = 0;
    if(!mibData)
    {
        ret_value = -EINVAL;
    }
    else if(!(mibData->data) || !(mibData->dataLength) || !(mibData->data + offset))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi: validate_mibs: MIB Error!!! No mib data or length.\n"));
        ret_value = -ENODATA;
    }
    else if(CSR_GET_UINT16_FROM_LITTLE_ENDIAN(mibData->data) != psid)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi: validate_mibs: MIB Error!!! Requested PSID: %0.4X Received PSID: %0.4X\n", psid, CSR_GET_UINT16_FROM_LITTLE_ENDIAN(mibData->data)));
        ret_value = -EIO;
    }
    return ret_value;
}

#ifdef CSR_SUPPORT_WEXT_AP
void uf_sme_wext_ap_set_defaults(os_linux_priv_t *priv)
{
    memcpy(priv->ap_config.ssid.ssid, "defaultssid", sizeof("defaultssid"));

    priv->ap_config.ssid.length = 8;
    priv->ap_config.channel = 6;
    priv->ap_config.if_index = 1;
    priv->ap_config.credentials.authType = 0;
    priv->ap_config.max_connections = 8;

    priv->group_sec_config.apGroupkeyTimeout = 30;
    priv->group_sec_config.apStrictGtkRekey = 0;
    priv->group_sec_config.apGmkTimeout = 0;
    priv->group_sec_config.apResponseTimeout = 100; /* Default*/
    priv->group_sec_config.apRetransLimit = 3; /* Default*/
    /* Set default params even if they may not be used*/
    /* Until Here*/

    priv->ap_mac_config.preamble = CSR_WIFI_SME_USE_LONG_PREAMBLE;
    priv->ap_mac_config.shortSlotTimeEnabled = FALSE;
    priv->ap_mac_config.ctsProtectionType = CSR_WIFI_SME_CTS_PROTECTION_AUTOMATIC;

    priv->ap_mac_config.wmmEnabled = FALSE;

    priv->ap_mac_config.accessType = CSR_WIFI_AP_ACCESS_TYPE_NONE;
    priv->ap_mac_config.macAddressListCount = 0;
    priv->ap_mac_config.macAddressList = NULL;

    priv->ap_mac_config.apHtParams.rxStbc = 0;
    priv->ap_mac_config.apHtParams.rifsModeAllowed = FALSE;
    CsrMemSet(priv->ap_mac_config.apHtParams.htcap, 0, 8);
    CsrMemSet(priv->ap_mac_config.basicCap, 0, 5);

    priv->ap_mac_config.phySupportedBitmap =
        (CSR_WIFI_SME_AP_PHY_SUPPORT_B | CSR_WIFI_SME_AP_PHY_SUPPORT_G);
    priv->ap_mac_config.beaconInterval = 100;
    priv->ap_mac_config.dtimPeriod = 3;
    priv->ap_mac_config.maxListenInterval = 0xffff; /* Set it to a large value
                                                    to enable different types of
                                                    devices to join us */
    priv->ap_mac_config.channelWidth = 20;
    strncpy(priv->ap_mac_config.channelOffset, "none", strlen("none"));
}

#endif
/*
 * ---------------------------------------------------------------------------
 *  uf_sme_wext_set_defaults
 *
 *      Set up power-on defaults for driver config.
 *
 *      Note: The SME Management API *cannot* be used in this function.
 *
 *  Arguments:
 *      priv            Pointer to device private context struct
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
void uf_sme_wext_set_defaults(os_linux_priv_t *priv)
{
    memset(&priv->connection_config, 0, sizeof(CsrWifiSmeConnectionConfig));

    priv->connection_config.bssType = CSR_WIFI_SME_BSS_TYPE_INFRASTRUCTURE;
    priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
    priv->connection_config.encryptionModeMask = CSR_WIFI_SME_ENCRYPTION_CIPHER_NONE;
    priv->connection_config.privacyMode = CSR_WIFI_SME_80211_PRIVACY_MODE_DISABLED;
#ifdef CSR_WIFI_80211_W_ENABLE
    priv->connection_config.mfpMode = CSR_WIFI_SME_MFP_OPTIONAL;
#endif

    priv->scanInformationElements = NULL;
    priv->scanInformationElementsLength = 0;

    priv->wep_tx_key_index = 0;

    priv->wext_wireless_stats.qual.qual = 0;
    priv->wext_wireless_stats.qual.level = 0;
    priv->wext_wireless_stats.qual.noise = 0;
    priv->wext_wireless_stats.qual.updated = 0x70;
#ifdef CSR_SUPPORT_WEXT_AP
    /* Initialize the default configuration for AP */
    uf_sme_wext_ap_set_defaults(priv);
#endif
} /* uf_sme_wext_set_defaults() */

/*
 * ---------------------------------------------------------------------------
 *      WEXT methods
 * ---------------------------------------------------------------------------
 */

/*
 * ---------------------------------------------------------------------------
 *  unifi_giwname   - handler for SIOCGIWNAME
 *  unifi_siwfreq   - handler for SIOCSIWFREQ
 *  unifi_giwfreq   - handler for SIOCGIWFREQ
 *  unifi_siwmode   - handler for SIOCSIWMODE
 *  unifi_giwmode   - handler for SIOCGIWMODE
 *  unifi_giwrange  - handler for SIOCGIWRANGE
 *  unifi_siwap     - handler for SIOCSIWAP
 *  unifi_giwap     - handler for SIOCGIWAP
 *  unifi_siwscan   - handler for SIOCSIWSCAN
 *  unifi_giwscan   - handler for SIOCGIWSCAN
 *  unifi_siwessid  - handler for SIOCSIWESSID
 *  unifi_giwessid  - handler for SIOCGIWESSID
 *  unifi_siwencode - handler for SIOCSIWENCODE
 *  unifi_giwencode - handler for SIOCGIWENCODE
 *
 *      Handler functions for IW extensions.
 *      These are registered via the unifi_iw_handler_def struct below
 *      and called by the generic IW driver support code.
 *      See include/net/iw_handler.h.
 *
 *  Arguments:
 *      None.
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
static int iwprivsdefs(struct net_device *dev, struct iw_request_info *info,
                       union iwreq_data *wrqu, char *extra)
{
    int r;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivs80211defaults: reload defaults\n"
                          , priv ? priv->instance : 0));

    uf_sme_wext_set_defaults(priv);

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_POWER_SAVE_LEVEL, CSR_WIFI_SME_POWER_SAVE_LEVEL_NONE, 0);
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_POWER_LISTEN_INTERVAL_TU, 100, 0);
    (void) CsrWifiMibEncodeBool(&mibData, CSR_WIFI_SME_PSID_POWER_RX_DTIMS, TRUE, 0);

    data = mibData.data; /* need to free this later */
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_set(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivs80211defaults: Set sme_mgt_mib_set failed.\n", priv ? priv->instance : 0));
        return r;
    }

    return 0;
} /* iwprivsdefs() */

static int iwprivs80211ps(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    int r = 0;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;

    int ps_mode = (int) (*extra);
    CsrWifiSmePowerSaveLevel powerSaveLevel;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivs80211ps: power save mode = %d\n",
                          priv ? priv->instance : 0,  ps_mode));

    switch (ps_mode)
    {
        case CSR_PMM_ACTIVE_MODE:
            powerSaveLevel = CSR_WIFI_SME_POWER_SAVE_LEVEL_NONE;
            break;
        case CSR_PMM_POWER_SAVE:
        default:
            powerSaveLevel = CSR_WIFI_SME_POWER_SAVE_LEVEL_AUTO;
            break;
    }
    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_POWER_SAVE_LEVEL, powerSaveLevel, 0);

    data = mibData.data; /* need to free this later */

    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_set(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivs80211ps: Set unifi_PowerConfigValue failed.\n", priv ? priv->instance : 0));
    }

    return r;
}

static int iwprivg80211ps(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiMibEntry mibValue;
    CsrWifiSmePowerSaveLevel powerSaveLevel;
    CsrUint8 *data;

    CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_POWER_SAVE_LEVEL, 0);
    data = mibData.data; /* allocated by CsrWifiMibEncodeGet, and we need to free this later */
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivg80211ps: Get 802.11 power mode failed.\n", priv ? priv->instance : 0));
        if(data != mibData.data)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }
    r = validate_mibs(CSR_WIFI_SME_PSID_POWER_SAVE_LEVEL, &mibData, 0);
    if(r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivg80211ps: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
        if(-EIO == r)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }

    (void) CsrWifiMibDecode(mibData.data, &mibValue);
    CsrPmemFree(mibData.data);
    powerSaveLevel = (CsrWifiSmePowerSaveLevel) mibValue.value.u.uintValue;

    switch (powerSaveLevel)
    {
        case CSR_WIFI_SME_POWER_SAVE_LEVEL_NONE:
            snprintf(extra, IWPRIV_POWER_SAVE_MAX_STRING, "Power save mode: %d (Active)", powerSaveLevel);
            break;
        case CSR_WIFI_SME_POWER_SAVE_LEVEL_AUTO:
            snprintf(extra, IWPRIV_POWER_SAVE_MAX_STRING, "Power save mode: %d (Auto)", powerSaveLevel);
            break;
        default:
            snprintf(extra, IWPRIV_POWER_SAVE_MAX_STRING, "Power save mode: %d (Unknown)", powerSaveLevel);
            break;
    }

    wrqu->data.length = strlen(extra) + 1;

    return 0;
}

static int iwprivssmedebug(struct net_device *dev, struct iw_request_info *info,
                           union iwreq_data *wrqu, char *extra)
{
#if defined(CSR_WIFI_HIP_DEBUG_OFFLINE_ENABLE)
    unifi_debug_buf_dump();
#endif
    return 0;
}

#ifdef CSR_SUPPORT_WEXT_AP
#define PARAM_TYPE_INT 0
#define PARAM_TYPE_STRING 1
#define CSR_WIFI_MAX_SSID_LEN 32
#define CSR_WIFI_MAX_SEC_LEN 16
#define CSR_WIFI_MAX_KEY_LEN 65

static int hex_look_up(char x)
{
    if ((x >= '0') && (x <= '9'))
    {
        return x - 48;
    }
    if ((x >= 'a') && (x <= 'f'))
    {
        return x - 87;
    }
    return -1;
}

static int power(int a, int b)
{
    int i;
    int num = 1;
    for (i = 0; i < b; i++)
    {
        num *= a;
    }
    return num;
}

static int decode_parameter_from_string(os_linux_priv_t *priv, char **str_ptr,
                                        const char *token, int param_type,
                                        void *dst, int param_max_len)
{
    CsrUint8 int_str[7] = "0";
    CsrUint32 param_str_len;
    CsrUint8 *param_str_begin, *param_str_end;
    CsrUint8 *orig_str;

    orig_str = *str_ptr;

    if (!strncmp(*str_ptr, token, strlen(token)))
    {
        strsep(str_ptr, "=,");
        param_str_begin = *str_ptr;
        strsep(str_ptr, "=,");
        if (*str_ptr == NULL)
        {
            param_str_len = strlen(param_str_begin);
        }
        else
        {
            param_str_end = *str_ptr - 1;
            param_str_len = param_str_end - param_str_begin;
        }
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: 'token:%s', len:%d, ",
                              priv ? priv->instance : 0,  token, param_str_len));
        if (param_str_len > param_max_len)
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: extracted param len:%d is > MAX:%d\n",
                               priv ? priv->instance : 0, param_str_len, param_max_len));
            param_str_len = param_max_len;
        }
        switch (param_type)
        {
            case PARAM_TYPE_INT:
            {
                CsrUint32 *pdst_int = dst, num = 0;
                int i, j = 0;
                if (param_str_len > sizeof(int_str))
                {
                    param_str_len = sizeof(int_str);
                }
                memcpy(int_str, param_str_begin, param_str_len);
                for (i = param_str_len; i > 0; i--)
                {
                    if ((int_str[i - 1] >= '0') && (int_str[i - 1] <= '9'))
                    {
                        num += ((int_str[i - 1] - '0') * power(10, j));
                        j++;
                    }
                    else
                    {
                        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: decode_parameter_from_string:not a number %c\n",
                                               priv ? priv->instance : 0, (int_str[i - 1])));
                        return -1;
                    }
                }
                *pdst_int = num;
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: decode_parameter_from_string:decoded int = %d\n",
                                      priv ? priv->instance : 0, *pdst_int));
                break;
            }
            default:
                if (!strncmp(token, "KEY", strlen("KEY")))
                {
                    if (param_str_len >= CSR_WIFI_MAX_KEY_LEN)
                    {
                        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: decode_parameter_from_string: Token:%s key length is invalid\n",
                                               priv ? priv->instance : 0, token));

                        return -1;
                    }
                }
                memcpy(dst, param_str_begin, param_str_len);
                if ((!strncmp(token, "SSID", strlen("SSID"))) && (param_str_len >= CSR_WIFI_MAX_SSID_LEN))
                {
                    /* Do not do any processing. */
                }
                else
                {
                *((char *) dst + param_str_len) = 0;
                }
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: decode_parameter_from_string:decoded string = %s\n",
                                      priv ? priv->instance : 0, (char *) dst));
                break;
        }
    }
    else
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: decode_parameter_from_string: Token:%s not found in %s \n",
                               priv ? priv->instance : 0, token, orig_str));
        return -1;
    }
    return 0;
}

static int store_ap_advanced_config_from_string(os_linux_priv_t *priv, char *param_str)
{
    char *str_ptr = param_str;
    int ret = 0, tmp_var;
    char phy_mode[6];
    CsrWifiWextApMacConfig *ap_mac_config = &priv->ap_mac_config;

    /* Check for BI */
    ret = decode_parameter_from_string(priv, &str_ptr, "BI=",
                                       PARAM_TYPE_INT, &tmp_var, 5);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_advanced_config_from_string: BI not found\n", priv ? priv->instance : 0));
        return -1;
    }
    ap_mac_config->beaconInterval = tmp_var;
    ret = decode_parameter_from_string(priv, &str_ptr, "DTIM_PER=",
                                       PARAM_TYPE_INT, &tmp_var, 5);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_advanced_config_from_string: DTIM_PER not found\n", priv ? priv->instance : 0));
        return -1;
    }
    ap_mac_config->dtimPeriod = tmp_var;
    ret = decode_parameter_from_string(priv, &str_ptr, "WMM=",
                                       PARAM_TYPE_INT, &tmp_var, 5);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_advanced_config_from_string: WMM not found\n", priv ? priv->instance : 0));
        return -1;
    }
    ap_mac_config->wmmEnabled = tmp_var;
    ret = decode_parameter_from_string(priv, &str_ptr, "PHY=",
                                       PARAM_TYPE_STRING, phy_mode, 5);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_advanced_config_from_string: PHY not found\n", priv ? priv->instance : 0));
    }
    else
    {
        ap_mac_config->phySupportedBitmap = 0;
        if (strstr(phy_mode, "b"))
        {
            ap_mac_config->phySupportedBitmap = CSR_WIFI_SME_AP_PHY_SUPPORT_B;
        }
        if (strstr(phy_mode, "g"))
        {
            ap_mac_config->phySupportedBitmap |= CSR_WIFI_SME_AP_PHY_SUPPORT_G;
        }
        if (strstr(phy_mode, "n"))
        {
            ap_mac_config->phySupportedBitmap |= CSR_WIFI_SME_AP_PHY_SUPPORT_N;
        }
        if (strstr(phy_mode, "a"))
        {
            ap_mac_config->phySupportedBitmap |= CSR_WIFI_SME_AP_PHY_SUPPORT_A;
        }
        if (strstr(phy_mode, "aonly"))
        {
            ap_mac_config->phySupportedBitmap = CSR_WIFI_SME_AP_PHY_SUPPORT_A;
        }
        if (strstr(phy_mode, "bonly"))
        {
            ap_mac_config->phySupportedBitmap = CSR_WIFI_SME_AP_PHY_SUPPORT_B;
        }
        if (strstr(phy_mode, "gonly"))
        {
            ap_mac_config->phySupportedBitmap = CSR_WIFI_SME_AP_PHY_SUPPORT_G;
        }
        if (strstr(phy_mode, "nonly"))
        {
            ap_mac_config->phySupportedBitmap = CSR_WIFI_SME_AP_PHY_SUPPORT_N;
        }
        if (ap_mac_config->phySupportedBitmap == 0)
        {
            ap_mac_config->phySupportedBitmap = (CSR_WIFI_SME_AP_PHY_SUPPORT_B | CSR_WIFI_SME_AP_PHY_SUPPORT_G);
        }
    }
    /* Check for ChannelWidth */
    ret = decode_parameter_from_string(priv, &str_ptr, "CHANNELWIDTH=",
                                       PARAM_TYPE_INT, &tmp_var, 5);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_advanced_config_from_string: channelwidth not found\n", priv ? priv->instance : 0));
        return -1;
    }
    priv->ap_mac_config.channelWidth = tmp_var;
    /* Check for ChannelOffset */
    ret = decode_parameter_from_string(priv, &str_ptr, "CHANNELOFFSET=",
                                       PARAM_TYPE_STRING, &priv->ap_mac_config.channelOffset, 5);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_advanced_config_from_string:channeloffset not found\n", priv ? priv->instance : 0));
        return -1;
    }
    return ret;
}

static int store_ap_config_from_string(os_linux_priv_t *priv, char *param_str)
{
    char *str_ptr = param_str;
    char sub_cmd[16];
    char sec[CSR_WIFI_MAX_SEC_LEN];
    char key[CSR_WIFI_MAX_KEY_LEN];
    int ret = 0, tmp_var;
    CsrWifiSmeApConfig_t *ap_config = &priv->ap_config;
    CsrWifiWextApMacConfig *ap_mac_config = &priv->ap_mac_config;
    memset(sub_cmd, 0, sizeof(sub_cmd));
    if (!strstr(param_str, "END"))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string:Invalid config string:%s\n",
                               priv ? priv->instance : 0, param_str));
        return -1;
    }
    if (decode_parameter_from_string(priv, &str_ptr, "ASCII_CMD=",
                                     PARAM_TYPE_STRING, sub_cmd, 6) != 0)
    {
        return -1;
    }
    if (strncmp(sub_cmd, "AP_CFG", 6))
    {
        if (!strncmp(sub_cmd, "ADVCFG", 6))
        {
            return store_ap_advanced_config_from_string(priv, str_ptr);
        }
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string: sub_cmd:%s != 'AP_CFG or ADVCFG'!\n",
                               priv ? priv->instance : 0,  sub_cmd));
        return -1;
    }
    memset(ap_config, 0, sizeof(CsrWifiSmeApConfig_t));
    ret = decode_parameter_from_string(priv, &str_ptr, "SSID=",
                                       PARAM_TYPE_STRING, ap_config->ssid.ssid,
                                       CSR_WIFI_MAX_SSID_LEN);
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string: SSID not found\n", priv ? priv->instance : 0));
        return -1;
    }
    ap_config->ssid.length = strlen(ap_config->ssid.ssid);

    ret = decode_parameter_from_string(priv, &str_ptr, "SEC=",
                                       PARAM_TYPE_STRING, sec, (CSR_WIFI_MAX_SEC_LEN - 1));
    if (ret)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string: SEC not found\n", priv ? priv->instance : 0));
        return -1;
    }
    ret = decode_parameter_from_string(priv, &str_ptr, "KEY=",
                                       PARAM_TYPE_STRING,  key, CSR_WIFI_MAX_KEY_LEN);
    if (!strcasecmp(sec, "open"))
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: store_ap_config_from_string: security open"
                              , priv ? priv->instance : 0));
        ap_config->credentials.authType = CSR_WIFI_SME_AP_AUTH_TYPE_OPEN_SYSTEM;
        if (ret)
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string: KEY not found:fine with Open\n", priv ? priv->instance : 0));
        }
    }
    else if (!strcasecmp(sec, "wpa2-psk"))
    {
        int i, j = 0;
        CsrWifiWextApAuthPers *pers =
            ((CsrWifiWextApAuthPers *) &(ap_config->credentials.nmeAuthType.authTypePersonal));
        CsrUint8 *psk = pers->authPers_credentials.psk.psk;

        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: store_ap_config_from_string: security WPA2"
                              , priv ? priv->instance : 0));
        if (ret)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string: KEY not found for WPA2\n", priv ? priv->instance : 0));
            return -1;
        }
        ap_config->credentials.authType = CSR_WIFI_SME_AP_AUTH_TYPE_PERSONAL;
        pers->authSupport = CSR_WIFI_SME_RSN_AUTH_WPA2PSK;
        pers->pskOrPassphrase = CSR_WIFI_NME_AP_CREDENTIAL_TYPE_PSK;
        pers->authPers_credentials.psk.encryptionMode =
            (CSR_WIFI_NME_ENCRYPTION_CIPHER_PAIRWISE_CCMP | CSR_WIFI_NME_ENCRYPTION_CIPHER_GROUP_CCMP);
        for (i = 0; i < 32; i++)
        {
            psk[i] = (16 * hex_look_up(key[j])) + hex_look_up(key[j + 1]);
            j += 2;
        }
    }
    else
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: store_ap_config_from_string: Unknown security: Assuming Open", priv ? priv->instance : 0));
        ap_config->credentials.authType = CSR_WIFI_SME_AP_AUTH_TYPE_OPEN_SYSTEM;
        return -1;
    }
    /* Get the decoded value in a temp int variable to ensure that other fields within the struct
       which are of type other than int are not over written */
    ret = decode_parameter_from_string(priv, &str_ptr, "CHANNEL=", PARAM_TYPE_INT, &tmp_var, 5);
    if (ret)
    {
        return -1;
    }
    ap_config->channel = tmp_var;
    ret = decode_parameter_from_string(priv, &str_ptr, "PREAMBLE=", PARAM_TYPE_INT, &tmp_var, 5);
    if (ret)
    {
        return -1;
    }
    ap_mac_config->preamble = tmp_var;
    ret = decode_parameter_from_string(priv, &str_ptr, "MAX_SCB=", PARAM_TYPE_INT,  &tmp_var, 5);
    if (ret)
    {
        return -1;
    }
    ap_config->max_connections = tmp_var;
    return ret;
}

static int iwprivsapstart(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsapstart\n"
                          , priv ? priv->instance : 0));

    /* Stop the AP before starting it */
    r = sme_ap_stop(priv, interfacePriv->InterfaceTag);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapstart AP START failed : %d\n",
                               priv ? priv->instance : 0, -r));
        return r;
    }

    r = sme_ap_start(priv, interfacePriv->InterfaceTag, &priv->ap_config);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapstart AP START failed : %d\n",
                               priv ? priv->instance : 0, -r));
    }
    return r;
}

static int iwprivsapconfig(struct net_device *dev, struct iw_request_info *info,
                           union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    char *cfg_str = NULL;
    int r;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsapconfig\n"
                          , priv ? priv->instance : 0));
    if (wrqu->data.length != 0)
    {
        char *str;
        if (!(cfg_str = kmalloc(wrqu->data.length + 1, GFP_KERNEL)))
        {
            return -ENOMEM;
        }
        if (copy_from_user(cfg_str, wrqu->data.pointer, wrqu->data.length))
        {
            kfree(cfg_str);
            return -EFAULT;
        }
        cfg_str[wrqu->data.length] = 0;
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: length:%d\n",
                              priv ? priv->instance : 0, wrqu->data.length));
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi%d: AP configuration string:%s\n",
                              priv ? priv->instance : 0, cfg_str));
        str = cfg_str;
        if ((r = store_ap_config_from_string(priv, str)))
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig:Failed  to decode the string %d\n",
                                   priv ? priv->instance : 0, r));
            kfree(cfg_str);
            return -EIO;
        }
    }
    else
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig argument length = 0 \n", priv ? priv->instance : 0));
        return -EIO;
    }

    /* Stop the AP before configuring/starting it */
    r = sme_ap_stop(priv, interfacePriv->InterfaceTag);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig AP STOP failed : %d\n",
                               priv ? priv->instance : 0, -r));
        kfree(cfg_str);
        return r;
    }
    {
        CsrWifiDataBlock mibData = {0, NULL};
        CsrWifiMibEntry mibValue;
        CsrUint8 *htCap = NULL;
        CsrUint8 *data;

        CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_HT_CAPABILITIES, 0);
        CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_BASIC_CAPABILITIES, 0);
        data = mibData.data; /* allocated by CsrWifiMibEncodeGet, and we need to free this later */

        UF_RTNL_UNLOCK();
        r = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
        UF_RTNL_LOCK();

        CsrPmemFree(data);
        if (r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig: Get htcap mib failed.\n", priv ? priv->instance : 0));
            kfree(cfg_str);
            if(data != mibData.data)
            {
                CsrPmemFree(mibData.data);
            }
            return r;
        }
        else
        {
            CsrUint8 offset = 0;
            r = validate_mibs(CSR_WIFI_SME_PSID_HT_CAPABILITIES, &mibData, offset);
            if(r)
            {
                CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
                kfree(cfg_str);
                if(-EIO == r)
                {
                    CsrPmemFree(mibData.data);
                }
                return r;
            }
            offset += CsrWifiMibDecode(&mibData.data[offset], &mibValue);
            htCap = mibValue.value.u.octetValue.data;
            r = validate_mibs(CSR_WIFI_SME_PSID_BASIC_CAPABILITIES, &mibData, offset);
            if(r)
            {
                CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
                kfree(cfg_str);
                CsrPmemFree(mibData.data);
                return r;
            }
            offset += CsrWifiMibDecode(&mibData.data[offset], &mibValue);
            CsrMemCpy(priv->ap_mac_config.basicCap, mibValue.value.u.octetValue.data, 5);
            CsrMemCpy(priv->ap_mac_config.apHtParams.htcap, htCap, 8);
            CsrPmemFree(mibData.data);
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4, "unifi%d: htcap:%x %x %x %x %x %x %x %x: basiccap:%x %x %x %x %x\n",
                               priv ? priv->instance : 0, htCap[0],
                               htCap[1], htCap[2], htCap[3], htCap[4],
                               htCap[5], htCap[6], htCap[7], priv->ap_mac_config.basicCap[0], priv->ap_mac_config.basicCap[1], priv->ap_mac_config.basicCap[2],
                               priv->ap_mac_config.basicCap[3], priv->ap_mac_config.basicCap[4]));
        }
    }


    r = sme_ap_config(priv, interfacePriv->InterfaceTag, &priv->ap_mac_config, &priv->group_sec_config);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig AP Config failed : %d\n",
                               priv ? priv->instance : 0, -r));
    }
    else if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
             (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsapconfig: Starting the AP"
                              , priv ? priv->instance : 0));

        r = sme_ap_start(priv, interfacePriv->InterfaceTag, &priv->ap_config);
        if (r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapconfig AP START failed : %d\n",
                                   priv ? priv->instance : 0, -r));
        }
    }
    kfree(cfg_str);
    return r;
}

static int iwprivsapstop(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r;
    CsrUint16 interface_tag = interfacePriv->InterfaceTag;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsapstop\n"
                          , priv ? priv->instance : 0));
    r = sme_ap_stop(priv, interface_tag);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsapstop AP STOP failed : %d\n",
                               priv ? priv->instance : 0, -r));
    }
    return r;
}

#ifdef ANDROID_BUILD
static int iwprivsapfwreload(struct net_device *dev, struct iw_request_info *info,
                             union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsapfwreload\n"
                          , priv ? priv->instance : 0));
    return 0;
}

static int iwprivsstackstart(struct net_device *dev, struct iw_request_info *info,
                             union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsstackstart\n"
                          , priv ? priv->instance : 0));
    return 0;
}

static int iwprivsstackstop(struct net_device *dev, struct iw_request_info *info,
                            union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r = 0;
    CsrUint16 interface_tag = interfacePriv->InterfaceTag;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsstackstop\n"
                          , priv ? priv->instance : 0));

    switch (interfacePriv->interfaceMode)
    {
        case CSR_WIFI_ROUTER_CTRL_MODE_STA:
        case CSR_WIFI_ROUTER_CTRL_MODE_P2PCLI:
        case CSR_WIFI_ROUTER_CTRL_MODE_IBSS:
            UF_RTNL_UNLOCK();
            r = sme_mgt_disconnect(priv, interfacePriv->InterfaceTag);
            UF_RTNL_LOCK();
            break;
        case CSR_WIFI_ROUTER_CTRL_MODE_AP:
        case CSR_WIFI_ROUTER_CTRL_MODE_P2PGO:
            r = sme_ap_stop(priv, interface_tag);
            break;
        default:
            break;
    }

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsstackstop Stack stop failed : %d\n",
                               priv ? priv->instance : 0, -r));
    }
    return 0;
}

#endif /* ANDROID_BUILD */
#endif /* CSR_SUPPORT_WEXT_AP */

#ifdef CSR_WIFI_SECURITY_WAPI_ENABLE
static int iwprivsconfwapi(struct net_device *dev, struct iw_request_info *info,
                           union iwreq_data *wrqu, char *extra)
{
    CsrUint8 enable;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    func_enter();

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivsconfwapi\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivsconfwapi: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }

    enable = *(CsrUint8 *) (extra);

    if (enable)
    {
        priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
        priv->connection_config.authModeMask |= (CSR_WIFI_SME_AUTH_MODE_WAPI_WAIPSK | CSR_WIFI_SME_AUTH_MODE_WAPI_WAI);
        priv->connection_config.encryptionModeMask |=
            CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_SMS4 | CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_SMS4;
    }
    else
    {
        priv->connection_config.authModeMask &= ~(CSR_WIFI_SME_AUTH_MODE_WAPI_WAIPSK | CSR_WIFI_SME_AUTH_MODE_WAPI_WAI);
        priv->connection_config.encryptionModeMask &=
            ~(CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_SMS4 | CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_SMS4);
    }

    func_exit();
    return 0;
}

static int iwprivswpikey(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    int r = 0, i;
    CsrWifiSmeKey key;
    unifiio_wapi_key_t inKey;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    func_enter();

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivswpikey\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswpikey: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }

    inKey = *(unifiio_wapi_key_t *) (extra);

    if (inKey.unicastKey)
    {
        key.keyType = CSR_WIFI_SME_KEY_TYPE_PAIRWISE;
    }
    else
    {
        key.keyType = CSR_WIFI_SME_KEY_TYPE_GROUP;
    }

    key.keyIndex = inKey.keyIndex;

    /* memcpy(key.keyRsc, inKey.keyRsc, 16); */
    for (i = 0; i < 16; i += 2)
    {
        key.keyRsc[i / 2] = inKey.keyRsc[i + 1] << 8 | inKey.keyRsc[i];
    }

    memcpy(key.address.a, inKey.address, 6);
    key.keyLength = 32;
    memcpy(key.key, inKey.key, 32);
    key.authenticator = 0;
    key.wepTxKey = 0;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1, "unifi%d: keyType = %d, keyIndex = %d, wepTxKey = %d, keyRsc = %x:%x, auth = %d, address = %x:%x, " "keylength = %d, key = %x:%x\n",
                          priv ? priv->instance : 0,  key.keyType, key.keyIndex, key.wepTxKey,
                          key.keyRsc[0], key.keyRsc[7], key.authenticator,
                          key.address.a[0], key.address.a[5], key.keyLength, key.key[0],
                          key.key[15]));

    UF_RTNL_UNLOCK();
    r = sme_mgt_key(priv, interfacePriv->InterfaceTag, &key, CSR_WIFI_SME_LIST_ACTION_ADD);
    UF_RTNL_LOCK();

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: SETKEYS request was rejected with result %d\n",
                               priv ? priv->instance : 0,  r));
        return convert_sme_error(r);
    }

    func_exit();
    return r;
}

#endif


static int unifi_giwname(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
#ifdef CSR_LOG_ENABLE
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
#endif
    char *name = wrqu->name;
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwname\n"
                          , interfacePriv->privPtr ? ((os_linux_priv_t *) interfacePriv->privPtr)->instance : 0));

    strcpy(name, "IEEE 802.11abgn");
    return 0;
} /* unifi_giwname() */

static int unifi_siwfreq(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_freq *freq = (struct iw_freq *) wrqu;
    int r;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint16 channelInfo;
    CsrUint8 *data;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwfreq\n"
                          , priv ? priv->instance : 0));

    /*
     * Channel is stored in the connection configuration,
     * and set later when ask for a connection.
     */
    if ((freq->e == 0) && (freq->m <= 1000))
    {
        channelInfo = (CsrUint16) freq->m;
    }
    else
    {
        channelInfo = (CsrUint16) wext_freq_to_channel(freq->m, freq->e);
    }

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, channelInfo, 0);

    data = mibData.data; /* need to free this later */

    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_set(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: unifi_siwfreq: Set sme_mgt_mib_set failed.\n", priv ? priv->instance : 0));
        return r;
    }


    func_exit();
    return 0;
} /* unifi_siwfreq() */

static int unifi_giwfreq(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_freq *freq = (struct iw_freq *) wrqu;
    int err = 0;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiMibEntry mibValue;
    CsrUint16 channelInfo, currPSID = 0;
    CsrUint8 *data;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwfreq\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_giwfreq);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_STA) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PCLI))
    {
        CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_CURRENT_CHANNEL_INFO, 0);
        currPSID = CSR_WIFI_SME_PSID_CURRENT_CHANNEL_INFO;
    }
    else
    {
        CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO, 0);
        currPSID = CSR_WIFI_SME_PSID_BEACONING_CHANNEL_INFO;
    }
    data = mibData.data; /* allocated by CsrWifiMibEncodeGet, and we need to free this later */


    UF_RTNL_UNLOCK();
    err = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);
    if (!err)
    {
        err = validate_mibs(currPSID, &mibData, 0);
        if(err)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwfreq: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
            if(-EIO == err)
            {
                CsrPmemFree(mibData.data);
            }
            freq->m = 0;
            freq->e = 6;
            return err;
        }
        (void) CsrWifiMibDecode(mibData.data, &mibValue);
        CsrPmemFree(mibData.data);
        channelInfo = (CsrUint16) mibValue.value.u.uintValue;
        freq->m = channel_to_mhz(CsrWifiChannelInfoGetChannel(channelInfo), (CsrWifiChannelInfoGetChannel(channelInfo) > 14));
        freq->e = 6;
    }
    else
    {
        if(data != mibData.data)
        {
            CsrPmemFree(mibData.data);
        }
        freq->m = 0;
        freq->e = 6;
    }

    func_exit();
    return convert_sme_error(err);
} /* unifi_giwfreq() */

static int unifi_siwmode(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwmode\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwmode: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    switch (wrqu->mode)
    {
        case IW_MODE_ADHOC:
            priv->connection_config.bssType = CSR_WIFI_SME_BSS_TYPE_ADHOC;
            break;
        case IW_MODE_INFRA:
            priv->connection_config.bssType = CSR_WIFI_SME_BSS_TYPE_INFRASTRUCTURE;
            break;
        case IW_MODE_AUTO:
            priv->connection_config.bssType = CSR_WIFI_SME_BSS_TYPE_ANY_BSS;
            break;
        default:
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: Unknown IW MODE value.\n", priv ? priv->instance : 0));
    }

    /* Clear the SSID and BSSID configuration */
    priv->connection_config.ssid.length = 0;
    memset(priv->connection_config.bssid.a, 0xFF, ETH_ALEN);

    func_exit();
    return 0;
} /* unifi_siwmode() */

static int unifi_giwmode(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    int r = 0;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwmode\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_giwmode);

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwmode: Exisitng mode = 0x%x\n",
                          priv ? priv->instance : 0,
                          interfacePriv->interfaceMode));
    switch (interfacePriv->interfaceMode)
    {
        case CSR_WIFI_ROUTER_CTRL_MODE_STA:
        case CSR_WIFI_ROUTER_CTRL_MODE_P2PCLI:
            wrqu->mode = IW_MODE_INFRA;
            break;
        case CSR_WIFI_ROUTER_CTRL_MODE_AP:
        case CSR_WIFI_ROUTER_CTRL_MODE_P2PGO:
            wrqu->mode = IW_MODE_MASTER;
            break;
        case CSR_WIFI_ROUTER_CTRL_MODE_IBSS:
            wrqu->mode = IW_MODE_ADHOC;
            break;
        case CSR_WIFI_ROUTER_CTRL_MODE_P2P:
        case CSR_WIFI_ROUTER_CTRL_MODE_NONE:
            if (r == 0)
            {
                switch (priv->connection_config.bssType)
                {
                    case CSR_WIFI_SME_BSS_TYPE_ADHOC:
                        wrqu->mode = IW_MODE_ADHOC;
                        break;
                    case CSR_WIFI_SME_BSS_TYPE_INFRASTRUCTURE:
                        wrqu->mode = IW_MODE_INFRA;
                        break;
                    default:
                        wrqu->mode = IW_MODE_AUTO;
                        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: Unknown IW MODE value.\n", priv ? priv->instance : 0));
                }
            }
            break;
        default:
            wrqu->mode = IW_MODE_AUTO;
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: Unknown IW MODE value.\n", priv ? priv->instance : 0));
    }
    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: unifi_giwmode: mode = 0x%x\n",
                           priv ? priv->instance : 0,  wrqu->mode));
    func_exit();
    return r;
} /* unifi_giwmode() */

static int unifi_giwrange(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    struct iw_point *dwrq = &wrqu->data;
    struct iw_range *range = (struct iw_range *) extra;
    int i;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi : unifi_giwrange\n"));

    dwrq->length = sizeof(struct iw_range);
    memset(range, 0, sizeof(*range));
    range->min_nwid = 0x0000;
    range->max_nwid = 0x0000;

    /*
     * Don't report the frequency/channel table, then the channel
     * number returned elsewhere will be printed as a channel number.
     */

    /* Ranges of values reported in quality structs */
    range->max_qual.qual = 40;          /* Max expected qual value */
    range->max_qual.level = -120;       /* Noise floor in dBm */
    range->max_qual.noise = -120;       /* Noise floor in dBm */


    /* space for IW_MAX_BITRATES (8 up to WE15, 32 later) */
    i = 0;
#if WIRELESS_EXT > 15
    range->bitrate[i++] = 2 * 500000;
    range->bitrate[i++] = 4 * 500000;
    range->bitrate[i++] = 11 * 500000;
    range->bitrate[i++] = 22 * 500000;
    range->bitrate[i++] = 12 * 500000;
    range->bitrate[i++] = 18 * 500000;
    range->bitrate[i++] = 24 * 500000;
    range->bitrate[i++] = 36 * 500000;
    range->bitrate[i++] = 48 * 500000;
    range->bitrate[i++] = 72 * 500000;
    range->bitrate[i++] = 96 * 500000;
    range->bitrate[i++] = 108 * 500000;
#else
    range->bitrate[i++] = 2 * 500000;
    range->bitrate[i++] = 4 * 500000;
    range->bitrate[i++] = 11 * 500000;
    range->bitrate[i++] = 22 * 500000;
    range->bitrate[i++] = 24 * 500000;
    range->bitrate[i++] = 48 * 500000;
    range->bitrate[i++] = 96 * 500000;
    range->bitrate[i++] = 108 * 500000;
#endif /* WIRELESS_EXT < 16 */
    range->num_bitrates = i;

    range->max_encoding_tokens = NUM_WEPKEYS;
    range->num_encoding_sizes = 2;
    range->encoding_size[0] = 5;
    range->encoding_size[1] = 13;

    range->we_version_source = 20;
    range->we_version_compiled = WIRELESS_EXT;

    /* Number of channels available in h/w */
    range->num_channels = 32;
    /* Number of entries in freq[] array */
    range->num_frequency = 32;
    for (i = 0; (i < 14); i++)
    {
        int chan = i + 1;
        range->freq[i].i = chan;
        range->freq[i].m = channel_to_mhz(chan, 0);
        range->freq[i].e = 6;
    }
    if ((i + 3) < IW_MAX_FREQUENCIES)
    {
        int chan = 36;
        for (; (i < 32); i++)
        {
            range->freq[i].i = chan;
            range->freq[i].m = channel_to_mhz(chan, 1);
            range->freq[i].e = 6;
            chan += (i == 21) ? 36 : 4;
        }
    }

#if WIRELESS_EXT > 16
    /* Event capability (kernel + driver) */
    range->event_capa[0] = (IW_EVENT_CAPA_K_0 |
                            IW_EVENT_CAPA_MASK(SIOCGIWTHRSPY) |
                            IW_EVENT_CAPA_MASK(SIOCGIWAP) |
                            IW_EVENT_CAPA_MASK(SIOCGIWSCAN));
    range->event_capa[1] = IW_EVENT_CAPA_K_1;
    range->event_capa[4] = (IW_EVENT_CAPA_MASK(IWEVTXDROP) |
                            IW_EVENT_CAPA_MASK(IWEVCUSTOM) |
                            IW_EVENT_CAPA_MASK(IWEVREGISTERED) |
                            IW_EVENT_CAPA_MASK(IWEVEXPIRED));
#endif /* WIRELESS_EXT > 16 */

#if WIRELESS_EXT > 17
    range->enc_capa = IW_ENC_CAPA_WPA | IW_ENC_CAPA_WPA2 |
                      IW_ENC_CAPA_CIPHER_TKIP | IW_ENC_CAPA_CIPHER_CCMP;
#endif /* WIRELESS_EXT > 17 */


    return 0;
} /* unifi_giwrange() */

static int unifi_siwap(struct net_device *dev, struct iw_request_info *info,
                       union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int err = 0;
    const unsigned char zero_bssid[ETH_ALEN] =
    {
        0x00, 0x00, 0x00,
        0x00, 0x00, 0x00
    };

    func_enter();

    CHECK_INITED(priv, unifi_siwap);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwap: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    if (wrqu->ap_addr.sa_family != ARPHRD_ETHER)
    {
        return -EINVAL;
    }

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: unifi_siwap: asked for %02X:%02X:%02X:%02X:%02X:%02X\n",
                          priv ? priv->instance : 0,
                          (u8) wrqu->ap_addr.sa_data[0],
                          (u8) wrqu->ap_addr.sa_data[1],
                          (u8) wrqu->ap_addr.sa_data[2],
                          (u8) wrqu->ap_addr.sa_data[3],
                          (u8) wrqu->ap_addr.sa_data[4],
                          (u8) wrqu->ap_addr.sa_data[5]));

    if (!memcmp(wrqu->ap_addr.sa_data, zero_bssid, ETH_ALEN))
    {
        priv->ignore_bssid_join = FALSE;

        UF_RTNL_UNLOCK();
        err = sme_mgt_disconnect(priv, interfacePriv->InterfaceTag);
        UF_RTNL_LOCK();

        if (err)
        {
            CSR_LOG_TEXT_DEBUG((
                                   CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: unifi_siwap: Disconnect failed, status %d\n",
                                   priv ? priv->instance : 0,  err));
        }
        return 0;
    }

    if (priv->ignore_bssid_join)
    {
        CSR_LOG_TEXT_DEBUG((
                               CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: unifi_siwap: ignoring second join\n"
                               , priv ? priv->instance : 0));
        priv->ignore_bssid_join = FALSE;
    }
    else
    {
        memcpy(priv->connection_config.bssid.a, wrqu->ap_addr.sa_data, ETH_ALEN);
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: unifi_siwap: Joining %X:%X:%X:%X:%X:%X\n",
                              priv ? priv->instance : 0,
                              priv->connection_config.bssid.a[0],
                              priv->connection_config.bssid.a[1],
                              priv->connection_config.bssid.a[2],
                              priv->connection_config.bssid.a[3],
                              priv->connection_config.bssid.a[4],
                              priv->connection_config.bssid.a[5]));
        UF_RTNL_UNLOCK();
        err = sme_mgt_connect(priv, interfacePriv->InterfaceTag);
        UF_RTNL_LOCK();
        if (err)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwap: Join failed, status %d\n",
                                   priv ? priv->instance : 0,  err));
            func_exit();
            return convert_sme_error(err);
        }
    }
    func_exit();

    return 0;
} /* unifi_siwap() */

static int unifi_giwap(struct net_device *dev, struct iw_request_info *info,
                       union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r = 0;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiMibEntry mibValue;
    CsrUint8 *bssid;
    CsrUint8 *data;

    func_enter();

    CHECK_INITED(priv, unifi_giwap);
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwap\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwap: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }
    if (!netif_device_present(dev))
        return -ENODEV;
    if (!netif_running(dev))
        return -EBUSY;

    CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_CURRENT_BSSID, 0);
    data = mibData.data; /* allocated by CsrWifiMibEncodeGet, and we need to free this later */

    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);

    if (r == 0)
    {
        r = validate_mibs(CSR_WIFI_SME_PSID_CURRENT_BSSID, &mibData, 0);
        if(r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwap: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
            if(-EIO == r)
            {
                CsrPmemFree(mibData.data);
            }
            memset(wrqu->ap_addr.sa_data, 0, ETH_ALEN);
            return 0;
        }
        (void) CsrWifiMibDecode(mibData.data, &mibValue);
        bssid = mibValue.value.u.octetValue.data;

        wrqu->ap_addr.sa_family = ARPHRD_ETHER;
        CSR_LOG_TEXT_DEBUG((
                               CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                               "unifi%d: unifi_giwap: BSSID = %02X:%02X:%02X:%02X:%02X:%02X\n",
                               priv ? priv->instance : 0,
                               bssid[0], bssid[1], bssid[2],
                               bssid[3], bssid[4], bssid[5]));

        memcpy(wrqu->ap_addr.sa_data, bssid, ETH_ALEN);
        CsrPmemFree(mibData.data);
    }
    else
    {
        if(data != mibData.data)
        {
            CsrPmemFree(mibData.data);
        }
        memset(wrqu->ap_addr.sa_data, 0, ETH_ALEN);
    }

    func_exit();
    return 0;
} /* unifi_giwap() */

static int unifi_siwscan(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r, t;
    CsrWifiSsid scan_ssid;
    unsigned char *channel_list = NULL;
    int chans_good = 0;
    char *scan_results = NULL;
    long scan_results_size = IW_SCAN_MAX_DATA;
#if WIRELESS_EXT > 17
    struct iw_point *data = &wrqu->data;
    struct iw_scan_req *req = (struct iw_scan_req *) extra;
#endif

    func_enter();

    CHECK_INITED(priv, unifi_siwscan);
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                       "unifi%d: unifi_siwscan current->pid: %x\n",
                       priv ? priv->instance : 0, current->pid));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwscan: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


#if WIRELESS_EXT > 17
    /* Providing a valid channel list will force an active scan */
    if (req)
    {
        if ((req->num_channels > 0) && (req->num_channels < IW_MAX_FREQUENCIES))
        {
            channel_list = kmalloc(req->num_channels, GFP_KERNEL);
            if (channel_list)
            {
                int i;
                for (i = 0; i < req->num_channels; i++)
                {
                    /* Convert frequency to channel number */
                    int ch = wext_freq_to_channel(req->channel_list[i].m,
                                                  req->channel_list[i].e);
                    if (ch)
                    {
                        channel_list[chans_good++] = ch;
                    }
                }
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                                      "unifi%d: SIWSCAN: Scanning %d channels\n",
                                      priv ? priv->instance : 0,  chans_good));
            }
            else
            {
                /* Fall back to scanning all */
                CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                       CSR_WIFI_HIP_LOG_DEF, "unifi%d: SIWSCAN: Can't alloc channel_list (%d)\n",
                                       priv ? priv->instance : 0,
                                       req->num_channels));
            }
        }
    }

    if (req && (data->flags & IW_SCAN_THIS_ESSID))
    {
        memcpy(scan_ssid.ssid, req->essid, req->essid_len);
        scan_ssid.length = req->essid_len;
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                              "unifi%d: SIWSCAN: Scanning for %.*s\n",
                              priv ? priv->instance : 0,
                              scan_ssid.length, scan_ssid.ssid));
    }
    else
#endif
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: SIWSCAN: Scanning for all APs\n"
                              , priv ? priv->instance : 0));
        scan_ssid.length = 0;
    }
    UF_RTNL_UNLOCK();
    r = sme_mgt_scan_full(priv, &scan_ssid, chans_good, channel_list);
    UF_RTNL_LOCK();

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: SIWSCAN: Scan returned error %d\n",
                               priv ? priv->instance : 0,  r));
    }
    else
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                           "unifi%d: SIWSCAN: Scan done, get scan results from sme.\n"
                           , priv ? priv->instance : 0));
        scan_results = CsrPmemAlloc(scan_results_size);
        t = sme_mgt_scan_results_get_async(priv, info, scan_results, scan_results_size, TRUE);
        if(t < 0)
        {
            CsrPmemFree(scan_results);
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                              "unifi%d: unifi_siwscan: sme_mgt_scan_results_get_async returned erro = %d\n",
                              priv ? priv->instance : 0,t));
        }
        else
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                              "unifi%d: unifi_siwscan: sme_mgt_scan_results_get_async scan results available.\n",
                              priv ? priv->instance : 0));

        wext_send_scan_results_event(priv, interfacePriv->InterfaceTag);
    }
    }

    if (channel_list)
    {
        CsrPmemFree(channel_list);
    }

    func_exit();
    return r;
} /* unifi_siwscan() */

static const unsigned char *unifi_find_info_element(int id, const unsigned char *info, int len)
{
    const unsigned char *ie = info;

    while (len > 1)
    {
        int e_id, e_len;
        e_id = ie[0];
        e_len = ie[1];

        /* Return if we find a match */
        if (e_id == id)
        {
            return ie;
        }

        len -= (e_len + 2);
        ie += (e_len + 2);
    }

    return NULL;
} /* unifi_find_info_element() */

/*
 * Translate scan data returned from the card to a card independent
 * format that the Wireless Tools will understand - Jean II
 */
int unifi_translate_scan(struct net_device *dev,
                         struct iw_request_info *info,
                         char *current_ev, char *end_buf,
                         CsrWifiSmeScanResult *scan_data,
                         int scan_index)
{
    struct iw_event iwe;                /* Temporary buffer */
    unsigned char *info_elems;
    int info_elem_len;
    const unsigned char *elem;
    u16 capabilities;
    int signal, noise, snr;
    char *start_buf = current_ev;
    char *current_val;  /* For rates */
    int i, r;

    info_elems = scan_data->informationElements;
    info_elem_len = scan_data->informationElementsLength;

    if (!scan_data->informationElementsLength || !scan_data->informationElements)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF,
                               "unifi : *** NULL SCAN IEs ***\n"));
        return -EIO;
    }

    /* get capinfo bits */
    capabilities = scan_data->capabilityInformation;

    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5, "unifi : Capabilities: 0x%x\n", capabilities));

    /* First entry *MUST* be the AP MAC address */
    memset(&iwe, 0, sizeof(iwe));
    iwe.cmd = SIOCGIWAP;
    iwe.u.ap_addr.sa_family = ARPHRD_ETHER;
    memcpy(iwe.u.ap_addr.sa_data, scan_data->bssid.a, ETH_ALEN);
    iwe.len = IW_EV_ADDR_LEN;
    r = uf_iwe_stream_add_event(info, start_buf, end_buf, &iwe, IW_EV_ADDR_LEN);
    if (r < 0)
    {
        return r;
    }
    start_buf += r;

    /* Other entries will be displayed in the order we give them */

    /* Add the ESSID */
    /* find SSID in Info Elems */
    elem = unifi_find_info_element(IE_SSID_ID, info_elems, info_elem_len);
    if (elem)
    {
        int e_len = elem[1];
        const unsigned char *e_ptr = elem + 2;
        unsigned char buf[33];

        memset(&iwe, 0, sizeof(iwe));
        iwe.cmd = SIOCGIWESSID;
        iwe.u.essid.length = e_len;
        if (iwe.u.essid.length > 32)
        {
            iwe.u.essid.length = 32;
        }
        iwe.u.essid.flags = scan_index;
        memcpy(buf, e_ptr, iwe.u.essid.length);
        buf[iwe.u.essid.length] = '\0';
        r = uf_iwe_stream_add_point(info, start_buf, end_buf, &iwe, buf);
        if (r < 0)
        {
            return r;
        }
        start_buf += r;
    }

    /* Add mode */
    memset(&iwe, 0, sizeof(iwe));
    iwe.cmd = SIOCGIWMODE;
    if (capabilities & SIG_CAP_ESS)
    {
        iwe.u.mode = IW_MODE_INFRA;
		CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG5, "unifi :BSSTYPE = infrastructureMode "));
    }
    else
    {
        iwe.u.mode = IW_MODE_ADHOC;
    }
    iwe.len = IW_EV_UINT_LEN;
    r = uf_iwe_stream_add_event(info, start_buf, end_buf, &iwe, IW_EV_UINT_LEN);
    if (r < 0)
    {
        return r;
    }
    start_buf += r;

    /* Add frequency. iwlist will convert to channel using table given in giwrange */
    memset(&iwe, 0, sizeof(iwe));
    iwe.cmd = SIOCGIWFREQ;
    iwe.u.freq.m = scan_data->channelFrequency;
    iwe.u.freq.e = 6;
    r = uf_iwe_stream_add_event(info, start_buf, end_buf, &iwe, IW_EV_FREQ_LEN);
    if (r < 0)
    {
        return r;
    }
    start_buf += r;


    /* Add quality statistics */
    iwe.cmd = IWEVQUAL;
    /*
     * level and noise below are mapped into an unsigned 8 bit number,
     * ranging from [-192; 63]. The way this is achieved is simply to
     * add 0x100 onto the number if it is negative,
     * once clipped to the correct range.
     */
    signal = scan_data->rssi; /* This value is in dBm */
    /* Clip range of snr */
    snr = (scan_data->snr > 0) ? scan_data->snr : 0;    /* In dB relative, from 0 - 255 */
    snr = (snr < 255) ? snr : 255;
    noise = signal - snr;

    /* Clip range of signal */
    signal = (signal < 63) ? signal : 63;
    signal = (signal > -192) ? signal : -192;

    /* Clip range of noise */
    noise = (noise < 63) ? noise : 63;
    noise = (noise > -192) ? noise : -192;

    /* Make u8 */
    signal = (signal < 0) ? signal + 0x100 : signal;
    noise = (noise < 0) ? noise + 0x100 : noise;

    iwe.u.qual.level = (u8) signal; /* -192 : 63 */
    iwe.u.qual.noise = (u8) noise;  /* -192 : 63 */
    iwe.u.qual.qual = snr;         /* 0 : 255 */
    iwe.u.qual.updated = 0;
#if WIRELESS_EXT > 16
    iwe.u.qual.updated |= IW_QUAL_LEVEL_UPDATED | IW_QUAL_NOISE_UPDATED |
                          IW_QUAL_QUAL_UPDATED;
#if WIRELESS_EXT > 18
    iwe.u.qual.updated |= IW_QUAL_DBM;
#endif
#endif
    r = uf_iwe_stream_add_event(info, start_buf, end_buf, &iwe, IW_EV_QUAL_LEN);
    if (r < 0)
    {
        return r;
    }
    start_buf += r;

    /* Add encryption capability */
    iwe.cmd = SIOCGIWENCODE;
    if (capabilities & SIG_CAP_PRIVACY)
    {
        iwe.u.data.flags = IW_ENCODE_ENABLED | IW_ENCODE_NOKEY;
    }
    else
    {
        iwe.u.data.flags = IW_ENCODE_DISABLED;
    }
    iwe.u.data.length = 0;
    iwe.len = IW_EV_POINT_LEN + iwe.u.data.length;
    r = uf_iwe_stream_add_point(info, start_buf, end_buf, &iwe, "");
    if (r < 0)
    {
        return r;
    }
    start_buf += r;


    /*
     * Rate : stuffing multiple values in a single event require a bit
     * more of magic - Jean II
     */
    current_val = start_buf + IW_EV_LCP_LEN;

    iwe.cmd = SIOCGIWRATE;
    /* Those two flags are ignored... */
    iwe.u.bitrate.fixed = iwe.u.bitrate.disabled = 0;

    elem = unifi_find_info_element(IE_SUPPORTED_RATES_ID,
                                   info_elems, info_elem_len);
    if (elem)
    {
        int e_len = elem[1];
        const unsigned char *e_ptr = elem + 2;

        /*
         * Count how many rates we have.
         * Zero marks the end of the list, if the list is not truncated.
         */
        /* Max 8 values */
        for (i = 0; i < e_len; i++)
        {
            if (e_ptr[i] == 0)
            {
                break;
            }
            /* Bit rate given in 500 kb/s units (+ 0x80) */
            iwe.u.bitrate.value = ((e_ptr[i] & 0x7f) * 500000);
            /* Add new value to event */
            r = uf_iwe_stream_add_value(info, start_buf, current_val, end_buf, &iwe, IW_EV_PARAM_LEN);
            if (r < 0)
            {
                return r;
            }
            current_val += r;
        }
    }
    elem = unifi_find_info_element(IE_EXTENDED_SUPPORTED_RATES_ID,
                                   info_elems, info_elem_len);
    if (elem)
    {
        int e_len = elem[1];
        const unsigned char *e_ptr = elem + 2;

        /*
         * Count how many rates we have.
         * Zero marks the end of the list, if the list is not truncated.
         */
        /* Max 8 values */
        for (i = 0; i < e_len; i++)
        {
            if (e_ptr[i] == 0)
            {
                break;
            }
            /* Bit rate given in 500 kb/s units (+ 0x80) */
            iwe.u.bitrate.value = ((e_ptr[i] & 0x7f) * 500000);
            /* Add new value to event */
            r = uf_iwe_stream_add_value(info, start_buf, current_val, end_buf, &iwe, IW_EV_PARAM_LEN);
            if (r < 0)
            {
                return r;
            }
            current_val += r;
        }
    }
    /* Check if we added any rates event */
    if ((current_val - start_buf) > IW_EV_LCP_LEN)
    {
        start_buf = current_val;
    }


#if WIRELESS_EXT > 17
    memset(&iwe, 0, sizeof(iwe));
    iwe.cmd = IWEVGENIE;
    iwe.u.data.length = info_elem_len;

    r = uf_iwe_stream_add_point(info, start_buf, end_buf, &iwe, info_elems);
    if (r < 0)
    {
        return r;
    }

    start_buf += r;
#endif /* WE > 17 */

    return start_buf - current_ev;
} /* unifi_translate_scan() */

static int unifi_giwscan(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_point *dwrq = &wrqu->data;
    int r;

    CHECK_INITED(priv, unifi_giwscan);
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG3,
                       "unifi%d: unifi_giwscan current->pid: %x\n",
                       priv ? priv->instance : 0, current->pid));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwscan: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                          "unifi%d: unifi_giwscan: buffer (%d bytes) \n",
                          priv ? priv->instance : 0,
                          dwrq->length));
    UF_RTNL_UNLOCK();
    r = sme_mgt_scan_results_get_async(priv, info, extra, dwrq->length, FALSE);
    UF_RTNL_LOCK();

    if (r < 0)
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                              "unifi%d: unifi_giwscan: buffer (%d bytes) not big enough.\n",
                              priv ? priv->instance : 0,
                              dwrq->length));
        return r;
    }

    dwrq->length = r;
    dwrq->flags = 0;

    return 0;
} /* unifi_giwscan() */

/*
 * ---------------------------------------------------------------------------
 *  unifi_siwessid
 *
 *      Request to join a network or start and AdHoc.
 *
 *  Arguments:
 *      dev             Pointer to network device struct.
 *      info            Pointer to broken-out ioctl request.
 *      data            Pointer to argument data.
 *      essid           Pointer to string giving name of network to join
 *                      or start
 *
 *  Returns:
 *      0 on success and everything complete
 *      -EINPROGRESS to have the higher level call the commit method.
 * ---------------------------------------------------------------------------
 */
static int unifi_siwessid(struct net_device *dev, struct iw_request_info *info,
                          struct iw_point *data, char *essid)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int len;
    int err = 0;

    func_enter();
    CHECK_INITED(priv, unifi_siwessid);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwessid: not permitted in Mode %d\n",
                               priv ? priv->instance : 0, interfacePriv->interfaceMode));
        return -EPERM;
    }


    len = 0;
    if (data->flags & 1)
    {
        /* Limit length  */
        len = data->length;
        if (len > UNIFI_MAX_SSID_LEN)
        {
            len = UNIFI_MAX_SSID_LEN;
        }
    }

#if defined(UNIFI_DEBUG) && defined(CSR_LOG_ENABLE)
    {
        char essid_str[UNIFI_MAX_SSID_LEN + 1];
        int i;

        for (i = 0; i < len; i++)
        {
            essid_str[i] = (isprint(essid[i]) ? essid[i] : '?');
        }
        essid_str[i] = '\0';

        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1,
                           "unifi%d: unifi_siwessid: asked for '%.*s' (%d)\n",
                           priv ? priv->instance : 0, len, essid_str, len));
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d:  with authModeMask = %d",
                              priv ? priv->instance : 0,  priv->connection_config.authModeMask));
    }
#endif

    memset(priv->connection_config.bssid.a, 0xFF, ETH_ALEN);
    if (len)
    {
        if (essid[len - 1] == 0)
        {
            len--;
        }

        memcpy(priv->connection_config.ssid.ssid, essid, len);
        priv->connection_config.ssid.length = len;
    }
    else
    {
        priv->connection_config.ssid.length = 0;
    }

    UF_RTNL_UNLOCK();
    err = sme_mgt_connect(priv, interfacePriv->InterfaceTag);
    UF_RTNL_LOCK();

    if (err)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwessid: Join failed, status %d\n",
                               priv ? priv->instance : 0,  err));
        func_exit();
        return convert_sme_error(err);
    }

    func_exit();
    return 0;
} /* unifi_siwessid() */

static int unifi_giwessid(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *essid)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_point *data = &wrqu->essid;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiMibEntry mibValue;
    int r = 0;
    CsrUint8 *encode_data;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwessid\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_giwessid);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwessid: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }
    if (!netif_device_present(dev))
        return -ENODEV;

    CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_CURRENT_SSID, 0);
    encode_data = mibData.data; /* allocated by CsrWifiMibEncodeGet, and we need to free this later */

    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(encode_data);
    if (r == 0)
    {
        r = validate_mibs(CSR_WIFI_SME_PSID_CURRENT_SSID, &mibData, 0);
        if(r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwessid: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
            if(-EIO == r)
            {
                CsrPmemFree(mibData.data);
            }
            return 0;
        }
        (void) CsrWifiMibDecode(mibData.data, &mibValue);
        data->length = mibValue.value.u.octetValue.dataLength;
        CsrPmemFree(mibData.data);
               if ( 0 == data->length ||  NULL == mibValue.value.u.octetValue.data )
        {

           CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwessid:PSID=null\n", priv ? priv->instance : 0));
        }
        else
        {
            /**FIXME :MB:OctetString: sizeof(essid)=4 always for glibc when called from the core wext*/
            strlcpy(essid, mibValue.value.u.octetValue.data, data->length + 1);
        }
        data->flags = 1;            /* active */

        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwessid: %.*s\n",
                              priv ? priv->instance : 0,
                              data->length, essid));
    }
    else if(encode_data != mibData.data)
    {
        CsrPmemFree(mibData.data);
    }
    func_exit();

    return 0;
} /* unifi_giwessid() */

static CsrBool is_rate_to_index(CsrUint32 rate, CsrUint8 *index)
{
    CsrUint8 i;
    CsrUint16 rates[] = {0x02, 0x04, 0x0B, 0x0c, 0x12, 0x16, 0x18, 0x24, 0x30, 0x48, 0x60, 0x6c};

    for (i = 0; i < sizeof(rates) / sizeof(rates[0]); i++)
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "rate:%x ,erp_rates[i]:%x", (rate / 500000), rates[i]));
        if ((rate / 500000) == rates[i])
        {
            *index = i + 1;
            return TRUE;
        }
    }
    return FALSE;
}

static int unifi_siwrate(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_param *args = &wrqu->bitrate;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 htCap[8];
    CsrWifiMibEntry mibValue;
    CsrUint8 *data;
    CsrUint8 index;
    CsrUint16 txRate;
    int err;

    func_enter();

    CHECK_INITED(priv, unifi_siwrate);
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwrate\n"
                          , priv ? priv->instance : 0));
    /* NOTE : As there is no proper APIs to set the transmit data
     * rate in SME working around in driver code to set the rate
     * This fixed rate is only applied to STA and AP for one sta connected
     * as we don't have the access to the set of rates of the STAs
     * which are associated to AP
     */

    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                       "unifi%d: unifi_siwrate value %d, fixed %d\n",
                       priv ? priv->instance : 0, args->value, args->fixed));
    if ((interfacePriv->interfaceMode != CSR_WIFI_ROUTER_CTRL_MODE_NONE))
    {
        if (args->value != -1)
        {
            if (is_rate_to_index(args->value, &index))
            {
                CsrMemSet(&interfacePriv->fixed_tx_rate, 0, sizeof(CsrWifiFixedTxRate));
                interfacePriv->fixed_tx_rate.type = (CSR_WIFI_WEXT_RATE_TYPE_BASIC);
                interfacePriv->fixed_tx_rate.txRate = (index | (0x40 << 8));
            }
            else if ((args->value >= 0) && (args->value <= 7))
            {
                /*
                 * Expecting the MCS index directly from user.
                 * We support MCS0-7, which is mandatory and hence need
                 * not check for the Rx MCS bit mask.
                 * In future we may need to check
                 */
                CsrMemSet(&interfacePriv->fixed_tx_rate, 0, sizeof(CsrWifiFixedTxRate));
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4, "mcs index:%d", args->value));
                interfacePriv->fixed_tx_rate.type = CSR_WIFI_WEXT_RATE_TYPE_MCS;
                CsrMemSet(htCap, 0, 8);
                txRate = 0;
                {
                    /*Extracting 40Mhz support and SGI from ht cap*/
                    CsrWifiMibEncodeGet(&mibData, CSR_WIFI_SME_PSID_HT_CAP_OF_PEER, 0);
                    data = mibData.data;                     /* allocated by CsrWifiMibEncodeGet, and we need to free this later */
                    UF_RTNL_UNLOCK();
                    err = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
                    UF_RTNL_LOCK();

                    CsrPmemFree(data);
                    if (!err)
                    {
                        err = validate_mibs(CSR_WIFI_SME_PSID_HT_CAP_OF_PEER, &mibData, 0);
                        if(err)
                        {
                            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwrate: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
                            if(-EIO == err)
                            {
                                CsrPmemFree(mibData.data);
                            }
                        }
                        else
                        {
                            (void) CsrWifiMibDecode(mibData.data, &mibValue);
                            CsrMemCpy(htCap, mibValue.value.u.octetValue.data, 8);
                            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4, "htcap:%d, htcap_ptr:%p", *htCap, htCap));
                            CsrPmemFree(mibData.data);
                        }
                    }
                    else if(data != mibData.data)
                    {
                        CsrPmemFree(mibData.data);
                    }
                }
                if (htCap[0] != 0)
                {
                    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "htcap:%d cap[0]:%d", *htCap, htCap[0]));

                    if (htCap[0] & CSR_WIFI_WEXT_HT_CAP_CHANNEL_WIDTH)     /*20/40mhz coex*/
                    {
                        txRate |= (0x1 << 8);
                        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "40MHZ_rate:%d", txRate));
                    }
                    if (htCap[0] & CSR_WIFI_WEXT_HT_CAP_SHORT_GI)
                    {
                        txRate |= (0x80);                           /*SHORT GI*/
                        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "SHORTGI_rate:%d", txRate));
                    }
                    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "rate:%d", txRate));
                    interfacePriv->fixed_tx_rate.txRate = (args->value | (0x80 << 8) | (txRate));
                }
            }
            else
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4, "rate check fail"));
                return -EINVAL;
            }
            if (interfacePriv->fixed_tx_rate.txRate)
            {
                mibData.dataLength = 0;
                mibData.data = NULL;
                /*Set tx data rate*/
                (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_HIP_PSID_UNIFI_FIX_TX_DATA_RATE, interfacePriv->fixed_tx_rate.txRate, 0);
                data = mibData.data;                 /* need to free this later */
                UF_RTNL_UNLOCK();
                err = sme_mgt_mib_set(priv, interfacePriv->InterfaceTag, &mibData);
                UF_RTNL_LOCK();

                CsrPmemFree(data);
                CSR_LOG_TEXT_DEBUG((
                                       CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,
                                       "unifi%d: unifi_siwrate data_rate_set <-- (r=%d status=%d)\n",
                                       priv ? priv->instance : 0,
                                       err, priv->sme_reply.reply_status));
                interfacePriv->fixed_tx_rate.fixedTxRate = args->fixed;
            }
        }
        else
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4, "rate check fail"));
            return -EINVAL;
        }

        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                           "unifi%d: unifi_siwrate rate %d, fixed %d\n",
                           priv ? priv->instance : 0, args->value, interfacePriv->fixed_tx_rate.fixedTxRate));
    }
    else
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwrate Not allowed in mode_less state\n"
                              , priv ? priv->instance : 0));
        return -EINVAL;
    }

    func_exit();
    return 0;
} /* unifi_siwrate() */

static int unifi_giwrate(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    CsrUint16 rates[] = {0x02, 0x04, 0x0B, 0x0c, 0x12, 0x16, 0x0E, 0x24, 0x30, 0x48, 0x60, 0x6c};
    CsrUint16 mcs_rates[4][8] = {{0x0d, 0x1a, 0x27, 0x34, 0x4E, 0x68, 0x75, 0x82}, {0x0E, 0x1c, 0x2b, 0x39, 0x56, 0x73, 0x82, 0x90},
                                 {0x1B, 0x36, 0x51, 0x6c, 0xA2, 0xD8, 0xF3, 0x10E}, {0x1E, 0x3c, 0x5a, 0x78, 0xb4, 0xf0, 0x10e, 0x12c}};
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_param *args = &wrqu->bitrate;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiMibEntry mibValue;
    CsrUint8 *data;
    int err;
    CsrUint16 value = 0;
    CsrUint8 index = 0;


    func_enter();

    CHECK_INITED(priv, unifi_giwrate);
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwrate\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_NONE) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi_giwrate: not permitted in Mode %d\n",
                            interfacePriv->interfaceMode));
        return -EPERM;
    }
    /* The value may not be the actual
     * tx rate, unless it is set by the WEXT command
     * But SME doesn't provide any API to
     * get the the rate like it was doing in 5.x.x release
     */
    args->value = 0;
    args->fixed = 0;

    if (interfacePriv->fixed_tx_rate.fixedTxRate == TRUE)
    {
        args->fixed = interfacePriv->fixed_tx_rate.fixedTxRate;
        value = interfacePriv->fixed_tx_rate.txRate;
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "index:%d set value:%x", index, interfacePriv->fixed_tx_rate.txRate));
    }
    else
    {
        /*Extracting current bit rate for unicast data frames from mib*/
        CsrWifiMibEncodeGet(&mibData, CSR_WIFI_HIP_PSID_UNIFI_TX_DATA_RATE, 0);
        data = mibData.data; /* allocated by CsrWifiMibEncodeGet, and we need to free this later */

        UF_RTNL_UNLOCK();
        err = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
        UF_RTNL_LOCK();

        CsrPmemFree(data);
        if (err)
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "mib get failed\n"));
            if(data != mibData.data)
            {
                CsrPmemFree(mibData.data);
            }
            return EIO;
        }
        err = validate_mibs(CSR_WIFI_HIP_PSID_UNIFI_TX_DATA_RATE, &mibData, 0);
        if(err)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwrate: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
            if(-EIO == err)
            {
                CsrPmemFree(mibData.data);
            }
            return err;
        }
        else
        {
            (void) CsrWifiMibDecode(mibData.data, &mibValue);
            value = (mibValue.value.u.intValue);
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "mibdecodeval:%d mibval:%d", value, mibValue.value.u.intValue));
            CsrPmemFree(mibData.data);
        }
    }
    index = value & 0xF;
    if (value & 0x8000)
    {
        if (value & 0x100)
        {
            if ((value >> 7) & 0x1)
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "sgi in 40mhz rate value:%d", value));
                args->value = mcs_rates[3][index] * 500000;
            }
            else
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "non sgi rate value:%d", value));
                args->value = mcs_rates[2][index] * 500000;
            }
        }
        else
        {
            if ((value >> 7) & 0x1)
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "sgi rate value:%d", value));
                args->value = mcs_rates[1][index] * 500000;
            }
            else
            {
                CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "non sgi rate value:%d", value));
                args->value = mcs_rates[0][index] * 500000;
            }
        }
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "index:%d Mcs rate:%d", index, args->value));
    }
    if (value & 0x4000)
    {
        args->value = rates[index - 1] * 500000;
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6, "index:%d  rate:%d", index, args->value));
    }
    args->fixed = 1;

    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG6,
                       "unifi%d: unifi_giwrate value : %d, fixed %d\n"
                       , priv ? priv->instance : 0, args->value, args->fixed));
    func_exit();
    return 0;
} /* unifi_giwrate() */

static int unifi_siwrts(struct net_device *dev, struct iw_request_info *info,
                        union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int val = wrqu->rts.value;
    int r = 0;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;
    CsrUint16 interfaceTag = 0xFFFF;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwrts\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_siwrts);

    if (wrqu->rts.disabled)
    {
        val = 2347;
    }

    if ((val < 0) || (val > 2347))
    {
        return -EINVAL;
    }

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_HIP_PSID_DOT11_RTS_THRESHOLD, val, 0);

    if (interfacePriv->interfaceMode != CSR_WIFI_ROUTER_CTRL_MODE_NONE)
    {
        interfaceTag = interfacePriv->InterfaceTag;
    }

    data = mibData.data;
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_set(priv, interfaceTag, &mibData);
    UF_RTNL_LOCK();
    CsrPmemFree(data);

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwrts: Set sme_mgt_mib_set failed.\n", priv ? priv->instance : 0));
        return r;
    }

    func_exit();
    return 0;
}

static int unifi_giwrts(struct net_device *dev, struct iw_request_info *info,
                        union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r;
    int rts_thresh;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;
    CsrUint16 interfaceTag = 0xFFFF;
    CsrWifiMibEntry mibValue;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwrts\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_giwrts);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi_giwrts: not permitted in Mode %d\n",
                            interfacePriv->interfaceMode));
        return -EPERM;
    }

    CsrWifiMibEncodeGet(&mibData, CSR_WIFI_HIP_PSID_DOT11_RTS_THRESHOLD, 0);

    if (interfacePriv->interfaceMode != CSR_WIFI_ROUTER_CTRL_MODE_NONE)
    {
        interfaceTag = interfacePriv->InterfaceTag;
    }

    data = mibData.data;
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_get(priv, interfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwrts: Get sme_mgt_mib_get failed.\n", priv ? priv->instance : 0));
        if(data != mibData.data)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }
    r = validate_mibs(CSR_WIFI_HIP_PSID_DOT11_RTS_THRESHOLD, &mibData, 0);
    if(r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwrts: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
        if(-EIO == r)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }
    (void) CsrWifiMibDecode(mibData.data, &mibValue);
    rts_thresh = mibValue.value.u.uintValue;

    CsrPmemFree(mibData.data);

    if (rts_thresh > 2347)
    {
        rts_thresh = 2347;
    }

    wrqu->rts.value = rts_thresh;
    wrqu->rts.disabled = (rts_thresh == 2347);
    wrqu->rts.fixed = 1;

    return 0;
}

static int unifi_siwfrag(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int val = wrqu->frag.value;
    int r = 0;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;
    CsrUint16 interfaceTag = 0xFFFF;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwfrag\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_siwfrag);

    if (wrqu->frag.disabled)
    {
        val = 2346;
    }

    if ((val < 256) || (val > 2347))
    {
        return -EINVAL;
    }

    if (interfacePriv->interfaceMode != CSR_WIFI_ROUTER_CTRL_MODE_NONE)
    {
        interfaceTag = interfacePriv->InterfaceTag;
    }

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_HIP_PSID_DOT11_FRAGMENTATION_THRESHOLD, val, 0);
    data = mibData.data;
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_set(priv, interfaceTag, &mibData);
    UF_RTNL_LOCK();
    CsrPmemFree(data);

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwfrag : Set sme_mgt_mib_set failed.\n", priv ? priv->instance : 0));
        return r;
    }

    return 0;
}

static int unifi_giwfrag(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int r;
    int frag_thresh;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data;
    CsrWifiMibEntry mibValue;
    CsrUint16 interfaceTag = 0xFFFF;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwfrag\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_giwfrag);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi_giwfrag: not permitted in Mode %d\n",
                            interfacePriv->interfaceMode));
        return -EPERM;
    }
    CsrWifiMibEncodeGet(&mibData, CSR_WIFI_HIP_PSID_DOT11_FRAGMENTATION_THRESHOLD, 0);

    if (interfacePriv->interfaceMode != CSR_WIFI_ROUTER_CTRL_MODE_NONE)
    {
        interfaceTag = interfacePriv->InterfaceTag;
    }

    data = mibData.data;
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_get(priv, interfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwfrag: Get sme_mgt_mib_get failed.\n", priv ? priv->instance : 0));
        if(data != mibData.data)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }
    r = validate_mibs(CSR_WIFI_HIP_PSID_DOT11_FRAGMENTATION_THRESHOLD, &mibData, 0);
    if(r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwfrag: MIB Error!!! validation failed\n", priv ? priv->instance : 0));
        if(-EIO == r)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }
    (void) CsrWifiMibDecode(mibData.data, &mibValue);
    frag_thresh = mibValue.value.u.uintValue;

    CsrPmemFree(mibData.data);
    /* Build the return structure */
    wrqu->frag.value = frag_thresh;
    wrqu->frag.disabled = (frag_thresh >= 2346);
    wrqu->frag.fixed = 1;
    return 0;
}

static int unifi_siwencode(struct net_device *dev, struct iw_request_info *info,
                           union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_point *erq = &wrqu->encoding;
    int index;
    int rc = 0;
    int privacy = -1;
    CsrWifiSmeKey sme_key;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwencode\n"
                          , priv ? priv->instance : 0));

    CHECK_INITED(priv, unifi_siwencode);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwencode: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    /*
     * Key index is encoded in the flags.
     * 0 - use current default,
     * 1-4 - if a key value is given set that key
     *       if not use that key
     */
    index = (erq->flags & IW_ENCODE_INDEX);  /* key number, 1-4 */
    if ((index < 0) || (index > 4))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwencode: Request to set an invalid key (index:%d)",
                               priv ? priv->instance : 0,  index));
        return -EINVAL;
    }

    /*
     * Basic checking: do we have a key to set ?
     * The IW_ENCODE_NOKEY flag is set when no key is present (only change flags),
     * but older versions rely on sending a key id 1-4.
     */
    if (erq->length > 0)
    {
        /* Check the size of the key */
        if ((erq->length > LARGE_KEY_SIZE) || (erq->length < SMALL_KEY_SIZE))
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwencode: Request to set an invalid key (length:%d)",
                                   priv ? priv->instance : 0,
                                   erq->length));
            return -EINVAL;
        }

        /* Check the index (none (i.e. 0) means use current) */
        if ((index < 1) || (index > 4))
        {
            /* If we do not have a previous key, use 1 as default */
            if (!priv->wep_tx_key_index)
            {
                priv->wep_tx_key_index = 1;
            }
            index = priv->wep_tx_key_index;
        }

        /* If we didn't have a key and a valid index is set, we want to remember it*/
        if (!priv->wep_tx_key_index)
        {
            priv->wep_tx_key_index = index;
        }

        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Tx key Index is %d\n",
                              priv ? priv->instance : 0,  priv->wep_tx_key_index));

        privacy = 1;

        /* Check if the key is not marked as invalid */
        if ((erq->flags & IW_ENCODE_NOKEY) == 0)
        {
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: New %s key (len=%d, index=%d)\n",
                                  priv ? priv->instance : 0,
                                  (priv->wep_tx_key_index == index) ? "tx" : "",
                                  erq->length, index));

            sme_key.wepTxKey = (priv->wep_tx_key_index == index);
            if (priv->wep_tx_key_index == index)
            {
                sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_PAIRWISE;
            }
            else
            {
                sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_GROUP;
            }
            /* Key index is zero based in SME but 1 based in wext */
            sme_key.keyIndex = (index - 1);
            sme_key.keyLength = erq->length;
            sme_key.authenticator = 0;
            memset(sme_key.address.a, 0xFF, ETH_ALEN);
            memcpy(sme_key.key, extra, erq->length);

            UF_RTNL_UNLOCK();
            rc = sme_mgt_key(priv, interfacePriv->InterfaceTag, &sme_key, CSR_WIFI_SME_LIST_ACTION_ADD);
            UF_RTNL_LOCK();

            if (rc)
            {
                CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                       CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwencode: Set key failed (%d)",
                                       priv ? priv->instance : 0,  rc));
                return convert_sme_error(rc);
            }

            /* Store the key to be reported by the SIOCGIWENCODE handler */
            priv->wep_keys[index - 1].len = erq->length;
            memcpy(priv->wep_keys[index - 1].key, extra, erq->length);
        }
    }
    else
    {
        /*
         * No additional key data, so it must be a request to change the
         * active key.
         */
        if (index != 0)
        {
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Tx key Index is %d\n",
                                  priv ? priv->instance : 0,  index - 1));

            /* Store the index to be reported by the SIOCGIWENCODE handler */
            priv->wep_tx_key_index = index;

            sme_key.wepTxKey = 1;
            sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_PAIRWISE;

            /* Key index is zero based in SME but 1 based in wext */
            sme_key.keyIndex = (index - 1);
            sme_key.keyLength = 0;
            sme_key.authenticator = 0;

            UF_RTNL_UNLOCK();
            rc = sme_mgt_key(priv, interfacePriv->InterfaceTag, &sme_key, CSR_WIFI_SME_LIST_ACTION_ADD);
            UF_RTNL_LOCK();

            if (rc)
            {
                CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                       CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwencode: Set key failed (%d)",
                                       priv ? priv->instance : 0,  rc));
                return convert_sme_error(rc);
            }

            /* Turn on encryption */
            privacy = 1;
        }
    }

    /* Read the flags */
    if (erq->flags & IW_ENCODE_DISABLED)
    {
        /* disable encryption */
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: disable WEP encryption\n"
                              , priv ? priv->instance : 0));
        privacy = 0;

        priv->wep_tx_key_index = 0;

        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_ENCODE_DISABLED: CSR_WIFI_SME_AUTH_MODE_80211_OPEN\n"
                              , priv ? priv->instance : 0));
        priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
    }

    if (erq->flags & IW_ENCODE_RESTRICTED)
    {
        /* Use shared key auth */
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_ENCODE_RESTRICTED: CSR_WIFI_SME_AUTH_MODE_80211_SHARED\n"
                              , priv ? priv->instance : 0));
        priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_SHARED;

        /* Turn on encryption */
        privacy = 1;
    }
    if (erq->flags & IW_ENCODE_OPEN)
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_ENCODE_OPEN: CSR_WIFI_SME_AUTH_MODE_80211_OPEN\n"
                              , priv ? priv->instance : 0));
        priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
    }

    /* Commit the changes to flags if needed */
    if (privacy != -1)
    {
        priv->connection_config.privacyMode = privacy ? CSR_WIFI_SME_80211_PRIVACY_MODE_ENABLED : CSR_WIFI_SME_80211_PRIVACY_MODE_DISABLED;
        priv->connection_config.encryptionModeMask = privacy ? (CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_WEP40 |
                                                                CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_WEP104 |
                                                                CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP40 |
                                                                CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP104) :
                                                     CSR_WIFI_SME_ENCRYPTION_CIPHER_NONE;
    }

    func_exit_r(rc);
    return convert_sme_error(rc);
} /* unifi_siwencode() */

static int unifi_giwencode(struct net_device *dev, struct iw_request_info *info,
                           union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_point *erq = &wrqu->encoding;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwencode\n"
                          , priv ? priv->instance : 0));

    CHECK_INITED(priv, unifi_giwencode);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwencode: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    if (priv->connection_config.authModeMask == CSR_WIFI_SME_AUTH_MODE_80211_SHARED)
    {
        erq->flags = IW_ENCODE_RESTRICTED;
    }
    else
    {
        if (priv->connection_config.privacyMode == CSR_WIFI_SME_80211_PRIVACY_MODE_DISABLED)
        {
            erq->flags = IW_ENCODE_DISABLED;
        }
        else
        {
            erq->flags = IW_ENCODE_OPEN;
        }
    }

    erq->length = 0;

    if (erq->flags != IW_ENCODE_DISABLED)
    {
        int index = priv->wep_tx_key_index;

        if ((index > 0) && (index <= NUM_WEPKEYS))
        {
            erq->flags |= (index & IW_ENCODE_INDEX);
            erq->length = priv->wep_keys[index - 1].len;
            memcpy(extra, priv->wep_keys[index - 1].key, erq->length);
        }
        else
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwencode: Surprise, do not have a valid key index (%d)\n",
                               priv ? priv->instance : 0,
                               index));
        }
    }

    return 0;
} /* unifi_giwencode() */

static int unifi_siwpower(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    struct iw_param *args = &wrqu->power;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int listen_interval, wake_for_dtim;
    int r = 0;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiSmePowerSaveLevel powerSaveLevel;
    CsrUint8 *data;

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwpower\n"
                          , priv ? priv->instance : 0));

    CHECK_INITED(priv, unifi_siwpower);

    listen_interval = -1;
    wake_for_dtim = -1;
    if (args->disabled)
    {
        powerSaveLevel = CSR_WIFI_SME_POWER_SAVE_LEVEL_NONE;
    }
    else
    {
        powerSaveLevel = CSR_WIFI_SME_POWER_SAVE_LEVEL_AUTO;

        switch (args->flags & IW_POWER_TYPE)
        {
            case 0:
                /* not specified */
                break;
            case IW_POWER_PERIOD:
                listen_interval = args->value / 1000;
                break;
            default:
                return -EINVAL;
        }

        switch (args->flags & IW_POWER_MODE)
        {
            case 0:
                /* not specified */
                break;
            case IW_POWER_UNICAST_R:
                /* not interested in broadcast packets */
                wake_for_dtim = 0;
                break;
            case IW_POWER_ALL_R:
                /* yes, we are interested in broadcast packets */
                wake_for_dtim = 1;
                break;
            default:
                return -EINVAL;
        }
    }

    (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_POWER_SAVE_LEVEL, powerSaveLevel, 0);

    if (listen_interval > 0)
    {
        (void) CsrWifiMibEncodeUint(&mibData, CSR_WIFI_SME_PSID_POWER_LISTEN_INTERVAL_TU, (CsrUint32) listen_interval, 0);
        CSR_LOG_TEXT_DEBUG((
                               CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: unifi_siwpower: new Listen Interval = %d.\n",
                               priv ? priv->instance : 0,
                               listen_interval));
    }

    if (wake_for_dtim >= 0)
    {
        (void) CsrWifiMibEncodeBool(&mibData, CSR_WIFI_SME_PSID_POWER_RX_DTIMS, (CsrBool) wake_for_dtim, 0);
    }
    data = mibData.data; /* need to free this later */

    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_set(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwpower: Set sme_mgt_mib_set failed.\n", priv ? priv->instance : 0));
        return r;
    }
    msleep(2000);
    return 0;
} /* unifi_siwpower() */

static int unifi_giwpower(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    struct iw_param *args = &wrqu->power;
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrWifiMibValue *mibValues;
    CsrWifiSmePowerSaveLevel powerSaveLevel;
    CsrUint16 listenIntervalTu;
    CsrBool rxDtims;
    static const CsrWifiMibGetEntry getValues[] =
    {
        {CSR_WIFI_SME_PSID_POWER_SAVE_LEVEL,         {0, 0}},
        {CSR_WIFI_SME_PSID_POWER_LISTEN_INTERVAL_TU, {0, 0}, },
        {CSR_WIFI_SME_PSID_POWER_RX_DTIMS,           {0, 0}, },
    };

    int r;
    CsrUint8 *data, i;

    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2,
                       "unifi%d: unifi_giwpower\n", priv->instance));

    CHECK_INITED(priv, unifi_giwpower);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: unifi_giwpower: not permitted in Mode %d\n",
                               priv->instance, interfacePriv->interfaceMode));
        return -EPERM;
    }

    CsrWifiMibEncodeGetList(&mibData,
                            sizeof(getValues) / sizeof(CsrWifiMibGetEntry),
                            getValues);
    data = mibData.data; /* allocated by CsrWifiMibEncodeGetList, and we need to free this later */

    args->flags = 0;
    UF_RTNL_UNLOCK();
    r = sme_mgt_mib_get(priv, interfacePriv->InterfaceTag, &mibData);
    UF_RTNL_LOCK();

    CsrPmemFree(data);

    if ((NULL == mibData.data) || (0 == mibData.dataLength))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: unifi_giwpower: Mib Error!!! No mib data.\n", priv->instance));
        return -EIO;
    }
    else if(r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: unifi_giwpower: get sme_mgt_mib_get failed.\n", priv->instance));
        if(data != mibData.data)
        {
            CsrPmemFree(mibData.data);
        }
        return r;
    }

    mibValues = CsrWifiMibDecodeGetList(&mibData,
                                        sizeof(getValues) / sizeof(CsrWifiMibGetEntry),
                                        getValues);

    CsrPmemFree(mibData.data);

    for (i = 0; i < (sizeof(getValues) / sizeof(CsrWifiMibGetEntry)); i++)
    {
        if (mibValues[i].type == CSR_WIFI_MIB_TYPE_NONE)
        {
            CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                                "unifi%d: unifi_giwpower: Could not decode MIB key number %d.\n",
                                priv->instance, i));
            CsrPmemFree(mibValues);
            return -EPERM;
        }
    }

    powerSaveLevel = (CsrWifiSmePowerSaveLevel) mibValues[0].u.uintValue;
    listenIntervalTu = (CsrUint16) mibValues[1].u.uintValue;
    rxDtims = mibValues[2].u.boolValue;

    CsrPmemFree(mibValues);

    CSR_LOG_TEXT_DEBUG((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG4,
                        "unifi%d: unifi_giwpower: mode=%d\n", priv->instance, powerSaveLevel));

    args->disabled = (powerSaveLevel == CSR_WIFI_SME_POWER_SAVE_LEVEL_NONE);
    if (args->disabled)
    {
        args->flags = 0;
        return 0;
    }

    args->value = listenIntervalTu * 1000;
    args->flags |= IW_POWER_PERIOD;

    if (rxDtims)
    {
        args->flags |= IW_POWER_ALL_R;
    }
    else
    {
        args->flags |= IW_POWER_UNICAST_R;
    }

    return 0;
} /* unifi_giwpower() */

/*
 * ---------------------------------------------------------------------------
 *  unifi_siwcommit - handler for SIOCSIWCOMMIT
 *
 *      Apply all the parameters that have been set.
 *      In practice this means:
 *       - do a scan
 *       - join a network or start an AdHoc
 *       - authenticate and associate.
 *
 *  Arguments:
 *      None.
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
static int unifi_siwcommit(struct net_device *dev, struct iw_request_info *info,
                           union iwreq_data *wrqu, char *extra)
{
    return 0;
} /* unifi_siwcommit() */

static int unifi_siwmlme(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_mlme *mlme = (struct iw_mlme *) extra;
    func_enter();

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwmlme\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, unifi_siwmlme);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwmlme: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    switch (mlme->cmd)
    {
        case IW_MLME_DEAUTH:
        case IW_MLME_DISASSOC:

            UF_RTNL_UNLOCK();
            /* Set to default values */
            priv->connection_config.privacyMode = CSR_WIFI_SME_80211_PRIVACY_MODE_DISABLED;
            priv->connection_config.encryptionModeMask = CSR_WIFI_SME_ENCRYPTION_CIPHER_NONE;
            priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
#ifdef CSR_WIFI_80211_W_ENABLE
            priv->connection_config.mfpMode = CSR_WIFI_SME_MFP_OPTIONAL;
#endif
            sme_mgt_disconnect(priv, interfacePriv->InterfaceTag);
            UF_RTNL_LOCK();

            break;
        default:
            func_exit_r(-EOPNOTSUPP);
            return -EOPNOTSUPP;
    }

    func_exit();
    return 0;
} /* unifi_siwmlme() */

static int sme_set_mibs_for_wps_config(struct net_device *dev, struct iw_request_info *info,
                                                 union iwreq_data *wrqu, char *extra)
{
    /* Encode the WPS config methods here */
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    CsrWifiDataBlock mibData = {0, NULL};
    CsrUint8 *data = NULL;
    int r = 0;
    int flag = 0;
    CsrUint8 dumUuid[16] = {0};
    CsrUint8 dumPrimDev[8] = {0};
    CsrUint8 dumOsVer[4] = {0};

    memset(&priv->wpsConfigInfo, 0, sizeof(priv->wpsConfigInfo));
    memcpy(&priv->wpsConfigInfo, extra, sizeof(priv->wpsConfigInfo));

    if (priv->wpsConfigInfo.config_methods != 0)
    {
        (void) CsrWifiMibEncodeUint(&(mibData),
                                    CSR_WIFI_SME_PSID_WPS_CONFIG_METHODS,
                                    priv->wpsConfigInfo.config_methods,
                                    0);
        flag = 1;
    }

    if (CsrStrLen(priv->wpsConfigInfo.device_name))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_VENDOR_DEVICE_NAME,
                                     CsrStrLen(priv->wpsConfigInfo.device_name) + 1,
                                     (const CsrUint8 *) priv->wpsConfigInfo.device_name, 0);
        flag = 1;
    }

    if (CsrStrLen(priv->wpsConfigInfo.model_name))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_VENDOR_MODEL_NAME,
                                     CsrStrLen(priv->wpsConfigInfo.model_name) + 1,
                                     (const CsrUint8 *) priv->wpsConfigInfo.model_name, 0);
        flag = 1;
    }
    if (CsrStrLen(priv->wpsConfigInfo.model_number))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_VENDOR_MODEL_NUMBER,
                                     CsrStrLen(priv->wpsConfigInfo.model_number) + 1,
                                     (const CsrUint8 *) priv->wpsConfigInfo.model_number,
                                     0);
        flag = 1;
    }
    if (memcmp(&priv->wpsConfigInfo.uuid, &dumUuid, 16))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_WPS_UUID,
                                     sizeof(priv->wpsConfigInfo.uuid),
                                     (const CsrUint8 *) priv->wpsConfigInfo.uuid,
                                     0);
        flag = 1;
    }

    if (CsrStrLen(priv->wpsConfigInfo.serial_number))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_VENDOR_SERIAL_NUMBER,
                                     CsrStrLen(priv->wpsConfigInfo.serial_number) + 1,
                                     (const CsrUint8 *) priv->wpsConfigInfo.serial_number,
                                     0);
        flag = 1;
    }

    if (priv->wpsConfigInfo.wps_rf_band != 0)
    {
        (void) CsrWifiMibEncodeUint(&(mibData),
                                    CSR_WIFI_SME_PSID_WPS_RFBANDS,
                                    priv->wpsConfigInfo.wps_rf_band,
                                    0);
        flag = 1;
    }

    if (memcmp(&priv->wpsConfigInfo.os_version, &dumOsVer, 4))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_WPS_OSVERSION,
                                     sizeof(priv->wpsConfigInfo.os_version),
                                     (const CsrUint8 *) priv->wpsConfigInfo.os_version,
                                     0);
        flag = 1;
    }

    if (memcmp(&priv->wpsConfigInfo.primary_device_type, &dumPrimDev, 8))
    {
        (void) CsrWifiMibEncodeOctet(&(mibData),
                                     CSR_WIFI_SME_PSID_WPS_PRIM_DEVICE_TYPE,
                                     8,
                                     priv->wpsConfigInfo.primary_device_type,
                                     0);
        flag = 1;
    }

    data = mibData.data; /* need to free this later */

    if (flag)
    {
        r = sme_mgt_mib_set(priv, 0xFFFF, &mibData);
    }

    CsrPmemFree(data);

    return r;
}

/*
 * ---------------------------------------------------------------------------
 *  unifi_siwgenie
 *  unifi_giwgenie
 *
 *      WPA : Generic IEEE 802.11 information element (e.g., for WPA/RSN/WMM).
 *      Handlers for SIOCSIWGENIE, SIOCGIWGENIE - set/get generic IE
 *
 *      The host program (e.g. wpa_supplicant) uses this call to set the
 *      additional IEs to accompany the next (Associate?) request.
 *
 *      Also used by CSR patched wpa_supplicant to pass in additional IEs
 *      for the probe requests for example for WPS. Use of the IE in the
 *      scan rather than another frame is indicated by the flags been set
 *      to 0x5343, This value is only set by CSR patched wpa supplicant.
 *
 *  Arguments:
 *      None.
 *
 *  Returns:
 *      None.
 *  Notes:
 *      From wireless.h:
 *        This ioctl uses struct iw_point and data buffer that includes IE id
 *        and len fields. More than one IE may be included in the
 *        request. Setting the generic IE to empty buffer (len=0) removes the
 *        generic IE from the driver.
 * ---------------------------------------------------------------------------
 */
static int unifi_siwgenie(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int len;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwgenie\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwgenie: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }

    /* Check for CSR special case of signal been used to set the IE for scans.
     * Magic value of flags should be unique enough to avoid any clash in future
     */
    if (0x5343 == wrqu->data.flags)
    {
        if (priv->scanInformationElements)
        {
            kfree(priv->scanInformationElements);
        }
        priv->scanInformationElementsLength = 0;
        priv->scanInformationElements = NULL;

        len = wrqu->data.length;
        if (len == 0)
        {
            func_exit();
            return 0;
        }

        priv->scanInformationElements = kmalloc(len, GFP_KERNEL);
        if (priv->scanInformationElements == NULL)
        {
            func_exit();
            return -ENOMEM;
        }

        priv->scanInformationElementsLength = len;
        memcpy(priv->scanInformationElements, extra, len);
    }
    else if (0x5345 == wrqu->data.flags)
    {
        return sme_set_mibs_for_wps_config(dev, info, wrqu, extra);
    }
    else
    {
        if (priv->connection_config.mlmeAssociateReqInformationElements)
        {
            kfree(priv->connection_config.mlmeAssociateReqInformationElements);
        }
        priv->connection_config.mlmeAssociateReqInformationElementsLength = 0;
        priv->connection_config.mlmeAssociateReqInformationElements = NULL;

        len = wrqu->data.length;
        if (len == 0)
        {
            func_exit();
            return 0;
        }

        priv->connection_config.mlmeAssociateReqInformationElements = kmalloc(len, GFP_KERNEL);
        if (priv->connection_config.mlmeAssociateReqInformationElements == NULL)
        {
            func_exit();
            return -ENOMEM;
        }

        priv->connection_config.mlmeAssociateReqInformationElementsLength = len;
        memcpy(priv->connection_config.mlmeAssociateReqInformationElements, extra, len);
    }

    func_exit();
    return 0;
} /* unifi_siwgenie() */

static int unifi_giwgenie(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    int len;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_giwgenie\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_giwgenie: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    len = priv->connection_config.mlmeAssociateReqInformationElementsLength;

    if (len == 0)
    {
        wrqu->data.length = 0;
        return 0;
    }

    if (wrqu->data.length < len)
    {
        return -E2BIG;
    }

    wrqu->data.length = len;
    memcpy(extra, priv->connection_config.mlmeAssociateReqInformationElements, len);

    func_exit();
    return 0;
} /* unifi_giwgenie() */

/*
 * ---------------------------------------------------------------------------
 *  unifi_siwauth
 *  unifi_giwauth
 *
 *      Handlers for SIOCSIWAUTH, SIOCGIWAUTH
 *      Set/get various authentication parameters.
 *
 *  Arguments:
 *
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
static int _unifi_siwauth(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    CsrWifiSmeAuthModeMask new_auth;

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: unifi_siwauth\n"
                          , priv ? priv->instance : 0));

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwauth: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    /*
     * This ioctl is safe to call even when UniFi is powered off.
     * wpa_supplicant calls it to test whether we support WPA.
     */

    switch (wrqu->param.flags & IW_AUTH_INDEX)
    {
        case IW_AUTH_WPA_ENABLED:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_WPA_ENABLED: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));

            if (wrqu->param.value == 0)
            {
                CSR_LOG_TEXT_DEBUG((
                                       CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG5,  "unifi%d: IW_AUTH_WPA_ENABLED: CSR_WIFI_SME_AUTH_MODE_80211_OPEN\n"
                                       , priv ? priv->instance : 0));
                priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
            }
            break;

        case IW_AUTH_PRIVACY_INVOKED:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_PRIVACY_INVOKED: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));

            priv->connection_config.privacyMode = wrqu->param.value ? CSR_WIFI_SME_80211_PRIVACY_MODE_ENABLED : CSR_WIFI_SME_80211_PRIVACY_MODE_DISABLED;
            if (wrqu->param.value == CSR_WIFI_SME_80211_PRIVACY_MODE_DISABLED)
            {
                priv->connection_config.encryptionModeMask = CSR_WIFI_SME_ENCRYPTION_CIPHER_NONE;
            }
            break;

        case IW_AUTH_80211_AUTH_ALG:
            /*
               IW_AUTH_ALG_OPEN_SYSTEM      0x00000001
               IW_AUTH_ALG_SHARED_KEY       0x00000002
               IW_AUTH_ALG_LEAP             0x00000004
               */
            new_auth = 0;
            if (wrqu->param.value & IW_AUTH_ALG_OPEN_SYSTEM)
            {
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_80211_AUTH_ALG: %d (IW_AUTH_ALG_OPEN_SYSTEM)\n",
                                      priv ? priv->instance : 0,  wrqu->param.value));
                new_auth |= CSR_WIFI_SME_AUTH_MODE_80211_OPEN;
            }
            if (wrqu->param.value & IW_AUTH_ALG_SHARED_KEY)
            {
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_80211_AUTH_ALG: %d (IW_AUTH_ALG_SHARED_KEY)\n",
                                      priv ? priv->instance : 0,  wrqu->param.value));
                new_auth |= CSR_WIFI_SME_AUTH_MODE_80211_SHARED;
            }
            if (wrqu->param.value & IW_AUTH_ALG_LEAP)
            {
                /* Initial exchanges using open-system to set EAP */
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_80211_AUTH_ALG: %d (IW_AUTH_ALG_LEAP)\n",
                                      priv ? priv->instance : 0,  wrqu->param.value));
                new_auth |= CSR_WIFI_SME_AUTH_MODE_8021X_OTHER1X;
            }
            if (new_auth == 0)
            {
                CSR_LOG_TEXT_INFO((
                                      CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_80211_AUTH_ALG: invalid value %d\n",
                                      priv ? priv->instance : 0,
                                      wrqu->param.value));
                return -EINVAL;
            }
            else
            {
                priv->connection_config.authModeMask = new_auth;
            }
            break;

        case IW_AUTH_WPA_VERSION:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_WPA_VERSION: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            priv->ignore_bssid_join = TRUE;
            /*
               IW_AUTH_WPA_VERSION_DISABLED 0x00000001
               IW_AUTH_WPA_VERSION_WPA      0x00000002
               IW_AUTH_WPA_VERSION_WPA2     0x00000004
               */

            if (!(wrqu->param.value & IW_AUTH_WPA_VERSION_DISABLED))
            {
                priv->connection_config.authModeMask = CSR_WIFI_SME_AUTH_MODE_80211_OPEN;

                if (wrqu->param.value & IW_AUTH_WPA_VERSION_WPA)
                {
                    CSR_LOG_TEXT_DEBUG((
                                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: IW_AUTH_WPA_VERSION: WPA, WPA-PSK\n"
                                           , priv ? priv->instance : 0));
                    priv->connection_config.authModeMask |= (CSR_WIFI_SME_AUTH_MODE_8021X_WPA | CSR_WIFI_SME_AUTH_MODE_8021X_WPAPSK);
                }
                if (wrqu->param.value & IW_AUTH_WPA_VERSION_WPA2)
                {
                    CSR_LOG_TEXT_DEBUG((
                                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG4,  "unifi%d: IW_AUTH_WPA_VERSION: WPA2, WPA2-PSK\n"
                                           , priv ? priv->instance : 0));
                    priv->connection_config.authModeMask |= (CSR_WIFI_SME_AUTH_MODE_8021X_WPA2 | CSR_WIFI_SME_AUTH_MODE_8021X_WPA2PSK);
                }
            }
            break;

        case IW_AUTH_CIPHER_PAIRWISE:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_CIPHER_PAIRWISE: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            /*
             * one of:
             IW_AUTH_CIPHER_NONE    0x00000001
             IW_AUTH_CIPHER_WEP40    0x00000002
             IW_AUTH_CIPHER_TKIP    0x00000004
             IW_AUTH_CIPHER_CCMP    0x00000008
             IW_AUTH_CIPHER_WEP104    0x00000010
             */

            priv->connection_config.encryptionModeMask = CSR_WIFI_SME_ENCRYPTION_CIPHER_NONE;

            if (wrqu->param.value & IW_AUTH_CIPHER_WEP40)
            {
                priv->connection_config.encryptionModeMask |=
                    CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_WEP40 | CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP40;
            }
            if (wrqu->param.value & IW_AUTH_CIPHER_WEP104)
            {
                priv->connection_config.encryptionModeMask |=
                    CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_WEP104 | CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP104;
            }
            if (wrqu->param.value & IW_AUTH_CIPHER_TKIP)
            {
                priv->connection_config.encryptionModeMask |=
                    CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_TKIP | CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_TKIP;
            }
            if (wrqu->param.value & IW_AUTH_CIPHER_CCMP)
            {
                priv->connection_config.encryptionModeMask |=
                    CSR_WIFI_SME_ENCRYPTION_CIPHER_PAIRWISE_CCMP | CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_CCMP;
            }

            break;

        case IW_AUTH_CIPHER_GROUP:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_CIPHER_GROUP: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            /*
             * Use the WPA version and the group cipher suite to set the permitted
             * group key in the MIB. f/w uses this value to validate WPA and RSN IEs
             * in the probe responses from the desired BSS(ID)
             */

            priv->connection_config.encryptionModeMask &= ~(CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP40 |
                                                            CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP104 |
                                                            CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_TKIP |
                                                            CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_CCMP);
            if (wrqu->param.value & IW_AUTH_CIPHER_WEP40)
            {
                priv->connection_config.encryptionModeMask |= CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP40;
            }
            if (wrqu->param.value & IW_AUTH_CIPHER_WEP104)
            {
                priv->connection_config.encryptionModeMask |= CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_WEP104;
            }
            if (wrqu->param.value & IW_AUTH_CIPHER_TKIP)
            {
                priv->connection_config.encryptionModeMask |= CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_TKIP;
            }
            if (wrqu->param.value & IW_AUTH_CIPHER_CCMP)
            {
                priv->connection_config.encryptionModeMask |= CSR_WIFI_SME_ENCRYPTION_CIPHER_GROUP_CCMP;
            }

            break;

        case IW_AUTH_KEY_MGMT:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_KEY_MGMT: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            /*
               IW_AUTH_KEY_MGMT_802_1X 1
               IW_AUTH_KEY_MGMT_PSK    2
               */
            if (priv->connection_config.authModeMask & (CSR_WIFI_SME_AUTH_MODE_8021X_WPA | CSR_WIFI_SME_AUTH_MODE_8021X_WPAPSK))
            {
                /* Check for explicitly set mode. */
                if (wrqu->param.value == IW_AUTH_KEY_MGMT_802_1X)
                {
                    priv->connection_config.authModeMask &= ~CSR_WIFI_SME_AUTH_MODE_8021X_WPAPSK;
                }
                if (wrqu->param.value == IW_AUTH_KEY_MGMT_PSK)
                {
                    priv->connection_config.authModeMask &= ~CSR_WIFI_SME_AUTH_MODE_8021X_WPA;
                }
                CSR_LOG_TEXT_DEBUG((
                                       CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG5,  "unifi%d: IW_AUTH_KEY_MGMT: WPA: %d\n",
                                       priv ? priv->instance : 0,
                                       priv->connection_config.authModeMask));
            }
            if (priv->connection_config.authModeMask & (CSR_WIFI_SME_AUTH_MODE_8021X_WPA2 | CSR_WIFI_SME_AUTH_MODE_8021X_WPA2PSK))
            {
                /* Check for explicitly set mode. */
                if (wrqu->param.value == IW_AUTH_KEY_MGMT_802_1X)
                {
                    priv->connection_config.authModeMask &= ~CSR_WIFI_SME_AUTH_MODE_8021X_WPA2PSK;
                }
                if (wrqu->param.value == IW_AUTH_KEY_MGMT_PSK)
                {
                    priv->connection_config.authModeMask &= ~CSR_WIFI_SME_AUTH_MODE_8021X_WPA2;
                }
                CSR_LOG_TEXT_DEBUG((
                                       CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG5,  "unifi%d: IW_AUTH_KEY_MGMT: WPA2: %d\n",
                                       priv ? priv->instance : 0,
                                       priv->connection_config.authModeMask));
            }

            break;
        case IW_AUTH_TKIP_COUNTERMEASURES:
            /*
             * Set to true at the start of the 60 second backup-off period
             * following 2 MichaelMIC failures within 60s.
             */
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_TKIP_COUNTERMEASURES: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            break;

        case IW_AUTH_DROP_UNENCRYPTED:
            /*
             * Set to true on init.
             * Set to false just before associate if encryption will not be
             * required.
             *
             * Note this is not the same as the 802.1X controlled port
             */
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_DROP_UNENCRYPTED: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            break;

        case IW_AUTH_RX_UNENCRYPTED_EAPOL:
            /*
             * This is set by wpa_supplicant to allow unencrypted EAPOL messages
             * even if pairwise keys are set when not using WPA. IEEE 802.1X
             * specifies that these frames are not encrypted, but WPA encrypts
             * them when pairwise keys are in use.
             * I think the UniFi f/w handles this decision for us.
             */
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_RX_UNENCRYPTED_EAPOL: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            break;

        case IW_AUTH_ROAMING_CONTROL:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_ROAMING_CONTROL: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            break;

#ifdef CSR_WIFI_80211_W_ENABLE
            /* Cant use wireless extension version here as it hasnt changed for MFP */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 30)
        /* Available only for recent versions of wireless.h */
        case IW_AUTH_MFP:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: IW_AUTH_MFP: %d\n",
                                  priv ? priv->instance : 0,  wrqu->param.value));
            switch (wrqu->param.value)
            {
                case IW_AUTH_MFP_DISABLED:
                    priv->connection_config.mfpMode = CSR_WIFI_SME_MFP_DISABLED;
                    break;
                case IW_AUTH_MFP_REQUIRED:
                    priv->connection_config.mfpMode = CSR_WIFI_SME_MFP_REQUIRED;
                    break;
                case IW_AUTH_MFP_OPTIONAL:
                    priv->connection_config.mfpMode = CSR_WIFI_SME_MFP_OPTIONAL;
                    break;
                default:
                    CSR_LOG_TEXT_INFO((
                                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Unrecognised value\n",
                                          priv ? priv->instance : 0));
                    break;
            }
            break;
#endif
#endif
        default:
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Unsupported auth param %d to 0x%X\n",
                                  priv ? priv->instance : 0,
                                  wrqu->param.flags & IW_AUTH_INDEX,
                                  wrqu->param.value));
            return -EOPNOTSUPP;
    }

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,  "unifi%d: authModeMask = %d",
                          priv ? priv->instance : 0,  priv->connection_config.authModeMask));
    func_exit();

    return 0;
} /* _unifi_siwauth() */

static int unifi_siwauth(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    int err = 0;

    UF_RTNL_UNLOCK();
    err = _unifi_siwauth(dev, info, wrqu, extra);
    UF_RTNL_LOCK();

    return err;
} /* unifi_siwauth() */

static int unifi_giwauth(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi : unifi_giwauth\n"));
    return -EOPNOTSUPP;
} /* unifi_giwauth() */

/*
 * ---------------------------------------------------------------------------
 *  unifi_siwencodeext
 *  unifi_giwencodeext
 *
 *      Handlers for SIOCSIWENCODEEXT, SIOCGIWENCODEEXT - set/get
 *      encoding token & mode
 *
 *  Arguments:
 *      None.
 *
 *  Returns:
 *      None.
 *
 *  Notes:
 *      For WPA/WPA2 we don't take note of the IW_ENCODE_EXT_SET_TX_KEY flag.
 *      This flag means "use this key to encode transmissions"; we just
 *      assume only one key will be set and that is the one to use.
 * ---------------------------------------------------------------------------
 */
static int _unifi_siwencodeext(struct net_device *dev, struct iw_request_info *info,
                               union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_encode_ext *ext = (struct iw_encode_ext *) extra;
    int r = 0;
    unsigned char *keydata;
    unsigned char tkip_key[32];
    int keyid;
    unsigned char *a = (unsigned char *) ext->addr.sa_data;
    CsrWifiSmeKey sme_key;
    CsrWifiSmeKeyType key_type;
    unsigned char err = 0;

    func_enter();

    CHECK_INITED(priv, _unifi_siwencodeext);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwencodeext: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: siwencodeext: flags=0x%X, alg=%d, ext_flags=0x%X, len=%d, index=%d,\n",
                          priv ? priv->instance : 0,
                          wrqu->encoding.flags, ext->alg, ext->ext_flags,
                          ext->key_len, (wrqu->encoding.flags & IW_ENCODE_INDEX)));
    CSR_LOG_TEXT_DEBUG((
                           CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG3,  "unifi%d:               addr=%02X:%02X:%02X:%02X:%02X:%02X\n",
                           priv ? priv->instance : 0,
                           a[0], a[1], a[2], a[3], a[4], a[5]));

    if ((ext->key_len == 0) && (ext->ext_flags & IW_ENCODE_EXT_SET_TX_KEY))
    {
        /* This means use a different key (given by key_idx) for Tx. */
        /* NYI */
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: unifi_siwencodeext: NYI should change tx key id here!!\n"
                              , priv ? priv->instance : 0));
        return -ENOTSUPP;
    }

    memset(&sme_key, 0, sizeof(sme_key));

    keydata = (unsigned char *) (ext + 1);
    keyid = (wrqu->encoding.flags & IW_ENCODE_INDEX);

    /*
     * Check for request to delete keys for an address.
     */
    /* Pick out request for no privacy. */
    if (ext->alg == IW_ENCODE_ALG_NONE)
    {
        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Deleting %s key %d\n",
                              priv ? priv->instance : 0,
                              (ext->ext_flags & IW_ENCODE_EXT_GROUP_KEY) ? "GROUP" : "PAIRWISE",
                              keyid));

        if (ext->ext_flags & IW_ENCODE_EXT_GROUP_KEY)
        {
            sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_GROUP;
        }
        else
        {
            sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_PAIRWISE;
        }
        sme_key.keyIndex = (keyid - 1);
        sme_key.keyLength = 0;
        sme_key.authenticator = 0;
        memcpy(sme_key.address.a, a, ETH_ALEN);
        r = sme_mgt_key(priv, interfacePriv->InterfaceTag, &sme_key, CSR_WIFI_SME_LIST_ACTION_REMOVE);

        if (r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: Delete key request was rejected with result %d\n",
                                   priv ? priv->instance : 0,  r));
            return convert_sme_error(r);
        }

        return 0;
    }

    /*
     * Request is to set a key, not delete
     */

    /* Pick out WEP and use set_wep_key(). */
    if (ext->alg == IW_ENCODE_ALG_WEP)
    {
        /* WEP-40, WEP-104 */

        /* Check for valid key length */
        if (!((ext->key_len == 5) || (ext->key_len == 13)))
        {
            CSR_LOG_TEXT_INFO((
                                  CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Invalid length for WEP key: %d\n",
                                  priv ? priv->instance : 0,  ext->key_len));
            ext->key_len = 5;
            err = 1;
        }

        CSR_LOG_TEXT_INFO((
                              CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: Setting WEP key %d tx:%d\n",
                              priv ? priv->instance : 0,
                              keyid, ext->ext_flags & IW_ENCODE_EXT_SET_TX_KEY));

        if (ext->ext_flags & IW_ENCODE_EXT_SET_TX_KEY)
        {
            sme_key.wepTxKey = TRUE;
            sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_PAIRWISE;
        }
        else
        {
            sme_key.wepTxKey = FALSE;
            sme_key.keyType = CSR_WIFI_SME_KEY_TYPE_GROUP;
        }
        sme_key.keyIndex = (keyid - 1);
        sme_key.keyLength = ext->key_len;
        sme_key.authenticator = 0;
        memset(sme_key.address.a, 0xFF, ETH_ALEN);
        memcpy(sme_key.key, keydata, ext->key_len);

        UF_RTNL_UNLOCK();
        r = sme_mgt_key(priv, interfacePriv->InterfaceTag, &sme_key, CSR_WIFI_SME_LIST_ACTION_ADD);
        UF_RTNL_LOCK();

        if (err)
        {
            return -EINVAL;
        }
        if (r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                                   CSR_WIFI_HIP_LOG_DEF, "unifi%d: siwencodeext: Set key failed (%d)",
                                   priv ? priv->instance : 0,  r));
            return convert_sme_error(r);
        }

        return 0;
    }

    /*
     *
     * If we reach here, we are dealing with a WPA/WPA2 key
     *
     */
    if (ext->key_len > 32)
    {
        return -EINVAL;
    }

    /*
     * TKIP keys from wpa_supplicant need swapping.
     * What about other supplicants (when they come along)?
     */
    if ((ext->alg == IW_ENCODE_ALG_TKIP) && (ext->key_len == 32))
    {
        memcpy(tkip_key, keydata, 16);
        memcpy(tkip_key + 16, keydata + 24, 8);
        memcpy(tkip_key + 24, keydata + 16, 8);
        keydata = tkip_key;
    }

#ifdef CSR_WIFI_80211_W_ENABLE
    if (ext->alg == IW_ENCODE_ALG_AES_CMAC)
    {
        /* The alg used only for IGTK */
        key_type = CSR_WIFI_SME_KEY_TYPE_IGTK; /* Group Management key */
    }
    else
#endif
    {
        key_type = (ext->ext_flags & IW_ENCODE_EXT_GROUP_KEY) ?
                   CSR_WIFI_SME_KEY_TYPE_GROUP : /* Group Key */
                   CSR_WIFI_SME_KEY_TYPE_PAIRWISE; /* Pairwise Key */
    }

    sme_key.keyType = key_type;
    sme_key.keyIndex = (keyid - 1);
    sme_key.keyLength = ext->key_len;
    sme_key.authenticator = 0;
    memcpy(sme_key.address.a, ext->addr.sa_data, ETH_ALEN);
    if (ext->ext_flags & IW_ENCODE_EXT_RX_SEQ_VALID)
    {
        CSR_LOG_TEXT_DEBUG((
                               CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG5,  "unifi%d: RSC first 6 bytes = %02X:%02X:%02X:%02X:%02X:%02X\n",
                               priv ? priv->instance : 0,
                               ext->rx_seq[0], ext->rx_seq[1], ext->rx_seq[2], ext->rx_seq[3], ext->rx_seq[4], ext->rx_seq[5]));

        /* memcpy((u8*)(&sme_key.keyRsc), ext->rx_seq, 8); */
        sme_key.keyRsc[0] = ext->rx_seq[1] << 8 | ext->rx_seq[0];
        sme_key.keyRsc[1] = ext->rx_seq[3] << 8 | ext->rx_seq[2];
        sme_key.keyRsc[2] = ext->rx_seq[5] << 8 | ext->rx_seq[4];
        sme_key.keyRsc[3] = ext->rx_seq[7] << 8 | ext->rx_seq[6];
    }

    memcpy(sme_key.key, keydata, ext->key_len);

    UF_RTNL_UNLOCK();
    r = sme_mgt_key(priv, interfacePriv->InterfaceTag, &sme_key, CSR_WIFI_SME_LIST_ACTION_ADD);
    UF_RTNL_LOCK();
    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: SETKEYS request was rejected with result %d\n",
                               priv ? priv->instance : 0,  r));
        return convert_sme_error(r);
    }

    func_exit();
    return r;
} /* _unifi_siwencodeext() */

static int unifi_siwencodeext(struct net_device *dev, struct iw_request_info *info,
                              union iwreq_data *wrqu, char *extra)
{
    int err = 0;

    err = _unifi_siwencodeext(dev, info, wrqu, extra);

    return err;
} /* unifi_siwencodeext() */

static int unifi_giwencodeext(struct net_device *dev, struct iw_request_info *info,
                              union iwreq_data *wrqu, char *extra)
{
    return -EOPNOTSUPP;
} /* unifi_giwencodeext() */

static int iwprivswifioff(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;


    if(!disable_wifi_onoff_API)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswifioff: IOCTL support to switch OFF wifi is disabled\n", priv ? priv->instance : 0));
        return -EIO;
    }
    if(wifiOffIoctl || !wifiOnIoctl)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswifioff: wifi is already switched OFF or its not switched ON through IOCTL\n", priv ? priv->instance : 0));
        wifiOffIoctl = TRUE;
        wifiOnIoctl = FALSE;
        return 0;
    }

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivswifioff\n"
                          , priv ? priv->instance : 0));
    CHECK_INITED(priv, iwprivswifioff);

    wifiOffIoctl = TRUE;
    wifiOnIoctl  = FALSE;
    UF_RTNL_UNLOCK();
    if(sme_mgt_wifi_off(priv))
    {
        wifiOffIoctl = FALSE;
        wifiOnIoctl  = TRUE;
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswifioff: Error on Wi-Fi OFF\n", priv ? priv->instance : 0));
    }
    UF_RTNL_LOCK();

    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivswifioff  wifiOnIoctl: %x\n"
                          , priv ? priv->instance : 0, wifiOnIoctl));

    func_exit();
    return 0;
}

static int iwprivswifion(struct net_device *dev, struct iw_request_info *info,
                         union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    if(!disable_wifi_onoff_API)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswifion: IOCTL support to switch ON wifi is disabled\n", priv ? priv->instance : 0));
        return -EIO;
    }
    if(wifiOnIoctl || !wifiOffIoctl)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswifion: wifi is already switched ON or its not switched OFF through IOCTL\n", priv ? priv->instance : 0));
        wifiOffIoctl = FALSE;
        wifiOnIoctl = TRUE;
        return 0;
    }

    func_enter();
    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: iwprivswifion   wifiOffIoctl: %x\n"
                          , priv ? priv->instance : 0, wifiOffIoctl));
    /*CHECK_INITED(priv, iwprivswifion);*/

    wifiOnIoctl = TRUE;
    wifiOffIoctl = FALSE;
    if(sme_mgt_wifi_on(priv, TRUE))
    {
        wifiOnIoctl = FALSE;
        wifiOffIoctl = TRUE;
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: iwprivswifion: Error on Wi-Fi ON\n", priv ? priv->instance : 0));
    }

    func_exit();
    return 0;
}


/*
 * ---------------------------------------------------------------------------
 *  unifi_siwpmksa
 *
 *      SIOCSIWPMKSA - PMKSA cache operation
 *      The caller passes a pmksa structure:
 *        - cmd         one of ADD, REMOVE, FLUSH
 *        - bssid       MAC address
 *        - pmkid       ID string (16 bytes)
 *
 *  Arguments:
 *      None.
 *
 *  Returns:
 *      None.
 *
 *  Notes:
 *      This is not needed since we provide a siwgenie method.
 * ---------------------------------------------------------------------------
 */
#define UNIFI_PMKID_KEY_SIZE 16
static int unifi_siwpmksa(struct net_device *dev, struct iw_request_info *info,
                          union iwreq_data *wrqu, char *extra)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;
    struct iw_pmksa *pmksa = (struct iw_pmksa *) extra;
    CsrResult r = 0;
    CsrWifiSmePmkidList pmkid_list;
    CsrWifiSmePmkid pmkid;
    CsrWifiSmeListAction action;

    CHECK_INITED(priv, unifi_siwpmksa);

    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: unifi_siwpmksa: not permitted in Mode %d\n",
                               priv ? priv->instance : 0,
                               interfacePriv->interfaceMode));
        return -EPERM;
    }


    CSR_LOG_TEXT_INFO((
                          CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,  "unifi%d: SIWPMKSA: cmd %d, %02x:%02x:%02x:%02x:%02x:%02x\n",
                          priv ? priv->instance : 0,
                          pmksa->cmd,
                          pmksa->bssid.sa_data[0],
                          pmksa->bssid.sa_data[1],
                          pmksa->bssid.sa_data[2],
                          pmksa->bssid.sa_data[3],
                          pmksa->bssid.sa_data[4],
                          pmksa->bssid.sa_data[5]));

    pmkid_list.pmkids = NULL;
    switch (pmksa->cmd)
    {
        case IW_PMKSA_ADD:
            pmkid_list.pmkids = &pmkid;
            action = CSR_WIFI_SME_LIST_ACTION_ADD;
            pmkid_list.pmkidsCount = 1;
            memcpy(pmkid.bssid.a, pmksa->bssid.sa_data, ETH_ALEN);
            memcpy(pmkid.pmkid, pmksa->pmkid, UNIFI_PMKID_KEY_SIZE);
            break;
        case IW_PMKSA_REMOVE:
            pmkid_list.pmkids = &pmkid;
            action = CSR_WIFI_SME_LIST_ACTION_REMOVE;
            pmkid_list.pmkidsCount = 1;
            memcpy(pmkid.bssid.a, pmksa->bssid.sa_data, ETH_ALEN);
            memcpy(pmkid.pmkid, pmksa->pmkid, UNIFI_PMKID_KEY_SIZE);
            break;
        case IW_PMKSA_FLUSH:
            /* Replace current PMKID's with an empty list */
            pmkid_list.pmkidsCount = 0;
            action = CSR_WIFI_SME_LIST_ACTION_FLUSH;
            break;
        default:
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,
                               CSR_WIFI_HIP_LOG_DEF, "unifi%d: SIWPMKSA: Unknown command (0x%x)\n",
                               priv ? priv->instance : 0,  pmksa->cmd));
            return -EINVAL;
    }

    /* Set the Value the pmkid's will have 1 added OR 1 removed OR be cleared at this point */
    UF_RTNL_UNLOCK();
    r = sme_mgt_pmkid(priv, interfacePriv->InterfaceTag, action, &pmkid_list);
    UF_RTNL_LOCK();

    if (r)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: SIWPMKSA: Set PMKID's Failed.\n", priv ? priv->instance : 0));
    }

    return r;
} /* unifi_siwpmksa() */

/*
 * ---------------------------------------------------------------------------
 *  unifi_get_wireless_stats
 *
 *      get_wireless_stats method for Linux wireless extensions.
 *
 *  Arguments:
 *      dev             Pointer to associated netdevice.
 *
 *  Returns:
 *      Pointer to iw_statistics struct.
 * ---------------------------------------------------------------------------
 */
struct iw_statistics *unifi_get_wireless_stats(struct net_device *dev)
{
    netInterface_priv_t *interfacePriv = (netInterface_priv_t *) netdev_priv(dev);
    os_linux_priv_t *priv = interfacePriv->privPtr;

    if (priv->state != OS_LINUX_STATE_UF_READY)
    {
        return NULL;
    }
    if ((interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_AP) ||
        (interfacePriv->interfaceMode == CSR_WIFI_ROUTER_CTRL_MODE_P2PGO))
    {
        CSR_LOG_TEXT_ERROR((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG2, "unifi_get_wireless_stats: not permitted in Mode %d\n",
                            interfacePriv->interfaceMode));
        return NULL;
    }

    return &priv->wext_wireless_stats;
} /* unifi_get_wireless_stats() */

/*
 * Structures to export the Wireless Handlers
 */

static const struct iw_priv_args unifi_private_args[] =
{
    /*{ cmd,         set_args,                            get_args, name } */
    {SIOCIWS80211POWERSAVEPRIV, IW_PRIV_TYPE_BYTE | IW_PRIV_SIZE_FIXED | 1,
     IW_PRIV_TYPE_NONE, "iwprivs80211ps"},
    {SIOCIWG80211POWERSAVEPRIV, IW_PRIV_TYPE_NONE,
     IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | IWPRIV_POWER_SAVE_MAX_STRING, "iwprivg80211ps"},
    {SIOCIWS80211RELOADDEFAULTSPRIV, IW_PRIV_TYPE_NONE,
     IW_PRIV_TYPE_NONE, "iwprivsdefs"},
    {SIOCIWSSMEDEBUGPRIV, IW_PRIV_TYPE_CHAR | IWPRIV_SME_DEBUG_MAX_STRING, IW_PRIV_TYPE_NONE, "iwprivssmedebug"},
#ifdef CSR_WIFI_SECURITY_WAPI_ENABLE
    {SIOCIWSCONFWAPIPRIV, IW_PRIV_TYPE_BYTE | IW_PRIV_SIZE_FIXED | 1,
     IW_PRIV_TYPE_NONE, "iwprivsconfwapi"},
    {SIOCIWSWAPIKEYPRIV, IW_PRIV_TYPE_BYTE | IW_PRIV_SIZE_FIXED | sizeof(unifiio_wapi_key_t),
     IW_PRIV_TYPE_NONE, "iwprivswpikey"},
#endif
    {SIOCIWSWIFIOFFPRIV, IW_PRIV_TYPE_NONE,IW_PRIV_SIZE_FIXED, "iwprivswifioff"},
    {SIOCIWSWIFIONPRIV, IW_PRIV_TYPE_NONE,IW_PRIV_SIZE_FIXED, "iwprivswifion"},
#ifdef CSR_SUPPORT_WEXT_AP
    {SIOCIWSAPCFGPRIV, IW_PRIV_TYPE_CHAR | 256, IW_PRIV_TYPE_NONE, "AP_SET_CFG"},
    {SIOCIWSAPSTARTPRIV, 0, IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | IWPRIV_SME_MAX_STRING, "AP_BSS_START"},
    {SIOCIWSAPSTOPPRIV, IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | 0,
     IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | 0, "AP_BSS_STOP"},
#ifdef ANDROID_BUILD
    {SIOCIWSFWRELOADPRIV, IW_PRIV_TYPE_CHAR | 256,
     IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | 0, "WL_FW_RELOAD"},
    {SIOCIWSSTACKSTART, 0,
     IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | IWPRIV_SME_MAX_STRING, "START"},
    {SIOCIWSSTACKSTOP, 0,
     IW_PRIV_TYPE_CHAR | IW_PRIV_SIZE_FIXED | IWPRIV_SME_MAX_STRING, "STOP"},
#endif /* ANDROID_BUILD */
#endif /* CSR_SUPPORT_WEXT_AP */
};

static const iw_handler unifi_handler[] =
{
    (iw_handler) unifi_siwcommit,           /* SIOCSIWCOMMIT */
    (iw_handler) unifi_giwname,             /* SIOCGIWNAME */
    (iw_handler) NULL,                      /* SIOCSIWNWID */
    (iw_handler) NULL,                      /* SIOCGIWNWID */
    (iw_handler) unifi_siwfreq,             /* SIOCSIWFREQ */
    (iw_handler) unifi_giwfreq,             /* SIOCGIWFREQ */
    (iw_handler) unifi_siwmode,             /* SIOCSIWMODE */
    (iw_handler) unifi_giwmode,             /* SIOCGIWMODE */
    (iw_handler) NULL,                      /* SIOCSIWSENS */
    (iw_handler) NULL,                      /* SIOCGIWSENS */
    (iw_handler) NULL,                      /* SIOCSIWRANGE */
    (iw_handler) unifi_giwrange,            /* SIOCGIWRANGE */
    (iw_handler) NULL,                      /* SIOCSIWPRIV */
    (iw_handler) NULL,                      /* SIOCGIWPRIV */
    (iw_handler) NULL,                      /* SIOCSIWSTATS */
    (iw_handler) NULL,                      /* SIOCGIWSTATS */
    (iw_handler) NULL,                      /* SIOCSIWSPY */
    (iw_handler) NULL,                      /* SIOCGIWSPY */
    (iw_handler) NULL,                      /* SIOCSIWTHRSPY */
    (iw_handler) NULL,                      /* SIOCGIWTHRSPY */
    (iw_handler) unifi_siwap,               /* SIOCSIWAP */
    (iw_handler) unifi_giwap,               /* SIOCGIWAP */
#if WIRELESS_EXT > 17
    /* WPA : IEEE 802.11 MLME requests */
    unifi_siwmlme,              /* SIOCSIWMLME, request MLME operation */
#else
    (iw_handler) NULL,                      /* -- hole -- */
#endif
    (iw_handler) NULL,                      /* SIOCGIWAPLIST */
    (iw_handler) unifi_siwscan,             /* SIOCSIWSCAN */
    (iw_handler) unifi_giwscan,             /* SIOCGIWSCAN */
    (iw_handler) unifi_siwessid,            /* SIOCSIWESSID */
    (iw_handler) unifi_giwessid,            /* SIOCGIWESSID */
    (iw_handler) NULL,                      /* SIOCSIWNICKN */
    (iw_handler) NULL,                      /* SIOCGIWNICKN */
    (iw_handler) NULL,                      /* -- hole -- */
    (iw_handler) NULL,                      /* -- hole -- */
    unifi_siwrate,                          /* SIOCSIWRATE */
    unifi_giwrate,                          /* SIOCGIWRATE */
    unifi_siwrts,                           /* SIOCSIWRTS */
    unifi_giwrts,                           /* SIOCGIWRTS */
    unifi_siwfrag,                          /* SIOCSIWFRAG */
    unifi_giwfrag,                          /* SIOCGIWFRAG */
    (iw_handler) NULL,                      /* SIOCSIWTXPOW */
    (iw_handler) NULL,                      /* SIOCGIWTXPOW */
    (iw_handler) NULL,                      /* SIOCSIWRETRY */
    (iw_handler) NULL,                      /* SIOCGIWRETRY */
    unifi_siwencode,                        /* SIOCSIWENCODE */
    unifi_giwencode,                        /* SIOCGIWENCODE */
    unifi_siwpower,                         /* SIOCSIWPOWER */
    unifi_giwpower,                         /* SIOCGIWPOWER */
#if WIRELESS_EXT > 17
    (iw_handler) NULL,                      /* -- hole -- */
    (iw_handler) NULL,                      /* -- hole -- */

    /* WPA : Generic IEEE 802.11 informatiom element (e.g., for WPA/RSN/WMM). */
    unifi_siwgenie,             /* SIOCSIWGENIE */      /* set generic IE */
    unifi_giwgenie,             /* SIOCGIWGENIE */      /* get generic IE */

    /* WPA : Authentication mode parameters */
    unifi_siwauth,              /* SIOCSIWAUTH */       /* set authentication mode params */
    unifi_giwauth,              /* SIOCGIWAUTH */       /* get authentication mode params */

    /* WPA : Extended version of encoding configuration */
    unifi_siwencodeext,         /* SIOCSIWENCODEEXT */  /* set encoding token & mode */
    unifi_giwencodeext,         /* SIOCGIWENCODEEXT */  /* get encoding token & mode */

    /* WPA2 : PMKSA cache management */
    unifi_siwpmksa,             /* SIOCSIWPMKSA */      /* PMKSA cache operation */
    (iw_handler) NULL,          /* -- hole -- */
#endif /* WIRELESS_EXT > 17 */
};


static const iw_handler unifi_private_handler[] =
{
    iwprivs80211ps,                 /* SIOCIWFIRSTPRIV */
    iwprivg80211ps,                 /* SIOCIWFIRSTPRIV + 1 */
    iwprivsdefs,                    /* SIOCIWFIRSTPRIV + 2 */
    (iw_handler) NULL,
#ifdef CSR_WIFI_SECURITY_WAPI_ENABLE
    iwprivsconfwapi,                /* SIOCIWFIRSTPRIV + 4 */
    (iw_handler) NULL,              /* SIOCIWFIRSTPRIV + 5 */
    iwprivswpikey,                  /* SIOCIWFIRSTPRIV + 6 */
#else
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
#endif
    (iw_handler) NULL,
    iwprivssmedebug,                /* SIOCIWFIRSTPRIV + 8 */
#ifdef CSR_SUPPORT_WEXT_AP
    (iw_handler) NULL,
    iwprivsapconfig,
    (iw_handler) NULL,
    iwprivsapstart,
    (iw_handler) NULL,
    iwprivsapstop,
    (iw_handler) NULL,
#ifdef ANDROID_BUILD
    iwprivsapfwreload,
    (iw_handler) NULL,
    iwprivsstackstart,
    (iw_handler) NULL,
    iwprivsstackstop,
#else
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
#endif /* ANDROID_BUILD */
#else
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
#endif /* CSR_SUPPORT_WEXT_AP */
    (iw_handler) NULL,
    iwprivswifioff,
    (iw_handler) NULL,
    (iw_handler) NULL,
    (iw_handler) NULL,
    iwprivswifion,
};

struct iw_handler_def unifi_iw_handler_def =
{
    .num_standard = sizeof(unifi_handler) / sizeof(iw_handler),
    .num_private = sizeof(unifi_private_handler) / sizeof(iw_handler),
    .num_private_args = sizeof(unifi_private_args) / sizeof(struct iw_priv_args),
    .standard = (iw_handler *) unifi_handler,
    .private = (iw_handler *) unifi_private_handler,
    .private_args = (struct iw_priv_args *) unifi_private_args,
#if IW_HANDLER_VERSION >= 6
    .get_wireless_stats = unifi_get_wireless_stats,
#endif
};
