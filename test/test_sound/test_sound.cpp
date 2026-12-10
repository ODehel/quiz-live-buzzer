#include <gtest/gtest.h>

#include <string>
#include <vector>
#include "../mocks/SoundMocks.h"
#include "SoundQueue.h"

namespace
{
using Sounds = std::vector<std::string>;
}

// US-FW-021 CA-3 : un son qui arrive sur une file vide se joue aussitôt.
TEST(SoundQueueTest, ASoundArrivingOnAnIdlePlayerIsPlayedAtOnce)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};

    queue.Enqueue("BUZZ_PRESSED");

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-3 : un son qui arrive pendant un autre attend sa fin, sans l'interrompre.
TEST(SoundQueueTest, ASoundArrivingDuringAnotherWaitsForItsEnd)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");

    queue.Enqueue("CORRECT_ANSWER");
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
    EXPECT_EQ(player.stops, 0);

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "CORRECT_ANSWER"}));
}

// US-FW-021 CA-3 : les sons en attente se jouent dans l'ordre d'arrivée.
TEST(SoundQueueTest, WaitingSoundsArePlayedInOrderOfArrival)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("TIMER_END");
    queue.Enqueue("GAME_END");

    player.Finish();
    queue.Advance();
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "TIMER_END", "GAME_END"}));
}

// US-FW-021 CA-3 : deux messages identiques de suite sont deux sons.
TEST(SoundQueueTest, TwoIdenticalSoundsInARowArePlayedTwice)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("BUZZ_LOCKED");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_LOCKED", "BUZZ_LOCKED"}));
}

// Rien n'attend : le tour de boucle ne lance rien.
TEST(SoundQueueTest, AdvancingAnEmptyQueuePlaysNothing)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};

    queue.Advance();

    EXPECT_TRUE(player.attempts.empty());
}

// US-FW-021 CA-3, la borne côté permis : un son en cours et quatre en attente se jouent tous.
TEST(SoundQueueTest, FourWaitingSoundsAreAllKept)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("BUZZ_INVALIDATED");
    queue.Enqueue("CORRECT_ANSWER");
    queue.Enqueue("WRONG_ANSWER");

    for (int i = 0; i < 4; i++)
    {
        player.Finish();
        queue.Advance();
    }

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "BUZZ_LOCKED", "BUZZ_INVALIDATED", "CORRECT_ANSWER", "WRONG_ANSWER"}));
}

// US-FW-021 CA-3, la borne côté refusé : si quatre attendent déjà, le plus ancien en attente est jeté, jamais le son en cours.
TEST(SoundQueueTest, AFifthWaitingSoundDropsTheOldestWaitingOneAndNeverTheCurrentOne)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("BUZZ_INVALIDATED");
    queue.Enqueue("CORRECT_ANSWER");
    queue.Enqueue("WRONG_ANSWER");
    queue.Enqueue("TIMER_END");

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
    EXPECT_EQ(player.stops, 0);

    for (int i = 0; i < 5; i++)
    {
        player.Finish();
        queue.Advance();
    }

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "BUZZ_INVALIDATED", "CORRECT_ANSWER", "WRONG_ANSWER", "TIMER_END"}));
}

// US-FW-021 CA-4 : l'ambiance en cours est coupée aussitôt par tout autre son, qui se joue à sa place.
class AmbienceTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(AmbienceTest, InProgressIsCutAtOnceByAnotherSound)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue(GetParam());

    queue.Enqueue("BUZZ_LOCKED");

    EXPECT_EQ(player.stops, 1);
    EXPECT_EQ(player.attempts, (Sounds{GetParam(), "BUZZ_LOCKED"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-4 : sans reprise de l'ambiance une fois le nouveau son fini.
TEST_P(AmbienceTest, IsNotResumedAfterTheSoundThatCutIt)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue(GetParam());
    queue.Enqueue("BUZZ_LOCKED");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{GetParam(), "BUZZ_LOCKED"}));
}

// US-FW-021 CA-4 : l'ambiance en cours est coupée aussitôt par le son d'une question, qui se joue à sa place.
TEST_P(AmbienceTest, InProgressIsCutAtOnceByTheSoundOfAQuestion)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue(GetParam());

    queue.EnqueueUrl("http://hub/media/q1.wav");

    EXPECT_EQ(player.stops, 1);
    EXPECT_EQ(player.urlAttempts, (Sounds{"http://hub/media/q1.wav"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-4 : arrivée pendant un autre son, l'ambiance rejoint la file sans le couper ; arrivée à son tour en tête de file alors qu'un autre son attend derrière elle, elle est sautée, jamais jouée ; la file passe au son suivant.
TEST_P(AmbienceTest, AtTheHeadOfTheQueueWithASoundBehindItIsSkippedForThatSound)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.Enqueue(GetParam());
    queue.Enqueue("BUZZ_LOCKED");

    EXPECT_EQ(player.stops, 0);
    EXPECT_EQ(player.attempts, (Sounds{"GAME_START"}));

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", "BUZZ_LOCKED"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-4 : arrivée à son tour sans son derrière elle, l'ambiance se joue (de l'autre côté de la règle du saut).
TEST_P(AmbienceTest, AtTheHeadOfTheQueueWithNothingBehindItIsPlayed)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.Enqueue(GetParam());

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", GetParam()}));
    EXPECT_TRUE(player.IsPlaying());
}

INSTANTIATE_TEST_SUITE_P(WaitingAndSuspense, AmbienceTest, ::testing::Values(std::string{"WAITING"}, std::string{"SUSPENSE"}));

// US-FW-021 CA-4 : un son qui n'est pas l'ambiance n'est jamais coupé par un autre.
TEST(SoundQueueTest, ASoundOtherThanTheAmbienceIsNeverCut)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");

    queue.Enqueue("BUZZ_LOCKED");

    EXPECT_EQ(player.stops, 0);
    EXPECT_EQ(player.attempts, (Sounds{"GAME_START"}));
}

// US-FW-021 CA-4 : deux ambiances de suite : la seconde est un autre son qui attend derrière la première, la première est sautée et la seconde, seule en tête, se joue.
TEST(SoundQueueTest, OfTwoAmbiencesInARowTheFirstIsSkippedAndTheSecondPlayed)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.Enqueue("WAITING");
    queue.Enqueue("SUSPENSE");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", "SUSPENSE"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-8 : un son qui ne démarre pas est abandonné, la file passe au suivant dans le même tour, sans relance.
TEST(SoundQueueTest, ASoundThatFailsToStartIsSkippedForTheNextOne)
{
    FakeSoundPlayer player;
    player.failing = {"BUZZ_LOCKED"};
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("CORRECT_ANSWER");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "BUZZ_LOCKED", "CORRECT_ANSWER"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-4 et CA-8 : l'ambiance est sautée dès qu'un son attend derrière elle à son tour, même si ce son ne démarre pas ensuite : rien n'est joué, sans relance de l'ambiance.
TEST(SoundQueueTest, AnAmbienceSkippedForASoundThatFailsToStartIsNotPlayedEither)
{
    FakeSoundPlayer player;
    player.failing = {"BUZZ_LOCKED"};
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.Enqueue("WAITING");
    queue.Enqueue("BUZZ_LOCKED");

    player.Finish();
    queue.Advance();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", "BUZZ_LOCKED"}));
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-4 et CA-8 : un son qui ne démarre pas laisse l'ambiance seule en tête dans le même tour : elle se joue.
TEST(SoundQueueTest, AnAmbienceLeftAloneByASoundThatFailsToStartIsPlayed)
{
    FakeSoundPlayer player;
    player.failing = {"BUZZ_LOCKED"};
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("WAITING");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", "BUZZ_LOCKED", "WAITING"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-8 : un son qui échoue sur un lecteur libre ne laisse rien derrière lui, et le son suivant se joue normalement.
TEST(SoundQueueTest, AFailedSoundIsNotRetriedAndLeavesTheQueueUsable)
{
    FakeSoundPlayer player;
    player.failing = {"WRONG_ANSWER"};
    SoundQueue queue{player};

    queue.Enqueue("WRONG_ANSWER");
    queue.Advance();
    queue.Enqueue("GAME_END");

    EXPECT_EQ(player.attempts, (Sounds{"WRONG_ANSWER", "GAME_END"}));
}

// US-FW-021 CA-8 : tous les sons en attente échouent, la file se vide sans rien jouer ni boucler.
TEST(SoundQueueTest, EveryWaitingSoundFailingEmptiesTheQueue)
{
    FakeSoundPlayer player;
    player.failing = {"BUZZ_LOCKED", "TIMER_END"};
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("TIMER_END");

    player.Finish();
    queue.Advance();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "BUZZ_LOCKED", "TIMER_END"}));
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-5 : devenu Éliminé, le buzzer coupe le son en cours aussitôt.
TEST(SoundQueueTest, BeingEliminatedCutsTheCurrentSound)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");

    queue.OnEliminated();

    EXPECT_EQ(player.stops, 1);
    EXPECT_FALSE(player.IsPlaying());
}

// US-FW-021 CA-5 : la file est vidée, aucun son en attente ne se joue ensuite.
TEST(SoundQueueTest, BeingEliminatedEmptiesTheQueue)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("TIMER_END");

    queue.OnEliminated();
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-5 : plus aucun message de lecture n'est joué une fois Éliminé.
TEST(SoundQueueTest, AnEliminatedBuzzerPlaysNoMoreSound)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.OnEliminated();

    queue.Enqueue("GAME_END");
    queue.Advance();

    EXPECT_TRUE(player.attempts.empty());
}

// US-FW-021 CA-6 : la perte de liaison vide la file (un son d'événement passé est périmé).
TEST(SoundQueueTest, ALostLinkEmptiesTheQueue)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.Enqueue("TIMER_END");

    queue.OnLinkLost();
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-6 : le son préchargé en cours se termine, sans coupure.
TEST(SoundQueueTest, ALostLinkLetsThePreloadedCurrentSoundFinish)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");

    queue.OnLinkLost();

    EXPECT_EQ(player.stops, 0);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-6 : les sons reçus après la reconnexion sont joués normalement.
TEST(SoundQueueTest, SoundsReceivedAfterALostLinkArePlayedNormally)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("BUZZ_PRESSED");
    queue.Enqueue("BUZZ_LOCKED");
    queue.OnLinkLost();
    player.Finish();

    queue.Enqueue("GAME_START");
    queue.Enqueue("GAME_END");
    queue.Advance();
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"BUZZ_PRESSED", "GAME_START", "GAME_END"}));
}

// US-FW-021 CA-7 : le son d'une question est lu à son `url`, comme un jingle ; sur un lecteur libre, il démarre aussitôt.
TEST(QuestionSoundQueueTest, AnUrlArrivingOnAnIdlePlayerIsPlayedAtOnceFromTheUrl)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};

    queue.EnqueueUrl("http://hub/media/q1.wav");

    EXPECT_EQ(player.urlAttempts, (Sounds{"http://hub/media/q1.wav"}));
}

// US-FW-021 CA-3 et CA-7 : le son d'une question suit la même file que les sons système : il attend la fin du son en cours, puis il est lu à son `url`,
// et le son système arrivé après lui attend son tour.
TEST(QuestionSoundQueueTest, AnUrlTakesItsTurnInTheQueueAndIsPlayedFromTheUrl)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");

    queue.EnqueueUrl("http://hub/media/q1.wav");
    queue.Enqueue("TIMER_END");

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START"}));

    player.Finish();
    queue.Advance();
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", "http://hub/media/q1.wav", "TIMER_END"}));
    EXPECT_EQ(player.urlAttempts, (Sounds{"http://hub/media/q1.wav"}));
}

// US-FW-021 CA-4 : seule l'ambiance système (`WAITING`, `SUSPENSE`) est coupée ; un son de question ne l'est jamais, même si son `url` porte ce texte.
TEST(QuestionSoundQueueTest, AnUrlIsNeverTakenForTheAmbience)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.EnqueueUrl("WAITING");

    queue.Enqueue("BUZZ_LOCKED");

    EXPECT_EQ(player.stops, 0);
    EXPECT_EQ(player.attempts, (Sounds{"WAITING"}));
}

// US-FW-021 CA-4 : le son d'une question n'est jamais sauté comme une ambiance, même si son `url` porte ce texte et qu'un son attend derrière lui.
TEST(QuestionSoundQueueTest, AnUrlWithASoundBehindItIsNeverSkippedAsAnAmbience)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.EnqueueUrl("WAITING");
    queue.Enqueue("BUZZ_LOCKED");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.urlAttempts, (Sounds{"WAITING"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-8 : le son d'une question qui ne démarre pas (flux injoignable, format non décodable) est abandonné, sans relance : la file passe au suivant.
TEST(QuestionSoundQueueTest, AnUrlThatFailsToStartIsSkippedForTheNextSound)
{
    FakeSoundPlayer player;
    player.failing = {"http://hub/media/missing.wav"};
    SoundQueue queue{player};
    queue.Enqueue("GAME_START");
    queue.EnqueueUrl("http://hub/media/missing.wav");
    queue.Enqueue("TIMER_END");

    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (Sounds{"GAME_START", "http://hub/media/missing.wav", "TIMER_END"}));
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-5 : une fois Éliminé, le son d'une question n'est pas joué non plus.
TEST(QuestionSoundQueueTest, AnEliminatedBuzzerPlaysNoSoundOfAQuestion)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.OnEliminated();

    queue.EnqueueUrl("http://hub/media/q1.wav");
    queue.Advance();

    EXPECT_TRUE(player.attempts.empty());
}

// US-FW-021 CA-6 : la perte de liaison coupe le son d'une question en cours, lu en flux (le son préchargé, lui, se termine : `ALostLinkLetsThePreloadedCurrentSoundFinish`).
TEST(QuestionSoundQueueTest, ALostLinkCutsTheSoundOfAQuestionInProgress)
{
    FakeSoundPlayer player;
    SoundQueue queue{player};
    queue.EnqueueUrl("http://hub/media/q1.wav");

    queue.OnLinkLost();

    EXPECT_EQ(player.stops, 1);
    EXPECT_FALSE(player.IsPlaying());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
