/**
* @file    
*          CMediaPlayerFactoryPrivate.h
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
*          CMediaPlayerFactoryPrivate
* @par SW-Package:
*          WebCore::CMediaPlayerFactoryPrivate 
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


#ifndef CVTO_CMediaPlayerFactoryPrivate_H
#define CVTO_CMediaPlayerFactoryPrivate_H

#include "config.h"
//## dependency CMediaPlayerPrivate
#include "CMediaPlayerPrivate.h"
//## operation registerMediaEngine(MediaEngineRegistrar)
#include "MediaPlayer.h"
namespace WebCore
{
    //## operation CMediaPlayerFactoryPrivate(CMediaPlayerFactory)
    class CMediaPlayerFactory;
    
    //## operation setMediaPlayerProvider(IMediaPlayerProvider)
    class IMediaPlayerProvider;
    
    //## operation supportsType(String,String,KURL)
    class KURL;
}

//## operation supportsType(String,String,KURL)
class String;

namespace WebCore
{
    //## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf
    
    //## class CMediaPlayerFactoryPrivate
    /*!
    * 
    */
    class CMediaPlayerFactoryPrivate
    {
        ////    Friends    ////
        
    public :
    
        friend class CMediaPlayerFactory;
        
        /*!
        *   
        * \param const MediaEngineRegistrar registrar [In]   
        * \return void.
        */
        //## operation registerMediaEngine(MediaEngineRegistrar)
        static void registerMediaEngine(const MediaEngineRegistrar registrar);
        
        /*!
        *   
        * \param MediaPlayer* a_pMediaPlayer [In]   
        * \return PassOwnPtr<MediaPlayerPrivateInterface>.
        */
        //## operation create(MediaPlayer)
        static PassOwnPtr<MediaPlayerPrivateInterface> create(MediaPlayer* a_pMediaPlayer);
        
        /*!
        *   
        * \param HashSet<String>& a_roSupportedTypes [In]   
        * \return void.
        */
        //## operation getSupportedTypes(HashSet<String>&)
        static void getSupportedTypes(HashSet<String>& a_roSupportedTypes);
        
        /*!
        *   
        * \param const String& a_strMediaType [In] 
        * \param const String& a_strMediaCodecs [In] 
        * \param const KURL& a_roUrl [In]   
        * \return WebCore::MediaPlayer::SupportsType.
        */
        //## operation supportsType(String,String,KURL)
        static MediaPlayer::SupportsType supportsType(const String& a_strMediaType, const String& a_strMediaCodecs, const KURL& a_roUrl);
    
    private :
    
        /*!
        *   
        * \param const CMediaPlayerFactory& a_rMediaFactory [In]   
        * \return .
        */
        //## operation CMediaPlayerFactoryPrivate(CMediaPlayerFactory)
        CMediaPlayerFactoryPrivate(const CMediaPlayerFactory& a_rMediaFactory);
        
        /*!
        *   
          
        * \return void.
        */
        //## operation ~CMediaPlayerFactoryPrivate()
        ~CMediaPlayerFactoryPrivate();
        
        /*!
        *   
        * \param IMediaPlayerProvider* a_pMediaPlayerProvider [In]   
        * \return void.
        */
        //## operation setMediaPlayerProvider(IMediaPlayerProvider)
        void setMediaPlayerProvider(IMediaPlayerProvider* a_pMediaPlayerProvider);
        
        ////    Relations and components    ////
        
        CMediaPlayerFactory& m_rMediaPlayerFactory;		//## link m_rMediaPlayerFactory
        
        IMediaPlayerProvider* m_pMediaPlayerProvider;		//## link m_pMediaPlayerProvider
    };
}

#endif
/*********************************************************************
	File Path	: generated/QWebCore/CMediaPlayerFactoryPrivate.h
*********************************************************************/
