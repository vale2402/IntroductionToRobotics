#pragma once

void sensorsInit();
bool sensorsIsLeftIrTriggered();
bool sensorsIsRightIrTriggered();
int  sensorsReadLdr();
bool sensorsDetectShake();