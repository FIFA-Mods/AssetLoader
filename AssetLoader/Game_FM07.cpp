#include "plugin.h"
#include "MyFilesystem.h"
#include "CustomCallbacks.h"
#include "GfxCoreHook.h"
#include "MyLog.h"

using namespace plugin;
using namespace std;
using namespace MyFilesystem;

namespace fm07 {
    GfxInfo_FM07 const gfxInfo[] = {
        { 0x451EC89A, // 1.0
            0x394F5E,
            0x2072CA, 0x1FF580, 0x5F1078,
            0x34B933,
            0x353EF8, 0x353EFD, 0x2CA4AD, 0x353720, 0x352A90, 0x779858, 0x2BEE20,
            0x347DFE, 0x348D60, 0x71AD98, 0x71ABE8, 0x2B3C30, 0x12880,
            0x27E0C5, 0x4B7710,
            0xEE5A, 0xEE6E, 0xEE85, 0xEE78, 0xEEA4 },
        { 0x45881DC6, // 1.1
            0x394F1E,
            0x20730A, 0x1FF5C0, 0x5F1038,
            0x34B973,
            0x353F38, 0x353F3D, 0x2CA52D, 0x353760, 0x352AD0, 0x779818, 0x2BEEA0,
            0x347E3E, 0x348DA0, 0x71AD58, 0x71ABA8, 0x2B3CB0, 0x12800,
            0x27E145, 0x4B7700,
            0xEDDA, 0xEDEE, 0xEE05, 0xEDF8, 0xEE24 },
        { 0x45BE1651, // Extra Time 1.0
            0x394D5E,
            0x20714A, 0x1FF350, 0x5F8838,
            0x34B843,
            0x353DF8, 0x353DFD, 0x2CA3BD, 0x353620, 0x3529A0, 0x781028, 0x2BED30,
            0x347CFE, 0x348C60, 0x722568, 0x7223B8, 0x2B3B40, 0x12990,
            0x27DFE5, 0x4B7700,
            0xEEEA, 0xEEFE, 0xEF15, 0xEF08, 0xEF34 },
        { 0x45F13F86, // Extra Time 1.1
            0x394D5E,
            0x20714A, 0x1FF350, 0x5F8838,
            0x34B843,
            0x353DF8, 0x353DFD, 0x2CA3BD, 0x353620, 0x3529A0, 0x781028, 0x2BED30,
            0x347CFE, 0x348C60, 0x722568, 0x7223B8, 0x2B3B40, 0x12990,
            0x27DFE5, 0x4B7700,
            0xEEEA, 0xEEFE, 0xEF15, 0xEF08, 0xEF34 }
    };

    GfxInfo_FM07 const *gfx = nullptr;

    void OnTextureCopyData(void* texInfo, unsigned char* newData, unsigned int newDataSize) {
        unsigned char* currentData = *raw_ptr<unsigned char*>(texInfo, 0);
        unsigned int currentDataSize = 0;
        unsigned char* currentSection = currentData;
        if (*(unsigned int*)currentData & 0xFFFFFF00) {
            do {
                unsigned int nextOffset = *(unsigned int*)currentSection >> 8;
                if (nextOffset)
                    currentSection += nextOffset;
                else
                    currentSection = 0;
            } while (*(unsigned int*)currentSection & 0xFFFFFF00);
        }
        currentDataSize = currentSection - currentData + CallAndReturnDynGlobal<unsigned int>(GfxCoreAddress(gfx->getFshSectionSize), currentSection); // GetFshSectionSize() // done
        if (currentDataSize < newDataSize) { // if new data doesn't fit into previously allocated memory
            // TexPoolAllocate() copies the texture to address 0 if the pool is full, so keep the current one in this case
            unsigned int *pool = *(unsigned int **)GfxCoreAddress(gfx->texPool); // start, end, next free, used
            if (!pool || (unsigned long long)pool[2] - currentDataSize + 128 + newDataSize > pool[1]) {
                Log("Texture pool is full, a texture was not loaded (" + Format("%u", newDataSize) + " bytes)\n");
                return;
            }
            // temporary remove tex info and clear its memory
            CallDynGlobal(GfxCoreAddress(gfx->removeTexInfo), texInfo); // RemoveTexInfo() // done
            // allocate memory for new texture
            void* newMem = CallAndReturnDynGlobal<void*>(GfxCoreAddress(gfx->texPoolAllocate), newData); // TexPoolAllocate() // done
            // re-activate tex info and store new memory
            *raw_ptr<unsigned char>(texInfo, 281) = 1; // texInfo.active = true // done
            *raw_ptr<void*>(texInfo, 0) = newMem; // texInfo.data = newMem
        }
        else // in other case just copy it
            CallDynGlobal(GfxCoreAddress(gfx->memCpy), currentData, newData, newDataSize); // MemCpy() // done
    }

    void* OnNewModelUserData(bool isOrd, unsigned char zero, void* sceneEntry, void* block, unsigned int fileSize, const char* fileName) {
        void* oldData = *raw_ptr<void*>(block, 0x50); // block.data // done
        void* modelCollection = nullptr;
        void* mc = (void*)GfxCoreAddress(gfx->modelCollections); // ModelCollections // done
        for (unsigned int i = 0; i < *(unsigned int*)GfxCoreAddress(gfx->numModelCollections); i++) { // NumModelCollections // done
            if (*raw_ptr<void*>(mc, 0x8) == oldData) { // modelCollection.data // done
                modelCollection = mc;
                break;
            }
            mc = raw_ptr<void>(mc, 288); // mc++ // done
        }
        if (modelCollection) {
            unsigned int newFileSize = max(912u, fileSize); // done
            if (*raw_ptr<unsigned int>(modelCollection, 0x10) < newFileSize) { // modelCollection.size // done
                static char gMemName[32];
                void *poolName = *raw_ptr<void *>(sceneEntry, 0x60); // sceneEntry.poolName // done
                if (poolName)
                    _snprintf_s(gMemName, _TRUNCATE, "SGSM::%s", raw_ptr<char const>(poolName, 1));
                else
                    strcpy(gMemName, "SGSM::none");
                CallDynGlobal(GfxCoreAddress(gfx->deleteFunc), oldData); // delete() // done
                void *newData = CallAndReturnDynGlobal<void *>(GfxCoreAddress(gfx->fifaMemAllocate), gMemName, fileName, newFileSize, 0x400, 16, 0); // FifaMemAllocate() // done
                *raw_ptr<void *>(block, 0x50) = newData; // block.data = newData // done
                *raw_ptr<void *>(modelCollection, 0x8) = newData; // modelCollection.data = newData // done
                *raw_ptr<unsigned int>(modelCollection, 0x10) = newFileSize; // modelCollection.size = newFileSize // done
                fileSize = newFileSize;
            }
        }
        return CallAndReturnDynGlobal<void*>(GfxCoreAddress(gfx->newModelUserData), isOrd, zero, sceneEntry, block, fileSize, fileName); // NewModelUserData() // done
    }
}

GfxInfo_FM07 const *GetGfxInfo_FM07() {
    for (auto const &info : fm07::gfxInfo) {
        if (info.timestamp == GfxCoreTimestamp())
            return &info;
    }
    return nullptr;
}

void InstallGfx_FM07() {
    using namespace fm07;
    gfx = GetGfxInfo_FM07();
    patch::SetUInt(GfxCoreAddress(gfx->fatMaxEntries) + 1, 50'000); // fat fix (50000 entries) // done
    patch::RedirectCall(GfxCoreAddress(gfx->texCopyCall), OnTextureCopyData); // done
    patch::SetUShort(GfxCoreAddress(gfx->texCopyMov), 0xD68B); // mov edx, [esi] => mov edx, esi // done
    patch::RedirectCall(GfxCoreAddress(gfx->newModelCall), OnNewModelUserData); // done

    patch::SetUInt(GfxCoreAddress(gfx->hwAccel + 1), 32); // done

    patch::SetUInt(GfxCoreAddress(gfx->texPoolSizes), 10485760 * 2); // done
    patch::SetUInt(GfxCoreAddress(gfx->texPoolSizes + 4), 62914560 * 2); // done
    patch::SetUInt(GfxCoreAddress(gfx->heapSize + 6), 326492416); // done
    patch::Nop(GfxCoreAddress(gfx->heapSizeAdd2), 6); // done
    patch::Nop(GfxCoreAddress(gfx->heapSizeAdd1), 10); // done
    patch::SetUInt(GfxCoreAddress(gfx->textureMemory2 + 1), 75497472 * 2); // done
    patch::SetUInt(GfxCoreAddress(gfx->textureMemory1 + 1), 75497472 * 2); // done
}
