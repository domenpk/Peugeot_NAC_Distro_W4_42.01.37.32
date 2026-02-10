
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <strings.h>
#include <errno.h>

#include "dlt-system.h"

extern DltSystemThreads threads;

DLT_IMPORT_CONTEXT(dltsystem)
DLT_DECLARE_CONTEXT(kmsgContext)
#define RECV_BUF_SZ 16384

static char str[RECV_BUF_SZ + 1];  // We make the buffer 1 byte larger and place a '\0' at the end. This makes the handling easier...

int init_kmsg()
{
    int proc_kmsg_fd;

    // Open /proc/kmsg for read (blocking)
    proc_kmsg_fd = open("/proc/kmsg", O_RDONLY|O_CLOEXEC|O_NOCTTY);
    if (proc_kmsg_fd < 0) 
    {
        DLT_LOG(kmsgContext, DLT_LOG_WARN, DLT_STRING("Failed to open /proc/kmsg"));
        return -errno;
    }

    return proc_kmsg_fd;
}

int deinit_kmsg(int proc_kmsg_fd)
{
    close(proc_kmsg_fd);
}

int read_kmsg(int proc_kmsg_fd, char *buffer, int size)
{
    int nof_chars_read;

    // Read data from /proc/kmsg
    // Reading the content can also be done with klogctl but for the moment we stick to the open/read mechanism...
    nof_chars_read = read(proc_kmsg_fd, buffer, size);
    if (nof_chars_read < 0)
    {
        if (errno == EAGAIN || errno == EINTR)
        {
            return 0;
        }
        
        DLT_LOG(kmsgContext, DLT_LOG_WARN, DLT_STRING("Read from /proc/kmsg returned"); DLT_INT(nof_chars_read));
    } 
    
    return nof_chars_read;
}

void kmsg_thread(void *v_conf)
{
    int proc_kmsg_fd;
    int nof_chars_in_buffer;
    int nof_chars_read;
    char *start, *end, *lastchar;
    int kmsg_loglevel;
    DltLogLevelType loglevel_conversion[] = {DLT_LOG_FATAL, DLT_LOG_FATAL, DLT_LOG_FATAL, DLT_LOG_ERROR, DLT_LOG_WARN, DLT_LOG_INFO, DLT_LOG_INFO, DLT_LOG_DEBUG};
    int fIncompleteTrace;

	DLT_LOG(dltsystem, DLT_LOG_DEBUG, DLT_STRING("dlt-system-kmsg, in thread."));

	DltSystemConfiguration *conf = (DltSystemConfiguration *) v_conf;
	DLT_REGISTER_CONTEXT(kmsgContext, conf->Kmsg.ContextId, "Kernel message adapter");

    proc_kmsg_fd = init_kmsg();
    if (proc_kmsg_fd < 0)
        return;
    
    DLT_LOG(dltsystem, DLT_LOG_VERBOSE, DLT_STRING("dlt-system-kmsg, Entering main loop..."));
    nof_chars_in_buffer = 0;
    fIncompleteTrace = 0;
    str[RECV_BUF_SZ] = '\0';        // The buffer is 1 byte larger than RECV_BUF_SZ
	while(!threads.shutdown)
	{
        nof_chars_read = read_kmsg(proc_kmsg_fd, str + nof_chars_in_buffer, RECV_BUF_SZ -  nof_chars_in_buffer);
        if (nof_chars_read > 0)
        {
            nof_chars_in_buffer += nof_chars_read;

            str[nof_chars_in_buffer] = '\0';    // For verbose output we have to put the '\0' at the end...
            DLT_LOG(dltsystem, DLT_LOG_VERBOSE, DLT_STRING("dlt-system-kmsg, Read into buffer: "); DLT_INT(nof_chars_read); DLT_STRING(str));

            // Scan buffer and extract each single trace
            start = end = str;
            lastchar = &str[nof_chars_in_buffer - 1];
            while (end <= lastchar)
            {
                if (*end == '\n')
                {
                    *end = '\0';

                    // Translate printk loglevel to DLT loglevel
                    kmsg_loglevel = 6;  // KERN_INFO
                    if ((start[0] == '<') && ((start[2] == '>') || (start[3] == '>')))
                    {
                        kmsg_loglevel = atoi(&start[1]);
                        kmsg_loglevel &= 0x07;
                        start += 3;
                        // If we have a 2-digit loglevel/facility then we have to skip one more char...
                        if (start[0] == '>')
                            start++;
                    }

                    // Add the trace to DLT
                    if (fIncompleteTrace == 0)
                    {
                        DLT_LOG(kmsgContext, loglevel_conversion[kmsg_loglevel], DLT_STRING(start));
                    } else
                    {
                        fIncompleteTrace = 0;
                        DLT_LOG(kmsgContext, loglevel_conversion[kmsg_loglevel], DLT_STRING("End of incompl. trace:"); DLT_STRING(start));
                    }
                    start = end + 1;
                }
                end++;
            }

            // In case we have a trace which doesn't fit into our internal buffer we need a special handling...
            if ((start == str) && (nof_chars_in_buffer >= RECV_BUF_SZ))
            {
                if (fIncompleteTrace == 0)
                {
                    DLT_LOG(kmsgContext, DLT_LOG_INFO, DLT_STRING("Incomplete trace:"); DLT_STRING(str); DLT_STRING("..."));
                    fIncompleteTrace = 1;
                } else
                {
                    DLT_LOG(kmsgContext, DLT_LOG_INFO, DLT_STRING("Cont. incompl. trace:"); DLT_STRING(str); DLT_STRING("..."));
                }
                nof_chars_in_buffer = 0;
            } else
            {
                // It might happen that the last trace is not complete.
                // --> Copy the remaining part to the beginning and set the number of chars in buffer accordingly
                nof_chars_in_buffer -= start - str;
                if ((nof_chars_in_buffer > 0) &&
                    (start != str))
                {
                    memmove(str, start, end - start);
                } else if (nof_chars_in_buffer < 0)
                {
                    DLT_LOG(dltsystem, DLT_LOG_WARN, DLT_STRING("dlt-system-kmsg, Fill level < 0!"); DLT_INT(nof_chars_in_buffer));
                    nof_chars_in_buffer = 0;
                }
            }
            str[nof_chars_in_buffer] = '\0';    // For verbose output we have to put the '\0' at the end...
            DLT_LOG(dltsystem, DLT_LOG_VERBOSE, DLT_STRING("dlt-system-kmsg, Remaining chars in buffer:"); DLT_INT(nof_chars_in_buffer); DLT_STRING(str));
        }        
	}
    DLT_LOG(dltsystem, DLT_LOG_VERBOSE, DLT_STRING("dlt-system-kmsg, Leaving main loop..."));

    deinit_kmsg(proc_kmsg_fd);
}

void start_kmsg(DltSystemConfiguration *conf)
{
	DLT_LOG(dltsystem, DLT_LOG_DEBUG,
			DLT_STRING("dlt-system-kmsg, start kmsg"));
	static pthread_attr_t t_attr;
	static pthread_t pt;
	pthread_create(&pt, &t_attr, (void *)kmsg_thread, conf);
	threads.threads[threads.count++] = pt;
}
