/*
 *       Copyright (c) Continental AG and subsidiaries 2010.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#ifndef _CONTI_DBG_H
#define _CONTI_DBG_H

#include <linux/module.h>
#include <linux/kernel.h>

#ifdef CONFIG_CONTI_DEBUG

#ifdef CONFIG_CONTI_DEBUG_SYNCED
extern bool rtp_admin_get_sync_state(void);
#endif
/*#define spr_err (...) if (rtp_admin_get_sync_state()) pr_err(...);
#else
#define spr_err (mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
*/
#ifdef CONFIG_CONTI_DEBUG_CRIT
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_crit(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_crit(mod_tag, msg, args...) pr_crit("C/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_crit(mod_tag, msg, args...) 
#endif

#ifdef CONFIG_CONTI_DEBUG_CRIT_PQMGR
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_crit_pqmgr(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_crit_pqmgr(mod_tag, msg, args...) pr_debug("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_crit_pqmgr(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_CRIT_RTP
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_crit_rtp(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_crit_rtp(mod_tag, msg, args...) pr_debug("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_crit_rtp(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_CRIT_SPI
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_crit_spi(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_crit_spi(mod_tag, msg, args...) pr_debug("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_crit_spi(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_EMERG
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_emerg(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_emerg(mod_tag, msg, args...) pr_emerg("M/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_emerg(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_ALERT
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_alert(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_alert(mod_tag, msg, args...) pr_alert("A/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_alert(mod_tag, msg, args...) 
#endif

#ifdef CONFIG_CONTI_DEBUG_ERR
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_err(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_err(mod_tag, msg, args...) pr_err("E/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_err(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_ERR_SPI
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_err_spi(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_err_spi(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_err_spi(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_ERR_RTP
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_err_rtp(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_err_rtp(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_err_rtp(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_ERR_PQMGR
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_err_pqmgr(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_err_pqmgr(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_err_pqmgr(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_ERR_STL
#define cdbg_err_stl(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_err_stl(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_WARN
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_warn(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_warn(mod_tag, msg, args...) pr_warning("W/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_warn(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_NOTICE
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_notice(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_notice(mod_tag, msg, args...) pr_notice("N/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_notice(mod_tag, msg, args...) 
#endif

#ifdef CONFIG_CONTI_DEBUG_INFO
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_info(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_info(mod_tag, msg, args...) pr_info("I/" mod_tag " (K): " msg "\n", ##args);
#endif
#else
#define cdbg_info(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_debug(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_debug(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_debug(mod_tag, msg, args...)
#endif
/*#define cdbg_debug(mod_tag, msg, args...) pr_notice("N/" mod_tag " (K): " msg "\n", ##args); // EMA20120411 */

#ifdef CONFIG_CONTI_DEBUG_DBG_PQMGR
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_pqmgr(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_pqmgr(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_pqmgr(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_PQMGR_RB
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_pqmgr_rb(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_pqmgr_rb(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_pqmgr_rb(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_RTP
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_rtp(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_rtp(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_rtp(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_RTP_ENC
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_rtp_enc(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_rtp_enc(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_rtp_enc(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_RTP_PARS
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_rtp_pars(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_rtp_pars(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_rtp_pars(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_SPI
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_spi(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_spi(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_spi(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_VUC
#ifdef CONFIG_CONTI_DEBUG_SYNCED
#define cdbg_dbg_vuc(mod_tag, msg, args...) if (rtp_admin_get_sync_state()) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_vuc(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#endif
#else
#define cdbg_dbg_vuc(mod_tag, msg, args...)
#endif

#ifdef CONFIG_CONTI_DEBUG_DBG_STL
#define cdbg_dbg_stl(mod_tag, msg, args...) pr_err("D/" mod_tag " (K): %s(): " msg "\n", __FUNCTION__, ##args);
#else
#define cdbg_dbg_stl(mod_tag, msg, args...)
#endif

#else

#include <inc/conti_dbg_none.h>
#endif

#endif
