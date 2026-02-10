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

 /**
 *  History:
 *  Date            Author                  Reason
 *  28.11.2014      Stefan Bursuc         Creation
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/poll.h>

#include "vuc_sim_private.h"


/******************
 * DEFINES
 ******************/
#define SIM_VUC_CLASS_NAME	"vuc_sim"
#define DEV_BIN_MAX_MINOR 1

/******************
 * PRIVATE DATA
 ******************/
static         dev_t     g_sim_vuc_dev;
static struct  cdev      g_sim_vuc_cdev;

static struct  class    *g_driver_class        = NULL;
static struct  device   *g_devhandle           = NULL;


/******************
 * PUBLIC FUNCTIONS
 ******************/
int __init      sim_vuc_init        (void);
void      sim_vuc_exit        (void);


/******************
 * PRIVATE FUNCTIONS
 ******************/
static int __init   sim_vuc_setup_dev_node      (void);
static int __init   sim_vuc_create_dev_node     (void);
static void         sim_vuc_destroy_dev_node    (void);


/****************************************************************************
 * Function : sim_vuc_init
 *--------------------------------------------------------------------------
 * Description : Initialization function for the VUC simulation device
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => Zero indicates success, negative number error
 ***************************************************************************/
int __init sim_vuc_init(void)
{
    int rc = 0;

    rc = sim_vuc_setup_dev_node();
    if( rc < 0 )
    {
        kmod_trace(VUC_SIM_E"Cannot setup device node,exiting!\n");
    }
    else
    {
        rc = sim_vuc_create_dev_node();
        if( rc < 0 )
        {
            kmod_trace(VUC_SIM_E"Cannot create device node,exiting!\n");
        }
    }

    return rc;
}

/****************************************************************************
 * Function : sim_vuc_exit
 *--------------------------------------------------------------------------
 * Description : Deinitialization function for the VUC simulation device
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => None
 ***************************************************************************/
void sim_vuc_exit(void)
{
    kmod_trace(VUC_SIM_I"Exit vuc_sim");

    sim_vuc_destroy_dev_node();
}

/*! \fn int __init sim_vuc_setup_dev_node(void)
    \brief Creates the class and character device node
    \retval Zero indicates success, negative number error
 */

/****************************************************************************
 * Function : sim_vuc_setup_dev_node
 *--------------------------------------------------------------------------
 * Description : Creates the class and character device node
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => Zero indicates success, negative number error
 ***************************************************************************/
static int __init sim_vuc_setup_dev_node(void)
{
    int rc = 0;
    struct file_operations const* file_ops = NULL;

    g_driver_class = class_create( THIS_MODULE, SIM_VUC_CLASS_NAME );
    if (IS_ERR(g_driver_class))
    {
        kmod_trace(VUC_SIM_E"Error creating class!\n");
        rc = PTR_ERR(g_driver_class);
    }
    else
    {
        rc = alloc_chrdev_region(&g_sim_vuc_dev, 0, DEV_BIN_MAX_MINOR, SIM_VUC_CLASS_NAME);
        if (rc < 0)
        {
            kmod_trace(VUC_SIM_E"Error allocating region, error = %d!\n",rc);
            class_destroy(g_driver_class);
            g_driver_class = NULL;
        }
        else
        {
            file_ops = vuc_sim_get_fops();
            if(NULL == file_ops)
            {
                kmod_trace(VUC_SIM_E"Error file_ops in NULL!\n");
                rc = -1;
            }
            else
            {
                cdev_init(&g_sim_vuc_cdev, file_ops);
                g_sim_vuc_cdev.owner = THIS_MODULE;

                rc = cdev_add(&g_sim_vuc_cdev, g_sim_vuc_dev, DEV_BIN_MAX_MINOR);
                if (rc < 0)
                {
                    kmod_trace(VUC_SIM_E"Error adding cdev, error = %d!\n",rc);
                    unregister_chrdev_region(g_sim_vuc_dev, DEV_BIN_MAX_MINOR);
                    class_destroy(g_driver_class);
                    g_driver_class = NULL;
                }
                else
                {
                    kmod_trace(VUC_SIM_I"Device node allocated successfully!\n");
                }
            }
        }
    }

    return rc;
}

/****************************************************************************
 * Function : sim_vuc_create_dev_node
 *--------------------------------------------------------------------------
 * Description : Creates the device used by user mode applications to communicate with the driver
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => None
 ***************************************************************************/
static int __init sim_vuc_create_dev_node(void)
{
    int rc = 0;

    g_devhandle = device_create(g_driver_class, NULL, MKDEV(MAJOR(g_sim_vuc_dev), 0), NULL, "%s", SIM_VUC_CLASS_NAME);
    if (IS_ERR(g_devhandle))
    {
        kmod_trace(VUC_SIM_E"Cannot create device!\n");
        g_devhandle = NULL;
        rc = -1;
    }
    else
    {
        kmod_trace(VUC_SIM_I"Created successfully the device\n");
    }
    return rc;
}

/****************************************************************************
 * Function : sim_vuc_destroy_dev_node
 *--------------------------------------------------------------------------
 * Description : Cleanup function for the VUC simulation device
 * --------------------------------------------------------------------------
 * IN   : None
 * OUT  : retVal => None
 ***************************************************************************/
static void sim_vuc_destroy_dev_node(void)
{
    if((NULL != g_driver_class) && (NULL != g_devhandle))
    {
        device_destroy(g_driver_class, g_devhandle->devt);
    }

    unregister_chrdev_region(g_sim_vuc_dev, DEV_BIN_MAX_MINOR);
    cdev_del(&g_sim_vuc_cdev);

    if(NULL != g_driver_class)
    {
        class_destroy(g_driver_class);
    }

    g_devhandle = NULL;
    g_driver_class = NULL;
}
