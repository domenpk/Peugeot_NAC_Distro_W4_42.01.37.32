/*******************************************************************************
 *
 * Copyright (C) 2016 Continental Automotive Systems, Inc.
 *
 * Author: Liviu.Ciocant@continental-corporation.com
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 *******************************************************************************/


/*******************************************************************************
 *
 * Header includes
 *
 *******************************************************************************/

/* Own header files */
#include "nsm-lc-types.h"
#include "nsm-lc-group.h"
#include "nsm-lc-client.h"
#include "nsm-states.h"
#include "NodeStateManager.h"
#include <glib.h>
#include "dlt.h"


/*******************************************************************************
 *
 * Local defines, macros and type definitions.
 *
 *******************************************************************************/
DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)

/* File to load config from (flag 'CONFDIR' comes from Makefile) */
#define NSM_LC_GROUP_CFG_FILE (CONFDIR"nsm-shutdown-groups.conf")

#define MAX_THREAD_COUNT  2
#define CPU_INFO_FILE     "/proc/cpuinfo"
#define CPU_INFO_ERROR    ((gint)(0))
#define USECONDS_IN_SEC   1000000
#define USECONDS_IN_MSEC  1000

typedef enum
{
  ShutDownModeAction_DoNothing,
  ShutDownModeAction_CallGroups,
  ShutDownModeAction_SwitchMode,
  ShutDownModeAction_Last
}
ShutDownModeAction_e;

typedef enum
{
  ShutDownModes_Not,
  ShutDownModes_Normal,
  ShutDownModes_Fast,
  ShutDownModes_Runup,
  ShutDownModes_Last
}
ShutDownModes_e;

typedef enum
{
  AfterWaitClientFinished_Nothing,
  AfterWaitClientFinished_ReprocessClient,
  AfterWaitClientFinished_GroupTimeout,
  AfterWaitClientFinished_Unknown
}
AfterWaitClientFinished_e;


/*******************************************************************************
 *
 * Prototypes for file local functions (see implementation for description)
 *
 *******************************************************************************/
static NsmLcGroup* nsm_lc_group_load(GKeyFile *key_file, const gchar    *group_name);
static void call_group(gpointer data, gpointer user_data);
static gboolean sort_dependencies();
static gpointer main_loop_thread(gpointer data);
static void add_group_client(NsmLcGroup *group, NsmLcClient *client);
static NsmLcGroup* get_group_by_name(const gchar* name);
static gint compare_groups_by_name (gconstpointer a, gconstpointer b);
static void wait_for_dependency_after(NsmLcGroup* group);
static void wait_for_dependencies(NsmLcGroup *group);
static void create_timeout(NsmLcGroup *group);
static void destroy_timeout(NsmLcGroup *group);
static gboolean timeout_cb(gpointer data);
static void signal_groups_shutdown_state_changed();
static gboolean node_has_no_incoming_edges(gint idx);
static void signal_clients_timeout_expired(NsmLcGroup *group);
static void signal_clients_shutdown_state_changed(NsmLcGroup *group);
static void shutdown_clients_parallel(NsmLcGroup *group);
static void nsm_lc_group_shutdown_clients_sequential(NsmLcGroup *group);
static void shutdown_clients(NsmLcGroup *group);
static AfterWaitClientFinished_e wait_for_client(NsmLcClient *client);
static void wait_for_all_clients(NsmLcGroup *group);
static void deinit_group_thread(NsmLcGroup* group);
static void signal_dependencies(NsmLcGroup* group);
static void init_group_thread(NsmLcGroup* group);
static gboolean all_clients_finished(NsmLcGroup *group);
static gboolean nsm_lc_group_strv_contains (gchar **strv, const gchar *str);
static NsmLcGroupOrder nsm_lc_group_load_order(GKeyFile *file, const gchar *group, guint  defval);
static guint nsm_lc_group_load_uint(GKeyFile *file, const gchar *group, const gchar *keyConf, guint  defval);
static GList* nsm_lc_group_load_dependency_list(GKeyFile *file, const gchar *group, const gchar *key, gchar **defval, const gchar *group_name);
static gchar* nsm_lc_group_load_string(GKeyFile *file, const gchar    *group, const gchar    *key, gchar    *defval);
static gchar** nsm_lc_group_load_string_array(GKeyFile *file, const gchar    *group, const gchar    *key, gchar   **defval);
static void convert_dependencies_to_after();
static gboolean client_finished(NsmLcClient *client);
static gboolean graph_has_cycles();
static gint get_cpu_count();
static ShutDownModes_e convert_shutdown_mode(const guint mode);
static void print_group (NsmLcGroup* group);

/*******************************************************************************
 *
 * Local variables and constants
 *
 *******************************************************************************/

static ShutDownModeAction_e g_switch_mode_matrix[ShutDownModes_Last][ShutDownModes_Last] =
{
    {ShutDownModeAction_DoNothing, ShutDownModeAction_CallGroups, ShutDownModeAction_CallGroups, ShutDownModeAction_DoNothing},
    {ShutDownModeAction_DoNothing, ShutDownModeAction_DoNothing,  ShutDownModeAction_SwitchMode, ShutDownModeAction_SwitchMode},
    {ShutDownModeAction_DoNothing, ShutDownModeAction_DoNothing,  ShutDownModeAction_DoNothing,  ShutDownModeAction_SwitchMode},
    {ShutDownModeAction_DoNothing, ShutDownModeAction_SwitchMode, ShutDownModeAction_SwitchMode, ShutDownModeAction_DoNothing}
};

static gchar         *g_empty_string_array[] = { NULL };
static gchar        **g_group_names = NULL;
static GList         *g_group_list = NULL;
static GList         *g_group_idx_list_sorted = NULL;
static gboolean       g_cyclic_dependecies_detected = FALSE;
static GHashTable    *g_group_index_table = NULL;
static gint          *g_group_adjacency_matrix = NULL;
static gint           g_group_count = 0;
static guint          g_mode = NSM_SHUTDOWNTYPE_NOT;
static GMainContext  *LcGMLTreadContext = NULL;
static gint           g_max_thread_count = MAX_THREAD_COUNT;
static GThread       *ml_thread = NULL;
static GMainLoop     *mainloop = NULL;

/*******************************************************************************
 *
 * Local (static) functions
 *
 *******************************************************************************/

/**
 * nsm_config_load_string_array:
 * @file:   Valid pointer to loaded key file.
 * @group:  Group name, in which key resists
 * @key:    Key name
 * @defval: Default return, if value can't be read. May be NULL.
 *
 * The function loads a string list from the given file, group and key.
 * If the key is not accessible, the default value is returned.
 *
 *  Return value: Ptr. to a string array that has to be freed with
 *  g_strfreev() (or %NULL if it was passed as @defval).
 */
static gchar**
nsm_lc_group_load_string_array(GKeyFile *file,
    const gchar    *group,
    const gchar    *key,
    gchar   **defval)
{
  /* Function local variables */
  GError  *error       = NULL;
  gchar  **retval      = NULL;
  gsize    list_size   = 0;
  gchar   *loaded_list = NULL;

  /* Load value from key */
  retval = g_key_file_get_string_list(file , group, key, &list_size, &error);

  if(error == NULL)
  {
    loaded_list = g_strjoinv(";", retval);

    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING("NSM: Loaded config value.");
        DLT_STRING("Group:"); DLT_STRING(group);
        DLT_STRING("Key:");   DLT_STRING(key);
        DLT_STRING("Value:"); DLT_STRING(loaded_list));

    g_free(loaded_list);

    /*If the list is empty, we return the default value*/
    if(NULL == *retval)
    {
      retval = g_strdupv(defval);

      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_WARN,
          DLT_STRING("NSM: Failed to load config value.");
          DLT_STRING("Error: Empty string list.");
          DLT_STRING("Group:");  DLT_STRING(group);
          DLT_STRING("Key:");    DLT_STRING(key));
    }
  }
  else
  {
    /* Error. Failed to load the value. Print error and use default value. */
    retval = g_strdupv(defval);

    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_WARN,
        DLT_STRING("NSM: Failed to load config value.");
    DLT_STRING("Error: Could not get string list.");
    DLT_STRING("Group:");  DLT_STRING(group);
    DLT_STRING("Key:");    DLT_STRING(key);
    DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
  }

  return retval;
}

static GList*
nsm_lc_group_load_dependency_list(GKeyFile *file,
    const gchar    *group,
    const gchar    *key,
    gchar   **defval,
    const gchar *group_name)
{
  GList  *list      = NULL;

  gchar **str = nsm_lc_group_load_string_array(file, group, key, defval);
  gchar **ptr;

  ptr = str;

  while(NULL != *ptr)
  {
    /*if it is a valid dependency (known group), add it to the dependency list*/
    if(TRUE == nsm_lc_group_strv_contains(g_group_names, *ptr))
    {
      list = g_list_prepend(list, g_strdup(*ptr));

      if(0 == g_strcmp0(key, "Before"))
      {
        gint i = GPOINTER_TO_INT(g_hash_table_lookup(g_group_index_table, group_name));
        gint j = GPOINTER_TO_INT(g_hash_table_lookup(g_group_index_table, *ptr));
        g_group_adjacency_matrix[i*g_group_count+j] = 1;
      }
      else
        if(0 == g_strcmp0(key, "After"))
        {
          gint i = GPOINTER_TO_INT(g_hash_table_lookup(g_group_index_table, group_name));
          gint j = GPOINTER_TO_INT(g_hash_table_lookup(g_group_index_table, *ptr));
          g_group_adjacency_matrix[j*g_group_count+i] = 1;
        }
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_WARN,
          DLT_STRING("Unknown dependency found: ");DLT_STRING(*ptr);
          DLT_STRING(". It will be ignored during shutdown sequence!"));
    }
    ptr++;
  }
  g_strfreev(str);
  return list;
}


/**
 * nsm_lc_group_load:
 * @key_file:   File to read the configuration from.
 * @group_name: Name of the shutdown group to load.
 *
 * Return value: Pointer to newly created %NsmLcGroup structure.
 * To be freed with nsm_lc_group_free_group() function.
 *
 * Loads the group information from the provided file. If some of the members are not found,
 * they are replaced with default values (empty strings and 0, for numeric values).
 */
static NsmLcGroup* nsm_lc_group_load(GKeyFile *key_file, const gchar    *group_name)
{
  NsmLcGroup* group;

  if(NULL != group_name)
  {
    group = g_new0(NsmLcGroup, 1);
    group->name = g_strdup(group_name);
    group->before = nsm_lc_group_load_dependency_list(key_file, group_name, "Before", g_empty_string_array,group_name);
    group->after  = nsm_lc_group_load_dependency_list(key_file, group_name, "After", g_empty_string_array,group_name);
    group->order  = nsm_lc_group_load_order(key_file, group_name, NSM_SHUTDOWNGROUP_PARALLEL);
    group->shutdown_timeout            = nsm_lc_group_load_uint(key_file, group_name, "ShutdownTimeout", 0 );
    group->fast_shutdown_timeout       = nsm_lc_group_load_uint(key_file, group_name, "FastShutdownTimeout", 0 );
    group->max_client_timeout_value    = nsm_lc_group_load_uint(key_file, group_name, "MaxClientTimeout", 0 );
    group->src_timeout      = NULL;
    group->job_done         = FALSE;
    group->mutex_group      = NULL;
    group->cond_group       = NULL;
    group->thread           = NULL;
    group->mutex_clients    = NULL;
    group->cond_clients     = NULL;
    group->timeout_expired  = FALSE;
    group->reprocess_clients = FALSE;
  }
  return group;
}

/**
 * nsm_lc_group_free_group:
 * @group: Pointer to a group to free.
 *
 * Frees the memory allocated by a NsmLcGroup structure.
 */
static void nsm_lc_group_free_group(NsmLcGroup* group)
{
  if(NULL != group)
  {
    g_free(group->name);
    group->name = NULL;

    g_list_free_full(group->before, g_free);
    group->before = NULL;

    g_list_free_full(group->after,  g_free);
    group->after = NULL;

    g_list_free(group->clients);
    group->clients = NULL;

    g_free(group);
  }
}

/**
 * call_group:
 * @data:      Pointer to a group to call.
 * @user_data: Not used.
 *
 * Waits for group dependencies, calls and waits for all clients in the group,
 * signals the groups depending on it, so they can continue on their threads.
 *
 * To be called from a thread/thread pool.
 */
static void call_group(gpointer data, gpointer user_data)
{
  if(data != NULL)
  {
    NsmLcGroup *group = (NsmLcGroup*)data;

    /*If the dependencies are valid, wait for them, otherwise call the group anyway.*/
    if(FALSE == g_cyclic_dependecies_detected)
    {
      wait_for_dependencies(group);
    }

    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
        DLT_STRING(__FUNCTION__);DLT_STRING("OoOoOoOoO:");
    DLT_STRING(  group->name));

    /*start timeout*/
    create_timeout(group);

    /*notify clients for shutdown*/
    shutdown_clients(group);

    if(TRUE == group->timeout_expired)
    {
      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_WARN,
          DLT_STRING("Timeout expired for group :");DLT_STRING(group->name));
    }

    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_WARN,
        DLT_STRING("Calling destroy_timeout from :");DLT_STRING(__FUNCTION__));
    destroy_timeout(group);
    /*mark group as finished, to unlock waiting depending groups*/
    signal_dependencies(group);
  }
}

/**
 * sort_dependencies:
 *
 * Return value: TRUE, if the dependencies could be sorted, false, otherwise (graph has cycle(s)).
 *
 * Performs a topological sorting (Kahn's algorithm) on the group dependencies.
 */
static gboolean sort_dependencies()
{
  GList *S = NULL;
  GList *L = NULL;
  gint i;
  gpointer head = 0;
  gint head_data = 0;
  gboolean ret = FALSE;

  /*prepare dependencies for the sorting algorithm*/
  convert_dependencies_to_after();

  /*fill the list with no incoming edges*/
  for (i = 0; i < g_group_count; ++i)
  {
    if(TRUE == node_has_no_incoming_edges(i))
    {
      S = g_list_prepend(S, GINT_TO_POINTER(i));
    }
  }

  while(S)
  {
    head = S->data;
    head_data = GPOINTER_TO_INT(head);

    L = g_list_prepend(L, head);
    S = g_list_delete_link(S, g_list_first(S));

    /*for each node with an edge from "head"*/
    for(i = 0; i < g_group_count; ++i)
    {
      int idx = i+head_data*g_group_count;

      if(1 == g_group_adjacency_matrix[idx])
      {
        /*remove edge*/
        g_group_adjacency_matrix[idx] = 0;
        /*if it has no incoming edges, add to S*/
        if(TRUE == node_has_no_incoming_edges(i))
        {
          S = g_list_prepend(S, GINT_TO_POINTER(i));
        }
      }
    }
  }

  /*If the graph has cycles, print error and parse the groups in the order they appear in the file.
   *Else, use the sorted list from the algoritm (reversed).*/
  g_cyclic_dependecies_detected = graph_has_cycles();
  if(TRUE == g_cyclic_dependecies_detected)
  {
    DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "Cyclic dependencies detected. The shutdown groups will be parsed in the order they appear in the config file.");
    for (i = 0; i < g_group_count; ++i)
    {
      g_group_idx_list_sorted = g_list_prepend(g_group_idx_list_sorted, GINT_TO_POINTER(i));
    }
    g_group_idx_list_sorted = g_list_reverse(g_group_idx_list_sorted);
  }
  else
  {
    ret = TRUE;
    g_group_idx_list_sorted = g_list_reverse(L);
  }
  return ret;
}

static gpointer main_loop_thread(gpointer data)
{
  LcGMLTreadContext = g_main_context_new();

  if(LcGMLTreadContext != NULL)
  {
      g_main_context_push_thread_default(LcGMLTreadContext);
      mainloop = g_main_loop_new(LcGMLTreadContext,FALSE);
  }
  g_main_loop_run(mainloop);
  g_main_context_pop_thread_default(LcGMLTreadContext);
  return NULL;
}

/**
 * add_group_client:
 * @group:      Pointer to a group to add the client to.
 * @client:     Pointer to a client to add to the group.
 *
 * Adds the client to the group's list of clients.
 */
static void add_group_client(NsmLcGroup *group, NsmLcClient *client)
{
  group->clients = g_list_prepend(group->clients, client);
  group->reprocess_clients = TRUE;
}

/**
 * get_group_by_name:
 * @name:      Name of the group.
 *
 * Return value: a pointer to the group with this name, or NULL if no such group exists.
 *
 */
static NsmLcGroup* get_group_by_name(const gchar* name)
{
  NsmLcGroup *temp = NULL;
  GList *gl   = NULL;
  NsmLcGroup *retval = NULL;

  /*no need to check for null name, since compare_groups_by_name can handle it.*/
  temp = g_new0(NsmLcGroup, 1);
  temp->name = (gchar*)name;

  gl = g_list_find_custom(g_group_list, temp, compare_groups_by_name);

  if(NULL != gl)
  {
    NsmLcGroup *g = (NsmLcGroup*)(gl->data);
    retval = g;
  }
  g_free(temp);

  return retval;
}

/**
 * compare_groups_by_name:
 *
 * @a:      First group.
 * @b:      Second group.
 *
 * Return value: the return value of g_strcmp0() applied on the names of the two groups.
 *
 */
static gint compare_groups_by_name (gconstpointer a, gconstpointer b)
{
  return g_strcmp0( ((NsmLcGroup*)a)->name, ((NsmLcGroup*)b)->name );
}

/**
 * wait_for_dependency_after:
 *
 * @group:      Pointer to a group to wait for.
 *
 * This function blocks until the work in the provided group is finished.
 * (all clients are called and confirm/timeout)
 *
 */
static void wait_for_dependency_after(NsmLcGroup* group)
{
  g_mutex_lock(group->mutex_group);
  while(FALSE == group->job_done)
  {
    GTimeVal time;

    g_get_current_time(&time);
    if(NSM_SHUTDOWNTYPE_NORMAL == g_mode)
    {
      g_time_val_add(&time, group->shutdown_timeout * USECONDS_IN_MSEC);
    }
    else
    if(NSM_SHUTDOWNTYPE_FAST == g_mode)
    {
      g_time_val_add(&time, group->fast_shutdown_timeout * USECONDS_IN_MSEC);
    }
    g_cond_timed_wait(group->cond_group, group->mutex_group, &time);
  }
  g_mutex_unlock(group->mutex_group);
}

/**
 * wait_for_dependencies:
 *
 * @group:      Pointer to a group to wait for.
 *
 * This function blocks until all the groups that should run
 * before this one finish their jobs.
 *
 */
static void wait_for_dependencies(NsmLcGroup *group)
{
  GList *iter = group->after;

  while(NULL !=iter)
  {
    gchar *after_name = (gchar*)(iter->data);
    NsmLcGroup *after = get_group_by_name(after_name);
    wait_for_dependency_after(after);
    iter = iter->next;
  }
}

/**
 * timeout_cb:
 *
 * @data:      Pointer to the group.
 *
 * Return value:  FALSE, so that is called once from the timer.
 *
 * To be used a callback for group timeout operations.
 *
 */
static gboolean timeout_cb(gpointer data)
{
  NsmLcGroup *group = (NsmLcGroup*)data;
  signal_clients_timeout_expired(group);

  DLT_LOG(nsm_main_dlt_ctx,
      DLT_LOG_INFO,
      DLT_STRING(__FUNCTION__);DLT_STRING(":");
      DLT_STRING(group->name));

  return FALSE;
}

/**
 * create_timeout:
 *
 * @data:      Pointer to the group.
 *
 * Creates a timeout for the group
 */
static void create_timeout(NsmLcGroup *group)
{
  /*TODO ?: what about cancel shutdown. Do we still need timeouts? Which one?*/
  if(NSM_SHUTDOWNTYPE_NORMAL == g_mode)
  {
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING(__FUNCTION__);DLT_STRING(":");
        DLT_STRING(group->name);DLT_UINT(group->shutdown_timeout));
    group->src_timeout = g_timeout_source_new(group->shutdown_timeout);
  }
  else
  if(NSM_SHUTDOWNTYPE_FAST == g_mode)
  {
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING(__FUNCTION__);DLT_STRING(":");
        DLT_STRING(group->name);DLT_UINT(group->fast_shutdown_timeout));
    group->src_timeout = g_timeout_source_new(group->fast_shutdown_timeout);
  }

  if((NULL != group->src_timeout)  && (NULL != LcGMLTreadContext))
  {
    g_source_set_callback(group->src_timeout, &timeout_cb, group, NULL);
    if(TRUE != g_source_is_destroyed(group->src_timeout))
    {
      guint src = g_source_attach(group->src_timeout, LcGMLTreadContext);

      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("source attached, pointer:");DLT_UINT(src);
          DLT_STRING("id: ");DLT_UINT((uintptr_t)group->src_timeout));
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("source already destroyed :");
          DLT_UINT((uintptr_t)group->src_timeout));
    }
  }
  else
  {
    printf("NASPA!!!!!\n");
  }
}

/**
 * destroy_timeout:
 *
 * @data:      Pointer to the group.
 *
 * Destroys the timeout of the group.
 */
static void destroy_timeout(NsmLcGroup *group)
{
  if(NULL != group->src_timeout)
  {
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING("destroying timeout source :");
        DLT_UINT((uintptr_t)group->src_timeout));

    g_source_destroy(group->src_timeout);
    g_source_unref(group->src_timeout);
  }
}

/**
 * node_has_no_incoming_edges:
 *
 * @idx:      Index of the node in the adjacency matrix.
 *
 * Return value: TRUE: node has no incoming edges, FALSE, otherwise.
 */
static gboolean node_has_no_incoming_edges(gint idx)
{
  gint i;
  gint sum = 0;

  /*add up all numbers in the column <idx> from the adjacency matrix
    if sum = 0 -> there are no incoming edges to node idx.*/
  if(idx < g_group_count)
  {
    for (i = 0; i < g_group_count * g_group_count; i+=g_group_count)
    {
      sum += g_group_adjacency_matrix[idx+i];
    }
  }
  return ((0 == sum)?TRUE:FALSE);
}

/**
 * signal_groups_shutdown_state_changed:
 *
 * Signal all the groups that the shutdown state has changed.
 */
static void signal_groups_shutdown_state_changed()
{
  GList *iter = g_group_list;
  while(NULL != iter)
  {
    NsmLcGroup *group = (NsmLcGroup*)(iter->data);
    if(NULL != group)
    {
      signal_clients_shutdown_state_changed(group);
    }
    iter = iter->next;
  }
}

/*to be called in timeout cb.*/
static void signal_clients_timeout_expired(NsmLcGroup *group)
{
  g_mutex_lock(group->mutex_clients);
  group->timeout_expired = TRUE;
  g_cond_broadcast(group->cond_clients);
  g_mutex_unlock(group->mutex_clients);
}

/*to be called when switching between shutdown types*/
static void signal_clients_shutdown_state_changed(NsmLcGroup *group)
{
  /*destroy old timeout source. Create new one.*/
  if(FALSE == group->job_done)
  {
    destroy_timeout(group);
    create_timeout (group);

    g_mutex_lock(group->mutex_clients);
    /*reset timeout state*/
    group->timeout_expired   = FALSE;
    group->reprocess_clients = TRUE;
    g_cond_broadcast(group->cond_clients);
    g_mutex_unlock(group->mutex_clients);
  }
}

static void shutdown_clients_parallel(NsmLcGroup *group)
{
  g_mutex_lock(group->mutex_clients);
  nsm_lc_client_broadcast(group, g_mode);
  g_mutex_unlock(group->mutex_clients);

  wait_for_all_clients(group);
}

static void nsm_lc_group_shutdown_clients_sequential(NsmLcGroup *group)
{
  GList *iter = NULL;
  AfterWaitClientFinished_e after_client_finished = AfterWaitClientFinished_Unknown;
  NsmLcClient *client = NULL;

  g_mutex_lock(group->mutex_clients);
  iter = group->clients;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING(__FUNCTION__);DLT_STRING(": group"); DLT_STRING(group->name);
          DLT_STRING(":client count:");DLT_UINT(g_list_length(group->clients));
          DLT_STRING(" :g_mode:");DLT_UINT(g_mode));

  while((NULL != iter) && (AfterWaitClientFinished_GroupTimeout != after_client_finished))
  {
    client = (NsmLcClient*)(iter->data);

    if(   ((client->mode_registered & g_mode) == g_mode)
       && (client_finished(client)            == FALSE))
    {
      nsm_lc_client_send(client, g_mode);
      after_client_finished = wait_for_client(client);
    }

    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING(__FUNCTION__);DLT_STRING(": FINISHED: wait_for_client(");
            DLT_HEX32((&client), sizeof(NsmLcClient*));DLT_STRING(")=");DLT_UINT(after_client_finished));

    if(AfterWaitClientFinished_ReprocessClient == after_client_finished)
    {
      after_client_finished = AfterWaitClientFinished_Nothing;
      iter = group->clients;
    }
    else
    {
      iter = iter->next;
    }
  }

  g_mutex_unlock(group->mutex_clients);
}

static void shutdown_clients(NsmLcGroup *group)
{
  if(NSM_SHUTDOWNGROUP_PARALLEL == group->order)
  {
    shutdown_clients_parallel(group);
  }
  else
  if(NSM_SHUTDOWNGROUP_SEQUENTIAL == group->order)
  {
    nsm_lc_group_shutdown_clients_sequential(group);
  }
}

static AfterWaitClientFinished_e wait_for_client(NsmLcClient *client)
{
  NsmLcGroup *group = client->group;
  AfterWaitClientFinished_e ret = AfterWaitClientFinished_Nothing;

  while((FALSE == group->timeout_expired) && (NULL != g_list_find (group->clients, client)) && (FALSE == client_finished(client)))
  {
    g_cond_wait(group->cond_clients, group->mutex_clients);
    DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING(__FUNCTION__);DLT_STRING(":after  g_cond_wait(group->cond_clients, group->mutex_clients);client :");
          DLT_UINT((uintptr_t)client));
  }

  if(TRUE == group->timeout_expired)
  {
    DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "wait_for_client : Group timeout expired! ");
    ret = AfterWaitClientFinished_GroupTimeout;
  }
  else if(TRUE == group->reprocess_clients)
  {
    group->reprocess_clients = FALSE;
    DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "wait_for_client : REPROCESS! ");
    ret = AfterWaitClientFinished_ReprocessClient;
  }

  return ret;
}

static void wait_for_all_clients(NsmLcGroup *group)
{
  g_mutex_lock(group->mutex_clients);
  while((FALSE == group->timeout_expired) && (FALSE == all_clients_finished(group)))
  {
    g_cond_wait(group->cond_clients, group->mutex_clients);
  }
  g_mutex_unlock(group->mutex_clients);
}

static void deinit_group_thread(NsmLcGroup* group)
{
  DLT_LOG(nsm_main_dlt_ctx,
      DLT_LOG_INFO,
      DLT_STRING(__FUNCTION__);DLT_STRING(":");
      DLT_STRING(group->name));

  g_mutex_free(group->mutex_group);
  g_cond_free (group->cond_group);
  g_mutex_free(group->mutex_clients);
  g_cond_free(group->cond_clients);

  group->job_done = FALSE;
}

static void signal_dependencies(NsmLcGroup* group)
{
  g_mutex_lock(group->mutex_group);
  group->job_done = TRUE;
  g_cond_broadcast(group->cond_group);
  g_mutex_unlock(group->mutex_group);
}

static void init_group_thread(NsmLcGroup* group)
{
  DLT_LOG(nsm_main_dlt_ctx,
      DLT_LOG_INFO,
      DLT_STRING(__FUNCTION__);DLT_STRING(":");
      DLT_STRING(group->name));

  group->cond_group  = g_cond_new();
  group->mutex_group = g_mutex_new();
  group->job_done = FALSE;

  group->mutex_clients = g_mutex_new();
  group->cond_clients  = g_cond_new();
}

static gboolean all_clients_finished(NsmLcGroup *group)
{
  gboolean retval = TRUE;

  if(NULL != group)
  {
    GList* iter = NULL;

    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING(__FUNCTION__);DLT_STRING(":");
        DLT_STRING(group->name));

    iter = group->clients;
    while((NULL != iter) && (TRUE == retval))
    {
      NsmLcClient *client = (NsmLcClient*)(iter->data);
      if(NULL != client)
      {
        /* filter only clients that registered to the current shutdown state*/
        if((g_mode & client->mode_registered) == g_mode )
        {
          retval = client_finished(client);
        }
      }
      iter = iter->next;
    }
  }
  return retval;
}

/* TODO: Use glib function instead of own implementation. */
static gboolean nsm_lc_group_strv_contains (gchar **strv, const gchar *str)
{
  gboolean ret = FALSE;

  if((NULL != strv) && (NULL != str))
  {
    gchar **iter = strv;
    while ((FALSE == ret) && (NULL != *iter))
    {
      if(TRUE == g_str_equal(*iter, str))
      {
        ret = TRUE;
      }
      iter++;
    }
  }

  return ret;
}

static NsmLcGroupOrder nsm_lc_group_load_order(GKeyFile *file,
    const gchar *group,
    guint  defval)
{
  gchar *str_order = nsm_lc_group_load_string(file, group, "Order", "parallel");
  NsmLcGroupOrder order = defval;

  if(0 == g_strcmp0(str_order, "sequential"))
  {
    order = NSM_SHUTDOWNGROUP_SEQUENTIAL;
  }
  else
  if(0 == g_strcmp0(str_order, "parallel"))
  {
    order = NSM_SHUTDOWNGROUP_PARALLEL;
  }
  g_free(str_order);

  return order;
}

/**
 * nsm_lc_group_load_uint:
 * @file:   Valid pointer to loaded key file.
 * @group:  Group name, in which key exists
 * @keyConf:    Key name
 * @defval: Default return, if value can't be read.
 *
 * The function loads an unsigned integer from the given file, group and key.
 * If the key is not accessible or the read value is negative, the default
 * value is returned.
 *
 * Return value: Unsigned integer loaded from config file or default value.
 */
static guint nsm_lc_group_load_uint(GKeyFile *file,
    const gchar *group,
    const gchar *keyConf,
    guint  defval)
{
  GError *error  = NULL;
  gint    keyval = 0;
  guint   retVal = 0;

  /* Load value from key */
  keyval = g_key_file_get_integer(file, group, keyConf, &error);

  if(error == NULL)
  {
    /* Value from config could be read. Check if it is negative. */
    if(keyval >= 0)
    {
      retVal = (guint) keyval;
      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Loaded config value.");
      DLT_STRING("Group:"); DLT_STRING(group);
      DLT_STRING("Key:");   DLT_STRING(keyConf);
      DLT_STRING("Value:"); DLT_UINT(retVal));
    }
    else
    {
      /* Error. A negative number has been read. Use default value. */
      retVal = defval;
      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_WARN,
          DLT_STRING("NSM: Failed to load config value.");
      DLT_STRING("Error: Value out of range.");
      DLT_STRING("Group:"); DLT_STRING(group);
      DLT_STRING("Key:");   DLT_STRING(keyConf);
      DLT_STRING("Use default:"); DLT_UINT(retVal);
      );
    }
  }
  else
  {
    /* Error. Failed to load the value. Print error and use default value. */
    retVal = defval;
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_WARN,
        DLT_STRING("NSM: Failed to load config value.");
    DLT_STRING("Error: Could not get integer.");
    DLT_STRING("Group:");  DLT_STRING(group);
    DLT_STRING("Key:");    DLT_STRING(keyConf);
    DLT_STRING("Reason:"); DLT_STRING(error->message);
    DLT_STRING("Use default:"); DLT_UINT(retVal);
    );
    g_error_free(error);
  }
  return retVal;
}

/**
 * nsm_lc_group_load_string:
 * @file:   Valid pointer to loaded key file.
 * @group:  Group name, in which key resists
 * @key:    Key name
 * @defval: Default return, if value can't be read. May be NULL.
 *
 * The function loads a string list from the given file, group and key.
 * If the key is not accessible, the default value is returned.
 *
 *  Return value: Ptr. to a string array that has to be freed with
 *  g_free() (or %NULL if it was passed as @defval).
 */
static gchar*
nsm_lc_group_load_string(GKeyFile *file,
    const gchar    *group,
    const gchar    *key,
    gchar    *defval)
{
  /* Function local variables */
  GError  *error       = NULL;
  gchar   *retval      = NULL;

  /* Load value from key */
  retval = g_key_file_get_string(file, group, key,&error);

  if(error == NULL)
  {
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING("NSM: Loaded config value.");
        DLT_STRING("Group:"); DLT_STRING(group);
        DLT_STRING("Key:");   DLT_STRING(key);
        DLT_STRING("Value:"); DLT_STRING(retval));
  }
  else
  {
    /* Error. Failed to load the value. Print error and use default value. */
    retval = g_strdup(defval);

    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_WARN,
        DLT_STRING("NSM: Failed to load config value.");
        DLT_STRING("Error: Could not get string.");
        DLT_STRING("Group:");  DLT_STRING(group);
        DLT_STRING("Key:");    DLT_STRING(key);
        DLT_STRING("Reason:"); DLT_STRING(error->message));

    g_error_free(error);
  }

  return retval;
}

static void convert_dependencies_to_after()
{
  GList *gl = NULL;
  GList *before_list = NULL;
  GList *bfl = NULL;
  NsmLcGroup *before_group = NULL;
  gchar *name = NULL;

  gl = g_group_list;
  while (NULL != gl)
  {
    before_list = ((NsmLcGroup*)gl->data)->before;
    name = ((NsmLcGroup*)gl->data)->name;

    bfl = before_list;
    while(NULL != bfl)
    {
      GList *next = bfl->next;
      gchar *before_name = bfl->data;

      before_group = get_group_by_name(before_name);

      if(NULL == g_list_find_custom(before_group->after, name, (GCompareFunc)g_strcmp0))
      {
        before_group->after = g_list_prepend(before_group->after, g_strdup(name));
      }

      bfl = next;
    }
    gl = gl->next;
  }
}

static void print_group (NsmLcGroup* group)
{
  if(NULL != group)
  {

    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING("Group, name: ");DLT_STRING(group->name);
        DLT_STRING("; order: ");DLT_INT(group->order);
        DLT_STRING("; ShutDownTimeout: ");DLT_UINT(group->shutdown_timeout);
        DLT_STRING("; FastShutDownTimeout: ");DLT_UINT(group->fast_shutdown_timeout);
        DLT_STRING("; MaxClientTimeoutValue: ");DLT_UINT(group->max_client_timeout_value));

    DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "; before: ");
    if(NULL != group->before)
    {
      GList *before = group->before;
      while(NULL != before)
      {
        DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING((const char*)(before->data)));
        before = before->next;
      }
    }
    DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "; after: ");
    if(NULL != group->after)
    {
      GList *after = group->after;
      while(NULL != after)
      {
        DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING((const char*)(after->data)));
        after = after->next;
      }
    }
  }
}

static gboolean client_finished(NsmLcClient *client)
{
  gboolean retval = FALSE;

  if(NULL != client)
  {
    if((g_mode & client->mode_confirmed) == g_mode)
    {
      retval = TRUE;
    }
  }

  DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING(__FUNCTION__);DLT_STRING(" returns :");DLT_BOOL(retval);
        DLT_STRING("g_mode: ");DLT_UINT(g_mode);
        DLT_STRING("client: ");DLT_UINT((uintptr_t)client);
        DLT_STRING("mode_registered:");DLT_UINT(client->mode_registered);
        DLT_STRING("mode_requested:"); DLT_UINT(client->mode_requested);
        DLT_STRING("mode_confirmed:"); DLT_UINT(client->mode_confirmed);
  );

  return retval;
}

/*returns 0 on error*/
static gint get_cpu_count()
{
  gint cpu_count = 0;
  gchar *contents = NULL;

  g_file_get_contents(CPU_INFO_FILE, &contents, NULL, NULL);

  if(NULL != contents)
  {
    GRegex *regex = g_regex_new("processor", 0 , 0, NULL);
    GMatchInfo *info;
    g_regex_match(regex, contents, 0, &info);

    while(g_match_info_matches(info))
    {
      cpu_count++;
      g_match_info_next(info, NULL);
    }
    g_match_info_free(info);
    g_regex_unref(regex);
    g_free(contents);
  }

  return cpu_count;
}

/*If any edge is found after sorting the graph, then the graph has at least one cycle.*/
static gboolean graph_has_cycles()
{
  gboolean ret = FALSE;
  gint i;

  for (i = 0; ((FALSE == ret) && (i < g_group_count * g_group_count)); ++i)
  {
    ret = (g_group_adjacency_matrix[i] == 1)?TRUE:FALSE;
  }
  return ret;
}

static ShutDownModes_e convert_shutdown_mode(const guint mode)
{
  ShutDownModes_e ret = ShutDownModes_Last;

  switch(mode)
  {
    case NSM_SHUTDOWNTYPE_NOT:
    {
      ret = ShutDownModes_Not;
      break;
    }
    case NSM_SHUTDOWNTYPE_NORMAL:
    {
      ret = ShutDownModes_Normal;
      break;
    }
    case NSM_SHUTDOWNTYPE_FAST:
    {
      ret = ShutDownModes_Fast;
      break;
    }
    case NSM_SHUTDOWNTYPE_RUNUP:
    {
      ret = ShutDownModes_Runup;
      break;
    }
    default:
    {
      break;
    }
  }

  return ret;
}
static gpointer pool_finished(gpointer data)
{
  GThreadPool *pool = (GThreadPool*)(data);

  /*wait until all groups are finished*/
  g_thread_pool_free(pool, FALSE, TRUE);


  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: pool_finished. Setting system state to NsmNodeState_Shutdown"));


  nsm_states_set_node_to_shutdown();

  return NULL;
}

static void nsm_lc_group_call_groups(const guint mode)
{
  GList  *lptr = NULL;
  GThreadPool *pool = NULL;

  g_mode = mode;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
          DLT_STRING(__FUNCTION__);DLT_STRING(":mode:");DLT_UINT(mode);
          DLT_STRING("Creating thread pool with ");DLT_INT(g_max_thread_count);
          DLT_STRING(" thread(s)"));

  /* Create exclusive thread pool (it is the only one in NSM, so no need to
   * share the threads between it and other thread pools.*/
  pool = g_thread_pool_new(call_group, NULL, g_max_thread_count, TRUE, NULL);

  /*start the processing of the groups*/
  lptr = g_group_idx_list_sorted;
  while(lptr)
  {
    gint idx = GPOINTER_TO_INT(lptr->data);
    NsmLcGroup *group = g_list_nth_data(g_group_list, idx);

    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
            DLT_STRING("Pushing group:");DLT_STRING(group->name);
            DLT_STRING(" to thread pool."));

    g_thread_pool_push(pool, group, NULL);
    lptr = lptr->next;
  }

  g_thread_create(pool_finished, pool, FALSE, NULL);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
          DLT_STRING("All threads from thread pool finished their jobs."));
}
/*******************************************************************************
 *
 * Interfaces. Exported functions. See Header for detailed description.
 *
 *******************************************************************************/

NsmErrorStatus_e nsm_lc_group_complete_client(NsmLcClient* client)
{
  NsmLcGroup  *group = client->group;
  NsmErrorStatus_e ret = NsmErrorStatus_Ok;


  if(NULL != group)
  {

    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
             DLT_STRING("nsm_lc_group_complete_client called"));

    /*if it is a valid pointer, then "client" is already the pointer in the list of a group,
    so, there is no need to search it inside the list of its parent.*/
    g_mutex_lock(group->mutex_clients);
    g_cond_broadcast(group->cond_clients);
    g_mutex_unlock(group->mutex_clients);
  }
  else
  {
    ret = NsmErrorStatus_Parameter;
  }

  return ret;
}

NsmErrorStatus_e
nsm_lc_group_add_client(const gchar *group_name,
                        NsmLcClient *client)
{
  NsmLcGroup *group = get_group_by_name(group_name);
  NsmErrorStatus_e ret = NsmErrorStatus_Ok;

  client->group = group;

  if((NULL != group) && (NULL != client))
  {
    g_mutex_lock(group->mutex_clients);
    if(client->timeout > group->max_client_timeout_value)
    {
      client->timeout = group->max_client_timeout_value;
    }
    add_group_client(group, client);
    g_mutex_unlock(group->mutex_clients);
  }
  else
  {
    ret = NsmErrorStatus_Parameter;
  }
  return ret;
}

NsmErrorStatus_e nsm_lc_group_remove_client(NsmLcClient* client)
{
  NsmLcGroup *group = client->group;
  NsmErrorStatus_e ret = NsmErrorStatus_Ok;

  if(NULL != group)
  {
    g_mutex_lock(group->mutex_clients);
    group->clients = g_list_remove(group->clients, client);
    group->reprocess_clients = TRUE;
    g_cond_broadcast(group->cond_clients);
    g_mutex_unlock(group->mutex_clients);
    client->group = NULL;
  }
  else
  {
    ret = NsmErrorStatus_Parameter;
  }
  return ret;
}

void nsm_lc_group_init(void)
{
  gint max_thread_count = get_cpu_count();
  if(max_thread_count != CPU_INFO_ERROR)
  {
    g_max_thread_count = max_thread_count;
  }
  ml_thread = g_thread_create(main_loop_thread, NULL, TRUE, NULL);
}

void nsm_lc_group_deinit(void)
{
  GList  *lptr = NULL;

  if(g_main_loop_is_running(mainloop))
  {
   g_main_loop_quit(mainloop);
   g_main_loop_unref(mainloop);
  }

  DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "nsm_lc_group_deinit: after main loop quit");
  g_thread_join(ml_thread);

  /*deinit thread structures*/
  lptr = g_group_idx_list_sorted;
  while(lptr)
  {
    gint idx = GPOINTER_TO_INT(lptr->data);
    NsmLcGroup *group = g_list_nth_data(g_group_list, idx);

    deinit_group_thread(group);
    lptr = lptr->next;
  }

  g_list_free_full(g_group_list,(GDestroyNotify)nsm_lc_group_free_group);

  g_strfreev(g_group_names);
  g_free(g_group_adjacency_matrix);
  g_hash_table_destroy(g_group_index_table);
}

/**
 * nsm_lc_group_load:
 *
 * The function loads the configuration. If values are not accessible,
 * default values are used.
 *
 */
NsmErrorStatus_e nsm_lc_group_load_all(void)
{
  GKeyFile        *file  = NULL;
  GError          *error = NULL;

  NsmErrorStatus_e ret = NsmErrorStatus_Ok;

  file = g_key_file_new();

  DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, NSM_LC_GROUP_CFG_FILE);

  (void) g_key_file_load_from_file(file, NSM_LC_GROUP_CFG_FILE, G_KEY_FILE_NONE, &error);

  if(error == NULL)
  {
    gint i = 0;
    gchar **ptr = NULL;

    g_group_names = g_key_file_get_groups (file, (gsize*) &g_group_count);
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_INFO,
        DLT_STRING("group_count:");DLT_INT(g_group_count));

    g_group_adjacency_matrix = (gint*)g_new0(gint, g_group_count*g_group_count);

    /*create index table*/
    g_group_index_table = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    i = 0;
    ptr = g_group_names;
    while((NULL != *ptr))
    {
      g_hash_table_insert(g_group_index_table, g_strdup(*ptr), GINT_TO_POINTER(i));
      ptr++;
      i++;
    }

    ptr = g_group_names;
    while((NULL != *ptr))
    {
      NsmLcGroup* group;
      group = nsm_lc_group_load(file, *ptr);
      g_group_list = g_list_prepend(g_group_list, group);
      ptr++;
    }
    g_group_list = g_list_reverse(g_group_list);
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_ERROR,
        DLT_STRING("NSM: Failed to open configuration.");
        DLT_STRING("Error: Loading key file failed.");
        DLT_STRING("File:");    DLT_STRING(NSM_LC_GROUP_CFG_FILE);
        DLT_STRING("Reason:");  DLT_STRING(error->message));
    g_error_free(error);
    ret = NsmErrorStatus_Internal;
  }
  g_key_file_free(file);

  if(NsmErrorStatus_Ok == ret)
  {
    if (FALSE == sort_dependencies())
    {
      DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_FATAL, "Cyclic dependencies detected in the shutdown configuration file. Exiting...");
      ret = NsmErrorStatus_Internal;
    }
    else
    {
      GList  *lptr = NULL;

      /*print sorted groups*/
      lptr = g_group_idx_list_sorted;
      while(lptr)
      {
        gint idx = GPOINTER_TO_INT(lptr->data);
        NsmLcGroup *group = g_list_nth_data(g_group_list, idx);

        DLT_LOG_STRING(nsm_main_dlt_ctx, DLT_LOG_INFO, "Printing groups sorted by dependencies.");

        print_group(group);
        lptr = lptr->next;
      }

      /*init thread structures*/
      lptr = g_group_idx_list_sorted;
      while(lptr)
      {
        gint idx = GPOINTER_TO_INT(lptr->data);
        NsmLcGroup *group = g_list_nth_data(g_group_list, idx);

        init_group_thread(group);

        lptr = lptr->next;
      }

      if(TRUE == g_cyclic_dependecies_detected)
      {
        /*call groups sequentially*/
        g_max_thread_count = 1;
      }
    }
  }
  return ret;
}

NsmErrorStatus_e nsm_lc_group_set_mode(const guint mode)
{
  NsmErrorStatus_e ret = NsmErrorStatus_Ok;

  if(mode != g_mode)
  {
    ShutDownModes_e new_mode = convert_shutdown_mode(mode);
    ShutDownModes_e old_mode = convert_shutdown_mode(g_mode);

    /*if the modes are valid*/
    if( (ShutDownModes_Last != new_mode) && (ShutDownModes_Last != old_mode))
    {
      /*decide what to do in this transition*/
      ShutDownModeAction_e action = g_switch_mode_matrix[old_mode][new_mode];
      printf("Action : %d\n", action);

      switch(action)
      {

        case ShutDownModeAction_CallGroups:
        {
          g_mode = mode;
          DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING(__FUNCTION__);
                  DLT_STRING(": nsm_lc_group_call_groups: mode: ");DLT_UINT(mode));
          nsm_lc_group_call_groups(mode);
          break;
        }

        case ShutDownModeAction_SwitchMode:
        {
          g_mode = mode;
          DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING(__FUNCTION__);
                            DLT_STRING(": signal_groups_shutdown_state_changed: mode: ");DLT_UINT(mode));
          signal_groups_shutdown_state_changed();
          break;
        }

        default:
        {
          break;
        }
      }
    }
    /*One of the modes is out of range*/
    else
    {
      ret = NsmErrorStatus_Parameter;
    }
  }
  return ret;
}
