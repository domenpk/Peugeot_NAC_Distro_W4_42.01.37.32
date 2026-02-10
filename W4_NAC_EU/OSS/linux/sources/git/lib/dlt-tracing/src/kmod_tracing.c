/*
 *       Copyright (C) 2014 Continental Automotive Romania(Iasi)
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
 *  Date         	Author           		Reason
 *  14.02.2014		Marian Postevca			Creation
 *  07.03.2015		Sathesh Kumar Manickaraj	adopted the fix from OvipIas#16660
 *  29.01.2015      Stefan Bursuc           Exported the publicly declared function: kmod_vprintk
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/debugfs.h>
#include <linux/usb.h>
#include <linux/uaccess.h>
#include <linux/kfifo.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/ctype.h>
#define KMOD_TRACING_ON
#include <linux/kmod_tracing.h>

#define TRACING_I        KERN_INFO"trc: "
#define TRACING_W        KERN_WARNING"trc: "
#define TRACING_E        KERN_ERR"trc: "

#define DEV_BIN_MAX_MINOR 	1
#define DEBUG_BUFFER_SIZE	(1024 * 1024)
#define PRINTK_BUF_SIZE		1024

static int kmod_tracing_open(struct inode *inode, struct file *file);
static int kmod_tracing_release(struct inode *inode, struct file *file);
static ssize_t kmod_tracing_write(struct file *f, const char __user *buf, size_t len, loff_t *off);
static bool kmod_tracing_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait );
static ssize_t kmod_tracing_read(struct file *file, char __user *buf, size_t nbytes, loff_t *ppos);
static unsigned int kmod_tracing_kfifo_in_force(struct kfifo *fifo, char *buf, unsigned int buf_len);
static void util_str_rtrim(char *str);
static int kmod_tracing_set_filter(char *str);
static int _kmod_tracing_create_dev_node(void);

static const struct file_operations g_kmod_tracing_fops =
{
		.owner =	THIS_MODULE,
        .open =		kmod_tracing_open,
		.llseek =	no_llseek,
        .read =		kmod_tracing_read,
        .release =	kmod_tracing_release,
        .write =    kmod_tracing_write
};

static wait_queue_head_t g_read_wait_q;
static struct class *g_driver_class = NULL;
static dev_t g_kmod_tracing_dev;
static struct cdev g_kmod_tracing_cdev;
static struct device* g_devhandle = NULL;
static char *printk_buf2 = NULL;
static char *g_print_fifo = NULL;
static char *g_output_buffer = NULL;
static struct kfifo g_rx_kfifo;
static int this_cpu = 0;
static DEFINE_SPINLOCK(g_my_lock);
static DEFINE_MUTEX(g_mutex);
static volatile bool g_tracing_on = false;

#define MAX_NUM_TRACE_FILTERS 5
#define TRACE_FILTER_SIZE 10
static char filters[MAX_NUM_TRACE_FILTERS][TRACE_FILTER_SIZE];
static int num_filters = 0;

void kmod_trace_internal_l(const char *fmt, const char *file, int line, ... )
{
	va_list args;

	va_start( args, line ); /* the second parameter is the last argument in the function call */
    kmod_vprintk(fmt, file, line, args);
	va_end( args );
}
EXPORT_SYMBOL(kmod_trace_internal_l);

typedef enum DBG_LEVELS {
    KERN_ALERT_LEVEL   = 1,
    KERN_CRIT_LEVEL    = 2,
    KERN_ERR_LEVEL     = 3,
    KERN_WARNING_LEVEL = 4,
    KERN_NOTICE_LEVEL  = 5,
    KERN_INFO_LEVEL    = 6,
    KERN_DEBUG_LEVEL   = 7,
} E_DBG_LEVELS;

#define MAX_DEBUG_LEVEL KERN_DEBUG_LEVEL
#define MIN_DEBUG_LEVEL KERN_ALERT_LEVEL
#define DEFAULT_DEBUG_LEVEL KERN_INFO_LEVEL
static volatile E_DBG_LEVELS debuglevel = DEFAULT_DEBUG_LEVEL; /* this level ore more serious */

#define MAX_TIME_PRECISION 9
#define MIN_TIME_PRECISION 0
#define DEFAULT_TIME_PRECISION 6
static volatile long timeprecision = DEFAULT_TIME_PRECISION; /* 6 digits after second in timestamp */

#define ON 1
#define OFF 0
#define TRUE 1
#define FALSE 0
static volatile int timestamp = ON; /* timestamp printing on or off */
static volatile int processorid = ON; /* processor id printing on or off */
static volatile int processpid = ON; /* processor id printing on or off */

#define PRINT_HDR_BUF_LEN 50
#define FMT_LEVEL_LEN 2

/* since it gets the current processor number in
 * order to stay consistent it needs to have preemption disabled
 * also since we are using global options we need to have this function
 * protected by spinlocks */

static int kmod_print_trace_header(const char *file, int line)
{
    int cpuid;
    unsigned long long t;
    unsigned long nanosec_rem;
    char tbuf[PRINT_HDR_BUF_LEN];
    unsigned tlen;
    pid_t thpid = 0;
    int total_written = 0;

    total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, "[", 1);
    if (ON == timestamp) {
        t = cpu_clock(this_cpu);
        nanosec_rem = do_div(t, 1000000000);
        tlen = snprintf(tbuf, PRINT_HDR_BUF_LEN, "%5lu", (unsigned long) t);
        total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, tbuf, tlen);
        if (timeprecision > 0) {
            tlen = sprintf(tbuf, ".%09lu", nanosec_rem);
            tbuf[timeprecision + 1] = '\0';
            total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, tbuf, timeprecision);
        }
    }
    if (ON == processorid) {
        cpuid = smp_processor_id();
        tlen = snprintf(tbuf, PRINT_HDR_BUF_LEN, ":cp %d", cpuid);
        total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, tbuf, tlen);
    }
    if (ON == processpid) {
        thpid = current->pid;
        tlen = snprintf(tbuf, PRINT_HDR_BUF_LEN, ":th %d", thpid);
        total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, tbuf, tlen);
    }
    if( file != NULL ) {
        tlen = snprintf(tbuf, PRINT_HDR_BUF_LEN, "%s:%i:", file, line);
        total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, tbuf, tlen);
    }
    total_written += kmod_tracing_kfifo_in_force(&g_rx_kfifo, "]", 1);

    return total_written;
}
static int kmod_print_format_has_level(const char *fmt)
{
    int ret = FALSE;
    if (strlen(fmt) >= FMT_LEVEL_LEN) {
        if (fmt[0] == '\001') {
            ret = TRUE;
        }
    }
    return ret;
}

static int kmod_print_filter_level(const char *fmt)
{
    int ret = TRUE; /* print message */
    /* if it is big enough to have the pattern */
    if (TRUE == kmod_print_format_has_level(fmt)) {
        if (isdigit(fmt[1]) && (fmt[1] - '0' > debuglevel)) {
            ret = FALSE;
        }
    }
    return ret;
}

static int kmod_print_filter_string(const char *fmt)
{
    int ret = TRUE;
    int i;
    int filter_strlen;

    if (TRUE == kmod_print_format_has_level(fmt)) {
        fmt += FMT_LEVEL_LEN;
    }
    if (num_filters > 0) {
        ret = FALSE;
        for (i = 0; i < num_filters; i++) {
            filter_strlen = strlen(filters[i]);
            if (strlen(fmt) > filter_strlen) {
                if (0 == memcmp(fmt, filters[i], filter_strlen)) {
                    ret = TRUE;
                }
            }
        }
    }
    return ret;
}

int kmod_vprintk(const char *fmt, const char *file, int line, va_list args)
{
	int printed_len = 0;
	unsigned long flags;
    int is_printed = TRUE;
	spin_lock_irqsave(&g_my_lock, flags);

	if( g_tracing_on == true )
	{
	
        is_printed = kmod_print_filter_level(fmt);
        is_printed &= kmod_print_filter_string(fmt);

        if (is_printed) {
            /* Emit the output into the temporary buffer */
	        printed_len = vscnprintf(printk_buf2, PRINTK_BUF_SIZE, fmt, args);
            if (printk_buf2[printed_len - 1] != '\n') {
                strncat(printk_buf2, "\n", PRINTK_BUF_SIZE - 1);
                printk_buf2[PRINTK_BUF_SIZE - 1] = '\0';
                printed_len++;
            }
            kmod_print_trace_header(file, line);

            kmod_tracing_kfifo_in_force(&g_rx_kfifo, printk_buf2, printed_len);
            wake_up_interruptible(&(g_read_wait_q));
	    }
	}
	spin_unlock_irqrestore(&g_my_lock, flags);

	return printed_len;
}
EXPORT_SYMBOL(kmod_vprintk);

static unsigned int kmod_tracing_kfifo_in_force(struct kfifo *fifo, char *buf, unsigned int buf_len)
{
    int room;
    unsigned int ret_val;

    room = kfifo_avail(fifo);
    if( room < buf_len )
    {
        int counter = 0;
        for(counter = 0; counter < buf_len - room; counter++)
            kfifo_skip(fifo);
    }
    ret_val = kfifo_in(fifo, buf, buf_len);
    return ret_val;
}

int kmod_printk(const char *fmt, ...)
{
	va_list args;
	int r;

	va_start(args, fmt);
    r = kmod_vprintk(fmt, NULL, 0, args);
	va_end(args);

	return r;
}
EXPORT_SYMBOL(kmod_printk);

static int kmod_tracing_open(struct inode *inode, struct file *file)
{
	return 0;
}

static int kmod_tracing_release(struct inode *inode, struct file *file)
{
	return 0;
}

/* configuration function */
/** write option=value
 * usage:
 * debuglevel=<value> [1..7]
 * timeprecision=<value> [0..9]
 * flushbuffer
 * timestamp=on/off
 * processorid=on/off
 * processpid=on/off
 * debugfilter=string1|string2...|string5
 *
 */
#define MAX_WRITE 100

static int switch_option_on_off(volatile int *p_option, char *p_value) {
    int ret_val = -EINVAL;
    if (strcmp(p_value, "on") == 0) {
        *p_option = ON;
        ret_val = 0;
    }
    if (strcmp(p_value, "off") == 0) {
        *p_option = OFF;
        ret_val = 0;
    }
    if ('\0' == *p_value) {
        /* do nothing */
        ret_val = 0;
    }
    return ret_val;
}

typedef enum DEBUG_PRINT_PARAM{
    PRINT_NOTHING,
    PRINT_DEBUG_LEVEL,
    PRINT_TIME_PRECISION,
    PRINT_FLUSH_BUFFER,
    PRINT_TIMESTAMP,
    PRINT_PROCESSOR_ID,
    PRINT_PROCESS_PID,
    PRINT_DEBUG_FILTER,
} E_DEBUG_PRINT_PARAM;

#define DEBUG_STRING_LEN 100

static int processcommand(char *p_command)
{
    unsigned long flags;
    char *p_command_option = NULL;
    int conv_ret;
    int ret_val = -EINVAL;
    char debug_string[DEBUG_STRING_LEN];
    char *debug_string_ptr = debug_string;
    char *debug_string_end = debug_string_ptr + DEBUG_STRING_LEN; /* used to calculate end of string */
    int i;
    int bytes_written;
    E_DEBUG_PRINT_PARAM print_select = PRINT_NOTHING;

    p_command_option = strchr(p_command, '=');
    if (NULL != p_command_option) {
        *p_command_option = '\0';
        p_command_option++;
    }
    else {
        /* if command option is null avoid passing null to
         * functions and instead pass pointer to '\0' character */
        p_command_option = p_command + strlen(p_command);
    }
    spin_lock_irqsave(&g_my_lock, flags);

    if (strcmp(p_command, "debuglevel") == 0) {
        /* if we do not have data for command print the current data */
        if ('\0' != *p_command_option) {
            conv_ret = kstrtol(p_command_option, 10, (long *)&debuglevel);
            if ((debuglevel > MAX_DEBUG_LEVEL) || (debuglevel < MIN_DEBUG_LEVEL) || (conv_ret < 0)) {
                debuglevel = DEFAULT_DEBUG_LEVEL;
            }
            else {
                ret_val = 0;
            }
        }
        else {
            ret_val = 0;
        }
        print_select = PRINT_DEBUG_LEVEL;
    }
    if (strcmp(p_command, "timeprecision") == 0) {
        if ('\0' == *p_command_option) {
            conv_ret = kstrtol(p_command_option, 10, (long *)&timeprecision);
            if ((timeprecision > MAX_TIME_PRECISION) || (timeprecision < MIN_TIME_PRECISION) || (conv_ret < 0)) {
                timeprecision = DEFAULT_TIME_PRECISION;
            }
            else {
                ret_val = 0;
            }
        }
        print_select = PRINT_TIME_PRECISION;
    }
    if (strcmp(p_command, "flushbuffer") == 0) {
        kfifo_reset_out(&g_rx_kfifo);
        print_select = PRINT_FLUSH_BUFFER;
        ret_val = 0;
    }
    if (strcmp(p_command, "timestamp") == 0) {
        ret_val = switch_option_on_off(&timestamp, p_command_option);
        print_select = PRINT_TIMESTAMP;
    }
    if (strcmp(p_command, "processorid") == 0) {
        ret_val = switch_option_on_off(&processorid, p_command_option);
        print_select = PRINT_PROCESSOR_ID;
    }
    if (strcmp(p_command, "processpid") == 0) {
        ret_val = switch_option_on_off(&processpid, p_command_option);
        print_select = PRINT_PROCESS_PID;
    }
    if (strcmp(p_command, "debugfilter") == 0) {
        if (strlen(p_command_option) > 0) {
            ret_val = kmod_tracing_set_filter(p_command_option);
        }
        else {
            ret_val = 0; /* just print the current filter */
        }
        print_select = PRINT_DEBUG_FILTER;
    }

    spin_unlock_irqrestore(&g_my_lock, flags);

    switch(print_select) {
        case PRINT_DEBUG_LEVEL:
            kmod_trace(TRACING_I"debuglevel is now %d", debuglevel);
            break;
        case PRINT_TIME_PRECISION:
            kmod_trace(TRACING_I"timeprecision is now %d", timeprecision);
            break;
        case PRINT_FLUSH_BUFFER:
            kmod_trace(TRACING_I"buffer flushed");
            break;
        case PRINT_TIMESTAMP:
            kmod_trace(TRACING_I"timestamp set to %d", timestamp);
            break;
        case PRINT_PROCESSOR_ID:
            kmod_trace(TRACING_I"processorid set to %d", processorid);
            break;
        case PRINT_PROCESS_PID:
            kmod_trace(TRACING_I"processpid set to %d", processpid);
            break;
        case PRINT_DEBUG_FILTER:
            kmod_trace(TRACING_I"debugfilter set to :");
            if (0 == num_filters) {
                snprintf(debug_string_ptr, debug_string_end - debug_string_ptr,"off");
            }
            else {
                bytes_written = snprintf(debug_string_ptr, debug_string_end - debug_string_ptr,"%s", filters[0]);
                debug_string_ptr += bytes_written;
                if (num_filters > 1) {
                    for (i = 1; i < num_filters; i++) {
                        snprintf(debug_string_ptr, debug_string_end - debug_string_ptr," or %s", filters[i]);
                        debug_string_ptr += bytes_written;
                    }
                }
            }
            kmod_trace(TRACING_I"%s", debug_string_ptr);
            break;
        case PRINT_NOTHING:
            /* break; */
        default:
            kmod_trace(TRACING_I"Invalid command %s=%s", p_command, p_command_option);
            break;
    }
    return ret_val;
}

static void util_str_rtrim(char *str)
{
    int str_len;
    char *last_char;
    if (NULL != str) {
        str_len = strlen(str);
        if (str_len > 0) {
            last_char = str + str_len - 1;
            while (isspace(*last_char) && (last_char >= str)) {
                *last_char = '\0';
                last_char--;
            }
        }
    }
}

static ssize_t kmod_tracing_write(struct file *f, const char __user *buf, size_t len, loff_t *off)
{

    char written_str[MAX_WRITE];
    char *current_command;
    char *written_ptr = written_str;
    int buffer_len = MAX_WRITE;
    unsigned long uncopied_bytes;
    int ret_process;
    int ret_val;

    kmod_trace(TRACING_I"kmod_tracing_write start");

    if (len < buffer_len) {
        buffer_len = len;
    }
    ret_val = buffer_len;
    uncopied_bytes = copy_from_user(written_str, buf, len);
    if (0 == uncopied_bytes) {
        written_str[len] = '\0';
        util_str_rtrim(written_str);
        current_command = strsep(&written_ptr, ";");
        while (current_command != NULL)
        {
            ret_process = processcommand(current_command);
            if (0 == ret_process) {
                current_command = strsep(&written_ptr, ";");
            }
            else {
                ret_val = current_command - written_str;
                current_command = NULL; /* force loop break on error */
            }
        }
        if (0 == ret_val) {
            /*if we cannot write anything return an error to discourage any retry */
            ret_val = -EINVAL;
        }
    }
    else {
        ret_val = -EFAULT;
    }
    return ret_val;
}

static bool kmod_tracing_is_data_avail( struct kfifo *fifo, unsigned int size_to_wait )
{
	bool is_data_avail = false;

	mb();
	if( kfifo_len( fifo ) > size_to_wait )
	{
		is_data_avail = true;
	}
	return is_data_avail;
}

static ssize_t kmod_tracing_read(struct file *file, char __user *buf, size_t nbytes, loff_t *ppos)
{
	ssize_t ret = 0;
	unsigned int copied = 0U;
	unsigned long flags;
	unsigned int num_bytes_ret;

	if( ( NULL == buf ) || ( nbytes <= 0 ) )
	{
		ret = -EINVAL;
	}
	else
	{
		if(!(file->f_flags & O_NONBLOCK) )
		{
            if(wait_event_interruptible(g_read_wait_q, kmod_tracing_is_data_avail(&g_rx_kfifo, 0U) == true ) )
			{
				ret = -ERESTARTSYS;
			}
		}

		if( 0 == ret )
		{
			mutex_lock(&g_mutex);
			spin_lock_irqsave(&g_my_lock, flags);
			num_bytes_ret = kfifo_len(&g_rx_kfifo);
			if (num_bytes_ret > nbytes) {
			    num_bytes_ret = nbytes;
			}
			copied = kfifo_out(&g_rx_kfifo, g_output_buffer, num_bytes_ret);
            spin_unlock_irqrestore(&g_my_lock, flags);

			if( copy_to_user( buf, g_output_buffer, copied ) )
			{
				ret = -EFAULT;
			}
			else
			{
				ret = (int)copied;
			}
			mutex_unlock(&g_mutex);
		}
	}
	return ret;
}

static int __init _kmod_tracing_setup_dev_node(void)
{
	int rc = 0;

    /* we need a reference cpu id for accurate time */
    this_cpu = smp_processor_id();
    rc = _kmod_tracing_create_dev_node();
	if (rc < 0)
	{
        printk(TRACING_E"error creating dev_node!\n");
	}
    else
    {
        memset(g_print_fifo, 0, DEBUG_BUFFER_SIZE);
        kfifo_init(&g_rx_kfifo, g_print_fifo, DEBUG_BUFFER_SIZE);
        g_driver_class = class_create( THIS_MODULE, "conti_kmod_tracing" );
        if (IS_ERR(g_driver_class))
        {
            printk(TRACING_E"error creating class!\n");
            rc = PTR_ERR(g_driver_class);
        }
        else
        {
            rc = alloc_chrdev_region(&g_kmod_tracing_dev, 0, DEV_BIN_MAX_MINOR, "conti_kmod_tracing");
            if (rc < 0)
            {
                printk(TRACING_E"error allocating region, error = %d!\n",rc);
                class_destroy(g_driver_class);
                g_driver_class = NULL;
            }
            else
            {
                cdev_init(&g_kmod_tracing_cdev, &g_kmod_tracing_fops);
                g_kmod_tracing_cdev.owner = THIS_MODULE;

                rc = cdev_add(&g_kmod_tracing_cdev, g_kmod_tracing_dev, DEV_BIN_MAX_MINOR);
                if (rc < 0)
                {
                    printk(TRACING_E"error adding cdev, error = %d!\n",rc);
                    unregister_chrdev_region(g_kmod_tracing_dev, DEV_BIN_MAX_MINOR);
                    class_destroy(g_driver_class);
                    g_driver_class = NULL;
                }
                else
                {
                    g_devhandle = device_create(g_driver_class, NULL, MKDEV(MAJOR(g_kmod_tracing_dev), 0), NULL, "%s", "conti_kmod_tracing");
                    if (IS_ERR(g_devhandle))
                    {
                        printk(TRACING_E"cannot create device!\n");
                        g_devhandle = NULL;
                        rc = -1;

                    }
                    else
                    {
                        printk(TRACING_I"device node allocated successfully!\n");
                        g_tracing_on = true;
                    }
                }
            }
        }
    }
	mb();
	return rc;
}


static int _kmod_tracing_create_dev_node(void)
{
	int rc = -1;

	init_waitqueue_head(&(g_read_wait_q));
	printk_buf2 = kmalloc(PRINTK_BUF_SIZE, GFP_KERNEL);
	if( printk_buf2 != NULL )
	{
		g_print_fifo = kmalloc(DEBUG_BUFFER_SIZE, GFP_KERNEL);
		if( g_print_fifo != NULL )
		{
			g_output_buffer = kmalloc(DEBUG_BUFFER_SIZE, GFP_KERNEL);
			if( g_output_buffer != NULL )
			{
                printk(TRACING_I"Inited dev node\n");
				rc = 0;
			}
		}
	}
	mb();
	return rc;
}

static void __exit _kmod_tracing_destroy_dev_node(void)
{
	if( g_tracing_on == true )
	{
		if ((NULL != g_driver_class) && (NULL != g_devhandle))
		{
		    device_destroy(g_driver_class, g_devhandle->devt);
		}
        cdev_del(&g_kmod_tracing_cdev);
        unregister_chrdev_region(g_kmod_tracing_dev, DEV_BIN_MAX_MINOR);
		if (NULL != g_driver_class)
		{
		    class_destroy(g_driver_class);
		}
		g_driver_class = NULL;
		g_devhandle = NULL;
		g_tracing_on = false;
		mb();
	}
}

static int __init kmod_tracing_loglevel(char *str)
{
    int conv_ret;

    conv_ret = get_option(&str, (int *)&debuglevel);
    if ((debuglevel > MAX_DEBUG_LEVEL) || (debuglevel < MIN_DEBUG_LEVEL) || (conv_ret == 0)) {
        debuglevel = DEFAULT_DEBUG_LEVEL;
        return -EINVAL;
    }

    return 0;
}

early_param("kmod_tracelevel", kmod_tracing_loglevel);

static int __init kmod_tracing_filterstring(char *str)
{
    int set_ret;
    unsigned long flags;

    spin_lock_irqsave(&g_my_lock, flags);
    set_ret = kmod_tracing_set_filter(str);
    spin_unlock_irqrestore(&g_my_lock, flags);

    return set_ret;
}

static int kmod_tracing_set_filter(char *str)
{
    char *sep_str = str;
    char *token;
    int ret_val = -EINVAL;

    num_filters = 0;

    do {
        token = strsep(&sep_str, "|");
        if (token != NULL) {
            if (strlen(token) > 0) {
                strncpy(filters[num_filters], token, TRACE_FILTER_SIZE - 1);
                filters[num_filters][TRACE_FILTER_SIZE - 1] = '\0';
                num_filters++;
            }
        }
    } while ((NULL != token) && (num_filters < MAX_NUM_TRACE_FILTERS));

    if (num_filters > 0) {
        if (0 == strcmp(filters[0], "off")) {
            num_filters = 0; /* turn filtering off */
        }
        ret_val = 0;
    }

    return ret_val;
}

early_param("kmod_tracefilter", kmod_tracing_filterstring);

module_init(_kmod_tracing_setup_dev_node);
module_exit(_kmod_tracing_destroy_dev_node);

MODULE_LICENSE("GPL");
