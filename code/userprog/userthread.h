/* userthread.h
 *
 * Copyright (c) 2025 The Regents of the University of Grenoble Alpes.
 * All rights reserved.  See copyright.h for copyright notice and limitation
 * of liability and disclaimer of warranty provisions.
 */

#ifndef USERTHREAD_H
#define USERTHREAD_H

extern int do_UserThreadCreate(int f, int arg, int executeThreadStub);
extern void do_UserThreadExit(void);
extern int do_UserThreadJoin(int threadID);

#endif