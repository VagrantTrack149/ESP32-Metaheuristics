#include "HarrisHawksOptimization.h"
#include "Rng.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace bio {

namespace {
constexpr double kPi = 3.14159265358979323846;
} // namespace

HarrisHawksOptimization::HarrisHawksOptimization(const Bounds& bounds,
                                                 ObjectiveFunction fn,
                                                 int tamPoblacion)
    : Optimizer(bounds, fn, tamPoblacion) {}

void HarrisHawksOptimization::iniciar() {
    _halcones.clear();
    _halcones.reserve(_tamPoblacion);

    for (int i = 0; i < _tamPoblacion; ++i) {
        Agente a = agenteAleatorio();
        clipearPosicion(a.posicion);
        evaluar(a);
        _halcones.push_back(a);
        actualizarMejor(a);
    }

    actualizarPresa();
}

void HarrisHawksOptimization::paso(int iteracionActual, int GenTotales) {
    if (_halcones.empty() || GenTotales <= 0) {
        return;
    }

    double progreso = static_cast<double>(iteracionActual) / static_cast<double>(GenTotales);
    progreso = std::clamp(progreso, 0.0, 1.0);

    std::vector<double> promedioPos = calcularPromedioPoblacion();

    for (auto& halcon : _halcones) {
        double energiaInicial = RNG::uniform(-1.0f, 1.0f);
        double energiaEscape = 2.0 * energiaInicial * (1.0 - progreso);
        double probEscape = RNG::uniform(0.0f, 1.0f);

        std::vector<double> nuevaPos;
        if (std::abs(energiaEscape) >= 1.0) {
            nuevaPos = explorar(halcon, promedioPos);
        } else {
            nuevaPos = explotar(halcon, energiaEscape, probEscape);
        }

        clipearPosicion(nuevaPos);

        Agente candidato = halcon;
        candidato.posicion = std::move(nuevaPos);
        evaluar(candidato);

        if (candidato.fitness < halcon.fitness) {
            halcon = candidato;
        }
        actualizarMejor(candidato);
    }

    actualizarPresa();
}

void HarrisHawksOptimization::actualizarPresa() {
    if (_halcones.empty()) {
        return;
    }

    const Agente* mejorHalcon = &_halcones[0];
    for (const auto& h : _halcones) {
        if (h.fitness < mejorHalcon->fitness) {
            mejorHalcon = &h;
        }
    }

    if (_presas.posicion.empty()) {
        _presas = *mejorHalcon;
    } else if (mejorHalcon->fitness < _presas.fitness) {
        _presas = *mejorHalcon;
    }

    evaluar(_presas);
    actualizarMejor(_presas);
}

void HarrisHawksOptimization::clipearPosicion(std::vector<double>& pos) const {
    for (size_t j = 0; j < pos.size(); ++j) {
        if (j < _bounds.min.size() && j < _bounds.max.size()) {
            pos[j] = std::clamp(pos[j], _bounds.min[j], _bounds.max[j]);
        }
    }
}

std::vector<double> HarrisHawksOptimization::calcularPromedioPoblacion() const {
    size_t dim = _halcones.front().posicion.size();
    std::vector<double> prom(dim, 0.0);

    for (const auto& h : _halcones) {
        for (size_t j = 0; j < dim; ++j) {
            prom[j] += h.posicion[j];
        }
    }

    double n = static_cast<double>(_halcones.size());
    for (size_t j = 0; j < dim; ++j) {
        prom[j] /= n;
    }
    return prom;
}

std::vector<double> HarrisHawksOptimization::explorar(
    const Agente& halconActual,
    const std::vector<double>& promedioPos) {
    size_t dim = halconActual.posicion.size();
    std::vector<double> nuevaPos(dim, 0.0);

    double q = RNG::uniform(0.0f, 1.0f);
    double r1 = RNG::uniform(0.0f, 1.0f);
    double r2 = RNG::uniform(0.0f, 1.0f);
    double r3 = RNG::uniform(0.0f, 1.0f);
    double r4 = RNG::uniform(0.0f, 1.0f);

    int idxAleatorio = static_cast<int>(RNG::uniform(0.0f, static_cast<float>(_halcones.size())));
    if (idxAleatorio >= static_cast<int>(_halcones.size())) {
        idxAleatorio = static_cast<int>(_halcones.size()) - 1;
    }
    const auto& posAleatoria = _halcones[idxAleatorio].posicion;

    for (size_t j = 0; j < dim; ++j) {
        double lb = (j < _bounds.min.size()) ? _bounds.min[j] : 0.0;
        double ub = (j < _bounds.max.size()) ? _bounds.max[j] : 1.0;

        if (q >= 0.5) {
            nuevaPos[j] = posAleatoria[j] - r1 * std::abs(posAleatoria[j] - 2.0 * r2 * halconActual.posicion[j]);
        } else {
            nuevaPos[j] = (_presas.posicion[j] - promedioPos[j]) - r3 * (lb + r4 * (ub - lb));
        }
    }

    return nuevaPos;
}

std::vector<double> HarrisHawksOptimization::explotar(
    const Agente& halconActual,
    double energiaEscape,
    double probEscape) {
    size_t dim = halconActual.posicion.size();
    std::vector<double> nuevaPos = halconActual.posicion;

    double jSalto = 2.0 * (1.0 - RNG::uniform(0.0f, 1.0f));
    double absE = std::abs(energiaEscape);

    if (probEscape >= 0.5 && absE >= 0.5) {
        for (size_t j = 0; j < dim; ++j) {
            double deltaX = _presas.posicion[j] - halconActual.posicion[j];
            nuevaPos[j] = deltaX - energiaEscape * std::abs(jSalto * _presas.posicion[j] - halconActual.posicion[j]);
        }
        return nuevaPos;
    }

    if (probEscape >= 0.5 && absE < 0.5) {
        for (size_t j = 0; j < dim; ++j) {
            double deltaX = _presas.posicion[j] - halconActual.posicion[j];
            nuevaPos[j] = _presas.posicion[j] - energiaEscape * std::abs(deltaX);
        }
        return nuevaPos;
    }

    std::vector<double> y(dim, 0.0);
    for (size_t j = 0; j < dim; ++j) {
        y[j] = _presas.posicion[j] - energiaEscape * std::abs(jSalto * _presas.posicion[j] - halconActual.posicion[j]);
    }
    clipearPosicion(y);

    Agente agenteY = halconActual;
    agenteY.posicion = y;
    evaluar(agenteY);

    if (agenteY.fitness < halconActual.fitness) {
        return y;
    }

    std::vector<double> lf = vueloLevy(static_cast<int>(dim));
    std::vector<double> z(dim, 0.0);

    for (size_t j = 0; j < dim; ++j) {
        double s = RNG::uniform(-1.0f, 1.0f);
        if (std::abs(s) < 1e-6) {
            s = (s >= 0.0) ? 1e-6 : -1e-6;
        }
        double base = (absE >= 0.5) ? y[j] : (_presas.posicion[j] - energiaEscape * std::abs(jSalto * _presas.posicion[j] - calcularPromedioPoblacion()[j]));
        z[j] = base + s * lf[j];
    }
    clipearPosicion(z);

    Agente agenteZ = halconActual;
    agenteZ.posicion = z;
    evaluar(agenteZ);

    if (agenteZ.fitness < halconActual.fitness) {
        return z;
    }

    return halconActual.posicion;
}

std::vector<double> HarrisHawksOptimization::vueloLevy(int dimension) const {
    constexpr double beta = 1.5;
    double num = std::tgamma(1.0 + beta) * std::sin(kPi * beta / 2.0);
    double den = std::tgamma((1.0 + beta) / 2.0) * beta * std::pow(2.0, (beta - 1.0) / 2.0);
    double sigma = std::pow(num / den, 1.0 / beta);

    std::vector<double> pasoLevy(dimension, 0.0);
    for (int j = 0; j < dimension; ++j) {
        double u = RNG::uniform(-1.0f, 1.0f) * sigma;
        double v = RNG::uniform(-1.0f, 1.0f);
        if (std::abs(v) < 1e-6) {
            v = (v >= 0.0) ? 1e-6 : -1e-6;
        }
        pasoLevy[j] = 0.01 * (u / std::pow(std::abs(v), 1.0 / beta));
    }
    return pasoLevy;
}

}