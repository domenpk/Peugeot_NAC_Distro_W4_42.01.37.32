/**
* @file    
*          QMediaPlayerProviderPrivate.cpp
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


//## auto_generated
#include "QMediaPlayerProviderPrivate.h"
//## dependency QMediaPlayerClient
#include "QMediaPlayerClient.h"
//## operation QMediaPlayerProviderPrivate(QMediaPlayerProvider)
#include "QMediaPlayerProvider.h"
//## dependency QPlatformMediaPlayer
#include "QPlatformMediaPlayer.h"
//## operation createPlatformMediaPlayer(IMediaPlayerClient)
#include "IMediaPlayerClient.h"
//## operation createPlatformMediaPlayer(IMediaPlayerClient)
#include "MediaPlayerPrivate.h"
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit
#include "assert.h"

#include <QtCore>

#define TRACE qDebug()<<"QMediaPlayerProviderPrivate::"<<__FUNCTION__<<"["<<this<<"]"

//## class QMediaPlayerProviderPrivate
QMediaPlayerProviderPrivate::~QMediaPlayerProviderPrivate()
{
}

QMediaPlayerProviderPrivate::QMediaPlayerProviderPrivate(const QMediaPlayerProvider& a_pMediaPlayerProvider) : 
    IMediaPlayerProvider(),
    m_rMediaPlayerProvider(const_cast<QMediaPlayerProvider&>(a_pMediaPlayerProvider))
{
    //#[ operation QMediaPlayerProviderPrivate(QMediaPlayerProvider)
    //#]
}

WebCore::MediaPlayerPrivateInterface* QMediaPlayerProviderPrivate::createPlatformMediaPlayer(WebCore::IMediaPlayerClient* a_pMediaPlayerClient)
{
    //#[ operation createPlatformMediaPlayer(IMediaPlayerClient)
    WebCore::MediaPlayerPrivateInterface *pResult = 0;
    QMediaPlayerClient *pMediaPlayerClient = 0;
    if(a_pMediaPlayerClient)
    {
        pMediaPlayerClient = new QMediaPlayerClient(*a_pMediaPlayerClient);
    }
    QPlatformMediaPlayer *pMediaPlatformPlayer = m_rMediaPlayerProvider.createPlatformMediaPlayer(pMediaPlayerClient);
    if(pMediaPlatformPlayer)
    {
        pResult = pMediaPlatformPlayer->m_pPlatformMediaPlayerPrivate;
    }
    return pResult;
    //#]
}

void QMediaPlayerProviderPrivate::destroyPlatformMediaPlayer(WebCore::MediaPlayerPrivateInterface* a_pPlatformMediaPlayer)
{
    //#[ operation destroyPlatformMediaPlayer(MediaPlayerPrivateInterface)
    QPlatformMediaPlayerPrivate *pPlatformMediaPlayerPrivate = reinterpret_cast<QPlatformMediaPlayerPrivate*>(a_pPlatformMediaPlayer);
    if(pPlatformMediaPlayerPrivate)
    {
        m_rMediaPlayerProvider.destroyPlatformMediaPlayer(&(pPlatformMediaPlayerPrivate->m_rPlatformMediaPlayer));
    }
    //#]
}

void QMediaPlayerProviderPrivate::getSupportedTypes(WTF::HashSet<String>& a_roSupportedTypes)
{
    //#[ operation getSupportedTypes(WTF::HashSet<String>& a_roSupportedTypes)
    QStringList oSupportedTypes;
    m_rMediaPlayerProvider.getSupportedTypes(oSupportedTypes);
    for(int i = 0; i < oSupportedTypes.size(); i++)
    {
        String strSupportedType = oSupportedTypes.at(i);
        a_roSupportedTypes.add(strSupportedType);
    }
    //#]
}

WebCore::MediaPlayer::SupportsType QMediaPlayerProviderPrivate::supportsType(const String& a_strMediaType, const String& a_strMediaCodecs, const WebCore::KURL& a_roUrl)
{
    //#[ operation supportsType(String,String,KURL)
    WebCore::MediaPlayer::SupportsType eResult = WebCore::MediaPlayer::IsNotSupported;

    QMediaPlayerProvider::SupportsType eSupportsType = m_rMediaPlayerProvider.supportsType(QString(a_strMediaType), QString(a_strMediaCodecs), QString(a_roUrl.string()));
    switch(eSupportsType)
    {
    case QMediaPlayerProvider::IsSupported:
    {
        eResult = WebCore::MediaPlayer::IsSupported;
        break;
    }
    case QMediaPlayerProvider::MayBeSupported:
    {
        eResult = WebCore::MediaPlayer::MayBeSupported;
        break;
    }
    default:
    {
        eResult = WebCore::MediaPlayer::IsNotSupported;
    }
    }

    return eResult;
    //#]
}

/*********************************************************************
File Path	: generated/QWebKit/QMediaPlayerProviderPrivate.cpp
*********************************************************************/
