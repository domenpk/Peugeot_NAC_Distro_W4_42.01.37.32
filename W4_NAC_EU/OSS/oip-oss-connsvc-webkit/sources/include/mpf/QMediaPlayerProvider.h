/**
* @file    
*          QMediaPlayerProvider.h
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
*          QMediaPlayerProvider
* @par SW-Package:
*          QMediaPlayerProvider 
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


#ifndef CVTO_QMediaPlayerProvider_H
#define CVTO_QMediaPlayerProvider_H

#include "qwebkitglobal.h"

//## dependency QMediaPlayerClient
#include "QMediaPlayerClient.h"
//## class QMediaPlayerFactory
class QMediaPlayerFactory;

//## link m_pMediaPlayerProviderPrivate
class QMediaPlayerProviderPrivate;

//## operation createPlatformMediaPlayer(QMediaPlayerClient)
class QPlatformMediaPlayer;

//## operation supportsType(QString,QString,QString)
class QString;

//## operation getSupportedTypes(QStringList)
class QStringList;

//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QMediaPlayerProvider
/*!
* 
*/
class QWEBKIT_EXPORT QMediaPlayerProvider
{
public :

    /*!
    * 
    */
    //## type SupportsType
    enum SupportsType
    {
        IsNotSupported,
        IsSupported,
        MayBeSupported
    };
    
    ////    Friends    ////
    
    friend class QMediaPlayerFactory;
    
    friend class QMediaPlayerProviderPrivate;
    
    /*!
    *   
      
    * \return void.
    */
    //## auto_generated
    virtual ~QMediaPlayerProvider();

protected :

    /*!
    *   
      
    * \return .
    */
    //## operation QMediaPlayerProvider()
    QMediaPlayerProvider();

public :

    /*!
    *   
    * \param QMediaPlayerClient* a_pMediaPayerClient [In]   
    * \return QPlatformMediaPlayer*.
    */
    //## operation createPlatformMediaPlayer(QMediaPlayerClient)
    virtual QPlatformMediaPlayer* createPlatformMediaPlayer(QMediaPlayerClient* a_pMediaPayerClient) = 0;
    
    /*!
    *   
    * \param QPlatformMediaPlayer* a_pPlatformMediaPlayer [In]   
    * \return void.
    */
    //## operation destroyPlatformMediaPlayer(QPlatformMediaPlayer)
    virtual void destroyPlatformMediaPlayer(QPlatformMediaPlayer* a_pPlatformMediaPlayer) = 0;
    
    /*!
    *   
    * \param QStringList& a_roSupportedTypes [InOut]   
    * \return void.
    */
    //## operation getSupportedTypes(QStringList)
    virtual void getSupportedTypes(QStringList& a_roSupportedTypes) = 0;
    
    /*!
    *   
    * \param const QString& a_strMediaType [In] 
    * \param const QString& a_strMediaCodecs [In] 
    * \param const QString& a_roUrl [In]   
    * \return QMediaPlayerProvider::SupportsType.
    */
    //## operation supportsType(QString,QString,QString)
    virtual SupportsType supportsType(const QString& a_strMediaType, const QString& a_strMediaCodecs, const QString& a_roUrl) = 0;
    
    ////    Relations and components    ////

private :

    QMediaPlayerProviderPrivate* m_pMediaPlayerProviderPrivate;		//## link m_pMediaPlayerProviderPrivate
};

#endif
/*********************************************************************
	File Path	: generated/QWebKit/QMediaPlayerProvider.h
*********************************************************************/
