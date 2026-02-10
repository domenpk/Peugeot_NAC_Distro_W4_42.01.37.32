/**
* @file    
*          QPlatformMediaPlayerPrivate.h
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


#ifndef CVTO_QPlatformMediaPlayerPrivate_H
#define CVTO_QPlatformMediaPlayerPrivate_H

//## auto_generated
#include "config.h"
//## operation networkState() const
#include "MediaPlayer.h"
//## class QPlatformMediaPlayerPrivate
#include "MediaPlayerPrivate.h"
//## auto_generated
#include "GraphicsContext3D.h"
//## auto_generated
#include "GraphicsContext.h"
namespace WebCore
{
    //## operation naturalSize() const
    class IntSize;
}

//## class QMediaPlayerProviderPrivate
class QMediaPlayerProviderPrivate;

//## operation QPlatformMediaPlayerPrivate(QPlatformMediaPlayer)
class QPlatformMediaPlayer;

//## operation load(const String &)
class String;

//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QPlatformMediaPlayerPrivate
/*!
* 
*/
class QPlatformMediaPlayerPrivate : public WebCore::MediaPlayerPrivateInterface
{
    ////    Friends    ////
    
public :

    friend class QMediaPlayerProviderPrivate;
    
    /*!
    *   
      
    * \return void.
    */
    //## auto_generated
    virtual ~QPlatformMediaPlayerPrivate();

    /*!
    *   
    * \param const QPlatformMediaPlayer& a_rPlatformMediaPlayer [In]   
    * \return .
    */
    //## operation QPlatformMediaPlayerPrivate(QPlatformMediaPlayer)
    QPlatformMediaPlayerPrivate(const QPlatformMediaPlayer& a_rPlatformMediaPlayer);
    
    /*!
    *   
    * \param const String & a_strUrl [In]   
    * \return void.
    */
    //## operation load(const String &)
    virtual void load(const String & a_strUrl);
    
    /*!
    *   
      
    * \return void.
    */
    //## operation cancelLoad()
    virtual void cancelLoad();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation prepareToPlay()
    virtual void prepareToPlay();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation play()
    virtual void play();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation pause()
    virtual void pause();
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation supportsFullscreen() const
    virtual bool supportsFullscreen() const;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation supportsSave() const
    virtual bool supportsSave() const;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation supportsScanning() const
    virtual bool supportsScanning() const;
    
    /*!
    *   
      
    * \return WebCore::IntSize*.
    */
    //## operation naturalSize() const
    virtual WebCore::IntSize naturalSize() const;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation hasVideo() const
    virtual bool hasVideo() const;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation hasAudio() const
    virtual bool hasAudio() const;
    
    /*!
    *   
    * \param bool a_bVisible [In]   
    * \return void.
    */
    //## operation setVisible(bool)
    virtual void setVisible(bool a_bVisible);
    
    /*!
    *   
      
    * \return double.
    */
    //## operation durationDouble() const
    virtual double durationDouble() const;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation currentTimeDouble() const
    virtual double currentTimeDouble() const;
    
    /*!
    *   
    * \param double time [In]   
    * \return void.
    */
    //## operation seekDouble(double)
    virtual void seekDouble(double time);
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation seeking() const
    virtual bool seeking() const;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation startTimeDouble() const
    virtual double startTimeDouble() const;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation initialTime() const
    virtual double initialTime() const;
    
    /*!
    *   
    * \param double rate [In]   
    * \return void.
    */
    //## operation setRateDouble(double)
    virtual void setRateDouble(double rate);
    
    /*!
    *   
    * \param bool a_bPreservesPitch [In]   
    * \return void.
    */
    //## operation setPreservesPitch(bool)
    virtual void setPreservesPitch(bool a_bPreservesPitch);
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation paused() const
    virtual bool paused() const;
    
    /*!
    *   
    * \param double volume [In]   
    * \return void.
    */
    //## operation setVolumeDouble(double)
    virtual void setVolumeDouble(double volume);
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation supportsMuting() const
    virtual bool supportsMuting() const;
    
    /*!
    *   
    * \param bool a_bMuted [In]   
    * \return void.
    */
    //## operation setMuted(bool)
    virtual void setMuted(bool a_bMuted);
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation hasClosedCaptions() const
    virtual bool hasClosedCaptions() const;
    
    /*!
    *   
    * \param bool a_bClosedCaptionsVisible [In]   
    * \return void.
    */
    //## operation setClosedCaptionsVisible(bool)
    virtual void setClosedCaptionsVisible(bool a_bClosedCaptionsVisible);
    
    /*!
    *   
      
    * \return WebCore::MediaPlayer::NetworkState.
    */
    //## operation networkState() const
    virtual WebCore::MediaPlayer::NetworkState networkState() const;
    
    /*!
    *   
      
    * \return WebCore::MediaPlayer::ReadyState.
    */
    //## operation readyState() const
    virtual WebCore::MediaPlayer::ReadyState readyState() const;
    
    /*!
    *   
      
    * \return PassRefPtr<WebCore::TimeRanges>.
    */
    //## operation seekable() const
    virtual PassRefPtr<WebCore::TimeRanges> seekable() const;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation maxTimeSeekableDouble() const
    virtual double maxTimeSeekableDouble() const;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation minTimeSeekable() const
    virtual double minTimeSeekable() const;
    
    /*!
    *   
      
    * \return PassRefPtr<WebCore::TimeRanges>.
    */
    //## operation buffered() const
    virtual PassRefPtr<WebCore::TimeRanges> buffered() const;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation didLoadingProgress() const
    virtual bool didLoadingProgress() const;
    
    /*!
    *   
    * \param const WebCore::IntSize & a_rSize [In]   
    * \return void.
    */
    //## operation setSize(const WebCore::IntSize &)
    virtual void setSize(const WebCore::IntSize & a_rSize);
    
    /*!
    *   
    * \param WebCore::GraphicsContext * a_pGraphicsContext [In] 
    * \param const WebCore::IntRect & a_rSize [In]   
    * \return void.
    */
    //## operation paint(WebCore::GraphicsContext *,const WebCore::IntRect &)
    virtual void paint(WebCore::GraphicsContext * a_pGraphicsContext, const WebCore::IntRect & a_rSize);
    
    /*!
    *   
    * \param WebCore::GraphicsContext * a_pGraphicsContext [In] 
    * \param const WebCore::IntRect & a_rSize [In]   
    * \return void.
    */
    //## operation paintCurrentFrameInContext(WebCore::GraphicsContext *,const WebCore::IntRect &)
    virtual void paintCurrentFrameInContext(WebCore::GraphicsContext * a_pGraphicsContext, const WebCore::IntRect & a_rSize);
    
    /*!
    *   
    * \param WebCore::GraphicsContext3D * a_pGraphicsContext3D [In] 
    * \param Platform3DObject a_pTexture [In] 
    * \param GC3Dint a_level [In] 
    * \param GC3Denum a_type [In] 
    * \param GC3Denum a_internationalFormat [In] 
    * \param bool a_premultiplyAlpha [In] 
    * \param bool a_flipY [In]   
    * \return bool.
    */
    //## operation copyVideoTextureToPlatformTexture(WebCore::GraphicsContext3D *,Platform3DObject,GC3Dint,GC3Denum,GC3Denum,bool,bool)
    virtual bool copyVideoTextureToPlatformTexture(WebCore::GraphicsContext3D * a_pGraphicsContext3D, Platform3DObject a_pTexture, GC3Dint a_level, GC3Denum a_type, GC3Denum a_internationalFormat, bool a_premultiplyAlpha, bool a_flipY);
    
    /*!
    * Specifies if and how the author thinks the video should be loaded when the page loads. It is a HTML5 attribute of media element.  
    * \param const WebCore::MediaPlayer::Preload a_ePreloadType [In]   
    * \return void.
    */
    //## operation setPreload(Preload)
    virtual void setPreload(const WebCore::MediaPlayer::Preload a_ePreloadType);
    
    /*!
    * If the media player is able to deliver first frame as an image, the poster is used as a placeholder.  
      
    * \return bool.
    */
    //## operation hasAvailableVideoFrame() const
    virtual bool hasAvailableVideoFrame() const;
    
    /*!
    * If the media player can load poster, then the HTMLMediaElement requests the poster image and provides url to the player.  
      
    * \return bool.
    */
    //## operation canLoadPoster() const
    virtual bool canLoadPoster() const;
    
    /*!
    * Poster URL.  
    * \param const String & a_strPoster [In]   
    * \return void.
    */
    //## operation setPoster(const String &)
    virtual void setPoster(const String & a_strPoster);
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation hasSingleSecurityOrigin() const
    virtual bool hasSingleSecurityOrigin() const;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation didPassCORSAccessCheck() const
    virtual bool didPassCORSAccessCheck() const;
    
    /*!
    *   
      
    * \return void.
    */
    //## operation prepareForRendering()
    virtual void prepareForRendering();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation clearMediaCache()
    virtual void clearMediaCache();
    
    /*!
    *   
    * \param const String & a_strUrl [In]   
    * \return void.
    */
    //## operation clearMediaCacheForSite(const String &)
    virtual void clearMediaCacheForSite(const String & a_strUrl);

    ////    Relations and components    ////

private :

    QPlatformMediaPlayer& m_rPlatformMediaPlayer;		//## link m_rPlatformMediaPlayer
};

#endif
/*********************************************************************
	File Path	: generated/QWebKit/QPlatformMediaPlayerPrivate.h
*********************************************************************/
