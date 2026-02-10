/**
* @file    
*          QMediaPlayerProviderPrivate.h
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
*          QMediaPlayerProviderPrivate
* @par SW-Package:
*          QMediaPlayerProviderPrivate 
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


#ifndef CVTO_QMediaPlayerProviderPrivate_H
#define CVTO_QMediaPlayerProviderPrivate_H

//## dependency QPlatformMediaPlayerPrivate
#include "QPlatformMediaPlayerPrivate.h"
//## class QMediaPlayerProviderPrivate
#include "IMediaPlayerProvider.h"
//## operation supportsType(String,String,KURL)
#include "MediaPlayer.h"
namespace WebCore
{
    //## operation createPlatformMediaPlayer(IMediaPlayerClient)
    class IMediaPlayerClient;
    
    //## operation supportsType(String,String,KURL)
    class KURL;
    
    //## operation createPlatformMediaPlayer(IMediaPlayerClient)
    class MediaPlayerPrivateInterface;
}

//## dependency QMediaPlayerClient
class QMediaPlayerClient;

//## operation QMediaPlayerProviderPrivate(QMediaPlayerProvider)
class QMediaPlayerProvider;

//## dependency QPlatformMediaPlayer
class QPlatformMediaPlayer;

//## operation supportsType(String,String,KURL)
class String;

//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QMediaPlayerProviderPrivate
/*!
* 
*/
class QMediaPlayerProviderPrivate : public WebCore::IMediaPlayerProvider
{
public :

    /*!
    *   
      
    * \return void.
    */
    //## auto_generated
    virtual ~QMediaPlayerProviderPrivate();

    /*!
    *   
    * \param const QMediaPlayerProvider& a_pMediaPlayerProvider [In]   
    * \return .
    */
    //## operation QMediaPlayerProviderPrivate(QMediaPlayerProvider)
    explicit QMediaPlayerProviderPrivate(const QMediaPlayerProvider& a_pMediaPlayerProvider);
    
    /*!
    *   
    * \param WebCore::IMediaPlayerClient* a_pMediaPlayerClient [In]   
    * \return WebCore::MediaPlayerPrivateInterface*.
    */
    //## operation createPlatformMediaPlayer(IMediaPlayerClient)
    virtual WebCore::MediaPlayerPrivateInterface* createPlatformMediaPlayer(WebCore::IMediaPlayerClient* a_pMediaPlayerClient);
    
    /*!
    *   
    * \param WebCore::MediaPlayerPrivateInterface* a_pPlatformMediaPlayer [In]   
    * \return void.
    */
    //## operation destroyPlatformMediaPlayer(MediaPlayerPrivateInterface)
    virtual void destroyPlatformMediaPlayer(WebCore::MediaPlayerPrivateInterface* a_pPlatformMediaPlayer);
    
    /*!
    *   
    * \param WTF::HashSet<String>& %s a_roSupportedTypes [InOut]   
    * \return void.
    */
    //## operation getSupportedTypes(WTF::HashSet<String>& a_roSupportedTypes)
    virtual void getSupportedTypes(WTF::HashSet<String>& a_roSupportedTypes);
    
    /*!
    *   
    * \param const String& a_strMediaType [In] 
    * \param const String& a_strMediaCodecs [In] 
    * \param const WebCore::KURL& a_roUrl [In]   
    * \return WebCore::MediaPlayer::SupportsType.
    */
    //## operation supportsType(String,String,KURL)
    virtual WebCore::MediaPlayer::SupportsType supportsType(const String& a_strMediaType, const String& a_strMediaCodecs, const WebCore::KURL& a_roUrl);
    
    ////    Relations and components    ////

private :

    QMediaPlayerProvider& m_rMediaPlayerProvider;		//## link m_rMediaPlayerProvider
};

#endif
/*********************************************************************
	File Path	: generated/QWebKit/QMediaPlayerProviderPrivate.h
*********************************************************************/
