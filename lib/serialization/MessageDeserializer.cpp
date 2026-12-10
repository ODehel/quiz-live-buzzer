#include <ArduinoJson.h>
#include "MessageDeserializer.h"
#include "SystemSounds.h"

namespace
{
// Lit le texte octet par octet pour savoir où ArduinoJson s'arrête : il ignore ce qui suit l'objet.
class CountingReader
{
private:
    const std::string &text;
    size_t position = 0;

public:
    explicit CountingReader(const std::string &text) : text(text)
    {
    }

    int read()
    {
        return position < text.size() ? static_cast<unsigned char>(text[position++]) : -1;
    }

    size_t readBytes(char *buffer, size_t length)
    {
        size_t count = 0;
        while (count < length && position < text.size())
            buffer[count++] = text[position++];
        return count;
    }

    bool OnlyWhitespaceRemains() const
    {
        for (size_t i = position; i < text.size(); ++i)
            if (text[i] != ' ' && text[i] != '\t' && text[i] != '\n' && text[i] != '\r')
                return false;
        return true;
    }
};

// Le `buzzer_username` d'une ligne : du texte, sinon sans valeur (participant sans siège : `null`, absent ou d'un autre type).
std::optional<std::string> BuzzerUsernameOf(JsonVariantConst line)
{
    if (line["buzzer_username"].is<const char *>())
        return line["buzzer_username"].as<std::string>();
    return std::nullopt;
}

// `question_media` exploitable (US-FW-020 CA-1) : `question_index` entier d'au moins 0, `media` à `image` ou `sound`, `url` textuelle non vide.
bool IsUsableQuestionMedia(JsonVariantConst message)
{
    const std::string media = message["media"].is<const char *>() ? message["media"].as<std::string>() : "";
    return message["question_index"].is<int>() && message["question_index"].as<int>() >= 0 && (media == "image" || media == "sound") &&
           message["url"].is<const char *>() && !message["url"].as<std::string>().empty();
}
}

std::optional<HubMessage> MessageDeserializer::Parse(const std::string &json) const
{
    JsonDocument doc;
    CountingReader reader{json};
    if (deserializeJson(doc, reader))
        return std::nullopt;
    if (!reader.OnlyWhitespaceRemains())
        return std::nullopt;
    if (!doc["type"].is<const char *>())
        return std::nullopt;
    HubMessage message{doc["type"].as<std::string>()};
    // Un son système sans `sound_id` du catalogue est ignoré en entier (US-FW-021 CA-2).
    if (message.Type() == "play_system_sound")
    {
        if (!doc["sound_id"].is<const char *>() || !SystemSounds::IsInCatalogue(doc["sound_id"].as<std::string>()))
            return std::nullopt;
        message = message.WithSoundId(doc["sound_id"].as<std::string>());
    }
    // Un `question_media` inexploitable est ignoré en entier ; l'`url` est gardée telle quelle (US-FW-020 CA-1).
    if (message.Type() == "question_media")
    {
        if (!IsUsableQuestionMedia(doc.as<JsonVariantConst>()))
            return std::nullopt;
        message = message.WithMedia(doc["media"].as<std::string>()).WithUrl(doc["url"].as<std::string>());
    }
    if (doc["remaining_seconds"].is<int>())
        message = message.WithRemainingSeconds(doc["remaining_seconds"].as<int>());
    if (doc["buzzer_username"].is<const char *>())
        message = message.WithBuzzerUsername(doc["buzzer_username"].as<std::string>());
    if (doc["participant_name"].is<const char *>())
        message = message.WithParticipantName(doc["participant_name"].as<std::string>());
    if (doc["username"].is<const char *>())
        message = message.WithUsername(doc["username"].as<std::string>());
    if (doc["title"].is<const char *>())
        message = message.WithTitle(doc["title"].as<std::string>());
    if (doc["question_index"].is<int>())
        message = message.WithQuestionIndex(doc["question_index"].as<int>());
    if (doc["choices"].is<JsonArray>())
    {
        std::vector<std::string> choices;
        bool allText = true;
        for (JsonVariant choice : doc["choices"].as<JsonArray>())
        {
            allText = allText && choice.is<const char *>();
            choices.push_back(choice.as<std::string>());
        }
        if (allText)
            message = message.WithChoices(choices);
    }
    if (doc["correct_answer"].is<const char *>())
        message = message.WithCorrectAnswer(doc["correct_answer"].as<std::string>());
    if (doc["correct"].is<bool>())
        message = message.WithCorrect(doc["correct"].as<bool>());
    if (doc["player_answer"].is<const char *>())
        message = message.WithPlayerAnswer(doc["player_answer"].as<std::string>());
    if (doc["points_earned"].is<int>())
        message = message.WithPointsEarned(doc["points_earned"].as<int>());
    if (doc["ranking"].is<JsonArray>() && doc["ranking"].size() > 0)
    {
        std::vector<RankingLine> ranking;
        bool allUsable = true;
        for (JsonVariant line : doc["ranking"].as<JsonArray>())
        {
            allUsable = allUsable && line["rank"].is<int>() && line["participant_name"].is<const char *>() &&
                        line["cumulative_score"].is<int>() && line["total_time_ms"].is<int>();
            if (allUsable)
                ranking.push_back({line["rank"].as<int>(), line["participant_name"].as<std::string>(), line["cumulative_score"].as<int>(), line["total_time_ms"].as<int>(),
                                   BuzzerUsernameOf(line)});
        }
        if (allUsable)
            message = message.WithRanking(ranking);
    }
    if (doc["quiz_name"].is<const char *>() && doc["quiz_name"].as<std::string>().size() > 0)
        message = message.WithQuizName(doc["quiz_name"].as<std::string>());
    if (doc["question_count"].is<int>() && doc["question_count"].as<int>() >= 1)
        message = message.WithQuestionCount(doc["question_count"].as<int>());
    return message;
}
