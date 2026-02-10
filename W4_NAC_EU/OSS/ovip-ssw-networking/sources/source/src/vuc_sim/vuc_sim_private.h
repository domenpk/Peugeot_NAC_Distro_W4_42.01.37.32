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

#ifndef _VUC_SIM_PRIVATE_H_
#define _VUC_SIM_PRIVATE_H_

#define KMOD_TRACING_ON 1

#include <linux/kmod_tracing.h>

#define VUC_SIM_W        KERN_WARNING"vuc_sim: "
#define VUC_SIM_I        KERN_INFO"vuc_sim: "
#define VUC_SIM_E		 KERN_ERR"vuc_sim: "


/****************************************************************************
 * Function : vuc_sim_get_fops
 *--------------------------------------------------------------------------
 * Description : function to get a pointer to the file operation structure
 * --------------------------------------------------------------------------
 * IN   : none
 * OUT  : retVal => pointer to file operation structure, (NULL) otherwise
 ***************************************************************************/
const struct file_operations * vuc_sim_get_fops(void);

#endif /* _VUC_SIM_PRIVATE_H_ */
