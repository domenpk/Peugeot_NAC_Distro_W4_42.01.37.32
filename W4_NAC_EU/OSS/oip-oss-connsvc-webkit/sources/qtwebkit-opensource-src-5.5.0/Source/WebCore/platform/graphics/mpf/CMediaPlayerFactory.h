/**
* @file    
*          CMediaPlayerFactory.h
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


#ifndef CVTO_CMediaPlayerFactory_H
#define CVTO_CMediaPlayerFactory_H

//## dependency IMediaPlayerProvider
#include "IMediaPlayerProvider.h"
namespace WebCore
{
    //## link m_pMediaPlayerFactoryPrivate
    class CMediaPlayerFactoryPrivate;
    
    //## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf
    
    //## class CMediaPlayerFactory
    /*!
    * 
    */
    class CMediaPlayerFactory
    {
        ////    Friends    ////
        
    public :
    
        friend class CMediaPlayerFactoryPrivate;
        
        /*!
        *   
          
        * \return void.
        */
        //## auto_generated
        ~CMediaPlayerFactory();
    
    private :
    
        /*!
        *   
          
        * \return .
        */
        //## operation CMediaPlayerFactory()
        CMediaPlayerFactory();
    
    public :
    
        /*!
        *   
          
        * \return WebCore::CMediaPlayerFactory*.
        */
        //## operation getInstance()
        static CMediaPlayerFactory* getInstance();
        
        /*!
        *   
        * \param IMediaPlayerProvider* a_pMediaPlayerProvider [In]   
        * \return void.
        */
        //## operation setMediaPlayerProvider(IMediaPlayerProvider)
        void setMediaPlayerProvider(IMediaPlayerProvider* a_pMediaPlayerProvider);
        
        ////    Relations and components    ////
    
    private :
    
        static CMediaPlayerFactory* s_pInstance;		//## link s_pInstance
        
        CMediaPlayerFactoryPrivate* m_pMediaPlayerFactoryPrivate;		//## link m_pMediaPlayerFactoryPrivate
    };
}

#endif
/*********************************************************************
	File Path	: generated/QWebCore/CMediaPlayerFactory.h
*********************************************************************/
