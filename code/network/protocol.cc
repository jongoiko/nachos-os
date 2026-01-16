#include "protocol.h"
#include "copyright.h"
#include "thread.h"
#include "system.h"

static void SeekNetHelper (int arg) {Protocol *prot = (Protocol*) arg; prot->SeekNet();};
static void CheckAckHelper (int arg) {Protocol *prot= (Protocol *) arg; prot->CheckAck();};

ProtocolPacket::ProtocolPacket(ProtocolHeader protH, MailHeader mailH, PacketHeader pktH, const char *pData)
{
    protHdr = protH;
    mailHdr = mailH;
    pktHdr = pktH;
    bcopy(pData, data, protHdr.length);
}

Protocol::Protocol(NetworkAddress netAddr, int reliability, int nbBoxes) 
{
    waitTimeSem = new Semaphore("Wait time lock", 1);
    ackSem = new Semaphore("Acknowledgement semaphore, to block sending block", 0);
    checkAck = new Semaphore("Semaphore to check if we have an ACK to wait on", 0);
    postOffice = new PostOffice(netAddr, reliability, nbBoxes);
    waitTime = 0;

    pendingPacket = NULL;
    pendingAckPacket = NULL;

    debugNetAddr = netAddr;

    Thread *t = new Thread("Seek net worker");
    printf("Test : %p %p", t, currentThread);

    t->Fork(SeekNetHelper, (int)this);
}

Protocol::~Protocol() 
{
    delete waitTimeSem;
    delete postOffice;
    if (pendingPacket != NULL) {
        delete pendingPacket;
    }
    if (pendingAckPacket != NULL) {
        delete pendingAckPacket;
    }
}

void Protocol::SeekNet() 
{
    ProtocolHeader protHdr;
    PacketHeader pktHdr;
    MailHeader mailHdr;
    char *buffer = new char[MaxPacketSize];

    for (;;) {        // first, wait for a message
        printf("SeekNet() from thread %d,%s on machine %d \n", currentThread->threadID, currentThread->getName(), debugNetAddr);
        pktHdr = postOffice->GetDelivery(buffer);
        
        mailHdr = *(MailHeader *)buffer;
        protHdr = *(ProtocolHeader *)(buffer + sizeof(MailHeader));

        if (DebugIsEnabled('n')) 
        {
            printf("From (%d, %d) with ack %d to (%d, %d) with ack %d bytes %d\n",
    	        pktHdr.from, mailHdr.from, protHdr.ackNum, pktHdr.to, mailHdr.to, protHdr.ackNum, protHdr.length);
        }

        ASSERT(protHdr.length < MaxProtocolPacketSize);
        
        // Ack packet are the only ones with an ackNum of 0
        if (protHdr.ackNum == 0) 
        {
            // Store it because we will need it to check for the acknowledgement later
            char *data = new char[sizeof(int)];
            bcopy(buffer + sizeof(ProtocolHeader) + sizeof(MailHeader), data, sizeof(int));
            pendingAckPacket = new ProtocolPacket(protHdr, mailHdr, pktHdr, data);
            delete [] data;
        }
        else 
        {
            postOffice->DoDelivery(mailHdr, pktHdr, buffer);
            SendAck(pktHdr, protHdr, mailHdr);
        }
    }
}

void Protocol::Receive(int box, ProtocolHeader *protHdr, MailHeader *mailHdr, PacketHeader *pktHdr, char *data) 
{
    postOffice->Receive(box, pktHdr, mailHdr, data);
    *protHdr = *(ProtocolHeader *)data;
    bcopy(data + sizeof(ProtocolHeader), data, protHdr->length);
}

void Protocol::Send(int boxFrom, int boxTo, ProtocolHeader protHdr, MailHeader mailHdr, PacketHeader pktHdr, const char *data) 
{
    char buffer[MaxPacketSize];
    ASSERT(protHdr.length <= MaxProtocolPacketSize);

    // Initialize the mail header appropriately
    mailHdr.from = boxFrom;
    mailHdr.to = boxTo;
    mailHdr.length = protHdr.length + sizeof(ProtocolHeader);

    // Concatenate ProtocolHeader + data
    bcopy(&protHdr, buffer, sizeof(ProtocolHeader));
    bcopy(data, buffer + sizeof(ProtocolHeader), protHdr.length);

    postOffice->Send(pktHdr, mailHdr, buffer);
    pendingPacket = new ProtocolPacket(protHdr, mailHdr, pktHdr, data);
    checkAck->P();
    // interrupt->Schedule(CheckAckHelper, (int)this, TIMERECHECK, NetworkSendInt);
    ackSem->P();
}

void Protocol::SendAck(PacketHeader pktHdr, ProtocolHeader protHdr, MailHeader mailHdr) 
{  
    ProtocolHeader protAckHdr;
    MailHeader mailAckHdr;
    PacketHeader pktAckHdr;
    char *buffer = new char[MaxPacketSize];	

    // Initialize the headers properly
    pktAckHdr.to = pktHdr.from;

    protAckHdr.ackNum = 0;
    protAckHdr.reemNum = 0;
    protAckHdr.length = sizeof(int);
    protAckHdr.ackReceived = false;

    mailAckHdr.from = mailHdr.to;
    mailAckHdr.to = mailHdr.from;
    mailAckHdr.length = sizeof(ProtocolHeader) + sizeof(int);

    // Concatenate ProtocolHeader + data
    bcopy(&protAckHdr, buffer, sizeof(ProtocolHeader));
    bcopy(&protHdr.ackNum, buffer + sizeof(ProtocolHeader), protAckHdr.length);

    postOffice->Send(pktAckHdr, mailAckHdr, buffer);
    delete[] buffer;
}

void Protocol::CheckAck()
{

    long long timeDiff = stats->totalTicks - waitTime;

    if (pendingPacket != NULL)
    {
        if (pendingAckPacket == NULL)
        {
            if (waitTime > TEMPO && pendingPacket->protHdr.reemNum > MAXREEMISIONS)
            {
                DEBUG('n', "The packet from (%d, %d) with ack %d to (%d, %d) with ack %d bytes %d was lost\n",
                        pendingPacket->pktHdr.from, pendingPacket->mailHdr.from, pendingPacket->protHdr.ackNum, 
                        pendingPacket->pktHdr.to, pendingPacket->mailHdr.to, pendingPacket->protHdr.ackNum, pendingPacket->protHdr.length);
                delete pendingPacket;
                pendingPacket = NULL;
                waitTime = 0;
                ackSem->V();
                return; // Early return: We don't want to schedule another interrupt to check for this ACK packet
            }
            else if (waitTime > TEMPO) 
            {
                // Update the data's number of reemissions and send the packet again                    
                char buffer[MaxPacketSize];
                pendingPacket->protHdr.reemNum++;
                bcopy(&pendingPacket->protHdr, buffer, sizeof(ProtocolHeader));
                bcopy(pendingPacket->data, buffer + sizeof(ProtocolHeader), pendingPacket->protHdr.length);
                postOffice->Send(pendingPacket->pktHdr, pendingPacket->mailHdr, buffer);
                waitTime = 0;
            }
        }
        else
        {
            int ackNum = *(int *)pendingAckPacket->data;
            if (ackNum == pendingPacket->protHdr.ackNum)
            {
                DEBUG('n', "The packet from (%d, %d) with ack %d to (%d, %d) with ack %d bytes %d was received\n",
                    pendingPacket->pktHdr.from, pendingPacket->mailHdr.from, pendingPacket->protHdr.ackNum, 
                    pendingPacket->pktHdr.to, pendingPacket->mailHdr.to, pendingPacket->protHdr.ackNum, pendingPacket->protHdr.length);
                    delete pendingPacket;
                    delete pendingAckPacket;

                    pendingPacket = NULL;
                    pendingAckPacket = NULL;
                    waitTime = 0;
                    ackSem->V();
                    return;
                }
                else
                {
                    // It means that this is the ack packet of a previous packet
                    // Can't be future ones, because we don't send as long as
                    // we are checking for ack
                    delete pendingAckPacket; // make room for the ack packet we are interested in
                    pendingAckPacket = NULL;
                }
            }
        waitTimeSem->P();
        waitTime = waitTime + timeDiff;
        waitTimeSem->V();

        // Schedule another interrupt to check if the ACK packet arrived
        interrupt->Schedule(CheckAckHelper, (int)this, TIMERECHECK, NetworkRecvInt);
    }
}

int Protocol::GetAckNum() 
{
    return Random();
}

NetworkAddress Protocol::getDebugNetAddr() {
    return debugNetAddr;
}