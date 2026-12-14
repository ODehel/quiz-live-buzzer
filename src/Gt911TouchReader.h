#ifndef GT911_TOUCH_READER_H
#define GT911_TOUCH_READER_H

#include <TAMC_GT911.h>
#include "TouchPointReader.h"
#include "TouchPoint.h"
#include "TouchProjection.h"
#include "TouchPanelProfile.h"
#include "BoardPanel.h"

// Le GT911 de la carte, lu par TAMC_GT911 : le câblage (bus, adresse, remise à zéro) vient du profil de la carte (`TouchPanelProfile`).
class Gt911TouchReader : public TouchPointReader
{
private:
    const TouchPanelProfile &profile;
    enum class PinMode { Input, Output };
    enum class PinState { Low, High };
    TAMC_GT911 ts;
    TouchProjection projection{{0, 0}, {BoardPanel.width, BoardPanel.height}};
    void WriteReg(uint8_t reg, uint8_t value);
    uint8_t ReadReg(uint8_t reg);
    void SetMode(uint8_t pin, PinMode mode);
    void SetState(uint8_t pin, PinState state);
    void ResetTouchSequence();

public:
    explicit Gt911TouchReader(const TouchPanelProfile &profile);
    TouchPoint Read() override;
    void Begin();
};

#endif