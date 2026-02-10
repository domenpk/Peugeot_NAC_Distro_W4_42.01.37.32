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

#ifndef _CONTI_DBG_NONE_H_
#define _CONTI_DBG_NONE_H_

#ifdef cdbg_emerg
#undef cdbg_emerg
#endif

#ifdef cdbg_alert
#undef cdbg_alert
#endif

#ifdef cdbg_crit
#undef cdbg_crit
#endif

#ifdef cdbg_crit_spi
#undef cdbg_crit_spi
#endif

#ifdef cdbg_crit_rtp
#undef cdbg_crit_rtp
#endif

#ifdef cdbg_crit_pqmgr
#undef cdbg_crit_pqmgr
#endif

#ifdef cdbg_err
#undef cdbg_err
#endif

#ifdef cdbg_err_spi
#undef cdbg_err_spi
#endif

#ifdef cdbg_err_rtp
#undef cdbg_err_rtp
#endif

#ifdef cdbg_err_pqmgr
#undef cdbg_err_pqmgr
#endif

#ifdef cdbg_err_stl
#undef cdbg_err_stl
#endif

#ifdef cdbg_warn
#undef cdbg_warn
#endif

#ifdef cdbg_notice
#undef cdbg_notice
#endif

#ifdef cdbg_info
#undef cdbg_info
#endif

#ifdef cdbg_debug
#undef cdbg_debug
#endif


#ifdef cdbg_dbg_spi
#undef cdbg_dbg_spi
#endif

#ifdef cdbg_dbg_rtp
#undef cdbg_dbg_rtp
#endif

#ifdef cdbg_dbg_rtp_enc
#undef cdbg_dbg_rtp_enc
#endif

#ifdef cdbg_dbg_rtp_pars
#undef cdbg_dbg_rtp_pars
#endif

#ifdef cdbg_dbg_pqmgr
#undef cdbg_dbg_pqmgr
#endif

#ifdef cdbg_dbg_pqmgr_rb
#undef cdbg_dbg_pqmgr_rb
#endif

#ifdef cdbg_dbg_vuc
#undef cdbg_dbg_vuc
#endif

#ifdef cdbg_dbg_stl
#undef cdbg_dbg_stl
#endif

#ifdef cdbg_buffer_parser
#undef cdbg_buffer_parser
#endif

#define cdbg_emerg(mod_tag, msg, args...)
#define cdbg_alert(mod_tag, msg, args...) 
#define cdbg_crit(mod_tag, msg, args...) 
#define cdbg_crit_spi(mod_tag, msg, args...)
#define cdbg_crit_rtp(mod_tag, msg, args...)
#define cdbg_crit_pqmgr(mod_tag, msg, args...)
#define cdbg_err(mod_tag, msg, args...)
#define cdbg_err_spi(mod_tag, msg, args...)
#define cdbg_err_rtp(mod_tag, msg, args...)
#define cdbg_err_pqmgr(mod_tag, msg, args...)
#define cdbg_err_stl(mod_tag, msg, args...)
#define cdbg_warn(mod_tag, msg, args...)
#define cdbg_notice(mod_tag, msg, args...) 
#define cdbg_info(mod_tag, msg, args...)
#define cdbg_debug(mod_tag, msg, args...)
#define cdbg_dbg_spi(mod_tag, msg, args...)
#define cdbg_dbg_rtp(mod_tag, msg, args...)
#define cdbg_dbg_rtp_enc(mod_tag, msg, args...)
#define cdbg_dbg_rtp_pars(mod_tag, msg, args...)
#define cdbg_dbg_pqmgr(mod_tag, msg, args...)
#define cdbg_dbg_pqmgr_rb(mod_tag, msg, args...)
#define cdbg_dbg_vuc(mod_tag, msg, args...)
#define cdbg_dbg_stl(mod_tag, msg, args...)
#define cdbg_buffer_parser(args...) 
#endif


