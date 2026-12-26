#ifndef SCREEN_MODEL_H
#define SCREEN_MODEL_H

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "BoardPanel.h"
#include "ColoredText.h"
#include "Countdown.h"
#include "SpeedVerdict.h"
#include "TopBar.h"
#include "WaitingSymbol.h"

struct TextScreen
{
    ColoredText text;

    bool operator==(const TextScreen &other) const
    {
        return text == other.text;
    }
};

// Rien à redessiner : l'écran reste tel quel.
struct ScreenUnchanged
{
    bool operator==(const ScreenUnchanged &) const
    {
        return true;
    }
};

// La bande de 60 px juste sous le bandeau du haut : l'en-tête des écrans, le bandeau d'état, le bandeau de coupure rouge qui remplace l'en-tête et l'en-tête du podium.
// Une seule définition ; chaque écran garde son nom (`HeaderHeight`, `BannerHeight`) comme alias. Le bandeau du haut (`TopBar::Height`) est autre chose.
// `Bottom` : le bas de l'en-tête (y 120), sous le bandeau du haut ; les bandes du podium et du classement en partent (décision #171), les zones atténuées de la coupure aussi (`ConnectionLostScreen::DimmedTop`, `SpeedResultScreen::AnswerTop`, décision #172).
// Le bandeau du haut et l'en-tête font tous deux 60 px : les échanger ici ne change aucune valeur, aucun test ne le voit (mutant équivalent, décision #171).
struct HeaderBand
{
    static constexpr int Height = 60;
    static constexpr int Bottom = TopBar::Height + Height;
};

// La bande latérale des écrans de listes (le podium et le classement intermédiaire) : la dalle de 800 px moins une marge de 12 px de chaque côté, soit 776 px à partir de x 12.
// Une seule définition ; `PodiumLayout::BandX` et `BandWidth`, `RankingLayout::RowX` et `RowWidth` en sont les alias. `PanelWidth` est la largeur de la dalle de la carte (`BoardPanel`, `BoardPanel.h`).
struct ContentBand
{
    static constexpr int PanelWidth = BoardPanel.width;
    static constexpr int SideMargin = 12;
    static constexpr int Width = PanelWidth - 2 * SideMargin;
};

// L'écran du titre d'une question (US-FW-011 CA-1, US-FW-008 CA-6, décision #129 S6) : la pastille `label` (« Question N »), séparée du titre `title`, qui est dessiné dessous.
// Les deux sont centrés ensemble dans la dalle sous le bandeau du haut (`QuestionTitleLayout`). Ni zones, ni tactile.
struct QuestionTitleScreen
{
    std::string label;
    std::string title;

    bool operator==(const QuestionTitleScreen &other) const
    {
        return label == other.label && title == other.title;
    }
};

// « Trop tard » (US-FW-011 CA-9, US-FW-012 CA-12, décision #128 Q3), à `timer_end` d'un mode armé : sous le bandeau du haut, l'en-tête `headerText` (« Question N », avec son trait comme l'écran d'ouverture),
// puis, centrés dans la bande restante, l'anneau rose vide (pas de chrono : décision #246) et `text` (« Trop tard ») en 48 px. Ni zones, ni chrono, ni zone tactile.
struct TimeUpScreen
{
    std::string headerText;
    std::string text = "Trop tard"; // fixe : le libellé de l'écran, comme les titres de « Hors jeu » et de la coupure, mais sans producteur qui le varie

    bool operator==(const TimeUpScreen &other) const
    {
        return headerText == other.headerText && text == other.text;
    }
};

// Les propositions d'une question, une zone tactile par texte, sous un en-tête (US-FW-011 CA-3) qui porte `headerText` à gauche et le chrono `countdown` à droite (CA-7 ; vide : pas de chrono).
struct ZonesScreen
{
    // Hauteur de l'en-tête, sous le bandeau du haut : les zones occupent la dalle moins le bandeau et cet en-tête (US-FW-011 CA-4).
    // `GfxScreen` le dessine, `TappableZonesScreen` découpe les zones tactiles dessous.
    static constexpr int HeaderHeight = HeaderBand::Height;

    std::vector<std::string> zoneTexts;
    std::string headerText = {};
    std::optional<Countdown> countdown = std::nullopt;

    bool operator==(const ZonesScreen &other) const
    {
        return zoneTexts == other.zoneTexts && headerText == other.headerText && countdown == other.countdown;
    }
};

// L'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1) : l'en-tête (« Question N » et, à droite, le chrono `countdown`, CA-3 ; vide : pas de chrono), le titre dans sa zone, puis le pied
// (le bouton rouge dessiné et son libellé).
struct SpeedOpeningScreen
{
    // Les trois bandes sous le bandeau du haut (US-FW-012 CA-5) : l'en-tête, la zone du titre (800 x 280 px) et le pied (800 x 80 px). `GfxScreen` les dessine.
    static constexpr int HeaderHeight = HeaderBand::Height;
    static constexpr int TitleZoneHeight = 280;
    static constexpr int FooterHeight = 80;

    std::string headerText;
    std::string title;
    std::string footerText;
    std::optional<Countdown> countdown = std::nullopt;

    bool operator==(const SpeedOpeningScreen &other) const
    {
        return headerText == other.headerText && title == other.title && footerText == other.footerText && countdown == other.countdown;
    }
};

// L'écran « Buzz envoyé » (US-FW-012 CA-6, décision #118), à l'appui local sur le bouton rouge : l'en-tête `headerText`, puis dans la bande un disque blanc au-dessus du libellé `waitingText`.
// Le disque n'est pas dans le modèle : il est toujours là, c'est du dessin. Il n'y a pas de titre. `countdown` : le chrono de l'ouverture, figé à la seconde qu'il montrait à l'appui (US-FW-012 CA-3, CA-6,
// décision #246), à droite de l'en-tête ; laissé vide par les producteurs, `RetainingScreen` y met celui de l'écran d'ouverture qu'il remplace.
struct BuzzSentScreen
{
    // L'en-tête (`HeaderBand::Height`, 60 px), puis la bande de 360 px où le groupe (le disque, l'écart, le libellé) est centré : choix de session, la spec ne donne que les 120 px du disque.
    // L'écart de 32 px est celui de la maquette `speed-02` (4 unités de 8 px). `GfxScreen` les dessine.
    static constexpr int DiscDiameter = 120;
    static constexpr int DiscLabelGap = 32;
    static constexpr int LabelFontSize = 1; // Oswald 38 px, indice 1 de `ThreeRealFonts` : la taille du libellé, lue par `GfxScreen::ShowBuzzSent` et par `test_text_layout`

    std::string headerText;
    std::string waitingText;
    std::optional<Countdown> countdown = std::nullopt;

    bool operator==(const BuzzSentScreen &other) const
    {
        return headerText == other.headerText && waitingText == other.waitingText && countdown == other.countdown;
    }
};

// Le bandeau d'état d'une question de rapidité (US-FW-012 CA-8 et CA-9, décision #115) : « À toi ! » ou « X a buzzé », à la place de l'en-tête, puis le titre retenu dans la même zone
// que l'écran d'ouverture (CA-5, pas de saut) et, pour « À toi ! » seulement, un pied sans disque. Le bandeau est le modèle commun de US-FW-013 CA-7 à CA-9.
// Le texte du bandeau est `name` suivi de `text` : `name` est la partie tronquable (le nom de qui a buzzé, vide pour « À toi ! »), `text` la partie qui reste toujours entière.
// La troncature se mesure à l'adaptateur, qui a la police (`StatusBannerText`) : le modèle porte le nom entier.
// `countdown` : le temps qu'il restait quand le buzz a eu lieu, tenu, à droite du bandeau (« X a buzzé », US-FW-012 CA-9, décision #258 ; « À toi ! », CA-8, décision #261) ; vide sans `remaining_seconds` : le nom et le texte
// se centrent alors sur toute la largeur.
struct StatusBannerScreen
{
    // Les trois bandes sous le bandeau du haut (US-FW-012 CA-5) : le bandeau d'état, la zone du titre et le pied. La zone du titre et le pied sont ceux de l'écran d'ouverture.
    static constexpr int BannerHeight = HeaderBand::Height;
    static constexpr int TitleZoneHeight = SpeedOpeningScreen::TitleZoneHeight;
    static constexpr int FooterHeight = SpeedOpeningScreen::FooterHeight;

    std::string name;
    std::string text;
    std::string title;
    std::string footerText; // vide : pas de pied (« X a buzzé » laisse les 80 px du bas vides)
    std::optional<Countdown> countdown = std::nullopt;

    // Un nom vide est « À toi ! », un nom est celui de qui a buzzé : seul « À toi ! » clignote (US-FW-016 CA-5).
    bool IsYourTurn() const
    {
        return name.empty();
    }

    bool operator==(const StatusBannerScreen &other) const
    {
        return name == other.name && text == other.text && title == other.title && footerText == other.footerText && countdown == other.countdown;
    }
};

// Le résultat d'une question de rapidité (US-FW-013 CA-7 à CA-9, CA-11) : le bandeau d'état `bannerText` (« Validé · +N pts », « Raté » ou « Question terminée », comme le bandeau de US-FW-012 CA-8),
// le libellé `answerLabel` (« Bonne réponse ») puis la réponse attendue `answer`, centrée en grand dans le reste de la bande. Ni chrono, ni bouton, ni titre, ni zone tactile.
struct SpeedResultScreen
{
    // Les trois bandes sous le bandeau du haut : le bandeau d'état (60 px) et le libellé (60 px), puis la réponse dans le reste (800 x 300 px), à partir de `AnswerTop` (y 180).
    // À la coupure, la réponse atténuée reste dans cette zone (US-FW-015 CA-2) : `GfxScreen` lit `AnswerTop` pour l'écran vivant comme pour l'écran atténué.
    static constexpr int BannerHeight = HeaderBand::Height;
    static constexpr int LabelHeight = HeaderBand::Height;
    static constexpr int AnswerTop = HeaderBand::Bottom + LabelHeight;

    // Le haut du libellé : juste au-dessus du bloc de lignes de la réponse, qui reste centré dans sa zone de `answerZoneHeight` px à partir de `AnswerTop` (maquettes speed-06 à 08 : le libellé
    // et la réponse forment un groupe). `answerBlockHeight` : la hauteur du bloc de lignes. Tant que le bloc tient dans la zone (280 px utiles), le libellé reste sous le bandeau d'état (y 130 au plus haut).
    static constexpr int LabelTop(int answerZoneHeight, int answerBlockHeight)
    {
        return AnswerTop + (answerZoneHeight - answerBlockHeight) / 2 - LabelHeight;
    }

    std::string bannerText;
    std::string answerLabel;
    std::string answer;
    SpeedVerdict verdict = SpeedVerdict::Over; // la couleur du bandeau : le texte ne se relit pas (`BannerStyle`)

    bool operator==(const SpeedResultScreen &other) const
    {
        return bannerText == other.bannerText && answerLabel == other.answerLabel && answer == other.answer && verdict == other.verdict;
    }
};

// Ce que `GfxScreen` repeint d'un `MarkedZonesScreen` (US-FW-011 CA-12, US-FW-016 CA-8, décision #252) : l'écran entier ou, quand la question est déjà affichée dessous, la seule marque du choix
// (cadre et étiquette « Ton choix »), avec ou sans l'en-tête.
enum class MarkedZonesRedraw
{
    WholeScreen,
    Mark,
    MarkAndHeader
};

// Les propositions d'une question sous un en-tête, la zone `highlightedZone` en évidence : l'appui local (US-FW-011 CA-10 : la zone touchée, aucun texte ajouté), l'accusé de réponse
// (CA-11, CA-12 : « Réponse enregistrée » dans l'en-tête, la zone déjà choisie toujours en évidence) et le résultat d'une question à choix multiples (US-FW-013 CA-2 à CA-5 : l'en-tête sur une ligne,
// la bonne réponse en évidence, la zone du joueur à son cadre et à son étiquette). Même mise en page que la question : aucun saut.
// `zoneTexts` : laissé vide par les producteurs, rempli par `RetainingScreen`. `headerText` vide : l'en-tête de la question, retenu par `RetainingScreen`.
// `highlightedZone` vide : la zone en évidence retenue (celle de l'appui local), sinon aucune. `highlightedIsChoice` : la zone en évidence est le CHOIX du joueur (vote : carte blanche, cadre et étiquette
// de sa couleur, rien d'estompé), non la bonne réponse (résultat : or) ; laissé par l'appui local, retenu par `RetainingScreen` avec la zone. `playerZone` : la zone du joueur d'un résultat, juste ou fausse,
// qui porte le cadre et l'étiquette (US-FW-013 CA-4). `playerColor` : la couleur du joueur (US-FW-009 CA-9), remplie par `RetainingScreen` depuis le bandeau du haut ; vide hors des dix comptes du hub.
// `countdown` : le chrono de la question, à droite de l'en-tête (US-FW-011 CA-7, CA-12) ; laissé vide par les producteurs, `RetainingScreen` y poursuit celui de l'écran d'avant, sauf sur un résultat (US-FW-013 CA-5).
// `textWithoutZones` : le texte plein écran que le résultat prend quand aucune proposition n'est retenue (CA-6) ; vide pour les écrans qui n'ont pas ce repli.
// `redraw` : ce qui change par rapport à l'écran affiché ; laissé par les producteurs, rempli par `RetainingScreen`, comme `ConnectionLostScreen::bannerOnly`.
struct MarkedZonesScreen
{
    ColoredText headerText = {};
    std::vector<std::string> zoneTexts = {};
    std::optional<size_t> highlightedZone = std::nullopt;
    std::optional<size_t> playerZone = std::nullopt;
    ColoredText textWithoutZones = {};
    bool highlightedIsChoice = false;
    std::optional<uint32_t> playerColor = std::nullopt;
    std::optional<Countdown> countdown = std::nullopt;
    MarkedZonesRedraw redraw = MarkedZonesRedraw::WholeScreen;

    // Un résultat : la zone en évidence est la bonne réponse, non le choix du joueur. L'appui et l'accusé, eux, sont encore la question.
    bool IsResult() const
    {
        return highlightedZone.has_value() && !highlightedIsChoice;
    }

    bool operator==(const MarkedZonesScreen &other) const
    {
        return headerText == other.headerText && zoneTexts == other.zoneTexts && highlightedZone == other.highlightedZone && playerZone == other.playerZone &&
               textWithoutZones == other.textWithoutZones && highlightedIsChoice == other.highlightedIsChoice && playerColor == other.playerColor && countdown == other.countdown && redraw == other.redraw;
    }
};

// D4 (`auth_success`, US-FW-019 CA-1, CA-8) et D3 (`game_resumed`, US-FW-010 CA-4, CA-5), décision #128 : la pile de « Hors jeu » sans cause ni sortie, l'anneau or avec le `symbol` (horloge ou triangle de lecture)
// dedans, le `title` en 48 px blanc, le `subtitle` en 38 px lavande, sous le bandeau du haut. Ni zones, ni tactile. Remplace le texte de deux lignes séparées par un retour à la ligne (`TextScreen`).
struct WaitingScreen
{
    std::string title;
    std::string subtitle;
    WaitingSymbol::Kind symbol;

    bool operator==(const WaitingScreen &other) const
    {
        return title == other.title && subtitle == other.subtitle && symbol == other.symbol;
    }
};

// D5 (`game_started`, US-FW-019 CA-3, CA-8, décision #137 D4) : sur le fond violet, sous le bandeau du haut, la pile de D4 sans l'anneau : le `quizName` en 48 px blanc (jusqu'à deux lignes, sans rognage),
// puis `questionCountLabel` (« N questions ») en 38 px lavande. Ni anneau, ni capsule, ni horloge, ni zones. Aucune géométrie neuve.
struct GameIntroScreen
{
    std::string quizName;
    std::string questionCountLabel;

    bool operator==(const GameIntroScreen &other) const
    {
        return quizName == other.quizName && questionCountLabel == other.questionCountLabel;
    }
};

// « Hors jeu » (CDC §8.2, US-FW-015 CA-8) : un anneau avec le symbole marche/arrêt, le titre, la cause et la seule sortie, sans zones.
struct OutOfGameScreen
{
    std::string title;
    std::string cause;
    std::string wayOut;

    bool operator==(const OutOfGameScreen &other) const
    {
        return title == other.title && cause == other.cause && wayOut == other.wayOut;
    }
};

// « Connexion refusée » (US-FW-015 CA-9, CA-10, CA-13) : un anneau avec un cadenas, le titre, la cause et qui prévenir, sans zones.
struct LoginRefusedScreen
{
    std::string title;
    std::string cause;
    std::string wayOut;

    bool operator==(const LoginRefusedScreen &other) const
    {
        return title == other.title && cause == other.cause && wayOut == other.wayOut;
    }
};

// L'écran d'appairage (US-FW-024 CA-8) : le `title` (« Appairage »), le nom que le buzzer annonce en Bluetooth et où l'appairer dans l'application, sous le bandeau de l'init. Ni zones, ni animation.
struct PairingScreen
{
    std::string title;
    std::string buzzerName;
    std::string instruction;

    bool operator==(const PairingScreen &other) const
    {
        return title == other.title && buzzerName == other.buzzerName && instruction == other.instruction;
    }
};

// D6, l'écran de configuration (US-FW-022 CA-1, CA-2, décisions #36, #65) : le `title` (« Configuration ») et la chaîne du QR `qrText`, telle que reçue, sous le bandeau de l'init. Ni consigne, ni zones, ni animation.
// `qrText` vide (`std::nullopt`) : la chaîne ne peut pas être dessinée en QR (CA-2), le titre seul, sans carte.
struct ConfigurationScreen
{
    std::string title;
    std::optional<std::string> qrText;

    bool operator==(const ConfigurationScreen &other) const
    {
        return title == other.title && qrText == other.qrText;
    }
};

// Une ligne du classement reçu : le rang du hub, le nom et le score cumulé. Le podium en fait une marche (US-FW-018 CA-3), le classement intermédiaire une ligne (US-FW-017 CA-3, CA-4).
struct RankingRow
{
    int rank;
    std::string name;
    int score;

    bool operator==(const RankingRow &other) const
    {
        return rank == other.rank && name == other.name && score == other.score;
    }
};

// Le podium de `game_completed` (US-FW-018 CA-2) : l'en-tête et les lignes du classement dans l'ordre du hub.
struct PodiumScreen
{
    std::string title;
    std::vector<RankingRow> rows;

    bool operator==(const PodiumScreen &other) const
    {
        return title == other.title && rows == other.rows;
    }
};

// Le classement intermédiaire de `intermediate_ranking` (US-FW-017 CA-2 à CA-4, décision #137 D1 à D3) : l'en-tête `title`, les `rows` (les trois premières lignes reçues, au plus) puis, si le buzzer est reconnu hors de ces trois lignes,
// sa propre ligne `buzzerRow` (même style, cercle neutre). Pas le podium : une liste de lignes, comme la maquette `rank-01`.
struct RankingScreen
{
    std::string title;
    std::vector<RankingRow> rows;
    std::optional<RankingRow> buzzerRow = std::nullopt;

    bool operator==(const RankingScreen &other) const
    {
        return title == other.title && rows == other.rows && buzzerRow == other.buzzerRow;
    }
};

// Ce que l'écran de coupure atténue : le dernier écran affiché, sans son texte d'en-tête (le bandeau rouge en prend la place).
// Un texte plein écran, des propositions dont l'une peut être en évidence, les lignes d'un podium (sans son en-tête), le titre d'un écran de rapidité, la réponse attendue d'un résultat de rapidité, la pile de D3 et D4, le nom et le nombre de questions de D5 ou les lignes du classement intermédiaire ; tout vide : rien à atténuer.
struct DimmedScreen
{
    // La zone du titre d'un écran de rapidité (US-FW-015 CA-2, décision #115) : 800 x 280 px sous le bandeau rouge, la même que sur l'écran vivant (pas de saut, mêmes lignes).
    // `GfxScreen` la dessine, à l'ordonnée du bas du bandeau.
    static constexpr int TitleZoneHeight = SpeedOpeningScreen::TitleZoneHeight;

    std::string text = "";
    std::vector<std::string> zoneTexts = {};
    std::optional<size_t> highlightedZone = std::nullopt;
    std::vector<RankingRow> podium = {};
    std::string title = ""; // l'écran d'ouverture, « À toi ! » ou « X a buzzé » : le titre retenu seul, sans bandeau ni pied
    bool timeUp = false; // « Trop tard » : l'anneau vide au-dessus de `text`, le libellé (US-FW-015 CA-2, décision #128 Q3), à leur place de l'écran vivant
    std::string answer = ""; // le résultat d'une question de rapidité : la réponse attendue seule, sans bandeau d'état ni « Bonne réponse » (US-FW-015 CA-2, décision #118 Q2)
    std::optional<WaitingScreen> waiting = std::nullopt; // D3 et D4 : l'anneau or, son symbole, le titre et le sous-titre, à leur place de l'écran vivant (US-FW-015 CA-2, décision #135)
    std::optional<GameIntroScreen> gameIntro = std::nullopt; // D5 : le nom du quiz et « N questions », à leur place de l'écran vivant (US-FW-015 CA-2, US-FW-019 CA-5)
    std::optional<RankingScreen> ranking = std::nullopt; // le classement intermédiaire : ses lignes et celle du buzzer, à leur place de l'écran vivant, sans son en-tête (US-FW-015 CA-2, US-FW-017 CA-10)

    bool operator==(const DimmedScreen &other) const
    {
        return text == other.text && zoneTexts == other.zoneTexts && highlightedZone == other.highlightedZone && podium == other.podium && title == other.title && timeUp == other.timeUp && answer == other.answer && waiting == other.waiting && gameIntro == other.gameIntro && ranking == other.ranking;
    }
};

// La coupure de la connexion établie (US-FW-015 CA-1, CA-2) : le bandeau rouge « Connexion perdue · Tentative N/3 » sous le bandeau du haut,
// le dernier écran atténué dessous. `dimmed` et `bannerOnly` : laissés par les producteurs, remplis par `RetainingScreen` ;
// `bannerOnly` : la coupure était déjà à l'écran, seul le bandeau est repeint.
struct ConnectionLostScreen
{
    // Le bandeau rouge (US-FW-015 CA-11) : la bande de 60 px sous le bandeau du haut, à la place de l'en-tête. Le dernier écran est atténué dessous, à partir de `DimmedTop` (y 120) :
    // la zone du titre d'un écran de rapidité y commence, comme sur l'écran vivant (US-FW-015 CA-2, US-FW-012 CA-5). `GfxScreen` les dessine.
    static constexpr int BannerHeight = HeaderBand::Height;
    static constexpr int DimmedTop = HeaderBand::Bottom;

    std::string title;
    std::string attemptLabel;
    int attempt;      // les points pleins
    int attemptCount; // tous les points
    DimmedScreen dimmed = {};
    bool bannerOnly = false;

    bool operator==(const ConnectionLostScreen &other) const
    {
        return title == other.title && attemptLabel == other.attemptLabel && attempt == other.attempt && attemptCount == other.attemptCount &&
               dimmed == other.dimmed && bannerOnly == other.bannerOnly;
    }
};

using ScreenModel = std::variant<ScreenUnchanged, TextScreen, QuestionTitleScreen, ZonesScreen, MarkedZonesScreen, OutOfGameScreen, LoginRefusedScreen, ConnectionLostScreen, PodiumScreen, SpeedOpeningScreen, StatusBannerScreen, BuzzSentScreen, SpeedResultScreen, TimeUpScreen, WaitingScreen, GameIntroScreen, RankingScreen, ConfigurationScreen, PairingScreen>;

#endif
