#ifndef DISPLAY_STATE_H
#define DISPLAY_STATE_H

#include <optional>
#include <string>
#include <vector>
#include "ColoredText.h"
#include "Countdown.h"
#include "HubMessage.h"
#include "Palette.h"
#include "Situation.h"
#include "SpeedVerdict.h"

class DisplayState
{
public:
    static constexpr int NoZone = -1; // pas d'`std::optional` : le toolchain esp32 n'est pas en C++17

    // Le texte plein écran du message ; vide : pas de texte. Un résultat SPEED n'en a pas : c'est un bandeau d'état (`SpeedResultBannerFor`).
    // Blanc, sauf où la maquette change de couleur dans un même texte (décision #129 S3) : les lettres d'un résultat MCQ et l'élimination.
    ColoredText LcdTextFor(const HubMessage &message) const
    {
        const std::string &type = message.Type();
        if (type == "question_result")
            return LcdTextForQuestionResult(message);
        if (type == "answer_received")
            return "Réponse enregistrée";
        if (type == "buzz_invalidated")
            return ColoredText{{"Raté…\n", Palette::Pink}, {"Éliminé pour cette question", Palette::Lavender}};
        return "";
    }

    // Une proposition par zone, telle que le hub l'a envoyée : la lettre est dans la pastille de la carte (`ZoneStyle`), pas dans le texte (US-FW-008 CA-9, US-FW-011 CA-2).
    std::vector<std::string> ZoneTextsFor(const HubMessage &message) const
    {
        if (message.Type() != "question_choices")
            return {};
        return message.Choices();
    }

    // `question_title` est affiché si le message porte son numéro et un titre non vide (US-FW-011 CA-1) ; sinon l'écran reste inchangé.
    bool HasQuestionTitle(const HubMessage &message) const
    {
        return message.Type() == "question_title" && message.HasQuestionIndex() && !message.Title().empty();
    }

    // La pastille de l'écran du titre (« Question N ») ; le titre, lui, est `message.Title()` tel quel (US-FW-008 CA-6).
    std::string QuestionTitleLabelFor(const HubMessage &message) const
    {
        return QuestionLabel(message.QuestionIndex());
    }

    // `question_media` de type son est affiché si le message porte le numéro de sa question (US-FW-020 CA-2).
    bool HasQuestionSound(const HubMessage &message) const
    {
        return message.Type() == "question_media" && message.Media() == "sound" && message.HasQuestionIndex();
    }

    // Même règle pour la photo : l'écran d'attente « Question N » apparaît aussitôt, la photo le remplace une fois chargée (US-FW-020 CA-3).
    bool HasQuestionImage(const HubMessage &message) const
    {
        return message.Type() == "question_media" && message.Media() == "image" && message.HasQuestionIndex();
    }

    // Le titre de l'écran du son d'une question (US-FW-020 CA-2, maquette `pre-02-sound`) ; son sous-titre est « Question N », comme l'en-tête des propositions.
    std::string ListenTitle() const
    {
        return "Écoute bien !";
    }

    // L'en-tête de l'écran des propositions (US-FW-011 CA-3) : « Question N », N = `question_index` + 1 du message `question_choices` ;
    // sans `question_index`, « Question » seul.
    std::string QuestionHeaderFor(const HubMessage &message) const
    {
        if (!message.HasQuestionIndex())
            return QuestionLabelWithoutNumber();
        return QuestionLabel(message.QuestionIndex());
    }

    // Le chrono de l'en-tête (US-FW-011 CA-7) : il part de `remaining_seconds` (la question rejouée à la reconnexion), sinon de `time_limit`, qui est aussi le temps total de l'anneau ;
    // sans `time_limit`, le total est la valeur de départ ; sans l'un ni l'autre, pas de chrono.
    std::optional<Countdown> CountdownFor(const HubMessage &message) const
    {
        if (!message.HasRemainingSeconds() && !message.HasTimeLimit())
            return std::nullopt;
        const int startingSeconds = message.HasRemainingSeconds() ? message.RemainingSeconds() : message.TimeLimit();
        return Countdown{startingSeconds, message.HasTimeLimit() ? message.TimeLimit() : startingSeconds};
    }

    int HighlightedZoneFor(const HubMessage &message) const
    {
        if (!IsMcqResult(message))
            return NoZone;
        return ZoneIndexForAnswer(message.CorrectAnswer()[0]);
    }

    // L'en-tête d'un résultat MCQ (US-FW-013 CA-2) : la bonne réponse et celle du joueur sur une seule ligne, séparées par « · ».
    ColoredText McqResultHeaderFor(const HubMessage &message) const
    {
        if (!IsMcqResult(message))
            return "";
        return McqResultText(message, " · ");
    }

    // La zone du joueur d'un résultat MCQ (US-FW-013 CA-4), lue dans le message seul : celle de son `player_answer`, juste ou fausse (la carte or de la bonne réponse porte alors sa marque) ;
    // sans réponse du joueur, aucune.
    int PlayerZoneFor(const HubMessage &message) const
    {
        if (!IsMcqResult(message) || !IsLetterAnswer(message.PlayerAnswer()))
            return NoZone;
        return ZoneIndexForAnswer(message.PlayerAnswer()[0]);
    }

    // Un résultat SPEED se reconnaît à sa bonne réponse textuelle qui n'est pas une lettre de A à D seule (US-FW-013 CA-1) et à son `correct` booléen (CA-10 : sans lui, l'écran ne change pas).
    bool IsSpeedResult(const HubMessage &message) const
    {
        return message.Type() == "question_result" && message.HasCorrectAnswer() && !IsLetterAnswer(message.CorrectAnswer()) && message.HasCorrect();
    }

    // Le texte du bandeau d'état d'un résultat SPEED (US-FW-013 CA-7 à CA-9) ; vide pour tout autre message. `buzzerBuzzed` : l'état « ce buzzer a buzzé » (US-FW-012 CA-7), lu seulement quand
    // `correct` est faux : `correct: true` fait foi.
    std::string SpeedResultBannerFor(const HubMessage &message, bool buzzerBuzzed) const
    {
        if (!IsSpeedResult(message))
            return "";
        switch (SpeedVerdictFor(message, buzzerBuzzed))
        {
        case SpeedVerdict::Validated:
            return ValidatedText(message);
        case SpeedVerdict::Missed:
            return "Raté";
        case SpeedVerdict::Over:
            break;
        }
        return "Question terminée";
    }

    // Le verdict d'un résultat SPEED (`IsSpeedResult` est vrai) : `correct: true` fait foi, sinon « ce buzzer a buzzé » distingue « Raté » de « Question terminée ».
    SpeedVerdict SpeedVerdictFor(const HubMessage &message, bool buzzerBuzzed) const
    {
        if (message.Correct())
            return SpeedVerdict::Validated;
        return buzzerBuzzed ? SpeedVerdict::Missed : SpeedVerdict::Over;
    }

    // La situation du joueur, que joue son personnage (US-FW-014 CA-1, CA-2, CA-4) ; vide : le message ne la dit pas, aucune réaction (CA-7). En MCQ, « sans réponse » se lit dans `player_answer` ;
    // en SPEED, qui ne le porte pas, dans l'état « ce buzzer a buzzé », comme le verdict.
    std::optional<Situation> SituationFor(const HubMessage &message, bool buzzerBuzzed) const
    {
        if (message.Type() == "buzz_invalidated")
            return Situation::Eliminated;
        if (IsSpeedResult(message))
            return SituationOf(SpeedVerdictFor(message, buzzerBuzzed));
        if (!IsMcqResult(message) || !message.HasCorrect())
            return std::nullopt;
        if (message.Correct())
            return Situation::RightAnswer;
        return message.HasPlayerAnswer() ? Situation::WrongAnswer : Situation::NoAnswer;
    }

    // Le libellé de la bonne réponse : au-dessus de la réponse attendue d'un résultat SPEED (US-FW-013 CA-11), avant les deux points de l'en-tête d'un résultat MCQ (CA-2).
    static std::string AnswerLabel()
    {
        return "Bonne réponse";
    }

    bool KeepsZonesFor(const HubMessage &message) const
    {
        return message.Type() == "answer_received";
    }

    static int ZoneIndexForAnswer(char letter)
    {
        if (letter < 'A' || letter > 'D')
            return NoZone;
        return letter - 'A';
    }

    // Le pied de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1), à côté du bouton rouge dessiné.
    static std::string OpeningFooter()
    {
        return "Appuie sur le bouton rouge";
    }

    // Le bandeau d'état d'une question de rapidité (US-FW-012 CA-8 et CA-9, décision #115). « À toi ! » est son texte entier ; « a buzzé » en est la partie fixe, avec son espace,
    // après le nom de qui a buzzé ; « Réponds à voix haute » est le pied de « À toi ! » (libellé du CDC §8.2).
    std::string YourTurnText() const
    {
        return "À toi !";
    }

    std::string BuzzedSuffix() const
    {
        return " a buzzé";
    }

    std::string AnswerAloudFooter() const
    {
        return "Réponds à voix haute";
    }

    // Qui a buzzé (US-FW-012 CA-9, décision #112) : `participant_name`, sinon le compte du buzzer (`buzzer_username`) ; les deux absents : personne à nommer.
    // Un `participant_name` textuel mais vide est gardé tel quel, sans repli (lettre du CA).
    bool HasWhoBuzzed(const HubMessage &message) const
    {
        return message.HasParticipantName() || message.HasBuzzerUsername();
    }

    std::string WhoBuzzed(const HubMessage &message) const
    {
        return message.HasParticipantName() ? message.ParticipantName() : message.BuzzerUsername();
    }

    // L'en-tête de « Trop tard » : celui de la question retenue ; `timer_end` ne porte aucun champ, sans rien de retenu « Question » seul (US-FW-011 CA-3).
    std::string TimeUpHeader(const std::string &retainedHeader) const
    {
        return retainedHeader.empty() ? QuestionLabelWithoutNumber() : retainedHeader;
    }

    // L'en-tête de « Buzz envoyé » (US-FW-012 CA-6) ; le libellé sous le disque est `WaitingForConfirmationText`.
    std::string BuzzSentHeaderText() const
    {
        return "Buzz envoyé";
    }

    // Le libellé sous le disque de « Buzz envoyé » (US-FW-012 CA-6, libellé proposé validé par le lot de la décision #118).
    std::string WaitingForConfirmationText() const
    {
        return "En attente de confirmation";
    }

    // Le logo en texte, puis le libellé d'attente : trois lignes de même taille (US-FW-010 CA-1, décision #28).
    std::string LcdTextForInit() const
    {
        return "Buzz’\nO’Live\nConnexion…";
    }

    // D4, l'écran de chaque `auth_success` qui suit l'ouverture d'une connexion (US-FW-019 CA-1, décision #33) : le titre, puis le sous-titre (`WaitingScreen`).
    std::string WaitingForGameMasterTitle() const
    {
        return "En attente du maître du jeu";
    }

    std::string WaitingForGameMasterSubtitle() const
    {
        return "La partie va bientôt commencer";
    }

    // D3, l'écran de `game_resumed`, même mise en page que D4 (US-FW-010 CA-4, décision #82).
    std::string GameResumedTitle() const
    {
        return "Partie en cours";
    }

    std::string GameResumedSubtitle() const
    {
        return "En attente d’une question";
    }

    // L'écran « Connexion refusée » (US-FW-015 CA-9, CA-13) : le titre, la cause, puis qui prévenir, chacun sur sa ligne et à sa taille.
    std::string LoginRefusedTitle() const
    {
        return "Connexion refusée";
    }

    std::string LoginRefusedCause() const
    {
        return "Le hub n’a pas accepté ce buzzer";
    }

    std::string LoginRefusedWayOut() const
    {
        return "Préviens le maître du jeu";
    }

    // L'écran d'appairage (US-FW-024 CA-8) : « > » et non « › », absent des glyphes d'Oswald (`src/fonts/README.md`).
    std::string PairingTitle() const
    {
        return "Appairage";
    }

    std::string PairingInstruction() const
    {
        return "Dans Buzz’O’Live sur le PC : Buzzers > Ajouter";
    }

    // D5, l'écran de `game_started` (US-FW-019 CA-3, décision #155) : « 1 question », sinon « N questions », N venant du hub.
    std::string QuestionCountLabel(int questionCount) const
    {
        return std::to_string(questionCount) + (questionCount == 1 ? " question" : " questions");
    }

    // L'en-tête du classement de `intermediate_ranking` (US-FW-017 CA-2) : « provisoire » à l'écran, « intermédiaire » dans le message (décision #31).
    std::string RankingTitle() const
    {
        return "Classement provisoire";
    }

    // L'en-tête du podium de `game_completed` (US-FW-018 CA-2).
    std::string PodiumTitle() const
    {
        return "Classement final";
    }

    std::string ConnectionLostTitle() const
    {
        return "Connexion perdue";
    }

    // Rien à faire pour le joueur : le buzzer retente seul, sans fin (US-FW-015 CA-1, décision #264).
    std::string ConnectionLostStatus() const
    {
        return "Reconnexion…";
    }

private:
    static Situation SituationOf(SpeedVerdict verdict)
    {
        switch (verdict)
        {
        case SpeedVerdict::Validated:
            return Situation::RightAnswer;
        case SpeedVerdict::Missed:
            return Situation::WrongAnswer;
        case SpeedVerdict::Over:
            break;
        }
        return Situation::NoAnswer;
    }

    // « Question » seul : une question sans numéro connu.
    static std::string QuestionLabelWithoutNumber()
    {
        return "Question";
    }

    // « Question N » : le hub numérote à partir de 0, l'écran à partir de 1.
    static std::string QuestionLabel(int questionIndex)
    {
        return "Question " + std::to_string(questionIndex + 1);
    }

    // Un résultat MCQ se reconnaît à sa bonne réponse : une seule lettre de A à D (US-FW-013 CA-1).
    static bool IsMcqResult(const HubMessage &message)
    {
        return message.Type() == "question_result" && IsLetterAnswer(message.CorrectAnswer());
    }

    static bool IsLetterAnswer(const std::string &answer)
    {
        return answer.size() == 1 && ZoneIndexForAnswer(answer[0]) != NoZone;
    }

    ColoredText LcdTextForQuestionResult(const HubMessage &message) const
    {
        if (!message.HasCorrectAnswer() || !IsLetterAnswer(message.CorrectAnswer()))
            return "";
        return McqResultText(message, "\n");
    }

    // « Validé · +N pts » : N est `points_earned` s'il est un entier d'au moins 1 (US-FW-013 CA-7) ; sinon « Validé » seul. Un gain absent vaut 0 (`HubMessage::PointsEarned`).
    static std::string ValidatedText(const HubMessage &message)
    {
        if (message.PointsEarned() < 1)
            return "Validé";
        return "Validé · +" + std::to_string(message.PointsEarned()) + " pts";
    }

    // Les deux libellés d'un résultat MCQ, joints par `separator` : « · » sur une ligne pour l'en-tête (CA-2), un saut de ligne pour le repli sans propositions (CA-6).
    // La bonne réponse est en or (l'état allumé), celle du joueur en or quand elle est juste (maquette qcm-07), en rose (`--wrong-soft`) quand elle est fausse (qcm-06), le reste en blanc (décision #129 S3).
    static ColoredText McqResultText(const HubMessage &message, const std::string &separator)
    {
        std::vector<TextSegment> segments{{AnswerLabel() + " : ", Palette::White}, {message.CorrectAnswer(), Palette::Gold}};
        if (message.HasPlayerAnswer())
        {
            segments.push_back({separator + "Votre réponse : ", Palette::White});
            const bool playerWasRight = message.PlayerAnswer() == message.CorrectAnswer();
            segments.push_back({message.PlayerAnswer(), playerWasRight ? Palette::Gold : Palette::Pink});
        }
        return ColoredText{std::move(segments)};
    }
};

#endif
