#include <iostream>
#include <iomanip>
#include <stdexcept>

// ---------------- TemperatureSensor ----------------
class TemperatureSensor {
private:
    double tempC_;   // temperatura real do ambiente
    double offset_;  // desvio de calibração

public:
    // Construtor principal
    TemperatureSensor(double startC, double offset = 0.0) 
        : tempC_(startC), offset_(offset) {
        if (offset < -2.0 || offset > 2.0) {
            throw std::invalid_argument("Offset deve estar entre -2.0 e +2.0");
        }
    }

    // Construtor sem argumentos
    TemperatureSensor() : tempC_(25.0), offset_(0.0) {}

    double readC() const {
        return tempC_ + offset_;
    }

    void setOffset(double off) {
        if (off < -2.0 || off > 2.0) {
            throw std::invalid_argument("Offset deve estar entre -2.0 e +2.0");
        }
        offset_ = off;
    }

    double offset() const {
        return offset_;
    }

    void drift(double delta) {
        tempC_ += delta;
    }

    void clamp(double minC, double maxC) {
        if (tempC_ < minC) tempC_ = minC;
        if (tempC_ > maxC) tempC_ = maxC;
    }
};

// ---------------- Fan ----------------
class Fan {
private:
    bool on_;
    double coolingRateCps_;

public:
    // Construtor principal
    Fan(double coolingRateCps) : on_(false), coolingRateCps_(coolingRateCps) {
        if (coolingRateCps <= 0.0) {
            throw std::invalid_argument("coolingRateCps deve ser > 0.0");
        }
    }

    // Construtor sem argumentos
    Fan() : on_(false), coolingRateCps_(0.3) {}

    void turnOn() { on_ = true; }
    void turnOff() { on_ = false; }
    bool isOn() const { return on_; }

    double coolingEffect() const {
        return on_ ? -coolingRateCps_ : 0.0;
    }
};

// ---------------- OnOffController ----------------
class OnOffController {
private:
    double minC_;
    double maxC_;

public:
    // Construtor principal
    OnOffController(double minC, double maxC) : minC_(minC), maxC_(maxC) {
        if (minC >= maxC) {
            throw std::invalid_argument("minC deve ser menor que maxC");
        }
    }

    // Construtor sem argumentos
    OnOffController() : minC_(24.0), maxC_(26.0) {}

    void control(const TemperatureSensor& sensor, Fan& fan) const {
        double t = sensor.readC();
        if (t > maxC_) {
            fan.turnOn();
        } else if (t < minC_) {
            fan.turnOff();
        }
        // dentro da faixa, mantém estado atual
    }
};

// ---------------- Simulação ----------------
int main() {
    try {
        // Configuração inicial da simulação
        TemperatureSensor sensor(27.0, 0.0); // começa levemente quente
        Fan fan(0.4);                        // resfriamento de 0.4 °C/s quando ON
        OnOffController ctrl(24.0, 26.0);    // histerese: desliga <24, liga >26

        std::cout << std::fixed << std::setprecision(2);

        // Simula 30 "segundos"
        for (int t = 0; t < 30; ++t) {
            // Tendência natural do gabinete: aquece +0.10 °C/s
            sensor.drift(+0.10);

            // Controlador decide ligar/desligar baseado na LEITURA (com offset)
            ctrl.control(sensor, fan);

            // Se o ventilador estiver ligado, ele resfria
            sensor.drift(fan.coolingEffect());

            // Mantém dentro de limites físicos
            sensor.clamp(0.0, 60.0);

            std::cout << "t=" << t << "s"
                      << " | T=" << sensor.readC() << " °C"
                      << " | Fan=" << (fan.isOn() ? "ON" : "OFF")
                      << "\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }
    return 0;
}

// tres cenarios diferentes

// Cenário 1 
// Sensor com offset de +1.5 °C
// O sensor “enxerga” o ambiente mais quente do que realmente está.
// TemperatureSensor sensor(27.0, +1.5);
// O ventilador vai ligar mais cedo e desligar mais tarde, porque o controlador confia nessa leitura “viciada para cima”.

// Cenário 2 
// Ventilador mais potente (1.0 °C/s)
// Fan fan(1.0);
// O resfriamento será muito mais rápido. A temperatura vai oscilar em picos mais curtos, o ventilador liga e desliga com maior frequência.

// Cenário 3 
// Histerese mais larga (22.0–28.0 °C)
// OnOffController ctrl(22.0, 28.0);
// O ventilador só liga quando está bem quente e só desliga quando esfria bastante.
// Isso evita liga/desliga frequente, mas deixa a temperatura variar mais.