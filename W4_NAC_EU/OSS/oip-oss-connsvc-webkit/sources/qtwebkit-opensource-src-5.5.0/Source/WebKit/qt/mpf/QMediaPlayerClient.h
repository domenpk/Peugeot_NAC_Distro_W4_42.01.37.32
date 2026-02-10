/**
* @file    
*          QMediaPlayerClient.h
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


#ifndef CVTO_QMediaPlayerClient_H
#define CVTO_QMediaPlayerClient_H

//## auto_generated
#include "qwebkitglobal.h"

namespace WebCore
{
    //## operation QMediaPlayerClient(IMediaPlayerClient)
    class IMediaPlayerClient;
    class ScriptController;
}

//## operation getNetworkAccessManager() const
class QNetworkAccessManager;

//## operation getParentFrame() const
class QObject;

//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QMediaPlayerClient
/*!
* 
*/
class QWEBKIT_EXPORT QMediaPlayerClient
{
public :

    /*!
    * 
    */
    //## type ATTRIBUTES
    enum ATTRIBUTES
    {
        ATTR_CONTROLS,
        ATTR_AUTOPLAY,
        ATTR_LOOP
    };

    /*!
    *   
      
    * \return void.
    */
    //## auto_generated
    virtual ~QMediaPlayerClient();

    /*!
    *   
    * \param const WebCore::IMediaPlayerClient& a_pMediaPlayerClient [In]   
    * \return .
    */
    //## operation QMediaPlayerClient(IMediaPlayerClient)
    QMediaPlayerClient(const WebCore::IMediaPlayerClient& a_pMediaPlayerClient);
    
    /*!
    * Returns main QFrame of the document.  
      
    * \return QObject*.
    */
    //## operation getParentFrame() const
    inline QObject* getParentFrame() const;

    /*!
    * Returns network access manager, from the networking context.

    * \return QNetworkAccessManager*.
    */
    //## operation getNetworkAccessManager() const
    inline QNetworkAccessManager* getNetworkAccessManager() const;

    /*!
    * The method returns the value of boolean attribute.  
    * \param const ATTRIBUTES a_eAttribute [In]   
    * \return bool.
    */
    //## operation getAttribute(ATTRIBUTES)
    bool getAttribute(const ATTRIBUTES a_eAttribute);
    
    /*!
    * The method sets the value of boolean attribute.  
    * \param const ATTRIBUTES a_eAttribute [In] 
    * \param bool a_bValue [In]   
    * \return void.
    */
    //## operation setAttribute(ATTRIBUTES,bool)
    void setAttribute(const ATTRIBUTES a_eAttribute, bool a_bValue);
//conti
    bool isVideo() const;
    /*!
    *   
      
    * \return void.
    */
    //## operation onNetworkStateChanged()
    virtual void onNetworkStateChanged();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onReadyStateChanged()
    virtual void onReadyStateChanged();
    
    /*!
    *   
    * \param double a_fVolume [In]   
    * \return void.
    */
    //## operation onVolumeChanged(double)
    virtual void onVolumeChanged(double a_fVolume);
    
    /*!
    *   
    * \param bool a_fMuted [In]   
    * \return void.
    */
    //## operation onMuteChanged(bool)
    virtual void onMuteChanged(bool a_fMuted);
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onTimeChanged()
    virtual void onTimeChanged();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onSizeChanged()
    virtual void onSizeChanged();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onDurationChanged()
    virtual void onDurationChanged();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onRateChanged()
    virtual void onRateChanged();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onPlaybackStateChanged()
    virtual void onPlaybackStateChanged();
    
    /*!
    *   
      
    * \return void.
    */
    //## operation onCharacteristicChanged()
    virtual void onCharacteristicChanged();
    
    ////    Relations and components    ////

private :

    WebCore::IMediaPlayerClient& m_rMediaPlayerClient;		//## link m_rMediaPlayerClient
    
    QNetworkAccessManager* m_pNetworkAccessManager;		//## link m_pNetworkAccessManager
    
    QObject* m_pParentFrame;		//## link m_pParentFrame
};

inline QObject* QMediaPlayerClient::getParentFrame() const
{
    //#[ operation getParentFrame() const
    return m_pParentFrame;
    //#]
}

inline QNetworkAccessManager* QMediaPlayerClient::getNetworkAccessManager() const
{
    //#[ operation getNetworkAccessManager() const
    return m_pNetworkAccessManager;
    //#]
}

#endif
/*********************************************************************
	File Path	: generated/QWebKit/QMediaPlayerClient.h
*********************************************************************/
