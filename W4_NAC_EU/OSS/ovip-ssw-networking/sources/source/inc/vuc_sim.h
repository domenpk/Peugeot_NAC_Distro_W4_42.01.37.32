/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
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

#ifndef _VUC_SIM_H_
#define _VUC_SIM_H_


/****************************************************************************
 * Function : sim_vuc_init
 *--------------------------------------------------------------------------
 * Description : Initialization function for the VUC simulation device
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => Zero indicates success, negative number error
 ***************************************************************************/
int __init sim_vuc_init(void);

/****************************************************************************
 * Function : sim_vuc_exit
 *--------------------------------------------------------------------------
 * Description : Deinitialization function for the VUC simulation device
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => None
 ***************************************************************************/
void sim_vuc_exit(void);

#endif /* _VUC_SIM_H_ */
