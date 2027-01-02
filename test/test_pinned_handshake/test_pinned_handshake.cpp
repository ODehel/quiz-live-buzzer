#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include "PinnedHandshake.h"

// La vérification du certificat du hub (US-FW-025 CA-7, CA-8). La comparaison elle-même est faite par le framework, derrière `TlsPeer` : elle n'est pas prouvée ici.
class MockTlsPeer : public TlsPeer
{
public:
    MOCK_METHOD(bool, Open, (const char *, uint16_t, int32_t), (override));
    MOCK_METHOD(bool, Presents, (const std::string &), (override));
    MOCK_METHOD(void, Close, (), (override));
};

class PinnedHandshakeTest : public ::testing::Test
{
protected:
    const std::string hubFingerprint = "0123456789abcdef";
    ::testing::StrictMock<MockTlsPeer> peer; // tout appel non attendu est un échec
    ::testing::InSequence inThisOrder;

    PinnedHandshake::Outcome Connect()
    {
        return PinnedHandshake::Connect(peer, "192.0.2.7", 3001, 4200, hubFingerprint);
    }
};

TEST_F(PinnedHandshakeTest, AcceptsTheHubWhoseCertificateHasThePairedFingerprint)
{
    EXPECT_CALL(peer, Open(::testing::StrEq("192.0.2.7"), 3001, 4200)).WillOnce(::testing::Return(true));
    EXPECT_CALL(peer, Presents(hubFingerprint)).WillOnce(::testing::Return(true));

    EXPECT_EQ(Connect(), PinnedHandshake::Outcome::Accepted);
}

TEST_F(PinnedHandshakeTest, ClosesTheConnectionWhenTheCertificateHasAnotherFingerprint)
{
    EXPECT_CALL(peer, Open).WillOnce(::testing::Return(true));
    EXPECT_CALL(peer, Presents).WillOnce(::testing::Return(false));
    EXPECT_CALL(peer, Close);

    EXPECT_EQ(Connect(), PinnedHandshake::Outcome::Refused);
}

TEST_F(PinnedHandshakeTest, NeverReadsACertificateWhenTheHubIsUnreachable)
{
    EXPECT_CALL(peer, Open).WillOnce(::testing::Return(false));

    EXPECT_EQ(Connect(), PinnedHandshake::Outcome::Unreachable);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
