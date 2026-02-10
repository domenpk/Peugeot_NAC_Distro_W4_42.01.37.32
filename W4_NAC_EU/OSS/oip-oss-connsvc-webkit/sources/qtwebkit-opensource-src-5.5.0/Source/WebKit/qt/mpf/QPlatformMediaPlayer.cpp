/**
* @file    
*          QPlatformMediaPlayer.cpp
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
*  Thu, 19, Jun 2014     uid66221       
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
#include "QPlatformMediaPlayer.h"
//## operation paint(QPainter,QRect)
#include "QtGui/qpainter.h"
//## link m_pPlatformMediaPlayerPrivate
#include "QPlatformMediaPlayerPrivate.h"
//## operation paint(QPainter,QRect)
#include "qrect.h"
//## operation naturalSize() const
#include "qsize.h"
//## operation load(QString)
#include "qstring.h"
//## package connSubsystemSoftware::oss::qt::QtWebKit::WebKit

//## class QPlatformMediaPlayer
QPlatformMediaPlayer::~QPlatformMediaPlayer()
{
    if(m_pPlatformMediaPlayerPrivate)
    {
        delete m_pPlatformMediaPlayerPrivate;
        m_pPlatformMediaPlayerPrivate = 0;
    }
}

QPlatformMediaPlayer::QPlatformMediaPlayer() : 
 m_pPlatformMediaPlayerPrivate(0)
{
    //#[ operation QPlatformMediaPlayer()
    m_pPlatformMediaPlayerPrivate = new QPlatformMediaPlayerPrivate(*this);
    //#]
}

/*********************************************************************
File Path	: generated/QWebKit/QPlatformMediaPlayer.cpp
*********************************************************************/
