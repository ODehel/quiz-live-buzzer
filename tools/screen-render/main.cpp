// Dessine les écrans du buzzer en PNG sur un PC (Linux) : `GfxScreen`, inchangé, dessine sur une dalle en mémoire (`MemoryPanel.h`).
// Usage : `screen-render <dossier de sortie> <dossier des images des réactions>` (`scripts/generate-reaction-images.py`) ; un PNG de 800 × 480 par écran, nommé d'après l'écran. Code de sortie 1 si un PNG n'a pas pu être écrit.
// Les textes sont ceux des producteurs (`DisplayState`, `ScreenPresenter`) quand ils sont fixes ; le reste (questions, noms, scores) est une donnée plausible de partie.
#include "GfxScreen.h"
#include "MemoryPanel.h"
#include "PhotoSamples.h"
#include "Overloaded.h"
#include "Reaction.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace
{
    struct ScreenCase
    {
        std::string name;
        TopBar topBar;
        ScreenModel model;
        bool blinkOff = false; // l'écran affiché, puis la phase éteinte du clignotement redessinée par-dessus, comme le fait l'animateur (US-FW-016 CA-4, CA-8)
    };

    const std::vector<std::string> mcqChoices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};
    const std::string speedTitle = "Quel fleuve traverse Orléans, Tours et Nantes avant de rejoindre l’océan Atlantique ?";

    std::vector<ScreenCase> ScreenCases()
    {
        const TopBar player = TopBar::ForPlayer("Léa");
        const TopBar playerLinkCut = player.WithLinkCut();
        const TopBar init = TopBar::ForPlayer("").WithLinkCut();
        // Un compte du hub : le bandeau porte la pastille de sa couleur devant le nom (US-FW-009 CA-9) ; « Léa » n'est pas un compte du hub, son bandeau n'en a pas.
        const TopBar secondAccount = TopBar::ForAccount("quiz_buzzer_02");
        const TopBar tenthAccount = TopBar::ForAccount("quiz_buzzer_10");

        const WaitingScreen waitingForGameMaster{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
        ConnectionLostScreen connectionLostOverChoices{"Connexion perdue", "Reconnexion…"};
        connectionLostOverChoices.dimmed = DimmedScreen{"", mcqChoices, 1};
        const WaitingScreen listen{"Écoute bien !", "Question 3", WaitingSymbol::Kind::Speaker};
        ConnectionLostScreen connectionLostOverListen{"Connexion perdue", "Reconnexion…"};
        connectionLostOverListen.dimmed.waiting = listen;
        ConnectionLostScreen connectionLostOverWaiting{"Connexion perdue", "Reconnexion…"};
        connectionLostOverWaiting.dimmed.waiting = waitingForGameMaster;

        std::string wideTitle; // 250 « ¼ » d'un seul mot, la borne du hub dans le glyphe le plus large : coupé par « … » aux lignes qui tiennent (US-FW-008 CA-7)
        for (int fraction = 0; fraction < 250; ++fraction)
            wideTitle += "¼";

        // Le dernier écran atténué sous la coupure, un contenu de `DimmedScreen` à la fois (US-FW-015 CA-2) : ce que `RetainingScreen` y met pour chaque écran retenu.
        const std::vector<RankingRow> podiumRows{{1, "Hélène", 160}, {2, "Jérôme", 130}, {3, "Maëlle", 110}};
        const RankingScreen rankingScreen{"Classement provisoire", {{1, "Hélène", 120}, {2, "Jérôme", 90}, {3, "Maëlle", 70}}, RankingRow{6, "Léa", 40}};
        const GameIntroScreen gameIntroScreen{"Culture générale : spécial fêtes de fin d’année", "12 questions"};
        const auto connectionLostOver = [](DimmedScreen dimmed)
        {
            ConnectionLostScreen screen{"Connexion perdue", "Reconnexion…"};
            screen.dimmed = std::move(dimmed);
            return screen;
        };
        DimmedScreen dimmedElimination;
        dimmedElimination.text = "Raté…\nÉliminé pour cette question";
        DimmedScreen dimmedTitle;
        dimmedTitle.title = speedTitle;
        DimmedScreen dimmedTimeUp;
        dimmedTimeUp.text = "Trop tard";
        dimmedTimeUp.timeUp = true;
        DimmedScreen dimmedAnswer;
        dimmedAnswer.answer = "La Loire";
        const RankingRow tiedBuzzerRow{3, "Léa", 110}; // à égalité avec la 3e ligne, mais au-delà : sans sa ligne le joueur serait invisible (US-FW-018 CA-2)
        DimmedScreen dimmedPodium;
        dimmedPodium.podium = podiumRows;
        DimmedScreen dimmedPodiumBuzzerRow = dimmedPodium;
        dimmedPodiumBuzzerRow.podiumBuzzerRow = tiedBuzzerRow;
        DimmedScreen dimmedGameIntro;
        dimmedGameIntro.gameIntro = gameIntroScreen;
        DimmedScreen dimmedRanking;
        dimmedRanking.ranking = rankingScreen;

        // Le choix du joueur (US-FW-011 CA-10 à CA-12, US-FW-013 CA-4) : le modèle porte la couleur du joueur, remplie en jeu par `RetainingScreen` depuis son bandeau ; ici celle du compte du bandeau de l'image.
        const std::optional<uint32_t> colour2 = secondAccount.playerColor;
        const std::optional<uint32_t> colour10 = tenthAccount.playerColor;
        const MarkedZonesScreen chosenZone{"Question 3", mcqChoices, 1, std::nullopt, "", true, colour2};
        const MarkedZonesScreen chosenBottomZone{"Question 3", mcqChoices, 2, std::nullopt, "", true, colour10}; // la pilule déborde sur la carte du dessus ; l'encre est blanche sur la couleur 10
        const MarkedZonesScreen chosenZoneWithoutColour{"Question 3", mcqChoices, 1, std::nullopt, "", true, std::nullopt}; // un compte hors de `quiz_buzzer_01` à `10` : marque blanche (US-FW-009 CA-9)
        const MarkedZonesScreen answerReceived{"Réponse enregistrée", mcqChoices, 1, std::nullopt, "", true, colour2};
        // Le chrono de l'en-tête (US-FW-011 CA-7, CA-12) : le modèle porte la seconde courante, que `RetainingScreen` fait avancer en jeu.
        const MarkedZonesScreen chosenZoneUnderCountdown{"Question 3", mcqChoices, 1, std::nullopt, "", true, colour2, Countdown{4, 30}};
        const MarkedZonesScreen answerReceivedUnderCountdown{"Réponse enregistrée", mcqChoices, 1, std::nullopt, "", true, colour2, Countdown{17, 30}};
        const MarkedZonesScreen wrongAnswerResult{
            ColoredText{{"Bonne réponse : ", Palette::White}, {"A", Palette::Gold}, {" · Votre réponse : ", Palette::White}, {"B", Palette::Pink}}, mcqChoices, 0, 1, "", false, colour2};
        const MarkedZonesScreen correctAnswerResult{
            ColoredText{{"Bonne réponse : ", Palette::White}, {"A", Palette::Gold}, {" · Votre réponse : ", Palette::White}, {"A", Palette::Gold}}, mcqChoices, 0, 0, "", false, colour2};
        const MarkedZonesScreen unansweredResult{ColoredText{{"Bonne réponse : ", Palette::White}, {"A", Palette::Gold}}, mcqChoices, 0, std::nullopt, "", false, colour2}; // le joueur n'a pas répondu (qcm-08)
        const StatusBannerScreen yourTurn{"", "À toi !", speedTitle, "Réponds à voix haute"};
        const StatusBannerScreen yourTurnWithCountdown{"", "À toi !", speedTitle, "Réponds à voix haute", Countdown{14, 30}};
        const SpeedResultScreen validated{"Validé · +10 pts", "Bonne réponse", "La Loire", SpeedVerdict::Validated};

        return {
            {"init", init, TextScreen{"Buzz’\nO’Live\nConnexion…"}},
            {"waiting-game-master", player, waitingForGameMaster},
            {"waiting-game-master-player-colour-10", TopBar::ForAccount("quiz_buzzer_10"), waitingForGameMaster}, // la couleur 10, la dernière de la palette
            {"waiting-game-resumed", player, WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play}},
            {"question-image-wait", player, TextScreen{"Question 3"}}, // US-FW-020 CA-3 : l'attente d'une ligne avant la photo
            {"question-sound-listen", player, listen}, // US-FW-020 CA-2 : le haut-parleur or, « Écoute bien ! », « Question 3 »
            {"game-intro", player, gameIntroScreen},
            {"game-intro-player-name", secondAccount.WithPlayerName("Léa"), gameIntroScreen}, // US-FW-009 CA-2 : le nom du joueur derrière la pastille du compte, dès le démarrage de la partie
            {"game-intro-player-name-cut", secondAccount.WithPlayerName("Maximilienne-Alexandra de la Tour d’Auvergne"), gameIntroScreen}, // un nom long coupé avant « Buzz’O’Live » (CA-5)
            {"game-intro-one-word", player, GameIntroScreen{"CULTURE_GENERALE_SAISON_1_SAMEDI_SOIR", "12 questions"}}, // un seul mot trop large pour 48 px : entier en 38 px (US-FW-008 CA-2)
            {"question-title", player, QuestionTitleScreen{"Question 3", "Quel peintre a réalisé la série des « Nymphéas » ?"}},
            {"question-title-cut", player, QuestionTitleScreen{"Question 3", wideTitle}},
            {"mcq-choices", player, ZonesScreen{mcqChoices, "Question 3"}},
            {"mcq-choices-player-colour", secondAccount, ZonesScreen{mcqChoices, "Question 3"}}, // la couleur 2, celle des maquettes (`qcm-02-choices.html`)
            {"mcq-highlighted", secondAccount, chosenZone},
            {"mcq-highlighted-off", secondAccount, chosenZone, true},
            {"mcq-highlighted-bottom-colour-10", tenthAccount, chosenBottomZone},
            {"mcq-highlighted-bottom-colour-10-off", tenthAccount, chosenBottomZone, true},
            {"mcq-highlighted-without-colour", player, chosenZoneWithoutColour},
            {"mcq-answer-received", secondAccount, answerReceived},
            {"mcq-answer-received-off", secondAccount, answerReceived, true},
            {"mcq-countdown", secondAccount, ZonesScreen{mcqChoices, "Question 3", Countdown{10, 30}}}, // blanc, un tiers du temps total : aussi l'écran d'une reconnexion à 10 s de la fin
            {"mcq-countdown-full", secondAccount, ZonesScreen{mcqChoices, "Question 3", Countdown{60, 60}}}, // l'anneau plein, la plus longue valeur du hub
            {"mcq-countdown-urgent", secondAccount, ZonesScreen{mcqChoices, "Question 3", Countdown{5, 30}}}, // rose à 5 s
            {"mcq-countdown-zero", secondAccount, ZonesScreen{mcqChoices, "Question 3", Countdown{0, 30}}}, // l'anneau vide, qui reste jusqu'au message suivant
            {"mcq-countdown-highlighted", secondAccount, chosenZoneUnderCountdown}, // l'étiquette de la carte B passe devant le chrono et en cache le bas (choix d'Olivier du 2026-12-21)
            {"mcq-countdown-highlighted-off", secondAccount, chosenZoneUnderCountdown, true},
            {"mcq-countdown-answer-received", secondAccount, answerReceivedUnderCountdown},
            {"mcq-countdown-answer-received-off", secondAccount, answerReceivedUnderCountdown, true},
            {"mcq-result", secondAccount, wrongAnswerResult}, // la bonne réponse en or, la zone du joueur à son cadre et à son étiquette (US-FW-013 CA-4)
            {"mcq-result-off", secondAccount, wrongAnswerResult, true},
            {"mcq-result-correct", secondAccount, correctAnswerResult}, // le joueur a juste : la carte or porte son cadre et son étiquette
            {"mcq-result-correct-off", secondAccount, correctAnswerResult, true},
            {"mcq-result-unanswered", secondAccount, unansweredResult}, // sans réponse du joueur : aucune marque
            {"mcq-result-no-proposal", player,
             TextScreen{ColoredText{{"Bonne réponse : ", Palette::White}, {"A", Palette::Gold}, {"\nVotre réponse : ", Palette::White}, {"B", Palette::Pink}}}}, // aucune proposition retenue : le texte en deux lignes (US-FW-013 CA-6)
            {"speed-opening", player, SpeedOpeningScreen{"Question 4", speedTitle, "Appuie sur le bouton rouge"}},
            // Le chrono de l'en-tête de la rapidité (US-FW-012 CA-3, décision #246) : le même que celui des propositions, blanc, rose à 5 s ou moins, anneau vide à 0 s.
            {"speed-opening-countdown", player, SpeedOpeningScreen{"Question 4", speedTitle, "Appuie sur le bouton rouge", Countdown{24, 30}}},
            {"speed-opening-countdown-urgent", player, SpeedOpeningScreen{"Question 4", speedTitle, "Appuie sur le bouton rouge", Countdown{5, 30}}},
            {"speed-opening-countdown-zero", player, SpeedOpeningScreen{"Question 4", speedTitle, "Appuie sur le bouton rouge", Countdown{0, 30}}},
            {"speed-buzz-sent", player, BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}},
            {"speed-buzz-sent-countdown", player, BuzzSentScreen{"Buzz envoyé", "En attente de confirmation", Countdown{17, 30}}}, // figé à la seconde de l'appui
            {"speed-your-turn", player, yourTurn},
            {"speed-your-turn-off", player, yourTurn, true},
            // Le temps qu'il restait quand le buzzer a buzzé (US-FW-012 CA-8), à droite du bandeau, sur l'or allumé comme sur le fond sobre de la phase éteinte.
            {"speed-your-turn-countdown", player, yourTurnWithCountdown},
            {"speed-your-turn-countdown-off", player, yourTurnWithCountdown, true},
            {"speed-your-turn-countdown-urgent", player, StatusBannerScreen{"", "À toi !", speedTitle, "Réponds à voix haute", Countdown{3, 30}}},
            {"speed-someone-buzzed", player, StatusBannerScreen{"Jérôme", " a buzzé", speedTitle, ""}},
            // Le temps qu'il restait quand l'autre a buzzé (US-FW-012 CA-9), à droite du bandeau ; le nom se tronque dans la place à gauche de l'anneau.
            {"speed-someone-buzzed-countdown", player, StatusBannerScreen{"Jérôme", " a buzzé", speedTitle, "", Countdown{14, 30}}},
            {"speed-someone-buzzed-countdown-urgent", player, StatusBannerScreen{"Jérôme", " a buzzé", speedTitle, "", Countdown{3, 30}}},
            {"speed-someone-buzzed-countdown-long-name", player, StatusBannerScreen{"Maximilienne-Alexandra de la Tour d’Auvergne-Lauraguais", " a buzzé", speedTitle, "", Countdown{14, 30}}},
            {"speed-eliminated", player, TextScreen{ColoredText{{"Raté…\n", Palette::Pink}, {"Éliminé pour cette question", Palette::Lavender}}}},
            {"speed-result-validated", player, validated},
            {"speed-result-validated-off", player, validated, true},
            {"speed-result-missed", player, SpeedResultScreen{"Raté", "Bonne réponse", "La Loire", SpeedVerdict::Missed}},
            {"speed-result-over", player, SpeedResultScreen{"Question terminée", "Bonne réponse", "La Loire", SpeedVerdict::Over}},
            {"time-up", player, TimeUpScreen{"Question 4"}},
            {"ranking", player, rankingScreen},
            {"ranking-without-buzzer-row", player, RankingScreen{"Classement provisoire", {{1, "Hélène", 120}, {2, "Jérôme", 90}, {3, "Maëlle", 70}}}}, // le buzzer est sur le podium ou inconnu : aucune ligne à lui (US-FW-017 CA-4)
            {"ranking-missing-character", secondAccount.WithPlayerName("Léa \U0001F600"), RankingScreen{"Classement provisoire", {{1, "Hélène", 120}, {2, "Léa \U0001F600", 90}, {3, "Maëlle", 70}}}}, // un émoji dans un nom : « ? » dans le bandeau et sur la ligne (US-FW-008 CA-10)
            {"podium", player, PodiumScreen{"Classement final", podiumRows}},
            {"podium-buzzer-row", player, PodiumScreen{"Classement final", podiumRows, tiedBuzzerRow}},
            {"podium-two-players", player, PodiumScreen{"Classement final", {{1, "Hélène", 160}, {2, "Jérôme", 130}}}},
            {"podium-one-player", player, PodiumScreen{"Classement final", {{1, "Hélène", 160}}}},
            {"connection-lost-choices", playerLinkCut, connectionLostOverChoices},
            {"connection-lost-choices-player-colour", secondAccount.WithLinkCut(), connectionLostOverChoices}, // la pastille, comme le nom, n'est pas atténuée sous la coupure
            {"connection-lost-waiting", playerLinkCut, connectionLostOverWaiting},
            {"connection-lost-question-sound", playerLinkCut, connectionLostOverListen},
            {"connection-lost-elimination", playerLinkCut, connectionLostOver(dimmedElimination)},
            {"connection-lost-speed-title", playerLinkCut, connectionLostOver(dimmedTitle)},
            {"connection-lost-time-up", playerLinkCut, connectionLostOver(dimmedTimeUp)},
            {"connection-lost-speed-answer", playerLinkCut, connectionLostOver(dimmedAnswer)},
            {"connection-lost-podium", playerLinkCut, connectionLostOver(dimmedPodium)},
            {"connection-lost-podium-buzzer-row", playerLinkCut, connectionLostOver(dimmedPodiumBuzzerRow)},
            {"connection-lost-game-intro", playerLinkCut, connectionLostOver(dimmedGameIntro)},
            {"connection-lost-ranking", playerLinkCut, connectionLostOver(dimmedRanking)},
            {"login-refused", init, LoginRefusedScreen{"Connexion refusée", "Le hub n’a pas accepté ce buzzer", "Préviens le maître du jeu"}},
            {"pairing", init, PairingScreen{"Appairage", "BuzzOLive-7A3F", "Dans Buzz’O’Live sur le PC : Buzzers > Ajouter"}}, // US-FW-024 CA-8
        };
    }

    // La phase éteinte, redessinée par-dessus l'écran affiché : la zone en évidence d'un MCQ ou le bandeau de « À toi ! » et de « Validé » (les quatre sortes d'écran qui clignotent, US-FW-016 CA-5 ; tout autre modèle reste inchangé).
    void RedrawOff(GfxScreen &screen, const ScreenModel &model)
    {
        std::visit(Overloaded{[&screen](const MarkedZonesScreen &zones) { screen.RedrawHighlightedZone(zones, BlinkPhase::Off); },
                              [&screen](const StatusBannerScreen &banner) { screen.RedrawBanner(banner, BlinkPhase::Off); },
                              [&screen](const SpeedResultScreen &result) { screen.RedrawBanner(result, BlinkPhase::Off); },
                              [](const auto &) {}},
                   model);
    }

    bool WritePng(MemoryDevice &lcd, const std::filesystem::path &path)
    {
        size_t length = 0;
        void *png = lcd.createPng(&length, 0, 0, lcd.width(), lcd.height());
        if (png == nullptr)
            return false;
        FILE *file = std::fopen(path.string().c_str(), "wb");
        bool written = file != nullptr && std::fwrite(png, 1, length, file) == length;
        if (file != nullptr && std::fclose(file) != 0)
            written = false;
        std::free(png); // `createPng` alloue le PNG avec `malloc` (miniz)
        return written;
    }

    // La photo d'une question (US-FW-020 CA-9) : l'attente « Question 3 », puis la photo qui la recouvre, comme le fait `PhotoLoader`. Le JPEG est décodé pour de bon par LovyanGFX : la mise en page,
    // la photo entière et le cadre qui la serre sont prouvés en pixels.
    struct PhotoCase
    {
        std::string name;
        const unsigned char *jpeg;
        size_t size;
    };

    int RenderPhotos(MemoryDevice &lcd, const std::filesystem::path &outputDirectory)
    {
        const std::vector<PhotoCase> photos{
            {"question-photo-wide", PhotoSamples::Wide, sizeof(PhotoSamples::Wide)},
            {"question-photo-portrait", PhotoSamples::Portrait, sizeof(PhotoSamples::Portrait)},
        };
        int failures = 0;
        for (const PhotoCase &photo : photos)
        {
            GfxScreen screen(lcd);
            screen.Display(TopBar::ForPlayer("Léa"), TextScreen{"Question 3"});
            const std::optional<JpegSize> size = JpegHeader::SizeOf(photo.jpeg, photo.size);
            if (!size || !screen.ShowPhoto(photo.jpeg, photo.size, *size))
            {
                std::fprintf(stderr, "La photo %s n'a pas pu être dessinée\n", photo.name.c_str());
                ++failures;
            }
            const std::filesystem::path path = outputDirectory / (photo.name + ".png");
            if (WritePng(lcd, path))
                std::printf("%s\n", path.string().c_str());
            else
            {
                std::fprintf(stderr, "Échec de l'écriture de %s\n", path.string().c_str());
                ++failures;
            }
            lcd.unloadFont();
        }
        return failures;
    }

    std::vector<uint8_t> ReadFile(const std::filesystem::path &path)
    {
        std::ifstream file(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    // Les réactions d'une situation, celles du personnage masculin puis celles du féminin (US-FW-014 CA-9).
    std::vector<Reaction> ReactionsOfBothCharacters(Situation situation)
    {
        std::vector<Reaction> reactions = Reactions::For(situation, CharacterModel::Male);
        const std::vector<Reaction> female = Reactions::For(situation, CharacterModel::Female);
        reactions.insert(reactions.end(), female.begin(), female.end());
        return reactions;
    }

    // Les vingt réactions, dix par personnage (US-FW-014 CA-10, CA-11), lues dans le catalogue du buzzer : un fichier que le générateur n'écrit pas fait échouer le programme.
    // Une image coupée au milieu, ou dont un octet du milieu est altéré, est refusée sans toucher à l'écran (CA-7).
    int RenderReactions(MemoryDevice &lcd, const std::filesystem::path &outputDirectory, const std::filesystem::path &imageDirectory)
    {
        int failures = 0;
        for (const Situation situation : {Situation::RightAnswer, Situation::WrongAnswer, Situation::NoAnswer, Situation::Eliminated})
        {
            for (const Reaction &reaction : ReactionsOfBothCharacters(situation))
            {
                GfxScreen screen(lcd);
                screen.Display(TopBar::ForPlayer("Léa"), TextScreen{"Question 3"});
                const std::vector<uint8_t> png = ReadFile(imageDirectory / reaction.image);
                lcd.TakeWriteCounts();
                const bool cutImageShown = screen.ShowReaction(TopBar::ForPlayer("Léa"), reaction.label, png.data(), png.size() / 2);
                const std::vector<uint32_t> writes = lcd.TakeWriteCounts();
                if (cutImageShown || std::any_of(writes.begin(), writes.end(), [](uint32_t count) { return count > 0; }))
                {
                    std::fprintf(stderr, "L'image coupée de %s n'a pas été refusée, ou l'écran a changé\n", reaction.image.c_str());
                    ++failures;
                }
                std::vector<uint8_t> damaged = png;
                damaged[damaged.size() / 2] ^= 0x01;
                const bool damagedImageShown = screen.ShowReaction(TopBar::ForPlayer("Léa"), reaction.label, damaged.data(), damaged.size());
                const std::vector<uint32_t> damagedWrites = lcd.TakeWriteCounts();
                if (damagedImageShown || std::any_of(damagedWrites.begin(), damagedWrites.end(), [](uint32_t count) { return count > 0; }))
                {
                    std::fprintf(stderr, "L'image altérée de %s n'a pas été refusée, ou l'écran a changé\n", reaction.image.c_str());
                    ++failures;
                }
                if (!screen.ShowReaction(TopBar::ForPlayer("Léa"), reaction.label, png.data(), png.size()))
                {
                    std::fprintf(stderr, "La réaction %s n'a pas pu être dessinée\n", reaction.image.c_str());
                    ++failures;
                }
                const std::filesystem::path path = outputDirectory / ("reaction-" + reaction.image);
                if (WritePng(lcd, path))
                    std::printf("%s\n", path.string().c_str());
                else
                {
                    std::fprintf(stderr, "Échec de l'écriture de %s\n", path.string().c_str());
                    ++failures;
                }
                lcd.unloadFont();
            }
        }
        return failures;
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::fprintf(stderr, "Usage : %s <dossier de sortie> <dossier des images des réactions>\n", argv[0]);
        return 1;
    }
    const std::filesystem::path outputDirectory = argv[1];
    std::filesystem::create_directories(outputDirectory);

    MemoryDevice lcd(BoardPanel.width, BoardPanel.height);
    lcd.init();
    int failures = 0;
    for (const ScreenCase &screenCase : ScreenCases())
    {
        GfxScreen screen(lcd); // un écran neuf par image : aucune police chargée ne passe d'une image à l'autre
        screen.Display(screenCase.topBar, screenCase.model);
        if (screenCase.blinkOff)
            RedrawOff(screen, screenCase.model);
        const std::filesystem::path path = outputDirectory / (screenCase.name + ".png");
        if (WritePng(lcd, path))
            std::printf("%s\n", path.string().c_str());
        else
        {
            std::fprintf(stderr, "Échec de l'écriture de %s\n", path.string().c_str());
            ++failures;
        }
        // La police VLW chargée par `GfxScreen` doit être libérée avant la destruction de la dalle : sinon `~VLWfont` appelle une méthode virtuelle pure (constaté à -O0).
        lcd.unloadFont();
    }
    failures += RenderPhotos(lcd, outputDirectory);
    failures += RenderReactions(lcd, outputDirectory, argv[2]);
    return failures == 0 ? 0 : 1;
}
