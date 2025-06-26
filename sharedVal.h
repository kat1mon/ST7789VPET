#pragma once
#include "hardware/sync.h"
#include "Digimon.h"
#ifndef SHAREDVAL
#define SHAREDVAL

extern int64_t seconds;
extern Digimon digi;

#endif
extern spin_lock_t *digimonLock;
extern spin_lock_t *timeLock;