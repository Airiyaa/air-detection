#ifndef KEY_H
#define KEY_H

#include "types.h"

extern uchar keyCount;
extern uchar flowRun;
extern uchar speedFast;

void Key_InitState(void);
void Key_Update(void);

#endif
