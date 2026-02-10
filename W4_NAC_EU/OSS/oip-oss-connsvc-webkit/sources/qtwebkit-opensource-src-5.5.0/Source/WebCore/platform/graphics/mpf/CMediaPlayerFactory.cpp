/**
* @file    
*          CMediaPlayerFactory.cpp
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
*          CMediaPlayerFactory
* @par SW-Package:
*          WebCore::CMediaPlayerFactory 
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
*  Sat, 29, Dec 2012     uid66221       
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
#include "CMediaPlayerFactory.h"
//## link m_pMediaPlayerFactoryPrivate
#include "CMediaPlayerFactoryPrivate.h"
//## operation setFactoryImplementation(IMediaPlayerProvider)
#include "IMediaPlayerProvider.h"

namespace WebCore
{
    //## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf
    
    //## class CMediaPlayerFactory
    CMediaPlayerFactory::~CMediaPlayerFactory()
    {
        TRACE;
        if(m_pMediaPlayerFactoryPrivate)
        {
            delete m_pMediaPlayerFactoryPrivate;
        }
        s_pInstance = 0;
    }
    
    CMediaPlayerFactory::CMediaPlayerFactory():
        m_pMediaPlayerFactoryPrivate(0)
    {
        //#[ operation CMediaPlayerFactory()
        TRACE;
        m_pMediaPlayerFactoryPrivate = new CMediaPlayerFactoryPrivate(*this);
        //#]
    }
    
    CMediaPlayerFactory* CMediaPlayerFactory::getInstance()
    {
        //#[ operation getInstance()
        if(!s_pInstance)
        {
            s_pInstance = new CMediaPlayerFactory();
        }
        return s_pInstance;
        //#]
    }
    
    void CMediaPlayerFactory::setMediaPlayerProvider(IMediaPlayerProvider* a_pMediaPlayerProvider)
    {
        //#[ operation setMediaPlayerProvider(IMediaPlayerProvider)
        DEBUG_VALUE1("provider=%p", a_pMediaPlayerProvider);
        if(m_pMediaPlayerFactoryPrivate)
        {
            m_pMediaPlayerFactoryPrivate->setMediaPlayerProvider(a_pMediaPlayerProvider);
        }
        //#]
    }
    
    WebCore::CMediaPlayerFactory* CMediaPlayerFactory::s_pInstance = 0;
}

/*********************************************************************
File Path	: generated/QWebCore/CMediaPlayerFactory.cpp
*********************************************************************/
