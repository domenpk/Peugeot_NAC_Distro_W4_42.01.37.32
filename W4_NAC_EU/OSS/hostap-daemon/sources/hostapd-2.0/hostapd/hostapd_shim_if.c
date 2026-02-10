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

#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include "hostapd_shim_if.h"
#include "utils/includes.h"
#include "eloop.h"
#include "config_file.h"
#include "ctrl_iface.h"

#define RECV_BUFFER_SIZE	1024
#define MAC_ADDR_LENGTH		12
#define CSR_SHIM_AP_SOCKET	"/var/run/wpa_supplicant/csrap"

#define PROC_WIRELESS		"/proc/net/wireless"

static bool csr_config_set[MAX_CSR_WIFI_CONFIGS];
static struct sockaddr_un nme_ctrl_addr;
static int socket_fd;

bool csr_is_config_set(int index)
{
	return csr_config_set[index];
}

void csr_set_config(int index)
{
	csr_config_set[index] = TRUE;
}

static const u8 supported_nme_bg_rates[] = {
	0x82, 0x84, 0x8B, 0x0C, 0x12, 0x96, 0x18, 0x24, 0x30, 0x48, 0x60, 0x6c
};

int hostapd_shim_send(char *msg, int length)
{
	int sent = 0;

	if (msg != NULL) {
		sent = send(socket_fd, (char *)msg,length, 0);

		if (sent < 0) {
			close(socket_fd);

			wpa_printf(MSG_ERROR, "Error sending to the shim");

			return -1;
		}
	}

    return 0;
}

static int hostapd_shim_recv(char *msg, int length)
{
	int recvd = 0;

	if (msg != NULL) {
		recvd = recv(socket_fd, (char *)msg, length, 0);
	}

	if (recvd < 0) {
		close(socket_fd);

		wpa_printf(MSG_ERROR, "%s ERROR receiving data!", __FUNCTION__);

		return -1;
	}

	return recvd;
}

static int nme_ctrl_iface_attach(nme_data_t *nme, struct sockaddr_un *from,
				     socklen_t fromlen)
{
	struct nme_ctrl_dst *dst;

	dst = os_zalloc(sizeof(struct nme_ctrl_dst));
	if (dst == NULL) {
		wpa_printf(MSG_ERROR, "%s ERROR: memory allocation!",
							__FUNCTION__);
		return -1;
	}

	os_memcpy(&dst->addr, from, sizeof(struct sockaddr_un));
	dst->addrlen = fromlen;
	dst->next = nme->dst;
	nme->dst = dst;

	wpa_printf(MSG_DEBUG, "CTRL_IFACE monitor attached!");

	return 0;
}

static int nme_ctrl_iface_detach(nme_data_t *nme, struct sockaddr_un *from,
						socklen_t fromlen)
{
	struct nme_ctrl_dst *dst, *prev = NULL;

	dst = nme->dst;
	while (dst) {
		if (fromlen == dst->addrlen && os_memcmp(from->sun_path,
			dst->addr.sun_path, sizeof(from->sun_path)) == 0) {

			if (prev == NULL)
				nme->dst = dst->next;
			else
				prev->next = dst->next;

			os_free(dst);

			wpa_printf(MSG_DEBUG, "CTRL_IFACE monitor detached!");

			return 0;
		}

		prev = dst;
		dst = dst->next;
	}

	return -1;
}

static int hostapd_shim_recv_resp(nme_data_t *nme_ctrl_data, char *reply,
					const int reply_size)
{
	struct nme_ctrl_dst *ctrl_addr = NULL;
	int reply_len;
	int ssize = -1;

	do {
		os_memset(reply, 0, reply_size);

		if ((reply_len = hostapd_shim_recv(reply, reply_size)) <= 0) {
			break;
		}

		ctrl_addr = nme_ctrl_data->dst;
		/* Sending unsolicited events to all connected clients */
		if (reply[0] == '<') {
			wpa_printf(MSG_DEBUG, "UNSOLICITED SHIM EVENT: '%s'",
									reply);
			while (ctrl_addr) {
				wpa_hexdump(MSG_DEBUG, "CTRL_IFACE monitor",
					(u8 *)ctrl_addr->addr.sun_path,
					sizeof(ctrl_addr->addr.sun_path));

				ssize = sendto(nme_ctrl_data->control_socket,
					reply, reply_len, 0,
					(struct sockaddr *)&ctrl_addr->addr,
						sizeof(nme_ctrl_addr));

				if (ssize < 1) {
					wpa_printf(MSG_ERROR,
						"CTRL interface send failed!");

					nme_ctrl_iface_detach(nme_ctrl_data,
						&ctrl_addr->addr,
							sizeof(nme_ctrl_addr));
				}

				ctrl_addr = ctrl_addr->next;
			}
		}
	} while (reply[0] == '<');

	return reply_len;
}

void csr_hostapd_shim_receive(int sock, void *data, void *userdata)
{
	int rsize = -1;
	int ssize = -1;
	char *sockmsg = NULL;
	nme_data_t *nmemsg = (nme_data_t *)data;
	struct nme_ctrl_dst *ctrl_addr = NULL;

	nmemsg->a = (char *)os_zalloc(RECV_BUFFER_SIZE);
	if (nmemsg->a == NULL) {
		wpa_printf(MSG_ERROR, "%s: os_zalloc nmemsg->a failure!",
								__FUNCTION__);
		return;
	}

	/*
	Check if the NME is initialised and the ctrl interface attached before
	sending events to ctrl interface
	*/
	if (nmemsg != NULL && nmemsg->dst != NULL) {
		ctrl_addr = nmemsg->dst;
		rsize = hostapd_shim_recv(nmemsg->a, RECV_BUFFER_SIZE);
		wpa_printf(MSG_DEBUG, "Unsolicited SHIM Message: '%s'",
								nmemsg->a);

	        if (rsize <= 0) {
			wpa_printf(MSG_ERROR, "%s: hostapd_shim_recv error",
								__FUNCTION__);
			return;
		}

		sockmsg = os_zalloc(RECV_BUFFER_SIZE);
		if (sockmsg == NULL) {
			wpa_printf(MSG_ERROR, "%s: os_zalloc sockmsg failed",
								__FUNCTION__);
			return;
		}


		os_snprintf(sockmsg, RECV_BUFFER_SIZE, "%s", nmemsg->a);

		while (nmemsg->a[0] == '<' && ctrl_addr) {
			wpa_hexdump(MSG_DEBUG, "CTRL_IFACE monitor send",
					(u8 *)ctrl_addr->addr.sun_path,
					sizeof(ctrl_addr->addr.sun_path));

			ssize = sendto(nmemsg->control_socket, sockmsg,
				strlen(sockmsg), 0,
				(struct sockaddr *)&ctrl_addr->addr,
				sizeof(nme_ctrl_addr));

			if (ssize < 1) {

				nme_ctrl_iface_detach(nmemsg,
					&ctrl_addr->addr,
						sizeof(nme_ctrl_addr));

				wpa_printf(MSG_ERROR,
					"CTRL interface send failed!");
			}

			ctrl_addr = ctrl_addr->next;
		}

		free(sockmsg);
	} else {
		rsize = hostapd_shim_recv(nmemsg->a, RECV_BUFFER_SIZE);

		if (rsize > 0) {
			wpa_printf(MSG_DEBUG, "Unhandled SHIM Message: '%s'",
								nmemsg->a);
		}
	}

	os_free(nmemsg->a);
}

static unsigned int chartoInt(char ch)
{
	if (ch >= '0' && ch <= '9')
		return ch - '0';
	if (ch >= 'a' && ch <= 'f')
		return ch - 'a' + 0x0a;
	if (ch >= 'A' && ch <= 'F')
		return ch - 'A' + 0x0a;

	return 0;
}

static int stringToMac32(char *hwaddr, char *str)
{
	int i = 0;

	while (*str) {
		if (i >= 12) {
			wpa_printf(MSG_ERROR, "Not a valid MAC\n");
			exit(1);
		}

		if ((i % 2) == 0) {
			hwaddr[i/2] = chartoInt(*str) << 4;
		} else {
			hwaddr[i/2] |= chartoInt(*str);
		}

		i++;
		do {
			str++;
		} while (*str == ':' || *str == '-');
	}

	if (i != 12) {
		wpa_printf(MSG_ERROR, "Not a valid MAC\n");
		return -1;
	}

	return 0;
}

int UnifiGetIface(char *intname)
{
	FILE	*fp;
	char    buffer[1024];

	if ((fp = fopen(PROC_WIRELESS, "r")) == NULL)
		return -1;

	while (fgets(buffer, sizeof(buffer), fp) != NULL) {
		char *last;
		char *buffptr = buffer;

		while (*buffptr && isspace(*buffptr))
			buffptr++;

		if ((buffer[0] == '\0') || (buffer[1] == '\0'))
			continue;

		last = strstr(buffptr, ":");
		if (last == NULL)
			continue;

		memcpy(intname, buffptr, (last - buffptr));
		intname[last - buffptr] = '\0';

		if ((last = strstr(buffptr, "eth")))
			break;
	}

    fclose(fp);

    return 0;
}

static void select_phy_support(struct hostapd_config *src,
						hostapd_nme_config *dest)
{
	if (dest != NULL && src != NULL) {
		switch (src->hw_mode) {
		case HOSTAPD_MODE_IEEE80211A :
			{
			dest->phy_supported=AP_PHY_SUPPORT_A;
			break;
			}
		case HOSTAPD_MODE_IEEE80211G :
			{
			dest->phy_supported=AP_PHY_SUPPORT_G;
			break;
			}
		case HOSTAPD_MODE_IEEE80211B :
			{
			dest->phy_supported=AP_PHY_SUPPORT_B;
			break;
			}
		case HOSTAPD_MODE_IEEE80211BG :
			{
			dest->phy_supported=AP_PHY_SUPPORT_B|AP_PHY_SUPPORT_G;
			break;
			}
		default:
			break;
		}
	}
}

static void select_auth_type(struct hostapd_config *src,
						hostapd_nme_config *dest)
{
	if (dest != NULL && src != NULL) {
		switch (src->bss->auth_algs) {
		case HOSTAPD_AP_AUTH_TYPE_OPEN :
			dest->ap_credentials.auth_type =
						AP_AUTH_TYPE_OPEN;
			break;

		case HOSTAPD_AP_AUTH_TYPE_SHARED_KEY :
			dest->ap_credentials.auth_type =
						AP_AUTH_TYPE_PERSONAL;
			break;

		case HOSTAPD_AP_AUTH_TYPE_BOTH :
			dest->ap_credentials.auth_type =
						AP_AUTH_TYPE_WEP;
			break;

		default :
			break;
		}
	}
}

void nme_interface_deinit(nme_data_t *nmemsg)
{
	eloop_unregister_read_sock(nmemsg->control_socket);

	eloop_unregister_read_sock(socket_fd);

	if (socket_fd > -1) {
		close(socket_fd);
		socket_fd = -1;
	}
}

int hostapd_shim_init(struct hostapd_data *hapd, char *path, int daemonise)
{
	nme_data_t *nme_msg = NULL;

	hapd->iconf = os_zalloc(sizeof(struct hostapd_config));
	if (hapd->iconf == NULL)
		goto fail;

	hapd->conf = os_zalloc(sizeof(struct hostapd_bss_config));
	if (hapd->conf == NULL)
		goto fail;

	nme_msg = os_zalloc(sizeof(nme_data_t));
	if (nme_msg == NULL)
		goto fail;

	nme_msg->iface_path = os_zalloc(strlen(path)+1);
	if (nme_msg->iface_path == NULL)
		goto fail;

	os_strncpy(nme_msg->iface_path, path, strlen(path)+1);
	hapd->iconf = hostapd_config_read(path);

	nme_msg->hapd_nme_cfg = os_zalloc(sizeof(hostapd_nme_config));
	if (nme_msg->hapd_nme_cfg == NULL)
		goto fail;

	if (hostapd_to_nme_config(hapd->iconf, nme_msg->hapd_nme_cfg) != 0)
		goto fail;

	UnifiGetIface(hapd->conf->iface);

	hapd->conf->ctrl_interface =os_strdup(hapd->iconf->bss->ctrl_interface);

	/* Create hostapd_cli -> hostapd interface */
	if (hostapd_ctrl_iface_init(hapd)) {
		goto fail;
	}

	nme_msg->forCtrlInfc = hapd;
	nme_msg->control_socket = hapd->ctrl_sock;

	/* Create hostapd -> csr_shim interface */
	if (shim_interface_init(nme_msg) != 0)
		goto fail;

	return 0;

fail:
	nme_interface_deinit(nme_msg);

	hostapd_ctrl_iface_deinit(hapd);

	if (hapd->conf->ctrl_interface) {
		os_free(hapd->conf->ctrl_interface);
		hapd->conf->ctrl_interface = NULL;
	}

	if (nme_msg->hapd_nme_cfg) {
		os_free(nme_msg->hapd_nme_cfg);
		nme_msg->hapd_nme_cfg = NULL;
	}

	if (hapd->iconf) {
		hostapd_config_free(hapd->iconf);
		hapd->iconf = NULL;
	}

	if (nme_msg->iface_path) {
		os_free(nme_msg->iface_path);
		nme_msg->iface_path = NULL;
	}

	if (nme_msg) {
		os_free(nme_msg);
		nme_msg = NULL;
	}

	if (hapd->conf) {
		os_free(hapd->conf);
		hapd->conf = NULL;
	}

	if (hapd->iconf) {
		os_free(hapd->iconf);
		hapd->iconf = NULL;
	}

	return -1;
}

int hostapd_to_nme_config(struct hostapd_config *hapd_cfg,
					hostapd_nme_config *nme_cfg)
{
	int index;
	int i;
	ap_wep_keys *nme_wep;
	struct mac_acl_entry *n_mac;

	if (hapd_cfg == NULL || nme_cfg == NULL) {
		return -1;
	}

	os_memset(nme_cfg, 0, sizeof(hostapd_nme_config));
	nme_cfg->configsize = sizeof(hostapd_nme_config);

	nme_cfg->type = HOSTAPD_CONFIG_SET;

	if (csr_is_config_set(SHIM_CONFIG_BEACON_INT)) {
		nme_cfg->beacon_interval = hapd_cfg->beacon_int;
		wpa_printf(MSG_DEBUG, "beacon_interval=%d",
						nme_cfg->beacon_interval);
	}

	if (csr_is_config_set(SHIM_CONFIG_DTIM_PERIOD)) {
		nme_cfg->dtim_period = hapd_cfg->bss->dtim_period;
		wpa_printf(MSG_DEBUG, "dtim_period=%d", nme_cfg->dtim_period);
	}

	if (csr_is_config_set(SHIM_CONFIG_RTS_THRESHOLD)) {
		nme_cfg->rts_threshold = hapd_cfg->rts_threshold;
		wpa_printf(MSG_DEBUG, "rts_threshold=%d",
						nme_cfg->rts_threshold);
	}

	if (csr_is_config_set(SHIM_CONFIG_FRAGM_THRESHOLD)) {
		nme_cfg->fragm_threshold = hapd_cfg->fragm_threshold;
		wpa_printf(MSG_DEBUG, "fragm_threshold=%d",
						nme_cfg->fragm_threshold);
	}

	if (csr_is_config_set(SHIM_CONFIG_CSR_AMPDU)) {
		nme_cfg->csr_ampdu = hapd_cfg->csr_ampdu;
		wpa_printf(MSG_DEBUG, "csr_ampdu=%d", nme_cfg->csr_ampdu);
	}

	if (csr_is_config_set(SHIM_CONFIG_CHANNEL)) {
		nme_cfg->channel = hapd_cfg->channel;
		wpa_printf(MSG_DEBUG, "channel=%d", nme_cfg->channel);
	}

	if (csr_is_config_set(SHIM_CONFIG_CHANNEL_OFFSET)) {
		nme_cfg->channelOffset = hapd_cfg->channelOffset;
		wpa_printf(MSG_DEBUG, "channelOffset=%d", nme_cfg->channel);
	}

	if (csr_is_config_set(SHIM_CONFIG_CHANNEL_WIDTH)) {
		nme_cfg->channelWidth = hapd_cfg->channelWidth;
		wpa_printf(MSG_DEBUG, "channelWidth=%d", nme_cfg->channel);
	}
    else
    {
		nme_cfg->channelWidth = CSR_WIFI_SHIM_AP_CHANNEL_WIDTH_20;
    }

	if (csr_is_config_set(SHIM_CONFIG_SSID)) {
		os_memcpy(nme_cfg->ap_ssid, hapd_cfg->bss->ssid.ssid,
								SSID_LENGTH);
		wpa_printf(MSG_DEBUG, "ap_ssid=%s", nme_cfg->ap_ssid);
	}

	if (csr_is_config_set(SHIM_CONFIG_IEEE80211D)) {
		os_memcpy(nme_cfg->country, hapd_cfg->country,
					sizeof(nme_cfg->country));
		nme_cfg->ieee80211d = hapd_cfg->ieee80211d;
		wpa_printf(MSG_DEBUG, "country_code=%s", nme_cfg->country);
	}

	if (csr_is_config_set(SHIM_CONFIG_PASSPHRASE)) {
		os_memcpy(nme_cfg->passphrase,
				hapd_cfg->bss->ssid.wpa_passphrase,
					sizeof(nme_cfg->passphrase));
		wpa_printf(MSG_DEBUG, "passphrase=%s", nme_cfg->passphrase);
	}

	if (csr_is_config_set(SHIM_CONFIG_WAPI_PASSPHRASE)) {
		os_memcpy(nme_cfg->passphrase,
				hapd_cfg->bss->ssid.wapi_passphrase,
					sizeof(nme_cfg->passphrase));
		wpa_printf(MSG_DEBUG, "wapi_passphrase=%s", nme_cfg->passphrase);
	}

	if (csr_is_config_set(SHIM_CONFIG_AUTH_ALGS)) {
		nme_cfg->ap_credentials.auth_type = hapd_cfg->bss->auth_algs;
		wpa_printf(MSG_DEBUG, "ap_credentials.auth_type=%d",
				nme_cfg->ap_credentials.auth_type);
	}

	if (csr_is_config_set(SHIM_CONFIG_WEP_KEY)) {
		nme_wep = &nme_cfg->ap_credentials.ap_pers.
					auh_pers_credential_type.ap_wep_keys;
		os_memset(nme_wep, 0, sizeof(ap_wep_keys));
		nme_wep->active_key = hapd_cfg->bss->ssid.wep.idx;
		for (i = 0; i < 4; i++) {
			nme_wep->len[i] = hapd_cfg->bss->ssid.wep.len[i];
			if (nme_wep->len[i] != 0 && nme_wep->len[i] <= 16) {
				os_memcpy(nme_wep->key[i],
					hapd_cfg->bss->ssid.wep.key[i],
					hapd_cfg->bss->ssid.wep.len[i]);
			}
		}
	}

	if (csr_is_config_set(SHIM_CONFIG_AUTH_TYPE))
		select_auth_type(hapd_cfg, nme_cfg);

	if (csr_is_config_set(SHIM_CONFIG_PREAMBLE)) {
		nme_cfg->preamble_short_long = hapd_cfg->preamble;
		wpa_printf(MSG_DEBUG, "preamble=%d",
					nme_cfg->preamble_short_long);
	}

	if (csr_is_config_set(SHIM_CONFIG_HW_MODE))
		select_phy_support(hapd_cfg, nme_cfg);

	if (csr_is_config_set(SHIM_CONFIG_WPA)) {
		if (hapd_cfg->bss->wpa == WPA_PROTO_WPA) {
			nme_cfg->ap_credentials.ap_pers.auth_support_mask =
							AP_AUTH_SUPPORT_WPA;
		} else {
			nme_cfg->ap_credentials.ap_pers.auth_support_mask =
							AP_AUTH_SUPPORT_WPA2;
		}

		if (csr_is_config_set(SHIM_CONFIG_PASSPHRASE)) {
			nme_cfg->ap_credentials.ap_pers.psk_passphrase =
						AP_CREDENTIAL_PASSPHRASE;

			os_memcpy(nme_cfg->ap_credentials.ap_pers.
			auh_pers_credential_type.ap_passphrase.passphrase,
				hapd_cfg->bss->ssid.wpa_passphrase,
				os_strlen(hapd_cfg->bss->ssid.wpa_passphrase));
		} else {
			nme_cfg->ap_credentials.ap_pers.psk_passphrase =
							AP_CREDENTIAL_PSK;
			os_memcpy(nme_cfg->ap_credentials.
				ap_pers.auh_pers_credential_type.ap_psk.psk,
				hapd_cfg->bss->ssid.wpa_psk->psk, PMK_LEN);
		}
	}

	if (csr_is_config_set(SHIM_CONFIG_WAPI)) {
			nme_cfg->ap_credentials.ap_pers.auth_support_mask =
							AP_AUTH_SUPPORT_WAPI;

		if (csr_is_config_set(SHIM_CONFIG_WAPI_PASSPHRASE)) {
			nme_cfg->ap_credentials.ap_pers.psk_passphrase =
						AP_CREDENTIAL_PASSPHRASE;

			os_memcpy(nme_cfg->ap_credentials.ap_pers.
			auh_pers_credential_type.ap_passphrase.passphrase,
				hapd_cfg->bss->ssid.wapi_passphrase,
				os_strlen(hapd_cfg->bss->ssid.wapi_passphrase));
		} else {
			nme_cfg->ap_credentials.ap_pers.psk_passphrase =
							AP_CREDENTIAL_PSK;
			os_memcpy(nme_cfg->ap_credentials.
				ap_pers.auh_pers_credential_type.ap_psk.psk,
				hapd_cfg->bss->ssid.wapi_psk->psk, PMK_LEN);
		}
	}

	if (csr_is_config_set(SHIM_CONFIG_MAX_NUM_STA)) {
		nme_cfg->max_num_sta = hapd_cfg->bss->max_num_sta;
		wpa_printf(MSG_DEBUG, "max_num_sta=%d", nme_cfg->max_num_sta);
	}

	if (csr_is_config_set(SHIM_CONFIG_WPA_PAIRWISE)) {

		if (hapd_cfg->bss->wpa_pairwise & WPA_CIPHER_TKIP) {
			nme_cfg->ap_credentials.ap_pers.
				auh_pers_credential_type.
				ap_passphrase.encryption_mode |=
						AP_ENCRYPTION_MODE_TKIP;
		}
		if (hapd_cfg->bss->wpa_pairwise & WPA_CIPHER_CCMP) {
			nme_cfg->ap_credentials.ap_pers.
				auh_pers_credential_type.
				ap_passphrase.encryption_mode |=
						AP_ENCRYPTION_MODE_CCMP;
		}
	}

	if (csr_is_config_set(SHIM_CONFIG_WAPI_PAIRWISE)
			&& (hapd_cfg->bss->wapi_pairwise & WPA_CIPHER_SMS4)) {
			nme_cfg->ap_credentials.ap_pers.
				auh_pers_credential_type.
				ap_passphrase.encryption_mode |=
						AP_ENCRYPTION_MODE_SMS4;
	}

	if (csr_is_config_set(SHIM_CONFIG_WMM_ENABLED)) {
		nme_cfg->wmm_enabled = hapd_cfg->bss->wmm_enabled;
		wpa_printf(MSG_DEBUG, "wmm_enabled=%d", nme_cfg->wmm_enabled);
	}

	if (csr_is_config_set(SHIM_CONFIG_WMM_UAPSD)) {
		nme_cfg->wmm_uapsd = hapd_cfg->bss->wmm_uapsd;
		wpa_printf(MSG_DEBUG, "wmm_uapsd=%d", nme_cfg->wmm_uapsd);
	}

	if (csr_is_config_set(SHIM_CONFIG_MACACL)) {
		nme_cfg->macaddr_acl.macaddr_acl = hapd_cfg->bss->macaddr_acl;

		if (nme_cfg->macaddr_acl.macaddr_acl == ACCEPT_UNLESS_DENIED) {
			nme_cfg->macaddr_acl.num_of_sta =
						hapd_cfg->bss->num_deny_mac;
			n_mac = hapd_cfg->bss->deny_mac;
		} else if (nme_cfg->macaddr_acl.macaddr_acl ==
							DENY_UNLESS_ACCEPTED) {
			nme_cfg->macaddr_acl.num_of_sta =
						hapd_cfg->bss->num_accept_mac;
			n_mac = hapd_cfg->bss->accept_mac;
		} else {
			/* USE_EXTERNAL_RADIUS_AUTH not supported */
			nme_cfg->macaddr_acl.num_of_sta = 0;
			n_mac = NULL;
		}

		if (nme_cfg->macaddr_acl.num_of_sta >
				sizeof(nme_cfg->macaddr_acl.macaddrs) / 6) {
			nme_cfg->macaddr_acl.num_of_sta =
				sizeof(nme_cfg->macaddr_acl.macaddrs) / 6;
		}

		os_memset(nme_cfg->macaddr_acl.macaddrs, 0,
					sizeof(nme_cfg->macaddr_acl.macaddrs));

		for (i = index = 0; i < nme_cfg->macaddr_acl.num_of_sta; i++) {
			os_memcpy(nme_cfg->macaddr_acl.macaddrs+index,
							n_mac->addr, 6);

			index += 6;
			n_mac++;
		}
	}

	if (csr_is_config_set(SHIM_CONFIG_WMM_AC_PARAMS)) {
		os_memcpy(&nme_cfg->wmm_ac_params, &hapd_cfg->wmm_ac_params,
				sizeof(nme_cfg->wmm_ac_params));
	}

	if (csr_is_config_set(SHIM_CONFIG_IEEE80211N)) {
		nme_cfg->ieee80211n = hapd_cfg->ieee80211n;
	}

	if (csr_is_config_set(SHIM_CONFIG_HT_CAPAB)) {
		nme_cfg->ht_capab = hapd_cfg->ht_capab;
	}

	if (csr_is_config_set(SHIM_CONFIG_REQUIRE_HT)) {
		nme_cfg->require_ht = hapd_cfg->require_ht;
	}

	if (csr_is_config_set(SHIM_CONFIG_IGNORE_BROADCAST_SSID)) {
		if (hapd_cfg->bss->ignore_broadcast_ssid >= 0 &&
			hapd_cfg->bss->ignore_broadcast_ssid <= 2) {
			nme_cfg->cloak_ssid =
					hapd_cfg->bss->ignore_broadcast_ssid;
		}
	}
#ifdef CONFIG_WPS
	if (csr_is_config_set(SHIM_CONFIG_WPS)) {
		nme_cfg->wps.wps_state = hapd_cfg->bss->wps_state;
	}

	if (nme_cfg->wps.wps_state) {
		/* Only if WPS is enabled bring in the WPS configurations */
#ifdef CONFIG_WPS2
		nme_cfg->wps.wps_version = 2;
#else
		nme_cfg->wps.wps_version = 1;
#endif
		nme_cfg->wps.wps_rf_band = hapd_cfg->bss->wps_rf_bands;
		nme_cfg->wps.ap_setup_locked = hapd_cfg->bss->ap_setup_locked;

		os_memcpy(nme_cfg->wps.uuid, hapd_cfg->bss->uuid,
						sizeof(nme_cfg->wps.uuid));
		if (hapd_cfg->bss->device_name) {
			os_strncpy((char *)nme_cfg->wps.device_name,
				hapd_cfg->bss->device_name,
				sizeof(nme_cfg->wps.device_name) - 1);
		}

		if (hapd_cfg->bss->manufacturer) {
			os_strncpy((char *)nme_cfg->wps.manufacturer,
				hapd_cfg->bss->manufacturer,
				sizeof(nme_cfg->wps.manufacturer) - 1);
		}

		if (hapd_cfg->bss->model_name) {
			os_strncpy((char *)nme_cfg->wps.model_name,
				hapd_cfg->bss->model_name,
				sizeof(nme_cfg->wps.model_name) - 1);
		}

		if (hapd_cfg->bss->model_number) {
			os_strncpy((char *)nme_cfg->wps.model_number,
				hapd_cfg->bss->model_number,
				sizeof(nme_cfg->wps.model_number) - 1);
		}

		if (hapd_cfg->bss->serial_number) {
			os_strncpy((char *)nme_cfg->wps.serial_number,
				hapd_cfg->bss->serial_number,
				sizeof(nme_cfg->wps.serial_number) - 1);
		}

		os_memcpy(nme_cfg->wps.primary_device_type,
				hapd_cfg->bss->device_type,
				sizeof(nme_cfg->wps.primary_device_type));

		/*
		Not available in hostapd.
		os_memcpy(nme_cfg->wps.secondary_device_type,
				hapd_cfg->bss->secondary_device_type,
				sizeof(nme_cfg->wps.secondary_device_type));
		*/

		os_memcpy(nme_cfg->wps.os_version, hapd_cfg->bss->os_version,
				sizeof(nme_cfg->wps.os_version));

		if (hapd_cfg->bss->config_methods) {
			os_strncpy((char *)nme_cfg->wps.config_methods,
				hapd_cfg->bss->config_methods,
				sizeof(nme_cfg->wps.config_methods));
		}

		if (hapd_cfg->bss->ap_pin) {
			os_strncpy((char *)nme_cfg->wps.ap_pin,
				hapd_cfg->bss->ap_pin,
				sizeof(nme_cfg->wps.ap_pin));
		}
	}
#endif /* CONFIG_WPS */

	if (csr_is_config_set(SHIM_CONFIG_WPA_GROUP_REKEY)) {
        nme_cfg->wpa_group_rekey = hapd_cfg->bss->wpa_group_rekey;
    }

	os_memcpy(&nme_cfg->config_set, &csr_config_set,
					sizeof(nme_cfg->config_set));

	for (i = 0; i < sizeof(nme_cfg->config_set); i++) {
		wpa_printf(MSG_DEBUG, "config_is_set[%d]=%d", i,
						nme_cfg->config_set[i]);
	}
#ifdef CONFIG_CSR_SHIM_DFS
    if (csr_is_config_set(SHIM_CONFIG_CSR_RADAR_TEST)) {
        nme_cfg->csr_radar_test = hapd_cfg->csr_radar_test;
        wpa_printf(MSG_DEBUG, "csr_radar_test=%d", nme_cfg->csr_radar_test);
    }

    if (csr_is_config_set(SHIM_CONFIG_CSR_DFS_NOP_TEST_PERIOD)) {
        nme_cfg->csr_dfs_nop_test_period = hapd_cfg->csr_dfs_nop_test_period;
        wpa_printf(MSG_DEBUG, "csr_dfs_nop_test_period=%d", nme_cfg->csr_dfs_nop_test_period);
    }

    if (csr_is_config_set(SHIM_CONFIG_CSR_DFS_CHANNEL_SEL_FLAGS)) {
        nme_cfg->csr_dfs_channel_sel_flag = hapd_cfg->csr_dfs_channel_sel_flag;
        wpa_printf(MSG_DEBUG, "csr_dfs_channel_sel_flag=%d", nme_cfg->csr_dfs_channel_sel_flag);
    }
#endif /* CONFIG_CSR_SHIM_DFS */
	return 0;
}

int sta_deauth_cb(char *mactxt)
{
	int ret = -1;
	char *macadr = NULL;
	deauth_signal *signal_send = NULL;

	macadr = (char *)os_zalloc(MAC_ADDR_LENGTH);
	if (macadr == NULL) {
		wpa_printf(MSG_ERROR, "%s ERROR: os_zalloc (macadr)!",
								__FUNCTION__);
		goto fail;
	}

	signal_send = os_zalloc(sizeof(deauth_signal));
	if (signal_send == NULL) {
		wpa_printf(MSG_ERROR, "%s ERROR: os_zalloc (signal_send)!",
								__FUNCTION__);
		goto fail;
	}

	os_memcpy(macadr, mactxt, MAC_ADDR_LENGTH);
	stringToMac32(signal_send->addr, mactxt);

	signal_send->type = HOSTAPD_DEAUTH;

	if (hostapd_shim_send((char *)signal_send, sizeof(deauth_signal)))
		goto fail;

	ret = 0;

fail:
	if (macadr)
		os_free(macadr);
	if (signal_send)
		os_free(signal_send);

	return ret;
}

int wps_pbc_cb(void)
{
	int ret;
	wps_signal *signal_wps;

	signal_wps = os_zalloc(sizeof(wps_signal));
	if (signal_wps == NULL) {
		wpa_printf(MSG_ERROR, "%s ERROR: os_zalloc!", __FUNCTION__);
		return -1;
	}

	signal_wps->type = HOSTAPD_WPS_PBC;
	ret = hostapd_shim_send((char *)signal_wps, sizeof(wps_signal));

	os_free(signal_wps);

	return ret;
}

int wps_pin_cb(char *pin)
{
	int ret;
	wps_signal *signal_wps;

	signal_wps = (wps_signal *)os_zalloc(sizeof(wps_signal));
	if (signal_wps == NULL) {
		wpa_printf(MSG_ERROR, "%s ERROR: os_zalloc!", __FUNCTION__);
		return -1;
	}

	signal_wps->type = HOSTAPD_WPS_PIN;
	memcpy(signal_wps->pin, pin, 8);

	ret = hostapd_shim_send((char *)signal_wps, sizeof(wps_signal));

	os_free(signal_wps);

	return ret;
}

static int nme_reload_config(nme_data_t *nme_conf)
{
	struct hostapd_config *hapd;

	os_memset(csr_config_set, 0, sizeof(csr_config_set));

	hapd = hostapd_config_read(nme_conf->iface_path);
	if (hapd == NULL) {
		wpa_printf(MSG_ERROR, "%s ERROR: Failed to read config file!",
								__FUNCTION__);
		return -1;
	}

	if (hostapd_to_nme_config(hapd, nme_conf->hapd_nme_cfg)) {
		wpa_printf(MSG_ERROR, "%s ERROR Converting hostapd config to "
				"NME config!", __FUNCTION__);
	}

	hostapd_config_free(hapd);

	return 0;
}

static void nme_ctrl_iface_receive(int sock_id, void *ctrl_data, void *userdata)
{
	nme_data_t *nme_ctrl_data = ctrl_data;
	hostapd_nme_config *nmecfg = nme_ctrl_data->hapd_nme_cfg;
	int res;
	int cmd_len = 0;
	char *reply;
	int reply_size = 256;
	int reply_len = 0;
	int level = MSG_DEBUG;
	static struct sockaddr_un from;
	socklen_t fromlen = sizeof(from);

	os_memset(nmecfg->cmd, 0, sizeof(nmecfg->cmd));

	res = recvfrom(nme_ctrl_data->control_socket, nmecfg->cmd,
					sizeof(nmecfg->cmd) - 1, 0,
					(struct sockaddr *)&from, &fromlen);

	if (res < 0) {
		perror("recvfrom(ctrl_iface)");
		return;
	}

	nmecfg->cmd[res] = '\0';
	if (os_strcmp(nmecfg->cmd, "PING") == 0) {
		level = MSG_EXCESSIVE;
	}

	wpa_hexdump_ascii(level, "RX ctrl_iface", (u8 *)nmecfg->cmd, res);

	reply = os_malloc(reply_size);
	if (reply == NULL) {
		sendto(sock_id, "FAIL\n", 5, 0, (struct sockaddr *)&from,
								fromlen);
		return;
	}

	os_memset(reply, 0, reply_size);

	os_strncpy(reply, "OK\n", reply_size);
	reply_len = 3;

	if ((os_strcmp(nmecfg->cmd, "PING") == 0)
			|| (os_strcmp(nmecfg->cmd, "BSS-STOP") == 0)
			|| (os_strcmp(nmecfg->cmd, "GET_CONFIG") == 0)
#ifdef CONFIG_WPS
			|| (os_strcmp(nmecfg->cmd, "WPS_PBC") == 0)
			|| (os_strncmp(nmecfg->cmd, "WPS_PIN ", 8) == 0)
#endif
			|| (os_strncmp(nmecfg->cmd, "DEAUTHENTICATE ", 15) == 0)
			|| (os_strncmp(nmecfg->cmd, "LEVEL ", 6) == 0)
			|| (os_strncmp(nmecfg->cmd, "BLACKLIST ", 10) == 0)
			) {
		cmd_len = os_strlen(nmecfg->cmd);
	} else if (os_strcmp(nmecfg->cmd, "ATTACH") == 0) {
		nme_ctrl_iface_attach(nme_ctrl_data, &from, fromlen);
		cmd_len = os_strlen(nmecfg->cmd);
	} else if (os_strcmp(nmecfg->cmd, "DETACH") == 0) {
		nme_ctrl_iface_detach(nme_ctrl_data, &from, fromlen);
		cmd_len = os_strlen(nmecfg->cmd);
	} else if (os_strcmp(nmecfg->cmd, "BSS-START") == 0 ||
				os_strcmp(nmecfg->cmd, "RECONFIGURE") == 0) {
		if (nme_reload_config(nme_ctrl_data)) {
			reply_len = -1;
		} else {
			/* nmecfg->cmd got cleared in the reload */
			os_strncpy(nmecfg->cmd, "BSS-START",
							sizeof(nmecfg->cmd));
			cmd_len = sizeof(hostapd_nme_config);
		}
#ifdef CONFIG_CSR_SHIM_DFS
    } else if (os_strcmp(nmecfg->cmd, "CLEAR_NOL") == 0) {
        cmd_len = os_strlen(nmecfg->cmd);
    } else if (os_strcmp(nmecfg->cmd, "GET_CHANNEL_LIST") == 0) {
        reply_size = 512;
        reply = os_realloc(reply, reply_size);
        os_memset(reply, 0, reply_size);
        os_strncpy(reply, "OK\n", reply_size);
        reply_len = 3;
        cmd_len = os_strlen(nmecfg->cmd);
    } else if (os_strcmp(nmecfg->cmd, "GET_RADAR_COUNT") == 0) {
        cmd_len = os_strlen(nmecfg->cmd);
#endif /* CONFIG_CSR_SHIM_DFS */
	} else {
		os_memcpy(reply, "UNKNOWN COMMAND\n", 16);
		reply_len = 16;
	}

	if (cmd_len > 0) {
		reply_len = -1;
		/* Forward the command to Nme via Shim */
		wpa_printf(MSG_DEBUG, "Sending cmd %s, cmdlen=%d to shim",
							nmecfg->cmd, cmd_len);

		hostapd_shim_send(nmecfg->cmd, cmd_len);

		/* Receive the Nme response via Shim */
		reply_len = hostapd_shim_recv_resp(nme_ctrl_data, reply,
								reply_size);

		if (reply_len <= 0) {
			wpa_printf(MSG_DEBUG, "No SHIM Reply: %d", reply_len);
		} else {
			wpa_printf(MSG_DEBUG, "SHIM Response: %s", reply);
		}
	}

	if (reply_len < 0) {
		os_memcpy(reply, "FAIL\n", 5);
		reply_len = 5;
	}

	wpa_printf(MSG_DEBUG, "Response to hostapd_cli (%d): %s",
							sock_id, reply);

	sendto(sock_id, reply, reply_len, 0, (struct sockaddr *)&from, fromlen);
	os_free(reply);

	return;
}

int shim_interface_init(nme_data_t *nmemsg)
{
	struct sockaddr_un cli;

	socket_fd = socket(PF_UNIX, SOCK_STREAM, 0);
	if (socket_fd < 0) {
		perror("socket failed");
		return -1;
	}

	os_memset(&cli, 0, sizeof(cli));
	cli.sun_family = AF_UNIX;
	os_snprintf(cli.sun_path, sizeof(cli.sun_path), "%s",
							CSR_SHIM_AP_SOCKET);

	if (connect(socket_fd, (struct sockaddr *)&cli, sizeof(cli)) < 0) {
		perror("connection failed");
		close(socket_fd);
		return -1;
	}

	nmemsg->hostpad_send_nme = hostapd_shim_send;

	wpa_printf(MSG_INFO, "Connected to CSR AP SHIM\n");

	eloop_register_read_sock(socket_fd, csr_hostapd_shim_receive, nmemsg,
									NULL);

	eloop_unregister_read_sock(nmemsg->control_socket);
	eloop_register_read_sock(nmemsg->control_socket, nme_ctrl_iface_receive,
								nmemsg, NULL);

	return 0;
}
