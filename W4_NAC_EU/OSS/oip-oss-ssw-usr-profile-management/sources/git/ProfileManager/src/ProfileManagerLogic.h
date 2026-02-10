/*****************************************************************
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this file,
* You can obtain one at http://mozilla.org/MPL/2.0/.
* Copyright (c) 2012 Harman International Industries, Inc.
* All rights reserved
*
* Copyright (C) 2014 Continental Automotive Systems, Inc.
*
* Module-History (last 10 changes):
*     Date            Author          Reason
*   2016-03-03      uid65835     Limitation of the number of seats
*   2015-10-16      uid65835     Simplify Profile Manager
*   2015-05-11      uid65835     Make  variables volatile, which are used by 2 threads
*   2015-03-11      uid65835     Add handling for corrupt clients
*   2014-06-24      uid65835     Use CLOCK_MONOTONIC for conditional wait
*   2014-02-24      uid65835     Make SetUser()/UnsetUser() synchron
*   2013-10-10      uid65835     Initialization of member variables before usage in GENIVI code
*   2013-06-24      uid65411     First usage
*
****************************************************************/

#ifndef PROFILEMANAGERLOGIC_H_
#define PROFILEMANAGERLOGIC_H_

#define PROFILEMANGERLOGIC_UNCONFIRMED -2
#define PROFILEMANGERLOGIC_MAX_NOF_SEATS 16

#include <string>
#include <list>
#include <vector>

#include "CommonApi.h"
#include "ProfileManagerLog.h"
#include "CProfileManagerCfg.h"
#include "CProfileManagerCtrl.h"

#include "CommonApiProfileManagerIntf.h"

#define longToStr(d,b) { \
(static_cast<u_int8_t*>(b))[0] = static_cast<u_int8_t>((d) >>56 & 0xff); \
(static_cast<u_int8_t*>(b))[1] = static_cast<u_int8_t>((d) >> 48 & 0xff); \
(static_cast<u_int8_t*>(b))[2] = static_cast<u_int8_t>((d) >>  40 & 0xff); \
(static_cast<u_int8_t*>(b))[3] = static_cast<u_int8_t>((d) >> 32 & 0xff); \
(static_cast<u_int8_t*>(b))[4] = static_cast<u_int8_t>((d) >> 24 & 0xff); \
(static_cast<u_int8_t*>(b))[5] = static_cast<u_int8_t>((d) >> 16 & 0xff); \
(static_cast<u_int8_t*>(b))[6] = static_cast<u_int8_t>((d) >>  8 & 0xff); \
(static_cast<u_int8_t*>(b))[7] = static_cast<u_int8_t>((d) & 0xff);}

/**
 * This class holds the main state-machines & logic for registering and notifying clients.
 * It contains the setUser function which is called by the identifaction plugins, as well
 * as the functions for the ProfileManager.fidl interface.
 * Functions are not designed thread safe. If functions need to be called from
 * multiple threads (timer, plugins), it would be expected, that events trigger the functions,
 * rather than using a mutex.
 * Timeout behavior currently not part of POC
 */
class ProfileManagerLogic : public CProfileManagerCtrl {
private:

   /// Describes the expected state of the client.
   enum EClientStatus {
      eNotRegistered = 0, eStop = 1, eStopped = 2, eDetected = 3, eConfirmed = 4, eSynced = 5
   };

   /// Describes the expected state of a seat, eNoUser => eStarting => eUser => eStopping => eNoUser
   enum ESeatStatus {
      eNoUser = 0, eStopping = 1, eStarting = 2, eUser = 3
   };
   /* Describes the actual processing state of incoming signals */
   enum EProcessingStatus {
	   eProcUndefined = 0, eProcStopped = 1, eProcConfirmed = 3
   };

   /// Information needed for each client, that registered within current life-cycle
   struct ProfileManagerClient {
      ClientSelector mClientSelector;        ///< Address/ID needed to send messages to client
      unsigned int   mClientId;              ///< internally used ID of client
      std::string    mClientName;            ///< external and configuration identifcation of client
      volatile EClientStatus  mClientCurrentStatus;   ///< currently expected state of client
      int            mClientDepLevel;        ///< dependency level, found in configuration of client
      volatile int            mCurrentInternalSession;///< internal session, that client is expected to report on stopped/confirm calls
   };

   /// Information needed for each seat, according to defined numOfSeats on construction
   struct Seat {
      std::vector<ProfileManagerClient>   mClientList;      ///< List of clients registered during current life-cycle (will never shrink!)
      unsigned int                        mSeatId;          ///< internally used ID of seat
      volatile int                                 mUserId;          ///< currently set user, -1 if no uses is set
      volatile int                                 mNextUserId;      ///< next userId to be switched to equals mUserId, if no switch is scheduled
      int                                 mDepLevelIndex;   ///< current position of dependencylevel during switch
      volatile ESeatStatus                         mStatus;          ///< the seats state
      volatile int                                 mInternalSession; ///< current internal session of seat
   };

   static short         calcChecksum(uint64_t externalSession);
   static bool          checksumValid(uint64_t value);
   static uint64_t      getExternalSession(int internalSession, int clientId, unsigned int seatId);
   static int           getClientId(uint64_t externalSession);
   static int           getInternalSession(uint64_t externalSession);
   static unsigned int           getSeatId(uint64_t externalSession);

   void                 readCfgFromFile();
   uint64_t             getExternalSession(Seat const &seat, ProfileManagerClient const  &client);
   bool                 checkStatus(EClientStatus clientState, Seat  const &s, int depLevel);
   bool                 checkNextUserPending(Seat &s);
   bool                 checkReady2Sync(Seat const &s);
   int                  sendSync(unsigned int seatId);
   unsigned int  sendDetected(unsigned int seatId, int depLevel);
   unsigned int  sendStop(unsigned int seatId, int depLevel);
   bool          HandleCorruptClient(u_int32_t seatId);

   CProfileManagerCfg*               mCfg;
   Seat*                            mSeats;
   int                              mNumOfSeats;
   int                              mInternalSession;
   ProfileManagerLog*               mLog;
   CommonApiProfileManagerIntf*     mClientSend;
   CProfileManagerCtrlConsumer*     mCtrlConsumer;
   static uint64_t const            checksumKey;
   std::vector<int32_t>             mDepLevels;
   pthread_cond_t                   mCondUser;
   pthread_condattr_t               mCondUserAttr;
   pthread_mutex_t                  mMutexUser; /* Sychronize of User Set/Unset */
   pthread_mutex_t                  mMutexClient; /* Synchronize access to the client list of seat */
   pthread_mutex_t                  mMutexSeat; /* Synchronize the state of seat */
   volatile bool                          mIndicateObservation;
   volatile bool                          mObserveCompletion;
   volatile EProcessingStatus             mObservedProcStatus;  /* Actual processing status */

public:

   ProfileManagerLogic(ProfileManagerLog& Log, CommonApiProfileManagerIntf& clientSend);
   virtual ~ProfileManagerLogic();

   /**
    * Overrides the setUser function of the SetUserIntf
    * @param seatId  Id of seat, where user has been detected
    * @param userId  Id of user, that was detected on the given seat
    */

   //functions, that are triggered by clients, via for example  ProfileManage CommanAPI Stub implementation
   void receiveRegister(ClientSelector clientSelector, std::string appID,unsigned int seatID);
   void receiveUnregister(ClientSelector clientSelector, std::string appID, unsigned int seatID);
   void receiveConfirm(uint64_t externalSession);
   void receiveStopped(uint64_t externalSession);

   //functions exposed via the Ctrl interface
   virtual void registerMe(CProfileManagerCtrlConsumer& consumer, CProfileManagerCfg* const cfg = 0);
   virtual bool setUser(u_int32_t seatId, u_int32_t userId);
   virtual bool unsetUser(u_int32_t seatId);
   virtual void timeOutAction(uint64_t timeOutSessionId, ETimeOutAction timeOutAction);

};
#endif /* PROFILEMANAGERLOGIC_H_ */
