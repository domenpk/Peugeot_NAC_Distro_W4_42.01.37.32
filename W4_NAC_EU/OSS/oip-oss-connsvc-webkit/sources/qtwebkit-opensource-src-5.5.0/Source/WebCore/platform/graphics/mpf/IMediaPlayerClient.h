/**
* @file    
*          IMediaPlayerClient.h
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
*          IMediaPlayerClient
* @par SW-Package:
*          WebCore::IMediaPlayerClient 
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


#ifndef CVTO_IMediaPlayerClient_H
#define CVTO_IMediaPlayerClient_H

namespace WebCore
{
    //## operation getParentFrame() const
    class Frame;
    
    //## operation getOwningElement() const
    class HTMLMediaElement;
    
    //## package connSubsystemSoftware::oss::qt::QtWebKit::WebCore::mpf
    
    //## class IMediaPlayerClient
    /*!
    * 
    */
    class IMediaPlayerClient
    {
    protected :
    
        /*!
        *   
          
        * \return .
        */
        //## operation IMediaPlayerClient()
        explicit inline IMediaPlayerClient()
        {
            //#[ operation IMediaPlayerClient()
            //#]
        }
        
        /*!
        *   
          
        * \return void.
        */
        //## operation ~IMediaPlayerClient()
        inline virtual ~IMediaPlayerClient()
        {
            //#[ operation ~IMediaPlayerClient()
            //#]
        }
    
    public :
    
        /*!
        * Returns frame, that owns the media element.  
          
        * \return WebCore::Frame*.
        */
        //## operation getParentFrame() const
        virtual Frame* getParentFrame() const = 0;

        /*!
        *   
          
        * \return WebCore::HTMLMediaElement*.
        */
        //## operation getOwningElement() const
        virtual HTMLMediaElement* getOwningElement() const = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onReadyStateChanged()
        virtual void onReadyStateChanged() = 0;
        
        /*!
        *   
        * \param double a_fVolume [In]   
        * \return void.
        */
        //## operation onVolumeChanged(double)
        virtual void onVolumeChanged(double a_fVolume) = 0;
        
        /*!
        *   
        * \param bool a_fMuted [In]   
        * \return void.
        */
        //## operation onMuteChanged(bool)
        virtual void onMuteChanged(bool a_fMuted) = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onCharacteristicChanged()
        virtual void onCharacteristicChanged() = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onTimeChanged()
        virtual void onTimeChanged() = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onSizeChanged()
        virtual void onSizeChanged() = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onDurationChanged()
        virtual void onDurationChanged() = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onRateChanged()
        virtual void onRateChanged() = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onPlaybackStateChanged()
        virtual void onPlaybackStateChanged() = 0;
        
        /*!
        *   
          
        * \return void.
        */
        //## operation onNetworkStateChanged()
        virtual void onNetworkStateChanged() = 0;
    };
}

#endif
/*********************************************************************
	File Path	: generated/QWebCore/IMediaPlayerClient.h
*********************************************************************/
