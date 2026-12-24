#ifndef JINGLE_DOWNLOAD_FAKES_H
#define JINGLE_DOWNLOAD_FAKES_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "CurrentTokenReader.h"
#include "HttpStream.h"
#include "SampleBacklog.h"
#include "SampleOutput.h"

// Client HTTP factice : garde les requêtes envoyées ; chaque `Get` attend une nouvelle réponse, dont le test pose le statut
// (`Answer`), les octets arrivés (`Receive`) et la fin (`End`). `Read` rend au plus `capacity` des octets arrivés et pas encore lus.
// `whileSending`, s'il est posé, s'exécute pendant `Get` (un vrai client peut y passer du temps).
class FakeHttpStream : public HttpStream
{
private:
    std::vector<uint8_t> received;
    size_t readOffset = 0;
    bool responseEnded = false;
    bool responseComplete = true;

public:
    struct Request
    {
        std::string url;
        std::string authorization;
    };

    std::vector<Request> requests;
    std::optional<int> status;
    std::vector<size_t> readCapacities;
    int closes = 0;
    std::function<void()> whileSending;

    void Get(const std::string &url, const std::string &authorization) override
    {
        if (whileSending)
            whileSending();
        requests.push_back({url, authorization});
        status.reset();
        received.clear();
        readOffset = 0;
        responseEnded = false;
        responseComplete = true;
    }

    std::optional<int> Status() override
    {
        return status;
    }

    size_t Read(uint8_t *bytes, size_t capacity) override
    {
        readCapacities.push_back(capacity);
        const size_t count = std::min(capacity, received.size() - readOffset);
        std::copy_n(received.begin() + static_cast<std::ptrdiff_t>(readOffset), count, bytes);
        readOffset += count;
        return count;
    }

    bool IsEnded() override
    {
        return responseEnded && readOffset == received.size();
    }

    bool IsComplete() override
    {
        return responseComplete;
    }

    void Close() override
    {
        closes++;
    }

    void Answer(int responseStatus)
    {
        status = responseStatus;
    }

    void Receive(const std::vector<uint8_t> &bytes)
    {
        received.insert(received.end(), bytes.begin(), bytes.end());
    }

    void End()
    {
        responseEnded = true;
    }

    // La connexion s'est fermée avant la fin du corps annoncé : la réponse est finie mais pas entière.
    void EndCut()
    {
        responseEnded = true;
        responseComplete = false;
    }
};

class FakeCurrentTokenReader : public CurrentTokenReader
{
public:
    std::string token;

    std::string CurrentToken() const override
    {
        return token;
    }
};

// Sortie factice : garde les échantillons écrits, dans l'ordre ; chaque écriture prend une place de `room` (sans limite par
// défaut), une écriture sans place est comptée dans `overflows` (elle bloquerait la vraie sortie). Garde aussi les fréquences
// reçues, dans l'ordre, et compte les échantillons écrits avant toute fréquence (`writesWithoutSampleRate`). Côté haut-parleur,
// chaque écriture attend dans `pending` jusqu'à ce que le test la dise jouée (`PlayEverything`) ou qu'elle soit jetée (`Discard`, compté dans `discards`) ;
// chaque tour de la sortie (`Advance`) est compté dans `turns`, chaque fin de son dite (`Finish`) dans `finishes`.
class FakeSampleOutput : public SampleOutput, public SampleBacklog
{
public:
    std::vector<int16_t> samples;
    size_t room = SIZE_MAX;
    int overflows = 0;
    std::vector<uint32_t> sampleRates;
    int writesWithoutSampleRate = 0;
    size_t pending = 0;
    int turns = 0;
    int finishes = 0;
    int discards = 0;

    void SetSampleRate(uint32_t sampleRate) override
    {
        sampleRates.push_back(sampleRate);
    }

    size_t FreeSamples() const override
    {
        return room;
    }

    void Write(int16_t sample) override
    {
        if (sampleRates.empty())
            writesWithoutSampleRate++;
        if (room == 0)
            overflows++;
        else
            room--;
        samples.push_back(sample);
        pending++;
    }

    size_t PendingSamples() const override
    {
        return pending;
    }

    void Finish() override
    {
        finishes++;
    }

    void Discard() override
    {
        pending = 0;
        discards++;
    }

    void Advance() override
    {
        turns++;
    }

    // Le haut-parleur a joué tout ce qui attendait.
    void PlayEverything()
    {
        pending = 0;
    }
};

#endif
