#ifndef ARMED_MODE_READER_H
#define ARMED_MODE_READER_H

// Ce que le rendu lit de l'état d'armement du buzzer : armé ou non (US-FW-011 CA-6, CA-9, US-FW-012 CA-13) et « invalidé pour cette question »
// (US-FW-012 CA-17, décision #112). L'invalidation n'est pas un mode : un invalidé est Inerte.
class ArmedModeReader
{
public:
    virtual ~ArmedModeReader() = default;
    virtual bool IsArmed() const = 0;
    virtual bool IsInvalidated() const = 0;
};

#endif
