#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/LoginFakes.h"
#include "BluetoothConfiguration.h"
#include "BluetoothResultNotifier.h"
#include "ConfigurationMailbox.h"
#include "ConfigurationStore.h"

// Garde les notifications de `result`, dans l'ordre.
class FakeBluetoothResultNotifier : public BluetoothResultNotifier
{
public:
    std::vector<std::string> notified;

    void Notify(const std::string &result) override
    {
        notified.push_back(result);
    }
};

class BluetoothConfigurationTest : public ::testing::Test
{
protected:
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
    FakeTaskLock lock;
    ConfigurationMailbox mailbox{lock};
    FakeBluetoothResultNotifier notifier;
    FakeClock clock;
    FakeRestarter restarter;
    BluetoothConfiguration bluetooth{mailbox, store, notifier, clock, restarter};

    // Une écriture reçue par la tâche Bluetooth, puis le tour suivant de la tâche principale.
    void Write(const std::string &written)
    {
        mailbox.Deposit(written);
        bluetooth.Poll();
    }
};

const std::string ValidWifiAndAccount =
    R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","accountName":"quiz_buzzer_01","accountPassword":"account-secret"})";

// Sans configuration enregistrée, l'hôte et le port du hub restent vides (décision #239 : le bloc garde ses six clés, ces deux-là ignorées).
TEST_F(BluetoothConfigurationTest, SavesAValidWifiAndAccount)
{
    Write(ValidWifiAndAccount);

    EXPECT_EQ(store.LoadAsSaved(), std::optional<BuzzerConfiguration>(BuzzerConfiguration{"Maison", "wifi-secret", "", 0, "quiz_buzzer_01", "account-secret"}));
}

TEST_F(BluetoothConfigurationTest, NotifiesThatAValidWriteIsSaved)
{
    Write(ValidWifiAndAccount);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

TEST_F(BluetoothConfigurationTest, RestartsTwoSecondsAfterAValidWrite)
{
    Write(ValidWifiAndAccount);

    clock.Advance(2000);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 1);
}

// Le temps que la notification parte (US-FW-024 CA-4).
TEST_F(BluetoothConfigurationTest, DoesNotRestartBeforeTwoSecondsAfterAValidWrite)
{
    Write(ValidWifiAndAccount);

    clock.Advance(1999);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

const std::string ValidWifiOnly = R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret"})";

// US-FW-024 CA-4 : le Wi-Fi est remplacé, le compte gardé.
TEST_F(BluetoothConfigurationTest, KeepsTheSavedAccountWhenOnlyTheWifiIsWritten)
{
    BuzzerConfiguration saved = ValidConfiguration();
    saved.hubHost = "";
    saved.hubPort = 0;
    store.Save(saved);

    Write(ValidWifiOnly);

    EXPECT_EQ(store.LoadAsSaved(), std::optional<BuzzerConfiguration>(BuzzerConfiguration{"Bureau", "bureau-secret", "", 0, "quiz_buzzer_01", "account-secret"}));
}

// Décision #239 : le bloc garde ses six clés ; l'hôte et le port du hub, que le Bluetooth ne porte pas, restent tels qu'enregistrés.
TEST_F(BluetoothConfigurationTest, KeepsTheSavedHubAddress)
{
    store.Save(ValidConfiguration());

    Write(ValidWifiAndAccount);

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->hubHost, "192.168.1.183");
    EXPECT_EQ(store.LoadAsSaved()->hubPort, 3000);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
