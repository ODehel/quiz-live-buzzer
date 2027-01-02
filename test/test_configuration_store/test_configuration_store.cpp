#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "ConfigurationStore.h"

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

struct TextField
{
    const char *name;
    std::string BuzzerConfiguration::*field;
};

std::ostream &operator<<(std::ostream &out, const TextField &textField)
{
    return out << textField.name;
}

class NullByteInTextFieldTest : public ConfigurationStoreTest, public ::testing::WithParamInterface<TextField>
{
};

// Aucune normalisation (CA-7) : un octet 0x00 accepté par la validation revient octet pour octet, quel que soit le champ texte.
TEST_P(NullByteInTextFieldTest, IsLoadedBackUnchanged)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    (configuration.*GetParam().field).insert(1, 1, '\0');
    store.Save(configuration);

    const std::optional<BuzzerConfiguration> loaded = store.Load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(*loaded, configuration);
}

INSTANTIATE_TEST_SUITE_P(
    ConfigurationStoreTest,
    NullByteInTextFieldTest,
    ::testing::Values(TextField{"WifiSsid", &BuzzerConfiguration::wifiSsid}, TextField{"WifiPassword", &BuzzerConfiguration::wifiPassword},
                      TextField{"AccountName", &BuzzerConfiguration::accountName},
                      TextField{"AccountPassword", &BuzzerConfiguration::accountPassword}),
    [](const ::testing::TestParamInfo<TextField> &info)
    { return std::string(info.param.name); });

TEST_F(ConfigurationStoreTest, ASavedConfigurationOutOfItsBoundsIsAbsent)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.wifiPassword = "short";
    store.Save(configuration);

    EXPECT_FALSE(store.Load().has_value());
}

// Le format du bloc (CA-17) : six clés, dont l'empreinte du hub (US-FW-025 CA-4), sans son adresse, qui se cherche sur le réseau (US-FW-023), et le personnage (US-FW-014 CA-9).
TEST_F(ConfigurationStoreTest, SavesTheSixFieldsInOneBlock)
{
    store.Save(ValidConfiguration());

    EXPECT_EQ(storage.block, R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","accountName":"quiz_buzzer_01","accountPassword":"account-secret","hubFingerprint":")" + HubFingerprint + R"(","character":"male"})");
}

TEST_F(ConfigurationStoreTest, LoadsTheSavedFemaleCharacter)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.character = CharacterModel::Female;
    store.Save(configuration);

    const std::optional<BuzzerConfiguration> loaded = store.Load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->character, CharacterModel::Female);
}

struct SixKeyBlock
{
    const char *name;
    std::string block;
};

std::ostream &operator<<(std::ostream &out, const SixKeyBlock &sixKeyBlock)
{
    return out << sixKeyBlock.name;
}

// US-FW-022 CA-8, constat 23 : le bloc à six clés d'un ancien buzzer reste lisible, quelle que soit l'adresse du hub qu'il porte ; il n'a pas d'empreinte (US-FW-025 CA-9).
class SixKeyBlockTest : public ConfigurationStoreTest, public ::testing::WithParamInterface<SixKeyBlock>
{
};

TEST_P(SixKeyBlockTest, IsLoadedAsSavedWithoutItsHubAddress)
{
    storage.block = GetParam().block;

    const std::optional<BuzzerConfiguration> loaded = store.LoadAsSaved();

    BuzzerConfiguration withoutFingerprint = ValidConfiguration();
    withoutFingerprint.hubFingerprint = "";
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(*loaded, withoutFingerprint);
}

TEST_P(SixKeyBlockTest, IsNotAValidConfiguration)
{
    storage.block = GetParam().block;

    EXPECT_FALSE(store.Load().has_value());
}

INSTANTIATE_TEST_SUITE_P(
    ConfigurationStoreTest,
    SixKeyBlockTest,
    ::testing::Values(
        SixKeyBlock{"WithAHubAddress",
                    R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","hubHost":"192.168.1.183","hubPort":3000,"accountName":"quiz_buzzer_01","accountPassword":"account-secret"})"},
        SixKeyBlock{"WithAnEmptyHubAddress",
                    R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","hubHost":"","hubPort":0,"accountName":"quiz_buzzer_01","accountPassword":"account-secret"})"}),
    [](const ::testing::TestParamInfo<SixKeyBlock> &info)
    { return std::string(info.param.name); });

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

// Le bloc valide relu en document, changé, puis réécrit : un seul défaut par cas, le reste du bloc valide intact.
// Les clés sont écrites en clair : elles figent le format du bloc déjà enregistré dans les buzzers.
template <typename Change>
std::string Changed(const std::string &validBlock, Change change)
{
    JsonDocument document;
    deserializeJson(document, validBlock);
    change(document);
    std::string block;
    serializeJson(document, block);
    return block;
}

struct UnusableBlock
{
    const char *name;
    std::string (*fromValidBlock)(const std::string &validBlock);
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
    store.Save(ValidConfiguration());
    storage.block = GetParam().fromValidBlock(*storage.block);

    EXPECT_FALSE(store.Load().has_value());
}

INSTANTIATE_TEST_SUITE_P(
    ConfigurationStoreTest,
    UnusableSavedBlockTest,
    ::testing::Values(
        UnusableBlock{"EmptyText", [](const std::string &) { return std::string(); }},
        UnusableBlock{"NotJson", [](const std::string &) { return std::string("not json at all"); }},
        UnusableBlock{"Array",
                      [](const std::string &validBlock)
                      {
                          return Changed(validBlock,
                                         [](JsonDocument &document)
                                         {
                                             JsonDocument values;
                                             for (JsonPair pair : document.as<JsonObject>())
                                                 values.add(pair.value());
                                             document = values;
                                         });
                      }},
        UnusableBlock{"AccountPasswordMissing",
                      [](const std::string &validBlock) { return Changed(validBlock, [](JsonDocument &document) { document.remove("accountPassword"); }); }},
        UnusableBlock{"HubFingerprintMissing",
                      [](const std::string &validBlock) { return Changed(validBlock, [](JsonDocument &document) { document.remove("hubFingerprint"); }); }},
        UnusableBlock{"WifiSsidAsNumber",
                      [](const std::string &validBlock) { return Changed(validBlock, [](JsonDocument &document) { document["wifiSsid"] = 12345; }); }},
        UnusableBlock{"AccountPasswordNull",
                      [](const std::string &validBlock) { return Changed(validBlock, [](JsonDocument &document) { document["accountPassword"] = nullptr; }); }}),
    [](const ::testing::TestParamInfo<UnusableBlock> &info)
    { return std::string(info.param.name); });

struct SavedCharacter
{
    const char *name;
    void (*change)(JsonDocument &document);
};

std::ostream &operator<<(std::ostream &out, const SavedCharacter &savedCharacter)
{
    return out << savedCharacter.name;
}

class WithoutAUsableSavedCharacterTest : public ConfigurationStoreTest, public ::testing::WithParamInterface<SavedCharacter>
{
};

// US-FW-014 CA-9 : un buzzer appairé avant ce réglage reste configuré, et masculin ; le personnage ne rend jamais une configuration inutilisable.
TEST_P(WithoutAUsableSavedCharacterTest, TheConfigurationIsLoadedWithTheMaleCharacter)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.character = CharacterModel::Female;
    store.Save(configuration);
    storage.block = Changed(*storage.block, GetParam().change);

    const std::optional<BuzzerConfiguration> loaded = store.Load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(*loaded, ValidConfiguration());
}

INSTANTIATE_TEST_SUITE_P(ConfigurationStoreTest, WithoutAUsableSavedCharacterTest,
                         ::testing::Values(SavedCharacter{"Missing", [](JsonDocument &document) { document.remove("character"); }},
                                           SavedCharacter{"Unknown", [](JsonDocument &document) { document["character"] = "robot"; }},
                                           SavedCharacter{"Number", [](JsonDocument &document) { document["character"] = 1; }}),
                         [](const ::testing::TestParamInfo<SavedCharacter> &info)
                         { return std::string(info.param.name); });

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
