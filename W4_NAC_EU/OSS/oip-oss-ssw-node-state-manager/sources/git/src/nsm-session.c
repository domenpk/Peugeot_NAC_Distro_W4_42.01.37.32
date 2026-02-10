/*******************************************************************************
*
* Copyright (c) 2016 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* Implementation of the session handling
*
* The NodeStateManager (NSM) offers the possibility to register so-called
* sessions and provides their states. E. g. there can be a "PhoneSession"
* and NSMC will not initiate a shutdown while it is active. The session
* handling (registration and state handling) is implemented here.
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

/* Component header files                                          */
#include "nsm-session.h"               /* Own header               */
#include "NodeStateTypes.h"            /* NSM types                */
#include "nsm-nsmc.h"                  /* Inform NSMC              */

/* System header files                                             */
#include <glib.h>                      /* GLib lists               */
#include <gio/gio.h>                   /* GDBus                    */
#include <dlt.h>                       /* DLT traces               */
#include <string.h>                    /* memcpy                   */

/* Generated header files                                          */
#include "NodeStateLifecycleControl.h" /* LifecycleControl  object */
#include "NodeStateConsumer.h"         /* NodeStateConsumer object */


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/

DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Helper functions to compare objects in lists */
static gboolean nsm_session_is_platform_session(NsmSession_s *session);
static gint     nsm_session_ons_compare        (gconstpointer s1,
                                                gconstpointer s2);
static gint     nsm_session_ns_compare         (gconstpointer s1,
                                                gconstpointer s2);
static gint     nsm_session_o_compare          (gconstpointer s1,
                                                gconstpointer s2);

/* Internal helper functions */
static void             nsm_session_create_platform_sessions (void);
static NsmErrorStatus_e nsm_session_set_default_session_state(NsmSession_s *session,
                                                              gboolean      inform_bus,
                                                              gboolean      inform_machine);
static NsmErrorStatus_e nsm_session_set_product_session_state(NsmSession_s *session,
                                                              gboolean      inform_bus,
                                                              gboolean      inform_machine);
static void             nsm_session_publish_change           (NsmSession_s *session,
                                                              gboolean      inform_bus,
                                                              gboolean      inform_machine);

/* D-Bus callbacks */
static gboolean nsm_session_on_register_session  (NodeStateConsumer     *obj,
                                                  GDBusMethodInvocation *inv,
                                                  const gchar           *name,
                                                  const gchar           *owner,
                                                  const gint             seat,
                                                  const gint             state,
                                                  gpointer               data);
static gboolean nsm_session_on_set_session_state (NodeStateConsumer     *obj,
                                                  GDBusMethodInvocation *inv,
                                                  const gchar           *name,
                                                  const gchar           *owner,
                                                  const gint             seat,
                                                  const gint             state,
                                                  gpointer               data);
static gboolean nsm_session_on_unregister_session(NodeStateConsumer     *obj,
                                                  GDBusMethodInvocation *inv,
                                                  const gchar           *name,
                                                  const gchar           *owner,
                                                  const gint             seat,
                                                  gpointer               data);
static gboolean nsm_session_on_get_session_state (NodeStateConsumer     *obj,
                                                  GDBusMethodInvocation *inv,
                                                  const gchar           *name,
                                                  const gint             seat,
                                                  gpointer               data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* D-Bus consumer object that receives session calls */
static NodeStateConsumer *nsm_session_consumer = NULL;

/* List of active sessions and mutex to protect it */
static GMutex *nsm_session_mutex = NULL;
static GSList *nsm_session_list  = NULL;

/* Names of default sessions that will be automatically provided by NSM */
static const gchar* nsm_session_defaults[] = { "DiagnosisSession",
                                               "HevacSession",
                                               "HmiActiveSession",
                                               "NetworkActiveSession",
                                               "NetworkPassiveSession",
                                               "PdcSession",
                                               "PermanentModeSession",
                                               "PhoneSession",
                                               "RvcSession",
                                               "SwlSession",
                                               "ProductLcSession",
                                               "PlatformThermalSession",
                                               "PlatformSupplySession",
                                               "PersistencySession"
                                             };


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nsm_session_is_platform_session:
 *
 * @param session: Pointer to the session for which a check should be done, if
 * it is a platform session.
 * @return %TRUE:  The session is a "platform" session.
 *         %FALSE: The session is not a "platform" session.
 *
 * This helper function is called from various places to check if a session is
 * a "platform" session.
 */
static gboolean
nsm_session_is_platform_session(NsmSession_s *session)
{
  /* Function local variables */
  gboolean is_platform_session = FALSE;
  guint16  session_idx         = 0;

  for(session_idx = 0;
      (session_idx <  sizeof(nsm_session_defaults)/sizeof(gchar*))
      && (is_platform_session == FALSE);
      session_idx++)
  {
    is_platform_session = (g_strcmp0(session->sName,
                           nsm_session_defaults[session_idx]) == 0);
  }

  return is_platform_session;
}


/**
 * nsm_session_ons_compare:
 *
 * @param s1: Session from list
 * @param s2: Session to compare
 * @return -1: s1 < s2
 *          0: s1 = s2
 *          1: s1 > s2 (unused, because function not used for sorting)
 *
 * The function is used to "custom compare" and identify a session in the list
 * of sessions. It compares the "session name", the "session owner" and "seat".
 * Because the function is not used for sorting, the return value 1 is not used.
 */
static gint
nsm_session_ons_compare(gconstpointer s1,
                        gconstpointer s2)
{
  /* Function local variables. Cast the passed objects */
  NsmSession_s *list_session   = NULL;
  NsmSession_s *search_session = NULL;
  gint          retval         = 1;

  list_session   = (NsmSession_s*) s1;
  search_session = (NsmSession_s*) s2;

  if(g_strcmp0(list_session->sOwner,  search_session->sOwner) == 0)
  {
    retval = nsm_session_ns_compare(s1, s2);
  }
  else
  {
    retval = -1;    /* Session owners differ. Return -1.  */
  }

  return retval;    /* Return result of comparison        */
}


/**
 * nsm_session_ns_compare:
 *
 * @param s1: Session from list
 * @param s2: Session to compare
 * @return -1: s1 < s2
 *          0: s1 = s2
 *          1: s1 > s2 (unused, because function not used for sorting)
 *
 * The function is used to "custom compare" and identify a session in the list
 * of sessions. It compares the "session name" and "seat". Because the function
 * is not used for sorting, the return value 1 is not used.
 */
static gint
nsm_session_ns_compare(gconstpointer s1,
                       gconstpointer s2)
{
  NsmSession_s *list_session   = NULL;
  NsmSession_s *search_session = NULL;
  gint          retval         = 1;

  list_session   = (NsmSession_s*) s1;
  search_session = (NsmSession_s*) s2;

  /* Compare seats of the sessions. */
  if(list_session->enSeat == search_session->enSeat)
  {
    /* Seats are equal. Compare session names. */
    if(g_strcmp0(list_session->sName, search_session->sName) == 0)
    {
      retval = 0;  /* Session are equal. Return 0.      */
    }
    else
    {
      retval = -1; /* Session names differ. Return -1.  */
    }
  }
  else
  {
    retval = -1;   /* Session seats differ. Return -1.  */
  }

  return retval;
}


/**
 * nsm_session_o_compare:
 *
 * @param s1: Session from list
 * @param s2: Session to compare
 * @return -1: s1 < s2
 *          0: s1 = s2
 *          1: s1 > s2 (unused, because function not used for sorting)
 *
 * The function is used to "custom compare" and identify a session with a
 * special owner. Because the function is not used for sorting, the return
 * value 1 is not used.
 */
static gint
nsm_session_o_compare(gconstpointer s1,
                      gconstpointer s2)
{
  /* Function local variables. Cast the passed objects */
  NsmSession_s *list_session   = NULL;
  NsmSession_s *search_session = NULL;
  gint          retval         = 1;

  list_session   = (NsmSession_s*) s1;
  search_session = (NsmSession_s*) s2;

  /* Compare owners of the sessions */
  if(g_strcmp0(list_session->sOwner, search_session->sOwner) == 0)
  {
    retval = 0;  /* Owners are equal. Return 0.      */
  }
  else
  {
    retval = -1; /* Owners are different. Return -1. */
  }

  return retval; /* Return result of comparison      */
}


/**
 * nsm_session_create_platform_sessions:
 *
 * The function creates the platform sessions from
 * "nsm_session_default_sessions".
 */
static void
nsm_session_create_platform_sessions(void)
{
  NsmSession_s *new_session = NULL;
  guint         session_idx = 0;
  NsmSeat_e     seat_idx    = NsmSeat_NotSet;

  /* Configure the default sessions, which are always available */
  for(session_idx = 0;
      session_idx < sizeof(nsm_session_defaults)/sizeof(gchar*);
      session_idx++)
  {
    /* Create a session for every session name and seat */
    for(seat_idx = NsmSeat_NotSet + 1; seat_idx < NsmSeat_Last; seat_idx++)
    {
      new_session = g_new0(NsmSession_s, 1);

      g_strlcpy((gchar*) new_session->sName,
                nsm_session_defaults[session_idx],
                sizeof(new_session->sName));
      g_strlcpy((gchar*) new_session->sOwner,
                NSM_DEFAULT_SESSION_OWNER,
                sizeof(new_session->sOwner));
      new_session->enSeat  = seat_idx;
      new_session->enState = NsmSessionState_Inactive;

      nsm_session_list = g_slist_append(nsm_session_list, new_session);
    }
  }
}


/**
 * nsm_session_set_default_session_state:
 *
 * @param session: Pointer to structure where session name, owner, seat and
 * desired SessionState are defined.
 * @param inform_bus: Defines whether a D-Bus signal should be send on session
 * change.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about session change.
 * @return see %NsmErrorStatus_e
 *
 * The function is called when the state of a default session should be changed.
 */
static NsmErrorStatus_e
nsm_session_set_default_session_state(NsmSession_s *session,
                                      gboolean      inform_bus,
                                      gboolean      inform_machine)
{
  NsmErrorStatus_e  retval           = NsmErrorStatus_NotSet;
  GSList           *list_entry       = NULL;
  NsmSession_s     *existing_session = NULL;

  /* Lock the sessions to be able to change them! */
  g_mutex_lock(nsm_session_mutex);

  list_entry = g_slist_find_custom(nsm_session_list,
                                   session,
                                   &nsm_session_ns_compare);

  if(list_entry != NULL)
  {
    existing_session = (NsmSession_s*) list_entry->data;

    /* Check that the caller owns the session */
    if(g_strcmp0(existing_session->sOwner, session->sOwner) == 0)
    {
      retval = NsmErrorStatus_Ok;

      if(existing_session->enState != session->enState)
      {
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NSM: Changed default session's state.");
                DLT_STRING(" Application: "); DLT_STRING(existing_session->sOwner );
                DLT_STRING(" Session: ");     DLT_STRING(existing_session->sName  );
                DLT_STRING(" Seat: ");        DLT_INT(   existing_session->enSeat );
                DLT_STRING(" Old state: ");   DLT_INT(   existing_session->enState);
                DLT_STRING(" New state: ");   DLT_INT(   session->enState));

        existing_session->enState = session->enState;

        nsm_session_publish_change(existing_session, inform_bus, inform_machine);

        if(existing_session->enState == NsmSessionState_Inactive)
        {
          g_strlcpy(existing_session->sOwner,
                    NSM_DEFAULT_SESSION_OWNER,
                    sizeof(existing_session->sOwner));
        }
      }
    }
    else
    {
      /* The caller does not own session. Check if he can become the owner. */
      if(g_strcmp0(existing_session->sOwner, NSM_DEFAULT_SESSION_OWNER) == 0)
      {
        /* Session has no owner. New owner can obtain the session by setting it
         * to an "active" state */
        if(session->enState != NsmSessionState_Inactive)
        {
          /* The session has been activated. Overtake the owner. Broadcast new state. */
          retval = NsmErrorStatus_Ok;
          g_strlcpy(existing_session->sOwner,
                    session->sOwner,
                    sizeof(existing_session->sOwner));

          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_INFO,
                  DLT_STRING("NSM: Changed default session's state.");
                  DLT_STRING(" Application: "); DLT_STRING(existing_session->sOwner);
                  DLT_STRING(" Session: ");     DLT_STRING(existing_session->sName);
                  DLT_STRING(" Seat: ");        DLT_INT(   existing_session->enSeat);
                  DLT_STRING(" Old state: ");   DLT_INT(   existing_session->enState);
                  DLT_STRING(" New state: ");   DLT_INT(   session->enState));

          existing_session->enState = session->enState;

          nsm_session_publish_change(existing_session, inform_bus, inform_machine);
        }
        else
        {
          /* Session has no owner, but could not be activated because the
           * passed state is "inactive". */
          retval = NsmErrorStatus_Parameter;

          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_INFO,
                  DLT_STRING("NSM: Failed to enable default session. Passed state is 'inactive'. ");
                  DLT_STRING(" Session: ");                DLT_STRING(session->sName);
                  DLT_STRING(" Seat: ");                   DLT_INT(   session->enSeat);
                  DLT_STRING(" Owning     application: "); DLT_STRING(existing_session->sOwner);
                  DLT_STRING(" Requesting application: "); DLT_STRING(session->sOwner));
        }
      }
      else
      {
        /* The session owners do not match and the existing session has an owner */
        retval = NsmErrorStatus_Error;

        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NSM: Failed to set default session state. Session has another owner.");
                DLT_STRING(" Session: ");                DLT_STRING(session->sName);
                DLT_STRING(" Seat: ");                   DLT_INT(   session->enSeat);
                DLT_STRING(" Owning     application: "); DLT_STRING(existing_session->sOwner);
                DLT_STRING(" Requesting application: "); DLT_STRING(session->sOwner));
      }
    }
  }
  else
  {
    /* This should never happen, because the function is only called for default sessions! */
    retval = NsmErrorStatus_Internal;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Critical error. Default session not found in session list!");
            DLT_STRING(" Application: ");   DLT_STRING(session->sOwner);
            DLT_STRING(" Session: ");       DLT_STRING(session->sName);
            DLT_STRING(" Seat: ");          DLT_INT((gint) session->enSeat);
            DLT_STRING(" Desired state: "); DLT_INT((gint) session->enState));
  }

  /* Unlock the sessions again. */
  g_mutex_unlock(nsm_session_mutex);

  return retval;
}


/**
 * nsm_session_set_product_session_state:
 *
 * @param session: Pointer to structure where session name, owner, seat and
 * desired SessionState are defined.
 * @param inform_bus: Defines whether a D-Bus signal should be send on session
 * change.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about session change.
 *
 * The function is called when the state of a product session should be changed.
 */
static NsmErrorStatus_e
nsm_session_set_product_session_state(NsmSession_s *session,
                                      gboolean      inform_bus,
                                      gboolean      inform_machine)
{
  NsmErrorStatus_e  retval           = NsmErrorStatus_NotSet;
  GSList           *list_entry       = NULL;
  NsmSession_s     *existing_session = NULL;

  g_mutex_lock(nsm_session_mutex);

  list_entry = g_slist_find_custom(nsm_session_list,
                                   session,
                                   &nsm_session_ons_compare);

  if(list_entry != NULL)
  {
    retval = NsmErrorStatus_Ok;
    existing_session = (NsmSession_s*) list_entry->data;

    if(existing_session->enState != session->enState)
    {
      existing_session->enState = session->enState;
      nsm_session_publish_change(existing_session, inform_bus, inform_machine);
    }
  }
  else
  {
    retval = NsmErrorStatus_WrongSession;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to set session state. Session unknown.");
            DLT_STRING(" Application: ");   DLT_STRING(session->sOwner);
            DLT_STRING(" Session: ");       DLT_STRING(session->sName);
            DLT_STRING(" Seat: ");          DLT_INT(   session->enSeat);
            DLT_STRING(" Desired state: "); DLT_INT(   session->enState));
  }

  g_mutex_unlock(nsm_session_mutex);

  return retval;
}


/**
 * nsm_session_publish_change:
 *
 * @param session: Pointer to structure with updated session information.
 * @param inform_bus: Defines whether a D-Bus signal should be send on session
 * change.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about session change.
 *
 * The function is called when a session state changed. It informs the system
 * (IPC and StateMachine) about the changed session state.
 */
static void
nsm_session_publish_change(NsmSession_s *session,
                          gboolean      inform_bus,
                          gboolean      inform_machine)
{
  NsmErrorStatus_e nsmc_return = NsmErrorStatus_NotSet;

  if(inform_bus == TRUE)
  {

    node_state_consumer_emit_session_state_changed(nsm_session_consumer,
                                                   session->sName,
                                                   (gint) session->enSeat,
                                                   (gint) session->enState);
  }

  if(inform_machine == TRUE)
  {

    nsmc_return = nsm_nsmc_set_data(NsmDataType_SessionState,
                                    session,
                                    sizeof(NsmSession_s));

    if(nsmc_return != NsmErrorStatus_Ok)
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to inform state machine about changed session state.");
              DLT_STRING(" State machine returned: "); DLT_INT(nsmc_return);
              DLT_STRING(" Application: ");            DLT_STRING(session->sOwner);
              DLT_STRING(" Session: ");                DLT_STRING(session->sName);
              DLT_STRING(" Seat: ");                   DLT_INT(session->enSeat);
              DLT_STRING(" Desired state: ");          DLT_INT(session->enState));
    }
  }
}


/**
 * nsm_session_on_register_session:
 *
 * @param obj:   Pointer to a NodeStateConsumer object
 * @param inv:   Pointer to method invocation object
 * @param name:  Name of the new session
 * @param owner: Owner of the session.
 * @param seat:  Seat of the new session.
 * @param state: Initial state of the new session
 * @param data:  Optionally user data (not used)
 * @return:      Always %TRUE.
 *
 * The function is called from the g_main_loop, when a new session should be registered.
 * It checks the passed parameters and creates a NsmSession_s structure of them.
 * If everything is ok, the new session will be created and the system and
 * StateMachine will be informed.
 */
static gboolean
nsm_session_on_register_session(NodeStateConsumer     *obj,
                                GDBusMethodInvocation *inv,
                                const gchar           *name,
                                const gchar           *owner,
                                const gint             seat,
                                const gint             state,
                                G_GNUC_UNUSED gpointer data)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;
  glong            name_len  = 0;
  glong            owner_len = 0;
  NsmSession_s     session;

  /* Check if the passed parameters are valid */
  name_len  = g_utf8_strlen(name,  -1);
  owner_len = g_utf8_strlen(owner, -1);

  if(    (name_len           <  NSM_MAX_SESSION_NAME_LENGTH )
      && (owner_len          <  NSM_MAX_SESSION_OWNER_LENGTH)
      && (((NsmSeat_e) seat) >  NsmSeat_NotSet              )
      && (((NsmSeat_e) seat) <  NsmSeat_Last                ))
  {
    /* Initialize temporary session object to check if session already exists */
    g_strlcpy((gchar*) session.sName,  name,  sizeof(session.sName) );
    g_strlcpy((gchar*) session.sOwner, owner, sizeof(session.sOwner));
    session.enSeat  = (NsmSeat_e) seat;
    session.enState = (NsmSessionState_e) state;

    retval = nsm_session_register(&session, TRUE, TRUE);
  }
  else
  {
    /* Error: A parameter with an invalid value has been passed */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to register session. Invalid parameter.");
            DLT_STRING("Name:");  DLT_STRING(name);
            DLT_STRING("Owner:"); DLT_STRING(owner);
            DLT_STRING("Seat:");  DLT_INT(seat);
            DLT_STRING("Initial state:"); DLT_INT(state));
  }

  node_state_consumer_complete_register_session(obj, inv, (gint) retval);

  return TRUE;
}


/**
 * nsm_session_on_set_session_state:
 *
 * @param obj:   Pointer to a NodeStateConsumer object
 * @param inv:   Pointer to method invocation object
 * @param name:  Name of the session whose state should be set
 * @param owner: Owner of the session.
 * @param seat:  Seat of the changed session.
 * @param state: New state of the session
 * @param data:  Optionally user data (not used)
 * @return:      Always %TRUE.
 *
 * The function is called from the g_main_loop when a session state should be
 * set. It checks the passed parameters and creates a NsmSession_s structure of
 * them. If everything is ok, the state of the session will be set accordingly.
 */
static gboolean
nsm_session_on_set_session_state(NodeStateConsumer     *obj,
                                 GDBusMethodInvocation *inv,
                                 const gchar           *name,
                                 const gchar           *owner,
                                 const gint             seat,
                                 const gint             state,
                                 G_GNUC_UNUSED gpointer data)
{
  NsmErrorStatus_e retval        = NsmErrorStatus_NotSet;
  glong            name_len      = 0;
  glong            owner_len     = 0;
  NsmSession_s     session       = {{0}, {0}, 0, 0};

  /* Check if the passed parameters are valid */
  name_len  = g_utf8_strlen(name,  -1);
  owner_len = g_utf8_strlen(owner, -1);

  if(    (name_len  < NSM_MAX_SESSION_NAME_LENGTH )
      && (owner_len < NSM_MAX_SESSION_OWNER_LENGTH))
  {
    /* Build session object to pass it internally */
    g_strlcpy((gchar*) session.sName,  name,  sizeof(session.sName) );
    g_strlcpy((gchar*) session.sOwner, owner, sizeof(session.sOwner));
    session.enSeat  = (NsmSeat_e) seat;
    session.enState = (NsmSessionState_e) state;

    retval = nsm_session_set_state(&session, TRUE, TRUE);
  }
  else
  {
    /* Error: Invalid parameter. The session or owner name is to long. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to set session state. Invalid parameter.");
            DLT_STRING(" Name: "); DLT_STRING(name);
            DLT_STRING(" Owner: "); DLT_STRING(owner);
            DLT_STRING(" Seat: "); DLT_INT(seat));
  }

  node_state_consumer_complete_set_session_state(obj, inv, (gint) retval);

  return TRUE;
}


/**
 * nsm_session_on_get_session_state:
 *
 * @param obj:   Pointer to a NodeStateConsumer object.
 * @param inv:   Pointer to method invocation object.
 * @param name:  Name of the session whose state should be get.
 * @param seat:  Seat of the session whose state should be get.
 * @param data:  Optionally user data (not used)
 * @return:      Always %TRUE.
 *
 * The function is called from the g_main_loop a session state should be
 * retrieved.
 */
static gboolean
nsm_session_on_get_session_state(NodeStateConsumer     *obj,
                                 GDBusMethodInvocation *inv,
                                 const gchar           *name,
                                 const gint             seat,
                                 G_GNUC_UNUSED gpointer data)
{
  NsmErrorStatus_e  retval   = NsmErrorStatus_NotSet;
  NsmSessionState_e state    = NsmSessionState_Unregistered;
  glong             name_len = 0;
  NsmSession_s      session  = {{0}, {0}, 0, 0};

  /* Check if the passed parameters are valid */
  name_len = g_utf8_strlen(name, -1);

  if(name_len < NSM_MAX_SESSION_OWNER_LENGTH)
  {
    /* Search for session with name, seat and owner. */
    session.enSeat = (NsmSeat_e) seat;
    g_strlcpy((gchar*) session.sName, name, sizeof(session.sName) );

    retval = nsm_session_get_state(&session);
    state = session.enState;
  }
  else
  {
    /* Error: Invalid parameter. The session or owner name is to long. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to get session state. The session name is to long.");
            DLT_STRING(" Name: "); DLT_STRING(name);
            DLT_STRING(" Seat: "); DLT_INT(seat));
  }

  node_state_consumer_complete_get_session_state(obj,
                                                 inv,
                                                 (gint) state,
                                                 (gint) retval);

  return TRUE;
}


/**
 * nsm_session_on_unregister_session:
 *
 * @param obj:   Pointer to a NodeStateConsumer object
 * @param inv:   Pointer to method invocation object
 * @param name:  Name of the session that should be unregistered
 * @param owner: Owner of the session.
 * @param seat:  Seat of the session.
 * @param data:  Optionally user data (not used)
 * @return:      Always %TRUE.
 *
 * The function is called from the g_main_loop, when a session should be
 * unregistered.
 */
static gboolean
nsm_session_on_unregister_session(NodeStateConsumer     *obj,
                                  GDBusMethodInvocation *inv,
                                  const gchar           *name,
                                  const gchar           *owner,
                                  const gint             seat,
                                  G_GNUC_UNUSED gpointer data)
{
  NsmErrorStatus_e retval    = NsmErrorStatus_NotSet;
  glong            name_len  = 0;
  glong            owner_len = 0;
  NsmSession_s     session   = {{0}, {0}, 0, 0};

  /* Check if the passed parameters are valid */
  name_len  = g_utf8_strlen(name,  -1);
  owner_len = g_utf8_strlen(owner, -1);

  if(   (name_len  < NSM_MAX_SESSION_NAME_LENGTH )
     && (owner_len < NSM_MAX_SESSION_OWNER_LENGTH))
  {
    /* Assign seat, session name and owner to search for session */
    session.enSeat = (NsmSeat_e) seat;
    g_strlcpy((gchar*) session.sName,  name,  sizeof(session.sName) );
    g_strlcpy((gchar*) session.sOwner, owner, sizeof(session.sOwner));

    retval = nsm_session_unregister(&session, TRUE, TRUE);
  }
  else
  {
    /* Error: Invalid parameter. The session or owner name is to long. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to unregister session. The session or owner name is to long.");
            DLT_STRING(" Name: ");  DLT_STRING(name);
            DLT_STRING(" Owner: "); DLT_STRING(owner);
            DLT_STRING(" Seat: ");  DLT_INT(seat));
  }

  node_state_consumer_complete_un_register_session(obj, inv, (gint) retval);

  return TRUE;
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * nsm_session_init:
 *
 * The function initializes the session sub system. It creates the default
 * sessions and mutexes.
 */
void
nsm_session_init(void)
{
  nsm_session_consumer = NULL;
  nsm_session_list     = NULL;
  nsm_session_mutex    = NULL;

  nsm_session_create_platform_sessions();
  nsm_session_mutex = g_mutex_new();
}


/**
 * nsm_session_connect_signals:
 * @param consumer: Poiunter to NodeStateConsumer D-Bus skeleton object.
 *
 * The function connects the D-Bus callbacks for the session handling to the
 * consumer D-Bus skeleton.
 */
void
nsm_session_connect_signals(NodeStateConsumer *consumer)
{
  nsm_session_consumer = consumer;

  (void) g_signal_connect(nsm_session_consumer,
                          "handle-register-session",
                          G_CALLBACK(nsm_session_on_register_session),
                          NULL);
  (void) g_signal_connect(nsm_session_consumer,
                          "handle-un-register-session",
                          G_CALLBACK(nsm_session_on_unregister_session),
                          NULL);
  (void) g_signal_connect(consumer,
                          "handle-get-session-state",
                          G_CALLBACK(nsm_session_on_get_session_state),
                          NULL);
  (void) g_signal_connect(consumer,
                          "handle-set-session-state",
                          G_CALLBACK(nsm_session_on_set_session_state),
                          NULL);
}


/**
 * nsm_session_register:
 *
 * @session: Pointer to NsmSession_s structure containing data to register a
 *           session.
 * @inform_bus: Flag whether the a dbus signal should be send to inform about
 *                  the new session.
 * @inform_machine: Flag whether NSMC should be informed about the new session.
 * @return: %NsmErrorStatus_Ok: The session could be registred.
 *          %NsmErrorStatus_WrongSession: The session already exists.
 *          %NsmErrorStatus_WrongParameter: Incorretc parameter.
 *
 * The internal function is used to register a session. It is either called
 * from the dbus callback or it is called via the internal context of the NSMC.
 */
NsmErrorStatus_e
nsm_session_register(NsmSession_s *session,
                     gboolean      inform_bus,
                     gboolean      inform_machine)
{
  NsmErrorStatus_e  retval      = NsmErrorStatus_NotSet;
  NsmSession_s     *new_session = NULL;
  GSList           *list_entry  = NULL;

  if(    (g_strcmp0(session->sOwner, NSM_DEFAULT_SESSION_OWNER) != 0)
      && (session->enState > NsmSessionState_Unregistered))
  {
    if(nsm_session_is_platform_session(session) == FALSE)
    {
      g_mutex_lock(nsm_session_mutex);

      list_entry = g_slist_find_custom(nsm_session_list,
                                       session,
                                       &nsm_session_ns_compare);

      if(list_entry == NULL)
      {
        retval = NsmErrorStatus_Ok;

        new_session = g_new0(NsmSession_s, 1);
        memcpy(new_session, session, sizeof(NsmSession_s));

        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NSM: Registered session.");
                DLT_STRING(" Name: ");          DLT_STRING(session->sName);
                DLT_STRING(" Owner: ");         DLT_STRING(session->sOwner);
                DLT_STRING(" Seat: ");          DLT_INT((gint) session->enSeat);
                DLT_STRING(" Initial state: "); DLT_INT((gint) session->enState));

        /* Return OK and append new object */
        nsm_session_list = g_slist_append(nsm_session_list, new_session);

        /* Inform D-Bus and StateMachine about the new session. */
        nsm_session_publish_change(new_session, inform_bus, inform_machine);
      }
      else
      {
        /* Error: The session already exists. Don't store passed state. */
        retval = NsmErrorStatus_WrongSession;
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_WARN,
                DLT_STRING("NSM: Failed to register session. Session already exists.");
                DLT_STRING(" Name: ");          DLT_STRING(session->sName);
                DLT_STRING(" Owner: ");         DLT_STRING(session->sOwner);
                DLT_STRING(" Seat: ");          DLT_INT((gint) session->enSeat);
                DLT_STRING(" Initial state: "), DLT_INT((gint) session->enState));
      }

      g_mutex_unlock(nsm_session_mutex);
    }
    else
    {
      /* Error: It is not allowed to re-register a default session! */
      retval = NsmErrorStatus_Parameter;
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to register session. Re-Registration of default session not allowed.");
              DLT_STRING(" Name: ");          DLT_STRING(session->sName);
              DLT_STRING(" Owner: ");         DLT_STRING(session->sOwner);
              DLT_STRING(" Seat: ");          DLT_INT((gint) session->enSeat);
              DLT_STRING(" Initial state: "); DLT_INT((gint) session->enState));
    }
  }
  else
  {
    /* Error: A parameter with an invalid value has been passed */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to register session. Invalid owner or state.");
            DLT_STRING(" Name: ");          DLT_STRING(session->sName);
            DLT_STRING(" Owner: ");         DLT_STRING(session->sOwner);
            DLT_STRING(" Seat: ");          DLT_INT((gint) session->enSeat);
            DLT_STRING(" Initial state: "); DLT_INT((gint) session->enState));
  }

  return retval;
}


/**
 * nsm_session_set_state:
 *
 * @param session: Pointer to structure where session name, owner, seat and
 * desired session state are defined.
 * @param inform_bus: Defines whether a D-Bus signal should be send on session
 * change.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about session change.
 * @return see %NsmErrorStatus_e
 *
 * The function is called from IPC and StateMachine to set a session state.
 */
NsmErrorStatus_e
nsm_session_set_state(NsmSession_s *session,
                      gboolean      inform_bus,
                      gboolean      inform_machine)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  /* Check if the passed parameters are valid. */
  if(   (g_strcmp0(session->sOwner, NSM_DEFAULT_SESSION_OWNER) != 0)
     && (session->enState > NsmSessionState_Unregistered           )
     && (session->enSeat  >  NsmSeat_NotSet                        )
     && (session->enSeat  <  NsmSeat_Last                          ))
  {
    /* Parameters are valid. Check if a platform session state is set */
    if(nsm_session_is_platform_session(session) == TRUE)
    {
      retval = nsm_session_set_default_session_state(session,
                                                     inform_bus,
                                                     inform_machine);
    }
    else
    {
      retval = nsm_session_set_product_session_state(session,
                                                     inform_bus,
                                                     inform_machine);
    }
  }
  else
  {
    /* Error: An invalid parameter has been passed. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to change session state. Invalid paramter.");
            DLT_STRING(" Application: ");   DLT_STRING(session->sOwner);
            DLT_STRING(" Session: ");       DLT_STRING(session->sName);
            DLT_STRING(" Seat: ");          DLT_INT(session->enSeat);
            DLT_STRING(" Desired state: "); DLT_INT(session->enState));
  }

  return retval;
}


/**
 * nsm_session_get_state:
 *
 * @param session: Pointer to structure where session name, owner and seat are
 * defined and SessionState will be set.
 *
 * @return see %NsmErrorStatus_e
 *
 * The function is called when the state of a default session should be changed.
 */
NsmErrorStatus_e
nsm_session_get_state(NsmSession_s *session)
{
  NsmErrorStatus_e  retval           = NsmErrorStatus_NotSet;
  NsmSession_s     *existing_session = NULL;
  GSList           *list_entry       = NULL;

  g_mutex_lock(nsm_session_mutex);

  /* Search for session with name, seat and owner. */
  list_entry = g_slist_find_custom(nsm_session_list,
                                   session,
                                   &nsm_session_ns_compare);

  if(list_entry != NULL)
  {
    /* Found the session in the list. Return its state. */
    retval           = NsmErrorStatus_Ok;
    existing_session = (NsmSession_s*) list_entry->data;
    session->enState = existing_session->enState;
  }
  else
  {
    /* Error: The session is unknown. */
    retval = NsmErrorStatus_WrongSession;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NSM: Failed to retrieve session state. Unknown session.");
            DLT_STRING(" Session: "); DLT_STRING(session->sName),
            DLT_STRING(" Seat: ");    DLT_INT(   session->enSeat));
  }

  g_mutex_unlock(nsm_session_mutex);

  return retval;
}


/**
 * nsm_session_unregister:
 *
 * @session: Pointer to NsmSession_s structure containing data to register a
 *           session.
 * @inform_bus: Flag whether the a dbus signal should be send to inform about
 *                  the new session.
 * @inform_machine: Flag whether NSMC should be informed about the new session.
 *
 * @return: %NsmErrorStatus_Ok: The session could be registred.
 *          %NsmErrorStatus_WrongSession: The session already exists.
 *          %NsmErrorStatus_WrongParameter: Incorretc parameter.
 *
 * The internal function is used to unregister a session. It is either called
 * from the dbus callback or it is called via the internal context of the NSMC.
 */
NsmErrorStatus_e
nsm_session_unregister(NsmSession_s *session,
                       gboolean      inform_bus,
                       gboolean      inform_machine)
{
  NsmErrorStatus_e  retval           = NsmErrorStatus_NotSet;
  NsmSession_s     *existing_session = NULL;
  GSList           *list_entry       = NULL;

  if(nsm_session_is_platform_session(session) == FALSE)
  {
    g_mutex_lock(nsm_session_mutex);

    list_entry = g_slist_find_custom(nsm_session_list,
                                     session,
                                     &nsm_session_ons_compare);

    /* Check if the session exists */
    if(list_entry != NULL)
    {
      /* Found the session in the list. Now remove it. */
      retval = NsmErrorStatus_Ok;
      existing_session = (NsmSession_s*) list_entry->data;

      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Unregistered session.");
              DLT_STRING(" Name: ");  DLT_STRING(existing_session->sName);
              DLT_STRING(" Owner: "); DLT_STRING(existing_session->sOwner);
              DLT_STRING(" Seat: ");  DLT_INT(existing_session->enSeat);
              DLT_STRING(" Last state: "); DLT_INT(existing_session->enState));

      existing_session->enState = NsmSessionState_Unregistered;

      /* Inform D-Bus and StateMachine about the unregistered session */
      nsm_session_publish_change(existing_session, inform_bus, inform_machine);

      g_free(existing_session);
      nsm_session_list = g_slist_remove(nsm_session_list, existing_session);
    }
    else
    {
      /* Error: The session is unknown. */
      retval = NsmErrorStatus_WrongSession;
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NSM: Failed to unregister session. Session unknown.");
              DLT_STRING(" Name: ");  DLT_STRING(session->sName);
              DLT_STRING(" Owner: "); DLT_STRING(session->sOwner);
              DLT_STRING(" Seat: ");  DLT_INT((gint) session->enSeat));
    }

    g_mutex_unlock(nsm_session_mutex);
  }
  else
  {
    /* Error: The passed session is a "platform" session. */
    retval = NsmErrorStatus_WrongSession;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to unregister session. The session is a platform session.");
            DLT_STRING(" Name: ");  DLT_STRING(session->sName);
            DLT_STRING(" Owner: "); DLT_STRING(session->sOwner);
            DLT_STRING(" Seat: ");  DLT_INT((gint) session->enSeat));
  }

  return retval;
}


/**
 * nsm_session_disable_for_app:
 *
 * @param app_name: Name of the application whose session should be disabled.
 *
 * The helper function is called by 'NSM__enSetAppStateFailed', when an
 * application failed. It looks for sessions that have been registered by the
 * app.
 */
void
nsm_session_disable_for_app(const gchar *app_name)
{
  /* Function local variables */
  GSList       *list_entry       = NULL;
  NsmSession_s *existing_session = NULL;
  NsmSession_s  search_session   = {{0}, {0}, 0, 0};

  /* Set owner of the session (to AppName) to search for sessions of the app */
  g_strlcpy(search_session.sOwner,
            app_name,
            sizeof(search_session.sOwner));

  g_mutex_lock(nsm_session_mutex);
  list_entry = g_slist_find_custom(nsm_session_list,
                                   &search_session,
                                   &nsm_session_o_compare);

  if(list_entry != NULL)
  {
    /* Found at least one session. */
    do
    {
      /* Get the session object for the list entry */
      existing_session = (NsmSession_s*) list_entry->data;
      existing_session->enState = NsmSessionState_Unregistered;

      /* Inform D-Bus and StateMachine that a session became invalid */
      nsm_session_publish_change(existing_session, TRUE, TRUE);

      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: A session has become invalid, because an application failed.");
              DLT_STRING(" Application: "); DLT_STRING(existing_session->sOwner);
              DLT_STRING(" Session: ");     DLT_STRING(existing_session->sName);
              DLT_STRING(" Seat: ");        DLT_INT((gint) existing_session->enSeat);
              DLT_STRING(" State: ");       DLT_INT((gint) existing_session->enState));

      /* Remove or "reset" session */
      if(nsm_session_is_platform_session(existing_session) == TRUE)
      {
        /* It is a default session. Don't remove it. Set owner to NSM again. */
        g_strlcpy(existing_session->sOwner,
                  NSM_DEFAULT_SESSION_OWNER,
                  sizeof(existing_session->sOwner));
      }
      else
      {
        /* The session has been registered by a failed app. Remove it. */
        nsm_session_list = g_slist_remove(nsm_session_list, existing_session);
        g_free(existing_session);
      }

      /* Try to find the next session that had been registered for the app. */
      list_entry = g_slist_find_custom(nsm_session_list,
                                       &search_session,
                                       &nsm_session_o_compare);
    } while(list_entry != NULL);
  }
  else
  {
    /* There have been no session registered for this application. */
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: There had been no registered sessions.");
            DLT_STRING(" Application: "); DLT_STRING(app_name));
  }

  g_mutex_unlock(nsm_session_mutex);
}


/**
 * nsm_session_deinit:
 *
 * The function deinitializes the session sub system. It frees all allocated
 * sessions.
 */
void
nsm_session_deinit(void)
{
  g_mutex_free(nsm_session_mutex);
  g_slist_free_full(nsm_session_list, &g_free);
}

