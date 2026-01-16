#include "copyright.h"

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "post.h"

#define TEMPO NetworkTime * 5
#define TIMERECHECK NetworkTime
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
class Protocol {
    public :
        /**
         * 
         */
        Protocol(NetworkAddress netAddr, int reliability, int nbBoxes);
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
        void Receive(int box, ProtocolHeader *protHdr, MailHeader *mailHdr, PacketHeader *pktHdr, char *data) ;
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
        int GetAckNum();

        NetworkAddress getDebugNetAddr();

    private :
        /**
         * 
         */
        void SendAck(PacketHeader pktHdr, ProtocolHeader protHdr, MailHeader mailHdr);
        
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
        Semaphore *checkAck;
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
        NetworkAddress debugNetAddr;

};


#endif
