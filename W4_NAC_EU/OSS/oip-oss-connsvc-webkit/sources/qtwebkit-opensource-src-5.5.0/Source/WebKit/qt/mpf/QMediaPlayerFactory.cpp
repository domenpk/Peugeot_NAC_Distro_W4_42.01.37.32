/**
* @file    
*          QMediaPlayerFactory.cpp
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

#include "config.h"
//## auto_generated
#include "QMediaPlayerFactory.h"
//## operation setMediaPlayerProvider(QMediaPlayerProvider)
#include "QMediaPlayerProvider.h"
//## dependency CMediaPlayerFactory
#include "CMediaPlayerFactory.h"
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit
#include "assert.h"

#include <QtCore>
#define TRACE qDebug()<< "QMediaPlayerFactory::" <<__FUNCTION__<<"["<<this<<"]"

//## class QMediaPlayerFactory
QMediaPlayerFactory::~QMediaPlayerFactory()
{
    s_pInstance = 0;
}

QMediaPlayerFactory::QMediaPlayerFactory()
{
    //#[ operation QMediaPlayerFactory()
    //#]
}

QMediaPlayerFactory* QMediaPlayerFactory::getInstance()
{
    //#[ operation getInstance()
    if(!s_pInstance)
    {
        s_pInstance = new QMediaPlayerFactory();
    }
    assert(s_pInstance);
    return s_pInstance;
    //#]
}

void QMediaPlayerFactory::setMediaPlayerProvider(QMediaPlayerProvider* a_pMediaPlayerProvider)
{
    //#[ operation setMediaPlayerProvider(QMediaPlayerProvider)
    TRACE << "provider=" << a_pMediaPlayerProvider;
    if(a_pMediaPlayerProvider)
    {
        QMediaPlayerProviderPrivate *pMediaPlayerProviderPrivate = a_pMediaPlayerProvider->m_pMediaPlayerProviderPrivate;
        WebCore::IMediaPlayerProvider *pMediaPlayerProvider = reinterpret_cast<WebCore::IMediaPlayerProvider *>(pMediaPlayerProviderPrivate);
        WebCore::CMediaPlayerFactory* pMPFactory = WebCore::CMediaPlayerFactory::getInstance();
        assert(pMPFactory);
        pMPFactory->setMediaPlayerProvider(pMediaPlayerProvider);
    }
    //#]
}

QMediaPlayerFactory* QMediaPlayerFactory::s_pInstance = 0;

/*********************************************************************
File Path	: generated/QWebKit/QMediaPlayerFactory.cpp
*********************************************************************/
