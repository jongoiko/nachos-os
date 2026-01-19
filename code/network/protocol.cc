#include "protocol.h"
#include "copyright.h"
#include "thread.h"
#include "system.h"

static void SeekNetHelper (int arg) {Protocol *prot = (Protocol*) arg; prot->SeekNet();};
static void CheckAckHelper (int arg) {Protocol *prot = (Protocol *) arg; prot->CheckAck();};
static void CheckAckActivate (int arg) {Protocol *prot = (Protocol *) arg; prot->ShouldCheckAck();}
static void StartConnHelper (int arg) {Protocol *prot = (Protocol *) arg; prot->StartConnection();}

ProtocolPacket::ProtocolPacket(ProtocolHeader protH, MailHeader mailH, PacketHeader pktH, const char *pData)
{
    protHdr = protH;
    mailHdr = mailH;
    pktHdr = pktH;
    bcopy(pData, data, protHdr.length);
}

ConnexionState::ConnexionState(bool connStart, bool connEsta, bool connStop, bool connEnd, bool connFail, NetworkAddress farAddr)
{
    connIsStarting = connStart;
    connEstablished = connEsta;
    connIsEnding = connStop;
    connEnded = connEnd;
    connFailed = connFail;
    to = farAddr;
}

Protocol::Protocol(NetworkAddress netAddr, NetworkAddress farAddr, int reliability, int nbBoxes) 
{
    DEBUG('n', "From machine %d to machine %d \n", netAddr, farAddr);

    waitTimeSem = new Semaphore("Wait time lock", 1);
    ackSem = new Semaphore("Acknowledgement semaphore, to block sending block", 0);
    checkAckSem = new Semaphore("Check ack package semaphore", 0);
    waitConnection = new Semaphore("Waiting on establishing connexion\n", 0);
    establishConnLock = new Lock("Establishing connexion lock");

    postOffice = new PostOffice(netAddr, reliability, nbBoxes);
    waitTime = 0;

    pendingPacket = NULL;
    pendingAckPacket = NULL;
    DEBUG('n', "On the machine %d trying to send to %d\n", netAddr, farAddr);
    connState = new ConnexionState(false, false, false, false, false, farAddr);

    Thread *t1 = new Thread("Seek net worker");
    t1->Fork(SeekNetHelper, (int)this);

    Thread *t2 = new Thread("Check Ack worker");
    t2->Fork(CheckAckHelper, (int)this);

    Thread *t3 = new Thread("Start connection woker");
    t3->Fork(StartConnHelper, (int)this);

    interrupt->Schedule(CheckAckActivate, (int)this, NetworkTime, NetworkRecvInt);
}

Protocol::~Protocol() 
{
    ASSERT(connState->connEnded);

    delete waitTimeSem;
    delete ackSem;
    delete checkAckSem;
    delete postOffice;
    if (pendingPacket != NULL) {
        delete pendingPacket;
    }
    if (pendingAckPacket != NULL) {
        delete pendingAckPacket;
    }
    delete connState;
    delete establishConnLock;
}

void Protocol::SeekNet() 
{
    ProtocolHeader protHdr;
    PacketHeader pktHdr;
    MailHeader mailHdr;
    char *buffer = new char[MaxPacketSize];

    DEBUG('n', "Starting seekNet to receive from %d \n", connState->to);
    for (;;) {        // first, wait for a message
        if ((connState->connFailed || connState->connEnded) && pendingPacket == NULL && pendingAckPacket == NULL)
        {
            DEBUG('n', "Connexion deprecated, not seeking packets anymore\n");
            break;
        }

        pktHdr = postOffice->GetDelivery(buffer);
        
        mailHdr = *(MailHeader *)buffer;
        protHdr = *(ProtocolHeader *)(buffer + sizeof(MailHeader));

        if (DebugIsEnabled('n')) 
        {
            printf("From (%d, %d) with ack %d to (%d, %d) with ack %d bytes %d\n",
    	        pktHdr.from, mailHdr.from, protHdr.ackNum, pktHdr.to, mailHdr.to, protHdr.ackNum, protHdr.length);
        }

        ASSERT(protHdr.length < MaxProtocolPacketSize);
        
        if (protHdr.ackPacket) 
        {
            // Store it because we will need it to check for the acknowledgement later
            char *data = new char[sizeof(int)];
            bcopy(buffer + sizeof(ProtocolHeader) + sizeof(MailHeader), data, sizeof(int));
            pendingAckPacket = new ProtocolPacket(protHdr, mailHdr, pktHdr, data);
            delete [] data;
        }
        else if (protHdr.startingPacket || protHdr.endingPacket)
        {
            SendAck(pktHdr, protHdr, mailHdr);
            if (protHdr.startingPacket)
            {
                DEBUG('n', "Received starting packet from %d, sent ACK to him\n", pktHdr.from);
                if (!connState->connIsStarting)
                {
                    connState->connIsStarting = true;
                }
                else
                {
                    connState->connEstablished = true;
                    waitConnection->V();
                }
            }
            else
            {
                DEBUG('n', "Received ending packet from %d, sent ACK to him\n", pktHdr.from);
                if (!connState->connIsEnding)
                {
                    connState->connIsEnding = true;
                }
                else
                {
                    connState->connEnded = true;
                    waitConnection->V();
                }
            }
        }
        else 
        {
            postOffice->DoDelivery(mailHdr, pktHdr, buffer);
            SendAck(pktHdr, protHdr, mailHdr);
        }
    }
}

void Protocol::Receive(NetworkAddress farAddr, int box, ProtocolHeader *protHdr, MailHeader *mailHdr, PacketHeader *pktHdr, char *data) 
{
    if (connState->connIsStarting || connState->connIsEnding)
    {
        DEBUG('n', "In the middle of a starting/ending operation, not receiving packets for the use for now\n");
        waitConnection->P();
    }
    if (connState->connEnded || connState->connFailed)
    {
        DEBUG('n', "The connexion is deprecated, not receiving packets for the user anymore\n");
        return;
    }

    postOffice->Receive(box, pktHdr, mailHdr, data);
    *protHdr = *(ProtocolHeader *)data;
    bcopy(data + sizeof(ProtocolHeader), data, protHdr->length);
}

void Protocol::Send(int boxFrom, int boxTo, ProtocolHeader protHdr, MailHeader mailHdr, PacketHeader pktHdr, const char *data) 
{
    if (connState->connIsStarting || connState->connIsEnding)
    {
        DEBUG('n', "In the middle of a starting/ending operation, not sending packets for now\n");
        waitConnection->P();
    }
    if (connState->connEnded || connState->connFailed)
    {
        DEBUG('n', "The connexion is deprecated, not sending packets anymore\n");
        return;
    }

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
    ackSem->P();
    delete pendingPacket;
    pendingPacket = NULL;
}

void Protocol::SendAck(PacketHeader pktHdr, ProtocolHeader protHdr, MailHeader mailHdr) 
{  
    ProtocolHeader protAckHdr;
    MailHeader mailAckHdr;
    PacketHeader pktAckHdr;
    char *buffer = new char[MaxPacketSize];	

    // Initialize the headers properly
    pktAckHdr.to = pktHdr.from;

    protAckHdr.ackNum = GetAckNum();
    protAckHdr.reemNum = 0;
    protAckHdr.length = sizeof(int);
    protAckHdr.ackReceived = false;
    protAckHdr.startingPacket = false;
    protAckHdr.endingPacket = false;
    protAckHdr.ackPacket = true;

    mailAckHdr.from = mailHdr.to;
    mailAckHdr.to = mailHdr.from;
    mailAckHdr.length = sizeof(ProtocolHeader) + sizeof(int);

    // Concatenate ProtocolHeader + data
    bcopy(&protAckHdr, buffer, sizeof(ProtocolHeader));
    bcopy(&protHdr.ackNum, buffer + sizeof(ProtocolHeader), protAckHdr.length);

    postOffice->Send(pktAckHdr, mailAckHdr, buffer);
    delete[] buffer;
}

void Protocol::SendStartingPacket()
{
    ProtocolHeader protStHdr;
    MailHeader mailStHdr;
    PacketHeader pktStHdr;
    char *buffer = new char[MaxPacketSize];	
    const char *data = "";

    // Initialize the headers properly
    pktStHdr.to = connState->to;
    DEBUG('n', "Trying to send to %d the starting packet\n", pktStHdr.to);

    protStHdr.ackNum = GetAckNum();
    protStHdr.reemNum = 0;
    protStHdr.length = 1;
    protStHdr.ackReceived = false;
    protStHdr.startingPacket = true;
    protStHdr.endingPacket = false;
    protStHdr.ackPacket = false;

    mailStHdr.from = 0;
    mailStHdr.to = 1;
    mailStHdr.length = sizeof(ProtocolHeader) + sizeof(int);

    // Concatenate ProtocolHeader + data
    bcopy(&protStHdr, buffer, sizeof(ProtocolHeader));
    bcopy(data, buffer + sizeof(ProtocolHeader), protStHdr.length);

    postOffice->Send(pktStHdr, mailStHdr, buffer);

    pendingPacket = new ProtocolPacket(protStHdr, mailStHdr, pktStHdr, data);
    ackSem->P();
    if (pendingPacket->protHdr.ackReceived)
    {
        DEBUG('n', "Connection with %d is established\n", connState->to);
        if(!connState->connIsStarting)
        {
            connState->connIsStarting = true;
        }
        else
        {
            connState->connEstablished = true;
            waitConnection->V();
        }
    }
    else
    {
        DEBUG('n', "Ack packet for the starting connexion packet not receive, ending connexion\n");
        connState->connFailed = true;
    }
    delete pendingPacket;
    pendingPacket = NULL;

    delete[] buffer;
}

void Protocol::SendEndingPacket()
{
    ProtocolHeader protEdHdr;
    MailHeader mailEdHdr;
    PacketHeader pktEdHdr;
    char *buffer = new char[MaxPacketSize];	
    const char *data = "";

    // Initialize the headers properly
    pktEdHdr.to = connState->to;

    protEdHdr.ackNum = GetAckNum();
    protEdHdr.reemNum = 0;
    protEdHdr.length = 1;
    protEdHdr.ackReceived = false;
    protEdHdr.startingPacket = false;
    protEdHdr.endingPacket = true;
    protEdHdr.ackPacket = false;

    mailEdHdr.from = 0;
    mailEdHdr.to = 1;
    mailEdHdr.length = sizeof(ProtocolHeader) + sizeof(int);

    // Concatenate ProtocolHeader + data
    bcopy(&protEdHdr, buffer, sizeof(ProtocolHeader));
    bcopy(data, buffer + sizeof(ProtocolHeader), protEdHdr.length);

    postOffice->Send(pktEdHdr, mailEdHdr, buffer);

    pendingPacket = new ProtocolPacket(protEdHdr, mailEdHdr, pktEdHdr, data);
    ackSem->P();
    if (!pendingPacket->protHdr.ackReceived)
    {
        DEBUG('n', "Ack packet for the ending connexion packet not receive, ending connexion\n");
    }
    if (!connState->connIsEnding)
    {
        connState->connEnded = true;
    }
    else
    {
        connState->connEnded = true;
        waitConnection->V();
    }
    delete pendingPacket;
    pendingPacket = NULL;

    delete[] buffer;
}

void Protocol::CheckAck()
{
    for (;;) {
        if ((connState->connFailed || connState->connEnded) && pendingPacket == NULL && pendingAckPacket == NULL)
        {
            DEBUG('n', "Connexion deprecated, not checking for ACK packet anymore\n");
            break;
        }
        checkAckSem->P();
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
                    waitTime = 0;
                    ackSem->V();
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

                waitTimeSem->P();
                waitTime = waitTime + timeDiff;
                waitTimeSem->V();  
            }
            else
            {
                int ackNum = *(int *)pendingAckPacket->data;
                if (ackNum == pendingPacket->protHdr.ackNum)
                {
                    DEBUG('n', "The packet from (%d, %d) with ack %d to (%d, %d) with ack %d bytes %d was received\n",
                        pendingPacket->pktHdr.from, pendingPacket->mailHdr.from, pendingPacket->protHdr.ackNum, 
                        pendingPacket->pktHdr.to, pendingPacket->mailHdr.to, pendingPacket->protHdr.ackNum, pendingPacket->protHdr.length);

                        delete pendingAckPacket;
                        pendingPacket->protHdr.ackReceived = true;
                        pendingAckPacket = NULL;

                        waitTime = 0;
                        ackSem->V();
                }
                else
                {
                    // It means that this is the ack packet of a previous packet
                    // Can't be future ones, because we don't send as long as
                    // we are checking for ack
                    delete pendingAckPacket; // make room for the ack packet we are interested in
                    pendingAckPacket = NULL;

                    waitTimeSem->P();
                    waitTime = waitTime + timeDiff;
                    waitTimeSem->V();
                }
            }
        }
    }
}

void Protocol::StartConnection()
{
    if (!connState->connEstablished)
    {
        SendStartingPacket();
    }
    waitConnection->V();
}

void Protocol::EndConnection()
{
    if (!connState->connEnded)
    {
        if (connState->connFailed)
        {
            connState->connIsEnding = true;
        }
        else
        {
            SendEndingPacket();
        }
    }
    waitConnection->V();
}

int Protocol::GetAckNum() 
{
    return Random();
}

void Protocol::ShouldCheckAck()
{
    if (!connState->connEnded)
    {
        checkAckSem->V();
        interrupt->Schedule(CheckAckActivate, (int)this, NetworkTime, NetworkRecvInt);
    }
}