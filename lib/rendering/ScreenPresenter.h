#ifndef SCREEN_PRESENTER_H
#define SCREEN_PRESENTER_H

#include <optional>
#include "DisplayState.h"
#include "HubMessage.h"
#include "Palette.h"
#include "ScreenModel.h"
#include "TopBar.h"

class ScreenPresenter
{
private:
    DisplayState displayState;

public:
    // `buzzerBuzzed` : l'état « ce buzzer a buzzé » (US-FW-012 CA-7), que lit le texte d'un résultat SPEED (US-FW-013 CA-8, CA-9).
    // `retainedOpening` : l'écran d'ouverture du dernier `question_open` rendu, que `buzz_unlocked` (qui ne porte ni titre ni numéro) fait revenir (US-FW-012 CA-7, CA-11).
    // `retainedQuestionHeader` : l'en-tête de la dernière question affichée (« Question N »), que `timer_end` (qui ne porte aucun champ) reprend ; vide : « Question » seul (US-FW-011 CA-9, US-FW-012 CA-12).
    // `buzzerUsername` : l'`username` de la dernière `auth_success` (le nom du bandeau du haut), avec lequel `intermediate_ranking` reconnaît la ligne de ce buzzer (US-FW-017 CA-4) ; vide : aucun retenu.
    ScreenModel ScreenFor(const HubMessage &message, bool questionArmed, bool buzzerBuzzed = false, const std::optional<SpeedOpeningScreen> &retainedOpening = std::nullopt,
                          const std::string &retainedQuestionHeader = "", const std::string &buzzerUsername = "") const
    {
        if (message.Type() == "timer_end")
            return questionArmed ? ScreenModel{TimeUpScreen{displayState.TimeUpHeader(retainedQuestionHeader)}} : ScreenModel{ScreenUnchanged{}};
        // Un buzzer déjà armé ignore `buzz_unlocked` en entier (US-FW-002 CA-2) : l'écran ne bouge pas. `question_open`, lui, remet le buzzer à zéro : il est toujours rendu (US-FW-012 CA-13, décision #101).
        if (questionArmed && message.Type() == "buzz_unlocked")
            return ScreenUnchanged{};
        if (message.Type() == "question_open")
            return OpeningScreenFor(message);
        // Sans titre retenu (connexion tardive) : l'écran d'ouverture d'un `question_open` sans numéro ni titre.
        if (message.Type() == "buzz_unlocked")
            return retainedOpening ? *retainedOpening : OpeningScreenFor(HubMessage{"question_open"});
        // Le bandeau d'état de la rapidité (US-FW-012 CA-8 et CA-9) : le titre retenu de l'écran d'ouverture y reste ; « À toi ! » a un pied, « X a buzzé » n'en a pas.
        if (message.Type() == "buzz_accepted")
            return StatusBannerScreen{"", displayState.YourTurnText(), RetainedTitle(retainedOpening), displayState.AnswerAloudFooter()};
        if (message.Type() == "buzz_locked")
            return displayState.HasWhoBuzzed(message)
                       ? ScreenModel{StatusBannerScreen{displayState.WhoBuzzed(message), displayState.BuzzedSuffix(), RetainedTitle(retainedOpening), ""}}
                       : ScreenModel{ScreenUnchanged{}};
        if (message.Type() == "question_title")
            return displayState.HasQuestionTitle(message) ? ScreenModel{QuestionTitleScreen{displayState.QuestionTitleLabelFor(message), message.Title()}} : ScreenModel{ScreenUnchanged{}};
        // D4 et D3 : un titre et un sous-titre autour d'un symbole, quel que soit l'état armé (US-FW-010 CA-5, US-FW-019 CA-1).
        if (message.Type() == "auth_success")
            return WaitingScreen{displayState.WaitingForGameMasterTitle(), displayState.WaitingForGameMasterSubtitle(), WaitingSymbol::Kind::Clock};
        if (message.Type() == "game_resumed")
            return WaitingScreen{displayState.GameResumedTitle(), displayState.GameResumedSubtitle(), WaitingSymbol::Kind::Play};
        if (message.Type() == "game_started" && message.HasQuizName() && message.HasQuestionCount())
            return GameIntroScreen{message.QuizName(), displayState.QuestionCountLabel(message.QuestionCount())};
        if (message.Type() == "game_completed" && message.HasRanking())
            return PodiumFor(message);
        // Un buzzer armé ignore `intermediate_ranking` en entier (US-FW-017 CA-5) ; un buzzer Inerte, y compris après sa réponse, son buzz ou invalidé, en remplace son écran (CA-2).
        if (message.Type() == "intermediate_ranking" && message.HasRanking())
            return questionArmed ? ScreenModel{ScreenUnchanged{}} : RankingFor(message, buzzerUsername);
        // Le résultat d'une question de rapidité : le bandeau d'état, le libellé et la réponse attendue (US-FW-013 CA-7 à CA-9, CA-11) ; l'état « a buzzé » ne sert qu'à un `correct` faux.
        if (displayState.IsSpeedResult(message))
            return SpeedResultScreen{displayState.SpeedResultBannerFor(message, buzzerBuzzed), displayState.AnswerLabel(), message.CorrectAnswer(), displayState.SpeedVerdictFor(message, buzzerBuzzed)};
        const std::vector<std::string> zones = displayState.ZoneTextsFor(message);
        // Un buzzer déjà armé ignore `question_choices` (US-FW-002 CA-2) : ses zones ne seraient pas actives, l'écran ne bouge pas (US-FW-011 CA-6).
        if (!zones.empty())
            return questionArmed ? ScreenModel{ScreenUnchanged{}} : ScreenModel{ZonesScreen{zones, displayState.QuestionHeaderFor(message)}};
        const ColoredText text = displayState.LcdTextFor(message);
        // L'accusé garde les zones sous un en-tête qui porte son texte (US-FW-011 CA-12).
        if (displayState.KeepsZonesFor(message))
            return MarkedZonesScreen{text};
        // Le résultat MCQ garde la mise en page de la question : l'en-tête sur une ligne, la bonne réponse en évidence, la zone d'une réponse fausse au cadre rouge (US-FW-013 CA-2 à CA-5) ;
        // `RetainingScreen` y met les propositions, ou en fait son texte en deux lignes plein écran s'il n'en retient aucune (CA-6).
        const int highlightedZone = displayState.HighlightedZoneFor(message);
        if (highlightedZone != DisplayState::NoZone)
            return MarkedZonesScreen{displayState.McqResultHeaderFor(message), {}, static_cast<size_t>(highlightedZone), ZoneOrNone(displayState.PlayerZoneFor(message)), text};
        if (text.empty())
            return ScreenUnchanged{};
        return TextScreen{text};
    }

    // Le bandeau du haut de l'écran que ce message produit (US-FW-009 CA-1 et CA-3) : un `auth_success` le crée, nom = son `username`, liaison « liée » ;
    // tout autre message garde le bandeau visible, même nom, même liaison.
    TopBar TopBarFor(const HubMessage &message, const TopBar &visibleTopBar) const
    {
        if (message.Type() == "auth_success")
            return TopBar::ForPlayer(message.Username());
        return visibleTopBar;
    }

    // Le bandeau de l'init : visible dès la mise sous tension, nom vide, liaison « coupée » (US-FW-010 CA-1, US-FW-009 CA-3 et CA-4).
    TopBar TopBarForInit() const
    {
        return TopBar::ForPlayer("").WithLinkCut();
    }

    ScreenModel ScreenForBuzzSent() const
    {
        return BuzzSentScreen{displayState.BuzzSentHeaderText(), displayState.WaitingForConfirmationText()};
    }

    ScreenModel ScreenForInit() const
    {
        return TextScreen{displayState.LcdTextForInit()};
    }

    ScreenModel ScreenForLoginRefused() const
    {
        return LoginRefusedScreen{displayState.LoginRefusedTitle(), displayState.LoginRefusedCause(), displayState.LoginRefusedWayOut()};
    }

    ScreenModel ScreenForOutOfGame() const
    {
        return OutOfGameScreen{displayState.OutOfGameTitle(), displayState.OutOfGameCause(), displayState.OutOfGameWayOut()};
    }

    // Le bandeau de coupure de la tentative en cours ; le dernier écran à atténuer est ajouté par `RetainingScreen`.
    ScreenModel ScreenForConnectionLost(int attempt) const
    {
        return ConnectionLostScreen{displayState.ConnectionLostTitle(), displayState.ConnectionLostAttemptLabel(attempt), attempt, DisplayState::ReconnectionAttemptCount};
    }

    ScreenModel ScreenForTappedAnswer(char letter) const
    {
        const int zone = displayState.ZoneIndexForAnswer(letter);
        if (zone == DisplayState::NoZone)
            return ScreenUnchanged{};
        return MarkedZonesScreen{"", {}, static_cast<size_t>(zone)};
    }

private:
    static std::optional<size_t> ZoneOrNone(int zone)
    {
        if (zone == DisplayState::NoZone)
            return std::nullopt;
        return static_cast<size_t>(zone);
    }

    // Sans titre retenu (connexion tardive) : une zone du titre vide.
    static std::string RetainedTitle(const std::optional<SpeedOpeningScreen> &retainedOpening)
    {
        return retainedOpening ? retainedOpening->title : "";
    }

    SpeedOpeningScreen OpeningScreenFor(const HubMessage &questionOpen) const
    {
        return SpeedOpeningScreen{displayState.QuestionHeaderFor(questionOpen), questionOpen.Title(), displayState.OpeningFooter()};
    }

    static constexpr size_t PodiumStepCount = 3; // première, deuxième et troisième marches (US-FW-018 CA-2) ; les trois lignes du classement intermédiaire (US-FW-017 CA-3)
    static_assert(Palette::PlaceColors.size() == PodiumStepCount, "les lignes rendues par `FirstRows` ont chacune leur couleur de place");

    static RankingRow RowOf(const RankingLine &line)
    {
        return {line.rank, line.participantName, line.cumulativeScore};
    }

    // Les trois premières lignes reçues au plus, dans l'ordre du hub : le podium et le classement intermédiaire.
    static std::vector<RankingRow> FirstRows(const std::vector<RankingLine> &ranking)
    {
        std::vector<RankingRow> rows;
        for (size_t i = 0; i < ranking.size() && i < PodiumStepCount; ++i)
            rows.push_back(RowOf(ranking[i]));
        return rows;
    }

    ScreenModel RankingFor(const HubMessage &message, const std::string &buzzerUsername) const
    {
        RankingScreen ranking{displayState.RankingTitle(), FirstRows(message.Ranking())};
        // Le buzzer est reconnu par l'égalité exacte de son `username` avec le `buzzer_username` d'une ligne : seules les lignes sous les trois premières comptent, une ligne du podium n'en ajoute pas (US-FW-017 CA-4).
        for (size_t i = PodiumStepCount; i < message.Ranking().size(); ++i)
        {
            if (message.Ranking()[i].buzzerUsername == buzzerUsername)
            {
                ranking.buzzerRow = RowOf(message.Ranking()[i]);
                break;
            }
        }
        return ranking;
    }

    ScreenModel PodiumFor(const HubMessage &message) const
    {
        return PodiumScreen{displayState.PodiumTitle(), FirstRows(message.Ranking())};
    }
};

#endif
