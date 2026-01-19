#include "copyright.h"

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "post.h"

#define TEMPO NetworkTime * 5
#define MAXREEMISIONS 5

/**
 * 
 */
class ProtocolHeader {
    public:
        int ackNum;
        int reemNum;
        unsigned length;
        bool ackReceived;
        bool startingPacket;
        bool endingPacket;
        bool ackPacket;
};


#define MaxProtocolPacketSize (MaxMailSize - sizeof(ProtocolHeader))

/**
 * 
 */
class ProtocolPacket {
    public:
        ProtocolPacket(ProtocolHeader protH, MailHeader mailH, PacketHeader pktH, const char *pData);

        ProtocolHeader protHdr;
        MailHeader mailHdr;
        PacketHeader pktHdr;
        char data[MaxProtocolPacketSize];
};

/**
 * 
 */
class ConnexionState {
    public :
        ConnexionState(bool connStart, bool connEsta, bool connStop, bool connEnd, bool connFail, NetworkAddress farAddr);

        bool connIsStarting;
        bool connEstablished;
        bool connFailed;
        bool connIsEnding;
        bool connEnded;
        NetworkAddress to;
};

/**
 * 
 */
class Protocol {
    public :
        /**
         * 
         */
        Protocol(NetworkAddress netAddr, NetworkAddress farAddr, int reliability, int nbBoxes);
        /**
         * 
         */
        ~Protocol();
        /**
         * 
         */
        void SeekNet();
        /**
         * 
         */
        void Receive(NetworkAddress farAddr, int box, ProtocolHeader *protHdr, MailHeader *mailHdr, PacketHeader *pktHdr, char *data) ;
        /**
         * 
         */
        void Send(int boxFrom, int boxTo, ProtocolHeader protHdr, MailHeader mailHdr, PacketHeader pktHdr, const char *data) ;
        /**
         * 
         */
        void CheckAck();
        /**
         * 
         */
        void EndConnection();
        /**
         * 
         */
        void StartConnection();
        /**
         * 
         */
        int GetAckNum();
        /**
         * 
         */
        void ShouldCheckAck();

    private :
        /**
         * 
         */
        void SendAck(PacketHeader pktHdr, ProtocolHeader protHdr, MailHeader mailHdr);
        /**
         * 
         */
        void SendStartingPacket();
        /**
         * 
         */
        void SendEndingPacket();
        
    private :
        /**
         * 
         */
        PostOffice* postOffice;
        /**
         * 
         */
        int waitTime;
        /**
         * 
         */
        Semaphore *waitTimeSem;
        /**
         * 
         */
        Semaphore *ackSem;
        /**
         * 
         */
        Semaphore *checkAckSem;
        /**
         * 
         */
        Semaphore *waitConnection;
        /**
         * 
         */
        ProtocolPacket *pendingPacket;
        /**
         * 
         */
        ProtocolPacket *pendingAckPacket;
        /**
         * 
         */
        ConnexionState *connState;
        /**
         * 
         */
        Lock *establishConnLock;
};


#endif
