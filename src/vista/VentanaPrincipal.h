#pragma once
#include <QMainWindow>
#include "../modelo/Simulador.h"

class QButtonGroup;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QScrollArea;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QTimer;
class BandaEncabezado;
class TarjetaKPI;
class WidgetMemoria;
class WidgetDona;
class WidgetEvolucion;
class WidgetEstados;
class WidgetBarras;

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT
public:
    explicit VentanaPrincipal(QWidget* parent = nullptr);

    enum Pagina { PagConfig = 0, PagSimulacion = 1, PagResultados = 2, PagTeoria = 3 };
    void irAPagina(int pagina);
    void mostrarInstante(int t);

private slots:
    void simular();
    void alternarReproduccion();
    void avanzarAutomatico();

private:
    // --- Construcción de la interfaz ---
    QWidget* crearBarraLateral();
    QWidget* crearBarraSuperior();
    QWidget* crearPaginaConfiguracion();
    QWidget* crearPaginaSimulacion();
    QWidget* crearPaginaResultados();
    QWidget* crearPaginaTeoria();
    QWidget* envolverEnScroll(QWidget* contenido);

    // --- Configuración ---
    void cargarEjemplo(bool fijo);
    void agregarFilaProceso(const QString& nombre, int m, int a, int r, int prioridad);
    void actualizarControlesConfig();
    bool leerEntrada(ConfigSimulacion& cfg, std::vector<Proceso>& ps, QString& error) const;

    // --- Resultados ---
    void actualizarResultados();
    void detenerReproduccion();

    // Navegación
    QStackedWidget* paginas_ = nullptr;
    QButtonGroup* grupoNav_ = nullptr;
    QFrame* barraLateral_ = nullptr;
    QLabel* insigniaProcesos_ = nullptr;

    // Página de configuración
    QComboBox* cbTipo_ = nullptr;
    QComboBox* cbPolMemoria_ = nullptr;
    QComboBox* cbPolCPU_ = nullptr;
    QSpinBox* spS_ = nullptr;
    QSpinBox* spQuantum_ = nullptr;
    QLineEdit* edParticiones_ = nullptr;
    QLabel* lbSuma_ = nullptr;
    QTableWidget* tablaEntrada_ = nullptr;

    // Página de simulación
    BandaEncabezado* bandaSim_ = nullptr;
    TarjetaKPI *kpiU_ = nullptr, *kpiFI_ = nullptr, *kpiFE_ = nullptr, *kpiL_ = nullptr;
    QLabel *lbBandaT_ = nullptr, *lbBandaK_ = nullptr, *lbBandaIFE_ = nullptr;
    QSlider* slider_ = nullptr;
    QLabel* chipT_ = nullptr;
    QLabel* chipConservacion_ = nullptr;
    QLabel* chipFE_ = nullptr;
    QPushButton* btnPlay_ = nullptr;
    QComboBox* cbVelocidad_ = nullptr;
    QTimer* temporizador_ = nullptr;
    WidgetMemoria* wMemoria_ = nullptr;
    WidgetDona* wDona_ = nullptr;
    WidgetEvolucion* wEvolucion_ = nullptr;
    WidgetEstados* wEstados_ = nullptr;
    QScrollArea* scEstados_ = nullptr;
    QListWidget* bitacora_ = nullptr;
    QTableWidget* tablaEstado_ = nullptr;
    QLabel *lbColaMem_ = nullptr, *lbColaListos_ = nullptr, *lbCPU_ = nullptr;

    // Página de resultados
    BandaEncabezado* bandaRes_ = nullptr;
    TarjetaKPI *kpiT_ = nullptr, *kpiW_ = nullptr, *kpiFIm_ = nullptr, *kpiFEm_ = nullptr;
    QTableWidget* tablaResultados_ = nullptr;
    QTableWidget* tablaComparacion_ = nullptr;
    WidgetBarras* wBarras_ = nullptr;
    QLabel* lbConclusion_ = nullptr;

    // Modelo
    Simulador sim_;
    Simulador comparacion_[3];     // misma entrada con Primer, Mejor y Peor Ajuste
    bool haySimulacion_ = false;
};
