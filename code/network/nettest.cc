// nettest.cc 
//	Test out message delivery between two "Nachos" machines,
//	using the Post Office to coordinate delivery.
//
//	Two caveats:
//	  1. Two copies of Nachos must be running, with machine ID's 0 and 1:
//		./nachos -m 0 -o 1 &
//		./nachos -m 1 -o 0 &
//
//	  2. You need an implementation of condition variables,
//	     which is *not* provided as part of the baseline threads 
//	     implementation.  The Post Office won't work without
//	     a correct implementation of condition variables.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "network.h"
#include "post.h"
#include "protocol.h"
#include "interrupt.h"

// Test out message delivery, by doing the following:
//	1. send a message to the machine with ID "farAddr", at mail box #0
//	2. wait for the other machine's message to arrive (in our mailbox #0)
//	3. send an acknowledgment for the other machine's message
//	4. wait for an acknowledgement from the other machine to our 
//	    original message

void
MailTest(int farAddr)
{
    // PacketHeader outPktHdr, inPktHdr;
    // MailHeader outMailHdr, inMailHdr;
    // const char *data = "Hello there!";
    // const char *ack = "Got it!";
    // char buffer[MaxMailSize];

    // for (int i=0; i<10; i++){
    //     // construct packet, mail header for original message
    //     // To: destination machine, mailbox 0
    //     // From: our machine, reply to: mailbox 1
    //     outPktHdr.to = farAddr;
    //     outMailHdr.to = 0;
    //     outMailHdr.from = 1;
    //     outMailHdr.length = strlen(data) + 1;
    
    //     // Send the first message
    //     postOffice->Send(outPktHdr, outMailHdr, data); 
    
    //     // Wait for the first message from the other machine
    //     postOffice->Receive(0, &inPktHdr, &inMailHdr, buffer);
    //     printf("Got \"%s\" from %d, box %d\n",buffer,inPktHdr.from,inMailHdr.from);
    //     fflush(stdout);
        
    //     // Send acknowledgement to the other machine (using "reply to" mailbox
    //     // in the message that just arrived
    //     outPktHdr.to = inPktHdr.from;
    //     outMailHdr.to = inMailHdr.from;
    //     outMailHdr.length = strlen(ack) + 1;
    //     postOffice->Send(outPktHdr, outMailHdr, ack);
    
    //     // Wait for the ack from the other machine to the first message we sent.
    //     postOffice->Receive(1, &inPktHdr, &inMailHdr, buffer);
    //     printf("Got \"%s\" from %d, box %d\n",buffer,inPktHdr.from,inMailHdr.from);
    //     fflush(stdout);
    // }
    // // Then we're done!
    // interrupt->Halt();

    // printf("MailTest(): The farAddr is : %d\n", farAddr);
}


void RingTest(int farAddr) {
    // PacketHeader outPktHdr, inPktHdr;
    // MailHeader outMailHdr, inMailHdr;
    // const char *data = "Hello";
    // char buffer[MaxMailSize];

    // // construct packet, mail header for original message
    // // To: destination machine, mailbox 0
    // // From: our machine, reply to: mailbox 1
    // outPktHdr.to = farAddr;
    // outMailHdr.to = 0;
    // outMailHdr.from = 1;
    // outMailHdr.length = strlen(data) + 1;
    
    // // If we are the first machine
    // if (farAddr == 1) {
    //     // Send the first message
    //     postOffice->Send(outPktHdr, outMailHdr, data); 

    //     // Wait for the first message from the other machine
    //     postOffice->Receive(0, &inPktHdr, &inMailHdr, buffer);
    //     printf("Got \"%s\" from %d, box %d\n",buffer,inPktHdr.from,inMailHdr.from);
    //     fflush(stdout);
    // } 
    // else 
    // {
    //     // Wait for the first message from the other machine
    //     postOffice->Receive(0, &inPktHdr, &inMailHdr, buffer);
    //     printf("Got \"%s\" from %d, box %d\n",buffer,inPktHdr.from,inMailHdr.from);
    //     fflush(stdout);

    //     // Send the first message
    //     postOffice->Send(outPktHdr, outMailHdr, data); 
    // }
    

    // interrupt->Halt();

    printf("RingTest(): The farAddr is : %d\n", farAddr);
}

void ProtocolTest(int farAddr) {
    ProtocolHeader outProtHdr, inProtHdr;
    PacketHeader outPktHdr, inPktHdr;
    MailHeader outMailHdr, inMailHdr;
    const char *data = "Hello";
    char buffer[MaxProtocolPacketSize];

    // construct packet, mail header for original message
    // To: destination machine, mailbox 0
    // From: our machine, reply to: mailbox 1
    outPktHdr.to = farAddr;
    outProtHdr.ackNum = protocol->GetAckNum();
    outProtHdr.reemNum = 0;
    outProtHdr.length = strlen(data) + 1;
    outProtHdr.ackReceived = false;
    outProtHdr.startingPacket = false;
    outProtHdr.endingPacket = false;
    outProtHdr.ackPacket = false;
    
    // If we are the first machine
    if (farAddr == 1) {
        // Send the first message
        protocol->Send(1, 0, outProtHdr, outMailHdr, outPktHdr, data); 

        // Wait for the first message from the other machine
        protocol->Receive(farAddr, 0, &inProtHdr, &inMailHdr, &inPktHdr, buffer);
        printf("Got \"%s\" from %d, box %d, ack %d\n",buffer,inPktHdr.from,inMailHdr.from,inProtHdr.ackNum);
        fflush(stdout);
    } 
    else 
    {
        // Wait for the first message from the other machine
        protocol->Receive(farAddr, 0,  &inProtHdr, &inMailHdr, &inPktHdr, buffer);
        printf("Got \"%s\" from %d, box %d, ack %d\n",buffer,inPktHdr.from,inMailHdr.from, inProtHdr.ackNum);
        fflush(stdout);

        // Send the first message
        protocol->Send(1, 0, outProtHdr, outMailHdr, outPktHdr, data);
    }
    
    interrupt->Halt();
}