#ifndef KEY_H
#define KEY_H

#include "types.h"

extern uchar keyCount;
extern volatile uchar keyPendingMask;
extern volatile uchar keyWaitRelease;

void Key_InitState(void);
void Key_Update(void);
uchar Key_GetReleasedEvent(void);
uchar Key_FetchPressedEvent(void);
uchar Key_ReadRawMask(void);

#endif
