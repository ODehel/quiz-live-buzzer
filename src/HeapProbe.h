#ifndef HEAP_PROBE_H
#define HEAP_PROBE_H

// Mesure du tas interne (dette « NimBLE : moins de tas interne libre qu'avant sur l'Advance ») : une ligne sur le port série, sans secret, qui ne change aucun comportement.
// Format : `HEAP: <étape> free=<octets libres> lowest=<creux depuis le démarrage> stack=<octets de pile restants de la tâche appelante>`.
// `lowest` cumule depuis le démarrage : le creux d'une étape se lit en comparant les lignes qui se suivent.
// Jamais `heap_caps_get_largest_free_block` : il parcourt le tas interruptions coupées et a déclenché le chien de garde.
void LogHeap(const char *stage);

#endif
