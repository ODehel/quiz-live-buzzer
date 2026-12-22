#ifndef TOUCH_INTERRUPT_LINE_H
#define TOUCH_INTERRUPT_LINE_H

// La ligne INT du tactile, telle que la séquence de réveil de la carte la commande (`BoardWakeUp`, décision #249). Aucune méthode ne la pilote haute :
// le GT911 la commande aussi, les deux sorties se combattraient.
class TouchInterruptLine
{
public:
    virtual ~TouchInterruptLine() = default;

    virtual void HoldLow() = 0;

    // Cesse de piloter la ligne : elle redevient une entrée.
    virtual void Release() = 0;
};

#endif
