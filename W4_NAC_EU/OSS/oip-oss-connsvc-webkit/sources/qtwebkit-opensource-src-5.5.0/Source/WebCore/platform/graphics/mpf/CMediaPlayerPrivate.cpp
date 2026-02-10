/**
* @file    
*          CMediaPlayerPrivate.cpp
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
*          CMediaPlayerPrivate
* @par SW-Package:
*          WebCore::CMediaPlayerPrivate 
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
*  Fri, 20, Jun 2014     uid66221       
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
#include "CMediaPlayerPrivate.h"
//## operation load(const String &)
#include <wtf/text/CString.h>
//## operation getParentFrame()
#include "Frame.h"
//## operation getOwningElement() const
#include "HTMLMediaElement.h"
//## operation CMediaPlayerPrivate(MediaPlayer,IMediaPlayerProvider)
#include "IMediaPlayerProvider.h"

namespace WebCore
{
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf

//## class CMediaPlayerPrivate
CMediaPlayerPrivate::~CMediaPlayerPrivate()
{
    TRACE;
    m_pMediaPlayerProvider->destroyPlatformMediaPlayer(m_pPlatformMediaPlayer);
}

CMediaPlayerPrivate::CMediaPlayerPrivate(MediaPlayer* a_pMediaPlayer, IMediaPlayerProvider* a_pMediaPlayerProvider) :
    m_pMediaPlayer(a_pMediaPlayer),
    m_pMediaPlayerProvider(a_pMediaPlayerProvider),
    m_pPlatformMediaPlayer(0),
    m_pHTMLMediaElement(0),
    m_pParentFrame(0)
{
    //#[ operation CMediaPlayerPrivate(MediaPlayer,IMediaPlayerProvider)
    TRACE;
    if(m_pMediaPlayer)
    {
        MediaPlayerClient * pMediaPlayerClient = m_pMediaPlayer->mediaPlayerClient();

        if(pMediaPlayerClient)
        {
            m_pHTMLMediaElement = pMediaPlayerClient->mediaPlayerOwningElement();
            if(m_pHTMLMediaElement)
            {
                Document* pDocument = pMediaPlayerClient->mediaPlayerOwningDocument();
                if(pDocument)
                {
                    m_pParentFrame = pDocument->frame();
                }
            }
        }
    }

    if(m_pMediaPlayerProvider)
    {
        m_pPlatformMediaPlayer = m_pMediaPlayerProvider->createPlatformMediaPlayer(this);
    }
    //#]
}

void CMediaPlayerPrivate::load(const String & a_strUrl)
{
    //#[ operation load(const String &)
    DEBUG_VALUE1("url=%s", a_strUrl.utf8().data());
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->load(a_strUrl);
    }
    //#]
}

void CMediaPlayerPrivate::cancelLoad()
{
    //#[ operation cancelLoad()
    TRACE;
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->cancelLoad();
    }
    //#]
}

void CMediaPlayerPrivate::prepareToPlay()
{
    //#[ operation prepareToPlay()
    TRACE;
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->prepareToPlay();
    }

    //#]
}

PlatformMedia CMediaPlayerPrivate::platformMedia() const
{
    //#[ operation platformMedia() const
    TRACE;
    PlatformMedia pm;
    pm.type = PlatformMedia::QtMediaPlayerType;
    pm.media.qtMediaPlayer = const_cast<CMediaPlayerPrivate*>(this);
    return pm;
    //#]
}

void CMediaPlayerPrivate::play()
{
    //#[ operation play()
    TRACE;
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->play();
    }
    //#]
}

void CMediaPlayerPrivate::pause()
{
    //#[ operation pause()
    TRACE;
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->pause();
    }
    //#]
}

bool CMediaPlayerPrivate::supportsFullscreen() const
{
    //#[ operation supportsFullscreen() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->supportsFullscreen();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

bool CMediaPlayerPrivate::supportsSave() const
{
    //#[ operation supportsSave() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->supportsSave();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

bool CMediaPlayerPrivate::supportsScanning() const
{
    //#[ operation supportsScanning() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->supportsScanning();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

IntSize CMediaPlayerPrivate::naturalSize() const
{
    //#[ operation naturalSize() const
    IntSize result = IntSize(0, 0);
    if(m_pPlatformMediaPlayer)
    {
        result = m_pPlatformMediaPlayer->naturalSize();
    }
    DEBUG_VALUE2("w=%d,h=%d", result.width(), result.height());
    return result;
    //#]
}

bool CMediaPlayerPrivate::hasVideo() const
{
    //#[ operation hasVideo() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->hasVideo();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

bool CMediaPlayerPrivate::hasAudio() const
{
    //#[ operation hasAudio() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->hasAudio();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::setVisible(bool a_bVisible)
{
    //#[ operation setVisible(bool)
    DEBUG_VALUE1("visible=%d", a_bVisible);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setVisible(a_bVisible);
    }
    //#]
}

double CMediaPlayerPrivate::durationDouble() const
{
    //#[ operation durationDouble() const
    double fResult = 0.0f;
    if(m_pPlatformMediaPlayer)
    {
        fResult = m_pPlatformMediaPlayer->durationDouble();
    }
    DEBUG_VALUE1("result=%10.5f", fResult);
    return fResult;
    //#]
}

double CMediaPlayerPrivate::currentTimeDouble() const
{
    //#[ operation currentTimeDouble() const
    double fResult = 0.0f;
    if(m_pPlatformMediaPlayer)
    {
        fResult = m_pPlatformMediaPlayer->currentTimeDouble();
    }
    DEBUG_VALUE1("result=%10.5f", fResult);
    return fResult;
    //#]
}

void CMediaPlayerPrivate::seekDouble(double a_fPosition)
{
    //#[ operation seekDouble(double)
    DEBUG_VALUE1("position=%10.5f", a_fPosition);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->seekDouble(a_fPosition);
    }
    //#]
}

bool CMediaPlayerPrivate::seeking() const
{
    //#[ operation seeking() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->seeking();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

double CMediaPlayerPrivate::startTimeDouble() const
{
    //#[ operation startTimeDouble() const
    double fResult = 0.0f;
    if(m_pPlatformMediaPlayer)
    {
        fResult = m_pPlatformMediaPlayer->startTimeDouble();
    }
    DEBUG_VALUE1("result=%10.5f", fResult);
    return fResult;
    //#]
}

double CMediaPlayerPrivate::initialTime() const
{
    //#[ operation initialTime() const
    double fResult = 0.0f;
    if(m_pPlatformMediaPlayer)
    {
        fResult = m_pPlatformMediaPlayer->initialTime();
    }
    DEBUG_VALUE1("result=%10.5f", fResult);
    return fResult;
    //#]
}

void CMediaPlayerPrivate::setRateDouble(double a_fRate)
{
    //#[ operation setRateDouble(double)
    DEBUG_VALUE1("rate=%10.5f", a_fRate);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setRateDouble(a_fRate);
    }
    //#]
}

void CMediaPlayerPrivate::setPreservesPitch(bool a_bPreservesPitch)
{
    //#[ operation setPreservesPitch(bool)
    DEBUG_VALUE1("pitch=%d", a_bPreservesPitch);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setPreservesPitch(a_bPreservesPitch);
    }
    //#]
}

bool CMediaPlayerPrivate::paused() const
{
    //#[ operation paused() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->paused();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::setVolumeDouble(double a_fVolume)
{
    //#[ operation setVolumeDouble(double)
    DEBUG_VALUE1("volume=%10.5f", a_fVolume);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setVolumeDouble(a_fVolume);
    }
    //#]
}

bool CMediaPlayerPrivate::supportsMuting() const
{
    //#[ operation supportsMuting() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->supportsMuting();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::setMuted(bool a_bMuted)
{
    //#[ operation setMuted(bool)
    DEBUG_VALUE1("muted=%d", a_bMuted);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setMuted(a_bMuted);
    }
    //#]
}

bool CMediaPlayerPrivate::hasClosedCaptions() const
{
    //#[ operation hasClosedCaptions() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->hasClosedCaptions();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::setClosedCaptionsVisible(bool a_bClosedCaptionsVisible)
{
    //#[ operation setClosedCaptionsVisible(bool)
    DEBUG_VALUE1("visible=%d", a_bClosedCaptionsVisible);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setClosedCaptionsVisible(a_bClosedCaptionsVisible);
    }
    //#]
}

MediaPlayer::NetworkState CMediaPlayerPrivate::networkState() const
{
    //#[ operation networkState() const
    MediaPlayer::NetworkState eResult = MediaPlayer::Empty;
    if(m_pPlatformMediaPlayer)
    {
        eResult = m_pPlatformMediaPlayer->networkState();
    }
    DEBUG_VALUE1("result=%d", eResult);
    return eResult;
    //#]
}

MediaPlayer::ReadyState CMediaPlayerPrivate::readyState() const
{
    //#[ operation readyState() const
    MediaPlayer::ReadyState eResult = MediaPlayer::HaveFutureData;
    if(m_pPlatformMediaPlayer)
    {
        eResult = m_pPlatformMediaPlayer->readyState();
    }
    DEBUG_VALUE1("result=%d", eResult);
    return eResult;
    //#]
}

PassRefPtr<TimeRanges> CMediaPlayerPrivate::seekable() const
{
    //#[ operation seekable() const
    if(m_pPlatformMediaPlayer)
    {
        PassRefPtr<TimeRanges> ranges = m_pPlatformMediaPlayer->seekable();
#ifndef NDEBUG
        if(ranges->length())
        {
            ExceptionCode ec;
            DEBUG_VALUE3("length=%d,begin=%10.5f,end=%10.5f", ranges->length(), ranges->start(0, ec), ranges->end(0, ec));
        }
        else
        {
            DEBUG_VALUE1("result=%d", ranges->length());
        }
#endif
        return ranges;
    }

    return TimeRanges::create();
    //#]
}

double CMediaPlayerPrivate::maxTimeSeekableDouble() const
{
    //#[ operation maxTimeSeekableDouble() const
    double fResult = 0.0f;
    if(m_pPlatformMediaPlayer)
    {
        fResult = m_pPlatformMediaPlayer->maxTimeSeekableDouble();
    }
    DEBUG_VALUE1("result=%10.5f", fResult);
    return fResult;
    //#]
}

double CMediaPlayerPrivate::minTimeSeekable() const
{
    //#[ operation minTimeSeekable() const
    double fResult = 0.0f;
    if(m_pPlatformMediaPlayer)
    {
        fResult = m_pPlatformMediaPlayer->minTimeSeekable();
    }
    DEBUG_VALUE1("result=%10.5f", fResult);
    return fResult;
    //#]
}

PassRefPtr<TimeRanges> CMediaPlayerPrivate::buffered() const
{
    //#[ operation buffered() const
    if(m_pPlatformMediaPlayer)
    {
        PassRefPtr<TimeRanges> ranges = m_pPlatformMediaPlayer->buffered();
#ifndef NDEBUG
        if(ranges->length())
        {
            ExceptionCode ec;
            DEBUG_VALUE3("length=%d,begin=%10.5f,end=%10.5f", ranges->length(), ranges->start(0, ec), ranges->end(0, ec));
        }
        else
        {
            DEBUG_VALUE1("result=%d", ranges->length());
        }
#endif
        return ranges;
    }

    return TimeRanges::create();
    //#]
}

bool CMediaPlayerPrivate::didLoadingProgress() const
{
    //#[ operation didLoadingProgress() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->didLoadingProgress();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::setSize(const WebCore::IntSize & a_rSize)
{
    //#[ operation setSize(const WebCore::IntSize &)
    DEBUG_VALUE2("h=%d, w=%d", a_rSize.height(), a_rSize.width());
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setSize(a_rSize);
    }
    //#]
}

void CMediaPlayerPrivate::paint(WebCore::GraphicsContext * a_pGraphicsContext, const WebCore::IntRect & a_rSize)
{
    //#[ operation paint(WebCore::GraphicsContext *,const WebCore::IntRect &)
    DEBUG_VALUE4("x=%d,y=%d,w=%d,h=%d", a_rSize.x(), a_rSize.y(), a_rSize.width(), a_rSize.height());
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->paint(a_pGraphicsContext, a_rSize);
    }
    //#]
}

void CMediaPlayerPrivate::paintCurrentFrameInContext(WebCore::GraphicsContext * a_pGraphicsContext, const WebCore::IntRect & a_rSize)
{
    //#[ operation paintCurrentFrameInContext(WebCore::GraphicsContext *,const WebCore::IntRect &)
    DEBUG_VALUE4("x=%d,y=%d,w=%d,h=%d", a_rSize.x(), a_rSize.y(), a_rSize.width(), a_rSize.height());
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->paintCurrentFrameInContext(a_pGraphicsContext, a_rSize);
    }
    //#]
}

bool CMediaPlayerPrivate::copyVideoTextureToPlatformTexture(WebCore::GraphicsContext3D * a_pGraphicsContext3D, Platform3DObject a_pTexture, GC3Dint a_level, GC3Denum a_type, GC3Denum a_internationalFormat, bool a_premultiplyAlpha, bool a_flipY)
{
    //#[ operation copyVideoTextureToPlatformTexture(WebCore::GraphicsContext3D *,Platform3DObject,GC3Dint,GC3Denum,GC3Denum,bool,bool)
    TRACE;
    return false;
    //#]
}

void CMediaPlayerPrivate::setPreload(const MediaPlayer::Preload a_ePreloadType)
{
    //#[ operation setPreload(Preload)
    DEBUG_VALUE1("type=%d", a_ePreloadType);
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setPreload(a_ePreloadType);
    }
    //#]
}

bool CMediaPlayerPrivate::hasAvailableVideoFrame() const
{
    //#[ operation hasAvailableVideoFrame() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->hasAvailableVideoFrame();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

bool CMediaPlayerPrivate::canLoadPoster() const
{
    //#[ operation canLoadPoster() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->canLoadPoster();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::setPoster(const String & a_strPoster)
{
    //#[ operation setPoster(const String &)
    DEBUG_VALUE1("poster=%s", a_strPoster.utf8().data());
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->setPoster(a_strPoster);
    }
    //#]
}

bool CMediaPlayerPrivate::hasSingleSecurityOrigin() const
{
    //#[ operation hasSingleSecurityOrigin() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->hasSingleSecurityOrigin();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

bool CMediaPlayerPrivate::didPassCORSAccessCheck() const
{
    //#[ operation didPassCORSAccessCheck() const
    bool bResult = false;
    if(m_pPlatformMediaPlayer)
    {
        bResult = m_pPlatformMediaPlayer->didPassCORSAccessCheck();
    }
    DEBUG_VALUE1("result=%d", bResult);
    return bResult;
    //#]
}

void CMediaPlayerPrivate::prepareForRendering()
{
    //#[ operation prepareForRendering()
    TRACE;
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->prepareForRendering();
    }
    //#]
}

void CMediaPlayerPrivate::clearMediaCache()
{
    //#[ operation clearMediaCache()
    TRACE;
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->clearMediaCache();
    }
    //#]
}

void CMediaPlayerPrivate::clearMediaCacheForSite(const String & a_strUrl)
{
    //#[ operation clearMediaCacheForSite(const String &)
    DEBUG_VALUE1("url=%s", a_strUrl.utf8().data());
    if(m_pPlatformMediaPlayer)
    {
        m_pPlatformMediaPlayer->clearMediaCacheForSite(a_strUrl);
    }
    //#]
}

Frame* CMediaPlayerPrivate::getParentFrame() const
{
    //#[ operation getParentFrame() const
    return m_pParentFrame;
    //#]
}

HTMLMediaElement* CMediaPlayerPrivate::getOwningElement() const
{
    //#[ operation getOwningElement() const
    return m_pHTMLMediaElement;
    //#]
}

void CMediaPlayerPrivate::onReadyStateChanged()
{
    //#[ operation onReadyStateChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->readyStateChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onVolumeChanged(double a_fVolume)
{
    //#[ operation onVolumeChanged(double)
    DEBUG_VALUE1("volume=%10.5f", a_fVolume);
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->volumeChanged(a_fVolume);
    }
    //#]
}

void CMediaPlayerPrivate::onMuteChanged(bool a_fMuted)
{
    //#[ operation onMuteChanged(bool)
    DEBUG_VALUE1("muted=%d", a_fMuted);
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->muteChanged(a_fMuted);
    }
    //#]
}

void CMediaPlayerPrivate::onCharacteristicChanged()
{
    //#[ operation onCharacteristicChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->characteristicChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onTimeChanged()
{
    //#[ operation onTimeChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->timeChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onSizeChanged()
{
    //#[ operation onSizeChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->sizeChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onDurationChanged()
{
    //#[ operation onDurationChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->durationChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onRateChanged()
{
    //#[ operation onRateChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->rateChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onPlaybackStateChanged()
{
    //#[ operation onPlaybackStateChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->playbackStateChanged();
    }
    //#]
}

void CMediaPlayerPrivate::onNetworkStateChanged()
{
    //#[ operation onNetworkStateChanged()
    TRACE;
    if (m_pMediaPlayer)
    {
        m_pMediaPlayer->networkStateChanged();
    }
    //#]
}
}

/*********************************************************************
File Path	: generated/QWebCore/CMediaPlayerPrivate.cpp
*********************************************************************/
