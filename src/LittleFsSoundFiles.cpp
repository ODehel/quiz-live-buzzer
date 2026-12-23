#ifdef BOARD_CROWPANEL_ADVANCE
#include "LittleFsSoundFiles.h"

#include <LittleFS.h>

namespace
{
constexpr const char *MountPoint = "/littlefs";
constexpr uint8_t MaxOpenFiles = 2;
constexpr const char *PartitionLabel = "spiffs";
}

bool LittleFsSoundFiles::Begin()
{
    isMounted = LittleFS.begin(false, MountPoint, MaxOpenFiles, PartitionLabel);
    return isMounted;
}

bool LittleFsSoundFiles::Open(const std::string &name)
{
    if (!isMounted)
        return false;
    file = LittleFS.open(("/" + name).c_str(), "r");
    if (file && file.isDirectory())
        file.close();
    return file && !file.isDirectory();
}

size_t LittleFsSoundFiles::Read(uint8_t *bytes, size_t capacity)
{
    return file ? file.read(bytes, capacity) : 0;
}

bool LittleFsSoundFiles::IsEnded()
{
    return !file || file.available() == 0;
}

void LittleFsSoundFiles::Close()
{
    if (file)
        file.close();
}

#endif
