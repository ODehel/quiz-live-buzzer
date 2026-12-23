#ifndef SOUND_FILE_FAKES_H
#define SOUND_FILE_FAKES_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "SoundFiles.h"

// Fichiers de sons factices (US-FW-021 CA-11) : le test pose le contenu de chaque nom (`Add`) ; `Open` garde les noms demandés,
// `Read` rend au plus `capacity` des octets du fichier ouvert et pas encore lus, `closes` compte les fermetures.
class FakeSoundFiles : public SoundFiles
{
private:
    std::map<std::string, std::vector<uint8_t>> files;
    std::vector<uint8_t> opened;
    size_t readOffset = 0;

public:
    std::vector<std::string> opens;
    std::vector<size_t> readCapacities;
    int closes = 0;
    bool failsReading = false; // une lecture de flash qui échoue : rien n'est rendu alors que le fichier n'est pas fini

    void Add(const std::string &name, const std::vector<uint8_t> &content)
    {
        files[name] = content;
    }

    bool Open(const std::string &name) override
    {
        opens.push_back(name);
        const auto found = files.find(name);
        if (found == files.end())
            return false;
        opened = found->second;
        readOffset = 0;
        return true;
    }

    size_t Read(uint8_t *bytes, size_t capacity) override
    {
        readCapacities.push_back(capacity);
        if (failsReading)
            return 0;
        const size_t count = std::min(capacity, opened.size() - readOffset);
        std::copy_n(opened.begin() + static_cast<std::ptrdiff_t>(readOffset), count, bytes);
        readOffset += count;
        return count;
    }

    bool IsEnded() override
    {
        return !failsReading && readOffset == opened.size();
    }

    void Close() override
    {
        closes++;
    }
};

#endif
