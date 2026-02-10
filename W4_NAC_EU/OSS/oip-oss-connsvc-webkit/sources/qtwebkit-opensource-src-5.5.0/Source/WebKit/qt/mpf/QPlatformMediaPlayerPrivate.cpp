/**
* @file    
*          QPlatformMediaPlayerPrivate.cpp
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
*          QPlatformMediaPlayerPrivate
* @par SW-Package:
*          QPlatformMediaPlayerPrivate 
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
#include "QPlatformMediaPlayerPrivate.h"
//## operation QPlatformMediaPlayerPrivate(QPlatformMediaPlayer)
#include "QPlatformMediaPlayer.h"
//## operation load(const String &)
#include <wtf/text/CString.h>
//## operation naturalSize() const
#include "IntSize.h"
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

using namespace WebCore;

//## class QPlatformMediaPlayerPrivate
QPlatformMediaPlayerPrivate::~QPlatformMediaPlayerPrivate()
{
}

QPlatformMediaPlayerPrivate::QPlatformMediaPlayerPrivate(const QPlatformMediaPlayer& a_rPlatformMediaPlayer) : 
    MediaPlayerPrivateInterface(),
    m_rPlatformMediaPlayer(const_cast<QPlatformMediaPlayer&>(a_rPlatformMediaPlayer))
{
    //#[ operation QPlatformMediaPlayerPrivate(QPlatformMediaPlayer)
    //#]
}

void QPlatformMediaPlayerPrivate::load(const String & a_strUrl)
{
    //#[ operation load(const String &)
    m_rPlatformMediaPlayer.load(QString(a_strUrl));
    //#]
}

void QPlatformMediaPlayerPrivate::cancelLoad()
{
    //#[ operation cancelLoad()
    m_rPlatformMediaPlayer.cancelLoad();
    //#]
}

void QPlatformMediaPlayerPrivate::prepareToPlay()
{
    //#[ operation prepareToPlay()
    m_rPlatformMediaPlayer.prepareToPlay();
    //#]
}

void QPlatformMediaPlayerPrivate::play()
{
    //#[ operation play()
    m_rPlatformMediaPlayer.play();
    //#]
}

void QPlatformMediaPlayerPrivate::pause()
{
    //#[ operation pause()
    m_rPlatformMediaPlayer.pause();
    //#]
}

bool QPlatformMediaPlayerPrivate::supportsFullscreen() const
{
    //#[ operation supportsFullscreen() const
    return m_rPlatformMediaPlayer.supportsFullscreen();
    //#]
}

bool QPlatformMediaPlayerPrivate::supportsSave() const
{
    //#[ operation supportsSave() const
    return m_rPlatformMediaPlayer.supportsSave();
    //#]
}

bool QPlatformMediaPlayerPrivate::supportsScanning() const
{
    //#[ operation supportsScanning() const
    return m_rPlatformMediaPlayer.supportsScanning();
    //#]
}

WebCore::IntSize QPlatformMediaPlayerPrivate::naturalSize() const
{
    //#[ operation naturalSize() const
    return IntSize(m_rPlatformMediaPlayer.naturalSize());
    //#]
}

bool QPlatformMediaPlayerPrivate::hasVideo() const
{
    //#[ operation hasVideo() const
    return m_rPlatformMediaPlayer.hasVideo();
    //#]
}

bool QPlatformMediaPlayerPrivate::hasAudio() const
{
    //#[ operation hasAudio() const
    return m_rPlatformMediaPlayer.hasAudio();
    //#]
}

void QPlatformMediaPlayerPrivate::setVisible(bool a_bVisible)
{
    //#[ operation setVisible(bool)
    m_rPlatformMediaPlayer.setVisible(a_bVisible);
    //#]
}

double QPlatformMediaPlayerPrivate::durationDouble() const
{
    //#[ operation durationDouble() const
    return m_rPlatformMediaPlayer.durationDouble();
    //#]
}

double QPlatformMediaPlayerPrivate::currentTimeDouble() const
{
    //#[ operation currentTimeDouble() const
    return m_rPlatformMediaPlayer.currentTimeDouble();
    //#]
}

void QPlatformMediaPlayerPrivate::seekDouble(double time)
{
    //#[ operation seekDouble(double)
    m_rPlatformMediaPlayer.seekDouble(time);
    //#]
}

bool QPlatformMediaPlayerPrivate::seeking() const
{
    //#[ operation seeking() const
    return m_rPlatformMediaPlayer.seeking();
    //#]
}

double QPlatformMediaPlayerPrivate::startTimeDouble() const
{
    //#[ operation startTimeDouble() const
    return m_rPlatformMediaPlayer.startTimeDouble();
    //#]
}

double QPlatformMediaPlayerPrivate::initialTime() const
{
    //#[ operation initialTime() const
    return m_rPlatformMediaPlayer.initialTime();
    //#]
}

void QPlatformMediaPlayerPrivate::setRateDouble(double rate)
{
    //#[ operation setRateDouble(double)
    m_rPlatformMediaPlayer.setRateDouble(rate);
    //#]
}

void QPlatformMediaPlayerPrivate::setPreservesPitch(bool a_bPreservesPitch)
{
    //#[ operation setPreservesPitch(bool)
    m_rPlatformMediaPlayer.setPreservesPitch(a_bPreservesPitch);
    //#]
}

bool QPlatformMediaPlayerPrivate::paused() const
{
    //#[ operation paused() const
    return m_rPlatformMediaPlayer.paused();
    //#]
}

void QPlatformMediaPlayerPrivate::setVolumeDouble(double volume)
{
    //#[ operation setVolumeDouble(double)
    m_rPlatformMediaPlayer.setVolumeDouble(volume);
    //#]
}

bool QPlatformMediaPlayerPrivate::supportsMuting() const
{
    //#[ operation supportsMuting() const
    return m_rPlatformMediaPlayer.supportsMuting();
    //#]
}

void QPlatformMediaPlayerPrivate::setMuted(bool a_bMuted)
{
    //#[ operation setMuted(bool)
    m_rPlatformMediaPlayer.setMuted(a_bMuted);
    //#]
}

bool QPlatformMediaPlayerPrivate::hasClosedCaptions() const
{
    //#[ operation hasClosedCaptions() const
    return m_rPlatformMediaPlayer.hasClosedCaptions();
    //#]
}

void QPlatformMediaPlayerPrivate::setClosedCaptionsVisible(bool a_bClosedCaptionsVisible)
{
    //#[ operation setClosedCaptionsVisible(bool)
    m_rPlatformMediaPlayer.setClosedCaptionsVisible(a_bClosedCaptionsVisible);
    //#]
}

WebCore::MediaPlayer::NetworkState QPlatformMediaPlayerPrivate::networkState() const
{
    //#[ operation networkState() const
    WebCore::MediaPlayer::NetworkState eResult = WebCore::MediaPlayer::Empty;
    QPlatformMediaPlayer::NetworkState eNetworkState = m_rPlatformMediaPlayer.networkState();
    switch(eNetworkState)
    {
    case QPlatformMediaPlayer::Idle:
    {
        eResult = WebCore::MediaPlayer::Idle;
        break;
    }
    case QPlatformMediaPlayer::Loading:
    {
        eResult = WebCore::MediaPlayer::Loading;
        break;
    }
    case QPlatformMediaPlayer::Loaded:
    {
        eResult = WebCore::MediaPlayer::Loaded;
        break;
    }
    case QPlatformMediaPlayer::FormatError:
    {
        eResult = WebCore::MediaPlayer::FormatError;
        break;
    }
    case QPlatformMediaPlayer::NetworkError:
    {
        eResult = WebCore::MediaPlayer::NetworkError;
        break;
    }
    case QPlatformMediaPlayer::DecodeError:
    {
        eResult = WebCore::MediaPlayer::DecodeError;
        break;
    }
    default: {}
    }
    return eResult;
    //#]
}

WebCore::MediaPlayer::ReadyState QPlatformMediaPlayerPrivate::readyState() const
{
    //#[ operation readyState() const
    WebCore::MediaPlayer::ReadyState eResult = WebCore::MediaPlayer::HaveNothing;
    QPlatformMediaPlayer::ReadyState eReadyState = m_rPlatformMediaPlayer.readyState();
    switch(eReadyState)
    {
    case QPlatformMediaPlayer::HaveMetadata:
    {
        eResult = WebCore::MediaPlayer::HaveMetadata;
        break;
    }
    case QPlatformMediaPlayer::HaveCurrentData:
    {
        eResult = WebCore::MediaPlayer::HaveCurrentData;
        break;
    }
    case QPlatformMediaPlayer::HaveFutureData:
    {
        eResult = WebCore::MediaPlayer::HaveFutureData;
        break;
    }
    case QPlatformMediaPlayer::HaveEnoughData:
    {
        eResult = WebCore::MediaPlayer::HaveEnoughData;
        break;
    }
    default: {}
    }
    return eResult;
    //#]
}

PassRefPtr<WebCore::TimeRanges> QPlatformMediaPlayerPrivate::seekable() const
{
    //#[ operation seekable() const
    QPlatformMediaPlayer::TimeRanges seekableTimes = m_rPlatformMediaPlayer.seekable();
    RefPtr<TimeRanges> result = TimeRanges::create();

    foreach(QPlatformMediaPlayer::TimeRange timeRange, seekableTimes)
    {
        float rangeMin = timeRange.fStart / 1000.0f;
        float rangeMax = timeRange.fEnd / 1000.0f;
        result->add(rangeMin, rangeMax);
    }

    return result.release();
    //#]
}

double QPlatformMediaPlayerPrivate::maxTimeSeekableDouble() const
{
    //#[ operation maxTimeSeekableDouble() const
    return m_rPlatformMediaPlayer.maxTimeSeekableDouble();
    //#]
}

double QPlatformMediaPlayerPrivate::minTimeSeekable() const
{
    //#[ operation minTimeSeekable() const
    return m_rPlatformMediaPlayer.minTimeSeekable();
    //#]
}

PassRefPtr<WebCore::TimeRanges> QPlatformMediaPlayerPrivate::buffered() const
{
    //#[ operation buffered() const
    QPlatformMediaPlayer::TimeRanges timeRanges = m_rPlatformMediaPlayer.buffered();
    RefPtr<TimeRanges> buffered = TimeRanges::create();

    foreach(QPlatformMediaPlayer::TimeRange timeRange, timeRanges)
    {
        float rangeMin = timeRange.fStart / 1000.0f;
        float rangeMax = timeRange.fEnd / 1000.0f;
        buffered->add(rangeMin, rangeMax);
    }

    return buffered.release();
    //#]
}

bool QPlatformMediaPlayerPrivate::didLoadingProgress() const
{
    //#[ operation didLoadingProgress() const
    return m_rPlatformMediaPlayer.didLoadingProgress();
    //#]
}

void QPlatformMediaPlayerPrivate::setSize(const WebCore::IntSize & a_rSize)
{
    //#[ operation setSize(const WebCore::IntSize &)
    m_rPlatformMediaPlayer.setSize(QSize(a_rSize));
    //#]
}

void QPlatformMediaPlayerPrivate::paint(WebCore::GraphicsContext * a_pGraphicsContext, const WebCore::IntRect & a_rSize)
{
    //#[ operation paint(WebCore::GraphicsContext *,const WebCore::IntRect &)
    if (a_pGraphicsContext && !a_pGraphicsContext->paintingDisabled())
    {
        m_rPlatformMediaPlayer.paint(a_pGraphicsContext->platformContext(), QRect(a_rSize));
    }
    //#]
}

void QPlatformMediaPlayerPrivate::paintCurrentFrameInContext(WebCore::GraphicsContext * a_pGraphicsContext, const WebCore::IntRect & a_rSize)
{
    //#[ operation paintCurrentFrameInContext(WebCore::GraphicsContext *,const WebCore::IntRect &)
    if (a_pGraphicsContext && !a_pGraphicsContext->paintingDisabled())
    {
        m_rPlatformMediaPlayer.paintCurrentFrameInContext(a_pGraphicsContext->platformContext(), QRect(a_rSize));
    }
    //#]
}

bool QPlatformMediaPlayerPrivate::copyVideoTextureToPlatformTexture(WebCore::GraphicsContext3D * a_pGraphicsContext3D, Platform3DObject a_pTexture, GC3Dint a_level, GC3Denum a_type, GC3Denum a_internationalFormat, bool a_premultiplyAlpha, bool a_flipY)
{
    //#[ operation copyVideoTextureToPlatformTexture(WebCore::GraphicsContext3D *,Platform3DObject,GC3Dint,GC3Denum,GC3Denum,bool,bool)
    return false;
    //#]
}

void QPlatformMediaPlayerPrivate::setPreload(const WebCore::MediaPlayer::Preload a_ePreloadType)
{
    //#[ operation setPreload(Preload)
    switch(a_ePreloadType)
    {
    case WebCore::MediaPlayer::None:
    {
        m_rPlatformMediaPlayer.setPreload(QPlatformMediaPlayer::None);
        break;
    }
    case WebCore::MediaPlayer::MetaData:
    {
        m_rPlatformMediaPlayer.setPreload(QPlatformMediaPlayer::MetaData);
        break;
    }
    case WebCore::MediaPlayer::Auto:
    {
        m_rPlatformMediaPlayer.setPreload(QPlatformMediaPlayer::Auto);
        break;
    }
    default: {}
    }
    //#]
}

bool QPlatformMediaPlayerPrivate::hasAvailableVideoFrame() const
{
    //#[ operation hasAvailableVideoFrame() const
    return m_rPlatformMediaPlayer.hasAvailableVideoFrame();
    //#]
}

bool QPlatformMediaPlayerPrivate::canLoadPoster() const
{
    //#[ operation canLoadPoster() const
    return m_rPlatformMediaPlayer.canLoadPoster();
    //#]
}

void QPlatformMediaPlayerPrivate::setPoster(const String & a_strPoster)
{
    //#[ operation setPoster(const String &)
    m_rPlatformMediaPlayer.setPoster(QString(a_strPoster));
    //#]
}

bool QPlatformMediaPlayerPrivate::hasSingleSecurityOrigin() const
{
    //#[ operation hasSingleSecurityOrigin() const
    return m_rPlatformMediaPlayer.hasSingleSecurityOrigin();
    //#]
}

bool QPlatformMediaPlayerPrivate::didPassCORSAccessCheck() const
{
    //#[ operation didPassCORSAccessCheck() const
    return m_rPlatformMediaPlayer.didPassCORSAccessCheck();
    //#]
}

void QPlatformMediaPlayerPrivate::prepareForRendering()
{
    //#[ operation prepareForRendering()
    m_rPlatformMediaPlayer.prepareForRendering();
    //#]
}

void QPlatformMediaPlayerPrivate::clearMediaCache()
{
    //#[ operation clearMediaCache()
    m_rPlatformMediaPlayer.clearMediaCache();
    //#]
}

void QPlatformMediaPlayerPrivate::clearMediaCacheForSite(const String & a_strUrl)
{
    //#[ operation clearMediaCacheForSite(const String &)
    m_rPlatformMediaPlayer.clearMediaCacheForSite(QString(a_strUrl));
    //#]
}

/*********************************************************************
File Path	: generated/QWebKit/QPlatformMediaPlayerPrivate.cpp
*********************************************************************/
