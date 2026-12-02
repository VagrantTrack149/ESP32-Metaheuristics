#pragma once

#include "Optimizerbase.h"
#include <vector>

namespace bio {

class HarrisHawksOptimization : public Optimizer {
public:
    HarrisHawksOptimization(const Bounds& bounds, ObjectiveFunction fn, int tamPoblacion);

    void iniciar() override;
    void paso(int iteracionActual, int GenTotales) override;

    const std::vector<Agente>& halcones() const { return _halcones; }
    const Agente& presas() const { return _presas; }

private:
    std::vector<Agente> _halcones;
    Agente _presas;

    void actualizarPresa();
    void clipearPosicion(std::vector<double>& pos) const;
    std::vector<double> calcularPromedioPoblacion() const;

    std::vector<double> explorar(const Agente& halconActual,
                                 const std::vector<double>& promedioPos);

    std::vector<double> explotar(const Agente& halconActual,
                                 double energiaEscape,
                                 double probEscape);

    std::vector<double> vueloLevy(int dimension) const;
};

}