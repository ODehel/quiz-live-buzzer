#include <gtest/gtest.h>
#include <ArduinoJson.h>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "MessageDeserializer.h"
#include "MessageSerializer.h"

// Les messages de référence du hub (docs/protocol/messages.json, copie de celle de quiz-live-server : la CI compare la copie
// au fichier de main du hub). Chaque message que reçoit ou envoie un buzzer passe par MessageDeserializer ou MessageSerializer.
// Un type ou un champ nouveau du hub fait échouer ces tests tant qu'il n'est pas classé ci-dessous (lu, ignoré ou non envoyé).
#ifndef PROTOCOL_MESSAGES_PATH
#define PROTOCOL_MESSAGES_PATH "docs/protocol/messages.json"
#endif

namespace
{
struct Entry
{
    std::string type;
    std::string from;
    std::string to;
    JsonDocument example;
    std::string text;
};

// Les entrées du fichier, chargées une fois. Un fichier absent ou illisible fait échouer tous les tests.
const std::vector<Entry> &Entries()
{
    static const std::vector<Entry> entries = []
    {
        std::ifstream file(PROTOCOL_MESSAGES_PATH);
        std::stringstream content;
        content << file.rdbuf();
        JsonDocument document;
        std::vector<Entry> loaded;
        if (deserializeJson(document, content.str()))
            return loaded;
        for (JsonObjectConst item : document["messages"].as<JsonArrayConst>())
        {
            Entry entry;
            entry.type = item["type"].as<std::string>();
            entry.from = item["from"].as<std::string>();
            entry.to = item["to"].as<std::string>();
            entry.example.set(item["example"]);
            serializeJson(entry.example, entry.text);
            loaded.push_back(std::move(entry));
        }
        return loaded;
    }();
    return entries;
}

std::vector<const Entry *> Select(const std::string &from, const std::string &to)
{
    std::vector<const Entry *> selected;
    for (const Entry &entry : Entries())
        if (entry.from == from && entry.to == to)
            selected.push_back(&entry);
    return selected;
}

std::string Describe(const Entry &entry)
{
    return entry.type + " " + entry.text;
}

// Types reçus que le firmware lit, avec les champs dont il a besoin dans tous les exemples du fichier.
const std::map<std::string, std::set<std::string>> ReadTypes = {
    {"auth_success", {"username"}},
    {"game_started", {"quiz_name", "question_count"}},
    {"play_system_sound", {"sound_id"}},
    {"play_sound_url", {"url"}},
    {"intermediate_ranking", {"ranking"}},
    {"question_media", {"question_index", "media", "url"}},
    {"question_title", {"question_index", "title"}},
    {"question_open", {"question_index"}},
    {"question_choices", {"question_index", "choices", "time_limit"}},
    {"answer_received", {}},
    {"timer_tick", {"remaining_seconds"}},
    {"timer_end", {}},
    {"question_result", {"correct_answer", "correct", "points_earned"}},
    {"buzz_locked", {"buzzer_username", "participant_name"}},
    {"buzz_unlocked", {"remaining_seconds"}},
    {"buzz_accepted", {"remaining_seconds"}},
    {"buzz_invalidated", {}},
    {"game_completed", {"ranking"}},
    {"game_resumed", {"question_index"}},
    {"game_abandoned", {}},
    {"token_expiring_soon", {}},
};

// Types reçus que le firmware ne lit pas : la trame est rejetée ou sans effet (le hub les envoie, aucun écran ne les montre).
const std::set<std::string> IgnoredTypes = {"game_state_sync", "token_expired", "error"};

// Champs de premier niveau que MessageDeserializer range dans le HubMessage.
const std::set<std::string> ReadKeys = {"type", "remaining_seconds", "buzzer_username", "participant_name", "username", "title", "question_index", "choices",
                                        "correct_answer", "correct", "player_answer", "points_earned", "ranking", "quiz_name", "question_count", "time_limit"};

// Champs que le firmware lit seulement pour un type : `sound_id` d'un son système, `media` et `url` d'une image ou d'un son de question, `url` d'un jingle.
bool IsReadForType(const std::string &key, const std::string &type)
{
    return (key == "sound_id" && type == "play_system_sound") || ((key == "media") && type == "question_media") ||
           (key == "url" && (type == "question_media" || type == "play_sound_url"));
}

// Champs que le firmware ignore à dessein (le hub les envoie, aucun écran ne les montre).
const std::set<std::string> IgnoredKeys = {"role", "expires_in", "player_count", "question_type", "started_at", "cumulative_score", "status",
                                           "game_id", "quiz_id", "participants", "connected_buzzers", "participant_order", "code", "message", "sound_id"};

// Les champs du HubMessage lus égalent ceux de la trame : `true` si le champ est bien celui de l'exemple.
bool ReadValueMatches(const HubMessage &message, const std::string &key, JsonVariantConst value)
{
    if (key == "remaining_seconds")
        return message.HasRemainingSeconds() && message.RemainingSeconds() == value.as<int>();
    if (key == "time_limit")
        return message.HasTimeLimit() && message.TimeLimit() == value.as<int>();
    if (key == "buzzer_username")
        return message.HasBuzzerUsername() && message.BuzzerUsername() == value.as<std::string>();
    if (key == "participant_name")
        // `null` : aucun joueur pour ce buzzer (US-FW-009 CA-2), le nom n'est pas lu.
        return value.isNull() ? !message.HasParticipantName() : message.HasParticipantName() && message.ParticipantName() == value.as<std::string>();
    if (key == "username")
        return message.Username() == value.as<std::string>();
    if (key == "title")
        return message.Title() == value.as<std::string>();
    if (key == "question_index")
        return message.HasQuestionIndex() && message.QuestionIndex() == value.as<int>();
    if (key == "choices")
    {
        std::vector<std::string> expected;
        for (JsonVariantConst choice : value.as<JsonArrayConst>())
            expected.push_back(choice.as<std::string>());
        return message.HasChoices() && message.Choices() == expected;
    }
    if (key == "correct_answer")
        return message.HasCorrectAnswer() && message.CorrectAnswer() == value.as<std::string>();
    if (key == "correct")
        return message.HasCorrect() && message.Correct() == value.as<bool>();
    if (key == "player_answer")
        return message.HasPlayerAnswer() && message.PlayerAnswer() == value.as<std::string>();
    if (key == "points_earned")
        return message.PointsEarned() == value.as<int>();
    if (key == "ranking")
    {
        if (!message.HasRanking() || message.Ranking().size() != value.size())
            return false;
        for (size_t i = 0; i < message.Ranking().size(); ++i)
        {
            const RankingLine &line = message.Ranking()[i];
            JsonVariantConst expected = value[i];
            if (line.rank != expected["rank"].as<int>() || line.participantName != expected["participant_name"].as<std::string>() ||
                line.cumulativeScore != expected["cumulative_score"].as<int>() || line.totalTimeMs != expected["total_time_ms"].as<int>())
                return false;
            const bool hasSeat = expected["buzzer_username"].is<const char *>();
            if (line.buzzerUsername.has_value() != hasSeat || (hasSeat && *line.buzzerUsername != expected["buzzer_username"].as<std::string>()))
                return false;
        }
        return true;
    }
    if (key == "quiz_name")
        return message.HasQuizName() && message.QuizName() == value.as<std::string>();
    if (key == "question_count")
        return message.HasQuestionCount() && message.QuestionCount() == value.as<int>();
    if (key == "sound_id")
        return message.HasSoundId() && message.SoundId() == value.as<std::string>();
    if (key == "media")
        return message.Media() == value.as<std::string>();
    if (key == "url")
        return message.Url() == value.as<std::string>();
    return false;
}
}

TEST(ProtocolTest, TheReferenceFileHoldsTheMessagesOfTheBuzzer)
{
    EXPECT_FALSE(Select("hub", "buzzer").empty());
    EXPECT_FALSE(Select("buzzer", "hub").empty());
}

TEST(ProtocolTest, EveryTypeTheHubSendsToABuzzerIsClassified)
{
    std::set<std::string> present;
    for (const Entry *entry : Select("hub", "buzzer"))
    {
        present.insert(entry->type);
        EXPECT_TRUE(ReadTypes.count(entry->type) == 1 || IgnoredTypes.count(entry->type) == 1) << "type non classé : " << Describe(*entry);
    }
    for (const auto &read : ReadTypes)
        EXPECT_EQ(present.count(read.first), 1u) << "type lu absent du fichier : " << read.first;
    for (const std::string &ignored : IgnoredTypes)
        EXPECT_EQ(present.count(ignored), 1u) << "type ignoré absent du fichier : " << ignored;
}

TEST(ProtocolTest, EveryFieldOfAMessageToABuzzerIsClassified)
{
    for (const Entry *entry : Select("hub", "buzzer"))
        for (JsonPairConst field : entry->example.as<JsonObjectConst>())
        {
            const std::string key = field.key().c_str();
            EXPECT_TRUE(ReadKeys.count(key) == 1 || IsReadForType(key, entry->type) || IgnoredKeys.count(key) == 1) << "champ non classé « " << key << " » : " << Describe(*entry);
        }
}

TEST(ProtocolTest, EveryMessageToABuzzerThatTheFirmwareReadsIsParsedWithItsFields)
{
    MessageDeserializer deserializer;
    for (const Entry *entry : Select("hub", "buzzer"))
    {
        const auto read = ReadTypes.find(entry->type);
        if (read == ReadTypes.end())
            continue;
        std::optional<HubMessage> message = deserializer.Parse(entry->text);
        ASSERT_TRUE(message.has_value()) << "trame refusée : " << Describe(*entry);
        EXPECT_EQ(message->Type(), entry->type);
        for (const std::string &needed : read->second)
            EXPECT_TRUE(entry->example[needed].is<JsonVariantConst>() && !entry->example[needed].isNull()) << "champ « " << needed << " » absent : " << Describe(*entry);
        // Chaque ligne du classement intermédiaire et du classement final porte le compte du buzzer (texte ou `null`) : sans lui, le buzzer ne reconnaît pas sa ligne (US-FW-017 CA-1, US-FW-018 CA-2).
        if (entry->type == "intermediate_ranking" || entry->type == "game_completed")
        {
            for (JsonVariantConst line : entry->example["ranking"].as<JsonArrayConst>())
                EXPECT_TRUE(line["buzzer_username"].is<JsonVariantConst>()) << "buzzer_username absent d'une ligne : " << Describe(*entry);
        }
        // Le démarrage et la reprise d'une partie portent le nom du joueur (texte ou `null`) : sans lui, le bandeau du haut reste au compte (US-FW-009 CA-2).
        if (entry->type == "game_started" || entry->type == "game_resumed")
        {
            EXPECT_TRUE(entry->example["participant_name"].is<JsonVariantConst>()) << "participant_name absent : " << Describe(*entry);
        }
        for (JsonPairConst field : entry->example.as<JsonObjectConst>())
        {
            const std::string key = field.key().c_str();
            if (key == "type" || !(ReadKeys.count(key) == 1 || IsReadForType(key, entry->type)))
                continue;
            EXPECT_TRUE(ReadValueMatches(*message, key, field.value())) << "champ « " << key << " » mal lu : " << Describe(*entry);
        }
    }
}

TEST(ProtocolTest, EveryMessageFromABuzzerIsClassified)
{
    // `request_game_state` : aucun code du firmware ne l'envoie.
    const std::set<std::string> sent = {"auth", "auth_refresh", "answer", "buzz"};
    const std::set<std::string> notSent = {"request_game_state"};
    std::set<std::string> present;
    for (const Entry *entry : Select("buzzer", "hub"))
    {
        present.insert(entry->type);
        EXPECT_TRUE(sent.count(entry->type) == 1 || notSent.count(entry->type) == 1) << "type non classé : " << Describe(*entry);
    }
    for (const std::string &type : sent)
        EXPECT_EQ(present.count(type), 1u) << "type envoyé absent du fichier : " << type;
}

TEST(ProtocolTest, TheMessagesTheBuzzerSendsEqualTheReferenceOnes)
{
    MessageSerializer serializer;
    std::map<std::string, std::string> produced;
    for (const Entry *entry : Select("buzzer", "hub"))
    {
        const std::string &type = entry->type;
        if (type == "auth")
            produced[type] = serializer.SerializeAuth(entry->example["token"].as<std::string>());
        else if (type == "auth_refresh")
            produced[type] = serializer.SerializeAuthRefresh(entry->example["token"].as<std::string>());
        else if (type == "answer")
            produced[type] = serializer.SerializeAnswer(entry->example["value"].as<std::string>().at(0));
        else if (type == "buzz")
            produced[type] = serializer.SerializeBuzz();
        else
            continue;
        JsonDocument actual;
        ASSERT_FALSE(deserializeJson(actual, produced[type])) << type;
        EXPECT_TRUE(actual.as<JsonVariantConst>() == entry->example.as<JsonVariantConst>()) << "le buzzer envoie " << produced[type] << ", la référence est " << entry->text;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
