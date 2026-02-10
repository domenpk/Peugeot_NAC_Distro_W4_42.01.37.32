/**
* @file    
*          QMediaPlayerProvider.cpp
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
*          QMediaPlayerProvider
* @par SW-Package:
*          QMediaPlayerProvider 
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


//## auto_generated
#include "QMediaPlayerProvider.h"
//## link m_pMediaPlayerProviderPrivate
#include "QMediaPlayerProviderPrivate.h"
//## operation createPlatformMediaPlayer(QMediaPlayerClient)
#include "QPlatformMediaPlayer.h"
//## operation supportsType(QString,QString,QString)
#include "qstring.h"
//## operation getSupportedTypes(QStringList)
#include "qstringlist.h"
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

#include <QtCore>

//## class QMediaPlayerProvider
QMediaPlayerProvider::~QMediaPlayerProvider()
{
    if(m_pMediaPlayerProviderPrivate)
    {
        delete m_pMediaPlayerProviderPrivate;
        m_pMediaPlayerProviderPrivate = 0;
    }
}

QMediaPlayerProvider::QMediaPlayerProvider() : 
 m_pMediaPlayerProviderPrivate(0)
{
    //#[ operation QMediaPlayerProvider()
    m_pMediaPlayerProviderPrivate = new QMediaPlayerProviderPrivate(*this);
    //#]
}

/*********************************************************************
File Path	: generated/QWebKit/QMediaPlayerProvider.cpp
*********************************************************************/
