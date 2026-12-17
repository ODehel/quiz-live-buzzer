#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <string>
#include "ConfigurationStore.h"

class FakeConfigurationStorage : public ConfigurationStorage
{
public:
    std::optional<std::string> block;

    std::optional<std::string> Read() override
    {
        return block;
    }

    void Write(const std::string &newBlock) override
    {
        block = newBlock;
    }
};

bool operator==(const BuzzerConfiguration &left, const BuzzerConfiguration &right)
{
    return left.wifiSsid == right.wifiSsid && left.wifiPassword == right.wifiPassword && left.hubHost == right.hubHost && left.hubPort == right.hubPort &&
           left.accountName == right.accountName && left.accountPassword == right.accountPassword;
}

BuzzerConfiguration ValidConfiguration()
{
    return BuzzerConfiguration{"Maison", "wifi-secret", "192.168.1.183", 3000, "quiz_buzzer_01", "account-secret"};
}

class ConfigurationStoreTest : public ::testing::Test
{
protected:
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
};

TEST_F(ConfigurationStoreTest, LoadsTheSavedConfigurationUnchanged)
{
    store.Save(ValidConfiguration());

    const std::optional<BuzzerConfiguration> loaded = store.Load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(*loaded, ValidConfiguration());
}

TEST_F(ConfigurationStoreTest, ASavedConfigurationOutOfItsBoundsIsAbsent)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.hubPort = 0;
    store.Save(configuration);

    EXPECT_FALSE(store.Load().has_value());
}

// Écriture interrompue simulée (CA-17) : le bloc enregistré coupé après chacun de ses octets, dernier compris.
TEST_F(ConfigurationStoreTest, ASavedBlockCutShortIsAbsentWhereverItIsCut)
{
    store.Save(ValidConfiguration());
    const std::string completeBlock = *storage.block;

    for (size_t length = 0; length < completeBlock.size(); ++length)
    {
        storage.block = completeBlock.substr(0, length);
        EXPECT_FALSE(store.Load().has_value()) << "block cut to " << length << " bytes: " << *storage.block;
    }
}

TEST_F(ConfigurationStoreTest, NoSavedBlockIsAbsent)
{
    EXPECT_FALSE(store.Load().has_value());
}

struct UnusableBlock
{
    const char *name;
    const char *block;
};

std::ostream &operator<<(std::ostream &out, const UnusableBlock &unusableBlock)
{
    return out << unusableBlock.name;
}

class UnusableSavedBlockTest : public ConfigurationStoreTest, public ::testing::WithParamInterface<UnusableBlock>
{
};

TEST_P(UnusableSavedBlockTest, IsAbsent)
{
    storage.block = GetParam().block;

    EXPECT_FALSE(store.Load().has_value());
}

// Chaque bloc ne diffère du bloc valide que par ce que dit son nom.
INSTANTIATE_TEST_SUITE_P(
    ConfigurationStoreTest,
    UnusableSavedBlockTest,
    ::testing::Values(
        UnusableBlock{"EmptyText", ""},
        UnusableBlock{"NotJson", "not json at all"},
        UnusableBlock{"Array", "[\"Maison\",\"wifi-secret\",\"192.168.1.183\",3000,\"quiz_buzzer_01\",\"account-secret\"]"},
        UnusableBlock{"AccountPasswordMissing",
                      "{\"wifiSsid\":\"Maison\",\"wifiPassword\":\"wifi-secret\",\"hubHost\":\"192.168.1.183\",\"hubPort\":3000,\"accountName\":\"quiz_buzzer_01\"}"},
        UnusableBlock{"HubPortAsText",
                      "{\"wifiSsid\":\"Maison\",\"wifiPassword\":\"wifi-secret\",\"hubHost\":\"192.168.1.183\",\"hubPort\":\"3000\",\"accountName\":\"quiz_buzzer_01\",\"accountPassword\":\"account-secret\"}"},
        UnusableBlock{"HubPortWithDecimals",
                      "{\"wifiSsid\":\"Maison\",\"wifiPassword\":\"wifi-secret\",\"hubHost\":\"192.168.1.183\",\"hubPort\":3000.5,\"accountName\":\"quiz_buzzer_01\",\"accountPassword\":\"account-secret\"}"},
        UnusableBlock{"WifiSsidAsNumber",
                      "{\"wifiSsid\":12345,\"wifiPassword\":\"wifi-secret\",\"hubHost\":\"192.168.1.183\",\"hubPort\":3000,\"accountName\":\"quiz_buzzer_01\",\"accountPassword\":\"account-secret\"}"},
        UnusableBlock{"AccountPasswordNull",
                      "{\"wifiSsid\":\"Maison\",\"wifiPassword\":\"wifi-secret\",\"hubHost\":\"192.168.1.183\",\"hubPort\":3000,\"accountName\":\"quiz_buzzer_01\",\"accountPassword\":null}"}),
    [](const ::testing::TestParamInfo<UnusableBlock> &info)
    { return std::string(info.param.name); });

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
