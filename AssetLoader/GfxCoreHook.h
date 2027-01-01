#pragma once
#include "plugin.h"

using namespace plugin;

unsigned int GfxCoreAddress(unsigned int addr);
unsigned int GfxCoreTimestamp();
void InitGfxCoreHook(unsigned int entryPoint, void(*callback)());
void InitGfxCoreWatch(wchar_t const *dllName, void(*callback)());
