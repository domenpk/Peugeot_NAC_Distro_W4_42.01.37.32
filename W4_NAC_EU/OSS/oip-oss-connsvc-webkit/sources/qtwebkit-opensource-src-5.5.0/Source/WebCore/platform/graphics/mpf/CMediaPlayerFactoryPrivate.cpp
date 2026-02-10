/**
* @file    
*          CMediaPlayerFactoryPrivate.cpp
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


//## auto_generated
#include "CMediaPlayerFactoryPrivate.h"
//## operation CMediaPlayerFactoryPrivate(CMediaPlayerFactory)
#include "CMediaPlayerFactory.h"
//## operation setMediaPlayerProvider(IMediaPlayerProvider)
#include "IMediaPlayerProvider.h"
#include "assert.h"
#include <wtf/text/CString.h>

namespace WebCore
{
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf

//## class CMediaPlayerFactoryPrivate
void CMediaPlayerFactoryPrivate::registerMediaEngine(const MediaEngineRegistrar registrar)
{
    //#[ operation registerMediaEngine(MediaEngineRegistrar)
    assert(CMediaPlayerFactory::getInstance());
    registrar(create, getSupportedTypes, supportsType, 0, 0, 0);
    //#]
}

PassOwnPtr<MediaPlayerPrivateInterface> CMediaPlayerFactoryPrivate::create(MediaPlayer* a_pMediaPlayer)
{
    //#[ operation create(MediaPlayer)
#ifndef NDEBUG
    WTFLogAlways("CMediaPlayerFactoryPrivate::create:mp=%p\n", a_pMediaPlayer);
#endif
    CMediaPlayerFactory* pMediaPlayerFactory = CMediaPlayerFactory::getInstance();
    assert(pMediaPlayerFactory);
    assert(pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate);

    CMediaPlayerPrivate *pMediaPlayerPrivate = new CMediaPlayerPrivate(a_pMediaPlayer,
                                                                       pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate->m_pMediaPlayerProvider);

    return adoptPtr(pMediaPlayerPrivate);
    //#]
}

void CMediaPlayerFactoryPrivate::getSupportedTypes(HashSet<String>& a_roSupportedTypes)
{
    //#[ operation getSupportedTypes(HashSet<String>&)
#ifndef NDEBUG
    WTFLogAlways("CMediaPlayerFactoryPrivate::getSupportedTypes");
#endif
    CMediaPlayerFactory* pMediaPlayerFactory = CMediaPlayerFactory::getInstance();
    assert(pMediaPlayerFactory);
    assert(pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate);

    if(pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate->m_pMediaPlayerProvider)
    {
        pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate->m_pMediaPlayerProvider->getSupportedTypes(a_roSupportedTypes);
    }
    //#]
}

MediaPlayer::SupportsType CMediaPlayerFactoryPrivate::supportsType(const String& a_strMediaType, const String& a_strMediaCodecs, const KURL& a_roUrl)
{
    //#[ operation supportsType(String,String,KURL)
#ifndef NDEBUG
    WTFLogAlways("CMediaPlayerFactoryPrivate::supportsType:type=%s,codec=%s,url=%s\n", a_strMediaType.utf8().data(), a_strMediaCodecs.utf8().data(), a_roUrl.string().utf8().data());
#endif
    CMediaPlayerFactory* pMediaPlayerFactory = CMediaPlayerFactory::getInstance();
    assert(pMediaPlayerFactory);
    assert(pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate);

    MediaPlayer::SupportsType eResult = MediaPlayer::IsNotSupported;
    if(pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate->m_pMediaPlayerProvider)
    {
        eResult = pMediaPlayerFactory->m_pMediaPlayerFactoryPrivate->m_pMediaPlayerProvider->supportsType(
                    a_strMediaType,
                    a_strMediaCodecs,
                    a_roUrl);
    }

    return eResult;
    //#]
}

CMediaPlayerFactoryPrivate::CMediaPlayerFactoryPrivate(const CMediaPlayerFactory& a_rMediaFactory):
    m_rMediaPlayerFactory(const_cast<CMediaPlayerFactory&>(a_rMediaFactory)),
    m_pMediaPlayerProvider(0)
{
    //#[ operation CMediaPlayerFactoryPrivate(CMediaPlayerFactory)
    TRACE;
    //#]
}

CMediaPlayerFactoryPrivate::~CMediaPlayerFactoryPrivate()
{
    //#[ operation ~CMediaPlayerFactoryPrivate()
    TRACE;
    //#]
}

void CMediaPlayerFactoryPrivate::setMediaPlayerProvider(IMediaPlayerProvider* a_pMediaPlayerProvider)
{
    //#[ operation setMediaPlayerProvider(IMediaPlayerProvider)
    DEBUG_VALUE1("MediaPlayerProvider=%p", a_pMediaPlayerProvider);
    m_pMediaPlayerProvider = a_pMediaPlayerProvider;
    //#]
}
}

/*********************************************************************
File Path	: generated/QWebCore/CMediaPlayerFactoryPrivate.cpp
*********************************************************************/
