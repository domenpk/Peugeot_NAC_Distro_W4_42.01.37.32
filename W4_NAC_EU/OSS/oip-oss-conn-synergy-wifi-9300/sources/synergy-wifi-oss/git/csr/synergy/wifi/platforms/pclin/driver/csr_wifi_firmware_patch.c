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
#include "csr_result.h"
#include "csr_wifi_firmware_patch.h"
#include "os_linux_priv.h"
#include "csr_pmem.h"

#include <linux/firmware.h>

#define UNIFI_MAX_FW_PATH_LEN       32


/*
 * ---------------------------------------------------------------------------
 *  uf_release_firmware
 *
 *      Release specific buffer used to store firmware
 *
 *  Arguments:
 *      priv            Pointer to OS private struct.
 *      to_free         Pointer to specific buffer to release
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
static int uf_release_firmware(os_linux_priv_t *os_linux, const struct firmware *to_free)
{
    if (to_free != NULL)
    {
        release_firmware(to_free);
    }

    return 0;
}

CsrResult CsrWifiFirmwarePatchAcquire(void *osLayerContext, CsrUint32 fwBuild, CsrSize *length, CsrUint8 **firmware)
{
    os_linux_priv_t *os_linux = NULL;
    const struct firmware *fw_entry;
    int postfix;
    char fw_name[UNIFI_MAX_FW_PATH_LEN];
    int r;

    if (osLayerContext == NULL)
    {
        return CSR_RESULT_FAILURE;
    }

    os_linux = (os_linux_priv_t *) osLayerContext;

    if (os_linux->unifi_device == NULL)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: NULL unifi_device context\n", os_linux ? os_linux->instance : 0));
        return CSR_RESULT_FAILURE;
    }

    postfix = os_linux->instance;
    scnprintf(fw_name, UNIFI_MAX_FW_PATH_LEN, "unifi-sdio-%d/%s",
              postfix, "sta.xbv");
    r = request_firmware(&fw_entry, fw_name, os_linux->unifi_device);
    if (r == 0)
    {
        *length = fw_entry->size;
        *firmware = CsrPmemAlloc(*length);
        memcpy(*firmware, fw_entry->data, *length);

        r = uf_release_firmware(os_linux, fw_entry);
        if (r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: Failed to free firmware structure\n",
                                   os_linux ? os_linux->instance : 0));
            return CSR_RESULT_FAILURE;
        }
    }
    else
    {
        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_UDBG1, "unifi%d: Firmware file not available\n",
                           os_linux ? os_linux->instance : 0));

        /* Still have to release firmware since the request_firmware call registers various things */
        r = uf_release_firmware(os_linux, fw_entry);
        if (r)
        {
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID, CSR_WIFI_HIP_LOG_DEF, "unifi%d: Failed to release firmware\n",
                                   os_linux ? os_linux->instance : 0));
            return CSR_RESULT_FAILURE;
        }

        return CSR_RESULT_FAILURE;
    }

    return CSR_RESULT_SUCCESS;
}

#define UNIFIHELPER_INIT_MODE_SMEEMB    0
#define UNIFIHELPER_INIT_MODE_SMEUSER   2
#define UNIFIHELPER_INIT_MODE_NATIVE    1

/*
 * ---------------------------------------------------------------------------
 *  uf_run_unifihelper_cleanup
 *
 *      Function used to deallocate argv in the sp_info structure.
 *
 *  Arguments:
 *      sp_info         Pointer to structure allocated by call_usermodehelper_setup().
 *
 *  Returns:
 *      None.
 * ---------------------------------------------------------------------------
 */
#if (LINUX_VERSION_CODE < KERNEL_VERSION(2, 6, 34) || defined(CSR_WIFI_DRIVER_COMPAT_OLD_USERMODEHELPER_API)) && !defined(CSR_WIFI_DRIVER_COMPAT_NEW_USERMODEHELPER_API)
static void uf_run_unifihelper_cleanup(char **argv, char **envp)
{
    if (!argv)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi: uf_run_unifihelper_cleanup: argv is null"));
        return;
    }
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                       "unifi: uf_run_unifihelper_cleanup: 0x%p\n", argv));
    argv_free(argv);
}

#else
static void uf_run_unifihelper_cleanup(struct subprocess_info *sp_info)
{
    if (!sp_info)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi: uf_run_unifihelper_cleanup: sp_info is null"));
        return;
    }
    if (!sp_info->argv)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi: uf_run_unifihelper_cleanup: argv is null"));
        return;
    }
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                       "unifi: uf_run_unifihelper_cleanup: 0x%p\n", sp_info->argv));
    argv_free(sp_info->argv);
}

#endif
/*
 * ---------------------------------------------------------------------------
 *  uf_run_unifihelper
 *
 *      Ask userspace to send us firmware for download by running
 *      '/usr/sbin/unififw'.
 *      The same script starts the SME userspace application.
 *      Derived from net_run_sbin_hotplug().
 *
 *  Arguments:
 *      priv            Pointer to OS private struct.
 *
 *  Returns:
 *      zero success, negative otherwise.
 * ---------------------------------------------------------------------------
 */
int uf_run_unifihelper(os_linux_priv_t *priv, CsrBool coredump)
{
#if (defined (CONFIG_HOTPLUG) || (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 13, 0)))
    char *prog; 
#if 0
    struct timeval tv;
    struct tm      datetime;
    char *coredump_arg = "-subsys WLAN";
    char           *filename = "coredump.xcd";
    char           *path = "/home/";
#endif
#if (defined CSR_SME_USERSPACE)
    int user = UNIFIHELPER_INIT_MODE_SMEUSER;
#else
    int user = UNIFIHELPER_INIT_MODE_NATIVE;
#endif /* CSR_SME_USERSPACE */

    const int exec_string_buffer_len = 512;
    int exec_string_args = 3;
    char **argv;
    static char *envp[] = {"HOME=/", "PATH=/sbin:/bin:/usr/sbin:/usr/bin", NULL};
    char argv_str[exec_string_buffer_len];
    int argc, r, len;
  	/*char           filename_str[exec_string_buffer_len];*/


#if (defined CSR_SME_USERSPACE) && (!defined CSR_SUPPORT_WEXT)
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                       "unifi%d: SME userspace build: run unifi_helper manually\n", priv ? priv->instance : 0));
    return 0;
#endif

    if (coredump == TRUE)
    {
#if 0
        prog = "/usr/bin/coredump";
        exec_string_args = 4;
#endif
    }
    else
    {
        prog = "/usr/sbin/unififw";
    }

    if (!coredump)
    {
        /* Helper was disabled via module parameter */
        if (no_helper)
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                        "unifi%d: Run userspace helper manually\n", priv ? priv->instance : 0));
            return 0;
        }

        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                    "unifi%d: starting %s\n", priv ? priv->instance : 0,  prog));

        len = snprintf(argv_str, exec_string_buffer_len, "%s %d %d", prog, priv->instance, user);
        if (len >= exec_string_buffer_len)
        {
            /* snprintf() returns a value of buffer size of greater if it had to truncate the format string. */
            CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                        "unifi%d: exec string buffer insufficient (buffer size=%d, actual string=%d)\n", priv->instance, exec_string_buffer_len, len));
            return -1;
        }
    }
#if 0
    else
    {
        do_gettimeofday(&tv);
        time_to_tm(tv.tv_sec, 0, &datetime);

        snprintf(filename_str, exec_string_buffer_len, "%s %s %s%d_%s", prog, coredump_arg,
                path, datetime.tm_sec, filename);

        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                          "%s, prog location: %s, coredump file: %s %d", __func__, prog, filename_str, datetime.tm_sec));

        CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1," time sec %d",
                          datetime.tm_sec));
        len = snprintf(argv_str, exec_string_buffer_len, "%s", filename_str);
        if (len >= exec_string_buffer_len) {
            /* snprintf() returns a value of buffer size of greater if it had to truncate the format string. */
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1, 
              "hydra: %s, exec string buffer insufficient (buffer size=%d, actual string=%d)\n", __func__, exec_string_buffer_len, len));
            return -1;
        }
    }
#endif
    /* Kernel library function argv_split() will allocate memory for argv. */
    argc = 0;
    argv = argv_split(GFP_ATOMIC, argv_str, &argc);
    if (!argv)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: failed to allocate argv for userspace helper\n", priv->instance));
        return -1;
    }
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                       "unifi: argv allocated 0x%p\n", argv));
    /* Check the argument count - should be exec_string_args. */
    if (argc != exec_string_args)
    {
        CSR_LOG_TEXT_CRITICAL((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: exec string has the wrong number of arguments (has %d, should be %d\n", priv->instance, argc, exec_string_args));
        argv_free(argv);
        return -1;
    }
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG2,
                       "unifi%d: running %s %s %s\n", priv ? priv->instance : 0,  argv[0], argv[1], argv[2]));

    #if LINUX_VERSION_CODE < KERNEL_VERSION(3, 5, 0)
    {
        struct subprocess_info *sp_info;

        /* Allocate sp_info and initialise pointers to argv and envp. */
        sp_info = call_usermodehelper_setup(argv[0], argv, envp, GFP_KERNEL);
        if (!sp_info)
        {
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: call_usermodehelper_setup() failed\n", priv->instance));
            argv_free(argv);
            return -1;
        }
        /*
        * Set the cleanup function for the memory allocated for argv. This function
        * is called according to the UMH flag passed to call_usermodehelper_exec().
        * Note: The USE_OLD_USERMODEHELPER_API allows the configuration system to force
        * the driver to use the old api - this only appears to be necessary for patched
        * versions of 2.6.34 where the KERNEL_VERSION is not enough information to make
        * a decision.
        */
        #if (LINUX_VERSION_CODE < KERNEL_VERSION(2, 6, 34) || defined(CSR_WIFI_DRIVER_COMPAT_OLD_USERMODEHELPER_API)) && !defined(CSR_WIFI_DRIVER_COMPAT_NEW_USERMODEHELPER_API)
        call_usermodehelper_setcleanup(sp_info, uf_run_unifihelper_cleanup);
        #else
        call_usermodehelper_setfns(sp_info, NULL, uf_run_unifihelper_cleanup, NULL);
        #endif

        /*
        * Put sp_info into work queue for processing by khelper.
        * Beware that UMH_WAIT_EXEC means that the calling context
        * for this function will be blocked until the khelper thread
        * has successfully created a new thread for the execution
        * of the user space process. It does not mean that the calling
        * thread will be blocked until the user space process has actually
        * been executed.
        */
        r = call_usermodehelper_exec(sp_info, UMH_WAIT_EXEC);
        if (r != 0)
        {
            /*
            * call_usermodehelper_exec() will free sp_info and call any cleanup function
            * whether it succeeds or fails, so do not free argv.
            */
            CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_LOG_DEF,
                               "unifi%d: call_usermodehelper() failed with %d\n", priv->instance, r));
        }
    }
    #elif(LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	r = call_usermodehelper_fns(argv[0], argv, envp, UMH_WAIT_EXEC, NULL, uf_run_unifihelper_cleanup, NULL);
    #else  /* KERNEL_VERSION(3, 10, 0) */
    {
       struct subprocess_info *info;
       int wait = UMH_WAIT_EXEC;
       gfp_t gfp_mask = (wait == UMH_NO_WAIT) ? GFP_ATOMIC : GFP_KERNEL;

       info = call_usermodehelper_setup(argv[0], argv, envp, gfp_mask, NULL, uf_run_unifihelper_cleanup, NULL);
       if (info == NULL)
       return -ENOMEM;
       r = call_usermodehelper_exec(info, wait);
    }	

    #endif /* KERNEL_VERSION(3, 5, 0) */

    return r;
#else
    CSR_LOG_TEXT_INFO((CSR_WIFI_HIP_LOG_ID,  CSR_WIFI_HIP_UDBG1,
                       "unifi%d: Can't automatically download firmware because kernel does not have HOTPLUG\n", priv ? priv->instance : 0));
    return -1;
#endif
} /* uf_run_unifihelper() */
