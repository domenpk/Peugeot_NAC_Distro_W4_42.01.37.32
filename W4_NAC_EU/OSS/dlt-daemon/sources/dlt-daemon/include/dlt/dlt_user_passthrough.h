/** Auto-Generated interface from UML Model OIP.rpy: "dlt_user_passthrough in Repository::sswLogAndTrace::Tracing::Concept::Interface::dlt_user_passthrough" */
/** Created at 2015-03-06 11:35:51 by uid66505 */
/** Used tool: InterfaceExporter v1.4.1 */

#ifndef __DLT_USER_PASSTHROUGH_H
#define __DLT_USER_PASSTHROUGH_H

 /**
  \par CM-Info:
  \verbatim
  - %name: dlt_user_passthrough.h %
  - %full_filespec: dlt_user_passthrough.h-1:incl:CSP_WZ#1 %
  - %date_created: Fri, 6, Mar 2015 11:35 Central European Time AM %
  - %derived_by: uid66505 %
  \endverbatim

  \file    dlt_user_passthrough.h
  \brief   Passthrough extension for DLT.

  \par Responsibility
  - SW-Subsystem:         System Software - SSW
  - SW-Domain:            Log&Trace
  - Interface Visibility: Public
  - Package ID:           INTM (http://rbg124rc/wikiOIP) 
 \par change history
  \verbatim
  Date       Author    Version  Description
  2015-03-03 uid66505  Initial version of the interface
  \endverbatim

  \par Copyright Notice:
  \verbatim
  Copyright (C) 2015
  Continental Automotive GmbH
  Alle Rechte vorbehalten. All Rights Reserved.
  The reproduction, transmission or use of this document or its contents is
  not permitted without express written authority.
  Offenders will be liable for damages. All rights, including rights created
  by patent grant or registration of a utility model or design, are reserved.
  \endverbatim
 */     
/** \ingroup SSW_LOGT */
/** \defgroup DLT_USER_PASSTHROUGH DLT passthrough extension interface
 *  \{
 */
/** \defgroup DLT_USER_PASSTHROUGH_INTERFACE API document
 *  \{
 */
 
#ifdef __cplusplus
extern "C"
{
#endif

/** Module version, use SswVersion to interprete the value
The lower significant byte is equal 0 for released version only
*/
#define     DLT_USER_PASSTHROUGH_INTERFACE_VERSION            (0x01000000U)

/*****************************************************************************
  HEADER FILE INCLUDES
******************************************************************************/
#include <stdio.h>
#include "dlt_user.h"
#include "dlt_user_macros.h"
/*****************************************************************************
  CONSTANTS
******************************************************************************/
/*****************************************************************************
  TYPE
******************************************************************************/
/** Type declaration of passthrough callback function. See ::dlt_register_passthrough_app for details. */
typedef void  (* dlt_passthrough_callback)(const char *control_msg, uint32_t msg_length);
/*****************************************************************************
* GLOBAL VARIABLES
******************************************************************************/
/*****************************************************************************
* FUNCTION PROTOTYPE
******************************************************************************/
/** \brief Register a passthrough application in the daemon.
  \param[in] appid four byte long character array with the application id
  \param[in] description long name of the application
  \param[in] callback pointer to callback function which gets the control message requests send to be forwarded to the remote DLT
  \return 0 on success \n
  -1 on error
                              
  Use this function instead of dlt_register_app to register a passthrough application. 
  The application will then get control requests via the internal FIFO. 
  To unregister please use the dlt_unregister_passthrough_app function. 
  For this passthrough application all functions from dlt_user.h 
  (except dlt_register_app and dlt_unregister_app) and all macros from dlt_user_macros.h 
  (except DLT_REGISTER_APP and DLT_UNREGISTER_APP) can be used.
  
  The control requests are forwarded to each passthrough application via the callback function.
  
  Info: To pass-through a trace or a control response please call dlt_forward_msg() from 
  dlt_user.h. The passthrough interface is not required for this.
  
*/
int dlt_register_passthrough_app(const char * appid,const char * description,const dlt_passthrough_callback callback);

/** \brief Unregister a passthrough application in the daemon.
  
  \return 0 on success \n
  -1 on error
                              
  Unregister a passthrough application in the daemon. 
  This function has to be called when finishing using an application.
*/
int dlt_unregister_passthrough_app(void);

/*****************************************************************************
* MACROS
******************************************************************************/
/** \brief Register a passthrough application in the daemon.
                              
  See ::dlt_register_passthrough_app for details.
*/
#define DLT_REGISTER_PASSTHROUGH_APP(APPID,DESCRIPTION,CALLBACK) do {\
	(void)dlt_check_library_version(_DLT_PACKAGE_MAJOR_VERSION, _DLT_PACKAGE_MINOR_VERSION ); \
	(void)dlt_register_passthrough_app( APPID, DESCRIPTION, CALLBACK);} while(DLT_FALSE)
/** \brief Unregister a passthrough application in the daemon.
  
  See ::dlt_unregister_passthrough_app for details.
*/
#define DLT_UNREGISTER_PASSTHROUGH_APP() do{\
	(void)dlt_unregister_passthrough_app();} while(DLT_FALSE)
#ifdef __cplusplus
}
#endif
/** \} */ /** End of DLT_USER_PASSTHROUGH_INTERFACE */
/** \} */ /** End of DLT_USER_PASSTHROUGH */
#endif /** __DLT_USER_PASSTHROUGH_H */
