/*
 * hostapd_shim_if - interface modile to communicate with CSR Wi-Fi Shim
 * Copyright (c) 2004-2012, Jouni Malinen <j@w1.fi>
 * Copyright (c) 2016 Qualcomm Technologies International, Ltd.
 * All Rights Reserved.
 * Qualcomm Technologies International, Ltd. Confidential and Proprietary.
 * Notifications and licenses are retained for attribution purposes only.
 *
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#ifndef _HOSTAPD_SHIM_IF_H_
#define _HOSTAPD_SHIM_IF_H_

#include "utils/common.h"
#include <stdbool.h>
#include <sys/un.h>
#include "ap/ap_config.h"
#include "ap/hostapd.h"


typedef u8 CsrWifiShimChanneloffset;
#define CSR_WIFI_SHIM_CHANNEL_OFFSET_ABOVE ((CsrWifiShimChanneloffset) 0x1)
#define CSR_WIFI_SHIM_CHANNEL_OFFSET_BELOW ((CsrWifiShimChanneloffset) 0x2)
#define CSR_WIFI_SHIM_CHANNEL_OFFSET_NA ((CsrWifiShimChanneloffset) 0xFF)


typedef u8 CsrWifiShimChannelWidth;
#define CSR_WIFI_SHIM_AP_CHANNEL_WIDTH_20   ((CsrWifiShimChannelWidth) 0x1)
#define CSR_WIFI_SHIM_AP_CHANNEL_WIDTH_40   ((CsrWifiShimChannelWidth) 0x2)
#define CSR_WIFI_SHIM_AP_CHANNEL_WIDTH_AUTO ((CsrWifiShimChannelWidth) 0xFF)


struct nme_ctrl_dst {
	struct nme_ctrl_dst *next;
	struct sockaddr_un addr;
	socklen_t addrlen;
};

enum CSR_WIFI_CONFIGS {
	SHIM_CONFIG_CHANNEL,
	SHIM_CONFIG_CHANNEL_OFFSET,
	SHIM_CONFIG_CHANNEL_WIDTH,
	SHIM_CONFIG_BEACON_INT,
	SHIM_CONFIG_DTIM_PERIOD,
	SHIM_CONFIG_SSID,
	SHIM_CONFIG_PASSPHRASE,
	SHIM_CONFIG_AUTH_ALGS,
	SHIM_CONFIG_AUTH_TYPE,
	SHIM_CONFIG_PREAMBLE,
	SHIM_CONFIG_PHY_SUPPORT,
	SHIM_CONFIG_HW_MODE,
	SHIM_CONFIG_SUPPORTED_RATE,
	SHIM_CONFIG_WPA,
	SHIM_CONFIG_WPA_PAIRWISE,
	SHIM_CONFIG_WMM_ENABLED,
	SHIM_CONFIG_MAX_NUM_STA,
	SHIM_CONFIG_MACACL,
	SHIM_CONFIG_IEEE80211N,
	SHIM_CONFIG_HT_CAPAB,
	SHIM_CONFIG_REQUIRE_HT,
	SHIM_CONFIG_WMM_UAPSD,
	SHIM_CONFIG_WMM_AC_PARAMS,
	SHIM_CONFIG_WEP_KEY,
	SHIM_CONFIG_WPS,
	SHIM_CONFIG_IGNORE_BROADCAST_SSID,
	SHIM_CONFIG_IEEE80211D,
	SHIM_CONFIG_RTS_THRESHOLD,
	SHIM_CONFIG_FRAGM_THRESHOLD,
	SHIM_CONFIG_CSR_AMPDU,
	SHIM_CONFIG_WPA_GROUP_REKEY,
	SHIM_CONFIG_WAPI_PASSPHRASE,
	SHIM_CONFIG_WAPI,
	SHIM_CONFIG_WAPI_PAIRWISE,
#ifdef CONFIG_CSR_SHIM_DFS
    SHIM_CONFIG_CSR_RADAR_TEST,
    SHIM_CONFIG_CSR_DFS_NOP_TEST_PERIOD,
    SHIM_CONFIG_CSR_DFS_CHANNEL_SEL_FLAGS,
#endif
    SHIM_CONFIG_CSR_BRUTE_FORCE_ATTACK,
	MAX_CSR_WIFI_CONFIGS,
};

#define offsetof(type, member) ((long) &((type *) 0)->member)

#define HOSTAPD_CONFIG_SET	0x01
#define HOSTAPD_DEAUTH		0x02
#define HOSTAPD_WPS_PBC		0x03
#define HOSTAPD_WPS_PIN		0x04
#define HOSTAPD_RECONFIGURE	0x05
#define HOSTAPD_BSS_STOP	0x06
#define HOSTAPD_BSS_START	0x07

#define HOSAPD_EVENT_CONNECTED		(u8)0x00
#define HOSTAPD_EVENT_DISCONNECTED	(u8)0x01
#define HOSTAPD_BSSID_PLUS_EVENT_FLAG	(BSSID_LENGTH+EVENT_FLAG)

#define SHIM_PORT_NUM		10004

#define SSID_LENGTH		32
#define BSSID_LENGTH		6
#define EVENT_FLAG		1

#define HOSTAPD_AP_AUTH_TYPE_OPEN	0x01
#define HOSTAPD_AP_AUTH_TYPE_SHARED_KEY	0x02
#define HOSTAPD_AP_AUTH_TYPE_BOTH	0x03

typedef u8 preamble;
#define NME_SHORT_PREAMBLE		0x00
#define NME_LONG_PREAMBLE		0x01

typedef u8 cts_protection_type;
#define CTS_PROTECTION_AUTOMATIC	0x00
#define CTS_PROTECTION_FORCE_ENABLED	0x01
#define CTS_PROTECTION_FORCE_DISABLED	0x10
#define CTS_PROTECTION_AUTOMATI_NO_OBLC	0x03

typedef u8 ap_phy_support;
#define AP_PHY_SUPPORT_A	(ap_phy_support)0x01
#define AP_PHY_SUPPORT_B	(ap_phy_support)0x02
#define AP_PHY_SUPPORT_G	(ap_phy_support)0x04
#define AP_PHY_SUPPORT_N	(ap_phy_support)0x08

typedef u8 ap_auth_type;
#define AP_AUTH_TYPE_OPEN	(ap_auth_type)0x00
#define AP_AUTH_TYPE_PERSONAL	(ap_auth_type)0x01
#define AP_AUTH_TYPE_WEP	(ap_auth_type)0x02

typedef u8 personal_credential_type;
#define AP_CREDENTIAL_PSK		(personal_credential_type)0x00
#define AP_CREDENTIAL_PASSPHRASE	(personal_credential_type)0x01

typedef u8 auth_suport_type;
#define AP_AUTH_SUPPORT_WPA		0x00
#define AP_AUTH_SUPPORT_WPA2		0x01
#define AP_AUTH_SUPPORT_WAPI		0x02

#define AP_ENCRYPTION_MODE_NONE		0x0000
#define AP_ENCRYPTION_MODE_TKIP		0x0001
#define AP_ENCRYPTION_MODE_CCMP		0x0002
#define AP_ENCRYPTION_MODE_SMS4		0x0004

#define MAX_PASSPHRASE_LEN		64
#define	COUNTRY_CODE_LEN		4
#define MAX_MACADDR_ACL			8

typedef struct ap_psk {
	u16 encryption_mode;
	u8 psk[32];
} ap_personal_psk;


typedef struct {
	s32 cwmin;
	s32 cwmax;
	s32 aifs;
	s32 txop_limit;
	s32 admission_control_mandatory;
} ap_wmm_ac_params;

typedef struct {
	u8 active_key;
	u8 len[4];
	u8 key[4][16];
} ap_wep_keys;

typedef struct ap_passphrase {
	u16 encryption_mode;
	u8 passphrase[MAX_PASSPHRASE_LEN];
} ap_personal_passphrase;

typedef struct ap_auth_pers {
	u8 auth_support_mask;
	u16 rsn_capability_mask;
	u16 wapi_capability_mask;
	personal_credential_type psk_passphrase;
	union {
		ap_personal_psk	ap_psk;
		ap_personal_passphrase ap_passphrase;
		ap_wep_keys ap_wep_keys;
	} auh_pers_credential_type;
} ap_auth_pers;

struct mac_acl {
	u8 macaddr_acl;
	u8 macaddrs[MAX_MACADDR_ACL * 6];
	u16 num_of_sta;
};

typedef struct nme_ap_cred {
	ap_auth_type auth_type;
	ap_auth_pers ap_pers;
} nme_ap_credentials;

#define S_UUID		16
#define S_DEVICENAME	33
#define S_MANUFACTURER	65
#define S_MODELNAME	33
#define S_MODELNUMBER	33
#define S_SERIALNUMBER	33
#define S_DEVICETYPE	8
#define S_OSVERSION	4
#define S_CONFIGMETHODS	128
#define	S_APPIN		16
#define S_FRIENDLYNAME	64
#define	S_WPSRFBANDS	4

typedef struct wps_info {
	u8 wps_state;
	u8 wps_version;
	u8 wps_rf_band;
	u8 ap_setup_locked;
	u8 uuid[S_UUID];	/* binary encoded */
	s8 device_name[S_DEVICENAME];
	s8 manufacturer[S_MANUFACTURER];
	s8 model_name[S_MODELNAME];
	s8 model_number[S_MODELNUMBER];
	s8 serial_number[S_SERIALNUMBER];
	u8 primary_device_type[S_DEVICETYPE];
	u8 secondary_device_type[S_DEVICETYPE];
	u8 os_version[S_OSVERSION];
	u8 config_methods[S_CONFIGMETHODS];
	u8 ap_pin[S_APPIN];
} wps_info;

typedef u8 ap_type;
#define AP_LEGACY	(ap_type)0x00;
#define AP_P2P		(ap_type)0x01;

typedef u8 apRadioInterface;
#define AP_RADIO_IF_GHZ_2_4	(apRadioInterface)0x01;
#define AP_RADIO_IF_GHZ_5_0	(apRadioInterface)0x02;
#define AP_RADIO_IF_GHZ_BOTH	(apRadioInterface)0x03;

#define S_COMMAND	256

typedef struct hostapd_nme_config {
	char cmd[S_COMMAND];
	u32 guardword;
	u32 configsize;
	u8 type;
	u8 sec_key_enabled;
	u8 max_num_sta;
	u16 interface;
	ap_type ap_or_p2p;
	u8 cloak_ssid;
	u8 ap_ssid[32];
	u8 passphrase[64];
	apRadioInterface radio_interface;
	ap_phy_support phy_supported;
	wps_info wps;
	u16 channel;
    u8 channelOffset;
    u8 channelWidth;
	u16 beacon_interval;
	u8 dtim_period;
	u16 rts_threshold;
	u16 fragm_threshold;
	u16 max_listen_interval;
	u8 supported_rates_count;
	preamble preamble_short_long;
	u8 short_slot_time_enabled;
	cts_protection_type cts_pro_type;
	u8 wmm_enabled;
	u8 wmm_uapsd;
	ap_wmm_ac_params wmm_ac_params[4];
	u8 max_connections;
	nme_ap_credentials ap_credentials;
	struct mac_acl macaddr_acl;
	u8 ieee80211n;
	u8 require_ht;
	u16 ht_capab;
	u8 ieee80211d;
	u8 country[COUNTRY_CODE_LEN];
	u8 csr_ampdu;
    int wpa_group_rekey;
#ifdef CONFIG_CSR_SHIM_DFS
    u16 csr_radar_test;
    u8 csr_dfs_nop_test_period;
    u16 csr_dfs_channel_sel_flag;
#endif
	u8 config_set[MAX_CSR_WIFI_CONFIGS];
} hostapd_nme_config;

typedef struct {
	u8 type;
	char addr[BSSID_LENGTH];
} deauth_signal;

typedef struct {
	u8 type;
} bss_stop_signal;

typedef struct {
	u8 type;
} bss_start_signal;

typedef struct {
	u8 type;
	u8 pin[8];
} wps_signal;

typedef struct nme_data {
	int control_socket;
	int sock_d;
	char type;
	void *msg;
	int (*hostpad_send_nme)(char *msg, int length);
	hostapd_nme_config *hapd_nme_cfg;
	struct hostapd_data *forCtrlInfc;
	char *a;
	struct nme_ctrl_dst *dst;
	char *iface_path;
} nme_data_t;

int hostapd_shim_init(struct hostapd_data *hapd, char *path, int daemon);
int shim_interface_init(nme_data_t *data);
int sta_deauth_cb(char *mactxt);
int wps_pbc_cb(void);
int wps_pin_cb(char *pin);
void main_shim(char *argv);
int hostapd_to_nme_config(struct hostapd_config *hapd_cfg,
						hostapd_nme_config *nme_cfg);

void csr_set_config(int index);
int hostapd_shim_send(char *msg, int length);

#define CSR_SET_CONFIG(x)	csr_set_config(x)

#endif /* _HOSTAPD_SHIM_IF_H_ */
