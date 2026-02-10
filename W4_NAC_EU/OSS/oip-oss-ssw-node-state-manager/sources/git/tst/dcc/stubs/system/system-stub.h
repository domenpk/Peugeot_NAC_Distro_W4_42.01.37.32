/* NSM - NodeStateManager
 *
 * Definition of stubs for system calls
 *
 * Author: Liviu Ciocanta <Liviu.Ciocanta@continental-corporation.com>
 *
 * Copyright (C) 2016 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_STUB_H
#define SYSTEM_STUB_H

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                  */
#include <stdbool.h>  /* boolean values */
#include <dirent.h>   /* DIR types      */
#include <sys/stat.h> /* lstat          */
#include <unistd.h>   /* readlink       */
#include <pthread.h>
#include <glib.h>     /* use gtypes     */

/*******************************************************************************
*
* Exported variables,typedefs, defines
*
*******************************************************************************/
typedef struct
{
  char* pathname;
  int   fd;
  int   read_return;
  char* read_buf;
  int   write_return;
}OpenReadOps;


#define OPEN_CGROUP_EVENTFD_FD   (77777)

#define OPEN_CGROUP_EV_CONTROL_STR  "cgroup.event_control"
#define OPEN_CGROUP_EV_CONTROL_FD   (55555)

#define OPEN_CPU_ACT_STAT_STR  "cpuacct.stat"
#define OPEN_CPU_ACT_STAT_FD   (44444)

#define OPEN_MEM_LIMIT_STR     "memory.limit_in_bytes"
#define OPEN_MEM_LIMIT_FD      (33333)

#define OPEN_MEM_USAGE_STR     "memory.usage_in_bytes"
#define OPEN_MEM_USAGE_FD      (22222)


#define ERROR_FD               (-1)

extern const OpenReadOps g_open_read_ev_fd[];
extern int g_open_read_ev_fd_index;
extern int g_open_read_ev_fd_max_index;

extern const OpenReadOps g_open_read_ev_control[];
extern int g_open_read_ev_control_index;
extern int g_open_read_ev_control_max_index;

extern const OpenReadOps g_open_read_cpu_act_stat[];
extern int g_open_read_cpu_act_stat_index;
extern int g_open_read_cpu_act_stat_max_index;

extern const OpenReadOps g_open_read_mem_limit[];
extern int g_open_read_mem_limit_index;
extern int g_open_read_mem_limit_max_index;

extern const OpenReadOps g_open_read_mem_usage[];
extern int g_open_read_mem_usage_index;
extern g_open_read_mem_usage_max_index;


extern bool            system_stub_called;
extern int             system_stub_return;
extern bool            reboot_stub_called;
extern bool            sync_stub_called;
extern int             umount2_stub_return;
extern int             umount2_stub_errno;
extern DIR            *opendir_stub_return;
extern int             readdir_stub_idx;
extern struct dirent **readdir_stub_return;
extern struct stat    *lstat_stub_buf;
extern int             lstat_stub_return;
extern int             readlink_stub_return;
extern int             pthread_create_return;
extern gboolean        pthread_create_called;
extern int             pthread_timedjoin_return;
extern int             open_return;
extern ssize_t         read_return;
extern char*           read_stub_buf;
extern int             eventfd_return;
extern int             close_return;
extern gboolean        write_stub_first_call;
extern gboolean        read_stub_called;
extern gboolean        eventfd_called;

/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

int            system_stub  (const char* command);
int            reboot_stub  (int __howto);
int            sync_stub    (void);
int            umount2_stub (__const char *__special_file, int __flags);
DIR*           opendir_stub (__const char *__name);
struct dirent *readdir_stub (DIR *__dirp);
int            lstat_stub   (__const char *__restrict __file,
                             struct stat *__restrict __buf);
ssize_t        readlink_stub(__const char *__restrict __path,
                             char *__restrict __buf,
                             size_t __len);
int            closedir_stub(DIR *__dirp);
int            pthread_create_stub(pthread_t *thread, const pthread_attr_t *attr,
                                   void *(*start_routine) (void *), void *arg);
int            pthread_timedjoin_np_stub(pthread_t thread, void **retval,
                                         const struct timespec *abstime);
int            open_stub(const char *pathname, int flags);
ssize_t        read_stub(int fd, void *buf, size_t count);
int            eventfd_stub (int __count, int __flags);
ssize_t        write_stub(int fd, const void *buf, size_t count);
int            close_stub(int fd);


#endif /* SYSTEM_STUB_H */
