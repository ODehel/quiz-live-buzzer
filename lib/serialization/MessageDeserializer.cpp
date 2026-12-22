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

// L'`url` d'un son ou d'une image du hub : textuelle et non vide (US-FW-020 CA-1, US-FW-021 CA-2).
bool IsUsableUrl(JsonVariantConst url)
{
    return url.is<const char *>() && !url.as<std::string>().empty();
}

// `question_media` exploitable (US-FW-020 CA-1) : `question_index` entier d'au moins 0, `media` à `image` ou `sound`, `url` textuelle non vide.
bool IsUsableQuestionMedia(JsonVariantConst message)
{
    const std::string media = message["media"].is<const char *>() ? message["media"].as<std::string>() : "";
    return message["question_index"].is<int>() && message["question_index"].as<int>() >= 0 && (media == "image" || media == "sound") && IsUsableUrl(message["url"]);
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
        message.SetSoundId(doc["sound_id"].as<std::string>());
    }
    bool keepsTheUrl = false;
    // Un `question_media` inexploitable est ignoré en entier (US-FW-020 CA-1).
    if (message.Type() == "question_media")
    {
        if (!IsUsableQuestionMedia(doc.as<JsonVariantConst>()))
            return std::nullopt;
        message.SetMedia(doc["media"].as<std::string>());
        keepsTheUrl = true;
    }
    // Un jingle sans `url` exploitable est ignoré en entier ; son `sound_id`, l'UUID du jingle, n'est pas lu (US-FW-021 CA-2, constat 12).
    if (message.Type() == "play_sound_url")
    {
        if (!IsUsableUrl(doc["url"]))
            return std::nullopt;
        keepsTheUrl = true;
    }
    // L'`url` d'un `question_media` ou d'un jingle exploitable est gardée telle quelle.
    if (keepsTheUrl)
        message.SetUrl(doc["url"].as<std::string>());
    if (doc["remaining_seconds"].is<int>())
        message.SetRemainingSeconds(doc["remaining_seconds"].as<int>());
    if (doc["time_limit"].is<int>())
        message.SetTimeLimit(doc["time_limit"].as<int>());
    if (doc["buzzer_username"].is<const char *>())
        message.SetBuzzerUsername(doc["buzzer_username"].as<std::string>());
    if (doc["participant_name"].is<const char *>())
        message.SetParticipantName(doc["participant_name"].as<std::string>());
    if (doc["username"].is<const char *>())
        message.SetUsername(doc["username"].as<std::string>());
    if (doc["title"].is<const char *>())
        message.SetTitle(doc["title"].as<std::string>());
    if (doc["question_index"].is<int>())
        message.SetQuestionIndex(doc["question_index"].as<int>());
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
            message.SetChoices(std::move(choices));
    }
    if (doc["correct_answer"].is<const char *>())
        message.SetCorrectAnswer(doc["correct_answer"].as<std::string>());
    if (doc["correct"].is<bool>())
        message.SetCorrect(doc["correct"].as<bool>());
    if (doc["player_answer"].is<const char *>())
        message.SetPlayerAnswer(doc["player_answer"].as<std::string>());
    if (doc["points_earned"].is<int>())
        message.SetPointsEarned(doc["points_earned"].as<int>());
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
            message.SetRanking(std::move(ranking));
    }
    if (doc["quiz_name"].is<const char *>() && doc["quiz_name"].as<std::string>().size() > 0)
        message.SetQuizName(doc["quiz_name"].as<std::string>());
    if (doc["question_count"].is<int>() && doc["question_count"].as<int>() >= 1)
        message.SetQuestionCount(doc["question_count"].as<int>());
    return message;
}
