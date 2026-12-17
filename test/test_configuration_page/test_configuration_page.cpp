#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "ConfigurationPage.h"
#include "ConfigurationStore.h"
#include "../mocks/LoginFakes.h"

using ::testing::HasSubstr;
using ::testing::Not;

constexpr const char *EmptyPasswordNote = "Un mot de passe laissé vide garde la valeur enregistrée.";

class ConfigurationPageTest : public ::testing::Test
{
protected:
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
    FakeClock clock;
    FakeRestarter restarter;
    ConfigurationPage page{store, clock, restarter};

    PageResponse Post(const std::string &body)
    {
        return page.Post(body.size(), [body]() { return body; });
    }
};

// Le formulaire de ValidConfiguration(), tel qu'un navigateur l'envoie.
const std::string ValidFormBody =
    "wifiSsid=Maison&wifiPassword=wifi-secret&hubHost=192.168.1.183&hubPort=3000&accountName=quiz_buzzer_01&accountPassword=account-secret";
constexpr const char *SavedMessage = "Enregistré, le buzzer redémarre";

TEST_F(ConfigurationPageTest, WithoutASavedConfigurationShowsSixEmptyFieldsAndPort3000)
{
    const PageResponse response = page.Get();

    EXPECT_EQ(response.status, 200);
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"wifiSsid\" name=\"wifiSsid\" value=\"\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"password\" id=\"wifiPassword\" name=\"wifiPassword\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"hubHost\" name=\"hubHost\" value=\"\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"hubPort\" name=\"hubPort\" value=\"3000\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"accountName\" name=\"accountName\" value=\"\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"password\" id=\"accountPassword\" name=\"accountPassword\">"));
    EXPECT_THAT(response.html, HasSubstr("<form method=\"post\" action=\"/\">"));
    EXPECT_THAT(response.html, Not(HasSubstr("<script")));
}

TEST_F(ConfigurationPageTest, WithoutASavedConfigurationHasNoNoteOnEmptyPasswords)
{
    EXPECT_THAT(page.Get().html, Not(HasSubstr(EmptyPasswordNote)));
}

TEST_F(ConfigurationPageTest, WithASavedConfigurationPrefillsAllButThePasswords)
{
    store.Save(ValidConfiguration());

    const std::string html = page.Get().html;

    EXPECT_THAT(html, HasSubstr("name=\"wifiSsid\" value=\"Maison\">"));
    EXPECT_THAT(html, HasSubstr("name=\"hubHost\" value=\"192.168.1.183\">"));
    EXPECT_THAT(html, HasSubstr("name=\"hubPort\" value=\"3000\">"));
    EXPECT_THAT(html, HasSubstr("name=\"accountName\" value=\"quiz_buzzer_01\">"));
    EXPECT_THAT(html, HasSubstr("<input type=\"password\" id=\"wifiPassword\" name=\"wifiPassword\">"));
    EXPECT_THAT(html, HasSubstr("<input type=\"password\" id=\"accountPassword\" name=\"accountPassword\">"));
    EXPECT_THAT(html, Not(HasSubstr("wifi-secret")));
    EXPECT_THAT(html, Not(HasSubstr("account-secret")));
    EXPECT_THAT(html, HasSubstr(EmptyPasswordNote));
}

// « Même invalide » (CA-14) : le bloc lisible est pré-rempli tel qu'enregistré, sans passer par la validation de CA-7.
TEST_F(ConfigurationPageTest, WithASavedConfigurationOutOfItsBoundsStillPrefillsIt)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.accountPassword = "short";
    configuration.hubPort = 70000;
    store.Save(configuration);

    const std::string html = page.Get().html;

    EXPECT_THAT(html, HasSubstr("name=\"wifiSsid\" value=\"Maison\">"));
    EXPECT_THAT(html, HasSubstr("name=\"hubPort\" value=\"70000\">"));
    EXPECT_THAT(html, HasSubstr(EmptyPasswordNote));
}

TEST_F(ConfigurationPageTest, EscapesEveryPrefilledValueInHtml)
{
    store.Save(BuzzerConfiguration{"a\"b<c", "wifi-secret", "h&o'st>", 3000, "<n'a&m\"e>", "account-secret"});

    const std::string html = page.Get().html;

    EXPECT_THAT(html, HasSubstr("name=\"wifiSsid\" value=\"a&quot;b&lt;c\">"));
    EXPECT_THAT(html, HasSubstr("name=\"hubHost\" value=\"h&amp;o&#39;st&gt;\">"));
    EXPECT_THAT(html, HasSubstr("name=\"accountName\" value=\"&lt;n&#39;a&amp;m&quot;e&gt;\">"));
}

TEST_F(ConfigurationPageTest, SixValidFieldsAreSavedOnceAndTheBuzzerSaysItRestarts)
{
    const PageResponse response = Post(ValidFormBody);

    EXPECT_EQ(storage.writeCount, 1);
    EXPECT_EQ(store.Load(), ValidConfiguration());
    EXPECT_EQ(response.status, 200);
    EXPECT_THAT(response.html, HasSubstr(SavedMessage));
    EXPECT_THAT(response.html, Not(HasSubstr("<form")));
}

TEST_F(ConfigurationPageTest, RestartsTwoSecondsAfterTheSave)
{
    clock.SetNow(1000);
    Post(ValidFormBody);

    clock.SetNow(3000);
    page.Poll();

    EXPECT_EQ(restarter.restartCount, 1);
}

// La réponse part d'abord (CA-16) : rien n'est demandé pendant le POST, ni avant les 2 s.
TEST_F(ConfigurationPageTest, DoesNotRestartBeforeTwoSecondsAfterTheSave)
{
    clock.SetNow(1000);
    Post(ValidFormBody);
    EXPECT_EQ(restarter.restartCount, 0);

    clock.SetNow(2999);
    page.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

TEST_F(ConfigurationPageTest, NeverRestartsWithoutASave)
{
    clock.SetNow(60000);
    page.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
