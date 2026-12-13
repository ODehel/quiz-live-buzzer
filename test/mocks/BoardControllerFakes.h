#ifndef BOARD_CONTROLLER_FAKES_H
#define BOARD_CONTROLLER_FAKES_H

#include <cstdint>
#include <vector>
#include "BoardController.h"

// Contrôleur de carte factice (US-FW-021 CA-13) : garde les commandes reçues, dans l'ordre, et répond comme le test le pose
// (`answers`, vrai par défaut ; faux pour un contrôleur muet, NACK).
class FakeBoardController : public BoardController
{
public:
    std::vector<uint8_t> commands;
    bool answers = true;

    bool Send(uint8_t command) override
    {
        commands.push_back(command);
        return answers;
    }
};

#endif
