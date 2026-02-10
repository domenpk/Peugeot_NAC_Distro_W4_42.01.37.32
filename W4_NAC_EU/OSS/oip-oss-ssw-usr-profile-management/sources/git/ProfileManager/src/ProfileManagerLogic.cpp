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
*   2016-03-04      uid65835     Limitation of number of seats 
*   2015-10-16      uid65835     Simplify Profile Manager; increase error tolerance
*   2015-07-21      uid65835     Fix GENIVI handling in case of the same user is set twice
*   2015-05-11      uid65835     Increase the timeout value until all clients handled to 10 sec
*   2015-04-16      uid65835     Return a result in the functions setUser() and unsetUser()
*   2015-04-09      uid65835     Fix HandleCorruptClients: Send stopped-/synch-msg for the correct client, change log levels
*   2015-03-24      uid65835     Fix handling for corrupt clients, adapt to dependency levels
*   2015-03-11      uid65835     Add handling for corrupt clients
*   2015-02-10      uid65835     Fill function userUser(), fix synchronisation problem
*   2015-01-27      uid65835     Decrease timeout for all users have confirmed to 5 sec (OvipRbt#25765)
*   2014-11-12      uid65835     Make availabe as Open Source again
*   2014-07-31      uid65835     Fix Klocwork issue
*   2014-06-24      uid65835     Use CLOCK_MONOTONIC for conditional wait
*   2014-02-24      uid65835     Make SetUser()/UnsetUser() synchron
*   2013-10-10      uid65835     Initialization of member variables before usage in GENIVI code
*   2013-06-24      uid65411     First usage
*
****************************************************************/

#include <time.h>
#include <pthread.h>
#include "ProfileManagerLogic.h"
#include <stdlib.h>
#include <fstream>
#include <errno.h>

#define WAIT_SEC_USER_CONFIRMED 10
#define PRF_MGR_LOGIC_VERS "ProfileManagerLogic 4.1.0.0"

using namespace std;

uint64_t const ProfileManagerLogic::checksumKey = static_cast<uint64_t>(rand()); // Stupid one time pad for one life cycle

//externalSession bytes 0x cs cs is is ci ci si si
//legend: cs=checksum, is=internal session, ci = clientId, si = seatId


short ProfileManagerLogic::calcChecksum(uint64_t externalSession)
{
   unsigned short retVal = 0xffffU; // Invalid checksum
   if (externalSession <= 0xffffffffffffULL) {
      // "Calculate" checksum by simply XOR with key, then mod 0xfffe and add 1 to avoid result 0
      // Hence checksum value will be between 0 and 0xff excluding both boundaries
      retVal = ((externalSession ^ checksumKey) % 0xfffeU) + 1;
   }
   return (short)retVal;
}


bool ProfileManagerLogic::checksumValid(uint64_t value)
{
   bool bRet = false;
   const short calculatedChecksum = calcChecksum(value & 0xffffffffffffULL);
   if (calculatedChecksum == static_cast<short>(value >> 48)) {
      bRet = true;
   }
   return bRet;
}


uint64_t ProfileManagerLogic::getExternalSession(int internalSession, int clientId, unsigned int seatId)
{
   uint64_t session = ((uint64_t)internalSession & (uint64_t)0xffffU) << 32 | (clientId & 0xffffU) << 16 | (seatId & 0xffffU);
   session = session | ((uint64_t)calcChecksum(session) << 48);
   return session;
}


int ProfileManagerLogic::getClientId(uint64_t externalSession)
{
   return (int)(externalSession >> 16) & 0xffffU;
}


int ProfileManagerLogic::getInternalSession(uint64_t externalSession)
{
   return (int)(externalSession >> 32) & 0xffffU;
}


unsigned int ProfileManagerLogic::getSeatId(uint64_t externalSession)
{
   return (unsigned int)(externalSession & 0xffffU);
}


ProfileManagerLogic::ProfileManagerLogic(ProfileManagerLog& Log, CommonApiProfileManagerIntf& clientSend)
: mCfg(0)
, mSeats(0)
, mNumOfSeats(-1)
, mInternalSession(0)
, mLog(&Log)
, mClientSend(&clientSend)
, mCtrlConsumer(0)
, mIndicateObservation(false)
, mObserveCompletion(false)
,mObservedProcStatus(eProcUndefined)
{
	mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, PRF_MGR_LOGIC_VERS);
	(void)pthread_condattr_init(&mCondUserAttr);
	(void)pthread_condattr_setclock(&mCondUserAttr, CLOCK_MONOTONIC);
	(void)pthread_cond_init(&mCondUser, &mCondUserAttr);
	(void)pthread_mutex_init(&mMutexUser,NULL);
	(void)pthread_mutex_init(&mMutexClient, NULL);
	(void)pthread_mutex_init(&mMutexSeat, NULL);
}


void ProfileManagerLogic::readCfgFromFile()
{
    mCfg = new CProfileManagerCfg();
    fstream cfgFile;
#ifdef PRF_MGR_CONFIG_FILE
    cfgFile.open(PRF_MGR_CONFIG_FILE, ios::in | ios::binary);
    if (cfgFile.is_open() == true)
    {
        unsigned int ConfVersion;
        unsigned int numOfCfgs;
        cfgFile.read((char*)&ConfVersion, sizeof(unsigned int));
        cfgFile.read((char*)&(mCfg->mDefaultDepLevel), sizeof(int));
        cfgFile.read((char*)&(mCfg->mDefaultTimeOutMs), sizeof(unsigned int));
        cfgFile.read((char*)&(mCfg->mNumOfSeats), sizeof(unsigned int));
        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager::readCfgFromFile(): DefaultDepLevel=", mCfg->mDefaultDepLevel);
        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager::readCfgFromFile(): NofSeatsConfigured=", mCfg->mNumOfSeats);
        cfgFile.read((char*)&numOfCfgs, sizeof(unsigned int));
        for (unsigned int i = 0; i < numOfCfgs; i++)
        {
            CProfileManagerCfg::ClientCfg ccfg;
            unsigned int nameLen;
            cfgFile.read((char*)&nameLen, sizeof(unsigned int));
            char name[nameLen+1];
            name[nameLen] = 0;
            cfgFile.read(name, nameLen);
            ccfg.mAppName = name;
            cfgFile.read((char*)&(ccfg.mSeatId), sizeof(unsigned int));
            cfgFile.read((char*)&(ccfg.mDepLevel), sizeof(int));
            cfgFile.read((char*)&(ccfg.mTimeOutMs), sizeof(int));
            mCfg->mClientCfgs.push_back(ccfg);
        }
        cfgFile.close();
    }
    else
    {
    mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: No config file!");
    }
#else
    mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager::readCfgFromFile(): Config file not configured!");
#endif

}


void ProfileManagerLogic::registerMe(CProfileManagerCtrlConsumer& consumer, CProfileManagerCfg* const cfg)
{
    mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::registerMe");

    mCtrlConsumer = &consumer;
    mCfg = cfg;
    if (mCfg == 0) {
        readCfgFromFile();
    }
    mNumOfSeats = mCfg->mNumOfSeats;
    if (mNumOfSeats > 0)
    {
        if (mNumOfSeats > PROFILEMANGERLOGIC_MAX_NOF_SEATS)
        {
            mLog->LogInt(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManagerLogic::registerMe: Too much seats configured - reduce to ", PROFILEMANGERLOGIC_MAX_NOF_SEATS) ;
            mNumOfSeats = PROFILEMANGERLOGIC_MAX_NOF_SEATS;
        }
        mSeats = new Seat[mNumOfSeats];
        for (unsigned int seatIt = 0; seatIt < (unsigned int)mNumOfSeats; seatIt++) {
            Seat* s = &(mSeats[seatIt]);
            s->mSeatId = seatIt;
            s->mUserId = -1;
            s->mNextUserId = -1;
            s->mDepLevelIndex = 0;
            s->mStatus = eNoUser;
            s->mInternalSession = 0;
        }
    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: No seats configured!");
    }

    (void)pthread_mutex_lock(&mMutexClient);
    for (vector<CProfileManagerCfg::ClientCfg>::iterator cfgIt = mCfg->mClientCfgs.begin(); cfgIt != mCfg->mClientCfgs.end(); cfgIt++) {
        const int32_t depLevel = (*cfgIt).mDepLevel;
        if (depLevel >= 0) {
            bool inserted = false;
            vector<int32_t>::iterator depIt = mDepLevels.begin();
            for (; depIt != mDepLevels.end(); depIt++) {
                if (*depIt == depLevel) {
                    inserted = true;
                    break;
                } else if (*depIt > depLevel) {
                    inserted = true;
                    (void)mDepLevels.insert(depIt, depLevel);
                    break;
                }
            }
            if (!inserted) {
                mDepLevels.push_back(depLevel);
            }
        }
    }
    (void)pthread_mutex_unlock(&mMutexClient);
}


/**
 * Overloaded function for identification plugins to call to set a new user. Currently not thread safe!
 * @param seatId ID of seat where new user was detected.
 * @param userId Id of user that was detected on given seat.
 */
bool ProfileManagerLogic::setUser(u_int32_t seatId, u_int32_t userId)
{
    int RetVal = 0;
    bool ClientsHandledInTime = true;


    if ((mNumOfSeats > 0) && (seatId < (u_int32_t)mNumOfSeats))
    {
        unsigned int NofDetectedMsgSent = 0;
        unsigned int NofStopMsgSent = 0;

        Seat* s = &(mSeats[seatId]);
        s->mNextUserId = userId;

        if (s->mStatus != eNoUser) {
            mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: setUser() Set eStopping for seat", seatId);
	    s->mStatus = eStopping;
        }

        s->mInternalSession++;
        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::setUser() increased internal session to ", s->mInternalSession);

        (void)pthread_mutex_lock(&mMutexUser);

        /* Indicate that the handling of stopped/confirmed msgs has to be observed */
        mIndicateObservation = true;

        NofStopMsgSent = sendStop(seatId, -1);

        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: setUser() NofStopMsgSent=", NofStopMsgSent);

        /* Start sending of detected msgs from here only if no stop-msgs have been sent */
        if (NofStopMsgSent == 0)
        {
             if (checkNextUserPending(*s))
            {
                /* Do not interrupt sending of detected messages and setting of the state */
                pthread_mutex_lock(&mMutexSeat);

                NofDetectedMsgSent = sendDetected(seatId, -1);

                if (NofDetectedMsgSent == 0)
                {   
                    mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: setUser() Set eUser");
                    s->mStatus = eUser;
                }

                pthread_mutex_unlock(&mMutexSeat);
            }
        }

        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: setUser() NofDetectedMsgSent=", NofDetectedMsgSent);
        
        /* Any Stop  Msg sent */
        if (mObserveCompletion == true)
        {
            /* Wait for completion of this operation: The operation is complete after all
                * SynchronizedUser-Msgs have been sent.
            */
            struct timespec Waitsec = {0,0};                
            mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: setUser() Now wait for signal ...");
            (void)clock_gettime(CLOCK_MONOTONIC, &Waitsec);
            Waitsec.tv_sec += WAIT_SEC_USER_CONFIRMED;
            RetVal = pthread_cond_timedwait(&mCondUser, &mMutexUser, &Waitsec);
            mObserveCompletion = false;
            if (RetVal != 0)
            {
                ClientsHandledInTime = false;
                if (RetVal == ETIMEDOUT)
                {
                    mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: setUser(): TIMEOUT occured ");

                    /* Time interval has elapsed - error handling */
                    HandleCorruptClient(seatId);
                }
                else
                {    						
                    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: setUser() pthread_cond_timedwait() returns error:", RetVal);
                }
            }
        }

        mIndicateObservation = false;

        (void)pthread_mutex_unlock(&mMutexUser);

    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: setUser() SeatId not configured!!");
    }
    mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: setUser() finished.");

    return(ClientsHandledInTime);
}

bool ProfileManagerLogic::unsetUser(u_int32_t seatId)
{
    int RetVal = 0;
    bool ClientsHandledInTime = true;

    if ((mNumOfSeats > 0) && (seatId < (u_int32_t)mNumOfSeats))
    {
        unsigned int NofStopMsgSent = 0;

        Seat* s = &(mSeats[seatId]);
        /* Set NextUserId to invalid show that there is no User pending */
        s->mNextUserId = -1;

        if (s->mStatus != eNoUser){
            mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: unsetUser() Set eStopping for Seat", seatId);
            s->mStatus = eStopping;
        }

        s->mInternalSession++;
        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::unsetUser() increased internal session to ", s->mInternalSession);

        (void)pthread_mutex_lock(&mMutexUser);

        /* Indicate that the handling of stopped msgs has to be observed */
        mIndicateObservation = true;

        NofStopMsgSent = sendStop(seatId, -1);

        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: unsetUser() NofStopMsgSent=", NofStopMsgSent);
        /* Any Stop Msg sent */
        if (mObserveCompletion == true)
        {
            /* Wait for completion of this operation: The operation is complete after all
             * clients have sent the stopped msg.
            */
            struct timespec Waitsec = {0,0};
            mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: unsetUser() Stop msgs sent - Now wait for signal ...");
            (void)clock_gettime(CLOCK_MONOTONIC, &Waitsec);
            Waitsec.tv_sec += WAIT_SEC_USER_CONFIRMED;
            RetVal = pthread_cond_timedwait(&mCondUser, &mMutexUser, &Waitsec);
            mObserveCompletion = false;
            if (RetVal != 0)
            {
                ClientsHandledInTime = false;
                if (RetVal == ETIMEDOUT)
                {
                    mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: unsetUser() TIMEOUT occured");

                    /* Time interval has elapsed - error handling */
                    HandleCorruptClient(seatId);
                }
                else
                {
                        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: unsetUser() pthread_cond_timedwait() returns error:", RetVal);
                }
            }
        }
        else
        {
            mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: unsetUser() finished.");
        }

        /* Set seat state anyway - independend  from the response of all users */
        mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: unsetUser() Set eNoUser");
        s->mStatus = eNoUser;

        mIndicateObservation = false;

        (void)pthread_mutex_unlock(&mMutexUser);

    }
    else
    {
       mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: unsetUser() SeatId not configured!!");
    }
     mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: unsetUser() finished.");

    return(ClientsHandledInTime);
}


void ProfileManagerLogic::timeOutAction(uint64_t timeOutSessionId, ETimeOutAction timeOutAction){
   //TBD
}


ProfileManagerLogic::~ProfileManagerLogic()
{
    (void)pthread_cond_destroy(&mCondUser);
    (void)pthread_condattr_destroy(&mCondUserAttr);
    (void)pthread_mutex_destroy(&mMutexUser);
    (void)pthread_mutex_destroy(&mMutexClient);
    (void)pthread_mutex_destroy(&mMutexSeat);
}


/**
 * Returns true if each client of the given seat and dependency level has the expected client state
 * @param clientStatus  expected state
 * @param s             seat to be examined
 * @param depLevel      only examine clients belonging to this dependency level, not evaluated
 * @return              false: There exist a client, which matches the dependency level, that differs from the expected state
 */
bool ProfileManagerLogic::checkStatus(EClientStatus clientState, Seat const &s, int depLevel)
{
	bool fExpectedState = true;
   (void)pthread_mutex_lock(&mMutexClient);
   vector<ProfileManagerClient>::const_iterator clientIt = s.mClientList.begin();
   while ((clientIt != s.mClientList.end()) &&(fExpectedState == true))
   {
	   ProfileManagerClient const * const c = &(*clientIt);
	   if ( (c->mClientCurrentStatus != eNotRegistered)  &&
		     ((c->mClientCurrentStatus != clientState) || (c->mCurrentInternalSession != s.mInternalSession)))
	   {
		   fExpectedState = false;
	   }
	   else
	   {
		   clientIt++;
	   }
   }
   (void)pthread_mutex_unlock(&mMutexClient);
   return(fExpectedState);
}


/**
 * Construct external Session for given seat and client
 * @return Session as seen in ProfileManager.fidl
 */
uint64_t ProfileManagerLogic::getExternalSession(Seat const &seat, ProfileManagerClient const &client) {
   return getExternalSession(seat.mInternalSession, client.mClientId, seat.mSeatId);
}


/**
 * Send a sync signal to all registered clients for a given seat
 * @param seatId  Seat for which to send signal
 * @return Number of signals send
 */
int ProfileManagerLogic::sendSync(unsigned int seatId)
{
    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic::sendSync()", seatId);
    int numOfSendMsgs = 0;
    u_int8_t ubSessionId[8];

    if ((mNumOfSeats > 0) && (seatId < (unsigned int)mNumOfSeats))
    {
        Seat* const s = &(mSeats[seatId]);
        (void)pthread_mutex_lock(&mMutexClient);
        vector<ProfileManagerClient>::iterator clientIt;
        for (clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
        {
            ProfileManagerClient * c = &(*clientIt);
            if ((c->mClientCurrentStatus != eNotRegistered) )
            {
                longToStr(getExternalSession(*s, *c),ubSessionId)
                mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "Send Sync Msg to ", c->mClientSelector);
                mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "Send Sync Msg to ExternalSession", ubSessionId, 8);
                mClientSend->sendSynchronizedUser(c->mClientSelector, seatId, s->mUserId, getExternalSession(*s, *c));
                c->mClientCurrentStatus = eSynced;
                numOfSendMsgs++;
            }
        }
        (void)pthread_mutex_unlock(&mMutexClient);
    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: SeatId not configured!!");
    }
    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendSync returns NofSyncMsgsSent=", numOfSendMsgs);
    return numOfSendMsgs;
}


/**
 * Send a detected signal to all registered client for the given seat and dependency Level
 * @param seatId
 * @param depLevel, not evaluated for sending detected
 * @return Number if signals send
 */
unsigned int ProfileManagerLogic::sendDetected(unsigned int seatId, int depLevel)
{
   mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendDetected()", seatId);
   unsigned int numOfSendMsgs = 0;
   u_int8_t ubSessionId[8];

    if ((mNumOfSeats > 0) && (seatId < (unsigned int)mNumOfSeats))
    {
        Seat* s = &(mSeats[seatId]);

        mCtrlConsumer->onStateChangeStart(s->mUserId, seatId, depLevel, CProfileManagerCtrlConsumer::eConfirm, s->mInternalSession);

        (void)pthread_mutex_lock(&mMutexClient);
        vector<ProfileManagerClient>::iterator clientIt;
        for (clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
        {
            ProfileManagerClient * c = &(*clientIt);
            if (c->mClientCurrentStatus != eNotRegistered)
            {       
                longToStr(getExternalSession(*s, *c),ubSessionId)
                mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager::sendDetected(): Send Detected Msg to", c->mClientSelector);
                mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager::sendDetected(): Send Detected Msg to ExternalSession=", ubSessionId, 8);

                mClientSend->sendDetectedUser(c->mClientSelector, seatId, s->mUserId, getExternalSession(*s, *c));
                c->mClientCurrentStatus = eDetected;
                c->mCurrentInternalSession = s->mInternalSession;
                mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager::sendDetected(): Set mCurrentInternalSession to", c->mCurrentInternalSession);
                
                numOfSendMsgs++;
                /* Mark: Wait for completion if required*/
                if (mIndicateObservation)
                {
                    mObserveCompletion = true;
                }
            }
        }
        (void)pthread_mutex_unlock(&mMutexClient);

        mCtrlConsumer->onStateChangeStop(s->mUserId, seatId, depLevel, CProfileManagerCtrlConsumer::eConfirm, s->mInternalSession);
    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: SeatId not configured!");
    }
    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendDetected() returns NofDetectedMsgsSent=", numOfSendMsgs);
    return numOfSendMsgs;
}


/**
 * Send a stop signal to all registered client for the given seat and dependency Level
 * @param seatId
 * @param depLevel, not evaluated for sending stop
 * @return Number if signals send
 */
unsigned int ProfileManagerLogic::sendStop(unsigned int seatId, int depLevel)
{
   mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendStop()", seatId);

    unsigned int numOfSendMsgs = 0;
    u_int8_t ubSessionId[8];

    if ((mNumOfSeats > 0) && (seatId < (unsigned int)mNumOfSeats))
    {
        Seat* s = &(mSeats[seatId]);

        mCtrlConsumer->onStateChangeStart(s->mUserId, seatId, depLevel, CProfileManagerCtrlConsumer::eStopped, s->mInternalSession);
        (void)pthread_mutex_lock(&mMutexClient);
        vector<ProfileManagerClient>::iterator clientIt;
        for (clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
        {
            ProfileManagerClient * c = &(*clientIt);
            if (c->mClientCurrentStatus != eNotRegistered)
            {
                /* In case of the next session the stop msg must be sent anyway */
                if ((c->mCurrentInternalSession < s->mInternalSession) || 
                    ((c->mClientCurrentStatus != eStop) && (c->mClientCurrentStatus != eStopped)))
                {
                    longToStr(getExternalSession(*s, *c),ubSessionId)
                    mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager::sendStop(): Send Stop msg to ", c->mClientSelector);
                    mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager::sendStop(): Send Stop msg to ExternalSession=", ubSessionId, 8);
                    mClientSend->sendStop(c->mClientSelector, seatId, getExternalSession(*s, *c));
                    c->mClientCurrentStatus = eStop;
                    c->mCurrentInternalSession = s->mInternalSession;
                    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager::sendStop(): Set mCurrentInternalSession to ", c->mCurrentInternalSession);
                    numOfSendMsgs++;
                    /* Mark:  Wait for stop msgs if required */
                    if (mIndicateObservation == true)
                    {
                        mObserveCompletion= true;
                    }
                }
                else
                {
                    mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendStop(): No Stop Msg sent - already sent");
                }
            }
            else
            {
                mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendStop(): No Stop Msg sent - Client not registered");
            }
        }
        (void)pthread_mutex_unlock(&mMutexClient);

        if (numOfSendMsgs == 0 )
        {
            mCtrlConsumer->onStateChangeStop(s->mUserId, seatId, depLevel, CProfileManagerCtrlConsumer::eStopped, s->mInternalSession);
        }
    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: SeatId not configured!");
    }
    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::sendStop returns NofStoppedMsgsSent=", numOfSendMsgs);
    return numOfSendMsgs;
}


/**
 * triggers logic due to client registration
 * @param clientSelector   Connection Id used to address the client later via given IPC mechanism
 * @param appID            String identifier (unique per seat), that is needed to find the correct client configuration
 * @param seatID           Seat to register onto
 */
void ProfileManagerLogic::receiveRegister(ClientSelector clientSelector, std::string appID, unsigned int seatID)
{
    ProfileManagerClient* c = 0;

    if ((mNumOfSeats > 0) && (seatID < (unsigned int)mNumOfSeats))
    {
        Seat* s = &(mSeats[seatID]);

        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic::receiveRegister(): Register for SeatId=", seatID);
        mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, appID);

        // Check if client is already registered, or has been registered before on this seat
        (void)pthread_mutex_lock(&mMutexClient);
        for (vector<ProfileManagerClient>::iterator clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
        {
            ProfileManagerClient  * const foundClient = &(*clientIt);
            if (foundClient->mClientName.compare(appID) == 0)
            {
                c = foundClient;
                break;
            }
        }

        // If client was not yet registered, check what configuration needs to be applied
        if (c == 0)
        {
            CProfileManagerCfg::ClientCfg* cfgClient = 0;
            for (vector<CProfileManagerCfg::ClientCfg>::iterator cfgClientIt = mCfg->mClientCfgs.begin(); cfgClientIt != mCfg->mClientCfgs.end(); cfgClientIt++)
            {
                CProfileManagerCfg::ClientCfg * const foundClient = &(*cfgClientIt);
                if ((foundClient->mSeatId == seatID) && foundClient->mAppName.compare(appID) == 0)
                {
                    cfgClient = foundClient;
                    break;
                }
            }
            ProfileManagerClient newClient;
            newClient.mClientCurrentStatus = eStopped;
            if (cfgClient == 0)
            {
                newClient.mClientDepLevel = -1;
            }
            else
            {
                newClient.mClientDepLevel = cfgClient->mDepLevel;
            }
            newClient.mClientId = s->mClientList.size();
            newClient.mClientName = appID;
            newClient.mClientSelector = clientSelector;
            newClient.mCurrentInternalSession = -1;
            mLog->LogStr(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic::receiveRegister(): Register Client", newClient.mClientName);
            mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "with  ClientId=", newClient.mClientId);
            mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "for Seat=", seatID);

            s->mClientList.push_back(newClient);
            c = &(s->mClientList.back());
        }

        // Check if the seat currently has an active user, or is in the process of having an active user
        // If yes send detected signal to client (adhering to dependency level).
        c->mCurrentInternalSession = s->mInternalSession;
        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveRegister(): Set mCurrentInternalSession to ", c->mCurrentInternalSession);
        if (((s->mStatus == eStarting) || (s->mStatus == eUser)))
        {
            if (c->mClientDepLevel > -1)
            {
                mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: Client with dependencies registered while user is active!");
            }
            mClientSend->sendDetectedUser(c->mClientSelector, seatID, s->mUserId, getExternalSession(*s, *c));
            c->mClientCurrentStatus = eDetected;
        }
        (void)pthread_mutex_unlock(&mMutexClient);

        mCtrlConsumer->onClientRegister(seatID, appID);
    }
    else
    {
    mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: SeatId not configured!");
    }
}


/**
 * triggers logic due to client unregestering
 * @param clientSelector   Connection Id used to address the client later via given IPC mechanism
 * @param appID            String identifier (unique per seat), that is needed to find the correct client configuration
 * @param seatID           Seat to unregister from
 */
void ProfileManagerLogic::receiveUnregister(ClientSelector clientSelector, std::string appID, unsigned int seatID)
{
    if ((mNumOfSeats > 0) && (seatID < (unsigned int)mNumOfSeats))
    {
        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic::receiveUnregister(): Unregister for SeatId=", seatID);
        mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, appID);

        Seat* s = &(mSeats[seatID]);
        // Check if client is already registered, or has been registered before on this seat
        (void)pthread_mutex_lock(&mMutexClient);
        for (vector<ProfileManagerClient>::iterator clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
        {
            ProfileManagerClient * foundClient = &(*clientIt);
            if (foundClient->mClientName.compare(appID) == 0)
            {
                foundClient->mClientCurrentStatus = eNotRegistered;
                mCtrlConsumer->onClientUnregister(seatID, appID);
            break;
            }
        }
        (void)pthread_mutex_unlock(&mMutexClient);
    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_WARNING, "ProfileManager: SeatId not configured!");
    }
}


/**
 * triggers logic due to received confirmation
 * @param externalSession
 */
void ProfileManagerLogic::receiveConfirm(uint64_t externalSession)
{
     u_int8_t ubSessionId[8];

    longToStr(externalSession,ubSessionId);
    mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): ExternalSession=", ubSessionId, 8);

    if (checksumValid(externalSession))
    {
        const int internalSession = getInternalSession(externalSession);
        const unsigned int seatId = getSeatId(externalSession);

        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): InternalSession=", internalSession);

        if ((mNumOfSeats > 0) && (seatId < (unsigned int )mNumOfSeats))
        {
            Seat* s = &(mSeats[seatId]);
            const int clientId = getClientId(externalSession);
            if ((clientId >= 0) && (clientId < (int)s->mClientList.size()))
            {
                if (mSeats[seatId].mInternalSession == internalSession)
                {
                    (void)pthread_mutex_lock(&mMutexClient);
                    // Check if confirmation is valid. 
                    ProfileManagerClient *c = &(s->mClientList[clientId]);
                    if (c->mCurrentInternalSession == internalSession)
                    {
                        if (c->mClientCurrentStatus == eDetected)
                        {
                            c->mClientCurrentStatus = eConfirmed;
                            (void)pthread_mutex_unlock(&mMutexClient);
                            if (checkStatus(eConfirmed, *s, c->mClientDepLevel))
                            {
                                mCtrlConsumer->onStateChangeStop(s->mUserId, seatId, c->mClientDepLevel, CProfileManagerCtrlConsumer::eConfirm, s->mInternalSession);
                            }
                        }
                        else
                        {
                            (void)pthread_mutex_unlock(&mMutexClient);
                        }
                    }
                    else
                    {
                        (void)pthread_mutex_unlock(&mMutexClient);

                        /* Client not up to date - Repeat sending of stop-msg */
                        mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Client session mismatch - Repeat Send Stop Msg to ", c->mClientSelector);
                        mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Client session mismatch -Repeat Send Stop Msg to ExternalSession=", ubSessionId, 8);
                        mClientSend->sendStop(c->mClientSelector, seatId, getExternalSession(*s, *c));
                        c->mClientCurrentStatus = eStop;
                    }
                    if (mIndicateObservation == true)
                    {
                        // If all clients have confirmed, send sync signal to clients. Special case (eUser): Clients which register
                        // during an active user and confirm the detected signal still should get a sync confirmation signal,
                        // other clients should not be affected
                        bool allConfirmed = true;
                        (void)pthread_mutex_lock(&mMutexSeat);
                        switch (s->mStatus)
                        {
                            case eStarting:
                                mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): eStarting");
                                (void)pthread_mutex_lock(&mMutexClient);
                                for (vector<ProfileManagerClient>::const_iterator clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
                                {
                                    ProfileManagerClient const * c = &(*clientIt);

                                    if ((c->mClientCurrentStatus != eNotRegistered) && 
                                        ((c->mClientCurrentStatus != eConfirmed) || (c->mCurrentInternalSession != s->mInternalSession)))
                                    {
                                        allConfirmed = false;
                                        break;
                                    }
                                }
                                (void)pthread_mutex_unlock(&mMutexClient);
                                if (allConfirmed)
                                {
                                    mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): All confirmed - Now send Sync");
                                    mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: receiveConfirm() Set eUser");
                                    s->mStatus = eUser;
                                    (void)sendSync(seatId);
                                }
                                break;
                            case eUser:
                                mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): eUser");
                                (void)pthread_mutex_lock(&mMutexClient);
                                c->mClientCurrentStatus = eSynced;

                                mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Now sendSynchronizedUser to", c->mClientSelector);
                                mClientSend->sendSynchronizedUser(c->mClientSelector, seatId, s->mUserId, getExternalSession(*s, *c));
                                (void)pthread_mutex_unlock(&mMutexClient);
                                break;
                            default:
                                break;
                        }
                        (void)pthread_mutex_unlock(&mMutexSeat);
                        if (mObserveCompletion == true)
                        {
                            /* Check if all SynchronizedUser Msgs have been sent */
                            bool allSynchronized  = true;
                            (void)pthread_mutex_lock(&mMutexClient);
                            mObservedProcStatus = eProcConfirmed;
                            for (vector<ProfileManagerClient>::const_iterator clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
                            {
                                ProfileManagerClient const * c = &(*clientIt);
                                if ((c->mClientCurrentStatus != eNotRegistered) && (c->mClientCurrentStatus != eSynced ))
                                {
                                    allSynchronized = false;
                                    break;
                                }
                            }
                            (void)pthread_mutex_unlock(&mMutexClient);
                            if (allSynchronized == true)
                            {
                                mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic::receiveConfirm: All users synchronized - send signal");

                                /* Processing finished - Signal */
                                (void)pthread_mutex_lock(&mMutexUser);
                                mObservedProcStatus = eProcUndefined;
                                (void)pthread_cond_signal(&mCondUser);
                                (void)pthread_mutex_unlock(&mMutexUser);
                            }
                        }
                    }
                    else
                    {
                        /* Handling of late confirm-msg */
                        (void)pthread_mutex_lock(&mMutexClient);
                        c->mClientCurrentStatus = eSynced;
                        mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Send Synchronized Msg to", c->mClientSelector);
                        mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Send Synchronized Msg to ExternalSession", ubSessionId, 8);
                        mClientSend->sendSynchronizedUser(c->mClientSelector, seatId, s->mUserId, getExternalSession(*s, *c));
                        (void)pthread_mutex_unlock(&mMutexClient);

                    }
                }
                else
                {
                    /* Client not up to date - Repeat sending of stop-msg */
                    ProfileManagerClient *c = &(s->mClientList[clientId]);
                    mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Seat session mismatch - Repeat Send Stop Msg to ", c->mClientSelector);
                    mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveConfirm(): Seat session mismatch -Repeat Send Stop Msg to ExternalSession=", ubSessionId, 8);
                    mClientSend->sendStop(c->mClientSelector, seatId, getExternalSession(*s, *c));
                    c->mClientCurrentStatus = eStop;
                }
            }
        }
    }
    else
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_ERROR, "ProfileManagerLogic::receiveConfirm: Wrong checksum");
    }
}


/**
 * triggers logic due to received stopped signal
 * @param externalSession
 */
void ProfileManagerLogic::receiveStopped(uint64_t externalSession)
{
    u_int8_t ubSessionId[8];

   longToStr(externalSession,ubSessionId);
   mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveStopped() ExternalSession=", ubSessionId, 8);

    if (checksumValid(externalSession))
    {
        const int internalSession = getInternalSession(externalSession);
        const unsigned int seatId = getSeatId(externalSession);

        mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveStopped() InternalSession=", internalSession);

        if ((mNumOfSeats > 0) && (seatId < (unsigned int)mNumOfSeats) && (mSeats[seatId].mInternalSession == internalSession)) {
            // Check if stopped is valid. For dependent clients, check if next dependency level shall be triggered
            Seat* s = &(mSeats[seatId]);
            const int clientId = getClientId(externalSession);

            if ((clientId >= 0) && ((unsigned int)clientId < s->mClientList.size()))
            {
                (void)pthread_mutex_lock(&mMutexClient);
                ProfileManagerClient *c = &(s->mClientList[getClientId(externalSession)]);
                if ((c->mCurrentInternalSession == internalSession) && (c->mClientCurrentStatus == eStop))
                {
                    c->mClientCurrentStatus = eStopped;
                    /* Send immediately the detected msg to the client - if required*/
                    // Check if a new user should be activated
                    if (checkNextUserPending(*s))
                    {
                        mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveStopped(): Send Detected Msg to", c->mClientSelector);
                        mLog->LogRaw(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::receiveStopped(): Send Detected Msg to ExternalSession=", ubSessionId, 8);

                        mCtrlConsumer->onStateChangeStart(s->mUserId, seatId, c->mClientDepLevel, CProfileManagerCtrlConsumer::eConfirm, s->mInternalSession);

                        mClientSend->sendDetectedUser(c->mClientSelector, seatId, s->mUserId, getExternalSession(*s, *c));
                        c->mClientCurrentStatus = eDetected;
                        c->mCurrentInternalSession = s->mInternalSession;

                        mCtrlConsumer->onStateChangeStop(s->mUserId, seatId, c->mClientDepLevel, CProfileManagerCtrlConsumer::eConfirm, s->mInternalSession);

                        /* Mark: Wait for completion if required*/
                        if (mIndicateObservation)
                        {
                            mObserveCompletion = true;
                        }
                    }

                    (void)pthread_mutex_unlock(&mMutexClient);
                    if (checkStatus(eStopped, *s, c->mClientDepLevel)) {
                        mCtrlConsumer->onStateChangeStop(s->mUserId, seatId, c->mClientDepLevel, CProfileManagerCtrlConsumer::eStopped, s->mInternalSession);
                    }
                }
                else
                {
                    (void)pthread_mutex_unlock(&mMutexClient);
                }

            }

            // Check if a new user should be activated
            if (!checkNextUserPending(*s))
            {
                /* No new user must be activated, but indicate that processing has finished, if necessary */
                if (mObserveCompletion== true)
                {
                    bool allStopped = true;
                    (void)pthread_mutex_lock(&mMutexClient);
                    mObservedProcStatus = eProcStopped;
                    for (vector<ProfileManagerClient>::const_iterator clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
                    {
                        ProfileManagerClient const * c = &(*clientIt);
                        if ((c->mClientCurrentStatus != eNotRegistered) && (c->mClientCurrentStatus != eStopped ))
                        {
                            allStopped = false;
                            break;
                        }
                    }
                    (void)pthread_mutex_unlock(&mMutexClient);
                    if (allStopped == true)
                    {
                        mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic::receiveStopped: No new user and all stopped - send signal");

                        (void)pthread_mutex_lock(&mMutexUser);
                        mObservedProcStatus = eProcUndefined;
                        (void)pthread_cond_signal(&mCondUser);
                        (void)pthread_mutex_unlock(&mMutexUser);
                    }
                }
            }
        }
   }
   else
   {
       mLog->Log64(PROFILEMANAGERLOG_LEVEL_ERROR, "ProfileManagerLogic::receiveStopped(): Wrong checksum, externalSession=", externalSession);
   }
}


/**
 * Returns true, if detected signals should send out, because a new user was detected.
 * @param s seat to examine if a new use was detected.
 * @return false: no new user was detected or stopping the previous is still active
 */
bool ProfileManagerLogic::checkNextUserPending(Seat &s)
{
bool fUserPending = true;

    /* Remove check of state to allow sending of stop- and detected- msg without wating */
    s.mUserId = s.mNextUserId;
    if (s.mNextUserId < 0)
    {
        mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: checkNextUserPending() Set eNoUser");
        s.mStatus = eNoUser;
        fUserPending = false;
    }
    else
    {
        if (s.mStatus < eStarting)
        {
            mLog->Log(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: checkNextUserPending() Set eStarting");
            s.mStatus = eStarting;                          
        }
    }
    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManagerLogic::checkNextUserPending() returns ", fUserPending);
    return(fUserPending);

}

bool ProfileManagerLogic::HandleCorruptClient(u_int32_t seatId)
{
    bool fClientHandled = false;
    Seat* s = &(mSeats[seatId]);
    ProfileManagerClient  * Client, *FoundClient;
    int RetVal = 0;
    
    mLog->LogInt(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: HandleCorruptClient() for seat=", seatId);

    (void)pthread_mutex_lock(&mMutexClient);
    for (vector<ProfileManagerClient>::iterator clientIt = s->mClientList.begin(); clientIt != s->mClientList.end(); clientIt++)
    {
        Client = &(*clientIt);
        if (Client->mClientCurrentStatus != eNotRegistered)
        {
            if (((mObservedProcStatus == eProcStopped) && (Client->mClientCurrentStatus < eStopped)) ||
            	((mObservedProcStatus == eProcConfirmed) && (Client->mClientCurrentStatus < eDetected)))
            {
                FoundClient = Client;
                fClientHandled = true;

                /* Call Timeout Callback function - not yet implementd */

                mLog->LogStr(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManagerLogic:HandleCorruptClient: Client did not respond in time:", Client->mClientName);
            }
            else
            {
                /* Send synchronized message to all clients that have confirmed */                        
                if ((Client->mClientCurrentStatus == eConfirmed) )
                {
                    mLog->LogStr(PROFILEMANAGERLOG_LEVEL_DBG, "ProfileManager: HandleCorruptClient():Send synchronize Msg to", Client->mClientSelector);

                    mClientSend->sendSynchronizedUser(Client->mClientSelector, seatId, s->mUserId, getExternalSession(*s, *Client));
                    Client->mClientCurrentStatus = eSynced;
                }

            }
	}
	(void)pthread_mutex_unlock(&mMutexClient);

    }
    mLog->Log(PROFILEMANAGERLOG_LEVEL_INFO, "ProfileManager: HandleCorruptClient() finished.");
    return(fClientHandled);
}

