#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "ConfigurationForm.h"
#include "ConfigurationPage.h"
#include "ConfigurationRequests.h"
#include "ConfigurationStore.h"
#include "FormBodyBuffer.h"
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

// Les champs de ValidConfiguration(), tels que saisis.
ConfigurationForm ValidForm()
{
    return ConfigurationForm{"Maison", "wifi-secret", "192.168.1.183", "3000", "quiz_buzzer_01", "account-secret"};
}

// Le corps envoyé par un navigateur, pour des valeurs qui n'ont rien à encoder.
std::string BodyOf(const ConfigurationForm &form)
{
    return "wifiSsid=" + form.wifiSsid + "&wifiPassword=" + form.wifiPassword + "&hubHost=" + form.hubHost + "&hubPort=" + form.hubPort +
           "&accountName=" + form.accountName + "&accountPassword=" + form.accountPassword;
}

const std::string ValidFormBody = BodyOf(ValidForm());

// Le paragraphe d'un champ de la page : son libellé, sa saisie et son éventuel message d'erreur.
std::string FieldBlock(const std::string &html, const std::string &name)
{
    const size_t start = html.find("<label for=\"" + name + "\"");
    if (start == std::string::npos)
        return "";
    return html.substr(start, html.find("</p>", start) - start);
}

const char *const FieldNames[] = {"wifiSsid", "wifiPassword", "hubHost", "hubPort", "accountName", "accountPassword"};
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

// Un bloc illisible n'a rien à pré-remplir : la page est celle d'un buzzer sans configuration.
TEST_F(ConfigurationPageTest, WithAnUnreadableSavedBlockShowsTheEmptyForm)
{
    storage.block = "not json";

    const std::string html = page.Get().html;

    EXPECT_THAT(html, HasSubstr("name=\"hubPort\" value=\"3000\">"));
    EXPECT_THAT(html, Not(HasSubstr(EmptyPasswordNote)));
}

// Un champ manquant du bloc est lu vide, le port à 0 (comme pour CA-8) : il est pré-rempli tel quel.
TEST_F(ConfigurationPageTest, WithASavedBlockMissingItsPortPrefillsZero)
{
    storage.block = R"({"wifiSsid":"Maison","wifiPassword":"wifi-secret","hubHost":"192.168.1.183","accountName":"quiz_buzzer_01","accountPassword":"account-secret"})";

    const std::string html = page.Get().html;

    EXPECT_THAT(html, HasSubstr("name=\"wifiSsid\" value=\"Maison\">"));
    EXPECT_THAT(html, HasSubstr("name=\"hubPort\" value=\"0\">"));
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

TEST_F(ConfigurationPageTest, AnInvalidFormKeepsTheNoteOnEmptyPasswordsWhenAConfigurationIsSaved)
{
    store.Save(ValidConfiguration());
    ConfigurationForm form = ValidForm();
    form.hubPort = "0";

    EXPECT_THAT(Post(BodyOf(form)).html, HasSubstr(EmptyPasswordNote));
}

TEST_F(ConfigurationPageTest, AnInvalidFormHasNoNoteOnEmptyPasswordsWithoutASavedConfiguration)
{
    ConfigurationForm form = ValidForm();
    form.hubPort = "0";

    EXPECT_THAT(Post(BodyOf(form)).html, Not(HasSubstr(EmptyPasswordNote)));
}

// CA-15 : 1 024 octets au plus, la même borne que la ligne d'en-tête du jingle (décision #185).
TEST_F(ConfigurationPageTest, AFormOfMoreThan1024BytesIsRefusedWithoutBeingRead)
{
    bool bodyRead = false;

    const PageResponse response = page.Post(1025,
                                            [&bodyRead]()
                                            {
                                                bodyRead = true;
                                                return ValidFormBody;
                                            });

    EXPECT_FALSE(bodyRead);
    EXPECT_EQ(response.status, 413);
    EXPECT_EQ(storage.writeCount, 0);
}

TEST_F(ConfigurationPageTest, AFormOf1024BytesIsReadAndSaved)
{
    std::string body = ValidFormBody + "&padding=";
    body.append(1024 - body.size(), 'x');

    const PageResponse response = Post(body);

    EXPECT_EQ(response.status, 200);
    EXPECT_EQ(store.Load(), ValidConfiguration());
}

// La taille annoncée peut mentir : un corps lu de plus de 1 024 octets est refusé de même (constat 16).
TEST_F(ConfigurationPageTest, ABodyReadLongerThan1024BytesIsRefusedWhateverItsAnnouncedSize)
{
    std::string body = ValidFormBody + "&padding=";
    body.append(1025 - body.size(), 'x');

    const PageResponse response = page.Post(ValidFormBody.size(), [body]() { return body; });

    EXPECT_EQ(response.status, 413);
    EXPECT_EQ(storage.writeCount, 0);
}

struct InvalidFieldCase
{
    const char *name;
    std::string ConfigurationForm::*field;
    std::string value;
    const char *message;
};

std::ostream &operator<<(std::ostream &out, const InvalidFieldCase &invalidFieldCase)
{
    return out << invalidFieldCase.name;
}

class InvalidFieldTest : public ConfigurationPageTest, public ::testing::WithParamInterface<InvalidFieldCase>
{
protected:
    PageResponse PostWithTheInvalidField()
    {
        ConfigurationForm form = ValidForm();
        form.*GetParam().field = GetParam().value;
        return Post(BodyOf(form));
    }
};

TEST_P(InvalidFieldTest, SavesNothing)
{
    PostWithTheInvalidField();

    EXPECT_EQ(storage.writeCount, 0);
}

TEST_P(InvalidFieldTest, ShowsTheMessageUnderThatFieldOnly)
{
    const std::string html = PostWithTheInvalidField().html;

    for (const char *name : FieldNames)
    {
        if (name == std::string(GetParam().name))
            EXPECT_THAT(FieldBlock(html, name), HasSubstr(std::string("<span class=\"error\">") + GetParam().message + "</span>")) << name;
        else
            EXPECT_THAT(FieldBlock(html, name), Not(HasSubstr("class=\"error\""))) << name;
    }
}

TEST_P(InvalidFieldTest, ShowsTheTypedValuesButNotThePasswords)
{
    ConfigurationForm shown = ValidForm();
    shown.*GetParam().field = GetParam().value;

    const std::string html = PostWithTheInvalidField().html;

    EXPECT_THAT(FieldBlock(html, "wifiSsid"), HasSubstr("value=\"" + shown.wifiSsid + "\""));
    EXPECT_THAT(FieldBlock(html, "hubHost"), HasSubstr("value=\"" + shown.hubHost + "\""));
    EXPECT_THAT(FieldBlock(html, "hubPort"), HasSubstr("value=\"" + shown.hubPort + "\""));
    EXPECT_THAT(FieldBlock(html, "accountName"), HasSubstr("value=\"" + shown.accountName + "\""));
    EXPECT_THAT(FieldBlock(html, "wifiPassword"), Not(HasSubstr("value=")));
    EXPECT_THAT(FieldBlock(html, "accountPassword"), Not(HasSubstr("value=")));
}

TEST_P(InvalidFieldTest, NeverRestarts)
{
    clock.SetNow(1000);
    PostWithTheInvalidField();

    clock.SetNow(60000);
    page.Poll();

    EXPECT_EQ(restarter.restartCount, 0);
}

INSTANTIATE_TEST_SUITE_P(
    ConfigurationPageTest,
    InvalidFieldTest,
    ::testing::Values(InvalidFieldCase{"wifiSsid", &ConfigurationForm::wifiSsid, "", "Entre 1 et 32 octets."},
                      InvalidFieldCase{"wifiPassword", &ConfigurationForm::wifiPassword, "seven77", "Entre 8 et 63 octets."},
                      InvalidFieldCase{"hubHost", &ConfigurationForm::hubHost, "", "Entre 1 et 253 octets, sans espace."},
                      InvalidFieldCase{"hubPort", &ConfigurationForm::hubPort, "0", "Un nombre entre 1 et 65535."},
                      InvalidFieldCase{"accountName", &ConfigurationForm::accountName, "", "Entre 1 et 64 octets."},
                      InvalidFieldCase{"accountPassword", &ConfigurationForm::accountPassword, "elevenchars", "Entre 12 et 72 octets."}),
    [](const ::testing::TestParamInfo<InvalidFieldCase> &info)
    { return std::string(info.param.name); });

struct TypedPort
{
    const char *name;
    std::string typed;
};

std::ostream &operator<<(std::ostream &out, const TypedPort &typedPort)
{
    return out << typedPort.name;
}

class UnreadablePortTest : public ConfigurationPageTest, public ::testing::WithParamInterface<TypedPort>
{
};

// Le port n'est lu que fait de chiffres décimaux : ni signe, ni espace, ni autre caractère, et pas au-delà de 65535.
// Les valeurs sont écrites encodées, telles qu'un navigateur les envoie (%2B : « + », %20 : espace).
TEST_P(UnreadablePortTest, IsInvalidAndSavesNothing)
{
    ConfigurationForm form = ValidForm();
    form.hubPort = GetParam().typed;

    const std::string html = Post(BodyOf(form)).html;

    EXPECT_EQ(storage.writeCount, 0);
    EXPECT_THAT(FieldBlock(html, "hubPort"), HasSubstr("class=\"error\""));
}

INSTANTIATE_TEST_SUITE_P(ConfigurationPageTest,
                         UnreadablePortTest,
                         ::testing::Values(TypedPort{"Empty", ""}, TypedPort{"Letters", "abc"}, TypedPort{"DigitsThenLetter", "3000x"},
                                           TypedPort{"PlusSign", "%2B80"}, TypedPort{"MinusSign", "-80"}, TypedPort{"LeadingSpace", "%2080"},
                                           TypedPort{"TrailingSpace", "80%20"}, TypedPort{"JustAboveTheMaximum", "65536"},
                                           TypedPort{"BeyondAnIntegerWrappingTo80", "4294967376"}),
                         [](const ::testing::TestParamInfo<TypedPort> &info)
                         { return std::string(info.param.name); });

struct ReadablePort
{
    const char *name;
    std::string typed;
    int port;
};

std::ostream &operator<<(std::ostream &out, const ReadablePort &readablePort)
{
    return out << readablePort.name;
}

class ReadablePortTest : public ConfigurationPageTest, public ::testing::WithParamInterface<ReadablePort>
{
};

TEST_P(ReadablePortTest, IsSavedAsItsNumber)
{
    ConfigurationForm form = ValidForm();
    form.hubPort = GetParam().typed;

    Post(BodyOf(form));

    ASSERT_TRUE(store.Load().has_value());
    EXPECT_EQ(store.Load()->hubPort, GetParam().port);
}

INSTANTIATE_TEST_SUITE_P(ConfigurationPageTest,
                         ReadablePortTest,
                         ::testing::Values(ReadablePort{"Minimum", "1", 1}, ReadablePort{"Maximum", "65535", 65535},
                                           ReadablePort{"LeadingZeros", "000080", 80}, ReadablePort{"Nines", "9999", 9999}),
                         [](const ::testing::TestParamInfo<ReadablePort> &info)
                         { return std::string(info.param.name); });

// Un mot de passe et l'identifiant qui va avec : le SSID pour le Wi-Fi, le nom pour le compte (CA-15).
struct PasswordCase
{
    const char *name;
    std::string ConfigurationForm::*password;
    std::string ConfigurationForm::*identifier;
    std::string BuzzerConfiguration::*savedPassword;
};

std::ostream &operator<<(std::ostream &out, const PasswordCase &passwordCase)
{
    return out << passwordCase.name;
}

class EmptyPasswordTest : public ConfigurationPageTest, public ::testing::WithParamInterface<PasswordCase>
{
};

TEST_P(EmptyPasswordTest, KeepsTheSavedOneWhenItsIdentifierIsUnchanged)
{
    store.Save(ValidConfiguration());
    ConfigurationForm form = ValidForm();
    form.*GetParam().password = "";

    Post(BodyOf(form));

    EXPECT_EQ(storage.writeCount, 2);
    EXPECT_EQ(store.Load(), ValidConfiguration());
}

// Évite de garder le mot de passe d'un autre réseau ou d'un autre compte (décision #231) : le champ est fautif, rien n'est enregistré.
TEST_P(EmptyPasswordTest, IsInvalidWhenItsIdentifierChanged)
{
    store.Save(ValidConfiguration());
    ConfigurationForm form = ValidForm();
    form.*GetParam().password = "";
    form.*GetParam().identifier = "changed";

    const std::string html = Post(BodyOf(form)).html;

    EXPECT_EQ(storage.writeCount, 1);
    EXPECT_THAT(FieldBlock(html, GetParam().name), HasSubstr("class=\"error\""));
}

// Constat 15 : le mot de passe gardé est validé comme un saisi ; enregistré hors bornes, il reste fautif.
TEST_P(EmptyPasswordTest, KeepsASavedOneOutOfItsBoundsInvalid)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.*GetParam().savedPassword = "short";
    store.Save(configuration);
    ConfigurationForm form = ValidForm();
    form.*GetParam().password = "";

    const std::string html = Post(BodyOf(form)).html;

    EXPECT_EQ(storage.writeCount, 1);
    EXPECT_THAT(FieldBlock(html, GetParam().name), HasSubstr("class=\"error\""));
}

// Sans configuration enregistrée, il n'y a rien à garder : le champ vide est fautif, rien n'est enregistré.
TEST_P(EmptyPasswordTest, IsInvalidWithoutASavedConfiguration)
{
    ConfigurationForm form = ValidForm();
    form.*GetParam().password = "";

    const std::string html = Post(BodyOf(form)).html;

    EXPECT_EQ(storage.writeCount, 0);
    EXPECT_THAT(FieldBlock(html, GetParam().name), HasSubstr("class=\"error\""));
}

INSTANTIATE_TEST_SUITE_P(ConfigurationPageTest,
                         EmptyPasswordTest,
                         ::testing::Values(PasswordCase{"wifiPassword", &ConfigurationForm::wifiPassword, &ConfigurationForm::wifiSsid, &BuzzerConfiguration::wifiPassword},
                                           PasswordCase{"accountPassword", &ConfigurationForm::accountPassword, &ConfigurationForm::accountName,
                                                        &BuzzerConfiguration::accountPassword}),
                         [](const ::testing::TestParamInfo<PasswordCase> &info)
                         { return std::string(info.param.name); });

// US-FW-022 constat 16 : le corps arrive par morceaux (1 436 octets au plus avec le `WebServer` d'Arduino) ; ils sont gardés dans l'ordre.
TEST(FormBodyBufferTest, KeepsTheChunksInTheirOrder)
{
    FormBodyBuffer buffer;

    buffer.Start(4);
    buffer.Append("ab", 2);
    buffer.Append("cd", 2);

    EXPECT_EQ(buffer.Take(), "abcd");
}

// Une taille annoncée fausse (1 000) et un morceau de 1 436 octets : 1 025 octets gardés au plus : assez pour que la page refuse un corps lu trop long (413), rien de plus en mémoire.
TEST(FormBodyBufferTest, KeepsAtMostOneByteMoreThanTheFormLimit)
{
    FormBodyBuffer buffer;
    const std::string chunk(1436, 'a');

    buffer.Start(1000);
    buffer.Append(chunk.data(), chunk.size());

    EXPECT_EQ(buffer.Take().size(), 1025u);
}

// La borne vaut pour le corps entier, pas pour chaque morceau.
TEST(FormBodyBufferTest, KeepsAtMostOneByteMoreThanTheFormLimitAcrossChunks)
{
    FormBodyBuffer buffer;
    const std::string chunk(1000, 'a');

    buffer.Start(1000);
    buffer.Append(chunk.data(), chunk.size());
    buffer.Append(chunk.data(), chunk.size());

    EXPECT_EQ(buffer.Take().size(), 1025u);
}

// Au-delà de 1 024 octets annoncés, la page refuse sans lire (CA-15) : rien du corps n'est gardé, le serveur le vide sans le conserver.
TEST(FormBodyBufferTest, KeepsNothingWhenTheAnnouncedSizeIsBeyondTheFormLimit)
{
    FormBodyBuffer buffer;

    buffer.Start(1025);
    buffer.Append("ab", 2);

    EXPECT_EQ(buffer.Take(), "");
}

// De l'autre côté de la borne : 1 024 octets annoncés, le corps est gardé.
TEST(FormBodyBufferTest, KeepsTheBodyWhenTheAnnouncedSizeIsTheFormLimit)
{
    FormBodyBuffer buffer;

    buffer.Start(1024);
    buffer.Append("ab", 2);

    EXPECT_EQ(buffer.Take(), "ab");
}

// Chaque requête repart d'un corps vide : rien d'un formulaire précédent ne s'y ajoute.
TEST(FormBodyBufferTest, StartsEachBodyEmpty)
{
    FormBodyBuffer buffer;
    buffer.Start(2);
    buffer.Append("ab", 2);

    buffer.Start(2);
    buffer.Append("cd", 2);

    EXPECT_EQ(buffer.Take(), "cd");
}

// Le corps pris par la requête qui l'a reçu ne reste pas pour la suivante, même si celle-ci n'en annonce aucun (formulaire `multipart`, que le serveur ne passe pas par morceaux).
TEST(FormBodyBufferTest, LeavesNothingOnceTheBodyIsTaken)
{
    FormBodyBuffer buffer;
    buffer.Start(2);
    buffer.Append("ab", 2);

    EXPECT_EQ(buffer.Take(), "ab");
    buffer.Append("cd", 2);
    EXPECT_EQ(buffer.Take(), "");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

class ConfigurationRequestsTest : public ConfigurationPageTest
{
protected:
    ConfigurationRequests requests{page};
};

// US-FW-022 CA-13 et CA-14 : toute requête autre qu'un `POST` reçoit le formulaire.
TEST_F(ConfigurationRequestsTest, AnswersARequestOtherThanAPostWithTheForm)
{
    const PageResponse response = requests.Respond(false, 0);

    EXPECT_EQ(response.status, 200);
    EXPECT_EQ(response.html, page.Get().html);
}

// US-FW-022 CA-15 et CA-16 : un `POST` reçu en deux morceaux est lu en entier, enregistré, et la page dit que le buzzer redémarre.
TEST_F(ConfigurationRequestsTest, SavesAPostReceivedInChunks)
{
    const size_t half = ValidFormBody.size() / 2;
    requests.BodyStarted(ValidFormBody.size());
    requests.BodyReceived(ValidFormBody.data(), half);
    requests.BodyReceived(ValidFormBody.data() + half, ValidFormBody.size() - half);

    const PageResponse response = requests.Respond(true, ValidFormBody.size());

    EXPECT_THAT(response.html, HasSubstr(SavedMessage));
    EXPECT_EQ(store.Load(), ValidConfiguration());
}

// US-FW-022 constat 16 : un corps interrompu ne reste pas pour la requête suivante, ici un `POST` dont le corps ne passe pas par morceaux (`multipart/form-data`).
TEST_F(ConfigurationRequestsTest, ForgetsAnInterruptedBodyBeforeTheNextRequest)
{
    requests.BodyStarted(ValidFormBody.size());
    requests.BodyReceived(ValidFormBody.data(), ValidFormBody.size());
    requests.BodyAborted();

    requests.Respond(true, ValidFormBody.size());

    EXPECT_EQ(storage.writeCount, 0);
}

// US-FW-022 constat 16 : le corps d'une requête autre qu'un `POST` ne reste pas pour la suivante, ici un `POST` dont le corps ne passe pas par morceaux.
TEST_F(ConfigurationRequestsTest, ForgetsTheBodyOfARequestOtherThanAPostBeforeTheNextRequest)
{
    requests.BodyStarted(ValidFormBody.size());
    requests.BodyReceived(ValidFormBody.data(), ValidFormBody.size());
    requests.Respond(false, ValidFormBody.size());

    requests.Respond(true, ValidFormBody.size());

    EXPECT_EQ(storage.writeCount, 0);
}
