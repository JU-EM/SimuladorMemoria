#pragma once
#include <string>
#include <vector>
#include "Bloque.h"

// Políticas de asignación de memoria
enum class Politica { PrimerAjuste, MejorAjuste, PeorAjuste };

inline std::string nombrePolitica(Politica p) {
    switch (p) {
    case Politica::PrimerAjuste: return "Primer Ajuste";
    case Politica::MejorAjuste:  return "Mejor Ajuste";
    case Politica::PeorAjuste:   return "Peor Ajuste";
    }
    return "?";
}

// Devuelve i* (índice del bloque elegido) o -1 si C_j = ∅
inline int elegirHueco(const std::vector<Bloque>& mem, int m, Politica pol) {
    int elegido = -1;

    for (int i = 0; i < (int)mem.size(); ++i) {
        const Bloque& b = mem[i];

        // ¿i ∈ C_j?  (libre y h_i >= m_j)
        if (!b.estaLibre() || b.tamanio < m) continue;

        switch (pol) {
        case Politica::PrimerAjuste:
            return i;                                   // min{ i ∈ C_j }

        case Politica::MejorAjuste:                     // argmin (h_i - m_j)
            if (elegido == -1 || b.tamanio - m < mem[elegido].tamanio - m)
                elegido = i;
            break;

        case Politica::PeorAjuste:                      // argmax h_i
            if (elegido == -1 || b.tamanio > mem[elegido].tamanio)
                elegido = i;
            break;
        }
    }
    return elegido;
}
