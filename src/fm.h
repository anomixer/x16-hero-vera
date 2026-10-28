#pragma once
#include <stdint.h>
void fmInit(void);
uint8_t fmPresent(void);
uint8_t fmPlay(uint8_t track);
void fmStop(void);
void fmTick(void);
