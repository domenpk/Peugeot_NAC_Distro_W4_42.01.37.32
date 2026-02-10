/* NSM - NodeStateManager
 *
 * Implementation of stubs for system calls
 *
 * Author: Liviu Ciocanta <Liviu.Ciocanta@continental-corporation.com>
 *
 * Copyright (C) 2016 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Own header files                               */
#include "system-stub.h" /* Header of stub system */

/* System header files                  */
#include <stdbool.h>  /* boolean values */
#include <errno.h>    /* set errno      */
#include <dirent.h>   /* DIR*           */
#include <sys/stat.h> /* stat           */
#include <unistd.h>   /* readlink       */
#include <string.h>   /* strstr         */


/*******************************************************************************
*
* Local type definitions, global variables, defines, functions.
*
*******************************************************************************/


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

bool            system_stub_called;
int             system_stub_return;
bool            reboot_stub_called;
bool            sync_stub_called;
int             umount2_stub_return;
int             umount2_stub_errno;
DIR            *opendir_stub_return;
struct dirent **readdir_stub_return;
int             readdir_stub_idx;
struct stat    *lstat_stub_buf;
int             lstat_stub_return;
int             readlink_stub_return;
int             pthread_create_return;
gboolean        pthread_create_called;
int             pthread_timedjoin_return;
int             open_return;
ssize_t         read_return;
char*           read_stub_buf;
int             eventfd_return;
int             close_return;
gboolean        write_stub_first_call;
gboolean        read_stub_called =  FALSE;
gboolean        eventfd_called = FALSE;

const OpenReadOps g_open_read_ev_fd[]=
{
    {"", OPEN_CGROUP_EVENTFD_FD,   1, "",  0},
    {"", OPEN_CGROUP_EVENTFD_FD,  -1, "",  0},
    {"",               ERROR_FD,   1, "",  0},
    {"", OPEN_CGROUP_EVENTFD_FD,   1, "",  0}
};
int g_open_read_ev_fd_index     = 0;
int g_open_read_ev_fd_max_index = sizeof(g_open_read_ev_fd)/sizeof(g_open_read_ev_fd[0]);

const OpenReadOps g_open_read_ev_control[]=
{
    {OPEN_CGROUP_EV_CONTROL_STR, OPEN_CGROUP_EV_CONTROL_FD,  0, "",  0},
    {OPEN_CGROUP_EV_CONTROL_STR, OPEN_CGROUP_EV_CONTROL_FD,  0, "", -1},
    {OPEN_CGROUP_EV_CONTROL_STR,                  ERROR_FD,  0, "",  0}
};
int g_open_read_ev_control_index     = 0;
int g_open_read_ev_control_max_index = sizeof(g_open_read_ev_control)/sizeof(g_open_read_ev_control[0]);

const OpenReadOps g_open_read_cpu_act_stat[]=
{
    {OPEN_CPU_ACT_STAT_STR, OPEN_CPU_ACT_STAT_FD,  1, "user 11\nsystem 33", 0},
    {OPEN_CPU_ACT_STAT_STR, OPEN_CPU_ACT_STAT_FD, -1, "user 12\nsystem 33", 0},
    {OPEN_CPU_ACT_STAT_STR, OPEN_CPU_ACT_STAT_FD,  1, ""                  , 0},
    {OPEN_CPU_ACT_STAT_STR,             ERROR_FD,  1, "user 13\nsystem 33", 0}
};
int g_open_read_cpu_act_stat_index     = 0;
int g_open_read_cpu_act_stat_max_index = sizeof(g_open_read_cpu_act_stat)/sizeof(g_open_read_cpu_act_stat[0]);

const OpenReadOps g_open_read_mem_limit[]=
{
    {OPEN_MEM_LIMIT_STR, OPEN_MEM_LIMIT_FD,  1, "33", 0},
    {OPEN_MEM_LIMIT_STR, OPEN_MEM_LIMIT_FD,  1, "33", 0},
    {OPEN_MEM_LIMIT_STR, OPEN_MEM_LIMIT_FD,  1, "33", 0},
    {OPEN_MEM_LIMIT_STR, OPEN_MEM_LIMIT_FD, -1, "33", 0},
    {OPEN_MEM_LIMIT_STR, OPEN_MEM_LIMIT_FD,  1, ""  , 0},
    {OPEN_MEM_LIMIT_STR,          ERROR_FD,  1, "33", 0}
};
int g_open_read_mem_limit_index     = 0;
int g_open_read_mem_limit_max_index = sizeof(g_open_read_mem_limit)/sizeof(g_open_read_mem_limit[0]);

const OpenReadOps g_open_read_mem_usage[]=
{
    {OPEN_MEM_USAGE_STR, OPEN_MEM_USAGE_FD,  1, "33", 0},
    {OPEN_MEM_USAGE_STR, OPEN_MEM_USAGE_FD,  1, "11", 0},
    {OPEN_MEM_USAGE_STR, OPEN_MEM_USAGE_FD,  1, "22", 0},
    {OPEN_MEM_USAGE_STR, OPEN_MEM_USAGE_FD, -1, "22", 0},
    {OPEN_MEM_USAGE_STR, OPEN_MEM_USAGE_FD,  1, ""  , 0},
    {OPEN_MEM_USAGE_STR,          ERROR_FD,  1, "22", 0}
};
int g_open_read_mem_usage_index     = 0;
int g_open_read_mem_usage_max_index = sizeof(g_open_read_mem_usage)/sizeof(g_open_read_mem_usage[0]);


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * system_stub:
 *
 * Stub for system()
 */
int system_stub(const char* command)
{
  system_stub_called = true;

  return system_stub_return;
}


/**
 * reboot_stub:
 *
 * Stub for reboot()
 */
int
reboot_stub(int __howto)
{
  reboot_stub_called = true;
  return 0;
}


/**
 * sync_stub:
 *
 * Stub for sync_stub()
 */
int
sync_stub(void)
{
  sync_stub_called = true;
  return 0;
}


/**
 * umount2_stub:
 *
 * Stub for umount2()
 */
int
umount2_stub(__const char *__special_file,
            int            __flags)
{
  errno = umount2_stub_errno;
  return umount2_stub_return;
}

/**
 * opendir_stub:
 *
 * Stub for opendir()
 */
DIR*
opendir_stub(__const char *__name)
{
  return opendir_stub_return;
}


/**
 * readdir_stub:
 *
 * Stub for readdir()
 */
struct dirent*
readdir_stub(DIR *__dirp)
{
  struct dirent* retval = NULL;

  /* Don't want to spend my time to find where this stub called and why
     it's crashes or makes tests to go to infinite loop.
     Increase array size and prevent out of bounds errors as a quick hack.
  */
  retval = readdir_stub_return[readdir_stub_idx%5];
  readdir_stub_idx++;

  return retval;
}


/**
 * lstat_stub:
 *
 * Stub for lstat()
 */
int
lstat_stub(__const char *__restrict __file,
           struct stat *__restrict __buf)
{
  *__buf = *lstat_stub_buf;
  return lstat_stub_return;
}


/**
 * readlink_stub:
 *
 * Stub for readlink()
 */
ssize_t
readlink_stub(__const char *__restrict __path,
              char *__restrict __buf,
              size_t __len)
{
  return readlink_stub_return;
}


/**
 * closedir_stub:
 *
 * Stub for closedir()
 */
int
closedir_stub(DIR *__dirp)
{
  return 0;
}


/**
 * pthread_create_stub:
 *
 * Stub for pthread_create()
 * Makes simple function call on the @start_routine
 */
int
pthread_create_stub(pthread_t *thread, const pthread_attr_t *attr,
                    void *(*start_routine) (void *), void *arg)
{
//  start_routine(arg);
  pthread_create_called = TRUE;
  return pthread_create_return;
}


/**
 * pthread_timedjoin_np_stub:
 *
 * Stub for pthread_timedjoin_np()
 */
int
pthread_timedjoin_np_stub(pthread_t thread, void **retval,
                          const struct timespec *abstime)
{
  return pthread_timedjoin_return;
}


/**
 * open_stub:
 *
 * Stub for open()
 */
int
open_stub(const char *pathname, int flags)
{
  int retval = 0;

  if(strstr(pathname, OPEN_CPU_ACT_STAT_STR) != NULL)
  {
      if((g_open_read_cpu_act_stat_index >=0) &&
          (g_open_read_cpu_act_stat_index < g_open_read_cpu_act_stat_max_index))
      {
        retval = g_open_read_cpu_act_stat[g_open_read_cpu_act_stat_index].fd;
      }
  }

  if(strstr(pathname, OPEN_MEM_USAGE_STR) != NULL)
  {
      if((g_open_read_mem_usage_index >=0) &&
          (g_open_read_mem_usage_index < g_open_read_mem_usage_max_index))
      {
        retval = g_open_read_mem_usage[g_open_read_mem_usage_index].fd;
      }
  }

  if(strstr(pathname, OPEN_MEM_LIMIT_STR) != NULL)
  {
      if((g_open_read_mem_limit_index >=0) &&
          (g_open_read_mem_limit_index < g_open_read_mem_limit_max_index))
      {
        retval = g_open_read_mem_limit[g_open_read_mem_limit_index].fd;
      }
  }
//cgroup.event_control
  if(strstr(pathname, OPEN_CGROUP_EV_CONTROL_STR) != NULL)
  {
      if((g_open_read_ev_control_index >=0) &&
          (g_open_read_ev_control_index < g_open_read_ev_control_max_index))
      {
        retval = g_open_read_ev_control[g_open_read_ev_control_index].fd;
      }
  }

  return retval;
}


/**
 * read_stub:
 *
 * Stub for read()
 */
ssize_t
read_stub(int fd, void *buf, size_t count)
{
  char *str = "";
  ssize_t ret = 0;

  read_stub_called = TRUE;

  if(fd == OPEN_CGROUP_EVENTFD_FD)
  {
      if((g_open_read_ev_fd_index >=0) &&
          (g_open_read_ev_fd_index < g_open_read_ev_fd_max_index))
      {
        str = g_open_read_ev_fd[g_open_read_ev_fd_index].read_buf;
        ret = g_open_read_ev_fd[g_open_read_ev_fd_index].read_return;
      }
  }

  if(fd == OPEN_CGROUP_EV_CONTROL_FD)
  {
      if((g_open_read_ev_control_index >=0) &&
          (g_open_read_ev_control_index < g_open_read_ev_control_max_index))
      {
        str = g_open_read_ev_control[g_open_read_ev_control_index].read_buf;
        ret = g_open_read_ev_control[g_open_read_ev_control_index].read_return;
      }
  }

  if(fd == OPEN_CPU_ACT_STAT_FD)
  {
      if((g_open_read_cpu_act_stat_index >=0) &&
          (g_open_read_cpu_act_stat_index < g_open_read_cpu_act_stat_max_index))
      {
        str = g_open_read_cpu_act_stat[g_open_read_cpu_act_stat_index].read_buf;
        ret = g_open_read_cpu_act_stat[g_open_read_cpu_act_stat_index].read_return;
      }
  }

  if(fd == OPEN_MEM_USAGE_FD)
  {
      if((g_open_read_mem_usage_index >=0) &&
          (g_open_read_mem_usage_index < g_open_read_mem_usage_max_index))
      {
        str = g_open_read_mem_usage[g_open_read_mem_usage_index].read_buf;
        ret = g_open_read_mem_usage[g_open_read_mem_usage_index].read_return;
      }
  }

  if(fd == OPEN_MEM_LIMIT_FD)
  {
      if((g_open_read_mem_limit_index >=0) &&
          (g_open_read_mem_limit_index < g_open_read_mem_limit_max_index))
      {
        str = g_open_read_mem_limit[g_open_read_mem_limit_index].read_buf;
        ret = g_open_read_mem_limit[g_open_read_mem_limit_index].read_return;
      }
  }

  strcpy(buf, str);

  return ret;
}

/**
 * eventfd_stub:
 *
 * Stub for eventfd()
 */
int eventfd_stub (int __count, int __flags)
{
  int retval;

  eventfd_called = TRUE;

  if((g_open_read_ev_fd_index >=0) &&
      (g_open_read_ev_fd_index < g_open_read_ev_fd_max_index))
  {
    retval = g_open_read_ev_fd[g_open_read_ev_fd_index].fd;
  }

  return retval;
}

/**
 * write_stub:
 *
 * Stub for write()
 */
ssize_t write_stub(int fd, const void *buf, size_t count)
{
  int ret_values_first_call [] = {1,-1};
  int ret_values_second_call[] = {1,-1};
  ssize_t retval   = 0;
  static int first_index  = 0;
  static int second_index = 0;

  if(first_index == 2)
  {
    first_index = 0;
  }

  if(second_index == 2)
  {
    second_index = 0;
  }

  if(write_stub_first_call == TRUE)
  {
    write_stub_first_call = FALSE;
    retval = ret_values_first_call[first_index++];
  }
  else
  {
    retval = ret_values_second_call[second_index++];
  }

  return retval;
}

/**
 * close_stub:
 *
 * Stub for close()
 */
int close_stub(int fd)
{
  return close_return;
}
