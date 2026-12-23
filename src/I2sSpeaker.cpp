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
    // Elle couvre un retard du réseau ; le dessin d'un écran, plus long qu'elle (son haché au smoke du 2026-12-23), n'arrête plus le
    // son, qui a sa propre tâche (`SoundTask`).
    constexpr uint32_t DmaBufferCount = 32;
    constexpr uint32_t DmaBufferFrames = 256;
    constexpr size_t DmaBufferBytes = DmaBufferFrames * FrameBytes;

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
    isRunning = true;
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
                                   if (isRunning)
                                       i2s_channel_write(channel, frames, frameCount * FrameBytes, &writtenBytes, NoWait);
                                   else
                                       i2s_channel_preload_data(channel, frames, frameCount * FrameBytes, &writtenBytes);
                                   return writtenBytes / FrameBytes;
                               });
}

// Le canal reste arrêté jusqu'à `Play` : ses tampons se remplissent alors sans trou. En marche et au repos, le pilote changerait de
// tampon à chaque écriture, même à moitié remplie.
void I2sSpeaker::Prepare(uint32_t sampleRate)
{
    if (channel == nullptr)
        return;
    Rewind();
    if (sampleRate == currentSampleRate)
        return;
    currentSampleRate = sampleRate;
    const i2s_std_clk_config_t clock = I2S_STD_CLK_DEFAULT_CONFIG(sampleRate);
    i2s_channel_reconfig_std_clock(channel, &clock);
}

// Le pilote ne vide pas ses tampons à l'arrêt : ceux que le son ne remplit pas reçoivent du silence, sinon la fin d'un son plus
// ancien se rejouerait.
void I2sSpeaker::Play()
{
    if (channel == nullptr || isRunning)
        return;
    static constexpr uint8_t silence[DmaBufferBytes] = {};
    size_t loaded = 0;
    do
    {
        loaded = 0;
        i2s_channel_preload_data(channel, silence, DmaBufferBytes, &loaded);
    } while (loaded == DmaBufferBytes);
    i2s_channel_enable(channel);
    isRunning = true;
}

void I2sSpeaker::Silence()
{
    if (channel == nullptr)
        return;
    Rewind();
    Play();
}

// Arrête le canal, prêt à se remplir depuis son premier tampon. Seul l'arrêt d'un canal en marche y ramène le pilote : un canal
// rempli et pas encore parti est d'abord mis en marche.
void I2sSpeaker::Rewind()
{
    if (!isRunning)
        i2s_channel_enable(channel);
    i2s_channel_disable(channel);
    isRunning = false;
}
#endif
