#ifdef BOARD_CROWPANEL_ADVANCE
#include <Arduino.h>
#include <LittleFS.h>
#include <cstdlib>
#include <memory>
#include "HeapProbe.h"
#include "LittleFsReactionDisplay.h"

bool LittleFsReactionDisplay::ShowReaction(const TopBar &topBar, const Reaction &reaction)
{
    const unsigned long start = millis();
    if (!Draw(topBar, reaction))
    {
        Serial.printf("Reaction: %s not drawn (run uploadfs): the result is shown at once.\n", reaction.image.c_str());
        return false;
    }
    Serial.printf("Reaction: %s drawn in %lu ms.\n", reaction.image.c_str(), millis() - start);
    LogHeap("reaction");
    return true;
}

bool LittleFsReactionDisplay::Draw(const TopBar &topBar, const Reaction &reaction)
{
    fs::File file = LittleFS.open(("/" + reaction.image).c_str(), "r");
    if (!file || file.isDirectory())
        return false;
    const size_t size = file.size();
    const std::unique_ptr<uint8_t, decltype(&std::free)> png(static_cast<uint8_t *>(ps_malloc(size)), &std::free);
    if (!png || file.read(png.get(), size) != size)
        return false;
    return gfxScreen.ShowReaction(topBar, reaction.label, png.get(), size);
}

#endif
