#ifndef I2C_DEVICE_H
#define I2C_DEVICE_H

// Une puce du bus I²C de la carte, vue par l'attente du démarrage (`BoardWakeUp`, décision #249) : répond-elle à son adresse ?
class I2cDevice
{
public:
    virtual ~I2cDevice() = default;

    // Interroge la puce une fois et rend vrai si elle acquitte son adresse.
    virtual bool Answers() = 0;
};

#endif
