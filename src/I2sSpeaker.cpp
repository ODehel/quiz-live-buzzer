#include <driver/i2s.h>
#include "I2sSpeaker.h"

namespace
{
    constexpr i2s_port_t Port = I2S_NUM_0;

    // Brochage de la CrowPanel Advance 5.0 (choix d'Olivier, décision #184), confirmé par les exemples officiels d'Elecrow
    // (lesson-02 et lesson-10) ; le schéma n'est pas lu, et un commutateur DIP partage ces broches avec la microSD (dette).
    constexpr int BitClockPin = 5;
    constexpr int WordSelectPin = 6;
    constexpr int DataOutPin = 4;

    // La fréquence des sons système (CA-11) ; chaque jingle donne la sienne avant son premier échantillon (CA-12).
    constexpr uint32_t InitialSampleRate = 16000;

    // Huit tampons DMA de 256 échantillons mono 16 bits (4 Kio de RAM interne) : 128 ms à 16 kHz, 43 ms à 48 kHz ; non mesuré.
    constexpr int DmaBufferCount = 8;
    constexpr int DmaBufferSamples = 256;

    // Une écriture n'attend jamais qu'un tampon DMA se libère (CA-10).
    constexpr TickType_t NoWait = 0;
}

void I2sSpeaker::Begin()
{
    i2s_config_t config{};
    config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
    config.sample_rate = InitialSampleRate;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    // Le haut-parleur des cartes V1.2 et V1.3 est sur le canal droit (exemple Elecrow lesson-10) : dette « Sortie I²S : canal
    // gauche seul, haut-parleur sur le canal droit ».
    config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
    config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    config.dma_buf_count = DmaBufferCount;
    config.dma_buf_len = DmaBufferSamples;
    // Sans échantillon à jouer, le DMA envoie du silence au lieu de rejouer ses derniers tampons.
    config.tx_desc_auto_clear = true;

    i2s_pin_config_t pins{};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = BitClockPin;
    pins.ws_io_num = WordSelectPin;
    pins.data_out_num = DataOutPin;
    pins.data_in_num = I2S_PIN_NO_CHANGE;

    i2s_driver_install(Port, &config, 0, nullptr);
    i2s_set_pin(Port, &pins);
}

size_t I2sSpeaker::TakeWithoutWaiting(const int16_t *samples, size_t count)
{
    size_t writtenBytes = 0;
    i2s_write(Port, samples, count * sizeof(int16_t), &writtenBytes, NoWait);
    return writtenBytes / sizeof(int16_t);
}

void I2sSpeaker::SetSampleRate(uint32_t sampleRate)
{
    i2s_set_sample_rates(Port, sampleRate);
}

void I2sSpeaker::Silence()
{
    i2s_zero_dma_buffer(Port);
}
