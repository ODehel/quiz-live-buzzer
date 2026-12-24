#ifndef PHOTO_REQUESTS_H
#define PHOTO_REQUESTS_H

#include <string>

// Ce que le rendu demande au chargeur de la photo d'une question (US-FW-020 CA-3, CA-8), tel que `LcdRenderer` l'appelle : `Request` quand il vient d'afficher l'attente « Question N »
// d'une photo, `Cancel` dès qu'un autre écran la remplace (la photo ne doit jamais être dessinée sur un écran qui n'est plus celui de son attente).
class PhotoRequests
{
public:
    virtual ~PhotoRequests() = default;

    virtual void Request(const std::string &url) = 0;
    virtual void Cancel() = 0;
};

#endif
