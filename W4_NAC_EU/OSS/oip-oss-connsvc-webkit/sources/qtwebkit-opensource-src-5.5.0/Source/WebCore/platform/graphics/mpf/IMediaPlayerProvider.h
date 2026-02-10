/**
* @file    
*          IMediaPlayerProvider.h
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
*          IMediaPlayerProvider
* @par SW-Package:
*          WebCore::IMediaPlayerProvider 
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


#ifndef CVTO_IMediaPlayerProvider_H
#define CVTO_IMediaPlayerProvider_H

#include "config.h"
//## dependency MediaPlayer_0
#include "MediaPlayer.h"

#ifndef NDEBUG
    #define TRACE WTFLogAlways("%s::%s[%p]\n", __FILE__, __FUNCTION__, this);
    #define DEBUG_VALUE1(MSG, VALUE) WTFLogAlways("%s::%s[%p]:"MSG"\n", __FILE__, __FUNCTION__, this, VALUE);
    #define DEBUG_VALUE2(MSG, VALUE1, VALUE2) WTFLogAlways("%s::%s[%p]:"MSG"\n", __FILE__, __FUNCTION__, this, VALUE1, VALUE2);
    #define DEBUG_VALUE3(MSG, VALUE1, VALUE2, VALUE3) WTFLogAlways("%s::%s[%p]:"MSG"\n", __FILE__, __FUNCTION__, this, VALUE1, VALUE2, VALUE3);
    #define DEBUG_VALUE4(MSG, VALUE1, VALUE2, VALUE3, VALUE4) WTFLogAlways("%s::%s[%p]:"MSG"\n", __FILE__, __FUNCTION__, this, VALUE1, VALUE2, VALUE3, VALUE4);
#else
    #define TRACE
    #define DEBUG_VALUE1(MSG, VALUE)
    #define DEBUG_VALUE2(MSG, VALUE1, VALUE2)
    #define DEBUG_VALUE3(MSG, VALUE1, VALUE2, VALUE3)
    #define DEBUG_VALUE4(MSG, VALUE1, VALUE2, VALUE3, VALUE4)
#endif

namespace WebCore
{
    //## operation createPlatformMediaPlayer(IMediaPlayerClient)
    class IMediaPlayerClient;
    
    //## operation supportsType(String,String,KURL)
    class KURL;
    
    //## operation createPlatformMediaPlayer(IMediaPlayerClient)
    class MediaPlayerPrivateInterface;
}

//## operation supportsType(String,String,KURL)
class String;

namespace WebCore
{
    //## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf
    
    //## class IMediaPlayerProvider
    /*!
    * 
    */
    class IMediaPlayerProvider
    {
    public :
    
        /*!
        *   
        * \param IMediaPlayerClient* a_pMediaPlayerClient [In]   
        * \return WebCore::MediaPlayerPrivateInterface*.
        */
        //## operation createPlatformMediaPlayer(IMediaPlayerClient)
        virtual MediaPlayerPrivateInterface* createPlatformMediaPlayer(IMediaPlayerClient* a_pMediaPlayerClient) = 0;
        
        /*!
        *   
        * \param MediaPlayerPrivateInterface* a_pPlatformMediaPlayer [In]   
        * \return void.
        */
        //## operation destroyPlatformMediaPlayer(MediaPlayerPrivateInterface)
        virtual void destroyPlatformMediaPlayer(MediaPlayerPrivateInterface* a_pPlatformMediaPlayer) = 0;
        
        /*!
        *   
        * \param HashSet<String>& %s a_roSupportedTypes [InOut]   
        * \return void.
        */
        //## operation getSupportedTypes(HashSet<String>& a_roSupportedTypes)
        virtual void getSupportedTypes(WTF::HashSet<String>& a_roSupportedTypes) = 0;
        
        /*!
        *   
        * \param const String& a_strMediaType [In] 
        * \param const String& a_strMediaCodecs [In] 
        * \param const KURL& a_roUrl [In]   
        * \return WebCore::MediaPlayer::SupportsType.
        */
        //## operation supportsType(String,String,KURL)
        virtual MediaPlayer::SupportsType supportsType(const String& a_strMediaType, const String& a_strMediaCodecs, const KURL& a_roUrl) = 0;
    
    protected :
    
        /*!
        *   
          
        * \return .
        */
        //## operation IMediaPlayerProvider()
        explicit inline IMediaPlayerProvider()
        {
            //#[ operation IMediaPlayerProvider()
            //#]
        }
        
        /*!
        *   
          
        * \return void.
        */
        //## operation ~IMediaPlayerProvider()
        inline virtual ~IMediaPlayerProvider()
        {
            //#[ operation ~IMediaPlayerProvider()
            //#]
        }
    };
}

#endif
/*********************************************************************
	File Path	: generated/QWebCore/IMediaPlayerProvider.h
*********************************************************************/
