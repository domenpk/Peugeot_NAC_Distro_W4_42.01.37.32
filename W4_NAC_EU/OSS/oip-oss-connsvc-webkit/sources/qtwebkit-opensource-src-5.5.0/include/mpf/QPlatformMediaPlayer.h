/**
* @file    
*          QPlatformMediaPlayer.h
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
*          QPlatformMediaPlayer
* @par SW-Package:
*          QPlatformMediaPlayer 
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
*  Tue, 24, Jun 2014     uid66221       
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


#ifndef CVTO_QPlatformMediaPlayer_H
#define CVTO_QPlatformMediaPlayer_H

//## class QPlatformMediaPlayer
#include "qobject.h"
//## auto_generated
#include "qwebkitglobal.h"
//## class TimeRanges
#include "qlist.h"
//## class QMediaPlayerProviderPrivate
class QMediaPlayerProviderPrivate;

//## operation paint(QPainter,QRect)
class QPainter;

//## link m_pPlatformMediaPlayerPrivate
class QPlatformMediaPlayerPrivate;

//## operation paint(QPainter,QRect)
class QRect;

//## operation naturalSize() const
class QSize;

//## operation load(QString)
class QString;

//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QPlatformMediaPlayer
/*!
* 
*/
class QWEBKIT_EXPORT QPlatformMediaPlayer: public QObject
{
      Q_OBJECT
public :

    /*!
    * 
    */
    //## type NetworkState
    enum NetworkState
    {
        Empty,
        Idle,
        Loading,
        Loaded,
        FormatError,
        NetworkError,
        DecodeError
    };
    
    /*!
    * Defines states of data availability of the media:
    HaveNothing - initial state. After state notification, only ready state is retrieved.
    HaveMetadata - meta data availability. After state notification, the all media parameters will be retrieved
            durationDouble
            supportsFullscreen
            hasVideo
            currentTimeDouble
            hasAudio
            naturalSize

    HaveCurrentData - the current media data are available, the media element is ready to be played. The following parameters are retrieved additionaly to the state Havemetadata
            prepareForRendering
            canLoadPoster
            paused
            currentTimeDouble
            durationDouble
            naturalSize

    HaveFutureData - the future media data are available. The media player is requested about the same data as in state HaveCurrentData
            canLoadPoster
            paused
            currentTimeDouble
            durationDouble
            naturalSize

    HaveEnoughData - the data is enough to play and in case the media element was put on pause due to missing data it is resumed automatically. The following data is retrieved from media player:
            canLoadPoster
            paused
            currentTimeDouble
            durationDouble
            naturalSize
    */
    //## type ReadyState
    enum ReadyState
    {
        HaveNothing,
        HaveMetadata,
        HaveCurrentData,
        HaveFutureData,
        HaveEnoughData
    };
    
    /*!
    * 
    */
    //## type Preload
    enum Preload
    {
        None,
        MetaData,
        Auto
    };
    
    /*!
    * 
    */
    //## type TimeRange
    struct TimeRange
    {
        /*!
        * 
        */
        float fStart;		//## attribute fStart
        /*!
        * 
        */
        float fEnd;		//## attribute fEnd
    };
    
    /*!
    * 
    */
    //#[ class QPlatformMediaPlayer::TimeRanges
    typedef QList<QPlatformMediaPlayer::TimeRange> TimeRanges;
    //#]
    
    ////    Friends    ////
    
    friend class QMediaPlayerProviderPrivate;
    
    friend class QPlatformMediaPlayerPrivate;
    
    /*!
    *   
      
    * \return void.
    */
    //## auto_generated
    virtual ~QPlatformMediaPlayer();

protected :

    /*!
    *   
      
    * \return .
    */
    //## operation QPlatformMediaPlayer()
    QPlatformMediaPlayer();

public :

    /*!
    * The method is called media resource on the page is known by the browser. Could be called any time when browser identify a media resource, for example after load and parse page.  
    * \param const QString& a_strUrl [In]   
    * \return void.
    */
    //## operation load(QString)
    virtual void load(const QString& a_strUrl) = 0;
    
    /*!
    * The method is called if downloading of the data could be stopped. For example, URL of media resource has been changed.  
      
    * \return void.
    */
    //## operation cancelLoad()
    virtual void cancelLoad() = 0;
    
    /*!
    * The method is called if media element is preparing to play. For example, get focused but "play" was not clicked yet.  
      
    * \return void.
    */
    //## operation prepareToPlay()
    virtual void prepareToPlay() = 0;
    
    /*!
    * The method is called when user selects "play" on the media control panel.  
      
    * \return void.
    */
    //## operation play()
    virtual void play() = 0;
    
    /*!
    * The method is called when user selects "pause" on the media control panel.  
      
    * \return void.
    */
    //## operation pause()
    virtual void pause() = 0;
    
    /*!
    * The method returns true if the fullscreen video is supported in the system.  
      
    * \return bool.
    */
    //## operation supportsFullscreen() const
    virtual bool supportsFullscreen() const = 0;
    
    /*!
    * The method returns true if the saving media stream to the file is supported  
      
    * \return bool.
    */
    //## operation supportsSave() const
    virtual bool supportsSave() const = 0;
    
    /*!
    * The method returns true if scanning is supported.  
      
    * \return bool.
    */
    //## operation supportsScanning() const
    virtual bool supportsScanning() const = 0;
    
    /*!
    * The method is called to retrieve natural size of the video.  
      
    * \return QSize*.
    */
    //## operation naturalSize() const
    virtual QSize naturalSize() const = 0;
    
    /*!
    * The method called to retrieve whether system player supports video.  
      
    * \return bool.
    */
    //## operation hasVideo() const
    virtual bool hasVideo() const = 0;
    
    /*!
    * The method called to retrieve whether system player supports audio.  
      
    * \return bool.
    */
    //## operation hasAudio() const
    virtual bool hasAudio() const = 0;
    
    /*!
    * The method called if media element visibility changed   
    * \param bool a_bVisible [In]   
    * \return void.
    */
    //## operation setVisible(bool)
    virtual void setVisible(bool a_bVisible) = 0;
    
    /*!
    * Request of media duration.  
      
    * \return double.
    */
    //## operation durationDouble() const
    virtual double durationDouble() const = 0;
    
    /*!
    * Requesting  of current plaing time.  
      
    * \return double.
    */
    //## operation currentTimeDouble() const
    virtual double currentTimeDouble() const = 0;
    
    /*!
    * The method is called when the user changed the playing position on the seek bar.   
    * \param double a_fPosition [In]   
    * \return void.
    */
    //## operation seekDouble(double)
    virtual void seekDouble(double a_fPosition) = 0;
    
    /*!
    * Returns state of seeking operation.  
      
    * \return bool.
    */
    //## operation seeking() const
    virtual bool seeking() const = 0;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation startTimeDouble() const
    virtual double startTimeDouble() const = 0;
    
    /*!
    *   
      
    * \return double.
    */
    //## operation initialTime() const
    virtual double initialTime() const = 0;
    
    /*!
    * Apply the rate.  
    * \param double a_fRate [In]   
    * \return void.
    */
    //## operation setRateDouble(double)
    virtual void setRateDouble(double a_fRate) = 0;
    
    /*!
    *   
    * \param bool a_bPreservesPitch [In]   
    * \return void.
    */
    //## operation setPreservesPitch(bool)
    virtual void setPreservesPitch(bool a_bPreservesPitch) = 0;
    
    /*!
    * The method returns whether media stream paused or not.   
      
    * \return bool.
    */
    //## operation paused() const
    virtual bool paused() const = 0;
    
    /*!
    * Apply the volume. Called if the user changes volume on the control panel.   
    * \param double a_fVolume [In]   
    * \return void.
    */
    //## operation setVolumeDouble(double)
    virtual void setVolumeDouble(double a_fVolume) = 0;
    
    /*!
    * Returns true, if the player supports muting.   
      
    * \return bool.
    */
    //## operation supportsMuting() const
    virtual bool supportsMuting() const = 0;
    
    /*!
    * Set mute state.   
    * \param bool a_bMuted [In]   
    * \return void.
    */
    //## operation setMuted(bool)
    virtual void setMuted(bool a_bMuted) = 0;
    
    /*!
    * Request information about captions.  
      
    * \return bool.
    */
    //## operation hasClosedCaptions() const
    virtual bool hasClosedCaptions() const = 0;
    
    /*!
    * Display or hide captions.  
    * \param bool a_bClosedCaptionsVisible [In]   
    * \return void.
    */
    //## operation setClosedCaptionsVisible(bool)
    virtual void setClosedCaptionsVisible(bool a_bClosedCaptionsVisible) = 0;
    
    /*!
    *   
      
    * \return QPlatformMediaPlayer::NetworkState.
    */
    //## operation networkState() const
    virtual NetworkState networkState() const = 0;
    
    /*!
    *   
      
    * \return QPlatformMediaPlayer::ReadyState.
    */
    //## operation readyState() const
    virtual ReadyState readyState() const = 0;
    
    /*!
    * The method returns seekable time ranges.   
      
    * \return QPlatformMediaPlayer::TimeRanges.
    */
    //## operation seekable() const
    virtual TimeRanges seekable() const = 0;
    
    /*!
    * Request max seekable time.  
      
    * \return double.
    */
    //## operation maxTimeSeekableDouble() const
    virtual double maxTimeSeekableDouble() const = 0;
    
    /*!
    * Request min seekable time.  
      
    * \return double.
    */
    //## operation minTimeSeekable() const
    virtual double minTimeSeekable() const = 0;
    
    /*!
    * The method provides available for the playing ranges.  
      
    * \return QPlatformMediaPlayer::TimeRanges.
    */
    //## operation buffered() const
    virtual TimeRanges buffered() const = 0;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation didLoadingProgress() const
    virtual bool didLoadingProgress() const = 0;
    
    /*!
    *   
    * \param const QSize& a_rSize [In]   
    * \return void.
    */
    //## operation setSize(QSize)
    virtual void setSize(const QSize& a_rSize) = 0;
    
    /*!
    *   
    * \param QPainter* a_pGraphicsContext [In] 
    * \param const QRect& a_rRect [In]   
    * \return void.
    */
    //## operation paint(QPainter,QRect)
    virtual void paint(QPainter* a_pGraphicsContext, const QRect& a_rRect) = 0;
    
    /*!
    *   
    * \param QPainter * a_pGraphicsContext [In] 
    * \param const QRect & a_rRect [In]   
    * \return void.
    */
    //## operation paintCurrentFrameInContext(QPainter *,const QRect &)
    virtual void paintCurrentFrameInContext(QPainter * a_pGraphicsContext, const QRect & a_rRect) = 0;
    
    /*!
    * Specifies if and how the author thinks the video should be loaded when the page loads. It is a HTML5 attribute of media element.    
    * \param const Preload a_ePreloadType [In]   
    * \return void.
    */
    //## operation setPreload(Preload)
    virtual void setPreload(const Preload a_ePreloadType) = 0;
    
    /*!
    * If the media player is able to deliver first frame as an image, the poster is used as a placeholder.    
      
    * \return bool.
    */
    //## operation hasAvailableVideoFrame() const
    virtual bool hasAvailableVideoFrame() const = 0;
    
    /*!
    * If the media player can load poster, then the HTMLMediaElement requests the poster image and provides url to the player.    
      
    * \return bool.
    */
    //## operation canLoadPoster() const
    virtual bool canLoadPoster() const = 0;
    
    /*!
    *   
    * \param const QString& a_strPoster [In]   
    * \return void.
    */
    //## operation setPoster(QString)
    virtual void setPoster(const QString& a_strPoster) = 0;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation hasSingleSecurityOrigin() const
    virtual bool hasSingleSecurityOrigin() const = 0;
    
    /*!
    *   
      
    * \return bool.
    */
    //## operation didPassCORSAccessCheck() const
    virtual bool didPassCORSAccessCheck() const = 0;
    
    /*!
    *   
      
    * \return void.
    */
    //## operation prepareForRendering()
    virtual void prepareForRendering() = 0;
    
    /*!
    * The method notifies that the cached memory for media has to be freed. The method is a part of RAM memory freeing process. If the media player does not keep in the RAM buffered media data for not playing media resource, it could ignore this method.    
      
    * \return void.
    */
    //## operation clearMediaCache()
    virtual void clearMediaCache() = 0;
    
    /*!
    * The method is the same to clearMediaCache but is called to free cached resources for site defined by a_strUrl.    
    * \param const QString & a_strUrl [In]   
    * \return void.
    */
    //## operation clearMediaCacheForSite(const QString &)
    virtual void clearMediaCacheForSite(const QString & a_strUrl) = 0;
    
    ////    Relations and components    ////

private :

    QPlatformMediaPlayerPrivate* m_pPlatformMediaPlayerPrivate;		//## link m_pPlatformMediaPlayerPrivate
};

#endif
/*********************************************************************
	File Path	: generated/QWebKit/QPlatformMediaPlayer.h
*********************************************************************/
