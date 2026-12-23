#ifdef BOARD_CROWPANEL_ADVANCE
#include "I2sSpeaker.h"
#include "StereoFrames.h"

namespace
{
    // Brochage de la CrowPanel Advance 5.0 (décision #184), confirmé par les exemples officiels d'Elecrow (lesson-02 et lesson-10).
    // La carte microSD prend les mêmes broches : le sélecteur S1/S0 de la carte est à 0/0 (MIC & SPK).
    constexpr gpio_num_t BitClockPin = GPIO_NUM_5;
    constexpr gpio_num_t WordSelectPin = GPIO_NUM_6;
    constexpr gpio_num_t DataOutPin = GPIO_NUM_4;

    // Une trame : un échantillon 16 bits par canal.
    constexpr size_t FrameBytes = 2 * sizeof(int16_t);

    // L'avance du haut-parleur : 32 tampons DMA de 256 trames, 32 Kio de RAM interne, soit 170 ms à 48 kHz et 185 ms à 44,1 kHz.
    // `loop()` ne le nourrit pas pendant qu'il dessine, et un écran entier prend de l'ordre de 130 ms (estimé pour l'Advance d'après
    // les 104 ms mesurés sur le Basic). De petits tampons : un son qui commence n'en attend qu'un ou deux.
    constexpr uint32_t DmaBufferCount = 32;
    constexpr uint32_t DmaBufferFrames = 256;
    constexpr size_t DmaBufferBytes = DmaBufferFrames * FrameBytes;
    constexpr size_t DmaBytes = DmaBufferCount * DmaBufferBytes;

    // Une écriture n'attend jamais qu'un tampon DMA se libère (CA-10).
    constexpr uint32_t NoWait = 0;
}

bool I2sSpeaker::Begin()
{
    i2s_chan_config_t channelConfig = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    channelConfig.dma_desc_num = DmaBufferCount;
    channelConfig.dma_frame_num = DmaBufferFrames;
    // Sans échantillon à jouer, le DMA envoie du silence au lieu de rejouer ses derniers tampons.
    channelConfig.auto_clear = true;
    if (i2s_new_channel(&channelConfig, &channel, nullptr) != ESP_OK)
    {
        channel = nullptr;
        return false;
    }

    i2s_std_config_t config{};
    config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(currentSampleRate);
    // Le haut-parleur des cartes V1.2 et suivantes est sur le canal droit : chaque échantillon part sur les deux (décision #188).
    config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
    config.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    config.gpio_cfg.bclk = BitClockPin;
    config.gpio_cfg.ws = WordSelectPin;
    config.gpio_cfg.dout = DataOutPin;
    config.gpio_cfg.din = I2S_GPIO_UNUSED;
    if (i2s_channel_init_std_mode(channel, &config) != ESP_OK || i2s_channel_enable(channel) != ESP_OK)
    {
        i2s_del_channel(channel);
        channel = nullptr;
        return false;
    }
    return true;
}

size_t I2sSpeaker::TakeWithoutWaiting(const int16_t *samples, size_t count)
{
    // Sans pilote, les échantillons sont perdus : gardés, ils bloqueraient le son, et la file derrière lui.
    if (channel == nullptr)
        return count;
    return WriteOnBothChannels(samples, count,
                               [this](const int16_t *frames, size_t frameCount)
                               {
                                   size_t writtenBytes = 0;
                                   i2s_channel_write(channel, frames, frameCount * FrameBytes, &writtenBytes, NoWait);
                                   return writtenBytes / FrameBytes;
                               });
}

void I2sSpeaker::SetSampleRate(uint32_t sampleRate)
{
    // Changer d'horloge arrête le canal : inutile entre deux sons de même fréquence.
    if (channel == nullptr || sampleRate == currentSampleRate)
        return;
    currentSampleRate = sampleRate;
    i2s_channel_disable(channel);
    const i2s_std_clk_config_t clock = I2S_STD_CLK_DEFAULT_CONFIG(sampleRate);
    i2s_channel_reconfig_std_clock(channel, &clock);
    Restart();
}

void I2sSpeaker::Silence()
{
    if (channel == nullptr)
        return;
    i2s_channel_disable(channel);
    Restart();
}

// Relance le canal arrêté, vide et prêt. Le pilote ne vide pas ses tampons à l'arrêt : sans le premier remplissage, la fin du son
// coupé se rejouerait. Et il n'écrit, une fois relancé, que dans un tampon déjà joué : sans le second, court, le son suivant
// attendrait un tour complet du DMA (une seconde à 8 kHz).
void I2sSpeaker::Restart()
{
    Preload(DmaBytes);
    i2s_channel_enable(channel);
    i2s_channel_disable(channel);
    Preload(DmaBufferBytes);
    i2s_channel_enable(channel);
}

void I2sSpeaker::Preload(size_t bytes)
{
    static constexpr uint8_t silence[DmaBufferBytes] = {};
    for (size_t loaded = 0; loaded < bytes; loaded += DmaBufferBytes)
    {
        size_t taken = 0;
        i2s_channel_preload_data(channel, silence, DmaBufferBytes, &taken);
    }
}
#endif
