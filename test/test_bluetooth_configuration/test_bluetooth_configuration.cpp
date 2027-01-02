#include <gtest/gtest.h>

#include <ArduinoJson.h>
#include <cstddef>
#include <optional>
#include <ostream>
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

// L'écriture d'Angular pour un nouveau buzzer : le Wi-Fi, le compte et l'empreinte du hub (US-FW-025 CA-5).
const std::string ValidWrite =
    R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","accountName":"quiz_buzzer_01","accountPassword":"account-secret","hubFingerprint":")" + HubFingerprint + R"("})";

TEST_F(BluetoothConfigurationTest, SavesAValidWrite)
{
    Write(ValidWrite);

    EXPECT_EQ(store.LoadAsSaved(), std::optional<BuzzerConfiguration>(BuzzerConfiguration{"Maison", "wifi-secret", "quiz_buzzer_01", "account-secret", HubFingerprint}));
}

TEST_F(BluetoothConfigurationTest, NotifiesThatAValidWriteIsSaved)
{
    Write(ValidWrite);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

TEST_F(BluetoothConfigurationTest, RestartsTwoSecondsAfterAValidWrite)
{
    Write(ValidWrite);

    clock.Advance(2000);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 1);
}

// Le temps que la notification parte (US-FW-024 CA-4).
TEST_F(BluetoothConfigurationTest, DoesNotRestartBeforeTwoSecondsAfterAValidWrite)
{
    Write(ValidWrite);

    clock.Advance(1999);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

const std::string ValidWifiOnly = R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret"})";
// L'écriture d'Angular pour un buzzer dont le compte est déjà enregistré.
const std::string ValidWifiAndFingerprint = R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","hubFingerprint":")" + HubFingerprint + R"("})";

// US-FW-024 CA-4 : le Wi-Fi est remplacé, le compte gardé.
TEST_F(BluetoothConfigurationTest, KeepsTheSavedAccountWhenOnlyTheWifiIsWritten)
{
    store.Save(ValidConfiguration());

    Write(ValidWifiOnly);

    EXPECT_EQ(store.LoadAsSaved(), std::optional<BuzzerConfiguration>(BuzzerConfiguration{"Bureau", "bureau-secret", "quiz_buzzer_01", "account-secret", HubFingerprint}));
}

// Le bloc à six clés d'un buzzer déjà configuré (US-FW-022 constat 23) : son compte est gardé.
TEST_F(BluetoothConfigurationTest, KeepsTheAccountOfAnOldSixKeyBlock)
{
    storage.block = R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","hubHost":"192.168.1.183","hubPort":3000,"accountName":"quiz_buzzer_01","accountPassword":"account-secret"})";

    Write(ValidWifiAndFingerprint);

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->accountName, "quiz_buzzer_01");
    EXPECT_EQ(store.LoadAsSaved()->accountPassword, "account-secret");
}

// US-FW-024 CA-4 : un compte écrit remplace le compte enregistré, même valide.
TEST_F(BluetoothConfigurationTest, ReplacesAValidSavedAccountWithTheWrittenOne)
{
    store.Save(ValidConfiguration());

    Write(R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","accountName":"quiz_buzzer_02","accountPassword":"other-account-secret"})");

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->accountName, "quiz_buzzer_02");
    EXPECT_EQ(store.LoadAsSaved()->accountPassword, "other-account-secret");
}

// L'écriture la plus complète, pour les champs donnés : avec le personnage.
std::string WriteOf(const BuzzerConfiguration &fields)
{
    JsonDocument document;
    document["wifiSsid"] = fields.wifiSsid;
    document["wifiPassword"] = fields.wifiPassword;
    document["accountName"] = fields.accountName;
    document["accountPassword"] = fields.accountPassword;
    document["hubFingerprint"] = fields.hubFingerprint;
    document["character"] = CharacterModelName(fields.character);
    std::string written;
    serializeJson(document, written);
    return written;
}

struct WrittenField
{
    const char *name;
    std::string BuzzerConfiguration::*field;
    std::string value;
    const char *key;
};

std::ostream &operator<<(std::ostream &out, const WrittenField &writtenField)
{
    return out << writtenField.name;
}

// Une écriture dont un seul champ est donné, les autres valides (bornes de US-FW-022 CA-7).
std::string WriteWith(const WrittenField &writtenField)
{
    BuzzerConfiguration fields = ValidConfiguration();
    fields.*writtenField.field = writtenField.value;
    return WriteOf(fields);
}

class FieldOutOfItsBoundsTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<WrittenField>
{
};

// US-FW-024 CA-5.
TEST_P(FieldOutOfItsBoundsTest, NotifiesTheInvalidField)
{
    Write(WriteWith(GetParam()));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{std::string(R"({"invalid":[")") + GetParam().key + R"("]})"});
}

TEST_P(FieldOutOfItsBoundsTest, SavesNothing)
{
    Write(WriteWith(GetParam()));

    EXPECT_EQ(storage.writeCount, 0);
}

TEST_P(FieldOutOfItsBoundsTest, NeverRestarts)
{
    Write(WriteWith(GetParam()));

    clock.Advance(2000);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, FieldOutOfItsBoundsTest,
                         ::testing::Values(WrittenField{"EmptyWifiSsid", &BuzzerConfiguration::wifiSsid, "", "wifiSsid"},
                                           WrittenField{"WifiSsidOf33Bytes", &BuzzerConfiguration::wifiSsid, std::string(33, 's'), "wifiSsid"},
                                           WrittenField{"WifiPasswordOf7Bytes", &BuzzerConfiguration::wifiPassword, std::string(7, 'p'), "wifiPassword"},
                                           WrittenField{"WifiPasswordOf64Bytes", &BuzzerConfiguration::wifiPassword, std::string(64, 'p'), "wifiPassword"},
                                           WrittenField{"EmptyAccountName", &BuzzerConfiguration::accountName, "", "accountName"},
                                           WrittenField{"AccountNameOf65Bytes", &BuzzerConfiguration::accountName, std::string(65, 'n'), "accountName"},
                                           WrittenField{"AccountPasswordOf11Bytes", &BuzzerConfiguration::accountPassword, std::string(11, 'p'), "accountPassword"},
                                           WrittenField{"AccountPasswordOf73Bytes", &BuzzerConfiguration::accountPassword, std::string(73, 'p'), "accountPassword"},
                                           WrittenField{"EmptyHubFingerprint", &BuzzerConfiguration::hubFingerprint, "", "hubFingerprint"},
                                           WrittenField{"HubFingerprintOf63Digits", &BuzzerConfiguration::hubFingerprint, std::string(63, 'a'), "hubFingerprint"},
                                           WrittenField{"HubFingerprintOf65Digits", &BuzzerConfiguration::hubFingerprint, std::string(65, 'a'), "hubFingerprint"},
                                           WrittenField{"HubFingerprintWithANonHexadecimalCharacter", &BuzzerConfiguration::hubFingerprint, std::string(63, 'a') + "g", "hubFingerprint"}),
                         [](const ::testing::TestParamInfo<WrittenField> &info)
                         { return std::string(info.param.name); });

class FieldWithinItsBoundsTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<WrittenField>
{
};

TEST_P(FieldWithinItsBoundsTest, IsSaved)
{
    Write(WriteWith(GetParam()));

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ((*store.LoadAsSaved()).*GetParam().field, GetParam().value);
    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, FieldWithinItsBoundsTest,
                         ::testing::Values(WrittenField{"WifiSsidOf1Byte", &BuzzerConfiguration::wifiSsid, "s", "wifiSsid"},
                                           WrittenField{"WifiSsidOf32Bytes", &BuzzerConfiguration::wifiSsid, std::string(32, 's'), "wifiSsid"},
                                           WrittenField{"WifiPasswordOf8Bytes", &BuzzerConfiguration::wifiPassword, std::string(8, 'p'), "wifiPassword"},
                                           WrittenField{"WifiPasswordOf63Bytes", &BuzzerConfiguration::wifiPassword, std::string(63, 'p'), "wifiPassword"},
                                           WrittenField{"AccountNameOf1Byte", &BuzzerConfiguration::accountName, "n", "accountName"},
                                           WrittenField{"AccountNameOf64Bytes", &BuzzerConfiguration::accountName, std::string(64, 'n'), "accountName"},
                                           WrittenField{"AccountPasswordOf12Bytes", &BuzzerConfiguration::accountPassword, std::string(12, 'p'), "accountPassword"},
                                           WrittenField{"AccountPasswordOf72Bytes", &BuzzerConfiguration::accountPassword, std::string(72, 'p'), "accountPassword"},
                                           WrittenField{"HubFingerprintOf64Digits", &BuzzerConfiguration::hubFingerprint, std::string(64, 'a'), "hubFingerprint"}),
                         [](const ::testing::TestParamInfo<WrittenField> &info)
                         { return std::string(info.param.name); });

struct HalfAccount
{
    const char *name;
    std::string written;
};

std::ostream &operator<<(std::ostream &out, const HalfAccount &halfAccount)
{
    return out << halfAccount.name;
}

// US-FW-024 CA-5 : un seul des deux champs du compte, même valide, rend les deux fautifs ; le compte enregistré n'y supplée pas.
class HalfAccountTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<HalfAccount>
{
};

TEST_P(HalfAccountTest, NotifiesBothAccountFields)
{
    store.Save(ValidConfiguration());

    Write(GetParam().written);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["accountName","accountPassword"]})"});
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, HalfAccountTest,
                         ::testing::Values(HalfAccount{"NameOnly", R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","accountName":"quiz_buzzer_02"})"},
                                           HalfAccount{"PasswordOnly", R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","accountPassword":"another-secret"})"}),
                         [](const ::testing::TestParamInfo<HalfAccount> &info)
                         { return std::string(info.param.name); });

struct SavedState
{
    const char *name;
    std::optional<BuzzerConfiguration> saved;
};

std::ostream &operator<<(std::ostream &out, const SavedState &savedState)
{
    return out << savedState.name;
}

BuzzerConfiguration WithSavedAccount(const std::string &accountName, const std::string &accountPassword)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.accountName = accountName;
    configuration.accountPassword = accountPassword;
    return configuration;
}

// US-FW-024 CA-5 : aucun compte écrit et aucun compte valide enregistré, les deux champs du compte sont fautifs.
class WithoutAValidSavedAccountTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<SavedState>
{
};

TEST_P(WithoutAValidSavedAccountTest, AWifiAndAFingerprintNotifyBothAccountFields)
{
    if (GetParam().saved)
        store.Save(*GetParam().saved);

    Write(ValidWifiAndFingerprint);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["accountName","accountPassword"]})"});
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, WithoutAValidSavedAccountTest,
                         ::testing::Values(SavedState{"NothingSaved", std::nullopt},
                                           SavedState{"EmptySavedAccount", WithSavedAccount("", "")},
                                           SavedState{"SavedNameOutOfItsBounds", WithSavedAccount(std::string(65, 'n'), "account-secret")},
                                           SavedState{"SavedPasswordOutOfItsBounds", WithSavedAccount("quiz_buzzer_01", std::string(11, 'p'))}),
                         [](const ::testing::TestParamInfo<SavedState> &info)
                         { return std::string(info.param.name); });

// US-FW-024 CA-5, US-FW-025 CA-6 : l'ordre wifiSsid, wifiPassword, accountName, accountPassword, hubFingerprint, quel que soit celui des clés écrites ; sans compte ni empreinte, écrits ou enregistrés.
TEST_F(BluetoothConfigurationTest, NotifiesTheInvalidFieldsInTheOrderOfTheContract)
{
    Write(R"({"wifiPassword":"short","wifiSsid":""})");

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["wifiSsid","wifiPassword","accountName","accountPassword","hubFingerprint"]})"});
}

// Ce que rend une écriture illisible ou trop longue : les quatre champs de US-FW-024 CA-5, sans `hubFingerprint` (US-FW-025 ne change pas ce cas).
const std::string AllFourFieldsInvalid = R"({"invalid":["wifiSsid","wifiPassword","accountName","accountPassword"]})";

// US-FW-024 CA-5 : un JSON illisible rend les quatre champs fautifs, même avec un compte valide enregistré.
TEST_F(BluetoothConfigurationTest, AnUnreadableWriteNotifiesTheFourFields)
{
    store.Save(ValidConfiguration());

    Write(R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret")");

    EXPECT_EQ(notifier.notified, std::vector<std::string>{AllFourFieldsInvalid});
}

// Une écriture valide allongée jusqu'à `size` octets par une clé inconnue (ignorée, CA-5).
std::string ValidWriteOf(size_t size)
{
    const std::string start = ValidWrite.substr(0, ValidWrite.size() - 1) + R"(,"padding":")";
    const std::string end = R"("})";
    return start + std::string(size - start.size() - end.size(), 'x') + end;
}

// US-FW-024 CA-5 : plus de 512 octets (la taille maximale d'un attribut) rend les quatre champs fautifs.
TEST_F(BluetoothConfigurationTest, AWriteOf513BytesNotifiesTheFourFields)
{
    Write(ValidWriteOf(513));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{AllFourFieldsInvalid});
}

TEST_F(BluetoothConfigurationTest, AWriteOf512BytesIsSaved)
{
    Write(ValidWriteOf(512));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

// US-FW-025 CA-5, US-FW-014 CA-9 : les six champs à leur longueur maximale tiennent dans les 512 octets, sans caractère que JSON échappe.
TEST_F(BluetoothConfigurationTest, TheLongestConfigurationFitsInAWrite)
{
    const std::string longest = WriteOf(BuzzerConfiguration{std::string(32, 's'), std::string(63, 'p'), std::string(64, 'n'), std::string(72, 'a'), HubFingerprint, CharacterModel::Female});

    Write(longest);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"}) << longest.size() << " bytes";
}

// Choix de Claude (constat reporté d'office) : un JSON lisible qui n'est pas un objet n'est pas l'écriture du contrat, il est illisible (CA-5).
class NotAnObjectTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<const char *>
{
};

TEST_P(NotAnObjectTest, NotifiesTheFourFields)
{
    store.Save(ValidConfiguration());

    Write(GetParam());

    EXPECT_EQ(notifier.notified, std::vector<std::string>{AllFourFieldsInvalid});
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, NotAnObjectTest, ::testing::Values(R"(["Bureau","bureau-secret"])", R"("Bureau")", "42", "null"));

// US-FW-024 CA-7 : une écriture valide pendant l'attente réenregistre et repousse le redémarrage de 2 s.
TEST_F(BluetoothConfigurationTest, AValidWriteDuringTheWaitPostponesTheRestart)
{
    Write(ValidWrite);
    clock.Advance(1500);
    Write(ValidWifiOnly);

    clock.Advance(1999);
    bluetooth.Poll();
    EXPECT_EQ(restarter.restartCount, 0);
    clock.Advance(1);
    bluetooth.Poll();
    EXPECT_EQ(restarter.restartCount, 1);
}

TEST_F(BluetoothConfigurationTest, AValidWriteDuringTheWaitIsSavedAgain)
{
    Write(ValidWrite);
    clock.Advance(1500);

    Write(ValidWifiOnly);

    EXPECT_EQ(storage.writeCount, 2);
    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->wifiSsid, "Bureau");
}

// Choix de Claude (constat reporté d'office) : une écriture invalide pendant l'attente n'enregistre rien et ne touche pas au redémarrage
// déjà prévu, qui applique la dernière écriture valide (CA-5 : « aucun redémarrage » de son fait).
TEST_F(BluetoothConfigurationTest, AnInvalidWriteDuringTheWaitKeepsTheRestartAlreadyPlanned)
{
    Write(ValidWrite);
    clock.Advance(1500);
    Write(R"({"wifiSsid":""})");

    clock.Advance(500);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 1);
}

TEST_F(BluetoothConfigurationTest, NotifiesNothingWithoutAWrite)
{
    bluetooth.Poll();

    EXPECT_TRUE(notifier.notified.empty());
}

TEST_F(BluetoothConfigurationTest, NeverRestartsWithoutAWrite)
{
    clock.Advance(2000);
    bluetooth.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

// Une autre empreinte valide que celle enregistrée par `ValidConfiguration` : celle d'un autre hub, en majuscules.
const std::string OtherFingerprint = "FEDCBA9876543210FEDCBA9876543210FEDCBA9876543210FEDCBA9876543210";

// US-FW-025 CA-5 : l'empreinte écrite par Angular remplace celle enregistrée (un autre hub, ou un nouveau certificat).
TEST_F(BluetoothConfigurationTest, SavesTheWrittenHubFingerprint)
{
    store.Save(ValidConfiguration());

    Write(R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","hubFingerprint":")" + OtherFingerprint + R"("})");

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->hubFingerprint, OtherFingerprint);
    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

struct FingerprintLessWrite
{
    const char *name;
    std::string saved;
    std::string written;
};

std::ostream &operator<<(std::ostream &out, const FingerprintLessWrite &write)
{
    return out << write.name;
}

// US-FW-025 CA-6, CA-9 : le compte enregistré est valide, mais aucune empreinte valide n'est écrite ni enregistrée.
class WithoutAValidHubFingerprintTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<FingerprintLessWrite>
{
};

TEST_P(WithoutAValidHubFingerprintTest, NotifiesTheHubFingerprintAndSavesNothing)
{
    BuzzerConfiguration saved = ValidConfiguration();
    saved.hubFingerprint = GetParam().saved;
    store.Save(saved);

    Write(GetParam().written);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["hubFingerprint"]})"});
    EXPECT_EQ(storage.writeCount, 1);
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, WithoutAValidHubFingerprintTest,
                         ::testing::Values(FingerprintLessWrite{"NeitherWrittenNorSaved", "", ValidWifiOnly},
                                           FingerprintLessWrite{"NotWrittenAndSavedInvalid", std::string(63, 'a'), ValidWifiOnly},
                                           FingerprintLessWrite{"WrittenAsANumber", HubFingerprint, R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","hubFingerprint":12345})"}),
                         [](const ::testing::TestParamInfo<FingerprintLessWrite> &info)
                         { return std::string(info.param.name); });

// US-FW-025 CA-6 : sans le champ, l'empreinte enregistrée est gardée ; un champ à null n'est pas écrit, comme ceux du compte.
TEST_F(BluetoothConfigurationTest, AHubFingerprintWrittenAsNullKeepsTheSavedOne)
{
    store.Save(ValidConfiguration());

    Write(R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","hubFingerprint":null})");

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->hubFingerprint, HubFingerprint);
    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

// Choix de Claude (constat reporté d'office) : un champ d'un autre type qu'un texte est lu vide, donc hors bornes, comme le bloc enregistré (US-FW-022 CA-8).
TEST_F(BluetoothConfigurationTest, AFieldThatIsNotATextIsInvalid)
{
    store.Save(ValidConfiguration());

    Write(R"({"wifiSsid":12345678,"wifiPassword":"bureau-secret"})");

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["wifiSsid"]})"});
}

// Choix de Claude (constat reporté d'office) : un champ du compte à null n'est pas écrit ; deux à null gardent le compte enregistré (CA-4).
TEST_F(BluetoothConfigurationTest, AnAccountWrittenAsNullKeepsTheSavedAccount)
{
    store.Save(ValidConfiguration());

    Write(R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","accountName":null,"accountPassword":null})");

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->accountName, "quiz_buzzer_01");
    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
}

// Un buzzer déjà appairé, réglé au féminin.
BuzzerConfiguration FemaleConfiguration()
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.character = CharacterModel::Female;
    return configuration;
}

// Une écriture du Wi-Fi seul, avec le personnage donné en JSON.
std::string WriteWithCharacter(const std::string &characterJson)
{
    return R"({"wifiSsid":"Bureau","wifiPassword":"bureau-secret","character":)" + characterJson + "}";
}

// US-FW-014 CA-9 : le personnage choisi à l'appairage remplace celui enregistré, dans les deux sens.
TEST_F(BluetoothConfigurationTest, SavesTheWrittenFemaleCharacter)
{
    store.Save(ValidConfiguration());

    Write(WriteWithCharacter(R"("female")"));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
    EXPECT_EQ(store.LoadAsSaved()->character, CharacterModel::Female);
}

TEST_F(BluetoothConfigurationTest, SavesTheWrittenMaleCharacter)
{
    store.Save(FemaleConfiguration());

    Write(WriteWithCharacter(R"("male")"));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
    EXPECT_EQ(store.LoadAsSaved()->character, CharacterModel::Male);
}

// US-FW-014 CA-9 : l'écriture d'un Angular qui ne connaît pas le champ.
TEST_F(BluetoothConfigurationTest, AWriteWithoutCharacterKeepsTheSavedOne)
{
    store.Save(FemaleConfiguration());

    Write(ValidWifiAndFingerprint);

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
    EXPECT_EQ(store.LoadAsSaved()->character, CharacterModel::Female);
}

TEST_F(BluetoothConfigurationTest, AWriteWithoutCharacterMakesANewBuzzerMale)
{
    Write(ValidWrite);

    ASSERT_TRUE(store.LoadAsSaved().has_value());
    EXPECT_EQ(store.LoadAsSaved()->character, CharacterModel::Male);
}

// Un champ à null n'est pas écrit, comme les autres champs facultatifs.
TEST_F(BluetoothConfigurationTest, ACharacterWrittenAsNullKeepsTheSavedOne)
{
    store.Save(FemaleConfiguration());

    Write(WriteWithCharacter("null"));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"saved":true})"});
    EXPECT_EQ(store.LoadAsSaved()->character, CharacterModel::Female);
}

class InvalidCharacterTest : public BluetoothConfigurationTest, public ::testing::WithParamInterface<const char *>
{
};

// US-FW-014 CA-9, US-FW-024 CA-5.
TEST_P(InvalidCharacterTest, NotifiesTheCharacterAndSavesNothing)
{
    store.Save(ValidConfiguration());

    Write(WriteWithCharacter(GetParam()));

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["character"]})"});
    EXPECT_EQ(storage.writeCount, 1);
}

INSTANTIATE_TEST_SUITE_P(BluetoothConfigurationTest, InvalidCharacterTest, ::testing::Values(R"("robot")", R"("Female")", R"("")", "1", "true", R"(["female"])"));

// US-FW-024 CA-5 : `character` est le dernier champ de l'ordre du contrat.
TEST_F(BluetoothConfigurationTest, NotifiesTheInvalidCharacterAfterTheOtherFields)
{
    Write(R"({"character":"robot","wifiPassword":"short","wifiSsid":""})");

    EXPECT_EQ(notifier.notified, std::vector<std::string>{R"({"invalid":["wifiSsid","wifiPassword","accountName","accountPassword","hubFingerprint","character"]})"});
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
