#ifndef WAV_STREAM_DECODER_H
#define WAV_STREAM_DECODER_H

#include <cstddef>
#include <cstdint>
#include "WavHeaderReader.h"

class WavStreamDecoder
{
public:
    template <typename Sink> void Feed(const uint8_t *bytes, size_t length, Sink &&sink)
    {
        size_t used = header.Feed(bytes, length);
        for (; used + 1 < length; used += 2)
            sink(static_cast<int16_t>(bytes[used] | bytes[used + 1] << 8));
    }

private:
    WavHeaderReader header;
};

#endif
