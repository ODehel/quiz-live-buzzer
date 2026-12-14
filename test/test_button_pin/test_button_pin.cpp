#include <gtest/gtest.h>
#include "ButtonPin.h"

// CrowPanel Basic 5.0 : le bouton rouge est sur le GPIO 38, le câblage du buzzer avant ce profil (`ArduinoGpioPinReader pinBuzzReader(38)`).
TEST(ButtonPinTest, TheBasicButtonIsOnGpio38)
{
    EXPECT_EQ(ButtonPins::Basic, 38);
}

// CrowPanel Advance 5.0 : le GPIO 38 y est la ligne B4 du bus RGB de la dalle ; le microrupteur est câblé sur le GPIO 44 (RX de l'UART0,
// prise UART0-IN), contact vers la masse (choix d'Olivier du 2026-12-09, `hardware/enclosure/CDC-boitier.md` §3.3).
TEST(ButtonPinTest, TheAdvanceButtonIsOnTheUart0ReceivePin)
{
    EXPECT_EQ(ButtonPins::Advance, 44);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
