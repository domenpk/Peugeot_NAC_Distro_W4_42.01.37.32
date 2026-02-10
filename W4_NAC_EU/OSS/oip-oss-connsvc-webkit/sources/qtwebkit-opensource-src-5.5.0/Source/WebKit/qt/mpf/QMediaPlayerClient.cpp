/**
* @file    
*          QMediaPlayerClient.cpp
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
*          QMediaPlayerClient
* @par SW-Package:
*          QMediaPlayerClient 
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

#include "config.h"
//## auto_generated
#include "QMediaPlayerClient.h"
//## operation getNetworkAccessManager() const
#include "QtNetwork/qnetworkaccessmanager.h"
//## operation getParentFrame() const
#include "qobject.h"
//## operation QMediaPlayerClient(IMediaPlayerClient)
#include "IMediaPlayerClient.h"
//## auto_generated
#include "NetworkingContext.h"
//## auto_generated
#include "Frame.h"
//## auto_generated
#include "FrameLoader.h"
//## auto_generated
#include "HTMLMediaElement.h"
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

#define __LOG_PRINT_CLASS__ "QMediaPlayerClient::"

#if 1
#define TRACE qDebug()<<__LOG_PRINT_CLASS__<<__FUNCTION__
#else
#define TRACE //
#endif

using namespace WebCore;


//## class QMediaPlayerClient
QMediaPlayerClient::~QMediaPlayerClient()
{
    TRACE;
}

QMediaPlayerClient::QMediaPlayerClient(const WebCore::IMediaPlayerClient& a_pMediaPlayerClient) : 
    m_rMediaPlayerClient(const_cast<IMediaPlayerClient&>(a_pMediaPlayerClient)),
    m_pNetworkAccessManager(0),
    m_pParentFrame(0)
{
    //#[ operation QMediaPlayerClient(IMediaPlayerClient)
    TRACE;
    Frame* pFrame = m_rMediaPlayerClient.getParentFrame();
    if(pFrame)
    {
        FrameLoader *pFrameLoader = pFrame->loader();
        if(pFrameLoader)
        {
            NetworkingContext *pNetworkContext = pFrameLoader->networkingContext();
            if(pNetworkContext)
            {
                m_pParentFrame = qobject_cast<QObject*>(pNetworkContext->originatingObject());
                m_pNetworkAccessManager = pNetworkContext->networkAccessManager();
            }
            else
            {
                qt_assert("NetworkingContext NULL", __FILE__, __LINE__);
            }
        }
        else
        {
            qt_assert("FrameLoader NULL", __FILE__, __LINE__);
        }
    }
    else
    {
        qt_assert("Frame NULL", __FILE__, __LINE__);
    }
    //#]
}

bool QMediaPlayerClient::getAttribute(const QMediaPlayerClient::ATTRIBUTES a_eAttribute)
{
    //#[ operation getAttribute(ATTRIBUTES)
    bool bResult = false;
    HTMLMediaElement* pMediaElement = m_rMediaPlayerClient.getOwningElement();

    if(pMediaElement)
    {
        switch(a_eAttribute)
        {
        case QMediaPlayerClient::ATTR_AUTOPLAY:
            bResult = pMediaElement->autoplay();
            break;
        case QMediaPlayerClient::ATTR_CONTROLS:
            bResult = pMediaElement->controls();
            break;
        case QMediaPlayerClient::ATTR_LOOP:
            bResult = pMediaElement->loop();
            break;
        default:
            qt_assert("Invalid attribute", __FILE__, __LINE__);
            break;
        }
    }
    else
    {
        qt_assert("HTMLMediaElement NULL", __FILE__, __LINE__);
    }
    return bResult;
    //#]
}

void QMediaPlayerClient::setAttribute(const QMediaPlayerClient::ATTRIBUTES a_eAttribute, bool a_bValue)
{
    //#[ operation setAttribute(ATTRIBUTES,bool)
    HTMLMediaElement* pMediaElement = m_rMediaPlayerClient.getOwningElement();
    if(pMediaElement)
    {
        switch(a_eAttribute)
        {
        case QMediaPlayerClient::ATTR_AUTOPLAY:
            pMediaElement->setAutoplay(a_bValue);
            break;
        case QMediaPlayerClient::ATTR_CONTROLS:
            pMediaElement->setControls(a_bValue);
            break;
        case QMediaPlayerClient::ATTR_LOOP:
            pMediaElement->setLoop(a_bValue);
            break;
        default:
            qt_assert("Invalid attribute", __FILE__, __LINE__);
            break;
        }
    }
    else
    {
        qt_assert("HTMLMediaElement NULL", __FILE__, __LINE__);
    }
    //#]
}

//conti
 bool QMediaPlayerClient::isVideo() const
 {
     bool bIsVideo = false;
     HTMLMediaElement* pMediaElement = m_rMediaPlayerClient.getOwningElement();
     if(pMediaElement)
     {
        bIsVideo = pMediaElement->isVideo();
     }
     return bIsVideo;
 }

void QMediaPlayerClient::onNetworkStateChanged()
{
    //#[ operation onNetworkStateChanged()
    TRACE;
    m_rMediaPlayerClient.onNetworkStateChanged();
    //#]
}

void QMediaPlayerClient::onReadyStateChanged()
{
    //#[ operation onReadyStateChanged()
    TRACE;
    m_rMediaPlayerClient.onReadyStateChanged();
    //#]
}

void QMediaPlayerClient::onVolumeChanged(double a_fVolume)
{
    //#[ operation onVolumeChanged(double)
    TRACE;
    m_rMediaPlayerClient.onVolumeChanged(a_fVolume);
    //#]
}

void QMediaPlayerClient::onMuteChanged(bool a_fMuted)
{
    //#[ operation onMuteChanged(bool)
    TRACE;
    m_rMediaPlayerClient.onMuteChanged((a_fMuted));
    //#]
}

void QMediaPlayerClient::onTimeChanged()
{
    //#[ operation onTimeChanged()
    TRACE;
    m_rMediaPlayerClient.onTimeChanged();
    //#]
}

void QMediaPlayerClient::onSizeChanged()
{
    //#[ operation onSizeChanged()
    TRACE;
    m_rMediaPlayerClient.onSizeChanged();
    //#]
}

void QMediaPlayerClient::onDurationChanged()
{
    //#[ operation onDurationChanged()
    TRACE;
    m_rMediaPlayerClient.onDurationChanged();
    //#]
}

void QMediaPlayerClient::onRateChanged()
{
    //#[ operation onRateChanged()
    TRACE;
    m_rMediaPlayerClient.onRateChanged();
    //#]
}

void QMediaPlayerClient::onPlaybackStateChanged()
{
    //#[ operation onPlaybackStateChanged()
    TRACE;
    m_rMediaPlayerClient.onPlaybackStateChanged();
    //#]
}

void QMediaPlayerClient::onCharacteristicChanged()
{
    //#[ operation onCharacteristicChanged()
    TRACE;
    m_rMediaPlayerClient.onCharacteristicChanged();
    //#]
}

/*********************************************************************
File Path	: generated/QWebKit/QMediaPlayerClient.cpp
*********************************************************************/
