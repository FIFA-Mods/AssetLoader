#pragma once
#include "plugin.h"

using namespace std;

FIFA::Version &GameVersion();

void Install_CL0405();
void InstallGfx_TCM2004();
void InstallGfx_TCM2005();
void InstallGfx_FM07();

// GfxCore.dll addresses for each FIFA Manager 07 version
struct GfxInfo_FM07 {
    unsigned int timestamp;
    unsigned int strlwrFunc, a1, a4, a5;
    unsigned int fileIoCall, fileIoFunc, fileIo;
    unsigned int fatMaxEntries;
    unsigned int texCopyMov, texCopyCall, getFshSectionSize, removeTexInfo, texPoolAllocate, memCpy;
    unsigned int newModelCall, newModelUserData, modelCollections, numModelCollections, deleteFunc, fifaMemAllocate;
    unsigned int hwAccel, texPoolSizes;
    unsigned int heapSize, heapSizeAdd1, heapSizeAdd2, textureMemory1, textureMemory2;
};

GfxInfo_FM07 const *GetGfxInfo_FM07(); // nullptr for an unknown GfxCore.dll

//void InstallGfx_FM08();
void Install_FIFA05();
void Install_WC06();
void Install_FIFA07();
void Install_FIFA08();
void Install_FIFA10();
