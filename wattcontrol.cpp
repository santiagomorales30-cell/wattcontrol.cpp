// Validacion de textos con empty(), length(), size() y at(0)
#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>
// Sobrecarga de costo() y reporte semanal con proyeccion mensual
using namespace std;

#define HORAS_DIA 24
#define DIAS_SEMANA 7
#define MAX_CARGAS 3
#define SEMANAS_MES 4

// Constantes del negocio: Taller de mecanizado (ultimo digito 2 - 3)
const float POTENCIA_CRITICA = 1.5f;      // Iluminacion y computadores (kW)
const float POTENCIA_APLAZABLE_1 = 7.5f;  // Torno CNC (kW)
const float POTENCIA_APLAZABLE_2 = 3.0f;  // Compresor (kW)
const float POTENCIA_CONTRATADA = 10.0f;  // Potencia maxima contratada (kW)
const float PRECIO_CARO = 750.0f;         // Precio caro (COP/kWh)
const float NIVEL_ALERTA_EMBALSES = 40.0f;// Alerta de racionamiento (%)
const int HORA_PICO_INICIO = 18;
const int HORA_PICO_FIN = 20;
const int HORAS_MIN_APLAZABLE_1 = 6;
const int HORAS_MIN_APLAZABLE_2 = 6;

// ============================================================================
// Funciones propias y sobrecargadas (Unidad 3)
// ============================================================================

// Sobrecarga 1: costo de una hora dada potencia encendida (kW) y precio (COP/kWh)
float costo(float kW, float precio) {
    return kW * precio;
}

// Sobrecarga 2: suma el costo de varias horas a partir de un arreglo
float costo(const float costos[], int n) {
    float total = 0.0f;
    for (int i = 0; i < n; i++) {
        total += costos[i];
    }
    return total;
}

// Funcion propia 1: calcula el promedio de un arreglo de valores
float promedio(const float valores[], int n) {
    if (n <= 0) return 0.0f;
    return costo(valores, n) / static_cast<float>(n);
}

// Funcion propia 2: encuentra el indice del dia mas caro en la semana
int diaMasCaro(const float costoDiario[], int dias) {
    int indiceMax = 0;
    for (int d = 1; d < dias; d++) {
        if (costoDiario[d] > costoDiario[indiceMax]) {
            indiceMax = d;
        }
    }
    return indiceMax;
}

// Funcion propia 3: encuentra la hora mas cara de toda la semana en la matriz [7][24]
void horaMasCara(const float costos[DIAS_SEMANA][HORAS_DIA], int &diaOut, int &horaOut, float &valorOut) {
    diaOut = 0;
    horaOut = 0;
    valorOut = costos[0][0];
    for (int d = 0; d < DIAS_SEMANA; d++) {
        for (int h = 0; h < HORAS_DIA; h++) {
            if (costos[d][h] > valorOut) {
                valorOut = costos[d][h];
                diaOut = d;
                horaOut = h;
            }
        }
    }
}

// Funcion propia 4: calcula el costo total de una semana sumando los 7 dias
float costoSemana(const float costoDiario[], int dias) {
    return costo(costoDiario, dias);
}

// Validacion de textos con empty(), length()/size() y at()
bool validarTexto(const string &texto, const string &campo) {
    if (texto.empty()) {
        cout << "[ERROR] El campo '" << campo << "' no puede estar vacio.\n";
        return false;
    }
    if (texto.length() < 3 || texto.size() < 3) {
        cout << "[ERROR] El campo '" << campo << "' debe tener al menos 3 caracteres.\n";
        return false;
    }
    unsigned char primera = static_cast<unsigned char>(texto.at(0));
    if (!isupper(primera)) {
        cout << "[ERROR] La primera letra de '" << campo << "' debe ser mayuscula.\n";
        return false;
    }
    return true;
}

string solicitarTextoValidado(const string &mensaje, const string &campo) {
    string entrada;
    do {
        cout << mensaje;
        getline(cin, entrada);
    } while (!validarTexto(entrada, campo));
    return entrada;
}

string nombreDia(int dia) {
    const string dias[DIAS_SEMANA] = {
        "Lun 21", "Mar 22", "Mie 23", "Jue 24", "Vie 25", "Sab 26", "Dom 27"
    };
    if (dia >= 0 && dia < DIAS_SEMANA) return dias[dia];
    return "Dia";
}

// ============================================================================
// Clase base abstracta Carga
// ============================================================================
class Carga {
protected:
    string nombre;
    float potenciaKW;
    bool encendida;
    int horasUso;

public:
    Carga(const string &nombre, float potenciaKW)
        : nombre(nombre), potenciaKW(potenciaKW), encendida(false), horasUso(0) {}

    virtual ~Carga() {}

    virtual bool debeEncender(int hora, float precio, float nivelEmbalses) const = 0;
    virtual bool esCritica() const { return false; }

    void setEncendida(bool estado) {
        encendida = estado;
        if (encendida) {
            horasUso++;
        }
    }

    void reiniciarHoras() {
        horasUso = 0;
        encendida = false;
    }

    string getNombre() const { return nombre; }
    float getPotenciaKW() const { return potenciaKW; }
    bool estaEncendida() const { return encendida; }
    int getHorasUso() const { return horasUso; }
};

// ============================================================================
// CargaCritica: nunca se apaga (Regla 1)
// ============================================================================
class CargaCritica : public Carga {
public:
    CargaCritica(const string &nombre, float potenciaKW)
        : Carga(nombre, potenciaKW) {}

    bool esCritica() const override { return true; }

    bool debeEncender(int hora, float precio, float nivelEmbalses) const override {
        (void)hora;
        (void)precio;
        (void)nivelEmbalses;
        return true;
    }
};

// ============================================================================
// CargaAplazable: se aplaza si embalses < 40%, hora pico o precio > precio caro
// ============================================================================
class CargaAplazable : public Carga {
private:
    int horasMinimas;

public:
    CargaAplazable(const string &nombre, float potenciaKW, int horasMinimas)
        : Carga(nombre, potenciaKW), horasMinimas(horasMinimas) {}

    int getHorasMinimas() const { return horasMinimas; }

    bool debeEncender(int hora, float precio, float nivelEmbalses) const override {
        bool esHoraPico = (hora >= HORA_PICO_INICIO && hora <= HORA_PICO_FIN);
        bool precioCaro = (precio > PRECIO_CARO);
        bool embalsesBajos = (nivelEmbalses < NIVEL_ALERTA_EMBALSES);

        if (embalsesBajos || esHoraPico || precioCaro) {
            return false;
        }
        return true;
    }
};

// ============================================================================
// Medidor (Composicion con Negocio)
// ============================================================================
class Medidor {
private:
    float kWhAcumulados;
    float kWhSinGestorAcumulados;
    float costoConGestor;
    float costoSinGestor;

public:
    Medidor()
        : kWhAcumulados(0.0f), kWhSinGestorAcumulados(0.0f),
          costoConGestor(0.0f), costoSinGestor(0.0f) {}

    void reiniciar() {
        kWhAcumulados = 0.0f;
        kWhSinGestorAcumulados = 0.0f;
        costoConGestor = 0.0f;
        costoSinGestor = 0.0f;
    }

    void registrarHora(float kwEncendidos, float kwSinGestor, float costoHora, float costoSinHora) {
        kWhAcumulados += kwEncendidos;
        kWhSinGestorAcumulados += kwSinGestor;
        costoConGestor += costoHora;
        costoSinGestor += costoSinHora;
    }

    float getKWhAcumulados() const { return kWhAcumulados; }
    float getKWhSinGestorAcumulados() const { return kWhSinGestorAcumulados; }
    float getCostoConGestor() const { return costoConGestor; }
    float getCostoSinGestor() const { return costoSinGestor; }
    float getAhorro() const { return costoSinGestor - costoConGestor; }
};

// ============================================================================
// Mercado (Asociacion con Negocio) - Matriz PRECIOS[7][24] XM 21-27 Sep 2026
// ============================================================================
class Mercado {
private:
    float PRECIOS[DIAS_SEMANA][HORAS_DIA];
    float nivelEmbalses;

public:
    Mercado(float embalsesIniciales = 78.0f) : nivelEmbalses(embalsesIniciales) {
        const float datosReales[DIAS_SEMANA][HORAS_DIA] = {
            {398, 398, 461, 502, 502, 511, 511, 502, 511, 502, 511, 565, 565, 565, 596, 596, 753, 753, 1093, 1093, 884, 753, 596, 565},
            {415, 415, 421, 499, 499, 538, 538, 510, 499, 499, 538, 573, 538, 573, 661, 712, 1040, 712, 1611, 837, 860, 712, 661, 661},
            {463, 465, 465, 465, 465, 467, 465, 467, 465, 465, 465, 465, 465, 465, 504, 648, 656, 656, 1612, 1273, 940, 656, 648, 580},
            {569, 569, 569, 569, 569, 569, 569, 569, 569, 495, 569, 569, 569, 569, 712, 712, 712, 712, 1601, 1601, 928, 712, 712, 712},
            {526, 526, 526, 526, 526, 537, 537, 642, 537, 537, 537, 642, 537, 970, 970, 970, 970, 970, 1603, 1603, 970, 970, 970, 833},
            {584, 584, 598, 603, 603, 640, 640, 603, 598, 598, 598, 705, 705, 705, 705, 705, 705, 705, 1602, 751, 705, 705, 640, 598},
            {456, 570, 518, 609, 609, 609, 570, 456, 456, 456, 456, 456, 456, 456, 609, 609, 641, 644, 890, 890, 890,
