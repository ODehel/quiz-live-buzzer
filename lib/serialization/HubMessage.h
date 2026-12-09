#ifndef HUB_MESSAGE_H
#define HUB_MESSAGE_H

#include <optional>
#include <string>
#include <utility>
#include <vector>

// Une ligne du classement du hub (`game_completed`, `intermediate_ranking`) : le rang est celui du hub, jamais recalculé (US-FW-018 CA-1, US-FW-017 CA-1).
// `buzzerUsername` : le compte du buzzer de ce participant (`intermediate_ranking` seulement), sans valeur pour un participant sans siège (US-FW-017 CA-1).
struct RankingLine
{
    int rank;
    std::string participantName;
    int cumulativeScore;
    int totalTimeMs;
    std::optional<std::string> buzzerUsername = std::nullopt;

    bool operator==(const RankingLine &other) const
    {
        return rank == other.rank && participantName == other.participantName && cumulativeScore == other.cumulativeScore && totalTimeMs == other.totalTimeMs && buzzerUsername == other.buzzerUsername;
    }
};

class HubMessage
{
private:
    std::string type;
    bool hasRemainingSeconds = false;
    int remainingSeconds = 0;
    bool hasBuzzerUsername = false;
    std::string buzzerUsername;
    bool hasParticipantName = false;
    std::string participantName;
    std::string username;
    std::string title;
    bool hasQuestionIndex = false;
    int questionIndex = 0;
    bool hasChoices = false;
    std::vector<std::string> choices;
    bool hasCorrectAnswer = false;
    std::string correctAnswer;
    bool hasCorrect = false;
    bool correct = false;
    bool hasPlayerAnswer = false;
    std::string playerAnswer;
    int pointsEarned = 0; // absent ou non entier : 0, que l'écran lit comme « pas de gain » (US-FW-013 CA-7)
    bool hasRanking = false;
    std::vector<RankingLine> ranking;
    bool hasQuizName = false;
    std::string quizName;
    bool hasQuestionCount = false;
    int questionCount = 0;
    bool hasSoundId = false;
    std::string soundId;
    std::string media;
    std::string url;

public:
    explicit HubMessage(std::string type) : type(std::move(type))
    {
    }

    const std::string &Type() const
    {
        return type;
    }

    HubMessage WithRemainingSeconds(int seconds) const
    {
        HubMessage copy = *this;
        copy.hasRemainingSeconds = true;
        copy.remainingSeconds = seconds;
        return copy;
    }

    bool HasRemainingSeconds() const
    {
        return hasRemainingSeconds;
    }

    int RemainingSeconds() const
    {
        return remainingSeconds;
    }

    HubMessage WithBuzzerUsername(std::string username) const
    {
        HubMessage copy = *this;
        copy.hasBuzzerUsername = true;
        copy.buzzerUsername = std::move(username);
        return copy;
    }

    bool HasBuzzerUsername() const
    {
        return hasBuzzerUsername;
    }

    const std::string &BuzzerUsername() const
    {
        return buzzerUsername;
    }

    HubMessage WithParticipantName(std::string name) const
    {
        HubMessage copy = *this;
        copy.hasParticipantName = true;
        copy.participantName = std::move(name);
        return copy;
    }

    bool HasParticipantName() const
    {
        return hasParticipantName;
    }

    const std::string &ParticipantName() const
    {
        return participantName;
    }

    HubMessage WithUsername(std::string name) const
    {
        HubMessage copy = *this;
        copy.username = std::move(name);
        return copy;
    }

    const std::string &Username() const
    {
        return username;
    }

    HubMessage WithTitle(std::string questionTitle) const
    {
        HubMessage copy = *this;
        copy.title = std::move(questionTitle);
        return copy;
    }

    const std::string &Title() const
    {
        return title;
    }

    HubMessage WithQuestionIndex(int index) const
    {
        HubMessage copy = *this;
        copy.hasQuestionIndex = true;
        copy.questionIndex = index;
        return copy;
    }

    bool HasQuestionIndex() const
    {
        return hasQuestionIndex;
    }

    int QuestionIndex() const
    {
        return questionIndex;
    }

    HubMessage WithChoices(std::vector<std::string> questionChoices) const
    {
        HubMessage copy = *this;
        copy.hasChoices = true;
        copy.choices = std::move(questionChoices);
        return copy;
    }

    bool HasChoices() const
    {
        return hasChoices;
    }

    const std::vector<std::string> &Choices() const
    {
        return choices;
    }

    HubMessage WithCorrectAnswer(std::string answer) const
    {
        HubMessage copy = *this;
        copy.hasCorrectAnswer = true;
        copy.correctAnswer = std::move(answer);
        return copy;
    }

    bool HasCorrectAnswer() const
    {
        return hasCorrectAnswer;
    }

    const std::string &CorrectAnswer() const
    {
        return correctAnswer;
    }

    HubMessage WithCorrect(bool isCorrect) const
    {
        HubMessage copy = *this;
        copy.hasCorrect = true;
        copy.correct = isCorrect;
        return copy;
    }

    bool HasCorrect() const
    {
        return hasCorrect;
    }

    bool Correct() const
    {
        return correct;
    }

    HubMessage WithPlayerAnswer(std::string answer) const
    {
        HubMessage copy = *this;
        copy.hasPlayerAnswer = true;
        copy.playerAnswer = std::move(answer);
        return copy;
    }

    bool HasPlayerAnswer() const
    {
        return hasPlayerAnswer;
    }

    const std::string &PlayerAnswer() const
    {
        return playerAnswer;
    }

    HubMessage WithPointsEarned(int points) const
    {
        HubMessage copy = *this;
        copy.pointsEarned = points;
        return copy;
    }

    int PointsEarned() const
    {
        return pointsEarned;
    }

    HubMessage WithRanking(std::vector<RankingLine> rankingLines) const
    {
        HubMessage copy = *this;
        copy.hasRanking = true;
        copy.ranking = std::move(rankingLines);
        return copy;
    }

    bool HasRanking() const
    {
        return hasRanking;
    }

    const std::vector<RankingLine> &Ranking() const
    {
        return ranking;
    }

    HubMessage WithQuizName(std::string name) const
    {
        HubMessage copy = *this;
        copy.hasQuizName = true;
        copy.quizName = std::move(name);
        return copy;
    }

    bool HasQuizName() const
    {
        return hasQuizName;
    }

    const std::string &QuizName() const
    {
        return quizName;
    }

    HubMessage WithQuestionCount(int count) const
    {
        HubMessage copy = *this;
        copy.hasQuestionCount = true;
        copy.questionCount = count;
        return copy;
    }

    bool HasQuestionCount() const
    {
        return hasQuestionCount;
    }

    int QuestionCount() const
    {
        return questionCount;
    }

    HubMessage WithSoundId(std::string id) const
    {
        HubMessage copy = *this;
        copy.hasSoundId = true;
        copy.soundId = std::move(id);
        return copy;
    }

    bool HasSoundId() const
    {
        return hasSoundId;
    }

    const std::string &SoundId() const
    {
        return soundId;
    }

    HubMessage WithMedia(std::string questionMedia) const
    {
        HubMessage copy = *this;
        copy.media = std::move(questionMedia);
        return copy;
    }

    const std::string &Media() const
    {
        return media;
    }

    HubMessage WithUrl(std::string mediaUrl) const
    {
        HubMessage copy = *this;
        copy.url = std::move(mediaUrl);
        return copy;
    }

    const std::string &Url() const
    {
        return url;
    }
};

#endif
