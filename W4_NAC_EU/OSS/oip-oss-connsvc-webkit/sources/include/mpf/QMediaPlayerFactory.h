/**
* @file    
*          QMediaPlayerFactory.h
* @brief
*        	Rhapsody: 7.6.1  
* 
* @par Responsible Developer:
*          - uid66221
* @par PL:
*          - Holger Foehre
*          - Continental Automotive GmbH
* @par Responsible Architect:
*          - uid66221
*          - Continental Automotive GmbH
* @par Project or Platform:
*          OIP
* @par OS-Version:
*          Linux
* @par SW-Component:
*          QMediaPlayerFactory
* @par SW-Package:
*          QMediaPlayerFactory 
* @par PackageID:
* 
*
* @par Bugs: 
*        
* @note 
*
* @par Description:
*          
* 
* @par Module-History (last 10 changes):
* @verbatim
*  Date                  Author       Reason
*  Wed, 2, Jan 2013     uid66221       
*  
* @endverbatim
*
* @par Copyright Notice:
* @verbatim
* Copyright (C) 2008
* Continental Automotive GmbH
* Alle Rechte vorbehalten. All Rights Reserved.
* The reproduction, transmission or use of this document or its contents is
* not permitted without express written authority.
* Offenders will be liable for damages. All rights, including rights created
* by patent grant or registration of a utility model or design, are reserved.
* @endverbatim
* @ingroup <doxygen group>
*/
/** @ingroup <doxygen group> */  /* high level group defined in doxygen.h */


#ifndef CVTO_QMediaPlayerFactory_H
#define CVTO_QMediaPlayerFactory_H

#include "qwebkitglobal.h"

namespace WebCore
{
    //## dependency CMediaPlayerFactory
    class CMediaPlayerFactory;
}

//## operation setMediaPlayerProvider(QMediaPlayerProvider)
class  QMediaPlayerProvider;

//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QMediaPlayerFactory
/*!
* 
*/

//#ifndef QT_STATIC
//#  if !defined(QT_BUILD_WEBKITWIDGETS_LIB) && defined(BUILDING_WEBKIT)
//#      error QWEBKIT_EXPORT_Q_DECL_EXPORT
//#  else
//#      error QWEBKIT_EXPORT_Q_DECL_IMPORT
//#  endif
//#  if defined(QT_BUILD_WEBKITWIDGETS_LIB)
//#      error QWEBKITWIDGETS_EXPORT_Q_DECL_EXPORT
//#  else
//#      error QWEBKITWIDGETS_EXPORT_Q_DECL_IMPORT
//#  endif
//#else
//#  error QWEBKITWIDGETS_EXPORT_EMPTY
//#  error QWEBKIT_EXPORT_EMPTY
//#endif

class QWEBKIT_EXPORT QMediaPlayerFactory
{
public :

    /*!
    *   
      
    * \return void.
    */
    //## auto_generated
    ~QMediaPlayerFactory();

private :

    /*!
    *   
      
    * \return .
    */
    //## operation QMediaPlayerFactory()
    explicit QMediaPlayerFactory();

public :

    /*!
    *   
      
    * \return QMediaPlayerFactory*.
    */
    //## operation getInstance()
    static QMediaPlayerFactory* getInstance();
    
    /*!
    *   
    * \param QMediaPlayerProvider* a_pMediaPlayerProvider [In]   
    * \return void.
    */
    //## operation setMediaPlayerProvider(QMediaPlayerProvider)
    void setMediaPlayerProvider(QMediaPlayerProvider* a_pMediaPlayerProvider);
    
    ////    Relations and components    ////

private :

    static QMediaPlayerFactory* s_pInstance;		//## link s_pInstance
};

#endif
/*********************************************************************
	File Path	: generated/QWebKit/QMediaPlayerFactory.h
*********************************************************************/
